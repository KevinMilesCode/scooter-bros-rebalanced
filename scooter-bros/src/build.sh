#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
flags=(-std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -fvisibility=hidden -fno-exceptions -fno-rtti)
g++ "${flags[@]}" -fPIC -shared -Wl,-z,defs,-z,relro,-z,now,--version-script=exports.inc main.cpp ttpf.cpp -pthread -l:libcairo.so.2 -o ../libscooter_bros.so
if [[ "${1:-}" == test ]]; then
  temp=$(mktemp -d)
  trap 'rm -f "$temp/test" && rmdir "$temp"' EXIT
  g++ "${flags[@]}" test.cpp -ldl -o "$temp/test"
  "$temp/test"
fi
