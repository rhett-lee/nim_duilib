#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""vcpkg registry 回归：完整 registry 校验 + git registry 实际消费。

步骤：
  1. `build/vcpkg_versions.py --check` 校验 versions 基线与端口目录一致；
  2. 复制官方 vcpkg 的 ports/versions/scripts，叠加本仓库的 `nim-duilib` 端口与
     合并后的 baseline，在完整 registry 布局下执行 `vcpkg x-ci-verify-versions`；
  3. 建立仅含 `nim-duilib` 的本地 git registry，用 manifest 配置（非 overlay）
     执行 `vcpkg install --dry-run`，确认版本从 git registry 解析；
  4. 用 vcpkg CMake toolchain 配置、编译并运行消费端工程。

用法::

    python build/testing/vcpkg_registry_regression.py
    python build/testing/vcpkg_registry_regression.py --dry-run
    python build/testing/vcpkg_registry_regression.py --vcpkg-root E:/develop/vcpkg --keep

退出码：0 全部通过；1 存在失败。
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

TESTING_DIR = Path(__file__).resolve().parent
BUILD_DIR = TESTING_DIR.parent
REPO_ROOT = BUILD_DIR.parent
VCPKG_REPO = REPO_ROOT / "packaging" / "vcpkg"
PORT_NAME = "nim-duilib"
PORT_DIR = VCPKG_REPO / "ports" / PORT_NAME
VERSIONS_DIR = VCPKG_REPO / "versions"
VERSIONS_FILE = VERSIONS_DIR / "n-" / (PORT_NAME + ".json")
BASELINE_FILE = VERSIONS_DIR / "baseline.json"
VCPKG_VERSIONS_PY = BUILD_DIR / "vcpkg_versions.py"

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


def _tail_lines(text: str, count: int = 25) -> str:
    lines = text.splitlines()
    return "\n".join(lines[-count:])


def _rmtree(path: Path) -> None:
    if not path.exists():
        return
    def _onerror(func, target, _exc_info):
        os.chmod(target, 0o700)
        func(target)
    shutil.rmtree(path, onerror=_onerror)


def _reset_workdir(work_root: Path) -> None:
    """清理上一次运行留下的已知产物，保证脚本可重复执行。"""
    for name in ("full_registry", "git_registry", "consumer", "build",
                 "regression.log"):
        path = work_root / name
        if path.is_dir():
            _rmtree(path)
        elif path.exists():
            path.unlink()


def _run(cmd, cwd, log_path, *, env=None, check=True):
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
               _tail_lines(proc.stdout or ""))
        )
    return proc


def _git(args, cwd, *, check=True):
    command = ["git", "-C", str(cwd)] + list(args)
    try:
        proc = subprocess.run(
            command, capture_output=True, text=True, encoding="utf-8", errors="replace")
    except FileNotFoundError as exc:
        raise RegressionError(
            T("找不到 git 可执行文件", "git executable not found")) from exc
    if check and proc.returncode != 0:
        raise RegressionError(
            T("git 命令失败：%s\n%s", "git command failed: %s\n%s")
            % (" ".join(command), proc.stderr.strip()))
    return proc


def merge_baseline(official_path: Path, repo_path: Path, output_path: Path) -> None:
    """把仓库 baseline 的条目合并进官方 baseline，保留官方其它端口。"""
    official = json.loads(official_path.read_text(encoding="utf-8"))
    repo = json.loads(repo_path.read_text(encoding="utf-8"))
    default = official.setdefault("default", {})
    default.update(repo.get("default", {}))
    text = json.dumps(official, indent=2, ensure_ascii=False) + "\n"
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(text, encoding="utf-8", newline="\n")


def _normalize_lf(root: Path) -> None:
    for path in root.rglob("*"):
        if path.is_file():
            data = path.read_bytes().replace(b"\r\n", b"\n")
            path.write_bytes(data)


