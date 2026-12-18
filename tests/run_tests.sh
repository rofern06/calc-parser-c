#!/bin/sh
# Simple test script: ./tests/run_tests.sh   (run from the repo root)
set -u
CALC=${CALC:-./calc}
fail=0

check() {  # check "expression" "expected output"
    got=$("$CALC" "$1" 2>/dev/null)
    if [ "$got" = "$2" ]; then
        echo "ok   $1 = $2"
    else
        echo "FAIL $1 -> got '$got', expected '$2'"
        fail=1
    fi
}

check_error() {  # expression must fail with a non-zero exit code
    if "$CALC" "$1" >/dev/null 2>&1; then
        echo "FAIL $1 -> expected an error"
        fail=1
    else
        echo "ok   $1 -> error, as expected"
    fi
}

check "2 + 3"            "5"
check "2 + 3 * 4"        "14"
check "(2 + 3) * 4"      "20"
check "10 / 4"           "2.5"
check "10 % 3"           "1"
check "-5 + 3"           "-2"
check "-(3 + 2)"         "-5"
check "1.5 * 2"          "3"
check "2 * -3"           "-6"
check "100 - 20 - 5"     "75"

check_error "1 / 0"
check_error "1 % 0"
check_error "2 +"
check_error "(2 + 3"
check_error "2 & 3"
check "2 ^ 10"           "1024"
check "2 ^ 3 ^ 2"        "512"
check "-2 ^ 2"           "-4"
check "(-2) ^ 2"         "4"
check "2 ^ -2"           "0.25"
check "2 * 3 ^ 2"        "18"
check "9 ^ 0.5"          "3"
check "sqrt(16)"         "4"
check "sqrt(2 * 8)"      "4"
check "abs(-3)"          "3"
check "floor(2.7)"       "2"
check "ceil(2.1)"        "3"
check "floor(-1.5)"      "-2"
check "pi"               "3.14159"
check "e"                "2.71828"
check "2 * pi"           "6.28319"

check_error "hello"
check_error "sqrt(-1)"
check_error "nosuchfn(2)"
check_error "undefined_var + 1"

# Variables need a session: feed several lines, compare all output.
session_out=$(printf 'x = 3 + 4\nx * 2\nans + 1\ny = x + ans\ny\n' | "$CALC")
session_expected='7
14
15
22
22'
if [ "$session_out" = "$session_expected" ]; then
    echo "ok   variables + ans session"
else
    echo "FAIL variables session -> got: $session_out"
    fail=1
fi

if [ "$fail" -eq 0 ]; then
    echo "All tests passed."
else
    echo "Some tests failed."
fi
exit $fail
