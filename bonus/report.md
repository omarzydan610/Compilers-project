# Bonus Report: Generating the Lexical Analyzer with Flex

## 1. Introduction

**Lex** is the classic Unix tool that generates a lexical analyzer from a list of regular
expressions; **Flex** ("fast lex") is its free, widely used successor. It does automatically
what our own `lexgen` does by hand:

```
regular expressions  ─►  NFA  ─►  DFA  ─►  C source code of a lexer (lex.yy.c)
```

In this report we use Flex to generate a lexical analyzer for the same lexical rules as the
assignment (`input/rules.txt`), run it on the same test program, and compare its output
with the output of our `lexgen`.

Files used (folder `bonus/`):

| File        | Contents                                                        |
|-------------|-----------------------------------------------------------------|
| `lexer.l`   | the Flex specification of the assignment's lexical rules        |
| `run.sh`    | runs every step: generate, compile, run, compare                |
| `report.md` | this report                                                     |

## 2. Installing Flex

| System  | Steps                                                                                     |
|---------|-------------------------------------------------------------------------------------------|
| macOS   | Flex comes with the Xcode command-line tools: `xcode-select --install` (or `brew install flex`) |
| Linux   | `sudo apt install flex` (Debian/Ubuntu)                                                    |
| Windows | Install *Flex for Windows* from GnuWin32 (http://gnuwin32.sourceforge.net/packages/flex.htm) and a C compiler such as MinGW, then add both `bin` folders to `PATH` |

Check the installation:

```sh
flex --version        # we used flex 2.6.4
```

> **Screenshot 1:** the terminal showing `flex --version`.
> Save it as `screenshots/1-version.png` and replace this note with
> `![flex --version](screenshots/1-version.png)`.

## 3. Structure of a Flex specification

A Flex file (`.l`) has three sections separated by `%%`:

```
definitions        options, C declarations in %{ ... %}, and named regular definitions
%%
rules              pattern   { C code to run when the pattern matches }
%%
user code          ordinary C code, usually main()
```

Inside the actions Flex provides:

| Name        | Meaning                                              |
|-------------|------------------------------------------------------|
| `yytext`    | the text of the current match (the lexeme)           |
| `yyleng`    | its length                                           |
| `yylineno`  | the current line number (enabled by `%option yylineno`) |
| `yylex()`   | the generated lexer: scans the input and runs the actions |

Flex resolves conflicts exactly like our `lexgen`:

1. **Longest match:** the rule that matches the longest prefix of the input wins.
2. **Rule order:** if several rules match the same longest prefix, the one listed first wins.

## 4. Translating the lexical rules to Flex

| Our rules file (`input/rules.txt`)                 | Flex (`bonus/lexer.l`)                          |
|----------------------------------------------------|-------------------------------------------------|
| `letter = a-z \| A-Z`                              | `letter   [a-zA-Z]`                             |
| `digit = 0 - 9`                                    | `digit    [0-9]`                                |
| `digits = digit+`                                  | `digits   {digit}+`                             |
| `{boolean int float}`, `{ if else while }`         | `"boolean"\|"int"\|"float"\|"if"\|"else"\|"while"` |
| `id: letter (letter\|digit)*`                      | `{letter}({letter}\|{digit})*`                  |
| `num: digit+ \| digit+ . digits ( \L \| E digits)` | `{digits}\|{digits}"."{digits}("E"{digits})?`   |
| `relop: \=\= \| !\= \| > \| >\= \| < \| <\=`       | `"=="\|"!="\|">"\|">="\|"<"\|"<="`              |
| `assign: =`                                        | `"="`                                           |
| `addop: \+ \| \-`                                  | `"+"\|"-"`                                      |
| `mulop: \* \| /`                                   | `"*"\|"/"`                                      |
| `[; , \( \) { }]`                                  | `[;,(){}]`                                      |
| blanks between tokens are optional                 | `[ \t\r\n]+` with an empty action               |
| error recovery                                     | `.` (any other character): print an error and continue |

Notes on the translation:

- Named definitions are written `name pattern` in section 1 and used as `{name}` in rules.
- Literal text is written in double quotes (`"=="`), so no backslash escapes are needed.
- `\L | E digits` (lambda or an exponent) becomes the optional operator `( ... )?`.
- The keyword rule is placed **before** the `id` rule. Both match `while` with the same length,
  so rule order makes it a keyword. `whilex` is still an `id`, because it is a longer match.
- The last rule `.` matches any single character that no other rule matches. Its action prints
  an error message with the line number and scanning simply continues: this is the error recovery.
- Identifiers are inserted into a small symbol table (an array of strings) in the C code;
  `main()` writes it to `symbol_table.txt` at the end.

The complete specification:

> **Screenshot 2:** `lexer.l` open in the editor.
> Save it as `screenshots/2-lexer-l.png` and replace this note with
> `![lexer.l](screenshots/2-lexer-l.png)`.

## 5. Generating, compiling and running the lexer

### Step 1: generate the lexer with Flex

```sh
flex lexer.l
```

Flex reads the specification and writes `lex.yy.c`, a complete lexical analyzer in C
(about 1,900 lines for our rules).

> **Screenshot 3:** running `flex lexer.l` and the generated `lex.yy.c` in the file list.
> Save it as `screenshots/3-flex.png` and replace this note with `![flex](screenshots/3-flex.png)`.

### Step 2: compile the generated C code

```sh
cc lex.yy.c -o flexlexer
```

Because the specification uses `%option noyywrap`, no Flex library (`-lfl` / `-ll`) is needed.

> **Screenshot 4:** compiling with `cc` (or `gcc`).
> Save it as `screenshots/4-compile.png` and replace this note with `![compile](screenshots/4-compile.png)`.

### Step 3: run it on the test program

```sh
./flexlexer < ../input/program.java
```

The test program:

```java
int sum , count , pass , mnt; while (pass !=10)
{
pass = pass + 1 ;
}
```

> **Screenshot 5:** the token output in the terminal.
> Save it as `screenshots/5-run.png` and replace this note with `![run](screenshots/5-run.png)`.

All three steps (plus a comparison with the expected output) are done by one script:

```sh
cd bonus
./run.sh
```

## 6. Results

Output of the Flex lexer, one token class per line:

```
int
id
,
id
,
id
,
id
;
while
(
id
relop
num
)
{
id
assign
id
addop
num
;
}
```

Symbol table (`symbol_table.txt`):

```
0 sum
1 count
2 pass
3 mnt
```

### Comparison with our `lexgen`

The token stream above is identical to the output of our `lexgen` (`output/tokens.txt`) and to
`tests/expected_tokens.txt`.

We also ran both lexers on 2,003 programs: the assignment's test program, a harder test program
(floats with exponents such as `3.14E5`, every operator, keyword-like identifiers such as `iff`
and `whilex`, numbers like `1.5E` and `12.` that need backing up, and invalid characters such as
`$` and `@`), the test program with Windows line endings, and 2,000 randomly generated programs.
For **every** program both lexers produced the same tokens, the same error messages and the same
symbol table.

> **Screenshot 6 (optional):** both outputs side by side, or `diff` reporting no difference.
> Save it as `screenshots/6-compare.png` and replace this note with `![compare](screenshots/6-compare.png)`.

## 7. Inside the generated lexer

`lex.yy.c` contains a table-driven DFA, the same idea as our `lexgen`:

| In `lex.yy.c`  | Meaning                                              | In our `lexgen`            |
|----------------|------------------------------------------------------|----------------------------|
| `yy_ec[256]`   | maps each character to an *equivalence class* (characters that behave the same, e.g. all letters except `E`) | one column per character |
| `yy_nxt[]`, `yy_base[]`, `yy_chk[]` | the compressed DFA transition table | `Dfa::moves`              |
| `yy_accept[]`  | which rule each DFA state accepts                    | `Dfa::token`               |
| `yylex()`      | runs the DFA, remembering the last accepting state, then runs that rule's action | `Lexer::nextToken()` |

Running `flex -v lexer.l` prints statistics about the automata Flex built for our rules:

```
119 NFA states
43 DFA states
28 equivalence classes
```

Our `lexgen` builds a minimal DFA of 44 states for the rules file. The numbers are close but not
directly comparable: Flex's automaton also contains the whitespace rule and the catch-all `.`
error rule, and Flex compresses its table using equivalence classes instead of minimizing it.

## 8. Flex compared with our lexical analyzer generator

|                         | Flex                                   | Our `lexgen`                              |
|-------------------------|----------------------------------------|-------------------------------------------|
| Input                   | `.l` file: regular expressions + C actions | rules file: regular definitions and expressions |
| Algorithm               | regex → NFA → DFA                      | regex → NFA (Thompson) → DFA (subset construction) → minimal DFA |
| Output                  | C source code (`lex.yy.c`) to compile  | a transition table, simulated directly    |
| Conflict resolution     | longest match, then first rule         | longest match, then first rule            |
| What happens on a match | any C code (the action)                | the token class is reported               |
| Errors                  | written as a rule (`.`)                | built in: report and skip one character   |
| Table size              | compressed (equivalence classes)       | one column per character                  |

## 9. Conclusion

With Flex, a lexical analyzer for the assignment's language takes a short specification and three
commands (`flex`, `cc`, run). It uses the same theory as our own generator (regular expressions,
finite automata, longest match and rule priority) and, on all the programs we tested, produced
exactly the same output as our `lexgen`.

## Screenshot checklist

| # | What to capture                                 | File name                     |
|---|-------------------------------------------------|-------------------------------|
| 1 | `flex --version`                                | `screenshots/1-version.png`   |
| 2 | `lexer.l` open in the editor                    | `screenshots/2-lexer-l.png`   |
| 3 | `flex lexer.l` and the generated `lex.yy.c`     | `screenshots/3-flex.png`      |
| 4 | compiling `lex.yy.c`                            | `screenshots/4-compile.png`   |
| 5 | running the lexer on the test program           | `screenshots/5-run.png`       |
| 6 | (optional) comparison with `lexgen`'s output    | `screenshots/6-compare.png`   |
