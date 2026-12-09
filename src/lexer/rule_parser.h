#pragma once

#include <istream>
#include <string>
#include <vector>

#include "regex.h"

// A token class and the pattern that recognizes it.
struct TokenRule {
    std::string name;
    Pattern pattern;
};

// Reads a lexical rules file. The returned order is the priority order:
// when two rules match the same longest lexeme, the one with the smaller index wins.
std::vector<TokenRule> parseRules(std::istream& in);
