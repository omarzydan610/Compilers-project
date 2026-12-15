#pragma once

#include <map>
#include <ostream>
#include <string>

#include "first_follow.h"
#include "grammar.h"

// One cell M[A, a]: the alternative to expand A with, or "sync" for error recovery.
// A missing cell is an error entry.
struct TableCell {
    bool sync = false;
    Alternative production;
};

// Nonterminal -> terminal -> cell.
using ParseTable = std::map<std::string, std::map<std::string, TableCell>>;

// Builds the predictive parsing table. Throws if the grammar is not LL(1).
ParseTable buildParseTable(const Grammar& grammar, const SymbolSets& first, const SymbolSets& follow);

void printParseTable(const Grammar& grammar, const ParseTable& table, std::ostream& out);
