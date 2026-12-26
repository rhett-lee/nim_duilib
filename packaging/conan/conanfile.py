# nim-duilib 的 Conan 2 recipe（草稿，尚未提交 ConanCenter）
#
# 状态与已知差距见 docs/misc/Package-Manager-Recipes.md。
# 与 vcpkg port 相同，Skia 必须由调用方预置（nim_duilib 会直接编译 Skia
# 源码树里的 tools/window/*.cpp，并从 <skia>/out/<变体>/ 链接静态库）：
#   NIM_DUILIB_SKIA_ROOT     Skia 源码树根目录
#   NIM_DUILIB_SKIA_VARIANT  Skia 变体目录名（<skia>/out/ 下的子目录名）

import os

from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import copy, get

required_conan_version = ">=2.0"


class NIMDuilibConan(ConanFile):
    name = "nim-duilib"
    version = "1.0.2026.1225"
    description = ("Cross-platform C++20 desktop UI library evolved from duilib: "
                   "XML layouts, Skia rendering, DPI awareness")
    license = "MIT"
    url = "https://github.com/rhett-lee/nim_duilib"
    homepage = "https://rhett-lee.github.io/"
    topics = ("ui", "gui", "duilib", "skia", "xml", "desktop", "cross-platform", "cpp20")
    package_type = "static-library"
    settings = "os", "arch", "compiler", "build_type"
    options = {
        "sdl3": [True, False],
    }
    default_options = {
        "sdl3": False,
    }

    def export_sources(self):
        # 供 conan create 在本地源码目录（导出态）构建时使用；远程构建走 source()
        copy(self, "CMakeLists.txt", self.recipe_folder, self.export_sources_folder)
        copy(self, "cmake/*", self.recipe_folder, self.export_sources_folder)
        copy(self, "duilib/*", self.recipe_folder, self.export_sources_folder)
        copy(self, "packaging/*", self.recipe_folder, self.export_sources_folder)
        copy(self, "msvc/*", self.recipe_folder, self.export_sources_folder)
        copy(self, "licenses/*", self.recipe_folder, self.export_sources_folder)

    def source(self):
        get(self, f"https://github.com/rhett-lee/nim_duilib/archive/refs/tags/"
                 f"v{self.version}.tar.gz",
            destination=self.source_folder, strip_root=True)

    @property
    def _skia_root(self):
        return os.environ.get("NIM_DUILIB_SKIA_ROOT", "")

    @property
    def _skia_variant(self):
        return os.environ.get("NIM_DUILIB_SKIA_VARIANT", "")

    def validate(self):
        if self.settings.os not in ("Windows", "Linux", "Macos"):
            raise ConanInvalidConfiguration(
                f"{self.ref} 暂不支持 {self.settings.os}（上游支持 FreeBSD，但 Conan 侧未验证）")
        if not self._skia_root or not os.path.isfile(
                os.path.join(self._skia_root, "include", "core", "SkSurface.h")):
            raise ConanInvalidConfiguration(
                "请先设置 NIM_DUILIB_SKIA_ROOT 指向 Skia 源码树（含 include/core/SkSurface.h）")
        if not self._skia_variant or not os.path.isdir(
                os.path.join(self._skia_root, "out", self._skia_variant)):
            raise ConanInvalidConfiguration(
                "请先设置 NIM_DUILIB_SKIA_VARIANT 为 <skia>/out/ 下已构建的变体目录名")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["DUILIB_DEPS_MODE"] = "off"
        tc.cache_variables["DUILIB_PREFLIGHT"] = "OFF"
        tc.cache_variables["DUILIB_BUILD_TESTS"] = "OFF"
        tc.cache_variables["DUILIB_BUILD_EXAMPLES"] = "OFF"
        tc.cache_variables["DUILIB_ENABLE_CEF"] = "OFF"
        # 非 Windows 平台的 SDL 被上游强制开启（cmake/duilib_root_options.cmake）
        sdl = self.options.sdl3 or self.settings.os != "Windows"
        tc.cache_variables["DUILIB_ENABLE_SDL"] = "ON" if sdl else "OFF"
        tc.cache_variables["DUILIB_SKIA_ROOT"] = self._skia_root
        tc.cache_variables["DUILIB_SKIA_LIB_SUBPATH"] = self._skia_variant
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def _lib_dir(self):
        # 库产物固定落在 <源码根>/lib/<arch>/<Config>（见 cmake/duilib_lib_output.cmake）
        arch = {"x86_64": "x64", "x86": "x86", "armv8": "arm64"}.get(
            str(self.settings.arch), str(self.settings.arch))
        return os.path.join(self.source_folder, "lib", arch, str(self.settings.build_type))

    def package(self):
        copy(self, "LICENSE", self.source_folder, os.path.join(self.package_folder, "licenses"))
        copy(self, "THIRD-PARTY-NOTICES*", self.source_folder,
             os.path.join(self.package_folder, "licenses"))
        # 与 SDK 包一致：只转发 include/duilib/ 下的公共头文件，
        # third_party（除 Windows 的 WebView2）与 RenderSkia 不对外暴露，
        # 完整清单以 build/pack.py 的 collect_headers() 为准。
        copy(self, "*.h", os.path.join(self.source_folder, "duilib"),
             os.path.join(self.package_folder, "include", "duilib"), keep_path=True,
             excludes=["third_party/*", "RenderSkia/*"])

        lib_dir = self._lib_dir()
        copy(self, "*.a", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.lib", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.dylib", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.so*", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.dll", lib_dir, os.path.join(self.package_folder, "bin"), keep_path=False)

        # 运行期资源：GlobalManager::Startup 依赖 resources/themes/default/global.xml
        copy(self, "*", os.path.join(self.source_folder, "bin", "resources"),
             os.path.join(self.package_folder, "bin", "resources"), keep_path=True)

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "nim_duilib")
        self.cpp_info.set_property("cmake_target_name", "nim_duilib::duilib")
        self.cpp_info.set_property("pkg_config_name", "nim_duilib")
        self.cpp_info.includedirs = ["include"]

        self.cpp_info.libs = ["duilib", "duilib-cximage", "duilib-webp", "duilib-png", "duilib-zlib",
                              "svg", "skshaper", "skottie", "sksg", "jsonreader",
                              "bentleyottmann", "expat", "skcms", "skresources"]
        if self.options.sdl3:
            self.cpp_info.libs.append("SDL3")
        # GNU ld 对静态库只做单遍扫描，libskia 必须排在其余 Skia 库之后
        self.cpp_info.libs.append("skia")

        self.cpp_info.defines = [
            "DUILIB_SDL=%d" % (1 if self.options.sdl3 or self.settings.os != "Windows" else 0),
            "DUILIB_CEF=0",
            "DUILIB_WEBVIEW2=0",
            "DUILIB_JPEG_TURBO=0",
            "DUILIB_LIB_PAG=0",
        ]
        if self.settings.os == "Windows":
            self.cpp_info.defines += ["UNICODE", "_UNICODE"]
            self.cpp_info.system_libs = ["Comctl32", "Imm32", "Opengl32", "User32", "shlwapi"]
        elif self.settings.os == "Linux":
            self.cpp_info.system_libs = ["pthread", "dl", "X11", "freetype", "fontconfig"]
        elif self.settings.os == "Macos":
            self.cpp_info.frameworks = ["AppKit", "Foundation", "Metal", "Cocoa",
                                        "CoreFoundation", "CoreText", "CoreGraphics", "Accelerate"]
