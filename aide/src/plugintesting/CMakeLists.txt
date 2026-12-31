# The Plugin Test Host, for tests of real Plugins: see plugintesthost.hpp and
# aide_add_plugin_test().
add_library(AidePluginTesting)
add_library(Aide::AidePluginTesting ALIAS AidePluginTesting)

aide_generate_export_header(
  AidePluginTesting
  BASE_NAME AidePluginTesting
  HEADER aide/aideplugintesting_export.h
)

target_sources(AidePluginTesting PRIVATE plugintesthost.cpp)

target_sources(
  AidePluginTesting
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/../include
      FILES ${CMAKE_CURRENT_SOURCE_DIR}/../include/aide/plugintesthost.hpp
)

target_link_libraries(
  AidePluginTesting
  PUBLIC Aide::AideApplication Aide::AideCore Qt::Core
  # An installed Aide::AideGui hands its ADS to the test, whose RUNPATH then
  # finds it; a RUNPATH doesn't cover the libraries libAideGui needs.
  INTERFACE $<LINK_ONLY:Aide::AideGui>
  PRIVATE
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_coverage>:aide_coverage>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_options>:aide_options>>
    $<BUILD_LOCAL_INTERFACE:$<$<TARGET_EXISTS:aide_warnings>:aide_warnings>>
)
