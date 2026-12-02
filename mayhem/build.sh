#!/usr/bin/env bash
# mayhem/build.sh — build coal (sanitized + SanCov) and its fuzz harnesses, plus a subset of
# upstream's Boost.Test suite with normal flags for mayhem/test.sh. Re-runnable and offline:
# every dependency comes from apt or /opt/toolchains/deps (see mayhem/Dockerfile).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

JRL=/opt/toolchains/deps/jrl-cmakemodules-e2df2bb1552848e7660d992cdc6102f70ff8c1dc
# SanCov on the library itself, so the fuzzer sees coverage of coal, not only of the harness.
# vptr is relaxed: coal deliberately static_casts ConvexBase to its SmallConvex/LargeConvex views
# (src/narrowphase/minkowski_difference.cpp:71), which UBSan reports on every convex/hfield query.
COV_FLAGS=""
case " $SANITIZER_FLAGS " in *fsanitize=*) COV_FLAGS="-fsanitize=fuzzer-no-link" ;; esac
case " $SANITIZER_FLAGS " in *undefined*) SANITIZER_FLAGS="$SANITIZER_FLAGS -fno-sanitize=vptr" ;; esac

common_cmake=(
  -G Ninja
  -DCMAKE_PREFIX_PATH="$JRL"
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON
  -DBUILD_PYTHON_INTERFACE=OFF
  -DINSTALL_DOCUMENTATION=OFF
  -DCOAL_HAS_QHULL=ON
)

# 1) coal, instrumented. Custom build type "Fuzz" adds no flags of its own (asserts stay on).
cmake -S . -B build-fuzz "${common_cmake[@]}" \
  -DCMAKE_BUILD_TYPE=Fuzz -DBUILD_TESTING=OFF \
  -DCMAKE_CXX_FLAGS="-O1 $SANITIZER_FLAGS $COV_FLAGS $DEBUG_FLAGS" \
  -DCMAKE_SHARED_LINKER_FLAGS="$SANITIZER_FLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target coal

# 2) harnesses: one libFuzzer binary + one standalone reproducer each, in build-fuzz/bin.
OCTO_VER=$(pkg-config --modversion octomap)
IFS=. read -r OMAJ OMIN OPAT <<<"$OCTO_VER"
HFLAGS=(-std=c++17 -O1 -I"$SRC/include" -I"$SRC/build-fuzz/include" -I/usr/include/eigen3
  -DCOAL_HAS_OCTOMAP -DCOAL_HAVE_OCTOMAP -DOCTOMAP_MAJOR_VERSION="$OMAJ"
  -DOCTOMAP_MINOR_VERSION="$OMIN" -DOCTOMAP_PATCH_VERSION="$OPAT")
HLIBS=(-L"$SRC/build-fuzz/lib" -lcoal -Wl,-rpath,"$SRC/build-fuzz/lib"
  -lboost_serialization -lboost_filesystem -loctomap -loctomath)
mkdir -p build-fuzz/bin build-fuzz/obj
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/obj/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/obj/standalone_main.o
for h in mayhem/harnesses/fuzz_*.cpp; do
  n=$(basename "$h" .cpp)
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "${HFLAGS[@]}" -c "$h" -o "build-fuzz/obj/$n.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build-fuzz/obj/$n.o" \
    build-fuzz/obj/lsan_off.o "${HLIBS[@]}" -o "build-fuzz/bin/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "build-fuzz/obj/$n.o" build-fuzz/obj/standalone_main.o \
    build-fuzz/obj/lsan_off.o "${HLIBS[@]}" -o "build-fuzz/bin/$n-standalone"
done

# 3) upstream unit tests (Boost.Test), normal Release flags, for mayhem/test.sh.
cmake -S . -B build-tests "${common_cmake[@]}" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS" \
  -DCMAKE_SHARED_LINKER_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS" $(sed "s/[^ ]\+/--target coal-&/g" mayhem/unit-tests.txt)
