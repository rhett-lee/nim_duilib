# 构建系统依赖获取加固方案 / Build Dependency Fetch Hardening Plan

> 状态：S1 已完成（2026-12-27；2026-12-28 补齐两项遗留验证：CMake 侧负向校验、
> doctor 断网耗时）；S2 **未开始**；S3 明确不做（2026-12-28 核对）
> 范围：`build/build.py` + `cmake/duilib_deps*.cmake` + `cmake/third_party_versions.json`
> 不在范围：预编译 Skia 分发、CEF 获取改造、包管理器（vcpkg）路线

**Executive summary** — `nim_duilib` 的构建系统已经能自举 Skia 与 SDL3（clone →
patch → gn/ninja 或 CMake → stamp 复用）。真正缺的不是功能，而是韧性：依赖获取只有
`git clone` 一条通道，没有归档下载、没有可校验的补丁哈希、`doctor` 也不探测网络。
本方案分两阶段补齐：S1 做「预检 + 哈希校验」（低风险），S2 做「归档优先的下载通道 +
全局镜像 + 下载缓存」（中风险）。两阶段完成后，网络不稳的环境也能在 1 分钟内得到
明确结论，而不是在 `git clone` 上静默卡 20 分钟。

---

## 1. 现状盘点 / Current state

构建系统的依赖自举能力（均已实现，本方案不改其设计）：

| 能力 | 实现位置 | 说明 |
| :--- | :--- | :--- |
| 统一入口 | `build/build.py` | `build` / `deps` / `doctor` / `test` / `pack` / `clean` |
| 版本清单 | `cmake/third_party_versions.json` | `repo` + `refs`（commit/tag/branch）+ `patchDir` + `patchZip` + `retry` |
| Skia 源码获取 | `duilib_deps_run.cmake:_duilib_clone` | commit 走 `--filter=blob:none --no-checkout` + `fetch --depth 1`；tag/branch 走 `--depth 1 --branch` |
| Skia 补丁 | `build/skia_patch/*.src.zip` | 1.6 MB，含 `BUILD.gn`、`gn/` 工具链、`bin/gn.exe`、`bin/ninja.exe`、已改源文件；内部 `SHA1.txt` 与清单 commit 对齐 |
| Skia 编译 | `duilib_deps_run.cmake` | `gn gen` + `ninja -j N` → `out/<variant>`，变体命名集中在 `duilib_skia_variants.cmake` |
| Skia 复用 | `out/<variant>/.duilib-ref` | stamp 含 ref/变体/CRT/平台 + 补丁键，命中即跳过；另有"迁移采纳"分支 |
| SDL3 | `duilib_deps_run.cmake` | 同样 clone + CMake 构建 + 安装到 `<SDL3>/<variant>`，`.duilib-sdl` stamp |
| 下载能力 | `duilib_download.cmake` | curl（断点续传）→ wget（`--start-pos`）→ `file(DOWNLOAD)`；统一重试；`sha1`/`sha256` 校验 |
| 可诊断 | `deps --dry-run` | 只打印将要执行的 `gn gen` / `ninja` / `cmake` 命令 |
| 环境自检 | `build.py:cmd_doctor` | 平台 / Python / 仓库路径 / CMake / 生成器 / ninja |

关键结论：`duilib_download.cmake` 已经具备完整的"下载 + 续传 + 重试 + 哈希校验"能力，
**CEF 已经在用**。所以 S2 不需要新写下载器，只需要把 Skia/SDL3 的获取路径接到它上面。

---

## 2. 短板 / Gaps

按严重度排序，H-1 ~ H-3 是本方案范围。

| 编号 | 短板 | 证据 | 影响 |
| :--- | :--- | :--- | :--- |
| H-1 | 依赖获取只有 git 一条通道 | `_duilib_clone` 内只有 `git clone` / `git fetch` | GitHub 直连不稳时（实测 HTTP 000）完全阻塞；`gh-proxy` 之类镜像只能靠手改 `-DDUILIB_SKIA_REPO` |
| H-2 | 补丁归档无自身哈希 | `_duilib_skia_patch_verify` 只解出内部 `SHA1.txt` 比对 commit | zip 被截断/替换时无法发现，错误会推迟到 `gn gen` 甚至链接期 |
| H-3 | `doctor` 不探测网络与磁盘 | `cmd_doctor` 只查工具链 | 环境问题无法在 1 分钟内暴露，用户只能看到 `git clone` 长时间无输出 |
| H-4 | 首次构建成本高 | 每个变体一次全量 `ninja` | 新机器首启以小时计（本方案不处理，留作 S3） |
| H-5 | CI 不编译 | `.github/workflows/ci.yml` 只跑脚本单测 | `duilib_deps_run.cmake` 的 53 KB 逻辑无端到端验证（留作 S3） |

