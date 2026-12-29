/*
 * sorting.c — Sorting Algorithms for ShopSmart
 *
 * Implements:
 *   - Merge Sort  : sort products by price  (ascending or descending)
 *   - Quick Sort  : sort products by rating (ascending or descending)
 *   - Radix Sort  : sort products by ID     (always ascending)
 *
 * All three algorithms sort an INTEGER INDEX ARRAY.  The Product structs
 * are never moved; only their array indices are reordered.  This avoids
 * expensive struct copying and allows multiple independent orderings.
 *
 * Usage example:
 *   int indices[MAX_PRODUCTS];
 *   init_indices(indices, count);
 *   merge_sort_by_price(products, indices, 0, count - 1, 1);  // cheapest first
 *   // products[indices[0]] is now the cheapest product
 *
 * Compile: gcc -std=c99 sorting.c -o ...
 *   (no -lm needed for this translation unit)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sorting.h"

/* =========================================================================
 * UTILITY HELPERS
 * ========================================================================= */

/*
 * init_indices:
 *   Fill indices[0..count-1] with the identity permutation 0, 1, 2, …
 *   Must be called before any sort so that every product is initially included.
 */
void init_indices(int *indices, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        indices[i] = i;
    }
}

/*
 * swap_int:
 *   Swap the two integers pointed to by a and b using a temporary variable.
 */
