# -*- coding: utf-8 -*-
"""nim_duilib 发布流程编排脚本。

本脚本只做编排与校验，不替代 build/pack.py。除 flow 子命令在显式给出 --yes 时
执行 tag / push / 切分支 / 提交配方外，其余子命令都不执行 git 写操作：
commit / tag / push 只在检查结束后打印建议命令，由维护者手动执行。

子命令：
    check      版本、工作区、tag、中英 CHANGELOG 一致性检查
    package    调用 pack.py 打包到 dist/<版本>/
    finalize   校验 dist/<版本>/ 下压缩包的 SHA256、必备文件与文档链接，
               生成压缩包级 SHA256SUMS.txt 与中英 RELEASE-NOTES
    flow       Windows 一条命令发版：构建 → 打包×2 → 校验 → 生成说明 →
               打 tag → 同步包管理器配方（Git 写操作需要 --yes）
    clean      列出或手动删除 dist/<版本>/，默认不删除任何内容

用法：
    python3 build/release.py check
    python3 build/release.py package --config Release --arch x64 --with-cef --dry-run
    python3 build/release.py package --config Release --arch x64 --with-cef
    python3 build/release.py finalize
    python3 build/release.py flow --dry-run
    python3 build/release.py flow --yes
    python3 build/release.py flow --yes --source-archive dist/<版本>/src/v<版本>.tar.gz
    python3 build/release.py clean --list
    python3 build/release.py clean --version 1.0.2026.1015 --yes

退出码：0 成功；1 检查或校验失败；2 执行异常。
"""

import argparse
import hashlib
import http.client
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.parse
import urllib.request
import zipfile

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)
DIST_DIR = os.path.join(REPO_ROOT, 'dist')
PACK_SCRIPT = os.path.join(SCRIPT_DIR, 'pack.py')
BUILD_SCRIPT = os.path.join(SCRIPT_DIR, 'build.py')
SDK_TEST_SCRIPT = os.path.join(SCRIPT_DIR, 'testing', 'sdk_package_test.py')
VCPKG_VERSIONS_SCRIPT = os.path.join(SCRIPT_DIR, 'vcpkg_versions.py')
PORT_DIR = os.path.join(REPO_ROOT, 'packaging', 'vcpkg', 'ports', 'nim-duilib')
PORTFILE_PATH = os.path.join(PORT_DIR, 'portfile.cmake')
PORT_MANIFEST_PATH = os.path.join(PORT_DIR, 'vcpkg.json')
CONAN_RECIPE_PATH = os.path.join(REPO_ROOT, 'packaging', 'conan', 'conanfile.py')
# vcpkg portfile 从这里拉取源码归档，SHA512 必须与 tag 归档逐字节一致
SOURCE_ARCHIVE_URL = 'https://github.com/rhett-lee/nim_duilib/archive/%s.tar.gz'
# 源码归档的顶层目录名（与 GitHub tag 归档一致），用于下载后体检
SOURCE_ROOT_PREFIX = 'nim_duilib-'
# flow 的可执行步骤编号从 1 开始，前置校验记为 0
FLOW_STEPS = 7
# 配方同步提交的固定前缀：前置校验据此放行“上次没推上去的配方提交”
RECIPE_COMMIT_PREFIX = 'feat(vcpkg): 配方同步到 '
# vcpkg registry 的 versions 基线目录（相对仓库根）
VERSIONS_DIR = 'packaging/vcpkg/versions/'
# Conan 的 arch 设置与 vcpkg/flow 的 arch 参数之间的映射
CONAN_ARCH = {'x64': 'x86_64', 'x86': 'x86', 'arm64': 'armv8'}
# 发布资产的 7z 参数：lzma2 + 最高压缩 + 固实（与手工发布的历史产物一致）
SEVEN_ZIP_PARAMS = ('-t7z', '-m0=lzma2', '-mx=9', '-ms=on')
# 7z 可执行文件的常见安装位置（Windows 安装包默认路径）
SEVEN_ZIP_CANDIDATES = (
    os.path.join(os.environ.get('ProgramFiles', r'C:\Program Files'),
                 '7-Zip', '7z.exe'),
    os.path.join(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)'),
                 '7-Zip', '7z.exe'),
)
# 网络类 git 子命令失败后按 --retries / --retry-delay 重试
NETWORK_GIT_COMMANDS = ('push', 'fetch', 'ls-remote')
# 0 表示“一直重试直到成功”（GitHub 网络经常长时间不通，按次数放弃没有意义）
DEFAULT_RETRIES = 0
DEFAULT_RETRY_DELAY = 5
# 退避上限：5/15/45/120/120…，避免无限重试时睡到几十分钟才再试一次
MAX_RETRY_DELAY = 120
# 下载后体检连续不通过且文件不再增长的次数上限（内容不对，重试无意义）
MAX_STALLED_ATTEMPTS = 3
# 网络类失败（值得一直重试）：连接不上、超时、TLS、断流、HTTP 5xx、代理等
_GIT_TRANSIENT_HINTS = (
    'failed to connect', 'could not resolve host', 'could not resolve proxy',
    'connection timed out', 'connection reset', 'connection refused',
    'connection closed', 'operation timed out', 'timed out', 'timeout',
    'the remote end hung up', 'unexpected disconnect', 'early eof',
    'rpc failed', 'http2', 'broken pipe', 'network is unreachable',
    'no route to host', 'temporary failure in name resolution',
    'unable to access', 'unable to connect', 'gnutls_handshake',
    'openssl', 'ssl_error', 'ssl connect', 'tls', 'proxy',
    'returned error: 500', 'returned error: 502', 'returned error: 503',
    'returned error: 504', 'internal server error', 'bad gateway',
    'service unavailable', 'gateway timeout', 'remote end hung up',
)
# 永久性失败（重试没有意义，必须人工处理）：服务器拒绝推送、受保护分支、
# 钩子拒绝、权限/认证失败、非快进、引用冲突、仓库不存在
_GIT_PERMANENT_HINTS = (
    '[remote rejected]', 'remote rejected', 'hook declined',
    'pre-receive hook declined', 'protected branch', 'protected_branch',
    'branch protection', 'gh006', 'gh013', 'repository rule',
    'remote: error:', 'permission to', 'permission denied',
    'authentication failed', 'could not read username',
    'could not read password', 'terminal prompts disabled',
    'invalid username or password',
    'non-fast-forward', 'fetch first', 'rejected because',
    'updates were rejected', 'failed to push some refs', 'stale info',
    'cannot lock ref', 'cannot lock refs', 'repository not found',
)
# HTTP 4xx：凭据无效、无权限、仓库/引用不存在，重试同样没用
_GIT_HTTP_REJECT_HINTS = (
    'returned error: 401', 'returned error: 403', 'returned error: 404',
    'error: 401', 'error: 403', 'error: 404',
)
# 下载时的永久性 HTTP 状态：请求本身无效，重试没有意义（408/429 例外）
_PERMANENT_HTTP_CODES = (401, 403, 404, 405, 410)

if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import pack  # noqa: E402 - 复用版本解析与包名规则，必须先把脚本目录加入 sys.path
import vcpkg_versions  # noqa: E402 - 复用端口目录树哈希，判断同版本配方是否已同步

from i18n import make_messages, set_console_utf8  # noqa: E402 - 同上

# 控制台文案：英文在脚本里按 key 引用，中文在 cmake/i18n/messages.json。
# 语言顺序：--lang / DUILIB_LANG -> LC_ALL/LC_MESSAGES/LANG -> 系统区域 -> en。
MESSAGES = make_messages()


def T(key):
    """取控制台文案：简体中文系统显示中文，其余（含 zh_TW/zh_HK）显示英文。"""
    return MESSAGES.t(key)


def _requested_lang(argv):
    """预扫描 --lang：让 --help 与参数错误也按所选语言输出。

    与 argparse 一致，重复给出时以最后一个为准（--lang 同时挂在主命令与
    子命令上，`--lang en package --lang zh_CN` 最终用中文）。
    """
    requested = 'auto'
    for index, arg in enumerate(argv):
        if arg.startswith('--lang='):
            requested = arg.split('=', 1)[1]
        elif arg == '--lang' and index + 1 < len(argv):
            requested = argv[index + 1]
    return requested


CHANGELOG_FILES = ('CHANGELOG.md', 'CHANGELOG.en.md')
REQUIRED_PACKAGE_FILES = ('MANIFEST.txt', 'VERSION',
                          'include/duilib/duilib.h')
_ARCHIVE_EXTS = ('.zip', '.tar.gz', '.tar.bz2', '.7z')
_VERSION_TAG_RE = re.compile(r'^v(\d+)\.(\d+)\.(\d+)\.(\d+)$')
_CHANGELOG_HEADING_RE = re.compile(r'^##\s*\[([^\]]+)\]', re.M)
_MD_LINK_RE = re.compile(r'\[[^\]]*\]\(([^)]+)\)')
# portfile 里有两段 vcpkg_from_github（duilib 与 Skia），只替换 duilib 那一份
_PORT_SHA512_RE = re.compile(r'SHA512\s+([0-9a-fA-F]{128})')
# 下面三个正则都把“值”留作第 2 组，便于判断该项是否已经是目标值（幂等改写）
_VERSION_STRING_RE = re.compile(r'("version-string"\s*:\s*")([^"]*)(")')
_PORT_VERSION_RE = re.compile(r'("port-version"\s*:\s*)(\d+)')
_CONAN_VERSION_RE = re.compile(r'^(\s*version\s*=\s*")([^"]*)(")', re.M)


def eprint(*args):
    sys.stderr.write(' '.join(str(a) for a in args) + '\n')


def run_git(args, with_stderr=False):
    """返回 (退出码, 标准输出)；with_stderr 为真时再带上标准错误。

    git 不可用时退出码为 None。标准错误只在判断“该不该重试”时用，默认不返回：
    成功时 stderr 里常有 LF/CRLF 之类的告警，混进 stdout 会打断解析。
    """
    try:
        proc = subprocess.run(['git'] + args, cwd=REPO_ROOT,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                              # 显式按 UTF-8 解码：中文 Windows 默认 cp936，遇到非本机
                              # 编码的输出（分支名、路径）会抛 UnicodeDecodeError
                              encoding='utf-8', errors='replace')
    except OSError as exc:
        return (None, str(exc), str(exc)) if with_stderr else (None, str(exc))
    # 不能 strip() 整个输出：git status --porcelain 的首行以状态列空格开头，
    # 去掉后 _porcelain_path 会把路径首字符一起吃掉。
    out = proc.stdout.replace('\r\n', '\n').strip('\n')
    if not with_stderr:
        return proc.returncode, out
    return (proc.returncode, out,
            proc.stderr.replace('\r\n', '\n').strip('\n'))


def read_text(path):
    with open(path, 'r', encoding='utf-8-sig') as f:
        return f.read()


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def format_command(cmd):
    if os.name == 'nt':
        return subprocess.list2cmdline(cmd)
    return ' '.join(cmd)


def _porcelain_path(line):
    """从 git status --porcelain 的一行中取出路径。"""
    path = line[3:] if len(line) > 3 else ''
    if ' -> ' in path:
        path = path.split(' -> ', 1)[1]
    return path.strip().strip('"')


def _is_ignored_path(path):
    norm = path.replace('\\', '/')
    return norm == 'dist' or norm.startswith('dist/')


def _version_tuple(version):
    return tuple(int(part) for part in version.split('.'))


def _changelog_headings(path):
    if not os.path.isfile(path):
        return None
    return _CHANGELOG_HEADING_RE.findall(read_text(path))


# --------------------------------------------------------------------------
# check
# --------------------------------------------------------------------------

