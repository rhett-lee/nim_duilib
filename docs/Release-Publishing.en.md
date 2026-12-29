English | [简体中文](Release-Publishing.md)

# GitHub Release Guide

> Document date: 2026-12-25
> Audience: maintainers creating a Release by hand on the GitHub web UI and uploading the artifacts
> Related docs: [Release and Packaging](Release.en.md) (packaging options and package layout), [Release checklist](Release-Checklist.en.md) (local packaging steps), [GitHub project discovery plan](misc/GitHub-Project-Discovery-Plan.md) (Chinese; why a Release is needed at all)

This document only covers **what has to be prepared for a Release on GitHub and
in which order to click through it**. Packaging itself is done by
`build/release.py` and is not repeated here.

---

## 1. A Release consists of four parts

| Part | Required content | Produced by |
| :--- | :--- | :--- |
| Tag | `v<version>`, matching `duilib/duilib_version.h` (currently `v1.0.2026.1229`) | `git tag` or created on the web page |
| Title | `nim_duilib <version>`, with the date when helpful, for example `nim_duilib 1.0.2026.1229` | Manual |
| Notes (Release Notes) | Overview + change categories + download and verification + platform verification scope + known limitations | `release.py finalize` generates the body, the summary is written by hand |
| Assets | Demo package / SDK package / `SHA256SUMS.txt`, named as in section 4 | `release.py package` |

Missing any one of the four leaves new users stuck: a Release without assets is
just an announcement with a tag, and assets without a checksum file make users
install blind.

---

## 2. Before the release: what must be ready locally

### 2.1 Version number and changelogs (must be done before packaging)

- [ ] The four macros in `duilib/duilib_version.h` already carry this release's
      version (`DUILIB_VER_BUILD` written as `MMDD` with **no leading zero**, such
      as `1210`; writing `0105` would make it an octal literal)
- [ ] Both `CHANGELOG.md` and `CHANGELOG.en.md` carry the same version heading
      `## [<version>] - <YYYY-MM-DD>`, identical in both files
- [ ] The changes above are committed (`release.py check` requires that no tracked
      file has uncommitted modifications)

### 2.2 Build and package (the order must not be swapped)

```bash
# 1) 预检：版本可解析、CHANGELOG 有该版本条目、v<版本> tag 尚不存在
python3 build/release.py check

# 2) 构建（打包脚本不触发编译，必须先构建）
python3 build/build.py --config Release

# 3) 打包：先 dry-run 核对包名，再去掉 --dry-run 实际执行
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py package --config Release --arch x64

# 4) 校验并生成说明与压缩包级 SHA256
python3 build/release.py finalize
```

Once `finalize` succeeds, `dist/<version>/` should contain:

```
nim_duilib-<版本>-win-x64.zip                    # SDK 包
nim_duilib-<版本>-win-x64-examples.zip           # 体验包（不含 CEF，体积小）
nim_duilib-<版本>-win-x64-cef.zip                # SDK + CEF 运行时
nim_duilib-<版本>-win-x64-cef-examples.zip       # 完整体验包（含 CEF）
SHA256SUMS.txt                                   # 压缩包级 SHA256
RELEASE-NOTES.md                                 # 中文发布说明正文
RELEASE-NOTES.en.md                              # 英文发布说明正文
```

Which packages actually appear depends on the `package` commands you ran; the
name suffix is appended per feature enabled
(`[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`).

### 2.3 Choosing assets: at least these two

| Asset | Command | For whom |
| :--- | :--- | :--- |
| Light demo package (recommended, always upload) | `--with-examples` (no CEF) | People who want to see the UI within 3 minutes and are not writing code yet |
| SDK package (recommended, always upload) | default (no feature switches) | People about to integrate it into their own project |
| Full demo package | `--with-examples --with-cef` | People who want to try the web control |
| SDK + CEF | `--with-cef` | People who need the CEF development files |
| Debug package | `--config Debug` | Normally not published; on demand only |

CEF packages are large (hundreds of MB of runtime), so upload them only when they
are needed; when you do upload one, state in the notes that the package is large.

---

## 3. Content rules for the release notes

### 3.1 Structure (six fixed parts)

