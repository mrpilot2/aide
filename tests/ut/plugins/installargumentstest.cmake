# Checks what aide_install_plugin() refuses. Run with
#   cmake -DHELPERS=<AidePluginHelpers.cmake> -DWORK_DIR=<dir> -P <this file>
#
# Configures a project per call. None has a language, so nothing is built.
cmake_minimum_required(VERSION 3.26)

# Fails unless aide_install_plugin(<ARGN>) stops with the text <expected>.
function(check_refused expected)
  list(JOIN ARGN " " arguments)
  file(
    WRITE "${WORK_DIR}/CMakeLists.txt"
    "cmake_minimum_required(VERSION 3.26)
project(test LANGUAGES NONE)
set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS TRUE)
include(\"${HELPERS}\")
add_library(plugin SHARED)
set_target_properties(plugin PROPERTIES AIDE_PLUGIN_ID com.acme.a)
add_library(helper SHARED)
add_library(static_helper STATIC)
add_library(Acme::imported SHARED IMPORTED)
add_library(AideCore SHARED)
add_library(Aide::AideCore ALIAS AideCore)
add_library(fmt SHARED)
aide_install_plugin(${arguments})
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
      "Expected '${expected}' for aide_install_plugin(${arguments}) but got:\n"
      "${output}"
    )
  endif()
endfunction()

check_refused("accepted" plugin DESTINATION plugins LIBRARIES helper)

check_refused("needs DESTINATION" plugin)
check_refused("no value for LIBRARIES" plugin DESTINATION plugins LIBRARIES)
check_refused("unknown arguments a" plugin a DESTINATION plugins)
check_refused("helper is no plugin" helper DESTINATION plugins)
check_refused("nothing is no plugin" nothing DESTINATION plugins)

check_refused("no target nothing" plugin DESTINATION plugins LIBRARIES nothing)
foreach(library IN ITEMS static_helper Acme::imported)
  check_refused(
    "${library} isn't one"
    plugin
    DESTINATION
    plugins
    LIBRARIES
    ${library}
  )
endforeach()
foreach(library IN ITEMS Aide::AideCore fmt)
  string(REPLACE "Aide::" "" name "${library}")
  check_refused(
    "${name} must not be installed"
    plugin
    DESTINATION
    plugins
    LIBRARIES
    helper
    ${library}
  )
endforeach()
