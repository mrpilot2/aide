set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_library(AideCore)
add_library(Aide::AideCore ALIAS AideCore)

aide_generate_export_header(
  AideCore
  BASE_NAME AideCore
  HEADER aide/aidecore_export.h
)

target_sources(
  AideCore
  PRIVATE
    aboutaideusecase.cpp
    aideinformationbuilder.cpp
    aidesettingsprovider.cpp
    actionregistry.cpp
    appearancebatch.cpp
    appearancemanager.cpp
    applicationconfig.cpp
    # Icon theme resource lives with AppearanceManager, which activates
    # the aide-dark / aide-light themes and must be able to resolve
    # :/aide/icons regardless of whether the GUI layer is linked.
    res/icons/icon_themes.qrc
    applicationclose.cpp
    closecheckregistry.cpp
    deferredsave.cpp
    desktopentrynameresolver.cpp
    diagnostictextbuilder.cpp
    helptopicid.cpp
    hierarchicalid.cpp
    # Declared in aide/logger/, but part of AideCore: they need Qt, which
    # AideLogger does not link.
    loggerfactory.cpp
    qtlogsink.cpp
    mainwindowgeometryandstate.cpp
    mainwindowinterface.cpp
    menucontainer.cpp
    menucontainerinterface.cpp
    notificationmanager.cpp
    osfilemanagerlauncher.cpp
    osurllauncher.cpp
    platformiconbaseline.cpp
    qtsettings.cpp
    reportbugusecase.cpp
    settingsinterface.cpp
    showhelpusecase.cpp
    stylesheet.cpp
    showloginfilemanagerusecase.cpp
    toolwindows/builtintoolwindows.cpp
    toolwindows/toolwindowappearance.cpp
    toolwindows/toolwindowarrangement.cpp
    toolwindows/toolwindowcommands.cpp
    toolwindows/toolwindowdescriptor.cpp
    toolwindows/toolwindowlabels.cpp
    toolwindows/toolwindowlayoutcommands.cpp
    toolwindows/toolwindowlayouts.cpp
    toolwindows/toolwindowmanager.cpp
    toolwindows/toolwindowmanagerinterface.cpp
    toolwindows/toolwindowmodel.cpp
    widgethelptopic.cpp
    settings/settingsdialogchangepagecontroller.cpp
    settings/settingsdialoggeometryandstate.cpp
    settings/settingspage.cpp
    settings/settingspagefilterproxymodel.cpp
    settings/settingspagefilterproxymodel.hpp
    settings/settingspagegrouptreemodel.cpp
    settings/settingspagegrouptreemodel.hpp
    settings/searchpattern.hpp
    settings/searchhistory.cpp
    settings/searchhistory.hpp
    settings/settingspageranker.cpp
    settings/settingspageranker.hpp
    settings/textmatcher.cpp
    settings/textmatcher.hpp
    settings/settingspageregistry.cpp
    settings/showsettingsdialog.cpp
    settings/keymap/keymapcontextmenuprovider.cpp
    settings/keymap/keymapcontroller.cpp
    settings/keymap/keymappage.cpp
    settings/keymap/keymaptreemodel.cpp
    settings/keymap/pendingkeymapstate.cpp
    settings/notifications/notificationgrouptablemodel.cpp
    settings/notifications/notificationsettingskeys.hpp
    notifications/notificationlogmodel.cpp
    treeitem.cpp
    treemodel.cpp
    urllauncherresolver.cpp
)

target_sources(
  AideCore
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/../include
      FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/actionregistryinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/aideconstants.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/aidesettingsprovider.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearancebatch.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearancemanager.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearanceregistrations.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/applicationconfig.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/builtintoolwindows.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/closecheckregistryinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/colorscheme.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/githubrepository.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/helptopicid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/hierarchicalid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/logger/loggerfactory.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/logger/qtlogsink.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/mainwindowinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/menucontainerinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/menuentryhandle.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notification.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationaction.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationdisplaytype.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationgroup.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationmanager.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationmanagerinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationtype.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/settingsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/stylesheethandle.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/theme.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/themetokens.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/toolwindowdescriptor.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/toolwindowmanagerinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/urllauncherinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/widgethelptopic.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/settings/settingspage.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/settings/settingspageregistry.hpp
)

target_include_directories(
  AideCore
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  PRIVATE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/>
)

target_link_libraries(
  AideCore
  PUBLIC Qt::Core Qt::Widgets Aide::AideLogger
  PRIVATE
    Aide::AideBuildInformation
    Aide::AideUtils
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_coverage>:aide_coverage>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_options>:aide_options>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_warnings>:aide_warnings>>
)

if(AIDE_ENABLE_TOOL_WINDOWS)
  target_compile_definitions(AideCore PRIVATE AIDE_HAS_TOOL_WINDOWS)
endif()

if(WIN32)
  target_compile_definitions(
    AideCore
    PUBLIC _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING
  )
endif()

set(LICENSE_FILE "${CMAKE_INSTALL_PREFIX}/share/doc/aide/licenses.html")
set(
  DEVEL_LICENSE_FILE
  "${CMAKE_CURRENT_BINARY_DIR}/../../dependencies/licenses.html"
)

set_source_files_properties(
  aboutaideusecase.cpp
  PROPERTIES
    COMPILE_DEFINITIONS
      "INSTALL_LICENSE_FILE=\"${LICENSE_FILE}\";DEVEL_LICENSE_FILE=\"${DEVEL_LICENSE_FILE}\""
)
