#include "grammar_transform.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <vector>

namespace {

bool startsWith(const Alternative& alternative, const std::string& name) {
    return !alternative.empty() && !alternative.front().terminal && alternative.front().name == name;
}

std::string freshName(const Grammar& grammar, const std::string& base) {
    int number = 1;
    std::string name;
    do {
        name = base + "_" + std::to_string(number++);
    } while (grammar.rules.count(name));
    return name;
}

void insertNonterminal(Grammar& grammar, const std::string& base, const std::string& name,
                      const std::vector<Alternative>& alternatives) {
    auto position = std::find(grammar.nonterminals.begin(), grammar.nonterminals.end(), base);
    grammar.nonterminals.insert(position + 1, name);
    grammar.rules[name] = alternatives;
}

void substituteLeading(Grammar& grammar, const std::string& lhs, const std::string& earlier) {
    std::vector<Alternative> expanded;
    for (const Alternative& alternative : grammar.rules[lhs]) {
        if (!startsWith(alternative, earlier)) {
            expanded.push_back(alternative);
        } else {
            for (const Alternative& replacement : grammar.rules[earlier]) {
                Alternative result = replacement;
                result.insert(result.end(), alternative.begin() + 1, alternative.end());
                expanded.push_back(result);
            }
        }
    }
    grammar.rules[lhs] = expanded;
}

bool isNullable(const std::map<std::string, bool>& nullable,
                const Alternative& alternative) {
    for (const GrammarSymbol& symbol : alternative) {
        if (symbol.terminal) return false;
        auto found = nullable.find(symbol.name);
        if (found == nullable.end() || !found->second) return false;
    }
    return true;
}

size_t commonPrefixLength(const Alternative& first, const Alternative& second) {
    size_t length = 0;
    while (length < first.size() && length < second.size() && first[length] == second[length]) ++length;
    return length;
}

bool startsWithSymbols(const Alternative& alternative, const Alternative& prefix) {
    if (alternative.size() < prefix.size()) return false;
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (alternative[i] != prefix[i]) return false;
    }
    return true;
}

bool factorOnce(Grammar& grammar, const std::string& lhs) {
    const std::vector<Alternative>& alternatives = grammar.rules[lhs];
    Alternative bestPrefix;

    for (size_t i = 0; i < alternatives.size(); ++i) {
        if (alternatives[i].empty()) continue;
        for (size_t j = i + 1; j < alternatives.size(); ++j) {
            if (alternatives[j].empty()) continue;
            size_t length = commonPrefixLength(alternatives[i], alternatives[j]);
            if (length > bestPrefix.size()) {
                bestPrefix.assign(alternatives[i].begin(), alternatives[i].begin() + length);
            }
        }
    }

    if (bestPrefix.empty()) return false;

    std::vector<size_t> grouped;
    for (size_t i = 0; i < alternatives.size(); ++i) {
        if (startsWithSymbols(alternatives[i], bestPrefix)) grouped.push_back(i);
    }
    if (grouped.size() < 2) return false;

    std::string tailName = freshName(grammar, lhs);
    std::vector<Alternative> tailAlternatives;
    for (size_t index : grouped) {
        Alternative suffix(alternatives[index].begin() + bestPrefix.size(), alternatives[index].end());
        if (std::find(tailAlternatives.begin(), tailAlternatives.end(), suffix) == tailAlternatives.end()) {
            tailAlternatives.push_back(suffix);
        }
    }

    Alternative factored = bestPrefix;
    factored.push_back({tailName, false});

    std::vector<Alternative> result;
    for (size_t i = 0; i < alternatives.size(); ++i) {
        if (i == grouped[0]) {
            result.push_back(factored);
        } else if (std::find(grouped.begin(), grouped.end(), i) == grouped.end()) {
            result.push_back(alternatives[i]);
        }
    }

    grammar.rules[lhs] = result;
    insertNonterminal(grammar, lhs, tailName, tailAlternatives);
    return true;
}

bool hasBaseAlternative(const std::string& lhs,
                        const std::vector<char>& inCycle,
                        const std::vector<std::string>& order,
                        const Grammar& grammar) {
    for (const Alternative& alternative : grammar.rules.at(lhs)) {
        if (alternative.empty()) return true;
        if (alternative.front().terminal) return true;
        size_t index = std::find(order.begin(), order.end(), alternative.front().name) - order.begin();
        if (index == order.size() || !inCycle[index]) return true;
    }
    return false;
}

