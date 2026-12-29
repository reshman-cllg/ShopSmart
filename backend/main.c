/*
 * ShopSmart — Main CGI Request Router & Application Controller
 * High-performance, modular C99 CGI backend.
 * Zero JavaScript, zero Python, zero external backend dependencies.
 * Connects Apache CGI with custom C searching, sorting, and data structures.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> /* strcasecmp (POSIX) */
#include <ctype.h>
#include <math.h>

#include "products.h"
#include "cgi.h"
#include "searching.h"
#include "sorting.h"
#include "avl.h"
#include "heap.h"
#include "trie.h"
#include "hashing.h"
#include "cart.h"

#define PRODUCTS_PER_PAGE 12

/* Global Product Catalog */
static Product g_products[MAX_PRODUCTS];
static int g_product_count = 0;

/* Candidate paths for products.csv */
static const char *CSV_PATHS[] = {
    "data/products.csv",
    "../data/products.csv",
    "C:/Apache24/htdocs/ShopSmart/data/products.csv",
    "/var/www/html/ShopSmart/data/products.csv",
    NULL
};

/* Forward declarations */
static void handle_home(CGIRequest *req, const char *session_id);
static void handle_products(CGIRequest *req, const char *session_id);
static void handle_search(CGIRequest *req, const char *session_id);
static void handle_suggestions(CGIRequest *req, const char *session_id);
static void handle_details(CGIRequest *req, const char *session_id);
static void handle_add_to_cart(CGIRequest *req, const char *session_id);
static void handle_update_cart(CGIRequest *req, const char *session_id);
static void handle_remove_from_cart(CGIRequest *req, const char *session_id);
static void handle_clear_cart(CGIRequest *req, const char *session_id);
static void handle_cart(CGIRequest *req, const char *session_id);
static void handle_lab(CGIRequest *req, const char *session_id);

static void render_search_and_filters(const char *q, const char *category,
                                      float min_p, float max_p, const char *sort,
                                      const char *action_target);
static void render_product_grid(const int *indices, int count, int page, int per_page,
                                const char *pagination_url_prefix);
static void render_pagination(int total_count, int current_page, int per_page,
                              const char *url_prefix);

/* -----------------------------------------------------------------------
 * Main CGI Entry Point
 * --------------------------------------------------------------------- */
int main(void)
{
    CGIRequest req;
    char session_id[64] = "guest";

    /* Parse HTTP GET/POST request */
    cgi_parse_request(&req);

    /* Retrieve or mint session ID */
    get_or_create_session(session_id, sizeof(session_id));

    /* Load product catalog from CSV */
    g_product_count = 0;
    for (int i = 0; CSV_PATHS[i] != NULL; i++) {
        g_product_count = load_products(CSV_PATHS[i], g_products, MAX_PRODUCTS);
        if (g_product_count > 0) {
            break;
        }
    }

    const char *action = cgi_get_param(&req, "action");
    if (!action || !*action) {
        action = "home";
    }

    /* Send standard CGI HTTP response headers */
    set_session_cookie(session_id);
    cgi_send_header("text/html; charset=UTF-8");

    /* Route action */
    if (strcmp(action, "home") == 0) {
        handle_home(&req, session_id);
    } else if (strcmp(action, "products") == 0) {
        handle_products(&req, session_id);
    } else if (strcmp(action, "search") == 0) {
        handle_search(&req, session_id);
    } else if (strcmp(action, "suggestions") == 0) {
        handle_suggestions(&req, session_id);
    } else if (strcmp(action, "details") == 0) {
        handle_details(&req, session_id);
    } else if (strcmp(action, "add_to_cart") == 0) {
        handle_add_to_cart(&req, session_id);
    } else if (strcmp(action, "update_cart") == 0) {
        handle_update_cart(&req, session_id);
    } else if (strcmp(action, "remove_from_cart") == 0) {
        handle_remove_from_cart(&req, session_id);
    } else if (strcmp(action, "clear_cart") == 0) {
        handle_clear_cart(&req, session_id);
    } else if (strcmp(action, "cart") == 0) {
        handle_cart(&req, session_id);
    } else if (strcmp(action, "lab") == 0) {
        handle_lab(&req, session_id);
    } else {
        handle_home(&req, session_id);
    }

    return 0;
}

/* -----------------------------------------------------------------------
 * ACTION: Home Page
 * --------------------------------------------------------------------- */
