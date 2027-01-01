include(CMakeDependentOption)
include(CheckCXXCompilerFlag)
include(FeatureSummary)

macro(aide_supports_sanitizers)
  if(
    (
      CMAKE_CXX_COMPILER_ID MATCHES ".*Clang.*"
      OR CMAKE_CXX_COMPILER_ID MATCHES ".*GNU.*"
    )
    AND NOT WIN32
  )
    set(SUPPORTS_UBSAN ON)
  else()
    set(SUPPORTS_UBSAN OFF)
  endif()

  if(
    (
      CMAKE_CXX_COMPILER_ID MATCHES ".*Clang.*"
      OR CMAKE_CXX_COMPILER_ID MATCHES ".*GNU.*"
    )
    AND WIN32
  )
    set(SUPPORTS_ASAN OFF)
  else()
    set(SUPPORTS_ASAN ON)
  endif()
endmacro()

macro(aide_setup_options)
  option(AIDE_ENABLE_COVERAGE "Enable coverage reporting" OFF)
  option(AIDE_PACKAGING_MAINTAINER_MODE "Enable packaging maintainer mode" OFF)

  if(PROJECT_IS_TOP_LEVEL)
    option(AIDE_ENABLE_HARDENING "Enable hardening" ON)
  else()
    option(AIDE_ENABLE_HARDENING "Enable hardening" OFF)
  endif()

  cmake_dependent_option(
    AIDE_ENABLE_GLOBAL_HARDENING
    "Attempt to push hardening options to built dependencies"
    ON
    AIDE_ENABLE_HARDENING
    OFF
  )

  aide_supports_sanitizers()

  if(NOT PROJECT_IS_TOP_LEVEL OR AIDE_PACKAGING_MAINTAINER_MODE)
    option(AIDE_ENABLE_IPO "Enable IPO/LTO" OFF)
    option(AIDE_WARNINGS_AS_ERRORS "Treat Warnings As Errors" OFF)
    option(AIDE_ENABLE_USER_LINKER "Enable user-selected linker" OFF)
    option(AIDE_ENABLE_SANITIZER_ADDRESS "Enable address sanitizer" OFF)
    option(AIDE_ENABLE_SANITIZER_LEAK "Enable leak sanitizer" OFF)
    option(AIDE_ENABLE_SANITIZER_UNDEFINED "Enable undefined sanitizer" OFF)
    option(AIDE_ENABLE_SANITIZER_THREAD "Enable thread sanitizer" OFF)
    option(AIDE_ENABLE_SANITIZER_MEMORY "Enable memory sanitizer" OFF)
    option(AIDE_ENABLE_UNITY_BUILD "Enable unity builds" OFF)
    option(AIDE_ENABLE_CLANG_TIDY "Enable clang-tidy" OFF)
    option(AIDE_ENABLE_CLANG_TIDY_CACHE "Cache clang-tidy results" OFF)
    option(AIDE_ENABLE_CPPCHECK "Enable cpp-check analysis" OFF)
    option(AIDE_ENABLE_PCH "Enable precompiled headers" OFF)
    option(AIDE_ENABLE_CACHE "Enable ccache" OFF)
    option(aide_ENABLE_ABI_COMPLIANCE_CHECK "Enable ABI compliance check" OFF)
  else()
    option(AIDE_ENABLE_IPO "Enable IPO/LTO" OFF)
    option(AIDE_WARNINGS_AS_ERRORS "Treat Warnings As Errors" ON)
    option(AIDE_ENABLE_USER_LINKER "Enable user-selected linker" OFF)
    option(
      AIDE_ENABLE_SANITIZER_ADDRESS
      "Enable address sanitizer"
      ${SUPPORTS_ASAN}
    )
    option(AIDE_ENABLE_SANITIZER_LEAK "Enable leak sanitizer" OFF)
    option(
      AIDE_ENABLE_SANITIZER_UNDEFINED
      "Enable undefined sanitizer"
      ${SUPPORTS_UBSAN}
    )
    option(AIDE_ENABLE_SANITIZER_THREAD "Enable thread sanitizer" OFF)
    option(AIDE_ENABLE_SANITIZER_MEMORY "Enable memory sanitizer" OFF)
    option(AIDE_ENABLE_UNITY_BUILD "Enable unity builds" OFF)
    option(AIDE_ENABLE_CLANG_TIDY "Enable clang-tidy" ON)
    option(AIDE_ENABLE_CLANG_TIDY_CACHE "Cache clang-tidy results" ON)
    option(AIDE_ENABLE_CPPCHECK "Enable cpp-check analysis" ON)
    option(AIDE_ENABLE_PCH "Enable precompiled headers" OFF)
    option(AIDE_ENABLE_CACHE "Enable ccache" ON)
    option(aide_ENABLE_ABI_COMPLIANCE_CHECK "Enable ABI compliance check" OFF)
  endif()

  add_feature_info(
    AIDE_ENABLE_COVERAGE
    AIDE_ENABLE_COVERAGE
    "Enable coverage reporting"
  )
  add_feature_info(
    AIDE_ENABLE_HARDENING
    AIDE_ENABLE_HARDENING
    "Enable hardening"
  )
  add_feature_info(
    AIDE_ENABLE_GLOBAL_HARDENING
    AIDE_ENABLE_GLOBAL_HARDENING
    "Attempt to push hardening options to built dependencies"
  )

  add_feature_info(AIDE_ENABLE_IPO AIDE_ENABLE_IPO "Enable IPO/LTO")
  add_feature_info(
    AIDE_WARNINGS_AS_ERRORS
    AIDE_WARNINGS_AS_ERRORS
    "Treat Warnings As Errors"
  )
  add_feature_info(
    AIDE_ENABLE_USER_LINKER
    AIDE_ENABLE_USER_LINKER
    "Enable user-selected linker"
  )
  add_feature_info(
    AIDE_ENABLE_SANITIZER_ADDRESS
    AIDE_ENABLE_SANITIZER_ADDRESS
    "Enable address sanitizer"
  )
  add_feature_info(
    AIDE_ENABLE_SANITIZER_LEAK
    AIDE_ENABLE_SANITIZER_LEAK
    "Enable leak sanitizer"
  )
  add_feature_info(
    AIDE_ENABLE_SANITIZER_UNDEFINED
    AIDE_ENABLE_SANITIZER_UNDEFINED
    "Enable undefined sanitizer"
  )
  add_feature_info(
    AIDE_ENABLE_SANITIZER_THREAD
    AIDE_ENABLE_SANITIZER_THREAD
    "Enable thread sanitizer"
  )
  add_feature_info(
    AIDE_ENABLE_SANITIZER_MEMORY
    AIDE_ENABLE_SANITIZER_MEMORY
    "Enable memory sanitizer"
  )
  add_feature_info(
    AIDE_ENABLE_UNITY_BUILD
    AIDE_ENABLE_UNITY_BUILD
    "Enable unity builds"
  )
  add_feature_info(
    AIDE_ENABLE_CLANG_TIDY
    AIDE_ENABLE_CLANG_TIDY
    "Enable clang-tidy"
  )
  add_feature_info(
    AIDE_ENABLE_CLANG_TIDY_CACHE
    AIDE_ENABLE_CLANG_TIDY_CACHE
    "Cache clang-tidy results"
  )
  add_feature_info(
    AIDE_ENABLE_CPPCHECK
    AIDE_ENABLE_CPPCHECK
    "Enable cpp-check analysis"
  )
  add_feature_info(AIDE_ENABLE_PCH AIDE_ENABLE_PCH "Enable precompiled headers")
  add_feature_info(AIDE_ENABLE_CACHE AIDE_ENABLE_CACHE "Enable ccache")
  add_feature_info(
    aide_ENABLE_ABI_COMPLIANCE_CHECK
    aide_ENABLE_ABI_COMPLIANCE_CHECK
    "Enable ABI compliance check"
  )

  if(NOT PROJECT_IS_TOP_LEVEL)
    mark_as_advanced(
      AIDE_ENABLE_IPO
      AIDE_WARNINGS_AS_ERRORS
      AIDE_ENABLE_USER_LINKER
      AIDE_ENABLE_SANITIZER_ADDRESS
      AIDE_ENABLE_SANITIZER_LEAK
      AIDE_ENABLE_SANITIZER_UNDEFINED
      AIDE_ENABLE_SANITIZER_THREAD
      AIDE_ENABLE_SANITIZER_MEMORY
      AIDE_ENABLE_UNITY_BUILD
      AIDE_ENABLE_CLANG_TIDY
      AIDE_ENABLE_CLANG_TIDY_CACHE
      AIDE_ENABLE_CPPCHECK
      AIDE_ENABLE_COVERAGE
      AIDE_ENABLE_PCH
      AIDE_ENABLE_CACHE
      aide_ENABLE_ABI_COMPLIANCE_CHECK
    )
  endif()
