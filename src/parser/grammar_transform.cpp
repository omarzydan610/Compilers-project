#include "grammar_transform.h"

#include <algorithm>

namespace {

bool startsWith(const Alternative& alternative, const std::string& nonterminal) {
    return !alternative.empty() && !alternative[0].terminal && alternative[0].name == nonterminal;
}

// Returns an unused name made from `base`: BASE_1, or BASE_2 if that is taken, ...
std::string freshName(const Grammar& grammar, const std::string& base) {
    std::string name;
    int number = 1;
    do {
        name = base + "_" + std::to_string(number);
        number++;
    } while (grammar.rules.count(name));
    return name;
}

// Adds the nonterminal `name`, placed right after `base` in the grammar's order.
void addNonterminal(Grammar& grammar, const std::string& base, const std::string& name,
                    const std::vector<Alternative>& alternatives) {
    auto position = std::find(grammar.nonterminals.begin(), grammar.nonterminals.end(), base);
    grammar.nonterminals.insert(position + 1, name);
    grammar.rules[name] = alternatives;
}

// Replaces every  A -> B rest  with  A -> x rest  for each alternative x of B.
void substituteLeading(Grammar& grammar, const std::string& a, const std::string& b) {
    std::vector<Alternative> result;
    for (const Alternative& alternative : grammar.rules[a]) {
        if (!startsWith(alternative, b)) {
            result.push_back(alternative);
            continue;
        }
        for (const Alternative& replacement : grammar.rules[b]) {
            Alternative expanded = replacement;
            expanded.insert(expanded.end(), alternative.begin() + 1, alternative.end());
            result.push_back(expanded);
        }
    }
    grammar.rules[a] = result;
}

// A -> A x | y   becomes   A -> y A_1   and   A_1 -> x A_1 | \L
void removeImmediateLeftRecursion(Grammar& grammar, const std::string& a) {
    std::vector<Alternative> recursive;  // the x parts
    std::vector<Alternative> others;     // the y parts
    for (const Alternative& alternative : grammar.rules[a]) {
        if (!startsWith(alternative, a)) {
            others.push_back(alternative);
        } else if (alternative.size() > 1) {  // A -> A alone derives nothing new: dropped
            recursive.emplace_back(alternative.begin() + 1, alternative.end());
        }
    }
    if (others.empty()) return;  // every alternative starts with A: A derives no string, nothing to fix
    if (recursive.empty()) {
        grammar.rules[a] = others;  // only drops A -> A, if present
        return;
    }

    GrammarSymbol tail{freshName(grammar, a), false};
    for (Alternative& alternative : others) alternative.push_back(tail);
    for (Alternative& alternative : recursive) alternative.push_back(tail);
    recursive.push_back({});  // \L

    grammar.rules[a] = others;
    addNonterminal(grammar, a, tail.name, recursive);
}

size_t commonPrefixLength(const Alternative& a, const Alternative& b) {
    size_t length = 0;
    while (length < a.size() && length < b.size() && a[length] == b[length]) length++;
    return length;
}

// Finds alternatives of A that start with the same symbol, e.g.  A -> x y | x z | w,
// and replaces them with their longest common prefix:  A -> x A_1 | w,  A_1 -> y | z.
// Returns false if no two alternatives start with the same symbol.
bool factorOnce(Grammar& grammar, const std::string& a) {
    const std::vector<Alternative> alternatives = grammar.rules[a];
    for (size_t i = 0; i < alternatives.size(); i++) {
        const Alternative& first = alternatives[i];
        if (first.empty()) continue;

        std::vector<size_t> group;  // alternatives starting with the same symbol as `first`
        size_t prefixLength = first.size();
        for (size_t j = i; j < alternatives.size(); j++) {
            if (alternatives[j].empty() || alternatives[j][0] != first[0]) continue;
            group.push_back(j);
            prefixLength = std::min(prefixLength, commonPrefixLength(first, alternatives[j]));
        }
        if (group.size() < 2) continue;

        std::vector<Alternative> suffixes;
        for (size_t j : group) {
            Alternative suffix(alternatives[j].begin() + prefixLength, alternatives[j].end());
            if (std::find(suffixes.begin(), suffixes.end(), suffix) == suffixes.end()) suffixes.push_back(suffix);
        }

        std::string rest = freshName(grammar, a);
        addNonterminal(grammar, a, rest, suffixes);
        Alternative factored(first.begin(), first.begin() + prefixLength);
        factored.push_back({rest, false});

        std::vector<Alternative> result;
        for (size_t j = 0; j < alternatives.size(); j++) {
            if (j == i) {
                result.push_back(factored);
            } else if (std::find(group.begin(), group.end(), j) == group.end()) {
                result.push_back(alternatives[j]);
            }
        }
        grammar.rules[a] = result;
        return true;
    }
    return false;
}

}  // namespace

Grammar eliminateLeftRecursion(const Grammar& input) {
    // Textbook algorithm: order the nonterminals A1..An. For each Ai, first replace
    // Ai -> Aj x (j < i) by Aj's alternatives, which turns indirect recursion into
    // immediate recursion, then remove the immediate recursion of Ai.
    Grammar grammar = input;
    const std::vector<std::string> order = input.nonterminals;
    for (size_t i = 0; i < order.size(); i++) {
        for (size_t j = 0; j < i; j++) substituteLeading(grammar, order[i], order[j]);
        removeImmediateLeftRecursion(grammar, order[i]);
    }
    return grammar;
}

Grammar leftFactor(const Grammar& input) {
    Grammar grammar = input;
    // New nonterminals are inserted after the current one, so this loop visits them too.
    for (size_t i = 0; i < grammar.nonterminals.size(); i++) {
        const std::string name = grammar.nonterminals[i];
        while (factorOnce(grammar, name)) {
        }
    }
    return grammar;
}
