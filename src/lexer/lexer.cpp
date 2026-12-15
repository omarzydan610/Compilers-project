#include "lexer.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <utility>

Lexer::Lexer(Dfa dfa, std::vector<std::string> tokenNames, std::string input)
    : dfa_(std::move(dfa)), tokenNames_(std::move(tokenNames)), input_(std::move(input)) {}

std::optional<Token> Lexer::nextToken() {
    while (true) {
        skipWhitespace();
        if (pos_ >= input_.size()) return std::nullopt;

        // Walk the DFA as far as the input allows, remembering the last accepting
        // state seen: that gives the longest prefix that matches some token.
        int state = dfa_.start;
        int token = NO_TOKEN;
        size_t tokenEnd = pos_;
        for (size_t i = pos_; i < input_.size(); i++) {
            auto it = dfa_.moves[state].find(input_[i]);
            if (it == dfa_.moves[state].end()) break;
            state = it->second;
            if (dfa_.token[state] != NO_TOKEN) {
                token = dfa_.token[state];
                tokenEnd = i + 1;
            }
        }

        if (token == NO_TOKEN) {  // error recovery: report the character, skip it, go on
            std::cerr << "error: line " << line_ << ": unexpected character '" << input_[pos_] << "'\n";
            pos_++;
            continue;
        }

        Token result{tokenNames_[token], input_.substr(pos_, tokenEnd - pos_), line_};
        pos_ = tokenEnd;
        if (result.type == "id") addToSymbolTable(result.lexeme);
        return result;
    }
}

const std::vector<std::string>& Lexer::symbolTable() const {
    return symbolTable_;
}

void Lexer::skipWhitespace() {
    while (pos_ < input_.size() && std::isspace(static_cast<unsigned char>(input_[pos_]))) {
        if (input_[pos_] == '\n') line_++;
        pos_++;
    }
}

void Lexer::addToSymbolTable(const std::string& name) {
    if (std::find(symbolTable_.begin(), symbolTable_.end(), name) == symbolTable_.end()) {
        symbolTable_.push_back(name);
    }
}
