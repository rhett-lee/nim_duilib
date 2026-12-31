# -*- coding: utf-8 -*-
"""build/release.py 的最小回归测试：包名预判、归档发现与 CHANGELOG 提取。

不依赖已构建产物，可直接运行：

    python3 build/testing/test_release.py

覆盖：DLL 模式预判（包名是否追加 `-dll`）、出包命令的语言转发、
输出目录里的归档筛选、`git status --porcelain` 的路径解析与 `dist/` 忽略规则、
发布说明条目提取、flow 子命令的前置校验与 dry-run 编排，以及 flow 的
“确保状态”语义（tag 状态机、配方幂等、可续传下载、网络操作重试）。
"""
import contextlib
import io
import os
import sys
import tarfile
import tempfile
import unittest
import zipfile
from unittest import mock

TESTING_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TESTING_DIR)
sys.path.insert(0, os.path.dirname(TESTING_DIR))

import release  # noqa: E402

# 固定简体中文：断言基于中文文案，不能随宿主系统语言变化。
release.MESSAGES = release.make_messages('zh_CN')


def _git_reply(code, out, with_stderr=False):
    """构造 run_git 的返回值：网络命令会额外要一份 stderr。"""
    return (code, out, '') if with_stderr else (code, out)


def _win_platform():
    """把宿主平台固定成 Windows。

    flow 只支持 Windows 主机，但编排逻辑本身与平台无关；测试固定成 Windows
    后，CI 的 Linux runner 也能覆盖 flow 的编排，否则一律被“只支持 Windows”
    提前拒绝。
    """
    return mock.patch.object(release.pack, 'detect_platform_tag',
                             return_value=('win', 'x64'))


class _TempDirTest(unittest.TestCase):

    def setUp(self):
        self._temp = tempfile.TemporaryDirectory()
        self.temp_dir = self._temp.name

    def tearDown(self):
        self._temp.cleanup()

    def _touch(self, name, content=b''):
        path = os.path.join(self.temp_dir, name)
        with open(path, 'wb') as handle:
            handle.write(content)
        return path


class ExpectedRuntimeDllTest(_TempDirTest):
    """包名预判必须与 pack.py 的 DLL 收集规则一致（Debug 只认 `_d`）。"""

    def _expect(self, sys_tag, arch_tag, config, files):
        # 每个场景都从空的 bin/ 开始，避免上一组文件残留影响判定。
        for name in os.listdir(self.temp_dir):
            os.remove(os.path.join(self.temp_dir, name))
        for name in files:
            self._touch(name)
        with mock.patch.object(release.pack, 'BIN_DIR', self.temp_dir):
            found = release._expected_runtime_dll(sys_tag, arch_tag, config)
        return os.path.basename(found) if found else None

    def test_non_windows_has_no_dll_mode(self):
        with mock.patch.object(release.pack, 'BIN_DIR', self.temp_dir):
            self._touch('duilib.dll')
            self.assertIsNone(release._expected_runtime_dll('linux', 'x64', 'Release'))
            self.assertIsNone(release._expected_runtime_dll('macos', 'arm64', 'Debug'))

    def test_x64_release_and_debug(self):
        self.assertEqual(self._expect('win', 'x64', 'Release', ['duilib.dll']),
                         'duilib.dll')
        self.assertEqual(self._expect('win', 'x64', 'Debug', ['duilib_d.dll']),
                         'duilib_d.dll')

    def test_config_does_not_fall_back_to_other_config_dll(self):
        # Debug 包只收集 duilib_d.dll；bin/ 里只有 Release 的 duilib.dll 时
        # 包名不能追加 -dll（pack.py 此时也不会收集该 DLL）。
        self.assertIsNone(self._expect('win', 'x64', 'Debug', ['duilib.dll']))
        self.assertIsNone(self._expect('win', 'x64', 'Release', ['duilib_d.dll']))

    def test_x86_uses_duilib32_names(self):
        self.assertEqual(self._expect('win', 'x86', 'Release', ['duilib32.dll']),
                         'duilib32.dll')
        self.assertEqual(self._expect('win', 'x86', 'Debug', ['duilib32_d.dll']),
                         'duilib32_d.dll')
        self.assertIsNone(self._expect('win', 'x86', 'Release', ['duilib.dll']))

    def test_dll_mode_name_gets_suffix(self):
        # 预判结果直接喂给 build_package_name：DLL 模式包名必须追加 -dll。
        with mock.patch.object(release.pack, 'BIN_DIR', self.temp_dir):
            self._touch('duilib.dll')
            is_dll = release._expected_runtime_dll('win', 'x64', 'Release') is not None
        name = release.pack.build_package_name(
            '1.0', 'win', 'x64', 'Release', False, False, 'latest', False,
            is_dll=is_dll)
        self.assertEqual(name, 'nim_duilib-1.0-win-x64-dll')


class FindArchivesTest(_TempDirTest):
    """release.py 只用输出目录里的压缩包做校验，其它文件必须忽略。"""

    def test_only_archives_are_listed(self):
        self._touch('a.zip')
        self._touch('b.tar.gz')
        self._touch('c.tar.bz2')
        self._touch('d.7z')
        self._touch('SHA256SUMS.txt')
        self._touch('RELEASE-NOTES.md')
        found = [os.path.basename(path) for path in release._find_archives(self.temp_dir)]
        # 7z 是发布资产，必须参与校验与 SHA256SUMS.txt 的生成
        self.assertEqual(found, ['a.zip', 'b.tar.gz', 'c.tar.bz2', 'd.7z'])

    def test_empty_directory(self):
        self.assertEqual(release._find_archives(self.temp_dir), [])


class PorcelainPathTest(unittest.TestCase):
    """git status --porcelain 的路径解析与 dist/ 忽略规则。"""

    def test_status_columns_are_skipped(self):
        self.assertEqual(release._porcelain_path(' M docs/Release.md'),
                         'docs/Release.md')
        # 不能 strip 整行后取 [3:]：首行的状态列以空格开头
        self.assertEqual(release._porcelain_path(' D  build/pack.py'),
                         'build/pack.py')

    def test_rename_takes_destination(self):
        self.assertEqual(release._porcelain_path('R  old.md -> new.md'), 'new.md')

    def test_quoted_path_is_unquoted(self):
        self.assertEqual(release._porcelain_path('?? "docs/a b.md"'), 'docs/a b.md')

    def test_short_line_is_tolerated(self):
        self.assertEqual(release._porcelain_path(''), '')
        self.assertEqual(release._porcelain_path(' M '), '')

    def test_dist_directory_is_ignored(self):
        self.assertTrue(release._is_ignored_path('dist'))
        self.assertTrue(release._is_ignored_path('dist/1.0/a.zip'))
        self.assertTrue(release._is_ignored_path('dist\\1.0\\a.zip'))
        # 只是名字里带 dist 的普通路径不能被忽略
        self.assertFalse(release._is_ignored_path('build/dist'))
        self.assertFalse(release._is_ignored_path('docs/distribution.md'))


class ChangelogSectionTest(_TempDirTest):
    """RELEASE-NOTES 由 CHANGELOG 中当前版本的条目生成。"""

    TEXT = (
        '# 更新日志\n\n'
        '## [Unreleased]\n\n'
        '### 新增\n\n'
        '- 未发布内容\n\n'
        '## [1.0.2026.1023]\n\n'
        '### 修复\n\n'
        '- 修复甲\n'
        '- 修复乙\n\n'
        '## [1.0.2026.1020]\n\n'
        '### 修复\n\n'
        '- 旧版本内容\n'
    )

    def _write(self):
        path = os.path.join(self.temp_dir, 'CHANGELOG.md')
        with open(path, 'w', encoding='utf-8', newline='\n') as handle:
            handle.write(self.TEXT)
        return path

    def test_section_stops_at_next_version(self):
        section = release._extract_changelog_section(self._write(), '1.0.2026.1023')
        self.assertIsNotNone(section)
        self.assertIn('修复甲', section)
        self.assertIn('修复乙', section)
        self.assertNotIn('旧版本内容', section)
        self.assertNotIn('未发布内容', section)

    def test_last_section_runs_to_end_of_file(self):
        section = release._extract_changelog_section(self._write(), '1.0.2026.1020')
        self.assertEqual(section.strip(), '### 修复\n\n- 旧版本内容')

    def test_missing_version_returns_none(self):
        self.assertIsNone(release._extract_changelog_section(self._write(),
                                                           '1.0.2026.1101'))


