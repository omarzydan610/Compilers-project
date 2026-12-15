#pragma once

#include <map>
#include <ostream>
#include <set>
#include <string>

#include "grammar.h"

// Nonterminal -> set of terminals (EPSILON and END_MARKER may appear too).
using SymbolSets = std::map<std::string, std::set<std::string>>;

SymbolSets computeFirst(const Grammar& grammar);
SymbolSets computeFollow(const Grammar& grammar, const SymbolSets& first);

// FIRST of a sequence of symbols. Contains EPSILON if the whole sequence can vanish.
std::set<std::string> firstOf(const Alternative& symbols, const SymbolSets& first);

void printSets(const std::string& title, const Grammar& grammar, const SymbolSets& sets, std::ostream& out);
