/*
 * searching.c — Searching Algorithms for ShopSmart
 *
 * Implements:
 *   - KMP (Knuth-Morris-Pratt) string search
 *   - Boyer-Moore (bad character heuristic) string search
 *   - Jump Search   (sorted array, search by product ID)
 *   - Fibonacci Search (sorted array, search by product ID)
 *
 * All string searches are case-insensitive.
 *
 * Compile: gcc -std=c99 -lm searching.c -o ...
 *   (-lm is required because jump_search_by_id uses sqrt() from math.h)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>       /* sqrt() — link with -lm */

#include "searching.h"

/* =========================================================================
 * UTILITY HELPERS
 * ========================================================================= */

/*
 * to_lowercase:
 *   Copy src into dest, converting every character to its lowercase form.
 *   At most (size - 1) characters are written; dest is always null-terminated.
 */
void to_lowercase(const char *src, char *dest, int size)
{
    int i;
    for (i = 0; i < size - 1 && src[i] != '\0'; i++) {
        dest[i] = (char)tolower((unsigned char)src[i]);
    }
    dest[i] = '\0';
}

/*
 * contains_case_insensitive:
 *   Return 1 if haystack contains needle (both treated case-insensitively),
 *   0 otherwise.
 *   Uses temporary stack buffers; needle must be <= 512 chars,
 *   haystack <= 1024 chars. Product fields are well within these limits.
 */
int contains_case_insensitive(const char *haystack, const char *needle)
{
    char lower_hay[1024];
    char lower_ndl[512];

    to_lowercase(haystack, lower_hay, (int)sizeof(lower_hay));
    to_lowercase(needle,   lower_ndl, (int)sizeof(lower_ndl));

    return (strstr(lower_hay, lower_ndl) != NULL) ? 1 : 0;
}

/* =========================================================================
 * KMP — KNUTH-MORRIS-PRATT
 * ========================================================================= */

/*
 * kmp_build_lps:
 *   Build the LPS (Longest Proper Prefix which is also Suffix) array.
 *
 *   lps[i] = length of the longest proper prefix of pattern[0..i] that
 *            is also a suffix of pattern[0..i].
 *
 *   This table allows KMP to skip redundant character comparisons by
 *   "falling back" rather than restarting from the beginning of the pattern.
 *
 *   Time complexity: O(m), where m = length of pattern.
 */
void kmp_build_lps(const char *pattern, int *lps, int m)
{
    int len = 0;    /* length of the previous longest prefix-suffix */
    lps[0] = 0;     /* first entry is always 0 — no proper prefix exists */
    int i = 1;

    while (i < m) {
        if (pattern[i] == pattern[len]) {
            /* Characters match — extend the current prefix-suffix */
            len++;
            lps[i] = len;
            i++;
        } else {
            if (len != 0) {
                /*
                 * Mismatch after at least one match.
                 * Fall back using the LPS table itself — do NOT advance i.
                 * This avoids unnecessary comparisons.
                 */
                len = lps[len - 1];
            } else {
                /* No shorter prefix-suffix to fall back to */
                lps[i] = 0;
                i++;
            }
        }
    }
}

/*
 * kmp_search:
 *   For each product, run KMP on its name and category (both lowercased).
 *   The LPS array is built once for the lowercased pattern.
 *
 *   A product is included in results if the pattern appears in its name
 *   OR its category.
 *
 *   Time complexity: O(P * (N + M)) where P = number of products,
 *   N = average field length, M = pattern length.
 *
 *   Returns: number of matching products stored in out_indices.
 */
int kmp_search(Product *products, int count, const char *pattern,
               int *out_indices, int max_out)
{
    int result_count = 0;

    /* ----- Prepare lowercased pattern ----- */
    int m = (int)strlen(pattern);
    if (m == 0) return 0;   /* empty pattern matches nothing */

    char lower_pattern[512];
    to_lowercase(pattern, lower_pattern, (int)sizeof(lower_pattern));
    m = (int)strlen(lower_pattern);  /* re-measure after conversion */

    /* Build LPS array once; reused for every product field */
    int *lps = (int *)malloc(m * sizeof(int));
    if (!lps) return 0;     /* memory allocation failure — return no results */
    kmp_build_lps(lower_pattern, lps, m);

    /* ----- Search each product ----- */
    int p;
    for (p = 0; p < count && result_count < max_out; p++) {

        int matched = 0;    /* flag: set to 1 if product matches */

        /* We will run KMP on two fields: name and category.
           A helper lambda would be cleaner, but C99 has no lambdas, so we
           use a small loop over two field pointers. */
        const char *fields[2];
        fields[0] = products[p].name;
        fields[1] = products[p].category;

        int f;
        for (f = 0; f < 2 && !matched; f++) {
            /* Lower-case the field into a local buffer */
            char lower_field[1024];
            to_lowercase(fields[f], lower_field, (int)sizeof(lower_field));
            int n = (int)strlen(lower_field);

            /* ----- KMP matching loop ----- */
            int i = 0;  /* index into text (lower_field) */
            int j = 0;  /* index into pattern */

            while (i < n) {
                if (lower_pattern[j] == lower_field[i]) {
                    /* Characters match — advance both pointers */
                    i++;
                    j++;
                }

                if (j == m) {
                    /* Full pattern matched — product qualifies */
                    matched = 1;
                    break;
                } else if (i < n && lower_pattern[j] != lower_field[i]) {
                    /*
                     * Mismatch after j matches.
                     * Use LPS to avoid re-examining already matched characters.
                     */
                    if (j != 0) {
                        j = lps[j - 1];
                    } else {
                        /* No prefix to fall back to — advance text pointer */
                        i++;
                    }
                }
            }
        }

        if (matched) {
            out_indices[result_count++] = p;
        }
    }

    free(lps);
    return result_count;
}

