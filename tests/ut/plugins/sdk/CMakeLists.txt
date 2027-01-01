# The Plugin SDK of the imaginary application the test plugins are built for.
# Added with EXCLUDE_FROM_ALL, so installing aIDE doesn't install it.
cmake_minimum_required(VERSION 3.26)

project(aide_test_plugin_sdk LANGUAGES CXX VERSION 1.2.3)

# The Service library links Qt Network, which aIDE's package doesn't find: find
# it here, and list it in DEPENDENCIES for the package.
find_package(Qt6 REQUIRED COMPONENTS Network)

# A shared library that belongs to the application's Services.
add_library(aide_test_service SHARED src/greeting.cpp)
add_library(AideTest::aide_test_service ALIAS aide_test_service)
target_sources(
  aide_test_service
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS include
      FILES include/aidetest/greeting.hpp include/aidetest/newsservice.hpp
)
set_target_properties(
  aide_test_service
  PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON AUTOMOC ON
)
target_compile_definitions(aide_test_service PRIVATE AIDE_TEST_SERVICE_LIBRARY)
target_link_libraries(
  aide_test_service
  PUBLIC Qt::Core Qt::Network Aide::AideCore
  PRIVATE
    $<BUILD_LOCAL_INTERFACE:aide_options>
    $<BUILD_LOCAL_INTERFACE:aide_warnings>
    $<BUILD_LOCAL_INTERFACE:aide_coverage>
)

aide_add_plugin_sdk(
  aide_test_plugin_sdk
  NAMESPACE AideTest::
  PACKAGE AideTestPluginSdk
  APPLICATION_ID org.aide.test-application
  HEADERS
    BASE_DIRS include
    FILES include/aidetest/greetingservice.hpp
  LIBRARIES AideTest::aide_test_service
  DEPENDENCIES "Qt6 COMPONENTS Network"
)
