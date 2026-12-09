#include "first_follow.h"

SymbolSets computeFirst(const Grammar&) {
    return {};
}

SymbolSets computeFollow(const Grammar&, const SymbolSets&) {
    return {};
}

std::set<std::string> firstOf(const Alternative&, const SymbolSets&) {
    return {};
}

void printSets(const std::string&, const Grammar&, const SymbolSets&, std::ostream&) {}
