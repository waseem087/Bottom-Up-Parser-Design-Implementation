#include "grammar.h"
#include <cctype>

// ============================================================
// Production methods
// ============================================================

std::string Production::toString() const {
    std::string result = lhs + " -> ";
    if (rhs.empty() || (rhs.size() == 1 && (rhs[0] == "epsilon" || rhs[0] == "@"))) {
        result += "epsilon";
    } else {
        for (size_t i = 0; i < rhs.size(); i++) {
            if (i > 0) result += " ";
            result += rhs[i];
        }
    }
    return result;
}

// ============================================================
// Grammar - File Parsing
// ============================================================

std::string Grammar::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::vector<std::string> Grammar::tokenize(const std::string& s) {
    std::vector<std::string> tokens;
    std::istringstream iss(s);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

void Grammar::parseLine(const std::string& line) {
    std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed[0] == '#') return; // Skip empty lines and comments

    // Find the arrow "->"
    size_t arrowPos = trimmed.find("->");
    if (arrowPos == std::string::npos) {
        std::cerr << "Error: Invalid production format (no '->' found): " << trimmed << std::endl;
        return;
    }

    std::string lhs = trim(trimmed.substr(0, arrowPos));
    std::string rhsStr = trim(trimmed.substr(arrowPos + 2));

    if (lhs.empty()) {
        std::cerr << "Error: Empty LHS in production: " << trimmed << std::endl;
        return;
    }

    // Split RHS by '|' for alternatives
    std::vector<std::string> alternatives;
    std::string current;
    // We need to be careful: '|' as a separator should have spaces around it
    // or be standalone. We split by " | " pattern.
    size_t i = 0;
    while (i < rhsStr.size()) {
        // Check for " | " pattern (pipe with spaces)
        if (rhsStr[i] == '|') {
            // Check if it's a separator (has space before and after, or at start/end)
            bool isSep = true;
            if (i > 0 && rhsStr[i-1] != ' ' && rhsStr[i-1] != '\t') isSep = false;
            if (i + 1 < rhsStr.size() && rhsStr[i+1] != ' ' && rhsStr[i+1] != '\t') isSep = false;
            if (i == 0 || i == rhsStr.size() - 1) isSep = true; // at boundaries

            if (isSep) {
                alternatives.push_back(trim(current));
                current.clear();
                i++;
                continue;
            }
        }
        current += rhsStr[i];
        i++;
    }
    if (!current.empty()) {
        alternatives.push_back(trim(current));
    }

    // Create a production for each alternative
    for (const auto& alt : alternatives) {
        Production prod;
        prod.lhs = lhs;
        prod.id = (int)productions.size();

        std::vector<std::string> tokens = tokenize(alt);
        if (tokens.empty()) {
            // Epsilon production
            prod.rhs.clear(); // Empty RHS represents epsilon
        } else if (tokens.size() == 1 && (tokens[0] == "epsilon" || tokens[0] == "@")) {
            prod.rhs.clear(); // Epsilon production
        } else {
            prod.rhs = tokens;
        }

        productions.push_back(prod);
    }
}

bool Grammar::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open grammar file: " << filename << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        parseLine(line);
    }
    file.close();

    if (productions.empty()) {
        std::cerr << "Error: No productions found in grammar file." << std::endl;
        return false;
    }

    // The start symbol is the LHS of the first production
    startSymbol = productions[0].lhs;

    // Identify terminals and non-terminals
    identifySymbols();

    return true;
}

void Grammar::identifySymbols() {
    nonTerminals.clear();
    terminals.clear();

    // Collect all LHS symbols as non-terminals
    for (const auto& prod : productions) {
        nonTerminals.insert(prod.lhs);
    }

    // Collect all RHS symbols, classify as terminal if not a non-terminal
    for (const auto& prod : productions) {
        for (const auto& sym : prod.rhs) {
            if (nonTerminals.find(sym) == nonTerminals.end()) {
                terminals.insert(sym);
            }
        }
    }

    // Add $ (end marker) to terminals
    terminals.insert("$");
}

