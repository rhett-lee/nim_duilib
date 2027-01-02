#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""维护 vcpkg versions 基线（nim-duilib）。

本仓库把 vcpkg 端口放在 `packaging/vcpkg/` 下，目录布局与 vcpkg 主仓库一一对应：

    packaging/vcpkg/ports/nim-duilib/            -> ports/nim-duilib/
    packaging/vcpkg/versions/n-/nim-duilib.json  -> versions/n-/nim-duilib.json
    packaging/vcpkg/versions/baseline.json       -> versions/baseline.json

vcpkg 从 `versions/n-/nim-duilib.json` 里记录的 `git-tree` 直接读 git 对象库
取端口文件，因此该值必须与端口目录的实际内容完全一致（`git-tree` 是内容哈希，
与目录在仓库中的位置无关，所以在这里算好、提交到主仓库后仍然有效）。
本脚本负责计算并写入这两个文件。

用法::

    python build/vcpkg_versions.py --check     # 只校验，不写文件
    python build/vcpkg_versions.py --update    # 生成/更新 versions 与 baseline
    python build/vcpkg_versions.py --update --force   # 同版本内容变更时强制覆盖

注意：
- 同一版本的内容发生变化时，vcpkg 要求递增 `port-version`（而不是覆盖
  git-tree），`--update` 默认会拒绝这种覆盖并给出提示。
- 本地消费仍用 `--overlay-ports`（不看 versions）；要验证 registry 模式，需把
  `ports/nim-duilib` 与 `versions/` 镜像到一个 git 仓库根，详见
  `docs/misc/Package-Manager-Recipes.md` 的“registry 基线”一节。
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

ROOT = Path(__file__).resolve().parent.parent
REGISTRY = ROOT / 'packaging' / 'vcpkg'
PORT_NAME = 'nim-duilib'
PORT_DIR = REGISTRY / 'ports' / PORT_NAME
VERSIONS_FILE = REGISTRY / 'versions' / 'n-' / (PORT_NAME + '.json')
BASELINE_FILE = REGISTRY / 'versions' / 'baseline.json'

# vcpkg 允许的版本字段，按优先级探测
VERSION_FIELDS = ('version-string', 'version', 'version-semver', 'version-date')


def _fail(message: str) -> None:
    print(f'[ERROR] {message}', file=sys.stderr)
    raise SystemExit(1)


def _git(args, env=None) -> str:
    if shutil.which('git') is None:
        _fail('未找到 git，无法计算端口目录的树哈希')
    command = ['git'] + list(args)
    proc = subprocess.run(command, cwd=str(ROOT), env=env,
                          capture_output=True, text=True)
    if proc.returncode != 0:
        _fail('命令执行失败：{}\n{}'.format(' '.join(command), proc.stderr.strip()))
    return proc.stdout.strip()


def port_manifest() -> dict:
    path = PORT_DIR / 'vcpkg.json'
    if not path.is_file():
        _fail(f'找不到端口清单：{path}')
    return json.loads(path.read_text(encoding='utf-8'))


def version_info(manifest: dict):
    """返回 (版本字段名, 版本字符串)。"""
    for field in VERSION_FIELDS:
        if field in manifest and str(manifest[field]).strip() != '':
            return field, str(manifest[field]).strip()
    _fail('vcpkg.json 缺少版本字段（{}）'.format(' / '.join(VERSION_FIELDS)))


def port_version(manifest: dict) -> int:
    return int(manifest.get('port-version', 0))


def port_tree() -> str:
    """计算 ports/nim-duilib 的 git tree 哈希。

    用临时 index 把该目录加入后 write-tree，不触碰真实暂存区；结果与“提交该
    目录内容后的子树哈希”相同，因此可以在提交前写入 versions 文件。
    `.gitignore` 中的文件（如本地旁路 skia-path.txt）不会被计入。
    """
    fd, index_path = tempfile.mkstemp(prefix='vcpkg_index_')
    os.close(fd)
    os.unlink(index_path)
    env = os.environ.copy()
    env['GIT_INDEX_FILE'] = index_path
    rel = PORT_DIR.relative_to(ROOT).as_posix()
    try:
        _git(['add', '-A', '--', rel], env=env)
        return _git(['write-tree', '--prefix=' + rel], env=env)
    finally:
        for path in (index_path, index_path + '.lock'):
            try:
                os.unlink(path)
            except OSError:
                pass


def _load(path: Path, default: dict) -> dict:
    if not path.is_file():
        return default
    return json.loads(path.read_text(encoding='utf-8'))


