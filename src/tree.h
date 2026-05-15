#ifndef TREE_H
#define TREE_H

#include <string>
#include <vector>
#include <iostream>

// Parse tree node
struct TreeNode {
    std::string symbol;                  // Grammar symbol at this node
    std::vector<TreeNode*> children;     // Child nodes (empty for terminals/leaves)
    bool isTerminal;                     // Whether this is a terminal (leaf) node

    TreeNode(const std::string& sym, bool terminal = false)
        : symbol(sym), isTerminal(terminal) {}

    ~TreeNode() {
        for (auto* child : children) {
            delete child;
        }
    }

    // Add a child node
    void addChild(TreeNode* child) {
        children.push_back(child);
    }

    // Display the tree with indentation
    void display(std::ostream& out = std::cout, const std::string& prefix = "", bool isLast = true) const;

    // Display in a compact text format
    void displayCompact(std::ostream& out = std::cout, int depth = 0) const;
};

// Parse tree class for convenience
class ParseTree {
public:
    TreeNode* root;

    ParseTree() : root(nullptr) {}

    ~ParseTree() {
        delete root;
    }

    // Display the tree
    void display(std::ostream& out = std::cout) const;

    // Check if tree is empty
    bool isEmpty() const { return root == nullptr; }
};

#endif // TREE_H
