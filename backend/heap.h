#ifndef HEAP_H
#define HEAP_H

#include "products.h"

/*
 * BINARY MAX HEAP MODULE
 * Purpose: Retrieve top-rated products.
 * Uses a max-heap keyed on product rating.
 * Stores product indices (not copies) in the heap.
 */

#define MAX_HEAP_SIZE 200

typedef struct {
    int indices[MAX_HEAP_SIZE];  /* indices into the products array */
    int size;
} MaxHeap;

/* Initialize an empty heap */
void heap_init(MaxHeap *h);

/* Insert a product index into the heap */
void heap_insert(MaxHeap *h, Product *products, int product_index);

/* Heapify down from position i */
void heap_heapify_down(MaxHeap *h, Product *products, int i);

/* Heapify up from position i */
void heap_heapify_up(MaxHeap *h, Product *products, int i);

/* Extract the maximum-rated product index */
int heap_extract_max(MaxHeap *h, Product *products);

/* Build heap from all products */
void heap_build(MaxHeap *h, Product *products, int count);

/* Get top N rated products (returns actual count retrieved, up to n) */
int heap_get_top_n(Product *products, int count, int n, int *out_indices);

#endif /* HEAP_H */