1. **One-sentence overview**: the highlight of this version, two lines at most
2. **Changes**: paste the body of `dist/<version>/RELEASE-NOTES.md` (extracted
   automatically from the matching section of `CHANGELOG.md`); do not rewrite it
   by hand, so the notes cannot drift away from the CHANGELOG
3. **Download and installation**: which package is for whom, what to run right
   after extracting, how to integrate the SDK (link to the
   [SDK guide](Release-Deployment.en.md))
4. **Platform verification scope**: list only combinations that have evidence;
   state "not verified" explicitly for platforms that have none
5. **Known limitations**: for example macOS arm64 unverified, Windows 7 needs
   `--cef-version 109`, Linux system dependencies, no CEF on FreeBSD
6. **Verification and feedback**: how to check `SHA256SUMS.txt`, and the Issue /
   Discussions entry points

### 3.2 Handling the Chinese/English pair

Put the Chinese body first and wrap the English one in a collapsible block, so
the first screen of the page does not double in length:

```markdown
## 下载 / Downloads

- 轻量体验包：`nim_duilib-<版本>-win-x64-examples.zip`（不含 CEF，解压后运行 `bin/basic.exe`）
- SDK 包：`nim_duilib-<版本>-win-x64.zip`（接入见 docs/Release-Deployment.md）
- 校验：`SHA256SUMS.txt`（`sha256sum -c SHA256SUMS.txt`）

<details>
<summary>English</summary>

- Light demo package: `...-examples.zip` (no CEF; run `bin/basic.exe` after extracting)
- SDK package: `....zip` (see docs/Release-Deployment.en.md)
- Verify: `SHA256SUMS.txt` (`sha256sum -c SHA256SUMS.txt`)

</details>
```

The English change body likewise comes from `RELEASE-NOTES.en.md` and goes into
the same `<details>` block.

### 3.3 A template you can use as is

````markdown
## 概览

<2 行以内的版本重点，例如：新增 XX 控件、修复 macOS 标题栏点击无响应>

## 变更

<粘贴 dist/<版本>/RELEASE-NOTES.md 正文>

## 下载与安装

