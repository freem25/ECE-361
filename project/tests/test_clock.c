#include "sauna_clock.h"

#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

/* Display and count individual test results. */
static void check(const char *name, int condition)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}

/* Calculate and format a timestamp, then compare it
   with the expected UTC date and time. */
static int matches(time_t start,
                   uint32_t tick,
                   const char *expected)
{
    time_t timestamp;
    char actual[32];

    if (sauna_clock_at_tick(start, tick,
                            &timestamp) != 0) {
        return 0;
    }

    if (sauna_clock_format(timestamp, actual,
                           sizeof(actual)) != 0) {
        return 0;
    }

    return strcmp(actual, expected) == 0;
}

int main(void)
{
    /* Required test 1: Starting timestamp. */
    check("Clock prints start time correctly",
          matches(1791273600, 0,
                  "2026-10-06 08:00:00"));

    /* Required test 2: Advance 59 seconds. */
    check("Clock advances 59 seconds",
          matches(1791273600, 59,
                  "2026-10-06 08:00:59"));

    /* Required test 3: Midnight rollover. */
    check("Clock crosses midnight",
          matches(1791331199, 1,
                  "2026-10-07 00:00:00"));

    /* Required test 4: Non-leap-year rollover. */
    check("February 28 rolls into March 1",
          matches(1803859199, 1,
                  "2027-03-01 00:00:00"));

    printf("\nTests passed: %d\n", passed);
    printf("Tests failed: %d\n", failed);

    return failed == 0 ? 0 : 1;
}
