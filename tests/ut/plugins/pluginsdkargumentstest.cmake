# Checks that aide_add_plugin_sdk() refuses an empty DEPENDENCIES entry.
# Run with
#   cmake -DHELPERS=<AidePluginHelpers.cmake> -DWORK_DIR=<dir> -P <this file>
#
# Configures a project per call. None has a language, so nothing is built.
cmake_minimum_required(VERSION 3.26)

# Fails unless aide_add_plugin_sdk(sdk <ARGN>) stops with the text <expected>.
function(check_refused expected)
  list(JOIN ARGN " " arguments)
  file(
    WRITE "${WORK_DIR}/CMakeLists.txt"
    "cmake_minimum_required(VERSION 3.26)
project(test LANGUAGES NONE VERSION 1.0.0)
include(\"${HELPERS}\")
aide_add_plugin_sdk(sdk NAMESPACE Acme:: PACKAGE AcmePluginSdk APPLICATION_ID com.acme.app ${arguments})
message(FATAL_ERROR \"accepted\")
"
  )
  execute_process(
    COMMAND ${CMAKE_COMMAND} -S "${WORK_DIR}" -B "${WORK_DIR}/build"
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
  )
  # Messages are wrapped.
  string(REGEX REPLACE "[ \r\n]+" " " output "${output}")
  string(FIND "${output}" "${expected}" found)
  if(found EQUAL -1)
    message(
      SEND_ERROR
      "Expected '${expected}' for aide_add_plugin_sdk(sdk ${arguments}) but "
      "got:\n${output}"
    )
  endif()
endfunction()

foreach(
  dependencies
  IN
  ITEMS
    [[DEPENDENCIES ""]]
    [[DEPENDENCIES "Qt6 COMPONENTS Network" ""]]
    [[DEPENDENCIES "fmt" " "]]
)
  check_refused(
    "aide_add_plugin_sdk(sdk): DEPENDENCIES has an empty entry"
    ${dependencies}
  )
endforeach()
