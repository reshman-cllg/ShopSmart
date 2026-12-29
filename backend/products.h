#ifndef PRODUCTS_H
#define PRODUCTS_H

#define MAX_PRODUCTS 200
#define MAX_NAME_LEN 100
#define MAX_CAT_LEN  50
#define MAX_DESC_LEN 500
#define MAX_IMG_LEN  150

typedef struct {
    int   id;
    char  name[MAX_NAME_LEN];
    char  category[MAX_CAT_LEN];
    float price;
    float rating;
    int   stock;
    char  description[MAX_DESC_LEN];
    char  image[MAX_IMG_LEN];
} Product;

/* Load all products from CSV. Returns count loaded. */
int load_products(const char *csv_path, Product *products, int max);

/* Find product by ID. Returns index in array or -1. */
int find_product_by_id(Product *products, int count, int id);

/* Filter products by category. Writes matching indices into out_indices. Returns count. */
int filter_by_category(Product *products, int count, const char *category,
                        int *out_indices, int max_out);

/* Filter by price range (min_price <= price <= max_price, pass -1 to skip). */
int filter_by_price(Product *products, int count, float min_price, float max_price,
                    int *out_indices, int max_out);

/* Generate HTML for a single product card */
void html_product_card(Product *p, int show_add_to_cart);

/* Escape HTML special chars in string src into dest (max dest_size bytes) */
void html_escape(const char *src, char *dest, int dest_size);

/* Generate star rating HTML (★ symbols) */
void html_stars(float rating);

/* Print a stock label */
void html_stock_label(int stock);

#endif /* PRODUCTS_H */