static void handle_home(CGIRequest *req, const char *session_id)
{
    (void)req;
    (void)session_id;

    html_page_header("ShopSmart — Search Smarter. Shop Better.", "home");

    /* Hero Section */
    printf("<section class=\"hero-section\">\n");
    printf("  <div class=\"container hero-content\">\n");
    printf("    <h1 class=\"hero-title\">Find What You Love.</h1>\n");
    printf("    <p class=\"hero-subtitle\">Discover quality products at prices you'll love with fast intelligent search.</p>\n");
    printf("    <form action=\"/cgi-bin/shop.cgi\" method=\"GET\" class=\"hero-search-form\">\n");
    printf("      <input type=\"hidden\" name=\"action\" value=\"search\">\n");
    printf("      <input type=\"text\" name=\"q\" class=\"hero-search-input\" placeholder=\"Search electronics, fashion, books and more...\" required>\n");
    printf("      <button type=\"submit\" class=\"btn btn-primary hero-btn\">Search Products</button>\n");
    printf("    </form>\n");
    printf("    <div class=\"hero-actions mt-3\">\n");
    printf("      <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-outline-light\">Explore Complete Catalog &rarr;</a>\n");
    printf("    </div>\n");
    printf("  </div>\n");
    printf("</section>\n");

    /* Categories Grid */
    printf("<section id=\"categories\" class=\"categories-section container\">\n");
    printf("  <div class=\"section-header text-center\">\n");
    printf("    <h2>Browse by Category</h2>\n");
    printf("    <p class=\"text-muted\">Find exactly what you need across our curated collections.</p>\n");
    printf("  </div>\n");
    printf("  <div class=\"category-grid\">\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Electronics\" class=\"category-card\">\n");
    printf("      <div class=\"category-icon\">&#x1F4BB;</div>\n");
    printf("      <h3>Electronics</h3>\n");
    printf("      <p class=\"small text-muted\">Headphones, Laptops, 4K TVs</p>\n");
    printf("    </a>\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Fashion\" class=\"category-card\">\n");
    printf("      <div class=\"category-icon\">&#x1F457;</div>\n");
    printf("      <h3>Fashion</h3>\n");
    printf("      <p class=\"small text-muted\">Apparel, Footwear, Outerwear</p>\n");
    printf("    </a>\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Books\" class=\"category-card\">\n");
    printf("      <div class=\"category-icon\">&#x1F4DA;</div>\n");
    printf("      <h3>Books</h3>\n");
    printf("      <p class=\"small text-muted\">Tech, Architecture, Science</p>\n");
    printf("    </a>\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Accessories\" class=\"category-card\">\n");
    printf("      <div class=\"category-icon\">&#x231A;</div>\n");
    printf("      <h3>Accessories</h3>\n");
    printf("      <p class=\"small text-muted\">Watches, Backpacks, Mounts</p>\n");
    printf("    </a>\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Home+%%26+Living\" class=\"category-card\">\n");
    printf("      <div class=\"category-icon\">&#x1F3E0;</div>\n");
    printf("      <h3>Home &amp; Living</h3>\n");
    printf("      <p class=\"small text-muted\">Cookware, Lighting, Comfort</p>\n");
    printf("    </a>\n");
    printf("  </div>\n");
    printf("</section>\n");

    /* Featured Products — Powered by Max Binary Heap */
    printf("<section class=\"featured-section container\">\n");
    printf("  <div class=\"section-header d-flex justify-between align-center\">\n");
    printf("    <div>\n");
    printf("      <h2>Top-Rated Customer Favorites</h2>\n");
    printf("      <p class=\"text-muted\">Curated by customer reviews and verified ratings.</p>\n");
    printf("    </div>\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products&amp;sort=rating_desc\" class=\"btn btn-secondary\">View All &rarr;</a>\n");
    printf("  </div>\n");

    int top_indices[6];
    int top_count = heap_get_top_n(g_products, g_product_count, 6, top_indices);

    printf("  <div class=\"products-grid\">\n");
    for (int i = 0; i < top_count; i++) {
        html_product_card(&g_products[top_indices[i]], 1);
    }
    printf("  </div>\n");
    printf("</section>\n");

    html_page_footer();
}

/* -----------------------------------------------------------------------
 * ACTION: Products Page (Catalog Browsing, Filtering & Sorting)
 * --------------------------------------------------------------------- */
static void handle_products(CGIRequest *req, const char *session_id)
{
    (void)session_id;
    const char *cat = cgi_get_param(req, "category");
    const char *sort = cgi_get_param(req, "sort");
    float min_p = cgi_get_float(req, "min_price", -1.0f);
    float max_p = cgi_get_float(req, "max_price", -1.0f);
    int page = cgi_get_int(req, "page", 1);
    if (page < 1) page = 1;

    html_page_header("Products — ShopSmart", "products");

    printf("<div class=\"container catalog-layout\">\n");

    /* Sidebar search & filters */
    printf("  <aside class=\"catalog-sidebar\">\n");
    render_search_and_filters("", cat, min_p, max_p, sort, "/cgi-bin/shop.cgi");
    printf("  </aside>\n");

    /* Main Product Results Area */
    printf("  <section class=\"catalog-main\">\n");

    /* Step 1: Base indices */
    int indices[MAX_PRODUCTS];
    int count = g_product_count;
    init_indices(indices, count);

    /* Step 2: Category Filter */
    if (cat && *cat) {
        int filtered[MAX_PRODUCTS];
        int fc = filter_by_category(g_products, count, cat, filtered, MAX_PRODUCTS);
        memcpy(indices, filtered, fc * sizeof(int));
        count = fc;
    }

    /* Step 3: Price Filter */
    if (min_p >= 0.0f || max_p >= 0.0f) {
        int p_filtered[MAX_PRODUCTS];
        int pfc = 0;
        for (int i = 0; i < count; i++) {
            float price = g_products[indices[i]].price;
            int pass = 1;
            if (min_p >= 0.0f && price < min_p) pass = 0;
            if (max_p >= 0.0f && price > max_p) pass = 0;
            if (pass) {
                p_filtered[pfc++] = indices[i];
            }
        }
        memcpy(indices, p_filtered, pfc * sizeof(int));
        count = pfc;
    }

    /* Step 4: Sorting */
    if (sort && strcmp(sort, "price_asc") == 0) {
        merge_sort_by_price(g_products, indices, 0, count - 1, 1);
    } else if (sort && strcmp(sort, "price_desc") == 0) {
        merge_sort_by_price(g_products, indices, 0, count - 1, 0);
    } else if (sort && strcmp(sort, "rating_desc") == 0) {
        quick_sort_by_rating(g_products, indices, 0, count - 1, 1);
    } else if (sort && strcmp(sort, "id_asc") == 0) {
        radix_sort_by_id(g_products, indices, count);
    } else {
        /* Default: Radix sort by Product ID */
        radix_sort_by_id(g_products, indices, count);
    }

    /* Results Header Bar */
    printf("    <div class=\"results-meta-bar\">\n");
    printf("      <span class=\"results-count\">Showing %d matching products</span>\n", count);
    if (cat && *cat) {
        printf("      <span class=\"active-filter-badge\">Category: %s <a href=\"/cgi-bin/shop.cgi?action=products\">&times;</a></span>\n", cat);
    }
    printf("    </div>\n");

    /* Render Product Grid */
    char prefix[256];
    snprintf(prefix, sizeof(prefix), "/cgi-bin/shop.cgi?action=products&category=%s&sort=%s&min_price=%.2f&max_price=%.2f",
             cat ? cat : "", sort ? sort : "", min_p, max_p);
    render_product_grid(indices, count, page, PRODUCTS_PER_PAGE, prefix);

    printf("  </section>\n");
    printf("</div>\n");

    html_page_footer();
}

