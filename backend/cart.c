/*
 * cart.c — File-based shopping cart management with server-side validation
 * C99 standard, fully commented.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cart.h"
#include "cgi.h"

/* -----------------------------------------------------------------------
 * cart_get_filepath — Safely build file path data/carts/<session_id>.csv
 * Sanitizes session_id to alphanumeric chars only to prevent traversal.
 * --------------------------------------------------------------------- */
void cart_get_filepath(const char *session_id, char *dest, int dest_size)
{
    char clean_id[64] = "guest";
    if (session_id && *session_id) {
        int j = 0;
        for (int i = 0; session_id[i] != '\0' && j < 63; i++) {
            char c = session_id[i];
            if ((c >= 'a' && c <= 'z') ||
                (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') ||
                c == '-' || c == '_') {
                clean_id[j++] = c;
            }
        }
        clean_id[j] = '\0';
    }
    snprintf(dest, dest_size, "%s%s.csv", CART_DIR, clean_id);
}

/* -----------------------------------------------------------------------
 * cart_init — Zero out cart structure.
 * --------------------------------------------------------------------- */
void cart_init(Cart *cart, const char *session_id)
{
    if (!cart) return;
    cart->count = 0;
    memset(cart->items, 0, sizeof(cart->items));
    if (session_id) {
        strncpy(cart->session_id, session_id, sizeof(cart->session_id) - 1);
        cart->session_id[sizeof(cart->session_id) - 1] = '\0';
    } else {
        strcpy(cart->session_id, "default");
    }
}

/* -----------------------------------------------------------------------
 * cart_load — Read session's cart CSV from disk.
 * Format per line: product_id,quantity
 * --------------------------------------------------------------------- */
int cart_load(Cart *cart, const char *session_id)
{
    if (!cart) return 0;
    cart_init(cart, session_id);

    char filepath[256];
    cart_get_filepath(cart->session_id, filepath, sizeof(filepath));

    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        return 0; /* New or empty cart */
    }

    char line[128];
    while (fgets(line, sizeof(line), fp) && cart->count < MAX_CART_ITEMS) {
        int pid = 0;
        int qty = 0;
        if (sscanf(line, "%d,%d", &pid, &qty) == 2) {
            if (pid > 0 && qty > 0) {
                cart->items[cart->count].product_id = pid;
                cart->items[cart->count].quantity = qty;
                cart->count++;
            }
        }
    }
    fclose(fp);
    return cart->count > 0 ? 1 : 0;
}

/* -----------------------------------------------------------------------
 * cart_save — Persist current cart items to data/carts/<session_id>.csv
 * --------------------------------------------------------------------- */
int cart_save(const Cart *cart)
{
    if (!cart) return 0;

    char filepath[256];
    cart_get_filepath(cart->session_id, filepath, sizeof(filepath));

    if (cart->count == 0) {
        /* If cart is empty, remove the file from disk */
        remove(filepath);
        return 1;
    }

    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        return 0;
    }

    for (int i = 0; i < cart->count; i++) {
        fprintf(fp, "%d,%d\n", cart->items[i].product_id, cart->items[i].quantity);
    }
    fclose(fp);
    return 1;
}

/* -----------------------------------------------------------------------
 * cart_add_item — Add or increment an item with stock verification.
 * --------------------------------------------------------------------- */
