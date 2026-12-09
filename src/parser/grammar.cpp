#include "grammar.h"

#include <cctype>
#include <stdexcept>

bool operator==(const GrammarSymbol& a, const GrammarSymbol& b) {
    return a.name == b.name && a.terminal == b.terminal;
}

bool operator!=(const GrammarSymbol& a, const GrammarSymbol& b) {
    return !(a == b);
}

namespace {

bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c));
}

std::string trim(const std::string& text) {
    size_t begin = 0, end = text.size();
    while (begin < end && isSpace(text[begin])) begin++;
    while (end > begin && isSpace(text[end - 1])) end--;
    return text.substr(begin, end - begin);
}

// Grammars copied from the assignment use curly quotes; treat them as plain ones.
std::string normalizeQuotes(std::string text) {
    for (const std::string curly : {"‘", "’"}) {
        size_t pos;
        while ((pos = text.find(curly)) != std::string::npos) text.replace(pos, curly.size(), "'");
    }
    return text;
}

// Reads 'name' starting at the opening quote. A backslash escapes the next character.
GrammarSymbol readTerminal(const std::string& text, size_t& i) {
    std::string name;
    i++;  // opening quote
    while (i < text.size() && text[i] != '\'') {
        if (text[i] == '\\' && i + 1 < text.size()) i++;
        name += text[i];
        i++;
    }
    if (i == text.size()) throw std::runtime_error("missing closing quote in: " + text);
    i++;  // closing quote
    if (name.empty()) throw std::runtime_error("empty terminal '' in: " + text);
    return {name, true};
}

// Reads a nonterminal name: everything up to a space, a quote, '|' or '\'.
GrammarSymbol readNonterminal(const std::string& text, size_t& i) {
    std::string name;
    while (i < text.size() && !isSpace(text[i]) && text[i] != '\'' && text[i] != '|' && text[i] != '\\') {
        name += text[i];
        i++;
    }
    if (name.empty()) throw std::runtime_error("unexpected '" + std::string(1, text[i]) + "' in: " + text);
    return {name, false};
}

// Splits a right-hand side such as  A 'b' | \L  into its alternatives.
std::vector<Alternative> parseRightSide(const std::string& text) {
    std::vector<Alternative> alternatives(1);
    size_t i = 0;
    while (i < text.size()) {
        if (isSpace(text[i])) {
            i++;
        } else if (text[i] == '|') {
            alternatives.emplace_back();
            i++;
        } else if (text.compare(i, EPSILON.size(), EPSILON) == 0) {
            i += EPSILON.size();  // \L adds no symbol
        } else if (text[i] == '\'') {
            alternatives.back().push_back(readTerminal(text, i));
        } else {
            alternatives.back().push_back(readNonterminal(text, i));
        }
    }
    return alternatives;
}

// Adds one rule "LHS = RHS" (or "LHS ::= RHS"). A nonterminal may have several rules.
void addRule(Grammar& grammar, const std::string& text) {
    size_t equals = text.find('=');
    if (equals == std::string::npos) throw std::runtime_error("missing '=' in rule: " + text);

    std::string lhs = trim(text.substr(0, equals));
    if (lhs.size() >= 2 && lhs.compare(lhs.size() - 2, 2, "::") == 0) lhs = trim(lhs.substr(0, lhs.size() - 2));
    if (lhs.empty() || lhs.find_first_of(" \t'|\\") != std::string::npos) {
        throw std::runtime_error("invalid left-hand side in rule: " + text);
    }

    if (grammar.rules.count(lhs) == 0) grammar.nonterminals.push_back(lhs);
    for (const Alternative& alternative : parseRightSide(text.substr(equals + 1))) {
        grammar.rules[lhs].push_back(alternative);
    }
}

void checkAllDefined(const Grammar& grammar) {
    for (const auto& [lhs, alternatives] : grammar.rules) {
        for (const Alternative& alternative : alternatives) {
            for (const GrammarSymbol& symbol : alternative) {
                if (!symbol.terminal && grammar.rules.count(symbol.name) == 0) {
                    throw std::runtime_error("nonterminal " + symbol.name + " is used in " + lhs + " but never defined");
                }
            }
        }
    }
}

std::string quote(const std::string& name) {
    std::string text = "'";
    for (char c : name) {
        if (c == '\'' || c == '\\') text += '\\';
        text += c;
    }
    return text + "'";
}

// "B 'c'" or "\L"
std::string alternativeText(const Alternative& alternative) {
    if (alternative.empty()) return EPSILON;
    std::string text;
    for (const GrammarSymbol& symbol : alternative) {
        if (!text.empty()) text += ' ';
        text += symbol.terminal ? quote(symbol.name) : symbol.name;
    }
    return text;
}

}  // namespace

Grammar parseGrammar(std::istream& in) {
    // A rule starts with '#' and continues on the following lines until the next '#'.
    std::vector<std::string> ruleTexts;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(normalizeQuotes(line));
        if (line.empty()) continue;
        if (line[0] == '#') {
            ruleTexts.push_back(line.substr(1));
        } else if (ruleTexts.empty()) {
            throw std::runtime_error("a grammar rule must start with '#': " + line);
        } else {
            ruleTexts.back() += ' ' + line;
        }
    }

    Grammar grammar;
    for (const std::string& text : ruleTexts) addRule(grammar, text);
    if (grammar.nonterminals.empty()) throw std::runtime_error("the grammar has no rules");
    checkAllDefined(grammar);
    return grammar;
}

std::string toString(const std::string& lhs, const Alternative& alternative) {
    return lhs + " -> " + alternativeText(alternative);
}

void printGrammar(const Grammar& grammar, std::ostream& out) {
    for (const std::string& lhs : grammar.nonterminals) {
        out << "# " << lhs << " =";
        const std::vector<Alternative>& alternatives = grammar.rules.at(lhs);
        for (size_t i = 0; i < alternatives.size(); i++) {
            out << (i == 0 ? " " : " | ") << alternativeText(alternatives[i]);
        }
        out << '\n';
    }
}
