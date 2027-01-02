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

# How ADS was provided, read by the checks below and by
# _aide_install_ads_runtime(), which aide/packaging calls:
# - _aide_ads_static: a static ADS. A Conan CMakeDeps target is an INTERFACE
#   wrapper, so its TYPE does not tell static from shared; both Conan and ADS's
#   own CMake export put ADS_STATIC into the usage requirements of a static ADS.
# - _aide_ads_from_conan: a Conan CMakeDeps package, whose files are found
#   through the package's variables. ADS's own CMake export (an installed ADS)
#   makes an IMPORTED SHARED_LIBRARY instead.
get_target_property(
  _aide_ads_definitions
  ads::qtadvanceddocking-qt6
  INTERFACE_COMPILE_DEFINITIONS
)
get_target_property(_aide_ads_type ads::qtadvanceddocking-qt6 TYPE)
set(_aide_ads_static OFF)
if(
  "${_aide_ads_definitions}" MATCHES "ADS_STATIC"
  OR _aide_ads_type STREQUAL "STATIC_LIBRARY"
)
  set(_aide_ads_static ON)
endif()
set(_aide_ads_from_conan OFF)
if(_aide_ads_type STREQUAL "INTERFACE_LIBRARY")
  set(_aide_ads_from_conan ON)
endif()
unset(_aide_ads_definitions)
unset(_aide_ads_type)

if(_aide_ads_static AND NOT AIDE_ALLOW_STATIC_ADS)
  message(
    FATAL_ERROR
    "Qt-Advanced-Docking-System is a static library. aIDE requires a shared "
    "ADS build to comply with the ADS LGPL-2.1 license. Set "
    "AIDE_ALLOW_STATIC_ADS=ON to override (you then take on the LGPL "
    "relinking obligations)."
  )
endif()

# Install the ADS runtime library next to a shared aIDE's libraries, whose
# install run path ($ORIGIN) finds it there. Off for an installed ADS: a
# distribution package depends on the system's ADS instead.
#
# The default follows where ADS comes from. conan_provider.cmake may switch an
# existing build folder between a Conan and an installed ADS, so a cached
# value that still equals the previous default moves to the new one; a value
# set to differ from the default stays.
if(
  DEFINED CACHE{_AIDE_INSTALL_ADS_DEFAULT}
  AND NOT _AIDE_INSTALL_ADS_DEFAULT STREQUAL _aide_ads_from_conan
  AND "${AIDE_INSTALL_ADS}" STREQUAL "${_AIDE_INSTALL_ADS_DEFAULT}"
)
  set_property(CACHE AIDE_INSTALL_ADS PROPERTY VALUE ${_aide_ads_from_conan})
endif()
set(
  _AIDE_INSTALL_ADS_DEFAULT
  ${_aide_ads_from_conan}
  CACHE INTERNAL
  "The default of AIDE_INSTALL_ADS at the last configure"
)
option(
  AIDE_INSTALL_ADS
  "Install the Qt-Advanced-Docking-System runtime library with a shared aIDE"
  ${_aide_ads_from_conan}
)

