#!/bin/bash
# Usage: bash tests/run_tests.sh            run all tests
#        bash tests/run_tests.sh --update   (re)create .expected files from current output

BIN=./mcc
pass=0
fail=0

for f in tests/valid/*.mc tests/invalid/*.mc; do
    exp="${f%.mc}.expected"
    actual=$($BIN "$f" 2>&1)
    if [ "$1" == "--update" ]; then
        echo "$actual" > "$exp"
        echo "UPDATED $exp"
        continue
    fi
    if [ ! -f "$exp" ]; then
        echo "SKIP  $f (no .expected file)"
        continue
    fi
    if [ "$actual" == "$(cat "$exp")" ]; then
        echo "PASS  $f"
        pass=$((pass + 1))
    else
        echo "FAIL  $f"
        fail=$((fail + 1))
    fi
done

if [ "$1" != "--update" ]; then
    echo "Passed: $pass   Failed: $fail"
    [ "$fail" -eq 0 ]
fi
