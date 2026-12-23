include(GNUInstallDirs)

install(
  TARGETS
    AideQt${QT_VERSION_MAJOR}Application
    AideBuildInformation
    AideCore
    AideGui
    AideLogger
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
foreach(plugin_file IN ITEMS AidePluginHelpers.cmake pluginfactory.cpp.in)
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
    ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/AidePluginHelpers.cmake
    ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/pluginfactory.cpp.in
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AideQt${QT_VERSION_MAJOR}
)

include(CPack)
