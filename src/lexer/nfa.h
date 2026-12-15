#pragma once

#include <map>
#include <vector>

#include "rule_parser.h"

constexpr int NO_TOKEN = -1;

struct NfaState {
    std::map<char, std::vector<int>> moves;  // character -> target states
    std::vector<int> epsilon;                // lambda transitions
    int token = NO_TOKEN;                    // index of the accepted rule, if accepting
};

struct Nfa {
    std::vector<NfaState> states;
    int start = 0;
};

// Builds one NFA per rule (Thompson's construction) and joins them
// with a new start state that has lambda transitions to each of them.
Nfa buildNfa(const std::vector<TokenRule>& rules);
