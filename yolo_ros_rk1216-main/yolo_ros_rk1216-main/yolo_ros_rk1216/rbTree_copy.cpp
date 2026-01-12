#include <iostream>

using namespace std;

enum Color { RED , BLACK};

struct Node{
    int data;
    Color color;
    Node* left , *right , *parent;

    Node(int data) : data(data) , color(RED) ,left(nullptr) , right(nullptr) , parent(nullptr) {};
};

class RBTree {
private:
    Node* root;
    Node* NIL; // 哨兵节点，代表所有叶子    

    // 左旋
    void leftRotate(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if(y->left != NIL) y->left->parent = x;
        y->parent = x->parent;
        if(x->parent == nullptr) root = y;
        else if(x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    // 右旋
    void rightRotate(Node* y){
        Node* x = y->left;
        y->left = x->right;
        if(x->right != NIL) x->right->parent = y;
        x->parent = y->parent;
        if(y->parent == nullptr) root = x;
        else if(y->parent->left == y) y->parent->left = x;
        else y->parent->right = x;
        x->right = y;
        y->parent = x;

    }

    // 插入后的平衡修复
    void fixInsert(Node* k){
        while(k->parent && k->parent->color == RED) {
            if(k->parent == k->parent->parent->left) {
                Node* u = k->parent->parent->right; // 叔叔节点
                if(u->color == RED){ // 情况 1: 叔叔是红色
                    u->color = BLACK;
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    k = k->parent->parent;
                }else {
                    if(k == k->parent->right){ // 情况 2: 叔叔是黑色，且当前是右孩子
                        k = k->parent;
                        leftRotate(k);
                    }
                    // 情况 3: 叔叔是黑色，且当前是左孩子
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    rightRotate(k->parent->parent);
                }
            }else { // 对称情况
                Node * u = k->parent->parent->left;
                if(u->color == RED){
                    k->parent->color = BLACK;
                    u->color = BLACK;
                    k->parent->parent->color = RED;
                    k = k->parent->parent;
                }else{
                    if(k == k->parent->left){
                        k = k->parent;
                        rightRotate(k);
                    }
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    leftRotate(k->parent->parent);
                }
            }
            if(k == root) break;
        }
        root->color = BLACK;
    }
    
    // 找到以 node 为根的子树中的最小节点
    Node* minimum(Node* node){
        while(node->left != NIL) node = node->left;
        return node;
    }

    // 用 u 替换 v（树的移植操作）
    void transplant(Node* u , Node* v){
        if(u->parent == nullptr) root = v;
        else if(u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        v->parent = u->parent;
    }

    // 删除修复：当 x 节点替代被删除的黑色节点后，修复红黑性质
    void fixDelete(Node* x){
        while(x != root && x->color == BLACK){
            if(x == x->parent->left){
                Node* w = x->parent->right; // x 的兄弟
                // Case 1: 兄弟节点为红色
                if(w->color == RED){
                    w->color = BLACK;
                    x->parent->color = RED;
                    leftRotate(x->parent);
                    // 更新兄弟指针为新的父的右子 
                    w = x->parent->right;
                }
                // Case 2: 兄弟节点的两个子都是黑色
                if(w->left->color == BLACK && w->right->color == BLACK){
                    w->color = RED;
                    x = x->parent;
                }else {
                    // Case 3: 兄弟的近侧子为黑色，远侧子为红色（此处近侧为右子）
                    if(w->right->color == BLACK){
                        w->left->color = BLACK;
                        w->color = RED;
                        rightRotate(w);
                        w = x->parent->right;
                    }
                    // Case 4: 兄弟的远侧子为红色
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    leftRotate(x->parent);
                    // 结束循环：将 x 设为根（或后续循环条件会退出）
                    x == root;
                }

            }else{
                // 对称情况：x 是父的右子，交换左右方向的判断与旋转
                Node* w = x->parent->left;
                // Case 1 对称：兄弟为红色 -> 颜色调整并右旋父，更新兄弟
                if(w->color == RED){
                    w->color = BLACK;
                    x->parent->color = RED;
                    rightRotate(x->parent);
                    w = x->parent->left;
                }
                // Case 2 对称：兄弟的两个子都是黑色 -> 把兄弟染红，问题上推
                if(w->right->color == BLACK && w->left->color == BLACK){
                    w->color = RED;
                    x = x->parent;
                }else{
                    if(w->left->color == BLACK){
                        w->right->color = BLACK;
                        w->color = RED;
                        leftRotate(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    rightRotate(x->parent);
                    x = root;
                }

            } 

        }
        // 最后把 x 设为黑色，清除可能的额外黑
        x->color = BLACK;
    }

    // 销毁子树（用于析构），跳过哨兵 NIL
    void destory(Node* node){
        if(node == NIL) return;
        destory(node->left);
        destory(node->right);
        delete node;
    }

    void inorderHelper(Node* node){
        if(node != NIL){
            inorderHelper(node->left);
            cout << node->data << " ";
            inorderHelper(node->right);
        }
    }

public:
    RBTree() {
        NIL = new Node(0);
        NIL->color = BLACK;
        // 初始化哨兵的指针，避免在修复/遍历中出现未定义的 parent/child
        NIL->left = NIL->right = NIL;
        NIL->parent = nullptr;
        root = NIL;
    }

    void insert(int key) {
        Node* node = new Node(key);
        node->left = NIL;
        node->right = NIL;
        node->parent = nullptr;

        Node* y = nullptr;
        Node* x = root;

        // 找到插入位置
        while(x != NIL) {
            y = x;
            if(node->data < x->data) x = x->left;
            else x = x->right;
        }

        node->parent = y;
        if(y == nullptr) root = node;
        else if(node->data < y->data) y->left = node;
        else y->right = node;

        if(node->parent == nullptr){
            node->color = BLACK;
            return;
        }
        if(node->parent->parent == nullptr) return;

        fixInsert(node); // 修复红黑树性质
    }

    // 删除值为 key 的节点（若存在）
    void remove(int key){
        // 首先查找要删除的节点 z
        Node* z = root;
        while(z != NIL){
            if(key == z->data) break;
            else if(key < z->data) z = z->left;
            else z = z->right;
        }
        if(z == NIL) return; // 未找到，直接返回

        Node* y = z; // 要删除或被替换的节点
        Color yOrangeialColor = y->color;
        Node* x = nullptr; // 用于 fixDelete

        if(z->left == NIL){
            x = z->right;
            transplant(z , z->right);
        }else if(z->right == NIL){
            x = z->left;
            transplant(z , z->left);
        }else{
            // z 有两个孩子，找到后继
            y = minimum(z->right);
            yOrangeialColor = y->color;
            x = y->right;
            if(y->parent == z){
                x->parent = y;
            }else {
                transplant(y , y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z , y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        delete z;
        if(yOrangeialColor == BLACK){
            // 如果被删除的是黑色节点，需要修复
            fixDelete(x);
        }

    }

    void display() { inorderHelper(root) , cout << endl; }

    ~RBTree(){
        destory(root);
        delete NIL;
    }

};

int main() {
    RBTree rbt;
    rbt.insert(10);
    rbt.insert(20);
    rbt.insert(30);
    rbt.insert(15);
    rbt.insert(25);
    rbt.insert(5);
    
    cout << "红黑树中序遍历 (含颜色标识): " << endl;
    rbt.display();

    cout << "删除 20 后：" << endl;
    rbt.remove(20);
    rbt.display();
    
    cout << "删除 10 后：" << endl;
    rbt.remove(10);
    rbt.display();
    return 0;
}