---

## 3. 方案设计 / Design

### 3.1 清单字段扩展 / Manifest schema

`cmake/third_party_versions.json` 增加两类字段，全部可选、缺省行为与今天完全一致。

**已定决策（2026-12-27）**：归档来源用「多 URL + 严格 sha256」，镜像只做前缀拼接。

```json
{
  "schemaVersion": 2,
  "skia": {
    "default": "e46ba84356043800523c401eaec9ecfd5cb67539",
    "repo": "https://github.com/google/skia.git",
    "patchDir": "build/skia_patch",
    "registry": {
      "sha256Policy": "strict"
    },
    "refs": {
      "e46ba84356043800523c401eaec9ecfd5cb67539": {
        "type": "commit",
        "value": "e46ba84356043800523c401eaec9ecfd5cb67539",
        "patchZip": "skia.2026-10-30.src.zip",
        "patchZipSha256": "<64 位小写 hex>",
        "archive": {
          "stripComponents": 1,
          "urls": [
            { "url": "https://<自有资产>/skia-e46ba843.src.tar.gz", "sha256": "<hex>" },
            { "url": "https://github.com/google/skia/archive/e46ba843....tar.gz", "sha256": "<hex>" }
          ]
        }
      }
    }
  },
  "sdl": {
    "refs": {
      "release-3.4.18": {
        "type": "tag",
        "value": "release-3.4.18",
        "archive": {
          "stripComponents": 1,
          "urls": [
            { "url": "https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.18.tar.gz", "sha256": "<hex>" }
          ]
        }
      }
    }
  }
}
```

字段语义：

- `archive.urls`：按顺序尝试的下载源数组，实现「多源容错」，自有资产将来插到第一位即可
- 每个 `urls[]` 项**必须**带 `sha256`（`sha256Policy: strict` 下的硬约束，见 3.5）
- `stripComponents`：解压时剥离的顶层目录层数，GitHub 归档固定为 1
- `patchZipSha256`：补丁归档自身哈希，与 `patchZip` 成对出现
- `schemaVersion` 保持宽松解析：老清单（无 `archive`）继续可用

### 3.2 归档优先的获取顺序 / Fetch order

单个依赖（Skia 或 SDL3）的获取顺序，前一步成功即停止：

```text
1. 本地缓存命中         <deps-root>/.downloads/<sha256>-<basename>
2. 依次尝试 archive.urls[]  每一项：直连 → 镜像 → sha256 严格校验
3. git 直连             repo（现有 _duilib_clone 逻辑，不动）
4. git 镜像             <mirror> + repo
5. 失败                 汇总每个 URL 的失败原因（HTTP 码 / 实际 sha256），给出三条建议
```

第 2 步复用 `duilib_download.cmake:duilib_download_file`（已有续传与重试），
校验用 `duilib_verify_sha256`，不通过**删除缓存并换下一个 URL**，不在原地重试
（同一个包重下得到不同字节，重试无意义）。

### 3.3 归档解压后的目录形态 / Extracted layout

这是本方案唯一需要谨慎处理的地方：现有代码假设 `DUILIB_SKIA_ROOT` 是 git 仓库
（`_duilib_clone` 后 `_duilib_ensure_git_ref` 对齐、`_duilib_git_head` 参与 stamp、
`git stash` 保存本地修改）。归档解压出来的目录没有 `.git`，必须显式区分。

解压完成后在根目录写 `.duilib-source`，三行：

```text
ref=e46ba84356043800523c401eaec9ecfd5cb67539
archive.sha256=<64 位 hex>
source=archive
```

改造点（4 处分支，全部集中在 `duilib_deps_run.cmake`）：