def _tracked_changes():
    """已跟踪文件的未提交修改路径（dist/ 忽略）；git 不可用时返回 None。"""
    code, out = run_git(['status', '--porcelain', '--untracked-files=no'])
    if code is None or code != 0:
        return None
    paths = []
    for line in out.splitlines():
        if not line.strip():
            continue
        path = _porcelain_path(line)
        if not _is_ignored_path(path):
            paths.append(path)
    return paths


def _check_workspace():
    """工作区无已跟踪文件的未提交修改（dist/ 是产物目录，不参与检查）。"""
    code, out = run_git(['status', '--porcelain', '--untracked-files=no'])
    failures = []
    dirty = []
    workspace_ok = True
    if code is None or code != 0:
        workspace_ok = False
        failures.append(T('rel.git_status_failed') % out)
    else:
        for line in out.splitlines():
            if not line.strip():
                continue
            path = _porcelain_path(line)
            if not _is_ignored_path(path):
                dirty.append('%s  %s' % (line[:2], path))
        if dirty:
            workspace_ok = False
            failures.append(T('rel.workspace_dirty') +
                            '\n'.join('    ' + item for item in dirty))
    print(T('rel.workspace_check') % ('OK' if workspace_ok else 'FAIL'))
    return failures


def _tag_points_at_head(tag_name):
    """tag 是否恰好指向 HEAD（上次已经打过 tag 的典型状态）。"""
    code, tag_hash = run_git(['rev-list', '-n1', tag_name])
    head_code, head = run_git(['rev-parse', 'HEAD'])
    tag_hash, head = tag_hash.strip(), head.strip()
    if code != 0 or head_code != 0 or not tag_hash or not head:
        return None
    return tag_hash == head


def _tag_allows_resume(tag_name):
    """已存在的 tag 能否视为“已完成”——flow 重跑时的放行判据。

    两种状态都算完成：tag 指向 HEAD；或 tag 是 HEAD 的祖先且其后只有配方同步
    提交（第 7 步把配方合并回 main 之后就是这个状态，此时 main 比 tag 多一个提交）。
    """
    if _tag_points_at_head(tag_name):
        return True
    code, _out = run_git(['merge-base', '--is-ancestor', tag_name, 'HEAD'])
    if code != 0:
        return False
    log_code, subjects = run_git(['log', '--format=%s', '%s..HEAD' % tag_name])
    if log_code != 0:
        return False
    commits = [line for line in subjects.splitlines() if line.strip()]
    return bool(commits) and all(
        item.startswith(RECIPE_COMMIT_PREFIX) for item in commits)


def _check_tags(version, allow_existing_at_head=False):
    """当前版本 tag 不存在，且相对最近的 v* tag 严格递增。

    allow_existing_at_head 为 True 时（flow 前置校验）：已存在的 tag 若恰好指向
    当前 HEAD，视为“上次已打过 tag”放行，使 flow 可以失败后重跑。
    """
    code, out = run_git(['tag', '--list', 'v*'])
    failures = []
    if code is None or code != 0:
        failures.append(T('rel.git_tag_failed') % out)
        print(T('rel.tag_check_fail'))
        return failures

    current_tag = 'v' + version
    parsed = []
    for name in out.splitlines():
        match = _VERSION_TAG_RE.match(name.strip())
        if match:
            parsed.append((tuple(int(x) for x in match.groups()), name.strip()))
    if current_tag in [name for _key, name in parsed]:
        if allow_existing_at_head and _tag_allows_resume(current_tag):
            print(T('rel.flow_tag_at_head' if _tag_points_at_head(current_tag)
                    else 'rel.flow_tag_resume') % current_tag)
        else:
            failures.append(T('rel.tag_exists') % current_tag)
            print(T('rel.tag_check_fail'))
    elif parsed:
        latest_key, latest_name = max(parsed, key=lambda kv: kv[0])
        if _version_tuple(version) <= latest_key:
            failures.append(T('rel.version_not_increased')
                            % (version, latest_name))
            print(T('rel.tag_check_fail'))
        else:
            print(T('rel.tag_check_ok') % latest_name)
    else:
        print(T('rel.tag_check_empty'))
    return failures


def _check_changelogs(version):
    """中英 CHANGELOG 都包含当前版本条目，且版本标题一致。"""
    failures = []
    changelog_sets = {}
    for name in CHANGELOG_FILES:
        path = os.path.join(REPO_ROOT, name)
        headings = _changelog_headings(path)
        if headings is None:
            failures.append(T('rel.changelog_missing') % name)
            continue
        changelog_sets[name] = set(h for h in headings if h.lower() != 'unreleased')
        if version not in headings:
            failures.append(T('rel.changelog_no_entry') % (name, version))
    if len(changelog_sets) == len(CHANGELOG_FILES):
        if changelog_sets[CHANGELOG_FILES[0]] != changelog_sets[CHANGELOG_FILES[1]]:
            failures.append(T('rel.changelog_heading_mismatch')
                            % (CHANGELOG_FILES[0], CHANGELOG_FILES[1]))
    print(T('rel.changelog_check') % ('OK' if not failures else 'FAIL'))
    return failures


def _run_checks(version, allow_existing_at_head=False):
    """四项校验（工作区、版本号、tag、中英 CHANGELOG），返回失败信息列表。"""
    failures = _check_workspace()
    # 版本号解析（read_version 已校验缺失、重复与范围）。
    print(T('rel.version_parsed') % version)
    failures.extend(_check_tags(version, allow_existing_at_head))
    failures.extend(_check_changelogs(version))
    return failures


def cmd_check(args):
    del args
    version = pack.read_version()
    if version is None:
        return 1

    print(T('rel.version') % version)
    failures = _run_checks(version)

    if failures:
        print('')
        eprint(T('rel.check_failed'))
        for item in failures:
            eprint('  - %s' % item)
        return 1

    print('')
    print(T('rel.check_passed'))
    print('  git add CHANGELOG.md CHANGELOG.en.md duilib/duilib_version.h')
    print('  git commit -m "release: %s"' % version)
    print('  git tag -a v%s -m "release %s"' % (version, version))
    print('  git push origin --tags')
    return 0


# --------------------------------------------------------------------------
# package
# --------------------------------------------------------------------------

def _expected_runtime_dll(sys_tag, arch_tag, config):
    """按 pack.py 的规则预判本次是否为 DLL 模式（包名要追加 -dll）。

    规则与 pack.collect_duilib_runtime_dll() 一致：x86 为 duilib32[_d].dll，
    x64/arm64 为 duilib[_d].dll，Debug 带 `_d` 后缀。交叉出包时 PE 架构不符会
    被 pack.py 跳过，这里不做 PE 校验——包名只用于展示，实际产物以打包后
    “输出目录新增的归档”为准（见 cmd_package）。
    """
    if sys_tag != 'win':
        return None
    base = 'duilib32' if arch_tag == 'x86' else 'duilib'
    if config == 'Debug':
        base += '_d'
    path = os.path.join(pack.BIN_DIR, base + '.dll')
    return path if os.path.isfile(path) else None


def _detect_mingw_variant(sys_tag, arch_tag, config, requested):
    """按库目录探测 MinGW 变体；非 Windows 或探测失败时返回 None。

    dry-run 时库可能尚未构建，探测失败按无后缀包名展示。
    """
    if sys_tag != 'win':
        return None
    if requested != 'auto':
        return requested
    try:
        lib_dir = pack.resolve_lib_dir(None, config, arch_tag)
        if pack.detect_windows_toolchain(lib_dir) == 'mingw':
            return pack.resolve_mingw_variant(lib_dir, 'auto')
    except pack.PackageError:
        return None
    return None


def _predict_package_path(version, sys_tag, arch_tag, config, with_sdl=False,
                          with_cef=False, cef_version='latest',
                          with_examples=False, mingw_variant=None, fmt=None):
    """按 pack.py 的命名规则预测归档路径（只用于展示与 dry-run）。

    DLL 模式与静态库模式的包名不同（pack.py 按包内实际收集的 bin/duilib*.dll
    决定是否追加 -dll）；这里用同一份按架构/配置取运行期 DLL 的规则预先算出，
    否则 dry-run 显示的包名与实际产物不一致。
    """
    is_dll = _expected_runtime_dll(sys_tag, arch_tag, config) is not None
    fmt = fmt or ('zip' if sys_tag == 'win' else 'tgz')
    ext = {'zip': '.zip', 'tgz': '.tar.gz', 'tarbz2': '.tar.bz2'}[fmt]
    pkg_name = pack.build_package_name(
        version, sys_tag, arch_tag, config,
        with_sdl, with_cef, cef_version, with_examples,
        mingw_variant=mingw_variant, is_dll=is_dll)
    return os.path.join(DIST_DIR, version, pkg_name + ext)


def cmd_package(args):
    version = pack.read_version()
    if version is None:
        return 1

    sys_tag, host_arch = pack.detect_platform_tag()
    arch_tag = args.arch or host_arch
    out_dir = os.path.join(DIST_DIR, version)

    cmd = [sys.executable, PACK_SCRIPT,
           '--config', args.config,
           '--arch', arch_tag,
           '--out-dir', out_dir]
    if args.with_sdl:
        cmd.append('--with-sdl')
    if args.with_cef:
        cmd.extend(['--with-cef', '--cef-version', args.cef_version])
    if args.with_examples:
        cmd.append('--with-examples')
    if args.msvc_runtime != 'auto':
        cmd.extend(['--msvc-runtime', args.msvc_runtime])
    if args.mingw_variant != 'auto':
        cmd.extend(['--mingw-variant', args.mingw_variant])
    if args.format:
        cmd.extend(['--format', args.format])
    # 子进程语言跟本进程一致：pack.py 不会继承 --lang，只能自己按环境变量与
    # 系统区域判定，中文系统上 `release.py --lang en` 会混出中文提示。
    cmd.extend(['--lang', MESSAGES.language])

    mingw_variant = _detect_mingw_variant(sys_tag, arch_tag, args.config,
                                          args.mingw_variant)
    out_path = _predict_package_path(
        version, sys_tag, arch_tag, args.config,
        with_sdl=args.with_sdl, with_cef=args.with_cef,
        cef_version=args.cef_version, with_examples=args.with_examples,
        mingw_variant=mingw_variant, fmt=args.format)

    print(T('rel.version') % version)
    print(T('rel.platform') % (sys_tag, arch_tag))
    print(T('rel.config') % args.config)
    print(T('rel.output_dir') % os.path.relpath(out_dir, REPO_ROOT))
    print(T('rel.expected_artifact') % os.path.relpath(out_path, REPO_ROOT))
    print(T('rel.command') % format_command(cmd))
    if args.dry_run:
        print(T('rel.dry_run'))
        return 0

    print('-' * 60)
    before = set(_find_archives(out_dir)) if os.path.isdir(out_dir) else set()
    code = subprocess.call(cmd, cwd=REPO_ROOT)
    if code != 0:
        eprint(T('rel.pack_exit') % code)
        return code
    # 出包后立即对归档做一次体检（布局 / SHA / 文档链接），坏包不进入发布目录。
    # 体检对象取“本次新增的归档”，而不是上面预测的文件名：macOS 的 -cef 只在
    # 确实收集到 CEF 示例 App Bundle 时才追加，交叉出包时 PE 架构不符的 duilib
    # DLL 也不会收进包，预测名都可能与实际包名不同。
    produced = [path for path in _find_archives(out_dir) if path not in before]
    if not produced and os.path.isfile(out_path):
        produced = [out_path]
    if not produced:
        eprint(T('rel.pack_output_missing')
               % os.path.relpath(out_path, REPO_ROOT))
        return 1
    for archive in produced:
        if not pack.verify_package(archive):
            eprint(T('rel.pack_check_failed')
                   % os.path.relpath(archive, REPO_ROOT))
            return 1
    return 0


