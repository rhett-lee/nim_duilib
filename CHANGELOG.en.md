# Changelog

All notable changes to this project are documented in this file. The format is
based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

Version numbers are maintained in `duilib/duilib_version.h` in
`MAJOR.MINOR.PATCH.BUILD` form; `BUILD` uses `MMDD` without a leading zero.

## [1.0.2026.1230] - 2026-12-30

> This release focuses on distributable builds and package-manager integration:
> a relocatable install prefix with exported targets, a vcpkg port and a Conan
> recipe, plus the macOS / Linux build paths. On the release side,
> `build/release.py flow` now does the whole release in one command: build,
> package, convert to 7z, tag and sync the package-manager recipes. There are no
> breaking changes to the public API.

### Added

- Relocatable install rules and exported target (S1-S6): with `-DDUILIB_INSTALL=ON`,
  `cmake --install build --prefix <prefix>` produces `include/`, `lib/`,
  `bin/resources/` and `share/nim_duilib/` (the four CMake integration files) and
  exports `nim_duilib::duilib`; `find_package(nim_duilib CONFIG REQUIRED)` probes
  both `lib/cmake/nim_duilib` and `share/nim_duilib`, so the prefix can be moved
  as a whole. Single-config generators only: multi-config generators and CEF fail
  at configure time; non-Windows platforms produce static libraries only and keep
  them out of `install(EXPORT)`.
- Install-related switches and checks: `DUILIB_SDL_INSTALL` decides whether SDL3 is
  installed with the package; installation verifies that the CRT of every Skia
  library matches the current build and fails on mismatch.
