#ifndef PARSING_TABLE_H
#define PARSING_TABLE_H

#include "grammar.h"
#include "items.h"
#include <map>
#include <string>
#include <vector>
#include <iostream>

// Action types for the parsing table
enum ActionType {
    ACTION_ERROR = 0,
    ACTION_SHIFT,
    ACTION_REDUCE,
    ACTION_ACCEPT
};

// A single action entry
struct Action {
    ActionType type;
    int value;       // State number for SHIFT, production index for REDUCE

    Action() : type(ACTION_ERROR), value(-1) {}
    Action(ActionType t, int v) : type(t), value(v) {}

    std::string toString() const;

    bool operator==(const Action& other) const {
        return type == other.type && value == other.value;
    }
};

// Conflict information
struct Conflict {
    int state;
    std::string symbol;
    Action action1;
    Action action2;
    std::string description;
};

// Parsing Table (ACTION + GOTO)
class ParsingTable {
public:
    // ACTION table: ACTION[state][terminal] = Action
    std::map<std::pair<int, std::string>, Action> actionTable;

    // GOTO table: GOTO[state][nonTerminal] = state number
    std::map<std::pair<int, std::string>, int> gotoTable;

    // List of conflicts found during construction
    std::vector<Conflict> conflicts;

    // Number of states
    int numStates;

    // Whether the grammar is valid for this parser type
    bool isValid;

    // Type name (for display)
    std::string typeName;

    ParsingTable() : numStates(0), isValid(true) {}

    // Build SLR(1) parsing table
    void buildSLR(const Grammar& g,
                  const std::vector<LR0ItemSet>& lr0Collection,
                  const std::map<std::pair<int, std::string>, int>& gotoMap);

    // Build LR(1) parsing table
    void buildLR1(const Grammar& g,
                  const std::vector<LR1ItemSet>& lr1Collection,
                  const std::map<std::pair<int, std::string>, int>& gotoMap);

    // Look up an action
    Action getAction(int state, const std::string& terminal) const;

    // Look up a goto
    int getGoto(int state, const std::string& nonTerminal) const;

    // Display the parsing table
    void display(const Grammar& g, std::ostream& out = std::cout) const;

    // Display conflicts
    void displayConflicts(std::ostream& out = std::cout) const;

private:
    // Try to set an action, detecting conflicts
    void setAction(int state, const std::string& terminal, const Action& action, const Grammar& g);
};

#endif // PARSING_TABLE_H
