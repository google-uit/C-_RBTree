// avl_demo.cpp
// 简单示例：演示插入、删除和遍历
#include <iostream>
#include "avl_tree.h"

int main() {
    AVLTree<int> tree;
    int values[] = {10, 20, 30, 40, 50, 25};
    for (int v : values) tree.insert(v);

    std::cout << "In-order after inserts: ";
    tree.inOrder([](const int& x){ std::cout << x << ' '; });
    std::cout << "\n";

    std::cout << "Size: " << tree.size() << ", Height: " << tree.height() << "\n";

    std::cout << "Contains 25? " << (tree.contains(25) ? "yes" : "no") << "\n";

    std::cout << "Remove 20 and 30...\n";
    tree.remove(20);
    tree.remove(30);

    std::cout << "In-order after removals: ";
    tree.inOrder([](const int& x){ std::cout << x << ' '; });
    std::cout << "\n";

    std::cout << "Pre-order: ";
    tree.preOrder([](const int& x){ std::cout << x << ' '; });
    std::cout << "\n";

    std::cout << "Post-order: ";
    tree.postOrder([](const int& x){ std::cout << x << ' '; });
    std::cout << "\n";

    std::cout << "Clearing...\n";
    tree.clear();
    std::cout << "Empty? " << (tree.empty() ? "yes" : "no") << "\n";
    return 0;
}
