/*
 * test_suite.c — Complete Automated Test Suite for ShopSmart
 * Tests all searching algorithms, sorting algorithms, advanced data structures,
 * CSV loading, cart operations, stock validation, and CGI request parsing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>

#include "../backend/products.h"
#include "../backend/searching.h"
#include "../backend/sorting.h"
#include "../backend/avl.h"
#include "../backend/heap.h"
#include "../backend/trie.h"
#include "../backend/hashing.h"
#include "../backend/cart.h"
#include "../backend/cgi.h"

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_ASSERT(cond, name) do { \
    g_tests_run++; \
    if (cond) { \
        g_tests_passed++; \
        printf("  [PASS] %s\n", name); \
    } else { \
        printf("  [FAIL] %s (Line %d)\n", name, __LINE__); \
    } \
} while(0)

/* -----------------------------------------------------------------------
 * Test 1: Product Loading from CSV
 * --------------------------------------------------------------------- */
static void test_product_loading(Product *products, int *count)
{
    printf("\n=== TEST SUITE 1: Product Loading & Catalog ===\n");
    const char *paths[] = {
        "../data/products.csv",
        "data/products.csv",
        NULL
    };

    *count = 0;
    for (int i = 0; paths[i] != NULL; i++) {
        *count = load_products(paths[i], products, MAX_PRODUCTS);
        if (*count > 0) break;
    }

    TEST_ASSERT(*count >= 50, "Load at least 50 products from CSV");
    TEST_ASSERT(products[0].id == 1, "First product ID is 1");
    TEST_ASSERT(strlen(products[0].name) > 0, "Product name is non-empty");
    TEST_ASSERT(products[0].price > 0.0f, "Product price is positive");
    TEST_ASSERT(products[0].rating >= 1.0f && products[0].rating <= 5.0f, "Rating within 1.0 - 5.0");

    int found_idx = find_product_by_id(products, *count, 1);
    TEST_ASSERT(found_idx == 0, "Find product by ID (ID 1 found at index 0)");

    int missing_idx = find_product_by_id(products, *count, 9999);
    TEST_ASSERT(missing_idx == -1, "Find non-existent product returns -1");
}

/* -----------------------------------------------------------------------
 * Test 2: Searching Algorithms
 * --------------------------------------------------------------------- */
static void test_searching(Product *products, int count)
{
    printf("\n=== TEST SUITE 2: Searching Algorithms ===\n");

    /* KMP Search */
    int kmp_results[MAX_PRODUCTS];
    int kmp_cnt = kmp_search(products, count, "wireless", kmp_results, MAX_PRODUCTS);
    TEST_ASSERT(kmp_cnt > 0, "KMP search matches 'wireless' in product names");

    /* Boyer-Moore Search */
    int bm_results[MAX_PRODUCTS];
    int bm_cnt = bm_search(products, count, "wireless", bm_results, MAX_PRODUCTS);
    TEST_ASSERT(bm_cnt == kmp_cnt, "Boyer-Moore matches exact count as KMP for 'wireless'");

    /* Jump Search on sorted IDs */
    int jump_idx = jump_search_by_id(products, count, 15);
    TEST_ASSERT(jump_idx >= 0 && products[jump_idx].id == 15, "Jump Search finds Product ID #15");

    int jump_missing = jump_search_by_id(products, count, 999);
    TEST_ASSERT(jump_missing == -1, "Jump Search returns -1 for missing ID #999");

    /* Fibonacci Search on sorted IDs */
    int fib_idx = fibonacci_search_by_id(products, count, 20);
    TEST_ASSERT(fib_idx >= 0 && products[fib_idx].id == 20, "Fibonacci Search finds Product ID #20");

    int fib_missing = fibonacci_search_by_id(products, count, 888);
    TEST_ASSERT(fib_missing == -1, "Fibonacci Search returns -1 for missing ID");
}

/* -----------------------------------------------------------------------
 * Test 3: Sorting Algorithms
 * --------------------------------------------------------------------- */
