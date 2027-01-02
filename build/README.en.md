# The build Directory

This directory contains the unified build entry point, packaging/release tools,
unit tests and Visual Studio solutions. For full commands, options, dependencies
and troubleshooting, see [docs/build-reference.en.md](docs/build-reference.en.md).

## Prepare the environment first

Before building from source, install the platform tools and system development packages as described in **[Environment Setup (docs/environment.en.md)](docs/environment.en.md)**, then run the read-only self-check:

```bash
python3 build/build.py doctor
```

Start `python3 build/build.py` only after there is no `[ERROR]`. Install commands for Windows / macOS / FreeBSD / every Linux distribution, compiler and CMake/Python requirements, what `doctor` checks and common error fixes are maintained only in [docs/environment.en.md](docs/environment.en.md). Building your own application with the SDK package does not need this build environment; see [docs/Release-Deployment.en.md](../docs/Release-Deployment.en.md).

## I want to… → read this

| I want to… | Read this |
| :--- | :--- |
| Prepare the build environment | [docs/environment.en.md](docs/environment.en.md), then `python3 build/build.py doctor` |
| Build the project | `python3 build/build.py build`; see [docs/build-reference.en.md](docs/build-reference.en.md) for every option |
| Package and release | `python3 build/pack.py`, `python3 build/release.py check`; downstream integration in [docs/Release.en.md](../docs/Release.en.md) |
| macOS App Bundle | [docs/macos-app-bundle.en.md](docs/macos-app-bundle.en.md) |
| Verify build artifacts | Expected SDL3 / Skia / project lib layout: [docs/artifact-layout.en.md](docs/artifact-layout.en.md) |
| Look up all options | `python3 build/build.py --help`, or [docs/build-reference.en.md](docs/build-reference.en.md) |
| Read test reports and plans | [testing/docs/test-matrix.md](testing/docs/test-matrix.md), [testing/docs/sdk-package-test.md](testing/docs/sdk-package-test.md), [testing/docs/arm64-test-plan.md](testing/docs/arm64-test-plan.md) |
| Self-test before committing | `python3 build/build.py test` (cases live in [testing/](testing/)) |

## Files you do not need to read

| Path | Purpose (for reference only) |
| :--- | :--- |
| `testing/` | unit tests and automation scripts (`test_*.py`, `autotest.py`, `sdk_package_test.py`, `nuget_consumer_regression.py`, `vcpkg_registry_regression.py`), driven by `build.py test` or `testing/autotest.py`; internal regression documents live in `testing/docs/` |
| `testing/tests/` | CMake rule fixture `skia_variants_check.cmake`, run only by `testing/test_cmake_scripts.py` through `cmake -P` |
| `*.sln` | Visual Studio solutions for opening in the IDE; use `build.py` for command-line builds |
| `sdk_test/` | SDK consumer test projects, used only by `testing/sdk_package_test.py` |
| `skia_patch/` | Skia patch archive and manifest, verified and used automatically by `build.py deps` |
| `i18n.py` | shared language resolution and message catalog for the build scripts; application code never calls it directly |

## Files

```text
build/
├── build.py                  # single command-line entry (deps / build / test / pack / doctor / clean)
├── pack.py / release.py      # SDK packaging and release orchestration
├── i18n.py                   # shared language resolution and message catalog
├── README.md / README.en.md  # this document (navigation)
├── docs/                     # documentation, Chinese/English pairs
│   ├── environment.md / environment.en.md
│   ├── build-reference.md / build-reference.en.md
│   ├── macos-app-bundle.md / macos-app-bundle.en.md
│   ├── artifact-layout.md / artifact-layout.en.md
├── testing/                  # unit tests, automation and SDK package tests
│   ├── docs/                 # internal regression documents (Chinese, not shipped)
│   │   ├── test-matrix.md
│   │   ├── sdk-package-test.md
│   │   ├── arm64-test-plan.md
│   │   └── manual-verification-handoff.md  # real-machine/clean-machine/release/upstream-PR handoff checklist
│   ├── test_*.py             # unit tests (discovered by build.py test)
│   ├── autotest.py           # local packaging automation
│   ├── sdk_package_test.py   # SDK package layout and artifact tests
│   ├── nuget_consumer_regression.py  # NuGet repack + restore/link consumer regression
│   ├── vcpkg_registry_regression.py  # full vcpkg registry and git registry consumer regression
│   └── tests/                # CMake rule fixture skia_variants_check.cmake
├── sdk_test/                 # SDK consumer test projects
├── skia_patch/               # Skia patch archive
└── *.sln                     # 4 Visual Studio solutions (paths unchanged)
```

