#include <iostream>
#include <algorithm>
#include <vector>

using namespace std;

// AVL 树节点结构
template <typename T>
struct AVLNode{
    T data;
    int height;
    AVLNode *left , *right;
    AVLNode(T value) : data(value) , height(1) , left(nullptr), right(nullptr){};
};

template <typename T>
class AVLTree{
private:
    AVLNode<T>* root;

    // 获取高度
    int getHeight(AVLNode<T>* node){
        return node ? node->height : 0;
    }

    // 计算平衡因子
    int getBalanceFactor(AVLNode<T>* node){
        return node ? getHeight(node->left) - getHeight(node->right) : 0;
    }

    // 更新高度
    void updateHeight(AVLNode<T>* node){
        if(node){
            node->height = 1 + max(getHeight(node->left), getHeight(node->right));
        }
    }

    // 右旋转 (LL Case)
    AVLNode<T>* rightRotate(AVLNode<T>* y){
        AVLNode<T>* x = y->left;
        AVLNode<T>* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);

        return x;
    }

    // 左旋转 (RR Case)
    AVLNode<T>* leftRotate(AVLNode<T>* x){
        AVLNode<T>* y = x->right;
        AVLNode<T>* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);

        return y;
    }

    AVLNode<T>* insert(AVLNode<T>* node , T key){
        if(!node) return new AVLNode<T>(key);

        if(key < node->data)
            node->left = insert(node->left , key);
        else if(key > node->data)
            node->right = insert(node->right , key);
        else
            return node; // 不允许重复键

        updateHeight(node);
        int balance = getBalanceFactor(node);

        // LL Case
        if(balance > 1 && key < node->left->data)
            return rightRotate(node);
        
        // RR Case
        if(balance < -1 && key > node->right->data)
            return leftRotate(node);

        // LR Case
        if(balance > 1 && key > node->right->data){
            node->left = leftRotate(node->left);
            return rightRotate(node);
        }

        // RL Case
        if(balance < -1 && key < node->left->data){
            node->right = rightRotate(node->right);
            return leftRotate(node);
        }

        return node;
    }

    // 找到最小值节点
    AVLNode<T>* getMinValueNode(AVLNode<T>* node){
        AVLNode<T>* current = node;
        while(current->left) current = current->left;
        return current;
    }

    // 递归删除
    AVLNode<T>* remove(AVLNode<T>* root , T key){
        if(!root) return root;
        
        if(key < root->data)
            root->left = remove(root->left , key);
        else if(key > root->data)
            root->right = remove(root->right , key);
        else{
            if(!root->left || !root->right){
                AVLNode<T>* temp = root->left ? root->left : root->right;
                if(!temp){
                    temp = root;
                    root = nullptr;
                }else{
                    *root = *temp;
                }
                delete temp;
            }else{
                AVLNode<T>* temp = getMinValueNode(root->right);
                root->data = temp->data;
                root->right = remove(root->right , temp->data);
            }
        }

        if(!root) return root;

        updateHeight(root);
        int balance = getBalanceFactor(root);

        // LL Case
        if(balance > 1 && getBalanceFactor(root->left) >= 0)
            return rightRotate(root);

        // RR Case
        if(balance < -1 && getBalanceFactor(root->right) <= 0)
            return leftRotate(root);

        // LR Case
        if(balance > 1 && getBalanceFactor(root->left) < 0){
            root->left = leftRotate(root->left);
            return rightRotate(root);
        }

        // RL Case
        if(balance < -1 && getBalanceFactor(root->right) > 0){
            root->right = rightRotate(root->right);
            return leftRotate(root);
        }

        return root;
    }

    void inorder(AVLNode<T>* root){
        if(root){
            inorder(root->left);
            cout << root->data << " ";
            inorder(root->right);
        }
    }
public:
    AVLTree() : root(nullptr){}

    void insert(T key){
        root = insert(root , key);
    }
    void remove(T key){
        root = remove(root , key);
    }
    void display(){
        inorder(root);
        cout << endl;
    }
};

int main() {
    AVLTree<int> tree;
    vector<int> nums = {10, 20, 30, 40, 50, 25};

    cout << "插入数据: 10, 20, 30, 40, 50, 25" << endl;
    for (int x : nums) tree.insert(x);

    cout << "中序遍历结果 (应为升序): ";
    tree.display();

    cout << "删除 30 后: ";
    tree.remove(30);
    tree.display();

    return 0;
}