# --------------------------------------------------------------------------
# finalize：校验压缩包并生成发布说明
# --------------------------------------------------------------------------

def _find_archives(directory):
    result = []
    for name in sorted(os.listdir(directory)):
        lower = name.lower()
        if lower.endswith(_ARCHIVE_EXTS):
            result.append(os.path.join(directory, name))
    return result


def _extract_archive(archive, dest):
    if archive.lower().endswith('.zip'):
        with zipfile.ZipFile(archive) as zf:
            zf.extractall(dest)
    elif archive.lower().endswith('.7z'):
        seven = _find_7z()
        if seven is None:
            raise RuntimeError(T('rel.flow_7z_no_tool'))
        code, out = _run_captured([seven, 'x', archive, '-o' + dest, '-y',
                                   '-bso0', '-bsp0'])
        if code != 0:
            raise RuntimeError('7z x %s: %s' % (os.path.basename(archive), out))
    else:
        with tarfile.open(archive, 'r:*') as tf:
            try:
                tf.extractall(dest, filter='data')
            except TypeError:  # Python < 3.12 没有 extraction filter
                tf.extractall(dest)


def _package_root(extract_dir):
    entries = [os.path.join(extract_dir, name)
               for name in os.listdir(extract_dir)]
    dirs = [p for p in entries if os.path.isdir(p)]
    if len(dirs) == 1:
        return dirs[0]
    return extract_dir


def _verify_sha256sums(pkg_root):
    sums_path = os.path.join(pkg_root, 'SHA256SUMS')
    if not os.path.isfile(sums_path):
        return [T('rel.sums_missing')]
    failures = []
    listed = set()
    with open(sums_path, 'r', encoding='utf-8') as f:
        for lineno, line in enumerate(f, 1):
            line = line.rstrip('\r\n')
            if not line.strip():
                continue
            parts = line.split('  ', 1)
            if len(parts) != 2:
                failures.append(T('rel.sums_line_invalid') % lineno)
                continue
            digest, rel = parts
            rel = rel.replace('\\', '/')
            listed.add(rel)
            path = os.path.join(pkg_root, rel.replace('/', os.sep))
            if not os.path.isfile(path):
                failures.append(T('rel.sums_file_absent') % rel)
            elif sha256_of(path).lower() != digest.lower():
                failures.append(T('rel.sha_mismatch') % rel)
    # 与 pack.py --verify 保持一致：除 MANIFEST.txt、VERSION 与符号链接外，
    # 包内每个普通文件都必须列入 SHA256SUMS，避免混入未校验收据的文件。
    for current, _dirs, files in os.walk(pkg_root):
        for name in files:
            full = os.path.join(current, name)
            if os.path.islink(full):
                continue
            rel = os.path.relpath(full, pkg_root).replace(os.sep, '/')
            if rel in ('SHA256SUMS', 'MANIFEST.txt', 'VERSION'):
                continue
            if rel not in listed:
                failures.append(T('rel.sums_not_listed') % rel)
    return failures


def _strip_inline_code(line):
    return re.sub(r'`[^`]*`', '', line)


def _check_doc_links(pkg_root):
    """检查包内 Markdown 的相对链接是否都能在包内找到目标。"""
    failures = []
    docs_root = os.path.join(pkg_root, 'docs')
    if not os.path.isdir(docs_root):
        return [T('rel.docs_missing')]
    for current, _dirs, files in os.walk(docs_root):
        for name in sorted(files):
            if not name.lower().endswith('.md'):
                continue
            md_path = os.path.join(current, name)
            rel_md = os.path.relpath(md_path, pkg_root).replace('\\', '/')
            in_fence = False
            with open(md_path, 'r', encoding='utf-8-sig') as f:
                for lineno, line in enumerate(f, 1):
                    stripped = line.lstrip()
                    if stripped.startswith('```') or stripped.startswith('~~~'):
                        in_fence = not in_fence
                        continue
                    if in_fence:
                        continue
                    for target in _MD_LINK_RE.findall(_strip_inline_code(line)):
                        target = target.strip()
                        if target.startswith('<') and target.endswith('>'):
                            target = target[1:-1].strip()
                        if not target or target.startswith('#'):
                            continue
                        if re.match(r'^[a-zA-Z][a-zA-Z0-9+.-]*:', target):
                            continue
                        path_part = urllib.parse.unquote(target.split('#', 1)[0])
                        if not path_part:
                            continue
                        resolved = os.path.normpath(
                            os.path.join(current, path_part.replace('/', os.sep)))
                        if not os.path.exists(resolved):
                            failures.append(T('rel.doc_link_broken')
                                            % (rel_md, lineno, target))
    return failures


def _verify_package(pkg_root, version):
    failures = []
    for rel in REQUIRED_PACKAGE_FILES:
        path = os.path.join(pkg_root, rel.replace('/', os.sep))
        if not os.path.isfile(path):
            failures.append(T('rel.required_missing') % rel)

    version_path = os.path.join(pkg_root, 'VERSION')
    if os.path.isfile(version_path):
        actual = read_text(version_path).strip()
        if actual != version:
            failures.append(T('rel.version_content') % (actual, version))

    failures.extend(_verify_sha256sums(pkg_root))
    failures.extend(_check_doc_links(pkg_root))
    return failures


def _extract_changelog_section(path, version):
    text = read_text(path)
    match = re.search(r'^##\s*\[' + re.escape(version) + r'\][^\n]*$',
                      text, re.M)
    if match is None:
        return None
    start = match.end()
    following = re.search(r'^##\s*\[', text[start:], re.M)
    end = start + following.start() if following else len(text)
    return text[start:end].strip()


def cmd_finalize(args):
    del args
    version = pack.read_version()
    if version is None:
        return 1
    return _finalize(version)


def _finalize(version, archives=None):
    """校验 dist/<版本>/ 下的压缩包，生成 SHA256SUMS.txt 与中英发布说明。

    archives 为 None 时扫描目录里的全部归档（finalize 子命令）；flow 传入本次
    实际发布的列表，避免 --skip-7z 与历史 7z 混用时 SHA256SUMS 列两种格式。
    """
    out_dir = os.path.join(DIST_DIR, version)
    if not os.path.isdir(out_dir):
        eprint(T('rel.dir_missing') % os.path.relpath(out_dir, REPO_ROOT))
        return 1
    archives = list(archives) if archives else _find_archives(out_dir)
    if not archives:
        eprint(T('rel.archive_missing') %
               os.path.relpath(out_dir, REPO_ROOT))
        return 1

    print(T('rel.version') % version)
    print(T('rel.dir') % os.path.relpath(out_dir, REPO_ROOT))

    archive_hashes = {}
    failed = False
    for archive in archives:
        name = os.path.basename(archive)
        print('-' * 60)
        print(T('rel.verify') % name)
        temp_dir = tempfile.mkdtemp(prefix='nim_duilib_finalize_')
        try:
            _extract_archive(archive, temp_dir)
            pkg_root = _package_root(temp_dir)
            failures = _verify_package(pkg_root, version)
        except Exception as exc:  # noqa: BLE001 - 解压失败按校验失败处理
            failures = [T('rel.verify_exception') % exc]
        finally:
            shutil.rmtree(temp_dir, ignore_errors=True)

        if failures:
            failed = True
            for item in failures:
                print('  [FAIL] %s' % item)
        else:
            archive_hashes[name] = sha256_of(archive)
            print(T('rel.verify_ok'))

    if failed:
        eprint(T('rel.not_verified'))
        return 1

    # 压缩包级哈希
    sums_lines = ['%s  %s' % (digest, name)
                  for name, digest in sorted(archive_hashes.items())]
    sums_path = os.path.join(out_dir, 'SHA256SUMS.txt')
    with open(sums_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(sums_lines) + '\n')
    print('-' * 60)
    print(T('rel.generated') % os.path.relpath(sums_path, REPO_ROOT))

    # 中英发布说明
    notes = (('CHANGELOG.md', 'RELEASE-NOTES.md', '发布说明'),
             ('CHANGELOG.en.md', 'RELEASE-NOTES.en.md', 'Release Notes'))
    missing = []
    for source, target, title in notes:
        section = _extract_changelog_section(
            os.path.join(REPO_ROOT, source), version)
        if section is None:
            missing.append(source)
            continue
        text = '# nim_duilib %s %s\n\n%s\n' % (version, title, section)
        path = os.path.join(out_dir, target)
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        print(T('rel.generated') % os.path.relpath(path, REPO_ROOT))
    if missing:
        eprint(T('rel.notes_missing')
               % (version, ', '.join(missing)))
        return 1
    return 0


# --------------------------------------------------------------------------
# clean：默认只列出，不删除
# --------------------------------------------------------------------------

def _dir_size(path):
    total = 0
    for current, _dirs, files in os.walk(path):
        for name in files:
            try:
                total += os.path.getsize(os.path.join(current, name))
            except OSError:
                pass
    return total


def _human_size(num_bytes):
    value = float(num_bytes)
    for unit in ('B', 'KB', 'MB', 'GB'):
        if abs(value) < 1024.0 or unit == 'GB':
            return '%.1f %s' % (value, unit)
        value /= 1024.0
    return '%.1f GB' % value


def cmd_clean(args):
    version = pack.read_version()
    if version is None:
        return 1

    if not os.path.isdir(DIST_DIR):
        print(T('rel.dist_missing'))
        return 0

    if args.version:
        if not args.yes:
            eprint(T('rel.clean_needs_yes')
                   % args.version)
            return 1
        if args.version == version:
            eprint(T('rel.clean_current_refused') % args.version)
            return 1
        target = os.path.join(DIST_DIR, args.version)
        if not os.path.isdir(target):
            eprint(T('rel.clean_version_missing')
                   % os.path.relpath(target, REPO_ROOT))
            return 1
        shutil.rmtree(target)
        print(T('rel.deleted') % os.path.relpath(target, REPO_ROOT))
        return 0

    # --list 与不带参数行为一致：只列出，不删除。
    entries = sorted(name for name in os.listdir(DIST_DIR)
                     if os.path.isdir(os.path.join(DIST_DIR, name)))
    if not entries:
        print(T('rel.dist_empty'))
        return 0

    print(T('rel.dist_versions'))
    for name in entries:
        directory = os.path.join(DIST_DIR, name)
        archives = _find_archives(directory)
        mark = T('rel.current_marker') if name == version else ''
        print(T('rel.dist_line')
              % (name, len(archives), _human_size(_dir_size(directory)), mark))
    print('')
    print(T('rel.clean_hint'))
    print(T('rel.clean_command'))
    return 0


# --------------------------------------------------------------------------
# flow：Windows 一条命令发版
# --------------------------------------------------------------------------

def _flow_stage(index, title):
    print('')
    print(T('rel.flow_stage') % (index, FLOW_STEPS, title))


def _run_command(cmd, cwd=None):
    """执行命令并继承控制台输出（推送进度、编译器告警直接可见）。"""
    return subprocess.call(cmd, cwd=cwd or REPO_ROOT)


def _run_step(cmd, dry_run):
    """打印并执行一步命令；dry-run 只打印。返回退出码。"""
    print(T('rel.command') % format_command(cmd))
    if dry_run:
        print(T('rel.flow_dry_run'))
        return 0
    return _run_command(cmd)


def _fail_step(title, cmd, code):
    """统一的步骤失败输出：阶段名、命令与退出码。"""
    eprint(T('rel.flow_step_failed') % (title, format_command(cmd), code))
    return 1


