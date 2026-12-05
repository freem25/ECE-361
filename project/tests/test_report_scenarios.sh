#!/bin/sh

set -eu

failed=0

actual=$(mktemp)
trap 'rm -f "$actual"' EXIT

check_report()
{
    name=$1
    t0=$2
    t1=$3

    if ./sauna scenarios/06_report.txt \
        --report "$t0" "$t1" > "$actual" &&
        diff -u "scenarios/06_report_${name}.expected" "$actual"
    then
        echo "Scenario 06 report $name: PASS"
    else
        echo "Scenario 06 report $name: FAIL"
        failed=1
    fi
}

check_report full      1791273600 1791273634
check_report inclusive 1791273610 1791273612
check_report single    1791273634 1791273634
check_report before    1791273500 1791273599
check_report after     1791273635 1791273700
check_report reversed  1791273634 1791273600

exit "$failed"
