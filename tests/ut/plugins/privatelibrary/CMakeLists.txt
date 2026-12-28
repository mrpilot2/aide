# A plugin that brings a shared library of its own. The tests use it as
# aide_install_plugin() installs it. Added with EXCLUDE_FROM_ALL, so installing
# aIDE doesn't install it.
add_library(aide_test_private_library SHARED privatelibrary.cpp)
# Not next to the test binaries, where the system would find it without the
# plugin's folder. The generator expression keeps multi-config generators from
# appending a folder per configuration.
set_target_properties(
  aide_test_private_library
  PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_CURRENT_BINARY_DIR}/private>"
    RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_CURRENT_BINARY_DIR}/private>"
)
target_link_libraries(
  aide_test_private_library
  PUBLIC Qt::Core
  PRIVATE aide_options aide_warnings aide_coverage
)

aide_add_plugin(
  aide_test_plugin_privatelibrary
  SDK AideTest::aide_test_plugin_sdk
  DESCRIPTOR plugin.json
  CLASS aide::test::PrivateLibraryPlugin
  HEADER privatelibraryplugin.hpp
  SOURCES privatelibraryplugin.cpp
)
target_include_directories(
  aide_test_plugin_privatelibrary
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(
  aide_test_plugin_privatelibrary
  PRIVATE aide_test_private_library aide_options aide_warnings aide_coverage
)

aide_install_plugin(
  aide_test_plugin_privatelibrary
  DESTINATION plugins
  LIBRARIES aide_test_private_library
)