endmacro()

macro(aide_global_options)
  if(AIDE_ENABLE_IPO)
    include(InterproceduralOptimization)
    aide_enable_ipo()
  endif()

  aide_supports_sanitizers()

  if(AIDE_ENABLE_HARDENING AND AIDE_ENABLE_GLOBAL_HARDENING)
    include(Hardening)
    if(
      NOT SUPPORTS_UBSAN
      OR AIDE_ENABLE_SANITIZER_UNDEFINED
      OR AIDE_ENABLE_SANITIZER_ADDRESS
      OR AIDE_ENABLE_SANITIZER_THREAD
      OR AIDE_ENABLE_SANITIZER_LEAK
    )
      set(ENABLE_UBSAN_MINIMAL_RUNTIME FALSE)
    else()
      set(ENABLE_UBSAN_MINIMAL_RUNTIME TRUE)
    endif()
    aide_enable_hardening(aide_options ON ${ENABLE_UBSAN_MINIMAL_RUNTIME})
  endif()
endmacro()

# Whether the build can use AIDE_ENABLE_PCH. Coverage builds skip it: gcov
# miscounts the lines of precompiled headers. With clang-tidy, the compiler
# must be the LLVM clang clang-tidy comes from: clang-tidy reads the PCH and
# refuses one from GCC, MSVC, Apple clang or another clang version.
function(aide_pch_usable out_var)
  set(${out_var} ${AIDE_ENABLE_PCH} PARENT_SCOPE)
  if(NOT AIDE_ENABLE_PCH)
    return()
  endif()
  if(AIDE_ENABLE_COVERAGE)
    message(STATUS "Precompiled headers disabled: coverage is enabled")
    set(${out_var} OFF PARENT_SCOPE)
    return()
  endif()
  if(NOT AIDE_ENABLE_CLANG_TIDY)
    return()
  endif()
  find_program(CLANGTIDY clang-tidy)
  if(NOT CLANGTIDY)
    return()
  endif()
  execute_process(
    COMMAND ${CLANGTIDY} --version
    OUTPUT_VARIABLE clang_tidy_version_output
    ERROR_QUIET
  )
  string(REGEX MATCH "LLVM version ([0-9]+)" _ "${clang_tidy_version_output}")
  set(clang_tidy_major "${CMAKE_MATCH_1}")
  string(REGEX MATCH "^[0-9]+" compiler_major "${CMAKE_CXX_COMPILER_VERSION}")
  if(
    NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
    OR NOT clang_tidy_major STREQUAL compiler_major
  )
    message(
      STATUS
      "Precompiled headers disabled: clang-tidy ${clang_tidy_major} cannot read a PCH from ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
    )
    set(${out_var} OFF PARENT_SCOPE)
  endif()