class PackageLanguageTest(unittest.TestCase):
    """调用 pack.py 出包时必须带上解析后的语言（pack.py 不继承 --lang）。"""

    def test_pack_language_follows_release_language(self):
        args = release.build_parser().parse_args(['package', '--dry-run'])
        old = release.MESSAGES
        release.MESSAGES = release.make_messages('en')
        output = io.StringIO()
        try:
            with contextlib.redirect_stdout(output), \
                    mock.patch.object(release.pack, 'read_version',
                                      return_value='1.0.0'):
                code = release.cmd_package(args)
        finally:
            release.MESSAGES = old
        self.assertEqual(code, 0)
        self.assertIn('--lang en', output.getvalue())


class FlowPlatformTest(unittest.TestCase):
    """flow 只支持 Windows 主机，其它平台直接失败。"""

    def test_non_windows_host_is_rejected(self):
        args = release.build_parser().parse_args(['flow', '--dry-run'])
        stderr = io.StringIO()
        with mock.patch.object(release.pack, 'detect_platform_tag',
                               return_value=('linux', 'x64')), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            code = release.cmd_flow(args)
        self.assertEqual(code, 1)
        self.assertIn('只支持 Windows', stderr.getvalue())


class _FlowTest(unittest.TestCase):
    """flow 的编排逻辑：git 只走 mock，命令行只记录不执行。"""

    def setUp(self):
        self.git_calls = []
        self.commands = []
        self.sleeps = []
        self.stdout = io.StringIO()
        self.stderr = io.StringIO()
        self.version = release.pack.read_version()
        self.assertIsNotNone(self.version)

    def _git(self, args, with_stderr=False):
        """只读 git 的默认应答：main 分支、干净工作区、无 tag、与远端一致。"""
        self.git_calls.append(list(args))
        if args[:2] == ['rev-parse', '--abbrev-ref']:
            return _git_reply(0, 'main', with_stderr)
        if args[:2] == ['rev-parse', 'main']:
            return _git_reply(0, 'a' * 40, with_stderr)
        if args[:2] == ['rev-parse', 'origin/main']:
            return _git_reply(0, 'a' * 40, with_stderr)
        return _git_reply(0, '', with_stderr)

    def _command(self, cmd, cwd=None):
        del cwd
        self.commands.append([str(part) for part in cmd])
        return 0

    def _run(self, extra, git=None, archives=None, recipe=False, finalize=None):
        args = release.build_parser().parse_args(['flow'] + list(extra))
        with tempfile.TemporaryDirectory() as bin_dir, \
                contextlib.ExitStack() as stack:
            # 固定按 Windows 平台跑编排：flow 本身是 Windows 专用，但编排逻辑与
            # 宿主平台无关，这样 CI 的 Linux runner 上也能覆盖
            stack.enter_context(_win_platform())
            # 隔离真实 dist/：已存在同版本产物时，_flow_pack 会把它们当作
            # “已存在归档”而误判本次未产出；测试不应依赖当前工作区是否出过包。
            # 临时目录放在仓库同盘（优先 dist/ 内，已被 .gitignore 忽略），
            # 避免 Windows 上跨盘 relpath 报错。
            dist_parent = (release.DIST_DIR if os.path.isdir(release.DIST_DIR)
                           else release.REPO_ROOT)
            dist_dir = stack.enter_context(tempfile.TemporaryDirectory(
                prefix='.test-dist-', dir=dist_parent))
            stack.enter_context(mock.patch.object(release, 'DIST_DIR', dist_dir))
            # 空的 bin/ 与不存在的库目录：包名不追加 -dll / -mingw-*
            stack.enter_context(mock.patch.object(release.pack, 'BIN_DIR', bin_dir))
            stack.enter_context(mock.patch.object(
                release.pack, 'resolve_lib_dir',
                side_effect=release.pack.PackageError('lib 目录不存在')))
            stack.enter_context(mock.patch.object(release, 'run_git',
                                                  side_effect=git or self._git))
            stack.enter_context(mock.patch.object(release.subprocess, 'call',
                                                  side_effect=self._command))
            if finalize is None:
                stack.enter_context(mock.patch.object(release, '_finalize',
                                                      return_value=0))
            else:
                stack.enter_context(mock.patch.object(release, '_finalize',
                                                      side_effect=finalize))
            # 7z 转换由 SevenZipConvertTest 单独覆盖，这里只验证编排
            stack.enter_context(mock.patch.object(
                release, '_flow_7z',
                side_effect=lambda archives_in, dry: archives_in))
            # 重试退避不真的睡（默认 --retries 3）
            stack.enter_context(mock.patch.object(release.time, 'sleep',
                                                  side_effect=self.sleeps.append))
            if recipe:
                # --yes 时第 6 步会改真实配方文件，这里只验证编排
                stack.enter_context(mock.patch.object(release, '_flow_recipe',
                                                      return_value=0))
            if archives is not None:
                stack.enter_context(mock.patch.object(release, '_find_archives',
                                                      return_value=archives))
                stack.enter_context(mock.patch.object(release.pack,
                                                      'verify_package',
                                                      return_value=True))
            stack.enter_context(contextlib.redirect_stdout(self.stdout))
            stack.enter_context(contextlib.redirect_stderr(self.stderr))
            return release.cmd_flow(args)


class FlowDryRunTest(_FlowTest):
    """--dry-run：只打印计划命令，不执行任何步骤、不写任何 git 状态。"""

    def test_dry_run_prints_plan_without_executing(self):
        code = self._run(['--dry-run'])
        self.assertEqual(code, 0)
        out = self.stdout.getvalue()
        # 两个变体各一条 pack 命令、各一条 SDK 包测试命令
        self.assertEqual(out.count('pack.py'), 2)
        self.assertEqual(out.count('sdk_package_test.py'), 2)
        self.assertEqual(out.count('build.py'), 1)
        # 一条命令都没有真的执行（构建、打包、校验全部只打印）
        self.assertEqual(self.commands, [])
        # 只读 git：分支、工作区、tag 列表；fetch 也只打印
        self.assertEqual(self.git_calls, [
            ['rev-parse', '--abbrev-ref', 'HEAD'],
            ['status', '--porcelain', '--untracked-files=no'],
            ['tag', '--list', 'v*'],
        ])


class FlowPrecheckTest(_FlowTest):
    """前置校验：分支、同步状态、工作区与 tag。任一不满足就停止。"""

    def test_branch_must_be_main(self):
        def git(args, **_kwargs):
            self.git_calls.append(list(args))
            if args[:2] == ['rev-parse', '--abbrev-ref']:
                return 0, 'develop'
            return 0, ''

        code = self._run(['--dry-run'], git=git)
        self.assertEqual(code, 1)
        self.assertIn('只允许在 main 上执行', self.stderr.getvalue())
        # 分支不对时不再继续，也不执行任何命令；dry-run 只多查一次工作区是否干净
        self.assertEqual(self.git_calls,
                         [['rev-parse', '--abbrev-ref', 'HEAD'],
                          ['status', '--porcelain', '--untracked-files=no']])
        self.assertEqual(self.commands, [])

    def test_dirty_workspace_stops_flow(self):
        def git(args, **_kwargs):
            self.git_calls.append(list(args))
            if args[:2] == ['rev-parse', '--abbrev-ref']:
                return 0, 'main'
            if args[0] == 'status':
                return 0, ' M docs/Release.md'
            return 0, ''

        code = self._run(['--dry-run'], git=git)
        self.assertEqual(code, 1)
        self.assertIn('工作区有已跟踪文件的未提交修改', self.stderr.getvalue())
        self.assertEqual(self.commands, [])

    def test_existing_tag_stops_flow(self):
        def git(args, **_kwargs):
            self.git_calls.append(list(args))
            if args[:2] == ['rev-parse', '--abbrev-ref']:
                return 0, 'main'
            if args[0] == 'tag':
                return 0, 'v' + self.version
            return 0, ''

        code = self._run(['--dry-run'], git=git)
        self.assertEqual(code, 1)
        self.assertIn('已存在，不能重复发布', self.stderr.getvalue())
        self.assertEqual(self.commands, [])

    def test_main_must_match_origin(self):
        def git(args, with_stderr=False):
            self.git_calls.append(list(args))
            if args[:2] == ['rev-parse', '--abbrev-ref']:
                return _git_reply(0, 'main', with_stderr)
            if args[:2] == ['rev-parse', 'main']:
                return _git_reply(0, 'a' * 40, with_stderr)
            if args[:2] == ['rev-parse', 'origin/main']:
                return _git_reply(0, 'b' * 40, with_stderr)
            return _git_reply(0, '', with_stderr)

        # 非 dry-run 才会真的 fetch 并比较 main / origin/main
        code = self._run([], git=git)
        self.assertEqual(code, 1)
        self.assertIn('请先同步', self.stderr.getvalue())
        self.assertEqual(self.commands, [])


