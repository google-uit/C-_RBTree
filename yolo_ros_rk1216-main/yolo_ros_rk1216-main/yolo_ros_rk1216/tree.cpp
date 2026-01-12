#include <iostream>
#include <stack>
#include <bits/stdc++.h>
#include <windows.h>
using namespace std;

struct Node {
    int data;
    Node* left;
    Node* right;
    Node() : data(0) , left(nullptr) , right(nullptr){};
    Node(int _data) : data(_data) , left(nullptr) , right(nullptr){};
};

void insertNode(Node* parent , Node* l , Node* r) {
    parent->left = l;
    parent->right = r;
}

void preOrder(Node* root) {
    if (root) {
        cout << root->data << " ";
        preOrder(root->left);
        preOrder(root->right);
    }
}
void inOrder(Node* root) {


    
    if (root) {
        inOrder(root->left);
        cout << root->data << " ";
        inOrder(root->right);
    }

}
void lastOrder(Node* root) {
    if (root) {
        lastOrder(root->left);
        lastOrder(root->right);
        cout << root->data << " ";
    }
}

void preOrderByStack(Node* root) {
    if (!root) {
        return ;
    }
    stack<Node*> st;
    while (root || !st.empty()) {
        while (root) {
            cout << root->data << " ";
            st.push(root);
            root = root->left;
        }
        if (!st.empty()) {
            root = st.top();
            st.pop();
            root = root->right;
        }
    }
}
void inOrderByStack(Node* root) {
    if (!root) {
        return ;
    }
    stack<Node*> st;
    while (root || !st.empty()) {
        while (root) {

            st.push(root);
            root = root->left;
        }
        if (!st.empty()) {
            root = st.top();
            cout << root->data << " ";
            st.pop();
            root = root->right;
        }
    }

}

void lastOrderTraversal(Node* root) {
    if (!root) return;
    stack<Node*> st;
    Node* curr = root;
    Node* last = nullptr;

    while (curr || !st.empty()) {
        while (curr) {
            st.push(curr);
            curr = curr->left;
        }
        curr = st.top();
        if (!curr->right || curr->right == last) {
            cout << curr->data << " " ;
            last = curr;
            st.pop();
            curr = nullptr;
        }else {
            curr = curr->right;
        }
    }

}

int main() {
    SetConsoleOutputCP(65001);    // 输出设置为 UTF-8
    SetConsoleCP(65001);          // 输入也设置（可选）
    system("chcp 65001 > nul");   // 静默切换代码页

    Node* A = new Node(1);
    Node* B = new Node(2);
    Node* C = new Node(3);
    Node* D = new Node(4);
    Node* E = new Node(5);
    Node* F = new Node(6);
    Node* G = new Node(7);

    insertNode(A , B , C);
    insertNode(B , D , E);
    insertNode(C , nullptr , F);
    insertNode(F , G , nullptr);

    cout << "前序遍历: " << endl ;
    preOrder(A);
    cout << endl;
    preOrderByStack(A);
    cout << endl;
    cout << "中序遍历: " << endl ;
    inOrder(A);
    cout << endl;
    inOrderByStack(A);
    cout << endl;
    cout << "后序遍历: " << endl ;
    lastOrder(A);
    cout << endl;
    lastOrderTraversal(A);
    return 0;
}