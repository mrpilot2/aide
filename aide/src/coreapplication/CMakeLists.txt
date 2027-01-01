# The headless aide::CoreApplication: Qt::Core and the logger, no Qt::Widgets.
add_library(AideQt${QT_VERSION_MAJOR}CoreApplication)
add_library(
  Aide::AideCoreApplication
  ALIAS AideQt${QT_VERSION_MAJOR}CoreApplication
)

aide_generate_export_header(
  AideQt${QT_VERSION_MAJOR}CoreApplication
  BASE_NAME AideCoreApplication
  HEADER aide/aidecoreapplication_export.h
)

target_sources(
  AideQt${QT_VERSION_MAJOR}CoreApplication
  PRIVATE coreapplication.cpp
)

target_sources(
  AideQt${QT_VERSION_MAJOR}CoreApplication
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/../include
      FILES ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/coreapplication.hpp
)

target_link_libraries(
  AideQt${QT_VERSION_MAJOR}CoreApplication
  PUBLIC Qt::Core Aide::AideLogger
  PRIVATE
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_coverage>:aide_coverage>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_options>:aide_options>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_warnings>:aide_warnings>>
)

if(MINIMAL_RUNTIME AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
  target_compile_options(
    AideQt${QT_VERSION_MAJOR}CoreApplication
    PUBLIC -fsanitize-minimal-runtime -fsanitize=undefined
  )
  target_link_options(
    AideQt${QT_VERSION_MAJOR}CoreApplication
    PUBLIC -fsanitize-minimal-runtime -fsanitize=undefined
  )
endif()