| 位置 | 当前行为 | 归档模式行为 |
| :--- | :--- | :--- |
| 源码目录校验（约 777 行） | 存在但无 `.git` 直接报错 | 无 `.git` 但有 `.duilib-source` 且 `ref` 与清单一致 → 视为合法 |
| `_duilib_ensure_git_ref` 调用 | 每次都对齐 ref（`git fetch --depth 1` + checkout，旧补丁改动先 stash） | 归档模式下跳过 |
| **版本升级（清单 ref 变更）** | 自动 fetch 新 commit 并重建 | 读 `.duilib-source` 的 `ref` 与清单比对，不一致则删除旧目录并重新下载解压——无 `.git` 无法增量拉取，这是必须补的分支 |
| `_duilib_git_head` | 读 `git rev-parse HEAD` | 已能容错返回空串，无需改；但依赖它的"迁移采纳"分支需换判据 |
| "迁移采纳"分支（约 748 行） | 用 git HEAD 与清单 ref 比对，决定是否采纳已有产物 | 归档模式改为读 `.duilib-source` 的 `ref` 比对 |
| `stamp`（`_duilib_skia_stamp_value`） | 由 `ref\|ref_value\|crt\|arch` 组成，本就不含 git HEAD | 无需改动；补丁键仍由 `.duilib-patch` 提供 |

归档目录的既定约束（写进错误文案与文档）：**只读**。用户在归档源码里改文件不会
被 `git stash` 保护，`deps --force` 会删除后重新解压。需要本地改 Skia 的场景继续
用 git 通道。由此推论：归档模式下「版本升级」等价于「删除旧源码目录 + 重新下载」，
不存在增量拉取，因此升级耗时不比首次低。

### 3.4 镜像参数 / Mirror

**已定决策（2026-12-27）**：只实现「前缀拼接」一种语义。

| 入口 | 参数 | 默认值 |
| :--- | :--- | :--- |
| `build.py` | `--deps-mirror <prefix>` | 环境变量 `NIM_DUILIB_DEPS_MIRROR`，空则不用镜像 |
| CMake | `-DDUILIB_DEPS_MIRROR=<prefix>` | `$ENV{NIM_DUILIB_DEPS_MIRROR}` |

语义与 `gh-proxy` 一致：`<prefix>` 直接拼在原始绝对 URL 前，例如
`https://gh-proxy.com/https://github.com/google/skia/archive/<sha>.tar.gz`。
不引入 `{url}` 模板变量，避免与现有 `-DDUILIB_SKIA_REPO` 的覆盖式语义混淆。

这一种实现同时覆盖两类镜像：

| 镜像形态 | 前缀写法 | 是否支持 |
| :--- | :--- | :--- |
| 通用反代（gh-proxy） | `https://gh-proxy.com/` | 支持 |
| 企业仓库（Nexus / Artifactory） | `https://nexus.example.com/repository/github-remote/` | 支持（同一拼接逻辑） |
| 域名映射（gitclone 等） | 需要改写 host 与 codeload 重定向 | **不支持**，用 `-DDUILIB_SKIA_REPO` 或 git 的 `url.<base>.insteadOf` 兜底 |

### 3.5 哈希校验 / Hash verification

`sha256Policy: strict` 的硬约束：**每个 `archive.urls[]` 项都必须带 sha256**，缺失视为
清单错误（配置期即失败，文案给出重算命令）。校验失败的处置是「拒绝使用该包，继续找
下一个来源」，不是直接终止：

| 步骤 | 行为 |
| :--- | :--- |
| 下载完成 | 计算 sha256 与该项声明值比对 |
| 不匹配 | 删除缓存文件、记录失败原因（期望值 vs 实际值），换下一个 `urls[]` |
| 全部 URL 都失败 | 回退 git 通道（`_duilib_clone`） |
| git 也失败 | `FATAL_ERROR`，汇总每个 URL 的 HTTP 码与 sha256 实际值 |

这样既保证「绝不用未通过校验的包」，又不会因为 GitHub 上游重打包导致构建死锁。

| 对象 | 校验点 | 失败行为 |
| :--- | :--- | :--- |
| 下载归档 | `duilib_verify_sha256`（已有） | 换下一个 URL，见上表 |
| 补丁归档 | `_duilib_skia_patch_verify` 增加 `patchZipSha256` 比对 | `FATAL_ERROR`（补丁包不允许换源） |
| 已有 `out/` 产物 | 沿用 `.duilib-ref` stamp | 不变 |

重算命令写进错误提示：