// ============================================================
// Grammar - Augmentation
// ============================================================

void Grammar::augment() {
    // Create augmented start symbol
    augmentedStart = startSymbol + "Prime";

    // Make sure augmentedStart doesn't already exist
    while (nonTerminals.find(augmentedStart) != nonTerminals.end()) {
        augmentedStart += "P";
    }

    // Create augmented production: S' -> S
    Production augProd;
    augProd.lhs = augmentedStart;
    augProd.rhs = {startSymbol};
    augProd.id = 0;

    // Renumber existing productions
    for (auto& prod : productions) {
        prod.id++;
    }

    // Insert augmented production at the beginning
    productions.insert(productions.begin(), augProd);

    // Update non-terminals
    nonTerminals.insert(augmentedStart);

    // Update start symbol
    startSymbol = augmentedStart;
}

// ============================================================
// Grammar - FIRST Sets
// ============================================================

void Grammar::computeFirstSets() {
    firstSets.clear();

    // Initialize FIRST sets for terminals
    for (const auto& t : terminals) {
        firstSets[t].insert(t);
    }

    // Initialize empty FIRST sets for non-terminals
    for (const auto& nt : nonTerminals) {
        firstSets[nt] = {};
    }

    // Iterate until no changes
    bool changed = true;
    while (changed) {
        changed = false;

        for (const auto& prod : productions) {
            const std::string& A = prod.lhs;

            if (prod.rhs.empty()) {
                // Epsilon production: add epsilon to FIRST(A)
                if (firstSets[A].find("epsilon") == firstSets[A].end()) {
                    firstSets[A].insert("epsilon");
                    changed = true;
                }
                continue;
            }

            // Process each symbol in RHS
            bool allHaveEpsilon = true;
            for (size_t i = 0; i < prod.rhs.size(); i++) {
                const std::string& sym = prod.rhs[i];

                // Add FIRST(sym) - {epsilon} to FIRST(A)
                for (const auto& f : firstSets[sym]) {
                    if (f != "epsilon") {
                        if (firstSets[A].find(f) == firstSets[A].end()) {
                            firstSets[A].insert(f);
                            changed = true;
                        }
                    }
                }

                // If sym doesn't derive epsilon, stop
                if (firstSets[sym].find("epsilon") == firstSets[sym].end()) {
                    allHaveEpsilon = false;
                    break;
                }
            }

            // If all symbols in RHS can derive epsilon, add epsilon to FIRST(A)
            if (allHaveEpsilon) {
                if (firstSets[A].find("epsilon") == firstSets[A].end()) {
                    firstSets[A].insert("epsilon");
                    changed = true;
                }
            }
        }
    }
}

// ============================================================
// Grammar - FOLLOW Sets
// ============================================================

void Grammar::computeFollowSets() {
    followSets.clear();

    // Initialize empty FOLLOW sets for all non-terminals
    for (const auto& nt : nonTerminals) {
        followSets[nt] = {};
    }

    // Add $ to FOLLOW of start symbol
    followSets[startSymbol].insert("$");

    // Iterate until no changes
    bool changed = true;
    while (changed) {
        changed = false;

        for (const auto& prod : productions) {
            const std::string& A = prod.lhs;

            for (size_t i = 0; i < prod.rhs.size(); i++) {
                const std::string& B = prod.rhs[i];

                // Only compute FOLLOW for non-terminals
                if (!isNonTerminal(B)) continue;

                // Case 1: A -> αBβ — add FIRST(β) - {epsilon} to FOLLOW(B)
                // Build β = rhs[i+1..end]
                std::vector<std::string> beta(prod.rhs.begin() + i + 1, prod.rhs.end());

                std::set<std::string> firstBeta = firstOfString(beta);

                for (const auto& f : firstBeta) {
                    if (f != "epsilon") {
                        if (followSets[B].find(f) == followSets[B].end()) {
                            followSets[B].insert(f);
                            changed = true;
                        }
                    }
                }

                // Case 2: A -> αB or A -> αBβ where β =>* epsilon
                // Add FOLLOW(A) to FOLLOW(B)
                if (firstBeta.find("epsilon") != firstBeta.end() || beta.empty()) {
                    for (const auto& f : followSets[A]) {
                        if (followSets[B].find(f) == followSets[B].end()) {
                            followSets[B].insert(f);
                            changed = true;
                        }
                    }
                }
            }
        }
    }
}