/* -----------------------------------------------------------------------
 * ACTION: Keyword Search (Powered by KMP Algorithm)
 * --------------------------------------------------------------------- */
static void handle_search(CGIRequest *req, const char *session_id)
{
    (void)session_id;
    const char *q = cgi_get_param(req, "q");
    const char *cat = cgi_get_param(req, "category");
    const char *sort = cgi_get_param(req, "sort");
    float min_p = cgi_get_float(req, "min_price", -1.0f);
    float max_p = cgi_get_float(req, "max_price", -1.0f);
    int page = cgi_get_int(req, "page", 1);
    if (page < 1) page = 1;

    html_page_header("Search Results — ShopSmart", "products");

    printf("<div class=\"container catalog-layout\">\n");
    printf("  <aside class=\"catalog-sidebar\">\n");
    render_search_and_filters(q, cat, min_p, max_p, sort, "/cgi-bin/shop.cgi");
    printf("  </aside>\n");

    printf("  <section class=\"catalog-main\">\n");

    int indices[MAX_PRODUCTS];
    int count = 0;

    /* Execute Knuth-Morris-Pratt Keyword Search */
    if (q && *q) {
        count = kmp_search(g_products, g_product_count, q, indices, MAX_PRODUCTS);
    } else {
        count = g_product_count;
        init_indices(indices, count);
    }

    /* Apply Category Filter */
    if (cat && *cat) {
        int filtered[MAX_PRODUCTS];
        int fc = 0;
        for (int i = 0; i < count; i++) {
            if (strcasecmp(g_products[indices[i]].category, cat) == 0) {
                filtered[fc++] = indices[i];
            }
        }
        memcpy(indices, filtered, fc * sizeof(int));
        count = fc;
    }

    /* Apply Price Filter */
    if (min_p >= 0.0f || max_p >= 0.0f) {
        int p_filtered[MAX_PRODUCTS];
        int pfc = 0;
        for (int i = 0; i < count; i++) {
            float price = g_products[indices[i]].price;
            int pass = 1;
            if (min_p >= 0.0f && price < min_p) pass = 0;
            if (max_p >= 0.0f && price > max_p) pass = 0;
            if (pass) p_filtered[pfc++] = indices[i];
        }
        memcpy(indices, p_filtered, pfc * sizeof(int));
        count = pfc;
    }

    /* Apply Sorting */
    if (sort && strcmp(sort, "price_asc") == 0) {
        merge_sort_by_price(g_products, indices, 0, count - 1, 1);
    } else if (sort && strcmp(sort, "price_desc") == 0) {
        merge_sort_by_price(g_products, indices, 0, count - 1, 0);
    } else if (sort && strcmp(sort, "rating_desc") == 0) {
        quick_sort_by_rating(g_products, indices, 0, count - 1, 1);
    } else {
        radix_sort_by_id(g_products, indices, count);
    }

    printf("    <div class=\"results-meta-bar\">\n");
    printf("      <h2>Results for &ldquo;%s&rdquo;</h2>\n", q ? q : "");
    printf("      <span class=\"results-count\">%d products found</span>\n", count);
    printf("    </div>\n");

    char prefix[300];
    snprintf(prefix, sizeof(prefix), "/cgi-bin/shop.cgi?action=search&q=%s&category=%s&sort=%s&min_price=%.2f&max_price=%.2f",
             q ? q : "", cat ? cat : "", sort ? sort : "", min_p, max_p);
    render_product_grid(indices, count, page, PRODUCTS_PER_PAGE, prefix);

    printf("  </section>\n");
    printf("</div>\n");

    html_page_footer();
}

/* -----------------------------------------------------------------------
 * ACTION: Prefix Suggestions (Powered by Standard Trie)
 * --------------------------------------------------------------------- */
