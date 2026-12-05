#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "red-black-tree.h"

static RBNode *allocate_node(void) {
    RBNode *node = malloc(sizeof(RBNode));
    if (node == NULL) {
        fprintf(stderr, "Error: out of memory while creating Red-Black node\n");
        exit(EXIT_FAILURE);
    }

    return node;
}

static RBNode *create_node(RBTree *tree, int key) {
    RBNode *node = allocate_node();

    node->key = key;
    node->color = RB_RED;
    node->left = tree->nil;
    node->right = tree->nil;
    node->parent = tree->nil;
    return node;
}

static void replace_child(RBTree *tree, RBNode *parent, RBNode *old_child, RBNode *new_child) {
    if (parent == tree->nil) {
        tree->root = new_child;
    } else if (parent->left == old_child) {
        parent->left = new_child;
    } else {
        parent->right = new_child;
    }

    new_child->parent = parent;
}

static void rotate_left(RBTree *tree, RBNode *x) {
    RBNode *y = x->right;

    x->right = y->left;
    if (y->left != tree->nil) {
        y->left->parent = x;
    }

    replace_child(tree, x->parent, x, y);

    y->left = x;
    x->parent = y;

    tree->rotations++;
}

static void rotate_right(RBTree *tree, RBNode *y) {
    RBNode *x = y->left;

    y->left = x->right;
    if (x->right != tree->nil) {
        x->right->parent = y;
    }

    replace_child(tree, y->parent, y, x);

    x->right = y;
    y->parent = x;

    tree->rotations++;
}

static void insert_fixup(RBTree *tree, RBNode *node) {
    while (node->parent->color == RB_RED) {
        RBNode *parent = node->parent;
        RBNode *grandparent = parent->parent;

        if (parent == grandparent->left) {
            RBNode *uncle = grandparent->right;

            if (uncle->color == RB_RED) {
                parent->color = RB_BLACK;
                uncle->color = RB_BLACK;
                grandparent->color = RB_RED;
                node = grandparent;
            } else {
                if (node == parent->right) {
                    rotate_left(tree, parent);
                    node = parent;
                    parent = node->parent;
                }

                parent->color = RB_BLACK;
                grandparent->color = RB_RED;
                rotate_right(tree, grandparent);
            }
        } else {
            RBNode *uncle = grandparent->left;

            if (uncle->color == RB_RED) {
                parent->color = RB_BLACK;
                uncle->color = RB_BLACK;
                grandparent->color = RB_RED;
                node = grandparent;
            } else {
                if (node == parent->left) {
                    rotate_right(tree, parent);
                    node = parent;
                    parent = node->parent;
                }

                parent->color = RB_BLACK;
                grandparent->color = RB_RED;
                rotate_left(tree, grandparent);
            }
        }
    }

    tree->root->color = RB_BLACK;
}

static RBNode *find_node(const RBTree *tree, int key) {
    RBNode *current = tree->root;

    while (current != tree->nil && current->key != key) {
        current = key < current->key ? current->left : current->right;
    }

    return current;
}

static RBNode *find_min(const RBTree *tree, RBNode *node) {
    while (node->left != tree->nil) {
        node = node->left;
    }

    return node;
}

static void remove_fixup(RBTree *tree, RBNode *node) {
    while (node != tree->root && node->color == RB_BLACK) {
        RBNode *parent = node->parent;

        if (node == parent->left) {
            RBNode *sibling = parent->right;

            if (sibling->color == RB_RED) {
                sibling->color = RB_BLACK;
                parent->color = RB_RED;
                rotate_left(tree, parent);
                sibling = parent->right;
            }

            if (sibling->left->color == RB_BLACK && sibling->right->color == RB_BLACK) {
                sibling->color = RB_RED;
                node = parent;
            } else {
                if (sibling->right->color == RB_BLACK) {
                    sibling->left->color = RB_BLACK;
                    sibling->color = RB_RED;
                    rotate_right(tree, sibling);
                    sibling = parent->right;
                }

                sibling->color = parent->color;
                parent->color = RB_BLACK;
                sibling->right->color = RB_BLACK;
                rotate_left(tree, parent);
                node = tree->root;
            }
        } else {
            RBNode *sibling = parent->left;

            if (sibling->color == RB_RED) {
                sibling->color = RB_BLACK;
                parent->color = RB_RED;
                rotate_right(tree, parent);
                sibling = parent->left;
            }

            if (sibling->right->color == RB_BLACK && sibling->left->color == RB_BLACK) {
                sibling->color = RB_RED;
                node = parent;
            } else {
                if (sibling->left->color == RB_BLACK) {
                    sibling->right->color = RB_BLACK;
                    sibling->color = RB_RED;
                    rotate_left(tree, sibling);
                    sibling = parent->left;
                }

                sibling->color = parent->color;
                parent->color = RB_BLACK;
                sibling->left->color = RB_BLACK;
                rotate_right(tree, parent);
                node = tree->root;
            }
        }
    }

    node->color = RB_BLACK;
}

