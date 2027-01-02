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

# Whether ADS is a Conan CMakeDeps package: an INTERFACE wrapper, whose files
# are found through the package's variables. ADS's own CMake export (an
# installed ADS) makes an IMPORTED SHARED_LIBRARY instead.
if(_aide_ads_type STREQUAL "INTERFACE_LIBRARY")
  set(_aide_ads_from_conan ON)
else()
  set(_aide_ads_from_conan OFF)
endif()

# Install the ADS runtime library next to a shared aIDE's libraries, whose
# install run path ($ORIGIN) finds it there. Off for an installed ADS: a
# distribution package depends on the system's ADS instead.
option(
  AIDE_INSTALL_ADS
  "Install the Qt-Advanced-Docking-System runtime library with a shared aIDE"
  ${_aide_ads_from_conan}
)

# The ADS runtime files of a Conan package for one build configuration: the
# DLL on Windows, otherwise the versioned shared library and its SONAME link.
# Empty if the package has no files for that configuration; a multi-config
# build then tries the configurations in CMAKE_MAP_IMPORTED_CONFIG_<CONFIG>.
# Its variables carry the Conan package name, not the CMake file name.
function(_aide_ads_conan_runtime_files config out_files out_package_folder)
  string(TOUPPER "${config}" _config)
  set(_candidates ${_config})
  foreach(_mapped IN LISTS CMAKE_MAP_IMPORTED_CONFIG_${_config})
    string(TOUPPER "${_mapped}" _mapped)
    list(APPEND _candidates ${_mapped})
  endforeach()

  set(_files "")
  set(_package_folder "")
  foreach(_candidate IN LISTS _candidates)
    if(NOT DEFINED qt-advanced-docking-system_LIBS_${_candidate})
      continue()
    endif()
    foreach(_lib IN LISTS qt-advanced-docking-system_LIBS_${_candidate})
      if(WIN32)
        set(_dirs ${qt-advanced-docking-system_BIN_DIRS_${_candidate}})
        set(_patterns "${_lib}.dll")
      elseif(APPLE)
        set(_dirs ${qt-advanced-docking-system_LIB_DIRS_${_candidate}})
        set(_patterns "lib${_lib}.*.dylib" "lib${_lib}.dylib")
      else()
        set(_dirs ${qt-advanced-docking-system_LIB_DIRS_${_candidate}})
        set(_patterns "lib${_lib}.so.*" "lib${_lib}.so")
      endif()
      foreach(_dir IN LISTS _dirs)
        # The first pattern that matches: the versioned files, or the
        # unversioned one of a library without a SONAME.
        foreach(_pattern IN LISTS _patterns)
          file(GLOB _dir_files "${_dir}/${_pattern}")
          if(_dir_files)
            list(APPEND _files ${_dir_files})
            break()
          endif()
        endforeach()
      endforeach()
    endforeach()
    set(
      _package_folder
      "${qt-advanced-docking-system_PACKAGE_FOLDER_${_candidate}}"
    )
    break()
  endforeach()
  set(${out_files} "${_files}" PARENT_SCOPE)
  set(${out_package_folder} "${_package_folder}" PARENT_SCOPE)
endfunction()

# Install rules for the ADS runtime library and its license texts, called by
# aide/packaging once the aIDE targets exist. Nothing for a static aIDE, a
# static ADS, or with AIDE_INSTALL_ADS off.
function(aide_install_ads_runtime)
  get_target_property(_gui_type AideGui TYPE)
  get_target_property(
    _ads_definitions
    ads::qtadvanceddocking-qt6
    INTERFACE_COMPILE_DEFINITIONS
  )
  get_target_property(_ads_type ads::qtadvanceddocking-qt6 TYPE)
  if(
    NOT AIDE_INSTALL_ADS
    OR NOT _gui_type STREQUAL "SHARED_LIBRARY"
    OR "${_ads_definitions}" MATCHES "ADS_STATIC"
    OR _ads_type STREQUAL "STATIC_LIBRARY"
  )
    return()
  endif()

  if(WIN32)
    set(_destination ${CMAKE_INSTALL_BINDIR})
  else()
    set(_destination ${CMAKE_INSTALL_LIBDIR})
  endif()
  set(
    _license_destination
    ${CMAKE_INSTALL_DOCDIR}/licenses/qt-advanced-docking-system
  )

  if(_ads_type STREQUAL "SHARED_LIBRARY")
    # ADS's own CMake export knows its files and SONAME.
    install(
      IMPORTED_RUNTIME_ARTIFACTS ads::qtadvanceddocking-qt6
      LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
      RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    # ADS's own install puts its license texts into <prefix>/license/ads; the
    # package config is some levels below <prefix> (lib/cmake/…, or
    # lib/<arch>/cmake/…).
    set(_licenses_dir "")
    set(_dir "${qtadvanceddocking-qt6_DIR}")
    while(NOT _licenses_dir)
      if(IS_DIRECTORY "${_dir}/license/ads")
        set(_licenses_dir "${_dir}/license/ads")
      endif()
      cmake_path(GET _dir PARENT_PATH _parent)
      if(_parent STREQUAL _dir)
        break()
      endif()
      set(_dir "${_parent}")
    endwhile()
  else()
    _aide_build_configs(_configs _unused)
    get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    set(_licenses_dir "")
    foreach(_config IN LISTS _configs)
      _aide_ads_conan_runtime_files(${_config} _files _package_folder)
      # A multi-config build has Conan packages only for the configurations it
      # installed (conan_provider.cmake: Debug and Release); the others don't
      # link ADS at all, so they have nothing to install.
      if(NOT _files AND _multi_config)
        continue()
      elseif(NOT _files)
        message(
          WARNING
          "Qt-Advanced-Docking-System library for ${_config} not found; "
          "the installed aIDE needs ADS from elsewhere."
        )
        continue()
      endif()
      set(_only_in_config "")
      if(_multi_config)
        set(_only_in_config CONFIGURATIONS ${_config})
      endif()
      # install(FILES) keeps the SONAME link a symbolic link.
      install(FILES ${_files} DESTINATION ${_destination} ${_only_in_config})
      if(NOT _licenses_dir)
        set(_licenses_dir "${_package_folder}/licenses")
      endif()
    endforeach()
  endif()

  # ADS is LGPL-2.1: ship its license texts with the library.
  set(_licenses "")
  if(_licenses_dir)
    file(GLOB _licenses "${_licenses_dir}/*")
  endif()
  if(_licenses)
    install(FILES ${_licenses} DESTINATION ${_license_destination})
  else()
    message(
      WARNING
      "Qt-Advanced-Docking-System license texts not found in '${_licenses_dir}'; "
      "install them with the library yourself."
    )
  endif()
endfunction()

# Windows has no rpath: an executable finds a DLL only next to itself or on
# PATH. Copy the ADS DLL into the runtime output directory, so the tests and
# the demo run from the build tree. AideGui depends on this target, so the DLL
# is in place before any executable is linked and its tests are discovered.
if(WIN32 AND CMAKE_RUNTIME_OUTPUT_DIRECTORY)
  if(_aide_ads_from_conan)
    _aide_ads_conan_runtime_files(
      "${CMAKE_BUILD_TYPE}"
      _aide_ads_dlls
      _aide_ads_unused
    )
  else()
    set(_aide_ads_dlls "$<TARGET_FILE:ads::qtadvanceddocking-qt6>")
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
unset(_aide_ads_from_conan)
unset(_aide_ads_unused)
