# Checks what aide_add_plugin_test() refuses. Run with
#   cmake -DHELPERS=<AidePluginHelpers.cmake> -DWORK_DIR=<dir> -P <this file>
#
# Configures a project per call. None has a language, so nothing is built.
cmake_minimum_required(VERSION 3.26)

# Fails unless aide_add_plugin_test(<ARGN>) stops with the text <expected>.
function(check_refused expected)
  list(JOIN ARGN " " arguments)
  file(
    WRITE "${WORK_DIR}/CMakeLists.txt"
    "cmake_minimum_required(VERSION 3.26)
project(test LANGUAGES NONE)
set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS TRUE)
include(\"${HELPERS}\")
add_executable(test_executable)
add_library(sdk INTERFACE)
add_library(plugin SHARED)
set_target_properties(
  plugin PROPERTIES AIDE_PLUGIN_ID com.acme.a AIDE_PLUGIN_SDK sdk
)
add_library(helper SHARED)
add_library(AideCore SHARED)
add_library(Aide::AideCore ALIAS AideCore)
add_library(AidePluginTesting SHARED)
add_library(Aide::AidePluginTesting ALIAS AidePluginTesting)
aide_add_plugin_test(${arguments})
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
      "Expected '${expected}' for aide_add_plugin_test(${arguments}) but got:\n"
      "${output}"
    )
  endif()
endfunction()

check_refused("accepted" test_executable PLUGINS plugin)

check_refused("needs PLUGINS" test_executable)
check_refused("needs PLUGINS" test_executable PLUGINS)
check_refused("unknown arguments a" test_executable a PLUGINS plugin)
check_refused("helper is no executable target" helper PLUGINS plugin)
check_refused("nothing is no executable target" nothing PLUGINS plugin)
check_refused(
  "helper is no plugin created with aide_add_plugin()"
  test_executable
  PLUGINS
  plugin
  helper
)
check_refused(
  "nothing is no plugin created with aide_add_plugin()"
  test_executable
  PLUGINS
  nothing
)
