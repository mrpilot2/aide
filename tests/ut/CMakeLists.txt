# automatically enable catch2 to generate ctest targets
include(Catch)

option(
  AIDE_UNIT_TESTS_RUN_ON_CI
  "Specify if unit tests are executed on CI - changes reporter"
)

# Catch2's INTERNAL_CATCH_UNIQUE_NAME uses __COUNTER__, which clang >= 22
# reports as a C2y extension under -Wpedantic. Silence that one diagnostic for
# test code only. Link it after aide_warnings: a later -Wpedantic would turn it
# back on.
add_library(aide_catch2_warnings INTERFACE)
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-Wc2y-extensions AIDE_HAS_WC2Y_EXTENSIONS)
if(AIDE_HAS_WC2Y_EXTENSIONS)
  target_compile_options(aide_catch2_warnings INTERFACE -Wno-c2y-extensions)
endif()

add_library(
  aide_catch_main
  OBJECT
  support/catch_main.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../../tools/sanitizerdefaults.cpp
)
target_include_directories(
  aide_catch_main
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/doubles
    ${CMAKE_CURRENT_SOURCE_DIR}/support
)
target_link_libraries(
  aide_catch_main
  PUBLIC Catch2::Catch2
  PRIVATE
    Aide::AideApplication
    Qt::Widgets
    aide_options
    aide_warnings
    aide_catch2_warnings
    aide_coverage
)

# Separate entry point for the [Application] tests: aide::Application is itself
# a QApplication, so those tests must not run alongside the process-global
# QApplication created in catch_main.cpp. This main deliberately creates none.
add_library(
  aide_catch_main_application
  OBJECT
  support/catch_main_application.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../../tools/sanitizerdefaults.cpp
)
target_include_directories(
  aide_catch_main_application
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/doubles
    ${CMAKE_CURRENT_SOURCE_DIR}/support
)
target_link_libraries(
  aide_catch_main_application
  PUBLIC Catch2::Catch2
  PRIVATE
    Aide::AideApplication
    aide_options
    aide_warnings
    aide_catch2_warnings
    aide_coverage
)

# Test doubles shared by ut.aide, ut.aide.application and the demo tests
# (aide_catch_main's catch_main.cpp constructs aide::test::MockSettings, so
# every executable linking it needs this library too).
add_library(
  aide_test_mocks
  STATIC
  doubles/mocksettings.cpp
  doubles/mocksettingspage.cpp
  doubles/mockurllauncher.cpp
)
target_include_directories(
  aide_test_mocks
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/doubles ${CMAKE_CURRENT_SOURCE_DIR}/support
)
target_link_libraries(
  aide_test_mocks
  PUBLIC Aide::AideApplication Aide::AideCore Qt::Core Qt::Widgets
  PRIVATE aide_options aide_warnings aide_coverage
)

set(CMAKE_AUTORCC ON)

if(TARGET Qt::lrelease)
  set_directory_properties(PROPERTIES CLEAN_NO_CUSTOM TRUE)

  qt_create_translation(
    QM_FILES ${CMAKE_CURRENT_SOURCE_DIR} res/ut_sv.ts OPTIONS -locations none
  )

  configure_file(
    res/ut_translations.qrc.in
    ${CMAKE_CURRENT_BINARY_DIR}/ut_translations.qrc
  )
endif()

add_executable(ut.aide)

target_sources(
  ut.aide
  PRIVATE
    buildinformation/buildinformationtest.cpp
    core/applicationconfigtest.cpp
    core/hierarchicalidtest.cpp
    core/appearance/appearancemanagerclientstylesheettest.cpp
    core/appearance/appearancemanagerclienttokenstest.cpp
    core/appearance/appearancemanagerremovaltest.cpp
    core/appearance/appearancemanagerstartuptest.cpp
    core/appearance/appearancemanagertest.cpp
    core/appearance/appearancemanagerwarningstest.cpp
    core/help/helptopicidtest.cpp
    core/help/widgethelptopictest.cpp
    core/settings/settingspageregistrytest.cpp
    core/settings/settingspagetest.cpp
    doubles/capturedmacrolog.cpp
    doubles/recordinglogger.cpp
    gui/widgets/aidegroupboxtest.cpp
    gui/widgets/aidetableviewtest.cpp
    gui/widgets/aidetreeviewtest.cpp
    gui/widgets/bannertest.cpp
    gui/widgets/gotittooltiptest.cpp
    gui/widgets/notificationballoontest.cpp
    gui/widgets/searchfilterwidgettest.cpp
    logger/qtlogsinktest.cpp
    $<$<TARGET_EXISTS:Qt::lrelease>:${CMAKE_CURRENT_BINARY_DIR}/ut_translations.qrc
    ${QM_FILES}>
    res/ut_icons.qrc
)

