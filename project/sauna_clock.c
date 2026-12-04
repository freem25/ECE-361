#include "sauna_clock.h"

/* Calculate the timestamp without signed overflow. */
int sauna_clock_at_tick(time_t start,
                        uint32_t tick,
                        time_t *out)
{
    if (out == NULL) {
        return -1;
    }

    intmax_t seconds = (intmax_t)start;

    if (seconds > INTMAX_MAX - (intmax_t)tick) {
        return -1;
    }

    intmax_t sum = seconds + (intmax_t)tick;
    time_t result = (time_t)sum;

    /* Check that the result fits in time_t. */
    if ((intmax_t)result != sum) {
        return -1;
    }

    *out = result;

    return 0;
}

/* Convert a Unix timestamp to a UTC string. */
int sauna_clock_format(time_t timestamp,
                       char *out,
                       size_t size)
{
    if (out == NULL || size == 0) {
        return -1;
    }

    struct tm *utc = gmtime(&timestamp);

    if (utc == NULL) {
        return -1;
    }

    if (strftime(out, size,
                 "%Y-%m-%d %H:%M:%S", utc) == 0) {
        return -1;
    }

    return 0;
}