- vcpkg port (`packaging/vcpkg/`): `vcpkg.json`, `portfile.cmake`, `usage` and
  `test_package`; the port builds Skia itself with the gn/ninja shipped in the patch
  archive (system `gn` plus vcpkg's `ninja` on Unix) and no longer needs any preset
  path. Verified on Windows `x86`/`x64`/`arm64` (static and shared, MT/MD),
  Linux `x64-linux` and macOS `x64-osx`; `arm64-osx` cross-compiles successfully.
- vcpkg version baseline and maintenance script: `packaging/vcpkg/versions/` and
  `build/vcpkg_versions.py` (`--check` validates the git-tree, `--update` recomputes it).
- Conan recipe (`packaging/conan/`): reuses the same install rules
  (`DUILIB_INSTALL` + `cmake.install()`) and ships `test_package`
  (`find_package` + link + version macros + resource check).
- The header list now has a single source of truth, `cmake/sdk_headers.json`, shared
  by the release package (`build/pack.py`), the install tree and Conan, so internal
  implementation headers, image decoder implementation headers and platform
  directories are no longer maintained in two places.
- Stronger dependency preparation and self-check: the version manifest supports
  `patchZipSha256`, so the patch archive's SHA-256 is verified before use and then
  `SHA1.txt` is checked; `build.py doctor` now also probes Skia repository
  reachability (a single HEAD request with a 5 s timeout) and free space in the
  dependency directory, and skips network probes under `--offline`.
- Release orchestration `build/release.py` with five subcommands: `check`,
  `package`, `finalize`, `flow` and `clean`. On Windows, `flow` runs prechecks,
  build, two packages, artifact verification, zip-to-7z conversion, release notes
  and checksums, the tag, and the package-manager recipe sync in one command; it
  is resumable (tag / branch / recipe / push are each idempotent) and retries
  network failures forever while stopping immediately on server rejections.
- Release assets are now 7z solid archives: after package verification `flow`
  unpacks each zip and recompresses it with `-m0=lzma2 -mx=9 -ms=on`, deletes the
  zip only after `7z t` passes (roughly half the size of the zip), and generates
  `SHA256SUMS.txt` and `RELEASE-NOTES` for the 7z files; `--skip-7z` keeps zips.
- Install verification after the recipe sync: `flow` installs the Windows
  triplet, configures and runs an independent consumer CMake project, and runs
  `conan create` to prove both recipes work.
- CI: `.github/workflows/ci.yml` runs the XML attribute alias check
  (`build/check_attr_aliases.py --check`) and every test module under
  `build/testing/` (discovered from the directory, 7 today) on ubuntu and windows.
- New tests: three-way consistency across vcpkg, Conan and `sdk_headers.json`;
  negative sha256 checks on the CMake side; `doctor` probe timing; the macOS
  architecture fallback and the single-prefix SDL3 case.
- Community and docs: bilingual `CONTRIBUTING`, `CODE_OF_CONDUCT`, `SECURITY` and
  issue/PR templates; technical articles moved to `docs/misc/articles/` (Windows
  quick start, CEF integration, code deep dive; Chinese and English pairs).

### Changed

- `DUILIB_DLL` now defaults to following `BUILD_SHARED_LIBS` (Windows MSVC only);
  an explicit `-DDUILIB_DLL=ON` still fails on non-Windows. The `duilib` target
  declares `STATIC` explicitly on non-Windows and in the static branch, so a global
  switch can no longer produce an unverified shared library on unsupported platforms.
- Following the install rules, the CMake package configuration now lands in
  `share/nim_duilib` (`vcpkg_cmake_config_fixup(PACKAGE_NAME nim_duilib)`) while
  `lib/cmake/nim_duilib` remains discoverable.
- The macOS font backend is now CoreText: the Skia gn arguments branch per platform,
  Linux keeps fontconfig/freetype, and macOS no longer needs the
  fontconfig/freetype development packages.
- Non-Windows platforms always use SDL3, and the vcpkg `sdl3` dependency is trimmed
  to `x11` + `wayland` (no alsa/pipewire audio backends); in classic mode the
  install command must spell out `sdl3[core,x11,wayland]`.
- The Skia variant directory follows the triplet's configuration and CRT
  automatically; single-config Debug packages use the `llvm.<arch>.debug` variant
  and the corrected library directory.
- Removed the duplicated `skia_use_expat` switch from the Skia gn arguments (the
  latter assignment was already in effect, so behaviour is unchanged).
- The hero screenshots in README / README.en are now 840px WebP, about 92% smaller.
- Docs: `docs/Release.md` and `docs/Deployment.md` gained the install-tree source and
  the post-release vcpkg/Conan sync steps; `build/docs/build-reference.md` documents
  the new `doctor` capabilities and the two-stage patch verification.
- The release docs are now three bilingual documents with distinct roles:
  `Release.md` (rules and criteria reference), `Release-Checklist.md` (the only
  executable path) and `Release-Publishing.md` (web-side steps); the flow is
  "merge to main first, then package and tag on main".
- GitHub Release assets are now 7z archives (produced by step 4 of `flow`), and the
  extraction commands use `7z x`.

### Fixed

- Cleared the post-build check warnings after a vcpkg install (added `usage`,
  declared `VCPKG_POLICY_*`, moved the configuration to a location
  `config_fixup` handles).
- Non-Windows builds use vcpkg's `expat` and delete Skia's own `libexpat.a` after
  install, fixing the file conflict.
- When sharing the prefix with vcpkg's `sdl3`, the config now uses the
  `SDL3::SDL3-static` target, fixing `undefined reference to fribidi_*` on the
  consumer side.
- `vcpkg_versions.py --update` no longer rewrites files unconditionally, fixing
  non-idempotent `--update` runs on CI.
- macOS target architecture now falls back to the host architecture when
  `CMAKE_OSX_ARCHITECTURES` is unset, fixing the consumer-side "architecture
  mismatch" false alarm.
- `test_package` locates `resources` next to the executable: macOS uses
  `_NSGetExecutablePath`, fixing the probe's "resources missing" false alarm.
- Fixed the dependency-root relative-path unit test on macOS (`/var` is a symlink to
  `/private/var`, so `mkdtemp` and `getcwd` prefixes differed).
- Fixed `BUILD_SHARED_LIBS=ON` wrongly triggering the DLL-mode error on Linux/macOS
  (Unix supports static libraries only).
- Fixed the first CI run's configuration errors, the Node 20 deprecation warning and
  cross-platform test differences.
- Release script fixes: the downloader no longer loops forever when the server returns
  an error page (it stops after 3 rounds without progress) and resets `.part` on
  HTTP 416; the source-archive check reads the whole gzip stream, so truncated files
  are no longer accepted; `SHA256SUMS.txt` covers only this release's archives;
  subprocess output is decoded as UTF-8, so non-native encodings no longer raise
  `UnicodeDecodeError`.
- `flow` fixes: fetch a remote-only tag before comparing; treat a tag pointing at HEAD
  (or followed only by the recipe-sync commit) as already done so the flow can resume;
  verify an existing 7z with `7z t` before reusing it; bump `port-version` instead of
  resetting it when re-releasing the same version.

## [1.0.2026.1225] - 2026-12-25

### Added

- Image decompression-bomb protection: `ImageLoadLimits` (16384 per side, 32 MP per frame,
  256 MP for all frames, 512 frames, 128 MB file) with
  `GlobalManager::SetImageLoadLimits/GetImageLoadLimits`. PNG/APNG, JPEG, GIF, WEBP, ICO,
  SVG and the common decoder validate dimensions, pixel count, total pixels and frame count
  before allocating pixel memory; the decoder factory validates file size. Rejections are
  logged and do not trigger Debug assertions. Added the `test_image_load_limit` unit test.
- Root CMake project and unified entry `python3 build/build.py`:
  `build` (default), `deps`, `test`, `pack`, `doctor`, `clean`; build trees live in
  `out/<arch>/<Config>`.
- Automatic dependency preparation driven by `cmake/third_party_versions.json`
  (Skia, SDL3, CEF), with download caches, sha256 checks, resume and a process lock;
  existing artifacts are adopted through stamp files.
- Skia upgraded to the 2026-10-30 commit, with the patch archive
  `build/skia_patch/skia.2026-10-30.src.zip`.
- The Skia patch archive now ships with the repository: the archive in
  `build/skia_patch/` (manifest `skia.patchDir`) contains `SHA1.txt`, which records the
  Skia commit it belongs to. `build.py deps` / `build` and the CMake dependency script
  verify it against `skia.default` before use and stop with an error on a mismatch. The
  external patch repository is no longer cloned and no network access is
  needed; restore a missing archive with `git checkout -- build/skia_patch`.
- Preflight bootstrapping (fresh checkout): `skia/bin/gn` is provided only by the patch
  archive. Stage A no longer aborts while the archive is still packed; it points at
  `build.py deps`, which extracts the bundled tools (a missing archive that really needs
  a rebuild still fails).
- Ninja bootstrapping (Visual Studio installed without the optional ninja component):
  the `bin/ninja.exe` bundled in the patch archive is used automatically. `build.py`
  looks in PATH, the Visual Studio install directory, an already extracted
  `skia/bin/ninja.exe` and the patch archive, extracting it to
  `out/.duilib-tools/bin/ninja.exe` as a last resort. The root project bootstraps in the
  same order before `project()` and writes `CMAKE_MAKE_PROGRAM`, so `cmake --preset` /
  `-G Ninja` no longer require a system-wide ninja. Stage A treats ninja like gn (it
  only warns while the archive is still packed instead of failing).
- Unified patch-check errors: `build.py` and the CMake dependency script share the same
  `SHA1.txt` messages; an archive without `SHA1.txt` now reports a readable error instead
  of a raw tar error on the CMake side.
- Migrating old build trees: the obsolete `DUILIB_SKIA_COMPILE_ROOT` /
  `DUILIB_SKIA_COMPILE_REPO` cache entries are removed at configure time, so an upgraded
  `CMakeCache.txt` no longer lists dead paths.
- Unified network retries: `git clone/fetch` and CEF downloads share the `retry` block in
  the version manifest (`maxAttempts=0` = unlimited, `delaySeconds=20`).
- Bilingual build reference `build/docs/build-reference.md` / `.en.md`; `build/README.md`
  and `README.en.md` now focus on prerequisites and packaging.
- `build/testing/test_build.py`: standard-library unit tests for the build entry point and i18n.
- Compliance: `THIRD-PARTY-NOTICES.md`; SDK license directory renamed to `LICENSES/`.
- Compliance: added the English third-party notices `THIRD-PARTY-NOTICES.en.md` at the
  repository root as a pair with the Chinese file; `pack.py` and the SDK package tests
  now ship and validate both notices.
- SDK integration layer (macOS App Bundles): `nim_duilib_copy_runtime` gained a
  `FRAMEWORKS` option (the target must be a `MACOSX_BUNDLE`) that copies the
  package's `lib/libSDL3*.dylib` into `<target>.app/Contents/Frameworks` and
  sets the executable's rpath to `@executable_path/../Frameworks`
  (`BUILD_WITH_INSTALL_RPATH`, so the bundled libraries win over the SDK's
  build-tree absolute path).
  `nim_duilibConfig.cmake` records the SDL3 dylib names, and the bundled README
  and integration docs describe the option.
- SDK integration layer (bundle resources): on a `MACOSX_BUNDLE` target without
  `DESTINATION`, `nim_duilib_copy_runtime`'s `RESOURCES` now copies into
  `Contents/Resources/duilib/resources/`, isomorphic to the plain program's
  `<exe dir>/resources/` and the standard directory located by
  `GlobalManager::GetResourceRootPath(true)`.
- Package test suite: new C11 macOS App Bundle consumer scenario. A
  `nim_duilib_sdk_bundle` target in `build/sdk_test` (with `bundle_main.cpp`)
  builds `sdk_bundle.app` from the SDK package and verifies
  `Contents/Frameworks/libSDL3*.dylib`, `@rpath`/`LC_RPATH`,
  `Contents/Resources/duilib/resources`, then runs a copy of the app outside the build tree.
- macOS App Bundles for ordinary examples, without C++ changes: an example can set
  `DUILIB_EXAMPLE_MACOS_BUNDLE=ON`, or be selected with the root option
  `DUILIB_MACOS_BUNDLE_EXAMPLES=<target list>`; `examples/basic` is enabled by default.
  After linking, the bundle copies resources into
  `Contents/Resources/duilib/resources` (isomorphic to a plain program, with the
  resource list derived from the example name), copies SDL3 dylibs into
  `Contents/Frameworks` with an
  `@executable_path/../Frameworks` rpath, removes the stale artifact of the other
  mode, and derives bundle versions from `duilib_version.h`. Resource syncing runs
  through a `<target>_bundle_resources` target on every build
  (`cmake/duilib_copy_bundle_resources.cmake` compares content, copies only changed
  files and removes stale ones), so editing XML/images without touching C++ updates
  the bundle without forcing a relink.
- macOS bundles trim resources per example automatically: the list is derived from
  the example's target name (`project()`), so only its own theme directory, the
  shared default theme, fonts and language files are copied; the example's
  `CMakeLists.txt` needs no configuration. When the target name differs from the
  resource directory (`ChildWindow`→`child_window`), `DUILIB_THEME_DIR_NAME` can
  be set explicitly; it takes precedence and a wrong directory fails the
  configure step. Other example directories under `themes/default` stay out of
  the bundle, reducing bundle resources from about 4 MB to 1.3 MB. Use
  `DUILIB_MACOS_BUNDLE_RESOURCES` to override the default list when extra
  resources are needed.
- On macOS, `GlobalManager::GetResourceRootPath(bool bMacOsAppBundle = true)`
  selects the resource root from the argument: `true` (default) returns
  `<App>.app/Contents/Resources/duilib/resources/`, `false` returns `resources/`
  next to the executable; non-bundle programs still fall back to the latter.
  `GetResourceZipPath(bool)` returns `.../duilib/resources.zip` for the zip mode.
- macOS App Bundle reference `build/docs/macos-app-bundle.md` / `.en.md`, plus an
  `Info.plist` template and optional `.icns` icon support.
- Windows MSVC DLL mode: `python3 build/build.py build --dll` builds duilib as
  `bin/duilib*.dll` (`duilib32*.dll` on x86, `_d` for Debug, with the import
  library always at `lib/<arch>/<Config>/duilib.lib`). `--dll` implies `--md`
  and prepares the Skia `.md`/`.mdd` variants while synchronizing
  `msvc/PropertySheets/duilib_dll.flag`. SDL stays off by default on Windows and
  DLL mode does not enable it either; while off, `deps` neither downloads the
  SDL sources nor builds SDL3 (pass `--sdl` to opt in). Switching between static
  and DLL modes
  is detected through `out/<arch>/<Config>/.duilib-build-mode`, which wipes the
  build tree (including stale `/MT` objects of `libcef_dll_wrapper`); DLL →
  static also removes `bin/duilib*.dll`.
- DLL release packages: `bin/duilib*.dll` is collected automatically, the
  package name gains `-dll`, and metadata reports `IS_DLL=1` with
  `MSVC_RUNTIME=MD`. `pack.py` probes the DLL export table for SDL support
  (packaging a SDL-enabled DLL requires `--with-sdl`) and ships
  `bin/turbojpeg.dll` only when the DLL really imports it.
- Windows ARM64 support in the Visual Studio projects: `build/duilib.sln`,
  `duilib_no_cef.sln`, `examples.sln`, `examples_no_cef.sln` and the 30 projects
  they reference now expose `Debug|ARM64` and `Release|ARM64`, selectable in the
  VS configuration manager or via
  `msbuild ... /p:Configuration=Release /p:Platform=ARM64`.
  `CommonSettings.props` maps `ARM64` to `arm64`, so libraries land in the same
  `lib/arm64/<Config>` directory as the CMake build; the manifest is
  `duilib.arm64.manifest`; WebView2 points at `build/native/arm64`; SDL3 and
  libpag have no arm64 binaries and are forced off on ARM64 (libpag on ARM64 is
  untested and not followed up).
  `libwebp.vcxproj` now lists the 7 NEON sources, and
  `SkGLWindowContext_Windows.cpp` is `ExcludedFromBuild` on ARM64 (no WGL).
  Use `/m:2` for the examples solution to avoid C1060 during LTCG linking.
  Verified in both Release and Debug: all four solutions build (23 examples with
  CEF, 19 examples for the `_no_cef` variants) and the 46 example executables
  are PE `AA64`.
- Completed the Windows ARM64 DLL mode and CEF 109 verification:
  `build.py --arch arm64 --dll` and `--dll --config Debug` produce
  `bin/duilib.dll` (9.9 MB) / `duilib_d.dll` (36 MB) with import libraries of
  4.15 / 4.17 MB; after creating `duilib_dll.flag`, the VS `duilib.sln` Release
  and Debug builds also emit `duilib.dll` (17.3 MB) / `duilib_d.dll` (27.3 MB).
  All of these are PE `AA64`. The CEF 109 package
  `nim_duilib-1.0.2026.1023-win-arm64-cef109-examples.zip` (1131 entries /
  252.1 MB) passes `--verify` and the SDK package tests
  (PASS=14 FAIL=0 SKIP=5). Windows on ARM run-time verification has no
  available device, so it is marked untested and not followed up.
- Fixed the redundant `libcef_dll_wrapper_109` solution dependency: building
  `examples.sln` used to pull that wrapper into the link line, which failed with
  `LNK2001` (for example `cef_v8value_create_string`) whenever
  `LibCefVersion109=0` provided only the CEF 142 `libcef.lib`. The 109 wrapper
  is still built as part of the solution and is linked explicitly through
  `CEFSettings.props` when `LibCefVersion109=1`.
- Added a bilingual SDK guide `docs/Deployment.md` / `Deployment.en.md` (also
  indexed from `docs/Summary*.md` and shipped with the packages): package layout
  and name segments, installation-free unpacking and `SHA256SUMS` verification,
  Visual Studio (`nim_duilib.targets`) and CMake (`find_package` +
  `nim_duilib_copy_runtime`) integration, runtime file checklist (`resources/`,
  DLLs, CEF runtime directory, MSVC/MinGW runtimes), upgrade steps, a migration
  table (source tree → SDK, static → DLL, CEF142 → CEF109, single configuration →
  Debug/Release, x64 → arm64) and 11 FAQ entries. The generated `MANIFEST.txt`
  inside each package remains the authoritative list.
- Closed the license-compliance follow-up items (2026-10-29, P3-6): all four items
  in `docs/misc/License-Compliance.md` are resolved. The new-component registration
  procedure now lives in `Release-Checklist.md` (`pack.py --list` cross-check,
  `licenses/`, `THIRD-PARTY-NOTICES.md`, the compliance table and the change log);
  the SDK packages pin `DUILIB_LIB_PAG=0` and never collect libpag libraries, so
  enabling libpag requires shipping `duilib/third_party/libpag/licenses/**`
  (including `tgfx.LICENSE.txt`) with the program; the 409 files under
  `bin/resources` are documented by origin (144 upstream files from the first
  commit, project-authored control/example assets, and Lottie/PAG demo assets),
  with a demo-asset note added to `THIRD-PARTY-NOTICES.md`; the official CEF 109/142
  binary packages were confirmed not to contain `LICENSES.chromium.html`, whose size
  is estimated at the 10 MB level (1–2 MB when zipped), so it stays out of the
  default package and can be added manually from a matching Chrome/Chromium build.
- Rehearsed the full `release.py` flow (2026-10-29, P3-5): `check` passed all four
  gates (version, work tree, tags and both CHANGELOGs); `package --dry-run` verified
  the commands and package names for three combinations, and a real run produced
  `nim_duilib-1.0.2026.1023-win-x64.zip` (548 files / 164.6 MB, 34.3 MB zipped,
  548 entries with matching SHA256); `finalize` validated all nine packages under
  `dist/1.0.2026.1023/` (2.0 GB) and generated `SHA256SUMS.txt` plus bilingual
  `RELEASE-NOTES`; `clean --list` listed the version directory without deleting
  anything. Failure paths also returned 1 as expected: dirty work tree, existing
  tag, non-increasing version, missing CHANGELOG and missing version entry in
  `check`; missing directory and a corrupt archive in `finalize`; and refusal to
  delete the current version, missing `--yes` and a missing directory in `clean`.
- New controls and containers (the capability increment over NIM_Duilib_Framework; see `docs/Control.en.md` for attributes and usage):
  - `GroupBox`: group-box container that draws a rounded border with the group title at the top-left; corner radius, line width and color are configurable, which groups related controls visually (example: `examples/ColorTheme`)
  - `HotKey`: hotkey input control that records a key combination once focused and converts it to/from a display name such as `Ctrl + C` (example: `examples/controls`)
  - `HyperLink`: hyperlink text that can show the URL as a tooltip and fires `kEventLinkClick` when clicked (example: `examples/controls`)
  - `IPAddress`: IP address input control built from four edit boxes that auto-advance focus, editing the whole address as `192.168.0.1`; auto-advances after three digits, advances on `.`, adjusts the current segment with `↑`/`↓` (clamped to 0~255), pastes a complete address with `Ctrl+V`, and keeps Backspace/Delete/arrow keys consistent with normal text editing (crossing segments only at the segment start or end); also provides `IsComplete`/`IsValid`/`ClearIPAddress` and the `allow_empty` attribute (example: `examples/render`)
  - `Line`: line control with horizontal/vertical orientation, configurable color, width and five dash styles (solid/dash/dot/dash_dot/dash_dot_dot) (example: `examples/render`)
  - `RichText`: rich text control supporting HTML-like tags: `<a href>`, `<b>`, `<i>`, `<s>`, `<u>`, `<bgcolor>`, `<font>` and `<br/>` (example: `examples/controls`)
  - `Split`: splitter control/container that drags horizontally inside an HBox and vertically inside a VBox to resize the neighbours (example: `examples/ColorTheme`)
  - `TabCtrl`: browser-style tab control with icons, close buttons, fixed tabs, built-in badges, drag ordering, horizontal/vertical orientation and overflow scrolling (example: `examples/controls`)
  - `ListCtrl`: list/report control with Report/Icon/List views; the Report view supports header reordering, drag or double-click column resizing, frozen columns, cell editors and per-column sorting (example: `examples/ListCtrl`)
  - `PropertyGrid`: property grid that shows names and values by group, with editors for text, numbers, combo boxes, fonts, colors, date-time, IP address, hotkeys and file paths (example: `examples/render`)
  - `ColorPicker`: color picker window with standard colors, gray standard colors, custom colors and an eyedropper, plus contrast-aware black/white foreground picking (example: `examples/ColorPicker`)
  - `ComboButton`: button with a drop-down combo box: the left main button supports two text lines and the right button pops up the combo box (example: `examples/RichEdit`)
  - `DirectoryTree`: directory tree control that enumerates directories on a worker thread, with hidden/system file toggles and asynchronous select-and-expand by path (example: `examples/TreeView`)
  - `AddressBar`: address bar that splits a local path into clickable level buttons, with return/Esc/focus-loss updating the display (example: `examples/TreeView`)
  - `WebView2Control`: WebView2 browser control whose `url` sets the initial address (local files allowed), with page fullscreen, devtools and navigation callbacks (example: `examples/WebView2`)
  - `GridBox/GridScrollBox`: grid layout containers: `rows`/`columns` define the grid, `row_span`/`col_span` merge cells, and GridScrollBox adds a scrollbar (example: `examples/layout`)
  - `HFlowBox/VFlowBox/HFlowScrollBox/VFlowScrollBox`: flow layout containers that lay children out horizontally or vertically, wrap when they overflow, and offer scrollable variants (example: `examples/layout`)
  - `MenuBar`: menu bar control managing top-level menus bound to Menu window XML, with multi-language menu text IDs (example: `examples/render`)
  - `IconControl/BitmapControl`: in-memory bitmap controls: IconControl paints raw 32-bit pixel data, BitmapControl supports source/destination rects, aspect-fit or stretch and opacity (example: `examples/render`)
  - `ChildWindow`: child window control: a native `WS_CHILD` window on Windows and an SDL popup window on other platforms (example: `examples/ChildWindow`)
  - `ControlDragableT`: template family providing ControlDragable/BoxDragable/HBoxDragable/VBoxDragable, supporting reordering inside a container and dragging across containers (example: `examples/MoveControl`)
  - `ControlMovableT`: template family providing ControlMovable/BoxMovable/HBoxMovable/VBoxMovable, supporting dragging of controls and of the parent container (example: `examples/MoveControl`)
  - `ControlResizableT`: template family providing ControlResizable/BoxResizable/HBoxResizable/VBoxResizable, supporting drag-resizing of controls (example: `examples/MoveControl`)
  - `XmlBox`: XML preview container that loads a UI XML by `xml_file_path` and renders it in place for previewing (example: `examples/XmlPreview`)
  - `Pane/PanelHBox/PanelVBox`: panel containers with a title bar: multi-language and custom-styled headers, collapsible/expandable with animation and accordion grouping, plus collapse/expand events (example: `examples/panel`)
  - `MessageBoxWnd`: skinned modal message box with bitwise-combinable OK/Cancel/Yes/No/Retry buttons, several icons and multi-language text, returning Win32-compatible values such as `IDOK`/`IDCANCEL` (example: `examples/controls`)
  - `ToastWnd`: skinned non-modal toast window with four icon types, five positions, a default 3000ms auto-close, fade/slide animation and automatic stacking of multiple toasts (example: `examples/controls`)
  - `SearchBox`: search box combining an icon, an edit box and a clear button, with a placeholder, debounced text change, built-in candidate autocompletion and search history (example: `examples/controls`)
  - `SpinBox`: numeric input supporting step, range, decimals, prefix/suffix and thousand separators, adjustable via stepper buttons or arrow keys and reformatted on focus loss (example: `examples/RichEdit`)
  - `Switch`: toggle switch drawn with semantic colors or configured SVG skins, with transition animation, on/off track content and a loading state (example: `examples/controls`)
  - `Badge`: badge control with numeric badges capped at `99+` and dot badges, using semantic colors that follow the theme and able to float on a host control corner (example: `examples/controls`)
  - `Flyout`: generic flyout window that presents arbitrary Box content around an anchor in 12 positions, flips when space is tight, and serves as the base of CalendarFlyout and AutoComplete flyouts (example: `examples/controls`)
  - `Calendar`: calendar control with single and range selection, configurable first day of week, min/max and business-disabled dates, month/year/decade views and full keyboard navigation (example: `examples/ColorTheme`)
  - `NavigationView`: side navigation container whose pane switches between expanded and compact widths, supporting groups, separators, a bottom settings item and TabBox page linkage (example: `examples/controls`)
  - `Chart`: lightweight chart control drawn entirely by the framework: line, bar and pie forms, multi-series binding, incremental updates, wheel zoom, panning and hover tooltips (example: `examples/controls`)
  - `Marquee`: marquee control that scrolls text seamlessly in four directions when it overflows, with configurable speed, frame interval, hover pause and manual pause (example: `examples/controls`)
  - `Timeline`: vertical timeline drawn entirely by the framework with no child controls; nodes have pending/inprogress/completed/failed states and the content is data-driven and multi-language (example: `examples/controls`)
  - `TagInput`: tag input combining tags and an edit box in a flow layout: return adds a tag, the close button or backspace removes one, and tags wrap when they overflow (example: `examples/controls`)
  - `AutoComplete`: autocomplete input that pops up a candidate flyout below the edit box, with prefix/contains matching, case-insensitive search, arrow-key selection and return to confirm (example: `examples/controls`)
  - `Mask`: mask container that can cut out and highlight a target control by name with click-through, for modal backgrounds, onboarding guides and loading overlays (example: `examples/controls`)
  - `StatusBar`: status bar control where each child is a panel separated by automatic dividers, with an optional bottom-right size grip that can resize the window (example: `examples/controls`)
  - `ToolBar`: tool bar holding tool buttons and separators; when space runs short the trailing items collapse behind a "more" button and reappear when there is room again (example: `examples/controls`)
  - `RangeSlider`: dual-thumb range slider that places a lower and an upper thumb on one track and highlights the selected range, with minimum spacing, tick snapping and click-to-jump (example: `examples/controls`)
  - `Stepper`: wizard stepper whose nodes show a number or a check mark and derive their state from the current index, supporting horizontal/vertical orientation, click-to-jump and disabled steps (example: `examples/controls`)
  - `Rating`: star rating control supporting read-only display, half stars, hover preview and click/drag scoring, with SVG-driven stars that recolor with the theme (example: `examples/controls`)
  - `Carousel`: image carousel showing one slide at a time, with looping, autoplay with hover pause, transition animation, page indicators and previous/next buttons (example: `examples/controls`)
  - `Pagination`: pagination control whose previous/next and page buttons are created from the data, collapsing excess pages into "…" while always keeping the first, last and current pages (example: `examples/controls`)
  - `TreeGrid`: tree grid combining expandable hierarchical rows and multiple columns, with a fixed header that stays aligned column by column, multi-selection and cascading tri-state checkboxes (example: `examples/controls`)
  - `Dialog`: generic modal dialog whose layout is assembled at runtime without an extra XML file; the content area takes any XML fragment, buttons can be marked default and a pre-close callback validates input (example: `examples/controls`)
  - `SystemNotification`: native system notifications sent through the SDL system-notification API on SDL3 builds and via `Shell_NotifyIcon` tray balloons elsewhere (example: `examples/controls`)
  - `Breadcrumb`: breadcrumb control showing clickable ancestor paths and the current item in one row, firing `AttachCurrentChanged` when an ancestor is clicked (example: `examples/controls`)
  - `CascadingSelect`: cascading select with embedded-column and drop-down forms; picking a row filters the child column to that node’s children and supports arbitrary depth (example: `examples/controls`)
  - `Popover`: popover card whose control is the anchor, opening on click/hover/focus/manual with a title, body and rich XML content, flipping automatically at the screen edge (example: `examples/controls`)
  - `Popconfirm`: confirmation popover derived from Popover, showing an icon, title, description and a cancel/confirm button row when the anchor is clicked (example: `examples/controls`)
  - `Avatar`: avatar control rendering image, icon or text content in a circle or rounded square, with size presets, shapes, content priority and semantic-color theming (example: `examples/controls`)
  - `ChatMessageList`: chat message list with a fully custom-drawn message area: left/right bubbles, width-adaptive wrapping, text or image avatars, drag selection and copy, send status with click-to-retry, plus image messages, quoted messages (double-click jumps and highlights the source) and message recall (example: `examples/chat`)
- New example program `examples/chat`: a complete IM-client demo with a login window (any username and password signs you in; the title bar switches theme and language) and a chat main window (session list with unread badges, search filtering, image avatars, image/quoted/recalled messages, drag selection and copy, context menu), fully bilingual and refreshed live on language switch.
- New radio button controls `RadioButton` / `RadioButtonBox` / `RadioButtonHBox` / `RadioButtonVBox`
  (`duilib/Control/RadioButton.h`, XML nodes `<RadioButton>` / `<RadioButtonBox>` / `<RadioButtonHBox>` / `<RadioButtonVBox>`):
  they are two tags for the same implementation as the existing `Option` / `OptionBox` / `OptionHBox` / `OptionVBox` (`RadioButtonTemplate<T>` derives from `OptionTemplate<T>` and only overrides `GetType()`),
  so attributes, events and behavior are identical — a naming addition rather than a new capability. New code should prefer `RadioButton`; `Option` stays permanently as an XML compatibility name;
  both share one group table, so mixing them under the same `group` name still excludes across tags.

### Changed

- SDL3 on Windows now depends on the build mode: **non-DLL builds keep the static
  library** (MSVC `SDL3-static.lib`, MinGW `libSDL3.a`, with variant prefixes still split
  by "architecture × configuration × runtime library"); **only DLL builds switch to the
  shared library** (`SDL_SHARED=ON / SDL_STATIC=OFF`, MSVC `lib/SDL3.lib` import library
  plus `bin/SDL3.dll`). The examples and `duilib.dll` then load the same `SDL3.dll`, so
  the process holds a single SDL state, which fixes child-window painting in DLL mode.
  The copy target hangs off the `duilib` library target (which depends on it), so a full
  build, `build.py build --target X` and `--no-examples` all place `SDL3.dll` in `bin/`
  first; static builds neither produce nor copy the DLL.
  `msvc/PropertySheets/SDLSettings.props` switches between the static and import library
  based on `duilib_dll.flag` and only copies the DLL in DLL mode.
  `docs/Deployment(.en).md`, `docs/Release(.en).md` and
  `msvc/PropertySheets/README(.en).md` now state that static packages do not need
  `SDL3.dll` while DLL packages do.
- Build toolchain requirements are now explicit: gcc 10+ / clang 12+ for the main
  project, and clang 12+ or gcc 11+ to build Skia (`ml3`/`ml4` always use
  `-march=x86-64-v3` / `-march=x86-64-v4`). The root README,
  `build/README(.en).md`, `build/docs/build-reference(.en).md`,
  `build/docs/linux-dependencies(.en).md`, `cmake/README(.en).md`,
  `docs/Getting-Started(.en).md`, `TRAE.md` and `WORKBUDDY.md` now carry the
  version tables. The compilers bundled with NFSChina and UnionTech UOS are not
  sufficient (NFSChina's CMake 3.18.4 also misses 3.24+), so users must install a
  newer compiler and CMake manually.
- `build/` is grouped by purpose: the documents moved into `build/docs/` (9 files)
  and the test scripts/CMake fixtures into `build/testing/`; the main scripts and
  the four `.sln` files keep their paths. `build.py`'s test discovery directory,
  `test_docs.py`'s scan rules and every repository link were updated, and
  `build/README(.en).md` now opens with a "what do you want to do" navigation
  table plus the list of files you do not need to read.
- CEF default version upgraded to 156 (`156.0.14+g4fa4ab5+chromium-156.0.8078.48`,
  2026-10-24), while 109 stays available for Windows 7. The three platform
  directories under `duilib/third_party/libcef/` were replaced with the 156 sources:
  the 156 distribution no longer ships a `lib/` directory, so the Windows import
  library now comes from `Release/libcef.lib` (`lib/{x64,Win32,arm64}`); the wrapper
  switched to C++20 upstream and the sandbox is disabled on Windows as required
  (avoiding the `CEF_API_VERSION_LAST` wrapper ABI difference); the C++17 downgrade
  now applies to 109 only. The version manifest, VS project file lists, `deps`
  fingerprints and the default-version wording in the scripts were updated.
- CEF 156 removed `CefRegisterExtension` (`CEF_API_REMOVED(15400)`): the JS bridge
  now binds native functions on the page global object in `OnContextCreated` and
  `Eval`s an equivalent `NimCefWebInstance` wrapper, so web pages keep using
  `call` / `register` unchanged; the 109 branch still registers the original
  extension.
- CEF runtime adoption in `deps` tightened: Windows cannot read the runtime version,
  so the runtime is always re-extracted from the archive, while Linux/macOS are
  adopted only when `include/cef_version.h` matches. This prevents a stale runtime
  from being stamped as the new version.
- `build/` console output is now optionally bilingual (2026-10-29, P3-3): runtime
  messages and `--help` text of `build.py`, `pack.py`, `release.py`, `autotest.py`
  and `sdk_package_test.py` come from `cmake/i18n/messages.json` and follow
  `--lang` / `DUILIB_LANG` → `LC_ALL`/`LC_MESSAGES`/`LANG` → system locale → `en`.
  Only `zh`/`zh_CN`/`zh_Hans` get Chinese; `zh_TW`/`zh_HK`/`zh_Hant` and every
  non-Chinese locale get English, matching `cmake/duilib_i18n.cmake`. The language
  is resolved before argparse, so `--help` and argument errors follow it as well;
  English output is pure ASCII, so non-Chinese consoles never show garbled text.
  All five entries accept `--lang {auto,zh_CN,en}` (for `release.py` it also works
  after the subcommand), and `sdk_package_test.py` passes the same language to
  `pack.py --verify` so negative cases match the expected error text. Comments,
  docstrings, `MANIFEST.txt`, `RELEASE-NOTES` and in-package Chinese content are
  unchanged.
- One invocation builds one `--config` (Debug/Release); invoke twice for both.
  `build/testing/autotest.py` now builds through `build.py`.
- CEF runtime files are placed in `bin/libcef_win[/_109]/<arch>` or `bin/libcef_linux`
  using the `_minimal` distributions on every platform (about half the size of the
  standard package, still containing `include/`, `Release/` and `Resources/`);
  compilation uses the tracked headers and import libraries.
- Downloaded CEF archives are verified against the official `<download-url>.sha1`
  published by CEF. The hash file is cached next to the archive and reused offline;
  when it cannot be fetched, `deps` falls back to the manifest's `sha256` and only
  warns when neither is available.
- Command-line help removes ambiguity: on non-Windows platforms `--sdl`/`--no-sdl`,
  `--md` and `--vs-version` are marked Windows-only; on Windows `--no-absolute-rpath`
  is marked Unix-only. `--deps-root` (where Skia/SDL3/CEF are installed), `--jobs`,
  `--skia-ref` and `--sdl-ref` now explain their purpose. `--cef-version` no longer
  hardcodes 142 and accepts `109` or `latest` (following the manifest default as it
  upgrades); help for the same options in `pack.py`, `release.py`, `autotest.py`
  and `sdk_package_test.py` was updated as well.
- `doctor` reports dependency state in more detail: Skia source and patch archive,
  SDL source and prefix, and the CEF runtime are listed separately, noting that
  `deps` fetches them while `--offline` cannot; the interpreter is shown under its
  actual command name (`python3` on Linux).
- Dependency version (SDL3): the manifest default ref is now the `main` branch
  instead of the `release-3.4.18` tag (that tag's source currently fails to build);
  `release-3.4.18` stays in `refs` and can still be selected with
  `--sdl-ref release-3.4.18`.
- FreeBSD build and packaging verification now covers Debug and Release
  (in a FreeBSD VM, 2026-10-29): the Release/Debug builds via `build.py`, the
  four packages from `pack.py` (Release/Debug × default SDK and `--with-examples`),
  the four `sdk_package_test.py` runs (including two `--run-examples` C10
  example startups), and `doctor`/`test`/`test_build`/`test_pack`/
  `test_sdk_package`/`test_autotest`/`autotest` all pass; `pack.py --with-cef`
  fails fast as expected (CEF is not supported on FreeBSD). See
  `build/testing/docs/test-matrix.md` §4 for the matrix and results.
- Windows example packages now get an in-package startup smoke test (C10), first
  run on 2026-10-29 across five packages: the x64 Release static CEF package
  (`win-x64-cef-examples.zip`, 1318 entries / 328.2 MB), the SDL package
  (`win-x64-sdl-cef-examples.zip`, 1398 / 352.9 MB), the no-CEF package
  (`win-x64-examples.zip`, 764 / 121.8 MB), and the x64 Debug/Release DLL + SDL +
  CEF packages (`...-dll-debug.zip` 1398 / 219.6 MB, `...-dll.zip` 1398 / 210.1 MB).
  Every package passes `pack.py --verify` with all SHA256 values matching, and
  `sdk_package_test.py --scenarios C10 --run-examples` reports
  `[PASS] C10 examples.smoke` (`bin/basic.exe` is still running after 3 seconds).
  The static baseline was restored after the DLL runs and `bin/duilib*.dll` was
  removed automatically.
- Added an MSVC x86 + SDL3 packaging combination (2026-10-29):
  `build.py build --config Release --arch x86 --sdl` rebuilds `SDL3-static.lib`
  for x86 (786/786, Skia `llvm.x86.release`), and `pack.py` produces
  `win-x86-sdl-examples.zip` (844 entries / 128.2 MB, 79 SDL3 files + 21 examples).
  `--verify` matches all 844 SHA256 values, and `sdk_package_test.py
  --run-examples` reports PASS=16 / FAIL=0 / SKIP=3 including
  `[PASS] C10 examples.smoke`. This closes the last gap in packaging matrix P0-1;
  the x64 static baseline and x64 `SDL3-static.lib` were restored afterwards.
- Build message coverage completed (2026-11-01): the remaining English messages in
  `duilib_preflight_tools.cmake`, `duilib_cef.cmake`, `duilib_cef_macos.cmake`,
  `duilib_macos_bundle.cmake`, `duilib_deps_run.cmake` and the root `CMakeLists.txt`
  now come from the catalog (`cmake/i18n/messages.json`, with new `preflight.*`,
  `deps.*`, `cmake.*` and `bundle.*` keys); the library project
  `duilib/CMakeLists.txt` is wired to the catalog too (CEF include path, source
  filtering, CEF switch and platform messages), so its output follows
  `DUILIB_LANG`. Because the catalog is parsed with `string(JSON)`, that file's
  `cmake_minimum_required` moves from 3.18 to 3.19 (the root entry point still
  requires 3.24); see "Build message catalog" in `cmake/README.en.md`.

### Removed

- `build/build.bat`: use `py -3 build\build.py` or `python build\build.py` on
  Windows; the root README and `build/docs/build-reference` were updated.
- `build/build.md`; its content moved into `build/docs/build-reference.md`.
- Removed the legacy per-platform build scripts (`build_duilib_all_in_one.*`,
  `msvc_build.bat`, `linux_build.sh`, `macos_build.sh`, `freebsd_build.sh`,
  `msys2_build.sh`, ...) on 2026-10-29 after all four platforms were verified with
  the new entry point; use `build/build.py`.

### Fixed

- Six configurations in `examples/ChildWindow/ChildWindow.vcxproj` hard-coded the
  SDL include path to `<SDL3 root>\include`, ignoring the per-configuration /
  per-runtime variant directory. With SDL enabled, compiling
  `ChildWindowPaint_SDL.cpp` failed with `C1083` (SDL3/SDL.h not found) while the
  linker used the variant `SDLLibDir`. It now uses `$(SDLIncludeDir)` from the
  property sheet.
- When a VS solution enabled SDL without the matching variant installed, the
  property sheet fell back to a non-existent `<SDL3 root>\include`/`lib` and only
  produced `C1083`/`LNK1104`. `SDLSettings.props` now defines
  `SDLVariantExpected` and `SDLValidate`, failing before compilation with the
  expected variant path and the preparation command (static
  `deps --sdl --config <Config>`, DLL `deps --sdl --dll` plus
  `duilib_dll.flag`). The root README, build reference, Getting-Started and the
  property-sheet READMEs (Chinese/English) document these prerequisites and the
  static/DLL differences.
- The XML comment in `msvc/PropertySheets/SkiaSettings.props` contained command
  line examples using `--arch`/`--config`/`--dll`. XML comments must not contain a
  double hyphen, so MSBuild failed to load the property sheet with `MSB4024`
  ("An XML comment cannot contain '--'"), breaking VS solution builds (CMake does
  not parse this file, which is why it had not surfaced). The comment now avoids
  consecutive hyphens.
- Six configurations in `examples/panel/panel.vcxproj` hard-coded
  `<PlatformToolset>v143</PlatformToolset>`; with VS 2026 (v145) this raised
  `C1047`/`LNK1257` when linking `duilib.lib` (ARM64 Release examples). The
  hard-coded toolset was removed so the project inherits the default toolset like
  the other examples.
- `ctest` hung in DLL mode: test executables link the `duilib` import library, but
  `duilib_d.dll` was only written to `bin/`, so `<build>/tests` lacked it; without a
  console the load failure waits on the system error dialog. `tests/CMakeLists.txt`
  now defines `duilib_tests_duilib_runtime`, which copies `$<TARGET_FILE:duilib>`
  next to every test executable in DLL mode (serialised the same way as SDL3.dll).
- The static-build stale-runtime cleanup was wired to the wrong command: the
  `clean_stale_runtime=True` argument sat on `deps`, so `build` never removed
  `bin/duilib*.dll`; failures were also swallowed silently. The default is now
  on (only `deps` opts out), removal retries and warns on failure.
- `pack.py` treated any `duilib*.dll` in the shared `bin/` as DLL mode, so a
  leftover DLL from another architecture/configuration made a static package
  take the DLL branch (for example an x86 Debug package missing its static
  libraries). Detection now matches the target architecture and configuration
  exactly (x86 Debug only accepts `duilib32_d.dll`); `DetectDllModeTest` covers it.
- The `pack.py` examples for W-P07/W-P08 in `build/testing/docs/test-matrix.md`
  used `--md`, which only belongs to `build.py` and fails with
  `unrecognized arguments`; they now use `--msvc-runtime md`.
- After `build.py clean` removed `out/`, the mode marker was gone too; a following
  static build left the previous DLL-mode `duilib*.dll` and `SDL3.dll` in `bin/`, so
  `pack.py` misread a static package as a DLL package (demanding `--with-sdl`) or
  bundled runtime files from an older build. Static builds now always remove those
  leftovers (not in dry-run), independent of the mode marker.
- Packaged `docs/XmlTools*.md` linked to source scripts such as
  `Tools/lint_xml.py`, which are not shipped with the SDK, making
  `pack.py --verify` report broken document links. `_resolve_doc_link()` now drops
  any other relative link whose target is not packaged (keeping the text), matching
  the existing handling of source directories and headers.
- The controls-page static check wrongly reported
  `list_view.xml: <Class> is not a valid control node`. `Class` is a class-definition
  node parsed by `WindowBuilder` and is absent from the control table in
  `duilib_defs.h`; `tests/test_controls_pages.py` now accepts it as a legal node.
- The `ChildWindow` example could not paint its child window in SDL + DLL mode:
  `SDL_CreateRenderer` returned `nullptr` (the D3D11 backend failed to read the HWND from
  the window property table and reported `Couldn't get window handle`), and the example
  simply gave up painting behind `#ifdef DUILIB_DLL`. The root cause was that statically
  linked SDL3 gave the exe and `duilib.dll` separate SDL states (the window property table
  is a module-local static hash table), so the child window and renderer created by the UI
  library were invisible to the application layer. With the shared SDL3 in DLL mode,
  `SDL_GetRenderer` finds that renderer, painting works again, and the `#ifdef DUILIB_DLL`
  branch is gone.
- Wrong SDL flavour metadata for DLL packages: `pack.py` used to force `SDL_KIND` to
  `static` in DLL mode, while SDL3 is shared in DLL mode (the package holds
  `lib/SDL3.lib` + `bin/SDL3.dll`), so consumers linked the missing `SDL3-static.lib` and
  failed with `LNK1104`. The flavour now follows the library files actually collected, and
  when it is `shared`, `nim_duilib.props` / `nim_duilibConfig.cmake` also link the `SDL3`
  import library (`SDL3.lib` / `libSDL3.dll.a`) in DLL mode, so application code can call
  SDL APIs directly while sharing the one `SDL3.dll` with `duilib.dll` (legacy static-SDL
  packages are still not linked, to avoid a second SDL state inside the exe).
  `bin/SDL3.dll` is now part of the `RUNTIME_DLLS` metadata, so `nim_duilib_copy_runtime`
  copies it. `build/testing/sdl_dll_link_check.py` and `SdlSharedLinkBranchTests` cover
  this branch (they run the code extracted from the real Config file to avoid drift).
- Five `tests/` targets failed to link in DLL mode (`test_color_convert`, `test_render_skia`,
  `test_offscreen_render`, `test_cef_control`, `bench_image_scale_cache`), which made
  `build.py build --dll` fail as a whole. They call internal implementations that are not
  exported (`ui::ColorConvert`, `ui::SkUTF`, `ui::DrawSkiaImage`, `ui::CefMemoryBlock`):
  visible inside the same module in a static build, absent from the DLL export table. These
  tests are now registered only for static builds (`if(NOT DUILIB_DLL)` in
  `tests/CMakeLists.txt`) instead of adding `DUILIB_API` to the internals, which would turn
  implementation details into public ABI.
- Static builds failed to configure (`Unknown CMake command "duilib_add_sdl_runtime_copy"`):
  the call site is in `duilib/CMakeLists.txt`, but the module defining it
  (`cmake/duilib_common.cmake`) used to be included only in DLL mode. The module is now
  included on demand before the call.
- Tests failed to start at run time because `SDL3.dll` was missing: with SDL3 as a shared
  library, `<build>/tests/*.exe` need it just like the examples, but it was only copied to
  `bin/`, so `ctest` and direct runs could not load. The test output directory now gets its
  own copy (one target plus per-test dependencies, to avoid parallel writes to one file).
- `OptionHBox` and `OptionVBox` now have XML node factories: they already had type strings and `GetType()` specializations,
  but were missing from the `WindowBuilder` factory table, so `<OptionHBox>` / `<OptionVBox>` failed to create in XML
  (inconsistent with the already-registered `CheckBoxHBox` / `CheckBoxVBox`); both are registered and usable now.
- `Option` group exclusivity now uses `dynamic_cast`: `OptionTemplate::Selected()` used to `static_cast` group members to
  `OptionTemplate<InheritType>*`, which is undefined behavior when one `group` name holds instances of a different
  `InheritType` (`Option` and `OptionBox` in the same group, or a `RadioButton` / `ListBoxItem` derived from the template).
  It now uses `dynamic_cast` and skips failed conversions, so mixing types in one group can no longer crash.
- Linux builds: `detect_toolchain` now prepends the ninja directory only when ninja
  does not come from PATH; it used to put `/usr/bin` first, shadowing a newer cmake
  with the system one (which rejects `--preset` with
  `The source directory "<preset>" does not exist`).
- Skia toolchain: fall back to gcc/g++ when clang is older than 12
  (`-march=x86-64-v3` needs clang 12+), and fail during configure with a clear
  message when Skia ends up on gcc older than 11, instead of hitting
  `unknown target CPU 'x86-64-v3'` halfway through the build.
- The inline hook reused an x86/x64-only instruction encoding (`E9 rel32` jump plus
  libudis86) on ARM64: the build reported `C4311` pointer truncation and the runtime
  would install invalid machine code. `DUILIB_ENABLE_INLINE_HOOK` is now defined only
  for `_M_IX86` / `_M_X64`; ARM64 uses the existing fallback stubs instead (the API
  stays available and `Install()` / `Uninstall()` return `false`). x86/x64 behaviour
  is unchanged.
- Warnings from our own code in MinGW (gcc 14) builds: `r`/`g`/`b` in
  `ColorConverter::OKLCHToARGB` were passed to the conversion helper uninitialized
  (`-Wmaybe-uninitialized`), `bIsLayeredWindowDefined` in
  `WindowBuilder::ParseWindowCreateAttributes` is only used by the SDL branch
  (`-Wunused-but-set-variable` in non-SDL builds), and
  `ListCtrl::ExportToCsvFile` wrote the BOM byte by byte with `push_back`, which
  triggers a GCC `-Wfree-nonheap-object` false positive. They now use default
  initialization, an explicit `UNUSED_VARIABLE` in the non-SDL branch, and a
  `std::vector` built from a BOM constant, leaving no warnings from our own code.
- With several Visual Studio versions installed, the `doctor` preflight reported the
  newest version instead of the compiler actually in use: the preflight always ran
  `vswhere -latest`. It now reads the `VSINSTALLDIR` / `VisualStudioVersion` exported
  by vcvars and filters by that major version, so `--vs-version 17` reports VS 2022.
- Stale artifacts from the previous toolset survived a compiler switch (VS 2022 ↔
  VS 2026, MSVC ↔ MinGW) in `lib/`, `build/build_temp` and `bin/` (old `.lib` files
  were linked into new targets): `build.py` now removes `lib/`, `build/build_temp`,
  the exe/pdb/ilk/dll files and `.build-config` stamps in `bin/` when a switch is
  detected (`bin/resources*`, `libcef_win*`, cache directories and
  `WebView2Loader.dll` are kept), and `deps` performs the same cleanup before it
  deletes the build tree; the VS project stamp `duilib_crt_mode.txt` now records
  `<PlatformToolset>/<static|dll>`, so switching the VS version also drops stale
  `.obj`/`.pch` files.
- SDL3 Debug/Release overwrote each other with multi-config generators on Windows:
  SDL3 does not set `DEBUG_POSTFIX`, so both configurations produce the same static
  library names and the two installs landed in the same `<deps-root>/SDL3` prefix,
  letting Release replace Debug; mixing `/MT` and `/MD` also failed with LNK2038.
  Each arch × configuration × runtime now installs into its own variant prefix
  `SDL3/<variant>` (MSVC: `msvc.<arch>.<debug|release>[.mdd|.md]`; MinGW reuses the
  Skia release variant names and shares one library between Debug and Release).
  The naming rule lives in `cmake/duilib_sdl_variants.cmake` and is shared by
  configuration-time resolution, the dependency checks and preparation,
  `build/pack.py` and `msvc/PropertySheets/SDLSettings.props`; the install stamp
  records the variant name, so the two configurations no longer invalidate each
  other under a multi-config generator. A missing variant still falls back to the
  single prefix with a warning (legacy layouts or an explicitly passed directory),
  and `doctor` reports the SDL3 prefix actually used per configuration.
- Packaging picked the wrong Skia/SDL3 variant for `--md` (static library with the
  dynamic runtime): `pack.py` previously inferred `.md`/`.mdd` only from the presence
  of `duilib*.dll` in `bin/`, so `--msvc-runtime md` without a DLL still packaged the
  `/MT` variants and downstream links failed with LNK2038. The runtime is now
  resolved explicitly (`resolve_md_mode`: DLL mode or `--msvc-runtime md` selects
  `.md`, `.mdd` for Debug) for both Skia and SDL3, with unit tests covering it.
- The SDL3 include directory did not follow the configuration under multi-config
  generators: both Debug and Release in `duilib.vcxproj` pointed at the Debug variant's
  `include`, so Release saw a directory that did not match the library prefix it
  linked. The include directory is now resolved per configuration just like the
  library directory
  (`$<$<CONFIG:Debug>:<debug variant>/include>$<$<NOT:$<CONFIG:Debug>>:<release variant>/include>`)
  through the new `duilib_sdl_include_dir()` helper in
  `cmake/duilib_sdl_variants.cmake`, shared by the root project
  (`duilib_root_options.cmake`) and subtargets (`duilib_common.cmake`,
  `duilib_example.cmake`). Single-config builds, the shared MinGW variant and the
  single-prefix fallback still collapse to a plain directory; unit tests cover the
  new helper.
- Review fixes accompanying the variant work:
  1. `duilib_root_options.cmake` resolved the SDL3 variant with `DUILIB_MINGW`,
     which is only defined later in `duilib_common.cmake`; MinGW was treated as MSVC
     and the include/library prefix resolved to `msvc.<arch>.*` (MinGW builds
     recorded `-I.../SDL3/msvc.x64.release/include`). The root project now defines
     `DUILIB_MINGW` itself, with a static test guarding the wiring;
  2. with `DUILIB_DEPS_MODE=auto`, `DUILIB_SDL_AUTOBUILD` set inside the
     `duilib_configure_dependencies()` function never reached subdirectories, so the
     first configure (variants not installed yet) failed with "no usable SDL3
     installation prefix"; it is now exported to the parent scope, with a fixture test;
  3. `build.py doctor --sdl` called the renamed `pack._sdl_variant_name` with
     `dll_mode=`, raising TypeError; it now passes `md_mode=`, and a call-site
     keyword/signature check was added;
  4. the non-Windows SDL3 install stamp no longer appends an empty variant separator,
     avoiding a needless rebuild after the upgrade;
  5. `build.py doctor --sdl` checked `gcc.*` variants under MSYS2 CLANG64 /
     clangarm64, while CMake uses `llvm.*` for clang; the variant is now derived from
     `CC` first (CLANG64 -> `llvm.x64.release`, UCRT64 -> `gcc.x64.release`,
     MINGW64 -> `gcc.msvcrt.x64.release`);
  6. the MinGW single-prefix fallback warning reused the MSVC text ("Debug targets
     fail with LNK2038"); MinGW shares one static library between Debug and Release
     and cannot hit a CRT mismatch, so the warning now depends on `DUILIB_MINGW`;
  7. with a multi-config generator, `DUILIB_SDL_SRC_ROOT_DIR` was derived from an
     include directory containing `$<CONFIG:...>`, so `get_filename_component`
     produced a truncated invalid path; it now uses the resolved variant prefix when
     a generator expression is present (that variable is only a fallback for
     example subprojects);
  8. `pack.py`'s `_sdl_variant_name()` (MinGW branch) did not forward `windows` to
     `_skia_candidate_names`, so explicit `windows=True` callers (`doctor`, tests)
     fell back to non-Windows names on a non-Windows host; it is forwarded now, and
     the test passes `windows=True` / `msys2_env=''` explicitly;
  9. `pack.py` / `doctor` resolved the SDL3 prefix from the canonical variant name
     only: the packaging side can infer MSYS2 solely from `sys.executable` /
     `MSYSTEM` (Git Bash sets `MSYSTEM` too), which may disagree with CMake (compiler
     install location), so the variant directory actually installed by the dependency
     script could be missed. Both now probe the candidate list in order (the canonical
     variant name first, the `<root>` single prefix last), with a unit test;
  10. MSYS2 detection had one implementation in `duilib_root_options.cmake` and
     another in `duilib_common.cmake`; it is now the shared
     `duilib_detect_msys2()` in `duilib_skia_toolchain.cmake` (see also item 12);
  11. the packaging-side MSYS2 detection now matches the build side: `pack.py`'s
     `_msys2_env_name()` only looked at `sys.executable` and `MSYSTEM`, so packing
     MSYS2 MINGW64 artifacts from cmd/PowerShell yielded an empty environment name,
     `gcc.msvcrt.<arch>.release` was missing from the candidates, and Skia failed
     with "Skia lib dir not found" (likewise `--with-sdl` could not find SDL3). It now
     tries `CC`/`CXX`, then gcc/clang on `PATH`, then the Python interpreter directory
     (using the same rule as `duilib_detect_msys2`: `<root>/<env>/bin` plus
     `<root>/usr/bin/pacman.exe`), and only then `MSYSTEM`; when the environment is
     still unknown, `gcc.msvcrt.<arch>.release` is appended as the **last** candidate
     so standalone MinGW-w64 / UCRT64 keep priority;
  12. `duilib_crt_id()` relied on `$ENV{MSYSTEM}` only: Git Bash also exports
     `MSYSTEM=MINGW64`, so the same build produced different CRT ids in different
     shells, causing spurious `CRT mismatch` (FATAL) failures or needless rebuilds.
     With a compiler path it now always uses `duilib_detect_msys2()` (MINGW64/MINGW32
     -> `<env>-msvcrt`, other environments -> `<env>`, non-MSYS2 -> `mingw-unknown`)
     and falls back to `MSYSTEM` only when called outside a configure. After the
     upgrade, a standalone MinGW-w64 tree configured from Git Bash keeps the old
     stamp and asks for one dependency rebuild with the same toolchain;
  13. `build.py doctor --sdl` reported an installed-but-not-first candidate as
     `[WARN] ... missing; using ...`; it now distinguishes an installed variant
     directory (`[OK]`), the `<deps-root>/SDL3` single-prefix fallback (`[WARN]`) and
     "not built yet" (`[INFO]`);
  14. `build.py pack` did not forward `--deps-root`, so packing after a build with a
     custom dependency root still read `skia/` / `SDL3/` next to the repository and
     could ship stale artifacts (or fail to find them). `pack.py` gained
     `--deps-root` (maps to `<root>/skia` and `<root>/SDL3`; explicit
     `--skia-lib-dir` / `--sdl-dir` still win), and `build.py pack` always passes the
     resolved dependency root;
  15. the same option resolved relative paths differently: `build.py --deps-root`
     resolved against the current directory while `pack.py --deps-root` resolved
     against the repository root, so running `pack.py` directly from another working
     directory pointed at a different tree. `pack.py` now resolves like `build.py`
     (`os.path.abspath(os.path.expanduser(...))`), with a matching test and help text.
  Documentation sync: the `CM-5` I-5 / D-4b entries now state that Debug and Release
  use their own variant prefixes, the SDLSettings section of
  `msvc/PropertySheets/README.en.md` was rewritten to document `SDL3RootDir` /
  `SDLVariant`, both property-sheet docs list `Imm32.lib`, the readiness wording in
  `docs/misc/Root-CMake-Build-Plan.md` now depends on the toolchain (MinGW is not
  affected by LNK2038), and the Skia output-directory listing in
  `cmake/README(.en).md` now shows the real variant names (`llvm.<arch>.<config>` etc.).
- The Skia variant directory naming rule is now centralized in
  `cmake/duilib_skia_variants.cmake`: configuration-time resolution
  (`duilib_common.cmake`), off-mode checks (`duilib_deps.cmake`) and dependency
  preparation (`duilib_deps_run.cmake`) all call the same function instead of
  assembling names themselves. `build/pack.py` now derives its packaging candidates
  from the same rule, and `build/testing/test_cmake_scripts.py` compares both sides case by
  case to prevent future drift. This also fixes MinGW Debug packaging missing the
  `.debug` variant; `gcc.msvcrt` is now a candidate only under MSYS2 MINGW64, so an
  incompatible msvcrt library is no longer picked for UCRT64 / standalone MinGW.
- CRT identification is now derived in one place: `duilib_crt_id()` in
  `cmake/duilib_crt.cmake` is shared by `duilib_root_options.cmake` (the
  `DUILIB_CRT_ID` written into dependency stamps) and `duilib_common.cmake` (the
  `.duilib-crt` comparison when reading dependency directories), removing the two
  implementations that could diverge.
- Debug targets with a multi-config generator could not find Skia: dependency
  preparation used only `DUILIB_CONFIG` (Release by default) while configuration
  checks every Debug/Release variant. Multi-config generators now prepare both
  variants (single-config still prepares only the current one), with a new
  `deps.skia_multi_config` notice.
- Build tests no longer require cmake on PATH: `build/build.py` gained
  `find_cmake()` (`DUILIB_CMAKE_EXECUTABLE` → PATH → Visual Studio's bundled CMake),
  shared by configure/build/`doctor`/tests, so tests are no longer skipped when cmake
  is not on PATH. Besides script-level unit tests, `build.py test` now also performs
  a real configure smoke test via `build/testing/test_cmake_scripts.py` (prepare mode, no
  Skia required).
- Dependency check for Debug configurations: with `DUILIB_DEPS_MODE=off`,
  `cmake/duilib_deps.cmake` selected the Skia variant from `DUILIB_BUILD_TYPE`, but that
  variable is defined in `duilib_common.cmake`, which is only included by the example
  subprojects. The root project runs the check earlier, so the variable was empty and Debug
  was treated as Release: when `skia/out` only held the freshly built `llvm.x64.debug`,
  configuring failed with `no usable Skia library directory ... Tried: llvm.x64.release`,
  breaking `build.py --config Debug` for Windows MSVC. The check now derives Debug/Release
  from `CMAKE_BUILD_TYPE` (matching `duilib_common.cmake` and `duilib_deps_run.cmake`) and
  also knows the `--md` variants (`.debug.mdd` / `.release.md`); the error message lists the
  candidates one per line.
- Dependency preparation (re-extracting the Skia patch): after the patch archive is updated
  on Windows, a full re-extraction failed with
  `archive_write_header(): Can't unlink already-existing object` because the archive's
  `bin/ninja.exe` is in use by the running build, aborting dependency preparation.
  `cmake/duilib_deps_run.cmake` now keeps `bin/` build tools out of the regular extraction:
  a missing tool is added, an identical one is kept untouched, and a different one is staged
  and then replaced (if it is still in use, only a warning is printed and the existing file is
  kept). Source files are still overwritten as before.
- Skia builds with MinGW-w64 GCC 16: upgrading the toolchain from 15.1.0 (mingw-w64 v12) to
  16.2.0 (mingw-w64 v14) broke two places. The Skia sources inside the patch archive now
  handle both (GCC 15 and MSVC behavior is unchanged):
  - The newer `dwrite_3.h` defines `NTDDI_WIN11_ZN` and ships an early revision of
    `IDWritePaintReader` (interface with `struct_size` parameters, different
    `DWRITE_PAINT_ELEMENT` layout). That made the COLRv1 code in
    `SkScalerContext_win_dw.cpp`, written against the final Windows SDK, be selected and fail
    (`MoveToFirstChild` / `GetGradientStop` argument mismatches); MinGW now takes the existing
    fallback implementation (the same behavior as with the older mingw-w64 headers).
  - GCC 16 fails to compile the `ml3` / `ml4` variants (AVX2 / AVX512 lowp stages) with
    `internal compiler error: in convert_move, at expr.cc:226`: a 32-byte pixel value produced
    by `__builtin_convertvector` from a 16-byte memory load is passed by value to the next
    stage, and under the MS x64 ABI expand performs a cross-mode move. `SkRasterPipeline_opts.h`
    now materializes the converted value in a vector register (empty `asm` constraint) for the
    MinGW + GCC 16 AVX2/ML4 variants, so the build and the runtime are back to normal.
- Dependency preparation (Skia upgrade): when the local Skia checkout still carried the
  previous patch's edits, `git checkout` aborted with "Your local changes to the
  following files would be overwritten by checkout" and dependency preparation stopped.
  `cmake/duilib_deps_run.cmake` now saves tracked modifications with `git stash` before
  switching the ref or re-extracting the patch (instead of `reset --hard` / `clean -fd`),
  so manual edits and untracked scripts are never deleted and can be recovered with
  `git stash list` / `git stash pop`; the patch is then re-applied from the archive.
- Build messages (Chinese locale): `cmake/duilib_i18n.cmake` is included several times
  (root CMakeLists, preflight, deps). The file reset `DUILIB_I18N_LANG` to `en` on every
  include, overwriting the already-resolved `zh_CN`, so configuration and dependency
  messages after `project()` (including the new patch checks) came out in English. The
  default is now written only during the first initialization; `[OK] 目标架构 x64` and
  `[OK] Skia 已就绪` are back to Chinese.
- Build (switching Debug/Release): examples share the `bin/` output directory but
  their objects live in per-configuration trees. After building Debug, the files in
  `bin/` are newer than Release's objects, so Ninja considered the link steps up to
  date (`ninja: no work to do`) and `bin/` kept the Debug binaries. `build.py build`
  now removes examples produced by another configuration (based on
  `bin/.build-config/<target>`, still reading legacy `bin/<target>.build-config`)
  together with their stamps before linking, forcing a relink for the requested
  configuration; `--target X` only cleans that target and `--no-examples` skips the
  cleanup.
- macOS example app bundles (crash on first launch after switching Debug/Release):
  `build.py`'s cross-configuration cleanup removed the whole `bin/<target>.app`, but
  `Contents/Info.plist` is produced by CMake at configure time and is not rebuilt when
  linking. The relinked bundle therefore had no `CFBundleIdentifier`, LaunchServices
  could not resolve the running process' bundle, and SDL initialization tripped the
  `+[UNUserNotificationCenter currentNotificationCenter]` assertion. The assertion
  runs inside `dispatch_once`, so `@try/@catch` cannot intercept it. The cleanup now
  only removes what is under `Contents/MacOS` and keeps `Info.plist`, `PkgInfo` and
  the resources; cef/CefBrowser are structurally identical bundles and are covered by
  the same fix.
- SDK package test (macOS C10 example launch): `extract_package` wrote files with
  `open(..., "wb")`, always producing mode 0644, so Unix lost the executable bit and
  launching `bin/basic.app/Contents/MacOS/basic` raised
  `PermissionError: [Errno 13]`. Archive entry modes are now restored (tar:
  `member.mode`, zip: `external_attr >> 16`), skipped on Windows where POSIX
  permission bits do not exist.
- SDK package test (Linux disk space): compiler temporaries used to be written to the
  system temp directory. When `/tmp` (often a 1–2 GiB tmpfs) filled up, gcc reported
  `error closing ...s: no space left on device`, and C01/C03 were misreported as
  "C++ compiler cannot compile a simple test program" / "configure failed for the
  wrong reason". `TMPDIR`/`TEMP`/`TMP` now point to `--out-dir/<NN>/work/tmp`, and the
  run estimates the required space up front, printing a `[WARN]` hint to use a larger
  `--out-dir` when the free space is short.
- SDK package test (macOS P04/P06 false failures): `sdk_package_test.py` only looked
  for the CEF runtime under `bin/libcef_win*` / `bin/libcef_linux`, but on macOS it
  lives inside the example bundle (`.app/Contents/Frameworks/Chromium Embedded
  Framework.framework`). A `-cef` package therefore disagreed with the inferred
  capabilities, and bundled CEF headers were reported as "undeclared CEF". On macOS
  `-cef` now means "a CEF example bundle is included", while `HAS_CEF` describes
  whether the SDK ships CEF development files.
- Packaging (Windows arm64 CEF): `pack.py` rejected `--with-cef` for Windows arm64,
  although upstream `cef_builds` publishes `windowsarm64` prebuilt archives for both
  CEF 142 and 109. The import library is now collected from `lib/arm64/libcef.lib`
  and the runtime from `bin/libcef_win[_109]/arm64/`; `third_party_versions.json`
  gained the missing `windows/arm64` entry for 109, and the "rejected" unit test in
  `test_pack.py` became a collection test. The arm64 package manifest now documents
  that `--with-cef` is supported.
- Build (Windows arm64 toolchain detection): `build.py` always passed `arm64` to
  `vcvarsall.bat`, which asks for the native `Hostarm64` toolset; an x64 host usually
  only has the `Hostx64\arm64` cross tools, so an installed ARM64 toolset was still
  reported as `Visual Studio C++ tools for arm64 are not installed`. The argument is
  now chosen by host architecture (`amd64_arm64` / `x86_arm64` / `arm64`) via the new
  `_vcvars_platform` helper, with 4 unit tests; `build.py doctor --arch arm64` now
  detects Ninja and the VS toolchain correctly.
- Rendering (Windows arm64 build failure): upstream Skia excludes `SkWGL_win.cpp`
  entirely under `_M_ARM64` and `GrGLMakeNativeInterface()` returns nullptr, so ARM64
  has no WGL backend and linking failed on `SkCreateWGLContext` / `SkWGLExtensions::*`.
  `SkGLWindowContext_Windows.cpp` and `Render_Skia_Windows` no longer compile or call
  the GL backend on ARM64: `MakeGLForWin` returns nullptr and Skia rendering always
  uses the CPU path; other architectures are unchanged.
- Build (Windows arm64 manifest): `cmake/duilib_bin_windows.cmake` picked the manifest
  by pointer width only, so arm64 examples embedded `duilib.x64.manifest` and the
  ARM64 process could not start. It now selects `duilib.arm64.manifest` first based on
  `DUILIB_TARGET_ARCH_RESOLVED`, and the `cmake/README*.md` snippets were updated.
- SDK integration (arm64 cross build): when Ninja cross-compiles arm64 on an x64 host,
  `CMAKE_SYSTEM_PROCESSOR` still reports the host architecture, so
  `nim_duilibConfig.cmake` treated the consumer as x64 and rejected the arm64 package.
  A new `CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "ARM64"` fallback branch restores
  configuration and compilation for arm64 packages.
- Package test (cross-arch consumer): running an arm64 consumer on an x64 host failed
  with `OSError: [WinError 216]`, turning C01 into a false FAIL. `sdk_package_test.py`
  gained `_can_run_arch()` (an x64 host can run x86 through WOW64, not vice versa) and
  now SKIPs after configure/compile/link with a "needs arm64 environment" note, plus
  5 unit tests.
- Packaging (macOS CEF headers): `--with-cef` used to forward
  `include/duilib/duilib_cef.h` and `include/duilib/CEFControl/` on macOS as well,
  but those headers depend on `third_party/libcef` headers that are not shipped, so
  downstream could not compile with them; this also contradicted `HAS_CEF=0` and the
  release docs. macOS no longer forwards CEF headers, and the `-cef` package-name
  flag is only added when the cef/CefBrowser example bundles are actually collected.
- SDK package test (C07/C08/C09 runtime): these scenarios re-compressed the whole
  extracted package into tgz / tar.bz2. A Debug CEF package can be several GB, so a
  single scenario ran for more than ten minutes with Python pegging one CPU core (it
  was not an infinite loop). They now build a representative small archive from the
  smallest header, library and runtime resource, with a rebuilt `SHA256SUMS`; the
  verdict is unchanged, runtime no longer depends on package size, and the full
  package is still covered by P01–P03 and P07.
- Dependency preparation (SDL3): when the local `<deps-root>/SDL` checkout sat on
  another branch/tag than the manifest ref, the script compiled that source anyway
  and the completion stamp only recorded the manifest ref name, so the resulting
  library was adopted as if it were the manifest version. `deps` now switches the
  checkout to the manifest tag/commit first (no network access when the commit
  already exists locally, so `--offline` works too) and records the source commit
  in `.duilib-sdl`; stale artifacts are rebuilt after the switch (SDL3 is rebuilt
  once when upgrading to this version).
- Dependency preparation (Skia patch, mechanism superseded later): an existing patch
  archive was reused as long as the file name matched, so an outdated copy committed
  under the same name by an external repository kept the old Skia artifacts from ever
  updating; the old implementation checked the archive against that repository's
  commit before use. The archive now ships with this repository in `build/skia_patch/`
  and is verified against the manifest through `SHA1.txt` (see above).
- Dependency preparation (Skia source): tag/branch refs selected with `--skia-ref`
  were not checked against the local worktree; they are now aligned like commit
  refs (a branch only requires being on that branch, without chasing new remote
  commits).
- Build (Windows link dependencies): Skia and SDL3 static libraries were passed to
  `target_link_libraries` by name (with `link_directories`), so Ninja did not
  track them as link dependencies; after rebuilding a dependency the example
  binaries were not relinked and packages could ship binaries built against the
  old libraries. Static libraries are now linked by absolute path on all
  platforms (MSVC `SDL3-static[d].lib`, MinGW `libSDL3.a`, Skia `.a`/`.lib`);
  shared libraries (Unix SDL3 `.so`/`.dylib`) keep the plain names resolved by
  `-l` so build-machine paths are not baked into dylib `install_name`/rpath.
- Build (Windows examples): Debug enables incremental linking by default, and
  linking many examples in parallel occasionally failed with
  `LNK1000: Internal error during IncrBuildImage` (plus stale `.ilk` files).
  Examples now pass `/INCREMENTAL:NO`; the extra link time is negligible.
- Build (Windows DLL / libjpeg-turbo): DLL mode links the dynamic
  `turbojpeg.lib` import library and copies `turbojpeg.dll` into `bin/` after
  building, instead of linking the `/MT`-built `turbojpeg-static.lib` and
  triggering `LNK4098` (mixed `/MT` and `/MD` objects).
- Build (MSBuild CRT switching): `CommonSettings.props` records
  `duilib_crt_mode.txt` in each project's `IntDir` and deletes stale
  `.obj/.pch` files (including the CEF wrapper) after `duilib_dll.flag`
  changes, fixing the VS incremental build that does not track compiler-option
  changes and kept linking old `/MT` objects.
- Release package tests (Windows long paths / x86 CRT): extraction now strips
  the archive's top-level package directory and package work directories use
  short ordinal names, keeping CEF headers and MSBuild `.tlog` files under
  `MAX_PATH` (`FileNotFoundError`, `MSB6003`). For `/MD` MSVC packages the
  VS 2022 runtime is copied next to the executable before running consumers,
  avoiding x86 crashes caused by the old `SysWOW64` runtime.
- Release package tests (DLL package JPEG misdetection): `infer_capabilities()`
  only looked at `lib/`, while a DLL package ships the runtime
  `bin/turbojpeg.dll`, so P04 reported "metadata HAS_JPEG=1, actual files 0"
  and C02 configured the consumer with the wrong feature set. Static packages
  now look at `lib/turbojpeg*.lib` and DLL packages at `bin/turbojpeg.dll`;
  a unit test covers the DLL case.
- Packaging (same-name Debug/Release examples): a POST_BUILD step now records the
  configuration under the hidden directory `bin/.build-config/<target>` (older
  builds wrote `bin/<target>.build-config`, which `pack.py` still reads and the
  stamp step removes when the target relinks); `pack.py` skips examples built for
  the other configuration and only warns when the marker is missing, instead of a
  blanket "may be mixed" warning.
- Dependency preparation (SDL3): Debug and Release produce the same
  `SDL3-static.lib` name and install into one prefix; both configurations were
  built and Release was installed last, so Debug builds actually linked the
  Release static library (`/MTd` vs `/MT`, `/MDd` vs `/MD`). Single-config
  generators (Ninja, the `build.py` default) now build and install only the
  current configuration, and the stamp records the configuration so switching
  between Debug/Release rebuilds it; multi-config generators (Visual Studio)
  still build both and print a notice that Debug links the Release library.
- Build (CMake example list): `DUILIB_EXAMPLES` wrote its derived value into the
  cache, so after turning `DUILIB_ENABLE_CEF` off the old list still contained
  `cef`/`CefBrowser` and linking failed with unresolved `CefManager::GetInstance`
  symbols. The platform default list is now re-derived on every configure (a
  cached value is treated as a user override only when it differs from the
  defaults and from the previously derived list), and the root project also
  skips CEF examples with a notice when `DUILIB_ENABLE_CEF=OFF`.
- `build.py`: `DUILIB_ENABLE_CEF` is a stateful cache entry too; passing
  `--cmake-arg=-DDUILIB_ENABLE_CEF=OFF` once made later builds keep it off. It is
  now passed explicitly on every configure (ON for Windows MSVC, Linux and
  macOS; OFF for MinGW/MSYS2 and FreeBSD), and `--cmake-arg` still wins.
- Packaging (SDK integration): `NimDuilibPackageRuntimeDlls` used to list the CEF
  runtime DLLs from `bin/libcef_win[_109]/<arch>/` as flattened names, so
  downstream `nim_duilib_copy_runtime` tried to copy a non-existent `bin/<name>`
  and the build failed. The metadata now lists only DLLs directly under `bin/`,
  and `nim_duilibConfig.cmake` also filters by existence so older packages keep
  working. The CEF runtime is still deployed by copying that subdirectory, as
  documented.
- Build (macOS CEF examples): `cef.app`/`CefBrowser.app` did not ship the SDL3
  dylib in `Contents/Frameworks` and had no relative rpath pointing there, so the
  apps only ran through the builder's absolute SDL3 path. The post-build step in
  `duilib_copy_sdl_bundle.cmake` now copies `libSDL3*.dylib` (preserving the
  version links) and sets the main executable's rpath to
  `@executable_path/../Frameworks` (Helpers use `@executable_path/../../..`);
  a user-provided static SDL3 is detected and the copy is skipped.
- Build (macOS): CEF binary distributions usually ship only the Release framework,
  so a Debug build failed while copying
  `Debug/Chromium Embedded Framework.framework`. Configuration now checks both
  `Debug/` and `Release/`, falls back to Release with a status message when the
  Debug framework is missing, and fails early with a `CEF_ROOT` hint when neither
  exists.
- Build tools: `autotest.py` and `sdk_package_test.py` now default their output root to
  the system temp directory (`tempfile.gettempdir()`) instead of hard-coded
  `C:\develop\temp` and `/tmp`, so no code changes are needed on another machine. The
  examples in `README`, `README.en.md` and `sdk-package-test.md` were updated to match.
- Dependency preparation (Windows): the LLVM root used by Skia is no longer hard-coded
  to `C:/LLVM`; it is detected from `-DDUILIB_LLVM_ROOT`, the `LLVM_ROOT` environment
  variable, `C:/LLVM`, `Program Files/LLVM`, and the Visual Studio bundled LLVM, in
  that order.
- Build (macOS): linking example programs made ld64 report "ignoring duplicate
  libraries" (`-lpthread`, `-lSDL3` and the Skia libraries were listed more than once;
  the linker ignores duplicates anyway). The warning is suppressed by adding
  `-Wl,-no_warn_duplicate_libraries` when the linker supports it.
- Examples (controls): `TabCtrlForm.h`/`TabCtrlForm.cpp` lacked a trailing newline and
  `TimelineForm.cpp` had an incremented but unread `nIndex`, triggering
  `-Wnewline-eof` and `-Wunused-but-set-variable`; the newlines were added and the
  unused variable removed.
- Build (Windows/CEF): the main project uses C++20 while `libcef_dll_wrapper` is pinned
  to C++17 upstream, so the compile line contained both `/std:c++20` and `/std:c++17`
  and produced warning D9025. The wrapper targets (including the 109 variant) now set
  `CXX_STANDARD 17` locally, so the global standard is no longer overridden.
- Dependency preparation (UOS): like the legacy scripts, UnionTech UOS always uses
  `gcc/g++` (for both Skia and the main build) to avoid clang++ link errors there.
- Dependency preparation: the Skia patch archive now records a content fingerprint and
  an "already applied" check (`skia/.duilib-patch`); unchanged patches are not extracted
  again, so source mtimes are preserved and Skia is not rebuilt from scratch.
- Dependency preparation (CEF): a cached archive with a mismatching sha256 is removed
  and downloaded again; archives passed through `DUILIB_CEF_ARCHIVE` still fail without
  being deleted, so user-provided files are never destroyed.
- Dependency preparation: curl downloads now use `--speed-limit 100 --speed-time 120`,
  aborting a stalled transfer and retrying with the shared policy instead of hanging
  forever under unlimited retries.
- `build.py` (MSYS2): compilers must target mingw-w64 (clang first, then gcc) or a clear
  error is shown, preventing MSYS-targeted compilers from producing non-Windows binaries.
- Dependency preparation: the Skia source repository now matches the legacy scripts
  (`https://github.com/google/skia.git`); the previous `skia.googlesource.com` URL was
  unreachable on some networks. Skia/SDL clone URLs are read from the version manifest
  instead of being hard-coded in the script.
- `build.py`: options placed before a subcommand (e.g. `--config Debug build`) were
  overwritten by the subcommand defaults; subcommand parsers now suppress defaults.
- `build.py`: reusing the same `out/<arch>/<Config>` after switching compilers
  (MSVC ↔ MinGW) kept the stale CMake cache and failed to configure; the build tree
  is now cleared automatically when the compiler changes.
- Dependency preparation: on Unix the Windows `gn.exe`/`ninja.exe` inside the Skia
  tree was selected, and the PATH fallback was skipped because the result variable
  had already been set to an empty string (so `gn` was reported missing). `.exe`
  files are now used on Windows only; Unix searches PATH through a separate
  temporary variable.
- `build.py`: `vcvarsall` output (`Path`) and the inherited `PATH` coexisted, so tool
  lookups saw the stale value.
- `build.py doctor`: the preflight ran with `DUILIB_DEPS_MODE=off`, which skipped the
  dependency tool checks entirely, so `gn` was missing from the environment summary.
  `gn` is now always checked; `doctor` uses `prepare` and fails when it is missing,
  while `build --no-deps` (`off`) only warns so builds reusing prepared dependencies
  still work.
- Preflight: non-Windows platforms now require a matching `gcc/g++` or `clang/clang++`
  pair; `CC`/`CXX` are honoured when set, otherwise gcc is probed before clang.
- Dependency preparation: the Skia build scripts invoke `python3` and do not accept
  `python` / `py -3`, while the preflight accepted either, so the failure only showed
  up while compiling Skia. The preflight now warns when `python3` is missing, and the
  Skia build step aborts with an error before compiling.
- Docs and command examples: macOS/Linux/FreeBSD usually provide only `python3`, so the
  documented `python` invocation of `build/build.py` failed with "command not found";
  examples now use `python3 build/build.py`.
- Dependency preparation (macOS): `SDL3 build failed` was reported even after a successful
  SDL3 build and install; the readiness check only accepted `libSDL3.so`, while macOS
  installs `libSDL3.dylib`. macOS is now checked for the dylib.
- CEF examples (macOS): the Helper sub-targets did not receive duilib's include/link
  directories, so compilation failed with `fatal error: 'duilib/duilib.h' file not
  found`; Helpers now use the same directory settings and link dependencies as the
  main target.
- Root CMake project (macOS): the CEF wrapper (`libcef_dll_wrapper`) was not built even
  though the CEF examples link against it; macOS now builds the wrapper as well, with
  output in `lib/<Config>`.
- CEF examples (macOS/Linux): the wrapper's link name `cef_dll_wrapper` differs from its
  target name `libcef_dll_wrapper`, so `target_link_libraries` created no build
  dependency and Helpers could link before the wrapper was built, failing with
  `ld: library 'cef_dll_wrapper' not found`. The wrapper target now also provides an
  ALIAS named `cef_dll_wrapper`, so linkers referencing that name get the absolute path
  and the build dependency (the link name is unchanged and packaging is unaffected).
- Root CMake project: the libpng/zlib targets are renamed from `png_static`/`zlibstatic`
  to `duilib-png`/`duilib-zlib` so they match the library file names. `DUILIB_LIBS`
  previously linked by file name, so no build dependency was created and parallel builds
  could link before the libraries existed (`library 'duilib-png' not found`); with the
  rename CMake uses absolute paths and tracks the dependencies automatically. libpng is
  built embedded with `SKIP_INSTALL_ALL` to avoid export errors from linking the
  non-exported `duilib-zlib` target.
- Skia's toolchain is now decoupled from the main build: non-Windows platforms prefer
  `clang/clang++` (GCC-built Skia performs noticeably worse) and only fall back to
  `gcc/g++` when clang is missing; artifacts land in `out/llvm.<arch>.release` or
  `out/gcc.<arch>.release` accordingly.
- Fixed `SDL3 build failed` after a successful first SDL3 build: the `.duilib-sdl`
  completion marker was written after the readiness check, so the very first install
  always failed; it is now written before the check.
- Unix examples now use relative rpaths (`$ORIGIN` / `@loader_path`, including
  `../lib` and `libcef_linux`) so packaged binaries load the bundled SDL3/CEF
  libraries instead of the builder's absolute paths; the packer also detects Unix
  examples by the executable bit (previously `.exe` only).
- When packaging without CEF (`--with-cef` omitted), the `cef` and `CefBrowser`
  examples (`cef.exe`/`CefBrowser.exe` on Windows) are skipped automatically so the
  package never contains binaries that cannot start; the bundled README says so.
- Packaging (Linux): the CEF wrapper's Unix artifact drops the `lib` prefix
  (upstream CMake sets `PREFIX ""`), producing `cef_dll_wrapper.a`, which was not
  in `pack.py`'s collection whitelist — `--with-cef` failed with
  "missing libcef_dll_wrapper". Name normalization now maps the prefixless name
  back to the whitelist name; the packaged file keeps its original name (both
  spellings are accepted by `nim_duilibConfig.cmake`).
- Dependency prep (Unix): the SDL3 completion stamp included the build
  configuration, but on Unix SDL3 is always built as a Release shared library
  independent of duilib's Debug/Release, so switching configurations needlessly
  rebuilt SDL3; the configuration component is now kept on Windows only.
- Dependency prep (CEF): `_duilib_cef_tracked_dir` ignored the platform and
  always returned `libcef_win[_109]`, so Linux/macOS compared versions against
  the Windows tracking header; it now returns `libcef_linux` / `libcef_macos` /
  `libcef_win[_109]` per platform.
- Packaging supports the macOS CEF example App Bundles (`bin/cef.app`,
  `bin/CefBrowser.app`): with `--with-examples`, `--with-cef` controls whether they
  ship, exactly like other platforms — omitted means skipped with a warning, specified
  means the whole directory (CEF framework, Helpers and symlinks under
  `Contents/Frameworks`) is collected with its original layout. On macOS `--with-cef`
  only controls examples; it collects no CEF development files or runtime (bundles
  carry the framework themselves). The previous "error out" behaviour is removed.
- CEF example App Bundles (macOS): the programs link dynamic SDL3 (`SDL_SHARED=ON`
  at build time), but `duilib_cef_macos.cmake` neither copied `libSDL3*.dylib`
  into `Contents/Frameworks` nor set an rpath for it. They only ran because the
  rpath still contained the builder's absolute SDL3 path, so moving the bundle or
  using another machine failed to load the dylib. The build now copies the dylib
  into the bundle, sets the main executable's rpath to
  `@executable_path/../Frameworks` and each Helper's rpath to
  `@executable_path/../../..` (a Helper executable lives in
  `Contents/Frameworks/<Helper>.app/Contents/MacOS`); packaging collects it with
  the bundle.
- Only the `cef` and `CefBrowser` examples link CEF: with `DUILIB_ENABLE_CEF` enabled
  in the root project, every example used to link `libcef` (`ldd` on Linux showed
  `libcef.so` for `basic` and friends). This is now controlled per example by
  `DUILIB_EXAMPLE_CEF`; `DUILIB_ENABLE_CEF` only decides whether the library compiles
  the CEF control sources.

- CEF 109 (Windows CMake): the root project always added `libcef_win` (latest) for
  the wrapper, and the 109 wrapper target was still named `libcef_dll_wrapper`
  instead of the `libcef_dll_wrapper_109` the link side expects (link failure or
  the latest sources compiled against 109 headers). The root project now picks the
  directory from `DUILIB_CEF_VERSION`, and the 109 wrapper target is renamed to
  `libcef_dll_wrapper_109`.
- CEF 109 (Windows CMake, Debug): with `USE_SANDBOX=ON` the wrapper defines
  `_HAS_ITERATOR_DEBUGGING=0`, conflicting with the Debug project's default
  `_ITERATOR_DEBUG_LEVEL=2` (LNK2038). The project does not link
  `cef_sandbox.lib`, so 109 configurations now force `USE_SANDBOX=OFF`.
- `build.py pack --sdl`: `--sdl` is a build switch only; the package does not
  include SDL3 (that needs `--with-sdl`). A hint is now printed so the package
  contents are not misread.
- `build.py --dry-run`: the `pack` and `test` subcommands used to ignore it and
  run for real; they now print the command only, like the other subcommands.
- `pack.py`: when one `lib/<arch>/<Config>` holds both MSVC `.lib` and MinGW
  `.a` files (switching toolchains does not delete old libraries), toolchain
  detection could pick the wrong one; packaging now fails with a request to
  clean that directory instead of silently producing a wrong package.
- MinGW example linking: a single Debug example can exceed 200 MB, so linking
  several in parallel makes `ld` consume a lot of memory (`out of memory` on
  8 GB machines). GNU ld now gets `-Wl,--no-keep-memory` to lower the peak (use
  `--jobs 2` if memory is still tight); lld (clang/CLANG64) does not accept the
  flag and is left unchanged.
- Argument validation: an unknown `--skia-ref` / `--sdl-ref` key now names the
  key and the fix instead of a generic "third_party_versions.json is invalid";
  a missing `--cef-archive` file is reported immediately instead of failing
  later during the CMake configure step.
- `pack.py --with-cef`: when the wrapper for the selected version is missing
  (typically a build made with `--cef-version 109` packed without that flag),
  the error names the CEF version actually present in the lib directory and
  the matching `--cef-version` to pass.
- `pack.py --with-examples` (Windows): `bin/` is shared by all architectures,
  so packaging an x86 SDK used to collect leftover x64 examples. The PE COFF
  Machine field is now checked; mismatching exe/dll files are skipped and
  packaging is blocked (clean `bin/` or use `--allow-missing`).
- `build.py`: stateful options such as `DUILIB_MD`, `DUILIB_BUILD_EXAMPLES`,
  `DUILIB_ENABLE_SDL`, `DUILIB_CEF_VERSION` and `DUILIB_SKIA_REF` were only set
  when passed, so reusing an `out/<arch>/<Config>` directory kept stale values
  in the CMake cache (e.g. a plain build after `--no-examples` no longer built
  examples). Every invocation now passes the resolved values explicitly, so the
  result depends only on the current command line.
- Dependency preparation: the SDL3 build directories are keyed by
  architecture/config only, independent of the toolchain. After switching
  toolchains or runtimes (MSVC <-> MinGW, /MT <-> /MD) the old CMake cache kept
  the previous compiler, so e.g. `--sdl` under MinGW still invoked `cl.exe` and
  failed without the MSVC environment. The `.duilib-sdl` stamp is now compared
  first; on a CRT mismatch the SDL3 build directory is cleared and reconfigured.
- `build.py --dry-run`: `build` and `clean` still printed "build finished" /
  "removed" although they only printed commands; the completion messages are now
  suppressed in dry-run mode, matching `pack`/`test`.
- SDK test consumer project (`build/sdk_test`): `NIM_DUILIB_SDK_DIR` may now be omitted
  or given as a relative path. After unpacking, placing `sdk_test` inside the SDK root
  and running `cmake -S ./sdk_test -B ./build -DNIM_DUILIB_SDK_DIR=./` resolved the
  relative path against the build directory, so `find_package(nim_duilib CONFIG)`
  could not find `lib/cmake/nim_duilib/nim_duilibConfig.cmake`. Relative paths are now
  resolved against `sdk_test` itself, its parent/grandparent, and the build directory
  (and its parents), taking the first hit, so
  `-DNIM_DUILIB_SDK_DIR=./nim_duilib-<version>-<platform>` also works when `sdk_test`
  sits next to the unpacked directory. Omitting the variable enables automatic layout
  detection; on failure the error lists every directory that was tried.
- Unit tests (macOS): `test_build.SkiaPatchTests.test_existing_repo_is_pulled` compared
  against the raw temp directory path, while the deps root in `build.py` is `resolve()`d
  to the real path; on macOS `/var` is a symlink to `/private/var`, so the strings
  differed and the test failed. The assertion now compares `Path.resolve()`d paths;
  Windows/Linux results are unchanged.
- Linking (libjpeg-turbo 3.2.x + duilib-zlib): since libjpeg-turbo 3.2, the upstream
  prebuilt `turbojpeg-static.lib` embeds spng + zlib (for PNG support in
  `tjLoadImage`/`tjSaveImage`), so linking `turbojpeg.c.obj` also drags in the bundled
  `zutil.c.obj`. Its embedded zlib is renamed with `Z_PREFIX`, but `z_errmsg` in
  `zutil.c` is not in the `zconf.h` prefix list and keeps its original name, colliding
  with this project's duilib-zlib and producing `LNK2005` at static link time (3.1.x
  did not bundle zlib, so the problem did not exist before the upgrade). duilib-zlib
  now compiles with `z_errmsg=duilib_z_errmsg` (an internal symbol that is only used
  by `zutil.h` and is not part of the public `zlib.h` API, so the rename does not
  change behaviour); both builds are updated, CMake
  (`duilib/third_party/zlib/CMakeLists.txt`) and Visual Studio
  (`duilib/third_party/zlib/win32/zlib.vcxproj`). A minimal project linking both
  `duilib-zlib.lib` and `turbojpeg-static.lib` now links successfully.
  On 2026-10-29 the SDK test suite's C01 consumer scenario re-verified the fix
  after rebuilding `lib/x64/Release/duilib-zlib.lib` (the old archive predated
  the fix commit and still carried the original symbol): `PASS=15 FAIL=0 SKIP=4`.
  The x86 and arm64 `duilib-zlib.lib` archives were rebuilt as well; all three
  Windows architectures now export `duilib_z_errmsg` and no bare `z_errmsg`.
- Build messages (duplicate status markers): when cmake was missing,
  `build.py doctor` printed `[WARN]  [WARN] cmake not found ...` because the
  wrapper adds the marker while the message already carried one, and
  `deps.skia_patch_tool_in_use` carried its own `[deps]` marker on top of the
  `[WARN]  ` prefix. Catalog messages no longer carry markers, and the new
  `test_build.MessageCatalogTests.test_markers_not_duplicated` statically scans
  the CMake and Python call sites, failing when a message starting with
  `[OK]`/`[WARN]`/`[INFO]` would be emitted through a wrapper that prefixes one.
- Build docs aligned with the implementation: the in-tree build snippet in
  `cmake/README.md` / `README.en.md` now shows the current
  `cmake.in_tree_build` message plus its Hint, the Q1 platform error reads
  `unsupported platform` (it was `Unknown OS`), the macOS CEF fallback line in
  `build/docs/build-reference.md` is rendered in Chinese with the English original in
  parentheses (`build-reference.en.md` stays English), and
  `build/testing/docs/sdk-package-test.md` notes that the test project's messages are fixed
  Chinese. The "Build message catalog" sections of `cmake/README*.md` also list
  the places that deliberately bypass the catalog (internal guards, the build
  stamp script, key/value dumps, the packaged `packaging/cmake/*` files), and
  `Packaging-Follow-Up-Items.md` gained P2-6 recording the decision on the
  language of in-package messages.
- macOS App Bundle zip resource mode could not find the archive:
  `GetResourceZipPath()` derived the path from the parent of
  `GetResourceRootPath()`, but in zip mode the bundle has no `resources`
  directory, so the root path falls back to "executable directory + resources/"
  and the parent becomes `bin/`, making the lookup happen outside the bundle.
  On macOS it now looks for `<App>.app/Contents/Resources/duilib/resources.zip`
  first and only uses it when it exists; otherwise the previous fallback is
  kept. Non-bundle programs are unchanged.
- Build docs aligned again with the implementation: `preflight.dev_packages_hint`
  now points to `build/docs/linux-dependencies.md` (package lists are in
  `build/docs/build-reference.md`, section 8); the Linux system-library comment in
  `duilib_preflight_tools.cmake` now matches the behaviour (`pkg-config` missing
  only warns, missing libraries fail once) and its unused variable is gone; the
  ninja bootstrap and phase B preflight rows in `cmake/README*.md` describe the
  actual lookup order and checks; `build/README(.en).md`,
  `build-reference(.en).md`, `linux-dependencies(.en).md`, the root
  `README(.en).md` and the AI guides all state Python 3.8+ (matching `build.py`).
- New `build/testing/test_docs.py`: `build.py test` now checks relative Markdown links
  inside the maintained scope (code blocks and inline code are ignored) and
  Chinese/English pairing for top-level `docs/` documents; the historical
  `docs/misc/` tree is excluded. Links in `docs/Summary(.en).md` that pointed to
  moved headers were fixed as well.
- Test documentation now matches the implementation: `build/testing/docs/sdk-package-test.md`
  lists the current default CEF 156 instead of CEF 142 (`pack.py --cef-version`
  still accepts `latest`/`109`), states Python 3.8+, and describes the 11 required
  files that `check_layout()` really verifies instead of 10; the previously
  undocumented `--lang` option is listed as well, and `--keep` now describes the
  real `<out>/<NN>` directory name. The status table in
  `build/testing/docs/arm64-test-plan.md` no longer says CEF 109 packaging is untested
  (W-A07/W-P25 passed) and notes that 142 was the manifest default at the time,
  while 156 is the current default.
- Build documentation completed: the package-name rule in `build/README(.en).md`
  now includes `-mingw-gcc|-mingw-llvm` and `-dll` (matching
  `pack.py:build_package_name()` and `docs/Release(.en).md`); the
  `duilib_bootstrap.cmake` line in the `cmake/README(.en).md` tree now shows the
  real lookup order (the VS install directory is looked up by `build.py`, not by
  that script), and the phase A preflight tool list also names make, cc/cxx, gn
  and curl/wget.
- The Visual Studio generator name was still hard-coded for machines that only
  have VS 2026 (or both VS 2022 and VS 2026): `build.py` always fell back to
  `Visual Studio 17 2022` when no Ninja was found, and `sdk_package_test.py`
  used the same literal to decide "no MinGW compiler in this environment" and
  passed it explicitly in the negative architecture scenario, so a VS 2026-only
  machine failed to configure and MinGW packages turned from SKIP into FAIL.
  New `build.py:vs_generator_name()` maps the install directory
  (`...\Microsoft Visual Studio\{2017|2019|2022|18}\...`) to
  `Visual Studio 15 2017` … `Visual Studio 18 2026`, falling back to the 2022
  name when unknown, and is used by `detect_toolchain()`, `build_block_reason()`
  (now testing `startswith("Visual Studio")`) and `check_negative_arch()`; new
  `test_build.VsGeneratorTests` (3 cases) and
  `test_sdk_package.BuildBlockReasonTest` (4 cases). The Visual Studio generator
  examples in `docs/Release(.en).md`, `build/testing/docs/sdk-package-test.md` and
  `TRAE.md`/`WORKBUDDY.md` now note that the generator name follows the installed
  VS version (VS 2022: `Visual Studio 17 2022`, VS 2026: `Visual Studio 18 2026`).
- The message catalog only checked for references to missing keys; dead keys
  (`messages.json` entries no source uses any more) went unnoticed. New
  `MessageCatalogTests.test_no_orphan_keys` requires every key name to appear as a
  string in `cmake/**/*.cmake`, the root and `duilib/CMakeLists.txt` and
  `build/*.py` (tests excluded); keys passed as data (for example
  `sdk.scn_p01` in `SCENARIO_ORDER`) count as references too. All 706 keys are
  currently referenced.
- Build reference gap filled: the common-options table in
  `build/docs/build-reference(.en).md` now documents the `pack` subcommand's
  `--pack-arg` (appended verbatim to the `pack.py` command line), with
  `--pack-arg=--list` and `--pack-arg=--allow-missing` as examples, matching
  `build.py`.
- `build/release.py` now predicts and verifies package names correctly:
  `package` did not pass `is_dll`, so `--dry-run` omitted `-dll` in DLL mode, and
  the post-packaging check opened that predicted file name only. The macOS `-cef`
  suffix requires CEF example app bundles to actually be collected, and a duilib
  DLL whose PE architecture does not match is not collected during a cross-arch
  package, so the predicted name could differ from the real one and the check
  failed with "package does not exist". New `_expected_runtime_dll()` (same rules
  as `pack.collect_duilib_runtime_dll()`: `duilib32[_d].dll` for x86, `_d` for
  Debug) feeds `build_package_name(is_dll=...)`, and the check now verifies the
  archives newly created in the output directory, reporting the new
  `rel.pack_output_missing` message only when nothing new appeared. New
  `build/testing/test_release.py` (15 cases covering package-name prediction, archive
  discovery, `git status` path parsing and `dist/` ignore rules, and CHANGELOG
  section extraction); the file table in `build/README(.en).md` and the release
  process in `docs/Release(.en).md` document it.
- SDK integration docs completed: the Visual Studio property table in
  `docs/Release(.en).md` now lists `NimDuilibUseManifest` (default `1`; `0` skips
  embedding `msvc/manifest/duilib.<arch>.manifest` for the project Platform), and
  the autotest section of `build/README(.en).md` documents `--smoke` and
  `--build-timeout` (smoke runs only for Release presets and is skipped when the
  example architecture differs from the host; the build timeout defaults to
  3600 seconds).
- `--lang` documentation gaps: the `pack.py` option table in
  `docs/Release(.en).md` and the autotest section of `build/README(.en).md` did not
  mention the option although all five entry points support it. They now document
  the resolution order (`--lang` / `DUILIB_LANG` -> `LC_ALL`/`LC_MESSAGES`/`LANG`
  -> system locale -> `en`), that the last occurrence wins, and that `release.py`
  subcommands accept it as well.
- Console language was inconsistent between scripts: the `pack.py` / `build.py` /
  unit-test processes started by `build.py pack`, `release.py package` and
  `autotest.py` did not inherit the resolved `--lang` and fell back to the
  environment and system locale, so `--lang en` on a Chinese system printed a mix
  of languages; the in-process `pack.verify_package()` call from `release.py` also
  used the `pack` module's own `MESSAGES`. `build.py pack` and
  `release.py package` now forward `--lang <resolved>` explicitly, `autotest.py`
  passes `DUILIB_LANG` to every child process, and `release.py` syncs
  `pack.MESSAGES` in `main()`. In addition, the `_requested_lang()` prescan of all
  five entry points returned the first `--lang` while argparse uses the last one
  (`--lang en build --lang zh_CN` made `--help`, the previewed command and the
  parsed arguments disagree); it now returns the last occurrence. New 4 cases
  (`test_build.PackCommandTests.test_language_is_forwarded_to_pack`,
  `test_release.PackageLanguageTest`, `test_autotest.ChildEnvironmentTest` 2 cases).
- MinGW built Skia once per configuration: `deps` uses the same GN arguments for
  MinGW Debug and Release (`is_debug=false`, no `/MTd` style runtime switch), but the
  candidate list put `<prefix><gcc|llvm>.<arch>.debug` first, so Debug and Release
  each built a copy (about 6 minutes and one extra copy on disk per configuration)
  and the copy built for Debug was never picked up by Release builds. MinGW Skia
  candidates no longer depend on the configuration and are now
  `<prefix><gcc|llvm>.<arch>.release`, matching the SDL3 variant naming and
  `pack.py`. Existing `.<arch>.debug` directories are no longer selected
  automatically (point at one explicitly with `--skia-lib-dir` /
  `-DDUILIB_SKIA_LIB_SUBPATH`). The notes in `build/docs/build-reference(.en).md`,
  `build/README(.en).md` and `cmake/README(.en).md`, plus the expected values in
  `build/testing/test_cmake_scripts.py`, were updated accordingly.
- `deps --dry-run` expanded the plan from a stale cache while the build tree was about
  to be re-created: after a compiler switch (MSVC ↔ MinGW) or a runtime/DLL mode switch
  (`--md`/`--dll`) a real `deps` run clears and reconfigures the build tree first, yet the
  dry-run still ran `duilib_deps_plan` and printed the old toolchain's or old mode's
  `gn`/`ninja` arguments. `cmd_deps()` now forwards the results of
  `reset_stale_build_dir()` and `reset_stale_build_mode()` to `_print_deps_plan()`, which
  prints the new `deps.plan_reset` message plus a hint instead of running the plan target
  (new case `test_build.DepsPlanPrintTests.test_reset_pending_skips_plan`).
- State messages printed by `--dry-run` used completed-action wording ("removing",
  "synchronized") although a dry-run removes and writes nothing: `build.compiler_outputs`,
  `build.config_switch`, `build.dll_flag`, `build.toolchain_changed` and
  `build.mode_changed` now say "will remove / will be discarded / will be synchronized",
  which holds for both real runs and dry-runs (Chinese and English kept in sync).
- `build/docs/build-reference(.en).md` claimed that `--dry-run` never configures, which does
  not match the code: the plan target runs through `cmake --build`, so when a
  `CMakeLists.txt` or a `cmake/*.cmake` file is newer than the build system, CMake re-runs
  the configure step first (it only updates the build tree under `out/`; no dependency
  preparation, no network access, no compilation). The docs now separate "the dry-run
  never configures on its own" from "CMake regenerates because the configuration is out
  of date".
- The Visual Studio integration note in `docs/Release(.en).md` only said "the full static
  set or the DLL import library plus system libraries", without listing what the property
  sheet derives from the package metadata: it now lists the system libraries (SDL packages
  add `Version`/`Winmm`/`Setupapi`/`Hid`/`Mincore`/`Dinput8`, WebView2 packages add
  `WinInet`), the Skia and optional plus `duilib*` set for static packages, the single
  `duilib.lib` import library for DLL packages, `/DELAYLOAD:libcef.dll` for static + CEF
  packages and `/NODEFAULTLIB:"libcmt.lib"` for static Debug packages. It also states that
  `NimDuilibSystemLibs` / `NimDuilibLinkLibs` are assigned inside the property sheet, so
  overriding them before the import has no effect; append extra libraries through
  `AdditionalDependencies`.

## [1.0.2026.1023] - 2026-10-23

### Added

- Release packaging script `build/pack.py`: collects already-built artifacts
  under the SDK contract and produces zip/tgz archives with `MANIFEST.txt`,
  `SHA256SUMS` and an in-package `VERSION`.
- Release orchestration script `build/release.py` with `check`, `package`,
  `finalize` and `clean`; it never performs git write operations.
- Integration layers inside the package: VS `msvc/nim_duilib.props`, `.targets`
  and x64/x86 manifests; CMake `lib/cmake/nim_duilib/*.cmake` providing
  `nim_duilib::duilib`.
- Top-level user documentation ships with the SDK, with Markdown links rewritten
  for the package layout.
- `--with-cef` now also packages the CEF runtime, keeping the
  `bin/libcef_win[_109]/<arch>/` layout (`libcef.dll`, `*.pak`, `icudtl.dat`,
  `locales/`, ...) on Windows.
- `MANIFEST.txt` and the release documentation state that WebView2 depends on
  the Microsoft Edge WebView2 Evergreen Runtime installed on the system and
  that the SDK only ships the loader; dynamic/static loader usage and
  troubleshooting are documented.
- The release documentation and `MANIFEST.txt` add Windows package verification
  commands (PowerShell `Get-FileHash`, `certutil -hashfile`) that do not require
  `sha256sum`.
- License compliance: added `licenses/expat.LICENSE.txt` (expat bundled by Skia,
  MIT) and `licenses/RobotoMono.LICENSE.txt` (bundled font, Apache-2.0), plus
  `docs/misc/License-Compliance.md` mapping shipped components to their
  licenses and package files.
- Release documentation: `docs/Release.md`, `docs/misc/Release-Checklist.md` and
  the packaging work record.

### Changed

- Version numbers are unified in `duilib/duilib_version.h`; `msvc/dllRes/version.h`
  is now an RC adapter.
- Resources moved to `bin/resources/`, next to the example programs.
- Package names gain feature suffixes: `-sdl`, `-cef` / `-cef109`, `-examples`,
  `-debug`, so packages of the same version can coexist under `dist/`.
- `docs/` ships only top-level user documentation; subdirectories such as
  `misc/` and `specs/` are not packaged.
- Archive semantics: tar entries use the source file permissions (executable and
  setuid bits preserved) and zip stores symbolic links as `S_IFLNK` entries, so
  Unix packages keep the `.so` link chain and executable permissions after
  extraction; symbolic links are no longer listed in `SHA256SUMS`.
- Reproducible builds: `SOURCE_DATE_EPOCH` normalizes archive entry times, the
  gzip header and the build time in `MANIFEST.txt`; without it, entries use
  source/artifact mtimes and are sorted, so consecutive packings of unchanged
  input are byte-identical.

### Fixed

- Fixed the macOS build failure caused by the root `VERSION` file clashing with
  the standard `<version>` header.
- The SDK integration layers (VS property sheet and CMake config) now add
  `/NODEFAULTLIB:"libcmt.lib"` for Debug builds, removing the downstream
  LNK4098 warning.

### Removed

- Removed the root `VERSION.txt` to avoid a second source of version data.
