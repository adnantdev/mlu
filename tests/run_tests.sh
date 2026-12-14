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
    fail=$((fail+1)); echo "FAIL  $f"; echo "$out" | sed 's/^/      got: /'
  fi
done

# An error test fails to run; if it has a .expected file, the output
# (with the error message) must also match it.
for f in tests/errors/*.mlu; do
  exp="${f%.mlu}.expected"
  out="$("$MLU" "$f" 2>&1)"; rc=$?
  if [ $rc -ne 0 ] && { [ ! -f "$exp" ] || [ "$out" = "$(cat "$exp")" ]; }; then
    pass=$((pass+1)); echo "PASS  $f (error reported)"
  else
    fail=$((fail+1)); echo "FAIL  $f (expected an error or a different message)"
    echo "$out" | sed 's/^/      got: /'
  fi
done

echo "---"; echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
