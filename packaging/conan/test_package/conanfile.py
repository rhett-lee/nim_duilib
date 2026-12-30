import os

from conan import ConanFile
from conan.tools.build import can_run
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout


class NIMDuilibTestPackage(ConanFile):
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeDeps"

    def requirements(self):
        self.requires(self.tested_reference_str)

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        # 运行期资源随包放在 bin/resources，直接把包内路径告诉 CMake，
        # 用例在构建后复制到可执行文件旁边。
        resources = os.path.join(self.dependencies["nim-duilib"].package_folder,
                                 "bin", "resources")
        tc.cache_variables["NIM_DUILIB_RESOURCES_DIR"] = resources
        # Windows 包随包提供动态 loader：构建后复制到可执行文件同级，验证运行期
        # 依赖完整（CMake 构建的 duilib 通过 LoadLibrary 加载该 DLL）。
        loader = os.path.join(self.dependencies["nim-duilib"].package_folder,
                              "bin", "WebView2Loader.dll")
        tc.cache_variables["NIM_DUILIB_WEBVIEW2_LOADER"] = loader
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def test(self):
        if can_run(self):
            command = os.path.join(self.cpp.build.bindirs[0], "test_package")
            self.run(command, env="conanrun")