Entries in detail:

| File | Purpose |
| :--- | :--- |
| `build.py` | **the single command-line entry**: deps, build, test, pack, clean |
| `i18n.py` | shared language resolution and message catalog for the build entry points (single source: `cmake/i18n/messages.json`, same order as `cmake/duilib_i18n.cmake`) |
| `pack.py` | produces SDK packages (collects existing artifacts, never builds) |
| `release.py` | release orchestration: checks, packaging and verification; `flow --yes` tags/pushes and syncs package-manager recipes |
| `docs/` | user-facing build documentation: environment setup, build manual, macOS App Bundle, artifact layout |
| `testing/docs/` | internal regression documents: test matrix, SDK package test, arm64 test plan (not shipped as user docs) |
| `testing/` | unit tests, automation and SDK package test scripts, plus the CMake fixture in `testing/tests/` |
| `sdk_test/` | SDK consumer test projects (depend only on the unpacked SDK) |
| `duilib.sln` / `duilib_no_cef.sln` | Visual Studio solutions (library only) |
| `examples.sln` / `examples_no_cef.sln` | Visual Studio solutions (library + examples) |
| `README.md` / `README.en.md` | this document |

The legacy per-platform scripts were deleted on 2026-10-29 (all four platforms are
verified with the new entry point); use `python3 build/build.py`.

## Environment requirements

- Platform tools, system development packages, compiler requirements and CMake 3.25+ / Python 3.8+ for Windows / macOS / FreeBSD / every Linux distribution are maintained only in [docs/environment.en.md](docs/environment.en.md) and are not repeated here.
- Before the first build run `python3 build/build.py doctor`, then `python3 build/build.py deps` (or just `python3 build/build.py`) to prepare Skia/SDL3/CEF.
- Commands below use `python3 build/build.py` on Windows and Unix alike; for the Windows fallback when no `python3` command exists, see the build-entry section of the root [README.md](../README.md) (in Chinese).

## Visual Studio solutions

Solutions do not prepare dependencies automatically; run this first:

```bash
python3 build/build.py deps
```

- `duilib.sln` / `examples.sln`: CEF enabled.
- `duilib_no_cef.sln` / `examples_no_cef.sln`: CEF disabled, faster builds.
- To enable SDL (set `SDLEnabled=1` in `msvc/PropertySheets/SDLSettings.props`),
  install SDL3 for that configuration first: static builds use
  `python3 build/build.py deps --sdl --config Release` (or `Debug`); DLL mode uses
  `deps --sdl --dll --config <Config>` plus a `duilib_dll.flag` (created by
  `build.py build --dll`). When the install is missing, the build now fails early
  with the expected variant path and the exact command instead of
  `C1083`/`LNK1104`.
- Solutions keep using `build/build_temp` and `build/.vs`; the new entry uses
  `out/<arch>/<Config>` and the two do not interfere.
- All solutions and projects now contain `Debug|ARM64` and `Release|ARM64`
  configurations. Pick `ARM64` in the VS configuration manager, or build from
  the command line:

  ```bat
  msbuild build\duilib.sln /p:Configuration=Release /p:Platform=ARM64 /m
  msbuild build\examples.sln /p:Configuration=Release /p:Platform=ARM64 /m:2
  ```

  Libraries are written to `lib/arm64/<Configuration>`, the same directory the
  CMake entry uses. arm64 Skia / CEF / WebView2 / libjpeg-turbo are required;
  SDL3 and libpag have no arm64 binaries and are disabled for ARM64 (libpag on
  ARM64 is untested and not followed up). Use
  `/m:2` for the examples solution to avoid C1060 during LTCG linking.
  All four solutions have been built and verified for both `Release|ARM64` and
  `Debug|ARM64` (23 examples with CEF, 19 examples for the `_no_cef` variants);
  the output is PE `AA64`.