def _dump(path: Path, data: dict) -> None:
    # vcpkg 主仓库统一 2 空格缩进、LF 换行
    text = json.dumps(data, indent=2, ensure_ascii=False) + '\n'
    payload = text.encode('utf-8')
    if path.is_file():
        # 内容等价就不重写：Windows 上 core.autocrlf=true 时检出的是 CRLF，
        # 无条件覆盖会把换行改成 LF，使“再跑一次 --update 就改动文件”
        # （CI 的 windows-latest 会因此判失败）。
        if path.read_bytes().replace(b'\r\n', b'\n') == payload:
            return
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as fp:
        fp.write(text)


def _find_entry(entries, field: str, version: str, revision: int):
    """按（版本, port-version）定位条目。

    vcpkg 的版本文件允许同一版本存在多个 port-version（内容修订但版本号不变），
    因此不能只按版本字符串匹配，否则递增 port-version 后仍会命中旧条目。
    """
    for entry in entries:
        if str(entry.get(field, '')).strip() != version:
            continue
        if int(entry.get('port-version', 0)) != revision:
            continue
        return entry
    return None


def cmd_update(force: bool) -> int:
    manifest = port_manifest()
    field, version = version_info(manifest)
    revision = port_version(manifest)
    tree = port_tree()

    data = _load(VERSIONS_FILE, {'versions': []})
    entries = data.setdefault('versions', [])
    entry = _find_entry(entries, field, version, revision)
    if entry is None:
        new_entry = {field: version, 'git-tree': tree}
        if revision:
            new_entry['port-version'] = revision
        entries.append(new_entry)
    elif entry.get('git-tree') != tree:
        if not force:
            _fail('版本 {}（port-version {}）的端口内容已变化（git-tree {} -> {}）。\n'
                  '  vcpkg 要求内容变更时递增 vcpkg.json 的 port-version，'
                  '而不是覆盖已有版本；确认要覆盖请加 --force。'
                  .format(version, revision, entry.get('git-tree'), tree))
        entry['git-tree'] = tree
    _dump(VERSIONS_FILE, data)

    baseline = _load(BASELINE_FILE, {'default': {}})
    default = baseline.setdefault('default', {})
    default[PORT_NAME] = {'baseline': version, 'port-version': revision}
    _dump(BASELINE_FILE, baseline)

    print(f'[OK] {PORT_NAME} {version}（port-version {revision}）')
    print(f'     git-tree: {tree}')
    print(f'     {VERSIONS_FILE.relative_to(ROOT).as_posix()}')
    print(f'     {BASELINE_FILE.relative_to(ROOT).as_posix()}')
    return 0


def cmd_check() -> int:
    manifest = port_manifest()
    field, version = version_info(manifest)
    revision = port_version(manifest)
    tree = port_tree()
    problems = []

    if not VERSIONS_FILE.is_file():
        problems.append(f'缺少 {VERSIONS_FILE.relative_to(ROOT).as_posix()}')
    else:
        entries = _load(VERSIONS_FILE, {}).get('versions', [])
        entry = _find_entry(entries, field, version, revision)
        if entry is None:
            problems.append('版本文件中没有 {}（port-version {}）的条目'
                            .format(version, revision))
        elif entry.get('git-tree') != tree:
            problems.append('git-tree 与端口内容不一致：文件 {}，实际 {}'
                            .format(entry.get('git-tree'), tree))

    if not BASELINE_FILE.is_file():
        problems.append(f'缺少 {BASELINE_FILE.relative_to(ROOT).as_posix()}')
    else:
        entry = _load(BASELINE_FILE, {}).get('default', {}).get(PORT_NAME)
        if entry is None:
            problems.append(f'baseline.json 中没有 {PORT_NAME}')
        else:
            if str(entry.get('baseline')) != version:
                problems.append('baseline 版本不一致：文件 {}，实际 {}'
                                .format(entry.get('baseline'), version))
            if int(entry.get('port-version', 0)) != revision:
                problems.append('baseline 的 port-version 不一致：文件 {}，实际 {}'
                                .format(entry.get('port-version'), revision))

    if problems:
        for problem in problems:
            print(f'[ERROR] {problem}', file=sys.stderr)
        print('  请运行 python build/vcpkg_versions.py --update 重新生成。',
              file=sys.stderr)
        return 1
    print(f'[OK] versions 基线一致：{PORT_NAME} {version}（git-tree {tree}）')
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description='维护 packaging/vcpkg 这个 git registry 的 versions 基线')
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument('--check', action='store_true',
                        help='校验 versions/ 与 ports/ 是否一致')
    action.add_argument('--update', action='store_true',
                        help='生成或更新 versions/ 与 baseline.json')
    parser.add_argument('--force', action='store_true',
                        help='同版本内容变化时强制覆盖 git-tree（不推荐）')
    args = parser.parse_args(argv)
    if args.update:
        return cmd_update(args.force)
    return cmd_check()


if __name__ == '__main__':
    sys.exit(main())
