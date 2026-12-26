include(AideExportHeader)
include(GetGitRevisionDescription)

# Recorded in the build information and in the build values for plugins.
git_describe(GIT_HASH --tags --always --dirty --match "v*")
message("BuildInformation - Current git hash is " ${GIT_HASH})

add_subdirectory(utils)
add_subdirectory(core)
add_subdirectory(gui)
add_subdirectory(logger)

add_library(AideQt${QT_VERSION_MAJOR}Application)
add_library(Aide::AideApplication ALIAS AideQt${QT_VERSION_MAJOR}Application)

aide_generate_export_header(
  AideQt${QT_VERSION_MAJOR}Application
  BASE_NAME AideApplication
  HEADER aide/aideapplication_export.h
)

target_sources(
  AideQt${QT_VERSION_MAJOR}Application
  PRIVATE application.cpp applicationbuilder.cpp
)

target_sources(
  AideQt${QT_VERSION_MAJOR}Application
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
      FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/aide/application.hpp
)

target_link_libraries(
  AideQt${QT_VERSION_MAJOR}Application
  PUBLIC spdlog::spdlog Qt::Core Qt::Widgets
  PRIVATE
    Aide::AideCore
    Aide::AideGui
    Aide::AideUtils
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_coverage>:aide_coverage>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_options>:aide_options>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_warnings>:aide_warnings>>
)

if(WIN32)
  target_compile_definitions(
    AideCore
    PUBLIC _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING
  )
endif()

if(MINIMAL_RUNTIME AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
  target_compile_options(
    AideQt${QT_VERSION_MAJOR}Application
    PUBLIC -fsanitize-minimal-runtime -fsanitize=undefined
  )
  target_link_options(
    AideQt${QT_VERSION_MAJOR}Application
    PUBLIC -fsanitize-minimal-runtime -fsanitize=undefined
  )
endif()

if(AIDE_ENABLE_CRASH_HANDLER)
  add_subdirectory(crashhandler)
endif()

add_subdirectory(buildinformation)
