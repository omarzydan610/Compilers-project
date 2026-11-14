execute_process(COMMAND ${LEXGEN} ${RULES} ${PROGRAM} ${OUT_DIR} RESULT_VARIABLE result)
if(result)
    message(FATAL_ERROR "lexgen failed")
endif()

execute_process(
    COMMAND ${CMAKE_COMMAND} -E compare_files ${OUT_DIR}/tokens.txt ${EXPECTED}
    RESULT_VARIABLE different)
if(different)
    message(FATAL_ERROR "tokens.txt does not match ${EXPECTED}")
endif()
