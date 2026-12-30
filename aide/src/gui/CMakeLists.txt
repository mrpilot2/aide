set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_LIST_DIR}/res/forms)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_subdirectory(widgets)

if(TARGET Qt::lrelease)
  set_directory_properties(PROPERTIES CLEAN_NO_CUSTOM TRUE)

  qt_create_translation(
    QM_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
    res/translations/aide_de_DE.ts
    res/translations/aide_en.ts
    res/translations/aide_zh_CN.ts
    res/translations/aide_hi_IN.ts
    res/translations/aide_es_ES.ts
    res/translations/aide_fr_FR.ts
    res/translations/aide_ar_SA.ts
    OPTIONS
    -locations
    none
  )

  configure_file(
    res/translations/translations.qrc.in
    ${CMAKE_CURRENT_BINARY_DIR}/translations.qrc
  )
endif()

add_library(AideGui)
add_library(Aide::AideGui ALIAS AideGui)

aide_generate_export_header(
  AideGui
  BASE_NAME AideGui
  HEADER aide/aidegui_export.h
)

target_sources(
  AideGui
  PRIVATE
    aboutaidedialog.cpp
    centralarea.cpp
    contexthelptopic.cpp
    crashrecoverydialog.cpp
    mainwindow.cpp
    mainwindowcontroller.cpp
    notificationballoonhost.cpp
    logrecordmodel.cpp
    logtoolwindow.cpp
    logview.cpp
    notificationstoolwindow.cpp
    thirdpartylicensesdialog.cpp
    toolwindowlayoutnamedialog.cpp
    trackedbanners.cpp
    settings/appearancepage.cpp
    settings/changedetector.cpp
    settings/settingsdialog.cpp
    settings/settingsdialogcontroller.cpp
    settings/keymap/addshortcutdialog.cpp
    settings/keymap/keymappagewidget.cpp
    settings/keymap/keymappagewidgetcontroller.cpp
    settings/notifications/notificationpopuptypedelegate.cpp
    settings/notifications/notificationssettingspage.cpp
    settings/plugins/pluginrowdelegate.cpp
    settings/plugins/pluginssettingspage.cpp
    $<$<TARGET_EXISTS:Qt::lrelease>:applicationtranslator.cpp>
    $<$<NOT:$<TARGET_EXISTS:Qt::lrelease>>:nullapplicationtranslator.cpp>
    $<$<TARGET_EXISTS:Qt::lrelease>:${CMAKE_CURRENT_BINARY_DIR}/translations.qrc
    ${QM_FILES}>
    res/icons/icons.qrc
)

target_sources(
  AideGui
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/../include
      FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/gui/translatorinterface.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/notificationballoonplacement.hpp
)

target_include_directories(
  AideGui
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(
  AideGui
  PRIVATE
    Aide::AideCore
    Aide::AideLogger
    Aide::AideWidgets
    Qt::Widgets
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_options>:aide_options>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_warnings>:aide_warnings>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_coverage>:aide_coverage>>
)

# Tool Windows build component: the only code that talks to ADS (ADR 0003).
if(AIDE_ENABLE_TOOL_WINDOWS)
  target_sources(
    AideGui
    PRIVATE
      toolwindows/dockingcentralarea.cpp
      toolwindows/dockingtoolwindowview.cpp
      toolwindows/toolwindowbar.cpp
      toolwindows/toolwindowbarbutton.cpp
      toolwindows/toolwindowbarbuttons.cpp
      toolwindows/toolwindowdragcontroller.cpp
      toolwindows/toolwindowoptionsmenu.cpp
      toolwindows/toolwindowplacement.cpp
      toolwindows/toolwindowsizing.cpp
  )
  target_compile_definitions(AideGui PRIVATE AIDE_HAS_TOOL_WINDOWS)
  target_link_libraries(AideGui PRIVATE ads::qtadvanceddocking-qt6)
  if(TARGET aide_ads_runtime)
    add_dependencies(AideGui aide_ads_runtime)
  endif()
endif()

set_source_files_properties(
  ${CMAKE_CURRENT_BINARY_DIR}/AideGui_autogen/mocs_compilation.cpp
  PROPERTIES COMPILE_FLAGS "$<$<CXX_COMPILER_ID:GNU>:-Wno-useless-cast>"
)
