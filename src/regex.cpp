#include "regex.h"

#include <cctype>
#include <stdexcept>

namespace {

using Kind = Symbol::Kind;

const std::map<char, Kind> OPERATORS = {
    {'|', Kind::Or}, {'*', Kind::Star}, {'+', Kind::Plus}, {'(', Kind::LParen}, {')', Kind::RParen},
};

bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c));
}

Symbol singleChar(char c) {
    return {Kind::Chars, c, c};
}

// Reads one literal character at text[pos], honoring a backslash escape.
char readLiteral(const std::string& text, size_t& pos) {
    if (text[pos] == '\\' && pos + 1 < text.size()) ++pos;
    return text[pos++];
}

// Returns the longest definition name that starts at text[pos], or "" if there is none.
std::string definitionAt(const std::string& text, size_t pos,
                         const std::map<std::string, Pattern>& definitions) {
    std::string longest;
    for (const auto& [name, pattern] : definitions) {
        if (name.size() > longest.size() && text.compare(pos, name.size(), name) == 0) {
            longest = name;
        }
    }
    return longest;
}

}  // namespace

Pattern tokenizeRegex(const std::string& text, const std::map<std::string, Pattern>& definitions) {
    Pattern pattern;
    size_t pos = 0;

    while (pos < text.size()) {
        char c = text[pos];

        if (isSpace(c)) {
            ++pos;
            continue;
        }

        if (text.compare(pos, 2, "\\L") == 0) {
            pattern.push_back({Kind::Lambda});
            pos += 2;
            continue;
        }

        if (c == '-') {  // range: turns the previous character into [from, to], e.g. a - z
            if (pattern.empty() || pattern.back().kind != Kind::Chars) {
                throw std::runtime_error("range without a start character in: " + text);
            }
            ++pos;
            while (pos < text.size() && isSpace(text[pos])) ++pos;
            if (pos == text.size()) {
                throw std::runtime_error("range without an end character in: " + text);
            }
            pattern.back().to = readLiteral(text, pos);
            continue;
        }

        auto op = OPERATORS.find(c);
        if (op != OPERATORS.end()) {
            pattern.push_back({op->second});
            ++pos;
            continue;
        }

        std::string name = definitionAt(text, pos, definitions);
        if (!name.empty()) {  // regular definition: inline its pattern in parentheses
            const Pattern& definition = definitions.at(name);
            pattern.push_back({Kind::LParen});
            pattern.insert(pattern.end(), definition.begin(), definition.end());
            pattern.push_back({Kind::RParen});
            pos += name.size();
            continue;
        }

        pattern.push_back(singleChar(readLiteral(text, pos)));
    }
    return pattern;
}

Pattern literalPattern(const std::string& word) {
    Pattern pattern;
    for (char c : word) pattern.push_back(singleChar(c));
    return pattern;
}
