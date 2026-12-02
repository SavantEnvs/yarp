#!/usr/bin/env bash
# mayhem/build.sh — YARP commit-image build: (1) the YARP core libraries, static, with the fuzz
# sanitizers; (2) every libFuzzer harness in mayhem/harnesses/ twice (fuzzer + -standalone);
# (3) upstream's own Catch2 test harnesses (harness_os, harness_sig) with NORMAL flags for test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${YCM_DIR:=/opt/toolchains/deps/ycm-0.18.7/share/cmake/YCM}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS YCM_DIR
cd "$SRC"

# Options shared by both builds: no ACE (Linux native), static libs, no tools/GUIs, no network
# fetches. Build dirs are build-* (covered by upstream's `build*/` .gitignore entry).
COMMON=(-G Ninja -DYCM_DIR="$YCM_DIR" -DSKIP_ACE=ON -DBUILD_SHARED_LIBS=OFF
        -DYARP_COMPILE_EXECUTABLES=OFF -DYARP_COMPILE_GUIS=OFF -DYARP_COMPILE_BINDINGS=OFF
        -DYARP_COMPILE_EXAMPLES=OFF -DYCM_USE_DEPRECATED=OFF -DYARP_NO_DEPRECATED=ON)
CORE_TARGETS=(YARP_os YARP_sig YARP_robotinterface YARP_logger YARP_manager)

# 1) Sanitized + instrumented YARP (the fuzzed code). -fsanitize=fuzzer-no-link adds SanCov.
# Two UBSan checks are relaxed (only when sanitizers are on; ASan and the rest of UBSan halt):
#  - alignment: packed on-wire header structs embed ManagedBytes members (e.g. PcmWavHeader in
#    SoundFileWav.cpp), so every WAV read constructs a misaligned object before any input byte is
#    looked at;
#  - vptr: the CRTP VectorBase<Derived> constructor static_casts *this to Derived before Derived
#    is constructed, which fires on every yarp::sig::Vector construction.
RELAX=""
[ -n "$SANITIZER_FLAGS" ] && RELAX="-fno-sanitize=alignment,vptr"
SANITIZER_FLAGS="$SANITIZER_FLAGS $RELAX"
FUZZ_CFLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
# libYARP_manager (yarpmanager's XML loaders) is only configured when executables are on; only
# the library targets above are built, never the tools. With executables on, the yarpidl_thrift
# CMakeLists passes the linker-flag variables unquoted to string(REGEX REPLACE) when it sees
# -fsanitize, which is a configure error if they are empty; -Wl,-O1 keeps them non-empty.
LDNE=-Wl,-O1
cmake -S . -B build-fuzz "${COMMON[@]}" -DYARP_COMPILE_EXECUTABLES=ON -DCMAKE_BUILD_TYPE=Debug -DYARP_COMPILE_TESTS=OFF \
  -DCMAKE_EXE_LINKER_FLAGS=$LDNE -DCMAKE_SHARED_LINKER_FLAGS=$LDNE -DCMAKE_MODULE_LINKER_FLAGS=$LDNE \
  -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target "${CORE_TARGETS[@]}"

INC=()
for d in src/libYARP_*/src src/libYARP_*/src/idl_generated_code build-fuzz/src/libYARP_*/src \
         build-fuzz/generated_include build-fuzz/src/libYARP_*/src/idl_generated_code; do
  [ -d "$d" ] && INC+=(-I"$SRC/$d")
done
LIBS=(-Wl,--start-group "$SRC"/build-fuzz/lib/*.a -Wl,--end-group -lz -lpthread -ldl -lm)

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o

# 2) Harnesses.
for h in mayhem/harnesses/fuzz_*.cpp; do
  n=$(basename "$h" .cpp)
  $CXX -std=c++20 $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "${INC[@]}" "$h" \
    build-fuzz/lsan_off.o "${LIBS[@]}" -o "$SRC/$n"
  $CXX -std=c++20 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link "${INC[@]}" "$h" \
    build-fuzz/standalone_main.o build-fuzz/lsan_off.o "${LIBS[@]}" -o "$SRC/$n-standalone"
done

# 3) Upstream's own test harnesses, normal flags (the test.sh oracle).
cmake -S . -B build-tests "${COMMON[@]}" -DCMAKE_BUILD_TYPE=Release -DYARP_COMPILE_TESTS=ON \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS" --target harness_os harness_sig
