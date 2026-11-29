
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct guest {
    struct guest *left;
    struct guest *right;
    unsigned int count;
    char name[];
} guest_t;

/* Validate k without allowing signs, spaces, or integer overflow. */
static int parse_k(const char *text, unsigned int *k)
{
    unsigned int value = 0;
    const unsigned int limit = 2000000000U;

    if (*text == '\0')
        return 0;

    for (; *text != '\0'; ++text) {
        if (*text < '0' || *text > '9')
            return 0;

        unsigned int digit = (unsigned int)(*text - '0');

        if (value > (limit - digit) / 10U)
            return 0;

        value = value * 10U + digit;
    }

    if (value == 0)
        return 0;

    *k = value;
    return 1;
}

/* Return the number of guests in a subtree. */
static unsigned int count(const guest_t *node)
{
    return node ? node->count : 0U;
}

/* Free all nodes in a tree. */
static void free_tree(guest_t *root)
{
    if (root == NULL)
        return;

    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

/* Free a temporary linked list if reading fails. */
static void free_list(guest_t *head)
{
    while (head != NULL) {
        guest_t *next = head->right;
        free(head);
        head = next;
    }
}

/* Convert the linked list into a balanced tree in seating order. */
static guest_t *build_tree(guest_t **next, unsigned int n)
{
    if (n == 0)
        return NULL;

    unsigned int left_n = n / 2U;
    guest_t *left = build_tree(next, left_n);
    guest_t *root = *next;

    *next = root->right;

    root->left = left;
    root->right = build_tree(next, n - left_n - 1U);
    root->count = n;

    return root;
}

/* Detach the first guest in a subtree and update its counts. */
static guest_t *detach_first(guest_t *root, guest_t **first)
{
    if (root->left == NULL) {
        *first = root;
        return root->right;
    }

    root->left = detach_first(root->left, first);
    --root->count;

    return root;
}

/* Remove the guest at a zero-based rank among remaining guests. */
static guest_t *remove_at(guest_t *root, unsigned int rank,
                          guest_t **removed)
{
    unsigned int left_n = count(root->left);

    if (rank < left_n) {
        root->left = remove_at(root->left, rank, removed);
        --root->count;
        return root;
    }

    if (rank > left_n) {
        root->right = remove_at(root->right,
                                rank - left_n - 1U,
                                removed);
        --root->count;
        return root;
    }

    *removed = root;

    if (root->left == NULL)
        return root->right;

    if (root->right == NULL)
        return root->left;

    /* Replace a two-child node with its next guest in seating order. */
    guest_t *successor;
    guest_t *right = detach_first(root->right, &successor);

    successor->left = root->left;
    successor->right = right;
    successor->count = root->count - 1U;

    return successor;
}

int main(int argc, char *argv[])
{
    unsigned int k;

    /* Validate the command-line argument. */
    if (argc != 2 || !parse_k(argv[1], &k)) {
        fputs("usage: ./pie k (k >= 1)\n", stderr);
        return 1;
    }

    guest_t *head = NULL;
    guest_t **tail = &head;
    unsigned int n = 0;
    char line[256];

    /* Read names into a temporary linked list. */
    while (fgets(line, sizeof line, stdin) != NULL) {
        size_t len = strlen(line);

        /* Remove Linux or Windows line endings. */
        if (len > 0 && line[len - 1] == '\n') {
            line[--len] = '\0';

            if (len > 0 && line[len - 1] == '\r')
                line[--len] = '\0';
        }

        /* Skip empty lines. */
        if (len == 0)
            continue;

        /* Allocate the node and its name together. */
        guest_t *node = malloc(sizeof *node + len + 1);

        if (node == NULL) {
            free_list(head);
            fputs("out of memory\n", stderr);
            return 1;
        }

        node->left = NULL;
        node->right = NULL;
        node->count = 1;

        memcpy(node->name, line, len + 1);

        /* Append the guest in seating order. */
        *tail = node;
        tail = &node->right;
        ++n;
    }

    /* Handle input errors. */
    if (ferror(stdin)) {
        free_list(head);
        fputs("input error\n", stderr);
        return 1;
    }

    /* Handle an empty guest list. */
    if (n == 0) {
        puts("no guests: more pie for the cook");
        return 0;
    }

    /* Build the balanced binary tree. */
    guest_t *root = build_tree(&head, n);
    unsigned int rank = 0;

    /* Skip full laps and eliminate guests. */
    while (n > 1) {
        rank = (rank + (k - 1U) % n) % n;

        guest_t *removed;
        root = remove_at(root, rank, &removed);

        printf("couch: %s\n", removed->name);

        free(removed);
        --n;
    }

    /* Announce the winner and release remaining memory. */
    printf("last slice: %s\n", root->name);

    free_tree(root);

    return 0;
}