```powershell
Get-FileHash build\skia_patch\skia.2026-10-30.src.zip -Algorithm SHA256
```

### 3.6 doctor 预检 / Diagnostics

`build.py doctor` 增加四组检查，全部只读、不写磁盘、不改退出码以外的状态：

| 组 | 检查项 | 判定 |
| :--- | :--- | :--- |
| 清单 | `refs` 完整性、`patchZip` 文件存在、`sha256` 字段齐全 | 缺失 → `[WARN]` |
| 网络 | 对 archive 直连 / 镜像 / repo 各做一次 5 秒超时的 HEAD 探测 | 全不可达 → `[WARN]` 并建议设镜像 |
| 磁盘 | 依赖根所在卷剩余空间 | < 10 GB → `[WARN]` |
| 工具 | `gn` / `ninja` / `python3` / `cmake` 版本（`cmake`/`ninja` 已有） | 缺失 → `[WARN]` |

网络探测实现约束：不引入 `requests` 等新依赖，用 `urllib.request` + `socket` 超时即可；
不重试、不下载正文（`HEAD`，远端不支持时退回 `Range: bytes=0-0`）。

---

## 4. 实施阶段 / Phases

### S1 保底：预检 + 哈希校验（低风险）

> 状态：**已完成**（2026-12-27，提交 `d4685da2`、`c1eca22a`、`b4d615cd`）。
> 与原设计的偏差：消息键实际命名为 `deps.skia_patch_sha256_mismatch` / `_hint`；doctor
> 的网络与磁盘结论复用现有 `_ok_line` / `_warn_line`，未新增 `doctor.net_*` / `doctor.disk_*`
> 键；`archive` 字段未同批加入（S2 暂缓）。
> 验证（补测后重跑，2026-12-28）：`test_build.py` 126 通过、`test_cmake_scripts.py` 74
> 通过、`doctor` 输出正常、Debug 构建通过、Python 侧负向（篡改清单 sha256）按预期失败。
> 补测记录：CMake 侧负向校验已用临时副本补齐
> （`test_cmake_scripts.py::SkiaPatchSha256VerifyTests`，3 个用例）；`doctor` 耗时已量化
> ——真实网络 8.6s、`skia.repo` 不可达时 10.8s，`_probe_url` 单次探测 5s 上限、
> 不重试（`test_build.py::DoctorNetworkProbeTests` 锁住该行为）。

改动文件：

- `cmake/third_party_versions.json`：加 `patchZipSha256`（S1）+ `archive`（S2 用，可同批加）
- `cmake/duilib_deps_run.cmake`：`_duilib_skia_patch_verify` 增加 sha256 分支
- `build/build.py`：`skia_patch_sha1` / 现有补丁校验处同批增加 sha256 分支（Python 与
  CMake 各有一份实现，键名共用 `deps.*`，必须同批改，否则两个入口行为不一致）；
  `cmd_doctor` 增加清单 / 网络 / 磁盘检查
- `cmake/i18n/messages.json`：新增 `deps.patch_zip_sha_mismatch*`、`doctor.net_*`、`doctor.disk_*`
- `build/testing/test_build.py`、`build/testing/test_cmake_scripts.py`：补对应用例

判据：断网时 `doctor` 在 1 分钟内给出可读结论；把 patch zip 改坏后 `deps` 立即失败。

### S2 韧性：归档优先 + 镜像 + 缓存（中风险）

> 状态：**未开始**（2026-12-28 核对：仓库中不存在 `_duilib_fetch_archive`、
> `_duilib_write_source_marker`、`--deps-mirror` / `DUILIB_DEPS_MIRROR`，
> `third_party_versions.json` 里 Skia/SDL3 也没有 `archive` 字段；Skia 目前仍只有
> `git clone` 一条通道。CEF 的 `archives` 字段属于既有机制，与本项无关。）
>
> 现状补充：vcpkg port 侧已用「下载 Skia 源码 + 随仓库分发的补丁归档 + sha256 校验」
> 走通（见 `Vcpkg-Integration-Gaps.md`），说明思路可行；本项要补的是
> `build.py` / CMake 这条自举通道的同等韧性。

改动文件：

- `cmake/third_party_versions.json`：`archive.urls[]` 填真实 URL 与各自 sha256，
  `sha256Policy` 设为 `strict`（每个 URL 都必须带 sha256，缺失即配置期报错）
