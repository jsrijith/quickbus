#!/usr/bin/env bash
# Runs every tests/pkjs/*.test.js with Node's built-in test runner. They test
# the phone side's pure modules in src/pkjs/, which are plain CommonJS, so
# Node can require them directly. Network calls are tested with recorded
# fixtures, never a live key.
set -uo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
shopt -s nullglob
tests=("$root"/tests/pkjs/*.test.js)

if ((${#tests[@]} == 0)); then
  echo "JS: no tests yet"
  exit 0
fi

node --test --test-reporter=dot "${tests[@]}"