if(NOT PROJECT_IS_TOP_LEVEL)
  target_sources(
    ut.aide
    PRIVATE
      core/deferredsavetest.cpp
      core/treeitemtest.cpp
      core/treemodeltest.cpp
      core/about/aboutaideusecasetest.cpp
      core/about/aideinformationbuildertest.cpp
      core/about/diagnostictextbuildertest.cpp
      core/about/reportbugusecasetest.cpp
      core/actions/actionregistrytest.cpp
      core/actions/menucontainertest.cpp
      core/actions/menucontributiontest.cpp
      core/appearance/platformiconbaselinetest.cpp
      core/help/builtinhelptopicstest.cpp
      core/help/showhelpusecaseplugintest.cpp
      core/help/showhelpusecasetest.cpp
      core/logging/showloginfilemanagerusecasetest.cpp
      core/mainwindow/applicationcloseinteractortest.cpp
      core/mainwindow/closechecktest.cpp
      core/mainwindow/mainwindowgeometryandstatetest.cpp
      core/notifications/notificationlogmodeltest.cpp
      core/notifications/notificationmanagertest.cpp
      core/platform/desktopentrynameresolvertest.cpp
      core/platform/urllauncherresolvertest.cpp
      core/plugins/applicationlibrariestest.cpp
      core/plugins/buildvaluestest.cpp
      core/plugins/crashmarkerstest.cpp
      core/plugins/enabledchoicestest.cpp
      core/plugins/pluginproblemsnotifiertest.cpp
      core/plugins/installlocationstest.cpp
      core/plugins/plugincontextappearancetest.cpp
      core/plugins/plugincontextbannerstest.cpp
      core/plugins/plugincontextcentralwidgettest.cpp
      core/plugins/plugincontextclosecheckstest.cpp
      core/plugins/plugincontexthelptest.cpp
      core/plugins/plugincontextnotificationstest.cpp
      core/plugins/plugincontextreservedtest.cpp
      core/plugins/plugincontextservicestest.cpp
      core/plugins/plugincontextsettingspagestest.cpp
      core/plugins/plugincontexttest.cpp
      core/plugins/plugindescriptorreadertest.cpp
      core/plugins/pluginmanagertest.cpp
      core/plugins/pluginmanagerchoicestest.cpp
      core/plugins/pluginmanagercrashtest.cpp
      core/plugins/pluginmanagerdependenciestest.cpp
      core/plugins/pluginmanagertranslationstest.cpp
      core/plugins/registrationtest.cpp
      core/settings/aidesettingsprovidertest.cpp
      core/settings/qtsettingstest.cpp
      core/settings/searchhistorytest.cpp
      core/settings/settingsdialoggeometryandstatetest.cpp
      core/settings/settingspagefilterproxymodeltest.cpp
      core/settings/settingspagegrouptreemodeltest.cpp
      core/settings/settingspagerankertest.cpp
      core/settings/showsettingsdialoghelptest.cpp
      core/settings/showsettingsdialoglivepagestest.cpp
      core/settings/showsettingsdialogtest.cpp
      core/settings/textmatchertest.cpp
      core/settings/keymap/keymapcontextmenuprovidertest.cpp
      core/settings/keymap/keymapcontrollertest.cpp
      core/settings/keymap/keymappagetest.cpp
      core/settings/keymap/keymaptreemodeltest.cpp
      core/settings/keymap/pendingkeymapstatetest.cpp
      core/settings/notifications/notificationgrouptablemodeltest.cpp
      core/settings/plugins/pluginchoicestest.cpp
      core/settings/plugins/plugindetailstest.cpp
      core/settings/plugins/pluginlistmodeltest.cpp
      core/toolwindows/builtintoolwindowoptionstest.cpp
      core/toolwindows/toolwindowcommandstest.cpp
      core/toolwindows/toolwindowmanagertest.cpp
      doubles/inmemorypluginloader.cpp
      doubles/inmemorytoolwindowview.cpp
      doubles/mockaboutdialog.cpp
      doubles/mockapplicationcloseview.cpp
      doubles/mockfilemanagerlauncher.cpp
      doubles/mockkeymappagewidget.cpp
      doubles/mockmainwindowview.cpp
      doubles/mocksettingsdialog.cpp
      doubles/nulllogger.cpp
      $<$<TARGET_EXISTS:Qt::lrelease>:gui/applicationtranslatortest.cpp>
      gui/contexthelptopictest.cpp
      gui/crashrecoverydialogtest.cpp
      gui/logrecordmodeltest.cpp
      gui/mainwindowcontrollertest.cpp
      gui/mainwindowtest.cpp
      gui/notificationballoonhosttest.cpp
      gui/thirdpartylicensesdialogtest.cpp
      gui/settings/appearancepagetest.cpp
      gui/settings/changedetectortest.cpp
      gui/settings/settingsdialogcontrollertest.cpp
      gui/settings/settingsdialogtest.cpp
      gui/settings/keymap/addshortcutdialogtest.cpp
      gui/settings/keymap/keymappagewidgetcontrollertest.cpp
      gui/settings/keymap/keymappagewidgettest.cpp
      gui/settings/notifications/notificationssettingspagetest.cpp
      gui/settings/plugins/pluginssettingspagetest.cpp
      gui/widgets/aidedialogtest.cpp
      gui/widgets/multicolumnsortfilterproxymodeltest.cpp
      gui/widgets/notificationlogitemdelegatetest.cpp
      gui/widgets/notificationtimestampformattertest.cpp
      gui/widgets/notificationviewtest.cpp
      gui/widgets/searchfilterresultdelegatetest.cpp
      gui/widgets/searchlineedittest.cpp
      logger/loggerfactorytest.cpp
      logger/loggertest.cpp
      utils/systemmemorytest.cpp
  )