- `cmake/duilib_deps_run.cmake`：新增 `_duilib_fetch_archive`、`_duilib_source_is_git`、
  `_duilib_write_source_marker`；改造 3.3 节列的 4 处分支；`_duilib_clone` 调用点前置归档分支
- `cmake/duilib_deps.cmake` / `duilib_root_options.cmake`：`DUILIB_DEPS_MIRROR` 透传
- `build/build.py`：`--deps-mirror` 参数 + 传给 CMake
- `build/testing/`：新增 archive 通道用例（本地 `file://` 归档即可，不需要真网络）

判据：把 `skia.repo` 指向不可达地址、只提供 `archive` 时，`deps` 仍能成功；
归档缺失时自动回退 `git clone`，行为与今天一致；归档模式下清单 ref 变更时必须
删除旧目录重新下载（见第 5 节验收矩阵最后两行）。

### S3 后续（本次不做 / Out of scope）

- 预编译 Skia 产物分发（GitHub Release + `build.py deps` 优先下载）
- CI 端到端编译 job（2026-12-28 决定：vcpkg 三 triplet 的 CI 端到端也一并明确不做）
- CEF 获取改造（已用 `duilib_download.cmake`，无需动）
- 包管理器路线（vcpkg 官方 skia port 已决策关闭；实际落地方式是 port 内自编译 Skia，
  详见 `Vcpkg-Integration-Gaps.md`）

---

## 5. 验收标准 / Acceptance

脚本层（S1+S2 完成后统一跑）：

```powershell
python build/build.py doctor
python build/build.py deps --dry-run
python -m unittest discover -s build/testing -p "test_*.py"
```

构建层（Debug + Release 都必须过）：

```powershell
python build/build.py build --config Debug
python build/build.py build --config Release
```

| 场景 | 期望 |
| :--- | :--- |
| 正常网络 | `archive` 命中，Skia/SDL3 就位，Debug 与 Release 构建通过 |
| `skia.repo` 不可达 + 有 `archive` | 走归档，构建通过 |
| `archive` 与 `repo` 都不可达 | `doctor` 提前告警；`deps` 失败文案给出"配镜像 / 放缓存 / 用归档"三条建议 |
| 补丁 zip 被篡改 | `deps` 立即 `FATAL_ERROR`，提示重算命令 |
| 已有 `out/` 产物 | stamp 命中，不重新编译 Skia（回归验证：老环境不受影响） |
| 归档模式重复 `deps --force` | 删除并重新解压，结果可复现 |
| **归档模式下清单 ref 变更** | 检测到 `.duilib-source` 的 `ref` 与清单不一致 → 删除旧源码目录并重新下载解压；**不得**在旧源码上应用新补丁 |
| 归档模式 ref 变更的防回归 | 只换清单 ref 与 patchZip、归档 URL 仍指向旧版本时，必须重新下载或明确失败；不允许出现「继续用旧源码 + 打新补丁」的静默结果 |

---

## 6. 风险与回退 / Risks

| 风险 | 说明 | 缓解 |
| :--- | :--- | :--- |
| 归档模式打破 git 假设 | 无 `.git` 时 `stash` / HEAD 对齐 / "迁移采纳"失效 | 只用 `.duilib-source` 显式标记；未标记的目录仍按老规则报错 |
| 归档与补丁不配套 | `archive` 的 commit 与 `patchZip` 的 `SHA1.txt` 不一致 | 归档解压后仍走 `_duilib_skia_patch_verify`，不一致直接失败 |
| **GitHub archive 字节漂移** | codeload 返回的 tar.gz 不承诺字节级可复现，同一 commit 可能得到不同 sha256 | strict 校验失败即换下一个 URL，最后回退 git；长期方案是把自有资产插到 `urls` 第一位 |
| **strict 后无源可用** | 所有 URL 都不匹配时只剩 git 通道，网络差时可能全部失败 | 错误信息列出每个 URL 的期望/实际 sha256 与重算命令；配 `--deps-mirror` 增加可用源 |
| 镜像语义差异 | 有人期望"域名替换"而非"URL 拼接" | 文档写明只支持拼接；域名替换用现有 `-DDUILIB_SKIA_REPO` 或 git `insteadOf` |
| doctor 误报 | 代理环境下 HEAD 探测失败 | 只 `[WARN]` 不阻断；文案说明可用 `--deps-mirror` 复核 |
| 老环境 stamp 迁移 | dump 里没有 archive 指纹 | stamp 值新增维度只影响"是否重建"，不改产物路径 |
| 单测脆弱 | `test_build.py` 断言了清单结构 | 新增字段用"可选 + 宽松解析"，不改既有键名 |