static void handle_suggestions(CGIRequest *req, const char *session_id)
{
    (void)session_id;
    const char *prefix = cgi_get_param(req, "q");

    html_page_header("Search Suggestions — ShopSmart", "products");

    printf("<div class=\"container py-5\">\n");
    printf("  <div class=\"suggestions-card\">\n");
    printf("    <h2>Product Autocomplete Suggestions</h2>\n");
    printf("    <p class=\"text-muted\">Prefix lookup for: <strong>&ldquo;%s&rdquo;</strong></p>\n", prefix ? prefix : "");

    Trie t;
    trie_build(&t, g_products, g_product_count);

    int matched_ids[20];
    int count = trie_search_prefix(&t, prefix ? prefix : "", matched_ids, 20);

    if (count > 0) {
        printf("    <ul class=\"suggestions-list\">\n");
        for (int i = 0; i < count; i++) {
            int pid = matched_ids[i];
            int p_idx = find_product_by_id(g_products, g_product_count, pid);
            if (p_idx >= 0) {
                printf("      <li>\n");
                printf("        <a href=\"/cgi-bin/shop.cgi?action=details&amp;id=%d\">\n", pid);
                printf("          <span class=\"suggestion-name\">%s</span>\n", g_products[p_idx].name);
                printf("          <span class=\"suggestion-category\">%s &bull; $%.2f</span>\n",
                       g_products[p_idx].category, g_products[p_idx].price);
                printf("        </a>\n");
                printf("      </li>\n");
            }
        }
        printf("    </ul>\n");
    } else {
        printf("    <p class=\"text-muted mt-3\">No product names begin with &ldquo;%s&rdquo;.</p>\n", prefix ? prefix : "");
    }

    trie_free(&t);

    printf("    <div class=\"mt-4\">\n");
    printf("      <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-secondary\">&larr; Back to Catalog</a>\n");
    printf("    </div>\n");
    printf("  </div>\n");
    printf("</div>\n");

    html_page_footer();
}

/* -----------------------------------------------------------------------
 * ACTION: Product Details (Lookup via Jump Search / Fibonacci Search)
 * --------------------------------------------------------------------- */
static void handle_details(CGIRequest *req, const char *session_id)
{
    (void)session_id;
    int id = cgi_get_int(req, "id", -1);
    if (id <= 0) {
        html_error_page("Invalid or missing product ID.");
        return;
    }

    /* Look up product ID using Jump Search */
    int idx = jump_search_by_id(g_products, g_product_count, id);
    if (idx < 0) {
        /* Fallback linear search in case array is unsorted */
        idx = find_product_by_id(g_products, g_product_count, id);
    }

    if (idx < 0) {
        html_error_page("The requested product does not exist in our catalog.");
        return;
    }

    Product *p = &g_products[idx];

    char title_buf[150];
    snprintf(title_buf, sizeof(title_buf), "%s — ShopSmart", p->name);
    html_page_header(title_buf, "products");

    printf("<div class=\"container product-detail-layout\">\n");

    /* Left column: High-res product image */
    printf("  <div class=\"detail-image-box\">\n");
    printf("    <img src=\"%s\" alt=\"%s\" class=\"detail-img\">\n", p->image, p->name);
    printf("  </div>\n");

    /* Right column: Specs, description and purchase form */
    printf("  <div class=\"detail-info-box\">\n");
    printf("    <div class=\"detail-breadcrumbs text-muted\">\n");
    printf("      <a href=\"/cgi-bin/shop.cgi?action=home\">Home</a> &gt; \n");
    printf("      <a href=\"/cgi-bin/shop.cgi?action=products&amp;category=%s\">%s</a> &gt; \n", p->category, p->category);
    printf("      <span>#%d</span>\n", p->id);
    printf("    </div>\n");

    printf("    <h1 class=\"detail-title\">%s</h1>\n", p->name);
    printf("    <div class=\"detail-meta\">\n");
    printf("      <span class=\"badge badge-primary\">%s</span>\n", p->category);
    printf("      <span class=\"rating-stars\">");
    html_stars(p->rating);
    printf(" (%.1f / 5.0)</span>\n", p->rating);
    printf("      <span class=\"product-sku text-muted\">Product ID: #%d</span>\n", p->id);
    printf("    </div>\n");

    printf("    <div class=\"detail-price-box\">\n");
    printf("      <span class=\"detail-price\">$%.2f</span>\n", p->price);
    printf("      <span class=\"shipping-tag text-success\">Free Standard Shipping</span>\n");
    printf("    </div>\n");

    printf("    <div class=\"detail-stock-status\">\n");
    html_stock_label(p->stock);
    printf("    </div>\n");

    printf("    <div class=\"detail-description\">\n");
    printf("      <h3>Product Overview</h3>\n");
    printf("      <p>%s</p>\n", p->description);
    printf("    </div>\n");

    /* Purchase form: Add to Cart */
    if (p->stock > 0) {
        printf("    <form action=\"/cgi-bin/shop.cgi\" method=\"POST\" class=\"detail-cart-form\">\n");
        printf("      <input type=\"hidden\" name=\"action\" value=\"add_to_cart\">\n");
        printf("      <input type=\"hidden\" name=\"id\" value=\"%d\">\n", p->id);
        printf("      <div class=\"qty-picker-row\">\n");
        printf("        <label for=\"qty-input\"><strong>Quantity:</strong></label>\n");
        printf("        <input type=\"number\" id=\"qty-input\" name=\"qty\" value=\"1\" min=\"1\" max=\"%d\" class=\"qty-input\">\n", p->stock);
        printf("        <span class=\"text-muted small\">(Max available: %d)</span>\n", p->stock);
        printf("      </div>\n");
        printf("      <div class=\"detail-action-buttons mt-3\">\n");
        printf("        <button type=\"submit\" class=\"btn btn-primary btn-lg\">Add to Shopping Cart</button>\n");
        printf("        <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-secondary btn-lg\">Back to Products</a>\n");
        printf("      </div>\n");
        printf("    </form>\n");
    } else {
        printf("    <div class=\"out-of-stock-box mt-3\">\n");
        printf("      <button type=\"button\" class=\"btn btn-secondary btn-lg\" disabled>Currently Out of Stock</button>\n");
        printf("      <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-outline-secondary btn-lg ml-2\">Back to Products</a>\n");
        printf("    </div>\n");
    }

    printf("  </div>\n");
    printf("</div>\n");

    html_page_footer();
}

