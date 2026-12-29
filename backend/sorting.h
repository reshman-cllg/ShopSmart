#ifndef SORTING_H
#define SORTING_H

#include "products.h"

/*
 * SORTING ALGORITHMS MODULE
 * Implements: Merge Sort (by price), Quick Sort (by rating), Radix Sort (by ID)
 *
 * Design note — INDEX-BASED SORTING:
 *   All sort functions operate on an INTEGER INDEX ARRAY rather than on the
 *   Product structs directly. This avoids expensive struct copying and lets
 *   the caller maintain multiple sort orders simultaneously.
 *
 *   Usage pattern:
 *     int indices[MAX_PRODUCTS];
 *     init_indices(indices, count);               // fill 0,1,2,...,count-1
 *     merge_sort_by_price(products, indices, 0, count-1, 1);
 *     // products[indices[0]] is now the cheapest product
 *
 * NOTE on Radix Sort: requires non-negative product IDs. All IDs in this
 * system are 1-based positive integers, so this is always satisfied.
 *
 * Compile with: gcc -std=c99 (no extra flags needed for this module)
 */

/* -------------------------------------------------------------------------
 * Merge Sort — sort by price (ascending or descending)
 * ------------------------------------------------------------------------- */

/*
 * merge_sort_by_price:
 *   Recursively sort indices[left..right] so that
 *     products[indices[i]].price  is non-decreasing (ascending=1)
 *     or non-increasing (ascending=0).
 *
 *   products  : the full product array (read-only during sort)
 *   indices   : index array to sort (modified in place)
 *   left      : leftmost index of the subarray (inclusive)
 *   right     : rightmost index of the subarray (inclusive)
 *   ascending : 1 → cheapest first, 0 → most expensive first
 */
void merge_sort_by_price(Product *products, int *indices, int left, int right, int ascending);

/*
 * merge_by_price:
 *   Merge two sorted sub-arrays indices[left..mid] and indices[mid+1..right]
 *   into one sorted sub-array in-place. Uses malloc for temporary storage.
 */
void merge_by_price(Product *products, int *indices, int left, int mid, int right, int ascending);

/* -------------------------------------------------------------------------
 * Quick Sort — sort by rating (ascending or descending)
 * ------------------------------------------------------------------------- */

/*
 * quick_sort_by_rating:
 *   In-place Quick Sort on indices[low..high] ordered by
 *     products[indices[i]].rating.
 *
 *   descending : 1 → highest-rated first, 0 → lowest-rated first
 */
void quick_sort_by_rating(Product *products, int *indices, int low, int high, int descending);

/*
 * partition_by_rating:
 *   Lomuto partition scheme using indices[high] as pivot.
 *   Returns the final position of the pivot after partitioning.
 */
int partition_by_rating(Product *products, int *indices, int low, int high, int descending);

/* -------------------------------------------------------------------------
 * Radix Sort — sort by product ID (always ascending)
 * ------------------------------------------------------------------------- */

/*
 * radix_sort_by_id:
 *   LSD (Least Significant Digit) Radix Sort, base 10.
 *   Sorts the indices array so that products[indices[i]].id is ascending.
 *
 *   Requires product IDs to be non-negative integers.
 */
void radix_sort_by_id(Product *products, int *indices, int count);

/*
 * counting_sort_for_radix:
 *   Stable counting sort on the digit at position exp (1, 10, 100, …).
 *   Called once per digit position by radix_sort_by_id.
 */
void counting_sort_for_radix(Product *products, int *indices, int count, int exp);

/* -------------------------------------------------------------------------
 * Utility helpers
 * ------------------------------------------------------------------------- */

/*
 * init_indices:
 *   Fill indices[0..count-1] with 0, 1, 2, …, count-1.
 *   Must be called before any sort to establish the identity permutation.
 */
void init_indices(int *indices, int count);

/*
 * swap_int:
 *   Swap the values pointed to by a and b.
 */
void swap_int(int *a, int *b);

#endif /* SORTING_H */