void swap_int(int *a, int *b)
{
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

/* =========================================================================
 * MERGE SORT — sort by price
 * ========================================================================= */

/*
 * merge_by_price:
 *   Merge two adjacent sorted sub-arrays of the index array into one sorted
 *   sub-array in-place.
 *
 *   Sub-arrays:  indices[left..mid]  and  indices[mid+1..right]
 *   Both are already sorted by products[index].price according to the
 *   requested order.
 *
 *   Temporary storage:
 *     Two heap-allocated arrays L and R hold copies of the two halves.
 *     They are freed before the function returns.
 *
 *   ascending = 1 → merge so that price increases left-to-right.
 *   ascending = 0 → merge so that price decreases left-to-right.
 */
void merge_by_price(Product *products, int *indices,
                    int left, int mid, int right, int ascending)
{
    int n1 = mid - left + 1;    /* size of left half  */
    int n2 = right - mid;       /* size of right half */

    /* Allocate temporary arrays for the two halves */
    int *L = (int *)malloc(n1 * sizeof(int));
    int *R = (int *)malloc(n2 * sizeof(int));

    if (!L || !R) {
        /* Memory allocation failed — release whatever was allocated and abort */
        free(L);
        free(R);
        return;
    }

    /* Copy data into temporary arrays */
    int i;
    for (i = 0; i < n1; i++) L[i] = indices[left + i];

    int j;
    for (j = 0; j < n2; j++) R[j] = indices[mid + 1 + j];

    /* ----- Merge phase ----- */
    i = 0;          /* pointer into L */
    j = 0;          /* pointer into R */
    int k = left;   /* pointer into indices (output position) */

    while (i < n1 && j < n2) {
        /*
         * Comparison:
         *   ascending  → pick the element with the LOWER  price first
         *   descending → pick the element with the HIGHER price first
         */
        int take_left = ascending
            ? (products[L[i]].price <= products[R[j]].price)
            : (products[L[i]].price >= products[R[j]].price);

        if (take_left) {
            indices[k++] = L[i++];
        } else {
            indices[k++] = R[j++];
        }
    }

    /* Flush any remaining elements from the left half */
    while (i < n1) indices[k++] = L[i++];

    /* Flush any remaining elements from the right half */
    while (j < n2) indices[k++] = R[j++];

    /* Release temporary storage */
    free(L);
    free(R);
}

/*
 * merge_sort_by_price:
 *   Recursively sort indices[left..right] by products[index].price.
 *
 *   Algorithm:
 *     1. Base case: a sub-array of length 0 or 1 is already sorted.
 *     2. Find the midpoint and recursively sort both halves.
 *     3. Merge the two sorted halves with merge_by_price().
 *
 *   Time complexity : O(n log n) — always.
 *   Space complexity: O(n) extra (temporary arrays inside merge_by_price).
 *   Stable         : yes — equal prices preserve original order.
 */
void merge_sort_by_price(Product *products, int *indices,
                         int left, int right, int ascending)
{
    /* Base case: nothing to sort */
    if (left >= right) return;

    /* Compute the midpoint without integer overflow */
    int mid = left + (right - left) / 2;

    /* Recursively sort left half */
    merge_sort_by_price(products, indices, left, mid, ascending);

    /* Recursively sort right half */
    merge_sort_by_price(products, indices, mid + 1, right, ascending);

    /* Merge the two sorted halves */
    merge_by_price(products, indices, left, mid, right, ascending);
}

/* =========================================================================
 * QUICK SORT — sort by rating
 * ========================================================================= */

/*
 * partition_by_rating:
 *   Lomuto partition scheme for Quick Sort.
 *
 *   Pivot: products[indices[high]].rating  (last element of sub-array).
 *
 *   After partitioning:
 *     - All elements left  of the pivot satisfy the ordering condition.
 *     - All elements right of the pivot violate or equal the ordering condition.
 *     - The pivot is in its final sorted position.
 *
 *   descending = 1 → higher ratings come first (pivot acts as upper boundary).
 *   descending = 0 → lower  ratings come first (pivot acts as lower boundary).
 *
 *   Returns: the final index of the pivot element.
 */
int partition_by_rating(Product *products, int *indices,
                        int low, int high, int descending)
{
    float pivot_rating = products[indices[high]].rating;

    /*
     * i tracks the boundary: everything in indices[low..i] satisfies the
     * ordering condition; everything in indices[i+1..j-1] violates it.
     */
    int i = low - 1;

    int j;
    for (j = low; j < high; j++) {
        /*
         * Decide whether indices[j] belongs on the "good" side of the pivot.
         *   descending : index goes left if its rating >= pivot (larger first)
         *   ascending  : index goes left if its rating <= pivot (smaller first)
         */
        int move_left = descending
            ? (products[indices[j]].rating >= pivot_rating)
            : (products[indices[j]].rating <= pivot_rating);

        if (move_left) {
            i++;
            swap_int(&indices[i], &indices[j]);
        }
    }

    /* Place the pivot in its correct sorted position */
    swap_int(&indices[i + 1], &indices[high]);
    return i + 1;
}

/*
 * quick_sort_by_rating:
 *   In-place Quick Sort on indices[low..high] by products[index].rating.
 *
 *   Algorithm:
 *     1. Base case: sub-array of length 0 or 1 is already sorted.
 *     2. Partition the sub-array around a pivot, placing it in final position.
 *     3. Recursively sort the left and right partitions.
 *
 *   Time complexity : O(n log n) average, O(n²) worst case.
 *   Space complexity: O(log n) stack frames on average (in-place).
 *   Stable         : no — equal ratings may change relative order.
 */
void quick_sort_by_rating(Product *products, int *indices,
                          int low, int high, int descending)
{
    /* Base case */
    if (low >= high) return;

    /* Partition and get the pivot's final position */
    int pivot_pos = partition_by_rating(products, indices, low, high, descending);

    /* Recursively sort the partition to the LEFT of the pivot */
    quick_sort_by_rating(products, indices, low, pivot_pos - 1, descending);

    /* Recursively sort the partition to the RIGHT of the pivot */
    quick_sort_by_rating(products, indices, pivot_pos + 1, high, descending);
}

/* =========================================================================
 * RADIX SORT — sort by product ID (LSD, base 10)
 * ========================================================================= */

/*
 * counting_sort_for_radix:
 *   Stable counting sort on the digit at decimal position exp
 *   (exp = 1 for units, 10 for tens, 100 for hundreds, …).
 *
 *   This is called once per digit position by radix_sort_by_id.
 *
 *   Algorithm:
 *     1. Count the frequency of each digit (0–9) for the current exp position.
 *     2. Transform counts into cumulative positions (prefix sums).
 *     3. Build the output array by traversing right-to-left (ensures stability).
 *     4. Copy output back into the indices array.
 *
 *   Time complexity : O(n + 10) = O(n) for each digit position.
 *   Space complexity: O(n) for the output array.
 */
void counting_sort_for_radix(Product *products, int *indices, int count, int exp)
{
    /* Allocate output buffer */
    int *output = (int *)malloc(count * sizeof(int));
    if (!output) return;    /* memory failure — leave indices unchanged */

    /* Bucket array: one entry per decimal digit 0-9 */
    int bucket[10] = {0};

    /* ----- Step 1: Count digit frequencies ----- */
    int i;
    for (i = 0; i < count; i++) {
        int digit = (products[indices[i]].id / exp) % 10;
        bucket[digit]++;
    }

    /* ----- Step 2: Prefix sum — convert counts to starting positions ----- */
    for (i = 1; i < 10; i++) {
        bucket[i] += bucket[i - 1];
    }
    /*
     * After this step, bucket[d] holds the EXCLUSIVE upper bound of the
     * range of output positions for digit d.  We will decrement bucket[d]
     * before using it, so it becomes a pointer to the NEXT free slot for d.
     */

    /* ----- Step 3: Build output array (right-to-left for stability) ----- */
    for (i = count - 1; i >= 0; i--) {
        int digit = (products[indices[i]].id / exp) % 10;
        output[--bucket[digit]] = indices[i];
    }

    /* ----- Step 4: Copy result back into the original index array ----- */
    for (i = 0; i < count; i++) {
        indices[i] = output[i];
    }

    free(output);
}

/*
 * radix_sort_by_id:
 *   LSD (Least Significant Digit) Radix Sort, base 10, ascending order.
 *
 *   Algorithm:
 *     1. Find the maximum product ID to determine the number of digit passes.
 *     2. For each digit position (units, tens, hundreds, …) up to the maximum,
 *        perform a stable counting sort on that digit.
 *
 *   Time complexity : O(d * n) where d = number of digits in max ID, n = count.
 *                     For IDs up to 9,999,999 (7 digits): O(7n) ≈ O(n).
 *   Space complexity: O(n) extra (inside counting_sort_for_radix).
 *   Stable         : yes — relative order of equal IDs is preserved.
 *
 *   Requirement: all product IDs must be NON-NEGATIVE integers.
 *                (IDs in ShopSmart are 1-based positive integers — ✓)
 */
void radix_sort_by_id(Product *products, int *indices, int count)
{
    if (count <= 0) return;

    /* ----- Step 1: Find the maximum ID across all indexed products ----- */
    int max_id = 0;
    int i;
    for (i = 0; i < count; i++) {
        if (products[indices[i]].id > max_id) {
            max_id = products[indices[i]].id;
        }
    }

    /*
     * ----- Step 2: Sort one decimal digit position at a time -----
     *
     * exp = 1    → units digit
     * exp = 10   → tens digit
     * exp = 100  → hundreds digit
     * … and so on until exp > max_id (no more significant digits remain)
     */
    int exp;
    for (exp = 1; max_id / exp > 0; exp *= 10) {
        counting_sort_for_radix(products, indices, count, exp);
    }
}
