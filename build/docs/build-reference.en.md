# Build Reference

> Navigation: [build documentation index](../README.md)

This is the single build reference for nim_duilib: command-line builds, dependency
preparation, packaging and troubleshooting. The legacy per-platform scripts
(`build_duilib_all_in_one.*`, `msvc_build.*`, `linux_build.sh`, ...) were deleted
on 2026-10-29 (all four platforms are verified with the new entry point); use
`python3 build/build.py` instead.

Chinese version: [build-reference.md](build-reference.md)

## 1. Requirements

| Item | Requirement |
| :--- | :--- |
| CMake | 3.24 or newer (the root project uses CMakePresets); configuring the `duilib/`
  subproject on its own requires 3.19 or newer (the build message catalog is parsed
  with `string(JSON)`) |
| Python | **Python 3.8+ is required**; the Skia build scripts invoke `python3`, so `python` / `py -3` are not a substitute. On Windows without `python3`, copy `python.exe` to `python3.exe` and turn off the python aliases under Settings → Apps → Advanced app settings → App execution aliases |
| Git | to fetch dependency sources; 2.44 or newer is recommended |
| Ninja | bundled with Visual Studio on Windows (when that optional component is missing,
  the `bin/ninja.exe` shipped in the patch archive is used automatically, see section 5);
  install via package manager elsewhere |
| Windows | Visual Studio 2022+ with the C++ workload, or MSYS2 / MinGW-w64 |
| Windows SDK | 10.0.26100.0 (Windows 11 SDK) or newer; required when CEF is enabled (the default). With only the Windows 10 SDK, CEF-related modules fail to compile; add `--no-cef` if CEF is not needed |
| Linux | gcc 10+ or clang 12+, plus X11/font development packages |
| macOS | Xcode command line tools 13.5+ (run `xcode-select --install` first), cmake/ninja via Homebrew, and `gn` built from source (needed by the Skia build) |
| FreeBSD | clang, cmake, ninja, gn, fontconfig, freetype2, libX11, mesa-libs |

### Windows environment checklist

1. **Visual Studio**: install VS 2022 or 2026 with "Desktop development with C++". CEF is enabled by default and also **requires Windows 11 SDK 10.0.26100.0 or newer** (with only the Windows 10 SDK, CEF-related modules fail to compile). Use `--no-cef` if CEF is not needed.
2. **LLVM/clang**: Skia is built with clang on Windows. `build.py` probes `-DDUILIB_LLVM_ROOT` → the `LLVM_ROOT` environment variable → `C:/LLVM` → `Program Files/LLVM` → the LLVM bundled with Visual Studio. Either select "C++ Clang tools for Windows" in the VS installer, or install LLVM 21.x into `C:\LLVM` (the install path must not contain spaces).
3. **python3**: the Skia build scripts always invoke `python3`. If Windows has no such command, copy `python.exe` to `python3.exe` and turn off the `python.exe` / `python3.exe` aliases under Settings → Apps → Advanced app settings → App execution aliases; otherwise the Microsoft Store stub may intercept it.
4. **Paths**: the repository path, `--deps-root`, `--build-dir` and the LLVM install path must not contain spaces; Skia's gn/ninja scripts are space-sensitive and fail otherwise.
5. **Git**: 2.44 or newer is recommended; make sure `git --version` works in cmd/PowerShell.

### Compiler and CMake version requirements

| Purpose | Minimum | Notes |
| :--- | :--- | :--- |
| Main project (Linux/macOS/FreeBSD) | gcc 10+ or clang 12+ | Checked by the preflight at configure time |
| Building Skia (Linux/macOS/FreeBSD) | clang 12+ or gcc 11+ | Skia's `ml3`/`ml4` targets always use `-march=x86-64-v3` / `-march=x86-64-v4`, which only clang 12+ / gcc 11+ understand; clang is preferred and falls back to gcc when older than 12, and configuration fails early when both are too old |
| CMake | 3.24+ (CMakePresets is version 6, so 3.25+ in practice) | The root project is configured via `cmake --preset` from `build.py` |

Domestic distributions (NFSChina/中科方德 and UnionTech UOS): **the compilers shipped with both systems cannot build Skia** (NFSChina ships clang 11.0.1 and gcc 10.2.1; UOS ships gcc older than 11), so users must install **clang 12+ (recommended) or gcc 11+** themselves. In addition, **the CMake shipped with both systems is older than 3.24** (NFSChina ships 3.18.4, and UOS also misses the 3.24+ requirement), so you **must install a newer CMake manually (3.25 or newer is recommended); otherwise configuration fails immediately with `CMake 3.24 or higher is required` and the build cannot proceed**. Put the new compiler's and CMake's `bin` directories first in `PATH`; `build.py doctor` prints the CMake version and the Skia toolchain actually in use.

Without Python 3.8+, `build.py` fails immediately and prints installation hints; there
is no Python-free build path. The Skia build scripts invoke `python3`; if PATH provides
only `python` / `py -3` and no `python3`, the preflight warns and the Skia build aborts
with an error before compiling.

Commands in this document use `python3 build/build.py` on Windows and Unix alike, with
identical arguments. macOS/Linux/FreeBSD usually provide only `python3`; for the Windows
fallback when no `python3` command exists, see the build-entry section of the root
[README.en.md](../../README.en.md). Because the Skia build scripts always invoke
`python3`, it must be on PATH on every platform.

## 2. Quick start

```bash
python3 build/build.py                  # Release: prepare deps + build library and examples
python3 build/build.py --config Debug   # Debug (separate build tree)
python3 build/build.py doctor           # environment check (no side effects)
python3 build/build.py pack --with-cef  # build an SDK package
```

Windows and Unix use the same command. When there is no `python3` command on Windows,
use `py -3` or a `python` that points to Python 3 (for example `py -3 build\build.py`);
see the build-entry section of the root [README.en.md](../../README.en.md).

