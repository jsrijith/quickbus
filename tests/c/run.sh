#!/usr/bin/env bash
# Builds and runs every tests/c/test_*.c on the PC, against the watch's pure
# C code in src/c/util/ and src/c/model/. Those folders must not need the
# watch SDK, so they never include <pebble.h>.
#
# Compiled with AddressSanitizer and UBSan, so a memory error or undefined
# behaviour fails the test even when every CHECK passes.
set -uo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
shopt -s nullglob

tests=("$root"/tests/c/test_*.c)
sources=("$root"/src/c/util/*.c "$root"/src/c/model/*.c)
pure=("${sources[@]}" "$root"/src/c/util/*.h "$root"/src/c/model/*.h)

if ((${#pure[@]} > 0)) && grep -l '#include <pebble.h>' "${pure[@]}"; then
  echo "C: the files above include <pebble.h>, but util/ and model/ must stay pure"
  exit 1
fi

if ((${#tests[@]} == 0)); then
  echo "C: no tests yet"
  exit 0
fi

flags=(-std=c99 -Wall -Wextra -Werror -g -O1
       -fsanitize=address,undefined -fno-sanitize-recover=all
       -I"$root/src/c" -I"$root/tests/c"
       -DFIXTURES_DIR="\"$root/tests/fixtures\"")

failed=0
for test in "${tests[@]}"; do
  name=$(basename "$test" .c)
  if ! gcc "${flags[@]}" "$test" "${sources[@]}" -o "$tmp/$name"; then
    echo "C: $name didn't compile"
    failed=1
    continue
  fi
  "$tmp/$name" || failed=1
done

exit $failed
