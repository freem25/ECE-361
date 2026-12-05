#include "aux.h"
#include "sensor.h"
#include "scenario.h"
#include "sauna_clock.h"
#include "iom361_r4.h"

#include <math.h>
#include <stdio.h>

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

/* Verify a reading against independently specified values. */
static int matches(const reading_t *reading,
                   uint32_t tick,
                   float temperature,
                   float humidity)
{
    return reading->timestamp == (time_t)1791273600 + tick &&
           fabsf(reading->temperature - temperature) < 0.01f &&
           fabsf(reading->humidity - humidity) < 0.01f;
}

/* Verify the expected contents of every retained reading. */
static int check_retained_readings(const aux_t *buffer)
{
    for (size_t i = 0; i < 30; i++) {
        uint32_t tick = 34 - (uint32_t)i;

        float temperature;
        float humidity;

        if (tick == 34) {
            temperature = 80.0f;
            humidity = 24.0f;
        } else if (tick >= 30) {
            temperature = 77.5f;
            humidity = 23.0f;
        } else if (tick >= 12) {
            temperature = 79.0f;
            humidity = 22.0f;
        } else if (tick >= 10) {
            temperature = 80.0f;
            humidity = 21.0f;
        } else if (tick >= 6) {
            temperature = 78.0f;
            humidity = 20.0f;
        } else {
            temperature = 77.9f;
            humidity = 20.0f;
        }

        reading_t reading;

        if (aux_get_newest(buffer, i, &reading) != 0 ||
            !matches(&reading, tick, temperature, humidity)) {
            return 0;
        }
    }

    return 1;
}

int main(void)
{
    scenario_t scenario;
    int rc;

    /* Load the actual wrap-around scenario. */
    if (scenario_load("scenarios/02_wraparound.txt",
                      &scenario) != 0 ||
        scenario.count == 0 ||
        scenario.start != (time_t)1791273600 ||
        scenario.lines[0].tick != 0 ||
        scenario.lines[scenario.count - 1].tick != 34) {
        fprintf(stderr, "FAIL: Load wrap-around scenario\n");
        return 1;
    }

    /* Initialize the simulated hardware. */
    uint32_t *base = iom361_initialize(3, 3, &rc);

    if (base == NULL || rc != 0) {
        fprintf(stderr, "FAIL: Hardware initialization\n");
        return 1;
    }

    iom361_set_display(false);
    sensor_init();

    /* Create the circular buffer. */
    aux_t *buffer = aux_create();

    if (buffer == NULL) {
        fprintf(stderr, "FAIL: Create circular buffer\n");
        return 1;
    }

    int replay_ok = 1;

    /* Replay all 35 ticks and update the buffer. */
    for (uint32_t tick = 0; tick <= 34; tick++) {
        const scenario_line_t *line =
            scenario_at_tick(&scenario, tick);

        time_t timestamp;
        reading_t reading;

        if (line == NULL ||
            sauna_clock_at_tick(scenario.start,
                                tick, &timestamp) != 0) {
            replay_ok = 0;
            break;
        }

        _iom361_set_sensor1(line->temp_c, line->rh_pct);
        _iom361_set_switches(line->switches);

        if (sensor_read(base, timestamp, &reading) != 0 ||
            aux_add(buffer, &reading) != 0) {
            replay_ok = 0;
            break;
        }

        /* Verify buffer growth after every insertion. */
        size_t expected_count = tick < 30 ? tick + 1 : 30;

        if (aux_count(buffer) != expected_count ||
            aux_is_full(buffer) != (tick >= 29)) {
            replay_ok = 0;
            break;
        }
    }

    check("Replay 35 readings with correct buffer growth",
          replay_ok);

    check("Buffer is full with exactly 30 readings",
          aux_count(buffer) == 30 && aux_is_full(buffer));

    reading_t newest;
    reading_t oldest;
    reading_t invalid;

    check("Newest retained reading is tick 34",
          aux_get_newest(buffer, 0, &newest) == 0 &&
          matches(&newest, 34, 80.0f, 24.0f));

    check("Oldest retained reading is tick 5",
          aux_get_newest(buffer, 29, &oldest) == 0 &&
          matches(&oldest, 5, 77.9f, 20.0f));

    check("All 30 retained readings are correct",
          check_retained_readings(buffer));

    check("Reading outside buffer capacity is rejected",
          aux_get_newest(buffer, 30, &invalid) != 0);

    aux_destroy(buffer);

    printf("\nTests passed: %d\n", passed);
    printf("Tests failed: %d\n", failed);

    return failed == 0 ? 0 : 1;
}
