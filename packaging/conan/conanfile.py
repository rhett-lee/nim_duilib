# nim-duilib 的 Conan 2 recipe（草稿，尚未提交 ConanCenter）
#
# 状态与已知差距见 docs/misc/Package-Manager-Recipes.md。
# 与 vcpkg port 相同，Skia 必须由调用方预置（nim_duilib 会直接编译 Skia
# 源码树里的 tools/window/*.cpp，并从 <skia>/out/<变体>/ 链接静态库）：
#   NIM_DUILIB_SKIA_ROOT     Skia 源码树根目录
#   NIM_DUILIB_SKIA_VARIANT  Skia 变体目录名（<skia>/out 下的子目录名）
#
# SDL3 在所有非 Windows 平台被上游强制开启（cmake/duilib_root_options.cmake），
# Windows 上由 options.sdl3 控制。开启时还要给出 SDL3 安装前缀（上游只认
# DUILIB_SDL_ROOT，不用 find_package）：
#   NIM_DUILIB_SDL_ROOT      SDL3 安装前缀（含 include/SDL3/SDL.h 与库：
#                            静态 libSDL3.a，或非 Windows 默认的共享 libSDL3.so）
# 上游 install 规则会把该前缀下的 SDL3 头文件与库装进本包，下游直接可用。
#
# 打包方式与 vcpkg port 相同：DUILIB_INSTALL=ON + cmake --install。产物布局
# （include/、lib/、bin/、share/nim_duilib）由 cmake/duilib_install.cmake 单点
# 维护，头文件裁剪与 Skia/SDL3/WebView2 落位不再在 recipe 里复制一份。
# Packaging goes through the upstream install rules, so the vcpkg port, the
# install tree and this Conan package share exactly one set of placement rules.
#
# 上游 install 规则明确拒绝多配置生成器（cmake/duilib_install.cmake 的 D-1：
# Skia/SDL3 路径是生成器表达式，install 阶段取不到稳定路径），而 Conan 在
# Windows 上默认用 Visual Studio 多配置生成器。因此这里固定单配置生成器 Ninja
# （与仓库 CMakePresets.json 的默认生成器一致），要求 ninja 在 PATH 中：
# pip install ninja，或把 Visual Studio 自带的 ninja.exe 目录加入 PATH。
# The upstream install rules reject multi-config generators, hence Ninja here.

import os
import shutil

from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import copy, get

required_conan_version = ">=2.0"


