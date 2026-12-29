/*
 * cgi.c — CGI request parsing, session management, and HTML scaffolding
 * for ShopSmart.  C99, POSIX-compatible, no external dependencies.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#include "cgi.h"

/* -----------------------------------------------------------------------
 * url_decode — Decode a URL-encoded string in-place.
 * Converts '+' to space and %XX hex escapes to the corresponding byte.
 * --------------------------------------------------------------------- */
void url_decode(char *str)
{
    char *read  = str;
    char *write = str;

    if (!str) return;

    while (*read) {
        if (*read == '+') {
            *write++ = ' ';
            read++;
        } else if (*read == '%' && isxdigit((unsigned char)read[1])
                                && isxdigit((unsigned char)read[2])) {
            /* Convert two hex digits to a byte */
            char hex[3] = { read[1], read[2], '\0' };
            *write++ = (char)strtol(hex, NULL, 16);
            read += 3;
        } else {
            *write++ = *read++;
        }
    }
    *write = '\0';
}

/* -----------------------------------------------------------------------
 * cgi_parse_request — Read the CGI environment and populate a CGIRequest.
 * Handles both GET (QUERY_STRING) and POST (stdin via CONTENT_LENGTH).
 * --------------------------------------------------------------------- */
void cgi_parse_request(CGIRequest *req)
{
    char *method;
    char  query[4096];
    char *token;

    if (!req) return;
    memset(req, 0, sizeof(CGIRequest));

    method = getenv("REQUEST_METHOD");
    if (!method) method = "GET";
    strncpy(req->method, method, sizeof(req->method) - 1);
    req->method[sizeof(req->method) - 1] = '\0';

    memset(query, 0, sizeof(query));

    if (strcmp(method, "POST") == 0) {
        char *cl_str = getenv("CONTENT_LENGTH");
        int   cl     = cl_str ? atoi(cl_str) : 0;
        if (cl > 0 && cl < (int)sizeof(query) - 1) {
            int n = (int)fread(query, 1, (size_t)cl, stdin);
            query[n] = '\0';
        }
    } else {
        char *qs = getenv("QUERY_STRING");
        if (qs) {
            strncpy(query, qs, sizeof(query) - 1);
        }
    }

    /* Parse key=value&key=value pairs */
    req->count = 0;
    token = strtok(query, "&");
    while (token && req->count < MAX_PARAMS) {
        char *eq = strchr(token, '=');
        if (eq) {
            int klen = (int)(eq - token);
            if (klen > 0 && klen < 64) {
                CGIParam *par = &req->params[req->count];
                strncpy(par->key, token, (size_t)klen);
                par->key[klen] = '\0';
                strncpy(par->value, eq + 1, MAX_PARAM_LEN - 1);
                par->value[MAX_PARAM_LEN - 1] = '\0';
                url_decode(par->key);
                url_decode(par->value);
                req->count++;
            }
        }
        token = strtok(NULL, "&");
    }
}

/* -----------------------------------------------------------------------
 * cgi_get_param — Return the value of the first parameter with the given
 * key, or an empty string if the key is not present.
 * --------------------------------------------------------------------- */
const char *cgi_get_param(CGIRequest *req, const char *key)
{
    int i;
    if (!req || !key) return "";
    for (i = 0; i < req->count; i++) {
        if (strcmp(req->params[i].key, key) == 0) {
            return req->params[i].value;
        }
    }
    return "";
}

/* -----------------------------------------------------------------------
 * cgi_get_int — Return parameter value converted to int, or def on failure.
 * --------------------------------------------------------------------- */
int cgi_get_int(CGIRequest *req, const char *key, int def)
{
    const char *val = cgi_get_param(req, key);
    if (!val || val[0] == '\0') return def;
    /* Verify that at least one digit is present */
    {
        const char *p = val;
        if (*p == '-' || *p == '+') p++;
        if (!isdigit((unsigned char)*p)) return def;
    }
    return atoi(val);
}

/* -----------------------------------------------------------------------
 * cgi_get_float — Return parameter value converted to float, or def on failure.
 * --------------------------------------------------------------------- */
float cgi_get_float(CGIRequest *req, const char *key, float def)
{
    const char *val = cgi_get_param(req, key);
    if (!val || val[0] == '\0') return def;
    {
        const char *p = val;
        if (*p == '-' || *p == '+') p++;
        if (!isdigit((unsigned char)*p) && *p != '.') return def;
    }
    return (float)atof(val);
}

/* -----------------------------------------------------------------------
 * cgi_send_header — Emit the Content-Type HTTP header followed by the
 * blank line that separates headers from body.  Call exactly once, before
 * any body output.
 * --------------------------------------------------------------------- */
