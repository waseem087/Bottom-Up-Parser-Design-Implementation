#include "parsing_table.h"
#include <iomanip>
#include <algorithm>

// ============================================================
// Action Display
// ============================================================

std::string Action::toString() const {
    switch (type) {
        case ACTION_SHIFT:  return "s" + std::to_string(value);
        case ACTION_REDUCE: return "r" + std::to_string(value);
        case ACTION_ACCEPT: return "acc";
        case ACTION_ERROR:  return "";
        default: return "";
    }
}

// ============================================================
// Set Action with Conflict Detection
// ============================================================

void ParsingTable::setAction(int state, const std::string& terminal, const Action& action, const Grammar& /*g*/) {
    auto key = std::make_pair(state, terminal);
    auto it = actionTable.find(key);

    if (it != actionTable.end() && !(it->second == action)) {
        // Conflict detected!
        isValid = false;

        Conflict conflict;
        conflict.state = state;
        conflict.symbol = terminal;
        conflict.action1 = it->second;
        conflict.action2 = action;

        // Determine conflict type
        if ((it->second.type == ACTION_SHIFT && action.type == ACTION_REDUCE) ||
            (it->second.type == ACTION_REDUCE && action.type == ACTION_SHIFT)) {
            conflict.description = "Shift/Reduce conflict in state " + std::to_string(state)
                + " on symbol '" + terminal + "': "
                + it->second.toString() + " vs " + action.toString();

            // Resolve S/R conflict: prefer shift (common convention)
            if (action.type == ACTION_SHIFT) {
                actionTable[key] = action;
            }
        } else if (it->second.type == ACTION_REDUCE && action.type == ACTION_REDUCE) {
            conflict.description = "Reduce/Reduce conflict in state " + std::to_string(state)
                + " on symbol '" + terminal + "': "
                + it->second.toString() + " vs " + action.toString();

            // Resolve R/R conflict: prefer the production with smaller index
            if (action.value < it->second.value) {
                actionTable[key] = action;
            }
        } else {
            conflict.description = "Conflict in state " + std::to_string(state)
                + " on symbol '" + terminal + "': "
                + it->second.toString() + " vs " + action.toString();
        }

        conflicts.push_back(conflict);
    } else {
        actionTable[key] = action;
    }
}

// ============================================================
// Build SLR(1) Parsing Table
// ============================================================

void ParsingTable::buildSLR(const Grammar& g,
                             const std::vector<LR0ItemSet>& lr0Collection,
                             const std::map<std::pair<int, std::string>, int>& gotoMap)
{
    typeName = "SLR(1)";
    numStates = (int)lr0Collection.size();
    actionTable.clear();
    gotoTable.clear();
    conflicts.clear();
    isValid = true;

    for (int i = 0; i < (int)lr0Collection.size(); i++) {
        for (const auto& item : lr0Collection[i].items) {
            const Production& prod = g.productions[item.prodIndex];

            if (!item.isComplete(g)) {
                // Dot is not at the end
                std::string sym = item.getSymbolAfterDot(g);

                if (g.isTerminal(sym)) {
                    // Shift action
                    auto gotoIt = gotoMap.find({i, sym});
                    if (gotoIt != gotoMap.end()) {
                        setAction(i, sym, Action(ACTION_SHIFT, gotoIt->second), g);
                    }
                } else if (g.isNonTerminal(sym)) {
                    // GOTO entry
                    auto gotoIt = gotoMap.find({i, sym});
                    if (gotoIt != gotoMap.end()) {
                        gotoTable[{i, sym}] = gotoIt->second;
                    }
                }
            } else {
                // Dot is at the end - reduce or accept
                if (item.prodIndex == 0) {
                    // S' -> S • : accept on $
                    setAction(i, "$", Action(ACTION_ACCEPT, 0), g);
                } else {
                    // Reduce: for each terminal in FOLLOW(A), add reduce action
                    auto followIt = g.followSets.find(prod.lhs);
                    if (followIt != g.followSets.end()) {
                        for (const auto& terminal : followIt->second) {
                            setAction(i, terminal, Action(ACTION_REDUCE, item.prodIndex), g);
                        }
                    }
                }
            }
        }
    }
}

// ============================================================
// Build LR(1) Parsing Table
// ============================================================

