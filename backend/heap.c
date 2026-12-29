/*
 * heap.c — Binary Max-Heap implementation for top-rated product retrieval.
 *
 * A max-heap is a complete binary tree stored as an array where every
 * parent's rating is >= its children's ratings.  The root always holds
 * the index of the highest-rated product.
 *
 * Array layout for node at index i:
 *   Parent : (i - 1) / 2
 *   Left   : 2 * i + 1
 *   Right  : 2 * i + 2
 *
 * All heap operations are O(log n).
 * heap_get_top_n works on a copy so the original data is never mutated.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap.h"

/* ------------------------------------------------------------------ */
/*  Internal helper: swap two array elements                            */
/* ------------------------------------------------------------------ */
static void heap_swap(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

/* ------------------------------------------------------------------ */
/*  Initialisation                                                       */
/* ------------------------------------------------------------------ */

/*
 * heap_init — reset the heap to an empty state.
 */
void heap_init(MaxHeap *h) {
    h->size = 0;
}

/* ------------------------------------------------------------------ */
/*  Heapify Up (Bubble Up)                                               */
/* ------------------------------------------------------------------ */

/*
 * heap_heapify_up — restore the max-heap property after an insertion.
 *
 * A newly inserted element is placed at the end of the array (index i).
 * We compare it with its parent at (i-1)/2.  If the new element has a
 * higher rating than its parent we swap them and continue upward.
 * This runs in O(log n) time.
 */
void heap_heapify_up(MaxHeap *h, Product *products, int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;  /* integer division gives parent index */

        /* If current node's rating exceeds parent's rating, swap and move up */
        if (products[h->indices[i]].rating > products[h->indices[parent]].rating) {
            heap_swap(&h->indices[i], &h->indices[parent]);
            i = parent;  /* continue checking from the new position */
        } else {
            break;  /* heap property satisfied — stop */
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Insertion                                                            */
/* ------------------------------------------------------------------ */

/*
 * heap_insert — add a product index to the heap.
 * The new element is appended at the end, then bubbled up to its
 * correct position to maintain the max-heap invariant.
 */
void heap_insert(MaxHeap *h, Product *products, int product_index) {
    if (h->size >= MAX_HEAP_SIZE) {
        fprintf(stderr, "heap_insert: heap is full (MAX_HEAP_SIZE=%d)\n",
                MAX_HEAP_SIZE);
        return;
    }
    /* Place the new element at the end of the heap */
    h->indices[h->size] = product_index;
    h->size++;

    /* Restore the max-heap property by bubbling up */
    heap_heapify_up(h, products, h->size - 1);
}

/* ------------------------------------------------------------------ */
/*  Heapify Down (Sift Down)                                             */
/* ------------------------------------------------------------------ */

/*
 * heap_heapify_down — restore the max-heap property starting at index i.
 *
 * Used after extracting the root (max element).  We replace the root
 * with the last element and then sift it downward by swapping with the
 * larger of its two children until the heap property holds again.
 * Runs in O(log n).
 */
void heap_heapify_down(MaxHeap *h, Product *products, int i) {
    int size    = h->size;
    int largest = i;         /* assume current node is largest */

    while (1) {
        int left  = 2 * i + 1;  /* left child index */
        int right = 2 * i + 2;  /* right child index */

        /* Check if left child exists and has a higher rating than current largest */
        if (left < size &&
            products[h->indices[left]].rating > products[h->indices[largest]].rating) {
            largest = left;
        }

        /* Check if right child exists and has a higher rating than current largest */
        if (right < size &&
            products[h->indices[right]].rating > products[h->indices[largest]].rating) {
            largest = right;
        }

        if (largest != i) {
            /* Swap the current node with the largest child and continue down */
            heap_swap(&h->indices[i], &h->indices[largest]);
            i = largest;    /* move down to the swapped child's position */
            largest = i;    /* reset largest for next iteration */
        } else {
            break;  /* heap property satisfied — stop sifting */
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Extraction                                                           */
/* ------------------------------------------------------------------ */

/*
 * heap_extract_max — remove and return the index of the highest-rated
 * product (the root of the heap).
 *
 * Steps:
 *  1. Save the root (maximum element).
 *  2. Move the last element to the root position.
 *  3. Shrink the heap by one.
 *  4. Sift the new root down to restore the heap property.
 *  5. Return the saved maximum index.
 *
 * Returns -1 if the heap is empty.
 */
int heap_extract_max(MaxHeap *h, Product *products) {
    if (h->size == 0) {
        return -1;  /* heap is empty */
    }

    int max_index = h->indices[0];  /* root holds the max-rated product index */

    /* Replace root with last element */
    h->indices[0] = h->indices[h->size - 1];
    h->size--;

    /* Restore heap property from the new root downward */
    if (h->size > 0) {
        heap_heapify_down(h, products, 0);
    }

    return max_index;
}

/* ------------------------------------------------------------------ */
/*  Build heap from product array                                        */
/* ------------------------------------------------------------------ */

/*
 * heap_build — populate the heap by inserting all products one by one.
 * This is the straightforward O(n log n) approach; Floyd's algorithm
 * could build in O(n) but is less readable and the data set is small.
 */
void heap_build(MaxHeap *h, Product *products, int count) {
    heap_init(h);
    for (int i = 0; i < count; i++) {
        heap_insert(h, products, i);  /* i is the index into the products array */
    }
}

/* ------------------------------------------------------------------ */
/*  Top-N retrieval                                                      */
/* ------------------------------------------------------------------ */

/*
 * heap_get_top_n — extract the indices of the top-n rated products.
 *
 * We work on a copy of the heap so the caller's original heap (or the
 * products array) is not modified.  We call heap_extract_max n times
 * and collect results into out_indices[].
 *
 * Returns the actual number of indices written (may be < n if the
 * product catalogue has fewer than n items).
 */
int heap_get_top_n(Product *products, int count, int n, int *out_indices) {
    MaxHeap copy;

    /* Build a temporary heap from the full product array */
    heap_build(&copy, products, count);

    int retrieved = 0;
    while (retrieved < n) {
        int idx = heap_extract_max(&copy, products);
        if (idx < 0) break;         /* heap exhausted */
        out_indices[retrieved++] = idx;
    }

    return retrieved;
}
