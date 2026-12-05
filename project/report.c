#include "report.h"
#include "fsm.h"
#include "sauna_clock.h"

#include <stdint.h>
#include <stdlib.h>

/* Temporary information used during BST traversal. */
struct report_context {
    record_t *records;
    size_t count;
    size_t capacity;
    time_t t0;
    time_t t1;
    int failed;
};

/* No persistent reporting state is required. */
void report_init(void)
{
}

/* Collect records inside the inclusive time window. */
static void collect_record(const record_t *record,
                           void *context)
{
    struct report_context *data = context;

    if (data->failed) {
        return;
    }

    time_t timestamp = record->reading.timestamp;

    if (timestamp >= data->t0 &&
        timestamp <= data->t1) {

        if (data->count >= data->capacity) {
            data->failed = 1;
            return;
        }

        data->records[data->count] = *record;
        data->count++;
    }
}

/* Compare two records by timestamp rather than humidity. */
static int compare_timestamps(const void *a,
                              const void *b)
{
    const record_t *first = a;
    const record_t *second = b;

    time_t t1 = first->reading.timestamp;
    time_t t2 = second->reading.timestamp;

    return (t1 > t2) - (t1 < t2);
}

/* Generate the Q1 time-window report. */
int report_time_window(const store_t *store,
                       time_t t0,
                       time_t t1,
                       FILE *out)
{
    if (store == NULL || out == NULL) {
        return -1;
    }

    /* Handle a reversed time window. */
    if (t0 > t1) {
        return fprintf(out,
            "No readings: invalid time window (t0 > t1).\n")
            < 0 ? -1 : 0;
    }

    int total = store_count(store);

    /* Handle an empty store. */
    if (total == 0) {
        return fprintf(out,
            "No readings in time window.\n") < 0 ? -1 : 0;
    }

    /* Prevent overflow when calculating allocation size. */
    if (total < 0 ||
        (size_t)total > SIZE_MAX / sizeof(record_t)) {
        return -1;
    }

    /* Allocate temporary space for matching records. */
    record_t *records =
        malloc((size_t)total * sizeof(*records));

    if (records == NULL) {
        return -1;
    }

    struct report_context data = {
        .records = records,
        .count = 0,
        .capacity = (size_t)total,
        .t0 = t0,
        .t1 = t1,
        .failed = 0
    };

    /* Access the BST through its public interface. */
    store_inorder(store, collect_record, &data);

    if (data.failed) {
        free(records);
        return -1;
    }

    /* No stored readings fall inside the window. */
    if (data.count == 0) {
        free(records);

        return fprintf(out,
            "No readings in time window.\n") < 0 ? -1 : 0;
    }

    /* Convert humidity order into chronological order. */
    qsort(records,
          data.count,
          sizeof(*records),
          compare_timestamps);

    /* Print the matching records in timestamp order. */
    for (size_t i = 0; i < data.count; i++) {

        const record_t *record = &records[i];
        char timestamp[32];

        if (sauna_clock_format(
                record->reading.timestamp,
                timestamp,
                sizeof(timestamp)) != 0) {

            free(records);
            return -1;
        }

        if (fprintf(out,
                    "%s state=%s temp=%.1f rh=%.1f\n",
                    timestamp,
                    fsm_state_name(
                        (fsm_state_t)record->state),
                    record->reading.temperature,
                    record->reading.humidity) < 0) {

            free(records);
            return -1;
        }
    }

    /* Release the temporary report array. */
    free(records);

    return 0;
}
