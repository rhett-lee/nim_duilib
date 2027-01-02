#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""NuGet 消费端回归：从当前构建产物重新生成 .nupkg，再还原、编译链接并运行。

默认覆盖 Windows 的 x86/arm64 Debug 包（`nim_duilib.win-x86.debug` /
`nim_duilib.win-arm64.debug`），用于防止复用 Skia 更新前的旧 `.nupkg`，或
验证 NuGet 接入层（props/targets、include/lib、资源复制）与当前 SDK 一致。

用法::

    python build/testing/nuget_consumer_regression.py
    python build/testing/nuget_consumer_regression.py --archs x86,arm64 --keep
    python build/testing/nuget_consumer_regression.py --config Release --archs x64

前置条件：对应架构/配置的库与 Skia 已构建完成（与 `build/pack.py` 相同），
且本机有 MSBuild（VS2022 或通过 `--msbuild` 指定）。

退出码：0 全部通过；1 存在失败。
"""

from __future__ import annotations

import argparse
import hashlib
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import uuid
import zipfile
from pathlib import Path

TESTING_DIR = Path(__file__).resolve().parent
BUILD_DIR = TESTING_DIR.parent
REPO_ROOT = BUILD_DIR.parent
PACK_PY = BUILD_DIR / "pack.py"
MAKE_NUGET_PY = REPO_ROOT / "packaging" / "nuget" / "make_nuget.py"

if str(BUILD_DIR) not in sys.path:
    sys.path.insert(0, str(BUILD_DIR))

from i18n import resolve_language, set_console_utf8  # noqa: E402

LANG = "zh_CN"


def T(zh: str, en: str) -> str:
    return zh if LANG == "zh_CN" else en


def info(message: str) -> None:
    print(message, flush=True)


class RegressionError(Exception):
    pass


def _requested_lang(argv) -> str:
    requested = "auto"
    for index, arg in enumerate(argv):
        if arg.startswith("--lang="):
            requested = arg.split("=", 1)[1]
        elif arg == "--lang" and index + 1 < len(argv):
            requested = argv[index + 1]
    return requested


def _run(cmd, cwd, log_path, *, env=None, check=True):
    """执行命令并把完整输出写入日志；失败时抛出携带日志路径的异常。"""
    command = [str(part) for part in cmd]
    full_env = os.environ.copy()
    full_env["PYTHONUTF8"] = "1"
    if env:
        full_env.update(env)
    with open(log_path, "a", encoding="utf-8") as log:
        log.write("\n$ %s\n" % " ".join(command))
        log.flush()
        proc = subprocess.run(
            command, cwd=str(cwd), env=full_env,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, encoding="utf-8", errors="replace",
        )
        log.write(proc.stdout or "")
    if check and proc.returncode != 0:
        raise RegressionError(
            T("命令失败（exit=%d）：%s\n完整日志：%s\n%s",
              "Command failed (exit=%d): %s\nLog: %s\n%s")
            % (proc.returncode, " ".join(command), log_path,
               _tail_lines(proc.stdout or "", 25))
        )
    return proc


def _tail_lines(text: str, count: int = 20) -> str:
    lines = text.splitlines()
    return "\n".join(lines[-count:])


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _zip_member_data(archive: Path, predicate, label: str) -> bytes:
    with zipfile.ZipFile(archive) as zf:
        for name in zf.namelist():
            if predicate(name):
                return zf.read(name)
    raise RegressionError(
        T("压缩包缺少 %s：%s", "Archive is missing %s: %s") % (label, archive)
    )


def _find_msbuild(explicit=None):
    if explicit:
        path = Path(explicit)
        if not path.is_file():
            raise RegressionError(
                T("指定的 MSBuild 不存在：%s", "MSBuild not found: %s") % path)
        return str(path)

    vswhere = (Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
               / "Microsoft Visual Studio" / "Installer" / "vswhere.exe")
    if vswhere.is_file():
        proc = subprocess.run(
            [str(vswhere), "-latest", "-products", "*",
             "-requires", "Microsoft.Component.MSBuild",
             "-find", r"MSBuild\**\Bin\MSBuild.exe"],
            capture_output=True, text=True, encoding="utf-8", errors="replace",
        )
        for line in proc.stdout.splitlines():
            candidate = Path(line.strip())
            if candidate.is_file():
                return str(candidate)

    found = shutil.which("msbuild")
    if found:
        return found

    for candidate in sorted(
        Path(r"C:\Program Files\Microsoft Visual Studio").glob(
            r"2022\*\MSBuild\Current\Bin\MSBuild.exe")):
        if candidate.is_file():
            return str(candidate)

    raise RegressionError(
        T("找不到 MSBuild，请通过 --msbuild 指定 MSBuild.exe 路径",
          "MSBuild not found; pass --msbuild PATH")
    )


def _platform_name(arch: str) -> str:
    return {"x86": "Win32", "x64": "x64", "arm64": "ARM64"}[arch]


def _expected_pe_machine(arch: str) -> int:
    return {"x86": 0x014C, "x64": 0x8664, "arm64": 0xAA64}[arch]


def read_pe_machine(path: Path) -> int:
    data = path.read_bytes()
    if len(data) < 0x40 or data[:2] != b"MZ":
        raise RegressionError(
            T("不是有效的 PE 文件：%s", "Not a PE file: %s") % path)
    pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise RegressionError(
            T("不是有效的 PE 文件：%s", "Not a PE file: %s") % path)
    return struct.unpack_from("<H", data, pe_offset + 4)[0]


def _host_arch() -> str:
    machine = platform.machine().lower()
    if machine in ("amd64", "x86_64", "x64"):
        return "x64"
    if machine in ("x86", "i386", "i686"):
        return "x86"
    if machine in ("arm64", "aarch64"):
        return "arm64"
    return machine


_MAIN_CPP = r'''#include "duilib/duilib.h"
#include "duilib/duilib_version.h"
#include "duilib/Core/GlobalManager.h"

#include <cstdio>

int main()
{
    std::printf("duilib version: %d.%d.%d.%d\n",
                DUILIB_VER_MAJOR, DUILIB_VER_MINOR,
                DUILIB_VER_PATCH, DUILIB_VER_BUILD);
    ui::GlobalManager& manager = ui::GlobalManager::Instance();
    std::printf("GlobalManager address: %p\n",
                static_cast<const void*>(&manager));
    return 0;
}
'''


def _project_xml(package_id: str, version: str, platform_name: str) -> str:
    guid = uuid.uuid5(uuid.NAMESPACE_URL, "nim_duilib/nuget-regression/" + package_id)
    configurations = ("Debug", "Release")
    config_blocks = []
    for config in configurations:
        use_debug = "true" if config == "Debug" else "false"
        condition = "'$(Configuration)|$(Platform)'=='%s|%s'" % (config, platform_name)
        config_blocks.append(f"""  <PropertyGroup Condition="{condition}" Label="Configuration">
    <ConfigurationType>Application</ConfigurationType>
    <UseDebugLibraries>{use_debug}</UseDebugLibraries>
    <PlatformToolset>v143</PlatformToolset>
    <CharacterSet>Unicode</CharacterSet>
  </PropertyGroup>""")
    sheet_blocks = []
    compile_blocks = []
    for config in configurations:
        condition = "'$(Configuration)|$(Platform)'=='%s|%s'" % (config, platform_name)
        sheet_blocks.append(f"""  <ImportGroup Label="PropertySheets" Condition="{condition}">
    <Import Project="$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>""")
        compile_blocks.append(f"""  <ItemDefinitionGroup Condition="{condition}">
    <ClCompile>
      <WarningLevel>Level3</WarningLevel>
      <LanguageStandard>stdcpp20</LanguageStandard>
    </ClCompile>
    <Link>
      <SubSystem>Console</SubSystem>
      <GenerateDebugInformation>true</GenerateDebugInformation>
    </Link>
  </ItemDefinitionGroup>
  <PropertyGroup Condition="{condition}">
    <OutDir>$(ProjectDir)out\\$(Platform)\\$(Configuration)\\</OutDir>
    <IntDir>$(ProjectDir)int\\$(Platform)\\$(Configuration)\\</IntDir>
    <NimDuilibCopyResources>1</NimDuilibCopyResources>
  </PropertyGroup>""")
    project_configs = [
        '    <ProjectConfiguration Include="%s|%s">\n      <Configuration>%s</Configuration>\n      <Platform>%s</Platform>\n    </ProjectConfiguration>'
        % (config, platform_name, config, platform_name) for config in configurations
    ]
    return f"""<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
{chr(10).join(project_configs)}
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <VCProjectVersion>17.0</VCProjectVersion>
    <ProjectGuid>{{{guid}}}</ProjectGuid>
    <Keyword>Win32Proj</Keyword>
    <RootNamespace>nuget_consumer</RootNamespace>
    <TargetName>nuget_consumer</TargetName>
    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
    <NuGetTargetMoniker>native,Version=v0.0</NuGetTargetMoniker>
    <RestoreProjectStyle>PackageReference</RestoreProjectStyle>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />
{chr(10).join(config_blocks)}
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />
  <ImportGroup Label="ExtensionSettings" />
  <ImportGroup Label="Shared" />
{chr(10).join(sheet_blocks)}
  <PropertyGroup Label="UserMacros" />
{chr(10).join(compile_blocks)}
  <ItemGroup>
    <ClCompile Include="main.cpp" />
  </ItemGroup>
  <ItemGroup>
    <PackageReference Include="{package_id}">
      <Version>{version}</Version>
    </PackageReference>
  </ItemGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />
  <ImportGroup Label="ExtensionTargets" />
</Project>
"""