endif()

target_link_libraries(
  ut.aide
  PRIVATE
    aide_catch_main
    aide_test_mocks
    Qt::Core
    Qt::Widgets
    Qt::Test
    aide_coverage
    aide_options
    aide_warnings
    aide_catch2_warnings
    Aide::AideBuildInformation
    Aide::AideApplication
    Aide::AideCore
    Aide::AideGui
    Aide::AideLogger
    Aide::AideUtils
    Aide::AideWidgets
)

if(NOT PROJECT_IS_TOP_LEVEL)
  target_link_libraries(
    ut.aide
    PRIVATE Aide::AideCore Aide::AideGui Aide::AideLogger Aide::AideUtils
  )
endif()

if(APPLE)
  add_custom_command(
    TARGET ut.aide
    POST_BUILD
    COMMAND
      ${CMAKE_INSTALL_NAME_TOOL} -add_rpath "${Qt6_DIR}/../../"
      $<TARGET_FILE:ut.aide>
  )
endif()

set(LICENSE_FILE "${CMAKE_INSTALL_PREFIX}/share/doc/aide/licenses.html")
get_property(DEVEL_LICENSE_FILE GLOBAL PROPERTY AIDE_DEVEL_LICENSE_FILE)

set_source_files_properties(
  core/about/aboutaideusecasetest.cpp
  PROPERTIES
    COMPILE_DEFINITIONS
      "INSTALL_LICENSE_FILE=\"${LICENSE_FILE}\";DEVEL_LICENSE_FILE=\"${DEVEL_LICENSE_FILE}\""
)

if(MSVC AND BUILD_SHARED_LIBS)
  target_compile_definitions(ut.aide PRIVATE BUILD_SHARED_LIBS_ON_MSVC)
endif()

add_executable(ut.aide.application)