int cart_add_item(Cart *cart, const Product *products, int product_count,
                  int product_id, int qty_to_add)
{
    if (!cart || !products || qty_to_add <= 0) return 0;

    /* Verify product exists in catalog */
    int idx = -1;
    for (int i = 0; i < product_count; i++) {
        if (products[i].id == product_id) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return 0; /* Product not found */

    int current_stock = products[idx].stock;
    if (current_stock <= 0) return -1; /* Out of stock */

    /* Check if already in cart */
    for (int i = 0; i < cart->count; i++) {
        if (cart->items[i].product_id == product_id) {
            int desired = cart->items[i].quantity + qty_to_add;
            if (desired > current_stock) {
                cart->items[i].quantity = current_stock;
                cart_save(cart);
                return -1; /* Capped at max stock */
            }
            cart->items[i].quantity = desired;
            cart_save(cart);
            return 1;
        }
    }

    /* New item in cart */
    if (cart->count >= MAX_CART_ITEMS) return 0;

    int actual_qty = (qty_to_add > current_stock) ? current_stock : qty_to_add;
    cart->items[cart->count].product_id = product_id;
    cart->items[cart->count].quantity = actual_qty;
    cart->count++;
    cart_save(cart);

    return (qty_to_add > current_stock) ? -1 : 1;
}

/* -----------------------------------------------------------------------
 * cart_update_item — Set explicit quantity. If <= 0, remove.
 * --------------------------------------------------------------------- */
int cart_update_item(Cart *cart, const Product *products, int product_count,
                     int product_id, int new_qty)
{
    if (!cart || !products) return 0;

    if (new_qty <= 0) {
        return cart_remove_item(cart, product_id);
    }

    /* Find stock limit */
    int current_stock = 999;
    for (int i = 0; i < product_count; i++) {
        if (products[i].id == product_id) {
            current_stock = products[i].stock;
            break;
        }
    }

    for (int i = 0; i < cart->count; i++) {
        if (cart->items[i].product_id == product_id) {
            if (new_qty > current_stock) {
                cart->items[i].quantity = current_stock;
                cart_save(cart);
                return -1;
            }
            cart->items[i].quantity = new_qty;
            cart_save(cart);
            return 1;
        }
    }
    return 0;
}

/* -----------------------------------------------------------------------
 * cart_remove_item — Remove an item from the cart array.
 * --------------------------------------------------------------------- */
int cart_remove_item(Cart *cart, int product_id)
{
    if (!cart) return 0;

    int found = -1;
    for (int i = 0; i < cart->count; i++) {
        if (cart->items[i].product_id == product_id) {
            found = i;
            break;
        }
    }
    if (found < 0) return 0;

    /* Shift remaining left */
    for (int i = found; i < cart->count - 1; i++) {
        cart->items[i] = cart->items[i + 1];
    }
    cart->count--;
    cart_save(cart);
    return 1;
}

/* -----------------------------------------------------------------------
 * cart_clear — Empty the cart completely.
 * --------------------------------------------------------------------- */
void cart_clear(Cart *cart)
{
    if (!cart) return;
    cart->count = 0;
    cart_save(cart);
}

/* -----------------------------------------------------------------------
 * Calculations
 * --------------------------------------------------------------------- */
int cart_get_total_items(const Cart *cart)
{
    if (!cart) return 0;
    int total = 0;
    for (int i = 0; i < cart->count; i++) {
        total += cart->items[i].quantity;
    }
    return total;
}

float cart_get_total_price(const Cart *cart, const Product *products, int product_count)
{
    if (!cart || !products) return 0.0f;
    float total = 0.0f;

    for (int i = 0; i < cart->count; i++) {
        int pid = cart->items[i].product_id;
        int qty = cart->items[i].quantity;
        for (int p = 0; p < product_count; p++) {
            if (products[p].id == pid) {
                total += products[p].price * (float)qty;
                break;
            }
        }
    }
    return total;
}

/* -----------------------------------------------------------------------
 * HTML Cart Page View Renderer
 * --------------------------------------------------------------------- */
void html_render_cart_page(const Cart *cart, const Product *products, int product_count,
                           const char *status_message, int is_error)
{
    printf("<div class=\"cart-container\">\n");
    printf("  <div class=\"cart-header\">\n");
    printf("    <h2>Shopping Cart</h2>\n");
    printf("    <p class=\"text-muted\">Review your selected items before proceeding to checkout.</p>\n");
    printf("  </div>\n");

    /* Status / notification banner if any */
    if (status_message && *status_message) {
        printf("  <div class=\"alert %s\">%s</div>\n",
               is_error ? "alert-error" : "alert-success", status_message);
    }

    if (!cart || cart->count == 0) {
        /* Empty cart state */
        printf("  <div class=\"empty-state\">\n");
        printf("    <div class=\"empty-state-icon\">&#128722;</div>\n");
        printf("    <h3>Your Cart is Currently Empty</h3>\n");
        printf("    <p>Looks like you haven't added anything to your cart yet.</p>\n");
        printf("    <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-primary mt-3\">Explore Products</a>\n");
        printf("  </div>\n");
        printf("</div>\n");
        return;
    }

    /* Cart items table */
    printf("  <div class=\"cart-layout\">\n");
    printf("    <div class=\"cart-table-wrapper\">\n");
    printf("      <table class=\"cart-table\">\n");
    printf("        <thead>\n");
    printf("          <tr>\n");
    printf("            <th>Product</th>\n");
    printf("            <th>Unit Price</th>\n");
    printf("            <th>Quantity</th>\n");
    printf("            <th>Subtotal</th>\n");
    printf("            <th>Actions</th>\n");
    printf("          </tr>\n");
    printf("        </thead>\n");
    printf("        <tbody>\n");

    float grand_total = 0.0f;

    for (int i = 0; i < cart->count; i++) {
        int pid = cart->items[i].product_id;
        int qty = cart->items[i].quantity;

        const Product *prod = NULL;
        for (int p = 0; p < product_count; p++) {
            if (products[p].id == pid) {
                prod = &products[p];
                break;
            }
        }

        if (!prod) continue;

        float subtotal = prod->price * (float)qty;
        grand_total += subtotal;

        printf("          <tr>\n");
        printf("            <td>\n");
        printf("              <div class=\"cart-product-cell\">\n");
        printf("                <img src=\"%s\" alt=\"%s\" class=\"cart-thumb\">\n", prod->image, prod->name);
        printf("                <div>\n");
        printf("                  <strong><a href=\"/cgi-bin/shop.cgi?action=details&id=%d\">%s</a></strong>\n", prod->id, prod->name);
        printf("                  <div class=\"text-muted small\">ID: #%d | Category: %s</div>\n", prod->id, prod->category);
        printf("                </div>\n");
        printf("              </div>\n");
        printf("            </td>\n");
        printf("            <td>$%.2f</td>\n", prod->price);
        printf("            <td>\n");
        printf("              <div class=\"qty-controls\">\n");
        /* Decrement form */
        printf("                <form action=\"/cgi-bin/shop.cgi\" method=\"POST\" class=\"inline-form\">\n");
        printf("                  <input type=\"hidden\" name=\"action\" value=\"update_cart\">\n");
        printf("                  <input type=\"hidden\" name=\"id\" value=\"%d\">\n", prod->id);
        printf("                  <input type=\"hidden\" name=\"qty\" value=\"%d\">\n", qty - 1);
        printf("                  <button type=\"submit\" class=\"btn-qty-mini\">&minus;</button>\n");
        printf("                </form>\n");
        printf("                <span class=\"qty-display\">%d</span>\n", qty);
        /* Increment form */
        printf("                <form action=\"/cgi-bin/shop.cgi\" method=\"POST\" class=\"inline-form\">\n");
        printf("                  <input type=\"hidden\" name=\"action\" value=\"update_cart\">\n");
        printf("                  <input type=\"hidden\" name=\"id\" value=\"%d\">\n", prod->id);
        printf("                  <input type=\"hidden\" name=\"qty\" value=\"%d\">\n", qty + 1);
        printf("                  <button type=\"submit\" class=\"btn-qty-mini\" %s>&plus;</button>\n",
               (qty >= prod->stock) ? "disabled title=\"Max stock reached\"" : "");
        printf("                </form>\n");
        printf("              </div>\n");
        printf("            </td>\n");
        printf("            <td><strong>$%.2f</strong></td>\n", subtotal);
        printf("            <td>\n");
        /* Remove button form */
        printf("              <form action=\"/cgi-bin/shop.cgi\" method=\"POST\" class=\"inline-form\">\n");
        printf("                <input type=\"hidden\" name=\"action\" value=\"remove_from_cart\">\n");
        printf("                <input type=\"hidden\" name=\"id\" value=\"%d\">\n", prod->id);
        printf("                <button type=\"submit\" class=\"btn-link-danger\">&times; Remove</button>\n");
        printf("              </form>\n");
        printf("            </td>\n");
        printf("          </tr>\n");
    }

    printf("        </tbody>\n");
    printf("      </table>\n");

    /* Cart footer action buttons */
    printf("      <div class=\"cart-actions-row\">\n");
    printf("        <a href=\"/cgi-bin/shop.cgi?action=products\" class=\"btn btn-secondary\">&larr; Continue Shopping</a>\n");
    printf("        <form action=\"/cgi-bin/shop.cgi\" method=\"POST\" class=\"inline-form\">\n");
    printf("          <input type=\"hidden\" name=\"action\" value=\"clear_cart\">\n");
    printf("          <button type=\"submit\" class=\"btn btn-outline-danger\">Clear Cart</button>\n");
    printf("        </form>\n");
    printf("      </div>\n");
    printf("    </div>\n");

    /* Order summary box */
    printf("    <div class=\"order-summary-box\">\n");
    printf("      <h3>Order Summary</h3>\n");
    printf("      <div class=\"summary-line\"><span>Items (%d):</span><span>$%.2f</span></div>\n",
           cart_get_total_items(cart), grand_total);
    printf("      <div class=\"summary-line\"><span>Shipping:</span><span class=\"text-success\">Free</span></div>\n");
    printf("      <div class=\"summary-line\"><span>Estimated Tax:</span><span>$0.00</span></div>\n");
    printf("      <hr>\n");
    printf("      <div class=\"summary-total\"><span>Total:</span><strong>$%.2f</strong></div>\n", grand_total);
    printf("      <div class=\"checkout-notice mt-3\">\n");
    printf("        <button type=\"button\" class=\"btn btn-primary btn-block\" disabled>Proceed to Checkout</button>\n");
    printf("        <p class=\"small text-muted text-center mt-2\">Commercial payment gateway demo mode active.</p>\n");
    printf("      </div>\n");
    printf("    </div>\n");
    printf("  </div>\n");
    printf("</div>\n");
}
