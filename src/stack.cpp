#include "stack.h"

void ParserStack::init() {
    entries.clear();
    entries.push_back(StackEntry("", 0)); // Initial state 0
}

void ParserStack::push(const std::string& symbol, int state) {
    entries.push_back(StackEntry(symbol, state));
}

void ParserStack::pop(int count) {
    for (int i = 0; i < count && entries.size() > 1; i++) {
        entries.pop_back();
    }
}

int ParserStack::topState() const {
    if (entries.empty()) return -1;
    return entries.back().state;
}

std::string ParserStack::topSymbol() const {
    if (entries.empty()) return "";
    return entries.back().symbol;
}

std::string ParserStack::toString() const {
    std::ostringstream oss;
    for (size_t i = 0; i < entries.size(); i++) {
        if (i > 0 && !entries[i].symbol.empty()) {
            oss << " " << entries[i].symbol;
        }
        oss << " " << entries[i].state;
    }
    return oss.str();
}

int ParserStack::size() const {
    return (int)entries.size();
}

bool ParserStack::empty() const {
    return entries.empty();
}