target_sources(
  ut.aide.application
  PRIVATE
    application/applicationtest.cpp
    application/closecheckapplicationtest.cpp
    application/logtoolwindowapplicationtest.cpp
    application/notificationstoolwindowapplicationtest.cpp
    application/pluginsunavailableapplicationtest.cpp
    application/toolwindowbarremovalapplicationtest.cpp
    application/toolwindowbarsapplicationtest.cpp
    application/toolwindowdragapplicationtest.cpp
    application/toolwindowlayoutsapplicationtest.cpp
    application/toolwindowlayoutsmenuapplicationtest.cpp
    application/toolwindowmanagerapplicationtest.cpp
    application/toolwindowoptionsapplicationtest.cpp
    application/toolwindowpersistenceapplicationtest.cpp
    application/toolwindowresizeapplicationtest.cpp
    application/toolwindowsettingsapplicationtest.cpp
    application/toolwindowsapplicationtest.cpp
    application/toolwindowviewmodeapplicationtest.cpp
    application/toolwindowwindowmenuapplicationtest.cpp
)

target_link_libraries(
  ut.aide.application
  PRIVATE
    aide_catch_main_application
    aide_test_mocks
    Qt::Core
    Qt::Widgets
    Qt::Test
    aide_coverage
    aide_options
    aide_warnings
    aide_catch2_warnings
    Aide::AideBuildInformation
    Aide::AideApplication
    Aide::AideCore
    Aide::AideGui
    Aide::AideLogger
    Aide::AideUtils
    Aide::AideWidgets
)

if(APPLE)
  add_custom_command(
    TARGET ut.aide.application
    POST_BUILD
    COMMAND
      ${CMAKE_INSTALL_NAME_TOOL} -add_rpath "${Qt6_DIR}/../../"
      $<TARGET_FILE:ut.aide.application>
  )
endif()

if(MSVC AND BUILD_SHARED_LIBS)
  target_compile_definitions(
    ut.aide.application
    PRIVATE BUILD_SHARED_LIBS_ON_MSVC
  )
endif()

# The [CoreApplication] tests link only Aide::AideCoreApplication, so that they
# also show it needs neither Qt::Gui nor Qt::Widgets, and have a main of their
# own that creates no QCoreApplication and sets no platform plugin.
add_executable(
  ut.aide.coreapplication
  coreapplication/coreapplicationtest.cpp
  support/catch_main_coreapplication.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../../tools/sanitizerdefaults.cpp
)
target_include_directories(
  ut.aide.coreapplication
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/support
)
target_link_libraries(
  ut.aide.coreapplication
  PRIVATE
    Catch2::Catch2
    Aide::AideCoreApplication
    aide_coverage
    aide_options
    aide_warnings
    aide_catch2_warnings
)

# Lets tests tell whether the Tool Windows build component is built, from the
# same switch the library uses (set by AideConfig.cmake for an installed aIDE).
if(AIDE_ENABLE_TOOL_WINDOWS)
  target_compile_definitions(ut.aide PRIVATE AIDE_TEST_TOOL_WINDOWS_BUILT)
  target_compile_definitions(
    ut.aide.application
    PRIVATE AIDE_TEST_TOOL_WINDOWS_BUILT
  )
endif()

