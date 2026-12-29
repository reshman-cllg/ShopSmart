#ifndef TRIE_H
#define TRIE_H

#include "products.h"

/*
 * TRIE MODULE
 * Prefix-based product name suggestions for ShopSmart.
 * Maps lower-case characters ('a'-'z', '0'-'9', space, dash) to child nodes.
 * Terminal nodes store list of product IDs matching the prefix path.
 */

#define TRIE_ALPHABET_SIZE 38  /* 0-25: 'a'-'z', 26-35: '0'-'9', 36: ' ', 37: '-' */
#define MAX_TRIE_MATCHES   20

typedef struct TrieNode {
    struct TrieNode *children[TRIE_ALPHABET_SIZE];
    int is_end;                  /* 1 if node marks end of a word or phrase */
    int product_ids[MAX_TRIE_MATCHES]; /* IDs of products associated with this node */
    int id_count;                /* Number of product IDs stored here */
} TrieNode;

typedef struct {
    TrieNode *root;
    int word_count;
} Trie;

/* Map character to trie alphabet index (returns -1 if unsupported) */
int trie_char_index(char c);

/* Allocate and initialize a new trie node */
TrieNode *trie_new_node(void);

/* Initialize an empty trie */
void trie_init(Trie *t);

/* Insert a product name into the trie, tagging terminal node with product_id */
void trie_insert(Trie *t, const char *name, int product_id);

/* Search by prefix: collects unique product IDs under matching prefix branch */
int trie_search_prefix(Trie *t, const char *prefix, int *out_ids, int max_out);

/* Recursive helper to collect all product IDs under a subtree */
void trie_collect_ids(TrieNode *node, int *out_ids, int *count, int max_out);

/* Build trie from an array of products */
void trie_build(Trie *t, Product *products, int count);

/* Free all allocated memory in the trie */
void trie_free_node(TrieNode *node);
void trie_free(Trie *t);

#endif /* TRIE_H */