void cgi_send_header(const char *content_type)
{
    printf("Content-Type: %s\r\n\r\n",
           content_type ? content_type : "text/html; charset=utf-8");
}

/* -----------------------------------------------------------------------
 * cgi_redirect — Emit an HTTP redirect Location header.  Call before any
 * body output or cgi_send_header.
 * --------------------------------------------------------------------- */
void cgi_redirect(const char *url)
{
    if (!url) return;
    printf("Location: %s\r\n\r\n", url);
}

/* -----------------------------------------------------------------------
 * set_session_cookie — Emit a Set-Cookie header for the session ID.
 * Must be called BEFORE cgi_send_header.
 * --------------------------------------------------------------------- */
void set_session_cookie(const char *session_id)
{
    if (!session_id) return;
    printf("Set-Cookie: session_id=%s; Path=/; HttpOnly\r\n", session_id);
}

/* -----------------------------------------------------------------------
 * get_or_create_session — Read the existing session cookie or mint a new
 * 32-character hex session ID.  Writes the ID into session_id[size].
 * --------------------------------------------------------------------- */
void get_or_create_session(char *session_id, int size)
{
    char *cookie_header;
    char *found;

    if (!session_id || size < 33) return;

    /* Look for session_id= in the HTTP_COOKIE environment variable */
    cookie_header = getenv("HTTP_COOKIE");
    if (cookie_header) {
        found = strstr(cookie_header, "session_id=");
        if (found) {
            found += 11; /* skip "session_id=" */
            /* Validate: must be 32 alphanumeric characters */
            int i;
            int valid = 1;
            for (i = 0; i < 32; i++) {
                if (!isalnum((unsigned char)found[i])) { valid = 0; break; }
            }
            /* Next char must be end-of-string, ';', or ' ' */
            if (valid && (found[32] == '\0' || found[32] == ';'
                          || found[32] == ' ' || found[32] == ',')) {
                strncpy(session_id, found, 32);
                session_id[32] = '\0';
                return; /* Existing valid session found */
            }
        }
    }

    /* Generate a new 32-character hex session ID */
    srand((unsigned int)time(NULL));
    {
        int i;
        static const char hex_chars[] = "0123456789abcdef";
        for (i = 0; i < 32 && i < size - 1; i++) {
            session_id[i] = hex_chars[rand() % 16];
        }
        session_id[i] = '\0';
    }

    /* Emit the Set-Cookie header for the new session */
    set_session_cookie(session_id);
}

/* -----------------------------------------------------------------------
 * sanitize_path — Copy input to output, keeping only alphanumeric chars
 * plus '_' and '-'.  Strips any ".." sequences to prevent path traversal.
 * --------------------------------------------------------------------- */
void sanitize_path(const char *input, char *output, int size)
{
    const char *src = input;
    int di = 0;

    if (!input || !output || size <= 0) return;

    while (*src && di < size - 1) {
        /* Skip ".." sequences */
        if (src[0] == '.' && src[1] == '.') {
            src += 2;
            continue;
        }
        if (isalnum((unsigned char)*src) || *src == '_' || *src == '-'
            || *src == '/' || *src == '.') {
            /* Allow '/' and single '.' as path separators; still reject '..' above */
            output[di++] = *src;
        }
        src++;
    }
    output[di] = '\0';
}

/* -----------------------------------------------------------------------
 * html_page_header — Emit a full DOCTYPE + <head> + <header> nav +
 * opening <main> tag.  active_nav should match one of:
 *   "home" | "products" | "categories" | "cart"
 * --------------------------------------------------------------------- */
void html_page_header(const char *title, const char *active_nav)
{
    const char *safe_title = title ? title : "ShopSmart";

    /* Determine which nav link is active */
    int is_home  = active_nav && strcmp(active_nav, "home")       == 0;
    int is_prods = active_nav && strcmp(active_nav, "products")   == 0;
    int is_cats  = active_nav && strcmp(active_nav, "categories") == 0;
    int is_cart  = active_nav && strcmp(active_nav, "cart")       == 0;

    printf("<!DOCTYPE html>\n");
    printf("<html lang=\"en\">\n");
    printf("<head>\n");
    printf("  <meta charset=\"UTF-8\">\n");
    printf("  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n");
    printf("  <title>%s – ShopSmart</title>\n", safe_title);
    printf("  <link rel=\"stylesheet\" href=\"/frontend/css/style.css\">\n");
    printf("</head>\n");
    printf("<body>\n");
    printf("\n");
    printf("<header class=\"site-header\">\n");
    printf("  <div class=\"container header-inner\">\n");
    printf("    <a href=\"/cgi-bin/shop.cgi?action=home\" class=\"logo\">\n");
    printf("      <span class=\"logo-name\">ShopSmart</span>\n");
    printf("      <span class=\"logo-tagline\">Search Smarter. Shop Better.</span>\n");
    printf("    </a>\n");
    printf("    <nav class=\"main-nav\" aria-label=\"Main navigation\">\n");
    printf("      <ul class=\"nav-list\">\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=home\"%s>Home</a></li>\n",
           is_home  ? " class=\"active\" aria-current=\"page\"" : "");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products\"%s>Products</a></li>\n",
           is_prods ? " class=\"active\" aria-current=\"page\"" : "");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products#categories\"%s>Categories</a></li>\n",
           is_cats  ? " class=\"active\" aria-current=\"page\"" : "");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=cart\"%s>My Cart</a></li>\n",
           is_cart  ? " class=\"active\" aria-current=\"page\"" : "");
    printf("      </ul>\n");
    printf("    </nav>\n");
    printf("  </div>\n");
    printf("</header>\n");
    printf("\n");
    printf("<main class=\"site-main\">\n");
}