/* =========================================================================
 * BOYER-MOORE — BAD CHARACTER HEURISTIC
 * ========================================================================= */

/*
 * bm_build_bad_char:
 *   Initialize the bad character table for Boyer-Moore.
 *
 *   bad_char[c] = last index of character c in pattern, or -1 if c does not
 *                 appear in pattern.
 *
 *   When a mismatch occurs at text position (i + j) for pattern position j,
 *   we can safely shift the pattern right by  max(1, j - bad_char[text[i+j]]).
 */
void bm_build_bad_char(const char *pattern, int m, int bad_char[256])
{
    int i;

    /* Step 1: Set every entry to -1 (character not in pattern) */
    for (i = 0; i < 256; i++) {
        bad_char[i] = -1;
    }

    /* Step 2: Record the last occurrence of each character in the pattern */
    for (i = 0; i < m; i++) {
        bad_char[(unsigned char)pattern[i]] = i;
    }
}

/*
 * bm_search:
 *   Search products whose name OR category contains pattern using
 *   Boyer-Moore bad-character heuristic.
 *
 *   Both the pattern and each field are converted to lowercase before matching.
 *
 *   Average time complexity: O(N/M) per field (sub-linear for large alphabets),
 *   worst case O(N*M) — but very fast in practice on natural language text.
 *
 *   Returns: number of matching products stored in out_indices.
 */
int bm_search(Product *products, int count, const char *pattern,
              int *out_indices, int max_out)
{
    int result_count = 0;

    /* ----- Prepare lowercased pattern ----- */
    int m = (int)strlen(pattern);
    if (m == 0) return 0;

    char lower_pattern[512];
    to_lowercase(pattern, lower_pattern, (int)sizeof(lower_pattern));
    m = (int)strlen(lower_pattern);

    /* Build bad-character table once for the lowercased pattern */
    int bad_char[256];
    bm_build_bad_char(lower_pattern, m, bad_char);

    /* ----- Search each product ----- */
    int p;
    for (p = 0; p < count && result_count < max_out; p++) {

        int matched = 0;

        const char *fields[2];
        fields[0] = products[p].name;
        fields[1] = products[p].category;

        int f;
        for (f = 0; f < 2 && !matched; f++) {
            char lower_field[1024];
            to_lowercase(fields[f], lower_field, (int)sizeof(lower_field));
            int n = (int)strlen(lower_field);

            if (n < m) continue;    /* text shorter than pattern — skip */

            /* ----- Boyer-Moore matching loop ----- */
            int s = 0;  /* shift of the pattern with respect to the text */

            while (s <= n - m) {

                /* Compare pattern right-to-left against text[s..s+m-1] */
                int j = m - 1;

                while (j >= 0 && lower_pattern[j] == lower_field[s + j]) {
                    j--;
                }

                if (j < 0) {
                    /* All characters matched — full match at position s */
                    matched = 1;
                    break;
                } else {
                    /*
                     * Mismatch at pattern[j] vs text[s+j].
                     * Shift the pattern so that the bad character in the text
                     * aligns with its last occurrence in the pattern.
                     * Always shift by at least 1 to guarantee progress.
                     */
                    int shift = j - bad_char[(unsigned char)lower_field[s + j]];
                    s += (shift > 1) ? shift : 1;
                }
            }
        }

        if (matched) {
            out_indices[result_count++] = p;
        }
    }

    return result_count;
}

/* =========================================================================
 * JUMP SEARCH — search by product ID (sorted array)
 * ========================================================================= */

