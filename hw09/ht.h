#ifndef HT_H
#define HT_H

#include <stddef.h>

/* Opaque hash table type. */
typedef struct ht ht_t;

/*
 * Takes the requested number of buckets, nbuckets.
 * Creates an empty hash table with nbuckets buckets.
 * Returns a table pointer on success, or NULL if
 * nbuckets is zero or memory allocation fails.
 * No additional assumptions.
 */
ht_t *ht_create(size_t nbuckets);

/*
 * Takes a valid hash table pointer or NULL.
 * Frees every node, the bucket array, and the table.
 * Returns nothing. NULL does nothing.
 */
void ht_destroy(ht_t *t);

/*
 * Takes a valid table pointer or NULL and an integer key.
 * Assumes key is nonnegative.
 * Adds one occurrence of key to the table.
 * Returns 0 on success or -1 if t is NULL or memory
 * allocation fails. On failure, the table is unchanged.
 */
int ht_add(ht_t *t, int key);

/*
 * Takes a valid table pointer or NULL and an integer key.
 * Assumes key is nonnegative.
 * Returns the number of times key has been added,
 * or 0 if the key is absent or t is NULL.
 */
size_t ht_count(const ht_t *t, int key);

/*
 * Takes a valid table pointer or NULL.
 * Returns the number of distinct keys in the table,
 * or 0 if t is NULL.
 */
size_t ht_size(const ht_t *t);

/*
 * Takes a valid table pointer or NULL.
 * Returns the number of nodes in the longest chain,
 * or 0 if the table is empty or t is NULL.
 */
size_t ht_longest_chain(const ht_t *t);

#endif
