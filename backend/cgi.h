#ifndef CGI_H
#define CGI_H

#define MAX_PARAM_LEN 512
#define MAX_PARAMS    50

typedef struct {
    char key[64];
    char value[MAX_PARAM_LEN];
} CGIParam;

typedef struct {
    CGIParam params[MAX_PARAMS];
    int      count;
    char     method[8];   /* GET or POST */
} CGIRequest;

/* Parse the CGI request (reads env vars and stdin) */
void cgi_parse_request(CGIRequest *req);

/* Get parameter value by key. Returns "" if not found. */
const char *cgi_get_param(CGIRequest *req, const char *key);

/* Get parameter as integer. Returns def if missing/invalid. */
int cgi_get_int(CGIRequest *req, const char *key, int def);

/* Get parameter as float. Returns def if missing/invalid. */
float cgi_get_float(CGIRequest *req, const char *key, float def);

/* URL decode a string in-place */
void url_decode(char *str);

/* Send HTTP header. Call once before any output. */
void cgi_send_header(const char *content_type);

/* Send a redirect header */
void cgi_redirect(const char *url);

/* Generate standard HTML page header (doctype, head, nav) */
void html_page_header(const char *title, const char *active_nav);

/* Generate standard HTML page footer */
void html_page_footer(void);

/* Generate an error page */
void html_error_page(const char *message);

/* Get session ID from cookie, or generate new one */
void get_or_create_session(char *session_id, int size);

/* Set session cookie in response */
void set_session_cookie(const char *session_id);

/* Sanitize a string for safe file path use (remove ../ and special chars) */
void sanitize_path(const char *input, char *output, int size);

#endif /* CGI_H */
