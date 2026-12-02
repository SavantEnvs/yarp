# syntax=docker/dockerfile:1.7
#
# Commit image for YARP (robotology/yarp): builds on the org C/C++ base.
#   DOCKER_BUILDKIT=1 docker build -f mayhem/Dockerfile --build-arg COMMIT=$(git rev-parse HEAD) -t yarp .
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# YCM (robotology CMake modules) is a hard configure-time dependency of YARP and is not in apt.
# Built once from a pinned, sha256-checked tarball into /opt/toolchains/deps (SPEC §6.2 item 19).
USER root
ARG YCM_VER=0.18.7
ARG YCM_SHA256=c614c81120bff010dc7b73a2ec1cc2ebe49072159d21cc3d75cd28c9ae53db6d
RUN d=/opt/toolchains/deps/ycm-${YCM_VER} && mkdir -p "$d/src" /tmp/dep-build \
 && curl -fsSL -o /tmp/dep.tgz https://github.com/robotology/ycm/archive/refs/tags/v${YCM_VER}.tar.gz \
 && echo "${YCM_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" \
 && cmake -S "$d/src" -B /tmp/dep-build -DCMAKE_INSTALL_PREFIX="$d" -DYCM_USE_DEPRECATED=OFF \
 && cmake --build /tmp/dep-build --target install \
 && rm -rf /tmp/dep-build /tmp/dep.tgz && chmod -R a+rX "$d"
ENV YCM_DIR=/opt/toolchains/deps/ycm-0.18.7/share/cmake/YCM

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
