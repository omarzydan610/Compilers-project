// parsergen: builds an LL(1) parser from a grammar file and parses a program with it,
// reading the program's tokens from the lexer that lexgen builds from the rules file.
//
//   usage: parsergen <lexical-rules> <grammar> <program> <output-dir>
//
// Writes to <output-dir>:
//   grammar_ll1.txt    the grammar after removing left recursion and left factoring
//   first_follow.txt   FIRST and FOLLOW sets
//   parsing_table.txt  the predictive parsing table
//   derivation.txt     the leftmost derivation, one sentential form per line, and errors

#include <filesystem>
#include <fstream>
#include <iostream>

#include "dfa.h"
#include "file_io.h"
#include "first_follow.h"
#include "grammar.h"
#include "grammar_transform.h"
#include "lexer.h"
#include "nfa.h"
#include "parse_table.h"
#include "parser.h"
#include "rule_parser.h"

namespace fs = std::filesystem;

int main(int argc, char* argv[]) {
    if (argc != 5) {
        std::cerr << "usage: parsergen <lexical-rules> <grammar> <program> <output-dir>\n";
        return 1;
    }

    try {
        std::ifstream rulesFile = openFile(argv[1]);
        std::vector<TokenRule> rules = parseRules(rulesFile);
        std::vector<std::string> tokenNames;
        for (const TokenRule& rule : rules) tokenNames.push_back(rule.name);
        Lexer lexer(minimize(toDfa(buildNfa(rules))), tokenNames, readFile(argv[3]));

        std::ifstream grammarFile = openFile(argv[2]);
        Grammar grammar = leftFactor(eliminateLeftRecursion(parseGrammar(grammarFile)));
        SymbolSets first = computeFirst(grammar);
        SymbolSets follow = computeFollow(grammar, first);

        fs::path outDir = argv[4];
        fs::create_directories(outDir);

        std::ofstream grammarOut(outDir / "grammar_ll1.txt");
        printGrammar(grammar, grammarOut);

        std::ofstream setsOut(outDir / "first_follow.txt");
        printSets("FIRST", grammar, first, setsOut);
        printSets("FOLLOW", grammar, follow, setsOut);

        ParseTable table = buildParseTable(grammar, first, follow);
        std::ofstream tableOut(outDir / "parsing_table.txt");
        printParseTable(grammar, table, tableOut);

        std::ofstream derivationOut(outDir / "derivation.txt");
        int errors = parse(grammar, table, lexer, derivationOut);
        std::cout << (errors == 0 ? "accepted" : "finished with " + std::to_string(errors) + " error(s)") << '\n';
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
