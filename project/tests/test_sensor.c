#include "sensor.h"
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

/* Set simulated conditions and verify the reading. */
static int test_reading(uint32_t *base,
                        float temperature,
                        float humidity,
                        time_t timestamp)
{
    reading_t reading = {0};

    /* Set the simulated sensor conditions. */
    _iom361_set_sensor1(temperature, humidity);

    /* Read through the actual sensor module. */
    if (sensor_read(base, timestamp, &reading) != 0) {
        return 0;
    }

    /* Verify temperature, humidity and timestamp. */
    return fabsf(reading.temperature - temperature) < 0.01f &&
           fabsf(reading.humidity - humidity) < 0.01f &&
           reading.timestamp == timestamp;
}

int main(void)
{
    int rc;

    /* Initialize the hardware simulator once. */
    uint32_t *base = iom361_initialize(3, 3, &rc);

    if (base == NULL || rc != 0) {
        fprintf(stderr, "Hardware initialization failed\n");
        return 1;
    }

    iom361_set_display(false);
    sensor_init();

    time_t timestamp = 1791273600;

    /* Required temperature conversion tests. */
    check("Sensor conversion at 0 C",
          test_reading(base, 0.0f, 15.0f, timestamp));

    check("Sensor conversion at 100 C",
          test_reading(base, 100.0f, 50.0f, timestamp + 1));

    /* Sauna operating thresholds. */
    check("READY threshold at 78 C",
          test_reading(base, 78.0f, 40.0f, timestamp + 2));

    check("Heater-off threshold at 80 C",
          test_reading(base, 80.0f, 30.0f, timestamp + 3));

    check("Cooldown threshold at 40 C",
          test_reading(base, 40.0f, 29.9f, timestamp + 4));

    /* Verify decimal rounding. */
    check("Temperature and humidity decimal rounding",
          test_reading(base, 77.9f, 40.1f, timestamp + 5));

    printf("\nTests passed: %d\n", passed);
    printf("Tests failed: %d\n", failed);

    return failed == 0 ? 0 : 1;
}