class FlowWithoutYesTest(_FlowTest):
    """不加 --yes：构建、打包、校验照做，tag / push 只打印。"""

    def test_finalize_only_covers_the_published_archives(self):
        """finalize 只统计本次发布的归档（--skip-7z 时遗留的旧 7z 不参与）。"""
        archive = os.path.join(release.DIST_DIR, self.version,
                               'nim_duilib-%s-win-x64.zip' % self.version)
        seen = []

        def finalize(version, archives=None):
            seen.append((version, list(archives or [])))
            return 0

        code = self._run([], archives=[archive], finalize=finalize)
        self.assertEqual(code, 0)
        self.assertEqual(len(seen), 1)
        self.assertEqual(seen[0][0], self.version)
        self.assertEqual(set(seen[0][1]), {archive})

    def test_tag_and_push_are_only_planned(self):
        archive = os.path.join(release.DIST_DIR, self.version,
                               'nim_duilib-%s-win-x64.zip' % self.version)
        code = self._run([], archives=[archive])
        self.assertEqual(code, 0)
        out = self.stdout.getvalue()
        tag_name = 'v' + self.version
        self.assertIn('git tag -a %s' % tag_name, out)
        self.assertIn('git push origin %s' % tag_name, out)
        # 没有执行任何 git 命令（构建与打包走的是 subprocess.call）
        self.assertTrue(self.commands)
        for command in self.commands:
            self.assertNotEqual(command[0], 'git')
        for call in self.git_calls:
            self.assertNotEqual(call[:2], ['tag', '-a'])
            self.assertNotEqual(call[:1], ['push'])
            self.assertNotEqual(call[:1], ['commit'])
            self.assertNotEqual(call[:1], ['switch'])
            self.assertNotEqual(call[:1], ['merge'])
        self.assertIn(['tag', '--list', 'v*'], self.git_calls)


class FlowTagStateTest(unittest.TestCase):
    """第 5 步打 tag 是状态机：本地/远端已有就跳过，指向别处才失败。"""

    TAG = 'v1.0.2026.1229'

    def setUp(self):
        self.commands = []
        self.git_calls = []
        self.stdout = io.StringIO()
        self.stderr = io.StringIO()
        self.args = release.build_parser().parse_args(['flow', '--yes'])

    def _command(self, cmd):
        self.commands.append([str(part) for part in cmd])
        return 0

    def _captured(self, cmd):
        """网络类 git 走 _run_captured（要拿错误文本判断是否重试）。"""
        self.commands.append([str(part) for part in cmd])
        return 0, ''

    def _run(self, git):
        with mock.patch.object(release, 'run_git', side_effect=git), \
                mock.patch.object(release, '_run_command',
                                  side_effect=self._command), \
                mock.patch.object(release, '_run_captured',
                                  side_effect=self._captured), \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(self.stdout), \
                contextlib.redirect_stderr(self.stderr):
            return release._flow_tag('1.0.2026.1229', self.args, True)

    def test_tag_at_head_is_not_recreated_but_still_pushed(self):
        def git(args, with_stderr=False):
            self.git_calls.append(list(args))
            if args[0] == 'rev-list':
                return _git_reply(0, 'a' * 40, with_stderr)
            if args[:2] == ['rev-parse', 'HEAD']:
                return _git_reply(0, 'a' * 40, with_stderr)
            return _git_reply(0, '', with_stderr)  # 远端还没有这个 tag

        self.assertEqual(self._run(git), 0)
        # 不执行 git tag，但仍 push
        self.assertFalse([c for c in self.commands if c[1] == 'tag'])
        self.assertIn(['git', 'push', 'origin', self.TAG], self.commands)
        self.assertIn('跳过创建', self.stdout.getvalue())

    def test_remote_tag_already_exists_skips_push(self):
        def git(args, with_stderr=False):
            self.git_calls.append(list(args))
            if args[0] == 'rev-list':
                return _git_reply(0, 'a' * 40, with_stderr)
            if args[:2] == ['rev-parse', 'HEAD']:
                return _git_reply(0, 'a' * 40, with_stderr)
            if args[0] == 'ls-remote':
                return _git_reply(0, 'x\trefs/tags/%s' % self.TAG, with_stderr)
            return _git_reply(0, '', with_stderr)

        self.assertEqual(self._run(git), 0)
        self.assertEqual(self.commands, [])
        self.assertIn('跳过推送', self.stdout.getvalue())

    def test_tag_on_other_commit_fails(self):
        def git(args, **_kwargs):
            self.git_calls.append(list(args))
            if args[0] == 'rev-list':
                return 0, 'b' * 40
            if args[:2] == ['rev-parse', 'HEAD']:
                return 0, 'a' * 40
            return 0, ''

        self.assertEqual(self._run(git), 1)
        stderr = self.stderr.getvalue()
        self.assertIn('不能复用', stderr)
        self.assertIn('git tag -d %s' % self.TAG, stderr)
        # 不自动删除、也不推送
        self.assertEqual(self.commands, [])

    def test_missing_tag_is_created_when_remote_has_none(self):
        def git(args, with_stderr=False):
            self.git_calls.append(list(args))
            if args[0] == 'rev-list':
                return _git_reply(0, '', with_stderr)  # 本地没有 tag
            if args[0] == 'ls-remote':
                return _git_reply(0, '', with_stderr)  # 远端也没有
            if args[:2] == ['rev-parse', 'HEAD']:
                return _git_reply(0, 'a' * 40, with_stderr)
            return _git_reply(0, '', with_stderr)

        self.assertEqual(self._run(git), 0)
        self.assertIn(['git', 'tag', '-a', self.TAG, '-m',
                       'release 1.0.2026.1229'], self.commands)
        self.assertIn(['git', 'push', 'origin', self.TAG], self.commands)
        self.assertIn('已创建 tag', self.stdout.getvalue())

    def test_remote_tag_is_fetched_before_creating_locally(self):
        """本地没 tag、远端已有：先取回，再按提交比较，不静默新建本地 tag。"""
        state = {'fetched': False}

        def git(args, with_stderr=False):
            self.git_calls.append(list(args))
            if args[0] == 'rev-list':
                return _git_reply(0, 'a' * 40 if state['fetched'] else '',
                                  with_stderr)
            if args[0] == 'ls-remote':
                return _git_reply(0, 'a\trefs/tags/%s' % self.TAG, with_stderr)
            if args[0] == 'fetch':
                state['fetched'] = True
                return _git_reply(0, '', with_stderr)
            if args[:2] == ['rev-parse', 'HEAD']:
                return _git_reply(0, 'a' * 40, with_stderr)
            return _git_reply(0, '', with_stderr)

        self.assertEqual(self._run(git), 0)
        self.assertIn(['fetch', 'origin', 'tag', self.TAG], self.git_calls)
        # 取回后与 HEAD 一致：不新建、也不再推送
        self.assertEqual(self.commands, [])
        self.assertIn('跳过创建', self.stdout.getvalue())

    def test_remote_tag_on_other_commit_is_not_created_locally(self):
        state = {'fetched': False}

        def git(args, with_stderr=False):
            self.git_calls.append(list(args))
            if args[0] == 'rev-list':
                return _git_reply(0, 'b' * 40 if state['fetched'] else '',
                                  with_stderr)
            if args[0] == 'ls-remote':
                return _git_reply(0, 'b\trefs/tags/%s' % self.TAG, with_stderr)
            if args[0] == 'fetch':
                state['fetched'] = True
                return _git_reply(0, '', with_stderr)
            if args[:2] == ['rev-parse', 'HEAD']:
                return _git_reply(0, 'a' * 40, with_stderr)
            return _git_reply(0, '', with_stderr)

        self.assertEqual(self._run(git), 1)
        self.assertIn('不能复用', self.stderr.getvalue())
        # 既不新建本地 tag，也不推送
        self.assertEqual(self.commands, [])

    def test_plan_only_mode_executes_nothing(self):
        with mock.patch.object(release, 'run_git', side_effect=self._fail_git), \
                mock.patch.object(release, '_run_command',
                                  side_effect=self._command), \
                contextlib.redirect_stdout(self.stdout):
            code = release._flow_tag('1.0.2026.1229', self.args, False)
        self.assertEqual(code, 0)
        self.assertEqual(self.commands, [])

    def _fail_git(self, args, **_kwargs):
        raise AssertionError('dry-run 不应调用 git: %s' % (args,))


