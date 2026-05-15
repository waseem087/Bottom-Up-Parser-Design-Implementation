#ifndef LR1_PARSER_H
#define LR1_PARSER_H

#include "grammar.h"
#include "parsing_table.h"
#include "stack.h"
#include "tree.h"
#include <string>
#include <vector>

// LR(1) Parser: uses LR(1) parsing table for shift-reduce parsing
// The parsing algorithm is identical to SLR(1) — only the table differs
class LR1Parser {
public:
    // Parse an input string using the LR(1) parsing table
    bool parse(const std::vector<std::string>& input,
               const Grammar& g,
               const ParsingTable& table,
               std::ostream& traceOut = std::cout);

    // Get the parse tree (valid after successful parse)
    TreeNode* getParseTree();

    // Display the parsing trace
    void displayTrace(std::ostream& out = std::cout) const;

private:
    struct TraceEntry {
        int step;
        std::string stack;
        std::string input;
        std::string action;
    };

    std::vector<TraceEntry> trace;
    std::vector<TreeNode*> treeStack;
};

#endif // LR1_PARSER_H
