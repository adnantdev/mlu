#!/bin/sh
# Usage: tests/run_tests.sh [path/to/mlu]
MLU="${1:-./mlu}"
pass=0; fail=0

for f in tests/cases/*.mlu; do
  exp="${f%.mlu}.expected"
  out="$("$MLU" "$f" 2>&1)"; rc=$?
  if [ $rc -eq 0 ] && [ "$out" = "$(cat "$exp")" ]; then
    pass=$((pass+1)); echo "PASS  $f"
  else
    fail=$((fail+1)); echo "FAIL  $f"
  fi
done

for f in tests/errors/*.mlu; do
  "$MLU" "$f" >/dev/null 2>&1; rc=$?
  if [ $rc -ne 0 ]; then
    pass=$((pass+1)); echo "PASS  $f (error reported)"
  else
    fail=$((fail+1)); echo "FAIL  $f (expected an error)"
  fi
done

echo "---"; echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
