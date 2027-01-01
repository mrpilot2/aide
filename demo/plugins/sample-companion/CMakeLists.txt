# The Sample Companion plugin of the demo: a plugin that depends on the Sample
# plugin and uses its Service. Built with the demo only, which also builds
# Sample and the header of its Service.
project(aide_demo_sample_companion_plugin LANGUAGES CXX VERSION 1.0.0)

aide_add_plugin(
  aide_demo_sample_companion_plugin
  SDK AideDemo::aide_demo_plugin_sdk
  DESCRIPTOR plugin.json
  CLASS sample_companion::CompanionPlugin
  HEADER src/companionplugin.hpp
  SOURCES
    src/companionplugin.cpp
    src/companionsettingspage.cpp
    src/companionsettingspage.hpp
    src/companionhelptopics.hpp
  TS_FILES
    translations/org.aide.demo.sample-companion_ar_SA.ts
    translations/org.aide.demo.sample-companion_de.ts
    translations/org.aide.demo.sample-companion_en.ts
    translations/org.aide.demo.sample-companion_es_ES.ts
    translations/org.aide.demo.sample-companion_fr_FR.ts
    translations/org.aide.demo.sample-companion_hi_IN.ts
    translations/org.aide.demo.sample-companion_zh_CN.ts
  # Next to the demo's executable, where it looks for its plugins
  # (demo::demoConfig()).
  OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins"
)
target_link_libraries(
  aide_demo_sample_companion_plugin
  PRIVATE
    AideDemo::sample_services
    Qt6::Widgets
    # Only defined when the demo is built as part of aIDE
    $<TARGET_NAME_IF_EXISTS:aide_options>
    $<TARGET_NAME_IF_EXISTS:aide_warnings>
)

# Tests the plugin with the Plugin Test Host, together with Sample, if Catch2
# is there.
find_package(Catch2 3 CONFIG QUIET)
if(Catch2_FOUND)
  add_executable(
    aide_demo_sample_companion_plugin_test
    tests/companionplugintest.cpp
    # What aIDE's own tests set for a sanitized build: plugin libraries are
    # never unloaded.
    $<$<TARGET_EXISTS:aide_options>:${CMAKE_CURRENT_LIST_DIR}/../../../tools/sanitizerdefaults.cpp>
  )
  aide_add_plugin_test(
    aide_demo_sample_companion_plugin_test
    PLUGINS aide_demo_sample_plugin aide_demo_sample_companion_plugin
  )
  target_link_libraries(
    aide_demo_sample_companion_plugin_test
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
    NAME "The Sample Companion plugin works with the Plugin Test Host"
    COMMAND aide_demo_sample_companion_plugin_test
  )
endif()
