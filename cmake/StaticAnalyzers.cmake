# A requested analyzer that is missing must fail CI: otherwise the job passes
# without analyzing anything.
if(AIDE_UNIT_TESTS_RUN_ON_CI)
  set(WARNING_MESSAGE FATAL_ERROR)
else()
  set(WARNING_MESSAGE WARNING)
endif()

macro(aide_enable_cppcheck WARNINGS_AS_ERRORS CPPCHECK_OPTIONS)
  find_program(CPPCHECK cppcheck)
  if(CPPCHECK)
    if(CMAKE_GENERATOR MATCHES ".*Visual Studio.*")
      set(CPPCHECK_TEMPLATE "vs")
    else()
      set(CPPCHECK_TEMPLATE "gcc")
    endif()

    if("${CPPCHECK_OPTIONS}" STREQUAL "")
      # Enable all warnings that are actionable by the user of this toolset
      # style should enable the other 3, but we'll be explicit just in case
      set(
        CMAKE_CXX_CPPCHECK
        ${CPPCHECK}
        --template=${CPPCHECK_TEMPLATE}
        --enable=style,performance,warning,portability
        --inline-suppr
        # We cannot act on a bug/missing feature of cppcheck
        --suppress=cppcheckError
        --suppress=internalAstError
        # if a file does not have an internalAstError, we get an
        # unmatchedSuppression error
        --suppress=unmatchedSuppression
        # noisy and incorrect sometimes
        --suppress=passedByValue
        # style opinions: range-for loops with an early return are fine, and so
        # are locals named like a member function (-Wshadow covers variables)
        --suppress=useStlAlgorithm
        --suppress=shadowFunction
        --suppress=preprocessorErrorDirective
        # false positive with structured bindings (fixed in cppcheck 2.8)
        --suppress=unassignedVariable
        --suppress=incorrectStringBooleanError
        --suppress=*:*_autogen/*
        --check-level=exhaustive
        --std=c++20
        # also defines Qt's macros: a -D for one of them overrides that
        # definition and can turn its uses into syntax errors
        --library=qt
        --inconclusive
      )
    else()
      # if the user provides a CPPCHECK_OPTIONS with a template specified, it
      # will override this template
      set(
        CMAKE_CXX_CPPCHECK
        ${CPPCHECK}
        --template=${CPPCHECK_TEMPLATE}
        ${CPPCHECK_OPTIONS}
      )
    endif()

    if(NOT "${CMAKE_CXX_STANDARD}" STREQUAL "")
      set(
        CMAKE_CXX_CPPCHECK
        ${CMAKE_CXX_CPPCHECK}
        --std=c++${CMAKE_CXX_STANDARD}
      )
    endif()
    if(${WARNINGS_AS_ERRORS})
      list(APPEND CMAKE_CXX_CPPCHECK --error-exitcode=2)
    endif()
  else()
    message(${WARNING_MESSAGE} "cppcheck requested but executable not found")
  endif()
endmacro()

# Sets out_launcher to the command that runs clang-tidy through ctcache
# (https://github.com/matus-chochlik/ctcache), which skips files whose last
# analysis was clean and whose inputs did not change. Empty when unavailable:
# clang-tidy then runs uncached.
function(aide_clang_tidy_cache_launcher clang_tidy out_launcher)
  set(${out_launcher} "" PARENT_SCOPE)

  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(NOT Python3_Interpreter_FOUND)
    message(WARNING "clang-tidy cache requested but Python 3 not found")
    return()
  endif()

  # A commit after release 1.2.0, the first with CTCACHE_HASH_INCLUDED_FILES.
  set(_commit 311a479de1ef92d7f5547181c31fd856f8c6e7cd)
  set(_sha256 c56963d2ae8fc38d9790dac324ecbc637f7e5f3771c1df69a1e0d91c0c5da30e)
  set(_script "${CMAKE_BINARY_DIR}/ctcache/clang_tidy_cache.py")
  set(_script_hash "")
  if(EXISTS "${_script}")
    file(SHA256 "${_script}" _script_hash)
  endif()
  if(NOT _script_hash STREQUAL _sha256)
    file(
      DOWNLOAD
        "https://raw.githubusercontent.com/matus-chochlik/ctcache/${_commit}/src/ctcache/clang_tidy_cache.py"
      "${_script}"
      STATUS _status
      TIMEOUT 30
    )
    if(EXISTS "${_script}")
      file(SHA256 "${_script}" _script_hash)
    endif()
    if(NOT _script_hash STREQUAL _sha256)
      file(REMOVE "${_script}")
      message(WARNING "Could not download the clang-tidy cache: ${_status}")
      return()
    endif()
  endif()

  # ctcache does not hash the clang-tidy version, so keep one cache per version.
  execute_process(
    COMMAND "${clang_tidy}" --version
    OUTPUT_VARIABLE _version
    ERROR_QUIET
  )
  string(SHA256 _version_hash "${_version}")
  string(SUBSTRING "${_version_hash}" 0 12 _version_hash)

  # In the home directory, so that all git worktrees share one cache.
  file(REAL_PATH "~/.cache/aide/ctcache" _default_cache_dir EXPAND_TILDE)
  set(
    AIDE_CLANG_TIDY_CACHE_DIR
    "${_default_cache_dir}"
    CACHE PATH
    "Directory of the clang-tidy cache"
  )

  # CTCACHE_STRIP is a regex: let "." match the characters special to regexes
  # instead of escaping them, as backslashes may not survive the build tool.
  string(
    REGEX REPLACE "[^A-Za-z0-9_/:-]"
    "."
    _source_dir_regex
    "${CMAKE_SOURCE_DIR}"
  )

  # CTCACHE_STRIP, CTCACHE_STRIP_SRC: leave the source directory out of the
  # hash, so that a file analyzed in one git worktree is a hit in the others.
  # CTCACHE_HASH_INCLUDED_FILES: hash the sources themselves, not only the
  # preprocessed output, which lacks NOLINT comments and macro definitions.
  # CTCACHE_EXCLUDE_HASH_REGEX: leave out the paths of the object file and its
  # depfile. ctcache makes paths of existing files absolute, so the first build
  # of a file would otherwise get another hash than all later ones.
  set(
    ${out_launcher}
    ${CMAKE_COMMAND}
    -E
    env
    CTCACHE_DIR=${AIDE_CLANG_TIDY_CACHE_DIR}/${_version_hash}
    CTCACHE_HASH_INCLUDED_FILES=1
    CTCACHE_EXCLUDE_HASH_REGEX=.*CMakeFiles.*[.]o
    CTCACHE_STRIP=${_source_dir_regex}
    CTCACHE_STRIP_SRC=1
    ${Python3_EXECUTABLE}
    ${_script}
    PARENT_SCOPE
  )
  message(STATUS "clang-tidy cache enabled in ${AIDE_CLANG_TIDY_CACHE_DIR}")
endfunction()

macro(aide_enable_clang_tidy target WARNINGS_AS_ERRORS)
  find_program(CLANGTIDY clang-tidy)
  if(CLANGTIDY)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES ".*Clang")
      get_target_property(TARGET_PCH ${target} INTERFACE_PRECOMPILE_HEADERS)

      if("${TARGET_PCH}" STREQUAL "TARGET_PCH-NOTFOUND")
        get_target_property(TARGET_PCH ${target} PRECOMPILE_HEADERS)
      endif()

      if(NOT ("${TARGET_PCH}" STREQUAL "TARGET_PCH-NOTFOUND"))
        message(
          SEND_ERROR
          "clang-tidy cannot be enabled with non-clang compiler and PCH, clang-tidy fails to handle gcc's PCH file"
        )
      endif()
    endif()

    # construct the clang-tidy command line
    set(
      CLANG_TIDY_OPTIONS
      ${CLANGTIDY}
      -extra-arg=-Wno-unknown-warning-option
      -extra-arg=-Wno-ignored-optimization-argument
      -extra-arg=-Wno-unused-command-line-argument
      -p=${CMAKE_CURRENT_BINARY_DIR}
    )
    # set standard
    if(NOT "${CMAKE_CXX_STANDARD}" STREQUAL "")
      if(WIN32)
        set(
          CLANG_TIDY_OPTIONS
          ${CLANG_TIDY_OPTIONS}
          -extra-arg=/std:c++${CMAKE_CXX_STANDARD}
        )
      else()
        set(
          CLANG_TIDY_OPTIONS
          ${CLANG_TIDY_OPTIONS}
          -extra-arg=-std=c++${CMAKE_CXX_STANDARD}
        )
      endif()
    endif()

    # set warnings as errors
    if(${WARNINGS_AS_ERRORS})
      list(APPEND CLANG_TIDY_OPTIONS -warnings-as-errors=*)
    endif()

    message("Also setting clang-tidy globally")
    set(CLANG_TIDY_LAUNCHER "")
    if(AIDE_ENABLE_CLANG_TIDY_CACHE)
      aide_clang_tidy_cache_launcher("${CLANGTIDY}" CLANG_TIDY_LAUNCHER)
    endif()
    set(CMAKE_CXX_CLANG_TIDY ${CLANG_TIDY_LAUNCHER} ${CLANG_TIDY_OPTIONS})
  else()
    message(${WARNING_MESSAGE} "clang-tidy requested but executable not found")
  endif()
endmacro()

macro(aide_enable_include_what_you_use)
  find_program(INCLUDE_WHAT_YOU_USE include-what-you-use)
  if(INCLUDE_WHAT_YOU_USE)
    set(CMAKE_CXX_INCLUDE_WHAT_YOU_USE ${INCLUDE_WHAT_YOU_USE})
  else()
    message(
      ${WARNING_MESSAGE}
      "include-what-you-use requested but executable not found"
    )
  endif()
endmacro()
