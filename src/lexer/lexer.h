#pragma once

#include <optional>
#include <string>
#include <vector>

#include "dfa.h"

struct Token {
    std::string type;    // token class, e.g. "id", "relop", "while"
    std::string lexeme;  // attribute value: the matched text
    int line = 0;        // line where the token starts, for error messages
};

// Simulates the DFA on the input text, one token at a time.
class Lexer {
public:
    Lexer(Dfa dfa, std::vector<std::string> tokenNames, std::string input);

    // Returns the next token (longest match), or nullopt at the end of the input.
    // Characters that start no token are reported on stderr and skipped.
    std::optional<Token> nextToken();

    // Identifiers seen so far, in order of first appearance.
    const std::vector<std::string>& symbolTable() const;

private:
    void skipWhitespace();
    void addToSymbolTable(const std::string& name);

    Dfa dfa_;
    std::vector<std::string> tokenNames_;
    std::string input_;
    size_t pos_ = 0;
    int line_ = 1;
    std::vector<std::string> symbolTable_;
};