# Tests with real plugin libraries, which need a shared aIDE. Everything else
# about plugins is tested in ut.aide through doubles/inmemorypluginloader.hpp.
if(BUILD_SHARED_LIBS)
  add_subdirectory(plugins/sdk EXCLUDE_FROM_ALL)
  aide_add_plugin(
    aide_test_plugin_minimal
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/minimal/plugin.json
    CLASS aide::test::MinimalPlugin
    HEADER plugins/minimal/minimalplugin.hpp
    SOURCES plugins/minimal/minimalplugin.cpp
  )
  aide_add_plugin(
    aide_test_plugin_failing
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/failing/plugin.json
    CLASS aide::test::FailingPlugin
    HEADER plugins/failing/failingplugin.hpp
    SOURCES plugins/failing/failingplugin.cpp
  )
  aide_add_plugin(
    aide_test_plugin_contributing
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/contributing/plugin.json
    CLASS aide::test::ContributingPlugin
    HEADER plugins/contributing/contributingplugin.hpp
    SOURCES plugins/contributing/contributingplugin.cpp
  )
  aide_add_plugin(
    aide_test_plugin_helped
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/helped/plugin.json
    CLASS aide::test::HelpedPlugin
    HEADER plugins/helped/helpedplugin.hpp
    SOURCES plugins/helped/helpedplugin.cpp
  )
  aide_add_plugin(
    aide_test_plugin_services
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/services/plugin.json
    CLASS aide::test::ServicesPlugin
    HEADER plugins/services/servicesplugin.hpp
    SOURCES plugins/services/servicesplugin.cpp
  )
  if(TARGET Qt6::lrelease)
    aide_add_plugin(
      aide_test_plugin_translated
      SDK AideTest::aide_test_plugin_sdk
      DESCRIPTOR plugins/translated/plugin.json
      CLASS aide::test::TranslatedPlugin
      HEADER plugins/translated/translatedplugin.hpp
      SOURCES plugins/translated/translatedplugin.cpp
      TS_FILES plugins/translated/test.translated_de.ts
    )
  endif()
  # The minimal plugin again, but seemingly built with another Qt and spdlog.
  set(_AIDE_TEST_PLUGIN_BUILD_VALUES [[{"qt": "6.0.0", "spdlog": "1.0.0"}]])
  aide_add_plugin(
    aide_test_plugin_incompatible
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/incompatible/plugin.json
    CLASS aide::test::MinimalPlugin
    HEADER plugins/minimal/minimalplugin.hpp
    SOURCES plugins/minimal/minimalplugin.cpp
  )
  unset(_AIDE_TEST_PLUGIN_BUILD_VALUES)
  aide_add_plugin(
    aide_test_plugin_crashing
    SDK AideTest::aide_test_plugin_sdk
    DESCRIPTOR plugins/crashing/plugin.json
    CLASS aide::test::CrashingPlugin
    HEADER plugins/crashing/crashingplugin.hpp
    SOURCES plugins/crashing/crashingplugin.cpp
  )
  set(
    test_plugins
    aide_test_plugin_crashing
    aide_test_plugin_minimal
    aide_test_plugin_contributing
    aide_test_plugin_failing
    aide_test_plugin_helped
    aide_test_plugin_incompatible
    aide_test_plugin_services
  )
  if(TARGET aide_test_plugin_translated)
    list(APPEND test_plugins aide_test_plugin_translated)
  endif()
  # Without aide_add_plugin(), which would refuse its descriptor.
  qt6_add_plugin(
    aide_test_plugin_invalid
    SHARED
    CLASS_NAME InvalidPluginFactory
  )
  target_sources(
    aide_test_plugin_invalid
    PRIVATE plugins/invalid/invalidplugin.cpp
  )
  target_link_libraries(
    aide_test_plugin_invalid
    PRIVATE Aide::AideCore Qt6::Core
  )
  set_target_properties(aide_test_plugin_invalid PROPERTIES AUTOMOC ON)
  _aide_set_plugin_output(aide_test_plugin_invalid test.invalid)
  list(APPEND test_plugins aide_test_plugin_invalid)
  # Linkers other than ELF ones refuse a library with an undefined symbol.
  if(UNIX AND NOT APPLE)
    aide_add_plugin(
      aide_test_plugin_unresolved
      SDK AideTest::aide_test_plugin_sdk
      DESCRIPTOR plugins/unresolved/plugin.json
      CLASS aide::test::UnresolvedPlugin
      HEADER plugins/unresolved/unresolvedplugin.hpp
      SOURCES plugins/unresolved/unresolvedplugin.cpp
    )
    # Some toolchains resolve all symbols on loading by default.
    target_link_options(aide_test_plugin_unresolved PRIVATE LINKER:-z,lazy)
    list(APPEND test_plugins aide_test_plugin_unresolved)
  endif()
  foreach(plugin IN LISTS test_plugins)
    target_include_directories(
      ${plugin}
      PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/plugins
    )
    target_link_libraries(
      ${plugin}
      PRIVATE aide_options aide_warnings aide_coverage
    )
  endforeach()

  add_subdirectory(plugins/privatelibrary EXCLUDE_FROM_ALL)
  set(installed_plugins "${CMAKE_CURRENT_BINARY_DIR}/installed-plugins")
  add_custom_target(
    aide_test_installed_plugins
    COMMAND
      ${CMAKE_COMMAND} --install
      ${CMAKE_CURRENT_BINARY_DIR}/plugins/privatelibrary --prefix
      ${installed_plugins} --config $<CONFIG>
    DEPENDS aide_test_plugin_privatelibrary aide_test_private_library
    VERBATIM
  )

  # Started by the crash recovery tests, which let a plugin crash it.
  add_executable(aide_test_crash_host plugins/crashhost/crashhost.cpp)
  # Aide::AideGui: an installed one hands its ADS to the host, whose RUNPATH
  # then finds it; a RUNPATH doesn't cover the libraries libAideGui needs.
  target_link_libraries(
    aide_test_crash_host
    PRIVATE
      AideTest::aide_test_plugin_sdk
      Aide::AideApplication
      Aide::AideCore
      Aide::AideGui
      Qt::Core
      Qt::Widgets
      aide_options
      aide_warnings
      aide_coverage
  )

  add_executable(ut.aide.plugins)
  target_sources(
    ut.aide.plugins
    PRIVATE
      application/crashrecoveryapplicationtest.cpp
      application/pluginhelpapplicationtest.cpp
      application/pluginsapplicationtest.cpp
      $<$<TARGET_EXISTS:aide_test_plugin_translated>:application/plugintranslationsapplicationtest.cpp>
  )
  if(NOT PROJECT_IS_TOP_LEVEL)
    target_sources(
      ut.aide.plugins
      PRIVATE
        core/plugins/qtpluginloadertest.cpp
        doubles/inmemorytoolwindowview.cpp
        doubles/nulllogger.cpp
        doubles/recordinglogger.cpp
    )
  endif()
  target_include_directories(
    ut.aide.plugins
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/plugins
  )
  target_compile_definitions(
    ut.aide.plugins
    PRIVATE
      AIDE_TEST_PLUGINS_DIR="${CMAKE_BINARY_DIR}/plugins"
      AIDE_TEST_INSTALLED_PLUGINS_DIR="${installed_plugins}/plugins"
      AIDE_TEST_OTHER_LIBRARY="$<TARGET_FILE:Aide::AideCore>"
      AIDE_TEST_CRASH_HOST="$<TARGET_FILE:aide_test_crash_host>"
  )
  target_link_libraries(
    ut.aide.plugins
    PRIVATE
      aide_catch_main_application
      aide_test_mocks
      AideTest::aide_test_plugin_sdk
      Qt::Core
      Qt::Widgets
      Qt::Test
      aide_coverage
      aide_options
      aide_warnings
      aide_catch2_warnings
      Aide::AideApplication
      Aide::AideCore
      Aide::AideGui
      Aide::AideLogger
      Aide::AideUtils
      Aide::AideWidgets
  )
  add_dependencies(
    ut.aide.plugins
    ${test_plugins}
    aide_test_installed_plugins
    aide_test_crash_host
  )
  if(APPLE)
    add_custom_command(
      TARGET ut.aide.plugins
      POST_BUILD
      COMMAND
        ${CMAKE_INSTALL_NAME_TOOL} -add_rpath "${Qt6_DIR}/../../"
        $<TARGET_FILE:ut.aide.plugins>
    )
    add_custom_command(
      TARGET aide_test_crash_host
      POST_BUILD
      COMMAND
        ${CMAKE_INSTALL_NAME_TOOL} -add_rpath "${Qt6_DIR}/../../"
        $<TARGET_FILE:aide_test_crash_host>
    )
  endif()
