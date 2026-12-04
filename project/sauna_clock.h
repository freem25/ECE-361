#ifndef SAUNA_CLOCK_H
#define SAUNA_CLOCK_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* Calculate the timestamp at a given tick.
   Return 0 on success or -1 on failure. */
int sauna_clock_at_tick(time_t start,
                        uint32_t tick,
                        time_t *out);

/* Format a timestamp as a UTC date and time.
   Return 0 on success or -1 on failure. */
int sauna_clock_format(time_t timestamp,
                       char *out,
                       size_t size);

#endif
