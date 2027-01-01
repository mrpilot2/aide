# A plugin author's project: it knows only the installed Plugin SDK. Configured
# and built by the test "A plugin builds against the installed Plugin SDK".
cmake_minimum_required(VERSION 3.26)

project(aide_test_out_of_tree_plugin LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Only the exact version is compatible.
foreach(version IN ITEMS 1.2 1.2.2 1.2.4 1.3.0)
  find_package(AideTestPluginSdk ${version} CONFIG QUIET)
  if(AideTestPluginSdk_FOUND)
    message(FATAL_ERROR "Plugin SDK 1.2.3 was accepted as ${version}")
  endif()
endforeach()

find_package(AideTestPluginSdk 1.2.3 CONFIG REQUIRED)
# The Service library publicly links Qt Network, which only the Plugin SDK's
# DEPENDENCIES find.
if(NOT TARGET Qt6::Network)
  message(FATAL_ERROR "The Plugin SDK package didn't find Qt Network")
endif()
# A project may find aIDE and the Plugin SDK in any order, more than once.
find_package(AideQt6 CONFIG REQUIRED)
find_package(AideTestPluginSdk CONFIG REQUIRED)

aide_add_plugin(
  outoftree
  SDK AideTest::aide_test_plugin_sdk
  DESCRIPTOR plugin.json
  CLASS OutOfTreePlugin
  HEADER outoftreeplugin.hpp
  SOURCES outoftreeplugin.cpp
)
aide_install_plugin(outoftree DESTINATION plugins)

# The Plugin SDK package also brings the Plugin Test Host.
add_executable(outoftree_test outoftreetest.cpp)
aide_add_plugin_test(outoftree_test PLUGINS outoftree)

# What the application compares, read from the generated metadata.
file(
  GLOB metadata_files
  "${CMAKE_CURRENT_BINARY_DIR}/outoftree_plugin/*/outoftree_metadata.json"
)
if(NOT metadata_files)
  message(FATAL_ERROR "No plugin metadata")
endif()
foreach(metadata_file IN LISTS metadata_files)
  file(READ "${metadata_file}" metadata)
  string(JSON application_id GET "${metadata}" buildValues applicationId)
  string(JSON api_version GET "${metadata}" buildValues pluginApiVersion)
  # Not in plugin.json, so the version of this project.
  string(JSON version GET "${metadata}" descriptor version)
  if(
    NOT
      "${application_id} ${api_version} ${version}"
        STREQUAL
        "org.aide.test-application 1.2.3 1.0.0"
  )
    message(
      FATAL_ERROR
      "Wrong metadata: ${application_id} ${api_version} ${version}"
    )
  endif()
endforeach()
