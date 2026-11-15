# Lexical Analyzer Generator

Phase 1 of the compilers assignment: builds a lexical analyzer from a file of regular
expressions (rules → NFA → DFA → minimal DFA) and runs it on a program.

## Build

```sh
cmake -S . -B build
cmake --build build
```

## Run

```sh
./build/lexgen input/rules.txt input/program.java output
```

This writes three files to `output/`:

| File                   | Contents                                  |
|------------------------|-------------------------------------------|
| `transition_table.txt` | transition table of the minimal DFA       |
| `tokens.txt`           | recognized token classes, one per line    |
| `symbol_table.txt`     | identifiers found in the program          |

## Test

```sh
ctest --test-dir build --output-on-failure
```

## How it works

1. **Rules file** → each rule's regex is split into symbols; definition names are
   replaced by their patterns and ranges like `a-z` become a single symbol.
2. **NFA** → Thompson's construction per rule, all joined by a new start state.
   Each rule's final state remembers the rule's index (its priority).
3. **DFA** → subset construction. A state accepting several rules keeps the one
   with the smallest index.
4. **Minimal DFA** → partition refinement, starting with one group per accepted token.
5. **Lexer** → walks the DFA, keeping the last accepting state to get the longest match.

## Assumptions

- **Keywords and punctuation come before all expressions in priority.** They are reserved,
  but `id` is listed before them in the rules file, so "first listed wins" alone would turn
  `while` into an `id`. Among the expressions, the first listed wins.
- **Longest match beats priority:** `whilex` is an `id`, not `while` followed by `x`.
- **`num` follows the given regex:** an exponent is only allowed after a decimal point,
  so `1E5` is not one number.
- **Characters that are not operators are literals** (e.g. `.`, `E`, `!` in the rules file).
  A definition name is matched as the longest name starting at that position.
- **A line is a definition or an expression** depending on whether `=` or `:` comes first.
- **Whitespace separates tokens** and is skipped. An unexpected character is reported on
  stderr with its line number, skipped, and scanning continues.
- **Output names:** keywords and punctuation are printed as themselves (`while`, `;`);
  other tokens are printed with their rule name (`id`, `relop`, ...).
- **Symbol table** holds each identifier once, in order of first appearance.

## Bonus: Flex

`bonus/` contains the same lexical rules written for Flex (`lexer.l`), a script that
generates, compiles and runs that lexer (`run.sh`), and the bonus report (`report.md`).

```sh
cd bonus && ./run.sh
```

## Source layout

| File              | Responsibility                                       |
|-------------------|------------------------------------------------------|
| `src/regex.*`     | tokenize regular-expression text into symbols        |
| `src/rule_parser.*` | read the rules file into an ordered list of rules  |
| `src/nfa.*`       | Thompson's construction and combining the NFAs       |
| `src/dfa.*`       | subset construction, minimization, table printing    |
| `src/lexer.*`     | DFA simulation, symbol table, error recovery         |
| `src/main.cpp`    | command-line entry point that wires the pipeline     |
