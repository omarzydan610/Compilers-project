#include "dfa.h"

#include <algorithm>
#include <iomanip>
#include <set>
#include <string>

namespace {

using StateSet = std::set<int>;

// All states reachable from `states` using only lambda transitions.
StateSet epsilonClosure(const Nfa& nfa, StateSet states) {
    std::vector<int> pending(states.begin(), states.end());
    while (!pending.empty()) {
        int state = pending.back();
        pending.pop_back();
        for (int next : nfa.states[state].epsilon) {
            if (states.insert(next).second) pending.push_back(next);
        }
    }
    return states;
}

// All states reachable from `states` by reading character `c`.
StateSet move(const Nfa& nfa, const StateSet& states, char c) {
    StateSet result;
    for (int state : states) {
        auto it = nfa.states[state].moves.find(c);
        if (it != nfa.states[state].moves.end()) result.insert(it->second.begin(), it->second.end());
    }
    return result;
}

std::set<char> alphabetOf(const Nfa& nfa) {
    std::set<char> alphabet;
    for (const NfaState& state : nfa.states) {
        for (const auto& [c, targets] : state.moves) alphabet.insert(c);
    }
    return alphabet;
}

std::set<char> alphabetOf(const Dfa& dfa) {
    std::set<char> alphabet;
    for (const auto& moves : dfa.moves) {
        for (const auto& [c, target] : moves) alphabet.insert(c);
    }
    return alphabet;
}

// The token accepted by a set of NFA states: the rule listed first (smallest index) wins.
int acceptedToken(const Nfa& nfa, const StateSet& states) {
    int token = NO_TOKEN;
    for (int state : states) {
        int candidate = nfa.states[state].token;
        if (candidate != NO_TOKEN && (token == NO_TOKEN || candidate < token)) token = candidate;
    }
    return token;
}

}  // namespace

Dfa toDfa(const Nfa& nfa) {
    Dfa dfa;
    std::set<char> alphabet = alphabetOf(nfa);
    std::vector<StateSet> sets;    // sets[i] is the set of NFA states behind DFA state i
    std::map<StateSet, int> ids;   // reverse lookup of `sets`

    auto stateFor = [&](const StateSet& set) {
        auto [it, isNew] = ids.emplace(set, static_cast<int>(sets.size()));
        if (isNew) {
            sets.push_back(set);
            dfa.moves.emplace_back();
            dfa.token.push_back(acceptedToken(nfa, set));
        }
        return it->second;
    };

    dfa.start = stateFor(epsilonClosure(nfa, {nfa.start}));

    // `sets` grows while we loop: every new DFA state is processed once.
    for (size_t i = 0; i < sets.size(); i++) {
        for (char c : alphabet) {
            StateSet target = epsilonClosure(nfa, move(nfa, sets[i], c));
            if (target.empty()) continue;  // dead state
            int next = stateFor(target);
            dfa.moves[i][c] = next;
        }
    }
    return dfa;
}

Dfa minimize(const Dfa& dfa) {
    std::set<char> alphabet = alphabetOf(dfa);
    size_t stateCount = dfa.moves.size();

    const int DEAD = -1;  // stands for the dead state (a missing transition)

    // Initial partition: one group per accepted token, plus group 0 for non-accepting states,
    // so states that accept different tokens are never merged.
    // token + 1 keeps every group >= 0, so no real group can be mistaken for DEAD.
    std::vector<int> group(stateCount);
    for (size_t state = 0; state < stateCount; state++) group[state] = dfa.token[state] + 1;
    size_t groupCount = std::set<int>(group.begin(), group.end()).size();

    // Split groups until stable: two states stay together only if they are in the same
    // group and every character leads them to the same group.
    while (true) {
        std::map<std::vector<int>, int> groupIds;
        std::vector<int> nextGroup(stateCount);
        for (size_t state = 0; state < stateCount; state++) {
            std::vector<int> signature = {group[state]};
            for (char c : alphabet) {
                auto it = dfa.moves[state].find(c);
                signature.push_back(it == dfa.moves[state].end() ? DEAD : group[it->second]);
            }
            nextGroup[state] = groupIds.emplace(signature, static_cast<int>(groupIds.size())).first->second;
        }

        bool stable = groupIds.size() == groupCount;
        group = nextGroup;
        groupCount = groupIds.size();
        if (stable) break;
    }

    // Each group becomes one state of the minimal DFA.
    Dfa minimal;
    minimal.moves.resize(groupCount);
    minimal.token.resize(groupCount);
    minimal.start = group[dfa.start];
    for (size_t state = 0; state < stateCount; state++) {
        minimal.token[group[state]] = dfa.token[state];
        for (const auto& [c, target] : dfa.moves[state]) {
            minimal.moves[group[state]][c] = group[target];
        }
    }
    return minimal;
}

void printTransitionTable(const Dfa& dfa, const std::vector<TokenRule>& rules, std::ostream& out) {
    const int stateWidth = 7;
    const int cellWidth = 4;
    int tokenWidth = 8;
    for (const TokenRule& rule : rules) {
        tokenWidth = std::max(tokenWidth, static_cast<int>(rule.name.size()) + 2);
    }

    out << "Minimal DFA: " << dfa.moves.size() << " states, start state " << dfa.start << "\n";
    out << "'-' means no transition (dead state)\n\n";

    std::set<char> alphabet = alphabetOf(dfa);
    out << std::left << std::setw(stateWidth) << "state" << std::setw(tokenWidth) << "accepts";
    for (char c : alphabet) out << std::setw(cellWidth) << c;
    out << '\n';

    for (size_t state = 0; state < dfa.moves.size(); state++) {
        int token = dfa.token[state];
        out << std::setw(stateWidth) << state
            << std::setw(tokenWidth) << (token == NO_TOKEN ? "" : rules[token].name);
        for (char c : alphabet) {
            auto it = dfa.moves[state].find(c);
            out << std::setw(cellWidth) << (it == dfa.moves[state].end() ? "-" : std::to_string(it->second));
        }
        out << '\n';
    }
}
