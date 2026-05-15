#ifndef GRAMMAR_H
#define GRAMMAR_H

#include <string>
#include <vector>
#include <set>
#include <map>
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

// A single production rule: LHS -> RHS
struct Production {
    std::string lhs;                    // Left-hand side non-terminal
    std::vector<std::string> rhs;       // Right-hand side symbols
    int id;                             // Production number (0-indexed)

    // Display the production
    std::string toString() const;
};

// Context-Free Grammar
class Grammar {
public:
    std::vector<Production> productions;        // All production rules
    std::set<std::string> terminals;            // Set of terminal symbols
    std::set<std::string> nonTerminals;         // Set of non-terminal symbols
    std::string startSymbol;                    // Original start symbol
    std::string augmentedStart;                 // Augmented start symbol (S')

    std::map<std::string, std::set<std::string>> firstSets;   // FIRST sets
    std::map<std::string, std::set<std::string>> followSets;  // FOLLOW sets

    // Load grammar from file
    bool loadFromFile(const std::string& filename);

    // Augment the grammar with new start symbol
    void augment();

    // Compute FIRST sets for all symbols
    void computeFirstSets();

    // Compute FOLLOW sets for all non-terminals
    void computeFollowSets();

    // Compute FIRST of a string of symbols (e.g., for LR(1) lookahead computation)
    std::set<std::string> firstOfString(const std::vector<std::string>& symbols) const;

    // Check if a symbol is a non-terminal
    bool isNonTerminal(const std::string& sym) const;

    // Check if a symbol is a terminal
    bool isTerminal(const std::string& sym) const;

    // Display the grammar
    void display(std::ostream& out = std::cout) const;

    // Display FIRST and FOLLOW sets
    void displayFirstFollow(std::ostream& out = std::cout) const;

    // Get all grammar symbols (terminals + non-terminals)
    std::vector<std::string> getAllSymbols() const;

    // Get sorted terminals (for table display)
    std::vector<std::string> getSortedTerminals() const;

    // Get sorted non-terminals (for table display)
    std::vector<std::string> getSortedNonTerminals() const;

private:
    // Parse a single line of the grammar file
    void parseLine(const std::string& line);

    // Identify terminals and non-terminals from productions
    void identifySymbols();

    // Trim whitespace from a string
    static std::string trim(const std::string& s);

    // Tokenize a string of symbols
    static std::vector<std::string> tokenize(const std::string& s);
};

#endif // GRAMMAR_H