## DLL mode (Windows MSVC)

```bash
# Build duilib as bin/duilib*.dll; prepares Skia .md/.mdd (SDL is off by default; add --sdl if needed)
python3 build/build.py build --dll --config Release

# Debug DLL (bin/duilib_d.dll, Skia uses .mdd)
python3 build/build.py build --dll --config Debug

# Library only, no examples
python3 build/build.py build --dll --target duilib
```

`--dll` implies `--md` and synchronizes `msvc/PropertySheets/duilib_dll.flag`;
running without `--dll` removes the flag and returns to static mode. On a mode
switch the build tree is cleaned automatically, so the CEF wrapper and all
targets rebuild with the new CRT; no manual `build_temp/` cleanup is needed.
SDL is off by default on Windows and DLL mode does not turn it on either (SDL
behaves noticeably worse than the native backends there); while it is off,
`deps` neither downloads the SDL sources nor builds SDL3. Pass `--sdl`
explicitly if you really need it.
DLL packages collect `bin/duilib*.dll`; JPEG support adds `bin/turbojpeg.dll`
only when the DLL really imports it, and the package name gets `-dll`.

## Outputs and cleanup

| Path | Content | Safe to delete |
| :--- | :--- | :--- |
| `out/<arch>/<Config>/` | CMake build tree of the new entry | yes |
| `lib/<arch>/<Config>/` | compiled libraries | rebuilt on demand |
| `bin/` | examples, `resources/`, CEF runtime | required at runtime |
| `build/build_temp/` | intermediate dir of VS solutions | yes |
| `build/.vs/` | Visual Studio cache | yes |
| `cef_cache/`, `webview2_cache/` | CEF / WebView2 network caches | yes |

```bash
python3 build/build.py clean          # remove the whole out/
python3 build/build.py clean --deps   # also remove dependency artifacts
```

## Packaging

Complete SDKs are produced by `pack.py` (the root CMake project generates `install()`
rules only when `-DDUILIB_INSTALL=ON`, for vcpkg/Conan and `cmake --install`).
`release.py` orchestrates official releases: `check/package/finalize` validate and
package; `flow --yes` creates and pushes the tag, syncs package-manager recipes and
commits them (it still does not commit source changes such as version/CHANGELOG updates).

```bash
python3 build/pack.py                    # Release SDK
python3 build/pack.py --config Debug     # Debug SDK (name has -debug)
python3 build/pack.py --with-examples    # include examples
python3 build/pack.py --list             # only list collected files
python3 build/pack.py --msvc-runtime md  # MSVC dynamic runtime (auto: md for DLL builds, otherwise mt)
python3 build/pack.py --allow-missing    # debug only: keep going when key artifacts are missing

python3 build/release.py check
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py finalize
python3 build/release.py clean --list
```

Or use the unified entry:

```bash
python3 build/build.py pack --with-cef
python3 build/build.py pack --config Debug --out-dir dist
```

Package name: `nim_duilib-<version>-<system>-<arch>[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`.
It contains `include/duilib/`, `lib/` (flat layout; architecture and configuration
are distinguished by the package name), `bin/` (runtime DLLs and `bin/resources/`),
`msvc/` (Windows MSVC integration layer), `lib/cmake/nim_duilib/`, `LICENSES/`,
`docs/`, `THIRD-PARTY-NOTICES*.md`, `VERSION`, `MANIFEST.txt` and `SHA256SUMS`.
`LICENSES/`, `THIRD-PARTY-NOTICES.md` and `THIRD-PARTY-NOTICES.en.md` must be kept
when redistributing.

### Local packaging automation

`testing/autotest.py` chains environment checks → (optional) build → package → verification →
structural assertions → (optional) smoke tests. It is **not wired into CI**, does not
write the repository's `bin/`, `lib/` or `dist/`, and stores output under
`<system temp>/nim_duilib_autotest/<timestamp>/` (override with `--out-dir`).