class NIMDuilibConan(ConanFile):
    name = "nim-duilib"
    version = "1.0.2026.1230"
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
                        "bin/resources/*", "packaging/*", "build/skia_patch/*"):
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
    def _sdl_root(self):
        return os.environ.get("NIM_DUILIB_SDL_ROOT", "")

    @property
    def _with_sdl(self):
        # 非 Windows 平台的 SDL 被上游强制开启（cmake/duilib_root_options.cmake）
        return bool(self.options.sdl3) or str(self.settings.os) != "Windows"

    @property
    def _explicit_deps(self):
        """用户显式给全了依赖前缀：直接用，不触发依赖自动准备。"""
        if not (self._skia_root and self._skia_variant):
            return False
        return bool(self._sdl_root) or not self._with_sdl

    @property
    def _deps_root(self):
        """依赖根：Skia 源码树与 SDL3 前缀都放在这里。

        顺序：NIM_DUILIB_DEPS_ROOT → ~/.nim_duilib/deps（跨多次 conan create
        复用，避免重复构建 Skia）。想复用本地检出里已经准备好的 ../skia 与
        ../SDL3 时，导出 NIM_DUILIB_DEPS_ROOT=$(cd .. && pwd) 即可。
        """
        explicit = os.environ.get("NIM_DUILIB_DEPS_ROOT", "")
        if explicit:
            return explicit
        return os.path.join(os.path.expanduser("~"), ".nim_duilib", "deps")

    def validate(self):
        if self.settings.os not in ("Windows", "Linux", "Macos"):
            raise ConanInvalidConfiguration(
                f"{self.ref} 暂不支持 {self.settings.os}（上游支持 FreeBSD，但 Conan 侧未验证）")
        if not shutil.which("ninja"):
            raise ConanInvalidConfiguration(
                "需要 Ninja：pip install ninja，或把 Visual Studio 自带的 "
                "ninja.exe 所在目录加入 PATH（上游 install 规则不支持多配置生成器）")
        if self._explicit_deps:
            # 显式前缀模式：只校验用户给的那份依赖，缺什么报什么
            if not os.path.isfile(os.path.join(self._skia_root, "include", "core",
                                               "SkSurface.h")):
                raise ConanInvalidConfiguration(
                    "NIM_DUILIB_SKIA_ROOT 下缺少 include/core/SkSurface.h："
                    f"{self._skia_root}")
            if not os.path.isdir(os.path.join(self._skia_root, "out",
                                              self._skia_variant)):
                raise ConanInvalidConfiguration(
                    "NIM_DUILIB_SKIA_VARIANT 指向的变体目录不存在："
                    f"{os.path.join(self._skia_root, 'out', self._skia_variant)}")
            if self._with_sdl and not os.path.isfile(
                    os.path.join(self._sdl_root, "include", "SDL3", "SDL.h")):
                raise ConanInvalidConfiguration(
                    f"NIM_DUILIB_SDL_ROOT 下缺少 include/SDL3/SDL.h：{self._sdl_root}")
        else:
            # 自动模式：一行命令由上游依赖流程准备 Skia 与 SDL3
            self.output.info("未提供完整依赖前缀，将由上游依赖流程自动准备"
                             f"（依赖根：{self._deps_root}）")

    def layout(self):
        # 单配置生成器：cmake_layout 据此不再按多配置划分构建目录
        cmake_layout(self, generator="Ninja")

    def generate(self):
        tc = CMakeToolchain(self, generator="Ninja")
        tc.cache_variables["DUILIB_INSTALL"] = "ON"
        tc.cache_variables["DUILIB_PREFLIGHT"] = "OFF"
        tc.cache_variables["DUILIB_BUILD_TESTS"] = "OFF"
        tc.cache_variables["DUILIB_BUILD_EXAMPLES"] = "OFF"
        tc.cache_variables["DUILIB_ENABLE_CEF"] = "OFF"
        tc.cache_variables["DUILIB_ENABLE_SDL"] = "ON" if self._with_sdl else "OFF"
        if self._explicit_deps:
            # 显式前缀：conan create 之前用户已经准备好了 Skia 与 SDL3
            tc.cache_variables["DUILIB_DEPS_MODE"] = "off"
            tc.cache_variables["DUILIB_SKIA_ROOT"] = self._skia_root
            tc.cache_variables["DUILIB_SKIA_LIB_SUBPATH"] = self._skia_variant
            # 上游只认 SDL_ROOT 前缀（duilib_root_options.cmake），不 find_package；
            # 显式传入后 install 规则会把 SDL3 头与库一并装进本包
            if self._with_sdl and self._sdl_root:
                tc.cache_variables["DUILIB_SDL_ROOT"] = self._sdl_root
        else:
            # 自动模式：交给上游依赖流程准备，用户不需要预先编译任何东西
            tc.cache_variables["DUILIB_DEPS_MODE"] = "prepare"
            tc.cache_variables["DUILIB_DEPS_ROOT"] = self._deps_root
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        if not self._explicit_deps:
            # 自动模式：第一步配置只生成依赖目标（上游 prepare 模式在生成
            # duilib_deps 后即返回），先把 Skia / SDL3 构建就绪，再切回 off
            # 重新配置，才会生成 duilib 目标与安装规则（与 build.py 的
            # deps → build 两步等价，但复用同一个构建树）
            self.output.info("准备依赖（Skia / SDL3）…")
            cmake.build(target="duilib_deps")
            cmake.configure(variables={"DUILIB_DEPS_MODE": "off"})
        cmake.build()
        # Wayland 是 Linux/FreeBSD 上的可选依赖：上游检测到 wayland-client 时会把
        # 点击穿透的实现编进 libduilib.a（wl_* 符号由消费端负责链接）。这里记录
        # 构建机上的检测结果，package() 写进包内标记，package_info() 据此补链。
        self._wayland_client = ""
        cache_path = os.path.join(self.build_folder, "CMakeCache.txt")
        if os.path.isfile(cache_path):
            with open(cache_path, "r", encoding="utf-8", errors="replace") as handle:
                for line in handle:
                    if line.startswith("DUILIB_WAYLAND_LIBRARY:"):
                        self._wayland_client = line.split("=", 1)[-1].strip()
                        if self._wayland_client.endswith("-NOTFOUND"):
                            self._wayland_client = ""
                        break
        cmake.build()

    def package(self):
        # 头文件、库、WebView2、bin/resources、CMake 接入文件全部由上游安装
        # 规则落位（DUILIB_INSTALL=ON），布局与 vcpkg 包、安装树一致。
        cmake = CMake(self)
        cmake.install()

        # 许可证不在安装规则范围内，仍由 recipe 补上
        copy(self, "LICENSE", self.source_folder, os.path.join(self.package_folder, "licenses"))
        copy(self, "THIRD-PARTY-NOTICES*", self.source_folder,
             os.path.join(self.package_folder, "licenses"))

        # 构建机检测到 wayland-client 才留标记：消费端据此补链（与 SDK 的
        # nim_duilibConfig.cmake 用 find_library(wayland-client) 的做法一致）
        if getattr(self, "_wayland_client", ""):
            marker = os.path.join(self.package_folder, "share", "nim_duilib",
                                  "conan_wayland_client.txt")
            os.makedirs(os.path.dirname(marker), exist_ok=True)
            with open(marker, "w", encoding="utf-8") as handle:
                handle.write("wayland-client\n")

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "nim_duilib")
        self.cpp_info.set_property("cmake_target_name", "nim_duilib::duilib")
        # 与安装树/vcpkg 一样，find_package 后自动提供 nim_duilib_copy_runtime()；
        # 该模块在缺少 SDK 全局属性时会按自身位置定位包根（见 nim_duilibHelpers.cmake）。
        self.cpp_info.set_property("cmake_build_modules",
                                   ["share/nim_duilib/nim_duilibHelpers.cmake"])
        self.cpp_info.set_property("pkg_config_name", "nim_duilib")
        self.cpp_info.includedirs = ["include"]

        self.cpp_info.libs = ["duilib", "duilib-cximage", "duilib-webp", "duilib-png", "duilib-zlib",
                              "svg", "skshaper", "skottie", "sksg", "jsonreader",
                              "bentleyottmann", "expat", "skcms", "skresources"]
        if self._with_sdl:
            # Windows 静态包的安装规则复制的是 SDL3-static.lib（SDL3.lib 仅 DLL 模式）
            self.cpp_info.libs.append(
                "SDL3-static" if str(self.settings.os) == "Windows" else "SDL3")
        # GNU ld 对静态库只做单遍扫描，libskia 必须排在其余 Skia 库之后
        self.cpp_info.libs.append("skia")
        if str(self.settings.os) == "Windows":
            # WebView2 默认启用。CMake 构建的 duilib 使用动态 loader
            # （运行期由 LoadLibrary 加载 WebView2Loader.dll），静态 loader 库
            # 随包提供，与 SDK 包的链接列表保持一致。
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
            # 构建机有 wayland-client 时，libduilib.a 里编进了 wl_* 的直接引用
            # （与 SDK 的 nim_duilibConfig.cmake 一致，只在标记存在时补链）
            if os.path.isfile(os.path.join(self.package_folder, "share", "nim_duilib",
                                           "conan_wayland_client.txt")):
                self.cpp_info.system_libs.append("wayland-client")
        elif self.settings.os == "Macos":
            self.cpp_info.frameworks = ["AppKit", "Foundation", "Metal", "Cocoa",
                                        "CoreFoundation", "CoreText", "CoreGraphics", "Accelerate"]

        if str(self.settings.compiler) == "msvc":
            # 头文件含 UTF-8 中文注释，与 VS 属性表、SDK 配置脚本保持一致
            self.cpp_info.cxxflags = ["/utf-8"]
