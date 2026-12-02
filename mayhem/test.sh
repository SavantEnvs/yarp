#!/usr/bin/env bash
#
# mayhem/test.sh — RUN YARP's own Catch2 unit tests (harness_os / harness_sig, built by
# mayhem/build.sh with normal flags) for the code the fuzz targets reach. exit 0 = pass. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

OS=build-tests/bin/harness_os
SIG=build-tests/bin/harness_sig
for b in "$OS" "$SIG"; do
  [ -x "$b" ] || { echo "missing $b — mayhem/build.sh must build it" >&2; emit_ctrf catch2 0 1 0; exit 1; }
done

# Each test case runs on its own (in a scratch cwd, local-mode ports only); a case passes only
# when Catch2 itself reports "All tests passed" with at least one assertion.
SCRATCH=$(mktemp -d)
passed=0; failed=0
run_case() {
  local bin="$SRC/$1" name="$2" out
  out=$(cd "$SCRATCH" && timeout 600 "$bin" "$name" 2>&1)
  if [ $? -eq 0 ] && grep -Eq 'All tests passed \([1-9][0-9]* assertions? in 1 test case\)' <<<"$out"; then
    passed=$((passed+1)); echo "PASS $name"
  else
    failed=$((failed+1)); echo "FAIL $name"; tail -20 <<<"$out"
  fi
}
for c in os::BottleTest os::PropertyTest os::StampTest os::StampWithFrameTest os::ValueTest \
         os::VocabTest os::ContactTest; do
  run_case "$OS" "$c"
done
for c in sig::ImageTest sig::SoundTest sig::VectorTest sig::MatrixTest sig::VectorOfTest \
         sig::PointCloudTest; do
  run_case "$SIG" "$c"
done
rm -rf "$SCRATCH"
emit_ctrf catch2 "$passed" "$failed" 0