endif()

# The Plugin Test Host, as plugin authors and clients use it.
if(BUILD_SHARED_LIBS)
  add_executable(ut.aide.plugintesthost plugintesting/plugintesthosttest.cpp)
  aide_add_plugin_test(
    ut.aide.plugintesthost
    PLUGINS
      aide_test_plugin_contributing
      aide_test_plugin_helped
      aide_test_plugin_services
  )
  target_link_libraries(
    ut.aide.plugintesthost
    PRIVATE
      aide_catch_main_application
      aide_test_mocks
      Qt::Core
      aide_coverage
      aide_options
      aide_warnings
      aide_catch2_warnings
  )
  if(APPLE)
    add_custom_command(
      TARGET ut.aide.plugintesthost
      POST_BUILD
      COMMAND
        ${CMAKE_INSTALL_NAME_TOOL} -add_rpath "${Qt6_DIR}/../../"
        $<TARGET_FILE:ut.aide.plugintesthost>
    )
  endif()
endif()

# Lets tests tell whether plugins are available: they need a shared aIDE.
if(BUILD_SHARED_LIBS)
  target_compile_definitions(ut.aide PRIVATE AIDE_TEST_SHARED_AIDE)
  target_compile_definitions(ut.aide.application PRIVATE AIDE_TEST_SHARED_AIDE)