/* -----------------------------------------------------------------------
 * CART ACTIONS: Add, Update, Remove, Clear, View
 * --------------------------------------------------------------------- */
static void handle_add_to_cart(CGIRequest *req, const char *session_id)
{
    int pid = cgi_get_int(req, "id", -1);
    int qty = cgi_get_int(req, "qty", 1);
    if (qty < 1) qty = 1;

    Cart cart;
    cart_load(&cart, session_id);

    int res = cart_add_item(&cart, g_products, g_product_count, pid, qty);

    html_page_header("Item Added — ShopSmart", "cart");
    const char *msg = (res == 1) ? "Product successfully added to your shopping cart."
                                 : (res == -1 ? "Item added, but capped at available stock limit."
                                              : "Failed to add product: item not found or out of stock.");
    html_render_cart_page(&cart, g_products, g_product_count, msg, res == 0);
    html_page_footer();
}

static void handle_update_cart(CGIRequest *req, const char *session_id)
{
    int pid = cgi_get_int(req, "id", -1);
    int qty = cgi_get_int(req, "qty", 1);

    Cart cart;
    cart_load(&cart, session_id);
    int res = cart_update_item(&cart, g_products, g_product_count, pid, qty);

    html_page_header("Shopping Cart — ShopSmart", "cart");
    const char *msg = (res == 1) ? "Cart updated."
                                 : (res == -1 ? "Requested quantity capped at available stock."
                                              : "Could not update item.");
    html_render_cart_page(&cart, g_products, g_product_count, msg, res == 0);
    html_page_footer();
}

static void handle_remove_from_cart(CGIRequest *req, const char *session_id)
{
    int pid = cgi_get_int(req, "id", -1);

    Cart cart;
    cart_load(&cart, session_id);
    cart_remove_item(&cart, pid);

    html_page_header("Shopping Cart — ShopSmart", "cart");
    html_render_cart_page(&cart, g_products, g_product_count, "Item removed from your cart.", 0);
    html_page_footer();
}

static void handle_clear_cart(CGIRequest *req, const char *session_id)
{
    (void)req;
    Cart cart;
    cart_load(&cart, session_id);
    cart_clear(&cart);

    html_page_header("Shopping Cart — ShopSmart", "cart");
    html_render_cart_page(&cart, g_products, g_product_count, "All items have been cleared from your cart.", 0);
    html_page_footer();
}

static void handle_cart(CGIRequest *req, const char *session_id)
{
    (void)req;
    Cart cart;
    cart_load(&cart, session_id);

    html_page_header("My Shopping Cart — ShopSmart", "cart");
    html_render_cart_page(&cart, g_products, g_product_count, NULL, 0);
    html_page_footer();
}

/* -----------------------------------------------------------------------
 * ACTION: Algorithm Lab (Technical Demonstration Page)
 * --------------------------------------------------------------------- */
