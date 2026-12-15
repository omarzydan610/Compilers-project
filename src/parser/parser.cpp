#include "parser.h"

#include <iostream>
#include <optional>
#include <vector>

namespace {

class PredictiveParser {
public:
    PredictiveParser(const Grammar& grammar, const ParseTable& table, Lexer& lexer, std::ostream& out)
        : table_(table), lexer_(lexer), out_(out) {
        stack_.push_back({END_MARKER, true});
        stack_.push_back({grammar.nonterminals.front(), false});
        advance();
    }

    // Each step pops the stack or consumes a token, so the loop always ends.
    int run() {
        printSententialForm();
        while (!stack_.empty()) {
            GrammarSymbol top = stack_.back();
            if (top.terminal) {
                matchTerminal(top.name);
            } else {
                expandNonterminal(top.name);
            }
        }
        return errors_;
    }

private:
    void matchTerminal(const std::string& expected) {
        if (expected == lookahead_.type) {
            stack_.pop_back();
            if (expected != END_MARKER) {
                matched_.push_back(expected);
                advance();
            }
        } else if (expected == END_MARKER) {
            error("unexpected " + describeLookahead() + " after the end of the program, skipped");
            advance();
        } else {
            error("missing '" + expected + "', inserted");
            stack_.pop_back();
            matched_.push_back(expected);
        }
    }

    void expandNonterminal(const std::string& nonterminal) {
        const TableCell* cell = findCell(nonterminal, lookahead_.type);
        if (cell == nullptr && lookahead_.type != END_MARKER) {
            error("unexpected " + describeLookahead() + ", skipped");
            advance();
        } else if (cell == nullptr || cell->sync) {
            error("unexpected " + describeLookahead() + ", " + nonterminal + " dropped");
            stack_.pop_back();
        } else {
            stack_.pop_back();
            const Alternative& production = cell->production;
            for (auto symbol = production.rbegin(); symbol != production.rend(); symbol++) {
                stack_.push_back(*symbol);
            }
            printSententialForm();
        }
    }

    const TableCell* findCell(const std::string& nonterminal, const std::string& terminal) const {
        auto row = table_.find(nonterminal);
        if (row == table_.end()) return nullptr;
        auto cell = row->second.find(terminal);
        return cell == row->second.end() ? nullptr : &cell->second;
    }

    void advance() {
        std::optional<Token> token = lexer_.nextToken();
        lookahead_ = token ? *token : Token{END_MARKER, "", lookahead_.line};
    }

    std::string describeLookahead() const {
        return lookahead_.type == END_MARKER ? "end of input" : "'" + lookahead_.lexeme + "'";
    }

    void error(const std::string& message) {
        std::string text = "error: line " + std::to_string(lookahead_.line) + ": " + message;
        out_ << text << '\n';
        std::cerr << text << '\n';
        errors_++;
    }

    // Sentential form = terminals matched so far + the stack from top to bottom (without $).
    void printSententialForm() {
        std::string form;
        for (const std::string& terminal : matched_) form += terminal + ' ';
        for (size_t i = stack_.size() - 1; i > 0; i--) form += stack_[i].name + ' ';
        if (!form.empty()) form.pop_back();
        out_ << form << '\n';
    }

    const ParseTable& table_;
    Lexer& lexer_;
    std::ostream& out_;
    std::vector<GrammarSymbol> stack_;  // back() is the top
    std::vector<std::string> matched_;
    Token lookahead_{"", "", 1};
    int errors_ = 0;
};

}  // namespace

int parse(const Grammar& grammar, const ParseTable& table, Lexer& lexer, std::ostream& out) {
    return PredictiveParser(grammar, table, lexer, out).run();
}
