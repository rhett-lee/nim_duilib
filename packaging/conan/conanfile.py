# nim-duilib 的 Conan 2 recipe（草稿，尚未提交 ConanCenter）
#
# 状态与已知差距见 docs/misc/Package-Manager-Recipes.md。
# 与 vcpkg port 相同，Skia 必须由调用方预置（nim_duilib 会直接编译 Skia
# 源码树里的 tools/window/*.cpp，并从 <skia>/out/<变体>/ 链接静态库）：
#   NIM_DUILIB_SKIA_ROOT     Skia 源码树根目录
#   NIM_DUILIB_SKIA_VARIANT  Skia 变体目录名（<skia>/out 下的子目录名）
#
# 打包方式与 vcpkg port 有一处差异：这里手工收集产物，而不是走上游
# DUILIB_INSTALL + cmake.install()。原因是上游 install 规则目前明确不支持
# 多配置生成器（cmake/duilib_install.cmake 的 D-1），而 Conan 在 Windows 上
# 默认用 Visual Studio 多配置生成器。头文件挑选改为读取 cmake/sdk_headers.json
# （与 pack.py、install 规则同一数据源），避免两套清单漂移。

import json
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

    @property
    def _repo_root(self):
        # recipe 位于 packaging/conan/，源码树在仓库根
        return os.path.normpath(os.path.join(self.recipe_folder, "..", ".."))

    def export_sources(self):
        # 本地 conan create 用：把当前工作区的源码树带进导出态，
        # 这样验证的是工作区代码而不是已发布的 tag（tag 可能落后于开发分支）。
        root = self._repo_root
        copy(self, "CMakeLists.txt", root, self.export_sources_folder)
        for pattern in ("cmake/*", "duilib/*", "msvc/*", "licenses/*",
                        "bin/resources/*", "packaging/*"):
            copy(self, pattern, root, self.export_sources_folder)

    def source(self):
        if os.path.isfile(os.path.join(self.source_folder, "CMakeLists.txt")):
            # 源码已由 export_sources 提供，无需下载 tag
            self.output.info("使用导出态源码树，跳过 tag 下载")
            return
        get(self, f"https://github.com/rhett-lee/nim_duilib/archive/refs/tags/"
                 f"v{self.version}.tar.gz",
            destination=self.source_folder, strip_root=True)

    @property
    def _skia_root(self):
        return os.environ.get("NIM_DUILIB_SKIA_ROOT", "")

    @property
    def _skia_variant(self):
        return os.environ.get("NIM_DUILIB_SKIA_VARIANT", "")

    @property
    def _with_sdl(self):
        # 非 Windows 平台的 SDL 被上游强制开启（cmake/duilib_root_options.cmake）
        return bool(self.options.sdl3) or str(self.settings.os) != "Windows"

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
        tc.cache_variables["DUILIB_ENABLE_SDL"] = "ON" if self._with_sdl else "OFF"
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

    def _sdk_headers(self):
        """按 cmake/sdk_headers.json 挑选对外头文件。

        该清单是唯一数据源（build/pack.py 与 cmake/duilib_install.cmake 都读它），
        这里按同一套规则过滤，保证 Conan 包与 SDK/安装树的头文件集合一致。
        """
        manifest_path = os.path.join(self.source_folder, "cmake", "sdk_headers.json")
        with open(manifest_path, "r", encoding="utf-8") as handle:
            manifest = json.load(handle)

        is_windows = str(self.settings.os) == "Windows"
        skip_files = set(manifest.get("internalHeaderFiles", []))
        skip_files |= set(manifest.get("imageDecoderHeaderFiles", []))
        skip_dirs = list(manifest.get("excludeDirs", []))
        if is_windows and not self._with_sdl:
            skip_files |= set(manifest.get("windowsNoSdlHeaderFiles", []))
        if not is_windows:
            skip_files |= set(manifest.get("nonWindowsHeaderFiles", []))
            skip_dirs += manifest.get("nonWindowsHeaderDirs", [])
        # CEF 恒关（DUILIB_ENABLE_CEF=OFF）
        skip_files |= set(manifest.get("noCefHeaderFiles", []))
        skip_dirs += manifest.get("noCefHeaderDirs", [])
        skip_dirs = {d.strip("/") for d in skip_dirs}

        extensions = tuple("." + ext for ext in manifest.get("headerExtensions", ["h"]))
        source_root = os.path.join(self.source_folder, "duilib")
        for current, dirs, files in os.walk(source_root):
            rel_dir = os.path.relpath(current, source_root).replace("\\", "/")
            if rel_dir == ".":
                rel_dir = ""
            if rel_dir and any(rel_dir == d or rel_dir.startswith(d + "/") for d in skip_dirs):
                dirs[:] = []
                continue
            for name in sorted(files):
                if not name.endswith(extensions):
                    continue
                rel_file = f"{rel_dir}/{name}" if rel_dir else name
                if rel_file in skip_files:
                    continue
                yield rel_file

    def package(self):
        copy(self, "LICENSE", self.source_folder, os.path.join(self.package_folder, "licenses"))
        copy(self, "THIRD-PARTY-NOTICES*", self.source_folder,
             os.path.join(self.package_folder, "licenses"))

        # 对外头文件：清单驱动，避免与 SDK/安装树的裁剪规则漂移
        include_dir = os.path.join(self.package_folder, "include")
        for rel_file in self._sdk_headers():
            copy(self, rel_file, os.path.join(self.source_folder, "duilib"),
                 os.path.join(include_dir, "duilib"))

        # WebView2（仅 Windows）：头 + loader 库 + 运行期 DLL，
        # 与 cmake/duilib_install.cmake 的落位一致
        if str(self.settings.os) == "Windows":
            wv2_root = os.path.join(self.source_folder, "duilib", "third_party",
                                    "Microsoft.Web.WebView2", "build", "native")
            copy(self, "include/*", wv2_root,
                 os.path.join(include_dir, "duilib", "third_party",
                              "Microsoft.Web.WebView2", "build", "native"))
            copy(self, "**/*WebView2Loader*.lib", wv2_root,
                 os.path.join(self.package_folder, "lib"), keep_path=False)
            copy(self, "**/*WebView2Loader*.dll", wv2_root,
                 os.path.join(self.package_folder, "bin"), keep_path=False)

        lib_dir = self._lib_dir()
        copy(self, "*.a", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.lib", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.dylib", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.so*", lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.dll", lib_dir, os.path.join(self.package_folder, "bin"), keep_path=False)

        # Skia 静态库不在 duilib 的库输出目录里（它们来自预编译变体目录），
        # 与 build/pack.py 的 --skia-lib-dir 取法一致。
        skia_lib_dir = os.path.join(self._skia_root, "out", self._skia_variant)
        copy(self, "*.lib", skia_lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)
        copy(self, "*.a", skia_lib_dir, os.path.join(self.package_folder, "lib"), keep_path=False)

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
        if self._with_sdl:
            self.cpp_info.libs.append("SDL3")
        # GNU ld 对静态库只做单遍扫描，libskia 必须排在其余 Skia 库之后
        self.cpp_info.libs.append("skia")
        if str(self.settings.os) == "Windows":
            # WebView2 默认启用，duilib 内部引用的是静态 loader
            self.cpp_info.libs.append("WebView2LoaderStatic")

        self.cpp_info.defines = [
            "DUILIB_SDL=%d" % (1 if self._with_sdl else 0),
            "DUILIB_CEF=0",
            # Windows 上 duilib 默认启用 WebView2（DUILIB_WEBVIEW2 默认 ON），
            # 消费端宏必须跟着走，否则类布局与库内实现不一致。
            "DUILIB_WEBVIEW2=%d" % (1 if str(self.settings.os) == "Windows" else 0),
            "DUILIB_JPEG_TURBO=0",
            "DUILIB_LIB_PAG=0",
        ]
        if self.settings.os == "Windows":
            self.cpp_info.defines += ["UNICODE", "_UNICODE"]
            # 与 packaging/cmake/nim_duilibConfig.cmake 的 Windows 链接需求一致
            self.cpp_info.system_libs = ["Comctl32", "Imm32", "Opengl32", "User32", "shlwapi",
                                         "WinInet"]
            if self._with_sdl:
                # SDL3 静态库在 Windows 上还引用 hid/mincore/dinput8 中的符号
                self.cpp_info.system_libs += ["Version", "Winmm", "Setupapi", "Hid",
                                              "Mincore", "Dinput8"]
        elif self.settings.os == "Linux":
            self.cpp_info.system_libs = ["pthread", "dl", "X11", "freetype", "fontconfig"]
        elif self.settings.os == "Macos":
            self.cpp_info.frameworks = ["AppKit", "Foundation", "Metal", "Cocoa",
                                        "CoreFoundation", "CoreText", "CoreGraphics", "Accelerate"]

        if str(self.settings.compiler) == "msvc":
            # 头文件含 UTF-8 中文注释，与 VS 属性表、SDK 配置脚本保持一致
            self.cpp_info.cxxflags = ["/utf-8"]