static void handle_lab(CGIRequest *req, const char *session_id)
{
    (void)session_id;
    const char *test_algo = cgi_get_param(req, "algo");
    const char *sample_q = cgi_get_param(req, "q");
    int test_id = cgi_get_int(req, "id", 25);

    html_page_header("Algorithm Demonstration Lab — ShopSmart Backend", "");

    printf("<div class=\"container py-5\">\n");
    printf("  <div class=\"lab-header mb-4\">\n");
    printf("    <h2>Interactive C Algorithm Lab</h2>\n");
    printf("    <p class=\"text-muted\">Inspect, trigger, and verify the C algorithms powering ShopSmart.</p>\n");
    printf("  </div>\n");

    /* Navigation pills for Lab */
    printf("  <div class=\"lab-nav mb-4\">\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=kmp\" class=\"btn %s\">KMP Search</a>\n", (test_algo && strcmp(test_algo, "kmp") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=bm\" class=\"btn %s\">Boyer-Moore</a>\n", (test_algo && strcmp(test_algo, "bm") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=jump\" class=\"btn %s\">Jump Search</a>\n", (test_algo && strcmp(test_algo, "jump") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=fib\" class=\"btn %s\">Fibonacci Search</a>\n", (test_algo && strcmp(test_algo, "fib") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=sort\" class=\"btn %s\">Sorting Algorithms</a>\n", (test_algo && strcmp(test_algo, "sort") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=avl\" class=\"btn %s\">AVL Tree</a>\n", (test_algo && strcmp(test_algo, "avl") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=heap\" class=\"btn %s\">Binary Heap</a>\n", (test_algo && strcmp(test_algo, "heap") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=trie\" class=\"btn %s\">Trie Prefix</a>\n", (test_algo && strcmp(test_algo, "trie") == 0) ? "btn-primary" : "btn-secondary");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=lab&amp;algo=hash\" class=\"btn %s\">Hash Collision</a>\n", (test_algo && strcmp(test_algo, "hash") == 0) ? "btn-primary" : "btn-secondary");
    printf("  </div>\n");

    /* Default or Selected section display */
    if (!test_algo || strcmp(test_algo, "kmp") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>1. Knuth-Morris-Pratt (KMP) Pattern Searching</h3>\n");
        printf("    <p>Constructs the LPS (Longest Prefix Suffix) failure array to achieve O(N + M) substring matching without backtracking.</p>\n");
        printf("    <form action=\"/cgi-bin/shop.cgi\" method=\"GET\" class=\"form-inline mb-3\">\n");
        printf("      <input type=\"hidden\" name=\"action\" value=\"lab\">\n");
        printf("      <input type=\"hidden\" name=\"algo\" value=\"kmp\">\n");
        printf("      <input type=\"text\" name=\"q\" value=\"%s\" class=\"form-control\" placeholder=\"e.g. phone, watch, knit\" required>\n", sample_q ? sample_q : "phone");
        printf("      <button type=\"submit\" class=\"btn btn-primary ml-2\">Run KMP Search</button>\n");
        printf("    </form>\n");

        const char *query = (sample_q && *sample_q) ? sample_q : "phone";
        int m = (int)strlen(query);
        int lps[100];
        if (m > 0 && m < 100) {
            kmp_build_lps(query, lps, m);
            printf("    <h4>LPS Array for Pattern &ldquo;%s&rdquo; (Length %d):</h4>\n", query, m);
            printf("    <table class=\"table-custom mb-3\"><thead><tr><th>Char</th>");
            for (int i = 0; i < m; i++) printf("<th>%c</th>", query[i]);
            printf("</tr></thead><tbody><tr><td><strong>LPS</strong></td>");
            for (int i = 0; i < m; i++) printf("<td>%d</td>", lps[i]);
            printf("</tr></tbody></table>\n");
        }

        int matches[MAX_PRODUCTS];
        int m_count = kmp_search(g_products, g_product_count, query, matches, MAX_PRODUCTS);
        printf("    <p><strong>Matches found in catalog (%d):</strong></p>\n", m_count);
        printf("    <ul>\n");
        for (int i = 0; i < m_count; i++) {
            printf("      <li>#%d — <strong>%s</strong> ($%.2f, %s)</li>\n",
                   g_products[matches[i]].id, g_products[matches[i]].name,
                   g_products[matches[i]].price, g_products[matches[i]].category);
        }
        printf("    </ul>\n");
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "bm") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>2. Boyer-Moore Pattern Searching (Bad Character Heuristic)</h3>\n");
        printf("    <p>Scans the pattern right-to-left and skips non-matching alignments using the precomputed bad character lookup table.</p>\n");
        const char *query = (sample_q && *sample_q) ? sample_q : "laptop";
        int bad_char[256];
        bm_build_bad_char(query, (int)strlen(query), bad_char);

        int matches[MAX_PRODUCTS];
        int m_count = bm_search(g_products, g_product_count, query, matches, MAX_PRODUCTS);
        printf("    <p><strong>Boyer-Moore Results for &ldquo;%s&rdquo; (%d matches):</strong></p>\n", query, m_count);
        printf("    <ul>\n");
        for (int i = 0; i < m_count; i++) {
            printf("      <li>#%d — %s ($%.2f)</li>\n", g_products[matches[i]].id, g_products[matches[i]].name, g_products[matches[i]].price);
        }
        printf("    </ul>\n");
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "jump") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>3. Jump Search by Product ID</h3>\n");
        printf("    <p>Block-jumping algorithm operating on sorted product IDs. Optimal jump step = &radic;N = &radic;%d &approx; %d.</p>\n",
               g_product_count, (int)sqrt((double)g_product_count));
        int target = (test_id > 0) ? test_id : 25;
        int found_idx = jump_search_by_id(g_products, g_product_count, target);
        if (found_idx >= 0) {
            printf("    <div class=\"alert alert-success\">Product ID #%d FOUND at index %d: <strong>%s</strong> ($%.2f)</div>\n",
                   target, found_idx, g_products[found_idx].name, g_products[found_idx].price);
        } else {
            printf("    <div class=\"alert alert-error\">Product ID #%d not found in catalog.</div>\n", target);
        }
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "fib") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>4. Fibonacci Search by Product ID</h3>\n");
        printf("    <p>Divides the sorted array into ranges proportional to Fibonacci numbers using only addition and subtraction.</p>\n");
        int target = (test_id > 0) ? test_id : 30;
        int found_idx = fibonacci_search_by_id(g_products, g_product_count, target);
        if (found_idx >= 0) {
            printf("    <div class=\"alert alert-success\">Fibonacci search located ID #%d at index %d: <strong>%s</strong></div>\n",
                   target, found_idx, g_products[found_idx].name);
        } else {
            printf("    <div class=\"alert alert-error\">Product ID #%d not found.</div>\n", target);
        }
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "sort") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>5. Sorting Algorithm Suite Comparison</h3>\n");
        int idx_price[MAX_PRODUCTS], idx_rating[MAX_PRODUCTS], idx_radix[MAX_PRODUCTS];
        init_indices(idx_price, g_product_count);
        init_indices(idx_rating, g_product_count);
        init_indices(idx_radix, g_product_count);

        merge_sort_by_price(g_products, idx_price, 0, g_product_count - 1, 1);
        quick_sort_by_rating(g_products, idx_rating, 0, g_product_count - 1, 1);
        radix_sort_by_id(g_products, idx_radix, g_product_count);

        printf("    <div class=\"grid grid-3 gap-3\">\n");
        printf("      <div><h4>Merge Sort (Price Ascending)</h4><ol>\n");
        for (int i = 0; i < 5 && i < g_product_count; i++) {
            printf("        <li>$%.2f — %s</li>\n", g_products[idx_price[i]].price, g_products[idx_price[i]].name);
        }
        printf("      </ol></div>\n");

        printf("      <div><h4>Quick Sort (Rating Descending)</h4><ol>\n");
        for (int i = 0; i < 5 && i < g_product_count; i++) {
            printf("        <li>%.1f &starf; — %s</li>\n", g_products[idx_rating[i]].rating, g_products[idx_rating[i]].name);
        }
        printf("      </ol></div>\n");

        printf("      <div><h4>Radix Sort (Product ID Ascending)</h4><ol>\n");
        for (int i = 0; i < 5 && i < g_product_count; i++) {
            printf("        <li>#%d — %s</li>\n", g_products[idx_radix[i]].id, g_products[idx_radix[i]].name);
        }
        printf("      </ol></div>\n");
        printf("    </div>\n");
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "avl") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>6. Self-Balancing AVL Tree (Price Range Index)</h3>\n");
        AVLNode *root = avl_build_from_products(g_products, g_product_count);
        printf("    <p>Tree built with %d products. Root price: $%.2f, Height: %d, Balance Factor: %d.</p>\n",
               g_product_count, root ? root->price : 0.0f, avl_height(root), avl_balance_factor(root));

        int range_ids[50];
        int range_count = 0;
        avl_range_query(root, 20.0f, 50.0f, range_ids, &range_count, 50);

        printf("    <h4>Price Range Query: [$20.00 &ndash; $50.00] (%d products found):</h4>\n", range_count);
        printf("    <ul>\n");
        for (int i = 0; i < range_count && i < 10; i++) {
            int pidx = find_product_by_id(g_products, g_product_count, range_ids[i]);
            if (pidx >= 0) {
                printf("      <li>#%d — %s: $%.2f</li>\n", range_ids[i], g_products[pidx].name, g_products[pidx].price);
            }
        }
        printf("    </ul>\n");
        avl_free(root);
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "heap") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>7. Max Binary Heap (Top-Rated Products)</h3>\n");
        int top5[5];
        int count = heap_get_top_n(g_products, g_product_count, 5, top5);
        printf("    <h4>Top 5 Products Extracted via Max-Heap:</h4>\n");
        printf("    <ol>\n");
        for (int i = 0; i < count; i++) {
            printf("      <li><strong>%s</strong> &mdash; Rating: %.1f &starf; ($%.2f)</li>\n",
                   g_products[top5[i]].name, g_products[top5[i]].rating, g_products[top5[i]].price);
        }
        printf("    </ol>\n");
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "trie") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>8. Standard Trie Prefix Index</h3>\n");
        Trie t;
        trie_build(&t, g_products, g_product_count);
        int matched[10];
        int mc = trie_search_prefix(&t, "lap", matched, 10);
        printf("    <p>Prefix query: <strong>&ldquo;lap&rdquo;</strong> (%d matches):</p>\n", mc);
        printf("    <ul>\n");
        for (int i = 0; i < mc; i++) {
            int pidx = find_product_by_id(g_products, g_product_count, matched[i]);
            if (pidx >= 0) printf("      <li>%s</li>\n", g_products[pidx].name);
        }
        printf("    </ul>\n");
        trie_free(&t);
        printf("  </div>\n");
    }

    if (test_algo && strcmp(test_algo, "hash") == 0) {
        printf("  <div class=\"lab-card\">\n");
        printf("    <h3>9. Hash Table: 4 Collision Resolution Techniques</h3>\n");
        HashTableLinear hl;
        HashTableQuadratic hq;
        HashTableDouble hd;
        HashTableChaining hc;
        hash_build_all(g_products, g_product_count, &hl, &hq, &hd, &hc);

        int target = 25;
        int p1 = 0, p2 = 0, p3 = 0, p4 = 0;
        ht_linear_search(&hl, target, &p1);
        ht_quadratic_search(&hq, target, &p2);
        ht_double_search(&hd, target, &p3);
        ht_chaining_search(&hc, target, &p4);

        printf("    <div class=\"alert alert-info mb-4\">\n");
        printf("      <strong>Probe Count Comparison for Product ID #%d:</strong><br>\n", target);
        printf("      Linear Probing: <strong>%d</strong> probes | Quadratic Probing: <strong>%d</strong> probes | Double Hashing: <strong>%d</strong> probes | Separate Chaining: <strong>%d</strong> probes\n",
               p1, p2, p3, p4);
        printf("    </div>\n");

        html_render_open_address_table(hl.keys, hl.values, HASH_TABLE_SIZE, "1. Linear Probing Table", 8);
        html_render_open_address_table(hq.keys, hq.values, HASH_TABLE_SIZE, "2. Quadratic Probing Table", 8);
        html_render_open_address_table(hd.keys, hd.values, HASH_TABLE_SIZE, "3. Double Hashing Table", 8);
        html_render_chaining_table(&hc, "4. Separate Chaining Table", 8);

        ht_chaining_free(&hc);
        printf("  </div>\n");
    }

    printf("</div>\n");
    html_page_footer();
}

