#include <iostream>
#include "rbtree.h"

int main() {
    RBTree<int> t;
    int vals[] = {10, 20, 30, 15, 25, 5, 1, 8};
    for (int v : vals) t.insert(v);

    std::cout << "Inorder traversal: ";
    t.inorder([](const int& v){ std::cout << v << ' '; });
    std::cout << std::endl;

    int queries[] = {15, 100, 1, 8};
    for (int q : queries) {
        std::cout << q << (t.contains(q) ? " found\n" : " not found\n");
    }

    return 0;
}