def _attempt_count(retries):
    """--retries 表示总尝试次数；0 或负数表示一直重试（返回 None），1 表示只试一次。"""
    if retries is None or retries <= 0:
        return None
    return retries


def _retry_allowed(attempt, total):
    """total 为 None 时永远允许再试（无限重试）。"""
    return total is None or attempt < total


def _backoff_delay(base, attempt):
    """指数退避：5/15/45/120…（base × 3^(n-1)，上限 MAX_RETRY_DELAY）。"""
    delay = base * (3 ** (attempt - 1))
    return min(delay, max(base, MAX_RETRY_DELAY))


def _is_network_git(git_args):
    return bool(git_args) and git_args[0] in NETWORK_GIT_COMMANDS


def _matches(text, hints):
    lowered = (text or '').lower()
    return any(hint in lowered for hint in hints)


def _is_git_rejected(output):
    """服务器拒绝（受保护分支、钩子、权限、非快进等）：重试不会有任何变化。

    判定顺序：HTTP 4xx 先判为拒绝（这类报错里常同时带 “unable to access”），
    再判网络特征，最后才看拒绝特征——连接中断的报错里也会带 “failed to push
    some refs”，那种情况应当继续重试。
    """
    lowered = (output or '').lower()
    if any(hint in lowered for hint in _GIT_HTTP_REJECT_HINTS):
        return True
    if _matches(lowered, _GIT_TRANSIENT_HINTS):
        return False
    return _matches(lowered, _GIT_PERMANENT_HINTS)


def _is_permanent_download_error(exc):
    """HTTP 4xx 说明请求本身无效（如归档不存在），不必一直重试。"""
    code = getattr(exc, 'code', None)
    return isinstance(code, int) and code in _PERMANENT_HTTP_CODES


def _download_error_code(exc):
    """取 HTTP 状态码（非 HTTP 错误返回 None），用于 416 这类可自愈的错误。"""
    code = getattr(exc, 'code', None)
    return code if isinstance(code, int) else None


def _warn_retry(target, attempt, total, code, wait):
    """打印重试提示；total 为 None 时说明会一直重试并提示可 Ctrl+C。"""
    if total is None:
        eprint(T('rel.flow_retry_unlimited') % (target, attempt, code, wait))
    else:
        eprint(T('rel.flow_retry') % (target, attempt, total, code, wait))


def _run_captured(command):
    """执行命令并捕获输出（网络命令要靠错误文本判断该不该继续重试），随后原样打印。

    返回 (退出码, 输出)；命令无法启动时退出码为 None。
    """
    try:
        proc = subprocess.run(command, cwd=REPO_ROOT,
                              stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT,
                              # 同 run_git：固定 UTF-8 解码，避免中文 Windows 上
                              # 非 cp936 输出（分支名、7z/git 提示）触发解码异常
                              encoding='utf-8', errors='replace')
    except OSError as exc:
        return None, str(exc)
    output = proc.stdout or ''
    if output.strip():
        sys.stdout.write(output if output.endswith('\n') else output + '\n')
    return proc.returncode, output


def _git_apply(git_args, apply, retries=DEFAULT_RETRIES,
               delay=DEFAULT_RETRY_DELAY):
    """执行 git 写操作；apply 为 False 时只打印命令，不写入任何 git 状态。

    push / fetch 这类网络命令遇到网络错误一直重试（--retries 0 为默认）；
    但服务器拒绝（受保护分支、钩子、权限、非快进）立即终止，重试没有意义。
    """
    command = ['git'] + git_args
    if not apply:
        print(T('rel.flow_git_plan') % format_command(command))
        return 0
    if not _is_network_git(git_args):
        print(T('rel.command') % format_command(command))
        code = _run_command(command)
        if code == 0:
            return 0
        eprint(T('rel.flow_git_failed') % (format_command(command), code))
        return 1

    total = _attempt_count(retries)
    attempt = 0
    while True:
        attempt += 1
        print(T('rel.command') % format_command(command))
        code, output = _run_captured(command)
        if code == 0:
            return 0
        if code is None:
            eprint(T('rel.flow_git_failed') % (format_command(command), code))
            return 1
        if _is_git_rejected(output):
            eprint(T('rel.flow_git_rejected')
                   % (format_command(command), code))
            eprint(T('rel.flow_git_rejected_hint'))
            return 1
        if not _retry_allowed(attempt, total):
            eprint(T('rel.flow_git_failed') % (format_command(command), code))
            return 1
        wait = _backoff_delay(delay, attempt)
        _warn_retry(format_command(command), attempt, total, code, wait)
        time.sleep(wait)


def _git_read(git_args, retries=DEFAULT_RETRIES, delay=DEFAULT_RETRY_DELAY):
    """只读 git 命令（输出被捕获）；网络命令按与 _git_apply 相同的策略重试。"""
    if not _is_network_git(git_args):
        return run_git(git_args)
    total = _attempt_count(retries)
    attempt = 0
    while True:
        attempt += 1
        code, out, err = run_git(git_args, with_stderr=True)
        if code == 0:
            return code, out
        if code is None:
            return code, out
        if _is_git_rejected(err + '\n' + out):
            eprint(T('rel.flow_git_rejected')
                   % (format_command(['git'] + git_args), code))
            eprint(T('rel.flow_git_rejected_hint'))
            return code, out
        if not _retry_allowed(attempt, total):
            return code, out
        wait = _backoff_delay(delay, attempt)
        _warn_retry(format_command(['git'] + git_args), attempt, total,
                    code, wait)
        time.sleep(wait)


def _flow_resume_hint(manual_command):
    """步骤失败后的恢复提示：flow 幂等，修好网络重跑同一条命令即可继续。"""
    eprint(T('rel.flow_resume'))
    eprint('  ' + T('rel.flow_resume_command'))
    eprint('  ' + T('rel.flow_manual_command') % manual_command)


def _flow_restore_main():
    """第 7 步失败后切回 main：重跑时前置校验要求停在 main，否则会卡在分支检查。"""
    code, out = run_git(['rev-parse', '--abbrev-ref', 'HEAD'])
    if code == 0 and out.strip() == 'main':
        return
    code, out = run_git(['switch', 'main'])
    if code == 0:
        print(T('rel.flow_branch_restored') % 'main')
    else:
        # 工作区有未提交改动时 git 会拒绝切换，交给维护者处理
        eprint(T('rel.flow_branch_restore_failed') % out)


def _flow_sync_ok():
    """main 与 origin/main 的比较：一致，或只多出配方同步提交时通过。"""
    local_code, local = run_git(['rev-parse', 'main'])
    remote_code, remote = run_git(['rev-parse', 'origin/main'])
    local, remote = local.strip(), remote.strip()
    if local_code != 0 or remote_code != 0 or not local or not remote:
        eprint(T('rel.flow_rev_parse_failed') % (local, remote))
        return False
    if local == remote:
        print(T('rel.flow_in_sync') % local[:12])
        return True
    behind_code, behind = run_git(['rev-list', 'main..origin/main'])
    if behind_code != 0:
        eprint(T('rel.flow_rev_parse_failed') % (local, remote))
        return False
    if behind.strip():
        eprint(T('rel.flow_out_of_sync') % (local[:12], remote[:12]))
        return False
    # 本地领先：只有全部是配方同步提交（上次没推上去）才放行，第 7 步会补推
    log_code, subjects = run_git(['log', '--format=%s', 'origin/main..main'])
    commits = [line for line in subjects.splitlines() if line.strip()]
    if log_code != 0 or not commits or not all(
            item.startswith(RECIPE_COMMIT_PREFIX) for item in commits):
        eprint(T('rel.flow_out_of_sync') % (local[:12], remote[:12]))
        return False
    print(T('rel.flow_pending_recipe_commits') % len(commits))
    return True


def _flow_switch_to_main(branch, args):
    """前置校验的分支要求：停在 develop 且工作区干净时切回 main，使流程可续跑。

    第 7 步中途失败（或 Ctrl+C）会把仓库留在 develop；切成 main 后重跑才能继续。
    """
    if branch != 'develop':
        eprint(T('rel.flow_branch_not_main') % branch)
        return False
    changes = _tracked_changes()
    if changes:
        eprint(T('rel.flow_branch_not_main') % branch)
        eprint(T('rel.flow_branch_dirty_hint')
               % '\n'.join('    ' + item for item in changes))
        return False
    switch_cmd = ['switch', 'main']
    if args.dry_run:
        eprint(T('rel.flow_branch_not_main') % branch)
        print(T('rel.flow_git_plan') % format_command(['git'] + switch_cmd))
        return False
    if not args.yes:
        eprint(T('rel.flow_branch_not_main') % branch)
        eprint(T('rel.flow_branch_switch_hint'))
        return False
    if _git_apply(switch_cmd, True, args.retries, args.retry_delay) != 0:
        eprint(T('rel.flow_branch_not_main') % branch)
        return False
    print(T('rel.flow_branch_switched') % 'main')
    return True


def _flow_precheck(version, args):
    """前置校验：main 分支、与远端同步、四项 check 校验。全部通过返回 True。"""
    code, out = run_git(['rev-parse', '--abbrev-ref', 'HEAD'])
    if code is None or code != 0:
        eprint(T('rel.flow_branch_failed') % out)
        return False
    branch = out.strip()
    if branch != 'main':
        if not _flow_switch_to_main(branch, args):
            return False
        print(T('rel.flow_branch_ok') % 'main')
    else:
        print(T('rel.flow_branch_ok') % branch)

    # fetch 只更新远端跟踪引用；dry-run 时连它也不执行，保证不碰仓库状态。
    fetch_cmd = ['git', 'fetch', 'origin', '--prune']
    if args.dry_run:
        print(T('rel.flow_git_plan') % format_command(fetch_cmd))
    else:
        code, out = _git_read(['fetch', 'origin', '--prune'],
                              args.retries, args.retry_delay)
        if code is None or code != 0:
            eprint(T('rel.flow_fetch_failed') % out)
            _flow_resume_hint(format_command(fetch_cmd))
            return False
        if not _flow_sync_ok():
            return False

    # flow 可重跑：tag 已存在且指向当前提交时，tag 校验这一项放行
    failures = _run_checks(version, allow_existing_at_head=True)
    if failures:
        eprint(T('rel.flow_precheck_failed'))
        for item in failures:
            eprint('  - %s' % item)
        return False
    return True


def _flow_pack(version, sys_tag, arch_tag, out_dir, args):
    """出两个包（SDK 包与体验包）并逐个体检，返回归档列表。"""
    archives = []
    mingw_variant = _detect_mingw_variant(sys_tag, arch_tag, 'Release', 'auto')
    for with_examples in (False, True):
        cmd = [sys.executable, PACK_SCRIPT, '--config', 'Release',
               '--arch', arch_tag, '--out-dir', out_dir,
               '--lang', MESSAGES.language]
        if with_examples:
            cmd.append('--with-examples')
        print(T('rel.flow_variant')
              % (T('rel.flow_variant_examples') if with_examples
                 else T('rel.flow_variant_sdk')))
        predicted = _predict_package_path(
            version, sys_tag, arch_tag, 'Release',
            with_examples=with_examples, mingw_variant=mingw_variant,
            fmt='zip')
        before = set(_find_archives(out_dir)) if os.path.isdir(out_dir) else set()
        code = _run_step(cmd, args.dry_run)
        if code != 0:
            _fail_step(T('rel.flow_stage_pack'), cmd, code)
            return None
        if args.dry_run:
            print(T('rel.expected_artifact')
                  % os.path.relpath(predicted, REPO_ROOT))
            archives.append(predicted)
            continue
        # 体检对象取“本次新增的归档”：实际包名可能与预测不同（DLL 模式、MinGW 变体）；
        # 重跑时同名归档已存在（不算新增），按“本版本 + 同一变体”补选一次。
        produced = [path for path in _find_archives(out_dir) if path not in before]
        if not produced and os.path.isfile(predicted):
            produced = [predicted]
        if not produced:
            produced = _existing_variant_archives(out_dir, version,
                                                 with_examples, archives)
        if not produced:
            eprint(T('rel.pack_output_missing')
                   % os.path.relpath(out_dir, REPO_ROOT))
            return None
        for archive in produced:
            if not pack.verify_package(archive):
                eprint(T('rel.pack_check_failed')
                       % os.path.relpath(archive, REPO_ROOT))
                return None
        archives.extend(produced)
    return archives


