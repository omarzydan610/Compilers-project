// lexgen: builds a lexical analyzer from a rules file and runs it on a program.
//
//   usage: lexgen <rules-file> <program-file> <output-dir>
//
// Writes transition_table.txt, tokens.txt and symbol_table.txt to <output-dir>.

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "dfa.h"
#include "lexer.h"
#include "nfa.h"
#include "rule_parser.h"

namespace fs = std::filesystem;

static std::ifstream openFile(const fs::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("cannot open " + path.string());
    return file;
}

static std::string readFile(const fs::path& path) {
    std::ifstream file = openFile(path);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "usage: lexgen <rules-file> <program-file> <output-dir>\n";
        return 1;
    }

    try {
        std::ifstream rulesFile = openFile(argv[1]);
        std::vector<TokenRule> rules = parseRules(rulesFile);
        Dfa dfa = minimize(toDfa(buildNfa(rules)));

        fs::path outDir = argv[3];
        fs::create_directories(outDir);

        std::ofstream tableFile(outDir / "transition_table.txt");
        printTransitionTable(dfa, rules, tableFile);

        std::vector<std::string> tokenNames;
        for (const TokenRule& rule : rules) tokenNames.push_back(rule.name);

        Lexer lexer(dfa, tokenNames, readFile(argv[2]));
        std::ofstream tokensFile(outDir / "tokens.txt");
        while (std::optional<Token> token = lexer.nextToken()) {
            tokensFile << token->type << '\n';
        }

        std::ofstream symbolsFile(outDir / "symbol_table.txt");
        const std::vector<std::string>& symbols = lexer.symbolTable();
        for (size_t i = 0; i < symbols.size(); i++) {
            symbolsFile << i << ' ' << symbols[i] << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