void removeImmediateLeftRecursion(Grammar& grammar, const std::string& lhs) {
    std::vector<Alternative> recursive;
    std::vector<Alternative> others;
    for (const Alternative& alternative : grammar.rules[lhs]) {
        if (startsWith(alternative, lhs)) {
            if (alternative.size() > 1) recursive.emplace_back(alternative.begin() + 1, alternative.end());
        } else {
            others.push_back(alternative);
        }
    }
    if (recursive.empty()) {
        grammar.rules[lhs] = others;
        return;
    }
    if (others.empty())
        throw std::runtime_error("left recursion: nonterminal " + lhs + " has no base production");

    GrammarSymbol tail{freshName(grammar, lhs), false};
    for (Alternative& alternative : others) alternative.push_back(tail);
    for (Alternative& alternative : recursive) alternative.push_back(tail);
    recursive.push_back({});
    grammar.rules[lhs] = others;
    insertNonterminal(grammar, lhs, tail.name, recursive);
}

}  // namespace

Grammar eliminateLeftRecursion(const Grammar& input) {
    Grammar grammar = input;
    const std::vector<std::string> order = input.nonterminals;

    std::map<std::string, bool> nullable;
    for (const std::string& lhs : order) nullable[lhs] = false;
    bool changed;
    do {
        changed = false;
        for (const std::string& lhs : order) {
            if (!nullable[lhs]) {
                for (const Alternative& alternative : grammar.rules.at(lhs)) {
                    if (isNullable(nullable, alternative)) {
                        nullable[lhs] = true;
                        changed = true;
                        break;
                    }
                }
            }
        }
    } while (changed);

    for (const std::string& lhs : order) {
        bool allLeftRecursive = !grammar.rules.at(lhs).empty();
        for (const Alternative& alternative : grammar.rules.at(lhs)) {
            if (!startsWith(alternative, lhs)) allLeftRecursive = false;
        }
        if (allLeftRecursive) {
            throw std::runtime_error("left recursion: nonterminal " + lhs + " has no base production");
        }
    }

    size_t n = order.size();
    std::vector<std::vector<char>> reach(n, std::vector<char>(n, false));
    for (size_t i = 0; i < n; ++i) {
        const std::string& lhs = order[i];
        for (const Alternative& alternative : grammar.rules.at(lhs)) {
            for (size_t k = 0; k < alternative.size(); ++k) {
                const GrammarSymbol& symbol = alternative[k];
                if (symbol.terminal) break;
                auto next = std::find(order.begin(), order.end(), symbol.name);
                if (next != order.end()) reach[i][next - order.begin()] = true;
                if (k + 1 < alternative.size() && !nullable[symbol.name]) break;
            }
        }
    }
    for (size_t k = 0; k < n; ++k)
        for (size_t i = 0; i < n; ++i)
            if (reach[i][k])
                for (size_t j = 0; j < n; ++j) reach[i][j] = reach[i][j] || reach[k][j];

    for (size_t i = 0; i < n; ++i) {
        for (const Alternative& alternative : grammar.rules.at(order[i])) {
            for (size_t k = 0; k < alternative.size() && !alternative[k].terminal; ++k) {
                size_t j = std::find(order.begin(), order.end(), alternative[k].name) - order.begin();
                if (k > 0 && j < n && reach[j][i])
                    throw std::runtime_error("left recursion: hidden left recursion in nonterminal " + order[i]);
                if (!nullable[alternative[k].name]) break;
            }
        }
    }

    for (size_t i = 0; i < n; ++i) {
        const std::string& lhs = order[i];
        if (!reach[i][i]) continue;
        std::vector<char> members(n, false);
        for (size_t j = 0; j < n; ++j)
            if (reach[i][j] && reach[j][i]) members[j] = true;
        bool productive = false;
        for (size_t j = 0; j < n; ++j)
            if (members[j] && hasBaseAlternative(order[j], members, order, grammar)) productive = true;
        if (!productive)
            throw std::runtime_error("left recursion: cycle detected involving nonterminal " + lhs);
    }

    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < i; ++j) {
            bool sameCycle = reach[j][i] && reach[i][j];
            if (sameCycle) substituteLeading(grammar, order[i], order[j]);
        }
        removeImmediateLeftRecursion(grammar, order[i]);
    }
    return grammar;
}

Grammar leftFactor(const Grammar& input) {
    Grammar grammar = input;
    for (size_t i = 0; i < grammar.nonterminals.size(); ++i) {
        const std::string lhs = grammar.nonterminals[i];
        while (factorOnce(grammar, lhs)) {
        }
    }
    return grammar;
}
