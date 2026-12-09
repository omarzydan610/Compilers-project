# Runs parsergen and compares its derivation (and optionally its LL(1) grammar)
# with the expected files.

execute_process(COMMAND ${PARSERGEN} ${RULES} ${GRAMMAR} ${PROGRAM} ${OUT_DIR}
    RESULT_VARIABLE result OUTPUT_QUIET ERROR_QUIET)
if(result)
    message(FATAL_ERROR "parsergen failed")
endif()

function(compare actual expected)
    execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files ${actual} ${expected} RESULT_VARIABLE different)
    if(different)
        message(FATAL_ERROR "${actual} does not match ${expected}")
    endif()
endfunction()

compare(${OUT_DIR}/derivation.txt ${EXPECTED_DERIVATION})
if(EXPECTED_GRAMMAR)
    compare(${OUT_DIR}/grammar_ll1.txt ${EXPECTED_GRAMMAR})
endif()