The build tree is `out/<arch>/<Config>` (for example `out/x64/Debug`), a sibling of
`build/`; `build/build_temp` is never written by the new entry. Executables and runtime
assets always go to `bin/`; libraries go to `lib/<arch>/<Config>/` (`lib/<Config>/` on Unix).

## 3. Commands

| Command | Purpose |
| :--- | :--- |
| `build.py` (default) | same as `build.py build`: prepare deps, then build one configuration |
| `build.py deps` | prepare Skia / SDL3 / CEF for the current configuration |
| `build.py build` | build one configuration; prepares deps unless `--no-deps` |
| `build.py test` | run the standard-library unittests under `build/` (including CMake rule cases, a real configure smoke test and documentation consistency checks: Markdown relative links and `docs/` Chinese/English pairing); when cmake is not on PATH, `DUILIB_CMAKE_EXECUTABLE` or the CMake bundled with Visual Studio is used |
| `build.py pack` | package an SDK via `pack.py` |
| `build.py doctor` | environment check: toolchain, version manifest, dependency dirs, preflight (including compiler, `gn`), Skia repository reachability (a single HEAD probe) and free space in the dependency dir (plus the SHA-256 check of the Skia patch archive) |
| `build.py clean` | remove the build tree; `--deps` also removes dependency artifacts |

One invocation builds one architecture and one configuration. Build Debug and Release
by invoking the command twice:

```bash
python3 build/build.py --config Debug
python3 build/build.py --config Release
```

Debug and Release examples share the same output names and both write into `bin/`,
while their object files live in separate per-configuration trees. When switching
configurations, `build.py` first removes the other configuration's example outputs and
their `bin/.build-config/<target>` stamps so the requested configuration relinks;
otherwise Ninja sees `bin/` files newer than its own objects and skips the link steps
(`ninja: no work to do`).

## 4. Common options

| Option | Description |
| :--- | :--- |
| `--config Release\|Debug` | configuration, default `Release`; no `--debug` alias |
| `--arch auto\|x86\|x64\|arm64` | target architecture, default host; required for Windows+Ninja arm64 |
| `--lang auto\|zh_CN\|en` | UI language, defaults to the system; also reads `DUILIB_LANG`, and a repeated option uses the last value. `pack.py` spawned by `build.py pack` receives the same language, so child output matches. All messages live in [cmake/i18n/messages.json](../../cmake/i18n/messages.json); see the "Build message catalog" section of [cmake/README.en.md](../../cmake/README.en.md) |
| `--build-dir <dir>` | override the build directory (may be outside the repo) |
| `--deps-root <dir>` | dependency source/install root, defaults to the repo's parent (next to `nim_duilib`); Skia, SDL3 and CEF are installed here. A relative path is resolved against the current directory, and `build.py pack` forwards it to `pack.py` |
| `--jobs N` | parallel build jobs, defaulting to the CPU logical core count |
| `--offline` | use cached dependency sources/archives only |
| `--dry-run` | print commands without executing them; with `deps` it also prints the actual Skia/SDL3 command lines (see section 5) |
| `--cmake-arg <arg>` / `--build-arg <arg>` | forwarded to configure/build (repeatable); use `--cmake-arg=-DFOO=1` when the value starts with `-` |
| `--vs-version N` | pin the Visual Studio major version (for example `17` or `18`); Windows only; without it the newest installed version is used |
| `--cef-version 109\|latest` | CEF version: `109` is the legacy build, `latest` follows the manifest default (currently 156 and tracking manifest upgrades) |
| `--skia-ref` / `--sdl-ref` | select a ref from the version manifest, e.g. `chrome/m142`, `main` or `release-3.4.18` |
| `--sdl` / `--no-sdl` | Windows only; off by default on Windows, forced on elsewhere |
| `--cef` / `--no-cef` | CEF switch: on by default for Windows MSVC, Linux and macOS; unsupported on MinGW/FreeBSD; `--no-cef` skips downloading and compiling CEF sources and examples, and keeps CEF out of packages (conflicts with `--with-cef`) |
| `--md` | use the MSVC dynamic runtime (/MD, /MDd); Windows only |
| `--dll` | Windows MSVC DLL mode: implies `--md`, prepares Skia `.md/.mdd`, emits `bin/duilib*.dll`, synchronizes `msvc/PropertySheets/duilib_dll.flag`; it does not enable SDL (see `--sdl`) |
| `--no-absolute-rpath` | Unix only; write only origin-relative rpath entries |
| `--cef-archive <file>` | use a local CEF archive and skip downloading (still verified against the official `.sha1`) |
| `--no-deps` (build) | skip dependency preparation and reuse the ready Skia/SDL3/CEF |
| `--target <name>` (build) | build only the given CMake target, e.g. `duilib` |
| `--no-examples` (build) | do not build examples (the project is still configured) |
| `--force` (deps) | ignore completion stamps and rebuild dependencies |
| `--with-cef` / `--with-sdl` / `--with-examples` (pack) | include the given content (Unix always packages SDL3, so `--with-sdl` is unnecessary) |
| `--out-dir` (pack) | package output directory (default `dist/`) |
| `--pack-arg <arg>` (pack) | appended verbatim to the `pack.py` command line (repeatable), e.g. `--pack-arg=--list` to only print the file list or `--pack-arg=--allow-missing` while troubleshooting; values starting with `-` also go after the equals sign |

`--sdl` is a build switch only; a package includes SDL3 only when `--with-sdl`
is also given (using `--sdl` alone now prints a hint and leaves package contents
unchanged).

