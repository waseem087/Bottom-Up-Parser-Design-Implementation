#include "slr_parser.h"
#include <iomanip>

// ============================================================
// SLR(1) Parsing Algorithm
// ============================================================

bool SLRParser::parse(const std::vector<std::string>& input,
                      const Grammar& g,
                      const ParsingTable& table,
                      std::ostream& traceOut)
{
    trace.clear();

    // Clean up any previous tree nodes
    for (auto* node : treeStack) {
        delete node;
    }
    treeStack.clear();

    // Prepare input with $ appended
    std::vector<std::string> tokens = input;
    tokens.push_back("$");

    ParserStack stack;
    stack.init();

    int inputPos = 0;
    int step = 1;
    bool accepted = false;
    bool error = false;

    while (!accepted && !error) {
        int state = stack.topState();
        std::string currentSymbol = tokens[inputPos];

        // Build remaining input string for trace
        std::string remainingInput;
        for (int i = inputPos; i < (int)tokens.size(); i++) {
            if (i > inputPos) remainingInput += " ";
            remainingInput += tokens[i];
        }

        // Look up action
        Action action = table.getAction(state, currentSymbol);

        // Record trace entry
        TraceEntry entry;
        entry.step = step;
        entry.stack = stack.toString();
        entry.input = remainingInput;

        switch (action.type) {
            case ACTION_SHIFT: {
                entry.action = "Shift " + std::to_string(action.value);

                // Create leaf node for the terminal
                TreeNode* leaf = new TreeNode(currentSymbol, true);
                treeStack.push_back(leaf);

                stack.push(currentSymbol, action.value);
                inputPos++;
                break;
            }

            case ACTION_REDUCE: {
                const Production& prod = g.productions[action.value];
                entry.action = "Reduce " + prod.toString();

                // Create parent node for the reduction
                TreeNode* parent = new TreeNode(prod.lhs, false);

                // Pop |β| symbols from stack and collect tree children
                int rhsLen = (int)prod.rhs.size();

                // Collect children from tree stack (in reverse order, then reverse)
                std::vector<TreeNode*> children;
                for (int i = 0; i < rhsLen && !treeStack.empty(); i++) {
                    children.push_back(treeStack.back());
                    treeStack.pop_back();
                }
                std::reverse(children.begin(), children.end());

                // Add children to parent
                for (auto* child : children) {
                    parent->addChild(child);
                }

                // If epsilon production, add epsilon leaf as child
                if (rhsLen == 0) {
                    TreeNode* epsNode = new TreeNode("epsilon", true);
                    parent->addChild(epsNode);
                }

                treeStack.push_back(parent);

                // Pop 2*|β| from parser stack (symbol + state pairs)
                stack.pop(rhsLen);

                // Get GOTO state
                int topState = stack.topState();
                int gotoState = table.getGoto(topState, prod.lhs);

                if (gotoState < 0) {
                    entry.action += " [GOTO ERROR]";
                    error = true;
                } else {
                    stack.push(prod.lhs, gotoState);
                }
                break;
            }

            case ACTION_ACCEPT: {
                entry.action = "Accept";
                accepted = true;
                break;
            }

            case ACTION_ERROR:
            default: {
                entry.action = "Error: unexpected symbol '" + currentSymbol
                    + "' in state " + std::to_string(state);
                error = true;
                break;
            }
        }

        trace.push_back(entry);
        step++;
    }

    // Display trace
    displayTrace(traceOut);

    if (accepted) {
        traceOut << "Result: String ACCEPTED!" << std::endl;
    } else {
        traceOut << "Result: String REJECTED (syntax error)." << std::endl;

        // Clean up tree stack on error
        for (auto* node : treeStack) {
            delete node;
        }
        treeStack.clear();
    }
    traceOut << std::endl;

    return accepted;
}

// ============================================================
// Get Parse Tree
// ============================================================

TreeNode* SLRParser::getParseTree() {
    if (!treeStack.empty()) {
        TreeNode* root = treeStack.back();
        treeStack.pop_back();
        return root;
    }
    return nullptr;
}

// ============================================================
// Display Trace
// ============================================================

void SLRParser::displayTrace(std::ostream& out) const {
    out << std::endl;
    out << std::left
        << std::setw(6) << "Step"
        << std::setw(40) << "Stack"
        << std::setw(30) << "Input"
        << "Action" << std::endl;
    out << std::string(100, '-') << std::endl;

    for (const auto& entry : trace) {
        out << std::left
            << std::setw(6) << entry.step
            << std::setw(40) << entry.stack
            << std::setw(30) << entry.input
            << entry.action << std::endl;
    }
    out << std::string(100, '-') << std::endl;
}
