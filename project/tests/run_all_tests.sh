#!/bin/sh

set -eu

make_cmd=${1:-make}

passed=0
failed=0
not_run=0
suite_errors=0

log=$(mktemp)
trap 'rm -f "$log"' EXIT

run_suite()
{
    name=$1
    expected=$2
    shift 2

    printf '\n=== %s ===\n' "$name"

    status=0

    "$@" > "$log" 2>&1 || status=$?

    cat "$log"

    counts=$(awk '
        /^PASS: |: PASS$/ { p++; next }
        /^FAIL: |: FAIL$/ { f++; next }
        END { print p+0, f+0 }
    ' "$log")

    set -- $counts

    p=$1
    f=$2

    passed=$((passed + p))
    failed=$((failed + f))

    observed=$((p + f))

    if [ "$observed" -lt "$expected" ]; then
        not_run=$((not_run + expected - observed))
    fi

    if [ "$observed" -ne "$expected" ] ||
       { [ "$status" -ne 0 ] && [ "$f" -eq 0 ]; } ||
       { [ "$status" -eq 0 ] && [ "$f" -ne 0 ]; }
    then
        suite_errors=$((suite_errors + 1))
        printf 'Incomplete or inconsistent test suite: %s\n' "$name"
    fi
}

run_suite "Week 4 storage" 13 ./test_store_week4
run_suite "Week 8 BST" 19 ./test_store_bst
run_suite "Finite state machine" 16 ./test_fsm
run_suite "Status word" 8 ./test_sauna_status
run_suite "Circular buffer" 10 ./tests/test_aux
run_suite "Clock" 4 ./tests/test_clock
run_suite "Sensor conversion" 6 ./tests/test_sensor
run_suite "Buffer integration" 6 ./tests/test_aux_scenario
run_suite "Q1 reporting" 7 ./tests/test_report

run_suite "Normal scenarios" 6 \
    "$make_cmd" --no-print-directory test-normal-scenarios

run_suite "Reporting scenarios" 6 \
    "$make_cmd" --no-print-directory test-reports

printf '\nTests passed: %d, failed: %d, not run: %d, suite errors: %d\n' \
    "$passed" "$failed" "$not_run" "$suite_errors"

if [ "$failed" -ne 0 ] ||
   [ "$not_run" -ne 0 ] ||
   [ "$suite_errors" -ne 0 ]; then
    exit 1
fi

exit 0