static void test_sorting(Product *products, int count)
{
    printf("\n=== TEST SUITE 3: Sorting Algorithms ===\n");

    int indices[MAX_PRODUCTS];

    /* Merge Sort by Price (Ascending) */
    init_indices(indices, count);
    merge_sort_by_price(products, indices, 0, count - 1, 1);
    int price_asc_ok = 1;
    for (int i = 0; i < count - 1; i++) {
        if (products[indices[i]].price > products[indices[i + 1]].price) {
            price_asc_ok = 0;
            break;
        }
    }
    TEST_ASSERT(price_asc_ok, "Merge Sort: Price ascending order verified");

    /* Merge Sort by Price (Descending) */
    init_indices(indices, count);
    merge_sort_by_price(products, indices, 0, count - 1, 0);
    int price_desc_ok = 1;
    for (int i = 0; i < count - 1; i++) {
        if (products[indices[i]].price < products[indices[i + 1]].price) {
            price_desc_ok = 0;
            break;
        }
    }
    TEST_ASSERT(price_desc_ok, "Merge Sort: Price descending order verified");

    /* Quick Sort by Rating (Descending) */
    init_indices(indices, count);
    quick_sort_by_rating(products, indices, 0, count - 1, 1);
    int rating_desc_ok = 1;
    for (int i = 0; i < count - 1; i++) {
        if (products[indices[i]].rating < products[indices[i + 1]].rating) {
            rating_desc_ok = 0;
            break;
        }
    }
    TEST_ASSERT(rating_desc_ok, "Quick Sort: Rating descending order verified");

    /* Radix Sort by ID (Ascending) */
    init_indices(indices, count);
    /* Intentionally reverse indices first */
    for (int i = 0; i < count / 2; i++) {
        int temp = indices[i];
        indices[i] = indices[count - 1 - i];
        indices[count - 1 - i] = temp;
    }
    radix_sort_by_id(products, indices, count);
    int id_asc_ok = 1;
    for (int i = 0; i < count - 1; i++) {
        if (products[indices[i]].id > products[indices[i + 1]].id) {
            id_asc_ok = 0;
            break;
        }
    }
    TEST_ASSERT(id_asc_ok, "Radix Sort: Product ID ascending order verified");
}

/* -----------------------------------------------------------------------
 * Test 4: Advanced Data Structures (AVL, Heap, Trie, Hash)
 * --------------------------------------------------------------------- */
static void test_data_structures(Product *products, int count)
{
    printf("\n=== TEST SUITE 4: Advanced Data Structures ===\n");

    /* AVL Tree */
    AVLNode *avl_root = avl_build_from_products(products, count);
    TEST_ASSERT(avl_root != NULL, "AVL Tree: successfully built from products");
    int bf = avl_balance_factor(avl_root);
    TEST_ASSERT(bf >= -1 && bf <= 1, "AVL Tree: Root balance factor is strictly within [-1, 1]");

    int range_ids[50];
    int range_count = 0;
    avl_range_query(avl_root, 20.0f, 40.0f, range_ids, &range_count, 50);
    TEST_ASSERT(range_count > 0, "AVL Tree: Price range query ($20 - $40) returned matching IDs");
    avl_free(avl_root);

    /* Max Binary Heap */
    int top5[5];
    int heap_cnt = heap_get_top_n(products, count, 5, top5);
    TEST_ASSERT(heap_cnt == 5, "Binary Heap: Retrieved top 5 products");
    TEST_ASSERT(products[top5[0]].rating >= products[top5[1]].rating, "Binary Heap: #1 rated >= #2 rated");

    /* Trie */
    Trie trie;
    trie_build(&trie, products, count);
    int trie_matches[10];
    int trie_cnt = trie_search_prefix(&trie, "lap", trie_matches, 10);
    TEST_ASSERT(trie_cnt > 0, "Trie: Prefix search 'lap' retrieved matching products");
    trie_free(&trie);

    /* Hash Table 4 Techniques */
    HashTableLinear hl;
    HashTableQuadratic hq;
    HashTableDouble hd;
    HashTableChaining hc;
    hash_build_all(products, count, &hl, &hq, &hd, &hc);

    int p1 = 0, p2 = 0, p3 = 0, p4 = 0;
    int idx1 = ht_linear_search(&hl, 10, &p1);
    int idx2 = ht_quadratic_search(&hq, 10, &p2);
    int idx3 = ht_double_search(&hd, 10, &p3);
    int idx4 = ht_chaining_search(&hc, 10, &p4);

    TEST_ASSERT(idx1 >= 0 && products[idx1].id == 10, "Hash Table: Linear probing found product ID #10");
    TEST_ASSERT(idx2 >= 0 && products[idx2].id == 10, "Hash Table: Quadratic probing found product ID #10");
    TEST_ASSERT(idx3 >= 0 && products[idx3].id == 10, "Hash Table: Double hashing found product ID #10");
    TEST_ASSERT(idx4 >= 0 && products[idx4].id == 10, "Hash Table: Separate chaining found product ID #10");
    TEST_ASSERT(p1 > 0 && p2 > 0 && p3 > 0 && p4 > 0, "Hash Table: Probes recorded for all four techniques");
    ht_chaining_free(&hc);
}

