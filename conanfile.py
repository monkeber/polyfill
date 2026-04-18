from conan import ConanFile
from conan.tools.cmake import cmake_layout


class Polyfill(ConanFile):
    name = "polyfill"
    description = "A simple program to fill the polygons on a prepared image with the most common color in that polygon"
    version = "1.0.0"

    # We use a cmake-driven approach (so that cmake is calling the conan and not vice versa,
    # so we only need CMakeDeps, see discussion: https://github.com/conan-io/conan/issues/17361)
    generators = "CMakeDeps"
    settings = "os", "compiler", "build_type", "arch"
    build_policy = "missing"

    def configure(self):
        self.options["opencv"].nonfree = False
        self.options["opencv"].with_ffmpeg = False

    def requirements(self):
        self.requires("opencv/4.13.0")

    def layout(self):
        cmake_layout(self)
