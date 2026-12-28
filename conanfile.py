from conan import ConanFile
from conan.tools.cmake import cmake_layout

# Local recipe in conan/recipes/qt-advanced-docking-system, exported by
# conan_provider.cmake under this user/channel so it never collides with the
# ConanCenter package of the same name and version.
ADS_REFERENCE = "qt-advanced-docking-system/5.1.1@aide/system-qt"

# Local recipe in conan/recipes/sentry-crashpad, exported the same way.
CRASHPAD_REFERENCE = "sentry-crashpad/0.17.8@aide/stacktrace"


class AideConan(ConanFile):
    # No name/version on purpose: conan_provider.cmake watches the file named by
    # the root node's label for reconfiguration, which must stay "conanfile.py".
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"

    # tool_windows: the Tool Windows build component (CMake option
    # AIDE_ENABLE_TOOL_WINDOWS, which conan_provider.cmake forwards here).
    # crash_handler: the crash handler build component (CMake option
    # AIDE_ENABLE_CRASH_HANDLER), forwarded the same way.
    options = {"tool_windows": [True, False], "crash_handler": [True, False]}
    default_options = {
        "tool_windows": False,
        "crash_handler": False,
        # ADS is LGPL-2.1: link it dynamically (ADR 0003). A static ADS is
        # refused by the CMake build unless AIDE_ALLOW_STATIC_ADS is set.
        "qt-advanced-docking-system/*:shared": True,
    }

    def requirements(self):
        self.requires("fmt/12.1.0")
        self.requires("spdlog/1.17.0")
        self.requires("catch2/3.7.1")
        if self.options.tool_windows:
            self.requires(ADS_REFERENCE)
        if self.options.crash_handler:
            self.requires(CRASHPAD_REFERENCE)

    def layout(self):
        cmake_layout(self)
