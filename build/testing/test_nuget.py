# -*- coding: utf-8 -*-
"""packaging/nuget/make_nuget.py 的单元测试。

不依赖 nuget.exe：脚本自己按 NuGet 包格式（OPC zip）写 .nupkg，
这里直接校验生成物的目录结构与 nuspec 内容。
"""

import os
import sys
import tempfile
import unittest
import zipfile

BUILD_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO_ROOT = os.path.dirname(BUILD_DIR)
NUGET_DIR = os.path.join(REPO_ROOT, 'packaging', 'nuget')
if NUGET_DIR not in sys.path:
    sys.path.insert(0, NUGET_DIR)

import make_nuget  # noqa: E402 - 需要先把脚本目录加入 sys.path

VERSION = '1.0.2026.1230'
SDK_DIR_NAME = 'nim_duilib-%s-win-x64' % VERSION


class NuGetPackagingTests(unittest.TestCase):
    """NuGet 打包脚本的核心行为。"""

    def setUp(self):
        self.temp_dir = tempfile.mkdtemp(prefix='nuget_test_')
        self.sdk_root = os.path.join(self.temp_dir, SDK_DIR_NAME)
        os.makedirs(os.path.join(self.sdk_root, 'msvc', 'manifest'))
        os.makedirs(os.path.join(self.sdk_root, 'include', 'duilib'))
        os.makedirs(os.path.join(self.sdk_root, 'lib'))
        for rel in ('msvc/nim_duilib.targets', 'msvc/nim_duilib.props',
                    'msvc/nim_duilib.sdk.props', 'msvc/manifest/duilib.x64.manifest',
                    'include/duilib/duilib.h', 'lib/duilib.lib'):
            path = os.path.join(self.sdk_root, rel.replace('/', os.sep))
            with open(path, 'w', encoding='utf-8') as f:
                f.write('<Project />' if rel.startswith('msvc/')
                        else 'x')
        with open(os.path.join(self.sdk_root, 'VERSION'), 'w',
                  encoding='utf-8') as f:
            f.write(VERSION + '\n')

    def tearDown(self):
        make_nuget.shutil.rmtree(self.temp_dir, ignore_errors=True)

    def test_pack_directory_creates_native_layout(self):
        """打目录：生成 build/native 布局 + 入口 targets + nuspec。"""
        out_dir = os.path.join(self.temp_dir, 'out')
        nupkg = make_nuget.pack_nuget(self.sdk_root, out_dir=out_dir)
        self.assertTrue(os.path.isfile(nupkg))
        self.assertEqual(os.path.basename(nupkg),
                         'nim_duilib.win-x64.%s.nupkg' % VERSION)

        with zipfile.ZipFile(nupkg) as zf:
            names = set(zf.namelist())
            self.assertIn('[Content_Types].xml', names)
            self.assertIn('_rels/.rels', names)
            self.assertIn('nim_duilib.win-x64.nuspec', names)
            self.assertIn('build/native/nim_duilib.win-x64.targets', names)
            self.assertIn('build/native/msvc/nim_duilib.targets', names)
            self.assertIn('build/native/include/duilib/duilib.h', names)
            self.assertIn('build/native/lib/duilib.lib', names)

            nuspec = zf.read('nim_duilib.win-x64.nuspec').decode('utf-8')
            self.assertIn('<id>nim_duilib.win-x64</id>', nuspec)
            self.assertIn('<version>%s</version>' % VERSION, nuspec)
            self.assertIn('MIT', nuspec)

            wrapper = zf.read(
                'build/native/nim_duilib.win-x64.targets').decode('utf-8')
            self.assertIn('msvc/nim_duilib.targets', wrapper)

    def test_package_id_from_package_name(self):
        """包 ID 按包名推导，Debug/DLL 变体带后缀。"""
        cases = {
            'nim_duilib-%s-win-x64' % VERSION: 'nim_duilib.win-x64',
            'nim_duilib-%s-win-x64-debug' % VERSION: 'nim_duilib.win-x64.debug',
            'nim_duilib-%s-win-x64-dll' % VERSION: 'nim_duilib.win-x64.dll',
            'nim_duilib-%s-win-arm64' % VERSION: 'nim_duilib.win-arm64',
            'something_else': 'nim_duilib',
        }
        for name, expected in cases.items():
            self.assertEqual(make_nuget.default_package_id(name), expected, name)

    def test_rejects_package_without_msvc_sheets(self):
        """缺 msvc/ 属性表的包（MinGW 或非 Windows）直接拒绝。"""
        os.remove(os.path.join(self.sdk_root, 'msvc', 'nim_duilib.props'))
        with self.assertRaises(make_nuget.PackError) as ctx:
            make_nuget.pack_nuget(self.sdk_root,
                                  out_dir=os.path.join(self.temp_dir, 'out'))
        self.assertIn('MSVC', str(ctx.exception))

    def test_rejects_cef_package(self):
        """CEF 包不生成 NuGet 包，提示改用 SDK -cef 包。"""
        with open(os.path.join(self.sdk_root, 'lib', 'libcef.lib'), 'w',
                  encoding='utf-8') as f:
            f.write('x')
        with self.assertRaises(make_nuget.PackError) as ctx:
            make_nuget.pack_nuget(self.sdk_root,
                                  out_dir=os.path.join(self.temp_dir, 'out'))
        self.assertIn('CEF', str(ctx.exception))
        self.assertIn('-cef', str(ctx.exception))

    def test_pack_zip_input(self):
        """压缩包输入：解压后按同一布局打包。"""
        zip_path = os.path.join(self.temp_dir, SDK_DIR_NAME + '.zip')
        with zipfile.ZipFile(zip_path, 'w') as zf:
            for dirpath, _dirnames, filenames in os.walk(self.sdk_root):
                for name in filenames:
                    full = os.path.join(dirpath, name)
                    rel = os.path.join(SDK_DIR_NAME,
                                       os.path.relpath(full, self.sdk_root))
                    zf.write(full, rel.replace(os.sep, '/'))
        nupkg = make_nuget.pack_nuget(zip_path,
                                      out_dir=os.path.join(self.temp_dir, 'out'))
        self.assertTrue(os.path.isfile(nupkg))
        with zipfile.ZipFile(nupkg) as zf:
            self.assertIn('build/native/msvc/nim_duilib.targets', zf.namelist())

    def test_dry_run_writes_nothing(self):
        """--dry-run 只打印计划。"""
        out_dir = os.path.join(self.temp_dir, 'out')
        result = make_nuget.pack_nuget(self.sdk_root, out_dir=out_dir,
                                       dry_run=True)
        self.assertIsNone(result)
        self.assertFalse(os.path.isdir(out_dir))

    def test_cli_returns_error_for_missing_input(self):
        """命令行：输入不存在时返回 1，并给出中文提示。"""
        self.assertEqual(make_nuget.main([os.path.join(self.temp_dir, 'nope')]), 1)


if __name__ == '__main__':
    unittest.main()