endif()

enable_testing()

# With coverage enabled, require the reset_coverage_data setup fixture so every
# discovered test starts from clean .gcda files (see ResetCoverageData.cmake).
set(aide_coverage_test_properties "")
if(AIDE_ENABLE_COVERAGE)
  set(aide_coverage_test_properties PROPERTIES FIXTURES_REQUIRED coverage_data)
endif()

function(aide_discover_unit_tests target)
  if(AIDE_UNIT_TESTS_RUN_ON_CI)
    catch_discover_tests(
      ${target}
      EXTRA_ARGS
      --reporter
      compact::out=-
      REPORTER
      junit
      OUTPUT_DIR
      ${CMAKE_CURRENT_BINARY_DIR}
      OUTPUT_SUFFIX
      .xml
      WORKING_DIRECTORY
      ${CMAKE_CURRENT_LIST_DIR}/../../
      ${aide_coverage_test_properties}
    )
  else()
    catch_discover_tests(
      ${target} REPORTER console WORKING_DIRECTORY
      ${CMAKE_CURRENT_LIST_DIR}/../../ ${aide_coverage_test_properties}
    )
  endif()
endfunction()

aide_discover_unit_tests(ut.aide)
aide_discover_unit_tests(ut.aide.application)
aide_discover_unit_tests(ut.aide.coreapplication)
if(TARGET ut.aide.plugins)
  aide_discover_unit_tests(ut.aide.plugins)
endif()
if(TARGET ut.aide.plugintesthost)
  aide_discover_unit_tests(ut.aide.plugintesthost)
endif()

# In the source tree, or next to the installed package's configuration.
if(AideQt6_DIR)
  set(aide_plugin_helpers "${AideQt6_DIR}/AidePluginHelpers.cmake")
else()
  set(aide_plugin_helpers "${CMAKE_SOURCE_DIR}/cmake/AidePluginHelpers.cmake")
endif()
add_test(
  NAME "aide_add_plugin() refuses a broken plugin.json"
  COMMAND
    ${CMAKE_COMMAND} -DHELPERS=${aide_plugin_helpers}
    -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/descriptorvalidation -P
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/descriptorvalidationtest.cmake
)
add_test(
  NAME "aide_add_plugin() refuses badly named translation files"
  COMMAND
    ${CMAKE_COMMAND} -DHELPERS=${aide_plugin_helpers} -P
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/translationfilestest.cmake
)
add_test(
  NAME "aide_install_plugin() refuses what it can't install"
  COMMAND
    ${CMAKE_COMMAND} -DHELPERS=${aide_plugin_helpers}
    -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/installarguments -P
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/installargumentstest.cmake
)

add_test(
  NAME "aide_add_plugin_test() refuses what isn't a test of plugins"
  COMMAND
    ${CMAKE_COMMAND} -DHELPERS=${aide_plugin_helpers}
    -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/plugintestarguments -P
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/plugintestargumentstest.cmake
)

add_test(
  NAME "aide_add_plugin_sdk() refuses an empty dependency"
  COMMAND
    ${CMAKE_COMMAND} -DHELPERS=${aide_plugin_helpers}
    -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/pluginsdkarguments -P
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/pluginsdkargumentstest.cmake
)

