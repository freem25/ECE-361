#include "report.h"
#include "fsm.h"

#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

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

/* Generate a report and compare its exact output. */
static int matches(const store_t *store,
                   time_t t0,
                   time_t t1,
                   const char *expected)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 0;
    }

    char actual[1024];

    int result = 0;

    if (report_time_window(store, t0, t1, file) == 0 &&
        fflush(file) == 0 &&
        fseek(file, 0, SEEK_SET) == 0) {

        size_t length = fread(
            actual, 1, sizeof(actual) - 1, file);

        actual[length] = '\0';

        result = fgetc(file) == EOF &&
                 !ferror(file) &&
                 strcmp(actual, expected) == 0;

        if (!result) {
            printf("Expected:\n%s", expected);
            printf("Actual:\n%s", actual);
        }
    }

    fclose(file);

    return result;
}

int main(void)
{
    time_t start = 1791273600;

    store_t *store = store_create();

    if (store == NULL) {
        return 1;
    }

    /* Insert records deliberately out of time order. */
    record_t records[] = {
        {
            .reading = {
                .timestamp = start + 3,
                .temperature = 79.0f,
                .humidity = 45.7f
            },
            .state = FSM_SESSION,
            .status = 0x43
        },
        {
            .reading = {
                .timestamp = start,
                .temperature = 23.5f,
                .humidity = 45.2f
            },
            .state = FSM_OFF,
            .status = 0x00
        },
        {
            .reading = {
                .timestamp = start + 4,
                .temperature = 77.0f,
                .humidity = 10.0f
            },
            .state = FSM_COOLDOWN,
            .status = 0x14
        },
        {
            .reading = {
                .timestamp = start + 1,
                .temperature = 78.0f,
                .humidity = 30.0f
            },
            .state = FSM_READY,
            .status = 0x2A
        }
    };

    /* Test 1: Empty store. */
    check("Report from an empty store",
          matches(store, start, start + 4,
                  "No readings in time window.\n"));

    for (size_t i = 0;
         i < sizeof(records) / sizeof(records[0]);
         i++) {

        if (store_insert(store, &records[i]) != 0) {
            fprintf(stderr, "Test setup failed\n");
            store_destroy(store);
            return 1;
        }
    }

    /* Test 2: All records in chronological order. */
    check("Report records in chronological order",
          matches(store, start, start + 4,
              "2026-10-06 08:00:00 state=OFF temp=23.5 rh=45.2\n"
              "2026-10-06 08:00:01 state=READY temp=78.0 rh=30.0\n"
              "2026-10-06 08:00:03 state=SESSION temp=79.0 rh=45.7\n"
              "2026-10-06 08:00:04 state=COOLDOWN temp=77.0 rh=10.0\n"));

    /* Test 3: Include both exact endpoints. */
    check("Report includes both endpoints",
          matches(store, start + 1, start + 3,
              "2026-10-06 08:00:01 state=READY temp=78.0 rh=30.0\n"
              "2026-10-06 08:00:03 state=SESSION temp=79.0 rh=45.7\n"));

    /* Test 4: A window containing one timestamp. */
    check("Report with identical endpoints",
          matches(store, start + 3, start + 3,
              "2026-10-06 08:00:03 state=SESSION temp=79.0 rh=45.7\n"));

    /* Test 5: No readings inside the selected window. */
    check("Report with an empty time window",
          matches(store, start + 2, start + 2,
                  "No readings in time window.\n"));

    /* Test 6: Window before the first reading. */
    check("Report before the first reading",
          matches(store, start - 20, start - 1,
                  "No readings in time window.\n"));

    /* Test 7: Reversed time window. */
    check("Report with reversed timestamps",
          matches(store, start + 4, start,
              "No readings: invalid time window (t0 > t1).\n"));

    store_destroy(store);

    printf("\nTests passed: %d\n", passed);
    printf("Tests failed: %d\n", failed);

    return failed == 0 ? 0 : 1;
}
