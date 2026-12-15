#pragma once

#include <map>
#include <ostream>
#include <vector>

#include "nfa.h"

// A deterministic automaton. A missing transition means "go to the dead state".
struct Dfa {
    std::vector<std::map<char, int>> moves;  // per state: character -> next state
    std::vector<int> token;                  // per state: accepted rule index or NO_TOKEN
    int start = 0;
};

// Subset construction.
Dfa toDfa(const Nfa& nfa);

// Merges equivalent states (partition refinement).
Dfa minimize(const Dfa& dfa);

void printTransitionTable(const Dfa& dfa, const std::vector<TokenRule>& rules, std::ostream& out);
