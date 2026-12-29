/*
 * products.c — Product data loading and HTML rendering for ShopSmart
 * C99, no dynamic allocation, no external dependencies beyond libc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#include "products.h"

/* -----------------------------------------------------------------------
 * Internal helper: split a CSV line into fields by replacing each comma
 * with '\0' and storing a pointer to each field start.
 * Returns the number of fields found (up to max_fields).
 * WARNING: modifies `line` in-place.
 * --------------------------------------------------------------------- */
static int parse_csv_line(char *line, char **fields, int max_fields)
{
    int count = 0;
    char *p = line;

    if (count < max_fields) {
        fields[count++] = p;
    }

    while (*p && count < max_fields) {
        if (*p == ',') {
            *p = '\0';
            fields[count++] = p + 1;
        }
        p++;
    }

    /* Strip trailing newline from the last field */
    if (count > 0) {
        char *last = fields[count - 1];
        size_t len = strlen(last);
        while (len > 0 && (last[len - 1] == '\n' || last[len - 1] == '\r')) {
            last[--len] = '\0';
        }
    }

    return count;
}

/* -----------------------------------------------------------------------
 * Case-insensitive string comparison (portable, works on Windows).
 * Returns 0 if equal, non-zero otherwise.
 * --------------------------------------------------------------------- */
static int str_icmp(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return (unsigned char)*a - (unsigned char)*b;
        }
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

/* -----------------------------------------------------------------------
 * load_products — Open csv_path, parse each data row into products[].
 * Returns the number of products loaded (0 on error).
 * CSV format (no quoted fields):
 *   id,name,category,price,rating,stock,description,image
 * --------------------------------------------------------------------- */
int load_products(const char *csv_path, Product *products, int max)
{
    FILE *fp;
    char  line[1024];
    int   count = 0;
    int   header_skipped = 0;

    if (!csv_path || !products || max <= 0) {
        return 0;
    }

    fp = fopen(csv_path, "r");
    if (!fp) {
        return 0;
    }

    while (count < max && fgets(line, sizeof(line), fp)) {
        /* Skip blank lines */
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') {
            continue;
        }

        /* Skip the header row (first line, or any line starting with "id") */
        if (!header_skipped) {
            if (strncmp(line, "id", 2) == 0 || strncmp(line, "ID", 2) == 0) {
                header_skipped = 1;
                continue;
            }
            header_skipped = 1; /* treat first non-blank line as header anyway */
            continue;
        }

        char *fields[8];
        char  copy[1024];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';

        int nf = parse_csv_line(copy, fields, 8);
        if (nf < 6) {
            /* Not enough fields — skip malformed row */
            continue;
        }

        Product *pr = &products[count];
        memset(pr, 0, sizeof(Product));

        pr->id    = atoi(fields[0]);
        strncpy(pr->name,     fields[1], MAX_NAME_LEN - 1);
        strncpy(pr->category, fields[2], MAX_CAT_LEN  - 1);
        pr->price  = (float)atof(fields[3]);
        pr->rating = (float)atof(fields[4]);
        pr->stock  = atoi(fields[5]);

        if (nf >= 7) {
            strncpy(pr->description, fields[6], MAX_DESC_LEN - 1);
        }
        if (nf >= 8) {
            strncpy(pr->image, fields[7], MAX_IMG_LEN - 1);
        }

        count++;
    }

    fclose(fp);
    return count;
}

/* -----------------------------------------------------------------------
 * find_product_by_id — Linear scan.
 * Returns the index in products[] or -1 if not found.
 * --------------------------------------------------------------------- */
int find_product_by_id(Product *products, int count, int id)
{
    int i;
    for (i = 0; i < count; i++) {
        if (products[i].id == id) {
            return i;
        }
    }
    return -1;
}

/* -----------------------------------------------------------------------
 * filter_by_category — Case-insensitive category match.
 * Writes matching indices into out_indices[].
 * Returns the number of matches.
 * --------------------------------------------------------------------- */
int filter_by_category(Product *products, int count, const char *category,
                        int *out_indices, int max_out)
{
    int found = 0;
    int i;

    if (!products || !category || !out_indices || max_out <= 0) {
        return 0;
    }

    for (i = 0; i < count && found < max_out; i++) {
        if (str_icmp(products[i].category, category) == 0) {
            out_indices[found++] = i;
        }
    }
    return found;
}

/* -----------------------------------------------------------------------
 * filter_by_price — Range check.
 * Pass -1.0f for min_price or max_price to disable that bound.
 * Writes matching indices into out_indices[].
 * Returns the number of matches.
 * --------------------------------------------------------------------- */
int filter_by_price(Product *products, int count, float min_price, float max_price,
                    int *out_indices, int max_out)
{
    int found = 0;
    int i;

    if (!products || !out_indices || max_out <= 0) {
        return 0;
    }

    for (i = 0; i < count && found < max_out; i++) {
        float p = products[i].price;
        if (min_price >= 0.0f && p < min_price) continue;
        if (max_price >= 0.0f && p > max_price) continue;
        out_indices[found++] = i;
    }
    return found;
}

/* -----------------------------------------------------------------------
 * html_escape — Copy src into dest, replacing HTML special characters with
 * their entity equivalents.  dest will always be NUL-terminated.
 * --------------------------------------------------------------------- */
