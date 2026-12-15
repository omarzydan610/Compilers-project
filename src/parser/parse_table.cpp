#include "parse_table.h"

#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace {

// Puts `production` in M[lhs, terminal]. If the cell already holds a different
// production, the grammar is not LL(1) and the conflict is recorded.
void addEntry(ParseTable& table, const std::string& lhs, const std::string& terminal,
              const Alternative& production, std::vector<std::string>& conflicts) {
    auto [cell, added] = table[lhs].try_emplace(terminal, TableCell{false, production});
    if (!added && cell->second.production != production) {
        conflicts.push_back("M[" + lhs + ", " + terminal + "] has both  " +
                            toString(lhs, cell->second.production) + "  and  " + toString(lhs, production));
    }
}

}  // namespace

ParseTable buildParseTable(const Grammar& grammar, const SymbolSets& first, const SymbolSets& follow) {
    ParseTable table;
    std::vector<std::string> conflicts;

    // A -> x goes in M[A, a] for every a in FIRST(x), and if x can vanish,
    // for every a in FOLLOW(A).
    for (const auto& [lhs, alternatives] : grammar.rules) {
        for (const Alternative& alternative : alternatives) {
            std::set<std::string> terminals = firstOf(alternative, first);
            if (terminals.erase(EPSILON) && follow.count(lhs)) {
                terminals.insert(follow.at(lhs).begin(), follow.at(lhs).end());
            }
            for (const std::string& terminal : terminals) addEntry(table, lhs, terminal, alternative, conflicts);
        }
    }

    if (!conflicts.empty()) {
        std::string message = "the grammar is not LL(1):";
        for (const std::string& conflict : conflicts) message += "\n  " + conflict;
        throw std::runtime_error(message);
    }

    // For error recovery, the empty cells M[A, b] with b in FOLLOW(A) become "sync".
    for (const auto& [lhs, terminals] : follow) {
        for (const std::string& terminal : terminals) table[lhs].try_emplace(terminal, TableCell{true, {}});
    }
    return table;
}

void printParseTable(const Grammar& grammar, const ParseTable& table, std::ostream& out) {
    size_t width = 0;
    for (const auto& [lhs, row] : table) {
        for (const auto& [terminal, cell] : row) width = std::max(width, terminal.size());
    }

    // One block per nonterminal, one line per non-empty cell. Empty cells are errors.
    for (const std::string& lhs : grammar.nonterminals) {
        out << lhs << '\n';
        auto row = table.find(lhs);
        if (row == table.end()) continue;
        for (const auto& [terminal, cell] : row->second) {
            out << "  " << std::left << std::setw(static_cast<int>(width)) << terminal << " : "
                << (cell.sync ? "sync" : toString(lhs, cell.production)) << '\n';
        }
    }
}