`out/<arch>/<Config>` reuses the CMake cache, and `DUILIB_MD`,
`DUILIB_BUILD_EXAMPLES`, `DUILIB_ENABLE_SDL`, `DUILIB_ENABLE_CEF`,
`DUILIB_CEF_VERSION`, `DUILIB_SKIA_REF` and friends are stateful options.
`build.py` always passes the resolved values explicitly, so running
`--no-examples --md` first and then a plain command does not inherit the old
options; `DUILIB_ENABLE_CEF` is also re-evaluated per platform (ON for Windows
MSVC, Linux and macOS; OFF for MinGW/MSYS2 and FreeBSD). Only when configuring
the same directory directly with `cmake` do you need to clear the cache (delete
the build directory and reconfigure). When CEF is turned off through
`--cmake-arg`, stale `cef`/`CefBrowser` entries left in `DUILIB_EXAMPLES` are
dropped or skipped instead of failing to link. `DUILIB_MACOS_BUNDLE_EXAMPLES`
(the macOS App Bundle target list) is set only through `--cmake-arg` and persists
in the cache; pass an empty value to disable it. See
[macos-app-bundle.en.md](macos-app-bundle.en.md).

On Unix, examples carry origin-relative rpath entries (`$ORIGIN/../lib`,
`@loader_path/../lib`, etc.) plus the SDL3 prefix as a build-tree fallback. To
produce artifacts with no build-machine absolute paths, pass
`--no-absolute-rpath` (equivalent to
`--cmake-arg=-DDUILIB_RPATH_ABSOLUTE=OFF`); examples in the build tree then need
`LD_LIBRARY_PATH`/`DYLD_LIBRARY_PATH`, while packaged programs still find the
bundled SDL3 through the relative entries.

## 5. Dependencies

Dependency directories live next to the repository by default (`--deps-root` overrides):

```
<deps-root>/
  skia/            # Skia source (built after the patch is extracted)
  SDL/             # SDL3 source
  SDL3/            # SDL3 installation root (Windows splits it into variant subdirectories, see below)
  SDL3/msvc.x64.debug/     # Windows variant prefix (complete installation: include/, lib/, share/licenses)
  SDL3/msvc.x64.release/   # one per arch × configuration × runtime, so Debug/Release no longer overwrite each other
  SDL3_build/      # SDL3 build directory
  cef_binary/      # CEF download/extract cache (full distribution on macOS)
```

