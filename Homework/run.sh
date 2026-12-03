#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
CXX=${CXX:-c++}
mkdir -p "$ROOT/build"
"$CXX" -std=c++17 -Wall -Wextra -Wpedantic -O2 \
  "$ROOT/src/main.cpp" -o "$ROOT/build/variant17"
exec "$ROOT/build/variant17" "$@"
