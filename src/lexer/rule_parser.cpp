#include "rule_parser.h"

#include <map>
#include <sstream>
#include <stdexcept>

namespace {

std::string trim(const std::string& text) {
    const char* spaces = " \t\r\n";
    size_t first = text.find_first_not_of(spaces);
    if (first == std::string::npos) return "";
    size_t last = text.find_last_not_of(spaces);
    return text.substr(first, last - first + 1);
}

std::vector<std::string> splitWords(const std::string& text) {
    std::istringstream stream(text);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) words.push_back(word);
    return words;
}

// Removes escape backslashes: "\(" becomes "(".
std::string unescape(const std::string& word) {
    std::string result;
    for (size_t i = 0; i < word.size(); i++) {
        if (word[i] == '\\' && i + 1 < word.size()) i++;
        result += word[i];
    }
    return result;
}

// The symbols listed inside "{ ... }" or "[ ... ]", each becoming its own token class.
std::vector<TokenRule> literalRules(const std::string& line) {
    std::vector<TokenRule> rules;
    for (const std::string& word : splitWords(line.substr(1, line.size() - 2))) {
        std::string symbol = unescape(word);
        rules.push_back({symbol, literalPattern(symbol)});
    }
    return rules;
}

void append(std::vector<TokenRule>& to, const std::vector<TokenRule>& from) {
    to.insert(to.end(), from.begin(), from.end());
}

}  // namespace

std::vector<TokenRule> parseRules(std::istream& in) {
    std::map<std::string, Pattern> definitions;
    std::vector<TokenRule> keywords, punctuation, expressions;

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty()) continue;

        if (line.front() == '{' && line.back() == '}') {
            append(keywords, literalRules(line));
            continue;
        }
        if (line.front() == '[' && line.back() == ']') {
            append(punctuation, literalRules(line));
            continue;
        }

        // "name = regex" is a regular definition, "name: regex" is a token class.
        size_t separator = line.find_first_of("=:");
        if (separator == std::string::npos) {
            throw std::runtime_error("invalid rule: " + line);
        }
        std::string name = trim(line.substr(0, separator));
        Pattern pattern = tokenizeRegex(line.substr(separator + 1), definitions);

        if (line[separator] == '=') {
            definitions[name] = pattern;
        } else {
            expressions.push_back({name, pattern});
        }
    }

    // Keywords and punctuation are reserved, so they take priority over the expressions.
    std::vector<TokenRule> rules;
    append(rules, keywords);
    append(rules, punctuation);
    append(rules, expressions);
    return rules;
}
