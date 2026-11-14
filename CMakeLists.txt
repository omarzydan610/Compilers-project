cmake_minimum_required(VERSION 3.16)
project(LexicalAnalyzerGenerator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(lexgen
    src/main.cpp
    src/regex.cpp
    src/rule_parser.cpp
    src/nfa.cpp
    src/dfa.cpp
    src/lexer.cpp
)

if(MSVC)
    target_compile_options(lexgen PRIVATE /W4)
else()
    target_compile_options(lexgen PRIVATE -Wall -Wextra -pedantic)
endif()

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
