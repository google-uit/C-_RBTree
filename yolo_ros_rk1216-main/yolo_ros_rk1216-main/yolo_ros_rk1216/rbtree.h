#ifndef RBTREE_H
#define RBTREE_H

#include <functional>
#include <iostream>
#include <memory>

enum Color { RED, BLACK };

template<typename T>
struct RBNode {
    T key;
    Color color;
    RBNode *left, *right, *parent;
    RBNode(const T& k): key(k), color(RED), left(nullptr), right(nullptr), parent(nullptr) {}
};

template<typename T, typename Compare = std::less<T>>
class RBTree {
public:
    RBTree();
    ~RBTree();
    void insert(const T& key);
    bool contains(const T& key) const;
    void inorder(std::function<void(const T&)> visit) const;
private:
    RBNode<T>* root;
    Compare comp;

    void leftRotate(RBNode<T>* x);
    void rightRotate(RBNode<T>* y);
    void insertFixup(RBNode<T>* z);
    RBNode<T>* treeMinimum(RBNode<T>* node) const;
    void inorderHelper(RBNode<T>* node, std::function<void(const T&)> visit) const;
    void deleteSubtree(RBNode<T>* node);
};

// Implementation
template<typename T, typename Compare>
RBTree<T,Compare>::RBTree(): root(nullptr), comp(Compare()) {}

template<typename T, typename Compare>
RBTree<T,Compare>::~RBTree() {
    deleteSubtree(root);
}

template<typename T, typename Compare>
void RBTree<T,Compare>::deleteSubtree(RBNode<T>* node) {
    if (!node) return;
    deleteSubtree(node->left);
    deleteSubtree(node->right);
    delete node;
}

template<typename T, typename Compare>
void RBTree<T,Compare>::leftRotate(RBNode<T>* x) {
    RBNode<T>* y = x->right;
    x->right = y->left;
    if (y->left) y->left->parent = x;
    y->parent = x->parent;
    if (!x->parent) root = y;
    else if (x == x->parent->left) x->parent->left = y;
    else x->parent->right = y;
    y->left = x;
    x->parent = y;
}

template<typename T, typename Compare>
void RBTree<T,Compare>::rightRotate(RBNode<T>* y) {
    RBNode<T>* x = y->left;
    y->left = x->right;
    if (x->right) x->right->parent = y;
    x->parent = y->parent;
    if (!y->parent) root = x;
    else if (y == y->parent->right) y->parent->right = x;
    else y->parent->left = x;
    x->right = y;
    y->parent = x;
}

template<typename T, typename Compare>
void RBTree<T,Compare>::insert(const T& key) {
    RBNode<T>* z = new RBNode<T>(key);
    RBNode<T>* y = nullptr;
    RBNode<T>* x = root;
    while (x) {
        y = x;
        if (comp(z->key, x->key)) x = x->left;
        else x = x->right;
    }
    z->parent = y;
    if (!y) root = z;
    else if (comp(z->key, y->key)) y->left = z;
    else y->right = z;
    z->left = z->right = nullptr;
    z->color = RED;
    insertFixup(z);
}

template<typename T, typename Compare>
void RBTree<T,Compare>::insertFixup(RBNode<T>* z) {
    while (z->parent && z->parent->color == RED) {
        RBNode<T>* gp = z->parent->parent;
        if (!gp) break;
        if (z->parent == gp->left) {
            RBNode<T>* y = gp->right; // uncle
            if (y && y->color == RED) {
                z->parent->color = BLACK;
                y->color = BLACK;
                gp->color = RED;
                z = gp;
            } else {
                if (z == z->parent->right) {
                    z = z->parent;
                    leftRotate(z);
                }
                z->parent->color = BLACK;
                gp->color = RED;
                rightRotate(gp);
            }
        } else {
            RBNode<T>* y = gp->left; // uncle
            if (y && y->color == RED) {
                z->parent->color = BLACK;
                y->color = BLACK;
                gp->color = RED;
                z = gp;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    rightRotate(z);
                }
                z->parent->color = BLACK;
                gp->color = RED;
                leftRotate(gp);
            }
        }
    }
    if (root) root->color = BLACK;
}

template<typename T, typename Compare>
RBNode<T>* RBTree<T,Compare>::treeMinimum(RBNode<T>* node) const {
    while (node && node->left) node = node->left;
    return node;
}

template<typename T, typename Compare>
bool RBTree<T,Compare>::contains(const T& key) const {
    RBNode<T>* x = root;
    while (x) {
        if (!comp(key, x->key) && !comp(x->key, key)) return true;
        if (comp(key, x->key)) x = x->left;
        else x = x->right;
    }
    return false;
}

template<typename T, typename Compare>
void RBTree<T,Compare>::inorder(std::function<void(const T&)> visit) const {
    inorderHelper(root, visit);
}

template<typename T, typename Compare>
void RBTree<T,Compare>::inorderHelper(RBNode<T>* node, std::function<void(const T&)> visit) const {
    if (!node) return;
    inorderHelper(node->left, visit);
    visit(node->key);
    inorderHelper(node->right, visit);
}

#endif // RBTREE_H
