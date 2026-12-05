find_package(spdlog REQUIRED GLOBAL)
find_package(fmt REQUIRED GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/addlicensedependency.cmake)

set(table_content "")
set(markdown_content "")

add_license_dependency(
  PROJECT
  "abi-compliance-checker"
  PROJECT_URL
  "https://github.com/lvc/abi-compliance-checker"
  VERSION
  "Undefined"
  LICENSE
  "LGPL-2.1"
  LICENSE_URL
  "https://github.com/lvc/abi-compliance-checker/blob/master/LICENSE"
  MARKDOWN_ONLY
)

add_license_dependency(
  PROJECT
  "cmake-abicc"
  PROJECT_URL
  "https://github.com/Oleh-Kravchenko/cmake-abicc"
  VERSION
  "None"
  LICENSE
  "BSD 3-Clause License"
  LICENSE_URL
  "https://github.com/Oleh-Kravchenko/cmake-abicc/blob/master/LICENSE"
  MARKDOWN_ONLY
)

add_license_dependency(
  PROJECT
  "catch2"
  PROJECT_URL
  "https://github.com/catchorg/Catch2/"
  VERSION
  "3.5.2"
  LICENSE
  "Boost Software License 1.0"
  LICENSE_URL
  "https://github.com/catchorg/Catch2/blob/v3.5.2/LICENSE.txt"
)

add_license_dependency(
  PROJECT
  "fmt"
  PROJECT_URL
  "https://github.com/fmtlib/fmt/"
  VERSION
  ${fmt_VERSION}
  LICENSE
  "MIT (custom)"
  LICENSE_URL
  "https://github.com/fmtlib/fmt/blob/${fmt_VERSION}/LICENSE"
)

add_license_dependency(
  PROJECT
  "libyang (parts used for ABI check)"
  PROJECT_URL
  "https://github.com/CESNET/libyang/blob/master/CMakeModules/ABICheck.cmake"
  VERSION
  "None"
  LICENSE
  "BSD 3-Clause License"
  LICENSE_URL
  "https://github.com/CESNET/libyang/blob/master/LICENSE"
  MARKDOWN_ONLY
)

add_license_dependency(
  PROJECT
  "Qt"
  PROJECT_URL
  "https://www.qt.io/"
  VERSION
  "${QT_VERSION}"
  LICENSE
  "(L)GPL"
  LICENSE_URL
  "https://www.qt.io/development/qt-framework/qt-licensing"
)

if(AIDE_ENABLE_TOOL_WINDOWS)
  add_license_dependency(
    PROJECT
    "Qt-Advanced-Docking-System"
    PROJECT_URL
    "https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System"
    VERSION
    "${qtadvanceddocking-qt6_VERSION}"
    LICENSE
    "LGPL-2.1-or-later"
    LICENSE_URL
    "https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/blob/v${qtadvanceddocking-qt6_VERSION}/LICENSE"
  )
endif()

add_license_dependency(
  PROJECT
  "spdlog"
  PROJECT_URL
  "https://github.com/gabime/spdlog/"
  VERSION
  v${spdlog_VERSION}
  LICENSE
  "MIT"
  LICENSE_URL
  "https://github.com/gabime/spdlog/blob/v${spdlog_VERSION}/LICENSE"
)

string(LENGTH ${markdown_content} markdown_length)
math(EXPR markdown_substring "${markdown_length} - 2")
string(SUBSTRING ${markdown_content} 0 ${markdown_substring} markdown_content)

configure_file(licenses.hml.in licenses.html @ONLY)
set_property(
  GLOBAL
  PROPERTY AIDE_DEVEL_LICENSE_FILE "${CMAKE_CURRENT_BINARY_DIR}/licenses.html"
)

if(AIDE_CHECK_LICENSES_AVAILABILITY)
  configure_file(
    licenses.md.in
    ${CMAKE_CURRENT_LIST_DIR}/../../3rd-party-licenses.md
    @ONLY
  )
endif()