void html_escape(const char *src, char *dest, int dest_size)
{
    int di = 0;

    if (!src || !dest || dest_size <= 0) {
        return;
    }

    while (*src && di < dest_size - 1) {
        const char *entity = NULL;
        switch (*src) {
            case '&':  entity = "&amp;";  break;
            case '<':  entity = "&lt;";   break;
            case '>':  entity = "&gt;";   break;
            case '"':  entity = "&quot;"; break;
            case '\'': entity = "&#39;";  break;
            default:   break;
        }

        if (entity) {
            int elen = (int)strlen(entity);
            if (di + elen >= dest_size) break;
            memcpy(dest + di, entity, elen);
            di += elen;
        } else {
            dest[di++] = *src;
        }
        src++;
    }
    dest[di] = '\0';
}

/* -----------------------------------------------------------------------
 * html_stars — Print star rating using Unicode star characters.
 * Full stars: ★  Empty stars: ☆
 * --------------------------------------------------------------------- */
void html_stars(float rating)
{
    int full  = (int)rating;           /* floor */
    int empty = 5 - full;
    int i;

    if (full < 0)  full  = 0;
    if (full > 5)  full  = 5;
    if (empty < 0) empty = 0;

    printf("<span class=\"stars\" aria-label=\"%.1f out of 5 stars\">", rating);
    for (i = 0; i < full;  i++) printf("\xe2\x98\x85"); /* ★ UTF-8 */
    for (i = 0; i < empty; i++) printf("\xe2\x98\x86"); /* ☆ UTF-8 */
    printf(" <small>(%.1f)</small></span>", rating);
}

/* -----------------------------------------------------------------------
 * html_stock_label — Print a coloured stock availability badge.
 * --------------------------------------------------------------------- */
void html_stock_label(int stock)
{
    if (stock == 0) {
        printf("<span class=\"stock-label out-of-stock\">Out of Stock</span>\n");
    } else if (stock <= 5) {
        printf("<span class=\"stock-label low-stock\">Low Stock (%d left)</span>\n", stock);
    } else {
        printf("<span class=\"stock-label in-stock\">In Stock</span>\n");
    }
}

/* -----------------------------------------------------------------------
 * html_product_card — Render a complete product card <div>.
 * show_add_to_cart: 1 to show Add-to-Cart form, 0 for View-only.
 * --------------------------------------------------------------------- */
void html_product_card(Product *p, int show_add_to_cart)
{
    char safe_name[MAX_NAME_LEN * 2];
    char safe_cat[MAX_CAT_LEN * 2];
    char safe_desc[MAX_DESC_LEN * 2];

    if (!p) return;

    html_escape(p->name,        safe_name, sizeof(safe_name));
    html_escape(p->category,    safe_cat,  sizeof(safe_cat));
    html_escape(p->description, safe_desc, sizeof(safe_desc));

    /* Card wrapper */
    printf("<div class=\"product-card\">\n");

    /* --- Product image --- */
    printf("  <div class=\"product-image\">\n");
    printf("    <img src=\"%s\" alt=\"%s\""
           " onerror=\"this.src='../assets/images/placeholder.svg'\">\n",
           p->image, safe_name);
    printf("  </div>\n");

    /* --- Product info --- */
    printf("  <div class=\"product-info\">\n");

    /* Category badge */
    printf("    <span class=\"badge\">%s</span>\n", safe_cat);

    /* Name */
    printf("    <h3 class=\"product-name\">%s</h3>\n", safe_name);

    /* ID */
    printf("    <p class=\"product-id\">ID: #%d</p>\n", p->id);

    /* Price */
    printf("    <p class=\"product-price\">$%.2f</p>\n", p->price);

    /* Star rating */
    printf("    <div class=\"product-rating\">\n    ");
    html_stars(p->rating);
    printf("\n    </div>\n");

    /* Stock label */
    printf("    <div class=\"product-stock\">\n    ");
    html_stock_label(p->stock);
    printf("    </div>\n");

    /* --- Action buttons --- */
    printf("    <div class=\"product-actions\">\n");

    /* View Details button */
    printf("      <a href=\"/cgi-bin/shop.cgi?action=details&amp;id=%d\""
           " class=\"btn btn-secondary\">View Details</a>\n", p->id);

    /* Add to Cart */
    if (show_add_to_cart) {
        if (p->stock == 0) {
            /* Disabled button when out of stock */
            printf("      <button class=\"btn btn-primary\" disabled>Out of Stock</button>\n");
        } else {
            printf("      <form action=\"/cgi-bin/shop.cgi\" method=\"POST\""
                   " class=\"add-to-cart-form\">\n");
            printf("        <input type=\"hidden\" name=\"action\" value=\"add_to_cart\">\n");
            printf("        <input type=\"hidden\" name=\"id\" value=\"%d\">\n", p->id);
            printf("        <input type=\"hidden\" name=\"qty\" value=\"1\">\n");
            printf("        <button type=\"submit\" class=\"btn btn-primary\">Add to Cart</button>\n");
            printf("      </form>\n");
        }
    }

    printf("    </div>\n"); /* /.product-actions */
    printf("  </div>\n");   /* /.product-info    */
    printf("</div>\n");     /* /.product-card    */
}