# The ADS runtime files of a Conan package for one build configuration: the
# DLL on Windows, otherwise the versioned shared library and its SONAME link.
# Empty if the package has no files for that configuration; then the
# configurations in CMAKE_MAP_IMPORTED_CONFIG_<CONFIG> are tried.
# Its variables carry the Conan package name, not the CMake file name.
function(_aide_ads_conan_runtime_files config out_files out_package_folder)
  string(TOUPPER "${config}" config)
  set(candidates ${config})
  foreach(mapped IN LISTS CMAKE_MAP_IMPORTED_CONFIG_${config})
    string(TOUPPER "${mapped}" mapped)
    list(APPEND candidates ${mapped})
  endforeach()

  set(files "")
  set(package_folder "")
  foreach(candidate IN LISTS candidates)
    if(NOT DEFINED qt-advanced-docking-system_LIBS_${candidate})
      continue()
    endif()
    foreach(lib IN LISTS qt-advanced-docking-system_LIBS_${candidate})
      if(WIN32)
        set(dirs ${qt-advanced-docking-system_BIN_DIRS_${candidate}})
        set(patterns "${lib}.dll")
      elseif(APPLE)
        set(dirs ${qt-advanced-docking-system_LIB_DIRS_${candidate}})
        set(patterns "lib${lib}.*.dylib" "lib${lib}.dylib")
      else()
        set(dirs ${qt-advanced-docking-system_LIB_DIRS_${candidate}})
        set(patterns "lib${lib}.so.*" "lib${lib}.so")
      endif()
      foreach(dir IN LISTS dirs)
        # The first pattern that matches: the versioned files, or the
        # unversioned one of a library without a SONAME.
        foreach(pattern IN LISTS patterns)
          file(GLOB dir_files "${dir}/${pattern}")
          if(dir_files)
            list(APPEND files ${dir_files})
            break()
          endif()
        endforeach()
      endforeach()
    endforeach()
    set(
      package_folder
      "${qt-advanced-docking-system_PACKAGE_FOLDER_${candidate}}"
    )
    break()
  endforeach()
  set(${out_files} "${files}" PARENT_SCOPE)
  set(${out_package_folder} "${package_folder}" PARENT_SCOPE)
endfunction()

# The license texts of an installed ADS: ADS's own install puts them into
# <prefix>/license/ads, and its package config is a few levels below <prefix>
# (lib/cmake/…, or lib/<arch>/cmake/…). Empty if not found.
function(_aide_ads_installed_licenses_dir out_dir)
  set(max_levels 4)
  set(dir "${qtadvanceddocking-qt6_DIR}")
  foreach(level RANGE ${max_levels})
    if(IS_DIRECTORY "${dir}/license/ads")
      set(${out_dir} "${dir}/license/ads" PARENT_SCOPE)
      return()
    endif()
    cmake_path(GET dir PARENT_PATH dir)
  endforeach()
  set(${out_dir} "" PARENT_SCOPE)
endfunction()

# Writes the file that tells an installed aIDE's package config where the ADS
# library installed with it is, for one build configuration
# (AideConfig.cmake.in includes it, so that clients and plugins link ADS
# without its CMake package). <files> are the library files installed into
# <destination>; on Windows also <implib>, the import library installed into
# CMAKE_INSTALL_LIBDIR. The file lives in a folder of its own, so a
# find_package() on the build tree doesn't see it.
function(
  _aide_write_ads_runtime_config
  config
  destination
  files
  implib
  out_file
)
  string(TOUPPER "${config}" config_upper)
  set(location "")
  set(soname "")
  foreach(file IN LISTS files)
    cmake_path(GET file FILENAME name)
    if(IS_SYMLINK "${file}")
      # The SONAME link; the unversioned development link isn't installed.
      set(soname "${name}")
    else()
      set(location "${name}")
    endif()
  endforeach()

  set(
    properties
    "  IMPORTED_LOCATION_${config_upper} \"\${PACKAGE_PREFIX_DIR}/${destination}/${location}\"\n"
  )
  if(soname AND NOT WIN32 AND NOT APPLE)
    string(
      APPEND properties
      "  IMPORTED_SONAME_${config_upper} \"${soname}\"\n"
    )
  endif()
  if(implib)
    cmake_path(GET implib FILENAME implib_name)
    string(
      APPEND properties
      "  IMPORTED_IMPLIB_${config_upper} \"\${PACKAGE_PREFIX_DIR}/${CMAKE_INSTALL_LIBDIR}/${implib_name}\"\n"
    )
  endif()

  set(
    file
    "${CMAKE_BINARY_DIR}/aide-ads-runtime/AideAdsRuntime-${config}.cmake"
  )
  file(
    WRITE "${file}"
    "# Generated by aIDE: the Qt-Advanced-Docking-System library installed with\n"
    "# aIDE (${config}), relative to the package prefix.\n"
    "set_property(\n"
    "  TARGET Aide::AideAdsRuntime\n"
    "  APPEND PROPERTY IMPORTED_CONFIGURATIONS ${config_upper}\n"
    ")\n"
    "set_target_properties(\n"
    "  Aide::AideAdsRuntime\n"
    "  PROPERTIES\n"
    "${properties}"
    ")\n"
  )
  set(${out_file} "${file}" PARENT_SCOPE)
