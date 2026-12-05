#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include <time.h>

#include "store.h"

/* Initialize the reporting module. */
void report_init(void);

/*
 * Print all stored readings between t0 and t1,
 * including both endpoints, in chronological order.
 *
 * Print an explanatory message if the window is
 * reversed or contains no readings.
 *
 * Return 0 on success or -1 on failure.
 */
int report_time_window(const store_t *store,
                       time_t t0,
                       time_t t1,
                       FILE *out);

#endif