/*
 * jump_search_by_id:
 *   Jump (Block) Search on an array of products sorted ascending by ID.
 *
 *   Algorithm:
 *     1. Choose block size step = floor(sqrt(count)).
 *     2. Jump forward by step until we overshoot the target or reach the end.
 *     3. Linear search backwards in the last block.
 *
 *   Time complexity: O(sqrt(n)).
 *
 *   Requires: products sorted ascending by id.
 *   Returns: index i such that products[i].id == target_id, or -1 if not found.
 */
int jump_search_by_id(Product *products, int count, int target_id)
{
    if (count <= 0) return -1;

    /* Step size is the optimal floor(sqrt(n)) */
    int step = (int)sqrt((double)count);
    int prev = 0;   /* start of the current block */

    /* ----- Phase 1: Jump forward until block end >= target_id ----- */
    while (prev < count) {
        /* Last index of current block (clamped to array bounds) */
        int block_end = (step < count) ? step - 1 : count - 1;

        if (products[block_end].id >= target_id) {
            /* Target might be in the range [prev, block_end] */
            break;
        }

        /* Jump to the next block */
        prev = step;
        step += (int)sqrt((double)count);

        if (prev >= count) {
            /* Jumped past the end of the array — target not present */
            return -1;
        }
    }

    /* ----- Phase 2: Linear search within the identified block ----- */
    int i;
    int end = (step < count) ? step : count;   /* exclusive upper bound */
    for (i = prev; i < end; i++) {
        if (products[i].id == target_id) {
            return i;   /* Found! */
        }
        if (products[i].id > target_id) {
            /* Array is sorted; no point continuing */
            return -1;
        }
    }

    return -1;  /* Not found */
}

/* =========================================================================
 * FIBONACCI SEARCH — search by product ID (sorted array)
 * ========================================================================= */

/*
 * fibonacci_search_by_id:
 *   Fibonacci Search on an array of products sorted ascending by ID.
 *
 *   Algorithm:
 *     1. Find the smallest Fibonacci number fib_m >= count.
 *     2. Use Fibonacci numbers to split the array, similar to binary search
 *        but with Fibonacci-sized partitions instead of halves.
 *     3. The pivot index is  offset + fib_m2  (the (m-2)th Fibonacci number
 *        ahead of the current offset).
 *
 *   Time complexity: O(log n) — same as binary search, but with slightly
 *   different cache access patterns (useful on systems where random access
 *   is expensive compared to sequential access).
 *
 *   Requires: products sorted ascending by id.
 *   Returns: index i such that products[i].id == target_id, or -1 if not found.
 */
int fibonacci_search_by_id(Product *products, int count, int target_id)
{
    if (count <= 0) return -1;

    /* ----- Step 1: Find the smallest Fibonacci number >= count ----- */
    int fib_m2 = 0;     /* F(m-2): two steps back */
    int fib_m1 = 1;     /* F(m-1): one step back  */
    int fib_m  = 1;     /* F(m)  : current         */

    while (fib_m < count) {
        fib_m2 = fib_m1;
        fib_m1 = fib_m;
        fib_m  = fib_m2 + fib_m1;  /* next Fibonacci number */
    }

    /*
     * offset: the left boundary of the remaining search range.
     * -1 means "before the first element" — we have not eliminated anything yet.
     */
    int offset = -1;

    /* ----- Step 2: Narrow the range using Fibonacci partitions ----- */
    while (fib_m > 1) {
        /*
         * i is the candidate pivot index.
         * It is fib_m2 positions ahead of offset, clamped to the last valid index.
         */
        int i = offset + fib_m2;
        if (i >= count) i = count - 1;

        if (products[i].id < target_id) {
            /*
             * Target is in the right sub-array [i+1 .. offset+fib_m-1].
             * Move the Fibonacci window one step to the right.
             */
            fib_m  = fib_m1;        /* shrink by F(m-1) */
            fib_m1 = fib_m2;
            fib_m2 = fib_m - fib_m1;
            offset = i;             /* eliminate everything up to i */

        } else if (products[i].id > target_id) {
            /*
             * Target is in the left sub-array [offset+1 .. i-1].
             * Move the Fibonacci window one step to the left.
             */
            fib_m  = fib_m2;        /* shrink by F(m-2) */
            fib_m1 -= fib_m2;
            fib_m2  = fib_m - fib_m1;

        } else {
            /* Exact match! */
            return i;
        }
    }

    /*
     * fib_m == 1: one element remains to check at index offset+1.
     * fib_m1 is 1 when there is a remaining candidate.
     */
    if (fib_m1 && (offset + 1) < count &&
        products[offset + 1].id == target_id) {
        return offset + 1;
    }

    return -1;  /* Not found */
}
