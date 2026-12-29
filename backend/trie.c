/*
 * trie.c — Standard Trie implementation for product prefix search
 * C99 standard, modular, fully commented.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "trie.h"

/* -----------------------------------------------------------------------
 * trie_char_index — Convert character to index in [0, TRIE_ALPHABET_SIZE-1].
 * 'a'-'z' -> 0-25
 * '0'-'9' -> 26-35
 * ' '     -> 36
 * '-'     -> 37
 * Returns -1 for non-indexed punctuation.
 * --------------------------------------------------------------------- */
int trie_char_index(char c)
{
    unsigned char uc = (unsigned char)c;
    char lower = (char)tolower(uc);

    if (lower >= 'a' && lower <= 'z') {
        return lower - 'a';
    }
    if (lower >= '0' && lower <= '9') {
        return 26 + (lower - '0');
    }
    if (lower == ' ') {
        return 36;
    }
    if (lower == '-') {
        return 37;
    }
    return -1;
}

/* -----------------------------------------------------------------------
 * trie_new_node — Allocate and zero-initialize a new trie node.
 * --------------------------------------------------------------------- */
TrieNode *trie_new_node(void)
{
    TrieNode *node = (TrieNode *)calloc(1, sizeof(TrieNode));
    if (!node) {
        return NULL;
    }
    node->is_end = 0;
    node->id_count = 0;
    return node;
}

/* -----------------------------------------------------------------------
 * trie_init — Initialize empty trie container.
 * --------------------------------------------------------------------- */
void trie_init(Trie *t)
{
    if (!t) return;
    t->root = trie_new_node();
    t->word_count = 0;
}

/* Internal helper: append an ID to a node if not already present */
static void node_add_id(TrieNode *node, int product_id)
{
    if (!node || node->id_count >= MAX_TRIE_MATCHES) return;
    for (int i = 0; i < node->id_count; i++) {
        if (node->product_ids[i] == product_id) {
            return; /* already present */
        }
    }
    node->product_ids[node->id_count++] = product_id;
}

/* Internal helper: insert a single lowercase word or phrase */
static void trie_insert_string(TrieNode *root, const char *str, int product_id)
{
    if (!root || !str || !*str) return;

    TrieNode *curr = root;
    for (int i = 0; str[i] != '\0'; i++) {
        int idx = trie_char_index(str[i]);
        if (idx < 0) {
            continue; /* Skip unsupported characters */
        }
        if (!curr->children[idx]) {
            curr->children[idx] = trie_new_node();
            if (!curr->children[idx]) return; /* out of memory */
        }
        curr = curr->children[idx];
    }
    curr->is_end = 1;
    node_add_id(curr, product_id);
}

/* -----------------------------------------------------------------------
 * trie_insert — Inserts the entire product name and each significant
 * word inside it so prefix searches match beginning of words.
 * --------------------------------------------------------------------- */
void trie_insert(Trie *t, const char *name, int product_id)
{
    if (!t || !t->root || !name || !*name) return;

    /* Insert full string */
    trie_insert_string(t->root, name, product_id);

    /* Also insert each word starting from space boundary */
    const char *p = name;
    while (*p) {
        if (*p == ' ' || *p == '-') {
            p++;
            while (*p == ' ' || *p == '-') p++;
            if (*p) {
                trie_insert_string(t->root, p, product_id);
            }
        } else {
            p++;
        }
    }
    t->word_count++;
}

/* -----------------------------------------------------------------------
 * trie_collect_ids — DFS traversal gathering product IDs in subtree.
 * --------------------------------------------------------------------- */
void trie_collect_ids(TrieNode *node, int *out_ids, int *count, int max_out)
{
    if (!node || !out_ids || !count || *count >= max_out) return;

    /* Add IDs present at this terminal node */
    for (int i = 0; i < node->id_count && *count < max_out; i++) {
        int candidate = node->product_ids[i];
        /* Check uniqueness in out_ids */
        int exists = 0;
        for (int k = 0; k < *count; k++) {
            if (out_ids[k] == candidate) {
                exists = 1;
                break;
            }
        }
        if (!exists) {
            out_ids[(*count)++] = candidate;
        }
    }

    /* Recurse to all children */
    for (int i = 0; i < TRIE_ALPHABET_SIZE && *count < max_out; i++) {
        if (node->children[i]) {
            trie_collect_ids(node->children[i], out_ids, count, max_out);
        }
    }
}

/* -----------------------------------------------------------------------
 * trie_search_prefix — Find products matching the given prefix.
 * Returns count of matching product IDs placed in out_ids.
 * --------------------------------------------------------------------- */
int trie_search_prefix(Trie *t, const char *prefix, int *out_ids, int max_out)
{
    if (!t || !t->root || !prefix || !out_ids || max_out <= 0) return 0;

    TrieNode *curr = t->root;
    for (int i = 0; prefix[i] != '\0'; i++) {
        int idx = trie_char_index(prefix[i]);
        if (idx < 0) continue;
        if (!curr->children[idx]) {
            return 0; /* Prefix branch does not exist */
        }
        curr = curr->children[idx];
    }

    int count = 0;
    trie_collect_ids(curr, out_ids, &count, max_out);
    return count;
}

/* -----------------------------------------------------------------------
 * trie_build — Construct trie populated with all loaded products.
 * --------------------------------------------------------------------- */
void trie_build(Trie *t, Product *products, int count)
{
    trie_init(t);
    if (!products || count <= 0) return;

    for (int i = 0; i < count; i++) {
        trie_insert(t, products[i].name, products[i].id);
    }
}

/* -----------------------------------------------------------------------
 * Memory deallocation
 * --------------------------------------------------------------------- */
void trie_free_node(TrieNode *node)
{
    if (!node) return;
    for (int i = 0; i < TRIE_ALPHABET_SIZE; i++) {
        if (node->children[i]) {
            trie_free_node(node->children[i]);
        }
    }
    free(node);
}

void trie_free(Trie *t)
{
    if (!t) return;
    if (t->root) {
        trie_free_node(t->root);
        t->root = NULL;
    }
    t->word_count = 0;
}