/* -----------------------------------------------------------------------
 * Presentation Helpers: Filter Sidebar, Product Grid, Pagination
 * --------------------------------------------------------------------- */
static void render_search_and_filters(const char *q, const char *category,
                                      float min_p, float max_p, const char *sort,
                                      const char *action_target)
{
    printf("<div class=\"filter-card\">\n");
    printf("  <h3>Filter &amp; Sort</h3>\n");
    printf("  <form action=\"%s\" method=\"GET\">\n", action_target);
    printf("    <input type=\"hidden\" name=\"action\" value=\"%s\">\n", (q && *q) ? "search" : "products");

    /* Search keyword input */
    printf("    <div class=\"form-group mb-3\">\n");
    printf("      <label for=\"filter-q\">Keyword</label>\n");
    printf("      <input type=\"text\" id=\"filter-q\" name=\"q\" value=\"%s\" class=\"form-control\" placeholder=\"e.g. wireless, shirt...\">\n", q ? q : "");
    printf("    </div>\n");

    /* Category selector */
    printf("    <div class=\"form-group mb-3\">\n");
    printf("      <label for=\"filter-cat\">Category</label>\n");
    printf("      <select id=\"filter-cat\" name=\"category\" class=\"form-control\">\n");
    printf("        <option value=\"\">All Categories</option>\n");
    const char *cats[] = {"Electronics", "Fashion", "Books", "Accessories", "Home & Living"};
    for (int i = 0; i < 5; i++) {
        int selected = (category && strcmp(category, cats[i]) == 0);
        printf("        <option value=\"%s\" %s>%s</option>\n", cats[i], selected ? "selected" : "", cats[i]);
    }
    printf("      </select>\n");
    printf("    </div>\n");

    /* Price Range */
    printf("    <div class=\"form-group mb-3\">\n");
    printf("      <label>Price Range ($)</label>\n");
    printf("      <div class=\"d-flex gap-2\">\n");
    printf("        <input type=\"number\" step=\"0.01\" name=\"min_price\" placeholder=\"Min\" value=\"%s\" class=\"form-control\">\n",
           min_p >= 0.0f ? "0" : "");
    printf("        <input type=\"number\" step=\"0.01\" name=\"max_price\" placeholder=\"Max\" value=\"%s\" class=\"form-control\">\n",
           max_p >= 0.0f ? "100" : "");
    printf("      </div>\n");
    printf("    </div>\n");

    /* Sorting Selector */
    printf("    <div class=\"form-group mb-4\">\n");
    printf("      <label for=\"filter-sort\">Sort Order</label>\n");
    printf("      <select id=\"filter-sort\" name=\"sort\" class=\"form-control\">\n");
    printf("        <option value=\"id_asc\" %s>Product ID (Lowest First)</option>\n", (sort && strcmp(sort, "id_asc") == 0) ? "selected" : "");
    printf("        <option value=\"price_asc\" %s>Price: Low to High (Merge Sort)</option>\n", (sort && strcmp(sort, "price_asc") == 0) ? "selected" : "");
    printf("        <option value=\"price_desc\" %s>Price: High to Low (Merge Sort)</option>\n", (sort && strcmp(sort, "price_desc") == 0) ? "selected" : "");
    printf("        <option value=\"rating_desc\" %s>Rating: Highest First (Quick Sort)</option>\n", (sort && strcmp(sort, "rating_desc") == 0) ? "selected" : "");
    printf("      </select>\n");
    printf("    </div>\n");

    printf("    <button type=\"submit\" class=\"btn btn-primary btn-block\">Apply Filters</button>\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-outline-secondary btn-block mt-2\">Reset All</a>\n");
    printf("  </form>\n");
    printf("</div>\n");
}

