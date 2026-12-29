#ifndef SEARCHING_H
#define SEARCHING_H

#include "products.h"

/*
 * SEARCHING ALGORITHMS MODULE
 * Implements: KMP (Knuth-Morris-Pratt), Boyer-Moore, Jump Search, Fibonacci Search
 *
 * KMP and Boyer-Moore search product names (and categories) for a text pattern.
 * Jump Search and Fibonacci Search perform efficient searches on sorted-by-ID arrays.
 *
 * Compile with: gcc -std=c99 -lm ...
 */

/* -------------------------------------------------------------------------
 * KMP (Knuth-Morris-Pratt)
 * ------------------------------------------------------------------------- */

/*
 * kmp_build_lps:
 *   Build the Longest Proper Prefix which is also Suffix (LPS) array for
 *   the given pattern of length m. This is the "failure function" used by KMP
 *   to skip redundant comparisons.
 *
 *   pattern : null-terminated pattern string
 *   lps     : output array of length m (caller must allocate)
 *   m       : length of pattern
 */
void kmp_build_lps(const char *pattern, int *lps, int m);

/*
 * kmp_search:
 *   Search products whose name OR category contains pattern (case-insensitive)
 *   using the KMP algorithm. The LPS array is built once and reused for every
 *   product name/category.
 *
 *   products    : array of Product structs
 *   count       : number of products
 *   pattern     : search string (case-insensitive)
 *   out_indices : caller-allocated array filled with matching product indices
 *   max_out     : maximum number of results to return
 *
 *   Returns: number of matches written to out_indices.
 */
int kmp_search(Product *products, int count, const char *pattern,
               int *out_indices, int max_out);

/* -------------------------------------------------------------------------
 * Boyer-Moore (Bad Character Heuristic)
 * ------------------------------------------------------------------------- */

/*
 * bm_build_bad_char:
 *   Build the bad character shift table for Boyer-Moore.
 *   bad_char[c] = last position of character c in pattern, or -1 if absent.
 *
 *   pattern  : search pattern
 *   m        : length of pattern
 *   bad_char : output array of 256 ints (one per ASCII value); caller must
 *              declare as int bad_char[256]
 */
void bm_build_bad_char(const char *pattern, int m, int bad_char[256]);

/*
 * bm_search:
 *   Search products whose name OR category contains pattern (case-insensitive)
 *   using the Boyer-Moore bad-character heuristic.
 *
 *   products    : array of Product structs
 *   count       : number of products
 *   pattern     : search string (case-insensitive)
 *   out_indices : caller-allocated array filled with matching product indices
 *   max_out     : maximum number of results to return
 *
 *   Returns: number of matches written to out_indices.
 */
int bm_search(Product *products, int count, const char *pattern,
              int *out_indices, int max_out);

/* -------------------------------------------------------------------------
 * Jump Search (on ID-sorted array)
 * ------------------------------------------------------------------------- */

/*
 * jump_search_by_id:
 *   Jump Search for a product with the given ID.
 *   REQUIRES: products array sorted in ascending order by id.
 *
 *   products  : sorted array of Product structs
 *   count     : number of products
 *   target_id : the product ID to find
 *
 *   Returns: index in products where products[index].id == target_id, or -1.
 */
int jump_search_by_id(Product *products, int count, int target_id);

/* -------------------------------------------------------------------------
 * Fibonacci Search (on ID-sorted array)
 * ------------------------------------------------------------------------- */

/*
 * fibonacci_search_by_id:
 *   Fibonacci Search for a product with the given ID.
 *   REQUIRES: products array sorted in ascending order by id.
 *
 *   products  : sorted array of Product structs
 *   count     : number of products
 *   target_id : the product ID to find
 *
 *   Returns: index in products where products[index].id == target_id, or -1.
 */
int fibonacci_search_by_id(Product *products, int count, int target_id);

/* -------------------------------------------------------------------------
 * Utility helpers
 * ------------------------------------------------------------------------- */

/*
 * contains_case_insensitive:
 *   Check whether haystack contains needle, ignoring case.
 *   Returns 1 if found, 0 otherwise.
 */
int contains_case_insensitive(const char *haystack, const char *needle);

/*
 * to_lowercase:
 *   Copy src into dest (up to size-1 chars), converting every character to
 *   lowercase. dest is always null-terminated.
 */
void to_lowercase(const char *src, char *dest, int size);

#endif /* SEARCHING_H */
