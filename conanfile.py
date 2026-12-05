from conan import ConanFile
from conan.tools.cmake import cmake_layout


class AideConan(ConanFile):
    # No name/version on purpose: conan_provider.cmake watches the file named by
    # the root node's label for reconfiguration, which must stay "conanfile.py".
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"

    def requirements(self):
        self.requires("fmt/12.1.0")
        self.requires("spdlog/1.17.0")
        self.requires("catch2/3.7.1")

    def layout(self):
        cmake_layout(self)
