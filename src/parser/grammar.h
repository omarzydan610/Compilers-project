#pragma once

#include <istream>
#include <map>
#include <ostream>
#include <string>
#include <vector>

const std::string EPSILON = "\\L";
const std::string END_MARKER = "$";

// A terminal (a token name such as "id" or ";") or a nonterminal (such as "STATEMENT").
struct GrammarSymbol {
    std::string name;
    bool terminal = false;
};

bool operator==(const GrammarSymbol& a, const GrammarSymbol& b);
bool operator!=(const GrammarSymbol& a, const GrammarSymbol& b);

// The right-hand side of one production. An empty alternative stands for \L.
using Alternative = std::vector<GrammarSymbol>;

struct Grammar {
    std::vector<std::string> nonterminals;                    // file order; the first is the start symbol
    std::map<std::string, std::vector<Alternative>> rules;    // nonterminal -> its alternatives
};

// Reads a grammar file: rules look like  # LHS = RHS  (or ::=) and may span several lines.
Grammar parseGrammar(std::istream& in);

// "A -> B 'c'" or "A -> \L"
std::string toString(const std::string& lhs, const Alternative& alternative);

// Writes the grammar in the input file format, so it can be read again.
void printGrammar(const Grammar& grammar, std::ostream& out);
