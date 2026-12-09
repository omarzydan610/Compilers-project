#include "first_follow.h"

namespace {

// Adds every element of `from` except EPSILON to `to`. Returns true if `to` grew.
bool addWithoutEpsilon(const std::set<std::string>& from, std::set<std::string>& to) {
    bool grew = false;
    for (const std::string& terminal : from) {
        if (terminal != EPSILON && to.insert(terminal).second) grew = true;
    }
    return grew;
}

}  // namespace

std::set<std::string> firstOf(const Alternative& symbols, const SymbolSets& first) {
    std::set<std::string> result;
    for (const GrammarSymbol& symbol : symbols) {
        if (symbol.terminal) {
            result.insert(symbol.name);
            return result;
        }
        auto it = first.find(symbol.name);
        if (it == first.end()) return result;  // FIRST not known yet (still being computed)
        addWithoutEpsilon(it->second, result);
        if (it->second.count(EPSILON) == 0) return result;
    }
    result.insert(EPSILON);  // every symbol can vanish (or there are none)
    return result;
}

SymbolSets computeFirst(const Grammar& grammar) {
    // Repeat until nothing changes: FIRST(A) gets FIRST of each alternative of A.
    SymbolSets first;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& [lhs, alternatives] : grammar.rules) {
            for (const Alternative& alternative : alternatives) {
                for (const std::string& terminal : firstOf(alternative, first)) {
                    if (first[lhs].insert(terminal).second) changed = true;
                }
            }
        }
    }
    return first;
}

SymbolSets computeFollow(const Grammar& grammar, const SymbolSets& first) {
    SymbolSets follow;
    follow[grammar.nonterminals.front()].insert(END_MARKER);

    // Repeat until nothing changes. For every A -> x B rest:
    //   FOLLOW(B) gets FIRST(rest), and also FOLLOW(A) if rest can vanish.
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& [lhs, alternatives] : grammar.rules) {
            for (const Alternative& alternative : alternatives) {
                for (size_t i = 0; i < alternative.size(); i++) {
                    if (alternative[i].terminal) continue;
                    std::set<std::string>& target = follow[alternative[i].name];
                    Alternative rest(alternative.begin() + i + 1, alternative.end());
                    std::set<std::string> restFirst = firstOf(rest, first);
                    if (addWithoutEpsilon(restFirst, target)) changed = true;
                    if (restFirst.count(EPSILON) && addWithoutEpsilon(follow[lhs], target)) changed = true;
                }
            }
        }
    }
    return follow;
}

void printSets(const std::string& title, const Grammar& grammar, const SymbolSets& sets, std::ostream& out) {
    out << title << '\n';
    for (const std::string& nonterminal : grammar.nonterminals) {
        out << "  " << nonterminal << " = {";
        auto it = sets.find(nonterminal);
        if (it != sets.end()) {
            bool firstItem = true;
            for (const std::string& terminal : it->second) {
                out << (firstItem ? " " : ", ") << terminal;
                firstItem = false;
            }
        }
        out << " }\n";
    }
    out << '\n';
}
