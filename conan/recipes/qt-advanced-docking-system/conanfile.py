# Qt-Advanced-Docking-System (ADS) built against the system Qt.
#
# Based on the ConanCenter recipe qt-advanced-docking-system/5.1.1
# (https://github.com/conan-io/conan-center-index, recipes/qt-advanced-docking-system/all,
# MIT licensed). aIDE changes:
#   - No `qt` requirement: ConanCenter's validate() reads self.dependencies["qt"],
#     which fails with a [platform_requires] Qt, and a regular requirement would
#     build a second Qt. ADS's own CMake finds the system Qt instead, through the
#     environment of the `conan install` (CMAKE_PREFIX_PATH, Qt6_DIR, or Qt on
#     PATH); aIDE's conan_provider.cmake forwards the CMake values.
#   - No `cmake` tool requirement: only needed for Conan's Qt tools directory.
#   - No Qt private-targets patch: that patch adapts ADS to Conan's Qt targets;
#     a regular Qt install provides Qt6::GuiPrivate itself.
#   - Qt 6 only, and `xcb` declared as a system library (it reached ConanCenter's
#     package through Conan's Qt).
#
# The binary does not encode the Qt version in its package id. Qt keeps binary
# compatibility within Qt 6 only forwards, so after switching to an older Qt,
# remove the package: conan remove "qt-advanced-docking-system/*@aide/system-qt"
import os

from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import copy, get, rmdir

required_conan_version = ">=2.4"


class QtADSSystemQt(ConanFile):
    name = "qt-advanced-docking-system"
    description = (
        "Qt Advanced Docking System lets you create customizable layouts "
        "using a full featured window docking system similar to what is found "
        "in many popular integrated development environments (IDEs) such as "
        "Visual Studio. Built against the system Qt 6."
    )
    license = "LGPL-2.1-or-later"
    url = "https://github.com/mrpilot2/aide"
    homepage = "https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System"
    topics = ("qt", "gui")

    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {
        "shared": [True, False],
        "fPIC": [True, False],
    }
    default_options = {
        "shared": True,
        "fPIC": True,
    }
    implements = ["auto_shared_fpic"]

    _base_name = "qtadvanceddocking-qt6"

    def layout(self):
        cmake_layout(self, src_folder="src")

    def validate(self):
        check_min_cppstd(self, 17)

    def source(self):
        get(self, **self.conan_data["sources"][self.version], strip_root=True)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["BUILD_EXAMPLES"] = "OFF"
        tc.cache_variables["BUILD_STATIC"] = not self.options.shared
        tc.cache_variables["QT_VERSION_MAJOR"] = "6"
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()
        copy(self, "LICENSE", self.source_folder, os.path.join(self.package_folder, "licenses"))
        copy(self, "gnu-lgpl-v2.1.md", self.source_folder, os.path.join(self.package_folder, "licenses"))
        rmdir(self, os.path.join(self.package_folder, "license"))
        rmdir(self, os.path.join(self.package_folder, "share"))
        rmdir(self, os.path.join(self.package_folder, "lib", "cmake"))

    def package_info(self):
        self.cpp_info.includedirs.append(os.path.join("include", self._base_name))
        debug_suffix = "d" if self.settings.build_type == "Debug" else ""
        static_suffix = "" if self.options.shared else "_static"
        self.cpp_info.libs = [f"{self._base_name}{static_suffix}{debug_suffix}"]

        self.cpp_info.set_property("cmake_file_name", self._base_name)
        self.cpp_info.set_property("cmake_target_name", f"ads::{self._base_name}")

        if self.settings.os in ["Linux", "FreeBSD"]:
            # ads_globals.h includes <xcb/xcb.h>; upstream links xcb PUBLIC.
            self.cpp_info.system_libs = ["xcb"]

        if not self.options.shared:
            self.cpp_info.defines.append("ADS_STATIC")