# The Plugin SDK package as plugin authors use it: install it, then build a
# plugin with it in a project of its own and test it with the Plugin Test Host.
# Linux only: finding aIDE and its dependencies from another project isn't set
# up for the others.
if(BUILD_SHARED_LIBS AND UNIX AND NOT APPLE)
  set(installed_sdk "${CMAKE_CURRENT_BINARY_DIR}/installed-plugin-sdk")
  # aIDE's package: the installed one, or the one in the build tree.
  if(AideQt6_DIR)
    set(aide_package_dir "${AideQt6_DIR}")
  else()
    set(aide_package_dir "${CMAKE_BINARY_DIR}")
  endif()
  add_test(
    NAME "The test Plugin SDK is installed"
    COMMAND
      ${CMAKE_COMMAND} --install ${CMAKE_CURRENT_BINARY_DIR}/plugins/sdk
      --prefix ${installed_sdk} --config $<CONFIG>
  )
  set_tests_properties(
    "The test Plugin SDK is installed"
    PROPERTIES FIXTURES_SETUP installed_plugin_sdk
  )
  # A sanitized aIDE needs the sanitizer runtime in the test executable too.
  set(sanitizer_link_flags "")
  if(TARGET aide_options)
    get_target_property(link_options aide_options INTERFACE_LINK_OPTIONS)
    foreach(link_option IN LISTS link_options)
      if(link_option MATCHES "^-fsanitize")
        list(APPEND sanitizer_link_flags "${link_option}")
      endif()
    endforeach()
  endif()
  list(JOIN sanitizer_link_flags " " sanitizer_link_flags)
  add_test(
    NAME "A plugin builds and is tested against the installed Plugin SDK"
    COMMAND
      ${CMAKE_CTEST_COMMAND} --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/plugins/outoftree
      ${CMAKE_CURRENT_BINARY_DIR}/plugins/outoftree --build-generator
      ${CMAKE_GENERATOR} --build-makeprogram ${CMAKE_MAKE_PROGRAM}
      --build-options -DCMAKE_BUILD_TYPE=$<CONFIG>
      -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DCMAKE_PREFIX_PATH=${installed_sdk} -DAideQt6_DIR=${aide_package_dir}
      -Dspdlog_DIR=${spdlog_DIR} -Dfmt_DIR=${fmt_DIR}
      -Dqtadvanceddocking-qt6_DIR=${qtadvanceddocking-qt6_DIR}
      -DQt6_DIR=${Qt6_DIR} "-DCMAKE_EXE_LINKER_FLAGS=${sanitizer_link_flags}"
      --test-command outoftree_test
  )
  set_tests_properties(
    "A plugin builds and is tested against the installed Plugin SDK"
    PROPERTIES
      FIXTURES_REQUIRED installed_plugin_sdk
      # What tools/sanitizerdefaults.cpp sets for aIDE's own tests: plugin
      # libraries are never unloaded.
      ENVIRONMENT "ASAN_OPTIONS=detect_odr_violation=0:detect_leaks=0"
  )
endif()

# Setup fixture that clears stale coverage data before the instrumented test
# binaries run. Prevents a killed process from poisoning later runs with a
# corrupt .gcda that crashes the gcov writeout at exit.
if(AIDE_ENABLE_COVERAGE)
  add_test(
    NAME reset_coverage_data
    COMMAND
      ${CMAKE_COMMAND} -DGCDA_ROOT=${CMAKE_BINARY_DIR} -P
      ${CMAKE_CURRENT_LIST_DIR}/ResetCoverageData.cmake
  )
  set_tests_properties(
    reset_coverage_data
    PROPERTIES FIXTURES_SETUP coverage_data
  )
endif()

set_source_files_properties(
  logger/loggertest.cpp
  logger/loggerfactorytest.cpp
  PROPERTIES
    COMPILE_DEFINITIONS TEST_LOG_FILE_LOCATION="${CMAKE_CURRENT_BINARY_DIR}"
)

aide_reuse_precompiled_header(aide_test_mocks ut.aide ut.aide.application)
if(BUILD_SHARED_LIBS)
  aide_reuse_precompiled_header(
    ${test_plugins}
    aide_test_plugin_privatelibrary
    aide_test_service
    aide_test_crash_host
    ut.aide.plugins
    ut.aide.plugintesthost
  )
endif()
