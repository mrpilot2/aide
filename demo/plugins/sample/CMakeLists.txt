# The Sample plugin of the demo: one of every kind of contribution a plugin
# can make. Built with the demo, or as a project of its own against the demo's
# installed Plugin SDK, as a plugin author builds it.
cmake_minimum_required(VERSION 3.26)

# The plugin's version: plugin.json has none.
project(aide_demo_sample_plugin LANGUAGES CXX VERSION 1.0.0)

if(NOT TARGET AideDemo::aide_demo_plugin_sdk)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  # Only the demo's exact version is compatible. The package finds aIDE and Qt
  # and provides aide_add_plugin() and aide_add_plugin_test().
  find_package(AideDemoPluginSdk 0.1.0 CONFIG REQUIRED)
  find_package(Qt6 REQUIRED COMPONENTS Widgets)
endif()

# Built with the demo: next to the demo's executable, where it looks for its
# plugins (demo::demoConfig()).
set(output_directory "")
if(TARGET aide_demo)
  set(
    output_directory
    OUTPUT_DIRECTORY
    "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins"
  )
endif()

# The header of the Service the plugin publishes, for plugins that use it.
add_library(aide_demo_sample_services INTERFACE)
add_library(AideDemo::sample_services ALIAS aide_demo_sample_services)
target_sources(
  aide_demo_sample_services
  INTERFACE
    FILE_SET HEADERS BASE_DIRS include FILES include/sample/notesservice.hpp
)
target_link_libraries(aide_demo_sample_services INTERFACE Aide::AideCore)

aide_add_plugin(
  aide_demo_sample_plugin
  SDK AideDemo::aide_demo_plugin_sdk
  DESCRIPTOR plugin.json
  CLASS sample::SamplePlugin
  HEADER src/sampleplugin.hpp
  SOURCES
    src/sampleplugin.cpp
    src/samplenotes.cpp
    src/samplenotes.hpp
    src/samplesettingspage.cpp
    src/samplesettingspage.hpp
    src/samplehelptopics.hpp
  TS_FILES
    translations/org.aide.demo.sample_ar_SA.ts
    translations/org.aide.demo.sample_de.ts
    translations/org.aide.demo.sample_en.ts
    translations/org.aide.demo.sample_es_ES.ts
    translations/org.aide.demo.sample_fr_FR.ts
    translations/org.aide.demo.sample_hi_IN.ts
    translations/org.aide.demo.sample_zh_CN.ts
  ${output_directory}
)
target_link_libraries(
  aide_demo_sample_plugin
  PRIVATE
    AideDemo::sample_services
    Qt6::Widgets
    # Only defined when the demo is built as part of aIDE
    $<TARGET_NAME_IF_EXISTS:aide_options>
    $<TARGET_NAME_IF_EXISTS:aide_warnings>
)
# Installed only as a project of its own, not with the demo or aIDE.
if(PROJECT_IS_TOP_LEVEL)
  aide_install_plugin(aide_demo_sample_plugin DESTINATION plugins)
endif()

# Tests the plugin with the Plugin Test Host, if Catch2 is there.
find_package(Catch2 3 CONFIG QUIET)
if(Catch2_FOUND)
  add_executable(
    aide_demo_sample_plugin_test
    tests/sampleplugintest.cpp
    # What aIDE's own tests set for a sanitized build: plugin libraries are
    # never unloaded.
    $<$<TARGET_EXISTS:aide_options>:${CMAKE_CURRENT_LIST_DIR}/../../../tools/sanitizerdefaults.cpp>
  )
  aide_add_plugin_test(
    aide_demo_sample_plugin_test
    PLUGINS aide_demo_sample_plugin
  )
  target_link_libraries(
    aide_demo_sample_plugin_test
    PRIVATE
      Catch2::Catch2WithMain
      Aide::AideApplication
      Aide::AideCore
      Qt6::Widgets
      $<TARGET_NAME_IF_EXISTS:aide_options>
      $<TARGET_NAME_IF_EXISTS:aide_warnings>
      $<TARGET_NAME_IF_EXISTS:aide_catch2_warnings>
  )
  enable_testing()
  add_test(
    NAME "The Sample plugin works with the Plugin Test Host"
    COMMAND aide_demo_sample_plugin_test
  )
endif()