static int height_of(const RBTree *tree, const RBNode *node) {
    if (node == tree->nil) {
        return 0;
    }

    int left_height = height_of(tree, node->left);
    int right_height = height_of(tree, node->right);
    return 1 + (left_height > right_height ? left_height : right_height);
}

static int validate_node(const RBTree *tree, const RBNode *node, long long lower, long long upper) {
    if (node == tree->nil) {
        return 1;
    }

    if (node->key <= lower || node->key >= upper) {
        fprintf(stderr, "RB validation failed: key %d breaks the BST property\n", node->key);
        return -1;
    }

    if (node->color != RB_RED && node->color != RB_BLACK) {
        fprintf(stderr, "RB validation failed: node %d is neither red nor black\n", node->key);
        return -1;
    }

    if ((node->left != tree->nil && node->left->parent != node) ||
        (node->right != tree->nil && node->right->parent != node)) {
        fprintf(stderr, "RB validation failed: a child of node %d has a wrong parent pointer\n", node->key);
        return -1;
    }

    if (node->color == RB_RED &&
        (node->left->color == RB_RED || node->right->color == RB_RED)) {
        fprintf(stderr, "RB validation failed: red node %d has a red child\n", node->key);
        return -1;
    }

    int left_black_height = validate_node(tree, node->left, lower, node->key);
    if (left_black_height < 0) {
        return -1;
    }

    int right_black_height = validate_node(tree, node->right, node->key, upper);
    if (right_black_height < 0) {
        return -1;
    }

    if (left_black_height != right_black_height) {
        fprintf(stderr, "RB validation failed: node %d has black heights %d (left) and %d (right)\n",
                node->key, left_black_height, right_black_height);
        return -1;
    }

    return left_black_height + (node->color == RB_BLACK ? 1 : 0);
}

static void free_nodes(RBTree *tree, RBNode *node) {
    if (node == tree->nil) {
        return;
    }

    free_nodes(tree, node->left);
    free_nodes(tree, node->right);
    free(node);
}

void rb_init(RBTree *tree) {
    tree->nil = allocate_node();
    tree->nil->key = 0;
    tree->nil->color = RB_BLACK;
    tree->nil->left = tree->nil;
    tree->nil->right = tree->nil;
    tree->nil->parent = tree->nil;

    tree->root = tree->nil;
    tree->rotations = 0;
}

void rb_insert(RBTree *tree, int key) {
    RBNode *parent = tree->nil;
    RBNode *current = tree->root;

    while (current != tree->nil) {
        if (key == current->key) {
            return;
        }

        parent = current;
        current = key < current->key ? current->left : current->right;
    }

    RBNode *node = create_node(tree, key);
    node->parent = parent;

    if (parent == tree->nil) {
        tree->root = node;
    } else if (key < parent->key) {
        parent->left = node;
    } else {
        parent->right = node;
    }

    insert_fixup(tree, node);
}

bool rb_remove(RBTree *tree, int key) {
    RBNode *target = find_node(tree, key);
    if (target == tree->nil) {
        return false;
    }

    RBNode *moved = target;
    RBColor removed_color = moved->color;
    RBNode *replacement;

    if (target->left == tree->nil) {
        replacement = target->right;
        replace_child(tree, target->parent, target, target->right);
    } else if (target->right == tree->nil) {
        replacement = target->left;
        replace_child(tree, target->parent, target, target->left);
    } else {
        moved = find_min(tree, target->right);
        removed_color = moved->color;
        replacement = moved->right;

        if (moved->parent == target) {
            replacement->parent = moved;
        } else {
            replace_child(tree, moved->parent, moved, moved->right);
            moved->right = target->right;
            moved->right->parent = moved;
        }

        replace_child(tree, target->parent, target, moved);
        moved->left = target->left;
        moved->left->parent = moved;
        moved->color = target->color;
    }

    free(target);

    if (removed_color == RB_BLACK) {
        remove_fixup(tree, replacement);
    }

    tree->nil->parent = tree->nil;
    return true;
}

bool rb_search(const RBTree *tree, int key) {
    const RBNode *current = tree->root;

    while (current != tree->nil) {
        if (key == current->key) {
            return true;
        }

        current = key < current->key ? current->left : current->right;
    }

    return false;
}

int rb_get_height(const RBTree *tree) {
    return height_of(tree, tree->root);
}

long long rb_get_rotations(const RBTree *tree) {
    return tree->rotations;
}

bool rb_validate(const RBTree *tree) {
    if (tree->nil->color != RB_BLACK) {
        fprintf(stderr, "RB validation failed: NIL leaves are not black\n");
        return false;
    }

    if (tree->root->color != RB_BLACK) {
        fprintf(stderr, "RB validation failed: root %d is not black\n", tree->root->key);
        return false;
    }

    if (tree->root != tree->nil && tree->root->parent != tree->nil) {
        fprintf(stderr, "RB validation failed: root %d has a parent\n", tree->root->key);
        return false;
    }

    return validate_node(tree, tree->root, LLONG_MIN, LLONG_MAX) >= 0;
}

void rb_free(RBTree *tree) {
    free_nodes(tree, tree->root);
    free(tree->nil);
    tree->nil = NULL;
    tree->root = NULL;
    tree->rotations = 0;
}
