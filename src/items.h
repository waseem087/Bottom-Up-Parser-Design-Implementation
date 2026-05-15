#ifndef ITEMS_H
#define ITEMS_H

#include "grammar.h"
#include <vector>
#include <set>
#include <string>
#include <map>

// ============================================================
// LR(0) Item: [A -> α • β]
// ============================================================
struct LR0Item {
    int prodIndex;  // Index into grammar's production list
    int dotPos;     // Position of the dot in the RHS (0 = before first symbol)

    bool operator==(const LR0Item& other) const {
        return prodIndex == other.prodIndex && dotPos == other.dotPos;
    }

    bool operator<(const LR0Item& other) const {
        if (prodIndex != other.prodIndex) return prodIndex < other.prodIndex;
        return dotPos < other.dotPos;
    }

    // Get the symbol after the dot (empty string if dot is at end)
    std::string getSymbolAfterDot(const Grammar& g) const;

    // Check if the dot is at the end (reduction item)
    bool isComplete(const Grammar& g) const;

    // Display the item
    std::string toString(const Grammar& g) const;
};

// ============================================================
// LR(1) Item: [A -> α • β, a]
// ============================================================
struct LR1Item {
    int prodIndex;       // Index into grammar's production list
    int dotPos;          // Position of the dot
    std::string lookahead; // Lookahead terminal

    bool operator==(const LR1Item& other) const {
        return prodIndex == other.prodIndex && dotPos == other.dotPos && lookahead == other.lookahead;
    }

    bool operator<(const LR1Item& other) const {
        if (prodIndex != other.prodIndex) return prodIndex < other.prodIndex;
        if (dotPos != other.dotPos) return dotPos < other.dotPos;
        return lookahead < other.lookahead;
    }

    // Get the symbol after the dot
    std::string getSymbolAfterDot(const Grammar& g) const;

    // Check if the dot is at the end
    bool isComplete(const Grammar& g) const;

    // Display the item
    std::string toString(const Grammar& g) const;
};

// ============================================================
// LR(0) Item Set (a state in the DFA)
// ============================================================
struct LR0ItemSet {
    int stateId;
    std::set<LR0Item> items;

    bool operator==(const LR0ItemSet& other) const {
        return items == other.items;
    }

    void display(const Grammar& g, std::ostream& out = std::cout) const;
};

// ============================================================
// LR(1) Item Set (a state in the DFA)
// ============================================================
struct LR1ItemSet {
    int stateId;
    std::set<LR1Item> items;

    bool operator==(const LR1ItemSet& other) const {
        return items == other.items;
    }

    void display(const Grammar& g, std::ostream& out = std::cout) const;
};

// ============================================================
// Canonical Collection Builder
// ============================================================
class ItemSetBuilder {
public:
    // Build the canonical collection of LR(0) item sets
    static std::vector<LR0ItemSet> buildLR0Collection(
        const Grammar& g,
        std::map<std::pair<int, std::string>, int>& gotoMap);

    // Build the canonical collection of LR(1) item sets
    static std::vector<LR1ItemSet> buildLR1Collection(
        const Grammar& g,
        std::map<std::pair<int, std::string>, int>& gotoMap);

    // LR(0) CLOSURE
    static std::set<LR0Item> lr0Closure(const std::set<LR0Item>& items, const Grammar& g);

    // LR(0) GOTO
    static std::set<LR0Item> lr0Goto(const std::set<LR0Item>& items, const std::string& symbol, const Grammar& g);

    // LR(1) CLOSURE
    static std::set<LR1Item> lr1Closure(const std::set<LR1Item>& items, const Grammar& g);

    // LR(1) GOTO
    static std::set<LR1Item> lr1Goto(const std::set<LR1Item>& items, const std::string& symbol, const Grammar& g);

    // Display all LR(0) item sets
    static void displayLR0Collection(const std::vector<LR0ItemSet>& collection, const Grammar& g, std::ostream& out = std::cout);

    // Display all LR(1) item sets
    static void displayLR1Collection(const std::vector<LR1ItemSet>& collection, const Grammar& g, std::ostream& out = std::cout);
};

#endif // ITEMS_H
