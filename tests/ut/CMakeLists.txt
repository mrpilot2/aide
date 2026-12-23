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
  catch_main.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../../tools/sanitizerdefaults.cpp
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
  catch_main_application.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../../tools/sanitizerdefaults.cpp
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
  mocksettings.cpp
  mocksettingspage.cpp
  mockurllauncher.cpp
)
target_include_directories(aide_test_mocks PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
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
    aidegroupboxtest.cpp
    aidetableviewtest.cpp
    aidetreeviewtest.cpp
    appearancemanagerclientstylesheettest.cpp
    appearancemanagerclienttokenstest.cpp
    appearancemanagerremovaltest.cpp
    appearancemanagerstartuptest.cpp
    appearancemanagertest.cpp
    appearancemanagerwarningstest.cpp
    applicationconfigtest.cpp
    bannertest.cpp
    buildinformationtest.cpp
    capturedmacrolog.cpp
    gotittooltiptest.cpp
    helptopicidtest.cpp
    hierarchicalidtest.cpp
    notificationballoontest.cpp
    qtlogsinktest.cpp
    recordinglogger.cpp
    searchfilterwidgettest.cpp
    settingspageregistrytest.cpp
    settingspagetest.cpp
    widgethelptopictest.cpp
    $<$<TARGET_EXISTS:Qt::lrelease>:${CMAKE_CURRENT_BINARY_DIR}/ut_translations.qrc
    ${QM_FILES}>
    res/ut_icons.qrc
)

if(NOT PROJECT_IS_TOP_LEVEL)
  target_sources(
    ut.aide
    PRIVATE
      aboutaideusecasetest.cpp
      actionregistrytest.cpp
      addshortcutdialogtest.cpp
      aidedialogtest.cpp
      aideinformationbuildertest.cpp
      appearancepagetest.cpp
      aidesettingsprovidertest.cpp
      applicationcloseinteractortest.cpp
      $<$<TARGET_EXISTS:Qt::lrelease>:applicationtranslatortest.cpp>
      builtinhelptopicstest.cpp
      builtintoolwindowoptionstest.cpp
      changedetectortest.cpp
      closechecktest.cpp
      contexthelptopictest.cpp
      deferredsavetest.cpp
      desktopentrynameresolvertest.cpp
      diagnostictextbuildertest.cpp
      inmemorytoolwindowview.cpp
      keymapcontextmenuprovidertest.cpp
      keymapcontrollertest.cpp
      keymaptreemodeltest.cpp
      keymappagetest.cpp
      keymappagewidgetcontrollertest.cpp
      keymappagewidgettest.cpp
      notificationgrouptablemodeltest.cpp
      notificationssettingspagetest.cpp
      pendingkeymapstatetest.cpp
      platformiconbaselinetest.cpp
      loggertest.cpp
      loggerfactorytest.cpp
      logrecordmodeltest.cpp
      mainwindowcontrollertest.cpp
      mainwindowgeometryandstatetest.cpp
      mainwindowtest.cpp
      menucontainertest.cpp
      menucontributiontest.cpp
      multicolumnsortfilterproxymodeltest.cpp
      notificationballoonhosttest.cpp
      notificationlogitemdelegatetest.cpp
      notificationlogmodeltest.cpp
      notificationmanagertest.cpp
      notificationtimestampformattertest.cpp
      notificationviewtest.cpp
      searchhistorytest.cpp
      mockaboutdialog.cpp
      mockapplicationcloseview.cpp
      mockfilemanagerlauncher.cpp
      mockkeymappagewidget.cpp
      mockmainwindowview.cpp
      mocksettingsdialog.cpp
      nulllogger.cpp
      qtsettingstest.cpp
      reportbugusecasetest.cpp
      searchfilterresultdelegatetest.cpp
      searchlineedittest.cpp
      settingsdialogtest.cpp
      settingsdialoggeometryandstatetest.cpp
      settingspagefilterproxymodeltest.cpp
      settingspagegrouptreemodeltest.cpp
      settingsdialogcontrollertest.cpp
      settingspagerankertest.cpp
      showhelpusecasetest.cpp
      showloginfilemanagerusecasetest.cpp
      showsettingsdialogtest.cpp
      showsettingsdialoghelptest.cpp
      showsettingsdialoglivepagestest.cpp
      textmatchertest.cpp
      thirdpartylicensesdialogtest.cpp
      toolwindowcommandstest.cpp
      toolwindowmanagertest.cpp
      systemmemorytest.cpp
      treeitemtest.cpp
      treemodeltest.cpp
      urllauncherresolvertest.cpp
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
  target_include_directories(
    ut.aide
    PRIVATE
      ${CMAKE_SOURCE_DIR}/aide/src/include
      ${CMAKE_SOURCE_DIR}/aide/src/include/aide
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
  aboutaideusecasetest.cpp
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
    applicationtest.cpp
    closecheckapplicationtest.cpp
    logtoolwindowapplicationtest.cpp
    notificationstoolwindowapplicationtest.cpp
    toolwindowbarremovalapplicationtest.cpp
    toolwindowbarsapplicationtest.cpp
    toolwindowdragapplicationtest.cpp
    toolwindowlayoutsapplicationtest.cpp
    toolwindowlayoutsmenuapplicationtest.cpp
    toolwindowmanagerapplicationtest.cpp
    toolwindowoptionsapplicationtest.cpp
    toolwindowpersistenceapplicationtest.cpp
    toolwindowresizeapplicationtest.cpp
    toolwindowsettingsapplicationtest.cpp
    toolwindowsapplicationtest.cpp
    toolwindowviewmodeapplicationtest.cpp
    toolwindowwindowmenuapplicationtest.cpp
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

if(NOT PROJECT_IS_TOP_LEVEL)
  target_include_directories(
    ut.aide.application
    PRIVATE
      ${CMAKE_SOURCE_DIR}/aide/src/include
      ${CMAKE_SOURCE_DIR}/aide/src/include/aide
  )
endif()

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

# Lets tests tell whether the Tool Windows build component is built, from the
# same switch the library uses (set by AideConfig.cmake for an installed aIDE).
if(AIDE_ENABLE_TOOL_WINDOWS)
  target_compile_definitions(ut.aide PRIVATE AIDE_TEST_TOOL_WINDOWS_BUILT)
  target_compile_definitions(
    ut.aide.application
    PRIVATE AIDE_TEST_TOOL_WINDOWS_BUILT
  )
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
  loggertest.cpp
  loggerfactorytest.cpp
  PROPERTIES
    COMPILE_DEFINITIONS TEST_LOG_FILE_LOCATION="${CMAKE_CURRENT_BINARY_DIR}"
)
