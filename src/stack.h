#ifndef STACK_H
#define STACK_H

#include <vector>
#include <string>
#include <iostream>
#include <sstream>

// A single entry in the parser stack: (symbol, state)
struct StackEntry {
    std::string symbol;  // Grammar symbol ("" for initial state)
    int state;           // Parser state number

    StackEntry() : symbol(""), state(-1) {}
    StackEntry(const std::string& sym, int s) : symbol(sym), state(s) {}
};

// Parser stack for shift-reduce parsing
class ParserStack {
public:
    // Initialize the stack with state 0
    void init();

    // Push a symbol and state onto the stack
    void push(const std::string& symbol, int state);

    // Pop n entries from the stack (n = |β| for reduce A -> β)
    void pop(int count);

    // Get the state on top of the stack
    int topState() const;

    // Get the symbol on top of the stack
    std::string topSymbol() const;

    // Get string representation of the stack
    std::string toString() const;

    // Get the number of entries
    int size() const;

    // Check if stack is empty
    bool empty() const;

private:
    std::vector<StackEntry> entries;
};

#endif // STACK_H
