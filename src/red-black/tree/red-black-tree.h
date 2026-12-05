#ifndef RED_BLACK_TREE_H
#define RED_BLACK_TREE_H

#include <stdbool.h>

typedef enum RBColor {
    RB_RED,
    RB_BLACK
} RBColor;

typedef struct RBNode {
    int key;
    RBColor color;
    struct RBNode *left;
    struct RBNode *right;
    struct RBNode *parent;
} RBNode;

typedef struct RBTree {
    RBNode *root;
    RBNode *nil;
    long long rotations;
} RBTree;

void rb_init(RBTree *tree);

void rb_insert(RBTree *tree, int key);

bool rb_remove(RBTree *tree, int key);

bool rb_search(const RBTree *tree, int key);

int rb_get_height(const RBTree *tree);

long long rb_get_rotations(const RBTree *tree);

bool rb_validate(const RBTree *tree);

void rb_free(RBTree *tree);

#endif
