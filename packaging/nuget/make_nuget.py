# -*- coding: utf-8 -*-
"""把 nim_duilib 的 Windows/MSVC SDK 包打成 NuGet 包（.nupkg）。

输入是 build/pack.py 产出的 SDK 包（目录、.zip 或 .7z），输出是一个
`build/native/` 布局的 NuGet 包：SDK 目录树原样放进去，另加一个
`build/native/<包 ID>.targets` 包装文件，VS 的 PackageReference 会自动导入它，
从而复用 SDK 自带的 property sheet（include/lib/manifest/运行库/复制 DLL）。

只支持 Windows + MSVC 的 SDK 包：NuGet 的自动导入只对 MSBuild 工程生效，
MinGW 包（.a/.dll.a）没有对应的接入方式。不支持 -cef 包（直接报错）：
CEF 运行时位于 bin/libcef_win*/<架构>/ 子目录，接入层无法自动部署。

用法：
    python3 packaging/nuget/make_nuget.py dist/1.0.2026.1230/nim_duilib-1.0.2026.1230-win-x64
    python3 packaging/nuget/make_nuget.py dist/1.0.2026.1230/nim_duilib-1.0.2026.1230-win-x64.7z
    python3 packaging/nuget/make_nuget.py <包> --out dist/1.0.2026.1230 --id nim_duilib.win-x64
    python3 packaging/nuget/make_nuget.py <包> --dry-run

退出码：0 成功；1 输入不合法或打包失败。
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(SCRIPT_DIR))

# 包里必须存在的接入文件（缺任何一个都说明不是 MSVC SDK 包）
REQUIRED_FILES = (
    'msvc/nim_duilib.targets',
    'msvc/nim_duilib.props',
    'msvc/nim_duilib.sdk.props',
    'include/duilib/duilib.h',
)
# 包内根目录的版本文件
VERSION_FILE = 'VERSION'
# NuGet 包内的固定前缀：C++ 工程通过 PackageReference 会导入
# build/native/<包 ID>.targets
NATIVE_PREFIX = 'build/native/'
# 包装文件里的 Import 路径（相对 NuGet 包内的 build/native/）
WRAPPER_TARGET = '''<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
    <!--
        nim_duilib NuGet 包入口（由 packaging/nuget/make_nuget.py 生成）

        C++ 工程使用 PackageReference 引用本包时，NuGet 会自动导入本文件；
        它转手导入 SDK 自带的 property sheet，接入方式与解压 SDK 包完全一致。
        关闭某项行为时，在下述 Import 之前设置对应属性即可：
            NimDuilibCopyRuntime        0=不复制 bin/*.dll（默认 1）
            NimDuilibCopyResources      1=复制 bin/resources/ 到 $(OutDir)resources
            NimDuilibSkipValidation     1=跳过架构/配置/依赖校验
    -->
    <Import Project="$(MSBuildThisFileDirectory)msvc/nim_duilib.targets" />
</Project>
'''
# 7z 可执行文件的常见安装位置（与 build/release.py 一致）
SEVEN_ZIP_CANDIDATES = (
    os.path.join(os.environ.get('ProgramFiles', r'C:\Program Files'),
                 '7-Zip', '7z.exe'),
    os.path.join(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)'),
                 '7-Zip', '7z.exe'),
)
_VERSION_RE = re.compile(r'^\d+\.\d+\.\d+(\.\d+)?$')
# SDK 包目录名：nim_duilib-<版本>-win-<架构>[-特性...]
_NAME_RE = re.compile(r'^nim_duilib-(?P<ver>\d+\.\d+\.\d+(?:\.\d+)?)-'
                      r'(?P<rest>win-[a-z0-9]+(?:-[a-z0-9]+)*)$')
_AUTHORS = 'rhett-lee'
_PROJECT_URL = 'https://github.com/rhett-lee/nim_duilib'
_DESCRIPTION = ('nim_duilib：跨平台 C++20 桌面 UI 库（Windows x64 MSVC 包）。'
                ' C++20 cross-platform desktop UI library for Windows (MSVC).')
_TAGS = 'nim_duilib native C++ UI desktop windows skia'


class PackError(Exception):
    """输入不合法或打包失败。"""


def warn(message):
    sys.stderr.write('[ERROR] %s\n' % message)


def info(message):
    sys.stdout.write('%s\n' % message)


def _seven_zip():
    """返回 7z.exe 路径；找不到时返回 None。"""
    for candidate in SEVEN_ZIP_CANDIDATES:
        if os.path.isfile(candidate):
            return candidate
    found = shutil.which('7z')
    return found


def _extract_archive(archive, target_dir):
    """把 .zip / .7z / .tar.gz 解到 target_dir，返回解压后的 SDK 根目录。"""
    lower = archive.lower()
    if lower.endswith('.zip'):
        with zipfile.ZipFile(archive) as zf:
            zf.extractall(target_dir)
    elif lower.endswith('.7z'):
        seven_zip = _seven_zip()
        if not seven_zip:
            raise PackError('未找到 7z.exe：请安装 7-Zip，或先手工解压后传目录')
        proc = subprocess.run([seven_zip, 'x', archive, '-o' + target_dir, '-y'],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if proc.returncode != 0:
            raise PackError('7z 解压失败：%s'
                            % proc.stdout.decode('utf-8', 'replace').strip())
    else:
        raise PackError('不支持的输入：%s（支持目录、.zip、.7z）' % archive)
    return _sdk_root(target_dir)


def _sdk_root(path):
    """在解压目录里定位 SDK 根（压缩包通常带一层顶层目录）。"""
    if os.path.isfile(os.path.join(path, REQUIRED_FILES[0])):
        return path
    entries = [name for name in os.listdir(path)
               if os.path.isdir(os.path.join(path, name))]
    if len(entries) == 1:
        inner = os.path.join(path, entries[0])
        if os.path.isfile(os.path.join(inner, REQUIRED_FILES[0])):
            return inner
    raise PackError('%s 不是 nim_duilib SDK 包根目录（缺少 %s）'
                    % (path, ', '.join(REQUIRED_FILES)))


def read_version(sdk_root):
    """读取 SDK 包内的 VERSION 文件。"""
    path = os.path.join(sdk_root, VERSION_FILE)
    if not os.path.isfile(path):
        raise PackError('SDK 包缺少 %s：%s' % (VERSION_FILE, path))
    with open(path, 'r', encoding='utf-8-sig') as f:
        version = f.read().strip().splitlines()[0].strip()
    if not _VERSION_RE.match(version):
        raise PackError('%s 里的版本号不合法：%r' % (VERSION_FILE, version))
    return version


def default_package_id(source_name):
    """按 SDK 包名推导 NuGet 包 ID。

    nim_duilib-1.0.2026.1230-win-x64        -> nim_duilib.win-x64
    nim_duilib-1.0.2026.1230-win-x64-debug  -> nim_duilib.win-x64.debug
    nim_duilib-1.0.2026.1230-win-x64-dll    -> nim_duilib.win-x64.dll
    """
    match = _NAME_RE.match(source_name)
    if not match:
        return 'nim_duilib'
    tokens = match.group('rest').split('-')
    if len(tokens) < 2 or tokens[0] != 'win':
        return 'nim_duilib'
    package_id = 'nim_duilib.win-%s' % tokens[1]
    if len(tokens) > 2:
        package_id += '.' + '.'.join(tokens[2:])
    return package_id


def _nuspec(package_id, version):
    return '''<?xml version="1.0" encoding="utf-8"?>
<package xmlns="http://schemas.microsoft.com/packaging/2013/05/nuspec.xsd">
  <metadata>
    <id>{id}</id>
    <version>{version}</version>
    <title>nim_duilib {version}</title>
    <authors>{authors}</authors>
    <requireLicenseAcceptance>false</requireLicenseAcceptance>
    <license type="expression">MIT</license>
    <projectUrl>{url}</projectUrl>
    <description>{description}</description>
    <tags>{tags}</tags>
    <repository type="git" url="{url}" />
  </metadata>
</package>
'''.format(id=package_id, version=version, authors=_AUTHORS,
           url=_PROJECT_URL, description=_DESCRIPTION, tags=_TAGS)


_CONTENT_TYPES_HEAD = '''<?xml version="1.0" encoding="utf-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml" />
  <Default Extension="xml" ContentType="application/xml" />
'''
# 已知扩展名的 MIME 类型；其余一律按二进制处理（NuGet 客户端不依赖该声明）
_KNOWN_TYPES = {
    'nuspec': 'application/octet',
    'props': 'application/octet',
    'targets': 'application/octet',
    'h': 'application/octet',
    'hpp': 'application/octet',
    'lib': 'application/octet',
    'dll': 'application/octet',
    'exe': 'application/octet',
    'manifest': 'application/octet',
    'txt': 'text/plain',
    'md': 'text/markdown',
    'cmake': 'text/plain',
    'json': 'application/json',
    'png': 'image/png',
    'ico': 'image/x-icon',
}


def _content_types(extensions):
    """按包内实际出现的扩展名生成 [Content_Types].xml。"""
    lines = [_CONTENT_TYPES_HEAD.rstrip('\n')]
    for ext in sorted(extensions):
        if not ext or ext in ('rels', 'xml'):
            continue
        content_type = _KNOWN_TYPES.get(ext, 'application/octet')
        lines.append('  <Default Extension="%s" ContentType="%s" />'
                     % (ext, content_type))
    lines.append('</Types>')
    return '\n'.join(lines) + '\n'

_RELS = '''<?xml version="1.0" encoding="utf-8"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Type="http://schemas.microsoft.com/packaging/2010/07/manifest"
                Target="/{nuspec}" Id="R1" />
</Relationships>
'''


def _payload_files(sdk_root):
    """遍历 SDK 目录，返回 [(包内相对路径, 磁盘路径)]。"""
    files = []
    for dirpath, _dirnames, filenames in os.walk(sdk_root):
        for name in filenames:
            full = os.path.join(dirpath, name)
            rel = os.path.relpath(full, sdk_root).replace(os.sep, '/')
            files.append((rel, full))
    files.sort()
    return files


def pack_nuget(source, out_dir=None, package_id=None, version=None,
               dry_run=False):
    """把 SDK 包打成 .nupkg，返回生成的文件路径（dry_run 时返回 None）。"""
    source = os.path.abspath(source)
    temp_dir = None
    try:
        if os.path.isdir(source):
            sdk_root = _sdk_root(source)
            source_name = os.path.basename(source.rstrip('\\/'))
        elif os.path.isfile(source):
            temp_dir = tempfile.mkdtemp(prefix='nuget_sdk_')
            sdk_root = _extract_archive(source, temp_dir)
            source_name = os.path.basename(source)
            for suffix in ('.tar.gz', '.zip', '.7z'):
                if source_name.lower().endswith(suffix):
                    source_name = source_name[:-len(suffix)]
                    break
        else:
            raise PackError('输入不存在：%s' % source)

        for rel in REQUIRED_FILES:
            if not os.path.isfile(os.path.join(sdk_root, rel.replace('/', os.sep))):
                raise PackError(
                    'SDK 包缺少 %s，无法打成 NuGet 包（只支持 Windows + MSVC 的包）'
                    % rel)

        # CEF 包不提供 NuGet 包：CEF 运行时在 bin/libcef_win*/<架构>/ 子目录，
        # MSBuild 接入层只复制 bin/*.dll，无法自动部署，需直接使用 SDK -cef 包。
        if ('-cef' in source_name
                or os.path.isfile(os.path.join(sdk_root, 'lib', 'libcef.lib'))
                or os.path.isdir(os.path.join(
                    sdk_root, 'include', 'duilib', 'third_party', 'libcef'))):
            raise PackError(
                'CEF 包不能打成 NuGet 包（CEF 运行时需手工部署），'
                '请使用 SDK 的 -cef 包')

        pkg_version = version or read_version(sdk_root)
        if not _VERSION_RE.match(pkg_version):
            raise PackError('版本号不合法：%r' % pkg_version)
        pkg_id = package_id or default_package_id(source_name)

        payload = _payload_files(sdk_root)
        out_dir = os.path.abspath(out_dir) if out_dir else os.path.dirname(source)
        nupkg_path = os.path.join(out_dir, '%s.%s.nupkg' % (pkg_id, pkg_version))

        info('包 ID   : %s' % pkg_id)
        info('版本    : %s' % pkg_version)
        info('SDK 根  : %s' % sdk_root)
        info('文件数  : %d' % len(payload))
        info('输出    : %s' % nupkg_path)
        if dry_run:
            info('[提示] --dry-run：只打印计划，未生成文件')
            return None

        if not os.path.isdir(out_dir):
            os.makedirs(out_dir)
        nuspec_name = '%s.nuspec' % pkg_id
        extensions = set()
        for rel, _full in payload:
            extensions.add(os.path.splitext(rel)[1].lstrip('.').lower())
        extensions.update(('nuspec', 'targets'))
        with zipfile.ZipFile(nupkg_path, 'w', zipfile.ZIP_DEFLATED) as zf:
            zf.writestr('[Content_Types].xml', _content_types(extensions))
            zf.writestr('_rels/.rels', _RELS.format(nuspec=nuspec_name))
            zf.writestr(nuspec_name, _nuspec(pkg_id, pkg_version))
            zf.writestr(NATIVE_PREFIX + pkg_id + '.targets', WRAPPER_TARGET)
            for rel, full in payload:
                zf.write(full, NATIVE_PREFIX + rel)
        info('[OK] 已生成 NuGet 包：%s（%.1f MB）'
             % (nupkg_path, os.path.getsize(nupkg_path) / (1024.0 * 1024.0)))
        info('     引用方式：PackageReference Include="%s" Version="%s"'
             % (pkg_id, pkg_version))
        return nupkg_path
    finally:
        if temp_dir:
            shutil.rmtree(temp_dir, ignore_errors=True)


def main(argv=None):
    parser = argparse.ArgumentParser(
        description='把 nim_duilib 的 Windows/MSVC SDK 包打成 NuGet 包（.nupkg；不支持 -cef 包）')
    parser.add_argument('source', help='SDK 包目录、.zip 或 .7z')
    parser.add_argument('--out', default=None,
                        help='输出目录（默认与输入同目录）')
    parser.add_argument('--id', default=None,
                        help='NuGet 包 ID（默认按包名推导，如 nim_duilib.win-x64）')
    parser.add_argument('--version', default=None,
                        help='包版本（默认读 SDK 包内的 VERSION 文件）')
    parser.add_argument('--dry-run', action='store_true',
                        help='只打印计划，不生成文件')
    args = parser.parse_args(argv)
    try:
        pack_nuget(args.source, args.out, args.id, args.version, args.dry_run)
    except PackError as exc:
        warn(str(exc))
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