def _nuget_config_xml(feed_dir: Path) -> str:
    return f"""<?xml version="1.0" encoding="utf-8"?>
<configuration>
  <packageSources>
    <clear />
    <add key="local" value="{feed_dir}" />
  </packageSources>
</configuration>
"""


def _find_restored_skia(cache_dir: Path, package_id: str, version: str) -> Path:
    candidates = []
    for pkg_dir in cache_dir.iterdir() if cache_dir.is_dir() else []:
        if not pkg_dir.is_dir() or pkg_dir.name.lower() != package_id.lower():
            continue
        version_dir = pkg_dir / version
        if version_dir.is_dir():
            candidates.append(version_dir / "build" / "native" / "lib" / "skia.lib")
    for path in candidates:
        if path.is_file():
            return path
    raise RegressionError(
        T("还原缓存中找不到 %s %s 的 skia.lib（缓存目录：%s）",
          "Restored package cache has no skia.lib for %s %s: %s")
        % (package_id, version, cache_dir)
    )


def run_arch(arch: str, config: str, work_root: Path, msbuild: str) -> dict:
    label = "%s-%s" % (arch, config.lower())
    root = work_root / label
    if root.exists():
        shutil.rmtree(root)
    sdk_dir = root / "sdk"
    feed_dir = root / "feed"
    consumer_dir = root / "consumer"
    cache_dir = root / "nuget_packages"
    build_dir = root / "build"
    log_path = root / "regression.log"
    for path in (sdk_dir, feed_dir, consumer_dir, cache_dir, build_dir):
        path.mkdir(parents=True, exist_ok=True)

    info(T("[%s] 1/5 重新打包 SDK 与 .nupkg", "[%s] 1/5 Packing fresh SDK and .nupkg") % label)
    _run([sys.executable, PACK_PY, "--config", config, "--arch", arch,
          "--format", "zip", "--out-dir", sdk_dir, "--lang", LANG],
         REPO_ROOT, log_path)
    zips = sorted(sdk_dir.glob("*.zip"), key=lambda p: p.stat().st_mtime, reverse=True)
    if not zips:
        raise RegressionError(
            T("未生成 SDK zip：%s", "No SDK zip generated in %s") % sdk_dir)
    sdk_zip = zips[0]
    match = re.match(r"nim_duilib-([0-9.]+)-win-", sdk_zip.name)
    if not match:
        raise RegressionError(
            T("无法从 SDK 包名解析版本：%s", "Cannot parse version from SDK zip: %s")
            % sdk_zip.name)
    version = match.group(1)
    package_id = "nim_duilib.win-%s%s" % (
        arch, ".debug" if config == "Debug" else "")

    _run([sys.executable, MAKE_NUGET_PY, sdk_zip, "--out", feed_dir],
         REPO_ROOT, log_path)
    nupkgs = sorted(feed_dir.glob("%s.*.nupkg" % package_id))
    if len(nupkgs) != 1:
        raise RegressionError(
            T("未生成唯一的 NuGet 包：%s", "Expected one NuGet package for %s in %s")
            % (package_id, feed_dir))
    nupkg = nupkgs[0]

    # 校验 .nupkg 中的 skia.lib 与当前 SDK zip 完全一致，防止误用旧包
    sdk_skia = _zip_member_data(
        sdk_zip, lambda n: n.endswith("/lib/skia.lib") or n == "lib/skia.lib",
        "lib/skia.lib")
    nupkg_skia = _zip_member_data(
        nupkg, lambda n: n.endswith("build/native/lib/skia.lib"),
        "build/native/lib/skia.lib")
    if _sha256(sdk_skia) != _sha256(nupkg_skia):
        raise RegressionError(
            T(".nupkg 与 SDK zip 的 skia.lib 不一致，疑似使用了旧包",
              "skia.lib in .nupkg differs from the fresh SDK zip"))
    info(T("      SDK : %s\n      nupkg: %s\n      skia.lib: %d 字节",
           "      SDK : %s\n      nupkg: %s\n      skia.lib: %d bytes")
         % (sdk_zip.name, nupkg.name, len(nupkg_skia)))

    info(T("[%s] 2/5 生成隔离消费端工程", "[%s] 2/5 Creating isolated consumer project") % label)
    platform_name = _platform_name(arch)
    vcxproj = consumer_dir / "nuget_consumer.vcxproj"
    (consumer_dir / "main.cpp").write_text(_MAIN_CPP, encoding="utf-8")
    (consumer_dir / "nuget.config").write_text(
        _nuget_config_xml(feed_dir), encoding="utf-8")
    vcxproj.write_text(
        _project_xml(package_id, version, platform_name), encoding="utf-8")

    env = {
        "NUGET_PACKAGES": str(cache_dir),
        "NUGET_HTTP_CACHE_PATH": str(root / "nuget_http_cache"),
        "MSBUILDDISABLENODEREUSE": "1",
    }
    restore_props = [
        "/nologo", "/v:minimal", "/t:Restore",
        "/p:Configuration=%s" % config,
        "/p:Platform=%s" % platform_name,
        "/p:RestoreConfigFile=%s" % (consumer_dir / "nuget.config"),
        "/p:RestorePackagesPath=%s" % cache_dir,
        "/p:RestoreNoCache=true",
    ]

    info(T("[%s] 3/5 MSBuild 还原（独立 NuGet 缓存）", "[%s] 3/5 MSBuild restore (isolated NuGet cache)") % label)
    _run([msbuild, vcxproj] + restore_props, consumer_dir, log_path, env=env)

    restored_skia = _find_restored_skia(cache_dir, package_id, version)
    if _sha256(restored_skia.read_bytes()) != _sha256(sdk_skia):
        raise RegressionError(
            T("还原得到的 skia.lib 与当前 SDK 不一致：%s",
              "Restored skia.lib differs from the fresh SDK: %s") % restored_skia)
    assets = consumer_dir / "obj" / "project.assets.json"
    if not assets.is_file():
        raise RegressionError(
            T("缺少 project.assets.json：%s", "Missing project.assets.json: %s") % assets)

    info(T("[%s] 4/5 MSBuild 编译链接", "[%s] 4/5 MSBuild build/link") % label)
    build_props = list(restore_props)
    build_props[build_props.index("/t:Restore")] = "/t:Build"
    build_props += ["/m:1"]
    _run([msbuild, vcxproj] + build_props, consumer_dir, log_path, env=env)

    exe = consumer_dir / "out" / platform_name / config / "nuget_consumer.exe"
    if not exe.is_file():
        found = list(consumer_dir.rglob("nuget_consumer.exe"))
        if not found:
            raise RegressionError(
                T("未找到生成的可执行文件（日志：%s）",
                  "Built executable not found (log: %s)") % log_path)
        exe = found[0]
    machine = read_pe_machine(exe)
    expected = _expected_pe_machine(arch)
    if machine != expected:
        raise RegressionError(
            T("可执行文件架构不符：期望 0x%04X，实际 0x%04X",
              "Unexpected PE machine: expected 0x%04X, got 0x%04X")
            % (expected, machine))
    out_dir = exe.parent
    resource = out_dir / "resources" / "themes" / "default" / "global.xml"
    if not resource.is_file():
        raise RegressionError(
            T("NimDuilibCopyResources 未复制资源：%s",
              "NimDuilibCopyResources did not copy resources: %s") % resource)
    info(T("      exe : %s (%d 字节, PE 0x%04X)\n      resources 已复制",
           "      exe : %s (%d bytes, PE 0x%04X)\n      resources copied")
         % (exe.name, exe.stat().st_size, machine))

    info(T("[%s] 5/5 运行消费端", "[%s] 5/5 Running consumer") % label)
    run_output = ""
    if arch == "x86" or arch == _host_arch():
        proc = subprocess.run([str(exe)], cwd=str(out_dir),
                              capture_output=True, text=True, encoding="utf-8",
                              errors="replace", timeout=120)
        with open(log_path, "a", encoding="utf-8") as log:
            log.write("\n$ %s\n%s" % (exe, proc.stdout + proc.stderr))
        run_output = proc.stdout + proc.stderr
        if proc.returncode != 0:
            raise RegressionError(
                T("消费端运行失败（exit=%d）：\n%s",
                  "Consumer exited with %d:\n%s")
                % (proc.returncode, _tail_lines(run_output, 20)))
        if "duilib version:" not in run_output or "GlobalManager address:" not in run_output:
            raise RegressionError(
                T("消费端输出缺少预期内容：\n%s",
                  "Consumer output is missing expected lines:\n%s")
                % _tail_lines(run_output, 20))
        for line in run_output.splitlines():
            if line.strip():
                info("      " + line.strip())
        status = "PASS"
    else:
        info(T("      跳过运行（当前主机为 %s，无 %s 真机）",
               "      Skip run (host is %s, no %s hardware)")
             % (_host_arch(), arch))
        status = "SKIP-RUN"

    return {
        "arch": arch,
        "config": config,
        "package": nupkg.name,
        "exe": str(exe),
        "status": status,
        "log": str(log_path),
        "output": run_output,
    }


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=T("NuGet 消费端回归：重新打包 .nupkg 后还原、编译链接并运行",
                      "NuGet consumer regression: repack .nupkg, restore, build/link and run"),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--archs", default="x86,arm64",
                        help=T("要验证的架构列表，逗号分隔（默认 x86,arm64）",
                               "Comma-separated architectures (default x86,arm64)"))
    parser.add_argument("--config", choices=("Debug", "Release"), default="Debug",
                        help=T("配置（默认 Debug）", "Configuration (default Debug)"))
    parser.add_argument("--msbuild", default=None,
                        help=T("MSBuild.exe 路径（默认自动探测）",
                               "Path to MSBuild.exe (default: auto-detect)"))
    parser.add_argument("--work-dir", default=None,
                        help=T("工作目录（默认使用临时目录；指定时默认保留）",
                               "Work directory (default: temp dir; kept when specified)"))
    parser.add_argument("--keep", action="store_true",
                        help=T("保留工作目录用于排查", "Keep the work directory"))
    parser.add_argument("--lang", choices=("auto", "zh_CN", "en"), default="auto",
                        help=T("交互语言", "Console language"))
    return parser


