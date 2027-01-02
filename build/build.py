"""nim_duilib 统一构建入口。

用法：
  python3 build/build.py [--config Debug|Release]      # 默认：准备依赖 + 编译一个配置
  python3 build/build.py --no-cef                      # 不下载/不编译 CEF（默认在支持的平台开启）
  python3 build/build.py build [--no-deps] [--target X]
  python3 build/build.py deps [--force]
  python3 build/build.py doctor
  python3 build/build.py test
  python3 build/build.py pack [--with-cef]
  python3 build/build.py clean [--deps] [--build-dir DIR]

参数透传：--cmake-arg 追加给 cmake configure，--build-arg 追加给 cmake --build。
本脚本只做环境识别与编排，构建逻辑全部在根 CMake 工程。
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

from i18n import make_messages, set_console_utf8

# 控制台文案：英文在脚本里按 key 引用，中文在 cmake/i18n/messages.json。
# 语言顺序：--lang / DUILIB_LANG -> LC_ALL/LC_MESSAGES/LANG -> 系统区域 -> en。
MESSAGES = make_messages()


def T(key):
    """取控制台文案：简体中文系统显示中文，其余（含 zh_TW/zh_HK）显示英文。"""
    return MESSAGES.t(key)


def _requested_lang(argv):
    """预扫描 --lang：让 --help 与参数错误也按所选语言输出。

    与 argparse 一致，重复给出时以最后一个为准（`--lang en build --lang zh_CN`
    最终用中文）；返回第一个会让预扫描得到的语言与实际解析结果不同。
    """
    requested = 'auto'
    for index, arg in enumerate(argv):
        if arg.startswith('--lang='):
            requested = arg.split('=', 1)[1]
        elif arg == '--lang' and index + 1 < len(argv):
            requested = argv[index + 1]
    return requested


REPO_ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = REPO_ROOT / "build"
CMAKE_FILE = REPO_ROOT / "CMakeLists.txt"
VERSIONS_FILE = REPO_ROOT / "cmake" / "third_party_versions.json"
PREFLIGHT_SCRIPT = REPO_ROOT / "cmake" / "duilib_preflight_tools.cmake"

VALID_CONFIGS = ("Debug", "Release")
VALID_ARCHES = ("auto", "x86", "x64", "arm64")
DEFAULT_CONFIG = "Release"
DEFAULT_DEPS_MODE = "prepare"
# Skia 补丁归档随仓库分发（清单 skia.patchDir，缺省为 build/skia_patch）。
DEFAULT_SKIA_PATCH_DIR = "build/skia_patch"


class BuildError(Exception):
    def __init__(self, message: str, hint: str = "", code: int = 1):
        super().__init__(message)
        self.message = message
        self.hint = hint
        self.code = code


# ---------------------------------------------------------------------------
# 纯函数（供 test_build.py 覆盖）
# ---------------------------------------------------------------------------
def normalize_arch(value: str) -> str:
    value = (value or "").strip().lower()
    if value in ("amd64", "x86_64", "x64"):
        return "x64"
    if value in ("x86", "i386", "i686", "win32"):
        return "x86"
    if value in ("arm64", "aarch64"):
        return "arm64"
    return value


def resolve_cef_version(requested: str | None, manifest: dict) -> str:
    """把 --cef-version 归一为版本清单中的键。

    109 表示旧版；latest 或未指定时取清单 cef.default，清单升级后自动跟随，
    避免把当前版本号（如 156）硬编码进命令行与帮助文本。
    """
    cef = manifest.get("cef", {}) if isinstance(manifest, dict) else {}
    default = str(cef.get("default", ""))
    versions = cef.get("versions", {})
    if not requested or requested == "latest":
        return default
    if requested not in versions:
        raise BuildError(
            T('help.cef_unknown').format(requested=requested),
            T('help.cef_unknown_choices').format(
                default=default,
                versions=T('help.list_sep').join(versions)))
    return requested


def cef_supported() -> bool:
    """当前环境是否支持 CEF：Windows MSVC、Linux、macOS；MinGW/MSYS2 与 FreeBSD 不支持。"""
    if sys.platform == "win32":
        return not os.environ.get("MSYSTEM")
    return sys.platform == "darwin" or sys.platform.startswith("linux")


def resolve_cef_enabled(requested: bool | None) -> bool:
    """把 --cef/--no-cef 归一为开关；未指定时沿用平台默认（与根工程一致）。"""
    supported = cef_supported()
    return supported if requested is None else (supported and bool(requested))


def host_arch() -> str:
    if sys.platform == "win32":
        value = os.environ.get("PROCESSOR_ARCHITEW6432") or os.environ.get("PROCESSOR_ARCHITECTURE", "")
    else:
        value = platform.machine()
    arch = normalize_arch(value)
    return arch if arch in ("x86", "x64", "arm64") else "x64"


def resolve_arch(requested: str) -> str:
    return host_arch() if requested in ("", "auto") else requested


def preset_name(arch: str, config: str) -> str:
    return f"{arch}-{config.lower()}"


def preset_build_dir(repo: Path, arch: str, config: str) -> Path:
    return repo / "out" / arch / config


def resolve_build_dir(repo: Path, arch: str, config: str, override: str | None = None) -> Path:
    if override:
        path = Path(override).expanduser()
        if not path.is_absolute():
            path = Path.cwd() / path
        return path.resolve()
    return preset_build_dir(repo, arch, config)


def _expected_compiler(toolchain: "Toolchain") -> Path | None:
    env = toolchain.env
    name = env.get("CXX") or ("cl" if sys.platform == "win32" and not env.get("MSYSTEM") else "c++")
    found = shutil.which(name, path=env.get("PATH"))
    return Path(found).resolve() if found else None


def _cached_compiler(build_dir: Path) -> Path | None:
    cache = build_dir / "CMakeCache.txt"
    if not cache.is_file():
        return None
    try:
        text = cache.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    match = re.search(r"^CMAKE_CXX_COMPILER:[^=]*=(.+)$", text, re.MULTILINE)
    if not match or not match.group(1).strip():
        return None
    return Path(match.group(1).strip())


def reset_stale_build_dir(build_dir: Path, toolchain: "Toolchain", messages, dry_run: bool) -> bool:
    """编译器切换后丢弃旧缓存。

    同一 out/<arch>/<Config> 在 MSVC 与 MinGW 之间切换时，旧 CMakeCache 仍指向
    原编译器：configure 会用新环境调用旧编译器（典型现象是 cl.exe 找不到
    kernel32.lib）。目标文件本身也不兼容，因此直接清空生成目录。

    返回是否检测到编译器切换（dry-run 时只提示、不删除），调用方据此清理
    lib/ 与 bin/ 中旧编译器的产物。
    """
    expected = _expected_compiler(toolchain)
    cached = _cached_compiler(build_dir)
    if not expected or not cached:
        return False
    try:
        same = os.path.normcase(str(expected)) == os.path.normcase(str(cached.resolve()))
    except OSError:
        same = False
    if same:
        return False
    print(messages.t("build.toolchain_changed").format(dir=build_dir, cached=cached, expected=expected),
          flush=True)
    if not dry_run:
        shutil.rmtree(build_dir)
    return True


STAMP_DIR_NAME = ".build-config"
LEGACY_STAMP_SUFFIX = ".build-config"


def _stamp_config(path: Path) -> str | None:
    """读取一个构建配置标记；空文件或不可读时返回 None。"""
    try:
        return path.read_text(encoding="utf-8", errors="replace").strip() or None
    except OSError:
        return None


def build_config_stamps(bin_dir: Path) -> dict[str, tuple[str, Path]]:
    """扫描 bin/ 下的构建配置标记，返回 {目标名: (构建配置, 标记文件)}。

    CMake 在链接后写 bin/.build-config/<目标>（见
    cmake/duilib_write_build_stamp.cmake）；旧版本写在
    bin/<目标>.build-config，仍兼容读取。同一目标两种标记并存时以新路径为准。
    """
    stamps: dict[str, tuple[str, Path]] = {}
    stamp_dir = bin_dir / STAMP_DIR_NAME
    if stamp_dir.is_dir():
        for path in sorted(stamp_dir.iterdir()):
            if not path.is_file():
                continue
            config = _stamp_config(path)
            if config:
                stamps[path.name] = (config, path)
    if bin_dir.is_dir():
        for path in sorted(bin_dir.glob("*" + LEGACY_STAMP_SUFFIX)):
            if not path.is_file():
                continue
            stem = path.name[:-len(LEGACY_STAMP_SUFFIX)]
            config = _stamp_config(path)
            if config and stem not in stamps:
                stamps[stem] = (config, path)
    return stamps


def target_bin_outputs(bin_dir: Path, target: str) -> list[Path]:
    """目标在共享 bin/ 下可能产生的产物（可执行文件或 macOS App Bundle）。"""
    candidates = [bin_dir / target,
                  bin_dir / (target + ".exe"),
                  bin_dir / (target + ".app")]
    return [path for path in candidates if path.exists() or path.is_symlink()]


def stale_build_outputs(bin_dir: Path, config: str,
                        target: str | None = None) -> list[tuple[str, str, Path, list[Path]]]:
    """找出 bin/ 中由其他配置链接出来的示例产物。

    Debug 与 Release 的示例输出同名，且都写到共享的 bin/；目标文件却按配置
    分别存放在 out/<arch>/<Config>。Ninja 只按修改时间判断链接步骤是否需要
    重跑：先构建 Debug 后，bin/ 中的文件比 Release 的目标文件新，Release 的
    链接步骤就被判为已是最新（ninja: no work to do），bin/ 一直是 Debug 产物。
    返回 [(目标, 实际配置, 标记文件, 待删除产物)]。
    """
    wanted = (target or "").strip()
    for suffix in (".exe", ".app"):
        if wanted.lower().endswith(suffix):
            wanted = wanted[:-len(suffix)]
            break
    if wanted.lower() == "all":
        wanted = ""
    stale = []
    for stem, (stamp_config, stamp_path) in sorted(build_config_stamps(bin_dir).items()):
        if wanted and stem != wanted:
            continue
        if stamp_config == config:
            continue
        outputs = target_bin_outputs(bin_dir, stem)
        if outputs:
            stale.append((stem, stamp_config, stamp_path, outputs))
    return stale


def _remove_stale_output(path: Path) -> None:
    """删除 bin/ 中另一个配置链接出来的产物，迫使当前配置重新链接。

    macOS App Bundle 不能整个删除：`Contents/Info.plist` 由 CMake 在 configure
    阶段生成，链接阶段只重建 `Contents/MacOS` 下的可执行文件。若把整个 `.app`
    删掉，重新链接后 bundle 缺少 Info.plist（没有 CFBundleIdentifier），
    LaunchServices 无法解析当前进程的 bundle，启动 SDL 时
    `+[UNUserNotificationCenter currentNotificationCenter]` 断言抛异常并把进程带崩。
    因此这里只删可执行文件，保留 Info.plist、PkgInfo 与资源目录。
    """
    if path.is_dir() and not path.is_symlink():
        if path.suffix == ".app":
            macos_dir = path / "Contents" / "MacOS"
            if macos_dir.is_dir():
                for child in sorted(macos_dir.iterdir()):
                    if child.is_dir() and not child.is_symlink():
                        shutil.rmtree(child)
                    else:
                        child.unlink()
                return
        shutil.rmtree(path)
    else:
        path.unlink()


def clear_stale_build_outputs(bin_dir: Path, config: str, target: str | None,
                              messages, dry_run: bool = False) -> list[str]:
    """删除 bin/ 中其他配置的示例产物，强制当前配置重新链接。

    只处理有配置标记的目标；没有标记时无法判断产物属于哪个配置，交由
    pack.py 的“无法确认”提示处理。--target 只清理该目标。
    """
    stale = stale_build_outputs(bin_dir, config, target)
    if not stale:
        return []
    other = ", ".join(sorted({entry[1] for entry in stale}))
    print(messages.t("build.config_switch").format(
        stale=other, count=len(stale), config=config), flush=True)
    if dry_run:
        return [entry[0] for entry in stale]
    for _stem, _stamp_config, stamp_path, outputs in stale:
        for path in outputs:
            try:
                _remove_stale_output(path)
            except FileNotFoundError:
                continue
            except OSError as exc:
                raise BuildError(
                    messages.t("build.clean_failed").format(path=path, error=exc),
                    messages.hint("build.clean_failed_hint"))
        try:
            stamp_path.unlink()
        except FileNotFoundError:
            pass
        except OSError as exc:
            raise BuildError(
                messages.t("build.clean_failed").format(path=stamp_path, error=exc),
                messages.hint("build.clean_failed_hint"))
    return [entry[0] for entry in stale]


# 编译器（VS 版本/工具集）切换后要整体删除的生成目录：
#   lib/             全部库产物；VS 解决方案同样输出到这里（见 msvc/PropertySheets）
#   build/build_temp VS 解决方案的中间目录（IntDir 不含工具集，切换后会复用旧 .obj）
COMPILER_OUTPUT_DIRS = ("lib", "build/build_temp")

# bin/ 中由编译器生成的产物；用白名单模式而非删除整个 bin/，
# 以便保留 resources/、libcef_win*/、缓存目录、WebView2Loader.dll 等运行时资源。
COMPILER_BIN_PATTERNS = ("*.exe", "*.pdb", "*.ilk", "*.exp", "*.dSYM", "*.dylib",
                         "*.so", "*.so.*", "duilib*.dll")


def compiler_output_paths(repo_root: Path) -> list[Path]:
    """列出编译器切换后应删除的产物路径。

    lib/ 与 build/build_temp 整个删除；bin/ 中删除可执行文件与调试文件，并按
    构建配置标记补充删除无后缀可执行文件（Unix）与 macOS App Bundle。
    """
    paths: list[Path] = []
    for relative in COMPILER_OUTPUT_DIRS:
        path = repo_root / relative
        if path.exists():
            paths.append(path)
    bin_dir = repo_root / "bin"
    if bin_dir.is_dir():
        for pattern in COMPILER_BIN_PATTERNS:
            paths.extend(sorted(bin_dir.glob(pattern)))
        for stem in build_config_stamps(bin_dir):
            paths.extend(target_bin_outputs(bin_dir, stem))
        stamp_dir = bin_dir / STAMP_DIR_NAME
        if stamp_dir.is_dir():
            paths.append(stamp_dir)
        paths.extend(sorted(bin_dir.glob("*" + LEGACY_STAMP_SUFFIX)))
    unique: list[Path] = []
    seen: set[str] = set()
    for path in paths:
        key = os.path.normcase(str(path))
        if key not in seen:
            seen.add(key)
            unique.append(path)
    return unique


def clean_compiler_outputs(repo_root: Path, messages, dry_run: bool) -> list[Path]:
    """切换编译器后删除旧编译器的产物，不同工具集的产物无需共存。

    构建树（out/）由 reset_stale_build_dir 清空，但 lib/ 与 bin/ 不在构建树内：
    旧的 .lib 会被新工具链接进目标，旧的 .exe/.pdb 也无法判断出自哪个工具集。
    这里直接删除编译产物（bin/ 的运行时资源保留），让新编译器重新生成。
    """
    paths = compiler_output_paths(repo_root)
    if not paths:
        return []
    print(messages.t("build.compiler_outputs").format(count=len(paths)), flush=True)
    if dry_run:
        return paths
    for path in paths:
        try:
            _remove_stale_output(path)
        except FileNotFoundError:
            continue
        except OSError as exc:
            raise BuildError(
                messages.t("build.clean_failed").format(path=path, error=exc),
                messages.hint("build.clean_failed_hint"))
    return paths


BUILD_MODE_STAMP_NAME = ".duilib-build-mode"
MSVC_DLL_FLAG = REPO_ROOT / "msvc" / "PropertySheets" / "duilib_dll.flag"


def requested_build_mode(args) -> str:
    """本次构建的 CRT/DLL 模式；非 Windows MSVC 环境不参与切换检测。"""
    if sys.platform != "win32" or os.environ.get("MSYSTEM"):
        return "default"
    if getattr(args, "dll", False):
        return "dll"
    return "md" if getattr(args, "md", False) else "mt"


def _cached_build_mode(build_dir: Path) -> str | None:
    """从旧构建目录的 CMakeCache 推断上次模式（兼容升级前的构建目录）。"""
    cache = build_dir / "CMakeCache.txt"
    if not cache.is_file():
        return None
    try:
        text = cache.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None

    def cached_bool(name: str) -> bool:
        match = re.search(rf"^{name}:BOOL=(ON|OFF)$", text, re.MULTILINE)
        return bool(match and match.group(1) == "ON")

    if cached_bool("DUILIB_DLL"):
        return "dll"
    return "md" if cached_bool("DUILIB_MD") else "mt"


def reset_stale_build_mode(build_dir: Path, args, messages, dry_run: bool,
                           clean_stale_runtime: bool = True) -> str | None:
    """运行库/DLL 模式切换后清理构建树。

    MSVC 的 /MT 与 /MD 目标文件、CEF wrapper 的静态库互不兼容；旧构建目录
    继续复用时，只能靠命令行变化触发重编（Visual Studio 生成器不一定跟踪），
    容易出现旧的 /MT wrapper 被链进新的 DLL。这里在构建目录记录模式，
    切换时直接清理，保证 wrapper 与全部目标按新模式重新编译。
    clean_stale_runtime 为真时（仅 build 命令）还会清理 bin/ 中不属于静态
    构建的 duilib DLL / SDL3.dll；deps 等命令不应改动已有构建产物。
    返回被清理的旧模式（未切换时返回 None）。
    """
    mode = requested_build_mode(args)
    if mode == "default":
        return None
    stamp = build_dir / BUILD_MODE_STAMP_NAME
    previous = (_stamp_config(stamp) or _cached_build_mode(build_dir)
                if build_dir.is_dir() else None)
    changed = previous is not None and previous != mode
    if changed:
        print(messages.t("build.mode_changed").format(
            dir=build_dir, previous=previous, mode=mode), flush=True)
        if not dry_run:
            shutil.rmtree(build_dir)
    if clean_stale_runtime and not dry_run and mode != "dll":
        # 静态模式下 bin/ 不应保留旧的 duilib DLL / SDL3.dll，否则 pack.py 会
        # 误判为 DLL 包或携带不属于当前构建的 SDL 运行库。这里不依赖模式标记：
        # `build.py clean` 删除 out/ 后标记也会丢失，再次静态构建时仍可能残留
        # 上一轮 DLL 产物。
        stale_runtime = list((REPO_ROOT / "bin").glob("duilib*.dll"))
        sdl_dll = REPO_ROOT / "bin" / "SDL3.dll"
        if sdl_dll.is_file():
            stale_runtime.append(sdl_dll)
        failed = []
        for path in stale_runtime:
            for _ in range(3):
                try:
                    path.unlink()
                    break
                except FileNotFoundError:
                    break
                except OSError:
                    time.sleep(0.3)
            else:
                failed.append(path.name)
        if failed:
            print(messages.t("build.stale_runtime_failed").format(
                names=", ".join(failed)), flush=True)
    return previous if changed else None


def write_build_mode_stamp(build_dir: Path, args, dry_run: bool) -> None:
    mode = requested_build_mode(args)
    if mode == "default":
        return
    if dry_run:
        return
    try:
        build_dir.mkdir(parents=True, exist_ok=True)
        (build_dir / BUILD_MODE_STAMP_NAME).write_text(mode, encoding="utf-8")
    except OSError:
        # 标记只用于下次切换检测，写失败不应让构建失败。
        pass


def sync_msvc_dll_flag(enabled: bool, messages, dry_run: bool) -> None:
    """让 MSBuild 的属性表与本入口的 DLL 模式保持一致。

    CMake 构建（build.py）与 VS 工程共用 bin/、lib/；如果 flag 不跟随，切换
    入口后另一套构建会沿用旧模式。flag 本身被 gitignore。
    """
    if sys.platform != "win32" or os.environ.get("MSYSTEM"):
        return
    exists = MSVC_DLL_FLAG.is_file()
    if exists == enabled:
        return
    state = "ON" if enabled else "OFF"
    print(messages.t("build.dll_flag").format(state=state), flush=True)
    if dry_run:
        return
    try:
        if enabled:
            MSVC_DLL_FLAG.parent.mkdir(parents=True, exist_ok=True)
            MSVC_DLL_FLAG.write_text(
                "DLL mode marker for nim_duilib.\n"
                "Managed by build/build.py --dll; delete this file to switch "
                "the MSBuild projects back to static mode.\n",
                encoding="utf-8")
        else:
            MSVC_DLL_FLAG.unlink()
    except OSError as exc:
        raise BuildError(
            messages.t("build.clean_failed").format(path=MSVC_DLL_FLAG, error=exc),
            messages.hint("build.clean_failed_hint"))


def load_manifest(path: Path) -> dict:
    with path.open("r", encoding="utf-8") as handle:
        data = json.load(handle)
    if data.get("schemaVersion") != 1:
        raise ValueError("unsupported schemaVersion")
    for section in ("skia", "sdl", "cef"):
        block = data.get(section)
        if not isinstance(block, dict) or not block.get("default"):
            raise ValueError(f"missing {section}.default")
    skia_default = data["skia"]["default"]
    if skia_default not in data["skia"].get("refs", {}):
        raise ValueError("skia.default not present in refs")
    sdl_default = data["sdl"]["default"]
    if sdl_default not in data["sdl"].get("refs", {}):
        raise ValueError("sdl.default not present in refs")
    cef_default = str(data["cef"]["default"])
    if cef_default not in data["cef"].get("versions", {}):
        raise ValueError("cef.default not present in versions")
    return data


def cef_archive_entry(manifest: dict, version: str, platform_name: str, arch: str) -> dict | None:
    versions = manifest.get("cef", {}).get("versions", {})
    return versions.get(str(version), {}).get("archives", {}).get(f"{platform_name}/{arch}")


def platform_name() -> str:
    if sys.platform == "win32":
        return "windows"
    if sys.platform == "darwin":
        return "macos"
    if sys.platform.startswith("freebsd"):
        return "freebsd"
    return "linux"


# ---------------------------------------------------------------------------
# 参数解析
# ---------------------------------------------------------------------------
def _platform_help(windows_key: str, other_key: str) -> str:
    """按当前平台选择帮助文案 key：只在有实际效果的平台上完整说明。"""
    return T(windows_key) if sys.platform == "win32" else T(other_key)


def _add_common_options(parser: argparse.ArgumentParser, suppress_defaults: bool = False) -> None:
    """公共选项。

    子命令解析器也定义同一批选项，以便 `build.py build --config Debug` 可用；
    子命令侧必须抑制默认值，否则 argparse 会用子命令的默认值覆盖写在子命令
    前面的选项（`build.py --config Debug build` 会变回 Release）。
    """

    def default(value):
        return argparse.SUPPRESS if suppress_defaults else value

    parser.add_argument("--config", choices=VALID_CONFIGS, default=default(DEFAULT_CONFIG),
                        help=T("help.config"))
    parser.add_argument("--arch", choices=VALID_ARCHES, default=default("auto"),
                        help=T("help.arch"))
    parser.add_argument("--lang", choices=("auto", "zh_CN", "en"), default=default("auto"),
                        help=T("help.lang"))
    parser.add_argument("--build-dir", default=default(None), help=T("help.build_dir"))
    parser.add_argument("--deps-root", default=default(None), help=T("help.deps_root"))
    parser.add_argument("--jobs", type=int, default=default(None),
                        help=T("help.jobs"))
    parser.add_argument("--offline", action="store_true", default=default(False),
                        help=T("help.offline"))
    parser.add_argument("--dry-run", action="store_true", default=default(False),
                        help=T("help.dry_run"))
    parser.add_argument("--cmake-arg", action="append", default=default([]),
                        help=T("help.cmake_arg"))
    parser.add_argument("--build-arg", action="append", default=default([]),
                        help=T("help.build_arg"))
    parser.add_argument("--vs-version", default=default(None),
                        help=_platform_help("help.vs_windows", "help.vs_other"))
    parser.add_argument("--cef-version", metavar="VERSION", default=default(None),
                        help=T("help.cef_version"))
    parser.add_argument("--skia-ref", default=default(None), help=T("help.skia_ref"))
    parser.add_argument("--sdl-ref", default=default(None), help=T("help.sdl_ref"))
    parser.add_argument("--sdl", dest="sdl", action="store_true", default=default(None),
                        help=_platform_help("help.sdl_windows", "help.sdl_other"))
    parser.add_argument("--no-sdl", dest="sdl", action="store_false", default=default(None),
                        help=_platform_help("help.no_sdl_windows", "help.no_sdl_other"))
    parser.add_argument("--cef", dest="cef", action="store_true", default=default(None),
                        help=_platform_help("help.cef_windows", "help.cef_other"))
    parser.add_argument("--no-cef", dest="cef", action="store_false", default=default(None),
                        help=_platform_help("help.no_cef_windows", "help.no_cef_other"))
    parser.add_argument("--md", action="store_true", default=default(False),
                        help=_platform_help("help.md_windows", "help.md_other"))
    parser.add_argument("--dll", action="store_true", default=default(False),
                        help=_platform_help("help.dll_windows", "help.dll_other"))
    parser.add_argument("--no-absolute-rpath", dest="rpath_absolute",
                        action="store_false", default=default(True),
                        help=_platform_help("help.rpath_windows", "help.rpath_other"))
    parser.add_argument("--cef-archive", default=default(None),
                        help=T("help.cef_archive"))


def build_parser() -> argparse.ArgumentParser:
    main_common = argparse.ArgumentParser(add_help=False)
    _add_common_options(main_common)
    sub_common = argparse.ArgumentParser(add_help=False)
    _add_common_options(sub_common, suppress_defaults=True)

    parser = argparse.ArgumentParser(
        prog="build.py",
        description=T("help.description"),
        epilog=T("help.epilog"),
        formatter_class=argparse.RawDescriptionHelpFormatter,
        parents=[main_common])
    sub = parser.add_subparsers(dest="command")

    build_parser_ = sub.add_parser("build", parents=[sub_common], help=T("help.cmd_build"))
    build_parser_.add_argument("--no-deps", action="store_true",
                               help=T("help.no_deps"))
    build_parser_.add_argument("--target", default=None,
                               help=T("help.target"))
    build_parser_.add_argument("--no-examples", action="store_true",
                               help=T("help.no_examples"))

    deps_parser = sub.add_parser("deps", parents=[sub_common],
                                 help=T("help.cmd_deps"))
    deps_parser.add_argument("--force", action="store_true",
                             help=T("help.force"))
    deps_parser.add_argument("--no-examples", action="store_true", help=argparse.SUPPRESS)

    sub.add_parser("doctor", parents=[sub_common], help=T("help.cmd_doctor"))

    sub.add_parser("test", parents=[sub_common], help=T("help.cmd_test"))

    pack_parser = sub.add_parser("pack", parents=[sub_common], help=T("help.cmd_pack"))
    pack_parser.add_argument("--with-cef", action="store_true",
                             help=T("help.with_cef"))
    pack_parser.add_argument("--with-sdl", action="store_true",
                             help=T("help.with_sdl"))
    pack_parser.add_argument("--with-examples", action="store_true",
                             help=T("help.with_examples"))
    pack_parser.add_argument("--out-dir", default=None, help=T("help.out_dir"))
    pack_parser.add_argument("--pack-arg", action="append", default=[],
                             help=T("help.pack_arg"))

    clean_parser = sub.add_parser("clean", parents=[sub_common],
                                  help=T("help.cmd_clean"))
    clean_parser.add_argument("--deps", action="store_true",
                              help=T("help.clean_deps"))

    return parser


def parse_args(argv=None) -> argparse.Namespace:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.command is None:
        args.command = "build"
        args.no_deps = False
        args.target = None
        args.no_examples = False
    # 子命令未提供的属性补默认，便于统一处理
    for name, default in (("force", False), ("with_cef", False), ("with_sdl", False),
                          ("with_examples", False), ("out_dir", None), ("pack_arg", []),
                          ("dll", False)):
        if not hasattr(args, name):
            setattr(args, name, default)
    if args.dll:
        if sys.platform != "win32" or os.environ.get("MSYSTEM"):
            parser.error(T("help.dll_platform"))
        # DLL 必须使用动态运行库，避免 wrapper/第三方库的 /MT 冲突。
        args.md = True
    return args


# ---------------------------------------------------------------------------
# 执行辅助
# ---------------------------------------------------------------------------
def _format_command(command) -> str:
    if sys.platform == "win32":
        return subprocess.list2cmdline([str(part) for part in command])
    import shlex
    return shlex.join([str(part) for part in command])


class Runner:
    def __init__(self, env: dict, dry_run: bool = False, verbose: bool = True):
        self.env = env
        self.dry_run = dry_run
        self.verbose = verbose

    def run(self, command, cwd: Path | None = None) -> int:
        if self.verbose:
            print("+ " + _format_command(command), flush=True)
        if self.dry_run:
            return 0
        completed = subprocess.run(
            [str(part) for part in command],
            cwd=str(cwd) if cwd else None,
            env=self.env)
        return completed.returncode


def _find_vswhere() -> Path | None:
    candidates = []
    for env_name in ("ProgramFiles(x86)", "ProgramFiles"):
        base = os.environ.get(env_name)
        if base:
            candidates.append(Path(base) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe")
    candidates.append(Path("vswhere.exe"))
    for candidate in candidates:
        if candidate.is_file():
            return candidate
        if candidate.name == "vswhere.exe":
            found = shutil.which("vswhere")
            if found:
                return Path(found)
    return None


def _vswhere_installation(vs_version: str | None) -> Path | None:
    vswhere = _find_vswhere()
    if not vswhere:
        return None
    command = [str(vswhere), "-latest", "-products", "*",
               "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
               "-property", "installationPath"]
    if vs_version:
        try:
            major = int(str(vs_version).split(".")[0])
            command[2:2] = ["-version", f"[{major}.0,{major + 1}.0)"]
        except ValueError:
            command[2:2] = ["-version", str(vs_version)]
    try:
        completed = subprocess.run(command, capture_output=True)
    except OSError:
        return None
    if completed.returncode != 0:
        return None
    text = completed.stdout.decode("mbcs" if sys.platform == "win32" else "utf-8",
                                   errors="replace").strip()
    if not text:
        return None
    path = Path(text.splitlines()[0].strip())
    return path if path.is_dir() else None


# CMake 的 Visual Studio 生成器名随 VS 版本变化（VS 2026 起为 18）。
_VS_GENERATOR_BY_MAJOR = {
    15: "Visual Studio 15 2017",
    16: "Visual Studio 16 2019",
    17: "Visual Studio 17 2022",
    18: "Visual Studio 18 2026",
}
# VS 安装布局：<root>\Microsoft Visual Studio\<版本目录>\<Edition>，
# 版本目录为年份（2017/2019/2022）或 2026 起的主版本号（18）。
_VS_MAJOR_BY_INSTALL_DIR = {
    "2017": 15, "2019": 16, "2022": 17, "2026": 18,
    "15": 15, "16": 16, "17": 17, "18": 18,
}


def vs_generator_name(install: Path | None) -> str:
    """由 VS 安装路径推断对应的 CMake 生成器名。

    没有 Ninja 时要退回多配置的 VS 生成器，生成器名必须与实际安装的 VS 版本
    一致：只装了 VS 2026（目录 `18`）的机器用 "Visual Studio 17 2022" 会配置失败。
    无法识别版本目录（或没有安装路径）时沿用 VS 2022 的名字。
    """
    if install is not None:
        major = _VS_MAJOR_BY_INSTALL_DIR.get(install.parent.name.strip().lower())
        if major is not None:
            return _VS_GENERATOR_BY_MAJOR[major]
    return _VS_GENERATOR_BY_MAJOR[17]


def _vcvars_platform(arch: str) -> str:
    """vcvarsall.bat 的平台参数（`主机_目标` 形式，单段表示原生工具）。

    arm64 需要区分主机：VS 默认只装 x64 主机的交叉工具（bin/Hostx64/arm64），
    直接传 `arm64` 会要求 Hostarm64 原生工具集，未安装时报
    "tools for arm64 are not installed"，与「已装 ARM64 生成工具」的实际状态不符。
    """
    if arch != "arm64":
        return arch
    return {"x64": "amd64_arm64", "x86": "x86_arm64", "arm64": "arm64"}[host_arch()]


def _msvc_environment(arch: str, vs_version: str | None) -> tuple[dict, Path | None]:
    install = _vswhere_installation(vs_version)
    if not install:
        return dict(os.environ), None
    vcvars = install / "VC" / "Auxiliary" / "Build" / "vcvarsall.bat"
    if not vcvars.is_file():
        return dict(os.environ), install
    vs_arch = _vcvars_platform(arch)
    command = f'call "{vcvars}" {vs_arch} >nul && set'
    # 不能把带引号的批处理命令当成 argv 传给 cmd /c：Windows argv 转义会引入 \"；
    # 改用 shell=True 让 cmd 自己解析整条命令。
    completed = subprocess.run(command, shell=True, capture_output=True)
    if completed.returncode != 0:
        raise BuildError("[ERROR] failed to initialize the Visual Studio environment",
                         "run 'build.py doctor', or open a Developer Command Prompt and retry")
    env = dict(os.environ)
    text = completed.stdout.decode("mbcs" if sys.platform == "win32" else "utf-8",
                                   errors="replace")
    for line in text.splitlines():
        if "=" not in line or line.startswith("="):
            continue
        key, value = line.split("=", 1)
        # Windows 环境变量名不区分大小写，统一成大写，避免 "Path"/"PATH" 两份并存。
        key = key.upper()
        for existing in [name for name in env if name.upper() == key]:
            del env[existing]
        env[key] = value
    # 目标架构的 MSVC 工具集未安装时，vcvarsall 仍返回成功但 PATH 中没有 cl，
    # CMake 只会报 "No CMAKE_C_COMPILER could be found"；这里提前给出明确提示
    if not shutil.which("cl", path=env.get("PATH")):
        raise BuildError(
            f"[ERROR] Visual Studio C++ tools for {arch} are not installed",
            f"open the Visual Studio Installer and add the MSVC {arch} build tools component "
            "(Individual components > MSVC ... build tools), then reopen the terminal")
    return env, install


def _bundled_ninja_path() -> Path:
    """归档自带的 ninja 解压后的落地位置（在 out/ 下，`build.py clean` 会一并删除）。"""
    return REPO_ROOT / "out" / ".duilib-tools" / "bin" / "ninja.exe"


def _ninja_from_patch_archive(args) -> Path | None:
    """从 Skia 补丁归档解压自带的 bin/ninja.exe，供 VS 未安装 ninja 可选组件的环境使用。

    归档随仓库分发；解压目标见 _bundled_ninja_path()，避免写入尚未 clone 的 skia
    源码树。取到后仍使用 Ninja 生成器与预设，不必退回 MSBuild。
    """
    if sys.platform != "win32":
        return None
    try:
        manifest = load_manifest(VERSIONS_FILE)
    except (OSError, ValueError):
        # 清单损坏时交给 configure 阶段统一报错
        return None
    patch = _skia_patch_archive(manifest, args)
    if patch is None or not patch.is_file():
        return None
    target = _bundled_ninja_path()
    if not target.is_file():
        try:
            with zipfile.ZipFile(patch) as archive:
                if "bin/ninja.exe" not in archive.namelist():
                    return None
                target.parent.mkdir(parents=True, exist_ok=True)
                with archive.open("bin/ninja.exe") as source:
                    target.write_bytes(source.read())
        except (OSError, KeyError, zipfile.BadZipFile):
            return None
    return target if target.is_file() else None


CMAKE_MINIMUM_VERSION = (3, 25)


def _cmake_version(cmake: str) -> str:
    """返回 `cmake --version` 报告的版本号；无法解析时返回空字符串。"""
    try:
        completed = subprocess.run([cmake, "--version"], capture_output=True, text=True,
                                   errors="replace")
    except OSError:
        return ""
    match = re.search(r"cmake version (\d+\.\d+(?:\.\d+)?)", completed.stdout or "")
    return match.group(1) if match else ""


def _cmake_too_old(version: str) -> bool:
    try:
        parts = tuple(int(part) for part in version.split("."))
    except ValueError:
        return False
    return bool(parts) and parts < CMAKE_MINIMUM_VERSION


def find_cmake(env: dict | None = None, vs_install: Path | None = None) -> str | None:
    """定位 cmake 可执行文件。

    查找顺序：DUILIB_CMAKE_EXECUTABLE（显式覆盖）-> PATH -> Visual Studio 自带
    的 CMake（VS 安装目录、VSINSTALLDIR 或 vswhere 推导）。后两级用于“cmake 不在
    PATH、但装过 Visual Studio”的环境；`build.py test` 与各子命令共用这一套判定，
    避免测试只因为 PATH 里没有 cmake 就被跳过。
    """
    env = os.environ if env is None else env
    override = env.get("DUILIB_CMAKE_EXECUTABLE") or os.environ.get("DUILIB_CMAKE_EXECUTABLE", "")
    if override:
        path = Path(override).expanduser()
        if path.is_file():
            return str(path)
    found = shutil.which("cmake", path=env.get("PATH"))
    if found:
        return found
    install = vs_install
    if install is None and env.get("VSINSTALLDIR"):
        install = Path(env["VSINSTALLDIR"])
    if install is None and sys.platform == "win32":
        install = _vswhere_installation(None)
    if install:
        candidate = (install / "Common7" / "IDE" / "CommonExtensions" / "Microsoft"
                     / "CMake" / "CMake" / "bin" / "cmake.exe")
        if candidate.is_file():
            return str(candidate)
    return None


def _find_ninja(env: dict, vs_install: Path | None, args=None) -> Path | None:
    """查找 ninja：环境变量覆盖、PATH、VS 安装目录、已解压的 skia/bin、补丁归档自带的副本。"""
    override = env.get("DUILIB_NINJA_EXECUTABLE", "")
    if override:
        path = Path(override).expanduser()
        if path.is_file():
            return path
    found = shutil.which("ninja", path=env.get("PATH"))
    if found:
        return Path(found)
    if vs_install:
        candidate = vs_install / "Common7" / "IDE" / "CommonExtensions" / "Microsoft" / "CMake" / "Ninja" / "ninja.exe"
        if candidate.is_file():
            return candidate
    if args is not None:
        name = "ninja.exe" if sys.platform == "win32" else "ninja"
        prepared = _deps_root(args) / "skia" / "bin" / name
        if prepared.is_file():
            return prepared
        return _ninja_from_patch_archive(args)
    return None


class Toolchain:
    def __init__(self, env: dict, generator: str, vs_install: Path | None, ninja: Path | None):
        self.env = env
        self.generator = generator
        self.vs_install = vs_install
        self.ninja = ninja

    @property
    def use_preset(self) -> bool:
        return self.generator == "Ninja"


def _is_uos() -> bool:
    """统信 UOS：clang++ 链接会失败，旧脚本固定改用 gcc。"""
    try:
        text = Path("/etc/os-release").read_text(encoding="utf-8", errors="replace")
    except OSError:
        return False
    return any(line.strip().strip('"') == "ID=uos" for line in text.splitlines())


def _compiler_triple(compiler: str, env: dict) -> str:
    found = shutil.which(compiler, path=env.get("PATH"))
    if not found:
        return ""
    try:
        result = subprocess.run([found, "-dumpmachine"], capture_output=True,
                                text=True, timeout=30)
    except (OSError, subprocess.SubprocessError):
        return ""
    return (result.stdout or "").strip() if result.returncode == 0 else ""


def _require_mingw_toolchain(env: dict) -> None:
    """MSYS2 下只接受目标为 mingw-w64 的编译器，否则会产出 MSYS 程序。"""
    env_cc, env_cxx = env.get("CC"), env.get("CXX")
    explicit = bool(env_cc and env_cxx)
    pairs = [(env_cc, env_cxx)] if explicit else [("clang", "clang++"), ("gcc", "g++")]
    for cc, cxx in pairs:
        if not cc or not cxx:
            continue
        triple = _compiler_triple(cc, env)
        if ("mingw" in triple or "w64-windows-gnu" in triple) and _compiler_triple(cxx, env):
            if not explicit:
                env["CC"], env["CXX"] = cc, cxx
            return
    raise BuildError(
        "[ERROR] no mingw-w64 targeted C/C++ compiler found",
        "run from an MSYS2 MINGW64/UCRT64/CLANG64 shell, where gcc/clang target *mingw*")


def detect_toolchain(arch: str, vs_version: str | None, args=None) -> Toolchain:
    env = dict(os.environ)
    vs_install = None
    if sys.platform == "win32" and not env.get("MSYSTEM"):
        env, vs_install = _msvc_environment(arch, vs_version)
        if vs_install is None and not shutil.which("cl", path=env.get("PATH")):
            raise BuildError(
                "[ERROR] Visual Studio 2022+ with the C++ workload was not found",
                "install Visual Studio 2022 (or newer) with 'Desktop development with C++'")
    elif sys.platform == "win32" and env.get("MSYSTEM"):
        _require_mingw_toolchain(env)
    elif sys.platform != "win32" and not env.get("CC") and not env.get("CXX") and _is_uos():
        # 与旧脚本一致：UOS 上 clang++ 链接会失败，未显式指定编译器时固定 gcc
        env["CC"], env["CXX"] = "gcc", "g++"
    ninja = _find_ninja(env, vs_install, args)
    if ninja:
        # 只有当 ninja 不来自 PATH（VS 自带、skia/bin、补丁归档）时才把它的目录
        # 前置到 PATH。已能从 PATH 找到时再前置，等于把 ninja 所在目录（Linux 上
        # 通常是 /usr/bin）顶到最前，会遮蔽 PATH 中优先级更高的 cmake：后续
        # find_cmake 就会拿到 /usr/bin/cmake 这类旧版本，而 `--preset` 需要 3.25+。
        if shutil.which("ninja", path=env.get("PATH", "")) is None:
            env["PATH"] = str(ninja.parent) + os.pathsep + env.get("PATH", "")
        generator = "Ninja"
    elif sys.platform == "win32" and not env.get("MSYSTEM"):
        # 没有 Ninja 时退回多配置的 VS 生成器；名字按实际安装的 VS 版本取，
        # 固定写 17 2022 会让只装了 VS 2026 的机器配置失败。
        generator = vs_generator_name(vs_install)
    else:
        generator = "Unix Makefiles"
    return Toolchain(env, generator, vs_install, ninja)


# ---------------------------------------------------------------------------
# CMake 参数
# ---------------------------------------------------------------------------
def _cmake_defines(args, arch: str, deps_mode: str, force: bool) -> list:
    manifest = load_manifest(VERSIONS_FILE)
    defines = [
        f"-DDUILIB_TARGET_ARCH={arch}",
        f"-DDUILIB_DEPS_MODE={deps_mode}",
        f"-DDUILIB_LANG={'zh_CN' if args.lang == 'zh_CN' else 'auto' if args.lang == 'auto' else 'en'}",
        f"-DDUILIB_OFFLINE={'ON' if args.offline else 'OFF'}",
        f"-DDUILIB_DEPS_FORCE={'ON' if force else 'OFF'}",
    ]
    if args.deps_root:
        defines.append(f"-DDUILIB_DEPS_ROOT={Path(args.deps_root).expanduser().resolve()}")

    # 以下选项在 CMake 缓存中是有状态的：只传 ON 或只在传入时传值，会让上一次
    # 调用的取值（如 --no-examples、--md、--sdl、--cef-version 109）残留在同一个
    # out/<arch>/<Config> 里，之后的“默认”构建实际仍沿用旧选项。这里每次都显式
    # 传入解析后的取值，保证每次调用的配置只由本次命令行决定。
    if args.sdl is not None:
        sdl_enabled = args.sdl
    else:
        # 与根工程默认一致：Windows（含 MinGW）默认关闭，其他平台强制开启。
        # DLL 模式也不隐式开启 SDL：Windows 上 SDL 体验不如原生实现，需要时
        # 显式 --sdl。DLL 模式只需 Skia 的 .md/.mdd 变体，SDL 关闭时
        # deps 不会 clone/build SDL3。
        sdl_enabled = sys.platform != "win32"
    defines.append(f"-DDUILIB_ENABLE_SDL={'ON' if sdl_enabled else 'OFF'}")
    defines.append(f"-DDUILIB_MD={'ON' if args.md else 'OFF'}")
    defines.append(f"-DDUILIB_DLL={'ON' if getattr(args, 'dll', False) else 'OFF'}")
    # Unix rpath 的绝对兜底默认开启；发布构建可用 --no-absolute-rpath。
    rpath_absolute = getattr(args, "rpath_absolute", True)
    defines.append(f"-DDUILIB_RPATH_ABSOLUTE={'ON' if rpath_absolute else 'OFF'}")
    defines.append(f"-DDUILIB_BUILD_EXAMPLES={'OFF' if getattr(args, 'no_examples', False) else 'ON'}")
    # CEF 是否编译进库：默认与根工程一致（Windows MSVC、Linux、macOS 开启；
    # MinGW/MSYS2 与 FreeBSD 关闭），可用 --cef / --no-cef 显式控制。这也是有状态
    # 的缓存项：一旦某次用 `--cmake-arg=-DDUILIB_ENABLE_CEF=OFF` 关掉，后续不传就会
    # 一直沿用旧值。这里每次显式传入，用户仍可用 `--cmake-arg` 覆盖（它排在最后）。
    cef_enabled = resolve_cef_enabled(getattr(args, "cef", None))
    defines.append(f"-DDUILIB_ENABLE_CEF={'ON' if cef_enabled else 'OFF'}")
    defines.append(f"-DDUILIB_CEF_VERSION={resolve_cef_version(args.cef_version, manifest)}")
    defines.append(f"-DDUILIB_SKIA_REF={args.skia_ref or manifest['skia']['default']}")
    defines.append(f"-DDUILIB_SDL_REF={args.sdl_ref or manifest['sdl']['default']}")
    archive = Path(args.cef_archive).expanduser().resolve() if args.cef_archive else ""
    defines.append(f"-DDUILIB_CEF_ARCHIVE={archive}")

    defines.extend(args.cmake_arg)
    return defines, manifest


def _configure_command(args, toolchain: Toolchain, arch: str, config: str,
                       build_dir: Path, deps_mode: str, force: bool) -> list:
    defines, _ = _cmake_defines(args, arch, deps_mode, force)
    command = [find_cmake(toolchain.env, toolchain.vs_install) or "cmake"]
    if toolchain.use_preset and not args.build_dir:
        command += ["--preset", preset_name(arch, config)]
    else:
        command += ["-S", str(REPO_ROOT), "-B", str(build_dir), "-G", toolchain.generator]
        if toolchain.generator.startswith("Visual Studio"):
            platform_map = {"x86": "Win32", "x64": "x64", "arm64": "ARM64"}
            command += ["-A", platform_map[arch]]
        if not toolchain.generator.startswith("Visual Studio"):
            command += [f"-DCMAKE_BUILD_TYPE={config}"]
    command += defines
    return command


def _build_command(args, toolchain: Toolchain, build_dir: Path, config: str,
                   target: str | None = None) -> list:
    cmake = find_cmake(toolchain.env, toolchain.vs_install) or "cmake"
    command = [cmake, "--build", str(build_dir)]
    if toolchain.generator.startswith("Visual Studio"):
        command += ["--config", config]
    jobs = args.jobs
    if jobs is None:
        jobs = os.cpu_count() or 4
    command += ["--parallel", str(jobs)]
    if target:
        command += ["--target", target]
    command += args.build_arg
    return command


# ---------------------------------------------------------------------------
# 命令实现
# ---------------------------------------------------------------------------
def _require_cmake(messages) -> str:
    cmake = find_cmake()
    if not cmake:
        raise BuildError(messages.t("build.cmake_missing"), messages.hint("build.cmake_missing_hint"))
    if _cmake_too_old(_cmake_version(cmake)):
        raise BuildError(messages.t("preflight.cmake_too_old"),
                         messages.hint("preflight.cmake_too_old_hint"))
    return cmake


def _prepare(args, messages, runner: Runner, toolchain: Toolchain,
             arch: str, build_dir: Path, deps_mode: str, force: bool) -> None:
    print(messages.t("build.configuring") + f" (deps: {deps_mode})", flush=True)
    command = _configure_command(args, toolchain, arch, args.config, build_dir,
                                 deps_mode, force)
    if runner.run(command, cwd=REPO_ROOT) != 0:
        raise BuildError(messages.t("build.failed"), messages.hint("build.failed_hint"))
    print(messages.t("build.building") + " (deps)", flush=True)
    if runner.run(_build_command(args, toolchain, build_dir, args.config, "duilib_deps"),
                  cwd=REPO_ROOT) != 0:
        raise BuildError(messages.t("build.failed"), messages.hint("build.failed_hint"))
    write_build_mode_stamp(build_dir, args, runner.dry_run)


def _check_cef_archive(args, messages) -> None:
    """--cef-archive 指向不存在的文件时提前给出明确错误。"""
    if not args.cef_archive:
        return
    # 关闭 CEF 时不下载/不校验归档，保留该参数也不影响构建。
    if not resolve_cef_enabled(getattr(args, "cef", None)):
        return
    path = Path(args.cef_archive).expanduser().resolve()
    if not path.is_file():
        raise BuildError(messages.t("build.cef_archive_missing") + f": {path}",
                         messages.hint("build.cef_archive_missing_hint"))


def _deps_root(args) -> Path:
    return Path(args.deps_root).expanduser().resolve() if args.deps_root else REPO_ROOT.parent


def _git_capture(repo: Path, args: list[str]) -> tuple[int, str]:
    """执行只读 git 查询，返回 (退出码, 标准输出)。git 不可用时返回 (1, "")。"""
    try:
        completed = subprocess.run(["git", "-C", str(repo), *args],
                                   capture_output=True, text=True, errors="replace")
    except OSError:
        return 1, ""
    return completed.returncode, completed.stdout.strip()


def git_head(repo: Path) -> str:
    """仓库当前的提交哈希；不是 git 仓库时返回空串。"""
    if not (repo / ".git").is_dir():
        return ""
    code, output = _git_capture(repo, ["rev-parse", "HEAD"])
    return output if code == 0 else ""


def resolve_git_ref(repo: Path, ref: dict) -> str:
    """把清单 ref（commit/tag/branch）解析成本地仓库里的提交；解析不到返回空串。"""
    if not isinstance(ref, dict) or not (repo / ".git").is_dir():
        return ""
    kind = str(ref.get("type", ""))
    value = str(ref.get("value", ""))
    if not value:
        return ""
    specs = {
        "commit": [value],
        "tag": [f"refs/tags/{value}"],
        "branch": [f"refs/remotes/origin/{value}", f"refs/heads/{value}"],
    }.get(kind, [value])
    for spec in specs:
        code, output = _git_capture(repo, ["rev-parse", "--verify", "--quiet", spec])
        if code == 0 and output:
            return output
    return ""


def _skia_patch_dir(manifest) -> Path:
    """补丁归档目录：清单 skia.patchDir（相对仓库根），缺省 build/skia_patch。"""
    skia = manifest.get("skia", {}) if isinstance(manifest, dict) else {}
    rel = str(skia.get("patchDir", "") or DEFAULT_SKIA_PATCH_DIR)
    return (REPO_ROOT / rel).resolve()


def _skia_patch_ref(manifest, args) -> dict:
    """当前 Skia ref 在清单中的条目；未指定或找不到时返回空字典。"""
    ref = getattr(args, "skia_ref", None) or manifest["skia"]["default"]
    return manifest["skia"].get("refs", {}).get(ref, {})


def _skia_patch_archive(manifest, args) -> Path | None:
    """当前 Skia ref 对应的补丁归档路径；该 ref 不需要补丁时返回 None。"""
    patch_zip = _skia_patch_ref(manifest, args).get("patchZip", "")
    return _skia_patch_dir(manifest) / patch_zip if patch_zip else None


def skia_patch_sha1(patch: Path) -> str:
    """读取补丁归档内 SHA1.txt 记录的目标提交；缺失或损坏时返回空串。"""
    try:
        with zipfile.ZipFile(patch) as archive:
            text = archive.read("SHA1.txt").decode("utf-8", "replace")
    except (OSError, KeyError, zipfile.BadZipFile):
        return ""
    for line in text.splitlines():
        value = line.split(":", 1)[1].strip() if ":" in line else line.strip()
        if value:
            return value.lower()
    return ""


def skia_patch_sha256(patch: Path) -> str:
    """计算补丁归档的 SHA-256（小写十六进制）；读取失败时返回空串。"""
    digest = hashlib.sha256()
    try:
        with open(patch, "rb") as stream:
            for chunk in iter(lambda: stream.read(1 << 20), b""):
                digest.update(chunk)
    except OSError:
        return ""
    return digest.hexdigest()


def skia_patch_sha256_matches(patch: Path, ref: dict) -> bool:
    """清单声明了 patchZipSha256 时必须匹配；未声明时跳过（兼容旧清单）。"""
    expected = str(ref.get("patchZipSha256", "")).strip().lower()
    if not expected:
        return True
    return skia_patch_sha256(patch) == expected


def skia_patch_matches(patch: Path, ref: dict) -> bool:
    """补丁归档与清单 ref 是否配套：SHA1.txt 记录的提交应与清单提交一致。

    tag / branch 等无法从 SHA1.txt 直接判断的 ref 不做校验。
    """
    if str(ref.get("type", "")) != "commit":
        return True
    return skia_patch_sha1(patch) == str(ref.get("value", "")).lower()


def _skia_patch_needed(args) -> bool:
    """是否需要补丁才能继续：已有 Skia 编译产物时允许复用，不因归档缺失中断。"""
    if getattr(args, "force", False):
        return True
    skia_out = _deps_root(args) / "skia" / "out"
    if not skia_out.is_dir():
        return True
    return not any((entry / name).is_file()
                   for entry in skia_out.iterdir()
                   for name in ("skia.lib", "libskia.a"))


def _ensure_skia_patch(args, messages, runner: Runner) -> None:
    """确认 Skia 补丁归档随仓库存在，且 SHA1.txt 与清单配置一致。

    归档位于 `build/skia_patch/`（清单 `skia.patchDir`），不再依赖外部 git 仓库，
    因此这里只做本地检查；`runner` 参数保留以兼容现有调用。
    """
    try:
        manifest = load_manifest(VERSIONS_FILE)
    except (OSError, ValueError):
        # 清单损坏时交给 configure 阶段统一报错
        return
    patch = _skia_patch_archive(manifest, args)
    if patch is None:
        return
    if not patch.is_file():
        if not _skia_patch_needed(args):
            _warn_line(messages.t("deps.skia_patch_missing_reuse") + f": {patch}")
            return
        message = messages.t("deps.skia_patch_missing") + f": {patch}"
        raise BuildError(message, messages.hint("deps.skia_patch_missing_hint"))
    ref = _skia_patch_ref(manifest, args)
    if not skia_patch_sha256_matches(patch, ref):
        raise BuildError(messages.t("deps.skia_patch_sha256_mismatch") + f": {patch.name}",
                         messages.hint("deps.skia_patch_sha256_mismatch_hint"))
    if not skia_patch_matches(patch, ref):
        raise BuildError(messages.t("deps.skia_patch_sha1_mismatch") + f": {patch.name}",
                         messages.hint("deps.skia_patch_sha1_mismatch_hint"))


# 计划命令由构建目录中上次配置生成的 -D 参数决定；这些缓存项变了，命令就过时了
_PLAN_CACHE_FLAGS = ("DUILIB_MD", "DUILIB_DLL", "DUILIB_ENABLE_SDL", "DUILIB_ENABLE_CEF")


def _requested_plan_flags(args) -> dict:
    """本次命令行对应的关键缓存项取值（与 _cmake_defines 的解析规则保持一致）。"""
    if getattr(args, "sdl", None) is not None:
        sdl_enabled = args.sdl
    else:
        sdl_enabled = sys.platform != "win32"
    flags = {
        "DUILIB_MD": "ON" if getattr(args, "md", False) else "OFF",
        "DUILIB_DLL": "ON" if getattr(args, "dll", False) else "OFF",
        "DUILIB_ENABLE_SDL": "ON" if sdl_enabled else "OFF",
        "DUILIB_ENABLE_CEF": "ON" if resolve_cef_enabled(getattr(args, "cef", None)) else "OFF",
    }
    # -D 参数按顺序生效，后面的覆盖前面的（与 CMake 行为一致）
    for item in getattr(args, "cmake_arg", None) or []:
        if not item.startswith("-D"):
            continue
        name, sep, value = item[2:].partition("=")
        if sep and name in flags and value in ("ON", "OFF"):
            flags[name] = value
    return flags


def _plan_cache_stale(args, build_dir: Path) -> list:
    """找出与本次参数不一致的缓存项，返回 (名称, 缓存值, 本次值) 列表。

    dry-run 不会重新配置，计划目标的 -D 参数取自构建目录里的上次配置，
    因此本次命令行改变 MD/DLL/SDL 后，打印的命令与真正运行时执行的不同。
    """
    try:
        text = (build_dir / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
    except OSError:
        return []
    requested = _requested_plan_flags(args)
    stale = []
    for name in _PLAN_CACHE_FLAGS:
        # 缓存项的类型可能是 BOOL，也可能仍是 UNINITIALIZED（首次配置前用 -D 传入过）
        match = re.search(rf"^{name}:[^=]+=(ON|OFF)$", text, re.MULTILINE)
        if not match or match.group(1) == requested[name]:
            continue
        stale.append((name, match.group(1), requested[name]))
    return stale


def _print_deps_plan(args, messages, toolchain: "Toolchain", build_dir: Path,
                     reset_pending: bool = False) -> None:
    """--dry-run 时额外打印 Skia/SDL3 的实际编译命令。

    这些命令由配置期生成的 -D 参数决定（变体目录名等规则都在 CMake 侧），因此需要
    已存在的构建目录；未配置时只给出提示，避免在 dry-run 里触发真正的配置。
    计划目标本身只读（不写文件、不联网、不编译），所以 dry-run 中可以直接执行。

    reset_pending 表示本次 dry-run 已判定构建树要重建（编译器切换、运行库/DLL 模式
    切换）：此时缓存里的编译器与选项都不再有效，按它展开的计划命令只会误导，因此
    直接给出提示；真正的 deps 运行会先清空并重新配置，之后再 dry-run 才是准确的。
    """
    if reset_pending:
        print(messages.t("deps.plan_reset"), flush=True)
        print(messages.hint("deps.plan_reset_hint"), flush=True)
        return
    if not (build_dir / "CMakeCache.txt").is_file():
        print(messages.t("deps.plan_unconfigured"), flush=True)
        print(messages.hint("deps.plan_unconfigured_hint"), flush=True)
        return
    stale = _plan_cache_stale(args, build_dir)
    if stale:
        detail = ", ".join(f"{name}={cached} (now {requested})"
                           for name, cached, requested in stale)
        print(messages.t("deps.plan_cache_stale") + detail, flush=True)
        print(messages.hint("deps.plan_cache_stale_hint"), flush=True)
    command = _build_command(args, toolchain, build_dir, args.config, "duilib_deps_plan")
    if Runner(toolchain.env, dry_run=False).run(command, cwd=REPO_ROOT) != 0:
        print(messages.t("deps.plan_failed"), flush=True)
        print(messages.hint("deps.plan_failed_hint"), flush=True)


def cmd_deps(args, messages) -> int:
    _require_cmake(messages)
    _check_cef_archive(args, messages)
    arch = resolve_arch(args.arch)
    build_dir = resolve_build_dir(REPO_ROOT, arch, args.config, args.build_dir)
    toolchain = detect_toolchain(arch, args.vs_version, args)
    reset_pending = reset_stale_build_dir(build_dir, toolchain, messages, args.dry_run)
    if reset_pending:
        clean_compiler_outputs(REPO_ROOT, messages, args.dry_run)
    if reset_stale_build_mode(build_dir, args, messages, args.dry_run,
                              clean_stale_runtime=False) is not None:
        reset_pending = True
    sync_msvc_dll_flag(getattr(args, "dll", False), messages, args.dry_run)
    runner = Runner(toolchain.env, args.dry_run)
    _ensure_skia_patch(args, messages, runner)
    _prepare(args, messages, runner, toolchain, arch, build_dir, "prepare", args.force)
    if args.dry_run:
        _print_deps_plan(args, messages, toolchain, build_dir, reset_pending)
    return 0


def cmd_build(args, messages) -> int:
    _require_cmake(messages)
    _check_cef_archive(args, messages)
    arch = resolve_arch(args.arch)
    build_dir = resolve_build_dir(REPO_ROOT, arch, args.config, args.build_dir)
    toolchain = detect_toolchain(arch, args.vs_version, args)
    # 编译器切换必须在 configure 前处理：deps 会先删除 out/，之后再构建时已无法
    # 从 CMakeCache 判断切换，因此这里同时清掉 lib/ 与 bin/ 中旧编译器的产物。
    if reset_stale_build_dir(build_dir, toolchain, messages, args.dry_run):
        clean_compiler_outputs(REPO_ROOT, messages, args.dry_run)
    reset_stale_build_mode(build_dir, args, messages, args.dry_run)
    sync_msvc_dll_flag(getattr(args, "dll", False), messages, args.dry_run)
    runner = Runner(toolchain.env, args.dry_run)

    if not args.no_deps:
        _ensure_skia_patch(args, messages, runner)
        _prepare(args, messages, runner, toolchain, arch, build_dir, "prepare", False)

    print(messages.t("build.configuring") + f" ({arch}/{args.config})", flush=True)
    if runner.run(_configure_command(args, toolchain, arch, args.config, build_dir, "off", False),
                  cwd=REPO_ROOT) != 0:
        raise BuildError(messages.t("build.failed"), messages.hint("build.failed_hint"))
    write_build_mode_stamp(build_dir, args, args.dry_run)

    # Debug/Release 的示例都输出到共享的 bin/，但目标文件按配置分开；先删掉
    # 另一种配置的示例产物，否则 Ninja 会认为链接步骤已最新而跳过（bin/ 不会更新）。
    if not getattr(args, "no_examples", False):
        clear_stale_build_outputs(REPO_ROOT / "bin", args.config, args.target,
                                  messages, args.dry_run)

    print(messages.t("build.building") + f" ({build_dir})", flush=True)
    if runner.run(_build_command(args, toolchain, build_dir, args.config, args.target),
                  cwd=REPO_ROOT) != 0:
        raise BuildError(messages.t("build.failed"), messages.hint("build.failed_hint"))
    if not args.dry_run:
        print(messages.t("build.done"))
    return 0


def _ok_line(text: str) -> None:
    print(f"[OK]    {text}", flush=True)


def _warn_line(text: str) -> None:
    print(f"[WARN]  {text}", flush=True)


def _info_line(text: str) -> None:
    print(f"[INFO]  {text}", flush=True)


def _check_source_ref(label: str, src: Path, ref_key: str, refs: dict) -> None:
    """本地依赖源码不在清单指定的提交上时提示。

    deps 会先把工作区切到清单的 ref，再按新提交重新编译依赖；这里提前说明，
    避免用户以为编译用的是清单版本。
    """
    if not isinstance(refs, dict):
        return
    expected = resolve_git_ref(src, refs.get(ref_key, {}))
    actual = git_head(src)
    if expected and actual and actual != expected:
        _warn_line(f"{label} source at {actual[:12]}, manifest {ref_key} expects "
                   f"{expected[:12]}; build.py deps will switch it")


def _doctor_sdl_prefix_ok(prefix, toolchain, dll_mode) -> bool:
    """doctor 的 SDL3 前缀判定，与 CMake 的 duilib_sdl_prefix_ready 同口径。

    静态模式只要求头文件 + 静态库；DLL 模式要求共享导入库 + 同前缀的
    bin/SDL3.dll，否则能链接但运行会失败。
    """
    import pack
    prefix = Path(prefix)
    chosen = pack._sdl_prefix_lib(str(prefix), toolchain, dll_mode)
    if chosen is None:
        return False
    if not (prefix / "include" / "SDL3" / "SDL.h").is_file():
        return False
    return not chosen[1] or (prefix / "bin" / "SDL3.dll").is_file()


def _probe_url(url: str, timeout: float = 5.0) -> bool:
    """对 URL 做一次轻量 HEAD 探测（不下载正文、不重试）；不可达返回 False。"""
    import urllib.request

    request = urllib.request.Request(url, method="HEAD")
    try:
        with urllib.request.urlopen(request, timeout=timeout):
            return True
    except Exception:  # 网络异常种类多（DNS/超时/证书），探测失败统一按不可达处理
        return False


def cmd_doctor(args, messages) -> int:
    arch = resolve_arch(args.arch)
    host = platform_name()
    print(messages.t("doctor.title"), flush=True)
    _ok_line(f"platform {host}/{arch}")
    # 显示实际的解释器名字（Linux 上通常只有 python3，避免误以为存在 python）
    _ok_line(f"{Path(sys.executable).stem} {platform.python_version()} ({sys.executable})")
    _ok_line(f"repository {REPO_ROOT}")

    cmake = find_cmake()
    if not cmake:
        # 文案本身带 [WARN] 标记，不能再交给 _warn_line（会重复前缀）
        print(messages.t("doctor.cmake_missing"), flush=True)
    else:
        cmake_ver = _cmake_version(cmake)
        if _cmake_too_old(cmake_ver):
            print(messages.t("preflight.cmake_too_old"), flush=True)
            print(messages.hint("preflight.cmake_too_old_hint"), flush=True)
            return 1
        _ok_line(f"cmake {cmake_ver or 'unknown'}")

    # 与 configure 同口径：--cef/--no-cef 的默认值可被 --cmake-arg=-DDUILIB_ENABLE_CEF=... 覆盖
    cef_enabled = _requested_plan_flags(args)["DUILIB_ENABLE_CEF"] == "ON"

    toolchain = None
    try:
        toolchain = detect_toolchain(arch, args.vs_version, args)
    except BuildError as error:
        _warn_line(error.message)
    if toolchain:
        _ok_line(f"generator {toolchain.generator}")
        _ok_line(f"ninja {toolchain.ninja}") if toolchain.ninja else _warn_line("ninja not found")
        if toolchain.vs_install:
            _ok_line(f"visual studio {toolchain.vs_install}")

    manifest = None
    try:
        manifest = load_manifest(VERSIONS_FILE)
        _ok_line(f"skia ref {manifest['skia']['default']}")
        _ok_line(f"sdl ref {manifest['sdl']['default']}")
        _ok_line(f"cef default {manifest['cef']['default']}")
    except (OSError, ValueError) as error:
        _warn_line(f"third_party_versions.json: {error}")

    # 依赖源码仓库可达性：不可达时 deps 会长时间卡在 clone，这里先给结论。
    # 只告警不阻断（代理环境下 HEAD 可能失败，但实际 clone 能成功）；--offline 时跳过。
    if manifest:
        skia_repo = str(manifest.get("skia", {}).get("repo", ""))
        if skia_repo:
            if getattr(args, "offline", False):
                _ok_line(f"network check skipped (--offline): {skia_repo}")
            elif _probe_url(skia_repo):
                _ok_line(f"network skia repo reachable ({skia_repo})")
            else:
                _warn_line(f"network skia repo unreachable: {skia_repo} "
                           "(check the network/proxy settings)")

    deps_root = _deps_root(args)
    _ok_line(f"deps root {deps_root}")
    # Skia 源码 + 各变体产物是 GB 级，空间不足会在编译中途失败，提前提示。
    probe_dir = deps_root if deps_root.is_dir() else deps_root.parent
    try:
        free_gb = shutil.disk_usage(probe_dir).free / (1024 ** 3)
        if free_gb < 10:
            _warn_line(f"disk free {free_gb:.1f} GB at {probe_dir} (less than 10 GB)")
        else:
            _ok_line(f"disk free {free_gb:.1f} GB at {probe_dir}")
    except OSError as error:
        _warn_line(f"disk free unknown at {probe_dir}: {error}")
    offline = getattr(args, "offline", False)
    missing_hint = "offline: cannot fetch it" if offline else "build.py deps will fetch it"

    # Skia 源码由 build.py deps 自动获取；补丁归档随仓库放在 build/skia_patch/。
    skia_root = deps_root / "skia"
    if skia_root.is_dir():
        _ok_line(f"skia source {skia_root}")
        if manifest:
            _check_source_ref("skia", skia_root, args.skia_ref or manifest["skia"]["default"],
                              manifest["skia"]["refs"])
    else:
        _warn_line(f"skia source missing: {skia_root} ({missing_hint})")

    patch = _skia_patch_archive(manifest, args) if manifest else None
    if patch is not None:
        if patch.is_file():
            ref = _skia_patch_ref(manifest, args)
            if not skia_patch_sha256_matches(patch, ref):
                _warn_line(f"skia patch SHA-256 mismatch: {patch.name} "
                           f"(expected {ref.get('patchZipSha256', '') or 'none'}, "
                           f"got {skia_patch_sha256(patch) or 'none'})")
            elif skia_patch_matches(patch, ref):
                _ok_line(f"skia patch {patch}")
            else:
                _warn_line(f"skia patch SHA-1 mismatch: {patch.name} "
                           f"(expected {ref.get('value', '')}, "
                           f"got {skia_patch_sha1(patch) or 'none'})")
        else:
            _warn_line(f"skia patch missing: {patch} (it ships with the repository; "
                       "restore it with 'git checkout -- build/skia_patch')")

    # SDL 在 Windows 默认关闭，其他平台强制开启；只报告当前配置实际需要的依赖。
    sdl_enabled = args.sdl if args.sdl is not None else host != "windows"
    sdl_src = deps_root / "SDL"
    sdl_root = deps_root / "SDL3"
    if not sdl_enabled:
        _info_line("sdl disabled (pass --sdl to enable)")
    else:
        if sdl_src.is_dir():
            _ok_line(f"sdl source {sdl_src}")
            if manifest:
                _check_source_ref("sdl", sdl_src, args.sdl_ref or manifest["sdl"]["default"],
                                  manifest["sdl"]["refs"])
        else:
            _warn_line(f"sdl source missing: {sdl_src} ({missing_hint})")
        if host != "windows":
            # 非 Windows 只有一份 Release 共享库，沿用 <deps-root>/SDL3 单前缀
            if sdl_root.is_dir():
                _ok_line(f"sdl prefix {sdl_root}")
            else:
                _info_line(f"sdl prefix not built yet: {sdl_root} ("
                           f"{'offline: cannot build it' if offline else 'build.py deps will build it'})")
        else:
            # Windows 上 SDL3 的形态由 DUILIB_DLL 决定：静态模式按“架构 × 配置 ×
            # 运行库”使用独立静态库前缀，DLL 模式使用共享库（导入库 + SDL3.dll）。
            # 变体命名只有一份规则（cmake/duilib_sdl_variants.cmake），这里复用
            # pack.py 中的同一实现，避免医生检查与实际安装/打包口径不一致。
            import pack
            adapt = "mingw" if os.environ.get("MSYSTEM") else "msvc"
            # MinGW 的 SDL3 变体名复用 Skia 的目录名，gcc 与 clang 各自一套：
            # MSYS2 CLANG64 / clangarm64 下 CMake 侧（DUILIB_COMPILER_GCC）走
            # llvm.*，这里若不区分就会检查到 gcc.* 的目录。
            mingw_variant = None
            if adapt == "mingw":
                cc = (toolchain.env.get("CC") if toolchain else os.environ.get("CC")) or ""
                mingw_variant = "llvm" if "clang" in Path(cc).name.lower() else "gcc"
            # 变体命名重新包含配置与运行库：DLL 模式隐含 /MD，其余按 --md。
            dll_mode = bool(getattr(args, "dll", False) or MSVC_DLL_FLAG.is_file())
            md_mode = bool(getattr(args, "md", False) or dll_mode)
            configs = [args.config]
            if toolchain and toolchain.generator.startswith("Visual Studio"):
                # 多配置生成器：Debug/Release 使用不同的变体前缀，逐个检查
                configs = ["Debug", "Release"]

            for config in configs:
                # 候选顺序与 pack.py 一致（首个为规范变体名，最后为 <root> 回退）：
                # MinGW 的 MSYS2 判定在两侧口径可能不同，逐个探测才不会漏报。
                candidates = [Path(p) for p in pack._sdl_prefix_candidates(
                    config, arch, adapt, mingw_variant, md_mode, root=sdl_root)]
                prefix = candidates[0]
                found = next((p for p in candidates
                              if _doctor_sdl_prefix_ok(p, adapt, dll_mode)), None)
                if found is None:
                    # 首次构建前变体前缀必然不存在，由 deps 生成
                    _info_line(f"sdl prefix {config} not built yet: {prefix} ("
                               f"{'offline: cannot build it' if offline else 'build.py deps will build it'})")
                elif found == sdl_root:
                    # CMake 侧同样允许回退到 <root>（旧布局、自备产物）
                    _warn_line(f"sdl prefix {config} {prefix} missing; using {found} "
                               f"(single-prefix fallback, build.py deps installs the variant)")
                else:
                    # 变体目录命中（含非首个候选：MSYS2 判定口径不同时的兜底）
                    _ok_line(f"sdl prefix {config} {found}")

    # CEF 运行时由 deps 下载；MinGW 与 FreeBSD 不支持 CEF。
    if not cef_supported():
        _info_line("cef not supported in this environment")
    elif not cef_enabled:
        _info_line("cef disabled (pass --cef to enable)")
    else:
        cef_version = getattr(args, "cef_version", None) or (manifest["cef"]["default"] if manifest else "")
        if manifest and cef_version == "latest":
            cef_version = manifest["cef"]["default"]
        if host == "windows":
            suffix = "_109" if cef_version == "109" else ""
            cef_arch = "Win32" if arch == "x86" else arch
            cef_dest, cef_marker = REPO_ROOT / "bin" / f"libcef_win{suffix}" / cef_arch, "libcef.dll"
        elif host == "linux":
            cef_dest, cef_marker = REPO_ROOT / "bin" / "libcef_linux", "libcef.so"
        else:
            cef_dest, cef_marker = deps_root / "cef_binary", Path("include") / "cef_version.h"
        if (cef_dest / cef_marker).is_file():
            _ok_line(f"cef runtime {cef_version} {cef_dest}")
        else:
            _info_line(f"cef runtime {cef_version} not prepared yet: {cef_dest} ("
                       f"{'offline: cannot download it' if offline else 'build.py deps will download it'})")

    if not cmake:
        return 1

    if toolchain is None:
        try:
            toolchain = detect_toolchain(arch, args.vs_version, args)
        except BuildError:
            toolchain = None
    env = toolchain.env if toolchain else dict(os.environ)
    patch_dir = _skia_patch_dir(manifest) if manifest else REPO_ROOT / "build" / "skia_patch"
    patch_zip = patch.name if patch is not None else ""
    llvm_root = ""
    for cmake_arg in (getattr(args, "cmake_arg", None) or []):
        if cmake_arg.startswith("-DDUILIB_LLVM_ROOT="):
            llvm_root = cmake_arg.split("=", 1)[1]
    # doctor 只做检查，preflight 脚本不会下载/安装依赖；用 prepare 让 gn 等
    # 依赖工具成为硬性检查项，而不是在 off 模式下只告警。
    # 补丁归档信息用于识别“gn/ninja 由归档提供”的环境，CEF 开关用于决定
    # 是否要求 Windows 11 SDK；LLVM 根目录与 CMake 侧使用同一优先级。
    command = [cmake,
               f"-DDUILIB_LANG={messages.language}",
               "-DDUILIB_DEPS_MODE=prepare",
               f"-DDUILIB_DEPS_ROOT={deps_root}",
               f"-DDUILIB_SKIA_ROOT={skia_root}",
               f"-DDUILIB_SKIA_PATCH_DIR={patch_dir}",
               f"-DDUILIB_SKIA_PATCH_ZIP={patch_zip}",
               f"-DDUILIB_ENABLE_CEF={'ON' if cef_enabled else 'OFF'}",
               f"-DDUILIB_LLVM_ROOT={llvm_root}",
               f"-DDUILIB_GN_EXECUTABLE={os.environ.get('DUILIB_GN_EXECUTABLE', '')}",
               f"-DDUILIB_NINJA_EXECUTABLE={toolchain.ninja if toolchain and toolchain.ninja else os.environ.get('DUILIB_NINJA_EXECUTABLE', '')}",
               f"-DDUILIB_GENERATOR={toolchain.generator if toolchain else 'Ninja'}",
               "-P", str(PREFLIGHT_SCRIPT)]
    print("+ " + _format_command(command), flush=True)
    if args.dry_run:
        return 0
    completed = subprocess.run(command, env=env)
    return completed.returncode


def cmd_test(args, messages) -> int:
    command = [sys.executable, "-m", "unittest", "discover", "-s", str(BUILD_DIR / "testing"),
               "-p", "test_*.py", "-v"]
    print("+ " + _format_command(command), flush=True)
    if args.dry_run:
        return 0
    print(messages.t("test.start"), flush=True)
    completed = subprocess.run(command, cwd=str(REPO_ROOT))
    if completed.returncode != 0:
        raise BuildError(messages.t("test.failed"), messages.hint("test.failed_hint"))
    return 0


def cmd_pack(args, messages) -> int:
    if args.with_cef and getattr(args, "cef", None) is False:
        # 编译阶段已明确关闭 CEF，包内不可能有可用的 CEF 开发文件/运行时。
        raise BuildError(messages.t("pack.cef_disabled"),
                         messages.hint("pack.cef_disabled_hint"))
    arch = resolve_arch(args.arch)
    if args.sdl and not args.with_sdl:
        # --sdl 是编译开关；打包走 pack.py 的 --with-sdl，两个开关容易混淆
        print(messages.t("pack.sdl_flag_hint"), flush=True)
    command = [sys.executable, str(BUILD_DIR / "pack.py"),
               "--config", args.config, "--arch", arch]
    # 依赖根必须跟着编译时用的根走：--deps-root 指定的 skia/SDL3 与默认的
    # 仓库同级目录不同，不转发会让打包去读另一份（或缺失的）依赖产物。
    command += ["--deps-root", str(_deps_root(args))]
    if args.with_cef:
        command.append("--with-cef")
        # pack.py 只区分 109 与最新版；latest/未指定/清单默认版本都不传。
        if args.cef_version == "109":
            command += ["--cef-version", "109"]
    if args.with_sdl:
        command.append("--with-sdl")
    if args.with_examples:
        command.append("--with-examples")
    if args.out_dir:
        command += ["--out-dir", args.out_dir]
    if args.md:
        command += ["--msvc-runtime", "md"]
    # 子进程语言必须与本进程一致：--lang 只影响本进程的文案，pack.py 会按
    # 环境变量与系统区域重新判定，中文系统上 `--lang en` 会混出中文提示。
    command += ["--lang", messages.language]
    command += args.pack_arg
    print("+ " + _format_command(command), flush=True)
    if args.dry_run:
        return 0
    print(messages.t("pack.start"), flush=True)
    completed = subprocess.run(command, cwd=str(REPO_ROOT))
    if completed.returncode != 0:
        raise BuildError(messages.t("pack.failed"), messages.hint("pack.failed_hint"))
    return 0


def cmd_clean(args, messages) -> int:
    targets = []
    if args.build_dir:
        targets.append(resolve_build_dir(REPO_ROOT, resolve_arch(args.arch), args.config, args.build_dir))
    else:
        targets.append(REPO_ROOT / "out")
    if args.deps:
        deps_root = Path(args.deps_root).expanduser().resolve() if args.deps_root else REPO_ROOT.parent
        targets.extend([
            deps_root / "skia" / "out",
            deps_root / "SDL3",
            deps_root / "SDL3_build",
            deps_root / "cef_binary" / "downloads",
            deps_root / "cef_binary" / "extract",
        ])
    for target in targets:
        print(f"[clean] {target}", flush=True)
        if not args.dry_run and target.exists():
            try:
                shutil.rmtree(target)
            except OSError as exc:
                raise BuildError(
                    messages.t("build.clean_failed").format(path=target, error=exc),
                    messages.hint("build.clean_failed_hint"))
    if not args.dry_run:
        print(messages.t("build.clean_deps_done") if args.deps else messages.t("build.clean_done"))
    return 0


# ---------------------------------------------------------------------------
# 入口
# ---------------------------------------------------------------------------
def main(argv=None) -> int:
    # Console language must be ready before argparse: --help is output too.
    global MESSAGES
    argv = sys.argv[1:] if argv is None else list(argv)
    MESSAGES = make_messages(_requested_lang(argv))
    set_console_utf8()
    args = parse_args(argv)
    messages = MESSAGES

    if sys.version_info < (3, 8):
        print(messages.t("build.python_missing"))
        print(messages.hint("build.python_missing_hint"))
        return 1

    try:
        handlers = {
            "build": cmd_build,
            "deps": cmd_deps,
            "doctor": cmd_doctor,
            "test": cmd_test,
            "pack": cmd_pack,
            "clean": cmd_clean,
        }
        return handlers[args.command](args, messages)
    except BuildError as error:
        print(error.message, file=sys.stderr)
        if error.hint:
            print("  " + error.hint, file=sys.stderr)
        return error.code
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    sys.exit(main())
