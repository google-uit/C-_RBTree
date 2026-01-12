// avl_tree.h
// 头文件：模板化 AVL 树（头文件内实现，C++17）
#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>

template<typename T, typename Compare = std::less<T>>
class AVLTree {
private:
    struct Node {
        T key;
        Node* left;
        Node* right;
        int height;
        Node(const T& k) : key(k), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root;
    size_t node_count;
    Compare comp;

public:
    AVLTree() : root(nullptr), node_count(0), comp(Compare()) {}
    ~AVLTree() { clear(); }

    // 禁用拷贝/赋值以保持实现简单（需要时可添加深拷贝）
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    void insert(const T& key) { root = insertRec(root, key); }
    void remove(const T& key) { root = removeRec(root, key); }
    bool contains(const T& key) const { return containsRec(root, key); }

    // 遍历
    void inOrder(const std::function<void(const T&)>& visit) const { inOrderRec(root, visit); }
    void preOrder(const std::function<void(const T&)>& visit) const { preOrderRec(root, visit); }
    void postOrder(const std::function<void(const T&)>& visit) const { postOrderRec(root, visit); }

    size_t size() const { return node_count; }
    int height() const { return heightNode(root); }
    bool empty() const { return root == nullptr; }

    void clear() { clearRec(root); root = nullptr; node_count = 0; }

private:
    static int heightNode(Node* n) { return n ? n->height : 0; }

    Node* rightRotate(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;
        x->right = y;
        y->left = T2;
        y->height = 1 + std::max(heightNode(y->left), heightNode(y->right));
        x->height = 1 + std::max(heightNode(x->left), heightNode(x->right));
        return x;
    }

    Node* leftRotate(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;
        y->left = x;
        x->right = T2;
        x->height = 1 + std::max(heightNode(x->left), heightNode(x->right));
        y->height = 1 + std::max(heightNode(y->left), heightNode(y->right));
        return y;
    }

    int getBalance(Node* n) { return n ? (heightNode(n->left) - heightNode(n->right)) : 0; }

    Node* insertRec(Node* node, const T& key) {
        if (!node) {
            ++node_count;
            return new Node(key);
        }

        if (comp(key, node->key))
            node->left = insertRec(node->left, key);
        else if (comp(node->key, key))
            node->right = insertRec(node->right, key);
        else
            return node; // 重复：不插入

        node->height = 1 + std::max(heightNode(node->left), heightNode(node->right));
        int balance = getBalance(node);

        // LL
        if (balance > 1 && comp(key, node->left->key))
            return rightRotate(node);

        // RR
        if (balance < -1 && comp(node->right->key, key))
            return leftRotate(node);

        // LR
        if (balance > 1 && comp(node->left->key, key)) {
            node->left = leftRotate(node->left);
            return rightRotate(node);
        }

        // RL
        if (balance < -1 && comp(key, node->right->key)) {
            node->right = rightRotate(node->right);
            return leftRotate(node);
        }

        return node;
    }

    Node* minValueNode(Node* node) {
        Node* cur = node;
        while (cur && cur->left)
            cur = cur->left;
        return cur;
    }

    Node* removeRec(Node* rootNode, const T& key) {
        if (!rootNode)
            return rootNode;

        if (comp(key, rootNode->key))
            rootNode->left = removeRec(rootNode->left, key);
        else if (comp(rootNode->key, key))
            rootNode->right = removeRec(rootNode->right, key);
        else {
            if (!rootNode->left || !rootNode->right) {
                Node* temp = rootNode->left ? rootNode->left : rootNode->right;
                if (!temp) {
                    temp = rootNode;
                    rootNode = nullptr;
                    delete temp;
                    --node_count;
                } else {
                    *rootNode = *temp;
                    delete temp;
                    --node_count;
                }
            } else {
                Node* temp = minValueNode(rootNode->right);
                rootNode->key = temp->key;
                rootNode->right = removeRec(rootNode->right, temp->key);
            }
        }

        if (!rootNode)
            return rootNode;

        rootNode->height = 1 + std::max(heightNode(rootNode->left), heightNode(rootNode->right));
        int balance = getBalance(rootNode);

        // LL
        if (balance > 1 && getBalance(rootNode->left) >= 0)
            return rightRotate(rootNode);

        // LR
        if (balance > 1 && getBalance(rootNode->left) < 0) {
            rootNode->left = leftRotate(rootNode->left);
            return rightRotate(rootNode);
        }

        // RR
        if (balance < -1 && getBalance(rootNode->right) <= 0)
            return leftRotate(rootNode);

        // RL
        if (balance < -1 && getBalance(rootNode->right) > 0) {
            rootNode->right = rightRotate(rootNode->right);
            return leftRotate(rootNode);
        }

        return rootNode;
    }

    bool containsRec(Node* node, const T& key) const {
        if (!node) return false;
        if (comp(key, node->key)) return containsRec(node->left, key);
        if (comp(node->key, key)) return containsRec(node->right, key);
        return true;
    }

    void inOrderRec(Node* node, const std::function<void(const T&)>& visit) const {
        if (!node) return;
        inOrderRec(node->left, visit);
        visit(node->key);
        inOrderRec(node->right, visit);
    }

    void preOrderRec(Node* node, const std::function<void(const T&)>& visit) const {
        if (!node) return;
        visit(node->key);
        preOrderRec(node->left, visit);
        preOrderRec(node->right, visit);
    }

    void postOrderRec(Node* node, const std::function<void(const T&)>& visit) const {
        if (!node) return;
        postOrderRec(node->left, visit);
        postOrderRec(node->right, visit);
        visit(node->key);
    }

    void clearRec(Node* node) {
        if (!node) return;
        clearRec(node->left);
        clearRec(node->right);
        delete node;
    }
};

#endif // AVL_TREE_H
