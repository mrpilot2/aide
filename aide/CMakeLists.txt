cmake_minimum_required(VERSION 3.26)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/../cmake)

project(aide.library LANGUAGES CXX VERSION 0.3.1) # x-release-please-version

set(CMAKE_CXX_EXTENSIONS OFF)

include(CheckRequiredCXXStandard)

if(PROJECT_IS_TOP_LEVEL)
  include(PreventInSourceBuilds)
  include(${CMAKE_CURRENT_LIST_DIR}/../ProjectOptions.cmake)

  aide_setup_options()

  aide_global_options()

  aide_local_options()
endif()

# End-User Help pages for aIDE's built-in Help Topics. A cache entry, so
# FetchContent / add_subdirectory consumers see it from any directory scope;
# the installed package config sets the same variable for find_package users.
set(
  AIDE_HELP_DIR
  "${CMAKE_CURRENT_SOURCE_DIR}/help"
  CACHE INTERNAL
  "Directory holding aIDE's End-User Help pages"
)

include(FeatureSummary)

# Tool Windows build component (ADR 0003). Defined before the first
# find_package(), which runs `conan install`: conan_provider.cmake reads it to
# require Qt-Advanced-Docking-System.
option(
  AIDE_ENABLE_TOOL_WINDOWS
  "Build the Tool Windows component (requires Qt-Advanced-Docking-System, LGPL-2.1)"
  OFF
)
add_feature_info(
  ToolWindows
  AIDE_ENABLE_TOOL_WINDOWS
  "Dockable Tool Windows based on Qt-Advanced-Docking-System."
)

# Crash handler build component (ADR 0008), defined early for the same reason.
option(
  AIDE_ENABLE_CRASH_HANDLER
  "Build the crash handler component (requires sentry-crashpad)"
  OFF
)
add_feature_info(
  CrashHandler
  AIDE_ENABLE_CRASH_HANDLER
  "Crash handler based on Sentry's fork of Crashpad."
)

include(dependencies/Qt.cmake)
if(AIDE_ENABLE_TOOL_WINDOWS)
  include(dependencies/AdvancedDockingSystem.cmake)
endif()
if(AIDE_ENABLE_CRASH_HANDLER)
  include(dependencies/Crashpad.cmake)
endif()
add_subdirectory(dependencies)

add_subdirectory(doc)

add_subdirectory(src)

if(aide_ENABLE_ABI_COMPLIANCE_CHECK)
  include(AbiComplianceCheck)
  aide_perform_abi_compliance_check(Aide::AideApplication Aide::AideWidgets)
endif()

# For consumers that add aIDE with add_subdirectory / FetchContent; the
# installed package config includes it for find_package users.
include(AidePluginHelpers)

add_subdirectory(packaging)
