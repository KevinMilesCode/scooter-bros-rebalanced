#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
# Patrol distances use sqrt of squared lengths. Allow the CPU instruction without a newer libm errno fallback.
flags=(-std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -fno-math-errno -fvisibility=hidden -fno-exceptions -fno-rtti)
g++ "${flags[@]}" -fPIC -shared -Wl,-z,defs,-z,relro,-z,now,--version-script=exports.inc main.cpp ttpf.cpp -pthread -l:libcairo.so.2 -o ../libscooter_bros.so
if [[ "${1:-}" == test ]]; then
  temp=$(mktemp -d)
  trap 'rm -f "$temp/test" && rmdir "$temp"' EXIT
  g++ "${flags[@]}" test.cpp -ldl -o "$temp/test"
  "$temp/test"
  for suite in title grants patrol showroom buyback catalog; do
    extra=()
    if [[ "$suite" == buyback ]]; then extra=(ttpf.cpp); fi
    g++ "${flags[@]}" -I. "tests/$suite.cpp" "${extra[@]}" -pthread -l:libcairo.so.2 -o "$temp/test"
    "$temp/test"
  done
fi