endfunction()

# Builds the given targets with a precompiled header shared among them,
# instead of one of their own: each target linking aide_options compiles a PCH
# of ~30 MB, and three dozen of them per configuration filled the CI compiler
# cache. Pass only targets that link Aide::AideCore and aide_options and are
# not aIDE's own libraries, whose export macros the PCH headers depend on.
#
# Two donor targets compile the shared PCH: one with -fPIC for libraries and
# one with -fPIE for executables, since clang refuses a PCH built with the
# other. Clang accepts a PCH when the target only adds macros to those of the
# donor, as the targets' own *_EXPORTS and test defines do. GCC and MSVC do
# not, so with them, and without CMAKE_POSITION_INDEPENDENT_CODE, every
# target keeps its own PCH.
function(aide_reuse_precompiled_header)
  if(
    NOT AIDE_USE_PCH
    OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang"
    OR CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
    OR NOT CMAKE_POSITION_INDEPENDENT_CODE
  )
    return()
  endif()
  if(NOT TARGET aide_pch_donor_pic)
    set(donor_source "${PROJECT_BINARY_DIR}/aide_pch_donor.cpp")
    file(
      CONFIGURE
      OUTPUT "${donor_source}"
      CONTENT "// Compiles the PCH of aide_reuse_precompiled_header().\n"
    )
    foreach(donor IN ITEMS aide_pch_donor_pic aide_pch_donor_pie)
      add_library(${donor} OBJECT "${donor_source}")
      target_link_libraries(
        ${donor}
        PRIVATE Aide::AideCore aide_options aide_warnings aide_coverage
      )
    endforeach()
    set_target_properties(
      aide_pch_donor_pie
      PROPERTIES POSITION_INDEPENDENT_CODE OFF
    )
    target_compile_options(
      aide_pch_donor_pie
      PRIVATE ${CMAKE_CXX_COMPILE_OPTIONS_PIE}
    )
  endif()
  foreach(target IN LISTS ARGN)
    get_target_property(type ${target} TYPE)
    if(type STREQUAL "EXECUTABLE")
      set(donor aide_pch_donor_pie)
    else()
      set(donor aide_pch_donor_pic)
    endif()
    set_target_properties(
      ${target}
      PROPERTIES PRECOMPILE_HEADERS_REUSE_FROM ${donor}
    )
  endforeach()
