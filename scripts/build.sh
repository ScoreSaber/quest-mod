#!/usr/bin/env bash
set -euo pipefail

clean=false

usage() {
  echo "usage: ./scripts/build.sh [--clean]" >&2
}

while (($#)); do
  case "$1" in
    --clean|-clean|clean)
      clean=true
      shift
      ;;
    --help|-help|-h)
      usage
      exit 0
      ;;
    *)
      usage
      exit 1
      ;;
  esac
done

if $clean; then
  rm -rf build
fi

cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build
cmake --build ./build
