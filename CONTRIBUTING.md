# 贡献指南

[English](CONTRIBUTING.en.md)

感谢你愿意参与 nim_duilib。本文说明提问、反馈缺陷、提交代码与文档时需要遵守的约定，目的是让沟通与评审成本尽量低。参与本项目即表示你同意遵守[行为准则](CODE_OF_CONDUCT.md)。

## 1. 先选对渠道

| 你想做的事 | 去哪里 |
| :--- | :--- |
| 用法疑问、选型建议、经验分享 | [Discussions](https://github.com/rhett-lee/nim_duilib/discussions) |
| 可复现的缺陷 | [Issues](https://github.com/rhett-lee/nim_duilib/issues/new?template=bug_report.md) |
| 明确的功能需求 | [Issues](https://github.com/rhett-lee/nim_duilib/issues/new?template=feature_request.md) |
| 安全漏洞 | 按[安全策略](SECURITY.md)私密报告，不要公开提交 Issue |

提问前请先搜索已有 Issue / Discussions，并确认使用的是最新代码（缺陷可能已修复）。仓库文档索引见 [docs/Summary.md](docs/Summary.md)，构建问题先跑 `python3 build/build.py doctor`。

## 2. 开发环境与构建

环境要求与依赖安装见 [README 的“环境与依赖要求”](README.md#环境与依赖要求)，四平台共用同一条构建入口：

```bash
python3 build/build.py doctor     # 环境自检，不修改仓库
python3 build/build.py            # 默认 Release 构建（首次会编译 Skia，耗时较长）
python3 build/build.py test       # 构建脚本、文档、打包脚本的单元测试
```

Windows 在 cmd 中执行相同命令（`python3` 不可用时改用 `py -3`）。首次构建建议预留 10 GB 以上磁盘与 8 GB 以上内存，依赖缓存在仓库同级目录（可用 `--deps-root` 修改）。

**CI 会检查什么**：`.github/workflows/ci.yml` 在 ubuntu 与 windows 上运行 XML 属性别名检查（`build/check_attr_aliases.py --check`）与 `test_docs.py`、`test_build.py`、`test_pack.py`、`test_release.py`、`test_cmake_scripts.py` 五个单测模块，不编译 Skia/CEF。因此 PR 至少要保证 `python3 build/build.py test` 与上面的别名检查在本地通过。

**改到下面三处时，要同步生成物**：

- **对外头文件**：增删头文件或调整“是否对外转发”的判断，只改 [cmake/sdk_headers.json](cmake/sdk_headers.json)——`build/pack.py`（发布包）与 `cmake/duilib_install.cmake`（安装树）都读这一份，改别处会两边漂移；
- **vcpkg port**（`packaging/vcpkg/ports/nim-duilib/`）：内容一变就要提升 `vcpkg.json` 的 `port-version`，再运行 `python3 build/vcpkg_versions.py --update` 重算 `versions/` 基线；`--check` 在 git-tree 不一致时会报错；
- **Skia 补丁归档**（`build/skia_patch/*.src.zip`）：`cmake/third_party_versions.json` 里该 ref 的 `patchZipSha256` 必须同步更新，否则依赖准备与 `build.py doctor` 都会报哈希不一致。

## 3. 分支与提交

- **PR 请指向 `develop` 分支**，`main` 只用于汇集发布版本。
- 一个 PR 只做一件事：修复缺陷、新增功能、纯文档改动不要混在一起，方便评审与回滚。
- 提交信息使用 `类型(范围): 说明` 的格式，说明用中文或英文均可，与仓库历史保持一致：

  ```text
  fix(macos): 修复自绘标题栏窗口按钮点击无响应
  feat(ListCtrl): 新增单元格编辑回调
  docs(readme): 补充跨平台构建说明
  ```

  常用类型：`feat`、`fix`、`docs`、`refactor`、`perf`、`test`、`build`、`chore`。
- 不要重写已有 tag，也不要在 PR 中夹带版本号变更（版本号由维护者在发版时统一更新）。

## 4. 代码约定

- **语言标准**：C++20；新增代码需在 Windows（MSVC）与至少一个 Unix 平台（gcc 或 clang）下可编译。
- **格式与静态检查**：仓库提供 [.clang-format](.clang-format) 与 [.clang-tidy](.clang-tidy)，提交前请按配置格式化改动文件；XML 属性别名的规范性用 `python3 build/check_attr_aliases.py --check` 兜底。
- **改动范围**：只改与本次目标相关的文件，不做无关重构、不调整无关格式，避免评审噪音。
- **跨平台**：涉及平台差异的代码用现有的平台分支与宏隔离，不要在公共头文件里暴露平台私有类型。
- **依赖**：新增第三方依赖前先在 Issue / Discussions 中讨论，并说明许可证；随包分发的组件需要更新 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)。
- **兼容性**：对外头文件（`duilib/duilib.h` 的包含链）保持可被下游直接包含；修改 XML 属性名时保留历史别名，规范写法必须放在第一位。

## 5. 文档要求

- 文档位于 [docs/](docs)，索引为 [docs/Summary.md](docs/Summary.md)。
- **中英文成对**：`X.md` 与 `X.en.md` 必须同时更新，只改一种语言会被评审退回。
- 相对链接必须有效，新增或移动文档后运行 `python3 build/build.py test`（其中包含链接与中英文配对检查）。
- 新增控件或属性时，同步更新 [docs/Control.md](docs/Control.md) 与对应示例；截图放入 `docs/Images/`，并在文内补 `alt` 文本。

## 6. PR 检查清单

提交 PR 前请自查：

- [ ] PR 指向 `develop`，标题与描述说明“改了什么、为什么改”
- [ ] `python3 build/build.py test` 通过
- [ ] 至少一个平台的 Release 构建通过（Windows 或 Unix，附构建命令）
- [ ] 改动涉及的示例程序可正常运行
- [ ] 文档已中英文成对更新，链接可点击
- [ ] 没有无关格式化、无关重命名与调试残留代码
- [ ] 未包含第三方代码或素材，或已说明来源与许可证

评审意见通过 PR 评论沟通；维护者可能要求拆分 PR 或补充测试。合并后你的贡献会出现在[贡献者列表](https://github.com/rhett-lee/nim_duilib/graphs/contributors)。

## 7. 平台验证贡献

macOS arm64、Linux arm64 与 Ubuntu 之外的发行版目前没有完整验证记录（见 [README 的平台验证状态](README.md#平台验证状态)）。如果你在这些环境跑通了构建或示例，欢迎按下面的信息量提交 Issue 或 Discussion：

- 平台与发行版版本、CPU 架构
- 编译器与版本、CMake / Ninja / Python 版本
- 完整构建命令与 `python3 build/build.py doctor` 输出
- 运行了哪些示例、结果如何（附日志或截图）

“没有验证记录就不写成支持”是本项目的文档口径，请勿在文档中把未验证平台写成已支持。

## 8. 许可证

本项目使用 MIT 协议，见 [LICENSE](LICENSE)。你提交的代码默认以同一协议分发；引用第三方代码或素材时必须注明来源与许可证。