endfunction()

macro(aide_local_options)
  if(PROJECT_IS_TOP_LEVEL)
    include(StandardProjectSettings)
  endif()

  add_library(aide_warnings INTERFACE)
  add_library(aide_options INTERFACE)
  add_library(aide_coverage INTERFACE)

  include(CompilerWarnings)
  aide_set_project_warnings(
      aide_warnings ${AIDE_WARNINGS_AS_ERRORS} "" "" "" ""
  )

  if(AIDE_ENABLE_USER_LINKER)
    include(Linker)
    configure_linker(aide_options)
  endif()

  include(Sanitizers)
  aide_enable_sanitizers(
      aide_options ${AIDE_ENABLE_SANITIZER_ADDRESS} ${AIDE_ENABLE_SANITIZER_LEAK}
      ${AIDE_ENABLE_SANITIZER_UNDEFINED} ${AIDE_ENABLE_SANITIZER_THREAD}
      ${AIDE_ENABLE_SANITIZER_MEMORY}
  )

  set_target_properties(
    aide_options
    PROPERTIES UNITY_BUILD ${AIDE_ENABLE_UNITY_BUILD}
  )

  # Two precompiled headers: aide_options carries the standard library
  # headers every target can take; aide_pch adds Qt and the project headers
  # most sources include. AideCore links aide_pch PUBLIC, so it reaches only
  # the targets that see Qt and the aIDE include path (not AideLogger or
  # AideUtils).
  add_library(aide_pch INTERFACE)
  aide_pch_usable(AIDE_USE_PCH)
  if(AIDE_USE_PCH)
    target_precompile_headers(
      aide_options
      INTERFACE
        <algorithm>
        <array>
        <functional>
        <memory>
        <optional>
        <string>
        <utility>
        <vector>
    )
    target_precompile_headers(
      aide_pch
      INTERFACE <QObject> <QString> <QStringList> <aide/hierarchicalid.hpp>
    )
    # A PCH that clang stamps with the headers' modification times cannot be
    # cached by ccache (cmake/Cache.cmake sets the matching sloppiness).
    foreach(pch_target aide_options aide_pch)
      target_compile_options(
        ${pch_target}
        INTERFACE
          "$<$<CXX_COMPILER_ID:Clang,AppleClang>:-Xclang=-fno-pch-timestamp>"
      )
    endforeach()
  endif()

  if(AIDE_ENABLE_CACHE)
    include(Cache)
    aide_enable_cache()
  endif()

  include(StaticAnalyzers)
  if(AIDE_ENABLE_CLANG_TIDY)
    aide_enable_clang_tidy(aide_options ${AIDE_WARNINGS_AS_ERRORS})
  endif()

  if(AIDE_ENABLE_CPPCHECK)
    aide_enable_cppcheck(
          ${AIDE_WARNINGS_AS_ERRORS} "" # override cppcheck options
    )
  endif()

  if(AIDE_ENABLE_COVERAGE)
    include(Tests)
    aide_enable_coverage(aide_coverage)
  endif()

  if(aide_ENABLE_ABI_COMPLIANCE_CHECK)
    include(AbiComplianceCheck)
    aide_enable_compliance_check(aide_options)
  endif()

  if(AIDE_WARNINGS_AS_ERRORS)
    check_cxx_compiler_flag("-Wl,--fatal-warnings" LINKER_FATAL_WARNINGS)
    if(LINKER_FATAL_WARNINGS)
      # This is not working consistently, so disabling for now
      # target_link_options(aide_options INTERFACE -Wl,--fatal-warnings)
    endif()
  endif()

  if(AIDE_ENABLE_HARDENING AND NOT AIDE_ENABLE_GLOBAL_HARDENING)
    include(Hardening)
    if(
      NOT SUPPORTS_UBSAN
      OR AIDE_ENABLE_SANITIZER_UNDEFINED
      OR AIDE_ENABLE_SANITIZER_ADDRESS
      OR AIDE_ENABLE_SANITIZER_THREAD
      OR AIDE_ENABLE_SANITIZER_LEAK
    )
      set(ENABLE_UBSAN_MINIMAL_RUNTIME FALSE)
    else()
      set(ENABLE_UBSAN_MINIMAL_RUNTIME TRUE)
    endif()
    aide_enable_hardening(aide_options OFF ${ENABLE_UBSAN_MINIMAL_RUNTIME})
  endif()
endmacro()
