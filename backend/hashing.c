/*
 * hashing.c — Hash table implementation demonstrating 4 collision resolution techniques
 * 1. Linear Probing
 * 2. Quadratic Probing
 * 3. Double Hashing
 * 4. Separate Chaining
 * C99 standard, fully commented.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hashing.h"

/* -----------------------------------------------------------------------
 * Hash Functions
 * --------------------------------------------------------------------- */
int hash_primary(int key)
{
    if (key < 0) key = -key;
    return key % HASH_TABLE_SIZE;
}

int hash_secondary(int key)
{
    if (key < 0) key = -key;
    /* Secondary hash function must be relatively prime to table size
       and never evaluate to zero. Using 7 - (key % 7) gives [1..7]. */
    return 7 - (key % 7);
}

/* -----------------------------------------------------------------------
 * 1. LINEAR PROBING
 * --------------------------------------------------------------------- */
void ht_linear_init(HashTableLinear *ht)
{
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->keys[i] = HASH_EMPTY;
        ht->values[i] = -1;
    }
    ht->count = 0;
}

int ht_linear_insert(HashTableLinear *ht, int product_id, int product_index)
{
    if (!ht || ht->count >= HASH_TABLE_SIZE) return 0;

    int home = hash_primary(product_id);
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        int idx = (home + i) % HASH_TABLE_SIZE;
        if (ht->keys[idx] == HASH_EMPTY || ht->keys[idx] == HASH_DELETED) {
            ht->keys[idx] = product_id;
            ht->values[idx] = product_index;
            ht->count++;
            return 1; /* Inserted successfully */
        }
        if (ht->keys[idx] == product_id) {
            ht->values[idx] = product_index; /* Update */
            return 1;
        }
    }
    return 0; /* Table is completely full */
}

int ht_linear_search(const HashTableLinear *ht, int product_id, int *probes)
{
    if (!ht) return -1;
    int p_count = 0;
    int home = hash_primary(product_id);

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        p_count++;
        int idx = (home + i) % HASH_TABLE_SIZE;
        if (ht->keys[idx] == HASH_EMPTY) {
            break; /* Empty slot terminates cluster search */
        }
        if (ht->keys[idx] == product_id) {
            if (probes) *probes = p_count;
            return ht->values[idx];
        }
    }

    if (probes) *probes = p_count;
    return -1;
}

/* -----------------------------------------------------------------------
 * 2. QUADRATIC PROBING: h(k, i) = (h1(k) + i + i^2) % TABLE_SIZE
 * --------------------------------------------------------------------- */
void ht_quadratic_init(HashTableQuadratic *ht)
{
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->keys[i] = HASH_EMPTY;
        ht->values[i] = -1;
    }
    ht->count = 0;
}

int ht_quadratic_insert(HashTableQuadratic *ht, int product_id, int product_index)
{
    if (!ht || ht->count >= HASH_TABLE_SIZE) return 0;

    int home = hash_primary(product_id);
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        int idx = (home + i + i * i) % HASH_TABLE_SIZE;
        if (ht->keys[idx] == HASH_EMPTY || ht->keys[idx] == HASH_DELETED) {
            ht->keys[idx] = product_id;
            ht->values[idx] = product_index;
            ht->count++;
            return 1;
        }
        if (ht->keys[idx] == product_id) {
            ht->values[idx] = product_index;
            return 1;
        }
    }
    return 0;
}

int ht_quadratic_search(const HashTableQuadratic *ht, int product_id, int *probes)
{
    if (!ht) return -1;
    int p_count = 0;
    int home = hash_primary(product_id);

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        p_count++;
        int idx = (home + i + i * i) % HASH_TABLE_SIZE;
        if (ht->keys[idx] == HASH_EMPTY) {
            break;
        }
        if (ht->keys[idx] == product_id) {
            if (probes) *probes = p_count;
            return ht->values[idx];
        }
    }

    if (probes) *probes = p_count;
    return -1;
}

/* -----------------------------------------------------------------------
 * 3. DOUBLE HASHING: h(k, i) = (h1(k) + i * h2(k)) % TABLE_SIZE
 * --------------------------------------------------------------------- */
void ht_double_init(HashTableDouble *ht)
{
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->keys[i] = HASH_EMPTY;
        ht->values[i] = -1;
    }
    ht->count = 0;
}

int ht_double_insert(HashTableDouble *ht, int product_id, int product_index)
{
    if (!ht || ht->count >= HASH_TABLE_SIZE) return 0;

    int h1 = hash_primary(product_id);
    int h2 = hash_secondary(product_id);

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        int idx = (h1 + i * h2) % HASH_TABLE_SIZE;
        if (ht->keys[idx] == HASH_EMPTY || ht->keys[idx] == HASH_DELETED) {
            ht->keys[idx] = product_id;
            ht->values[idx] = product_index;
            ht->count++;
            return 1;
        }
        if (ht->keys[idx] == product_id) {
            ht->values[idx] = product_index;
            return 1;
        }
    }
    return 0;
}

int ht_double_search(const HashTableDouble *ht, int product_id, int *probes)
{
    if (!ht) return -1;
    int p_count = 0;
    int h1 = hash_primary(product_id);
    int h2 = hash_secondary(product_id);

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        p_count++;
        int idx = (h1 + i * h2) % HASH_TABLE_SIZE;
        if (ht->keys[idx] == HASH_EMPTY) {
            break;
        }
        if (ht->keys[idx] == product_id) {
            if (probes) *probes = p_count;
            return ht->values[idx];
        }
    }

    if (probes) *probes = p_count;
    return -1;
}

