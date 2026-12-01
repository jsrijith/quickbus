#!/usr/bin/env bash
# Runs every PC test: the watch's pure C code and the phone's pure JS.
# `pebble build` runs this first (see wscript) and stops if it fails.
# Only "CHECK-VERDICT: green" is a pass.
set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
failed=0

echo "== C tests (watch)"
bash "$root/tests/c/run.sh" || failed=1

echo "== JS tests (phone)"
bash "$root/tests/pkjs/run.sh" || failed=1

if ((failed)); then
  echo "CHECK-VERDICT: red"
  exit 1
fi
echo "CHECK-VERDICT: green"
