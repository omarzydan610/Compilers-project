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
