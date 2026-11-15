#pragma once

#include <map>
#include <string>
#include <vector>

// One element of a tokenized regular expression.
// The tokenizer never produces Concat: concatenation is implied by two atoms standing
// next to each other, and the NFA builder inserts Concat symbols where needed.
struct Symbol {
    enum class Kind { Chars, Lambda, Or, Concat, Star, Plus, LParen, RParen };

    Kind kind;
    char from = 0;  // Chars only: the range [from, to].
    char to = 0;    // A single character has from == to.
};

using Pattern = std::vector<Symbol>;

// Splits regex text into symbols. Names of regular definitions are replaced
// by their (parenthesized) patterns, and ranges such as a-z become one Chars symbol.
Pattern tokenizeRegex(const std::string& text, const std::map<std::string, Pattern>& definitions);

// A pattern that matches exactly `word` (used for keywords and punctuation).
Pattern literalPattern(const std::string& word);
