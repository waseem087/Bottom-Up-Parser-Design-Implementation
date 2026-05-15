#include "lr1_parser.h"
#include <iomanip>

// ============================================================
// LR(1) Parsing Algorithm
// (Identical to SLR parsing — only the parsing table differs)
// ============================================================

bool LR1Parser::parse(const std::vector<std::string>& input,
                      const Grammar& g,
                      const ParsingTable& table,
                      std::ostream& traceOut)
{
    trace.clear();

    for (auto* node : treeStack) {
        delete node;
    }
    treeStack.clear();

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

        std::string remainingInput;
        for (int i = inputPos; i < (int)tokens.size(); i++) {
            if (i > inputPos) remainingInput += " ";
            remainingInput += tokens[i];
        }

        Action action = table.getAction(state, currentSymbol);

        TraceEntry entry;
        entry.step = step;
        entry.stack = stack.toString();
        entry.input = remainingInput;

        switch (action.type) {
            case ACTION_SHIFT: {
                entry.action = "Shift " + std::to_string(action.value);

                TreeNode* leaf = new TreeNode(currentSymbol, true);
                treeStack.push_back(leaf);

                stack.push(currentSymbol, action.value);
                inputPos++;
                break;
            }

            case ACTION_REDUCE: {
                const Production& prod = g.productions[action.value];
                entry.action = "Reduce " + prod.toString();

                TreeNode* parent = new TreeNode(prod.lhs, false);

                int rhsLen = (int)prod.rhs.size();

                std::vector<TreeNode*> children;
                for (int i = 0; i < rhsLen && !treeStack.empty(); i++) {
                    children.push_back(treeStack.back());
                    treeStack.pop_back();
                }
                std::reverse(children.begin(), children.end());

                for (auto* child : children) {
                    parent->addChild(child);
                }

                if (rhsLen == 0) {
                    TreeNode* epsNode = new TreeNode("epsilon", true);
                    parent->addChild(epsNode);
                }

                treeStack.push_back(parent);

                stack.pop(rhsLen);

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

    displayTrace(traceOut);

    if (accepted) {
        traceOut << "Result: String ACCEPTED!" << std::endl;
    } else {
        traceOut << "Result: String REJECTED (syntax error)." << std::endl;

        for (auto* node : treeStack) {
            delete node;
        }
        treeStack.clear();
    }
    traceOut << std::endl;

    return accepted;
}

TreeNode* LR1Parser::getParseTree() {
    if (!treeStack.empty()) {
        TreeNode* root = treeStack.back();
        treeStack.pop_back();
        return root;
    }
    return nullptr;
}

void LR1Parser::displayTrace(std::ostream& out) const {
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