class SourceArchiveTest(_TempDirTest):
    """--source-archive：就地算 SHA512，不下载、不复制。"""

    VERSION = '1.0.2026.1229'
    ROOT = 'nim_duilib-1.0.2026.1229'

    def _make_tgz(self, name='source.tar.gz', root=None, payload=b'duilib'):
        path = os.path.join(self.temp_dir, name)
        info = tarfile.TarInfo((root or self.ROOT) + '/README.md')
        info.size = len(payload)
        with tarfile.open(path, 'w:gz') as archive:
            archive.addfile(info, io.BytesIO(payload))
        return path

    def test_sha512_comes_from_local_file_without_download(self):
        path = self._make_tgz()
        args = release.build_parser().parse_args(
            ['flow', '--yes', '--source-archive', path])
        with mock.patch.object(release, '_download_resumable') as download, \
                mock.patch.object(release, '_git_read') as git_read, \
                contextlib.redirect_stdout(io.StringIO()):
            digest = release._resolve_recipe_sha512(
                self.VERSION, 'v' + self.VERSION, args)
        self.assertEqual(digest, release._sha512_of(path))
        download.assert_not_called()
        git_read.assert_not_called()

    def test_conflicting_options_are_rejected(self):
        path = self._make_tgz()
        args = release.build_parser().parse_args(
            ['flow', '--yes', '--source-archive', path, '--sha512', 'a' * 128])
        stderr = io.StringIO()
        with mock.patch.object(release.pack, 'read_version',
                               return_value=self.VERSION), \
                _win_platform(), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            code = release.cmd_flow(args)
        self.assertEqual(code, 1)
        self.assertIn('--source-archive', stderr.getvalue())

    def test_missing_file_is_rejected(self):
        args = release.build_parser().parse_args(
            ['flow', '--yes', '--source-archive',
             os.path.join(self.temp_dir, 'nope.tar.gz')])
        stderr = io.StringIO()
        with mock.patch.object(release.pack, 'read_version',
                               return_value=self.VERSION), \
                _win_platform(), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            code = release.cmd_flow(args)
        self.assertEqual(code, 1)
        self.assertIn('不存在', stderr.getvalue())

    def test_non_gzip_file_is_rejected(self):
        path = self._touch('source.tar.gz', b'not a gzip')
        args = release.build_parser().parse_args(
            ['flow', '--yes', '--source-archive', path])
        stderr = io.StringIO()
        with mock.patch.object(release.pack, 'read_version',
                               return_value=self.VERSION), \
                _win_platform(), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            code = release.cmd_flow(args)
        self.assertEqual(code, 1)
        self.assertIn('gzip', stderr.getvalue())


class _FakeResponse:
    """urllib.request.urlopen 的最小替身（只实现 copyfileobj 需要的接口）。"""

    def __init__(self, payload, status):
        self._stream = io.BytesIO(payload)
        self.status = status

    def read(self, size=-1):
        return self._stream.read(size)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        return False


class ResumableDownloadTest(_TempDirTest):
    """可续传下载：缓存复用、Range 续传、200 回退、失败提示。"""

    URL = 'https://example.invalid/nim_duilib/archive/v1.0.2026.1229.tar.gz'
    ROOT = 'nim_duilib-1.0.2026.1229'

    def _payload(self):
        path = os.path.join(self.temp_dir, 'full.tar.gz')
        info = tarfile.TarInfo(self.ROOT + '/README.md')
        info.size = 6
        with tarfile.open(path, 'w:gz') as archive:
            archive.addfile(info, io.BytesIO(b'duilib'))
        with open(path, 'rb') as handle:
            return handle.read()

    def _dest(self):
        dest = os.path.join(self.temp_dir, 'src',
                            'v1.0.2026.1229.tar.gz')
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        return dest

    def test_part_file_is_resumed_with_range_header(self):
        payload = self._payload()
        dest = self._dest()
        half = len(payload) // 2
        with open(dest + '.part', 'wb') as handle:
            handle.write(payload[:half])
        requests = []

        def fake_urlopen(request, timeout=None):
            del timeout
            requests.append(request)
            return _FakeResponse(payload[half:], 206)

        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                contextlib.redirect_stdout(io.StringIO()):
            got = release._download_resumable(self.URL, dest, retries=1,
                                              expected_root=self.ROOT)
        self.assertEqual(got, dest)
        self.assertEqual(requests[0].get_header('Range'),
                         'bytes=%d-' % half)
        self.assertFalse(os.path.exists(dest + '.part'))
        with open(dest, 'rb') as handle:
            self.assertEqual(handle.read(), payload)

    def test_server_ignoring_range_restarts_download(self):
        payload = self._payload()
        dest = self._dest()
        with open(dest + '.part', 'wb') as handle:
            handle.write(payload[:16])

        def fake_urlopen(request, timeout=None):
            del request, timeout
            return _FakeResponse(payload, 200)

        stdout = io.StringIO()
        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                contextlib.redirect_stdout(stdout):
            got = release._download_resumable(self.URL, dest, retries=1,
                                              expected_root=self.ROOT)
        self.assertEqual(got, dest)
        self.assertIn('服务端不支持范围请求', stdout.getvalue())
        with open(dest, 'rb') as handle:
            self.assertEqual(handle.read(), payload)

    def test_no_progress_stops_instead_of_retrying_forever(self):
        """下回来的不是归档（长度也不再增长）：无限重试模式也必须放弃。"""
        dest = self._dest()
        page = b'<html>error page</html>'
        attempts = []

        def fake_urlopen(request, timeout=None):
            del request, timeout
            attempts.append(1)
            return _FakeResponse(page, 200)

        stderr = io.StringIO()
        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            got = release._download_resumable(self.URL, dest, retries=0,
                                              expected_root=self.ROOT)
        self.assertIsNone(got)
        # 第 1 次下载算“有进展”，之后连续 MAX_STALLED_ATTEMPTS 次长度不变才放弃
        self.assertEqual(len(attempts), release.MAX_STALLED_ATTEMPTS + 1)
        self.assertIn('不再增长', stderr.getvalue())

    def test_range_not_satisfiable_resets_part_and_retries(self):
        """416（本地 .part 比远端长）：丢弃 .part 后从头下载，而不是一直撞 416。"""
        payload = self._payload()
        dest = self._dest()
        with open(dest + '.part', 'wb') as handle:
            handle.write(b'x' * (len(payload) + 100))
        attempts = []

        class _RangeNotSatisfiable(OSError):
            code = 416

        def fake_urlopen(request, timeout=None):
            del request, timeout
            attempts.append(1)
            if len(attempts) == 1:
                raise _RangeNotSatisfiable('HTTP Error 416: Range Not Satisfiable')
            return _FakeResponse(payload, 200)

        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            got = release._download_resumable(self.URL, dest, retries=0,
                                              expected_root=self.ROOT)
        self.assertEqual(got, dest)
        self.assertEqual(len(attempts), 2)
        with open(dest, 'rb') as handle:
            self.assertEqual(handle.read(), payload)

    def test_existing_valid_archive_is_reused(self):
        payload = self._payload()
        dest = self._dest()
        with open(dest, 'wb') as handle:
            handle.write(payload)
        stdout = io.StringIO()
        with mock.patch.object(release.urllib.request, 'urlopen') as urlopen, \
                contextlib.redirect_stdout(stdout):
            got = release._download_resumable(self.URL, dest, retries=1,
                                              expected_root=self.ROOT)
        self.assertEqual(got, dest)
        urlopen.assert_not_called()
        self.assertIn('使用已下载的文件', stdout.getvalue())

    def test_failure_prints_manual_steps(self):
        dest = self._dest()

        def fake_urlopen(request, timeout=None):
            del request, timeout
            raise OSError('network down')

        stderr = io.StringIO()
        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            got = release._download_resumable(self.URL, dest, retries=2,
                                              expected_root=self.ROOT)
        self.assertIsNone(got)
        text = stderr.getvalue()
        # ① 可手工下载的 URL ② 目标路径 ③ 重跑命令 ④ --source-archive 用法
        self.assertIn(self.URL, text)
        self.assertIn(dest, text)
        self.assertIn('build/release.py flow --yes', text)
        self.assertIn('--source-archive', text)

    def test_network_error_retries_without_limit(self):
        """--retries 0（默认）：网络错误一直重试，直到成功。"""
        payload = self._payload()
        attempts = []

        def fake_urlopen(request, timeout=None):
            del request, timeout
            attempts.append(1)
            if len(attempts) < 4:
                raise OSError('network down')
            return _FakeResponse(payload, 200)

        dest = self._dest()
        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            got = release._download_resumable(self.URL, dest, retries=0,
                                              expected_root=self.ROOT)
        self.assertEqual(got, dest)
        self.assertEqual(len(attempts), 4)

    def test_missing_archive_is_not_retried(self):
        """HTTP 404：请求本身无效，立即放弃并提示检查 tag。"""
        dest = self._dest()
        attempts = []

        class _NotFound(OSError):
            code = 404

        def fake_urlopen(request, timeout=None):
            del request, timeout
            attempts.append(1)
            raise _NotFound('HTTP Error 404: Not Found')

        stderr = io.StringIO()
        with mock.patch.object(release.urllib.request, 'urlopen',
                               side_effect=fake_urlopen), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            got = release._download_resumable(self.URL, dest, retries=0,
                                              expected_root=self.ROOT)
        self.assertIsNone(got)
        self.assertEqual(len(attempts), 1)
        sleep.assert_not_called()
        self.assertIn('无法下载', stderr.getvalue())