def _init_git_repo(repo_dir: Path, message: str, exec_paths=()) -> str:
    _git(["init", "-q"], repo_dir)
    _git(["config", "core.autocrlf", "false"], repo_dir)
    _git(["config", "user.email", "regression@example.invalid"], repo_dir)
    _git(["config", "user.name", "Regression"], repo_dir)
    _git(["add", "-A"], repo_dir)
    if exec_paths:
        # Windows 文件系统不保留可执行位；按官方 vcpkg 索引恢复 100755 模式，
        # 否则官方端口目录的 git-tree 会与 versions 数据库不一致。
        _git(["update-index", "--chmod=+x", "--"] + list(exec_paths), repo_dir)
    _git(["commit", "-q", "-m", message], repo_dir)
    return _git(["rev-parse", "HEAD"], repo_dir).stdout.strip()


def _official_exec_paths(vcpkg_root: Path) -> list[str]:
    proc = _git(["ls-files", "--stage", "--", "ports", "versions", "scripts"],
                vcpkg_root)
    paths = []
    for line in proc.stdout.splitlines():
        if not line.startswith("100755 "):
            continue
        _, _, rest = line.partition("\t")
        if rest:
            paths.append(rest)
    return paths


def _manifest_version() -> tuple[str, str, int]:
    manifest = json.loads((PORT_DIR / "vcpkg.json").read_text(encoding="utf-8"))
    fields = ("version-string", "version", "version-semver", "version-date")
    for field in fields:
        value = manifest.get(field)
        if value:
            return field, str(value), int(manifest.get("port-version", 0))
    raise RegressionError(T("vcpkg.json 缺少版本字段", "vcpkg.json has no version field"))


def _expected_tree(version: str, revision: int) -> str:
    data = json.loads(VERSIONS_FILE.read_text(encoding="utf-8"))
    for entry in data.get("versions", []):
        if (str(entry.get("version-string", entry.get("version", ""))) == version
                and int(entry.get("port-version", 0)) == revision):
            return str(entry.get("git-tree", ""))
    raise RegressionError(
        T("versions 文件缺少 %s#%s 的条目", "versions file lacks %s#%s")
        % (version, revision)
    )


def _vcpkg_exe(vcpkg_root: Path) -> Path:
    name = "vcpkg.exe" if os.name == "nt" else "vcpkg"
    candidate = vcpkg_root / name
    if not candidate.is_file():
        raise RegressionError(
            T("找不到 vcpkg 可执行文件：%s", "vcpkg executable not found: %s")
            % candidate)
    return candidate


def _prepare_full_registry(vcpkg_root: Path, work: Path, vcpkg_exe: Path,
                           log_path: Path) -> None:
    full = work / "full_registry"
    info(T("复制官方 vcpkg 的 ports/versions/scripts 到完整 registry 布局...",
           "Copying official vcpkg ports/versions/scripts into a full registry layout..."))
    full.mkdir(parents=True, exist_ok=True)
    for name in ("ports", "versions", "scripts"):
        source = vcpkg_root / name
        if not source.is_dir():
            raise RegressionError(
                T("vcpkg 根目录缺少 %s：%s", "vcpkg root lacks %s: %s")
                % (name, source))
        shutil.copytree(source, full / name, dirs_exist_ok=True)
    attrs = vcpkg_root / ".gitattributes"
    if attrs.is_file():
        shutil.copy2(attrs, full / ".gitattributes")

    port_target = full / "ports" / PORT_NAME
    if port_target.exists():
        shutil.rmtree(port_target)
    shutil.copytree(PORT_DIR, port_target)
    shutil.copy2(VERSIONS_FILE, full / "versions" / "n-" / VERSIONS_FILE.name)
    merge_baseline(full / "versions" / "baseline.json", BASELINE_FILE,
                   full / "versions" / "baseline.json")
    _normalize_lf(full / "ports" / PORT_NAME)
    _normalize_lf(full / "versions" / "n-")
    _init_git_repo(full, "full registry with nim-duilib",
                   _official_exec_paths(vcpkg_root))

    proc = _run([vcpkg_exe, "x-ci-verify-versions",
                 "--vcpkg-root=%s" % full, "--verbose"],
                full, log_path)
    output = proc.stdout or ""
    if PORT_NAME not in output:
        raise RegressionError(
            T("x-ci-verify-versions 输出中没有 %s 的校验记录，见日志：%s",
              "x-ci-verify-versions output has no record for %s, see %s")
            % (PORT_NAME, log_path))
    for line in output.splitlines():
        if PORT_NAME in line:
            info("      " + line.strip())


