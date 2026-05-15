#ifndef SLR_PARSER_H
#define SLR_PARSER_H

#include "grammar.h"
#include "parsing_table.h"
#include "stack.h"
#include "tree.h"
#include <string>
#include <vector>

// SLR(1) Parser: uses SLR parsing table for shift-reduce parsing
class SLRParser {
public:
    // Parse an input string using the SLR(1) parsing table
    // Returns true if the string is accepted, false otherwise
    bool parse(const std::vector<std::string>& input,
               const Grammar& g,
               const ParsingTable& table,
               std::ostream& traceOut = std::cout);

    // Get the parse tree (valid after successful parse)
    TreeNode* getParseTree();

    // Display the parsing trace
    void displayTrace(std::ostream& out = std::cout) const;

private:
    // Trace entry for display
    struct TraceEntry {
        int step;
        std::string stack;
        std::string input;
        std::string action;
    };

    std::vector<TraceEntry> trace;
    std::vector<TreeNode*> treeStack; // Stack of tree nodes for building parse tree
};

#endif // SLR_PARSER_H
