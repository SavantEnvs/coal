# syntax=docker/dockerfile:1.7
# Commit image for coal (collision-detection library), built on the org C/C++ base.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# coal's build deps, from apt (pinned via SOURCE_DATE_EPOCH when set).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        libeigen3-dev libboost-serialization-dev libboost-filesystem-dev libboost-test-dev \
        libboost-dev libassimp-dev liboctomap-dev libqhull-dev \
 && rm -rf /var/lib/apt/lists/*

# jrl-cmakemodules: upstream carries it as the `cmake/` git submodule (absent from the checkout
# COPY'd below) and otherwise FetchContent-clones it. Install the exact submodule commit once into
# /opt/toolchains/deps so the configure runs offline via find_package(jrl-cmakemodules CONFIG).
ARG JRL_REV=e2df2bb1552848e7660d992cdc6102f70ff8c1dc
ARG JRL_SHA256=0aa5569cfd8ce1c2f88a26f40c5d36c1c0dbb0af6da6262213a9d1f1c497ca36
RUN d=/opt/toolchains/deps/jrl-cmakemodules-${JRL_REV} && mkdir -p "$d/src" /tmp/dep-build \
 && curl -fsSL -o /tmp/dep.tgz https://github.com/jrl-umi3218/jrl-cmakemodules/archive/${JRL_REV}.tar.gz \
 && echo "${JRL_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" \
 && cmake -S "$d/src" -B /tmp/dep-build -DCMAKE_INSTALL_PREFIX="$d" \
 && cmake --install /tmp/dep-build \
 && rm -rf /tmp/dep-build /tmp/dep.tgz && chmod -R a+rX "$d"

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