endfunction()

# Install rules for the ADS runtime library and its license texts, called by
# aide/packaging once the aIDE targets exist. Nothing without the Tool Windows
# component (this file isn't included then), for a static aIDE, a static ADS,
# or with AIDE_INSTALL_ADS off. Uses _aide_build_configs() from
# AidePluginHelpers.cmake, which aide/CMakeLists.txt includes before packaging.
function(_aide_install_ads_runtime)
  get_target_property(gui_type AideGui TYPE)
  if(
    NOT AIDE_INSTALL_ADS
    OR NOT gui_type STREQUAL "SHARED_LIBRARY"
    OR _aide_ads_static
  )
    return()
  endif()

  set(licenses_dir "")
  if(_aide_ads_from_conan)
    if(WIN32)
      set(destination ${CMAKE_INSTALL_BINDIR})
    else()
      set(destination ${CMAKE_INSTALL_LIBDIR})
    endif()
    _aide_build_configs(configs unused)
    get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    foreach(config IN LISTS configs)
      _aide_ads_conan_runtime_files(${config} files package_folder)
      # A multi-config build has Conan packages only for the configurations it
      # installed (conan_provider.cmake: Debug and Release); the others don't
      # link ADS at all, so they have nothing to install.
      if(NOT files AND multi_config)
        continue()
      elseif(NOT files)
        message(
          WARNING
          "Qt-Advanced-Docking-System library for ${config} not found; "
          "the installed aIDE needs ADS from elsewhere."
        )
        continue()
      endif()
      set(only_in_config "")
      if(multi_config)
        set(only_in_config CONFIGURATIONS ${config})
      endif()
      # install(FILES) keeps the SONAME link a symbolic link.
      install(FILES ${files} DESTINATION ${destination} ${only_in_config})
      # Linking against a DLL needs its import library.
      set(implib "")
      if(WIN32)
        foreach(dll IN LISTS files)
          cmake_path(GET dll STEM LAST_ONLY stem)
          file(GLOB dll_implib "${package_folder}/lib/${stem}.lib")
          list(APPEND implib ${dll_implib})
        endforeach()
        if(implib)
          install(
            FILES ${implib}
            DESTINATION ${CMAKE_INSTALL_LIBDIR}
            ${only_in_config}
          )
        endif()
      endif()
      _aide_write_ads_runtime_config(
        ${config}
        ${destination}
        "${files}"
        "${implib}"
        runtime_config
      )
      install(
        FILES ${runtime_config}
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AideQt${QT_VERSION_MAJOR}
        ${only_in_config}
      )
      if(NOT licenses_dir)
        set(licenses_dir "${package_folder}/licenses")
      endif()
    endforeach()
  else()
    # ADS's own CMake export knows its files and SONAME.
    install(
      IMPORTED_RUNTIME_ARTIFACTS ads::qtadvanceddocking-qt6
      LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
      RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    _aide_ads_installed_licenses_dir(licenses_dir)
  endif()

  # ADS is LGPL-2.1: ship its license texts with the library.
  set(licenses "")
  if(licenses_dir)
    file(GLOB licenses "${licenses_dir}/*")
  endif()
  if(licenses)
    install(
      FILES ${licenses}
      DESTINATION ${CMAKE_INSTALL_DOCDIR}/licenses/qt-advanced-docking-system
    )
  else()
    message(
      WARNING
      "Qt-Advanced-Docking-System license texts not found; the LGPL-2.1 "
      "requires shipping them with the library, so install them yourself."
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
    unset(_aide_ads_unused)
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