def main(argv=None) -> int:
    global LANG
    argv = sys.argv[1:] if argv is None else list(argv)
    LANG = resolve_language(cli=_requested_lang(argv))
    set_console_utf8()
    args = _build_parser().parse_args(argv)

    if os.name != "nt":
        print(T("[ERROR] 本回归脚本只支持 Windows + MSVC",
                "[ERROR] This regression script only supports Windows + MSVC"),
              file=sys.stderr)
        return 1

    archs = []
    for item in args.archs.split(","):
        arch = item.strip().lower()
        if arch:
            if arch not in ("x86", "x64", "arm64"):
                print(T("[ERROR] 不支持的架构：%s", "[ERROR] Unsupported arch: %s")
                      % arch, file=sys.stderr)
                return 1
            if arch not in archs:
                archs.append(arch)
    if not archs:
        print(T("[ERROR] 未指定架构", "[ERROR] No architecture given"), file=sys.stderr)
        return 1

    try:
        msbuild = _find_msbuild(args.msbuild)
    except RegressionError as exc:
        print("[ERROR] %s" % exc, file=sys.stderr)
        return 1

    explicit_work = bool(args.work_dir)
    if explicit_work:
        work_root = Path(args.work_dir).resolve()
        work_root.mkdir(parents=True, exist_ok=True)
    else:
        work_root = Path(tempfile.mkdtemp(prefix="nim_duilib_nuget_regression_"))
    info(T("工作目录：%s", "Work dir: %s") % work_root)
    info(T("MSBuild ：%s", "MSBuild : %s") % msbuild)

    results = []
    ok = True
    for arch in archs:
        info("")
        info(T("=== 架构 %s / %s ===", "=== %s / %s ===") % (arch, args.config))
        try:
            results.append(run_arch(arch, args.config, work_root, msbuild))
        except Exception as exc:  # noqa: BLE001
            ok = False
            print("[ERROR] %s: %s" % (arch, exc), file=sys.stderr)
            results.append({"arch": arch, "config": args.config,
                            "status": "FAIL", "error": str(exc)})

    info("")
    info(T("=== 回归汇总 ===", "=== Summary ==="))
    for item in results:
        if item["status"] not in ("PASS", "SKIP-RUN"):
            info("  [FAIL] %s: %s" % (item["arch"], item.get("error", "")))
        else:
            info("  [%s] %s %s" % (item["status"], item["arch"], item.get("package", "")))
    if ok:
        info(T("全部通过。", "All passed."))
    else:
        info(T("存在失败项。", "Some steps failed."))

    if (ok and not args.keep and not explicit_work):
        shutil.rmtree(work_root, ignore_errors=True)
    else:
        info(T("保留工作目录：%s", "Work directory kept: %s") % work_root)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
