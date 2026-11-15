#!/bin/sh
# Generates a lexical analyzer with Flex, compiles it, runs it on the test program
# and compares its tokens with the expected ones.
#
#   usage: ./run.sh [program-file]        (default: ../input/program.java)

set -e
cd "$(dirname "$0")"
PROGRAM="${1:-../input/program.java}"
mkdir -p build

echo "1) flex lexer.l  ->  build/lex.yy.c"
flex -o build/lex.yy.c lexer.l

echo "2) cc build/lex.yy.c  ->  build/flexlexer"
cc build/lex.yy.c -o build/flexlexer

echo "3) build/flexlexer < $PROGRAM"
(cd build && ./flexlexer) < "$PROGRAM" > build/tokens.txt
cat build/tokens.txt

echo "symbol table:"
cat build/symbol_table.txt

if [ -z "$1" ]; then
    echo "4) compare with tests/expected_tokens.txt"
    diff build/tokens.txt ../tests/expected_tokens.txt && echo "same tokens as expected"
fi
