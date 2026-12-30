# Enable cache if available
function(aide_enable_cache)
  set(AIDE_CACHE_OPTION "ccache" CACHE STRING "Compiler cache to be used")
  set(AIDE_CACHE_OPTION_VALUES "ccache" "sccache")
  set_property(
    CACHE AIDE_CACHE_OPTION
    PROPERTY STRINGS ${AIDE_CACHE_OPTION_VALUES}
  )
  list(
    FIND AIDE_CACHE_OPTION_VALUES
    ${AIDE_CACHE_OPTION}
    AIDE_CACHE_OPTION_INDEX
  )

  if(${AIDE_CACHE_OPTION_INDEX} EQUAL -1)
    message(
      STATUS
      "Using custom compiler cache system: '${AIDE_CACHE_OPTION}', explicitly supported entries are ${AIDE_CACHE_OPTION_VALUES}"
    )
  endif()

  find_program(CACHE_BINARY NAMES ${AIDE_CACHE_OPTION_VALUES})
  if(CACHE_BINARY)
    message(STATUS "${CACHE_BINARY} found and enabled")
    set(
      CMAKE_CXX_COMPILER_LAUNCHER
      ${CACHE_BINARY}
      CACHE FILEPATH
      "CXX compiler cache used"
    )
    set(
      CMAKE_C_COMPILER_LAUNCHER
      ${CACHE_BINARY}
      CACHE FILEPATH
      "C compiler cache used"
    )
    # ccache caches sources built with a precompiled header only with this
    # sloppiness (see PRECOMPILED HEADERS in its manual); without it every
    # such call is uncacheable. ccache takes KEY=VALUE settings before the
    # compiler since 4.8; older versions get them through the environment. A
    # normal variable, so a launcher already in the cache (an older build dir,
    # or one set by hand) is not overwritten.
    get_filename_component(CACHE_BINARY_NAME ${CACHE_BINARY} NAME_WE)
    if(AIDE_USE_PCH AND CACHE_BINARY_NAME STREQUAL "ccache")
      set(
        AIDE_CCACHE_PCH_SLOPPINESS
        "pch_defines,time_macros,include_file_mtime,include_file_ctime"
      )
      execute_process(
        COMMAND ${CACHE_BINARY} --version
        OUTPUT_VARIABLE CCACHE_VERSION_OUTPUT
        ERROR_QUIET
      )
      string(
        REGEX MATCH "[0-9]+\\.[0-9]+(\\.[0-9]+)?"
        CCACHE_VERSION
        "${CCACHE_VERSION_OUTPUT}"
      )
      if(CCACHE_VERSION VERSION_GREATER_EQUAL 4.8)
        set(
          AIDE_CCACHE_LAUNCHER
          ${CACHE_BINARY}
          "sloppiness=${AIDE_CCACHE_PCH_SLOPPINESS}"
        )
      else()
        set(
          AIDE_CCACHE_LAUNCHER
          ${CMAKE_COMMAND}
          -E
          env
          "CCACHE_SLOPPINESS=${AIDE_CCACHE_PCH_SLOPPINESS}"
          ${CACHE_BINARY}
        )
      endif()
      set(CMAKE_CXX_COMPILER_LAUNCHER ${AIDE_CCACHE_LAUNCHER} PARENT_SCOPE)
      set(CMAKE_C_COMPILER_LAUNCHER ${AIDE_CCACHE_LAUNCHER} PARENT_SCOPE)
    endif()
    # ccache cannot cache MSVC objects whose debug info goes to a shared PDB
    # (/Zi, CMake's default), so embed it in the objects (/Z7). Visual Studio
    # generators ignore compiler launchers and keep the default.
    if(
      MSVC
      AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles"
      AND NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
    )
      set(
        CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
        "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>"
        PARENT_SCOPE
      )
    endif()
  else()
    message(
      WARNING
      "${AIDE_CACHE_OPTION} is enabled but was not found. Not using it"
    )
  endif()
endfunction()