/* -----------------------------------------------------------------------
 * 4. SEPARATE CHAINING
 * --------------------------------------------------------------------- */
void ht_chaining_init(HashTableChaining *ht)
{
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
}

int ht_chaining_insert(HashTableChaining *ht, int product_id, int product_index)
{
    if (!ht) return 0;
    int home = hash_primary(product_id);

    /* Check if already present */
    ChainNode *curr = ht->buckets[home];
    while (curr) {
        if (curr->product_id == product_id) {
            curr->product_index = product_index;
            return 1;
        }
        curr = curr->next;
    }

    /* Prepend new node */
    ChainNode *node = (ChainNode *)malloc(sizeof(ChainNode));
    if (!node) return 0;
    node->product_id = product_id;
    node->product_index = product_index;
    node->next = ht->buckets[home];
    ht->buckets[home] = node;
    ht->count++;
    return 1;
}

int ht_chaining_search(const HashTableChaining *ht, int product_id, int *probes)
{
    if (!ht) return -1;
    int p_count = 0;
    int home = hash_primary(product_id);

    ChainNode *curr = ht->buckets[home];
    while (curr) {
        p_count++;
        if (curr->product_id == product_id) {
            if (probes) *probes = p_count;
            return curr->product_index;
        }
        curr = curr->next;
    }

    if (probes) *probes = p_count;
    return -1;
}

void ht_chaining_free(HashTableChaining *ht)
{
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ChainNode *curr = ht->buckets[i];
        while (curr) {
            ChainNode *next = curr->next;
            free(curr);
            curr = next;
        }
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
}

/* -----------------------------------------------------------------------
 * Combined Build for all 4 structures
 * --------------------------------------------------------------------- */
void hash_build_all(Product *products, int count,
                    HashTableLinear *hl,
                    HashTableQuadratic *hq,
                    HashTableDouble *hd,
                    HashTableChaining *hc)
{
    if (hl) ht_linear_init(hl);
    if (hq) ht_quadratic_init(hq);
    if (hd) ht_double_init(hd);
    if (hc) ht_chaining_init(hc);

    if (!products || count <= 0) return;

    for (int i = 0; i < count; i++) {
        if (hl) ht_linear_insert(hl, products[i].id, i);
        if (hq) ht_quadratic_insert(hq, products[i].id, i);
        if (hd) ht_double_insert(hd, products[i].id, i);
        if (hc) ht_chaining_insert(hc, products[i].id, i);
    }
}

/* -----------------------------------------------------------------------
 * HTML Visualization for Algorithm Lab (CGI stdout output)
 * --------------------------------------------------------------------- */
void html_render_open_address_table(const int *keys, const int *values, int size,
                                    const char *title, int max_display_rows)
{
    printf("<div class=\"table-responsive mb-4\">\n");
    printf("  <h4>%s (Size %d)</h4>\n", title, size);
    printf("  <table class=\"table-custom\">\n");
    printf("    <thead><tr><th>Slot</th><th>Product ID</th><th>Index</th><th>Status</th></tr></thead>\n");
    printf("    <tbody>\n");

    int shown = 0;
    for (int i = 0; i < size; i++) {
        if (keys[i] != HASH_EMPTY) {
            printf("      <tr><td><code>%d</code></td><td><strong>#%d</strong></td><td>%d</td><td><span class=\"badge badge-success\">Occupied</span></td></tr>\n",
                   i, keys[i], values[i]);
            shown++;
            if (max_display_rows > 0 && shown >= max_display_rows) {
                printf("      <tr><td colspan=\"4\" class=\"text-muted\"><em>... additional occupied slots not shown ...</em></td></tr>\n");
                break;
            }
        }
    }
    if (shown == 0) {
        printf("      <tr><td colspan=\"4\" class=\"text-muted\">Table is currently empty</td></tr>\n");
    }

    printf("    </tbody>\n");
    printf("  </table>\n");
    printf("</div>\n");
}

void html_render_chaining_table(const HashTableChaining *ht, const char *title,
                                int max_display_rows)
{
    if (!ht) return;
    printf("<div class=\"table-responsive mb-4\">\n");
    printf("  <h4>%s (Buckets %d)</h4>\n", title, HASH_TABLE_SIZE);
    printf("  <table class=\"table-custom\">\n");
    printf("    <thead><tr><th>Bucket</th><th>Chain of Product IDs</th><th>Chain Depth</th></tr></thead>\n");
    printf("    <tbody>\n");

    int shown = 0;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (ht->buckets[i]) {
            int depth = 0;
            printf("      <tr><td><code>[%d]</code></td><td>", i);
            ChainNode *c = ht->buckets[i];
            while (c) {
                printf("<span class=\"badge badge-info\">#%d</span>%s",
                       c->product_id, c->next ? " &rarr; " : "");
                depth++;
                c = c->next;
            }
            printf("</td><td>%d</td></tr>\n", depth);
            shown++;
            if (max_display_rows > 0 && shown >= max_display_rows) {
                printf("      <tr><td colspan=\"3\" class=\"text-muted\"><em>... additional buckets not shown ...</em></td></tr>\n");
                break;
            }
        }
    }
    if (shown == 0) {
        printf("      <tr><td colspan=\"3\" class=\"text-muted\">No buckets occupied</td></tr>\n");
    }

    printf("    </tbody>\n");
    printf("  </table>\n");
    printf("</div>\n");
}