class FlowBranchResumeTest(_TempDirTest):
    """第 7 步中断后停在 develop：干净工作区自动切回 main，保证可续跑。"""

    DIGEST = 'a' * 128

    def _args(self, *extra):
        argv = ['flow', '--sha512', self.DIGEST] + list(extra)
        return release.build_parser().parse_args(argv)

    def test_clean_develop_switches_back_to_main(self):
        calls = []
        with mock.patch.object(release, '_tracked_changes', return_value=[]), \
                mock.patch.object(release, '_git_apply',
                                  side_effect=lambda cmd, apply_, *rest:
                                  calls.append(list(cmd)) or 0), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            ok = release._flow_switch_to_main('develop', self._args('--yes'))
        self.assertTrue(ok)
        self.assertEqual(calls, [['switch', 'main']])

    def test_dirty_workspace_refuses_to_switch(self):
        stderr = io.StringIO()
        with mock.patch.object(release, '_tracked_changes',
                               return_value=['build/release.py']), \
                mock.patch.object(release, '_git_apply') as apply_, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            ok = release._flow_switch_to_main('develop', self._args('--yes'))
        self.assertFalse(ok)
        apply_.assert_not_called()
        self.assertIn('未提交的修改', stderr.getvalue())

    def test_without_yes_git_writes_are_not_allowed(self):
        stderr = io.StringIO()
        with mock.patch.object(release, '_tracked_changes', return_value=[]), \
                mock.patch.object(release, '_git_apply') as apply_, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            ok = release._flow_switch_to_main('develop', self._args())
        self.assertFalse(ok)
        apply_.assert_not_called()
        self.assertIn('git switch main', stderr.getvalue())


class FlowTagResumeStateTest(_TempDirTest):
    """tag 已存在但 main 多出配方提交（第 7 步之后）仍视为完成，重跑不得卡住。"""

    TAG = 'v1.0.2026.1229'

    def _run(self, subjects, ancestor=True):
        def git(args, **_kwargs):
            if args[:2] == ['rev-list', '-n1']:
                return 0, 'old-hash'
            if args[0] == 'rev-parse':
                return 0, 'new-hash'
            if args[:2] == ['merge-base', '--is-ancestor']:
                return (0, '') if ancestor else (1, '')
            if args[0] == 'log':
                return 0, '\n'.join(subjects)
            return 0, ''

        with mock.patch.object(release, 'run_git', side_effect=git):
            return release._tag_allows_resume(self.TAG)

    def test_recipe_commits_after_tag_are_allowed(self):
        self.assertTrue(self._run(['feat(vcpkg): 配方同步到 ' + self.TAG]))

    def test_unrelated_commit_after_tag_is_rejected(self):
        self.assertFalse(self._run(['fix: 其它改动']))

    def test_tag_not_an_ancestor_is_rejected(self):
        self.assertFalse(self._run([], ancestor=False))

    def test_check_tags_reports_resume_state(self):
        def git(args, **_kwargs):
            if args[0] == 'tag':
                return 0, self.TAG
            if args[:2] == ['rev-list', '-n1']:
                return 0, 'old-hash'
            if args[0] == 'rev-parse':
                return 0, 'new-hash'
            if args[:2] == ['merge-base', '--is-ancestor']:
                return 0, ''
            if args[0] == 'log':
                return 0, 'feat(vcpkg): 配方同步到 ' + self.TAG
            return 0, ''

        stdout = io.StringIO()
        with mock.patch.object(release, 'run_git', side_effect=git), \
                contextlib.redirect_stdout(stdout), \
                contextlib.redirect_stderr(io.StringIO()):
            failures = release._check_tags('1.0.2026.1229',
                                          allow_existing_at_head=True)
        self.assertEqual(failures, [])
        self.assertIn('其后仅有配方同步提交', stdout.getvalue())


class GitRetryTest(unittest.TestCase):
    """网络类 git 命令：网络错误一直重试，服务器拒绝立即终止。"""

    def test_push_is_retried_until_success(self):
        results = [(1, 'Failed to connect to github.com port 443'), (0, '')]
        calls = []

        def captured(cmd):
            calls.append(list(cmd))
            return results.pop(0)

        with mock.patch.object(release, '_run_captured',
                               side_effect=captured), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            code = release._git_apply(['push', 'origin', 'main'], True,
                                      retries=3, delay=5)
        self.assertEqual(code, 0)
        self.assertEqual(len(calls), 2)
        self.assertEqual(sleep.call_count, 1)
        self.assertEqual(sleep.call_args[0][0], 5)

    def test_non_network_command_is_not_retried(self):
        calls = []

        def command(cmd):
            calls.append(list(cmd))
            return 1

        with mock.patch.object(release, '_run_command',
                               side_effect=command), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            code = release._git_apply(['switch', 'develop'], True)
        self.assertEqual(code, 1)

    def test_zero_retries_means_unlimited_attempts(self):
        """默认 --retries 0：网络错误不按次数放弃。"""
        results = [(1, 'Connection timed out')] * 5 + [(0, '')]
        calls = []

        def captured(cmd):
            calls.append(list(cmd))
            return results.pop(0)

        with mock.patch.object(release, '_run_captured',
                               side_effect=captured), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            code = release._git_apply(['push', 'origin', 'develop'], True,
                                      retries=0, delay=5)
        self.assertEqual(code, 0)
        self.assertEqual(len(calls), 6)
        self.assertEqual(sleep.call_count, 5)

    def test_rejected_push_is_not_retried(self):
        """受保护分支等服务器拒绝：只尝试一次就终止，并提示原因。"""
        calls = []

        def captured(cmd):
            calls.append(list(cmd))
            return (1, 'remote: error: GH006: Protected branch update failed\n'
                       '! [remote rejected] main -> main (protected branch hook declined)\n'
                       'error: failed to push some refs to github.com')

        stderr = io.StringIO()
        with mock.patch.object(release, '_run_captured',
                               side_effect=captured), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            code = release._git_apply(['push', 'origin', 'main'], True,
                                      retries=0, delay=5)
        self.assertEqual(code, 1)
        self.assertEqual(len(calls), 1)
        sleep.assert_not_called()
        self.assertIn('服务器拒绝', stderr.getvalue())
        self.assertIn('受保护分支', stderr.getvalue())

    def test_non_fast_forward_push_is_not_retried(self):
        calls = []

        def captured(cmd):
            calls.append(list(cmd))
            return (1, '! [rejected]        main -> main (non-fast-forward)\n'
                       'error: failed to push some refs')

        with mock.patch.object(release, '_run_captured',
                               side_effect=captured), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            code = release._git_apply(['push', 'origin', 'main'], True,
                                      retries=0, delay=5)
        self.assertEqual(code, 1)
        self.assertEqual(len(calls), 1)
        sleep.assert_not_called()

    def test_attempt_count_and_backoff(self):
        self.assertIsNone(release._attempt_count(0))
        self.assertIsNone(release._attempt_count(-1))
        self.assertEqual(release._attempt_count(1), 1)
        self.assertEqual(release._attempt_count(3), 3)
        self.assertEqual(release._backoff_delay(5, 1), 5)
        self.assertEqual(release._backoff_delay(5, 2), 15)
        self.assertEqual(release._backoff_delay(5, 3), 45)
        self.assertEqual(release._backoff_delay(5, 4), 120)
        self.assertEqual(release._backoff_delay(5, 20), 120)
        # 用户把基数设得比上限还大时，按用户给的基数
        self.assertEqual(release._backoff_delay(300, 2), 300)

    def test_error_classification(self):
        self.assertTrue(release._is_git_rejected(
            'remote: error: Protected branch update failed for refs/heads/main'))
        self.assertTrue(release._is_git_rejected(
            'fatal: could not read Username for https://github.com'))
        self.assertFalse(release._is_git_rejected(
            'fatal: unable to access https://github.com/...: '
            'Failed to connect to github.com port 443 after 21068 ms'))
        # 断流时的报错里也会出现 failed to push some refs，应继续重试
        self.assertFalse(release._is_git_rejected(
            'error: RPC failed; curl 56 Recv failure\n'
            'error: failed to push some refs to github.com'))
        # HTTP 404 同时带 unable to access：属于拒绝，不重试
        self.assertTrue(release._is_git_rejected(
            "fatal: unable to access 'https://github.com/rhett-lee/nim_duilib/': "
            'The requested URL returned error: 404'))

    def test_git_read_stops_on_rejection(self):
        calls = []

        def fake_run(args, with_stderr=False):
            calls.append((list(args), with_stderr))
            return 1, '', 'remote: Permission to rhett-lee/nim_duilib denied'

        with mock.patch.object(release, 'run_git', side_effect=fake_run), \
                mock.patch.object(release.time, 'sleep') as sleep, \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            code, _out = release._git_read(['ls-remote', 'origin'], retries=0)
        self.assertEqual(code, 1)
        self.assertEqual(len(calls), 1)
        sleep.assert_not_called()

    def test_git_read_retries_unlimited_on_network_error(self):
        codes = [(128, '', 'Could not resolve host: github.com')] * 3 + \
                [(0, 'abc\trefs/tags/v1.0', '')]
        calls = []

        def fake_run(args, with_stderr=False):
            calls.append(list(args))
            return codes.pop(0)

        with mock.patch.object(release, 'run_git', side_effect=fake_run), \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            code, out = release._git_read(['ls-remote', '--tags', 'origin'],
                                          retries=0)
        self.assertEqual(code, 0)
        self.assertIn('refs/tags/v1.0', out)
        self.assertEqual(len(calls), 4)