- **Windows 轻量体验包**：`nim_duilib-<版本>-win-x64-examples.zip`
  解压后运行 `bin\basic.exe`；其余示例见 `bin\` 目录
- **SDK 包（Windows x64）**：`nim_duilib-<版本>-win-x64.zip`
  CMake：`find_package(nim_duilib CONFIG REQUIRED)`；VS：导入包内
  `msvc\nim_duilib.targets`，详见 [SDK 使用说明](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Release-Deployment.md)
- **从源码构建**：`git clone` → `python3 build/build.py`（首次需编译 Skia，
  建议 10 GB 磁盘 / 8 GB 内存）

## 平台验证状态

| 平台 | 状态 |
| :--- | :--- |
| Windows 10/11 x64 | 已验证（VS 2022/2026） |
| Windows 7 x64 | 已验证（CEF 109） |
| macOS x64 | 已验证 |
| Linux x64 | 已验证（Ubuntu；其余发行版待确认） |
| FreeBSD x64 | 已验证 |
| macOS arm64 / Linux arm64 | 未验证 |

## 已知限制

- macOS arm64 与 Linux arm64 无验证记录，不承诺可用
- Windows 7 使用网页控件需 `--cef-version 109` 构建；CEF 156 要求 Windows 10+
- FreeBSD 与 MinGW 不支持 CEF
- macOS 的 CEF 开发文件不随 SDK 包，需从源码树构建

## 校验与反馈

```bash
sha256sum -c SHA256SUMS.txt
```

- 缺陷与需求：<https://github.com/rhett-lee/nim_duilib/issues>
- 用法讨论：<https://github.com/rhett-lee/nim_duilib/discussions>

<details>
<summary>English</summary>

## Overview

<2-line summary>

## Changes

<paste dist/<version>/RELEASE-NOTES.en.md body>

## Downloads

- Light demo package: `nim_duilib-<version>-win-x64-examples.zip` — run `bin\basic.exe`
- SDK (Windows x64): `nim_duilib-<version>-win-x64.zip` — see docs/Release-Deployment.en.md
- Build from source: `python3 build/build.py` (first build compiles Skia)

## Platform verification

Verified: Windows 7 x64 (CEF 109), Windows 10/11 x64, macOS x64, Linux x64 (Ubuntu),
FreeBSD x64. Not verified: macOS arm64, Linux arm64, Linux distributions other than Ubuntu.

## Known limitations

- No verification records for macOS arm64 / Linux arm64
- Windows 7 web controls require `--cef-version 109`; CEF 156 needs Windows 10+
- CEF is not supported on FreeBSD or MinGW
- macOS CEF development files are not shipped in the SDK package

## Verify

```bash
sha256sum -c SHA256SUMS.txt
```

</details>
````

The `<version>` and `<paste ...>` placeholders in the template must be replaced;
read the notes through before publishing and leave no placeholder behind.

---

## 4. Asset naming and size limits

- **Naming**: use the original file names under `dist/<version>/` unchanged. The
  name already encodes platform, architecture and features (`-cef`, `-examples`,
  `-dll`, `-debug`); renaming breaks the match with `SHA256SUMS.txt` and
  `MANIFEST.txt`
- **Per-file limit**: a single Release asset on GitHub is at most 2 GB. When a
  full CEF package approaches that, check the actual size under `dist/<version>/`
  first; if it exceeds the limit, split it into an "SDK package" and a "CEF
  runtime package" and upload them separately
- **Always upload together**: `SHA256SUMS.txt` (archive-level hashes), otherwise
  users cannot verify anything
- **Do not upload**: `RELEASE-NOTES.md` / `RELEASE-NOTES.en.md` can be pasted into
  the notes body and do not have to be assets; intermediate directories under
  `dist/` and temporary extraction directories must not be uploaded either
- **Debug symbols**: `.pdb` files are not shipped in packages; when they have to
  be provided separately, add a `-symbols.zip` and explain what it is for

---

## 5. Creating a Release on the GitHub web page (step by step)

### 5.1 A normal release (new tag)

1. Open `https://github.com/rhett-lee/nim_duilib/releases/new`
2. **Choose a tag** → type `v<version>` → select `Create new tag: v<version> on publish`
3. **Target**: select `main` (which matches what the README states), that is, merge
   `develop` into `main` first and release afterwards. If the merge cannot happen
   in time and you have to release straight from `develop`, select `develop` here
   and note it in the "known limitations" of the notes: this version corresponds
   to `v<version>` on `develop`, and `main` will be synced to the same commit at
   the next merge (the tag remains valid after a fast-forward merge)
4. **Release title**: `nim_duilib <version>`
5. **Describe this release**: paste the template from section 3 and replace the
   placeholders
6. **Attach binaries**: drag the archives under `dist/<version>/` and
   `SHA256SUMS.txt` into "Attach binaries by dropping them here"
7. Options:
   - **Set as the latest release**: always tick it for a stable release
   - **Create a discussion for this release**: the repository has Discussions
     enabled, so ticking it is recommended; choose the Announcements category
   - **This is a pre-release**: tick it only when the build really is not fit for
     production use (for example when only experimental packages were shipped)
8. Click **Publish release**, then run the self-check below

| Self-check | Expected |
| :--- | :--- |
| Page title and tag | The title contains the version; the tag is `v<version>` and matches `duilib_version.h` |
| Asset count and names | Identical to `dist/<version>/`, including `SHA256SUMS.txt` |
| Notes rendering | Code blocks, tables and `<details>` blocks all render correctly, no placeholder left behind |
| Download works | Download at least one package and extract it; the content of `VERSION` must equal this release's version |
| Verification works | `sha256sum -c SHA256SUMS` passes in the extracted directory |

### 5.2 Tagging locally first (equivalent flow)

```bash
git tag -a v<version> -m "release <version>"
git push origin v<version>
```

Then select that existing tag in `Choose a tag` on the web page (do not create it
a second time); the remaining steps are the same.

### 5.3 Historical tags get no Release

Besides proper version tags such as `v1.0.2026.1229`, the repository still keeps
five date-formatted historical tags (`2024-06-05`, `2025-11-06`,
`2026-06-08(develop-cpp17)`, `2026-06-08(main)`, `2026-10-30(main)`). **Do not
rename them, do not delete them and do not back-fill a Release for them**: their
artifacts are not comparable with the current version, and attaching current
archives to them would mislead users.