The Skia patch archive ships with the repository in `build/skia_patch/` (set by the
`skia.patchDir` entry of the manifest), and its `SHA1.txt` records the Skia commit it
belongs to. `build.py deps` (and the default `build`) as well as the CMake dependency
script run two checks before use: when the manifest declares `patchZipSha256` they
first compare the archive's own SHA-256 (a truncated or replaced archive fails
immediately), then verify that `SHA1.txt` matches `skia.default` in the manifest and
stop with an error when it does not, so a patch never gets applied to the wrong Skia
revision. A changed patch makes the matching Skia artifacts rebuild. Before switching
to the commit pinned by the manifest, or before re-extracting the patch, the dependency
script saves tracked modifications in the `skia/` working tree with `git stash` (the
previous patch's edits are never deleted); recover them with `git stash list` /
`git stash pop` if needed. This step needs no network access and no longer clones an
external patch repository; when the archive is missing,
restore it with `git checkout -- build/skia_patch` (a build with existing Skia
artifacts only warns instead of failing). `doctor` reports whether the archive exists
and whether both its SHA-256 and SHA1 match the manifest.

The archive also carries the Windows `bin/gn.exe` and `bin/ninja.exe`. On a fresh
checkout, before the archive is extracted, the root-project preflight only points at
`deps` for those tools instead of failing the configure; after extraction they are
checked strictly. When the patch is re-extracted, existing `bin/gn.exe` /
`bin/ninja.exe` files that match the archive are left untouched (a running
`ninja.exe` cannot be overwritten); a different tool is staged and then replaced,
and if it is still in use only a warning is printed while source files are always
overwritten.

Some Visual Studio installations do not include ninja ("C++ CMake tools for Windows"
is an optional component). `build.py` looks for ninja in PATH, the Visual Studio install
directory, an already extracted `skia/bin/ninja.exe`, and finally the patch archive,
extracting it to `out/.duilib-tools/bin/ninja.exe` so the Ninja generator and presets
keep working. The root project performs the same bootstrap before `project()` (extracting
to `<build-dir>/.duilib-tools/bin/ninja.exe` and setting `CMAKE_MAKE_PROGRAM`), so a
direct `cmake --preset x64-release` does not require a system-wide ninja either. Neither
path writes into the `skia/` source tree; use the `DUILIB_NINJA_EXECUTABLE` environment
variable or cache entry to point at a different ninja.

Besides the two top-level configure/build commands, `build.py deps --dry-run` runs the
read-only `duilib_deps_plan` target and prints the actual command lines used for Skia
(`gn gen` + `ninja`) and SDL3 (configure / build / install), which makes manual
reproduction and troubleshooting easier:

```text
[build] building (deps)
+ "C:\Program Files\CMake\bin\cmake.EXE" --build ... --target duilib_deps
+ "C:\Program Files\CMake\bin\cmake.EXE" --build ... --target duilib_deps_plan
-- [plan] Skia/SDL3 build commands (printed only, not executed):
-- [plan]   cd E:/develop/skia
-- [plan]   E:/develop/skia/bin/gn.exe gen out/llvm.x64.release.md "--args=target_cpu=\"x64\" ..."
-- [plan]   .../ninja.exe -C out/llvm.x64.release.md -j 6
-- [plan]   ".../cmake.exe" -S E:/develop/SDL -B E:/develop/SDL3_build/x64-release -DCMAKE_INSTALL_PREFIX=... -G Ninja ...
-- [plan]   ".../cmake.exe" --build E:/develop/SDL3_build/x64-release --parallel 6
-- [plan]   ".../cmake.exe" --install E:/develop/SDL3_build/x64-release --config Release
```

Notes:

- Arguments come from the same source as the real preparation (the same configure-time
  `-D` values), so documentation and execution cannot drift apart.
- The plan target is read-only: it creates no dependency directory, takes no file lock,
  does not clone/switch sources, compile or write stamps. Already-ready variants are
  labelled "skipped when actually running", but their commands are still listed.
- The plan target runs through `cmake --build --target duilib_deps_plan`; when a
  `CMakeLists.txt` or a `cmake/*.cmake` file is newer than the build system, CMake
  re-runs the configure step first as it always does (it only updates the build tree
  under `out/`; no dependency preparation, no network access, no compilation).
- The build tree must already be configured (`out/<arch>/<Config>/CMakeCache.txt`
  exists); `--dry-run` never configures it on its own, and prints
  `deps.plan_unconfigured` otherwise.
  The commands therefore reflect the **last real configuration** cache (`--md`/`--dll`,
  `--sdl`, `--deps-root`, ...). When the current options differ from the cache, a
  `[WARN] the plan commands come from the last configuration ... DUILIB_MD=ON (now OFF)`
  warning is printed first; run `build.py deps` once without `--dry-run`, then repeat
  the dry-run.
- When the compiler (MSVC ↔ MinGW) or the runtime/DLL mode (`--md`/`--dll`) changes,
  a real `deps` run clears the build tree and reconfigures it first, so `--dry-run`
  prints only the `deps.plan_reset` hint instead of expanding commands from the stale
  cache that is about to be discarded (that would list the old compiler's or old
  mode's `gn`/`ninja` arguments).
- Equivalent direct invocation: `cmake -P cmake/duilib_deps_run.cmake
  -DDUILIB_DEPS_PLAN=ON ...`, or `cmake --build . --target duilib_deps_plan` inside the
  build directory.
- The CEF runtime is handled by download/extract, so plan mode prints a single hint
  instead of the download commands.

All network operations (git clone/fetch, CEF downloads) share one retry policy kept in
the `retry` block of
[third_party_versions.json](../../cmake/third_party_versions.json):

```json
"retry": { "maxAttempts": 0, "delaySeconds": 20 }
```

`maxAttempts=0` means retry forever (the default) and `delaySeconds` is the fixed delay
between attempts. `git pull` is the exception: it is tried once and a failure only warns
before continuing with the local copy (matching the legacy script). Switching a
dependency checkout to the manifest ref fetches only when the target commit is missing
locally; an already fetched commit is checked out directly, which also works offline.

Versions are pinned in [third_party_versions.json](../../cmake/third_party_versions.json):

- **Skia**: fixed commit (`skia.default`) plus a patch zip; Visual Studio's bundled
  clang/ninja are used on Windows. On non-Windows platforms Skia is built with
  clang/clang++ whenever available (GCC-built Skia performs noticeably worse) and only
  falls back to gcc/g++ when clang is missing; the artifact directory is
  `out/llvm.<arch>.release` or `out/gcc.<arch>.release` accordingly. MSVC Debug on
  Windows reuses the release build mode and only changes the runtime (`/MTd` or
  `/MDd`), so each configuration needs its own Skia variant directory; MinGW has no
  such runtime switch, so Debug and Release share one
  `<prefix><gcc|llvm>.<arch>.release` directory (`deps` builds it only once). If the
  local `skia/` checkout is not at the manifest commit (or the tag/branch selected by
  `--skia-ref`), `deps` switches it to the manifest revision; a branch ref only
  requires the checkout to be on that branch and does not chase remote tip on every
  run.
- **SDL3**: the default ref is the `main` branch (`sdl.default`; the
  `release-3.4.18` tag remains in `refs` but does not compile, so do not select it
  unless you need it via `--sdl-ref`). Disabled on Windows by default; when enabled,
  `deps` installs one prefix per arch × configuration × runtime under
  `<deps-root>/SDL3/<variant>` (MSVC: `msvc.<arch>.<debug|release>[.mdd|.md]`, with
  the suffix under `/MD` or DLL mode; MinGW reuses the Skia release variant names and
  shares one static library between Debug and Release). SDL3 does not set
  `DEBUG_POSTFIX`, so Debug and Release static libraries have the same file name and
  only the variant directory separates them; mixing `/MT` with `/MD` fails at link
  time with LNK2038. Unix builds shared libraries and writes rpath entries (relative
  entries first; the absolute fallback is controlled by `DUILIB_RPATH_ABSOLUTE`). If
  the local `SDL/` checkout is on another branch/tag, `deps` switches to the manifest
  ref before building (a branch ref only requires being on that branch, without
  chasing the remote tip); the SDL3 install stamp records the source commit and the
  variant name, so artifacts from a wrong revision or another configuration/runtime
  are rebuilt automatically (once when upgrading to this version).
  When a variant directory is missing, `duilib_common.cmake` falls back to the
  `<deps-root>/SDL3` single prefix with a warning (legacy layouts and self-built
  artifacts); an explicit `-DDUILIB_SDL_ROOT=<dir>` / `pack.py --sdl-dir` is also
  treated as a single-prefix fallback. `pack.py` selects the variant from
  `--config`, `--arch` and the runtime: DLL mode or `--msvc-runtime md` uses `.md`
  (`.mdd` for Debug), otherwise the unsuffixed variant, matching `DUILIB_MD`
  on the build side (the Skia directory follows the same rule).
  For MinGW the MSYS2 detection also follows the compiler install location (`CC`/`CXX`
  or a compiler on `PATH`), matching the build side; only when no compiler can be found
  does it fall back to `MSYSTEM`, and `pack.py` always appends
  `gcc.msvcrt.<arch>.release` as the last candidate. `pack.py` and
  `build.py doctor --sdl` still probe the candidates in order (the canonical variant
  name first, ending with the `<deps-root>/SDL3` single prefix) and accept any installed
  variant.
- **CEF**: fixed version branch (`cef.default`; `109` is available for Windows 7).
  The `_minimal` distributions are used everywhere (about half the size of the standard
  package; they contain `include/`, `Release/` and `Resources/`). Only
  `Release/*` and `Resources/*` are installed to:
  - Windows: `bin/libcef_win/<arch>` (156) or `bin/libcef_win_109/<arch>` (109)
  - Linux: `bin/libcef_linux`
  - macOS: `<deps-root>/cef_binary`
  Compilation uses the tracked headers and import libraries; the downloaded package's
  `CEF_VERSION` must match the tracked headers. Debug uses the Release runtime and
  framework (CEF distributions usually only ship
  `Release/Chromium Embedded Framework.framework`; CMake falls back automatically).
  MinGW does not support CEF.

Downloaded CEF archives are verified against the official `<download-url>.sha1`
published by CEF. The hash file is cached next to the archive and reused offline. If
it cannot be fetched, `deps` falls back to the manifest's `sha256`; when both are
unavailable it only warns and skips the check.

When dependency artifacts exist without a stamp file, `deps` validates and adopts them
instead of rebuilding or re-downloading: Skia checks the source HEAD plus the patch
fingerprint, and CEF is adopted on macOS only (it reads `include/cef_version.h` and
requires a matching version). The Windows/Linux CEF runtime directories contain
binaries only, so the version cannot be read there; to avoid stamping the previous
`libcef.dll`/`libcef.so` as the new version, the archive is re-extracted every time.

`DUILIB_DEPS_MODE` controls dependency handling: `off` (check only), `prepare` (prepare
from the build target), `auto` (prepare at configure time). `build.py` uses `prepare`;
`clean` keeps dependency caches unless `--deps` is given.

## 6. Outputs

| Path | Content |
| :--- | :--- |
| `out/<arch>/<Config>/` | CMake build tree (safe to delete) |
| `lib/<arch>/<Config>/` | static libraries on Windows; `lib/<Config>/` on Unix |
| `bin/` | example executables, `resources/`, CEF runtime |
| `bin/resources/` | XML skins, images, `fonts/`, `lang/`, `themes/` |

Trimming `bin/resources` for release: delete `fonts/` when no custom fonts are used and
`lang/` when multilingual text is unused; keep only `public/` and `global.xml` under
`themes/default/`. To embed resources in the executable, zip the trimmed `resources/`
into `resources.zip`, replace `bin/resources.zip`, and rebuild; see `examples/basic`.

Ship the CEF runtime directory with your application; see [docs/CEF.en.md](../../docs/CEF.en.md)
for usage. Only the `cef` and `CefBrowser` examples link CEF (`DUILIB_EXAMPLE_CEF`);
other example executables do not import `libcef`. `DUILIB_ENABLE_CEF` only controls
whether the library compiles the CEF control sources.

### macOS App Bundles

On macOS, `basic` is built as `bin/basic.app` by default. Any other example can add
`set(DUILIB_EXAMPLE_MACOS_BUNDLE ON)` to its `CMakeLists.txt`, or be selected with
`-DDUILIB_MACOS_BUNDLE_EXAMPLES=<target list>`; no C++ changes are needed. Resources
are copied into `Contents/Resources/duilib/resources` (isomorphic to the plain
`<exe directory>/resources/`), and SDL3 dylibs into `Contents/Frameworks` with a
relative rpath. On macOS, `GlobalManager::GetResourceRootPath(true)` (the default
argument) returns that directory; with `false` it falls back to `resources/` next
to the executable.

See [macos-app-bundle.en.md](macos-app-bundle.en.md) for the switch, layout, icons,
verification, signing and packaging details.

## 7. Packaging

SDKs are produced only by `pack.py`; the root CMake project has no `install()` target.

```bash
python3 build/build.py pack                    # Release SDK
python3 build/build.py pack --config Debug     # Debug SDK (name has -debug)
python3 build/build.py pack --with-cef         # include the CEF runtime
python3 build/build.py pack --with-examples    # include examples
python3 build/build.py pack --out-dir dist     # custom output directory
```

`build.py pack` forwards only the common options; `pack.py`'s own `--list`,
`--verify`, `--msvc-runtime`, `--skia-lib-dir`, `--sdl-dir`, `--allow-missing`
and `--deps-root` are documented in
[docs/Release.en.md: Command-line options](../../docs/Release.en.md#command-line-options).

Packages contain `include/duilib/`, `lib/` (flat layout; architecture and
configuration are distinguished by the package name), `bin/` (runtime DLLs and
`bin/resources/`), `msvc/` (Windows MSVC integration layer),
`lib/cmake/nim_duilib/`, `docs/`, `LICENSES/`, `THIRD-PARTY-NOTICES*.md`, `VERSION`,
`MANIFEST.txt` and `SHA256SUMS`. Both notices must be kept when redistributing the
SDK.

With `--with-examples` but without `--with-cef`, the `cef` and `CefBrowser`
binaries (`cef.exe`/`CefBrowser.exe` on Windows) are skipped automatically so the
package never ships examples that cannot start without the libcef runtime; add
`--with-cef` for runnable CEF examples.

macOS is the exception: CEF examples are App Bundles (`bin/cef.app`,
`bin/CefBrowser.app` directories), and ordinary examples can be built as
`bin/<example>.app` as described in [macos-app-bundle.en.md](macos-app-bundle.en.md).
`.app` directories are collected as a whole (executable, resources and Frameworks under
`Contents/`). With `--with-examples`, `--with-cef` decides whether the CEF examples
ship: omitted means they are skipped with a warning, specified means the whole bundle
(CEF framework and Helpers under `Contents/Frameworks`) is packaged with its original
layout. Bundles carry their own runtime, so on macOS `--with-cef` only controls the
examples and never collects CEF development files or a runtime directory (the SDK has
no macOS CEF development files; build from the source tree as described in
[Release.en.md](../../docs/Release.en.md)).

## 8. Platform × compiler × dependencies × optional modules

| Platform | Compiler | Skia | SDL3 | CEF | WebView2 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Windows | MSVC 2022+ | required | off by default, enable with `--sdl` | on by default (109/156) | supported |
| Windows | MSYS2 / MinGW-w64 gcc, clang | required | off by default, may enable | not supported | supported |
| Linux | gcc 10+ / clang 12+ | required | forced on | on by default | not supported |
| macOS | clang (Xcode) | required | forced on | on by default | not supported |
| FreeBSD | clang | required | forced on | not supported | not supported |

Per-distribution system packages are listed above; Skia is built automatically by
`build.py deps`, so no manual preparation is needed. macOS needs
`brew install cmake ninja` and `gn` built from source; FreeBSD uses
`sudo pkg install git unzip python3 cmake ninja gn llvm fontconfig freetype2 libX11 libXext mesa-libs`.
X11 is a hard requirement of the root project's `find_package(X11 REQUIRED)`, and
the SDL3 X11/OpenGL backends need the matching development packages (`libX11`
and `mesa-libs` provide the headers and libraries).

Note: the gcc/clang/cmake in the distribution repositories are too old (NFSChina ships CMake 3.18.4, clang 11.0.1 and gcc 10.2.1; UOS ships gcc older than 11 and a CMake older than 3.24). They cannot build the project, so after running the commands above you still need to install clang 12+ (recommended) or gcc 11+; **you must also install CMake 3.24+ manually (3.25+ recommended), otherwise configuration fails with `CMake 3.24 or higher is required` and the build cannot proceed**.

### Forcing a toolchain

CMake picks the compiler by default: `CC`/`CXX` environment variables win,
otherwise `cc`/`c++` are used (usually gcc/g++ on Linux). To pin a toolchain:

```bash
# Option 1: environment variables (recommended; applies to doctor/deps/build)
CC=clang CXX=clang++ python3 build/build.py
CC=gcc   CXX=g++     python3 build/build.py

# Option 2: pass it to the CMake configure step
python3 build/build.py --cmake-arg -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
python3 build/build.py --cmake-arg -DCMAKE_C_COMPILER=gcc   -DCMAKE_CXX_COMPILER=g++
```

- On non-Windows platforms `build.py doctor` reports the compiler selected from `CC`/`CXX`.
- No manual cleanup is needed after switching compilers: `build.py` detects the
  changed compiler in the `out/<arch>/<Config>` cache, clears that build directory,
  and removes stale compiler outputs from `lib/`, `build/build_temp` and `bin/`
  (runtime assets in `bin/` are kept). This also covers Visual Studio version
  switches (e.g. `--vs-version 17` versus the newest installed version); artifacts
  from different toolsets never coexist.
- Windows/MSVC ignores `CC`/`CXX` (the toolchain comes from vcvars); in MSYS2 use
  `CC=gcc CXX=g++` or `CC=clang CXX=clang++`.
- On non-Windows platforms Skia's toolchain is decoupled from the main build: Skia
  always prefers clang/clang++ (GCC-built Skia performs noticeably worse), so a
  gcc-based main build does not change Skia's compiler.

Each MSYS2 environment uses the toolchain in its own directory (inside an MSYS2
terminal `MSYSTEM` and `PATH` are already set):

| Environment | `MSYSTEM` | toolchain directory | `CC`/`CXX` | Skia directory candidates (`skia/out/`, first match wins) | Package suffix |
| --- | --- | --- | --- | --- | --- |
| MINGW64 (msvcrt) | `MINGW64` | `E:\msys64\mingw64\bin` | `gcc` / `g++` | `gcc.msvcrt.<arch>.release` → `gcc.<arch>.release` → `mingw64-gcc.<arch>.release` | `-mingw-gcc` |
| UCRT64 | `UCRT64` | `E:\msys64\ucrt64\bin` | `gcc` / `g++` | `gcc.<arch>.release` → `mingw64-gcc.<arch>.release` | `-mingw-gcc` |
| CLANG64 | `CLANG64` | `E:\msys64\clang64\bin` | `clang` / `clang++` | `llvm.<arch>.release` → `mingw64-llvm.<arch>.release` | `-mingw-llvm` |

The candidates do not depend on `--config`: MinGW Skia only has release variants, so
Debug builds use the same `.<arch>.release` directory and `deps` never builds a
second copy for Debug.

MINGW64 (msvcrt) and UCRT64 (ucrt) gcc static libraries use different C runtimes, so
Skia must come from a matching directory; MINGW64 therefore prefers the `.msvcrt`
variant (it is offered only in that environment, so other environments never pick it
by accident). Both use the `-mingw-gcc` suffix, so their packages **must not be
archived into the same directory**. A standalone llvm-mingw uses
`mingw64-llvm.<arch>.release` (libc++), which is also not the same artifact as MSYS2
CLANG64's `llvm.<arch>.release`; `pack.py` tells them apart by library symbols
(`libstdc++` / `libc++`). The rules above live in
`cmake/duilib_skia_variants.cmake` (shared by configuration-time resolution, off-mode
checks and dependency preparation); `build/pack.py` keeps the same candidates and
`build/testing/test_cmake_scripts.py` compares them case by case. Use
`--skia-lib-dir <dir>` to force a specific Skia directory (the build equivalent is
`-DDUILIB_SKIA_LIB_SUBPATH=<dir>`).

The MSYS2 detection (which decides whether to use the `.msvcrt` variant, whether the
SDL3 variant prefix carries the `mingw64-` prefix, and the CRT id of dependency
directories) is based on the **compiler install location** on both the build and the
packaging side (`<root>/<env>/bin` plus `<root>/usr/bin/pacman.exe`), not on `MSYSTEM`
— Git Bash also exports `MSYSTEM=MINGW64`, so trusting it would make the same build
report different results in different shells (cmd / MSYS2 / Git Bash). When `pack.py`
has no compiler configured, it tries `CC`/`CXX`, then gcc/clang on `PATH`, then the
Python interpreter directory, and only then `MSYSTEM`; if the environment still cannot
be determined (for example packing MSYS2 artifacts from cmd with no MSYS2 compiler on
`PATH`), `gcc.msvcrt.<arch>.release` is appended as the **last** candidate so that it
never shadows a standalone MinGW-w64 / UCRT64 artifact but still finds an installed
msvcrt variant.

When invoking from PowerShell, export `MSYSTEM` yourself and prepend the matching
`bin` directory to `PATH`; `build.py` skips vcvars whenever `MSYSTEM` is set and
uses the `CC`/`CXX` compilers. A standalone llvm-mingw works the same way: set
`MSYSTEM`, point `CC`/`CXX` at its absolute `clang.exe` / `clang++.exe`, and make
sure the Skia libraries are the `mingw64-llvm.<arch>` variant.

## 9. Runtime selection

- Static runtime (/MT, /MTd) is the default.
- `--md` switches to the dynamic runtime (/MD, /MDd); `pack.py` uses
  `--msvc-runtime md`.
- Skia and nim_duilib must use the same runtime; `deps` builds the matching Skia
  variant: `/MT` uses `llvm.<arch>.debug` / `llvm.<arch>.release`, `/MD` uses
  `llvm.<arch>.debug.mdd` / `llvm.<arch>.release.md`.
- SDL3 is split by runtime as well (Windows MSVC only): with `--md`/`--dll` the
  `.mdd`/`.md` prefix is installed and linked; when the variant is missing or its CRT
  stamp differs, `deps` rebuilds it (see section 5). MinGW has no MT/MD split and
  always reuses the release variant.
- If nim_duilib is built as a DLL, the dynamic runtime is mandatory.
- `--dll` = `--md` + `DUILIB_DLL=ON`: the duilib target becomes `SHARED` and
  emits `bin/duilib*.dll` (x86 uses `duilib32*.dll`, Debug adds `_d`) plus the
  `lib/<arch>/<Config>/duilib.lib` import library; examples link the import
  library only.
- `--dll` does not enable SDL: SDL is off by default on Windows and DLL mode
  does not turn it on implicitly. While it is off, `deps` neither clones the
  SDL sources nor builds SDL3; pass `--sdl` if you need it.
- **Automatic cleanup on mode switches:** `build.py` records the mode
  (`mt`/`md`/`dll`) in `out/<arch>/<Config>/.duilib-build-mode`. Switching
  between them deletes the build tree so the CEF wrapper and every target
  rebuild with the new CRT. Every static-mode build removes stale
  `bin/duilib*.dll` and `SDL3.dll` (retrying and warning on failure) so
  `pack.py` does not misdetect a DLL package; `pack.py` only accepts the DLL
  name matching the target architecture and configuration (for example
  `duilib32_d.dll` for x86 Debug). The MSBuild path does the same via the
  `IntDir` marker in `CommonSettings.props`.
- libjpeg-turbo: DLL mode uses the `turbojpeg.lib` import library and copies
  `bin/turbojpeg.dll`; static mode keeps `turbojpeg-static.lib` (/MT).

## 10. Troubleshooting

| Symptom | Action |
| :--- | :--- |
| `Visual Studio not found` | install VS 2022+ with the C++ workload, or pass `--vs-version` |
| CEF-related modules fail to compile (missing symbols/headers) | install Windows 11 SDK 10.0.26100.0 or newer; the Windows 10 SDK alone does not meet CEF's build requirements. Add `--no-cef` if CEF is not needed |
| `python3` opens the Microsoft Store, or is reported as missing | copy `python.exe` to `python3.exe` and turn off the python aliases under Settings → Apps → Advanced app settings → App execution aliases |
| Skia fails with path-related errors | make sure the repository, `--deps-root`, `--build-dir` and the LLVM install path contain no spaces, then retry |
| `Skia not found` | run `python3 build/build.py deps` first, or check `--deps-root` |
| `gn/ninja not found` | use VS's bundled tools on Windows, or run `python3 build/build.py deps` to extract the bundled `bin/gn.exe` from the Skia patch archive; without the optional VS ninja component, `build.py` and the root project extract the bundled `bin/ninja.exe` automatically (`out/.duilib-tools` or `<build-dir>/.duilib-tools`), so nothing needs to be installed. On Unix install `ninja` and `gn`. Unix ignores `gn.exe` inside the Skia tree (it cannot run there); install a native `gn` when only `gn.exe` exists |
| `python: command not found` (macOS/Linux) | these systems usually provide only `python3`: run the same script as `python3 build/build.py ...` |
| `python3 not found` (error while building Skia) | the Skia build scripts invoke `python3` and do not accept `python` / `py -3`; install Python 3 and make sure `python3 --version` works (on Windows add the Python install directory to PATH) |
| `CMake 3.24 or higher is required` | the root project needs CMake 3.24+ (configuring the `duilib/` subproject alone needs 3.19+): upgrade CMake and retry |
| CEF example does not start | ensure `bin/libcef_win/<arch>` (or `bin/libcef_linux`) contains the runtime; `pack --with-cef` includes it |
| macOS Debug build fails to copy `Chromium Embedded Framework.framework` | CEF distributions usually ship only the Release framework; CMake now detects this and falls back to `Release/`, printing `[WARN] CEF Debug framework not found; using the Release framework: <path>`. If neither exists, configuration fails early with a `CEF_ROOT` hint |
| Packaged examples load the builder's `.so` | examples carry a relative rpath (`$ORIGIN/../lib`, `$ORIGIN/libcef_linux`) so bundled libraries win; use `pack --with-cef` when examples depend on libcef |
| Build-machine absolute paths remain in the binary (`otool`/`readelf`) | They come from the `DUILIB_RPATH_ABSOLUTE=ON` SDL3 fallback; build packages with `--cmake-arg=-DDUILIB_RPATH_ABSOLUTE=OFF`, or disable rpath entirely with `DUILIB_SDL_RPATH=OFF` |
| CEF download fails | pass `--cef-archive <file>` or use `--offline` with a cache |
| No text on Linux | install fontconfig and CJK fonts; check `bin/resources/fonts` |
| Corrupted build tree | `python3 build/build.py clean` and retry |
| Configure fails after switching compilers (e.g. `cl.exe` cannot find `kernel32.lib`) | no manual cleanup needed: `build.py` detects the compiler change in the `out/<arch>/<Config>` cache, clears that directory, and also removes stale compiler outputs from `lib/`, `build/build_temp` and `bin/` (runtime assets in `bin/` are kept) |
| Building Debug and then Release finishes immediately (`ninja: no work to do`) and `bin/` still holds Debug examples | both configurations write examples into the shared `bin/`; `build.py` removes the other configuration's outputs and `bin/.build-config` stamps before relinking. On macOS the `.app` keeps `Contents/Info.plist` (generated by configure) and only its executable is removed. When invoking CMake directly, remove the same-named examples from `bin/` yourself |
| macOS crashes on the first launch after switching Debug/Release, with `+[UNUserNotificationCenter currentNotificationCenter]` at the top of the stack | older `build.py` deleted the whole `bin/<target>.app` after configure, and relinking only recreated the executable, so `Contents/Info.plist` was missing and LaunchServices could not resolve the process bundle. Fixed: only the executable inside the `.app` is removed now. For an existing bundle, `rm -rf bin/<target>.app` and rebuild (configure regenerates `Info.plist`); verify with `plutil -p bin/<target>.app/Contents/Info.plist` |
| `--cef-version 109` cannot find `libcef_dll_wrapper_109` | fixed: the wrapper source directory and target name now follow `DUILIB_CEF_VERSION`; run `build.py clean` and reconfigure an old build tree |
| `--cef-version 109` Debug link fails with `_ITERATOR_DEBUG_LEVEL` 0 vs 2 (LNK2038) | fixed: 109 configurations force `USE_SANDBOX=OFF`, so the wrapper's `_HAS_ITERATOR_DEBUGGING=0` no longer conflicts with a Debug project |
| `pack` reports that `lib/<arch>/<Config>` mixes MSVC `.lib` and MinGW `.a` | a compiler switch makes `build.py` remove the old artifacts from `lib/`, `build/build_temp` and `bin/`; if the build tree was deleted by hand (so the switch cannot be detected), delete that directory (or run `build.py clean`) and rebuild with a single toolchain |
| `pack --with-cef` reports the wrapper for the selected CEF version is missing | the build and pack CEF versions must match (e.g. `build --cef-version 109` with `pack --with-cef --cef-version 109`); the error names the version actually present in the lib directory |
| `pack --with-examples` reports that `bin` does not match the target x86/x64 architecture | on Windows `bin/` is shared by all architectures; remove the other architecture's exe/dll files (or keep only the target build's artifacts) and repack |
| MinGW build or link (especially Debug) fails with `out of memory allocating ...` | reduce parallelism with `--jobs 2`; GNU ld already gets `-Wl,--no-keep-memory` (lld on clang/CLANG64 does not need it) |
| MSVC link (especially Debug) fails with `LNK1102: out of memory` | parallel link jobs peak too high: lower parallelism with `--jobs 2` (or 4), or build `--target duilib` first and then run the full build |
| MinGW examples fail to start after disabling static linking (`DUILIB_MINGW_STATIC=OFF`) | that mode depends on compiler runtime DLLs; copy `libstdc++-6.dll`, `libgcc_s_seh-1.dll` (x86: `libgcc_s_dw2-1.dll`) and `libwinpthread-1.dll` next to the exe; the default static build does not need them |
| MinGW Debug link fails with `No space left on device` | a Debug example is roughly 200–280 MB and all examples take about 10 GB; clean `bin/` and retry, or use the Release configuration |
| `doctor` reports `network skia repo unreachable` | it probes the Skia repository URL from the manifest (one HEAD request, 5 s timeout): configure `HTTP(S)_PROXY` / a mirror / DNS for your network; when dependencies are already cached, `--offline` skips such network steps |
| `doctor` reports `disk free ... (less than 10 GB)` | the Skia sources plus all variant static libraries take about 10 GB: free up space or point `--deps-root` at a larger partition |
| `deps` fails building SDL3 with `cl.exe`/`LNK1104`, or `--sdl` fails after switching MSVC/MinGW | the SDL3 build directory was used by another toolchain or runtime; dependency preparation clears it automatically when the CRT does not match, so simply retry |
| MSVC fails to link SDL3 with LNK2038 (`RuntimeLibrary` mismatch) | Debug and Release SDL3 static libraries share the same file name and are now installed into variant prefixes. If `SDL3/` still holds only a legacy single prefix, run `python3 build.py deps --force` to create `msvc.<arch>.debug`/`msvc.<arch>.release` variants; do not copy Release libraries into a Debug prefix |

Historical verification records (measured results per platform, toolchain, architecture and
feature combination) live in [test-matrix.md](../testing/docs/test-matrix.md); the background of fixed
issues is in the root [CHANGELOG.en.md](../../CHANGELOG.en.md).

## 11. Differences from the legacy scripts

| Item | Legacy | Now |
| :--- | :--- | :--- |
| Entry point | 11 .bat/.sh scripts | `python3 build/build.py` |
| Configuration | Debug + Release in one run | one `--config` per run, invoke twice |
| Build tree | `build/build_temp` | `out/<arch>/<Config>` |
| Dependencies | handled inside all-in-one scripts | `deps` subcommand driven by the version manifest |
| SDK | assembled manually | `build.py pack` (with `LICENSES/`, `THIRD-PARTY-NOTICES.md` / `.en.md`) |

The Visual Studio solutions (`build/duilib.sln`, `examples.sln`, ...) are kept; run
`python3 build/build.py deps` before opening them. If SDL is enabled in the
solutions (`SDLEnabled=1` in `msvc/PropertySheets/SDLSettings.props`), install the
variant for each configuration with
`python3 build/build.py deps --sdl --config Release` (or `Debug`). Static
(non-DLL) mode links `SDL3-static.lib` and needs no `SDL3.dll` at runtime; DLL
mode uses `deps --sdl --dll` plus an existing `duilib_dll.flag`. See section 7 of
[msvc/PropertySheets/README.en.md](../../msvc/PropertySheets/README.en.md) for
the property sheet and variant rules.

The full build/pack regression matrix, per-platform status and suggested order are in
[test-matrix.md](../testing/docs/test-matrix.md) (Chinese).