class FlowPrecheckIdempotentTest(unittest.TestCase):
    """前置校验放宽：tag 指向 HEAD、main 只领先配方提交时都放行。"""

    def setUp(self):
        self.stdout = io.StringIO()
        self.stderr = io.StringIO()

    def test_tag_pointing_at_head_is_allowed(self):
        version = '1.0.2026.1229'
        tag = 'v' + version

        def git(args, **_kwargs):
            if args[0] == 'tag':
                return 0, tag
            if args[0] == 'rev-list':
                return 0, 'a' * 40
            if args[:2] == ['rev-parse', 'HEAD']:
                return 0, 'a' * 40
            return 0, ''

        with mock.patch.object(release, 'run_git', side_effect=git), \
                contextlib.redirect_stdout(self.stdout):
            failures = release._check_tags(version, allow_existing_at_head=True)
        self.assertEqual(failures, [])
        self.assertIn('视为上次已打过 tag', self.stdout.getvalue())

    def test_tag_checked_strictly_by_default(self):
        version = '1.0.2026.1229'

        def git(args, **_kwargs):
            if args[0] == 'tag':
                return 0, 'v' + version
            if args[0] == 'rev-list':
                return 0, 'a' * 40
            if args[:2] == ['rev-parse', 'HEAD']:
                return 0, 'a' * 40
            return 0, ''

        with mock.patch.object(release, 'run_git', side_effect=git), \
                contextlib.redirect_stdout(self.stdout):
            failures = release._check_tags(version)
        self.assertEqual(len(failures), 1)

    def test_main_ahead_with_recipe_commits_passes(self):
        args = release.build_parser().parse_args(['flow'])

        def git(git_args, with_stderr=False):
            if git_args[:2] == ['rev-parse', '--abbrev-ref']:
                return _git_reply(0, 'main', with_stderr)
            if git_args[:2] == ['rev-parse', 'main']:
                return _git_reply(0, 'a' * 40, with_stderr)
            if git_args[:2] == ['rev-parse', 'origin/main']:
                return _git_reply(0, 'b' * 40, with_stderr)
            if git_args[0] == 'rev-list':
                return _git_reply(0, '', with_stderr)
            if git_args[0] == 'log':
                return _git_reply(0, ('feat(vcpkg): 配方同步到 v1.0.2026.1229\n'
                                      'feat(vcpkg): 配方同步到 v1.0.2026.1229'),
                                  with_stderr)
            return _git_reply(0, '', with_stderr)

        with mock.patch.object(release, 'run_git', side_effect=git), \
                mock.patch.object(release, '_run_checks', return_value=[]), \
                contextlib.redirect_stdout(self.stdout), \
                contextlib.redirect_stderr(self.stderr):
            ok = release._flow_precheck('1.0.2026.1229', args)
        self.assertTrue(ok)
        self.assertIn('第 7 步会补推', self.stdout.getvalue())

    def test_main_ahead_with_other_commits_fails(self):
        args = release.build_parser().parse_args(['flow'])

        def git(git_args, with_stderr=False):
            if git_args[:2] == ['rev-parse', '--abbrev-ref']:
                return _git_reply(0, 'main', with_stderr)
            if git_args[:2] == ['rev-parse', 'main']:
                return _git_reply(0, 'a' * 40, with_stderr)
            if git_args[:2] == ['rev-parse', 'origin/main']:
                return _git_reply(0, 'b' * 40, with_stderr)
            if git_args[0] == 'rev-list':
                return _git_reply(0, '', with_stderr)
            if git_args[0] == 'log':
                return _git_reply(0, 'docs: 修改文档', with_stderr)
            return _git_reply(0, '', with_stderr)

        with mock.patch.object(release, 'run_git', side_effect=git), \
                contextlib.redirect_stdout(self.stdout), \
                contextlib.redirect_stderr(self.stderr):
            ok = release._flow_precheck('1.0.2026.1229', args)
        self.assertFalse(ok)
        self.assertIn('请先同步', self.stderr.getvalue())


class FlowRecipeIdempotentTest(_TempDirTest):
    """配方已同步时不再改写文件、不再产生提交。"""

    VERSION = '1.0.2026.1229'
    DIGEST = 'c' * 128
    ROOT_HASH = 'a' * 40

    def _write_recipe(self):
        portfile = os.path.join(self.temp_dir, 'portfile.cmake')
        manifest = os.path.join(self.temp_dir, 'vcpkg.json')
        conan = os.path.join(self.temp_dir, 'conanfile.py')
        self._write(portfile,
                    'vcpkg_from_github(\n'
                    '    REPO rhett-lee/nim_duilib\n'
                    '    SHA512 %s\n)\n' % self.DIGEST)
        self._write(manifest, '{\n  "name": "nim-duilib",\n'
                              '  "version-string": "%s",\n'
                              '  "port-version": 0\n}\n' % self.VERSION)
        self._write(conan, 'class NimDuilibConan(ConanFile):\n'
                           '    version = "%s"\n' % self.VERSION)
        return portfile, manifest, conan

    def _write(self, path, text):
        with open(path, 'w', encoding='utf-8', newline='\n') as handle:
            handle.write(text)

    def _read(self, path):
        with open(path, 'rb') as handle:
            return handle.read()

    def test_synced_recipe_is_not_rewritten_or_committed(self):
        portfile, manifest, conan = self._write_recipe()
        before = [self._read(path) for path in (portfile, manifest, conan)]
        commands = []

        def command(cmd):
            commands.append([str(part) for part in cmd])
            return 0

        def git(git_args, with_stderr=False):
            if git_args[:2] == ['rev-parse', '--abbrev-ref']:
                return _git_reply(0, 'main', with_stderr)
            if git_args[0] == 'status':
                return _git_reply(0, '', with_stderr)
            if git_args[0] == 'ls-remote':
                return _git_reply(0, '%s\t%s' % (self.ROOT_HASH, git_args[-1]),
                                  with_stderr)
            if git_args[0] == 'rev-parse':
                return _git_reply(0, self.ROOT_HASH, with_stderr)
            if git_args[0] == 'merge-base':
                return _git_reply(0, '', with_stderr)
            return _git_reply(0, '', with_stderr)

        args = release.build_parser().parse_args(
            ['flow', '--yes', '--sha512', self.DIGEST])
        stdout = io.StringIO()
        with mock.patch.object(release, 'REPO_ROOT', self.temp_dir), \
                mock.patch.object(release, 'PORTFILE_PATH', portfile), \
                mock.patch.object(release, 'PORT_MANIFEST_PATH', manifest), \
                mock.patch.object(release, 'CONAN_RECIPE_PATH', conan), \
                mock.patch.object(release, 'run_git', side_effect=git), \
                mock.patch.object(release, '_run_command',
                                  side_effect=command), \
                mock.patch.object(release, '_run_quiet', return_value=0), \
                mock.patch.object(release, '_flow_recipe_test',
                                  return_value=0) as recipe_test, \
                mock.patch.object(release.time, 'sleep'), \
                contextlib.redirect_stdout(stdout), \
                contextlib.redirect_stderr(io.StringIO()):
            code = release._flow_recipe(self.VERSION, args)

        self.assertEqual(code, 0)
        # 配方同步后默认执行安装验证（triplet 跟随 --arch）
        recipe_test.assert_called_once()
        # 三处配方都没有被改写
        self.assertEqual([self._read(path) for path in (portfile, manifest, conan)],
                         before)
        text = stdout.getvalue()
        self.assertIn('已是目标值，跳过', text)
        self.assertIn('跳过 vcpkg_versions.py --update', text)
        self.assertIn('无待提交改动，跳过提交', text)
        # 不重复提交、不重复推送（工作区与远端都一致）
        self.assertFalse([c for c in commands if c[1] in ('commit', 'push')])