def _prepare_small_registry(work: Path, version: str, revision: int) -> tuple[Path, str]:
    registry = work / "git_registry"
    shutil.copytree(PORT_DIR, registry / "ports" / PORT_NAME)
    shutil.copytree(VERSIONS_DIR, registry / "versions")
    _normalize_lf(registry / "ports" / PORT_NAME)
    _normalize_lf(registry / "versions")
    commit = _init_git_repo(registry, "nim-duilib git registry")
    actual_tree = _git(["rev-parse", "HEAD:ports/%s" % PORT_NAME], registry).stdout.strip()
    expected = _expected_tree(version, revision)
    if actual_tree != expected:
        raise RegressionError(
            T("git registry 的端口树 %s 与 versions 中的 %s 不一致；请先运行 "
              "python build/vcpkg_versions.py --update 并提交",
              "git registry port tree %s differs from versions entry %s; run "
              "python build/vcpkg_versions.py --update and commit")
            % (actual_tree, expected))
    return registry, commit


def _write_consumer(consumer: Path, registry: Path, registry_commit: str,
                    vcpkg_head: str, with_sdl3: bool) -> Path:
    consumer.mkdir(parents=True, exist_ok=True)
    src = PORT_DIR / "test_package"
    shutil.copy2(src / "CMakeLists.txt", consumer / "CMakeLists.txt")
    shutil.copy2(src / "main.cpp", consumer / "main.cpp")
    dependency = "%s[sdl3]" % PORT_NAME if with_sdl3 else PORT_NAME
    manifest = {
        "name": "vcpkg-registry-consumer",
        "version": "0.1.0",
        "dependencies": [dependency],
    }
    (consumer / "vcpkg.json").write_text(
        json.dumps(manifest, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8", newline="\n")
    config = {
        "default-registry": {
            "kind": "builtin",
            "baseline": vcpkg_head,
        },
        "registries": [
            {
                "kind": "git",
                "repository": registry.as_uri(),
                "baseline": registry_commit,
                "packages": [PORT_NAME],
            }
        ],
    }
    config_path = consumer / "vcpkg-configuration.json"
    config_path.write_text(
        json.dumps(config, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8", newline="\n")
    return config_path


def _cmake_arch_args(triplet: str) -> list[str]:
    prefix = triplet.split("-", 1)[0].lower()
    arch = {"x64": "x64", "x86": "Win32", "arm64": "ARM64"}.get(prefix)
    if not arch:
        raise RegressionError(
            T("无法从 triplet 推导 CMake 架构：%s", "Cannot derive CMake arch from triplet: %s")
            % triplet)
    return ["-A", arch]


def run_dry_run_install(consumer: Path, triplet: str, vcpkg_exe: Path,
                        env: dict, log_path: Path) -> None:
    proc = _run([vcpkg_exe, "install", "--dry-run", "--triplet", triplet],
                consumer, log_path, env=env)
    output = proc.stdout or ""
    if PORT_NAME not in output or "git+" not in output:
        raise RegressionError(
            T("vcpkg --dry-run 没有从 git registry 解析出 %s，见日志：%s",
              "vcpkg --dry-run did not resolve %s from the git registry, see %s")
            % (PORT_NAME, log_path))
    for line in output.splitlines():
        if PORT_NAME in line and "git+" in line:
            info("      " + line.strip())


def _build_and_run(consumer: Path, build_dir: Path, triplet: str,
                   vcpkg_root: Path, log_path: Path) -> None:
    cmake = shutil.which("cmake")
    if not cmake:
        raise RegressionError(T("找不到 cmake", "cmake not found"))
    if os.name != "nt":
        raise RegressionError(
            T("消费端构建当前仅支持 Windows + Visual Studio 生成器",
              "Consumer build currently supports Windows + Visual Studio generator only"))
    env = {"VCPKG_ROOT": str(vcpkg_root)}
    _run([cmake, "-S", consumer, "-B", build_dir,
          "-G", "Visual Studio 17 2022"] + _cmake_arch_args(triplet) + [
          "-DCMAKE_TOOLCHAIN_FILE=%s" % (
              vcpkg_root / "scripts" / "buildsystems" / "vcpkg.cmake"),
          "-DVCPKG_TARGET_TRIPLET=%s" % triplet,
      ], consumer, log_path, env=env)
    _run([cmake, "--build", str(build_dir), "--config", "Release",
          "--parallel", "4"], consumer, log_path, env=env)
    exes = sorted(build_dir.rglob("test_package.exe"))
    if not exes:
        raise RegressionError(
            T("未找到 test_package.exe，见日志：%s",
              "test_package.exe not found, see %s") % log_path)
    exe = exes[0]
    proc = subprocess.run([str(exe)], cwd=str(exe.parent),
                          capture_output=True, text=True, encoding="utf-8",
                          errors="replace", timeout=120)
    with open(log_path, "a", encoding="utf-8") as log:
        log.write("\n$ %s\n%s" % (exe, proc.stdout + proc.stderr))
    output = proc.stdout + proc.stderr
    if proc.returncode != 0:
        raise RegressionError(
            T("消费端运行失败（exit=%d）：\n%s",
              "Consumer exited with %d:\n%s")
            % (proc.returncode, _tail_lines(output)))
    if "duilib version:" not in output:
        raise RegressionError(
            T("消费端输出缺少 duilib version：\n%s",
              "Consumer output lacks duilib version:\n%s") % _tail_lines(output))
    for line in output.splitlines():
        if line.strip():
            info("      " + line.strip())


def _resolve_vcpkg_root(explicit=None) -> Path:
    candidates = []
    if explicit:
        candidates.append(Path(explicit))
    env_root = os.environ.get("VCPKG_ROOT")
    if env_root:
        candidates.append(Path(env_root))
    candidates.append(REPO_ROOT.parent / "vcpkg")
    candidates.append(REPO_ROOT / "vcpkg")
    for candidate in candidates:
        candidate = candidate.resolve()
        if (candidate / "ports").is_dir() and (candidate / "versions").is_dir():
            return candidate
    raise RegressionError(
        T("找不到 vcpkg 根目录，请通过 --vcpkg-root 或 VCPKG_ROOT 指定",
          "vcpkg root not found; pass --vcpkg-root or set VCPKG_ROOT"))


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=T("vcpkg registry 回归：完整 registry 校验 + git registry 消费",
                      "vcpkg registry regression: full registry verification + git registry consumption"),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--vcpkg-root", default=None,
                        help=T("vcpkg 根目录（默认 VCPKG_ROOT 或仓库同级 ../vcpkg）",
                               "vcpkg root (default: VCPKG_ROOT or sibling ../vcpkg)"))
    parser.add_argument("--triplet", default="x64-windows-static",
                        help=T("消费端 triplet（默认 x64-windows-static）",
                               "Consumer triplet (default x64-windows-static)"))
    parser.add_argument("--with-sdl3", action="store_true",
                        help=T("消费端启用 nim-duilib[sdl3] 特性",
                               "Enable the nim-duilib[sdl3] feature in the consumer"))
    parser.add_argument("--dry-run", action="store_true",
                        help=T("只做 versions 校验、x-ci 校验与 vcpkg --dry-run，不编译消费端",
                               "Only run versions/x-ci checks and vcpkg --dry-run"))
    parser.add_argument("--skip-xci", action="store_true",
                        help=T("跳过完整 registry 的 x-ci-verify-versions（排查用）",
                               "Skip x-ci-verify-versions in the full registry"))
    parser.add_argument("--work-dir", default=None,
                        help=T("工作目录（默认临时目录；指定时默认保留）",
                               "Work directory (default temp; kept when specified)"))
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

    explicit_work = bool(args.work_dir)
    if explicit_work:
        work_root = Path(args.work_dir).resolve()
        work_root.mkdir(parents=True, exist_ok=True)
    else:
        work_root = Path(tempfile.mkdtemp(prefix="nim_duilib_vcpkg_regression_"))
    _reset_workdir(work_root)
    log_path = work_root / "regression.log"
    ok = False
    try:
        vcpkg_root = _resolve_vcpkg_root(args.vcpkg_root)
        vcpkg_exe = _vcpkg_exe(vcpkg_root)
        info(T("工作目录：%s", "Work dir: %s") % work_root)
        info(T("vcpkg  ：%s", "vcpkg  : %s") % vcpkg_root)

        info(T("[1/4] 校验 versions 基线...", "[1/4] Checking versions baseline..."))
        proc = _run([sys.executable, VCPKG_VERSIONS_PY, "--check"],
                    REPO_ROOT, log_path)
        info("      " + (proc.stdout or "").strip().replace("\n", "\n      "))

        field, version, revision = _manifest_version()
        info(T("[2/4] 完整 registry 布局校验（x-ci-verify-versions）...",
               "[2/4] Full registry verification (x-ci-verify-versions)..."))
        if args.skip_xci:
            info(T("      已跳过（--skip-xci）", "      Skipped (--skip-xci)"))
        else:
            _prepare_full_registry(vcpkg_root, work_root, vcpkg_exe, log_path)

        info(T("[3/4] git registry 解析（manifest + vcpkg --dry-run）...",
               "[3/4] git registry resolution (manifest + vcpkg --dry-run)..."))
        if args.with_sdl3:
            info(T("      消费端启用特性：sdl3", "      Consumer feature: sdl3"))
        registry, registry_commit = _prepare_small_registry(
            work_root, version, revision)
        vcpkg_head = _git(["rev-parse", "HEAD"], vcpkg_root).stdout.strip()
        consumer = work_root / "consumer"
        _write_consumer(consumer, registry, registry_commit, vcpkg_head,
                        args.with_sdl3)
        env = {"VCPKG_ROOT": str(vcpkg_root)}
        run_dry_run_install(consumer, args.triplet, vcpkg_exe, env, log_path)

        info(T("[4/4] CMake 工具链接入与消费端运行...",
               "[4/4] CMake toolchain integration and consumer run..."))
        if args.dry_run:
            info(T("      已跳过构建（--dry-run）", "      Build skipped (--dry-run)"))
        else:
            _build_and_run(consumer, work_root / "build", args.triplet,
                           vcpkg_root, log_path)

        info("")
        info(T("全部通过。", "All passed."))
        ok = True
        return 0
    except RegressionError as exc:
        print("[ERROR] %s" % exc, file=sys.stderr)
        return 1
    finally:
        if ok and not args.keep and not explicit_work:
            _rmtree(work_root)
        elif not ok:
            print(T("保留工作目录用于排查：%s（日志：%s）",
                    "Work directory kept for diagnosis: %s (log: %s)")
                  % (work_root, log_path), file=sys.stderr)
        else:
            info(T("保留工作目录：%s", "Work directory kept: %s") % work_root)


if __name__ == "__main__":
    sys.exit(main())
