// The compiler and standard library settings that change the layout of the
// types aIDE and its plugins share. Compiled by aide_record_build_values() to
// find out those of aIDE, and by aIDE and every plugin to check that they are
// compiled with the same.
#ifndef AIDE_BUILD_SETTINGS_HPP
#define AIDE_BUILD_SETTINGS_HPP

#include <string>

#include <string_view>

// Macros, because the texts are pasted together by the preprocessor: only then
// are they one piece in the program aide_record_build_values() reads them from.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define AIDE_BUILD_SETTING_TEXT_(value) #value
#define AIDE_BUILD_SETTING_TEXT(value)  AIDE_BUILD_SETTING_TEXT_(value)

#ifdef _MSC_VER
#define AIDE_BUILD_SETTING_ABI "msvc"
#else
#define AIDE_BUILD_SETTING_ABI "itanium"
#endif

#ifdef _LIBCPP_VERSION
#define AIDE_BUILD_SETTINGS_OF_LIBRARY                                         \
    "standardLibrary=libc++|"                                                  \
    "_LIBCPP_ABI_VERSION=" AIDE_BUILD_SETTING_TEXT(_LIBCPP_ABI_VERSION) "|"
#elif defined(__GLIBCXX__)
#ifdef _GLIBCXX_DEBUG
#define AIDE_BUILD_SETTING_GLIBCXX_DEBUG "1"
#else
#define AIDE_BUILD_SETTING_GLIBCXX_DEBUG "0"
#endif
#define AIDE_BUILD_SETTING_CXX11_ABI                                           \
    AIDE_BUILD_SETTING_TEXT(_GLIBCXX_USE_CXX11_ABI)
#define AIDE_BUILD_SETTINGS_OF_LIBRARY                                         \
    "standardLibrary=libstdc++|"                                               \
    "_GLIBCXX_USE_CXX11_ABI=" AIDE_BUILD_SETTING_CXX11_ABI                     \
    "|"                                                                        \
    "_GLIBCXX_DEBUG=" AIDE_BUILD_SETTING_GLIBCXX_DEBUG "|"
#elif defined(_MSC_VER)
#define AIDE_BUILD_SETTINGS_OF_LIBRARY "standardLibrary=msvc|"
#else
#define AIDE_BUILD_SETTINGS_OF_LIBRARY "standardLibrary=unknown|"
#endif

#ifdef _MSC_VER
#ifdef _DLL
#define AIDE_BUILD_SETTING_RUNTIME "MD"
#else
#define AIDE_BUILD_SETTING_RUNTIME "MT"
#endif
#ifdef _DEBUG
#define AIDE_BUILD_SETTING_RUNTIME_DEBUG "d"
#else
#define AIDE_BUILD_SETTING_RUNTIME_DEBUG ""
#endif
#define AIDE_BUILD_SETTINGS_OF_RUNTIME                                         \
    "msvcRuntime=" AIDE_BUILD_SETTING_RUNTIME AIDE_BUILD_SETTING_RUNTIME_DEBUG \
    "|"                                                                        \
    "_ITERATOR_DEBUG_LEVEL=" AIDE_BUILD_SETTING_TEXT(                          \
        _ITERATOR_DEBUG_LEVEL) "|"
#else
#define AIDE_BUILD_SETTINGS_OF_RUNTIME ""
#endif

// "|<name>=<value>|<name>=<value>|...|"
#define AIDE_BUILD_SETTINGS                                                    \
    "|abi=" AIDE_BUILD_SETTING_ABI                                             \
    "|" AIDE_BUILD_SETTINGS_OF_LIBRARY AIDE_BUILD_SETTINGS_OF_RUNTIME
// NOLINTEND(cppcoreguidelines-macro-usage)

namespace aide::build_settings
{
    /// Whether this file is compiled with a setting, given as
    /// "|<name>=<value>|".
    consteval bool contain(std::string_view setting)
    {
        return std::string_view{AIDE_BUILD_SETTINGS}.find(setting) !=
               std::string_view::npos;
    }
} // namespace aide::build_settings

#endif // AIDE_BUILD_SETTINGS_HPP