```bash
python3 build/testing/autotest.py --preset unit
python3 build/testing/autotest.py --preset pack-msvc-x64-release
python3 build/testing/autotest.py --preset arm64-synthetic
python3 build/testing/autotest.py --preset all-ready
python3 build/testing/autotest.py --preset pack-msvc-x64-release --build
python3 build/testing/autotest.py --preset arm64-synthetic --dry-run
python3 build/testing/autotest.py --preset pack-msvc-x64-release --with-examples --smoke
```

Exit codes: 0 some preset passed and none failed; 1 a failure; 2 all skipped.
`--list-presets` lists presets and preconditions; results go to `report.json` and
`autotest.log`. The `--build` timeout is controlled by `--build-timeout`
(default 3600 seconds), `--with-sdl` / `--with-examples` are passed through to
`pack.py`, and `--smoke` requires examples inside the package and runs only for
Release presets (it unpacks and launches `bin/basic.exe` for 8 seconds, skipping
when the example architecture differs from the host).

Package-manager regression scripts (not wired into CI; platforms/dependencies must be ready):

```bash
python3 build/testing/nuget_consumer_regression.py        # Windows: repack x86/arm64 Debug, restore/link/run
python3 build/testing/vcpkg_registry_regression.py        # full registry x-ci check + git registry consumer
python3 build/testing/vcpkg_registry_regression.py --dry-run  # only versions / x-ci / vcpkg --dry-run
```

`build.py`, `pack.py`, `release.py`, `testing/autotest.py` and
`testing/sdk_package_test.py` all accept
`--lang auto|zh_CN|en` (default follows the system, also reads `DUILIB_LANG`, and a
repeated option uses the last value), which switches both console messages and
`--help`; `testing/autotest.py` passes the language to the `build.py` / `pack.py` it spawns,
so logs do not mix languages.

arm64 scope: integration files and package layout are ready and libjpeg-turbo ships an
arm64 prebuilt library. All three platforms can ship CEF on arm64 (`windows/arm64` prebuilt
archives exist for both CEF 156 and 109, with the import library taken from `lib/arm64` and
the runtime from `bin/libcef_win[_109]/arm64`; Linux/macOS use the `linux/arm64` and
`macos/arm64` archives). **This round validates Windows only** (macOS / Linux / FreeBSD have
no real hardware and are out of scope; Windows on ARM run verification has no device and is
untested, not followed up). Windows arm64 has passing Release and Debug builds, DLL mode,
and four packages that were packed and package-tested (Release without CEF, Release with
CEF, Release with CEF 109, Debug with CEF; all artifacts being PE `0xAA64`; packing was
re-run on 2026-12-03 with the default CEF 156, including Release/Debug, CEF 109, without
CEF and the DLL package). `--verify` and the SDK package tests pass; steps and results are
in the [arm64 test plan](testing/docs/arm64-test-plan.md) (Chinese).

### Downstream integration

Packages ship a downstream integration layer, so consumers do not assemble include
paths, library lists and macros by hand:

- `msvc/` (Windows + MSVC only): `nim_duilib.props`, `nim_duilib.targets`,
  `nim_duilib.sdk.props` and `manifest/`. Import `nim_duilib.targets` once at the end of
  a `.vcxproj` to get compilation, linking, manifests and runtime DLL copying.
- `lib/cmake/nim_duilib/` (all platforms): `find_package(nim_duilib CONFIG REQUIRED)`
  provides `nim_duilib::duilib` and
  `nim_duilib_copy_runtime(<target> [RESOURCES] [FRAMEWORKS])`
  (`FRAMEWORKS` is for macOS App Bundles only; on a bundle target `RESOURCES`
  copies into `Contents/Resources/duilib/resources/`). See `sdk_test/bundle_main.cpp`
  and `sdk_test/CMakeLists.txt` for a runnable bundle integration sample.
- Both mechanisms validate architecture/configuration/toolchain. Packages are single
  architecture and single configuration; Debug and Release need their own packages.
  The MSVC runtime is enforced from package metadata by default (can be disabled).

See [docs/Release.en.md](../docs/Release.en.md) for examples and property details.
Common pitfalls:

- Keep the `include/duilib/xxx.h` layout; consumers use `#include "duilib/duilib.h"`.
- Image decoder implementation headers and internal headers are not packaged;
  `third_party` headers are forwarded only for WebView2. `zlib` / `libpng` / `giflib`
  / `libjpeg-turbo` headers are no longer forwarded (their static libraries still ship).
