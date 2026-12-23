file(READ "${REFERENCE_CSV}" original)
string(REPLACE "\n0x00," "\n0x00junk," malformed "${original}")
if(original STREQUAL malformed)
    message(FATAL_ERROR "The reference fixture does not contain the expected first code.")
endif()

file(WRITE "${INVALID_CSV}" "${malformed}")
execute_process(
    COMMAND "${TEST_EXECUTABLE}" "${INVALID_CSV}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
    TIMEOUT 10)
file(REMOVE "${INVALID_CSV}")

if(NOT result STREQUAL "1" OR NOT error MATCHES "Invalid or duplicate hexadecimal code on CSV row 2")
    message(FATAL_ERROR "Expected a controlled failure for the malformed catalogue. Exit: ${result}\n${output}\n${error}")
endif()
