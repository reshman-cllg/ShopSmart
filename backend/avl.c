/*
 * avl.c — AVL Tree implementation for price-based product indexing.
 *
 * An AVL tree is a self-balancing BST where the height difference
 * (balance factor) between left and right subtrees of any node is
 * at most 1. This guarantees O(log n) insert and search operations.
 *
 * Keys are product prices (float). Duplicate prices are stored at the
 * same node using the product_ids[] array (up to MAX_DUP_IDS entries).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "avl.h"

/* ------------------------------------------------------------------ */
/*  Utility helpers                                                      */
/* ------------------------------------------------------------------ */

/*
 * avl_height — returns the stored height of a node.
 * Returns 0 for a NULL pointer so callers never dereference NULL.
 */
int avl_height(AVLNode *node) {
    if (node == NULL) return 0;
    return node->height;
}

/*
 * avl_balance_factor — left-subtree height minus right-subtree height.
 * A value of +2 means left-heavy (needs right rotation family).
 * A value of -2 means right-heavy (needs left rotation family).
 */
int avl_balance_factor(AVLNode *node) {
    if (node == NULL) return 0;
    return avl_height(node->left) - avl_height(node->right);
}

/* Internal helper: recompute and store a node's height from its children. */
static void avl_update_height(AVLNode *node) {
    int lh = avl_height(node->left);
    int rh = avl_height(node->right);
    node->height = 1 + (lh > rh ? lh : rh);
}

/* ------------------------------------------------------------------ */
/*  Node creation                                                        */
/* ------------------------------------------------------------------ */

/*
 * avl_new_node — allocate and initialise a fresh AVL node.
 * The node starts as a leaf (height=1, no children).
 */
AVLNode *avl_new_node(float price, int product_id) {
    AVLNode *node = (AVLNode *)malloc(sizeof(AVLNode));
    if (node == NULL) {
        fprintf(stderr, "avl_new_node: malloc failed\n");
        return NULL;
    }
    node->price = price;
    memset(node->product_ids, 0, sizeof(node->product_ids));
    node->product_ids[0] = product_id;
    node->id_count = 1;
    node->height = 1;   /* a fresh leaf has height 1 */
    node->left  = NULL;
    node->right = NULL;
    return node;
}

/* ------------------------------------------------------------------ */
/*  Rotations                                                            */
/* ------------------------------------------------------------------ */

/*
 * avl_rotate_right — right rotation around y.
 *
 * Before:          After:
 *      y               x
 *     / \             / \
 *    x   C           A   y
 *   / \                 / \
 *  A   T2              T2   C
 *
 * y is the unbalanced node (balance factor == +2, left-heavy).
 * x becomes the new root of this subtree.
 * T2 (x's right child) is re-attached as y's left child so the BST
 * property is preserved (T2 keys are between x and y).
 * Heights of y and x are updated bottom-up (y first, then x).
 */
AVLNode *avl_rotate_right(AVLNode *y) {
    AVLNode *x  = y->left;   /* x will become the new root */
    AVLNode *T2 = x->right;  /* T2 moves from x's right to y's left */

    /* Perform the rotation */
    x->right = y;
    y->left  = T2;

    /* Update heights — y is now a child of x, so update y first */
    avl_update_height(y);
    avl_update_height(x);

    return x;  /* x is the new subtree root */
}

/*
 * avl_rotate_left — left rotation around z (symmetric to rotate_right).
 *
 * Before:          After:
 *    z                 y
 *   / \               / \
 *  A   y             z   C
 *     / \           / \
 *    T2   C        A   T2
 *
 * z is left-rotated; y becomes the new root.
 * T2 (y's left child) is re-attached as z's right child.
 */
AVLNode *avl_rotate_left(AVLNode *z) {
    AVLNode *y  = z->right;  /* y will become the new root */
    AVLNode *T2 = y->left;   /* T2 moves from y's left to z's right */

    /* Perform the rotation */
    y->left  = z;
    z->right = T2;

    /* Update heights — z is now a child of y, so update z first */
    avl_update_height(z);
    avl_update_height(y);

    return y;  /* y is the new subtree root */
}

/* ------------------------------------------------------------------ */
/*  Insertion with rebalancing                                           */
/* ------------------------------------------------------------------ */

/*
 * avl_insert — standard BST insert followed by AVL rebalancing.
 *
 * Four imbalance cases can occur after insertion:
 *
 *  Case 1 — LL (Left-Left):
 *    Inserted into left subtree of left child → balance factor = +2.
 *    Single right rotation on the unbalanced node fixes it.
 *
 *  Case 2 — RR (Right-Right):
 *    Inserted into right subtree of right child → balance factor = -2.
 *    Single left rotation on the unbalanced node fixes it.
 *
 *  Case 3 — LR (Left-Right):
 *    Inserted into right subtree of left child → balance factor = +2
 *    but left child's balance factor is -1.
 *    Double rotation: left-rotate the left child, then right-rotate.
 *
 *  Case 4 — RL (Right-Left):
 *    Inserted into left subtree of right child → balance factor = -2
 *    but right child's balance factor is +1.
 *    Double rotation: right-rotate the right child, then left-rotate.
 */