If you do need to check the version number inside a historical tag, pick the
command by the age of the tag:

```bash
# 新代码（2026-12-10 之后）
git show "2026-10-30(main):duilib/duilib_version.h" | grep DUILIB_VER

# 旧代码：版本宏在 msvc/dllRes/version.h
git show "2026-10-30(main):msvc/dllRes/version.h" | grep DUILIB_VER
```

Known results (they show that the CHANGELOG version numbers cannot be carried
over):

| Tag | Version macros inside the tag | Notes |
| :--- | :--- | :--- |
| `2026-10-30(main)` | `1.0.2026.0416` | Old format, `BUILD` with a leading zero |
| `2026-06-08(main)` | Old format, older than what the CHANGELOG still keeps | Historical snapshot only |

---

## 6. What to do after publishing

- [ ] Confirm the README "download demo package / Releases" link is clickable and
      lands on this version (it points at the Releases list page, which works
      automatically after publishing; change it to `/releases/latest` to jump
      straight to the current version)
- [ ] Post an announcement in Discussions → Announcements; if step 5.1 ticked
      "Create a discussion for this release" it is created automatically and there
      is no need to post again
- [ ] Paste the package names and hashes that were actually published into the
      "verify" section of the release notes (or into your own release record), so
      the next release can compare against them
- [ ] Sync the package-manager recipes (this repository ships a vcpkg port and a
      Conan recipe whose versions are tied to the tag): `version-string` / `REF` /
      `SHA512` in `packaging/vcpkg/ports/nim-duilib/` and `version` in
      `packaging/conan/conanfile.py`, then run
      `python3 build/vcpkg_versions.py --update`; the steps are in section 7 of the
      [release checklist](Release-Checklist.en.md) and in
      [Package manager recipes](misc/Package-Manager-Recipes.md) (Chinese)
- [ ] Archive the local artifacts: `python3 build/release.py clean --list` shows the
      history; decide whether to clean up after reviewing it (the script refuses to
      delete the current version)

---

## 7. FAQ

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| "File too large" on upload | 2 GB per-asset limit | Split the assets: upload the SDK package and the CEF runtime package separately |
| A typo in the notes after publishing | Release notes are editable | Click edit (pencil) on the Release page, fix the text and save; no need to delete and recreate the Release |
| Wrong asset uploaded | Assets can be removed or added individually | Edit the Release, delete the wrong asset and upload the correct file; **do not** delete the tag and re-tag |
| Wrong tag (bad version number) | A pushed tag affects other people | Create a correct new tag and publish the Release again; keep the old tag and mark it as void in the notes; never force push a tag |
| Users report a missing `libcef.dll` | They downloaded a package without CEF but ran a CEF example | State clearly in the notes which package contains CEF; CEF examples only run from a `-cef` package |
| Blank web control on Windows 7 | CEF 156 was used (it requires Windows 10+) | Produce another package with `--cef-version 109`, or note the limitation in the notes |
| No text in the UI after extracting (Linux) | fontconfig / Chinese fonts missing | Link `build/docs/linux-dependencies.md` in the notes |
| `release.py check` reports a dirty working tree | Uncommitted changes | Commit first (including the documents added by this release), then run `check` |
| `finalize` reports missing release notes | The CHANGELOG has no heading for the current version | Add the `## [<version>] - <date>` section to both the Chinese and the English file |

---

## 8. One-time repository settings (already done, not repeated per release)

The items below are already configured; a release only has to confirm that they
have not changed. Adjusting them is unrelated to the release flow:

| Item | Current value / state |
| :--- | :--- |
| About → Website | `https://rhett-lee.github.io/` |
| About → Description / Topics | Filled in (cross-platform C++20 UI library + 20 topics) |
| Discussions | Enabled; a Release can tick the option that creates an Announcement |
| Website download entry | The website is the separate repository `rhett-lee.github.io`; once a Release exists, `/releases/latest` is the entry |
| Language of the release notes | Always bilingual (English folded); template in section 3 |