/* -----------------------------------------------------------------------
 * html_page_footer — Emit a 3-column footer and closing body/html tags.
 * --------------------------------------------------------------------- */
void html_page_footer(void)
{
    printf("</main>\n");
    printf("\n");
    printf("<footer class=\"site-footer\">\n");
    printf("  <div class=\"container footer-inner\">\n");
    printf("\n");
    printf("    <div class=\"footer-col\">\n");
    printf("      <h4 class=\"footer-heading\">ShopSmart</h4>\n");
    printf("      <p>Search Smarter. Shop Better.</p>\n");
    printf("      <p>Your one-stop destination for quality products at prices you'll love.</p>\n");
    printf("    </div>\n");
    printf("\n");
    printf("    <div class=\"footer-col\">\n");
    printf("      <h4 class=\"footer-heading\">Quick Links</h4>\n");
    printf("      <ul class=\"footer-links\">\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=home\">Home</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products\">All Products</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Electronics\">Electronics</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Fashion\">Fashion</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=cart\">My Cart</a></li>\n");
    printf("      </ul>\n");
    printf("    </div>\n");
    printf("\n");
    printf("    <div class=\"footer-col\">\n");
    printf("      <h4 class=\"footer-heading\">Categories</h4>\n");
    printf("      <ul class=\"footer-links\">\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Electronics\">&#x1F4BB; Electronics</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Fashion\">&#x1F457; Fashion</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Books\">&#x1F4DA; Books</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Accessories\">&#x231A; Accessories</a></li>\n");
    printf("        <li><a href=\"/cgi-bin/shop.cgi?action=products&amp;category=Home+%%26+Living\">&#x1F3E0; Home &amp; Living</a></li>\n");
    printf("      </ul>\n");
    printf("    </div>\n");
    printf("\n");
    printf("  </div>\n");
    printf("  <div class=\"footer-bottom\">\n");
    printf("    <p class=\"container\">&copy; 2024 ShopSmart. All rights reserved.</p>\n");
    printf("  </div>\n");
    printf("</footer>\n");
    printf("\n");
    printf("</body>\n");
    printf("</html>\n");
}

/* -----------------------------------------------------------------------
 * html_error_page — Emit a styled error page with a "Go Home" button.
 * Calls html_page_header / html_page_footer internally.
 * --------------------------------------------------------------------- */
void html_error_page(const char *message)
{
    char safe_msg[1024];
    const char *msg = message ? message : "An unexpected error occurred.";

    /* Escape the message for safe HTML display */
    {
        const char *s = msg;
        char *d = safe_msg;
        char *end = safe_msg + sizeof(safe_msg) - 1;
        while (*s && d < end) {
            switch (*s) {
                case '&': if (d + 5 < end) { memcpy(d, "&amp;",  5); d += 5; } break;
                case '<': if (d + 4 < end) { memcpy(d, "&lt;",   4); d += 4; } break;
                case '>': if (d + 4 < end) { memcpy(d, "&gt;",   4); d += 4; } break;
                case '"': if (d + 6 < end) { memcpy(d, "&quot;", 6); d += 6; } break;
                default:  *d++ = *s;
            }
            s++;
        }
        *d = '\0';
    }

    html_page_header("Error", "");

    printf("  <section class=\"error-page container\">\n");
    printf("    <div class=\"error-box\">\n");
    printf("      <h1 class=\"error-title\">Oops!</h1>\n");
    printf("      <p class=\"error-message\">%s</p>\n", safe_msg);
    printf("      <a href=\"/cgi-bin/shop.cgi?action=home\" class=\"btn btn-primary\">Go Home</a>\n");
    printf("    </div>\n");
    printf("  </section>\n");

    html_page_footer();
}