class FlowRecipeInstallTest(_TempDirTest):
    """配方安装验证：triplet 跟随 arch、先卸载再装、消费端与 Conan 验证。"""

    # 固定夹具：只用于拼路径与断言，与 duilib_version.h 无关，发版时不要跟着改
    VERSION = '1.0.2026.1229'

    def setUp(self):
        super().setUp()
        self.commands = []
        self.stdout = io.StringIO()
        self.stderr = io.StringIO()

    def _step(self, cmd, dry_run=False):
        del dry_run
        self.commands.append([str(part) for part in cmd])
        return 0

    def _call(self, cmd):
        self.commands.append([str(part) for part in cmd])
        return 0

    def test_triplet_follows_arch(self):
        self.assertEqual(release._recipe_test_triplet('x64'),
                         'x64-windows-static')
        self.assertEqual(release._recipe_test_triplet('x86'),
                         'x86-windows-static')
        self.assertEqual(release._recipe_test_triplet('arm64'),
                         'arm64-windows-static')

    def test_missing_vcpkg_fails_with_hint(self):
        with mock.patch.object(release, 'DIST_DIR', self.temp_dir), \
                mock.patch.object(release, '_find_vcpkg', return_value=None), \
                contextlib.redirect_stdout(self.stdout), \
                contextlib.redirect_stderr(self.stderr):
            code = release._flow_recipe_test(self.VERSION, 'x64')
        self.assertEqual(code, 1)
        self.assertIn('--skip-recipe-test', self.stderr.getvalue())

    def test_install_is_preceded_by_remove_into_private_root(self):
        install_root = os.path.join(self.temp_dir, self.VERSION,
                                    'recipe-test', 'installed')
        with mock.patch.object(release, 'DIST_DIR', self.temp_dir), \
                mock.patch.object(release, '_find_vcpkg',
                                  return_value='C:/vcpkg/vcpkg.exe'), \
                mock.patch.object(release, '_run_command',
                                  side_effect=self._call), \
                mock.patch.object(release, '_run_step', side_effect=self._step), \
                mock.patch.object(release, '_verify_consumer',
                                  return_value=True) as consumer, \
                mock.patch.object(release, '_flow_conan_test',
                                  return_value=0) as conan, \
                contextlib.redirect_stdout(self.stdout), \
                contextlib.redirect_stderr(self.stderr):
            code = release._flow_recipe_test(self.VERSION, 'x86')

        self.assertEqual(code, 0)
        self.assertEqual(self.commands[0][1], 'remove')
        self.assertIn('x86-windows-static', self.commands[0])
        self.assertIn('--x-install-root=' + install_root, self.commands[0])
        install = ' '.join(self.commands[1])
        self.assertEqual(self.commands[1][1], 'install')
        self.assertIn('nim-duilib', self.commands[1])
        self.assertIn('--overlay-ports=', install)
        self.assertIn('x86-windows-static', install)
        self.assertIn('--x-install-root=' + install_root, install)
        # 关掉二进制缓存，否则命中缓存时 test_package 不会重跑
        self.assertIn('--no-binarycaching', install)
        consumer.assert_called_once()
        conan.assert_called_once()

    def test_consumer_is_configured_built_and_run(self):
        vcpkg_dir = os.path.join(self.temp_dir, 'vcpkg')
        toolchain = os.path.join(vcpkg_dir, 'scripts', 'buildsystems',
                                 'vcpkg.cmake')
        os.makedirs(os.path.dirname(toolchain), exist_ok=True)
        with open(toolchain, 'w', encoding='utf-8') as handle:
            handle.write('')
        vcpkg = os.path.join(vcpkg_dir, 'vcpkg.exe')

        build_dir = os.path.join(self.temp_dir, self.VERSION,
                                 'recipe-test', 'consumer')
        exe = os.path.join(build_dir, 'Release', 'test_package.exe')
        os.makedirs(os.path.dirname(exe), exist_ok=True)
        with open(exe, 'wb') as handle:
            handle.write(b'')

        install_root = os.path.join(self.temp_dir, 'root')
        with mock.patch.object(release, 'DIST_DIR', self.temp_dir), \
                mock.patch.object(release.shutil, 'which',
                                  return_value='C:/cmake/cmake.exe'), \
                mock.patch.object(release, '_run_step', side_effect=self._step), \
                mock.patch.object(release, '_run_command',
                                  side_effect=self._call), \
                contextlib.redirect_stdout(self.stdout), \
                contextlib.redirect_stderr(self.stderr):
            ok = release._verify_consumer(self.VERSION, 'x64-windows-static',
                                          install_root, vcpkg)

        self.assertTrue(ok)
        configure = ' '.join(self.commands[0])
        self.assertIn('-DCMAKE_TOOLCHAIN_FILE=' + toolchain, configure)
        self.assertIn('-DVCPKG_INSTALLED_DIR=' + install_root, configure)
        self.assertIn('-DVCPKG_TARGET_TRIPLET=x64-windows-static', configure)
        self.assertIn('--build', self.commands[1])
        self.assertIn('--config', self.commands[1])
        # 消费端必须真的运行一次，并检查退出码
        self.assertEqual(self.commands[2], [exe])

    def test_conan_is_skipped_without_conan(self):
        with mock.patch.object(release.shutil, 'which', return_value=None), \
                contextlib.redirect_stdout(self.stdout):
            code = release._flow_conan_test(self.VERSION, 'x64')
        self.assertEqual(code, 0)
        self.assertIn('conan', self.stdout.getvalue())

    def test_conan_create_uses_mapped_arch(self):
        def which(name):
            return 'C:/tools/%s.exe' % name

        with mock.patch.object(release.shutil, 'which', side_effect=which), \
                mock.patch.object(release, '_conan_skia_paths',
                                  return_value=('C:/skia', 'llvm.arm64.release')), \
                mock.patch.object(release, '_vswhere_msvc_env', return_value={}), \
                mock.patch.object(release, '_run_step', side_effect=self._step), \
                contextlib.redirect_stdout(self.stdout):
            code = release._flow_conan_test(self.VERSION, 'arm64')

        self.assertEqual(code, 0)
        cmd = ' '.join(self.commands[0])
        self.assertIn('create', cmd)
        self.assertIn('--version=' + self.VERSION, cmd)
        self.assertIn('arch=armv8', cmd)
        self.assertIn('build_type=Release', cmd)

    def test_conan_is_skipped_without_skia_env(self):
        def which(name):
            return 'C:/tools/%s.exe' % name

        with mock.patch.object(release.shutil, 'which', side_effect=which), \
                mock.patch.object(release, '_conan_skia_paths',
                                  return_value=(None, None)), \
                contextlib.redirect_stdout(self.stdout):
            code = release._flow_conan_test(self.VERSION, 'x64')
        self.assertEqual(code, 0)
        self.assertEqual(self.commands, [])
        self.assertIn('NIM_DUILIB_SKIA_ROOT', self.stdout.getvalue())

    def test_conan_skia_is_detected_from_sibling_tree(self):
        """没设环境变量时按仓库同级的 ../skia 与约定变体名探测（相对路径）。"""
        repo = os.path.join(self.temp_dir, 'repo')
        os.makedirs(os.path.join(self.temp_dir, 'skia', 'out',
                                 'llvm.x64.release'))
        with mock.patch.object(release, 'REPO_ROOT', repo), \
                mock.patch.dict(os.environ, {'NIM_DUILIB_SKIA_ROOT': '',
                                             'NIM_DUILIB_SKIA_VARIANT': ''}):
            root, variant = release._conan_skia_paths('x64')
        self.assertEqual(root, os.path.abspath(
            os.path.join(self.temp_dir, 'skia')))
        self.assertEqual(variant, 'llvm.x64.release')

    def test_msvc_env_is_empty_when_cl_is_available(self):
        """cl 已在 PATH 时不需要构造额外环境（空字典表示“无需改动”）。"""
        with mock.patch.object(release.shutil, 'which',
                               return_value='C:/msvc/cl.exe'):
            self.assertEqual(release._vswhere_msvc_env(), {})

    def test_skip_flag_defaults_off(self):
        parser = release.build_parser()
        self.assertFalse(parser.parse_args(['flow']).skip_recipe_test)
        self.assertTrue(parser.parse_args(
            ['flow', '--skip-recipe-test']).skip_recipe_test)


