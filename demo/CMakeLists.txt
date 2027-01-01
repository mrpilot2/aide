cmake_minimum_required(VERSION 3.26)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/../cmake)

include(StandardProjectSettings)

project(aide_demo LANGUAGES CXX VERSION 0.1.0)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

find_package(Qt6LinguistTools)

# In standalone mode we need to find our library
if(NOT TARGET Aide::AideApplication)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  find_package(AideQt6 CONFIG REQUIRED)
endif()

# Plugins need a shared aIDE (ADR 0005), and so do the Plugin SDK and the
# plugins of the demo.
get_target_property(aide_core_type Aide::AideCore TYPE)
if(aide_core_type STREQUAL "SHARED_LIBRARY")
  set(AIDE_DEMO_PLUGINS ON)
else()
  set(AIDE_DEMO_PLUGINS OFF)
  message(
    STATUS
    "aIDE is static: the demo is built without its Plugin SDK and plugins"
  )
endif()

if(AIDE_DEMO_PLUGINS)
  # Installed only with the demo on its own, not with aIDE.
  if(PROJECT_IS_TOP_LEVEL)
    add_subdirectory(sdk)
  else()
    add_subdirectory(sdk EXCLUDE_FROM_ALL)
  endif()
endif()

add_subdirectory(src)

if(AIDE_DEMO_PLUGINS)
  add_subdirectory(plugins/sample)
  add_subdirectory(plugins/sample-companion)
  # Where the demo looks for them, so it runs with them.
  add_dependencies(
    aide_demo
    aide_demo_sample_plugin
    aide_demo_sample_companion_plugin
  )
endif()

if(TARGET aide_catch_main)
  add_subdirectory(tests)
endif()

# Only with aIDE built alongside, which provides it.
if(COMMAND aide_reuse_precompiled_header)
  aide_reuse_precompiled_header(aide_demo_lib aide_demo)
  foreach(
    target
    aide_demo_sample_plugin
    aide_demo_sample_plugin_test
    aide_demo_sample_companion_plugin
    aide_demo_sample_companion_plugin_test
    ut.aide.demo
    ut.aide.demo.application
  )
    if(TARGET ${target})
      aide_reuse_precompiled_header(${target})
    endif()
  endforeach()
endif()
