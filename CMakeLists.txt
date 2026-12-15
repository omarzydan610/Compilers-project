cmake_minimum_required(VERSION 3.16)
project(CompilerPhases CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Phase 1: the lexical analyzer generator, shared by both programs.
add_library(lexer STATIC
    src/lexer/regex.cpp
    src/lexer/rule_parser.cpp
    src/lexer/nfa.cpp
    src/lexer/dfa.cpp
    src/lexer/lexer.cpp
)
target_include_directories(lexer PUBLIC src src/lexer)

add_executable(lexgen src/lexgen_main.cpp)
target_link_libraries(lexgen PRIVATE lexer)

# Phase 2: the LL(1) parser generator.
add_executable(parsergen
    src/parsergen_main.cpp
    src/parser/grammar.cpp
    src/parser/grammar_transform.cpp
    src/parser/first_follow.cpp
    src/parser/parse_table.cpp
    src/parser/parser.cpp
)
target_include_directories(parsergen PRIVATE src/parser)
target_link_libraries(parsergen PRIVATE lexer)

# Runs lexgen on the sample program and compares the token stream with the expected one.
enable_testing()
add_test(NAME sample_program
    COMMAND ${CMAKE_COMMAND}
        -DLEXGEN=$<TARGET_FILE:lexgen>
        -DRULES=${CMAKE_SOURCE_DIR}/input/rules.txt
        -DPROGRAM=${CMAKE_SOURCE_DIR}/input/program.java
        -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/expected_tokens.txt
        -DOUT_DIR=${CMAKE_BINARY_DIR}/test_output
        -P ${CMAKE_SOURCE_DIR}/tests/check_tokens.cmake
)

# Parses a valid program with the original grammar: checks the derivation and
# the grammar produced by removing left recursion and left factoring.
add_test(NAME parse_valid_program
    COMMAND ${CMAKE_COMMAND}
        -DPARSERGEN=$<TARGET_FILE:parsergen>
        -DRULES=${CMAKE_SOURCE_DIR}/input/rules.txt
        -DGRAMMAR=${CMAKE_SOURCE_DIR}/input/grammar.txt
        -DPROGRAM=${CMAKE_SOURCE_DIR}/tests/valid_program.java
        -DEXPECTED_DERIVATION=${CMAKE_SOURCE_DIR}/tests/expected_derivation_valid.txt
        -DEXPECTED_GRAMMAR=${CMAKE_SOURCE_DIR}/tests/expected_grammar_ll1.txt
        -DOUT_DIR=${CMAKE_BINARY_DIR}/test_parse_valid
        -P ${CMAKE_SOURCE_DIR}/tests/check_parser.cmake
)

# Parses the phase 1 program, which has syntax errors: checks the error recovery.
add_test(NAME parse_with_errors
    COMMAND ${CMAKE_COMMAND}
        -DPARSERGEN=$<TARGET_FILE:parsergen>
        -DRULES=${CMAKE_SOURCE_DIR}/input/rules.txt
        -DGRAMMAR=${CMAKE_SOURCE_DIR}/input/grammar_ll1.txt
        -DPROGRAM=${CMAKE_SOURCE_DIR}/input/program.java
        -DEXPECTED_DERIVATION=${CMAKE_SOURCE_DIR}/tests/expected_derivation_errors.txt
        -DOUT_DIR=${CMAKE_BINARY_DIR}/test_parse_errors
        -P ${CMAKE_SOURCE_DIR}/tests/check_parser.cmake
)

# A grammar that is not LL(1) (dangling else) must be rejected.
add_test(NAME reject_not_ll1_grammar
    COMMAND parsergen
        ${CMAKE_SOURCE_DIR}/input/rules.txt
        ${CMAKE_SOURCE_DIR}/tests/not_ll1_grammar.txt
        ${CMAKE_SOURCE_DIR}/input/program.java
        ${CMAKE_BINARY_DIR}/test_not_ll1
)
set_tests_properties(reject_not_ll1_grammar PROPERTIES PASS_REGULAR_EXPRESSION "is not LL\\(1\\)")
