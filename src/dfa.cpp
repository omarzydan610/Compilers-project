#include "dfa.h"

#include <set>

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
    for (size_t i = 0; i < sets.size(); ++i) {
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
    return dfa;  // TODO: Phase 5
}

void printTransitionTable(const Dfa&, const std::vector<TokenRule>&, std::ostream&) {
    // TODO: Phase 5
}
