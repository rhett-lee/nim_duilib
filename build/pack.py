#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""nim_duilib 发布打包脚本。

从已构建好的产物目录收集文件，按SDK 契约打包为压缩包，不参与编译。

设计约束（改动前务必先读）：

1. 根 CMake 工程存在但没有 install()：SDK 还需带上游接入层、运行期 DLL、
   资源与合规文件，并按单架构、单配置命名，统一由本脚本收集与校验。
   因此这里不走 CPack，也不要试图"补 install() 规则"来替代本脚本。

2. 库目录只有一套布局（CM-5 D-2 方案 B），配置由目录表达，不再靠 `_d`
   后缀或多目录合并猜测：
   - Windows：lib/<x64|x86|arm64>/<Release|Debug>/
   - Unix   ：lib/<Release|Debug>/
   只读取 --config 选中的一个目录，不合并、不按优先级回退。
   VS 与 CMake 写入同一目录，约定"同一个 <arch>|<Config> 一次只由一套
   体系完整构建"，后构建者覆盖前者（含 .pdb）。

3. 头文件必须保持 `duilib/xxx.h` 的仓库根相对路径，因为下游工程的
   include 写法是 `#include "duilib/duilib.h"`（见 examples/basic/MainForm.h:5）。
   若改成 include/xxx.h，下游全部编译失败。

