#include "ht.h"
#include <stdlib.h>

/* A node representing one distinct key. */
struct node {
    int key;
    size_t count;
    struct node *next;
};

/* Private hash table structure. */
struct ht {
    size_t nbuckets;
    size_t size;
    struct node **buckets;
};

/* Create a new empty hash table. */
ht_t *ht_create(size_t nbuckets)
{
    /* Reject a table with zero buckets. */
    if (nbuckets == 0)
        return NULL;

    /* Allocate memory for the table. */
    ht_t *t = malloc(sizeof(*t));

    if (t == NULL)
        return NULL;

    /* Allocate and initialize the bucket array. */
    t->buckets = calloc(nbuckets, sizeof(*t->buckets));

    /* Free the table if bucket allocation fails. */
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;

    return t;
}

/* Destroy the table and free all allocated memory. */
void ht_destroy(ht_t *t)
{
    if (t == NULL)
        return;

    /* Visit every bucket. */
    for (size_t i = 0; i < t->nbuckets; i++) {
        struct node *current = t->buckets[i];

        /* Free every node in the current chain. */
        while (current != NULL) {
            struct node *next = current->next;
            free(current);
            current = next;
        }
    }

    /* Free the bucket array and table. */
    free(t->buckets);
    free(t);
}

/* Add one occurrence of a key. */
int ht_add(ht_t *t, int key)
{
    if (t == NULL)
        return -1;

    /* Calculate the bucket index. */
    size_t index = (size_t)key % t->nbuckets;

    struct node *current = t->buckets[index];

    /* Search the chain for an existing key. */
    while (current != NULL) {
        if (current->key == key) {
            current->count++;
            return 0;
        }

        current = current->next;
    }

    /* Allocate a new node for a distinct key. */
    struct node *new_node = malloc(sizeof(*new_node));

    if (new_node == NULL)
        return -1;

    new_node->key = key;
    new_node->count = 1;

    /* Insert the new node at the front of the chain. */
    new_node->next = t->buckets[index];
    t->buckets[index] = new_node;

    /* Increase the number of distinct keys. */
    t->size++;

    return 0;
}

/* Return the number of occurrences of a key. */
size_t ht_count(const ht_t *t, int key)
{
    if (t == NULL)
        return 0;

    /* Calculate the bucket index. */
    size_t index = (size_t)key % t->nbuckets;

    const struct node *current = t->buckets[index];

    /* Search for the requested key. */
    while (current != NULL) {
        if (current->key == key)
            return current->count;

        current = current->next;
    }

    /* The key was not found. */
    return 0;
}

/* Return the number of distinct keys. */
size_t ht_size(const ht_t *t)
{
    if (t == NULL)
        return 0;

    return t->size;
}

/* Return the length of the longest chain. */
size_t ht_longest_chain(const ht_t *t)
{
    if (t == NULL)
        return 0;

    size_t longest = 0;

    /* Examine every bucket. */
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t length = 0;

        const struct node *current = t->buckets[i];

        /* Count the nodes in the current chain. */
        while (current != NULL) {
            length++;
            current = current->next;
        }

        /* Update the longest chain if necessary. */
        if (length > longest)
            longest = length;
    }

    return longest;
}
