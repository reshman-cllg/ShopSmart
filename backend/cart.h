#ifndef CART_H
#define CART_H

#include "products.h"

/*
 * CART MODULE — File-Based Persistent Shopping Cart
 * Stores each user session's cart in data/carts/<session_id>.csv
 * Format per line: product_id,quantity
 * All price calculations and stock checks use server-side product data.
 */

#define MAX_CART_ITEMS 50
#define CART_DIR       "data/carts/"

typedef struct {
    int product_id;
    int quantity;
} CartItem;

typedef struct {
    CartItem items[MAX_CART_ITEMS];
    int count;
    char session_id[64];
} Cart;

/* Construct sanitized cart file path into dest buffer */
void cart_get_filepath(const char *session_id, char *dest, int dest_size);

/* Initialize an empty cart structure for a session */
void cart_init(Cart *cart, const char *session_id);

/* Load cart from disk. Returns 1 if loaded, 0 if new/empty */
int cart_load(Cart *cart, const char *session_id);

/* Save cart to disk. Returns 1 on success, 0 on file error */
int cart_save(const Cart *cart);

/* Add item to cart with server-side stock validation.
   Returns 1 on success, 0 if product not found, -1 if stock limit reached */
int cart_add_item(Cart *cart, const Product *products, int product_count,
                  int product_id, int qty_to_add);

/* Update quantity of item in cart.
   If new_qty <= 0, the item is removed.
   Returns 1 on success, 0 if item not found, -1 if stock exceeded */
int cart_update_item(Cart *cart, const Product *products, int product_count,
                     int product_id, int new_qty);

/* Remove item completely from cart. Returns 1 if removed, 0 if not found */
int cart_remove_item(Cart *cart, int product_id);

/* Clear entire cart and remove persisted file */
void cart_clear(Cart *cart);

/* Count total quantity of items currently in cart */
int cart_get_total_items(const Cart *cart);

/* Compute total cart price strictly using server-side product catalog prices */
float cart_get_total_price(const Cart *cart, const Product *products, int product_count);

/* Render full HTML shopping cart page or empty-state view */
void html_render_cart_page(const Cart *cart, const Product *products, int product_count,
                           const char *status_message, int is_error);

#endif /* CART_H */
