#ifndef HASHING_H
#define HASHING_H

#include "products.h"

/*
 * HASH TABLE MODULE — Fast Product Retrieval by Product ID
 * Implements 4 classic collision resolution strategies:
 * 1. Linear Probing:      h(k, i) = (h1(k) + i) % TABLE_SIZE
 * 2. Quadratic Probing:   h(k, i) = (h1(k) + c1*i + c2*i^2) % TABLE_SIZE (c1=1, c2=1)
 * 3. Double Hashing:      h(k, i) = (h1(k) + i * h2(k)) % TABLE_SIZE
 * 4. Separate Chaining:   Buckets with singly linked lists
 */

#define HASH_TABLE_SIZE 101   /* Prime table size for uniform distribution */
#define HASH_EMPTY      -1
#define HASH_DELETED    -2

/* Primary hash function: h1(key) = key % TABLE_SIZE */
int hash_primary(int key);

/* Secondary hash function for double hashing: h2(key) = 7 - (key % 7) */
int hash_secondary(int key);

/* -----------------------------------------------------------------------
 * 1. LINEAR PROBING
 * --------------------------------------------------------------------- */
typedef struct {
    int keys[HASH_TABLE_SIZE];       /* Product ID */
    int values[HASH_TABLE_SIZE];     /* Index into products array */
    int count;
} HashTableLinear;

void ht_linear_init(HashTableLinear *ht);
int  ht_linear_insert(HashTableLinear *ht, int product_id, int product_index);
int  ht_linear_search(const HashTableLinear *ht, int product_id, int *probes);

/* -----------------------------------------------------------------------
 * 2. QUADRATIC PROBING
 * --------------------------------------------------------------------- */
typedef struct {
    int keys[HASH_TABLE_SIZE];
    int values[HASH_TABLE_SIZE];
    int count;
} HashTableQuadratic;

void ht_quadratic_init(HashTableQuadratic *ht);
int  ht_quadratic_insert(HashTableQuadratic *ht, int product_id, int product_index);
int  ht_quadratic_search(const HashTableQuadratic *ht, int product_id, int *probes);

/* -----------------------------------------------------------------------
 * 3. DOUBLE HASHING
 * --------------------------------------------------------------------- */
typedef struct {
    int keys[HASH_TABLE_SIZE];
    int values[HASH_TABLE_SIZE];
    int count;
} HashTableDouble;

void ht_double_init(HashTableDouble *ht);
int  ht_double_insert(HashTableDouble *ht, int product_id, int product_index);
int  ht_double_search(const HashTableDouble *ht, int product_id, int *probes);

/* -----------------------------------------------------------------------
 * 4. SEPARATE CHAINING
 * --------------------------------------------------------------------- */
typedef struct ChainNode {
    int product_id;
    int product_index;
    struct ChainNode *next;
} ChainNode;

typedef struct {
    ChainNode *buckets[HASH_TABLE_SIZE];
    int count;
} HashTableChaining;

void ht_chaining_init(HashTableChaining *ht);
int  ht_chaining_insert(HashTableChaining *ht, int product_id, int product_index);
int  ht_chaining_search(const HashTableChaining *ht, int product_id, int *probes);
void ht_chaining_free(HashTableChaining *ht);

/* -----------------------------------------------------------------------
 * Demonstration & HTML Visualization Helpers (Used by Algorithm Lab)
 * --------------------------------------------------------------------- */
void hash_build_all(Product *products, int count,
                    HashTableLinear *hl,
                    HashTableQuadratic *hq,
                    HashTableDouble *hd,
                    HashTableChaining *hc);

void html_render_open_address_table(const int *keys, const int *values, int size,
                                    const char *title, int max_display_rows);
void html_render_chaining_table(const HashTableChaining *ht, const char *title,
                                int max_display_rows);

#endif /* HASHING_H */
