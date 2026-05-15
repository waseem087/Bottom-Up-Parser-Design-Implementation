#include "tree.h"

// ============================================================
// TreeNode Display (visual tree with box-drawing characters)
// ============================================================

void TreeNode::display(std::ostream& out, const std::string& prefix, bool isLast) const {
    out << prefix;

    if (!prefix.empty()) {
        out << (isLast ? "+-- " : "|-- ");
    }

    if (isTerminal) {
        out << "\"" << symbol << "\"" << std::endl;
    } else {
        out << symbol << std::endl;
    }

    std::string childPrefix = prefix + (isLast ? "    " : "|   ");

    for (size_t i = 0; i < children.size(); i++) {
        bool last = (i == children.size() - 1);
        children[i]->display(out, childPrefix, last);
    }
}

// ============================================================
// TreeNode Compact Display
// ============================================================

void TreeNode::displayCompact(std::ostream& out, int depth) const {
    for (int i = 0; i < depth; i++) out << "  ";

    if (isTerminal) {
        out << "\"" << symbol << "\"" << std::endl;
    } else {
        out << symbol << std::endl;
        for (const auto* child : children) {
            child->displayCompact(out, depth + 1);
        }
    }
}

// ============================================================
// ParseTree Display
// ============================================================

void ParseTree::display(std::ostream& out) const {
    if (root) {
        out << "=== Parse Tree ===" << std::endl;
        root->display(out);
        out << std::endl;
    } else {
        out << "(No parse tree generated)" << std::endl;
    }
}
