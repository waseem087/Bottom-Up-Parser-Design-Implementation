#include "items.h"

// ============================================================
// LR(0) Item Methods
// ============================================================

std::string LR0Item::getSymbolAfterDot(const Grammar& g) const {
    const Production& prod = g.productions[prodIndex];
    if (dotPos < (int)prod.rhs.size()) {
        return prod.rhs[dotPos];
    }
    return ""; // Dot is at the end
}

bool LR0Item::isComplete(const Grammar& g) const {
    const Production& prod = g.productions[prodIndex];
    return dotPos >= (int)prod.rhs.size();
}

std::string LR0Item::toString(const Grammar& g) const {
    const Production& prod = g.productions[prodIndex];
    std::string result = prod.lhs + " -> ";

    for (int i = 0; i <= (int)prod.rhs.size(); i++) {
        if (i == dotPos) result += "• ";
        if (i < (int)prod.rhs.size()) {
            result += prod.rhs[i] + " ";
        }
    }

    // If RHS is empty (epsilon production), just show the dot
    if (prod.rhs.empty()) {
        result += "• ";
    }

    return result;
}

// ============================================================
// LR(1) Item Methods
// ============================================================

std::string LR1Item::getSymbolAfterDot(const Grammar& g) const {
    const Production& prod = g.productions[prodIndex];
    if (dotPos < (int)prod.rhs.size()) {
        return prod.rhs[dotPos];
    }
    return "";
}

bool LR1Item::isComplete(const Grammar& g) const {
    const Production& prod = g.productions[prodIndex];
    return dotPos >= (int)prod.rhs.size();
}

std::string LR1Item::toString(const Grammar& g) const {
    const Production& prod = g.productions[prodIndex];
    std::string result = "[" + prod.lhs + " -> ";

    for (int i = 0; i <= (int)prod.rhs.size(); i++) {
        if (i == dotPos) result += "• ";
        if (i < (int)prod.rhs.size()) {
            result += prod.rhs[i] + " ";
        }
    }

    if (prod.rhs.empty()) {
        result += "• ";
    }

    result += ", " + lookahead + "]";
    return result;
}

// ============================================================
// Item Set Display
// ============================================================

void LR0ItemSet::display(const Grammar& g, std::ostream& out) const {
    out << "I" << stateId << ":" << std::endl;
    for (const auto& item : items) {
        out << "  " << item.toString(g) << std::endl;
    }
}

void LR1ItemSet::display(const Grammar& g, std::ostream& out) const {
    out << "I" << stateId << ":" << std::endl;
    for (const auto& item : items) {
        out << "  " << item.toString(g) << std::endl;
    }
}

// ============================================================
// LR(0) CLOSURE
// ============================================================

std::set<LR0Item> ItemSetBuilder::lr0Closure(const std::set<LR0Item>& items, const Grammar& g) {
    std::set<LR0Item> closure = items;

    bool changed = true;
    while (changed) {
        changed = false;
        std::set<LR0Item> toAdd;

        for (const auto& item : closure) {
            std::string sym = item.getSymbolAfterDot(g);
            if (sym.empty()) continue;

            // If the symbol after the dot is a non-terminal, add all its productions
            if (g.isNonTerminal(sym)) {
                for (int i = 0; i < (int)g.productions.size(); i++) {
                    if (g.productions[i].lhs == sym) {
                        LR0Item newItem;
                        newItem.prodIndex = i;
                        newItem.dotPos = 0;

                        if (closure.find(newItem) == closure.end()) {
                            toAdd.insert(newItem);
                        }
                    }
                }
            }
        }

        if (!toAdd.empty()) {
            for (const auto& item : toAdd) {
                closure.insert(item);
            }
            changed = true;
        }
    }

    return closure;
}

// ============================================================
// LR(0) GOTO
// ============================================================

std::set<LR0Item> ItemSetBuilder::lr0Goto(const std::set<LR0Item>& items, const std::string& symbol, const Grammar& g) {
    std::set<LR0Item> moved;

    for (const auto& item : items) {
        std::string sym = item.getSymbolAfterDot(g);
        if (sym == symbol) {
            LR0Item newItem;
            newItem.prodIndex = item.prodIndex;
            newItem.dotPos = item.dotPos + 1;
            moved.insert(newItem);
        }
    }

    return lr0Closure(moved, g);
}

// ============================================================
// Build Canonical LR(0) Collection
// ============================================================

std::vector<LR0ItemSet> ItemSetBuilder::buildLR0Collection(
    const Grammar& g,
    std::map<std::pair<int, std::string>, int>& gotoMap)
{
    std::vector<LR0ItemSet> collection;
    gotoMap.clear();

    // Initial state: CLOSURE({S' -> •S})
    LR0Item startItem;
    startItem.prodIndex = 0; // Augmented production
    startItem.dotPos = 0;

    std::set<LR0Item> initialItems = {startItem};
    LR0ItemSet I0;
    I0.stateId = 0;
    I0.items = lr0Closure(initialItems, g);
    collection.push_back(I0);

    // Build all states
    bool changed = true;
    while (changed) {
        changed = false;

        int currentSize = (int)collection.size();
        for (int i = 0; i < currentSize; i++) {
            // Collect all symbols that appear after dots in this state
            std::set<std::string> symbols;
            for (const auto& item : collection[i].items) {
                std::string sym = item.getSymbolAfterDot(g);
                if (!sym.empty()) {
                    symbols.insert(sym);
                }
            }

            // Compute GOTO for each symbol
            for (const auto& sym : symbols) {
                std::set<LR0Item> gotoResult = lr0Goto(collection[i].items, sym, g);

                if (gotoResult.empty()) continue;

                // Check if this state already exists
                int existingState = -1;
                for (int j = 0; j < (int)collection.size(); j++) {
                    if (collection[j].items == gotoResult) {
                        existingState = j;
                        break;
                    }
                }

                if (existingState == -1) {
                    // New state
                    LR0ItemSet newState;
                    newState.stateId = (int)collection.size();
                    newState.items = gotoResult;
                    collection.push_back(newState);
                    gotoMap[{i, sym}] = newState.stateId;
                    changed = true;
                } else {
                    gotoMap[{i, sym}] = existingState;
                }
            }
        }
    }

    return collection;
}

