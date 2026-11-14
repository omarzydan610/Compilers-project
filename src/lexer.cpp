#include "lexer.h"

#include <utility>

Lexer::Lexer(Dfa dfa, std::vector<std::string> tokenNames, std::string input)
    : dfa_(std::move(dfa)), tokenNames_(std::move(tokenNames)), input_(std::move(input)) {}

std::optional<Token> Lexer::nextToken() {
    return std::nullopt;  // TODO: Phase 6
}

const std::vector<std::string>& Lexer::symbolTable() const {
    return symbolTable_;
}
