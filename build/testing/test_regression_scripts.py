"""包管理器回归脚本的纯逻辑单元测试。

不触发真实编译/网络，覆盖工程模板生成、baseline 合并与回归脚本的辅助逻辑：

    python3 build/testing/test_regression_scripts.py
"""

import json
import os
import sys
import tempfile
import unittest
from pathlib import Path

TESTING_DIR = os.path.dirname(os.path.abspath(__file__))
BUILD_DIR = os.path.dirname(TESTING_DIR)
for _path in (BUILD_DIR, TESTING_DIR):
    if _path not in sys.path:
        sys.path.insert(0, _path)

import nuget_consumer_regression as nuget_reg  # noqa: E402
import vcpkg_registry_regression as vcpkg_reg  # noqa: E402


class NuGetRegressionScriptTests(unittest.TestCase):

    def test_platform_and_pe_machine_mapping(self):
        self.assertEqual(nuget_reg._platform_name("x86"), "Win32")
        self.assertEqual(nuget_reg._platform_name("x64"), "x64")
        self.assertEqual(nuget_reg._platform_name("arm64"), "ARM64")
        self.assertEqual(nuget_reg._expected_pe_machine("x86"), 0x014C)
        self.assertEqual(nuget_reg._expected_pe_machine("x64"), 0x8664)
        self.assertEqual(nuget_reg._expected_pe_machine("arm64"), 0xAA64)

    def test_project_xml_contains_native_nuget_settings(self):
        xml = nuget_reg._project_xml(
            "nim_duilib.win-x86.debug", "1.0.2026.1230", "Win32")
        self.assertIn("<NuGetTargetMoniker>native,Version=v0.0</NuGetTargetMoniker>", xml)
        self.assertIn("<RestoreProjectStyle>PackageReference</RestoreProjectStyle>", xml)
        self.assertIn('<PackageReference Include="nim_duilib.win-x86.debug">', xml)
        self.assertIn("<Version>1.0.2026.1230</Version>", xml)
        self.assertIn("<NimDuilibCopyResources>1</NimDuilibCopyResources>", xml)
        self.assertIn(r"$(VCTargetsPath)\Microsoft.Cpp.targets", xml)
        self.assertIn("Debug|Win32", xml)
        self.assertIn("Release|Win32", xml)

    def test_nuget_config_uses_only_local_feed(self):
        xml = nuget_reg._nuget_config_xml(Path(r"E:\work\feed"))
        self.assertIn("<clear />", xml)
        self.assertIn(r'<add key="local" value="E:\work\feed" />', xml)


class VcpkgRegressionScriptTests(unittest.TestCase):

    def test_merge_baseline_keeps_official_ports(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            official = root / "official.json"
            repo = root / "repo.json"
            output = root / "out" / "baseline.json"
            official.write_text(json.dumps({
                "default": {
                    "zlib": {"baseline": "1.3.1", "port-version": 1},
                    "nim-duilib": {"baseline": "1.0.0", "port-version": 1},
                }
            }), encoding="utf-8")
            repo.write_text(json.dumps({
                "default": {
                    "nim-duilib": {"baseline": "1.0.2026.1230", "port-version": 3},
                }
            }), encoding="utf-8")
            vcpkg_reg.merge_baseline(official, repo, output)
            merged = json.loads(output.read_text(encoding="utf-8"))
            self.assertEqual(merged["default"]["zlib"],
                             {"baseline": "1.3.1", "port-version": 1})
            self.assertEqual(merged["default"]["nim-duilib"],
                             {"baseline": "1.0.2026.1230", "port-version": 3})
            self.assertNotIn("\r\n", output.read_bytes().decode("utf-8"))

    def test_current_versions_has_matching_entry(self):
        _field, version, revision = vcpkg_reg._manifest_version()
        tree = vcpkg_reg._expected_tree(version, revision)
        self.assertRegex(tree, r"^[0-9a-f]{40}$")

    def test_cmake_arch_args(self):
        self.assertEqual(vcpkg_reg._cmake_arch_args("x64-windows-static"), ["-A", "x64"])
        self.assertEqual(vcpkg_reg._cmake_arch_args("x86-windows-static"), ["-A", "Win32"])
        self.assertEqual(vcpkg_reg._cmake_arch_args("arm64-windows-static"), ["-A", "ARM64"])
        with self.assertRaises(vcpkg_reg.RegressionError):
            vcpkg_reg._cmake_arch_args("riscv64-linux")


if __name__ == "__main__":
    unittest.main()
