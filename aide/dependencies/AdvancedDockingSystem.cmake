# Qt-Advanced-Docking-System (ADS) for the Tool Windows build component.
# The repository's conan_provider.cmake prefers an installed
# qtadvanceddocking-qt6 package; without one it builds the local Conan recipe
# in conan/recipes/qt-advanced-docking-system against the system Qt. Other
# builds provide their own qtadvanceddocking-qt6 package.
find_package(qtadvanceddocking-qt6 REQUIRED GLOBAL)

# ADS is LGPL-2.1: link it dynamically so end users can swap the library
# (ADR 0003). Consumers who accept the LGPL relinking obligations may opt out.
option(
  AIDE_ALLOW_STATIC_ADS
  "Allow linking against a static Qt-Advanced-Docking-System build"
  OFF
)

# A Conan CMakeDeps target is an INTERFACE wrapper, so its TYPE does not tell
# static from shared. Both Conan and ADS's own CMake export put ADS_STATIC
# into the usage requirements of a static ADS.
get_target_property(
  _aide_ads_definitions
  ads::qtadvanceddocking-qt6
  INTERFACE_COMPILE_DEFINITIONS
)
get_target_property(_aide_ads_type ads::qtadvanceddocking-qt6 TYPE)
if(
  (
    "${_aide_ads_definitions}" MATCHES "ADS_STATIC"
    OR _aide_ads_type STREQUAL "STATIC_LIBRARY"
  )
  AND NOT AIDE_ALLOW_STATIC_ADS
)
  message(
    FATAL_ERROR
    "Qt-Advanced-Docking-System is a static library. aIDE requires a shared "
    "ADS build to comply with the ADS LGPL-2.1 license. Set "
    "AIDE_ALLOW_STATIC_ADS=ON to override (you then take on the LGPL "
    "relinking obligations)."
  )
endif()
unset(_aide_ads_definitions)

# Windows has no rpath: an executable finds a DLL only next to itself or on
# PATH. Copy the ADS DLL into the runtime output directory, so the tests and
# the demo run from the build tree. AideGui depends on this target, so the DLL
# is in place before any executable is linked and its tests are discovered.
if(WIN32 AND CMAKE_RUNTIME_OUTPUT_DIRECTORY)
  if(_aide_ads_type STREQUAL "SHARED_LIBRARY")
    # ADS's own CMake export (an installed ADS)
    set(_aide_ads_dlls "$<TARGET_FILE:ads::qtadvanceddocking-qt6>")
  else()
    # Conan CMakeDeps: an INTERFACE wrapper; the DLL is in the package's bin dir.
    # Its variables carry the Conan package name, not the CMake file name.
    string(TOUPPER "${CMAKE_BUILD_TYPE}" _aide_ads_config)
    set(_aide_ads_dlls "")
    foreach(
      _dir
      IN
      LISTS qt-advanced-docking-system_BIN_DIRS_${_aide_ads_config}
    )
      file(GLOB _aide_ads_dir_dlls "${_dir}/qtadvanceddocking-qt6*.dll")
      list(APPEND _aide_ads_dlls ${_aide_ads_dir_dlls})
    endforeach()
    unset(_aide_ads_config)
    unset(_aide_ads_dir_dlls)
  endif()
  if(_aide_ads_dlls)
    add_custom_target(
      aide_ads_runtime
      COMMAND
        ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
      COMMAND
        ${CMAKE_COMMAND} -E copy_if_different ${_aide_ads_dlls}
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
      COMMENT
        "Copying the Qt-Advanced-Docking-System DLL to the runtime output directory"
      VERBATIM
    )
  else()
    message(
      WARNING
      "Qt-Advanced-Docking-System DLL not found; executables in the build tree "
      "need it on PATH."
    )
  endif()
  unset(_aide_ads_dlls)
endif()
unset(_aide_ads_type)
