#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

BUILD="${BUILD_DIR:-build}"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"
CC="${CC:-clang}"
CXX="${CXX:-clang++}"

usage() {
  cat <<EOF
Usage: ./run.sh [options]

  (default)     configure if needed, build, qemu
  -c, --clean   wipe $BUILD, reconfigure with clang, then run
  -d, --disk    delete disk.img (reinstall /bin from ISO modules)
  -j N          parallel jobs (default: $JOBS)
  -t TARGET     only build TARGET, then exit
  --test        run unit tests on host
  -h, --help    this help

Uses: CC=$CC  CXX=$CXX  (override with env)
EOF
}

CLEAN=0
FRESH_DISK=0
TARGET=""
TESTS=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    -c|--clean)        CLEAN=1; shift ;;
    -d|--disk)         FRESH_DISK=1; shift ;;
    -j)                JOBS="$2"; shift 2 ;;
    -t)                TARGET="$2"; shift 2 ;;
    --test|--tests)    TESTS=1; shift ;;
    -h|--help)         usage; exit 0 ;;
    *)                 echo "unknown: $1"; usage; exit 1 ;;
  esac
done

CMAKE_ARGS=(
  -DCMAKE_C_COMPILER="$CC"
  -DCMAKE_CXX_COMPILER="$CXX"
)

if [ "$TESTS" -eq 1 ]; then
  if [[ ! -f "$BUILD/CMakeCache.txt" ]]; then
    cmake -B "$BUILD" -S "$ROOT" "${CMAKE_ARGS[@]}"
  fi
  cmake --build "$BUILD" --target host_tests -j"$JOBS"
  ctest --test-dir "$BUILD" --output-on-failure
  exit $?
fi

if [[ "$CLEAN" -eq 1 ]]; then
  rm -rf "$BUILD"
fi

if [[ ! -f "$BUILD/CMakeCache.txt" ]]; then
  echo "==> cmake -B $BUILD (${CC})"
  cmake -B "$BUILD" -S "$ROOT" "${CMAKE_ARGS[@]}"
fi

if grep -Eq 'CMAKE_C_COMPILER:FILEPATH=.*/(gcc|cc)$' \
     "$BUILD/CMakeCache.txt" 2>/dev/null; then
  echo "error: $BUILD is configured with GCC, not clang." >&2
  echo "  fix:  ./run.sh -c" >&2
  exit 1
fi

if [[ -n "$TARGET" ]]; then
  cmake --build "$BUILD" --target "$TARGET" -j"$JOBS"
  exit 0
fi

if [[ "$FRESH_DISK" -eq 1 ]]; then
  rm -f "$BUILD/disk.img"
fi

cmake --build "$BUILD" --target run -j"$JOBS"