AVLNode *avl_insert(AVLNode *root, float price, int product_id) {
    /* 1. Standard BST insertion */
    if (root == NULL) {
        return avl_new_node(price, product_id);
    }

    if (price < root->price) {
        root->left = avl_insert(root->left, price, product_id);
    } else if (price > root->price) {
        root->right = avl_insert(root->right, price, product_id);
    } else {
        /* Duplicate price: add product_id to this node's list */
        if (root->id_count < MAX_DUP_IDS) {
            root->product_ids[root->id_count++] = product_id;
        }
        /* Height unchanged — no rebalancing needed */
        return root;
    }

    /* 2. Update height of this ancestor */
    avl_update_height(root);

    /* 3. Check balance factor to detect imbalance */
    int bf = avl_balance_factor(root);

    /* ---- Case 1: LL — left subtree is too tall, new key went left-left ---- */
    if (bf > 1 && price < root->left->price) {
        return avl_rotate_right(root);
    }

    /* ---- Case 2: RR — right subtree is too tall, new key went right-right -- */
    if (bf < -1 && price > root->right->price) {
        return avl_rotate_left(root);
    }

    /* ---- Case 3: LR — left child is right-heavy ---- */
    if (bf > 1 && price > root->left->price) {
        root->left = avl_rotate_left(root->left);   /* left-rotate left child */
        return avl_rotate_right(root);               /* right-rotate root */
    }

    /* ---- Case 4: RL — right child is left-heavy ---- */
    if (bf < -1 && price < root->right->price) {
        root->right = avl_rotate_right(root->right); /* right-rotate right child */
        return avl_rotate_left(root);                 /* left-rotate root */
    }

    /* Tree is balanced at this node — return unchanged */
    return root;
}

/* ------------------------------------------------------------------ */
/*  Traversal and querying                                               */
/* ------------------------------------------------------------------ */

/*
 * avl_inorder — in-order (left → node → right) traversal.
 * Because the tree is keyed by price, this visits nodes in ascending
 * price order. All product IDs at each node are appended to out_ids[].
 */
void avl_inorder(AVLNode *root, int *out_ids, int *out_count, int max_out) {
    if (root == NULL || *out_count >= max_out) return;

    /* Visit left subtree first (smaller prices) */
    avl_inorder(root->left, out_ids, out_count, max_out);

    /* Collect all product IDs at this node */
    for (int i = 0; i < root->id_count && *out_count < max_out; i++) {
        out_ids[(*out_count)++] = root->product_ids[i];
    }

    /* Visit right subtree (larger prices) */
    avl_inorder(root->right, out_ids, out_count, max_out);
}

/*
 * avl_range_query — collect product IDs whose price falls within
 * [min_price, max_price] (inclusive).
 *
 * Pruning:
 *   - If root->price < min_price, the entire left subtree can be skipped
 *     (all keys there are even smaller).
 *   - If root->price > max_price, the entire right subtree can be skipped.
 * This makes range queries significantly faster than a full traversal.
 */
void avl_range_query(AVLNode *root, float min_price, float max_price,
                     int *out_ids, int *out_count, int max_out) {
    if (root == NULL || *out_count >= max_out) return;

    /* Prune: entire left subtree is below range — skip it */
    if (root->price > min_price) {
        avl_range_query(root->left, min_price, max_price,
                        out_ids, out_count, max_out);
    }

    /* Collect this node if within range */
    if (root->price >= min_price && root->price <= max_price) {
        for (int i = 0; i < root->id_count && *out_count < max_out; i++) {
            out_ids[(*out_count)++] = root->product_ids[i];
        }
    }

    /* Prune: entire right subtree is above range — skip it */
    if (root->price < max_price) {
        avl_range_query(root->right, min_price, max_price,
                        out_ids, out_count, max_out);
    }
}

/* ------------------------------------------------------------------ */
/*  Memory management                                                    */
/* ------------------------------------------------------------------ */

/*
 * avl_free — post-order recursive free (children before parent).
 */
void avl_free(AVLNode *root) {
    if (root == NULL) return;
    avl_free(root->left);
    avl_free(root->right);
    free(root);
}

/* ------------------------------------------------------------------ */
/*  Build from product array                                             */
/* ------------------------------------------------------------------ */

/*
 * avl_build_from_products — insert every product's price into the tree.
 * Returns the new root (may change with each insertion due to rotations).
 */
AVLNode *avl_build_from_products(Product *products, int count) {
    AVLNode *root = NULL;
    for (int i = 0; i < count; i++) {
        root = avl_insert(root, products[i].price, products[i].id);
    }
    return root;
}