// ============================================================
// LR(1) CLOSURE
// ============================================================

std::set<LR1Item> ItemSetBuilder::lr1Closure(const std::set<LR1Item>& items, const Grammar& g) {
    std::set<LR1Item> closure = items;

    bool changed = true;
    while (changed) {
        changed = false;
        std::set<LR1Item> toAdd;

        for (const auto& item : closure) {
            std::string B = item.getSymbolAfterDot(g);
            if (B.empty() || !g.isNonTerminal(B)) continue;

            const Production& prod = g.productions[item.prodIndex];

            // Build β = symbols after B (i.e., rhs[dotPos+1..end])
            std::vector<std::string> beta;
            for (int i = item.dotPos + 1; i < (int)prod.rhs.size(); i++) {
                beta.push_back(prod.rhs[i]);
            }
            // Append the lookahead to compute FIRST(βa)
            beta.push_back(item.lookahead);

            // Compute FIRST(βa)
            std::set<std::string> firstBetaA = g.firstOfString(beta);

            // For each production B -> γ, add [B -> •γ, b] for each b in FIRST(βa)
            for (int i = 0; i < (int)g.productions.size(); i++) {
                if (g.productions[i].lhs == B) {
                    for (const auto& b : firstBetaA) {
                        if (b == "epsilon") continue; // Skip epsilon

                        LR1Item newItem;
                        newItem.prodIndex = i;
                        newItem.dotPos = 0;
                        newItem.lookahead = b;

                        if (closure.find(newItem) == closure.end()) {
                            toAdd.insert(newItem);
                        }
                    }
                }
            }
        }

        if (!toAdd.empty()) {
            for (const auto& item : toAdd) {
                closure.insert(item);
            }
            changed = true;
        }
    }

    return closure;
}

// ============================================================
// LR(1) GOTO
// ============================================================

std::set<LR1Item> ItemSetBuilder::lr1Goto(const std::set<LR1Item>& items, const std::string& symbol, const Grammar& g) {
    std::set<LR1Item> moved;

    for (const auto& item : items) {
        std::string sym = item.getSymbolAfterDot(g);
        if (sym == symbol) {
            LR1Item newItem;
            newItem.prodIndex = item.prodIndex;
            newItem.dotPos = item.dotPos + 1;
            newItem.lookahead = item.lookahead;
            moved.insert(newItem);
        }
    }

    return lr1Closure(moved, g);
}

// ============================================================
// Build Canonical LR(1) Collection
// ============================================================

std::vector<LR1ItemSet> ItemSetBuilder::buildLR1Collection(
    const Grammar& g,
    std::map<std::pair<int, std::string>, int>& gotoMap)
{
    std::vector<LR1ItemSet> collection;
    gotoMap.clear();

    // Initial state: CLOSURE({[S' -> •S, $]})
    LR1Item startItem;
    startItem.prodIndex = 0;
    startItem.dotPos = 0;
    startItem.lookahead = "$";

    std::set<LR1Item> initialItems = {startItem};
    LR1ItemSet I0;
    I0.stateId = 0;
    I0.items = lr1Closure(initialItems, g);
    collection.push_back(I0);

    // Build all states
    bool changed = true;
    while (changed) {
        changed = false;

        int currentSize = (int)collection.size();
        for (int i = 0; i < currentSize; i++) {
            // Collect all symbols after dots
            std::set<std::string> symbols;
            for (const auto& item : collection[i].items) {
                std::string sym = item.getSymbolAfterDot(g);
                if (!sym.empty()) {
                    symbols.insert(sym);
                }
            }

            // Compute GOTO for each symbol
            for (const auto& sym : symbols) {
                std::set<LR1Item> gotoResult = lr1Goto(collection[i].items, sym, g);

                if (gotoResult.empty()) continue;

                // Check if this state already exists
                int existingState = -1;
                for (int j = 0; j < (int)collection.size(); j++) {
                    if (collection[j].items == gotoResult) {
                        existingState = j;
                        break;
                    }
                }

                if (existingState == -1) {
                    LR1ItemSet newState;
                    newState.stateId = (int)collection.size();
                    newState.items = gotoResult;
                    collection.push_back(newState);
                    gotoMap[{i, sym}] = newState.stateId;
                    changed = true;
                } else {
                    gotoMap[{i, sym}] = existingState;
                }
            }
        }
    }

    return collection;
}

// ============================================================
// Display Collections
// ============================================================

void ItemSetBuilder::displayLR0Collection(const std::vector<LR0ItemSet>& collection, const Grammar& g, std::ostream& out) {
    out << "=== Canonical Collection of LR(0) Items ===" << std::endl;
    out << "Total States: " << collection.size() << std::endl << std::endl;
    for (const auto& state : collection) {
        state.display(g, out);
        out << std::endl;
    }
}

void ItemSetBuilder::displayLR1Collection(const std::vector<LR1ItemSet>& collection, const Grammar& g, std::ostream& out) {
    out << "=== Canonical Collection of LR(1) Items ===" << std::endl;
    out << "Total States: " << collection.size() << std::endl << std::endl;
    for (const auto& state : collection) {
        state.display(g, out);
        out << std::endl;
    }
}
