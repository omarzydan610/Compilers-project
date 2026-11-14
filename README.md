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

## Source layout

| File              | Responsibility                                       |
|-------------------|------------------------------------------------------|
| `src/regex.*`     | tokenize regular-expression text into symbols        |
| `src/rule_parser.*` | read the rules file into an ordered list of rules  |
| `src/nfa.*`       | Thompson's construction and combining the NFAs       |
| `src/dfa.*`       | subset construction, minimization, table printing    |
| `src/lexer.*`     | DFA simulation, symbol table, error recovery         |
| `src/main.cpp`    | command-line entry point that wires the pipeline     |