回退方式：S1 与 S2 都通过清单字段与 CLI 参数开关，删除清单里的 `archive` /
`patchZipSha256` 即刻回到今天的 git-only 行为，无需回滚代码。

---

## 7. 双语与消息键约定 / i18n

- 新增用户可见文案沿用现有机制：中文放在 `cmake/i18n/messages.json` 的扁平键下
  （如 `deps.xxx`、`doctor.xxx`），英文由脚本侧内置映射提供（`build.py` 的 `T()`、
  CMake 的 `duilib_t` / `duilib_tf`），**两边必须同批新增**，否则会出现只显示一种语言
- CMake 与 Python 共用同一键名，保证 `build.py deps` 与
  `cmake -P duilib_deps_run.cmake` 的输出一致
- 错误文案统一三段式：现象 → 原因 → 建议（如"归档校验失败：sha256 不匹配 / 文件被
  截断或版本不对 / 删除缓存后重试"）
- 单测同步：`build/testing/test_build.py` 与 `test_cmake_scripts.py` 需覆盖新增键，
  避免文案缺一边

---

## 8. 明确的非目标 / Non-goals

- 不改 Skia 变体命名规则与 `out/<variant>` 布局
- 不改 `pack` / `release` / `test` 子命令
- 不引入新的 Python 第三方依赖
- 不改变"补丁归档随仓库提交"的现状
- 不处理 CEF 的获取与校验（已具备）

---

## 9. 待处理事项汇总 / Pending items（2026-12-28 核对）

> 只列尚未完成项；S1 的完成情况与偏差见 4.S1 的状态说明。
>
> **发版节奏（2026-12-28）**：当前不发布新 tag。本文的 S2 是发版前需要完成的工作之一
> （与包管理器文档里的“发版前置”同一条链），S2 未落地前 `build.py deps` 仍只有
> `git clone` 一条通道，网络不稳时无法给出快速失败结论。

| # | 事项 | 状态 | 说明 / 前置 |
| :--- | :--- | :--- | :--- |
| 1 | S2 归档优先的获取通道（`_duilib_fetch_archive`、`_duilib_source_is_git`、`.duilib-source` 标记） | **未开始** | 需先给 Skia/SDL3 找到稳定的 `archive.urls[]`（GitHub codeload 字节漂移风险见第 6 节） |
| 2 | S2 全局镜像 `--deps-mirror` / `DUILIB_DEPS_MIRROR` | **未开始** | 与第 1 项同批做，否则镜像无处可用 |
| 3 | S2 下载缓存与 `sha256Policy: strict` | **未开始** | 依赖第 1 项；strict 需要每个 URL 都有 sha256 |
| 4 | S2 的 archive 通道单测（本地 `file://` 归档） | **未开始** | 随第 1 项一起补 `build/testing/` 用例 |
| 5 | ~~S1 遗留：CMake 侧负向校验（篡改 sha256）未单独实测~~ **已完成**（2026-12-28） | 完成 | 夹具新增 `patch_verify` 模式，只调用 `_duilib_skia_patch_verify`，清单与归档都用临时副本：哈希一致通过、篡改 sha256 立即失败、缺 `SHA1.txt` 失败，3 个用例见 `test_cmake_scripts.py::SkiaPatchSha256VerifyTests` |
| 6 | S1 遗留：`archive` 字段未加入清单 | 随第 1 项 | 原计划与 S1 同批，实际挪到 S2 |
| 7 | ~~断网场景的 `doctor` 耗时未量化~~ **已量化**（2026-12-28） | 完成 | 真实网络 8.6s；把 `skia.repo` 换成不可路由地址后 10.8s；`_probe_url` 单次探测、5s 上限、不重试，新增 `test_build.py::DoctorNetworkProbeTests` 锁住该行为 |
| 8 | 预编译 Skia 分发、CI 端到端编译 job | **不做** | S3 明确不做；CI 端到端另见包管理器文档的决定 |