// ============================================================
// Grammar - FIRST of String
// ============================================================

std::set<std::string> Grammar::firstOfString(const std::vector<std::string>& symbols) const {
    std::set<std::string> result;

    if (symbols.empty()) {
        result.insert("epsilon");
        return result;
    }

    bool allHaveEpsilon = true;
    for (size_t i = 0; i < symbols.size(); i++) {
        const std::string& sym = symbols[i];

        auto it = firstSets.find(sym);
        if (it == firstSets.end()) {
            // Unknown symbol, treat as terminal
            result.insert(sym);
            allHaveEpsilon = false;
            break;
        }

        // Add FIRST(sym) - {epsilon}
        for (const auto& f : it->second) {
            if (f != "epsilon") {
                result.insert(f);
            }
        }

        // If sym doesn't derive epsilon, stop
        if (it->second.find("epsilon") == it->second.end()) {
            allHaveEpsilon = false;
            break;
        }
    }

    if (allHaveEpsilon) {
        result.insert("epsilon");
    }

    return result;
}

// ============================================================
// Grammar - Utility Methods
// ============================================================

bool Grammar::isNonTerminal(const std::string& sym) const {
    return nonTerminals.find(sym) != nonTerminals.end();
}

bool Grammar::isTerminal(const std::string& sym) const {
    return terminals.find(sym) != terminals.end();
}

std::vector<std::string> Grammar::getAllSymbols() const {
    std::vector<std::string> syms;
    for (const auto& t : terminals) syms.push_back(t);
    for (const auto& nt : nonTerminals) syms.push_back(nt);
    return syms;
}

std::vector<std::string> Grammar::getSortedTerminals() const {
    std::vector<std::string> sorted(terminals.begin(), terminals.end());
    // Put $ at the end
    auto it = std::find(sorted.begin(), sorted.end(), "$");
    if (it != sorted.end()) {
        sorted.erase(it);
        sorted.push_back("$");
    }
    return sorted;
}

std::vector<std::string> Grammar::getSortedNonTerminals() const {
    std::vector<std::string> sorted(nonTerminals.begin(), nonTerminals.end());
    // Remove augmented start from list (it doesn't appear in GOTO columns)
    // Actually keep it for completeness
    return sorted;
}

// ============================================================
// Grammar - Display
// ============================================================

void Grammar::display(std::ostream& out) const {
    out << "=== Grammar ===" << std::endl;
    for (const auto& prod : productions) {
        out << "  (" << prod.id << ") " << prod.toString() << std::endl;
    }
    out << std::endl;
    out << "Terminals: { ";
    for (const auto& t : terminals) out << t << " ";
    out << "}" << std::endl;
    out << "Non-Terminals: { ";
    for (const auto& nt : nonTerminals) out << nt << " ";
    out << "}" << std::endl;
    out << "Start Symbol: " << startSymbol << std::endl;
    out << std::endl;
}

void Grammar::displayFirstFollow(std::ostream& out) const {
    out << "=== FIRST Sets ===" << std::endl;
    for (const auto& nt : nonTerminals) {
        auto it = firstSets.find(nt);
        if (it != firstSets.end()) {
            out << "  FIRST(" << nt << ") = { ";
            for (const auto& f : it->second) out << f << " ";
            out << "}" << std::endl;
        }
    }
    out << std::endl;

    out << "=== FOLLOW Sets ===" << std::endl;
    for (const auto& nt : nonTerminals) {
        auto it = followSets.find(nt);
        if (it != followSets.end()) {
            out << "  FOLLOW(" << nt << ") = { ";
            for (const auto& f : it->second) out << f << " ";
            out << "}" << std::endl;
        }
    }
    out << std::endl;
}
