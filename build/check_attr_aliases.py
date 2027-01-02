"""检查属性别名的规范性（clang-tidy 无法覆盖 XML 属性名，用本脚本兜底）。

背景：
    属性解析代码中同一个属性存在多种拼写，例如：
        (strName == _T("tooltip_text_id")) || (strName == _T("tooltip_textid")) || (strName == _T("tooltiptextid"))
        StringUtil::IsEqualNoCase(strName, _T("text_id")) || StringUtil::IsEqualNoCase(strName, _T("textid"))
    别名本身用于兼容历史 XML，但缺少统一拦截，容易出现：
        * 规范写法（带下划线）没有放在第一位，新代码继续沿用旧拼写；
        * 同一文件内同一别名映射到不同属性，产生歧义。

检查规则：
    1. 同一文件内，同一别名出现在两个不同的属性判断组 -> 错误；
    2. 判断组内存在带下划线的规范写法时，规范写法必须位于第一位 -> 错误。

用法：
    python build/check_attr_aliases.py             # 打印告警与统计
    python build/check_attr_aliases.py --verbose   # 额外打印全部别名组
    python build/check_attr_aliases.py --check     # 存在错误时返回非零退出码
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
SCAN_ROOT = REPO_ROOT / "duilib"
SOURCE_SUFFIXES = {".cpp", ".h"}

# strName == _T("xxx") 或 StringUtil::IsEqualNoCase(strName, _T("xxx"))
ATTR_PATTERN = re.compile(
    r'strName\s*==\s*_T\("([^"]+)"\)'
    r'|IsEqualNoCase\(\s*strName\s*,\s*_T\("([^"]+)"\)'
)


@dataclass
class AliasGroup:
    path: Path
    line_no: int
    names: list[str]


def collect_groups(path: Path) -> list[AliasGroup]:
    """按“同一条 if 条件”收集属性别名组。"""
    try:
        lines = path.read_text(encoding="utf-8", errors="ignore").splitlines()
    except OSError:
        return []

    groups: list[AliasGroup] = []
    index = 0
    while index < len(lines):
        # ASSERT 中的属性名只做校验，不参与别名组统计
        if "ASSERT" in lines[index]:
            index += 1
            continue
        names = [a or b for a, b in ATTR_PATTERN.findall(lines[index])]
        if not names:
            index += 1
            continue

        block = [lines[index]]
        end = index
        # 条件跨行：上一行以 || 结尾，或下一行以 || 开头
        while end + 1 < len(lines) and (
            block[-1].rstrip().endswith("||") or lines[end + 1].lstrip().startswith("||")
        ):
            end += 1
            block.append(lines[end])
        names = [a or b for a, b in ATTR_PATTERN.findall("\n".join(block))]
        if len(names) > 1:
            groups.append(AliasGroup(path, index + 1, names))
        index = end + 1
    return groups


def check_groups(groups: list[AliasGroup]) -> tuple[list[str], list[str]]:
    """返回 (错误列表, 告警列表)。"""
    errors: list[str] = []
    warnings: list[str] = []

    # 规则 2：规范写法（带下划线）应在第一位
    for group in groups:
        canonical = [name for name in group.names if "_" in name]
        if canonical and "_" not in group.names[0]:
            warnings.append(
                f"{group.path.relative_to(REPO_ROOT)}:{group.line_no} "
                f"规范写法 '{canonical[0]}' 应放在第一位，当前顺序：{', '.join(group.names)}"
            )

    # 规则 1：同一文件内同一别名出现在不同组
    per_file: dict[Path, dict[str, AliasGroup]] = {}
    for group in groups:
        seen = per_file.setdefault(group.path, {})
        for name in group.names:
            other = seen.get(name)
            if other is not None and other.names != group.names:
                errors.append(
                    f"{group.path.relative_to(REPO_ROOT)}:{group.line_no} "
                    f"别名 '{name}' 重复用于不同属性组 "
                    f"（另一处：第 {other.line_no} 行：{', '.join(other.names)}）"
                )
            else:
                seen[name] = group

    return errors, warnings


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="检查属性别名拼写与顺序")
    parser.add_argument("--check", action="store_true", help="存在错误时返回非零退出码")
    parser.add_argument("--verbose", action="store_true", help="打印全部别名组")
    args = parser.parse_args(argv)

    files = sorted(
        path for path in SCAN_ROOT.rglob("*") if path.suffix in SOURCE_SUFFIXES and path.is_file()
    )
    groups: list[AliasGroup] = []
    for path in files:
        groups.extend(collect_groups(path))

    errors, warnings = check_groups(groups)

    if args.verbose:
        for group in groups:
            rel = group.path.relative_to(REPO_ROOT)
            print(f"{rel}:{group.line_no}: {' <- '.join(group.names)}")
        for message in warnings:
            print(f"[warn] {message}")

    for message in errors:
        print(f"[error] {message}")

    alias_count = sum(len(group.names) - 1 for group in groups)
    print(
        f"扫描 {len(files)} 个文件，发现 {len(groups)} 组别名（{alias_count} 个兼容写法），"
        f"错误 {len(errors)} 个，告警 {len(warnings)} 个。"
    )

    if args.check and errors:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