void ParsingTable::buildLR1(const Grammar& g,
                             const std::vector<LR1ItemSet>& lr1Collection,
                             const std::map<std::pair<int, std::string>, int>& gotoMap)
{
    typeName = "LR(1)";
    numStates = (int)lr1Collection.size();
    actionTable.clear();
    gotoTable.clear();
    conflicts.clear();
    isValid = true;

    for (int i = 0; i < (int)lr1Collection.size(); i++) {
        for (const auto& item : lr1Collection[i].items) {


            if (!item.isComplete(g)) {
                std::string sym = item.getSymbolAfterDot(g);

                if (g.isTerminal(sym)) {
                    // Shift action
                    auto gotoIt = gotoMap.find({i, sym});
                    if (gotoIt != gotoMap.end()) {
                        setAction(i, sym, Action(ACTION_SHIFT, gotoIt->second), g);
                    }
                } else if (g.isNonTerminal(sym)) {
                    // GOTO entry
                    auto gotoIt = gotoMap.find({i, sym});
                    if (gotoIt != gotoMap.end()) {
                        gotoTable[{i, sym}] = gotoIt->second;
                    }
                }
            } else {
                if (item.prodIndex == 0) {
                    // S' -> S • with lookahead $ : accept
                    if (item.lookahead == "$") {
                        setAction(i, "$", Action(ACTION_ACCEPT, 0), g);
                    }
                } else {
                    // Reduce ONLY on the specific lookahead (key difference from SLR)
                    setAction(i, item.lookahead, Action(ACTION_REDUCE, item.prodIndex), g);
                }
            }
        }
    }
}

// ============================================================
// Table Lookup
// ============================================================

Action ParsingTable::getAction(int state, const std::string& terminal) const {
    auto it = actionTable.find({state, terminal});
    if (it != actionTable.end()) {
        return it->second;
    }
    return Action(ACTION_ERROR, -1);
}

int ParsingTable::getGoto(int state, const std::string& nonTerminal) const {
    auto it = gotoTable.find({state, nonTerminal});
    if (it != gotoTable.end()) {
        return it->second;
    }
    return -1;
}

// ============================================================
// Display Parsing Table
// ============================================================

void ParsingTable::display(const Grammar& g, std::ostream& out) const {
    out << "=== " << typeName << " Parsing Table ===" << std::endl;
    out << "States: " << numStates << std::endl;

    if (!isValid) {
        out << "WARNING: Grammar is NOT " << typeName << "! Conflicts detected." << std::endl;
    }

    // Get sorted terminals and non-terminals
    std::vector<std::string> terms = g.getSortedTerminals();
    std::vector<std::string> nonTerms = g.getSortedNonTerminals();

    // Remove augmented start from non-terminals for display (usually not needed in GOTO)
    nonTerms.erase(std::remove(nonTerms.begin(), nonTerms.end(), g.startSymbol), nonTerms.end());

    // Calculate column widths
    int stateWidth = 8;
    int colWidth = 10;

    // Header
    out << std::left << std::setw(stateWidth) << "State";
    out << "| ";
    for (const auto& t : terms) {
        out << std::setw(colWidth) << t;
    }
    out << "| ";
    for (const auto& nt : nonTerms) {
        out << std::setw(colWidth) << nt;
    }
    out << std::endl;

    // Separator
    out << std::string(stateWidth, '-') << "+";
    out << std::string(terms.size() * colWidth + 1, '-') << "+";
    out << std::string(nonTerms.size() * colWidth + 1, '-');
    out << std::endl;

    // Table rows
    for (int i = 0; i < numStates; i++) {
        out << std::left << std::setw(stateWidth) << ("I" + std::to_string(i));
        out << "| ";
        for (const auto& t : terms) {
            Action act = getAction(i, t);
            out << std::setw(colWidth) << act.toString();
        }
        out << "| ";
        for (const auto& nt : nonTerms) {
            int g_val = getGoto(i, nt);
            if (g_val >= 0) {
                out << std::setw(colWidth) << g_val;
            } else {
                out << std::setw(colWidth) << "";
            }
        }
        out << std::endl;
    }
    out << std::endl;
}

// ============================================================
// Display Conflicts
// ============================================================

void ParsingTable::displayConflicts(std::ostream& out) const {
    if (conflicts.empty()) {
        out << "No conflicts detected. Grammar is " << typeName << "." << std::endl;
    } else {
        out << "=== Conflicts in " << typeName << " Table ===" << std::endl;
        out << "Total conflicts: " << conflicts.size() << std::endl;
        for (size_t i = 0; i < conflicts.size(); i++) {
            out << "  " << (i + 1) << ". " << conflicts[i].description << std::endl;
        }
    }
    out << std::endl;
}
