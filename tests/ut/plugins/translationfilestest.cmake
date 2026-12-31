# Checks which TS_FILES aide_add_plugin() refuses. Run with
#   cmake -DHELPERS=<AidePluginHelpers.cmake> -P <this file>
#
# Starts itself once per list with TS_FILES set, because a refused one ends the
# script.
cmake_minimum_required(VERSION 3.26)

if(DEFINED TS_FILES)
  include("${HELPERS}")
  string(REPLACE "," ";" files "${TS_FILES}")
  _aide_check_plugin_translation_files("test" "com.acme.a" "${files}")
  message(STATUS "accepted")
  return()
endif()

# Fails unless checking the files <files> (separated by commas) prints the text
# <expected>, and is an error if <result> is REFUSED.
function(check result files expected)
  execute_process(
    COMMAND
      ${CMAKE_COMMAND} -DHELPERS=${HELPERS} -DTS_FILES=${files} -P
      ${CMAKE_CURRENT_FUNCTION_LIST_FILE}
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
  )
  if(exit_code EQUAL 0)
    set(actual ACCEPTED)
  else()
    set(actual REFUSED)
  endif()
  string(FIND "${output}" "${expected}" found)
  if(NOT actual STREQUAL result OR found EQUAL -1)
    message(
      SEND_ERROR
      "Expected ${result} with '${expected}' for ${files}\nbut got ${actual}:\n"
      "${output}"
    )
  endif()
endfunction()

check(ACCEPTED "com.acme.a_de.ts" "accepted")
check(ACCEPTED "res/com.acme.a_de.ts,/abs/com.acme.a_zh_CN.ts" "accepted")
check(REFUSED "de.ts" "de.ts must be named com.acme.a_<language>.ts")
check(REFUSED "com.acme.b_de.ts" "com.acme.b_de.ts must be named")
check(REFUSED "com.acme.a_.ts" "com.acme.a_.ts must be named")
check(REFUSED "com.acme.a__de.ts" "com.acme.a__de.ts must be named")
check(REFUSED "com.acme.a_de_.ts" "com.acme.a_de_.ts must be named")
check(REFUSED "com.acme.a_de.qm" "com.acme.a_de.qm must be named")
check(REFUSED "comXacmeXa_de.ts" "comXacmeXa_de.ts must be named")
check(REFUSED "com.acme.a_de.ts,a_fr.ts" "a_fr.ts must be named")