def _existing_variant_archives(out_dir, version, with_examples, taken):
    """重跑回退：挑出本版本、同一变体（是否 -examples）的 zip。

    包名可能不是预测名（DLL 模式、MinGW 变体），所以按前缀与后缀判断。
    """
    prefix = 'nim_duilib-%s-' % version
    result = []
    for path in _find_archives(out_dir):
        name = os.path.basename(path)
        if path in taken or not name.lower().endswith('.zip'):
            continue
        if not name.startswith(prefix):
            continue
        stem = name[:-len('.zip')]
        if stem.endswith('-debug'):
            continue  # flow 只出 Release 包，手工打的 Debug 包不参与
        if stem.endswith('-examples') == bool(with_examples):
            result.append(path)
    return result


def _flow_verify(archives, scenarios, dry_run):
    """对每个归档执行 SDK 包测试；退出码 2（全部 SKIP）按失败处理。"""
    for archive in archives:
        cmd = [sys.executable, SDK_TEST_SCRIPT, '--package', archive,
               '--scenarios', scenarios, '--lang', MESSAGES.language]
        code = _run_step(cmd, dry_run)
        if code == 2:
            eprint(T('rel.flow_sdk_all_skip')
                   % os.path.relpath(archive, REPO_ROOT))
            return False
        if code != 0:
            _fail_step(T('rel.flow_stage_verify'), cmd, code)
            return False
    return True


def _flow_7z(archives, dry_run):
    """把 zip 归档转成固实 7z 发布资产；转换成功后删除对应的 zip。

    7z 里保持与 zip 相同的单根目录结构；转换后跑一次 `7z t` 校验完整性，
    内容层面的校验由随后的 finalize（解包 + 包内 SHA256SUMS）完成。
    """
    seven = _find_7z()
    if seven is None:
        eprint(T('rel.flow_7z_no_tool'))
        return None
    published = []
    for archive in archives:
        dest = os.path.splitext(archive)[0] + '.7z'
        if not archive.lower().endswith('.zip'):
            published.append(archive)
            continue
        if dry_run:
            print(T('rel.command') % format_command(
                [seven, 'a'] + list(SEVEN_ZIP_PARAMS) + [dest, '<根目录>']))
            published.append(dest)
            continue
        if not os.path.isfile(archive):
            # 上次已经转换并删掉了 zip：校验后复用已有 7z（不复用坏文件）
            if os.path.isfile(dest):
                if not _seven_zip_ok(seven, dest):
                    eprint(T('rel.flow_7z_reuse_invalid')
                           % os.path.basename(dest))
                    return None
                print(T('rel.flow_7z_existing') % os.path.basename(dest))
                published.append(dest)
                continue
            eprint(T('rel.archive_missing') % os.path.basename(archive))
            return None
        print(T('rel.flow_7z_convert') % os.path.basename(archive))
        if not _convert_to_7z(seven, archive, dest):
            return None
        published.append(dest)
    return published


def _seven_zip_ok(seven, archive):
    """`7z t` 完整性校验：通过返回 True。"""
    return _run_quiet([seven, 't', archive, '-bso0', '-bsp0']) == 0


def _convert_to_7z(seven, archive, dest):
    """解压 zip，用 7z 重新固实压缩，校验后删除 zip。失败返回 False。"""
    temp_dir = tempfile.mkdtemp(prefix='nim_duilib_7z_')
    try:
        with zipfile.ZipFile(archive) as zf:
            zf.extractall(temp_dir)
        root = _package_root(temp_dir)
        # 单根目录时把该目录放进 7z（与 zip 布局一致）；否则压全部顶层内容
        target = '*' if root == temp_dir else os.path.basename(root)
        if os.path.isfile(dest):
            os.remove(dest)
        cmd = [seven, 'a'] + list(SEVEN_ZIP_PARAMS) + [dest, target]
        code = _run_command(cmd, temp_dir)
        if code != 0:
            _fail_step(T('rel.flow_7z_convert') % os.path.basename(archive),
                       cmd, code)
            return False
    finally:
        shutil.rmtree(temp_dir, ignore_errors=True)

    if not _seven_zip_ok(seven, dest):
        eprint(T('rel.flow_7z_verify_failed') % os.path.basename(dest))
        return False
    zip_size = os.path.getsize(archive) / 1048576.0
    seven_size = os.path.getsize(dest) / 1048576.0
    print(T('rel.flow_7z_done')
          % (os.path.basename(dest), zip_size, seven_size))
    os.remove(archive)
    return True


def _sha512_of(path):
    digest = hashlib.sha512()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def _source_archive_path(version, archive_name):
    """源码归档的本地缓存位置：dist/<版本>/src/<archive-name>。"""
    return os.path.join(DIST_DIR, version, 'src', archive_name)


def _is_valid_source_archive(path, expected_root=None):
    """归档体检：非空、gzip 可解、至少一个成员、顶层目录名符合预期。

    expected_root 为 None 时只校验“能解出成员”（用户用 --source-archive 给的
    文件可能被浏览器改名，不强制顶层目录名）。
    """
    try:
        if not os.path.isfile(path) or os.path.getsize(path) == 0:
            return False
        with tarfile.open(path, 'r:gz') as archive:
            # 必须读完整个 gzip 流：只读第一个成员时，被截断的文件也会判为有效，
            # 从而把错误的 SHA512 写进 portfile 并推到 main。
            members = archive.getmembers()
        if not members:
            return False
        root = members[0].name.replace('\\', '/').split('/', 1)[0]
        return expected_root is None or root == expected_root
    except (tarfile.TarError, EOFError, OSError):
        return False


def _fetch_into(url, part, timeout=60):
    """一次下载尝试：.part 已存在时用 Range 续传，服务端不支持则从头写。"""
    size = os.path.getsize(part) if os.path.isfile(part) else 0
    request = urllib.request.Request(url)
    if size:
        request.add_header('Range', 'bytes=%d-' % size)
        print(T('rel.flow_download_resume') % (url, size))
    with urllib.request.urlopen(request, timeout=timeout) as response:
        status = getattr(response, 'status', None)
        if status is None:
            status = getattr(response, 'code', 200)
        mode = 'wb'
        if size and status == 206:
            mode = 'ab'
        elif size:
            print(T('rel.flow_download_no_range'))
        with open(part, mode) as handle:
            shutil.copyfileobj(response, handle)


def _download_resumable(url, dest, retries=DEFAULT_RETRIES,
                        delay=DEFAULT_RETRY_DELAY, expected_root=None):
    """可续传下载并缓存到 dest；成功返回 dest，放弃时返回 None。

    已有且校验通过的文件直接复用；否则下到 dest + '.part'，每次尝试后校验，
    不通过就保留 .part 供下次续传。网络错误默认一直重试（--retries 0），
    HTTP 404/403 这类“请求本身无效”的错误立即放弃。
    """
    if _is_valid_source_archive(dest, expected_root):
        print(T('rel.flow_download_cached') % dest)
        return dest
    part = dest + '.part'
    parent = os.path.dirname(dest)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent, exist_ok=True)
    total = _attempt_count(retries)
    attempt = 0
    last = None
    # 体检连续不通过且文件不再增长的次数：说明下回来的不是目标内容（例如代理返回
    # 错误页），继续重试无意义；仍是“越下越长”的截断则继续续传。
    stalled = 0
    last_size = -1
    while True:
        attempt += 1
        try:
            _fetch_into(url, part)
        except (OSError, http.client.HTTPException) as exc:
            # HTTPException（如 IncompleteRead）：传输中途断开，按网络错误重试
            last = exc
            if _is_permanent_download_error(exc):
                eprint(T('rel.flow_download_rejected') % (url, exc))
                return None
            if _download_error_code(exc) == 416 and os.path.isfile(part):
                # .part 比远端文件还长：丢弃后续传（Range 起点非法，不处理会永远 416）
                os.remove(part)
                last_size = -1
        else:
            if _is_valid_source_archive(part, expected_root):
                os.replace(part, dest)
                print(T('rel.flow_download_done') % dest)
                return dest
            last = None
            size_now = os.path.getsize(part) if os.path.isfile(part) else 0
            stalled = stalled + 1 if size_now <= last_size else 0
            last_size = size_now
            eprint(T('rel.flow_download_invalid') % part)
            if stalled >= MAX_STALLED_ATTEMPTS:
                eprint(T('rel.flow_download_stalled')
                       % (stalled, size_now, part))
                return None
        if not _retry_allowed(attempt, total):
            break
        wait = _backoff_delay(delay, attempt)
        _warn_retry(url, attempt, total, last or '-', wait)
        time.sleep(wait)
    eprint(T('rel.flow_download_help') % (url, dest))
    return None


def _write_text(path, text):
    """按 UTF-8（无 BOM）与 LF 写回：vcpkg/conan 配方在仓库里统一用 LF。"""
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def _update_portfile(digest):
    """把 portfile.cmake 里 nim_duilib 源码归档的 SHA512 换成现算值。"""
    rel = os.path.relpath(PORTFILE_PATH, REPO_ROOT)
    text = read_text(PORTFILE_PATH)
    anchor = text.find('rhett-lee/nim_duilib')
    # portfile 里有两段 vcpkg_from_github（duilib 与 Skia），只认 duilib 那一份
    match = _PORT_SHA512_RE.search(text, anchor) if anchor >= 0 else None
    if match is None:
        eprint(T('rel.flow_recipe_portfile_invalid') % rel)
        return False
    if match.group(1).lower() == digest:
        print(T('rel.flow_idempotent_skip')
              % ('%s SHA512' % rel))
        return True
    _write_text(PORTFILE_PATH,
                text[:match.start(1)] + digest + text[match.end(1):])
    print(T('rel.flow_recipe_updated') % rel)
    return True


def _replace_recipe_value(path, regex, value, field, rel):
    """把配方文件里一处字段改成目标值；已是目标值时跳过。返回是否成功。"""
    text = read_text(path)
    match = regex.search(text)
    if match is None:
        eprint(T('rel.flow_recipe_field_missing') % (rel, field))
        return False
    if match.group(2) == value:
        print(T('rel.flow_idempotent_skip') % ('%s %s' % (rel, field)))
        return True
    _write_text(path, text[:match.start(2)] + value + text[match.end(2):])
    print(T('rel.flow_recipe_updated') % ('%s %s' % (rel, field)))
    return True