static void render_product_grid(const int *indices, int count, int page, int per_page,
                                const char *pagination_url_prefix)
{
    if (count == 0) {
        printf("  <div class=\"empty-state py-5 text-center\">\n");
        printf("    <div class=\"empty-state-icon\">&#x1F50D;</div>\n");
        printf("    <h3>No Matching Products Found</h3>\n");
        printf("    <p class=\"text-muted\">Try broadening your search keyword or clearing price filters.</p>\n");
        printf("    <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-primary mt-3\">View All Products</a>\n");
        printf("  </div>\n");
        return;
    }

    int start = (page - 1) * per_page;
    if (start >= count) start = 0;
    int end = start + per_page;
    if (end > count) end = count;

    printf("  <div class=\"products-grid\">\n");
    for (int i = start; i < end; i++) {
        html_product_card(&g_products[indices[i]], 1);
    }
    printf("  </div>\n");

    render_pagination(count, page, per_page, pagination_url_prefix);
}

static void render_pagination(int total_count, int current_page, int per_page,
                              const char *url_prefix)
{
    int total_pages = (total_count + per_page - 1) / per_page;
    if (total_pages <= 1) return;

    printf("  <div class=\"pagination-wrapper mt-4 text-center\">\n");
    printf("    <ul class=\"pagination\">\n");

    if (current_page > 1) {
        printf("      <li><a href=\"%s&amp;page=%d\">&laquo; Prev</a></li>\n", url_prefix, current_page - 1);
    }

    for (int p = 1; p <= total_pages; p++) {
        if (p == current_page) {
            printf("      <li class=\"active\"><span>%d</span></li>\n", p);
        } else {
            printf("      <li><a href=\"%s&amp;page=%d\">%d</a></li>\n", url_prefix, p, p);
        }
    }

    if (current_page < total_pages) {
        printf("      <li><a href=\"%s&amp;page=%d\">Next &raquo;</a></li>\n", url_prefix, current_page + 1);
    }

    printf("    </ul>\n");
    printf("  </div>\n");
}
