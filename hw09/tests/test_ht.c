#include <stdio.h>
#include <stdlib.h>
#include "ht.h"

/* Test creation with zero buckets. */
static int test_zero_buckets(void)
{
    ht_t *t = ht_create(0);
    int passed = (t == NULL);

    ht_destroy(t);

    return passed;
}

/* Test a newly created empty table. */
static int test_empty_table(void)
{
    ht_t *t = ht_create(10);

    if (t == NULL)
        return 0;

    int passed = ht_size(t) == 0 &&
                 ht_count(t, 5) == 0 &&
                 ht_longest_chain(t) == 0;

    ht_destroy(t);

    return passed;
}

/* Add the same key three times. */
static int test_duplicate_key(void)
{
    ht_t *t = ht_create(10);

    if (t == NULL)
        return 0;

    int passed = ht_add(t, 5) == 0 &&
                 ht_add(t, 5) == 0 &&
                 ht_add(t, 5) == 0 &&
                 ht_count(t, 5) == 3 &&
                 ht_size(t) == 1 &&
                 ht_longest_chain(t) == 1;

    ht_destroy(t);

    return passed;
}

/* Test two different keys in the same bucket. */
static int test_collision(void)
{
    ht_t *t = ht_create(10);

    if (t == NULL)
        return 0;

    int passed = ht_add(t, 5) == 0 &&
                 ht_add(t, 15) == 0 &&
                 ht_count(t, 5) == 1 &&
                 ht_count(t, 15) == 1 &&
                 ht_size(t) == 2 &&
                 ht_longest_chain(t) == 2;

    ht_destroy(t);

    return passed;
}

/* Search for a key that was never added. */
static int test_missing_key(void)
{
    ht_t *t = ht_create(10);

    if (t == NULL)
        return 0;

    int passed = ht_add(t, 5) == 0 &&
                 ht_add(t, 15) == 0 &&
                 ht_count(t, 25) == 0;

    ht_destroy(t);

    return passed;
}

/* Add and verify 1000 distinct keys. */
static int test_1000_keys(void)
{
    ht_t *t = ht_create(1000);

    if (t == NULL)
        return 0;

    int passed = 1;

    /* Insert keys 1 through 1000. */
    for (int i = 1; i <= 1000; i++) {
        if (ht_add(t, i) != 0) {
            passed = 0;
            break;
        }
    }

    /* Verify that every key was added once. */
    for (int i = 1; i <= 1000; i++) {
        if (ht_count(t, i) != 1)
            passed = 0;
    }

    if (ht_size(t) != 1000)
        passed = 0;

    ht_destroy(t);

    return passed;
}

/* Verify a longest-chain scenario from Table 2. */
static int test_chain(size_t nbuckets, int step,
                      size_t expected)
{
    ht_t *t = ht_create(nbuckets);

    if (t == NULL)
        return 0;

    int passed = 1;

    /* Insert 1000 keys using the specified step. */
    for (int i = 1; i <= 1000; i++) {
        if (ht_add(t, i * step) != 0) {
            passed = 0;
            break;
        }
    }

    /* Verify all inserted keys. */
    for (int i = 1; i <= 1000; i++) {
        if (ht_count(t, i * step) != 1)
            passed = 0;
    }

    if (ht_size(t) != 1000)
        passed = 0;

    /* Compare actual and expected chain lengths. */
    if (ht_longest_chain(t) != expected)
        passed = 0;

    ht_destroy(t);

    return passed;
}

/* Verify all functions that accept NULL. */
static int test_null_arguments(void)
{
    int passed = ht_add(NULL, 5) == -1 &&
                 ht_count(NULL, 5) == 0 &&
                 ht_size(NULL) == 0 &&
                 ht_longest_chain(NULL) == 0;

    ht_destroy(NULL);

    return passed;
}

/* Create, fill, and destroy a populated table. */
static int test_destroy_full_table(void)
{
    ht_t *t = ht_create(10);

    if (t == NULL)
        return 0;

    for (int i = 1; i <= 1000; i++) {
        if (ht_add(t, i) != 0) {
            ht_destroy(t);
            return 0;
        }
    }

    int passed = ht_size(t) == 1000;

    /* Valgrind will verify proper deallocation. */
    ht_destroy(t);

    return passed;
}

/* Print the result and return the failure count. */
static int report_test(const char *name, int passed)
{
    printf("%s: %s\n", name, passed ? "PASS" : "FAIL");

    return passed ? 0 : 1;
}

int main(void)
{
    int failures = 0;

    failures += report_test("Zero buckets",
                            test_zero_buckets());

    failures += report_test("Empty table",
                            test_empty_table());

    failures += report_test("Duplicate key",
                            test_duplicate_key());

    failures += report_test("Collision handling",
                            test_collision());

    failures += report_test("Missing key",
                            test_missing_key());

    failures += report_test("1000 distinct keys",
                            test_1000_keys());

    /* Table 2, row 1: expected longest chain = 100. */
    failures += report_test("Table 2, row 1",
                            test_chain(10, 1, 100));

    /* Table 2, row 2: expected longest chain = 1. */
    failures += report_test("Table 2, row 2",
                            test_chain(1000, 1, 1));

    /* Table 2, row 3: expected longest chain = 10. */
    failures += report_test("Table 2, row 3",
                            test_chain(1000, 10, 10));

    /* Table 2, row 4: expected longest chain = 1. */
    failures += report_test("Table 2, row 4",
                            test_chain(1009, 10, 1));

    failures += report_test("NULL arguments",
                            test_null_arguments());

    failures += report_test("Destroy full table",
                            test_destroy_full_table());

    printf("\nTests failed: %d\n", failures);

    /* Return a nonzero exit status if any test fails. */
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