def _update_port_manifest(version):
    """更新 vcpkg.json 的 version-string 与 port-version。

    版本号变化时 port-version 归 0；同版本重发时按 versions 基线里已记录的最大
    port-version + 1 递增——vcpkg 要求“内容变更、版本不变”时必须递增，否则
    vcpkg_versions.py --update 会拒绝覆盖同版本旧条目。两项都幂等。
    """
    rel = os.path.relpath(PORT_MANIFEST_PATH, REPO_ROOT)
    text = read_text(PORT_MANIFEST_PATH)
    match = _VERSION_STRING_RE.search(text)
    if match is None:
        eprint(T('rel.flow_recipe_field_missing') % (rel, 'version-string'))
        return False
    port_version = '0'
    if match.group(2) == version:
        recorded = _max_baseline_port_version(version)
        if recorded is not None:
            current_match = _PORT_VERSION_RE.search(text)
            current = int(current_match.group(2)) if current_match else 0
            if recorded == current and _baseline_port_tree_matches(version, current):
                # 该 port-version 已写入 versions 且内容一致：重跑 flow 时保持不变
                port_version = str(current)
            else:
                port_version = str(recorded + 1)
    for regex, value, field in ((_VERSION_STRING_RE, version, 'version-string'),
                                (_PORT_VERSION_RE, port_version,
                                 'port-version')):
        if not _replace_recipe_value(PORT_MANIFEST_PATH, regex, value,
                                     field, rel):
            return False
    return True


def _baseline_port_tree_matches(version, port_version):
    """基线中 (version, port_version) 已记录且 git-tree 与当前端口目录一致。"""
    path = os.path.join(REPO_ROOT, VERSIONS_DIR, 'n-', 'nim-duilib.json')
    if not os.path.isfile(path):
        return False
    try:
        data = json.loads(read_text(path))
        tree = vcpkg_versions.port_tree()
    except Exception:
        return False
    for entry in data.get('versions', []):
        recorded = str(entry.get('version-string',
                                 entry.get('version', ''))).strip()
        if recorded != version:
            continue
        if int(entry.get('port-version', 0)) != port_version:
            continue
        if entry.get('git-tree') == tree:
            return True
    return False


def _max_baseline_port_version(version):
    """versions 基线里该版本已记录的最大 port-version（无记录返回 None）。"""
    path = os.path.join(REPO_ROOT, VERSIONS_DIR, 'n-', 'nim-duilib.json')
    if not os.path.isfile(path):
        return None
    try:
        data = json.loads(read_text(path))
    except ValueError:
        return None
    revisions = []
    for entry in data.get('versions', []):
        recorded = str(entry.get('version-string',
                                 entry.get('version', ''))).strip()
        if recorded == version:
            revisions.append(int(entry.get('port-version', 0)))
    return max(revisions) if revisions else None


def _update_conan_recipe(version):
    """更新 packaging/conan/conanfile.py 的 version（已是目标值时跳过）。"""
    rel = os.path.relpath(CONAN_RECIPE_PATH, REPO_ROOT)
    return _replace_recipe_value(CONAN_RECIPE_PATH, _CONAN_VERSION_RE, version,
                                 'version', rel)


def _find_vcpkg():
    """找 vcpkg 可执行文件：优先 VCPKG_ROOT，其次 PATH。"""
    root = os.environ.get('VCPKG_ROOT')
    if root:
        for name in ('vcpkg.exe', 'vcpkg'):
            path = os.path.join(root, name)
            if os.path.isfile(path):
                return path
    return shutil.which('vcpkg')


def _find_7z():
    """找 7z 可执行文件：7Z_PATH -> PATH -> Windows 常见安装位置。"""
    env = os.environ.get('7Z_PATH')
    if env and os.path.isfile(env):
        return env
    found = shutil.which('7z') or shutil.which('7z.exe')
    if found:
        return found
    for path in SEVEN_ZIP_CANDIDATES:
        if os.path.isfile(path):
            return path
    return None


def _recipe_test_triplet(arch):
    """Release SDK 包对应的 vcpkg triplet：flow 只出静态 `/MT` 包。"""
    return '%s-windows-static' % arch


def _recipe_test_dir(version):
    """配方验证的工作目录（放在 dist/ 下，不进仓库、可随时删除）。"""
    return os.path.join(DIST_DIR, version, 'recipe-test')


def _find_built_exe(build_dir, name):
    """在构建目录里找产物可执行文件（多配置生成器放在 Release/ 下）。"""
    preferred = os.path.join(build_dir, 'Release', name)
    if os.path.isfile(preferred):
        return preferred
    for root, _dirs, files in os.walk(build_dir):
        if name in files:
            return os.path.join(root, name)
    return None


def _verify_consumer(version, triplet, install_root, vcpkg):
    """用 vcpkg 工具链单独配置 test_package，构建并运行一次消费端。

    这一步与 vcpkg 安装过程中的 test_package 相互独立：安装过程可能因缓存命中
    而跳过自测，这里总是重新配置、构建、运行，并检查退出码。
    """
    cmake = shutil.which('cmake')
    if cmake is None:
        eprint(T('rel.flow_recipe_test_no_cmake'))
        return False
    source = os.path.join(REPO_ROOT, 'packaging', 'vcpkg', 'ports',
                          'nim-duilib', 'test_package')
    build_dir = os.path.join(_recipe_test_dir(version), 'consumer')
    toolchain = os.path.join(os.path.dirname(vcpkg), 'scripts', 'buildsystems',
                             'vcpkg.cmake')
    if not os.path.isfile(toolchain):
        eprint(T('rel.flow_recipe_test_no_toolchain') % toolchain)
        return False

    print(T('rel.flow_recipe_test_consumer'))
    configure = [cmake, '-S', source, '-B', build_dir,
                 '-DCMAKE_BUILD_TYPE=Release',
                 '-DCMAKE_TOOLCHAIN_FILE=' + toolchain,
                 '-DVCPKG_INSTALLED_DIR=' + install_root,
                 '-DVCPKG_TARGET_TRIPLET=' + triplet]
    code = _run_step(configure, False)
    if code != 0:
        _fail_step(T('rel.flow_recipe_test_consumer'), configure, code)
        return False
    build = [cmake, '--build', build_dir, '--config', 'Release']
    code = _run_step(build, False)
    if code != 0:
        _fail_step(T('rel.flow_recipe_test_consumer'), build, code)
        return False

    exe = _find_built_exe(build_dir, 'test_package.exe')
    if exe is None:
        eprint(T('rel.flow_recipe_test_exe_missing') % build_dir)
        return False
    print(T('rel.command') % format_command([exe]))
    if _run_command([exe]) != 0:
        eprint(T('rel.flow_recipe_test_consumer_failed') % exe)
        return False
    print(T('rel.flow_recipe_test_consumer_ok'))
    return True


def _conan_skia_paths(arch):
    """Skia 源码根与变体目录：环境变量优先，否则用仓库同级的 ../skia。

    变体名按约定探测（llvm/gcc + 架构 + release），命中已构建的目录才返回，
    这样本机不需要导出任何环境变量也能自动找到依赖；找不到返回 (None, None)。
    """
    root = (os.environ.get('NIM_DUILIB_SKIA_ROOT') or '').strip()
    if not root:
        root = os.path.join(os.path.dirname(REPO_ROOT), 'skia')
    variant = (os.environ.get('NIM_DUILIB_SKIA_VARIANT') or '').strip()
    if not variant:
        for name in ('llvm.%s.release' % arch, 'gcc.%s.release' % arch):
            if os.path.isdir(os.path.join(root, 'out', name)):
                variant = name
                break
    if not variant or not os.path.isdir(os.path.join(root, 'out', variant)):
        return None, None
    return os.path.abspath(root), variant


def _vswhere_msvc_env():
    """取 MSVC 环境变量：PATH 里已有 cl 时返回空字典，否则问 vswhere。

    Visual Studio 的安装位置取自 vswhere 的输出、再调它自带的 vcvars64.bat 取
    完整环境，因此不写死任何绝对路径；两者都拿不到时返回 None（调用方跳过）。
    """
    if shutil.which('cl'):
        return {}
    # Windows 上 os.environ 的键是大写，取标准安装目录时按大写名读
    for base in (os.environ.get('PROGRAMFILES(X86)'),
                 os.environ.get('PROGRAMFILES')):
        if not base:
            continue
        vswhere = os.path.join(base, 'Microsoft Visual Studio', 'Installer',
                               'vswhere.exe')
        if not os.path.isfile(vswhere):
            continue
        try:
            proc = subprocess.run(
                [vswhere, '-latest', '-products', '*',
                 '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64',
                 '-property', 'installationPath'],
                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                encoding='utf-8', errors='replace')
        except OSError:
            continue
        installs = [line.strip() for line in (proc.stdout or '').splitlines()
                    if line.strip()]
        if not installs:
            continue
        vcvars = os.path.join(installs[0], 'VC', 'Auxiliary', 'Build',
                              'vcvars64.bat')
        if not os.path.isfile(vcvars):
            continue
        try:
            proc = subprocess.run('cmd /c ""%s" && set"' % vcvars,
                                  stdout=subprocess.PIPE,
                                  stderr=subprocess.DEVNULL,
                                  encoding='utf-8', errors='replace')
        except OSError:
            continue
        env = {}
        for line in (proc.stdout or '').splitlines():
            key, sep, value = line.partition('=')
            # set 输出的键大小写不固定（典型是 Path=），统一转大写再比对
            if sep and key and not key.startswith('='):
                env[key.upper()] = value
        if env.get('PATH') and shutil.which('cl', path=env['PATH']):
            return env
    return None


def _flow_conan_test(version, arch):
    """Conan 侧验证：conan create 会构建配方并运行 test_package。

    Skia 用环境变量或仓库同级的 ../skia 探测（相对路径，不写死），MSVC 环境用
    vswhere + vcvars64.bat 自动构造，因此普通 shell 里也能自动执行；确实凑不齐
    条件时跳过而不是失败，避免没装 Conan 的机器无法发版。
    """
    conan = shutil.which('conan')
    if conan is None:
        print(T('rel.flow_conan_skip_no_conan'))
        return 0
    skia_root, skia_variant = _conan_skia_paths(arch)
    if skia_root is None:
        print(T('rel.flow_conan_skip_no_skia'))
        return 0
    print(T('rel.flow_conan_skia_detected') % (skia_root, skia_variant))
    if shutil.which('ninja') is None:
        print(T('rel.flow_conan_skip_no_ninja'))
        return 0
    msvc_env = _vswhere_msvc_env()
    if msvc_env is None:
        print(T('rel.flow_conan_skip_no_cl'))
        return 0
    if msvc_env:
        print(T('rel.flow_conan_msvc_env'))

    cmd = [conan, 'create', os.path.join(REPO_ROOT, 'packaging', 'conan'),
           '--version=' + version,
           '-s', 'build_type=Release',
           '-s', 'arch=' + CONAN_ARCH.get(arch, 'x86_64')]
    if os.name == 'nt':
        # SDK 包按 /MT 构建（与 Skia 变体 llvm.<arch>.release 同运行库），消费端
        # 必须跟着用 static 运行库；Conan 默认 profile 是 /MD + cppstd=14，直接
        # 继承会在 test_package 链接阶段报 RuntimeLibrary 不匹配（LNK2038）
        cmd += ['-s', 'compiler.runtime=static',
                '-s', 'compiler.cppstd=20']

    # recipe 只从环境变量读 Skia 位置；MSVC 环境按需临时并入，跑完恢复原值
    skia_keys = ('NIM_DUILIB_SKIA_ROOT', 'NIM_DUILIB_SKIA_VARIANT')
    saved = {key: os.environ.get(key)
             for key in skia_keys + tuple(msvc_env)}
    os.environ['NIM_DUILIB_SKIA_ROOT'] = skia_root
    os.environ['NIM_DUILIB_SKIA_VARIANT'] = skia_variant
    os.environ.update(msvc_env)
    try:
        code = _run_step(cmd, False)
    finally:
        for key, value in saved.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value
    if code != 0:
        return _fail_step(T('rel.flow_conan_test'), cmd, code)
    print(T('rel.flow_conan_test_ok'))
    return 0