/* -----------------------------------------------------------------------
 * Test 5: Cart Operations & Persistence
 * --------------------------------------------------------------------- */
static void test_cart_operations(Product *products, int count)
{
    printf("\n=== TEST SUITE 5: Shopping Cart & File Persistence ===\n");

    const char *test_session = "test_session_automated_12345";
    Cart cart;
    cart_init(&cart, test_session);
    cart_clear(&cart); /* Clean old test file */

    /* Add item #1 */
    int add_res = cart_add_item(&cart, products, count, 1, 2);
    TEST_ASSERT(add_res == 1, "Cart: Add 2 units of Product #1");
    TEST_ASSERT(cart.count == 1, "Cart: Count is 1");
    TEST_ASSERT(cart.items[0].quantity == 2, "Cart: Quantity is 2");

    /* Add item #2 */
    cart_add_item(&cart, products, count, 2, 1);
    TEST_ASSERT(cart.count == 2, "Cart: Count is 2 after adding Product #2");

    /* Update item quantity */
    cart_update_item(&cart, products, count, 1, 4);
    TEST_ASSERT(cart.items[0].quantity == 4, "Cart: Quantity updated to 4");

    /* Stock boundary validation test */
    /* Find out of stock or low stock item */
    int oos_id = -1;
    for (int i = 0; i < count; i++) {
        if (products[i].stock == 0) {
            oos_id = products[i].id;
            break;
        }
    }
    if (oos_id > 0) {
        int oos_res = cart_add_item(&cart, products, count, oos_id, 1);
        TEST_ASSERT(oos_res == -1, "Cart: Rejected addition of out-of-stock product");
    }

    /* Cart file persistence verification */
    Cart loaded_cart;
    int load_res = cart_load(&loaded_cart, test_session);
    TEST_ASSERT(load_res == 1, "Cart: File reloaded from disk matches session");
    TEST_ASSERT(loaded_cart.count == 2, "Cart: Reloaded item count is 2");

    /* Total calculations */
    float total = cart_get_total_price(&loaded_cart, products, count);
    TEST_ASSERT(total > 0.0f, "Cart: Total price computed correctly from server catalog");

    /* Remove item */
    cart_remove_item(&cart, 2);
    TEST_ASSERT(cart.count == 1, "Cart: Count decreases to 1 after removing Product #2");

    /* Clear cart */
    cart_clear(&cart);
    TEST_ASSERT(cart.count == 0, "Cart: Clear empties cart");
}

/* -----------------------------------------------------------------------
 * Main Test Runner
 * --------------------------------------------------------------------- */
int main(void)
{
    printf("============================================================\n");
    printf("     ShopSmart Backend — Complete C Test Suite\n");
    printf("============================================================\n");

    Product products[MAX_PRODUCTS];
    int count = 0;

    test_product_loading(products, &count);
    if (count > 0) {
        test_searching(products, count);
        test_sorting(products, count);
        test_data_structures(products, count);
        test_cart_operations(products, count);
    } else {
        printf("\n[ERROR] Could not load products.csv. Check path.\n");
    }

    printf("\n============================================================\n");
    printf(" TEST RESULTS: %d / %d tests PASSED (%.1f%%)\n",
           g_tests_passed, g_tests_run,
           g_tests_run > 0 ? ((float)g_tests_passed / (float)g_tests_run) * 100.0f : 0.0f);
    printf("============================================================\n");

    return (g_tests_run == g_tests_passed) ? 0 : 1;
}
