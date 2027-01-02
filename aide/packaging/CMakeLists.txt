include(GNUInstallDirs)

# Each installed library finds the aIDE libraries it needs in its own folder:
# an executable's RUNPATH covers only the libraries it links itself.
if(APPLE)
  set(aide_own_folder "@loader_path")
else()
  set(aide_own_folder "$ORIGIN")
endif()
set_target_properties(
  AideQt${QT_VERSION_MAJOR}Application
  AideQt${QT_VERSION_MAJOR}CoreApplication
  AideCore
  AideGui
  AideLogger
  AidePluginTesting
  AideUtils
  AideQt${QT_VERSION_MAJOR}Widgets
  PROPERTIES INSTALL_RPATH "${aide_own_folder}"
)

install(
  TARGETS
    AideQt${QT_VERSION_MAJOR}Application
    AideQt${QT_VERSION_MAJOR}CoreApplication
    AideBuildInformation
    AideCore
    AideGui
    AideLogger
    AidePluginTesting
    AideUtils
    AideQt${QT_VERSION_MAJOR}Widgets
  EXPORT AideTargets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/aide COMPONENT Devel
)

install(
  EXPORT AideTargets
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AideQt${QT_VERSION_MAJOR}
  FILE AideQt${QT_VERSION_MAJOR}Targets.cmake
  NAMESPACE Aide::
)

export(
  EXPORT AideTargets
  FILE "${CMAKE_BINARY_DIR}/AideQt${QT_VERSION_MAJOR}Targets.cmake"
  NAMESPACE Aide::
)

# The Qt-Advanced-Docking-System library, which a shared AideGui links, with
# its license texts (AIDE_INSTALL_ADS).
if(AIDE_ENABLE_TOOL_WINDOWS)
  _aide_install_ads_runtime()
endif()

install(
  FILES ${CMAKE_CURRENT_BINARY_DIR}/../dependencies/licenses.html
  DESTINATION ${CMAKE_INSTALL_DOCDIR}/
)

set(AIDE_HELP_INSTALL_DIR ${CMAKE_INSTALL_DATADIR}/aide/help)

install(
  DIRECTORY ${AIDE_HELP_DIR}/
  DESTINATION ${AIDE_HELP_INSTALL_DIR}
  COMPONENT Help
  FILES_MATCHING
  PATTERN "*.md"
)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
  ${CMAKE_BINARY_DIR}/AideQt${QT_VERSION_MAJOR}ConfigVersion.cmake
  COMPATIBILITY SameMajorVersion
)

if(
  NOT
    EXISTS
      ${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/aideqt${QT_VERSION_MAJOR}-extra.cmake
)
  file(
    WRITE
      ${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/aideqt${QT_VERSION_MAJOR}-extra.cmake
    "
set(PACKAGE_VERSION ${PROJECT_VERSION})
set(PACKAGE_VERSION_COMPATIBLE TRUE)
set(PACKAGE_VERSION_EXACT TRUE)
"
  )
endif()

# generate the config file that is includes the exports
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/AideConfig.cmake.in
  "${CMAKE_BINARY_DIR}/AideQt${QT_VERSION_MAJOR}Config.cmake"
  INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/AideQt${QT_VERSION_MAJOR}"
  PATH_VARS AIDE_HELP_INSTALL_DIR
  NO_SET_AND_CHECK_MACRO
  NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

# The config file includes the helpers from its own folder, so find_package() on
# the build tree needs them there too.
set(
  plugin_files
  AidePluginHelpers.cmake
  PluginSdkConfig.cmake.in
  buildsettings.hpp
  pluginfactory.cpp.in
  pluginsdkinfo.hpp.in
)
foreach(plugin_file IN LISTS plugin_files)
  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/${plugin_file}
    ${CMAKE_BINARY_DIR}/${plugin_file}
    COPYONLY
  )
endforeach()

install(
  FILES
    ${CMAKE_BINARY_DIR}/AideQt${QT_VERSION_MAJOR}Config.cmake
    ${CMAKE_BINARY_DIR}/AideQt${QT_VERSION_MAJOR}ConfigVersion.cmake
    ${CMAKE_BINARY_DIR}/AidePluginHelpers.cmake
    ${CMAKE_BINARY_DIR}/PluginSdkConfig.cmake.in
    ${CMAKE_BINARY_DIR}/buildsettings.hpp
    ${CMAKE_BINARY_DIR}/pluginfactory.cpp.in
    ${CMAKE_BINARY_DIR}/pluginsdkinfo.hpp.in
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AideQt${QT_VERSION_MAJOR}
)

# Written by aide_record_build_values(). One file per build configuration, each
# installed with its libraries, so that installing a second configuration into
# the same prefix adds to the first.
_aide_build_configs(build_value_configs unused)
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
foreach(config IN LISTS build_value_configs)
  set(only_in_config "")
  if(multi_config)
    set(only_in_config CONFIGURATIONS ${config})
  endif()
  install(
    FILES ${CMAKE_BINARY_DIR}/AideBuildValues-${config}.cmake ${only_in_config}
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AideQt${QT_VERSION_MAJOR}
  )
endforeach()

include(CPack)