4. 对外头文件对 third_party 的依赖只有一处，必须一并转发，否则下游编译失败：
   - WebView2/*.h                  -> Microsoft.Web.WebView2/.../WebView2.h

   以下头文件只在库内部使用，duilib.h 的包含链不引用，因此不转发：
   - 图片解码实现（Image/ImageDecoder_*.h、Image_*.h、APngDecoder.h、
     FrameSequence_gif.h 等）；
   - 内部实现头文件（Core/ZipStreamIO.h、Core/ControlDropTarget*、
     Core/WindowDropTarget_*、Core/SDL_MacOS.h、MessageLoop_*、
     ProcessSingleton_*、RichEdit*_Windows 等）。
   随之 libpng / giflib / zlib / libjpeg-turbo 的头文件也不再转发。

   例外：Core/DragWindowFilter_SDL.h 被 Core/ControlDragable.h 在
   DUILIB_BUILD_FOR_SDL 下包含，非 Windows 平台必须转发（该宏恒为开），
   Windows 仅 --with-sdl 时转发。

   注意两类头文件按条件转发：
   - WebView2 只有 Windows 支持，非 Windows 平台不转发 WebView2/、
     duilib_webview2.h 与 third_party/Microsoft.Web.WebView2 的头文件；
   - CEF 相关头文件（CEFControl/、duilib_cef.h）仅在 --with-cef 时转发；
     macOS 例外：该平台不随包 CEF 开发文件（CEF 头文件依赖未随包的
     third_party/libcef 头文件），--with-cef 只控制示例 App Bundle。

5. SDK 必须能独立支撑下游编译、链接、运行，因此除 5 个 duilib 库外还随包：
   - Skia 全部静态库（duilib 的必选链接依赖，整目录打包）；
   - WebView2 loader 库（Windows：MSVC 带静态 loader + 动态 loader 导入库 + DLL；
     MinGW 只带动态 loader 的导入库 + DLL，MSVC 静态 loader 不可链接）；
   - libjpeg-turbo（仅 Windows MSVC：静态模式随包 turbojpeg-static.lib；
     DLL 模式改随包运行期 bin/turbojpeg.dll，不再提供 /MT 静态库）；
   - SDL3（Unix 始终；Windows 需 --with-sdl；动态库时同时带运行期 DLL）；
   - CEF 开发包（仅 --with-cef：头文件 + libcef.lib/wrapper；Linux 无导入库，
     链接时直接使用 bin/libcef_linux/libcef.so）；
   - DLL 模式运行库（Windows：bin/duilib*.dll，lib/ 中为对应的导入库）。
   --with-cef 时同时收集 CEF 运行时（libcef.dll/libcef.so、*.pak、icudtl.dat、
   locales/）：Windows 保持 bin/libcef_win[_109]/<arch>/ 结构，Linux 为
   bin/libcef_linux/ 扁平结构；仓库中缺少该目录时只告警，包内只有开发文件，
   含 CEF 的示例程序不能直接运行，清单中会标注。macOS 的 CEF 运行时以
   .app 内嵌 Framework 提供，不自动收集，也不随包 CEF 开发文件；此时
   --with-cef 只决定 cef/CefBrowser 示例 Bundle 是否随包，包名里的 -cef
   仅在这些示例确实进包时追加。

6. Windows 工具链按库目录内容自动判断：存在 duilib.lib 为 MSVC，
   存在 libduilib*.a 为 MinGW。两者产物不同，不能混用：
   - MSVC ：库为 .lib，Skia 目录 llvm.<arch>.<release|debug>；
   - MinGW：静态库 .a、导入库 .dll.a，Skia 目录为仅有的 release 变体
            mingw64-gcc.<arch>.release / mingw64-llvm.<arch>.release（独立 MinGW-w64），
            或 gcc.<arch>.release / llvm.<arch>.release（MSYS2）。
   MinGW 的 Skia 目录按内容（存在 .a）判定：MSYS2 CLANG64 的 llvm.<arch>.release
   与 MSVC 目录同名，只看目录名无法区分，也会把 MSVC 的 .lib 误当 MinGW 库。
   因此 MinGW 的清单链接写法是 -lxxx，MSVC 是 xxx.lib。
   MinGW 还要区分 gcc（libstdc++）与 llvm-mingw（libc++），两者 C++ 运行时不兼容，
   库与 Skia 必须同源；包名追加 -mingw-gcc / -mingw-llvm，避免互相覆盖。

7. 包内还要提供“下游接入层”，由 packaging/ 下的模板渲染生成（不手工落盘）：
   - Windows+MSVC：msvc/nim_duilib.props、nim_duilib.targets、nim_duilib.sdk.props；
   - 全平台：lib/cmake/nim_duilib/*.cmake（find_package(nim_duilib)）。
   元数据（架构/配置/工具链/DLL/SDL/CEF/运行库/运行期 DLL）必须与实际
   收集结果一致，否则下游会链接到错误产物。

8. docs/ 只打包顶层的使用文档（Summary、Control、Theme、CEF 等）；
   misc/、specs/ 等子目录一律不打包。Release.*（发布流程）、
   Getting-Started.* / Examples.*（库内部文档）与感谢名单.txt 也不打包。
   Summary.* 作为包内文档索引，不包含指向包外目录的链接。
   文档按实际收集结果重写链接：../duilib/x.h -> ../include/duilib/x.h；../bin/resources/ 与包内一致
   （资源位于 bin/ 下），../../bin/resources/ 改为 ../bin/resources/；
   指向未随包内容的链接退化为纯文字。
   新增顶层文档默认随包，如需排除请加入 DOC_EXCLUDE_FILES。

包名：nim_duilib-<版本>-<系统>-<架构>[-mingw-<变体>][-sdl][-cef|-cef109][-examples][-dll][-debug]，
同一版本的不同特性包可共存于同一目录。
DLL 模式（运行期目录 bin/ 中有 duilib*.dll）自动追加 -dll，避免与静态包同名覆盖。

用法：
    python3 build/pack.py                      # Release SDK 包（不含示例）
    python3 build/pack.py --config Debug       # Debug SDK 包（包名带 -debug）
    python3 build/pack.py --with-examples      # SDK + 示例程序（包名带 -examples）
    python3 build/pack.py --list               # 只打印将收集的文件，不打包
    python3 build/pack.py --format tgz         # 强制 tgz（默认 Windows 用 zip）
    python3 build/pack.py --lib-dir lib/x86/Debug  # 显式指定库目录
    python3 build/pack.py --deps-root D:/deps     # 依赖根不是仓库同级目录时
    python3 build/pack.py --with-sdl           # Windows 额外打包 SDL3（包名带 -sdl）
    python3 build/pack.py --with-cef           # 打包 CEF 开发文件 + 运行时（包名带 -cef）
    python3 build/pack.py --msvc-runtime md    # 指定 MSVC 运行库（默认按模式推断）
    python3 build/pack.py --out-dir dist       # 指定输出目录
    python3 build/pack.py --allow-missing      # 关键产物缺失时仍出包（仅排查用）

发布流程请使用 build/release.py（check / package / finalize / clean）。

可复现构建：设置环境变量 SOURCE_DATE_EPOCH（秒）后，所有归档条目与 gzip 头
统一使用该时间；未设置时条目用源文件 mtime、生成文件用收集产物中的最新 mtime，
输入不变时连续两次打包的字节一致。

退出码：0 成功；1 参数或产物缺失；2 打包异常。
"""

import argparse
import gzip
import hashlib
import io
import json
import os
import platform
import re
import shutil
import stat
import struct
import sys
import tarfile
import time
import zipfile

from i18n import make_messages, set_console_utf8

# --------------------------------------------------------------------------
# 控制台文案：英文在脚本里按 key 引用，中文在 cmake/i18n/messages.json。
# 语言顺序：--lang / DUILIB_LANG -> LC_ALL/LC_MESSAGES/LANG -> 系统区域 -> en。
# --------------------------------------------------------------------------

MESSAGES = make_messages()


def T(key):
    """取控制台文案：简体中文系统显示中文，其余（含 zh_TW/zh_HK）显示英文。"""
    return MESSAGES.t(key)


# --------------------------------------------------------------------------
# 路径
# --------------------------------------------------------------------------

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)
VERSION_HEADER = os.path.join(REPO_ROOT, 'duilib', 'duilib_version.h')
DEFAULT_OUT_DIR = os.path.join(REPO_ROOT, 'dist')

DUIBIB_SRC_DIR = os.path.join(REPO_ROOT, 'duilib')
THIRD_PARTY_DIR = os.path.join(DUIBIB_SRC_DIR, 'third_party')
WEBVIEW2_NATIVE_DIR = os.path.join(
    THIRD_PARTY_DIR, 'Microsoft.Web.WebView2', 'build', 'native')
JPEG_TURBO_DIR = os.path.join(THIRD_PARTY_DIR, 'libjpeg-turbo')
CEF_DIR = os.path.join(THIRD_PARTY_DIR, 'libcef')
RESOURCES_DIR = os.path.join(REPO_ROOT, 'bin', 'resources')
LICENSES_DIR = os.path.join(REPO_ROOT, 'licenses')
DOCS_DIR = os.path.join(REPO_ROOT, 'docs')
BIN_DIR = os.path.join(REPO_ROOT, 'bin')
PACKAGING_DIR = os.path.join(REPO_ROOT, 'packaging')
MSVC_MANIFEST_DIR = os.path.join(REPO_ROOT, 'msvc', 'manifest')

# 外部依赖（与仓库同级），可用命令行参数覆盖
SKIA_SRC_ROOT = os.path.join(os.path.dirname(REPO_ROOT), 'skia')
SDL3_SRC_ROOT = os.path.join(os.path.dirname(REPO_ROOT), 'SDL3')


def set_deps_root(root):
    """`--deps-root`：把依赖根映射为 <root>/skia 与 <root>/SDL3。

    与 build.py 的 `-DDUILIB_DEPS_ROOT=<root>` 同一目录约定（依赖源码/产物都在
    该根下），避免用自定义依赖根编译后打包仍去读仓库同级目录，拿到过期或缺失的
    Skia / SDL3。显式 --skia-lib-dir / --sdl-dir 仍然优先。
    相对路径按当前工作目录解析（与 build.py --deps-root 完全相同），避免两个脚本
    对同一个参数给出不同目录。
    """
    global SKIA_SRC_ROOT, SDL3_SRC_ROOT
    path = os.path.abspath(os.path.expanduser(root))
    SKIA_SRC_ROOT = os.path.join(path, 'skia')
    SDL3_SRC_ROOT = os.path.join(path, 'SDL3')


# --------------------------------------------------------------------------
# 收集规则
# --------------------------------------------------------------------------

# 内部实现头文件（相对 duilib/），不对外转发。
# 判定依据：只被库内 .cpp / .mm 包含，任何对外头文件都不引用。
# - Core/ZipStreamIO.h 直接 include zlib 的 minizip 头文件，只被 ZipManager.cpp 使用；
# - DropTarget / SDL_MacOS 系列是 Windows / SDL 平台的具体实现，只被 .cpp / .mm 使用；
# - MessageLoop_* / NativeWindow 之外的平台适配（SDL_Linux、ProcessSingleton_*、
#   BitmapHelper_*、ApiWrapper_Windows、Macros_Windows、DiskUtils/DllManager/
#   InlineHook_Windows、RichEdit*_Windows/_SDL）同样只被 .cpp 包含。
INTERNAL_HEADER_FILES = (
    'Control/RichEditDragSource_Windows.h',
    'Control/RichEditDropTarget_SDL.h',
    'Control/RichEditDropTarget_Windows.h',
    'Control/RichEditHost_Windows.h',
    'Core/ControlDropTargetImpl_SDL.h',
    'Core/ControlDropTargetImpl_Windows.h',
    'Core/ControlDropTargetUtils.h',
    'Core/MessageLoop_SDL.h',
    'Core/MessageLoop_Windows.h',
    'Core/SDL_Linux.h',
    'Core/SDL_MacOS.h',
    'Core/WindowDropTarget_SDL.h',
    'Core/WindowDropTarget_Windows.h',
    'Core/ZipStreamIO.h',
    'Utils/ApiWrapper_Windows.h',
    'Utils/BitmapHelper_SDL.h',
    'Utils/BitmapHelper_Windows.h',
    'Utils/DiskUtils_Windows.h',
    'Utils/DllManager_Windows.h',
    'Utils/InlineHook_Windows.h',
    'Utils/Macros_Windows.h',
    'Utils/ProcessSingleton_Linux.h',
    'Utils/ProcessSingleton_MacOS.h',
    'Utils/ProcessSingleton_Windows.h',
)

# SDL 拖动过滤器：Core/ControlDragable.h（duilib.h 的包含链）在
# DUILIB_BUILD_FOR_SDL 下包含它。非 Windows 平台该宏始终定义（duilib_config.h），
# 因此必须转发；Windows 仅 --with-sdl 时转发。
SDL_HEADER_FILES = (
    'Core/DragWindowFilter_SDL.h',
)

# 随 SDK 打包的顶层文档：docs/ 下的一级文件，子目录（misc/、specs/）一律不打包。
# 以下文件属于库自身的维护文档，不适合发给下游：
# - Release.*：发布与打包流程（版本、签名、公证、构建脚本），面向维护者；
# - Getting-Started.* / Examples.*：库内部的快速上手与示例程序说明；
# - 感谢名单.txt：项目致谢，不是 SDK 使用文档。
# Summary.* 是文档索引，已移除指向包外目录的链接，随包提供。
DOC_EXCLUDE_FILES = frozenset((
    'Release.md',
    'Release.en.md',
    'Getting-Started.md',
    'Getting-Started.en.md',
    'Examples.md',
    'Examples.en.md',
    '感谢名单.txt',
))

# 图片解码实现相关的头文件（相对 duilib/）：只在库内部使用，不对外转发。
# duilib.h 只引用 Image/Image.h、ImageDecoder.h、ImageDecoderFactory.h 等基础
# 接口，包含链不涉及下列头文件（ImageDecoderFactory.h -> ImageUtil.h 属工具类，
# 不在此列表）。
IMAGE_DECODER_HEADER_FILES = (
    'Image/APngDecoder.h',
    'Image/FrameSequence_gif.h',
    'Image/Image_Animation.h',
    'Image/Image_Bitmap.h',
    'Image/Image_GIF.h',
    'Image/Image_ICO.h',
    'Image/Image_JPEG.h',
    'Image/Image_LOTTIE.h',
    'Image/Image_PAG.h',
    'Image/Image_PNG.h',
    'Image/Image_Svg.h',
    'Image/Image_WEBP.h',
    'Image/ImageDecoderUtil.h',
    'Image/ImageDecoder_Common.h',
    'Image/ImageDecoder_GIF.h',
    'Image/ImageDecoder_ICO.h',
    'Image/ImageDecoder_Icon.h',
    'Image/ImageDecoder_JPEG.h',
    'Image/ImageDecoder_LOTTIE.h',
    'Image/ImageDecoder_PAG.h',
    'Image/ImageDecoder_PNG.h',
    'Image/ImageDecoder_SVG.h',
    'Image/ImageDecoder_WEBP.h',
)

# WebView2 仅在 Windows 下支持，其他平台不转发该子树。
WEBVIEW2_INCLUDE_DIR = ('Microsoft.Web.WebView2', 'build', 'native', 'include')

# 平台/模块相关的对外头文件（相对 duilib/ 的路径）：
# WebView2 仅 Windows 转发；CEF 头文件仅 --with-cef 时转发。
WEBVIEW2_HEADER_DIRS = ('WebView2/',)
WEBVIEW2_HEADER_FILES = ('duilib_webview2.h',)
CEF_HEADER_DIRS = ('CEFControl/',)
CEF_HEADER_FILES = ('duilib_cef.h',)

# 静态库白名单（D-1/D-2 统一命名后的唯一一套）。
LIB_BASENAMES = (
    'duilib',
    'duilib-cximage',
    'duilib-png',
    'duilib-webp',
    'duilib-zlib',
)

# MinGW 的两种编译器：静态库绑定不同 C++ 运行时，产物不可互换。
MINGW_VARIANTS = ('gcc', 'llvm')

# MSYS2 的 MINGW 环境目录名（<msys-root>/<env>/bin 下是编译器）。
MSYS2_ENVS = ('mingw64', 'mingw32', 'ucrt64', 'clang64', 'clangarm64', 'clang32')

# CEF wrapper / 源码目录：--with-cef 时按版本只收集一套。
CEF_WRAPPER_BY_VERSION = {
    'latest': 'libcef_dll_wrapper',
    '109': 'libcef_dll_wrapper_109',
}
CEF_SRC_BY_VERSION = {
    'latest': 'libcef_win',
    '109': 'libcef_win_109',
}


def cef_default_version():
    """版本清单中的 cef.default（用于提示与 MANIFEST 文案）。

    读取失败时回退为 'latest'，保证提示信息不因清单缺失而中断打包。
    """
    try:
        with open(os.path.join(REPO_ROOT, 'cmake', 'third_party_versions.json'),
                  'r', encoding='utf-8') as f:
            return str(json.load(f)['cef']['default'])
    except (OSError, ValueError, KeyError, TypeError):
        return 'latest'


def cef_src_name(sys_tag, cef_version):
    """CEF 源码目录名：Windows 按版本区分，Linux 只有一套。"""
    if sys_tag == 'linux':
        return 'libcef_linux'
    return CEF_SRC_BY_VERSION[cef_version]


# CEF 运行时目录：仓库 bin/<源码目录>/<VS 平台目录>/（Windows）。
# CefManager 按“可执行文件目录 + 该子目录”加载 libcef.dll
# （见 duilib/CEFControl/CefManager_Windows.cpp: AddCefDllToPath），
# 所以包内必须保持同样的相对结构，不能把运行时摊平到 bin/。
CEF_RUNTIME_ARCH_DIRS = {'x64': 'x64', 'x86': 'Win32', 'arm64': 'arm64'}

# 随 Windows 包分发的 VS manifest 架构。x64 主机上也可能开发 x86/arm64 程序，
# 三份都随包，由 props 按 Platform 选择。
WINDOWS_MANIFEST_ARCHES = ('x64', 'x86', 'arm64')

# CEF 运行时目录里混有开发用文件：libcef.lib 导入库已在 lib/ 下提供，
# 109 版本的 cef_sandbox.lib 是 80 MB 级的链接库且本项目不使用沙箱，均不随包。
CEF_RUNTIME_EXCLUDE_SUFFIXES = (
    '.lib', '.pdb', '.ilk', '.exp', '.obj', '.o',
)

# 下游链接 Skia 的推荐顺序（与 example 工程一致）；其余 4 个是 Skia 的
# 传递依赖，整目录随包，出现未解析符号时补链。
SKIA_LINK_ORDER = ('skia', 'svg', 'skshaper', 'skottie', 'sksg', 'jsonreader')
SKIA_EXTRA_LIBS = ('bentleyottmann', 'expat', 'skcms', 'skresources')

# 明确排除的文件扩展名：调试符号、中间产物、动态库。
# 注意：.a 是 Unix 静态库，不能排除（P4-B1）。
EXCLUDE_LIB_SUFFIXES = (
    '.pdb', '.ilk', '.exp', '.idb', '.obj', '.o', '.so', '.dylib',
)

# 运行时 dll：示例程序运行必需（非 CEF 部分）。
# 注意 bin/SDL3.dll 不在此列：它随 SDL3 安装前缀由 collect_sdl 收集
# （与 lib/SDL3.lib 成对），由 deps 前缀统一提供，不从构建产物目录捞。
INCLUDE_RUNTIME_DLLS = (
    'WebView2Loader.dll',
)

# bin/resources 的排除项。resources.zip 是 748 字节的空壳，不打包。
EXCLUDED_RESOURCE_FILES = (
    'resources.zip',
)

# --with-examples 关闭时，bin/resources/themes/default/ 下只保留 public 子目录
# 与 global.xml（global.xml 是框架启动必需，见 GlobalManager.cpp:440，
# 缺失会直接 return false 导致初始化失败）。
EXAMPLE_THEME_DIR = os.path.join('themes', 'default')
EXAMPLE_THEME_KEEP_FILES = ('global.xml',)
EXAMPLE_THEME_KEEP_DIRS = ('public',)


# --------------------------------------------------------------------------
# 工具
# --------------------------------------------------------------------------

def eprint(*args):
    sys.stderr.write(' '.join(str(a) for a in args) + '\n')


# PE 头（COFF Machine）字段：bin/ 在 Windows 上被 x86/x64/arm64 共用，
# 打包时据此拦截其它架构的示例程序与运行时 dll。
PE_MACHINE_BY_ARCH = {
    'x86': 0x014C,
    'x64': 0x8664,
    'arm64': 0xAA64,
}


def pe_machine(path):
    """读取 PE 文件的 Machine 字段；非 PE 或读取失败时返回 None。"""
    try:
        with open(path, 'rb') as handle:
            if handle.read(2) != b'MZ':
                return None
            handle.seek(0x3C)
            offset = struct.unpack('<I', handle.read(4))[0]
            handle.seek(offset)
            if handle.read(4) != b'PE\0\0':
                return None
            return struct.unpack('<H', handle.read(2))[0]
    except (OSError, struct.error):
        return None


def pe_arch_matches(path, arch_tag):
    """判断 PE 文件架构是否与目标架构一致；无法判断时按匹配处理。"""
    expected = PE_MACHINE_BY_ARCH.get(arch_tag)
    if expected is None:
        return True
    machine = pe_machine(path)
    return machine is None or machine == expected


_VERSION_MACROS = ('MAJOR', 'MINOR', 'PATCH', 'BUILD')
_VERSION_RE = re.compile(
    r'^\s*#\s*define\s+DUILIB_VER_(MAJOR|MINOR|PATCH|BUILD)\s+(\d+)\b')


def read_version():
    """从 duilib/duilib_version.h 解析版本号，返回 MAJOR.MINOR.PATCH.BUILD。

    该头文件是版本的唯一编辑点，后续可能加入版权、ABI 等其它内容，
    因此只逐行匹配四个版本宏，忽略注释、#undef 与其它宏。
    BUILD 段按 MMDD 语义书写但不补零（0105 在 C/RC 中是八进制）。
    """
    if not os.path.isfile(VERSION_HEADER):
        eprint(T('pkg.version_header_missing') % VERSION_HEADER)
        return None
    values = {}
    duplicated = set()
    try:
        with io.open(VERSION_HEADER, 'r', encoding='utf-8-sig') as f:
            for line in f:
                match = _VERSION_RE.match(line)
                if match is None:
                    continue
                name, value = match.group(1), int(match.group(2))
                if name in values:
                    duplicated.add(name)
                else:
                    values[name] = value
    except OSError as exc:
        eprint(T('pkg.version_header_read_failed') % exc)
        return None
    if duplicated:
        eprint(T('pkg.version_macro_duplicated')
               % (', '.join('DUILIB_VER_' + name for name in sorted(duplicated)),
                  VERSION_HEADER))
        return None
    missing = [name for name in _VERSION_MACROS if name not in values]
    if missing:
        eprint(T('pkg.version_macro_missing')
               % (', '.join('DUILIB_VER_' + name for name in missing),
                  VERSION_HEADER))
        return None
    for name in _VERSION_MACROS:
        if values[name] > 65535:
            eprint(T('pkg.version_macro_range')
                   % (name, values[name]))
            return None
    return '.'.join(str(values[name]) for name in _VERSION_MACROS)


def is_windows_host():
    """当前 Python 是否运行在 Windows 上（含 MSYS2 / Cygwin 的 POSIX 模拟层）。

    MSYS2 的 MSYS Python 中 platform.system() 返回 MSYS_NT-*（sys.platform
    为 msys），只判断 'win' 开头会把打包链路误判为 Linux；原生 Windows
    Python 与 mingw-w64 Python 返回 Windows。
    """
    return platform.system().lower().startswith(('win', 'msys', 'cygwin'))


def resolve_md_mode(toolchain, is_dll, msvc_runtime):
    """Skia / SDL3 是否应使用 /MD 运行库变体（目录名带 .md / .mdd）。

    DLL 模式必然是 /MD；静态库模式下由 `--msvc-runtime md` 显式声明，
    与 CMake 侧 `DUILIB_MD` 的语义一致（`DUILIB_DLL` 会强制它打开）。
    MinGW 由工具链决定 CRT，不存在 .md 变体。
    """
    if toolchain != 'msvc':
        return False
    return bool(is_dll or (msvc_runtime or '').lower() == 'md')


def detect_dll_mode(arch_tag=None, config=None):
    """bin/ 中存在与本次目标架构/配置匹配的 duilib DLL 时，判定为 DLL 模式。

    指定 arch/config 时按命名规则精确匹配（x64/arm64 为 duilib[_d].dll，
    x86 为 duilib32[_d].dll），避免其它架构或配置遗留的 DLL 把静态包误判为
    DLL 包；未指定时退回旧行为（任意 duilib*.dll）。

    DLL 模式需要同样使用 /MD 编译的 Skia，目录名带 .md（Release）/ .mdd（Debug）。
    """
    if not os.path.isdir(BIN_DIR):
        return False
    if arch_tag and config:
        base = 'duilib32' if arch_tag == 'x86' else 'duilib'
        if str(config).lower() == 'debug':
            base += '_d'
        return os.path.isfile(os.path.join(BIN_DIR, base + '.dll'))
    for name in os.listdir(BIN_DIR):
        if name.lower().startswith('duilib') and name.lower().endswith('.dll'):
            return True
    return False


def detect_platform_tag():
    """返回 (系统标签, 架构标签)，用于包名。"""
    sysname = platform.system().lower()
    if is_windows_host():
        sys_tag = 'win'
    elif sysname == 'darwin':
        sys_tag = 'macos'
    elif sysname == 'freebsd':
        sys_tag = 'freebsd'
    else:
        # Linux 发行版名不做细分：Skia 静态库按 llvm.x64.release 编译，
        # 跨发行版可用的前提是 glibc 版本兼容，写死发行版名反而误导。
        sys_tag = 'linux'

    machine = platform.machine().lower()
    if machine in ('amd64', 'x86_64'):
        arch_tag = 'x64'
    elif machine in ('i386', 'i686', 'x86'):
        arch_tag = 'x86'
    elif machine in ('aarch64', 'arm64'):
        arch_tag = 'arm64'
    else:
        arch_tag = machine or 'unknown'
    return sys_tag, arch_tag


def has_macos_cef_examples(items):
    """收集结果里是否有内嵌 CEF Framework 的 macOS 示例 App Bundle。

    macOS 不随包 CEF 开发文件，包名里的 -cef 只表示这类示例确实随包，
    因此命名不能只看 --with-cef 开关。
    """
    return any('.app/Contents/Frameworks/Chromium Embedded Framework.framework/'
               in rel for rel, _abs in items)


def build_package_name(version, sys_tag, arch_tag, config,
                       with_sdl, with_cef, cef_version, with_examples,
                       mingw_variant=None, is_dll=False):
    """包名：nim_duilib-<版本>-<系统>-<架构>[-mingw-<变体>][-sdl][-cef|-cef109][-examples][-dll][-debug]。

    同一版本的不同特性包必须能共存于 dist/，否则会互相覆盖。
    MinGW 的 gcc 与 llvm-mingw 产物绑定不同 C++ 运行时（libstdc++ / libc++），
    不可互换，包名必须带 -mingw-gcc / -mingw-llvm 以便同时发布。
    DLL 模式与静态库模式（duilib.dll + 导入库 vs 纯静态库）同样不可互换，
    包名追加 -dll。
    Unix 默认带 SDL，不追加 -sdl，避免改变既有 Unix 包名。
    """
    name = 'nim_duilib-%s-%s-%s' % (version, sys_tag, arch_tag)
    if sys_tag == 'win' and mingw_variant:
        name += '-mingw-%s' % mingw_variant
    if with_sdl and sys_tag == 'win':
        name += '-sdl'
    if with_cef:
        name += '-cef109' if cef_version == '109' else '-cef'
    if with_examples:
        name += '-examples'
    if is_dll:
        name += '-dll'
    if config == 'Debug':
        name += '-debug'
    return name


def human_size(num_bytes):
    for unit in ('B', 'KB', 'MB', 'GB'):
        if abs(num_bytes) < 1024.0 or unit == 'GB':
            return '%.1f %s' % (num_bytes, unit)
        num_bytes /= 1024.0
    return '%.1f GB' % num_bytes


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def iter_files(root):
    """遍历 root 下的文件与符号链接，返回 (绝对路径, 相对 root 的路径)。

    os.walk 默认不跟随目录链接，链接目录本身也不会出现在结果里；
    这里显式补上，否则 macOS 的 `Versions/Current` 之类链接目录会丢失。
    """
    for dirpath, dirnames, filenames in os.walk(root):
        for name in dirnames:
            abs_path = os.path.join(dirpath, name)
            if os.path.islink(abs_path):
                yield abs_path, os.path.relpath(abs_path, root).replace(os.sep, '/')
        for name in filenames:
            abs_path = os.path.join(dirpath, name)
            yield abs_path, os.path.relpath(abs_path, root).replace(os.sep, '/')


# --------------------------------------------------------------------------
# 收集
# --------------------------------------------------------------------------

class Collector(object):
    """收集结果容器。items 为 (包内相对路径, 磁盘绝对路径)。"""

    def __init__(self, allow_missing=False):
        self.items = []
        self._seen = set()
        self.warnings = []
        # 关键产物缺失：默认阻止出包；allow_missing 仅供排查时降级为告警。
        self.allow_missing = allow_missing
        self.critical = []

    def add(self, rel_path, abs_path):
        rel = rel_path.replace(os.sep, '/').lstrip('/')
        if rel in self._seen:
            return False
        if not (os.path.isfile(abs_path) or os.path.islink(abs_path)):
            return False
        self._seen.add(rel)
        self.items.append((rel, abs_path))
        return True

    def warn(self, msg, critical=False):
        self.warnings.append(msg)
        if critical and not self.allow_missing:
            self.critical.append(msg)

    def total_size(self):
        # 符号链接取链接本身的大小，不能用 getsize（会跟随到目标，重复计数）
        return sum(os.lstat(p).st_size for _rel, p in self.items)

    def sort(self):
        self.items.sort(key=lambda kv: kv[0])


def collect_headers(collector, with_cef, with_sdl, is_windows, is_macos=False):
    """收集对外头文件 + 必需的 third_party 头文件。

    路径前缀必须是 `include/duilib/`，不能是 `include/`——
    下游的写法是 `#include "duilib/duilib.h"`（见 examples/basic/MainForm.h:5），
    所以包内必须保留仓库根的相对路径层级。少了这一层下游直接编译失败。

    WebView2 头文件仅 Windows 转发；CEF 头文件仅 --with-cef 时转发，
    但 macOS 例外：该平台不随包 CEF 开发文件（--with-cef 只控制示例 Bundle，
    且 CEF 头文件依赖未随包的 third_party/libcef 头文件，单独转发不可用），
    见 docs/Release.md 的 macOS CEF 章节。
    图片解码实现头文件与内部实现头文件（IMAGE_DECODER_HEADER_FILES /
    INTERNAL_HEADER_FILES）不转发；SDL_HEADER_FILES 仅在 Windows 未启用
    --with-sdl 时排除。
    """
    excluded_dirs = []
    excluded_files = list(INTERNAL_HEADER_FILES) + list(IMAGE_DECODER_HEADER_FILES)
    if is_windows and not with_sdl:
        excluded_files.extend(SDL_HEADER_FILES)
    if not is_windows:
        excluded_dirs.extend(WEBVIEW2_HEADER_DIRS)
        excluded_files.extend(WEBVIEW2_HEADER_FILES)
    if not with_cef or is_macos:
        excluded_dirs.extend(CEF_HEADER_DIRS)
        excluded_files.extend(CEF_HEADER_FILES)

    count = 0
    for abs_path, rel in iter_files(DUIBIB_SRC_DIR):
        if not rel.endswith(('.h', '.hpp', '.inl')):
            continue
        if rel.startswith('third_party/'):
            continue
        # RenderSkia 是渲染后端实现细节，duilib.h 不引用它，不对外暴露。
        if rel.startswith('RenderSkia/'):
            continue
        if rel in excluded_files or any(rel.startswith(d) for d in excluded_dirs):
            continue
        if collector.add('include/duilib/' + rel, abs_path):
            count += 1

    # third_party 头文件：只有 WebView2 需要转发（且仅 Windows）
    if is_windows:
        parts = WEBVIEW2_INCLUDE_DIR
        root = os.path.join(DUIBIB_SRC_DIR, 'third_party', *parts)
        if not os.path.isdir(root):
            collector.warn(T('pkg.third_party_missing')
                           % os.path.join(*parts))
        else:
            prefix = 'include/duilib/third_party/' + '/'.join(parts)
            for abs_path, rel in iter_files(root):
                if not rel.endswith(('.h', '.hpp', '.inl')):
                    continue
                if collector.add('%s/%s' % (prefix, rel), abs_path):
                    count += 1

    if not any(rel == 'include/duilib/duilib.h'
               for rel, _abs in collector.items):
        collector.warn(T('pkg.core_header_missing')
                       % _rel(DUIBIB_SRC_DIR), critical=True)

    return count


class PackageError(Exception):
    """打包前置条件不满足（目录/库缺失等），由 main 统一转为退出码 1。"""


def _rel(path):
    """转成相对仓库根的展示路径。"""
    try:
        return os.path.relpath(path, REPO_ROOT).replace(os.sep, '/')
    except ValueError:
        return path


def _lib_base_name(stem, wanted):
    """归一化库文件名主干后匹配白名单。

    - Unix/MinGW：libduilib-zlib.a -> duilib-zlib；
    - MinGW 导入库：libduilib.dll.a -> duilib；
    - MSVC：duilib.lib -> duilib。
    不在白名单中的名字原样返回，由调用方忽略。
    """
    names = [stem]
    if stem.lower().endswith('.dll'):
        names.append(stem[:-4])
    for name in names:
        if name.startswith('lib') and name[3:] in wanted:
            return name[3:]
        if name in wanted:
            return name
    # CEF wrapper 在 Unix 上的产物被 CMake 强制去掉 lib 前缀
    # （libcef_dll/CMakeLists.txt 设 PREFIX ""），文件名为 cef_dll_wrapper.a；
    # 归一为白名单名 libcef_dll_wrapper，否则 --with-cef 校验会误报缺少库。
    for name in names:
        if ('lib' + name) in wanted:
            return 'lib' + name
    return stem


def detect_windows_toolchain(lib_dir):
    """根据库目录内容判断 Windows 工具链：'msvc' / 'mingw' / None。

    用于区分 .lib（MSVC）与 .a（MinGW）产物，并据此选择 Skia 输出目录。
    """
    if not is_windows_host():
        return None
    if not os.path.isdir(lib_dir):
        return None
    has_msvc = os.path.isfile(os.path.join(lib_dir, 'duilib.lib'))
    has_mingw = any(name.lower().startswith('libduilib') and
                    name.lower().endswith('.a')
                    for name in os.listdir(lib_dir))
    if has_msvc and has_mingw:
        # 切换工具链时旧库不会被自动删除，混在一起的产物无法判断该按哪套
        # 命名与 Skia 变体收集，直接报错比悄悄打包错误的库更安全。
        raise PackageError(
            T('pkg.lib_dir_mixed_toolchains')
            % _rel(lib_dir))
    if has_msvc:
        return 'msvc'
    if has_mingw:
        return 'mingw'
    return None


def detect_mingw_variant(lib_dir):
    """判断 MinGW 静态库由 gcc 还是 llvm-mingw 编译：'gcc' / 'llvm' / None。

    gcc 的 MinGW 使用 libstdc++（符号含 _ZNSt7__cxx11 / _ZNSt6vector），
    llvm-mingw 默认使用 libc++（符号含 _ZNSt3__1）。两者 ABI 不兼容，
    打包时必须与 Skia 库使用同一套工具链。
    """
    if not os.path.isdir(lib_dir):
        return None
    for name in sorted(os.listdir(lib_dir)):
        low = name.lower()
        if not (low.startswith('libduilib') and low.endswith('.a')):
            continue
        with open(os.path.join(lib_dir, name), 'rb') as f:
            data = f.read()
        if b'_ZNSt3__1' in data:
            return 'llvm'
        if (b'_ZNSt7__cxx11' in data or b'_ZNSt6vector' in data
                or b'_ZNSt12basic_string' in data):
            return 'gcc'
    return None


def resolve_mingw_variant(lib_dir, requested='auto'):
    """确定 MinGW 变体；显式指定与库内特征冲突时直接失败。"""
    detected = detect_mingw_variant(lib_dir)
    if requested and requested != 'auto':
        if detected and detected != requested:
            raise PackageError(
                T('pkg.mingw_variant_mismatch')
                % (_rel(lib_dir), 'llvm-mingw' if detected == 'llvm' else 'gcc',
                   requested))
        return requested
    if detected is None:
        raise PackageError(
            T('pkg.mingw_variant_unknown') % _rel(lib_dir))
    return detected


def _scan_lib_dir(lib_dir):
    """扫描唯一库目录，返回 {基名: 文件名}。

    配置只由目录决定（Release/Debug），文件名不再参与判断（D-2）。
    Windows 同时接受 MSVC 的 .lib 与 MinGW 的 .a（含 .dll.a 导入库）；
    Unix 只接受 .a。
    """
    is_windows = is_windows_host()
    allowed_exts = ('.lib', '.a') if is_windows else ('.a',)
    wanted = set(LIB_BASENAMES) | set(CEF_WRAPPER_BY_VERSION.values())
    available = {}
    for name in sorted(os.listdir(lib_dir)):
        full = os.path.join(lib_dir, name)
        if not os.path.isfile(full):
            continue
        if name.lower().endswith(EXCLUDE_LIB_SUFFIXES):
            continue
        stem, ext = os.path.splitext(name)
        ext = ext.lower()
        if ext not in allowed_exts:
            continue
        base = _lib_base_name(stem, wanted)
        if base in wanted and base not in available:
            available[base] = name
    return available


def collect_libs(collector, lib_dir, config, with_cef, cef_version, sys_tag):
    """按白名单收集唯一库目录中的静态库。

    5 个基础库（LIB_BASENAMES）任一缺失直接失败：缺少任何一个，
    下游链接 duilib 时都会失败，不应产出残缺 SDK。
    配置由目录决定，不再做 _d 后缀或多目录合并判断。
    macOS 的 CEF wrapper 只在示例 Bundle 内使用，不随 SDK 包提供，
    因此该平台不做 wrapper 缺失校验与未打包告警。
    """
    available = _scan_lib_dir(lib_dir)
    pack_cef_libs = with_cef and sys_tag != 'macos'

    if pack_cef_libs:
        wrapper = CEF_WRAPPER_BY_VERSION[cef_version]
        if wrapper not in available:
            # 常见原因是编译用了 --cef-version 109、打包时忘了同样指定；
            # 直接指出库目录里实际存在的版本，避免用户只看到“缺少库”。
            other = [v for v, name in CEF_WRAPPER_BY_VERSION.items()
                     if v != cef_version and name in available]
            hint = ''
            if other:
                # pack.py 内部用 'latest' 表示清单默认版本，提示里换成实际版本号
                label = cef_default_version() if other[0] == 'latest' else other[0]
                hint = T('pkg.cef_lib_version_hint') % (
                    label, CEF_WRAPPER_BY_VERSION[other[0]], label)
            raise PackageError(T('pkg.cef_lib_missing')
                               % (wrapper, _rel(lib_dir), hint))
    elif not with_cef and sys_tag != 'macos':
        for base in CEF_WRAPPER_BY_VERSION.values():
            name = available.get(base)
            if name is not None:
                full = os.path.join(lib_dir, name)
                collector.warn(T('pkg.cef_lib_unpacked')
                               % (name, human_size(os.path.getsize(full))))

    wanted = list(LIB_BASENAMES)
    if pack_cef_libs:
        wanted.append(CEF_WRAPPER_BY_VERSION[cef_version])

    missing_base = [b for b in LIB_BASENAMES if b not in available]
    if missing_base:
        raise PackageError(T('pkg.base_libs_missing')
                           % (', '.join(missing_base), _rel(lib_dir), config))

    count = 0
    for base in wanted:
        name = available.get(base)
        if name is None:
            continue
        if collector.add('lib/' + name, os.path.join(lib_dir, name)):
            count += 1
    return count


def _collect_tree(collector, src_root, dst_prefix):
    """把 src_root 下所有文件按相对路径转发到 dst_prefix。"""
    count = 0
    if not os.path.isdir(src_root):
        return count
    for abs_path, rel in iter_files(src_root):
        if collector.add('%s/%s' % (dst_prefix, rel), abs_path):
            count += 1
    return count


def _skia_lib_exts(toolchain=None):
    """Skia 目录中可接受的静态库扩展名。

    MinGW 只能用 .a，MSVC 只能用 .lib；工具链未知时 Windows 两者都接受
    （与历史行为一致），Unix 只接受 .a。
    """
    if toolchain == 'mingw':
        return ('.a',)
    if toolchain == 'msvc':
        return ('.lib',)
    if is_windows_host():
        return ('.lib', '.a')
    return ('.a',)


def _skia_dir_has_libs(path, toolchain=None):
    """目录存在且包含该工具链可接受的静态库文件。"""
    if not os.path.isdir(path):
        return False
    exts = _skia_lib_exts(toolchain)
    for name in os.listdir(path):
        if os.path.isfile(os.path.join(path, name)) and name.lower().endswith(exts):
            return True
    return False


def collect_skia_libs(collector, skia_lib_dir, toolchain=None):
    """收集 Skia 全部静态库（P4-B3：整目录打包）。

    按工具链过滤扩展名：MinGW 只收 .a，MSVC 只收 .lib。MSYS2 CLANG64 的
    llvm.<arch>.release 与 MSVC 目录同名，若两者文件混放也不会打错库。
    """
    exts = _skia_lib_exts(toolchain)
    count = 0
    for name in sorted(os.listdir(skia_lib_dir)):
        full = os.path.join(skia_lib_dir, name)
        if not os.path.isfile(full) or not name.lower().endswith(exts):
            continue
        if collector.add('lib/' + name, full):
            count += 1
    if count == 0:
        raise PackageError(T('pkg.skia_libs_missing')
                           % ('/'.join(exts), _rel(skia_lib_dir)))
    return count


def _msys2_env_from_dir(bin_dir):
    """按 MSYS2 目录特征判定环境名：<root>/<env>/bin 且 <root>/usr/bin/pacman.exe。

    bin_dir 是该环境的 bin 目录（编译器或 python 所在目录）。与 CMake 侧
    cmake/duilib_skia_toolchain.cmake 的 duilib_detect_msys2() 同一口径（依据
    安装目录，不看 MSYSTEM 环境变量）。不是 MSYS2 时返回空字符串。
    """
    if not bin_dir:
        return ''
    env_dir = os.path.dirname(os.path.normpath(bin_dir))
    root = os.path.dirname(env_dir)
    if not os.path.isfile(os.path.join(root, 'usr', 'bin', 'pacman.exe')):
        return ''
    name = os.path.basename(env_dir).lower()
    return name if name in MSYS2_ENVS else ''


def _msys2_env_from_compiler(compiler):
    """从编译器路径（<root>/<env>/bin/xxx.exe）推断 MSYS2 环境名。"""
    if not compiler:
        return ''
    path = compiler if os.path.isabs(compiler) else (shutil.which(compiler) or '')
    if not path:
        return ''
    return _msys2_env_from_dir(os.path.dirname(os.path.abspath(path)))


def _msys2_env_name():
    """当前工具链是否来自 MSYS2，以及环境名（mingw64/ucrt64/clang64/...）。

    MSYS2 的 MINGW64 使用 msvcrt，而 UCRT64 使用 ucrt：两者编译出的 gcc 静态库
    引用的 CRT 符号不同，不能混用。MINGW64 的 Skia 目录因此带 .msvcrt 后缀。
    非 MSYS2 环境返回空字符串。

    判定顺序（与 CMake 侧一致，优先依据编译器安装位置）：
      1. CC / CXX 指向的编译器；
      2. PATH 上的 gcc/g++/clang/clang++；
      3. 当前 Python 解释器所在目录（MSYS2 的 python 位于 <root>/<env>/bin）；
      4. MSYSTEM（仅已知环境名，最后的兜底）。
    只要第 1、2 步找到了编译器，它的位置就是权威结论：不在 MSYS2 里就返回空串，
    不再看 MSYSTEM —— Git Bash 也会设置 MSYSTEM=MINGW64，照搬会误判成 MSYS2，
    进而选中 UCRT64 不兼容的 gcc.msvcrt 产物。
    """
    for var in ('CC', 'CXX'):
        compiler = os.environ.get(var, '')
        if compiler:
            return _msys2_env_from_compiler(compiler)
    for name in ('gcc', 'g++', 'clang', 'clang++'):
        compiler = shutil.which(name)
        if compiler:
            return _msys2_env_from_compiler(compiler)

    python_dir = os.path.dirname(os.path.abspath(sys.executable))
    name = os.path.basename(python_dir).lower()
    if name in MSYS2_ENVS and _msys2_env_from_dir(python_dir):
        return name

    name = os.environ.get('MSYSTEM', '').lower()
    return name if name in MSYS2_ENVS else ''


def _skia_candidate_names(config, arch_tag, toolchain=None, mingw_variant=None,
                          md_mode=False, msys2_env=None, windows=None):
    """给出 Skia 库候选目录名（顺序即优先级）。

    MinGW 的 gcc 与 llvm-mingw（以及 MSYS2 的 gcc/clang）各自使用不同的 Skia
    静态库，不能混用。目录名分两种前缀（与配置无关，Debug/Release 共用
    release 变体，MinGW 没有 /MTd 之类的 CRT 切换）：
      独立 MinGW-w64 : mingw64-gcc.<arch>.release / mingw64-llvm.<arch>.release
      MSYS2          : gcc.<arch>.release / llvm.<arch>.release
      MSYS2 MINGW64  : gcc.msvcrt.<arch>.release（msvcrt，与 UCRT64 的 gcc 产物不兼容）
    MSVC 的 /MD 运行库模式（DLL 模式或 --msvc-runtime md）必须链接同 CRT 的 Skia：
      llvm.<arch>.release.md / llvm.<arch>.debug.mdd

    这些名字必须与 CMake 侧 cmake/duilib_skia_variants.cmake 的规则一致
    （build/testing/test_cmake_scripts.py 用同一组用例比对两侧，防止再次漂移）。
    msys2_env 为空时按当前环境推断（_msys2_env_name）；windows 为空时按宿主判断
    （显式传入只为测试可在任意平台跑）。无法推断出 MSYS2 环境（env 为空）且编译器
    是 gcc 时，末尾额外追加 gcc.msvcrt.<arch>.release 兜底：CMake 侧依据编译器
    安装位置可能装成了该变体，而打包侧推不出来（差异仅允许出现在列表末尾）。
    """
    if not (is_windows_host() if windows is None else windows):
        return ['llvm.%s.release' % arch_tag, 'gcc.%s.release' % arch_tag]

    is_debug = config == 'Debug'
    # MSVC：llvm.<arch>.debug / release（MSYS2 CLANG64 也用这个目录名，按内容区分）
    msvc_name = 'llvm.%s.%s' % (arch_tag, 'debug' if is_debug else 'release')
    if md_mode:
        # /MD 运行库模式（DLL 模式或显式 --msvc-runtime md）：必须匹配同 CRT 的 Skia 变体
        msvc_name += '.mdd' if is_debug else '.md'
    env = msys2_env if msys2_env is not None else _msys2_env_name()
    # MSYS2 MINGW64 的 gcc 产物使用 msvcrt，目录名带 .msvcrt 后缀
    msvcrt_name = 'gcc.msvcrt.%s.release' % arch_tag
    # 独立 MinGW-w64 优先 mingw64- 前缀，MSYS2 环境优先无前缀目录
    # （与 CMake 侧按 DUILIB_MINGW_NAME 判定的顺序一致）
    prefixes = ['', 'mingw64-'] if env else ['mingw64-', '']

    def _compiler_names(compiler):
        names = []
        for prefix in prefixes:
            # MinGW 的 Skia 只有 release 变体（Debug 与 Release 共用一份）
            names.append('%s%s.%s.release' % (prefix, compiler, arch_tag))
        return names

    def _mingw_names(compilers):
        names = []
        if env == 'mingw64' and 'gcc' in compilers:
            names.append(msvcrt_name)
        for compiler in compilers:
            names.extend(_compiler_names(compiler))
        if not env and 'gcc' in compilers:
            # 无法确定是否 MSYS2（从 cmd/PowerShell 打包，PATH 上也没有 MSYS2
            # 编译器）：最后再试 MINGW64 的 msvcrt 产物，避免漏掉实际存在的变体。
            # 放在末尾是有意的——独立 MinGW-w64 与 UCRT64 的候选优先命中。
            names.append(msvcrt_name)
        return names

    if toolchain == 'mingw':
        if mingw_variant in MINGW_VARIANTS:
            names = _mingw_names([mingw_variant])
        else:
            names = _mingw_names(list(MINGW_VARIANTS))
    elif toolchain == 'msvc':
        names = [msvc_name]
    else:
        # 工具链未知：先按 MSVC 再按 MinGW 依次尝试
        names = [msvc_name] + _mingw_names(list(MINGW_VARIANTS))
    return names


def _sdl_variant_name(config, arch_tag, toolchain=None, mingw_variant=None,
                      md_mode=False, msys2_env=None, windows=None):
    """SDL3 变体前缀目录名（Windows），与 cmake/duilib_sdl_variants.cmake 一致。

    每个变体目录都是完整安装前缀（<deps-root>/SDL3/<variant>）：MSVC 按
    架构/配置/运行库区分（msvc.<arch>.<debug|release>[.mdd|.md]）；MinGW
    复用 Skia 的 release 变体名（MinGW 的 CRT 由工具链决定，Debug/Release
    共用同一份静态库）。非 Windows 返回空串，表示沿用 <deps-root>/SDL3 单前缀。

    该规则必须与 CMake 侧同步（build/testing/test_cmake_scripts.py 逐项比对）。
    """
    if not (is_windows_host() if windows is None else windows):
        return ''
    if toolchain == 'mingw':
        # SDL3 的 MinGW 产物只有 release 一份：取 Skia release 候选的第一项，
        # 保证 msvcrt / UCRT64 / 独立 MinGW 的目录命名与 Skia 完全一致。
        # windows 必须一路传下去：调用方显式传入 windows=True（跨宿主判断/测试）时，
        # is_windows_host() 仍返回 False，否则会取到非 Windows 的 llvm/gcc 名字。
        names = _skia_candidate_names('Release', arch_tag, 'mingw', mingw_variant,
                                      False, msys2_env, windows=True)
        return names[0]
    is_debug = str(config).lower() == 'debug'
    name = 'msvc.%s.%s' % (arch_tag, 'debug' if is_debug else 'release')
    if md_mode:
        name += '.mdd' if is_debug else '.md'
    return name


def resolve_skia_lib_dir(explicit_dir, config, arch_tag, toolchain=None,
                         mingw_variant=None, md_mode=False, windows=None):
    """解析 Skia 库目录。显式指定优先，否则按平台/配置/工具链探测。

    MSYS2 的 llvm.<arch>.release 与 MSVC 目录同名，因此除目录名外还要检查目录
    内容（.a / .lib），否则会把 MSVC 的 Skia 打进 MinGW 包。
    windows 为空时按宿主判断（显式传入只为测试可在任意平台跑）。
    """
    if explicit_dir:
        path = explicit_dir if os.path.isabs(explicit_dir) \
            else os.path.join(REPO_ROOT, explicit_dir)
        if not os.path.isdir(path):
            raise PackageError(T('pkg.skia_dir_missing') % path)
        if toolchain in ('mingw', 'msvc') and not _skia_dir_has_libs(path, toolchain):
            raise PackageError(
                T('pkg.skia_dir_toolchain_mismatch')
                % ('/'.join(_skia_lib_exts(toolchain)), toolchain, path))
        if toolchain == 'mingw' and mingw_variant:
            base = os.path.basename(os.path.normpath(path))
            match = re.match(r'(?:mingw64-)?(gcc|llvm)\.', base)
            if match and match.group(1) != mingw_variant:
                raise PackageError(
                    T('pkg.skia_dir_mingw_mismatch')
                    % (match.group(1), mingw_variant, path))
        return path

    out_dir = os.path.join(SKIA_SRC_ROOT, 'out')
    candidates = [os.path.join(out_dir, name) for name in
                  _skia_candidate_names(config, arch_tag, toolchain, mingw_variant,
                                        md_mode, windows=windows)]

    # 按目录内容过滤：目录名相同但库类型不符的候选（如 MSVC 的 .lib）直接跳过
    for path in candidates:
        if _skia_dir_has_libs(path, toolchain):
            return path

    available = []
    if os.path.isdir(out_dir):
        available = sorted(d for d in os.listdir(out_dir)
                           if os.path.isdir(os.path.join(out_dir, d)))
    raise PackageError(T('pkg.skia_dir_not_found')
                       % (', '.join(candidates),
                          ', '.join(available) if available else T('pkg.none')))


# Windows SDL3 库文件 → 是否还需要同前缀的 bin/SDL3.dll。
# dll_mode 为 True 时只认共享导入库；False 时只认静态库；None（测试/未知）
# 时两种都探测，优先共享（命名规则与 CMake 侧一致）。
_SDL_LIB_FILES_SHARED = {
    'msvc': (('SDL3.lib', True),),
    'mingw': (('libSDL3.dll.a', True),),
}
_SDL_LIB_FILES_STATIC = {
    'msvc': (('SDL3-static.lib', False),),
    'mingw': (('libSDL3.a', False),),
}
_SDL_LIB_FILES_ANY = (('SDL3.lib', True), ('libSDL3.dll.a', True),
                      ('SDL3-static.lib', False), ('libSDL3.a', False))


def _sdl_lib_files(toolchain, dll_mode=None):
    if dll_mode is None:
        return _SDL_LIB_FILES_ANY
    table = _SDL_LIB_FILES_SHARED if dll_mode else _SDL_LIB_FILES_STATIC
    return table.get(toolchain, tuple(
        entry for files in table.values() for entry in files))


def _sdl_prefix_lib(prefix, toolchain, dll_mode=None):
    """在安装前缀里找一个可打包的 SDL3 库，返回 (名称, 是否需要 DLL, 完整路径) 或 None。"""
    lib_dir = os.path.join(prefix, 'lib')
    for name, needs_dll in _sdl_lib_files(toolchain, dll_mode):
        full = os.path.join(lib_dir, name)
        if os.path.isfile(full):
            return name, needs_dll, full
    return None


def _sdl_prefix_candidates(config, arch_tag, toolchain=None, mingw_variant=None,
                           md_mode=False, root=None):
    """SDL3 安装前缀候选（顺序即优先级，最后一项为 <root> 单前缀回退）。

    MSVC 只有一个变体名（msvc.<arch>.<debug|release>[.mdd|.md]）；MinGW 的变体
    名来自 Skia 的 release 候选（deps 按同一规则安装）。两侧的 MSYS2 判定
    口径已统一（都依据编译器安装位置），但仍逐个尝试候选：直接运行 pack.py 时
    PATH 上可能没有 MSYS2 编译器（从 cmd/PowerShell 打包），候选末尾的
    gcc.msvcrt.<arch>.release 兜底才能命中 deps 实际安装的 msvcrt 变体。
    """
    names = []
    if toolchain == 'mingw':
        names = _skia_candidate_names('Release', arch_tag, 'mingw', mingw_variant,
                                      False, None, windows=True)
    else:
        variant = _sdl_variant_name(config, arch_tag, toolchain, mingw_variant,
                                    md_mode, windows=True)
        if variant:
            names = [variant]
    root = SDL3_SRC_ROOT if root is None else str(root)
    dirs = []
    for name in names:
        path = os.path.join(root, name)
        if path not in dirs:
            dirs.append(path)
    dirs.append(root)
    return dirs


def resolve_sdl_prefix(explicit_dir, config, arch_tag, toolchain=None,
                       mingw_variant=None, md_mode=False, windows=None,
                       dll_mode=None):
    """解析 SDL3 安装前缀（完整安装目录：include/、lib/、share/licenses）。

    显式 --sdl-dir 视为自备的单前缀；默认在 <deps-root>/SDL3 下按 Windows 的
    “架构 × 配置 × 运行库”变体子目录解析（<root>/<variant>），变体不完整时
    回退 <root>（兼容旧布局与单前缀）。dll_mode 决定期望的库类型：
    True 只认共享导入库，False 只认静态库，None 两种都探测。
    命名规则与 cmake/duilib_sdl_variants.cmake 一致
    （build/testing/test_cmake_scripts.py 逐项比对）。
    """
    if explicit_dir:
        path = explicit_dir if os.path.isabs(explicit_dir) \
            else os.path.join(REPO_ROOT, explicit_dir)
        if not os.path.isdir(path):
            raise PackageError(T('pkg.sdl_dir_missing') % path)
        return path

    windows = is_windows_host() if windows is None else windows
    root = SDL3_SRC_ROOT
    if not os.path.isdir(root):
        raise PackageError(T('pkg.sdl_dir_missing') % root)
    # 非 Windows 与未知架构（如测试直接调用）沿用单前缀
    if not windows or not arch_tag:
        return root

    candidates = _sdl_prefix_candidates(config, arch_tag, toolchain,
                                        mingw_variant, md_mode)
    for path in candidates:
        if _sdl_prefix_lib(path, toolchain, dll_mode):
            return path
    raise PackageError(T('pkg.sdl_libs_missing')
                       % (' / '.join(_rel(path) for path in candidates),
                          ', '.join(n for n, _ in _sdl_lib_files(toolchain, dll_mode))))


def collect_sdl(collector, sdl_dir, config, with_sdl, arch_tag=None,
                toolchain=None, mingw_variant=None, md_mode=False, dll_mode=None):
    """收集 SDL3 库、头文件与许可证（P4-B3/B4）。

    Windows 默认不打包，仅 --with-sdl 时收集；Unix 始终收集。
    默认在 <deps-root>/SDL3 下按变体前缀解析（<root>/<variant>，每个变体都是
    完整安装前缀；静态模式为 SDL3-static.lib/libSDL3.a，DLL 模式为共享导入库
    与 bin/SDL3.dll）；--sdl-dir 视为显式单前缀。
    """
    is_windows = is_windows_host()
    if is_windows and not with_sdl:
        return 0

    root = resolve_sdl_prefix(sdl_dir, config, arch_tag, toolchain,
                              mingw_variant, md_mode, dll_mode=dll_mode)

    count = 0
    if is_windows:
        # 按构建模式探测：静态模式只认 SDL3-static.lib / libSDL3.a；
        # DLL 模式只认 SDL3.lib / libSDL3.dll.a（需要 bin/SDL3.dll）。
        chosen = _sdl_prefix_lib(root, toolchain, dll_mode)
        if chosen is None:
            raise PackageError(T('pkg.sdl_libs_missing')
                               % (_rel(root),
                                  ', '.join(n for n, _ in
                                            _sdl_lib_files(toolchain, dll_mode))))
        name, needs_dll, full = chosen
        if collector.add('lib/' + name, full):
            count += 1
        # 动态导入库必须有运行期 DLL，否则下游能链接但运行失败。
        if needs_dll:
            dll = os.path.join(root, 'bin', 'SDL3.dll')
            if os.path.isfile(dll):
                if collector.add('bin/SDL3.dll', dll):
                    count += 1
            else:
                collector.warn(T('pkg.sdl_dll_missing')
                               % _rel(dll), critical=True)
    else:
        lib_dirs = [os.path.join(root, 'lib64'), os.path.join(root, 'lib')]
        found = False
        for lib_dir in lib_dirs:
            if not os.path.isdir(lib_dir):
                continue
            for name in sorted(os.listdir(lib_dir)):
                full = os.path.join(lib_dir, name)
                if not os.path.isfile(full):
                    continue
                low = name.lower()
                if not (low.startswith('libsdl3') and
                        ('.so' in low or low.endswith('.dylib'))):
                    continue
                if collector.add('lib/' + name, full):
                    count += 1
                found = True
            if found:
                break
        if not found:
            raise PackageError(T('pkg.sdl_shared_missing') % ', '.join(lib_dirs))

    count += _collect_tree(collector, os.path.join(root, 'include', 'SDL3'),
                           'include/SDL3')
    # SDL3 的 CMake 安装把许可证放在 share/licenses/SDL3；兼容旧布局 licenses/SDL3
    lic_root = os.path.join(root, 'licenses')
    if not os.path.isdir(os.path.join(lic_root, 'SDL3')):
        alt_root = os.path.join(root, 'share', 'licenses')
        if os.path.isdir(os.path.join(alt_root, 'SDL3')):
            lic_root = alt_root
    count += _collect_tree(collector, os.path.join(lic_root, 'SDL3'),
                           'LICENSES/SDL3')
    return count


def collect_webview2_loader(collector, arch_tag, toolchain=None):
    """收集 WebView2 loader 库（默认随包，P4-B4/Q11）。

    MinGW 只收动态 loader 的导入库（WebView2Loader.dll.lib，GNU ld 可用）；
    WebView2LoaderStatic.lib 是 MSVC 静态库，MinGW 无法链接，不随包。
    """
    if not is_windows_host():
        return 0
    arch_dir = {'x64': 'x64', 'x86': 'x86'}.get(arch_tag)
    count = 0
    if arch_dir is None:
        collector.warn(T('pkg.webview2_loader_arch_skipped') % arch_tag)
        return count
    root = os.path.join(WEBVIEW2_NATIVE_DIR, arch_dir)
    lib_names = (('WebView2Loader.dll.lib',) if toolchain == 'mingw'
                 else ('WebView2Loader.dll.lib', 'WebView2LoaderStatic.lib'))
    for name in lib_names:
        full = os.path.join(root, name)
        if os.path.isfile(full):
            if collector.add('lib/' + name, full):
                count += 1
        else:
            collector.warn(T('pkg.webview2_loader_missing') % _rel(full))
    # 动态 loader 的运行期 DLL：SDK-only 包也必须自带，否则 CMake 构建的下游
    # 在运行期找不到 WebView2Loader.dll。
    dll = os.path.join(root, 'WebView2Loader.dll')
    if os.path.isfile(dll):
        if collector.add('bin/WebView2Loader.dll', dll):
            count += 1
    else:
        collector.warn(T('pkg.webview2_loader_missing') % _rel(dll))
    return count


def collect_duilib_runtime_dll(collector, arch_tag, config):
    """收集 DLL 模式下的 duilib 运行库（bin/duilib*.dll）。

    命名与 msvc/PropertySheets/DuilibSettings.props 及 CMake 的
    DUILIB_DLL 模式一致：x64/arm64 为 duilib[_d].dll，x86（VS 的 Win32）
    为 duilib32[_d].dll。此时 lib/ 下是同名导入库，下游运行必须带上该 DLL。
    静态库模式没有该文件，返回 0，不告警。
    """
    if not is_windows_host():
        return 0
    base = 'duilib32' if arch_tag == 'x86' else 'duilib'
    if config == 'Debug':
        base += '_d'
    full = os.path.join(BIN_DIR, base + '.dll')
    if not os.path.isfile(full):
        return 0
    # 交叉出包（例如在 x64 主机的 bin/ 里已有 DLL 时打 arm64 包）必须校验
    # 实际架构，否则会把主机架构的 DLL 静默放进目标架构的包。
    machine = pe_machine(full)
    expected = PE_MACHINE_BY_ARCH.get(arch_tag)
    if machine is not None and expected is not None and machine != expected:
        collector.warn(T('pkg.dll_arch_mismatch')
                       % (base, machine, arch_tag))
        return 0
    return 1 if collector.add('bin/%s.dll' % base, full) else 0


def duilib_runtime_dll(arch_tag, config):
    """返回本次打包对应的 duilib 运行期 DLL（DLL 模式）；不存在时返回 None。

    命名规则与 MSBuild/CMake 一致：x64/arm64 为 duilib[_d].dll，x86 为
    duilib32[_d].dll；按配置精确匹配，避免另一种配置遗留的 DLL 被误用。
    """
    base = 'duilib32' if arch_tag == 'x86' else 'duilib'
    if str(config).lower() == 'debug':
        base += '_d'
    path = os.path.join(REPO_ROOT, 'bin', base + '.dll')
    return path if os.path.isfile(path) else None


def binary_references_dll(path, dll_name):
    """粗略检查 PE 文件的导入表是否包含某个 DLL（DLL 名以 ASCII 存在导入表）。"""
    try:
        with open(path, 'rb') as handle:
            data = handle.read()
    except OSError:
        return False
    return dll_name.lower().encode('ascii') in data.lower()


# DLL 模式下的 SDL 支持只能从产物本身确认：lib/ 里有没有 SDL 库取决于打包
# 参数（--with-sdl），不能代表 duilib.dll 的真实功能；SDL3 的静态/共享形态也
# 无法从库文件名反推。
# WindowBase::GetVideoDriverName() 仅在 DUILIB_BUILD_FOR_SDL 时编译，其导出名
# 稳定存在于 DLL 的导出表中，可作为可靠标记。
SDL_EXPORT_MARKER = '?GetVideoDriverName@WindowBase@ui@@'
CEF_EXPORT_MARKER = '@CefControl@ui@@'


def duilib_dll_in_collector(collector):
    """返回本次包内收集到的 duilib 运行期 DLL 的绝对路径（DLL 模式）。"""
    for rel, abs_path in collector.items:
        if not rel.startswith('bin/') or rel.count('/') != 1:
            continue
        name = rel.rsplit('/', 1)[-1].lower()
        if name.startswith('duilib') and name.endswith('.dll'):
            return abs_path
    return None


def dll_built_with_sdl(dll_path):
    """duilib DLL 是否以 SDL 支持编译；无法判断时返回 None。"""
    if not dll_path:
        return None
    return binary_references_dll(dll_path, SDL_EXPORT_MARKER)


def collect_jpeg_turbo(collector, arch_tag, toolchain=None, dll_mode=False,
                       config='Release'):
    """收集 libjpeg-turbo（仅 Windows MSVC，P4-B4/Q12）。

    头文件只在库内部使用，不对外转发（图片解码头文件不打包）。
    静态模式随包 turbojpeg-static.lib：它是 MSVC 静态库，MinGW 无法链接；
    MinGW 构建也不使用它，因此 MinGW 包不收集，避免给下游一个不可用的库。
    DLL 模式只有 duilib DLL 实际导入了 turbojpeg.dll 时才收集该运行期 DLL；
    不再随包静态库（避免误链 /MT 产物触发 LNK4098）。CMake 构建当前不启用
    libjpeg-turbo，因此也不会被误标记为支持 JPEG。
    """
    if not is_windows_host():
        return 0
    if toolchain == 'mingw':
        return 0
    arch_dir = {'x64': 'x64', 'x86': 'x86', 'arm64': 'arm64'}.get(arch_tag)
    count = 0
    if arch_dir is None:
        collector.warn(T('pkg.jpeg_upstream_unsupported') % arch_tag)
        return count
    root = os.path.join(JPEG_TURBO_DIR, 'libjpeg-turbo6-win-vc-%s' % arch_dir)
    if dll_mode:
        runtime = duilib_runtime_dll(arch_tag, config)
        if runtime is None:
            collector.warn(T('pkg.jpeg_runtime_unknown'))
            return count
        if not binary_references_dll(runtime, 'turbojpeg.dll'):
            return count
        dll = os.path.join(root, 'bin', 'turbojpeg.dll')
        if os.path.isfile(dll):
            if collector.add('bin/turbojpeg.dll', dll):
                count += 1
        else:
            collector.warn(T('pkg.turbojpeg_dll_missing') % _rel(dll))
        return count
    lib = os.path.join(root, 'lib', 'turbojpeg-static.lib')
    if os.path.isfile(lib):
        if collector.add('lib/turbojpeg-static.lib', lib):
            count += 1
    else:
        collector.warn(T('pkg.turbojpeg_static_missing') % _rel(lib))
    return count


def collect_cef(collector, sys_tag, arch_tag, cef_version):
    """收集 CEF 开发包：头文件 + 链接库（wrapper 在 collect_libs 中）。

    Windows：`libcef.lib` 导入库放入 lib/，运行时由 collect_cef_runtime 收集。
    Linux：`libcef.so` 同时是链接库与运行库，只在 bin/libcef_linux/ 保留一份，
    避免重复打包上百 MB；下游链接时把该目录加入库搜索路径（见 MANIFEST）。
    macOS：CEF 开发文件与运行时不随包（运行时以 .app 内嵌 Framework 提供），
    `--with-cef` 只控制 CEF 示例 App Bundle 是否打包，见 collect_examples()。
    """
    if sys_tag == 'macos':
        collector.warn(T('pkg.cef_macos_not_collected'))
        return 0
    if sys_tag not in ('win', 'linux'):
        raise PackageError(T('pkg.cef_platform_unsupported'))

    src_name = cef_src_name(sys_tag, cef_version)
    src_root = os.path.join(CEF_DIR, src_name)
    if not os.path.isdir(src_root):
        raise PackageError(T('pkg.cef_source_missing') % _rel(src_root))

    count = 0
    if sys_tag == 'win':
        # 上游为 Windows 提供 x64/Win32/arm64 三套预编译包（默认版本与 109 都有）。
        arch_dir = {'x64': 'x64', 'x86': 'Win32',
                    'arm64': 'arm64'}.get(arch_tag)
        if arch_dir is None:
            raise PackageError(T('pkg.cef_windows_binary_missing') % arch_tag)
        lib = os.path.join(src_root, 'lib', arch_dir, 'libcef.lib')
        if not os.path.isfile(lib):
            raise PackageError(T('pkg.missing') % _rel(lib))
        if collector.add('lib/libcef.lib', lib):
            count += 1
    elif sys_tag == 'linux':
        so = os.path.join(BIN_DIR, src_name, 'libcef.so')
        if not os.path.isfile(so):
            raise PackageError(
                T('pkg.cef_binary_missing') % (_rel(so), src_name))

    count += _collect_tree(collector, os.path.join(src_root, 'include'),
                           'include/duilib/third_party/libcef/%s/include' % src_name)
    return count


def collect_cef_runtime(collector, sys_tag, arch_tag, cef_version):
    """收集 CEF 运行时（--with-cef 时随包）。

    运行时按“可执行文件目录 + 固定子目录”被加载：
      Windows：<exe>/libcef_win[/_109]/{x64,Win32,arm64}/
      Linux：  <exe>/libcef_linux/（扁平结构，libcef.so 与资源文件同级）
    包内保持仓库 bin/ 下的同一相对结构（bin/libcef_win[_109]/<arch>/、
    bin/libcef_linux/），示例程序放在 bin/ 时可直接启动，下游把该子目录
    整体复制到可执行文件同级即可。
    macOS 的运行时以 .app 内嵌 Framework 提供，不随 SDK 包收集；该平台的
    --with-cef 仅控制 CEF 示例 Bundle 是否打包。
    """
    if sys_tag == 'macos':
        return 0
    if sys_tag not in ('win', 'linux'):
        return 0

    src_name = cef_src_name(sys_tag, cef_version)
    if sys_tag == 'linux':
        src_root = os.path.join(BIN_DIR, src_name)
        dst_prefix = 'bin/%s/' % src_name
    else:
        arch_dir = CEF_RUNTIME_ARCH_DIRS.get(arch_tag)
        if arch_dir is None:
            collector.warn(T('pkg.cef_runtime_arch_skipped') % arch_tag,
                           critical=True)
            return 0
        src_root = os.path.join(BIN_DIR, src_name, arch_dir)
        dst_prefix = 'bin/%s/%s/' % (src_name, arch_dir)

    if not os.path.isdir(src_root):
        collector.warn(T('pkg.cef_runtime_missing') % _rel(src_root),
                       critical=True)
        return 0

    count = 0
    for abs_path, rel in iter_files(src_root):
        if os.path.splitext(rel)[1].lower() in CEF_RUNTIME_EXCLUDE_SUFFIXES:
            continue
        if collector.add(dst_prefix + rel, abs_path):
            count += 1
    return count


def _resource_rel_ok(rel, with_examples):
    """判断 resources 内的相对路径是否应打包。"""
    base = rel.rsplit('/', 1)[-1]
    if base in EXCLUDED_RESOURCE_FILES:
        return False
    if with_examples:
        return True
    # 关闭时：themes/default/ 下只保留 public/ 与 global.xml
    prefix = EXAMPLE_THEME_DIR.replace(os.sep, '/') + '/'
    if rel.startswith(prefix):
        sub = rel[len(prefix):]
        if '/' in sub:
            return sub.split('/', 1)[0] in EXAMPLE_THEME_KEEP_DIRS
        return sub in EXAMPLE_THEME_KEEP_FILES
    return True


def collect_resources(collector, with_examples):
    if not os.path.isdir(RESOURCES_DIR):
        collector.warn(T('pkg.resources_missing') % RESOURCES_DIR,
                       critical=True)
        return 0
    count = 0
    for abs_path, rel in iter_files(RESOURCES_DIR):
        if not _resource_rel_ok(rel, with_examples):
            continue
        if collector.add('bin/resources/' + rel, abs_path):
            count += 1
    return count


def collect_licenses(collector, skia_lib_dir):
    if not os.path.isdir(LICENSES_DIR):
        collector.warn(T('pkg.licenses_missing') % LICENSES_DIR)
        return 0
    count = 0
    for abs_path, rel in iter_files(LICENSES_DIR):
        if collector.add('LICENSES/' + rel, abs_path):
            count += 1
    # 仓库根的 LICENSE 也放进包
    root_license = os.path.join(REPO_ROOT, 'LICENSE')
    if os.path.isfile(root_license):
        collector.add('LICENSE', root_license)
        count += 1
    # 第三方声明汇总（合规要求：包内必须带中英文两份）
    for notices_name in ('THIRD-PARTY-NOTICES.md', 'THIRD-PARTY-NOTICES.en.md'):
        notices = os.path.join(REPO_ROOT, notices_name)
        if os.path.isfile(notices):
            if collector.add(notices_name, notices):
                count += 1
        else:
            collector.warn(T('pkg.notices_missing') % notices)
    # Skia 的许可证不在本仓库内（Skia 源码树同级）；仓库 licenses/ 已有时不重复
    skia_root = os.path.dirname(os.path.dirname(skia_lib_dir))
    skia_license = os.path.join(skia_root, 'LICENSE')
    has_skia_license = any(r.startswith('LICENSES/skia') for r, _ in collector.items)
    if not has_skia_license and os.path.isfile(skia_license):
        if collector.add('LICENSES/skia/LICENSE', skia_license):
            count += 1
    elif not has_skia_license:
        collector.warn(T('pkg.skia_license_missing') % skia_license)
    return count


def collect_docs(collector):
    """把 docs/ 顶层文档渲染为包内虚拟文件，并修正指向源码的链接。

    只取一级文件，跳过 DOC_EXCLUDE_FILES 中的维护文档。文档里有大量
    指向源码树的相对链接，打包后源码不存在，因此按实际收集结果改写：
      - ../duilib/xxx      -> ../include/duilib/xxx（该头文件随包时）
      - ../../bin/resources -> ../bin/resources（资源位于包内 bin/ 下）
    目标不在包内的链接（.cpp、examples/、build/、未打包的内部头文件）
    去掉链接，只保留显示文字，避免包内出现断链。
    """
    if not os.path.isdir(DOCS_DIR):
        collector.warn(T('pkg.docs_missing') % DOCS_DIR)
        return {}

    doc_names = []
    for name in sorted(os.listdir(DOCS_DIR)):
        if name in DOC_EXCLUDE_FILES:
            continue
        if os.path.isfile(os.path.join(DOCS_DIR, name)):
            doc_names.append(name)

    # 链接目标是否在包内：已收集的实体文件 + 即将生成的文档本身。
    packaged = {rel for rel, _abs in collector.items}
    packaged.update('docs/' + name for name in doc_names)

    virtual = {}
    for name in doc_names:
        text = _read_text(os.path.join(DOCS_DIR, name))
        virtual['docs/' + name] = _rewrite_doc_links(text, packaged)
    return virtual


_DOC_LINK_RE = re.compile(r'\[([^\]]*)\]\(([^)\s]+)(\s+"[^"]*")?\)')


def _read_text(path):
    """按 UTF-8 读取文本，去掉 BOM 并统一换行，保证 zip/tar 的摘要一致。"""
    with open(path, 'rb') as f:
        data = f.read()
    return data.decode('utf-8-sig').replace('\r\n', '\n').replace('\r', '\n')


def _resolve_doc_link(url, packaged):
    """把文档中的相对链接映射到包内路径。

    返回 (动作, 新地址)：keep 原样保留；rewrite 改写；drop 删除链接。
    """
    target, sep, fragment = url.partition('#')
    suffix = ('#' + fragment) if sep else ''
    if not target or url.startswith(('http://', 'https://', 'mailto:')):
        return 'keep', url

    if target.startswith('../duilib/'):
        rest = target[len('../'):]
        pkg = 'include/' + rest
        new_url = '../include/' + rest + suffix
    elif target.startswith('../bin/resources/'):
        # 包内资源同样位于 bin/ 下，链接保持不变。
        pkg = target[len('../'):]
        new_url = url
    elif target.startswith('../../bin/resources/'):
        rest = target[len('../../bin/resources/'):]
        pkg = 'bin/resources/' + rest
        new_url = '../bin/resources/' + rest + suffix
    elif target.startswith('../'):
        # 源码树中的其它目录（examples/、build/、README），包内不存在。
        return 'drop', url
    elif target.startswith('./'):
        pkg = 'docs/' + target[2:]
        new_url = url
    else:
        # 文档内其它相对路径（如 Tools/lint_xml.py、schema/*.xsd）同理：
        # 只有确实随包时才保留，否则去掉链接，避免包内断链。
        pkg = 'docs/' + target
        new_url = url

    if pkg not in packaged:
        return 'drop', url
    return ('keep', url) if new_url == url else ('rewrite', new_url)


def _rewrite_doc_links(text, packaged):
    """改写文档中的 Markdown 链接；目标缺失时退化为纯文字。"""
    def repl(match):
        label, url, title = match.group(1), match.group(2), match.group(3) or ''
        action, new_url = _resolve_doc_link(url, packaged)
        if action == 'keep':
            return match.group(0)
        if action == 'rewrite':
            return '[%s](%s%s)' % (label, new_url, title)
        return label

    return _DOC_LINK_RE.sub(repl, text)


def _read_build_stamp(name):
    """读取 CMake 在链接后写入的构建配置标记（bin/.build-config/<目标>）。

    Debug 与 Release 的示例程序同名，切换配置后若没有全部重新链接，bin/ 里会混有
    另一种配置的二进制。有标记时可以明确判断；旧版本构建把标记写在
    bin/<目标>.build-config，仍兼容读取；都没有则返回 None，由调用方按“无法确认”
    处理。
    """
    candidates = [name]
    if name.endswith('.app'):
        # macOS 的示例是 cef.app 目录，CMake 目标名为 cef
        candidates.append(name[:-4])
    elif name.lower().endswith('.exe'):
        # Windows 的示例文件是 basic.exe，CMake 目标名为 basic
        candidates.append(name[:-4])
    for stem in candidates:
        paths = [os.path.join(BIN_DIR, '.build-config', stem),
                 os.path.join(BIN_DIR, stem + '.build-config')]
        for path in paths:
            if not os.path.isfile(path):
                continue
            try:
                with open(path, 'r', encoding='utf-8', errors='replace') as fp:
                    value = fp.read().strip()
            except OSError:
                return None
            return value or None
    return None


def collect_examples(collector, config, is_windows, with_cef=True, is_macos=False,
                     arch_tag=None):
    """收集示例程序可执行文件与运行时 dll。

    Release 包跳过 VS 的 Debug 可执行文件（*_d.exe）；Debug 包因 CMake 的
    Debug exe 与 Release 同名，无法从文件名区分，改为读取构建时写入的
    `bin/.build-config/<目标>` 标记：与目标配置不符的直接跳过，缺少标记的告警提示。
    未打包 CEF 模块（with_cef=False）时跳过 cef/CefBrowser，避免包内留下
    缺少 libcef 运行时、必然启动失败的示例。
    macOS 的 CEF 示例是 App Bundle（bin/cef.app、bin/CefBrowser.app 目录），
    整个目录（含 Contents/ 下的可执行文件、Framework、Helper、资源）一并收集；
    未打包 CEF 时同样跳过。
    运行时 dll 仅 Windows 收集（此处只有 WebView2Loader.dll；
    duilib 与 SDL3 的运行的 DLL 由各自 collect 函数收集）。
    Windows 的 bin/ 被多个架构共用：PE 架构与 arch_tag 不一致的 exe/dll
    会造成包内程序与 SDK 库架构不符，直接按关键告警拦截。
    """
    if not os.path.isdir(BIN_DIR):
        collector.warn(T('pkg.bin_dir_missing') % BIN_DIR, critical=True)
        return 0
    count = 0
    exe_count = 0
    skipped_debug = []
    skipped_cef = []
    skipped_arch = []
    skipped_config = []
    unverified = []
    for name in sorted(os.listdir(BIN_DIR)):
        full = os.path.join(BIN_DIR, name)
        if os.path.isdir(full):
            # macOS 的示例可以是 .app Bundle（CEF 示例或普通示例），逐文件收集
            # 以保留 Contents/ 结构；CEF 示例在未加 --with-cef 时跳过。
            if not (is_macos and name.endswith('.app')):
                continue
            if not with_cef and is_cef_example(name):
                skipped_cef.append(name)
                continue
            stamp = _read_build_stamp(name)
            if stamp and stamp.lower() != config.lower():
                skipped_config.append('%s(%s)' % (name, stamp))
                continue
            if not stamp:
                unverified.append(name)
            added = 0
            for abs_path, rel in iter_files(full):
                if collector.add('bin/%s/%s' % (name, rel), abs_path):
                    added += 1
            if added:
                count += added
                exe_count += 1
            continue
        if not os.path.isfile(full):
            continue
        low = name.lower()
        if low.endswith('.dll'):
            if is_windows and name in INCLUDE_RUNTIME_DLLS:
                if arch_tag and not pe_arch_matches(full, arch_tag):
                    skipped_arch.append(name)
                    continue
                if collector.add('bin/' + name, full):
                    count += 1
            continue
        if is_windows:
            if not low.endswith('.exe'):
                continue
            if config == 'Release' and low.endswith('_d.exe'):
                skipped_debug.append(name)
                continue
            if arch_tag and not pe_arch_matches(full, arch_tag):
                skipped_arch.append(name)
                continue
        elif '.' in name or not os.access(full, os.X_OK):
            # Unix 示例程序没有扩展名，用可执行位识别，顺带排除 .so/.zip 等文件
            continue
        if not with_cef and is_cef_example(name):
            skipped_cef.append(name)
            continue
        stamp = _read_build_stamp(name)
        if stamp and stamp.lower() != config.lower():
            skipped_config.append('%s(%s)' % (name, stamp))
            continue
        if not stamp:
            unverified.append(name)
        if collector.add('bin/' + name, full):
            count += 1
            exe_count += 1
    if skipped_config:
        collector.warn(T('pkg.examples_other_config')
                       % ', '.join(skipped_config))
    if config == 'Debug' and unverified:
        collector.warn(T('pkg.examples_unknown_config')
                       % (T('pkg.build_config_stamp'), ', '.join(unverified)))
    if skipped_debug:
        collector.warn(T('pkg.debug_examples_skipped') % ', '.join(skipped_debug))
    if skipped_cef:
        collector.warn(T('pkg.cef_examples_skipped')
                       % ', '.join(skipped_cef))
    if skipped_arch:
        # bin/ 由多个架构共用；把别的架构的 exe/dll 打进包会让下游启动失败
        collector.warn(T('pkg.examples_arch_mismatch')
                       % (_rel(BIN_DIR), arch_tag, ', '.join(skipped_arch)),
                       critical=True)
    if exe_count == 0:
        collector.warn(T('pkg.examples_missing')
                       % _rel(BIN_DIR), critical=True)
    return count


# --------------------------------------------------------------------------
# 下游接入文件（VS property sheet / CMake package）
# --------------------------------------------------------------------------

def _render_template(rel_path, mapping):
    """读取 packaging/ 下的模板并替换 @KEY@ 占位符。

    模板缺失、或替换后仍有占位符，都视为打包错误：宁可失败，
    也不要把带 @...@ 的半成品 property sheet / CMake 文件发给下游。
    """
    path = os.path.join(PACKAGING_DIR, rel_path.replace('/', os.sep))
    if not os.path.isfile(path):
        raise PackageError(T('pkg.template_missing')
                           % _rel(path))
    with io.open(path, 'r', encoding='utf-8-sig') as f:
        text = f.read()
    for key, value in mapping.items():
        text = text.replace('@%s@' % key, str(value))
    leftover = re.findall(r'@[A-Z0-9_]+@', text)
    if leftover:
        raise PackageError(T('pkg.template_placeholder')
                           % (rel_path, ', '.join(sorted(set(leftover)))))
    return text


def _with_bom(text):
    """VS 读取 UTF-8 属性表时带 BOM 最稳妥（中文注释不会变乱码）。"""
    return u'\ufeff' + text


def _package_lib_names(collector):
    return set(rel.rsplit('/', 1)[-1] for rel, _abs in collector.items
               if rel.startswith('lib/'))


def _package_lib_stems(lib_names):
    """库文件名主干：duilib.lib -> duilib，libskia.a -> skia，libSDL3.dll.a -> SDL3。

    只对 .a（Unix/MinGW）去掉 lib 前缀：MSVC 的 libcef_dll_wrapper.lib
    本身就带 lib 前缀，不能误删。
    """
    stems = set()
    for name in lib_names:
        if name.lower().endswith('.a'):
            stem = name[:-2]
            if stem.lower().endswith('.dll'):
                stem = stem[:-4]
            if stem.startswith('lib'):
                stem = stem[3:]
        else:
            stem = os.path.splitext(name)[0]
        stems.add(stem)
    return stems


def build_package_meta(collector, version, sys_tag, arch_tag, config,
                       toolchain, with_cef, cef_version, msvc_runtime,
                       mingw_variant=None, with_sdl=False):
    """汇总发布包的接入元数据（VS props 与 CMake package info 共用）。

    所有特性均以“实际进了包的文件”为准，而不是命令行开关，
    避免声明了 SDL/CEF 但包里没有对应库。DLL 模式例外：是否启用 SDL 必须从
    duilib.dll 本身判断（与静态/共享的链接方式无关），否则下游的 DUILIB_SDL
    宏与 DLL 的真实类布局不一致（Control/WindowBase 含 SDL 专有成员）。
    SDL 的库形态（static/shared）仍按包里实际收集到的库文件判定。
    """
    lib_names = _package_lib_names(collector)
    stems = _package_lib_stems(lib_names)
    # 只收集 bin 根目录下的 DLL：CEF 运行时位于 bin/libcef_win[_109]/<arch>/，
    # 需由下游整体复制，不能把其文件名摊平后当成 bin/<name> 去复制。
    bin_dlls = sorted(rel.rsplit('/', 1)[-1] for rel, _abs in collector.items
                      if rel.startswith('bin/') and rel.count('/') == 1
                      and rel.lower().endswith('.dll'))
    is_dll = any(name.lower().startswith('duilib') for name in bin_dlls)

    sdl_static = ('SDL3-static.lib' in lib_names) or ('libSDL3.a' in lib_names)
    sdl_shared = (('SDL3.lib' in lib_names) or ('libSDL3.dll.a' in lib_names)
                  or any(name.lower().startswith('libsdl3') and
                         ('.so' in name.lower() or name.lower().endswith('.dylib'))
                         for name in lib_names))
    has_sdl = sdl_static or sdl_shared
    sdl_kind = 'static' if sdl_static else ('shared' if sdl_shared else '')

    if is_dll and sys_tag == 'win':
        runtime_dll = duilib_dll_in_collector(collector)
        dll_sdl = dll_built_with_sdl(runtime_dll)
        if dll_sdl is not None:
            if dll_sdl and not with_sdl:
                raise PackageError(
                    T('pkg.dll_sdl_flag_missing'))
            if dll_sdl and not has_sdl:
                # --with-sdl 已收集 SDL 库时不会走到这里。
                raise PackageError(
                    T('pkg.dll_sdl_libs_missing'))
            if not dll_sdl and with_sdl:
                collector.warn(T('pkg.dll_sdl_not_used'))
            has_sdl = dll_sdl
            # 库形态不能跟着“DLL 是否含 SDL”一起拍成 static：DLL 模式的 SDL3 为
            # 共享库，包里是 SDL3.lib + bin/SDL3.dll；静态模式的包才是
            # SDL3-static.lib。下游据此选链接库（nim_duilib.props /
            # nim_duilibConfig.cmake），写错会直接 LNK1104。
            if dll_sdl:
                sdl_kind = 'shared' if sdl_shared else 'static'
            else:
                sdl_kind = ''
        if runtime_dll and binary_references_dll(runtime_dll, 'libcef.dll') \
                and not with_cef:
            collector.warn(T('pkg.dll_cef_flag_missing'))

    # WebView2：MSVC 可用静态或动态 loader；MinGW 只随包动态 loader 的导入库。
    # JPEG：预编译库（静态 turbojpeg-static.lib 或动态 turbojpeg.dll）仅 MSVC
    # 可用，MinGW 包不收集。
    is_msvc = toolchain == 'msvc'
    if is_msvc:
        has_webview2 = ('WebView2LoaderStatic.lib' in lib_names or
                        'WebView2Loader.dll.lib' in lib_names)
    else:
        has_webview2 = (toolchain == 'mingw' and
                        'WebView2Loader.dll.lib' in lib_names)
    # 静态模式看 turbojpeg-static.lib；DLL 模式只有运行期 turbojpeg.dll。
    has_jpeg = is_msvc and (
        any(name.lower().startswith('turbojpeg') for name in lib_names)
        or 'turbojpeg.dll' in bin_dlls)

    cef_wrapper = ''
    cef_src = ''
    has_cef = False
    if with_cef and is_msvc:
        wrapper = CEF_WRAPPER_BY_VERSION[cef_version]
        if 'libcef.lib' in lib_names and wrapper in stems:
            has_cef = True
            cef_wrapper = wrapper
            cef_src = CEF_SRC_BY_VERSION[cef_version]
    elif with_cef and sys_tag == 'linux':
        wrapper = CEF_WRAPPER_BY_VERSION[cef_version]
        # Linux 没有单独的导入库：以运行期 libcef.so 与 wrapper 都在包内为准。
        cef_so = any(rel == 'bin/libcef_linux/libcef.so'
                     for rel, _abs in collector.items)
        # _lib_stems 会去掉 Unix 静态库的 lib 前缀，两种写法都接受。
        if cef_so and (wrapper in stems or wrapper[3:] in stems):
            has_cef = True
            cef_wrapper = wrapper
            cef_src = 'libcef_linux'
    # macOS 不随包 CEF 开发文件与运行时（见 collect_cef），HAS_CEF 恒为 0；
    # 包名的 -cef 只表示 CEF 示例 App Bundle 随包（见 build_package_name 调用处）。

    if sys_tag == 'win' and toolchain == 'msvc':
        if msvc_runtime == 'auto':
            msvc_runtime = 'MD' if is_dll else 'MT'
        else:
            msvc_runtime = msvc_runtime.upper()
    else:
        msvc_runtime = ''

    return {
        'version': version,
        'system': sys_tag,
        'arch': arch_tag,
        'config': config,
        'toolchain': toolchain or '',
        'mingw_variant': mingw_variant or '',
        'is_dll': is_dll,
        'has_sdl': has_sdl,
        'sdl_kind': sdl_kind,
        'has_webview2': has_webview2,
        'has_jpeg': has_jpeg,
        'has_cef': has_cef,
        'cef_src': cef_src,
        'cef_wrapper': cef_wrapper,
        'msvc_runtime': msvc_runtime,
        'runtime_dlls': bin_dlls,
    }


def _build_sdk_props(meta):
    """生成 nim_duilib.sdk.props（MSBuild 可读的包元数据）。"""
    def flag(value):
        return '1' if value else '0'

    lines = [
        '<?xml version="1.0" encoding="utf-8"?>',
        '<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">',
        '    <!-- 由 build/pack.py 生成，勿手工修改。 -->',
        '    <PropertyGroup Label="NimDuilibPackage">',
        '        <NimDuilibPackageVersion>%s</NimDuilibPackageVersion>' % meta['version'],
        '        <NimDuilibPackageConfig>%s</NimDuilibPackageConfig>' % meta['config'],
        '        <NimDuilibPackageArch>%s</NimDuilibPackageArch>' % meta['arch'],
        '        <NimDuilibPackageToolchain>%s</NimDuilibPackageToolchain>' % meta['toolchain'],
        '        <NimDuilibPackageMingwVariant>%s</NimDuilibPackageMingwVariant>' % meta['mingw_variant'],
        '        <NimDuilibPackageIsDll>%s</NimDuilibPackageIsDll>' % flag(meta['is_dll']),
        '        <NimDuilibPackageHasSdl>%s</NimDuilibPackageHasSdl>' % flag(meta['has_sdl']),
        '        <NimDuilibPackageSdlKind>%s</NimDuilibPackageSdlKind>' % meta['sdl_kind'],
        '        <NimDuilibPackageHasWebView2>%s</NimDuilibPackageHasWebView2>' % flag(meta['has_webview2']),
        '        <NimDuilibPackageHasJpeg>%s</NimDuilibPackageHasJpeg>' % flag(meta['has_jpeg']),
        '        <NimDuilibPackageHasCef>%s</NimDuilibPackageHasCef>' % flag(meta['has_cef']),
        '        <NimDuilibPackageCefSrc>%s</NimDuilibPackageCefSrc>' % meta['cef_src'],
        '        <NimDuilibPackageCefWrapper>%s</NimDuilibPackageCefWrapper>' % meta['cef_wrapper'],
        '        <NimDuilibPackageMsvcRuntime>%s</NimDuilibPackageMsvcRuntime>' % meta['msvc_runtime'],
        '        <NimDuilibPackageRuntimeDlls>%s</NimDuilibPackageRuntimeDlls>' % ';'.join(meta['runtime_dlls']),
        '    </PropertyGroup>',
        '</Project>',
        '',
    ]
    return '\n'.join(lines)


def _build_package_info_cmake(meta):
    """生成 nim_duilibPackageInfo.cmake（CMake 可读的包元数据）。"""
    def flag(value):
        return '1' if value else '0'

    lines = [
        '# 由 build/pack.py 生成，勿手工修改。',
        'set(NIM_DUILIB_PACKAGE_VERSION "%s")' % meta['version'],
        'set(NIM_DUILIB_PACKAGE_SYSTEM "%s")' % meta['system'],
        'set(NIM_DUILIB_PACKAGE_ARCH "%s")' % meta['arch'],
        'set(NIM_DUILIB_PACKAGE_CONFIG "%s")' % meta['config'],
        'set(NIM_DUILIB_PACKAGE_TOOLCHAIN "%s")' % meta['toolchain'],
        'set(NIM_DUILIB_PACKAGE_MINGW_VARIANT "%s")' % meta['mingw_variant'],
        'set(NIM_DUILIB_PACKAGE_IS_DLL %s)' % flag(meta['is_dll']),
        'set(NIM_DUILIB_PACKAGE_HAS_SDL %s)' % flag(meta['has_sdl']),
        'set(NIM_DUILIB_PACKAGE_SDL_KIND "%s")' % meta['sdl_kind'],
        'set(NIM_DUILIB_PACKAGE_HAS_WEBVIEW2 %s)' % flag(meta['has_webview2']),
        'set(NIM_DUILIB_PACKAGE_HAS_JPEG %s)' % flag(meta['has_jpeg']),
        'set(NIM_DUILIB_PACKAGE_HAS_CEF %s)' % flag(meta['has_cef']),
        'set(NIM_DUILIB_PACKAGE_CEF_SRC "%s")' % meta['cef_src'],
        'set(NIM_DUILIB_PACKAGE_CEF_WRAPPER "%s")' % meta['cef_wrapper'],
        'set(NIM_DUILIB_PACKAGE_MSVC_RUNTIME "%s")' % meta['msvc_runtime'],
        'set(NIM_DUILIB_PACKAGE_RUNTIME_DLLS "%s")' % ';'.join(meta['runtime_dlls']),
        '',
    ]
    return '\n'.join(lines)


def _build_config_version(meta):
    """生成 nim_duilibConfigVersion.cmake：同主版本、且不高于包版本即兼容。"""
    version = meta['version']
    major = version.split('.')[0]
    lines = [
        '# 由 build/pack.py 生成，勿手工修改。',
        'set(PACKAGE_VERSION "%s")' % version,
        '',
        'if(PACKAGE_FIND_VERSION)',
        '    if(PACKAGE_FIND_VERSION VERSION_GREATER PACKAGE_VERSION)',
        '        set(PACKAGE_VERSION_COMPATIBLE FALSE)',
        '    else()',
        '        set(PACKAGE_VERSION_COMPATIBLE TRUE)',
        '        if(PACKAGE_FIND_VERSION VERSION_EQUAL PACKAGE_VERSION)',
        '            set(PACKAGE_VERSION_EXACT TRUE)',
        '        endif()',
        '        set(_nim_package_major "%s")' % major,
        '        set(_nim_find_major "${PACKAGE_FIND_VERSION_MAJOR}")',
        '        if(NOT _nim_find_major STREQUAL _nim_package_major)',
        '            set(PACKAGE_VERSION_COMPATIBLE FALSE)',
        '        endif()',
        '    endif()',
        'else()',
        '    set(PACKAGE_VERSION_COMPATIBLE TRUE)',
        'endif()',
        '',
    ]
    return '\n'.join(lines)


def collect_integration_files(collector, meta):
    """收集/生成下游接入文件。

    实体文件（Windows manifest）直接进 collector；其余是内存中生成的
    虚拟文件，返回 {包内相对路径: 文本}，由 build_package 写入压缩包。
    """
    count = 0
    virtual = {}

    if meta['system'] == 'win':
        # x64 机器上也能开发 x86/arm64 程序，三份 manifest 都随包，供下游按
        # Platform 选择（props 里按 NimDuilibManifestArch 取对应的那个）。
        for manifest_arch in WINDOWS_MANIFEST_ARCHES:
            manifest_name = 'duilib.%s.manifest' % manifest_arch
            manifest = os.path.join(MSVC_MANIFEST_DIR, manifest_name)
            if os.path.isfile(manifest):
                if collector.add('msvc/manifest/' + manifest_name, manifest):
                    count += 1
            else:
                collector.warn(T('pkg.manifest_missing') % _rel(manifest),
                               critical=True)

    if meta['system'] == 'win' and meta['toolchain'] == 'msvc':
        virtual['msvc/nim_duilib.props'] = _with_bom(
            _render_template('msvc/nim_duilib.props', {}))
        virtual['msvc/nim_duilib.targets'] = _with_bom(
            _render_template('msvc/nim_duilib.targets', {}))
        virtual['msvc/nim_duilib.sdk.props'] = _with_bom(_build_sdk_props(meta))

    cmake_dir = 'lib/cmake/nim_duilib/'
    virtual[cmake_dir + 'nim_duilibConfig.cmake'] = _render_template(
        'cmake/nim_duilibConfig.cmake', {})
    virtual[cmake_dir + 'nim_duilibHelpers.cmake'] = _render_template(
        'cmake/nim_duilibHelpers.cmake', {})
    virtual[cmake_dir + 'nim_duilibPackageInfo.cmake'] = _build_package_info_cmake(meta)
    virtual[cmake_dir + 'nim_duilibConfigVersion.cmake'] = _build_config_version(meta)

    return count, virtual


# --------------------------------------------------------------------------
# 清单与打包
# --------------------------------------------------------------------------

CEF_EXAMPLE_STEMS = ('cef', 'CefBrowser')


def is_cef_example(name):
    """是否为 CEF 示例程序。

    覆盖三种形态：Windows 的 cef.exe/cef_d.exe、Unix 无扩展名的 cef、
    macOS 的 App Bundle 目录 cef.app/CefBrowser.app。
    """
    stem = name
    if stem.lower().endswith('.exe') or stem.lower().endswith('.app'):
        stem = stem[:-4]
    if stem.endswith('_d'):
        stem = stem[:-2]
    return stem in CEF_EXAMPLE_STEMS


def _lib_stems(collector):
    """包内 lib/ 下所有库的文件名主干（Unix/MinGW 去掉 lib 前缀与 .dll 中缀）。"""
    stems = set()
    for rel, _abs in collector.items:
        if not rel.startswith('lib/'):
            continue
        stem = os.path.splitext(rel.rsplit('/', 1)[-1])[0]
        if stem.startswith('lib'):
            stem = stem[3:]
        if stem.lower().endswith('.dll'):
            stem = stem[:-4]
        stems.add(stem)
    return stems


def _lib_filenames(collector):
    """包内 lib/ 下所有库的完整文件名（用于区分静态库与导入库）。"""
    return set(rel.rsplit('/', 1)[-1] for rel, _abs in collector.items
               if rel.startswith('lib/'))


def write_manifest(collector, pkg_root_name, version, sys_tag, arch_tag,
                   config, with_examples, with_sdl, with_cef, cef_version,
                   toolchain=None, virtual_files=None, msvc_runtime=None,
                   package_time=None, mingw_variant=None):
    """生成包内 MANIFEST.txt 与 SHA256SUMS，并固化 SDK 使用契约。

    package_time 为 MANIFEST 里“打包时间”使用的 Unix 时间；None 表示取当前时间。
    调用方应传入与归档一致的确定性时间，否则包摘要不可复现。
    """
    if package_time is None:
        package_time = int(time.time())
    is_windows = sys_tag == 'win'
    is_macos = sys_tag == 'macos'
    is_mingw = toolchain == 'mingw'
    virtual_files = virtual_files or {}
    stems = _lib_stems(collector)
    lib_names = _lib_filenames(collector)
    bin_dlls = [r.split('/', 1)[1] for r, _abs in collector.items
                if r.startswith('bin/') and r.lower().endswith('.dll')]
    has_webview2 = (('WebView2LoaderStatic' in stems) or
                    ('WebView2Loader.dll' in stems) or
                    ('WebView2Loader.dll' in bin_dlls))
    # SDL3 静态库：MSVC 的 SDL3-static.lib 或 MinGW 的 libSDL3.a；
    # 动态库：Windows 的导入库（SDL3.lib / libSDL3.dll.a）或 Unix 的 libSDL3.so*。
    sdl_static = ('SDL3-static.lib' in lib_names) or ('libSDL3.a' in lib_names)
    sdl_dynamic = (('SDL3.lib' in lib_names) or ('libSDL3.dll.a' in lib_names) or
                   any(n.startswith('libSDL3.so') or n.startswith('libSDL3.')
                       and n.endswith('.dylib') for n in lib_names))
    # CEF 运行时保持 bin/libcef_win[_109]/<arch>/ 或 bin/libcef_linux/ 结构，
    # 见 collect_cef_runtime。
    cef_runtime_rel = ''
    if with_cef and is_windows and not is_mingw:
        cef_arch_dir = CEF_RUNTIME_ARCH_DIRS.get(arch_tag)
        if cef_arch_dir:
            cef_runtime_rel = 'bin/%s/%s' % (
                CEF_SRC_BY_VERSION[cef_version], cef_arch_dir)
    elif with_cef and sys_tag == 'linux':
        cef_runtime_rel = 'bin/libcef_linux'
    cef_runtime_present = bool(cef_runtime_rel) and any(
        rel.startswith(cef_runtime_rel + '/') for rel, _abs in collector.items)
    lines = []

    def section(title):
        lines.append('')
        lines.append(title)
        lines.append('-' * 60)

    def fmt_libs(names):
        # MinGW 产物是 libxxx.a / libxxx.dll.a，链接写法与 Unix 一致。
        if is_windows and not is_mingw:
            return ';'.join('%s.lib' % n for n in names)
        return ' '.join('-l%s' % n for n in names)

    lines.append('nim_duilib SDK')
    lines.append('=' * 60)
    lines.append('版本      : %s' % version)
    lines.append('包名      : %s' % pkg_root_name)
    lines.append('平台      : %s-%s' % (sys_tag, arch_tag))
    lines.append('配置      : %s' % config)
    if is_windows and toolchain:
        if is_mingw:
            toolchain_label = ('MinGW（llvm-mingw）' if mingw_variant == 'llvm'
                               else 'MinGW（gcc）')
        else:
            toolchain_label = 'MSVC'
        lines.append('工具链    : %s' % toolchain_label)
    lines.append('打包时间  : %s UTC'
                 % time.strftime('%Y-%m-%d %H:%M:%S',
                                 time.gmtime(package_time)))
    lines.append('包含示例  : %s' % ('是' if with_examples else '否'))
    lines.append('文件总数  : %d' % (len(collector.items) + len(virtual_files)))

    section('目录结构')
    lines.append('  include/duilib/**.h   对外头文件，保持仓库根相对路径')
    lines.append('                         用法：#include "duilib/duilib.h"')
    lines.append('  lib/                  库文件（静态库 .lib/.a 或 SDL3 导入库），平面结构')
    lines.append('  bin/                  运行期 DLL；--with-examples 时还含示例程序')
    lines.append('  bin/resources/        主题、语言、字体资源（与示例程序同级）')
    if cef_runtime_present:
        if sys_tag == 'linux':
            lines.append('  %s/  CEF 运行时（libcef.so、*.pak、icudtl.dat、'
                         'locales/）' % cef_runtime_rel)
        else:
            lines.append('  %s/  CEF 运行时（libcef.dll、*.pak、icudtl.dat、'
                         'locales/）' % cef_runtime_rel)
    lines.append('  LICENSES/             第三方许可证')
    lines.append('  THIRD-PARTY-NOTICES.md / .en.md 第三方组件声明（中文 / English）')
    lines.append('  docs/                 使用文档（顶层；清单见“文档”章节）')
    lines.append('  msvc/                 VS 接入：props/targets/manifest（仅 Windows+MSVC）')
    lines.append('  lib/cmake/nim_duilib/ CMake 接入：find_package(nim_duilib)')
    lines.append('  VERSION               版本号')

    section('文档')
    doc_files = sorted(rel for rel in virtual_files if rel.startswith('docs/'))
    if doc_files:
        lines.append('  随包使用文档（相对链接已按包内布局重写）：')
        for rel in doc_files:
            lines.append('    %s' % rel)
    else:
        lines.append('  本包不含使用文档。')

    section('开发接入')
    lines.append('1) 包含路径：include/')
    if with_cef:
        src_name = cef_src_name(sys_tag, cef_version)
        lines.append('   使用 CEF 时追加：include/duilib/third_party/libcef/%s'
                     % src_name)
    if with_sdl or not is_windows:
        lines.append('   使用 SDL 时 <SDL3/SDL.h> 也由 include/ 覆盖')
    lines.append('2) 库路径  ：lib/')
    if is_mingw:
        variant_label = 'llvm-mingw（libc++）' if mingw_variant == 'llvm' \
            else 'gcc（libstdc++）'
        lines.append('   本包由 MinGW %s编译，lib/ 静态库与 Skia 均绑定该工具链的'
                     % variant_label)
        lines.append('   C++ 运行时；不要与另一 MinGW 变体的包混用。')
    lines.append('3) 链接列表（按需取用，顺序仅供参考）')

    base_links = [n for n in LIB_BASENAMES if n in stems]
    lines.append('   基础    : %s' % fmt_libs(base_links))

    skia_links = [n for n in SKIA_LINK_ORDER if n in stems]
    if skia_links:
        lines.append('   Skia    : %s' % fmt_libs(skia_links))
        extra = [n for n in SKIA_EXTRA_LIBS if n in stems]
        if extra:
            lines.append('             随包的传递依赖：%s'
                         '（出现未解析符号时补链）' % ', '.join(extra))

    if 'WebView2LoaderStatic' in stems:
        lines.append('   WebView2: WebView2LoaderStatic.lib（静态 loader，无需 DLL）')
    if 'WebView2Loader.dll' in stems:
        if is_mingw:
            lines.append('   WebView2: -lWebView2Loader.dll（动态 loader 导入库，'
                         '运行期需 WebView2Loader.dll）')
        else:
            lines.append('   WebView2: WebView2Loader.dll.lib（动态 loader，'
                         '运行期需 WebView2Loader.dll）')
    if 'turbojpeg-static' in stems:
        lines.append('   JPEG    : turbojpeg-static.lib')
    elif 'turbojpeg.dll' in bin_dlls:
        lines.append('   JPEG    : duilib.dll 内部链接 turbojpeg；'
                     '运行期需 bin/turbojpeg.dll')
    if sdl_static:
        sdl_static_name = ('SDL3-static.lib' if 'SDL3-static.lib' in lib_names
                           else 'libSDL3.a')
        lines.append('   SDL3    : %s（静态）' % sdl_static_name)
    elif sdl_dynamic:
        lines.append('   SDL3    : -lSDL3（动态库，见运行期）')
    if with_cef:
        wrapper = CEF_WRAPPER_BY_VERSION[cef_version]
        if sys_tag == 'linux':
            lines.append('   CEF     : -Lbin/libcef_linux -lcef -l%s'
                         '（libcef.so 随包在 bin/libcef_linux/）' % wrapper)
        else:
            lines.append('   CEF     : libcef.lib;%s.lib' % wrapper)

    section('下游接入')
    if is_windows and not is_mingw:
        lines.append('  VS（MSVC）：在 .vcxproj 末尾加入（属性表会带上 include/lib/宏/')
        lines.append('  系统库/manifest，并在构建后复制 bin/*.dll）：')
        lines.append('    <Import Project="<SDK根>\\msvc\\nim_duilib.targets" />')
        lines.append('  只想设置编译/链接、不要复制时，可只导入 msvc\\nim_duilib.props。')
        lines.append('  可用属性：NimDuilibCopyRuntime=0、NimDuilibCopyResources=1、')
        lines.append('            NimDuilibForceRuntimeLibrary=0、NimDuilibSkipValidation=1')
    lines.append('  CMake（全平台）：')
    lines.append('    find_package(nim_duilib CONFIG REQUIRED)')
    lines.append('    target_link_libraries(<target> PRIVATE nim_duilib::duilib)')
    if sys_tag == 'macos':
        lines.append('    nim_duilib_copy_runtime(<target> [RESOURCES] [FRAMEWORKS])')
    else:
        lines.append('    nim_duilib_copy_runtime(<target> [RESOURCES])')
    lines.append('  nim_duilib_copy_runtime 在构建后复制 bin/*.dll；RESOURCES 额外复制')
    lines.append('  bin/resources 到输出目录的 resources/（默认不复制，避免覆盖应用自己的主题）。')
    if sys_tag == 'macos':
        lines.append('  macOS 的 App Bundle 可加 FRAMEWORKS（目标需为 MACOSX_BUNDLE）：')
        lines.append('  把 lib/libSDL3*.dylib 复制到 Contents/Frameworks，并把 rpath 设为')
        lines.append('  @executable_path/../Frameworks（优先使用 bundle 内的库）；Helper 的 exe 在')
        lines.append('  Contents/Frameworks/<Helper>.app/Contents/MacOS，需用 ../../..。')
        lines.append('  bundle 目标上的 RESOURCES 复制到 Contents/Resources/duilib/resources/')
        lines.append('  （不指定 DESTINATION 时），即 GetResourceRootPath(true) 定位的标准目录。')
    lines.append('  可设置 NIM_DUILIB_SET_MSVC_RUNTIME=OFF 退出运行库强制对齐；')
    lines.append('  NIM_DUILIB_ALLOW_{ARCH,CONFIG}_MISMATCH=ON 放行不匹配（不推荐）。')
    lines.append('  注意：发布包是单架构、单配置的，Debug/Release 需各用各的包。')
    if is_windows and arch_tag == 'arm64':
        lines.append('')
        lines.append('  arm64 说明：manifest / props / CMake config 等接入文件与包结构')
        lines.append('  已就绪，但未在 arm64 真机上做编译、打包、运行验证。')
        lines.append('  CEF 上游提供 Windows arm64 预编译包（%s 与 109）：'
                     % cef_default_version())
        if with_cef:
            lines.append('  本包已按 --with-cef 收集 CEF 开发文件与运行时。')
        else:
            lines.append('  需要 CEF 时加 --with-cef 重新出包；本包不含 CEF 开发文件与运行时。')

    section('运行期')
    lines.append('  bin/resources/ 必须与可执行文件同级（框架启动必需）；从 bin/ 取用')
    lines.append('  程序时请连同 bin/resources/ 一起复制。')
    if is_windows:
        if has_webview2:
            loader_files = []
            if 'WebView2LoaderStatic.lib' in lib_names:
                loader_files.append('WebView2LoaderStatic.lib')
            if 'WebView2Loader.dll.lib' in lib_names:
                loader_files.append('WebView2Loader.dll.lib')
            if 'WebView2Loader.dll' in bin_dlls:
                loader_files.append('WebView2Loader.dll')
            lines.append('  WebView2 依赖系统已安装的 Microsoft Edge WebView2 Evergreen')
            lines.append('  Runtime；本包只带 loader（%s），'
                         % ' / '.join(loader_files))
            lines.append('  不含浏览器内核。未安装时创建环境失败（常见 0x80070002），')
            lines.append('  安装：https://developer.microsoft.com/microsoft-edge/webview2/')
        if 'WebView2Loader.dll' in bin_dlls:
            lines.append('  WebView2Loader.dll 随包（bin/）；使用动态 loader 时复制到')
            lines.append('  可执行文件同级。')
        duilib_dlls = [n for n in bin_dlls if n.lower().startswith('duilib')]
        if duilib_dlls:
            lines.append('  duilib 为 DLL 模式：%s 随包（bin/），需与下游可执行文件'
                         % ', '.join(sorted(duilib_dlls)))
            lines.append('  放在同级目录；lib/ 中的 duilib 库为导入库。')
        if sdl_dynamic:
            lines.append('  SDL3 为动态库：lib/ 中为导入库，SDL3.dll 随包（bin/），')
            lines.append('  需复制到可执行文件同级；下游需定义 DUILIB_SDL=1。')
        elif sdl_static:
            sys_libs = ('-lversion -lwinmm -limm32 -lsetupapi' if is_mingw
                        else 'Version.lib;Winmm.lib;Imm32.lib;Setupapi.lib')
            lines.append('  SDL3 为静态库，无需额外 DLL；下游需定义 DUILIB_SDL=1，')
            lines.append('  并补链系统库：%s' % sys_libs)
        if with_cef:
            if cef_runtime_present:
                lines.append('  CEF 运行时随包（%s/）。框架启动时按“可执行文件目录 +'
                             % cef_runtime_rel)
                lines.append('  该子目录”加载 libcef.dll（CefManager::AddCefDllToPath），')
                lines.append('  下游请把该子目录整体复制到可执行文件同级，不要摊平。')
            else:
                lines.append('  CEF 运行时不在本包内，需从 libcef 发布包放入可执行文件同级：')
                lines.append('  libcef.dll、icudtl.dat、*.pak、locales/ 等。')
        if is_mingw:
            if mingw_variant == 'llvm':
                runtime_dlls = 'libc++.dll、libc++abi.dll、libunwind.dll'
            elif arch_tag == 'x86':
                runtime_dlls = ('libstdc++-6.dll、libgcc_s_dw2-1.dll、'
                                'libwinpthread-1.dll')
            else:
                runtime_dlls = ('libstdc++-6.dll、libgcc_s_seh-1.dll、'
                                'libwinpthread-1.dll')
            lines.append('  MinGW 运行库：下游未用 -static 链接时，需随程序提供 %s'
                         % runtime_dlls)
            lines.append('  （从所用编译器环境的 bin/ 目录获取）；本包示例程序已用 -static')
            lines.append('  链接，可独立运行。')
    else:
        lines.append('  Skia 为静态库；SDL3 为动态库，包内位于 lib/。示例程序已写入相对')
        lines.append('  rpath（$ORIGIN/../lib、$ORIGIN/libcef_linux；macOS 为 @loader_path），')
        lines.append('  解包后可直接运行；下游程序需自行设置 rpath，或设置 LD_LIBRARY_PATH'
                     '（macOS：DYLD_LIBRARY_PATH）。')
        lines.append('  X11 / freetype / fontconfig 由系统提供，不随包。')
        if with_cef and cef_runtime_present:
            lines.append('  CEF 运行时随包（%s/）：把该目录全部内容复制到可执行文件'
                         % cef_runtime_rel)
            lines.append('  同级（libcef.so、*.pak、icudtl.dat、locales/ 等）；')
            lines.append('  libcef.so 需可被动态加载（同目录或 LD_LIBRARY_PATH）。')
        elif is_macos and with_cef:
            lines.append('  CEF 运行期由 CEF 示例 .app 内嵌的 Framework 与 Helper 提供，')
            lines.append('  不单独出包；SDK 不提供 macOS 的 CEF 开发文件，下游启用')
            lines.append('  CEF 请按 docs/Release.md 的 macOS 章节从源码树构建。')

    section('配置一致性')
    if is_windows and msvc_runtime:
        if msvc_runtime == 'MD':
            runtime_flag = '/MDd' if config == 'Debug' else '/MD'
        else:
            runtime_flag = '/MTd' if config == 'Debug' else '/MT'
        lines.append('  本包是 %s 版本，仅用于 %s 构建的下游工程（%s），'
                     % (config, config, runtime_flag))
        lines.append('  MSVC 运行库为 %s；VS/CMake 接入默认会强制对齐，'
                     % msvc_runtime)
        lines.append('  不一致会触发 LNK2038。与另一配置的包不可混用。')
    else:
        lines.append('  本包是 %s 版本，仅用于 %s 构建的下游工程，'
                     % (config, config))
        lines.append('  必须使用对应配置；与另一配置的包不可混用。')

    if is_mingw and mingw_variant == 'gcc':
        lines.append('  MSYS2 的 MINGW64（msvcrt）与 UCRT64（ucrt）都会生成')
        lines.append('  -mingw-gcc 包，但 C 运行库不同，两者不可互换；请记录构建环境。')

    if with_examples:
        section('示例程序')
        if is_macos:
            lines.append('  %-22s 示例可执行文件（bin/resources/ 已在其同级）'
                         % 'bin/*')
            if with_cef:
                lines.append('  %-22s CEF 示例 App Bundle（自带 Chromium Embedded'
                             % 'bin/*.app')
                lines.append('                          Framework 与 Helper）')
            else:
                lines.append('')
                lines.append('  本包未包含 CEF 模块，CEF 示例（cef.app、'
                             'CefBrowser.app）未打包；')
                lines.append('  需要时加 --with-cef 重新出包。')
        else:
            exe_glob = 'bin/*.exe' if is_windows else 'bin/*'
            lines.append('  %-22s 示例可执行文件（bin/resources/ 已在其同级）'
                         % exe_glob)
        if not with_cef and not is_macos:
            lines.append('')
            lines.append('  本包未包含 CEF 模块，CEF 示例程序（cef、CefBrowser）未打包。')
        elif not is_macos and not cef_runtime_present:
            missing_cef = []
            for rel, _abs in collector.items:
                if not rel.startswith('bin/') or rel.count('/') < 2:
                    continue
                name = rel.split('/', 2)[1]
                if is_cef_example(name) and name not in missing_cef:
                    missing_cef.append(name)
            if missing_cef:
                lines.append('')
                lines.append('  [注意] 以下示例依赖 CEF 运行时，本包未包含该运行时，')
                lines.append('         直接运行会失败。需自行从 libcef 发布包放入：')
                for e in missing_cef:
                    lines.append('           %s' % e)
    else:
        section('资源说明')
        lines.append('  本包不含示例程序资源。bin/resources/themes/ 下只保留了 public/ 与')
        lines.append('  global.xml；各示例的私有主题目录未包含。')

    section('校验')
    lines.append('  SHA256SUMS 覆盖包内全部普通文件（符号链接不计入，解包时按链接还原）。')
    lines.append('  Unix 包保留源文件权限与 .so 链接链；Windows 包条目权限无实际作用。')
    lines.append('  Unix/macOS：在包根目录执行 sha256sum -c SHA256SUMS')
    lines.append('  Windows PowerShell（在包根目录执行，全部通过输出 OK，否则列出失败项）：')
    lines.append("    $bad = Get-Content SHA256SUMS | ForEach-Object {")
    lines.append("        $h, $p = $_ -split '  ', 2")
    lines.append("        if ((Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -ne $h) { $p }")
    lines.append("    }")
    lines.append("    if ($bad) { $bad; exit 1 } else { 'OK' }")
    lines.append('  也可用 certutil -hashfile <文件> SHA256 逐个比对。')

    manifest_text = '\n'.join(lines).replace('\n', '\r\n')

    sums = []
    for rel, abs_path in sorted(collector.items, key=lambda kv: kv[0]):
        # 符号链接在归档里是链接条目（tar 的 SYMTYPE / zip 的 S_IFLNK），
        # 没有独立内容；写进 SHA256SUMS 会让 sha256sum -c 跟随链接后校验失败。
        if os.path.islink(abs_path):
            continue
        sums.append('%s  %s' % (sha256_of(abs_path), rel))
    for rel in sorted(virtual_files):
        digest = hashlib.sha256(virtual_files[rel].encode('utf-8')).hexdigest()
        sums.append('%s  %s' % (digest, rel))
    sums_text = '\n'.join(sums) + '\n'

    return manifest_text, sums_text


def read_source_date_epoch():
    """读取 SOURCE_DATE_EPOCH（秒）；未设置返回 None，非法值直接失败。"""
    value = os.environ.get('SOURCE_DATE_EPOCH', '').strip()
    if not value:
        return None
    try:
        epoch = int(value)
    except ValueError:
        raise PackageError(T('pkg.source_date_epoch_invalid') % value)
    if epoch < 0:
        raise PackageError(T('pkg.source_date_epoch_negative') % epoch)
    return epoch


def _default_archive_time(collector):
    """未设置 SOURCE_DATE_EPOCH 时，取收集文件中最新的 mtime 作为生成时间。

    连续两次打包（输入不变）得到完全相同的字节，不再依赖墙钟时间。
    """
    latest = 0
    for _rel, abs_path in collector.items:
        try:
            latest = max(latest, int(os.lstat(abs_path).st_mtime))
        except OSError:
            pass
    return latest or int(time.time())


def _zip_datetime(timestamp):
    """zip 条目时间：按 UTC 归一，且不早于 1980-01-01（zip 格式下限）。"""
    return time.gmtime(max(int(timestamp), 315532800))[:6]


def _write_virtual(zip_obj, tar_obj, arcname, text, timestamp):
    """把内存中的文本同时（或分别）写入 zip / tar。

    zip_obj 与 tar_obj 只有一个非 None —— 调用方按目标格式二选一。
    两者都写入会因None 崩溃，且早期版本正是这么写的。
    """
    if zip_obj is not None:
        data = text.encode('utf-8')
        zip_obj.writestr(_zip_info(arcname, len(data), timestamp), data)
    if tar_obj is not None:
        raw = text.replace('\r\n', '\n').encode('utf-8')
        tinfo = tarfile.TarInfo(arcname)
        tinfo.size = len(raw)
        tinfo.mtime = int(timestamp)
        tinfo.mode = 0o644
        tar_obj.addfile(tinfo, io.BytesIO(raw))


def _zip_info(arcname, size, timestamp):
    info = zipfile.ZipInfo(arcname, date_time=_zip_datetime(timestamp))
    info.create_system = 3  # Unix，解包端才会按 external_attr 建链接/权限
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = (stat.S_IFREG | 0o644) << 16
    return info


def _archive_file_mode(abs_path):
    """归档条目的权限：按源文件权限位，保留可执行与特殊位（如 chrome-sandbox）。

    Windows 源没有 POSIX 权限位，按扩展名给 0755/0644，保证 tar 包在 Unix
    解包后示例程序可执行。
    """
    if os.name == 'nt':
        ext = os.path.splitext(abs_path)[1].lower()
        return 0o755 if ext in ('.exe', '.dll', '.bat', '.cmd', '.ps1') else 0o644
    mode = stat.S_IMODE(os.lstat(abs_path).st_mode) & ~0o022
    return mode or 0o644


def _zip_add_file(zf, abs_path, arc, timestamp=None):
    """按条目类型写入 zip。

    符号链接必须写成 S_IFLNK 条目（内容为链接目标），否则 zipfile.write
    会跟随链接，把 `libSDL3.so -> libSDL3.so.0 -> ...` 展开成多份实体文件。
    timestamp 为 None 时条目时间取源文件 mtime。
    """
    st = os.lstat(abs_path)
    entry_time = st.st_mtime if timestamp is None else timestamp
    info = zipfile.ZipInfo(arc, date_time=_zip_datetime(entry_time))
    info.create_system = 3
    if stat.S_ISLNK(st.st_mode):
        info.external_attr = (stat.S_IFLNK | 0o777) << 16
        info.compress_type = zipfile.ZIP_STORED
        zf.writestr(info, os.readlink(abs_path).encode('utf-8'))
        return
    info.external_attr = (stat.S_IFREG | _archive_file_mode(abs_path)) << 16
    info.compress_type = zipfile.ZIP_DEFLATED
    with zf.open(info, 'w') as dst, open(abs_path, 'rb') as src:
        for chunk in iter(lambda: src.read(1024 * 1024), b''):
            dst.write(chunk)


def _tar_add_file(tf, abs_path, arc, timestamp=None):
    """按条目类型写入 tar：符号链接保留目标路径，普通文件按类型设置权限。

    timestamp 为 None 时条目时间取源文件 mtime。
    """
    st = os.lstat(abs_path)
    info = tarfile.TarInfo(arc)
    info.mtime = int(st.st_mtime if timestamp is None else timestamp)
    info.uid = info.gid = 0
    info.uname = info.gname = 'root'
    if stat.S_ISLNK(st.st_mode):
        info.type = tarfile.SYMTYPE
        info.linkname = os.readlink(abs_path)
        info.mode = 0o777
        tf.addfile(info)
        return
    info.type = tarfile.REGTYPE
    info.mode = _archive_file_mode(abs_path)
    info.size = st.st_size
    with open(abs_path, 'rb') as f:
        tf.addfile(info, f)


def build_package(collector, staging_root, pkg_root_name, version, manifest_text,
                  sums_text, fmt, out_path, virtual_files=None,
                  source_date_epoch=None, generated_time=None):
    """把收集到的文件写成压缩包。staging_root 用于统一路径前缀。

    source_date_epoch 非 None 时，所有条目与 gzip 头统一使用该时间（可复现构建）。
    为 None 时普通条目用源文件 mtime，生成的文件用 generated_time
    （默认取收集产物中的最新 mtime），因此输入不变时连续两次打包字节一致。
    """
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    virtual_files = virtual_files or {}
    version_text = version + '\n'
    # 条目顺序影响压缩结果，按包内路径排序，避免文件系统遍历顺序差异
    items = sorted(collector.items, key=lambda kv: kv[0])
    if generated_time is None:
        generated_time = (source_date_epoch if source_date_epoch is not None
                          else _default_archive_time(collector))

    def write_tar(tf):
        for rel, abs_path in items:
            _tar_add_file(tf, abs_path, '%s/%s' % (pkg_root_name, rel),
                          source_date_epoch)
        for rel in sorted(virtual_files):
            _write_virtual(None, tf, '%s/%s' % (pkg_root_name, rel),
                           virtual_files[rel], generated_time)
        _write_virtual(None, tf, '%s/MANIFEST.txt' % pkg_root_name, manifest_text,
                       generated_time)
        _write_virtual(None, tf, '%s/SHA256SUMS' % pkg_root_name, sums_text,
                       generated_time)
        _write_virtual(None, tf, '%s/VERSION' % pkg_root_name, version_text,
                       generated_time)

    if fmt == 'zip':
        with zipfile.ZipFile(out_path, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
            for rel, abs_path in items:
                _zip_add_file(zf, abs_path, '%s/%s' % (pkg_root_name, rel),
                              source_date_epoch)
            for rel in sorted(virtual_files):
                _write_virtual(zf, None, '%s/%s' % (pkg_root_name, rel),
                               virtual_files[rel], generated_time)
            _write_virtual(zf, None, '%s/MANIFEST.txt' % pkg_root_name, manifest_text,
                           generated_time)
            _write_virtual(zf, None, '%s/SHA256SUMS' % pkg_root_name, sums_text,
                           generated_time)
            _write_virtual(zf, None, '%s/VERSION' % pkg_root_name, version_text,
                           generated_time)
    elif fmt == 'tgz':
        # gzip 头里的 mtime 默认取墙钟时间，必须显式指定，否则包摘要不稳定；
        # filename 置空避免写入本机绝对路径。
        with open(out_path, 'wb') as raw:
            with gzip.GzipFile(fileobj=raw, mode='wb', compresslevel=9,
                               mtime=generated_time, filename='') as gz:
                with tarfile.open(fileobj=gz, mode='w|') as tf:
                    write_tar(tf)
    else:
        with tarfile.open(out_path, 'w:bz2') as tf:
            write_tar(tf)

    return out_path


# --------------------------------------------------------------------------
# 主流程
# --------------------------------------------------------------------------

def resolve_lib_dir(lib_dir_opt, config, arch_tag):
    """解析唯一的 duilib 库目录（CM-5 D-2 方案 B）。

    显式 --lib-dir 优先；否则 Windows 为 lib/<arch>/<Config>、
    Unix 为 lib/<Config>。目录不存在直接失败，不在多个候选之间回退。
    """
    if lib_dir_opt:
        path = lib_dir_opt if os.path.isabs(lib_dir_opt) \
            else os.path.join(REPO_ROOT, lib_dir_opt)
        if not os.path.isdir(path):
            raise PackageError(T('pkg.lib_dir_arg_missing') % path)
        return path

    if is_windows_host():
        parts = ['lib', arch_tag, config]
    else:
        parts = ['lib', config]
    path = os.path.join(REPO_ROOT, *parts)
    if not os.path.isdir(path):
        raise PackageError(T('pkg.lib_dir_missing')
                           % (_rel(path), arch_tag, config))
    return path


def verify_package(path):
    """校验已有发布包：布局、MANIFEST、SHA256SUMS、文档内相对链接。

    返回 True 表示通过（无错误），False 表示存在错误；告警不影响返回值。
    """
    if not os.path.isfile(path):
        eprint(T('pkg.package_missing') % path)
        return False

    errors = []
    warnings = []
    try:
        if path.lower().endswith('.zip'):
            archive = zipfile.ZipFile(path)
            members = {info.filename: info for info in archive.infolist()
                       if not info.is_dir()}

            def read(name):
                with archive.open(name) as fp:
                    return fp.read()

            def is_symlink(name):
                return stat.S_ISLNK((members[name].external_attr >> 16) & 0xFFFF)
        else:
            archive = tarfile.open(path, 'r:*')
            members = {m.name: m for m in archive.getmembers()
                       if m.isfile() or m.issym()}

            def read(name):
                fp = archive.extractfile(name)
                return fp.read() if fp is not None else b''

            def is_symlink(name):
                return members[name].issym()
    except (OSError, zipfile.BadZipFile, tarfile.TarError) as exc:
        eprint(T('pkg.package_open_failed') % (path, exc))
        return False

    try:
        files = [name for name in members if not is_symlink(name)]
        symlinks = [name for name in members if is_symlink(name)]
        roots = sorted({name.split('/', 1)[0] for name in members})
        if len(roots) != 1:
            errors.append(T('pkg.package_root_not_unique') % ', '.join(roots[:5]))
            root = ''
        else:
            root = roots[0] + '/'

        def has(rel):
            return root + rel in members

        for required in ('MANIFEST.txt', 'SHA256SUMS'):
            if not has(required):
                errors.append(T('pkg.missing') % required)

        headers = [name for name in files
                   if name.startswith(root + 'include/duilib/')]
        if not headers:
            errors.append(T('pkg.headers_missing'))
        libs = [name for name in files
                if name.startswith(root + 'lib/')
                and (name.endswith('.a') or name.endswith('.lib'))]
        if not libs:
            errors.append(T('pkg.static_libs_missing'))

        sums = {}
        if has('SHA256SUMS'):
            text = read(root + 'SHA256SUMS').decode('utf-8', 'replace')
            for line in text.splitlines():
                match = re.match(r'^([0-9a-fA-F]{64})\s+\*?(.+)$', line)
                if not match:
                    if line.strip():
                        warnings.append(T('pkg.sums_line_malformed') % line[:60])
                    continue
                sums[match.group(2)] = match.group(1).lower()

        # MANIFEST.txt / VERSION 等虚拟文件按设计不写入 SHA256SUMS
        virtual = {root + 'MANIFEST.txt', root + 'VERSION'}
        listed = {root + rel for rel in sums}
        actual = set(files) - {root + 'SHA256SUMS'} - virtual
        for name in sorted(actual - listed):
            warnings.append(T('pkg.sums_not_listed') % name[len(root):])
        for name in sorted(listed - actual):
            errors.append(T('pkg.sums_file_absent') % name[len(root):])

        mismatches = 0
        for rel, digest in sums.items():
            name = root + rel
            if name not in files:
                continue
            if hashlib.sha256(read(name)).hexdigest().lower() != digest:
                mismatches += 1
                errors.append(T('pkg.sha_mismatch') % rel)
                if mismatches >= 20:
                    errors.append(T('pkg.sha_mismatch_truncated') % mismatches)
                    break

        # 文档相对链接：只检查 SDK 文档（跳过 LICENSES/ 下逐字复制的上游文本）
        for name in [item for item in files if item.endswith('.md')
                     and not item.startswith(root + 'LICENSES/')]:
            text = read(name).decode('utf-8', 'replace')
            base = os.path.dirname(name)
            for target in re.findall(r'\[[^\]]*\]\(([^)\s]+)\)', text):
                if target.startswith(('#', 'http://', 'https://', 'mailto:')):
                    continue
                link = target.split('#', 1)[0]
                if not link or link.startswith('/'):
                    continue
                dest = os.path.normpath(os.path.join(base, link)).replace('\\', '/')
                if dest not in members and not any(
                        item.startswith(dest + '/') for item in members):
                    errors.append(T('pkg.doc_link_broken')
                                  % (name[len(root):], target))

        if symlinks:
            warnings.append(T('pkg.symlinks_noted') % len(symlinks))
    finally:
        archive.close()

    for item in warnings:
        sys.stdout.write('[WARN] %s\n' % item)
    for item in errors:
        sys.stdout.write('[ERROR] %s\n' % item)

    if errors:
        sys.stdout.write(T('pkg.verify_fail')
                         % (path, len(members), len(errors), len(warnings)))
        return False
    sys.stdout.write(T('pkg.verify_ok')
                     % (path, len(members), len(files), len(symlinks),
                        len(headers), len(libs)))
    return True


def _parse_config(value):
    """--config 大小写不敏感，统一规范化为 Release / Debug。"""
    norm = value.strip().lower()
    if norm == 'release':
        return 'Release'
    if norm == 'debug':
        return 'Debug'
    raise argparse.ArgumentTypeError(T('pkg.config_invalid') % value)


def _requested_lang(argv):
    """预扫描 --lang：让 --help 与参数错误也按所选语言输出。

    与 argparse 一致，重复给出时以最后一个为准。
    """
    requested = 'auto'
    for index, arg in enumerate(argv):
        if arg.startswith('--lang='):
            requested = arg.split('=', 1)[1]
        elif arg == '--lang' and index + 1 < len(argv):
            requested = argv[index + 1]
    return requested


def main(argv=None):
    # Console language must be ready before argparse: --help is console output too.
    global MESSAGES
    argv = sys.argv[1:] if argv is None else list(argv)
    MESSAGES = make_messages(_requested_lang(argv))
    set_console_utf8()

    parser = argparse.ArgumentParser(
        description=T('pkg.help_description'),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument('--config', type=_parse_config, default='Release',
                        metavar='{Release,Debug}',
                        help=T('pkg.help_config'))
    parser.add_argument('--arch', choices=('x64', 'x86', 'arm64'), default=None,
                        help=T('pkg.help_arch'))
    parser.add_argument('--lib-dir', default=None,
                        help=T('pkg.help_lib_dir'))
    parser.add_argument('--deps-root', default=None,
                        help=T('pkg.help_deps_root'))
    parser.add_argument('--skia-lib-dir', default=None,
                        help=T('pkg.help_skia_lib_dir'))
    parser.add_argument('--mingw-variant', choices=('auto', 'gcc', 'llvm'),
                        default='auto',
                        help=T('pkg.help_mingw_variant'))
    parser.add_argument('--sdl-dir', default=None,
                        help=T('pkg.help_sdl_dir'))
    parser.add_argument('--with-sdl', action='store_true',
                        help=T('pkg.help_with_sdl'))
    parser.add_argument('--with-cef', action='store_true',
                        help=T('pkg.help_with_cef'))
    parser.add_argument('--cef-version', choices=('latest', '109'), default='latest',
                        help=T('pkg.help_cef_version'))
    parser.add_argument('--msvc-runtime', choices=('auto', 'mt', 'md'), default='auto',
                        help=T('pkg.help_msvc_runtime'))
    parser.add_argument('--with-examples', action='store_true',
                        help=T('pkg.help_with_examples'))
    parser.add_argument('--format', choices=('zip', 'tgz', 'tarbz2'), default=None,
                        help=T('pkg.help_format'))
    parser.add_argument('--out-dir', default=DEFAULT_OUT_DIR, help=T('pkg.help_out_dir'))
    parser.add_argument('--list', action='store_true',
                        help=T('pkg.help_list'))
    parser.add_argument('--allow-missing', action='store_true',
                        help=T('pkg.help_allow_missing'))
    parser.add_argument('--verify', metavar='PACKAGE', default=None,
                        help=T('pkg.help_verify'))
    parser.add_argument('--lang', choices=('auto', 'zh_CN', 'en'), default='auto',
                        help=T('pkg.help_lang'))
    args = parser.parse_args(argv)

    if args.deps_root:
        set_deps_root(args.deps_root)

    if args.verify:
        return 0 if verify_package(args.verify) else 1

    version = read_version()
    if version is None:
        return 1

    try:
        source_date_epoch = read_source_date_epoch()
    except PackageError as exc:
        eprint('[ERROR] %s' % exc)
        return 1

    sys_tag, host_arch = detect_platform_tag()
    arch_tag = args.arch or host_arch
    config = args.config
    fmt = args.format
    if fmt is None:
        fmt = 'zip' if sys_tag == 'win' else 'tgz'

    try:
        lib_dir = resolve_lib_dir(args.lib_dir, config, arch_tag)
        toolchain = detect_windows_toolchain(lib_dir) if sys_tag == 'win' else None
        mingw_variant = None
        if toolchain == 'mingw':
            mingw_variant = resolve_mingw_variant(lib_dir, args.mingw_variant)
        if toolchain == 'mingw' and args.with_cef:
            raise PackageError(T('pkg.cef_mingw_unsupported'))
        if args.with_cef and sys_tag != 'win' and args.cef_version != 'latest':
            raise PackageError(T('pkg.cef109_windows_only'))
        dll_mode = toolchain == 'msvc' and detect_dll_mode(arch_tag, config)
        # Skia / SDL3 的 .md / .mdd 变体取决于 /MD 运行库，而不只是 DLL 模式：
        # `--msvc-runtime md`（静态库）同样必须选 .md/.mdd，否则下游 LNK2038。
        md_mode = resolve_md_mode(toolchain, dll_mode, args.msvc_runtime)
        skia_dir = resolve_skia_lib_dir(args.skia_lib_dir, config, arch_tag,
                                        toolchain, mingw_variant,
                                        md_mode=md_mode)

        collector = Collector(allow_missing=args.allow_missing)
        n_headers = collect_headers(collector, args.with_cef, args.with_sdl,
                                    sys_tag == 'win', is_macos=(sys_tag == 'macos'))
        n_libs = collect_libs(collector, lib_dir, config,
                              args.with_cef, args.cef_version, sys_tag)
        n_skia = collect_skia_libs(collector, skia_dir, toolchain)
        n_sdl = collect_sdl(collector, args.sdl_dir, config, args.with_sdl,
                            arch_tag=arch_tag, toolchain=toolchain,
                            mingw_variant=mingw_variant, md_mode=md_mode,
                            dll_mode=dll_mode)
        n_wv2 = collect_webview2_loader(collector, arch_tag, toolchain)
        n_dll = collect_duilib_runtime_dll(collector, arch_tag, config)
        n_jpeg = collect_jpeg_turbo(collector, arch_tag, toolchain,
                                    dll_mode=dll_mode, config=config)
        n_cef = 0
        n_cef_rt = 0
        if args.with_cef:
            n_cef = collect_cef(collector, sys_tag, arch_tag, args.cef_version)
            n_cef_rt = collect_cef_runtime(collector, sys_tag, arch_tag,
                                           args.cef_version)
    except PackageError as exc:
        eprint('[ERROR] %s' % exc)
        return 1

    n_res = collect_resources(collector, args.with_examples)
    n_lic = collect_licenses(collector, skia_dir)
    doc_files = collect_docs(collector)
    n_docs = len(doc_files)
    n_exe = collect_examples(collector, config, sys_tag == 'win', args.with_cef,
                             is_macos=(sys_tag == 'macos'), arch_tag=arch_tag) \
        if args.with_examples else 0

    try:
        meta = build_package_meta(collector, version, sys_tag, arch_tag, config,
                                  toolchain, args.with_cef, args.cef_version,
                                  args.msvc_runtime, mingw_variant,
                                  with_sdl=args.with_sdl)
        n_integration, gen_files = collect_integration_files(collector, meta)
        n_generated = len(gen_files)
        virtual_files = dict(gen_files)
        virtual_files.update(doc_files)
    except PackageError as exc:
        eprint('[ERROR] %s' % exc)
        return 1
    collector.sort()

    print(T('pkg.sum_version') % version)
    print(T('pkg.sum_platform') % (sys_tag, arch_tag))
    print(T('pkg.sum_config') % config)
    if sys_tag == 'win' and toolchain:
        if toolchain == 'mingw':
            toolchain_text = (T('pkg.mingw_llvm') if mingw_variant == 'llvm'
                              else T('pkg.mingw_gcc'))
        else:
            toolchain_text = 'MSVC'
        print(T('pkg.sum_toolchain') % toolchain_text)
    print(T('pkg.sum_lib_dir') % _rel(lib_dir))
    print(T('pkg.sum_skia_dir') % _rel(skia_dir))
    print(T('pkg.sum_format') % fmt)
    print(T('pkg.sum_examples') % (T('pkg.yes') if args.with_examples else T('pkg.no')))
    print('-' * 60)
    print(T('pkg.sum_headers') % n_headers)
    print(T('pkg.sum_libs') % n_libs)
    print(T('pkg.sum_skia') % n_skia)
    print('SDL3      : %d' % n_sdl)
    print('WebView2  : %d' % n_wv2)
    print(T('pkg.sum_dlls') % n_dll)
    print('JPEG      : %d' % n_jpeg)
    print('CEF       : %d' % n_cef)
    print(T('pkg.sum_cef_runtime') % n_cef_rt)
    print(T('pkg.sum_resources') % n_res)
    print(T('pkg.sum_licenses') % n_lic)
    print(T('pkg.sum_docs') % n_docs)
    print(T('pkg.sum_example_bins') % n_exe)
    print(T('pkg.sum_integration')
          % (n_integration + n_generated, n_generated))
    # 包内还会固化 3 个元数据文件（MANIFEST.txt、SHA256SUMS、VERSION），
    # 这里一并计入，保证与 `pack.py --verify` 报出的条目数一致。
    print(T('pkg.sum_total')
          % (len(collector.items) + len(virtual_files) + 3,
             human_size(collector.total_size())))
    if collector.warnings:
        print('-' * 60)
        print(T('pkg.warnings_header'))
        for w in collector.warnings:
            print('  ! %s' % w)

    if args.list:
        print('-' * 60)
        for rel, _abs in collector.items:
            print('  %s' % rel)
        for rel in sorted(virtual_files):
            if rel.startswith('docs/'):
                print('  %s' % rel)
            else:
                print('  [gen] %s' % rel)
        return 0

    if collector.critical:
        eprint(T('pkg.critical_missing'))
        for msg in collector.critical:
            eprint('  - %s' % msg)
        eprint(T('pkg.critical_missing_hint'))
        return 1

    # macOS 不随包 CEF 开发文件，包名里的 -cef 只表示 CEF 示例 App Bundle
    # 确实进了包（--with-cef 只控制示例），因此按实际收集结果决定是否追加。
    name_with_cef = args.with_cef
    if sys_tag == 'macos' and name_with_cef:
        name_with_cef = has_macos_cef_examples(collector.items)
    pkg_root_name = build_package_name(
        version, sys_tag, arch_tag, config,
        args.with_sdl, name_with_cef, args.cef_version, args.with_examples,
        mingw_variant=mingw_variant, is_dll=meta['is_dll'])
    package_time = (source_date_epoch if source_date_epoch is not None
                    else _default_archive_time(collector))
    manifest_text, sums_text = write_manifest(
        collector, pkg_root_name, version, sys_tag, arch_tag, config,
        args.with_examples, args.with_sdl, args.with_cef, args.cef_version,
        toolchain, virtual_files=virtual_files,
        msvc_runtime=meta['msvc_runtime'], package_time=package_time,
        mingw_variant=mingw_variant)

    ext = {'zip': '.zip', 'tgz': '.tar.gz', 'tarbz2': '.tar.bz2'}[fmt]
    out_path = os.path.join(args.out_dir, pkg_root_name + ext)

    try:
        build_package(collector, REPO_ROOT, pkg_root_name, version, manifest_text,
                      sums_text, fmt, out_path, virtual_files=virtual_files,
                      source_date_epoch=source_date_epoch,
                      generated_time=package_time)
    except Exception as exc:  # noqa: BLE001 - 顶层兜底，避免半成品包
        if os.path.exists(out_path):
            os.remove(out_path)
        eprint(T('pkg.pack_failed') % exc)
        return 2

    print('-' * 60)
    print(T('pkg.artifact') % (out_path, human_size(os.path.getsize(out_path))))
    return 0


if __name__ == '__main__':
    sys.exit(main())