- `Core/DragWindowFilter_SDL.h` is mandatory on non-Windows and included on Windows
  only with `--with-sdl`.
- Windows packages include `bin/WebView2Loader.dll` for x64/x86/arm64 (needed at
  runtime by CMake/MinGW dynamic-loader builds; not needed by native VS solution
  static-loader builds, whether duilib is a static library or a DLL).
  Packaging fails if any of `duilib` / `duilib-cximage` / `duilib-png` / `duilib-webp` /
  `duilib-zlib` is missing.
- MinGW libraries are `libduilib*.a` (static) or `libduilib*.dll.a` (import). The packer
  detects the toolchain from library contents; manifest link lines use `-lxxx`.
- In DLL mode (`bin/` contains `duilib*.dll`, from `build.py --dll` or
  `duilib_dll.flag`) `bin/duilib*.dll` ships with the import library and the
  package name gets `-dll`. DLL mode requires `/MD`, so Skia must use the same
  CRT. If the duilib DLL was built with SDL, packaging must pass `--with-sdl`
  (`pack.py` probes the DLL export table and fails otherwise); `turbojpeg.dll`
  is shipped only when that DLL actually imports it (MSBuild builds do, the
  CMake build currently does not enable libjpeg-turbo).
- `--with-sdl` collects actual SDL3 artifacts; Windows does not package SDL3 by default.
- CEF requires `--with-cef`: on Windows runtime files follow
  `bin/libcef_win[/_109]/<arch>/`; on Linux they are flat under `bin/libcef_linux/`.
  `--cef-version 109` is Windows-only.
- Archive permissions/symlinks: tar preserves source permissions; zip stores symlinks
  as `S_IFLNK` entries, which are excluded from `SHA256SUMS`.
- Reproducible builds: `SOURCE_DATE_EPOCH` fixes entry times, gzip headers and the
  MANIFEST timestamp.

See [docs/Release.en.md](../docs/Release.en.md) for the complete guide.

## Troubleshooting index

| Symptom | Action |
| :--- | :--- |
| `Visual Studio not found` | install VS 2022+ with the C++ workload, or pass `--vs-version` |
| `Skia not found` | run `python3 build/build.py deps` first |
| `gn/ninja not found` | use VS's bundled tools on Windows, or run `python3 build/build.py deps` first to extract the bundled `bin/gn.exe` / `bin/ninja.exe` from the patch archive; install `ninja`/`gn` elsewhere (see section 10 of [docs/build-reference.en.md](docs/build-reference.en.md)) |
| CEF example does not start | ensure `bin/libcef_win/<arch>` or `bin/libcef_linux` has the runtime |
| No text on Linux | install fontconfig and CJK fonts; check `bin/resources/fonts` |
| Broken build tree | `python3 build/build.py clean` and retry |

## Maintenance notes

### Adding an example

1. Create `examples/<name>/CMakeLists.txt` and sources.
2. Register the name in the example list of `cmake/duilib_root_options.cmake`.
3. Examples that need CEF follow the default CEF switch.

### Skia/SDL3 variants and runtime

The Skia variant directory is derived from architecture, toolchain and runtime
(e.g. `llvm.x64.release`, `llvm.x64.debug`, `mingw64-gcc.x64.release`). Switching
`--md` or the toolchain makes `deps` produce the matching variant; `pack.py` detects
it from the directory contents. MinGW Skia only has release variants, so Debug and
Release share `<prefix><gcc|llvm>.<arch>.release`.

On Windows, SDL3 is installed per architecture × configuration × runtime into
`<deps-root>/SDL3/<variant>` (`msvc.<arch>.<debug|release>[.mdd|.md]`; MinGW reuses
the Skia release variant name). The rule lives in
`cmake/duilib_sdl_variants.cmake`; a missing variant falls back to the single prefix
with a warning.

### Supported compilers

MSVC 19.30+ (VS 2022), gcc 10+, clang 12+. MSVC 2017/2019 are supported only on the
`develop-cpp17` branch, and VS 2017 does not support CEF.
Building Skia additionally needs clang 12+ or gcc 11+ (see the table above).