def _flow_recipe_test(version, arch):
    """配方安装验证：overlay 安装（含端口 test_package）+ 消费端 + Conan。

    ① triplet 跟随 --arch；② 先卸载再装，保证端口真的重建；③ 独立配置并运行
    消费端；④ Conan 环境具备时执行 conan create（含其 test_package）。
    """
    triplet = _recipe_test_triplet(arch)
    vcpkg = _find_vcpkg()
    if vcpkg is None:
        eprint(T('rel.flow_recipe_test_no_vcpkg'))
        return 1

    work_dir = _recipe_test_dir(version)
    install_root = os.path.join(work_dir, 'installed')
    overlay = os.path.join(REPO_ROOT, 'packaging', 'vcpkg', 'ports')
    print(T('rel.flow_recipe_test_triplet') % (triplet, install_root))

    # 先卸载：端口已在安装树里时，install 会直接返回，test_package 不会重跑
    remove_cmd = [vcpkg, 'remove', 'nim-duilib', '--triplet', triplet,
                  '--x-install-root=' + install_root]
    print(T('rel.command') % format_command(remove_cmd))
    _run_command(remove_cmd)  # 未安装时同样返回非 0，不能当失败

    # --no-binarycaching：命中缓存时 vcpkg 只解包、不重建，也就不会跑 test_package
    install_cmd = [vcpkg, 'install', 'nim-duilib',
                   '--overlay-ports=' + overlay,
                   '--triplet', triplet,
                   '--x-install-root=' + install_root,
                   '--no-binarycaching']
    code = _run_step(install_cmd, False)
    if code != 0:
        return _fail_step(T('rel.flow_recipe_test'), install_cmd, code)

    if not _verify_consumer(version, triplet, install_root, vcpkg):
        return 1
    print(T('rel.flow_recipe_test_ok'))
    return _flow_conan_test(version, arch)


def _recipe_plan_lines(version):
    """配方同步的人工执行清单（未给 --yes 或 dry-run 时打印）。"""
    tag_name = 'v' + version
    return [
        T('rel.flow_recipe_plan_sha')
        % (tag_name, os.path.relpath(PORTFILE_PATH, REPO_ROOT)),
        format_command([sys.executable, VCPKG_VERSIONS_SCRIPT, '--update']),
        format_command(['git', 'switch', 'develop']),
        format_command(['git', 'commit', '-a', '-m',
                        RECIPE_COMMIT_PREFIX + tag_name]),
        format_command(['git', 'push', 'origin', 'develop']),
        format_command(['git', 'switch', 'main']),
        format_command(['git', 'merge', '--ff-only', 'develop']),
        format_command(['git', 'push', 'origin', 'main']),
    ]


def _run_quiet(cmd):
    """执行命令但丢弃输出，只返回退出码（用于 --check 这类探测）。"""
    try:
        proc = subprocess.run(cmd, cwd=REPO_ROOT, stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE)
    except OSError:
        return None
    return proc.returncode


def _remote_has_tag(out, tag_name):
    """git ls-remote --tags 的输出里是否真的有这个 tag（避免前缀误判）。"""
    suffix = 'refs/tags/' + tag_name
    for line in out.splitlines():
        parts = line.split()
        if parts and parts[-1] in (suffix, suffix + '^{}'):
            return True
    return False


def _resolve_recipe_sha512(version, tag_name, args):
    """按“本地文件 → --sha512 → 本地缓存 → 断点续传下载”取源码归档 SHA512。"""
    if args.source_archive:
        digest = _sha512_of(args.source_archive)
        # 用户给的文件可能不在仓库盘符上（relpath 会抛 ValueError），按原样打印
        print(T('rel.flow_source_archive_sha')
              % (args.source_archive, digest))
        return digest
    if args.sha512:
        digest = args.sha512.strip().lower()
        if not re.match(r'^[0-9a-f]{128}$', digest):
            eprint(T('rel.flow_recipe_sha512_invalid') % args.sha512)
            return None
        print(T('rel.flow_recipe_sha') % digest)
        return digest

    url = SOURCE_ARCHIVE_URL % tag_name
    archive_name = url.rsplit('/', 1)[-1]
    dest = _source_archive_path(version, archive_name)
    expected_root = SOURCE_ROOT_PREFIX + version
    if not _is_valid_source_archive(dest, expected_root):
        # 只有确实要下载时才访问网络：没有远端 tag 就没有可算的源码归档
        ls_remote = ['ls-remote', '--tags', 'origin', tag_name]
        code, out = _git_read(ls_remote, args.retries, args.retry_delay)
        if code is None or code != 0:
            eprint(T('rel.flow_git_failed')
                   % (format_command(['git'] + ls_remote), code))
            return None
        if not _remote_has_tag(out, tag_name):
            eprint(T('rel.flow_recipe_tag_missing') % tag_name)
            return None
        print(T('rel.flow_recipe_download') % url)

    archive = _download_resumable(url, dest, args.retries, args.retry_delay,
                                  expected_root=expected_root)
    if archive is None:
        return None
    digest = _sha512_of(archive)
    print(T('rel.flow_recipe_sha') % digest)
    return digest


def _update_vcpkg_versions(args):
    """versions/ 已与端口一致时跳过 vcpkg_versions.py --update（幂等）。"""
    code, out = _git_read(['status', '--porcelain', '--untracked-files=no'])
    if code is not None and code == 0:
        changed = []
        for line in out.splitlines():
            if not line.strip():
                continue
            path = _porcelain_path(line).replace('\\', '/')
            if path.startswith(VERSIONS_DIR):
                changed.append(path)
        # 工作区没有改动只说明“上次可能已生成过”，再用只读的 --check 复核一次，
        # 否则第一次发版（versions 本来就干净）会被误判成“已更新”而跳过。
        if not changed:
            check_cmd = [sys.executable, VCPKG_VERSIONS_SCRIPT, '--check']
            if _run_quiet(check_cmd) == 0:
                print(T('rel.flow_recipe_versions_skip') % VERSIONS_DIR)
                return True
    cmd = [sys.executable, VCPKG_VERSIONS_SCRIPT, '--update']
    code = _run_step(cmd, False)
    if code != 0:
        eprint(T('rel.flow_recipe_versions_failed') % code)
        return False
    return True


def _ensure_branch(args, name):
    """切到指定分支；已经在该分支时跳过。"""
    code, out = run_git(['rev-parse', '--abbrev-ref', 'HEAD'])
    if code == 0 and out.strip() == name:
        print(T('rel.flow_git_branch_skip') % name)
        return 0
    return _git_apply(['switch', name], True, args.retries, args.retry_delay)


def _ensure_commit(args, message):
    """工作区无改动时跳过提交（重跑不会产生空提交）。"""
    code, out = _git_read(['status', '--porcelain', '--untracked-files=no'])
    if code is None or code != 0:
        eprint(T('rel.flow_git_status_failed') % out)
        return 1
    dirty = [line for line in out.splitlines()
             if line.strip() and not _is_ignored_path(_porcelain_path(line))]
    if not dirty:
        print(T('rel.flow_git_commit_skip'))
        return 0
    return _git_apply(['commit', '-a', '-m', message], True,
                      args.retries, args.retry_delay)


def _ensure_push(args, branch):
    """本地分支与远端指向同一提交时跳过推送。"""
    ls_remote = ['ls-remote', 'origin', 'refs/heads/%s' % branch]
    code, out = _git_read(ls_remote, args.retries, args.retry_delay)
    local_code, local = run_git(['rev-parse', branch])
    parts = out.split()
    if code == 0 and local_code == 0 and parts and parts[0] == local.strip():
        print(T('rel.flow_git_push_skip') % branch)
        return 0
    return _git_apply(['push', 'origin', branch], True,
                      args.retries, args.retry_delay)


def _ensure_merge(args, branch):
    """HEAD 已包含该分支时跳过合并。"""
    code, _out = run_git(['merge-base', '--is-ancestor', branch, 'HEAD'])
    if code == 0:
        print(T('rel.flow_git_merge_skip') % branch)
        return 0
    return _git_apply(['merge', '--ff-only', branch], True,
                      args.retries, args.retry_delay)


def _flow_recipe(version, args):
    """同步 vcpkg / conan 配方：取 SHA512、改版本、重算基线、提交并合并。

    每一步都是“确保状态”：已完成的部分直接跳过，任何一步失败后修好网络
    重跑同一条命令即可从断点继续。
    """
    tag_name = 'v' + version
    if not args.yes or args.dry_run:
        print(T('rel.flow_recipe_plan') % tag_name)
        for line in _recipe_plan_lines(version):
            print('  ' + line)
        if args.skip_recipe_test:
            print('  ' + T('rel.flow_recipe_test_skipped'))
        else:
            print('  ' + T('rel.flow_plan_recipe_test')
                  % _recipe_test_triplet(args.arch or
                                         pack.detect_platform_tag()[1]))
        if args.dry_run:
            print(T('rel.flow_dry_run'))
        return 0

    digest = _resolve_recipe_sha512(version, tag_name, args)
    if digest is None:
        return 1

    if not _update_portfile(digest):
        return 1
    if not _update_port_manifest(version):
        return 1
    if not _update_conan_recipe(version):
        return 1
    if not _update_vcpkg_versions(args):
        return 1

    commit_message = RECIPE_COMMIT_PREFIX + tag_name
    actions = (
        (_ensure_branch, ('develop',), 'git switch develop'),
        (_ensure_commit, (commit_message,),
         'git commit -a -m "%s"' % commit_message),
        (_ensure_push, ('develop',), 'git push origin develop'),
        (_ensure_branch, ('main',), 'git switch main'),
        (_ensure_merge, ('develop',), 'git merge --ff-only develop'),
        (_ensure_push, ('main',), 'git push origin main'),
    )
    for step, step_args, manual in actions:
        if step(args, *step_args) != 0:
            _flow_resume_hint(manual)
            _flow_restore_main()
            return 1

    if args.skip_recipe_test:
        print(T('rel.flow_recipe_test_skipped'))
        return 0
    return _flow_recipe_test(version, args.arch or pack.detect_platform_tag()[1])


