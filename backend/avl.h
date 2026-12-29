#ifndef AVL_H
#define AVL_H

#include "products.h"

/*
 * AVL TREE MODULE
 * Purpose: Price-based product index for fast range queries.
 * Each node stores a product_id and the price key.
 * Nodes are keyed by price (float). Duplicate prices are allowed
 * (we store a list of product IDs at each node, up to MAX_DUP_IDS).
 */

#define MAX_DUP_IDS 10  /* max products with the same price at one node */

typedef struct AVLNode {
    float price;              /* Key for this node */
    int product_ids[MAX_DUP_IDS]; /* IDs of products at this price */
    int id_count;             /* How many product IDs stored here */
    int height;               /* Height of this node */
    struct AVLNode *left;
    struct AVLNode *right;
} AVLNode;

/* Create a new AVL node with the given price and product_id */
AVLNode *avl_new_node(float price, int product_id);

/* Insert a product into the AVL tree */
AVLNode *avl_insert(AVLNode *root, float price, int product_id);

/* Get height of a node (safe for NULL) */
int avl_height(AVLNode *node);

/* Get balance factor of a node */
int avl_balance_factor(AVLNode *node);

/* Left rotation */
AVLNode *avl_rotate_left(AVLNode *z);

/* Right rotation */
AVLNode *avl_rotate_right(AVLNode *z);

/* Inorder traversal: collect product IDs in price order */
void avl_inorder(AVLNode *root, int *out_ids, int *out_count, int max_out);

/* Range query: collect product IDs where min_price <= price <= max_price */
void avl_range_query(AVLNode *root, float min_price, float max_price,
                     int *out_ids, int *out_count, int max_out);

/* Free all AVL tree nodes */
void avl_free(AVLNode *root);

/* Build AVL tree from product array */
AVLNode *avl_build_from_products(Product *products, int count);

#endif /* AVL_H */