class VariantArchiveFallbackTest(_TempDirTest):
    """打包重跑：包名不是预测名（DLL/MinGW 变体）时也能挑回本次变体的归档。"""

    VERSION = '1.0.2026.1229'

    def _touch(self, name):
        path = os.path.join(self.temp_dir, name)
        with open(path, 'wb') as handle:
            handle.write(b'zip')
        return path

    def test_picks_the_same_variant_only(self):
        sdk = self._touch('nim_duilib-%s-win-x64-dll.zip' % self.VERSION)
        examples = self._touch(
            'nim_duilib-%s-win-x64-dll-examples.zip' % self.VERSION)
        self._touch('nim_duilib-1.0.2026.1020-win-x64.zip')
        self._touch('nim_duilib-%s-win-x64-dll.7z' % self.VERSION)
        # flow 只出 Release 包：手工打的 Debug 包不应被当成 flow 的产物
        self._touch('nim_duilib-%s-win-x64-debug.zip' % self.VERSION)

        self.assertEqual(
            release._existing_variant_archives(self.temp_dir, self.VERSION,
                                               False, []),
            [sdk])
        self.assertEqual(
            release._existing_variant_archives(self.temp_dir, self.VERSION,
                                               True, []),
            [examples])
        # 已经收集过的归档不再重复返回
        self.assertEqual(
            release._existing_variant_archives(self.temp_dir, self.VERSION,
                                               False, [sdk]),
            [])


class SevenZipConvertTest(_TempDirTest):
    """zip → 固实 7z：参数、完整性校验、删除 zip、缺工具与复用已有 7z。"""

    ROOT = 'nim_duilib-1.0.2026.1229-win-x64'

    def _make_zip(self, name=None):
        path = os.path.join(self.temp_dir, name or (self.ROOT + '.zip'))
        with zipfile.ZipFile(path, 'w') as archive:
            archive.writestr(self.ROOT + '/MANIFEST.txt', 'x')
        return path

    def test_find_7z_prefers_env_path(self):
        tool = os.path.join(self.temp_dir, '7z.exe')
        with open(tool, 'wb') as handle:
            handle.write(b'')
        with mock.patch.dict(os.environ, {'7Z_PATH': tool}):
            self.assertEqual(release._find_7z(), tool)

    def test_convert_uses_solid_params_and_removes_zip(self):
        archive = self._make_zip()
        dest = os.path.splitext(archive)[0] + '.7z'
        commands = []

        def command(cmd, cwd=None):
            commands.append([str(part) for part in cmd])
            # dest 在 `7z a <参数> <dest> <根目录>` 里是倒数第二个参数
            with open(cmd[-2], 'wb') as handle:
                handle.write(b'7z')
            return 0

        with mock.patch.object(release, '_run_command', side_effect=command), \
                mock.patch.object(release, '_run_quiet', return_value=0), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            ok = release._convert_to_7z('7z.exe', archive, dest)

        self.assertTrue(ok)
        self.assertTrue(os.path.isfile(dest))
        self.assertFalse(os.path.exists(archive))
        joined = ' '.join(commands[0])
        self.assertIn('-t7z', joined)
        self.assertIn('-m0=lzma2', joined)
        self.assertIn('-mx=9', joined)
        self.assertIn('-ms=on', joined)
        # 压缩的是解包后的根目录名，保持单根布局
        self.assertEqual(commands[0][-1], self.ROOT)

    def test_failed_integrity_check_keeps_zip(self):
        archive = self._make_zip()
        dest = os.path.splitext(archive)[0] + '.7z'

        def command(cmd, cwd=None):
            del cmd, cwd
            return 0

        with mock.patch.object(release, '_run_command', side_effect=command), \
                mock.patch.object(release, '_run_quiet', return_value=1), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            ok = release._convert_to_7z('7z.exe', archive, dest)

        self.assertFalse(ok)
        self.assertTrue(os.path.exists(archive))

    def test_missing_7z_tool_fails_with_hint(self):
        archive = self._make_zip()
        stderr = io.StringIO()
        with mock.patch.object(release, '_find_7z', return_value=None), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            result = release._flow_7z([archive], False)
        self.assertIsNone(result)
        self.assertIn('--skip-7z', stderr.getvalue())

    def test_existing_7z_is_reused_when_zip_is_gone(self):
        archive = self._make_zip()
        dest = os.path.splitext(archive)[0] + '.7z'
        os.remove(archive)
        with open(dest, 'wb') as handle:
            handle.write(b'7z')
        stdout = io.StringIO()
        with mock.patch.object(release, '_find_7z',
                               return_value='C:/7-Zip/7z.exe'), \
                mock.patch.object(release, '_seven_zip_ok', return_value=True), \
                contextlib.redirect_stdout(stdout), \
                contextlib.redirect_stderr(io.StringIO()):
            result = release._flow_7z([archive], False)
        self.assertEqual(result, [dest])
        self.assertIn('复用已转换的 7z', stdout.getvalue())

    def test_broken_7z_is_not_reused(self):
        """复用前必须 7z t 通过：坏文件直接报错，不当作已完成。"""
        archive = self._make_zip()
        dest = os.path.splitext(archive)[0] + '.7z'
        os.remove(archive)
        with open(dest, 'wb') as handle:
            handle.write(b'broken')
        stderr = io.StringIO()
        with mock.patch.object(release, '_find_7z',
                               return_value='C:/7-Zip/7z.exe'), \
                mock.patch.object(release, '_seven_zip_ok', return_value=False), \
                contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(stderr):
            result = release._flow_7z([archive], False)
        self.assertIsNone(result)
        self.assertIn('未通过完整性校验', stderr.getvalue())

    def test_dry_run_only_prints_the_command(self):
        archive = self._make_zip()
        stdout = io.StringIO()
        with mock.patch.object(release, '_find_7z',
                               return_value='C:/7-Zip/7z.exe'), \
                mock.patch.object(release, '_run_command') as command, \
                contextlib.redirect_stdout(stdout), \
                contextlib.redirect_stderr(io.StringIO()):
            result = release._flow_7z([archive], True)
        command.assert_not_called()
        self.assertEqual(result, [os.path.splitext(archive)[0] + '.7z'])
        self.assertIn('-t7z', stdout.getvalue())
        self.assertTrue(os.path.exists(archive))


class PortManifestVersionTest(_TempDirTest):
    """vcpkg.json：换版本时 port-version 归 0，同版本重发时按基线递增。"""

    MANIFEST = '{\n  "name": "nim-duilib",\n  "version-string": "%s",\n  "port-version": %d\n}\n'
    VERSIONS = '{"versions": [{"version-string": "%s", "port-version": %d, "git-tree": "x"}]}'

    def _setup(self, version, port_version, baseline_version, baseline_rev=None):
        os.makedirs(os.path.join(self.temp_dir, 'versions', 'n-'))
        manifest = os.path.join(self.temp_dir, 'vcpkg.json')
        with open(manifest, 'w', encoding='utf-8') as handle:
            handle.write(self.MANIFEST % (version, port_version))
        if baseline_rev is not None:
            path = os.path.join(self.temp_dir, 'versions', 'n-',
                                'nim-duilib.json')
            with open(path, 'w', encoding='utf-8') as handle:
                handle.write(self.VERSIONS % (baseline_version, baseline_rev))
        return manifest

    def _run(self, manifest, target):
        with mock.patch.object(release, 'REPO_ROOT', self.temp_dir), \
                mock.patch.object(release, 'PORT_MANIFEST_PATH', manifest), \
                mock.patch.object(release, 'VERSIONS_DIR', 'versions/'), \
                contextlib.redirect_stdout(io.StringIO()):
            return release._update_port_manifest(target)

    def _read(self, manifest):
        with open(manifest, encoding='utf-8') as handle:
            return handle.read()

    def test_new_version_resets_port_version(self):
        manifest = self._setup('1.0.2026.1225', 3, '1.0.2026.1225', 3)
        self.assertTrue(self._run(manifest, '1.0.2026.1229'))
        text = self._read(manifest)
        self.assertIn('"version-string": "1.0.2026.1229"', text)
        self.assertIn('"port-version": 0', text)

    def test_same_version_bumps_port_version(self):
        manifest = self._setup('1.0.2026.1229', 0, '1.0.2026.1229', 1)
        self.assertTrue(self._run(manifest, '1.0.2026.1229'))
        self.assertIn('"port-version": 2', self._read(manifest))

    def test_same_version_is_idempotent(self):
        manifest = self._setup('1.0.2026.1229', 0, '1.0.2026.1229', 1)
        self.assertTrue(self._run(manifest, '1.0.2026.1229'))
        first = self._read(manifest)
        self.assertTrue(self._run(manifest, '1.0.2026.1229'))
        self.assertEqual(self._read(manifest), first)

    def test_recorded_port_version_kept_when_tree_matches(self):
        manifest = self._setup('1.0.2026.1229', 2, '1.0.2026.1229', 2)
        with mock.patch.object(release.vcpkg_versions, 'port_tree',
                               return_value='x'):
            self.assertTrue(self._run(manifest, '1.0.2026.1229'))
        self.assertIn('"port-version": 2', self._read(manifest))


if __name__ == '__main__':
    unittest.main()