def _flow_tag(version, args, apply):
    """打 tag 并推送：本地已有且指向当前提交、远端已有时逐项跳过。"""
    tag_name = 'v' + version
    create_cmd = ['tag', '-a', tag_name, '-m', 'release %s' % version]
    push_cmd = ['push', 'origin', tag_name]
    manual = '%s && %s' % (format_command(['git'] + create_cmd),
                           format_command(['git'] + push_cmd))
    if not apply:
        _git_apply(create_cmd, False)
        _git_apply(push_cmd, False)
        return 0

    code, tag_hash = run_git(['rev-list', '-n1', tag_name])
    tag_hash = tag_hash.strip() if code == 0 else ''
    created = False
    if not tag_hash:
        # 本地没有 tag：先看远端是否已有（上次推过但本地没取回）。此时不能直接
        # 新建本地 tag —— 若远端 tag 指向别的提交，新建会让本地与远端静默不一致。
        ls_remote = ['ls-remote', '--tags', 'origin', tag_name]
        code, out = _git_read(ls_remote, args.retries, args.retry_delay)
        if code is None or code != 0:
            eprint(T('rel.flow_git_failed')
                   % (format_command(['git'] + ls_remote), code))
            _flow_resume_hint(manual)
            return 1
        if _remote_has_tag(out, tag_name):
            print(T('rel.flow_tag_fetch_remote') % tag_name)
            fetch_cmd = ['fetch', 'origin', 'tag', tag_name]
            code, out = _git_read(fetch_cmd, args.retries, args.retry_delay)
            if code is None or code != 0:
                eprint(T('rel.flow_git_failed')
                       % (format_command(['git'] + fetch_cmd), code))
                _flow_resume_hint(manual)
                return 1
            code, tag_hash = run_git(['rev-list', '-n1', tag_name])
            tag_hash = tag_hash.strip() if code == 0 else ''
        if not tag_hash:
            if _git_apply(create_cmd, True, args.retries, args.retry_delay) != 0:
                _flow_resume_hint(manual)
                return 1
            created = True

    # 到这里本地 tag 一定存在（原有、刚取回或刚创建）：与 HEAD 比较决定是否需要推送
    if created:
        print(T('rel.flow_tag_created') % tag_name)
    else:
        head_code, head = run_git(['rev-parse', 'HEAD'])
        head = head.strip() if head_code == 0 else ''
        if head_code != 0 or not head:
            eprint(T('rel.flow_rev_parse_failed') % (tag_hash[:12], head))
            return 1
        if tag_hash == head:
            print(T('rel.flow_tag_skip_create') % tag_name)
        elif _tag_allows_resume(tag_name):
            # 上次已完成第 7 步：main 比 tag 多出配方提交，tag 属于“已打过”
            print(T('rel.flow_tag_resume_create') % tag_name)
        else:
            # 不自动删 tag：可能已经发布出去，必须由维护者确认
            eprint(T('rel.flow_tag_other_commit')
                   % (tag_name, tag_hash[:12], head[:12]))
            eprint(T('rel.flow_tag_recreate_hint') % tag_name)
            _flow_resume_hint(manual)
            return 1

    ls_remote = ['ls-remote', '--tags', 'origin', tag_name]
    code, out = _git_read(ls_remote, args.retries, args.retry_delay)
    if code is None or code != 0:
        eprint(T('rel.flow_git_failed')
               % (format_command(['git'] + ls_remote), code))
        _flow_resume_hint(manual)
        return 1
    if _remote_has_tag(out, tag_name):
        print(T('rel.flow_tag_push_skip') % tag_name)
        return 0
    if _git_apply(push_cmd, True, args.retries, args.retry_delay) != 0:
        _flow_resume_hint(manual)
        return 1
    return 0


def cmd_flow(args):
    version = pack.read_version()
    if version is None:
        return 1

    # 本地源码归档与 SHA512 二选一；本地文件先体检，避免到第 7 步才失败
    if args.source_archive and args.sha512:
        eprint(T('rel.flow_source_archive_conflict'))
        return 1
    if args.source_archive:
        if not os.path.isfile(args.source_archive):
            eprint(T('rel.flow_source_archive_missing')
                   % args.source_archive)
            return 1
        if not _is_valid_source_archive(args.source_archive):
            eprint(T('rel.flow_source_archive_invalid')
                   % args.source_archive)
            return 1

    # 本子命令把 Windows 的发版主线串起来，其它平台仍按发布清单手工执行
    sys_tag, host_arch = pack.detect_platform_tag()
    if sys_tag != 'win':
        eprint(T('rel.flow_windows_only') % sys_tag)
        return 1

    arch_tag = args.arch or host_arch
    out_dir = os.path.join(DIST_DIR, version)
    apply_git = args.yes and not args.dry_run

    print(T('rel.version') % version)
    print(T('rel.platform') % (sys_tag, arch_tag))
    print(T('rel.config') % 'Release')
    print(T('rel.output_dir') % os.path.relpath(out_dir, REPO_ROOT))
    if args.dry_run:
        print(T('rel.flow_dry_run_banner'))

    # 0. 前置校验：分支、同步状态与四项 check 校验
    _flow_stage(0, T('rel.flow_stage_check'))
    if not _flow_precheck(version, args):
        return 1

    # 1. 构建
    _flow_stage(1, T('rel.flow_stage_build'))
    if args.skip_build:
        print(T('rel.flow_build_skipped'))
    else:
        build_cmd = [sys.executable, BUILD_SCRIPT, 'build',
                     '--config', 'Release', '--arch', arch_tag,
                     '--lang', MESSAGES.language]
        code = _run_step(build_cmd, args.dry_run)
        if code != 0:
            return _fail_step(T('rel.flow_stage_build'), build_cmd, code)

    # 2. 打包：只出 SDK 包与体验包两个变体
    _flow_stage(2, T('rel.flow_stage_pack'))
    archives = _flow_pack(version, sys_tag, arch_tag, out_dir, args)
    if archives is None:
        return 1

    # 3. 产物校验
    _flow_stage(3, T('rel.flow_stage_verify'))
    if not _flow_verify(archives, args.scenarios, args.dry_run):
        return 1

    # 4. 转为 7z（固实压缩，发布资产；转换成功后删除 zip）
    _flow_stage(4, T('rel.flow_stage_7z'))
    if args.skip_7z:
        print(T('rel.flow_7z_skipped'))
        published = archives
    else:
        published = _flow_7z(archives, args.dry_run)
        if published is None:
            return 1

    # 5. 生成发布说明（复用 finalize：SHA256SUMS.txt + 中英 RELEASE-NOTES）
    #    只统计本次实际发布的归档：--skip-7z 时目录里遗留的旧 7z 不参与
    _flow_stage(5, T('rel.flow_stage_notes'))
    finalize_cmd = ['python3', 'build/release.py', 'finalize']
    print(T('rel.command') % format_command(finalize_cmd))
    if args.dry_run:
        print(T('rel.flow_dry_run'))
    else:
        code = _finalize(version, published)
        if code != 0:
            return _fail_step(T('rel.flow_stage_notes'), finalize_cmd, code)

    # 6. 打 tag（写 git 需要 --yes；已存在且指向当前提交、远端已有都跳过）
    _flow_stage(6, T('rel.flow_stage_tag'))
    if not args.yes:
        print(T('rel.flow_needs_yes'))
    if _flow_tag(version, args, apply_git) != 0:
        return 1

    # 7. 同步包管理器配方（需 --yes，且第 6 步的 tag 已在远端）
    _flow_stage(7, T('rel.flow_stage_recipe'))
    if _flow_recipe(version, args) != 0:
        return 1

    print('')
    print(T('rel.flow_done') % version)
    print(T('rel.flow_next_publish') % os.path.relpath(out_dir, REPO_ROOT))
    print(T('rel.flow_next_clean'))
    return 0


# --------------------------------------------------------------------------
# 命令行
# --------------------------------------------------------------------------

def _parse_config(value):
    norm = value.strip().lower()
    if norm == 'release':
        return 'Release'
    if norm == 'debug':
        return 'Debug'
    raise argparse.ArgumentTypeError(T('rel.config_invalid') % value)


def _add_lang_option(parser, suppress_default=False):
    """--lang 同时挂在主命令与子命令上，写在子命令之后也能生效。"""
    parser.add_argument('--lang', choices=('auto', 'zh_CN', 'en'),
                        default=argparse.SUPPRESS if suppress_default else 'auto',
                        help=T('rel.help_lang'))


def build_parser():
    parser = argparse.ArgumentParser(
        description=T('rel.help_description'),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    _add_lang_option(parser)
    sub = parser.add_subparsers(dest='command')
    sub.required = True

    check = sub.add_parser('check', help=T('rel.help_check'))
    _add_lang_option(check, suppress_default=True)
    check.set_defaults(func=cmd_check)

    package = sub.add_parser('package', help=T('rel.help_package'))
    _add_lang_option(package, suppress_default=True)
    package.add_argument('--config', type=_parse_config, default='Release',
                         metavar='{Release,Debug}', help=T('rel.help_config'))
    package.add_argument('--arch', choices=('x64', 'x86', 'arm64'), default=None,
                         help=T('rel.help_arch'))
    package.add_argument('--with-sdl', action='store_true',
                         help=T('rel.help_with_sdl'))
    package.add_argument('--with-cef', action='store_true',
                         help=T('rel.help_with_cef'))
    package.add_argument('--cef-version', choices=('latest', '109'),
                         default='latest',
                         help=T('rel.help_cef_version'))
    package.add_argument('--with-examples', action='store_true',
                         help=T('rel.help_with_examples'))
    package.add_argument('--msvc-runtime', choices=('auto', 'mt', 'md'),
                         default='auto',
                         help=T('rel.help_msvc_runtime'))
    package.add_argument('--mingw-variant', choices=('auto', 'gcc', 'llvm'),
                         default='auto',
                         help=T('rel.help_mingw_variant'))
    package.add_argument('--format', choices=('zip', 'tgz', 'tarbz2'),
                         default=None, help=T('rel.help_format'))
    package.add_argument('--dry-run', action='store_true',
                         help=T('rel.help_dry_run'))
    package.set_defaults(func=cmd_package)

    finalize = sub.add_parser('finalize', help=T('rel.help_verify'))
    _add_lang_option(finalize, suppress_default=True)
    finalize.set_defaults(func=cmd_finalize)

    flow = sub.add_parser('flow', help=T('rel.help_flow'))
    _add_lang_option(flow, suppress_default=True)
    flow.add_argument('--yes', action='store_true',
                      help=T('rel.help_flow_yes'))
    flow.add_argument('--dry-run', action='store_true',
                      help=T('rel.help_flow_dry_run'))
    flow.add_argument('--skip-build', action='store_true',
                      help=T('rel.help_skip_build'))
    flow.add_argument('--skip-7z', action='store_true',
                      help=T('rel.help_skip_7z'))
    flow.add_argument('--arch', choices=('x64', 'x86', 'arm64'), default=None,
                      help=T('rel.help_arch'))
    flow.add_argument('--scenarios', default='all',
                      metavar='all|P01,...',
                      help=T('rel.help_scenarios'))
    flow.add_argument('--skip-recipe-test', action='store_true',
                      help=T('rel.help_skip_recipe_test'))
    flow.add_argument('--sha512', default=None,
                      help=T('rel.help_sha512'))
    flow.add_argument('--source-archive', default=None, metavar='PATH',
                      help=T('rel.help_source_archive'))
    flow.add_argument('--retries', type=int, default=DEFAULT_RETRIES,
                      metavar='N', help=T('rel.help_retries'))
    flow.add_argument('--retry-delay', type=int,
                      default=DEFAULT_RETRY_DELAY, metavar='SEC',
                      help=T('rel.help_retry_delay'))
    flow.set_defaults(func=cmd_flow)

    clean = sub.add_parser('clean', help=T('rel.help_clean'))
    _add_lang_option(clean, suppress_default=True)
    clean.add_argument('--list', action='store_true',
                       help=T('rel.help_list'))
    clean.add_argument('--version', default=None,
                       help=T('rel.help_version'))
    clean.add_argument('--yes', action='store_true',
                       help=T('rel.help_yes'))
    clean.set_defaults(func=cmd_clean)

    return parser


def main(argv=None):
    # Console language must be ready before build_parser(): --help is output too.
    global MESSAGES
    argv = sys.argv[1:] if argv is None else list(argv)
    MESSAGES = make_messages(_requested_lang(argv))
    # 进程内复用的 pack.py 函数（verify_package 等）用的是 pack 模块自己的
    # MESSAGES，这里同步一次，否则 --lang 只影响本脚本的文案。
    pack.MESSAGES = MESSAGES
    set_console_utf8()

    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except KeyboardInterrupt:
        eprint(T('rel.interrupted'))
        return 2
    except Exception as exc:  # noqa: BLE001 - 顶层兜底，给出可读错误
        eprint('[ERROR] %s' % exc)
        return 2


if __name__ == '__main__':
    sys.exit(main())
