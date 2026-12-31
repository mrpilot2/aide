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
    applicationconfig.cpp
    deferredsave.cpp
    hierarchicalid.cpp
    treeitem.cpp
    treemodel.cpp
    about/aboutaideusecase.cpp
    about/aideinformationbuilder.cpp
    about/diagnostictextbuilder.cpp
    about/reportbugusecase.cpp
    actions/actionregistry.cpp
    actions/menucontainer.cpp
    actions/menucontainerinterface.cpp
    appearance/appearancebatch.cpp
    appearance/appearancemanager.cpp
    appearance/platformiconbaseline.cpp
    appearance/stylesheet.cpp
    help/helptopicid.cpp
    help/showhelpusecase.cpp
    help/widgethelptopic.cpp
    # loggerfactory and qtlogsink are declared in aide/logger/, but part of
    # AideCore: they need Qt, which AideLogger does not link.
    logging/loggerfactory.cpp
    logging/qtlogsink.cpp
    logging/showloginfilemanagerusecase.cpp
    mainwindow/applicationclose.cpp
    mainwindow/closecheckregistry.cpp
    mainwindow/mainwindowgeometryandstate.cpp
    mainwindow/mainwindowinterface.cpp
    notifications/notificationlogmodel.cpp
    notifications/notificationmanager.cpp
    platform/desktopentrynameresolver.cpp
    platform/osfilemanagerlauncher.cpp
    platform/osurllauncher.cpp
    platform/urllauncherresolver.cpp
    plugins/applicationlibraries.cpp
    plugins/pluginappearance.cpp
    plugins/pluginbanners.cpp
    plugins/pluginclosechecks.cpp
    plugins/pluginhelptopics.cpp
    plugins/buildvalues.cpp
    plugins/contributiongate.cpp
    plugins/crashmarkers.cpp
    plugins/enabledchoices.cpp
    plugins/installlocations.cpp
    plugins/managedplugincontext.cpp
    plugins/plugincontributions.cpp
    plugins/plugindescriptor.cpp
    plugins/plugindescriptorreader.cpp
    plugins/pluginlistinterface.cpp
    plugins/pluginmanager.cpp
    plugins/pluginnotifications.cpp
    plugins/pluginproblemsnotifier.cpp
    plugins/pluginrecord.cpp
    plugins/pluginservices.cpp
    plugins/pluginsettings.cpp
    plugins/pluginsettingspages.cpp
    plugins/qtpluginloader.cpp
    plugins/serviceregistry.cpp
    # Icon theme resource lives with AppearanceManager, which activates
    # the aide-dark / aide-light themes and must be able to resolve
    # :/aide/icons regardless of whether the GUI layer is linked.
    res/icons/icon_themes.qrc
    settings/aidesettingsprovider.cpp
    settings/qtsettings.cpp
    settings/searchhistory.cpp
    settings/searchhistory.hpp
    settings/searchpattern.hpp
    settings/settingsdialogchangepagecontroller.cpp
    settings/settingsdialoggeometryandstate.cpp
    settings/settingsinterface.cpp
    settings/settingspage.cpp
    settings/settingspagefilterproxymodel.cpp
    settings/settingspagefilterproxymodel.hpp
    settings/settingspagegrouptreemodel.cpp
    settings/settingspagegrouptreemodel.hpp
    settings/settingspageranker.cpp
    settings/settingspageranker.hpp
    settings/settingspageregistry.cpp
    settings/showsettingsdialog.cpp
    settings/textmatcher.cpp
    settings/textmatcher.hpp
    settings/keymap/keymapcontextmenuprovider.cpp
    settings/keymap/keymapcontroller.cpp
    settings/keymap/keymappage.cpp
    settings/keymap/keymaptreemodel.cpp
    settings/keymap/pendingkeymapstate.cpp
    settings/notifications/notificationgrouptablemodel.cpp
    settings/notifications/notificationsettingskeys.hpp
    settings/plugins/pluginchoices.cpp
    settings/plugins/plugindetails.cpp
    settings/plugins/pluginlistmodel.cpp
    settings/plugins/pluginstatus.cpp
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
)

target_sources(
  AideCore
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/../include
      FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/actioncontributionsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/actionregistryinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/aideconstants.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/aidesettingsprovider.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearancebatch.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearancecontributionsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/bannercontributionsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearancemanager.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/appearanceregistrations.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/applicationconfig.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/builtintoolwindows.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/closecheckregistryinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/colorscheme.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/crashsuspect.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/githubrepository.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/helptopicid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/hierarchicalid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/logger/loggerfactory.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/logger/qtlogsink.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/mainwindowinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/menucontainerinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/menucontributionsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/menuentryhandle.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notification.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationaction.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationdisplaytype.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationgroup.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationcontributionsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationmanager.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationmanagerinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationtype.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/plugincontext.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/plugindescriptor.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/pluginfactoryinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/pluginid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/plugininterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/pluginlistinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/pluginrecord.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/pluginrules.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/pluginsdkinfo.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/registration.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/serviceid.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/servicepublisherinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/servicesinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/settingsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/settingspagecontributionsinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/stylesheethandle.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/theme.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/themetokens.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/toolwindowcontributionsinterface.hpp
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
)

target_link_libraries(
  AideCore
  PUBLIC
    Qt::Core
    Qt::Widgets
    Aide::AideLogger
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_pch>:aide_pch>>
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

# What a plugin must have been built with too.
include(RecordBuildValues)
aide_record_build_values(AideCore)

# Plugins need a shared aIDE (ADR 0005).
get_target_property(aide_core_type AideCore TYPE)
if(aide_core_type STREQUAL "SHARED_LIBRARY")
  target_compile_definitions(AideCore PRIVATE AIDE_HAS_PLUGINS)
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
  about/aboutaideusecase.cpp
  PROPERTIES
    COMPILE_DEFINITIONS
      "INSTALL_LICENSE_FILE=\"${LICENSE_FILE}\";DEVEL_LICENSE_FILE=\"${DEVEL_LICENSE_FILE}\""
)
