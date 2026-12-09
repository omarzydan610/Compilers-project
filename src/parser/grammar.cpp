#include "grammar.h"

bool operator==(const GrammarSymbol& a, const GrammarSymbol& b) {
    return a.name == b.name && a.terminal == b.terminal;
}

bool operator!=(const GrammarSymbol& a, const GrammarSymbol& b) {
    return !(a == b);
}

Grammar parseGrammar(std::istream&) {
    return {};
}

std::string toString(const std::string& lhs, const Alternative&) {
    return lhs;
}

void printGrammar(const Grammar&, std::ostream&) {}
