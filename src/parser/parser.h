#pragma once

#include <ostream>

#include "grammar.h"
#include "lexer.h"
#include "parse_table.h"

// Runs the table-driven predictive parser on the tokens the lexer returns.
// Writes the leftmost derivation (one sentential form per line) and the error
// messages to `out`; errors also go to stderr. Returns the number of errors.
int parse(const Grammar& grammar, const ParseTable& table, Lexer& lexer, std::ostream& out);
