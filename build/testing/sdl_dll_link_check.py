#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""校验 nim_duilibConfig.cmake 中「DLL 模式的 SDL3 共享库补链」分支。

直接从未改动的 Config 文件里截取该分支文本，在 cmake -P 下按六种元数据组合
运行（覆盖下列四类结论），断言 _nim_link 的取值：
  * DLL 包 + 共享 SDL3  → 追加 SDL3 导入库
  * DLL 包 + 静态 SDL3  → 不追加（旧包不能把第二份 SDL 状态带进 exe）
  * 静态包 + 共享 SDL3  → 不追加（静态模式由上游分支处理）
  * 导入库缺失          → FATAL_ERROR

用法：python build/testing/sdl_dll_link_check.py [cmake 可执行文件路径]
"""

import os
import subprocess
import sys
import tempfile

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
CONFIG = os.path.join(REPO_ROOT, 'packaging', 'cmake', 'nim_duilibConfig.cmake')

START_MARK = '# DLL 模式且 SDL3 为共享库：'
END_MARK = 'set(_nim_compile_options "")'

PREAMBLE = '''\
cmake_minimum_required(VERSION 3.18)
# 被测分支带 `AND WIN32`：显式置真，让本脚本在 Linux/macOS 主机上同样能验证
# “DLL 包 + 共享 SDL3”的补链行为（WIN32 在 -P 模式下按宿主取值）。
set(WIN32 TRUE)
set(NIM_DUILIB_PACKAGE_IS_DLL %(is_dll)s)
set(NIM_DUILIB_PACKAGE_HAS_SDL %(has_sdl)s)
set(NIM_DUILIB_PACKAGE_SDL_KIND "%(sdl_kind)s")
set(NIM_DUILIB_PACKAGE_TOOLCHAIN "%(toolchain)s")
set(nim_duilib_LIB_DIR "%(lib_dir)s")
set(_nim_link "")
'''

EPILOGUE = '''
string(REPLACE ";" "|" _nim_link_text "${_nim_link}")
message(STATUS "LINK=${_nim_link_text}")
'''


def extract_block():
    with open(CONFIG, 'r', encoding='utf-8') as handle:
        text = handle.read()
    start = text.find(START_MARK)
    if start < 0:
        raise SystemExit('未找到分支起始标记：%s' % START_MARK)
    end = text.find(END_MARK, start)
    if end < 0:
        raise SystemExit('未找到分支结束标记：%s' % END_MARK)
    return text[start:end]


def run_case(block, work_dir, is_dll, has_sdl, sdl_kind, toolchain,
             make_import_lib, cmake_cmd='cmake'):
    lib_dir = os.path.join(work_dir, 'lib')
    os.makedirs(lib_dir, exist_ok=True)
    name = ('libSDL3.dll.a' if toolchain == 'mingw' else 'SDL3.lib')
    path = os.path.join(lib_dir, name)
    if make_import_lib:
        with open(path, 'wb') as handle:
            handle.write(b'')
    elif os.path.isfile(path):
        os.remove(path)
    script = os.path.join(work_dir, 'case.cmake')
    with open(script, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write(PREAMBLE % {
            'is_dll': '1' if is_dll else '0',
            'has_sdl': '1' if has_sdl else '0',
            'sdl_kind': sdl_kind,
            'toolchain': toolchain,
            'lib_dir': lib_dir.replace('\\', '/'),
        })
        handle.write(block)
        handle.write(EPILOGUE)
    proc = subprocess.run([cmake_cmd, '-P', script],
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out = proc.stdout.decode('utf-8', 'replace')
    link = ''
    for line in out.splitlines():
        if 'LINK=' in line:
            link = line.split('LINK=', 1)[1].strip()
    return proc.returncode, link, out


def main(cmake_cmd='cmake', verbose=True):
    block = extract_block()
    failures = []
    with tempfile.TemporaryDirectory(prefix='sdl_dll_link_') as tmp:
        cases = (
            # (说明, is_dll, has_sdl, sdl_kind, toolchain, 造导入库, 期望结果)
            ('DLL 包 + 共享 SDL3（MSVC）', True, True, 'shared', 'msvc',
             True, 'ok', 'SDL3.lib'),
            ('DLL 包 + 共享 SDL3（MinGW）', True, True, 'shared', 'mingw',
             True, 'ok', 'libSDL3.dll.a'),
            ('DLL 包 + 静态 SDL3', True, True, 'static', 'msvc',
             True, 'ok', ''),
            ('静态包 + 共享 SDL3', False, True, 'shared', 'msvc',
             True, 'ok', ''),
            ('DLL 包 + 无 SDL', True, False, '', 'msvc',
             True, 'ok', ''),
            ('DLL 包 + 共享 SDL3 缺导入库', True, True, 'shared', 'msvc',
             False, 'error', ''),
        )
        for index, case in enumerate(cases):
            label, is_dll, has_sdl, kind, toolchain, make_lib, want, want_link = case
            case_dir = os.path.join(tmp, 'case%d' % index)
            os.makedirs(case_dir, exist_ok=True)
            code, link, out = run_case(block, case_dir, is_dll, has_sdl, kind,
                                       toolchain, make_lib, cmake_cmd)
            if want == 'error':
                ok = code != 0 and '缺少导入库' in out
            else:
                # 追加的是绝对路径，比较文件名即可
                names = [os.path.basename(item) for item in link.split('|') if item]
                ok = code == 0 and '|'.join(names) == want_link
            if not ok:
                failures.append('%s：期望 %s/%r，实际 rc=%d link=%r\n%s'
                                % (label, want, want_link, code, link, out))
            elif verbose:
                print('PASS  %s' % label)

    if failures:
        for item in failures:
            print('FAIL  %s' % item)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else 'cmake'))
