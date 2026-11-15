/* Flex version of the lexical rules in input/rules.txt.
 *
 *   flex lexer.l               generates lex.yy.c
 *   cc lex.yy.c -o flexlexer   compiles it
 *   ./flexlexer < program      prints one token class per line
 *
 * Like our lexgen, Flex picks the longest match, and on a tie the rule listed first.
 */

/* ---------- Section 1: options, C declarations, regular definitions ---------- */

%option noyywrap nounput noinput yylineno

%{
#include <stdio.h>
#include <string.h>

/* Symbol table: every identifier once, in order of first appearance. */
#define MAX_SYMBOLS 1000
static char* symbols[MAX_SYMBOLS];
static int symbolCount = 0;

static void addToSymbolTable(const char* name) {
    for (int i = 0; i < symbolCount; i++) {
        if (strcmp(symbols[i], name) == 0) return;
    }
    if (symbolCount < MAX_SYMBOLS) symbols[symbolCount++] = strdup(name);
}
%}

letter   [a-zA-Z]
digit    [0-9]
digits   {digit}+

%%

 /* ---------- Section 2: rules (pattern  { action }) ---------- */

 /* Keywords come before id so that "while" is a keyword, not an identifier. */
"boolean"|"int"|"float"|"if"|"else"|"while"     { printf("%s\n", yytext); }

{letter}({letter}|{digit})*                     { printf("id\n"); addToSymbolTable(yytext); }
{digits}|{digits}"."{digits}("E"{digits})?      { printf("num\n"); }
"=="|"!="|">"|">="|"<"|"<="                     { printf("relop\n"); }
"="                                             { printf("assign\n"); }
"+"|"-"                                         { printf("addop\n"); }
"*"|"/"                                         { printf("mulop\n"); }
[;,(){}]                                        { printf("%s\n", yytext); }

[ \t\r\n]+                                      { /* blanks between tokens are skipped */ }

 /* Error recovery: report the character and continue with the next one. */
.                                               { fprintf(stderr, "error: line %d: unexpected character '%s'\n", yylineno, yytext); }

%%

/* ---------- Section 3: C code ---------- */

int main(void) {
    yylex();  /* runs the generated DFA over stdin until the end of the input */

    FILE* table = fopen("symbol_table.txt", "w");
    if (table != NULL) {
        for (int i = 0; i < symbolCount; i++) fprintf(table, "%d %s\n", i, symbols[i]);
        fclose(table);
    }
    return 0;
}
