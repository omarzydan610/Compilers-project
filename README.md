# Compiler Project

- **Phase 1, `lexgen`:** a lexical analyzer generator. It builds a lexer from a file of
  regular expressions (rules → NFA → DFA → minimal DFA) and runs it on a program.
- **Phase 2, `parsergen`:** an LL(1) parser generator. It reads a grammar, removes left
  recursion and left factors it, computes FIRST/FOLLOW, builds the predictive parsing table
  and parses a program, asking the Phase 1 lexer for each next token.

## Build

```sh
cmake -S . -B build
cmake --build build
```

## Run phase 1 (lexer)

```sh
./build/lexgen input/rules.txt input/program.java output
```

This writes three files to `output/`:

| File                   | Contents                                  |
|------------------------|-------------------------------------------|
| `transition_table.txt` | transition table of the minimal DFA       |
| `tokens.txt`           | recognized token classes, one per line    |
| `symbol_table.txt`     | identifiers found in the program          |

## Run phase 2 (parser)

```sh
./build/parsergen input/rules.txt input/grammar.txt input/program.java output
```

The arguments are the lexical rules, the grammar, the program and the output folder.
It prints `accepted` or the number of errors, and writes to `output/`:

| File                | Contents                                                         |
|---------------------|------------------------------------------------------------------|
| `grammar_ll1.txt`   | the grammar after removing left recursion and left factoring     |
| `first_follow.txt`  | FIRST and FOLLOW of every nonterminal                            |
| `parsing_table.txt` | the predictive parsing table, one line per non-empty cell        |
| `derivation.txt`    | the leftmost derivation (one sentential form per line) and errors |

If the grammar is not LL(1), it stops with a message listing every conflicting cell.

Grammar files:

| File                      | Contents                                                  |
|---------------------------|-----------------------------------------------------------|
| `input/grammar.txt`       | the grammar from the assignment (left recursive)          |
| `input/grammar_ll1.txt`   | the same grammar, made LL(1) by hand                      |

Programs: `input/program.java` (phase 1 program) and `input/program2.java` (the example
from the phase 2 assignment). Both contain syntax errors for this grammar, so they also
show the error recovery; `tests/valid_program.java` is accepted.

## Test

```sh
ctest --test-dir build --output-on-failure
```

## How the lexer works (phase 1)

1. **Rules file** → each rule's regex is split into symbols; definition names are
   replaced by their patterns and ranges like `a-z` become a single symbol.
2. **NFA** → Thompson's construction per rule, all joined by a new start state.
   Each rule's final state remembers the rule's index (its priority).
3. **DFA** → subset construction. A state accepting several rules keeps the one
   with the smallest index.
4. **Minimal DFA** → partition refinement, starting with one group per accepted token.
5. **Lexer** → walks the DFA, keeping the last accepting state to get the longest match.

## How the parser works (phase 2)

1. **Grammar file** → rules start with `#` and look like `LHS = RHS` (or `::=`); a rule may
   continue on the next lines. Terminals are quoted, `\L` is lambda, `|` separates
   alternatives and a backslash escapes a character inside quotes.
2. **Bonus: left recursion** → textbook algorithm: for each nonterminal Ai (in file order),
   replace `Ai -> Aj x` (j < i) by Aj's alternatives, then turn `A -> A x | y` into
   `A -> y A_1`, `A_1 -> x A_1 | \L`.
3. **Bonus: left factoring** → repeatedly turn `A -> x y | x z` into `A -> x A_1`,
   `A_1 -> y | z`, using the longest common prefix.
4. **FIRST / FOLLOW** → the textbook rules, repeated until no set changes.
5. **Parsing table** → `A -> x` goes in `M[A, a]` for each `a` in FIRST(x), and for each `a`
   in FOLLOW(A) if x can derive lambda. Two productions in one cell → not LL(1).
   Empty cells whose terminal is in FOLLOW(A) are marked `sync`.
6. **Parser** → a stack starting with `$ START`. A nonterminal on top is replaced by the
   table entry, a terminal on top must match the current token.
7. **Panic-mode recovery** → a terminal that does not match is reported as missing and
   popped; an empty cell skips the token; a `sync` cell pops the nonterminal.

## Assumptions (phase 1)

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

## Assumptions (phase 2)

- **Terminal names are the lexer's token names.** So the grammar uses `'assign'` for `=`
  and `SIGN = 'addop'`, because the lexer returns `assign` for `=` and `addop` for `+`/`-`.
- **The test grammar is the one in the "input file example"** (start symbol `METHOD_BODY`),
  unchanged except for the token names above. It has no `int a, b;` declarations and no
  `if` without `else`, so both example programs produce (recovered) syntax errors.
- **The start symbol** is the left-hand side of the first rule.
- **Sentential forms** show terminals by their token names (`id`, `num`), not the lexemes.
  A line is printed after each expansion; error messages appear where they happen.
- **New nonterminals** are named `A_1`, `A_2`, ... so the output grammar can be read again.
- **Curly quotes** (from copying the assignment PDF) are treated as plain quotes.
- **Left recursion removal** follows the textbook algorithm, which assumes no lambda
  productions; recursion hidden behind a nonterminal that derives lambda is not removed.
  A nonterminal whose every alternative is left recursive derives nothing and is kept.

## Bonus (phase 1): Flex

`bonus/` contains the same lexical rules written for Flex (`lexer.l`) and a script that
generates, compiles and runs that lexer (`run.sh`).

```sh
cd bonus && ./run.sh
```

## Source layout

| File                            | Responsibility                                       |
|---------------------------------|------------------------------------------------------|
| `src/lexer/regex.*`             | tokenize regular-expression text into symbols        |
| `src/lexer/rule_parser.*`       | read the rules file into an ordered list of rules    |
| `src/lexer/nfa.*`               | Thompson's construction and combining the NFAs       |
| `src/lexer/dfa.*`               | subset construction, minimization, table printing    |
| `src/lexer/lexer.*`             | DFA simulation, symbol table, error recovery         |
| `src/parser/grammar.*`          | read and print the grammar file                      |
| `src/parser/grammar_transform.*`| bonus: left recursion removal and left factoring     |
| `src/parser/first_follow.*`     | FIRST and FOLLOW sets                                |
| `src/parser/parse_table.*`      | predictive parsing table and LL(1) check             |
| `src/parser/parser.*`           | table-driven parser, derivation, panic-mode recovery |
| `src/lexgen_main.cpp`           | phase 1 program                                      |
| `src/parsergen_main.cpp`        | phase 2 program                                      |
| `src/file_io.h`                 | small file reading helpers                           |
