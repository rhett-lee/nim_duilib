English | [简体中文](Release.md)

# Release and Packaging

This document is the **reference manual** for releasing and packaging: it
describes the packaging rules, the package layout and verification criteria, the
per-platform differences, and the versioning and signing conventions.
Step-by-step operations are not covered here; see the release documentation map
below.

## Release documentation map

Release material is split by role — rules / operations / web page — and the
documents reference each other's sections instead of repeating the same
operation:

| Document | Role | Contents |
| :--- | :--- | :--- |
| This document (Release and Packaging) | Reference manual | Rules, criteria, package layout, platform differences; no step-by-step operations |
| [Release checklist](Release-Checklist.en.md) | The single operations main line | Sections 1-11, an executable list from preparation to archiving |
| [Publishing guide](Release-Publishing.en.md) | Web-side operations | Release composition, asset and notes rules, click order, post-publish items |
| [SDK guide](Release-Deployment.en.md) | Downstream usage | Integration notes shipped inside the release package |

Build and artifact-directory details are in the
[build reference](../build/docs/build-reference.en.md) and the
[artifact layout](../build/docs/artifact-layout.en.md).

Development records (optional reading, not part of the release flow): the
Release-* and vcpkg documents under `docs/misc/`.

## Why not CPack

The SDK is not a plain install layout: besides libraries and headers it must
carry the downstream integration layers (`msvc/*.props/.targets`,
`lib/cmake/nim_duilib/`), runtime DLLs, `bin/resources`, `LICENSES/` and the
`THIRD-PARTY-NOTICES` pair (`.md` / `.en.md`), all named per single arch and single
configuration.
`build/pack.py` collects and validates these in one place, which is easier to
control than maintaining a set of CPack rules, and it also makes the five
verification passes on the artifacts straightforward.

The root project additionally provides standard `install()` rules
(`DUILIB_INSTALL=ON`) for package managers (vcpkg / Conan) and `cmake --install`.
That layout is compatible with the SDK package but ships no docs, licenses or
`msvc/` integration files; the relationship between the two is described in the
"install-tree source" section of the [SDK guide](Release-Deployment.en.md), and
the install rules themselves live in `cmake/duilib_install.cmake`.

Builds go through `python3 build/build.py` (the old `msvc_build.bat`,
`linux_build.sh` and friends are gone), using the same form on Windows and Unix; for the
Windows fallback when no `python3` command exists, see the build-entry section of the
root [README.en.md](../README.en.md).

The library layout is shared by both build systems — `build/*.sln` (MSBuild)
and `build.py` (CMake):

| Platform | Library directory |
| :--- | :--- |
| Windows | `lib/<x64\|x86\|arm64>/<Release\|Debug>/` |
| Linux / macOS / FreeBSD | `lib/<Release\|Debug>/` |

Configuration is expressed purely by the directory; library names no longer
carry a `_d` suffix. The convention is that **a given `<arch>|<Config>` is
fully built by only one build system at a time**; the later build overwrites
the earlier one (including `.pdb`). `pack.py` reads only the single directory
selected by `--config` — it no longer merges candidate directories or guesses
by priority.

## Build and packaging

The packaging scripts (`build/pack.py` and `build/release.py package`) only
collect files that have already been built and **do not trigger compilation**: if
the libraries of the target configuration are missing, or the main library is
absent, they fail with exit code 1 instead of producing a half-finished package.
The matching platform and configuration must be built first; the complete order
is in [Release checklist](Release-Checklist.en.md) sections 5-6.

Options fall into three groups — configuration / architecture / features:
`--config` selects Release or Debug (expressed by the directory only; library
names no longer carry `_d`), the architecture selects the Windows library
directory and affects the package name on every platform, and feature switches
such as `--with-sdl`, `--with-cef` and `--with-examples` only change the package
contents and the name suffix. Each option is described under
"Command-line options".

Running `pack.py` directly writes to `dist/`; `build/release.py package` always
writes to `dist/<version>/`. Packaging with `pack.py` alone performs neither the
release pre-flight checks nor artifact verification, so releases must go through
`release.py`.

**DLL mode** has two entry points that share `bin/` and `lib/`:

- **CMake / build.py**: `python3 build/build.py build --dll`. `--dll` implies
  `--md`, automatically prepares and builds the required Skia (`.md`/`.mdd`)
  variants, then configures `DUILIB_DLL=ON` (`add_library(... SHARED)`). SDL is
  off by default on Windows and DLL mode does not enable it either; while off,
  `deps` neither downloads the SDL sources nor builds SDL3 (pass `--sdl` to opt
  in). `build.py` also synchronizes
  `msvc/PropertySheets/duilib_dll.flag` so both entry points use the same mode.
- **VS/MSBuild**: create the file `msvc/PropertySheets/duilib_dll.flag` and
  rebuild.

Both produce `bin/duilib*.dll` (x86 uses `duilib32*.dll`, Debug adds `_d`) plus
the `lib/<arch>/<Config>/duilib.lib` import library; all other libraries stay
static. Delete the flag (or use `build.py` without `--dll`) to return to static
mode.

DLL-mode duilib uses `/MD`, so:

- Skia uses `skia/out/llvm.<arch>.release.md` (Debug:
  `llvm.<arch>.debug.mdd`). `build.py --dll` prepares it automatically; when
  using the VS projects directly, `SkiaSettings.props` switches automatically.
- libjpeg-turbo switches to the dynamic `turbojpeg.lib` import library (the
  static `turbojpeg-static.lib` is built with `/MT` and mixing it into `/MD`
  triggers LNK4098). `bin/turbojpeg.dll` is required at runtime: the VS projects
  enable libjpeg-turbo by default and `JpegTurboSettings.props` copies the DLL
  into `bin/` after the build, while the `build.py` CMake build does not enable
  libjpeg-turbo at all, so it has no such dependency. `pack.py` only ships the
  DLL when the duilib DLL actually imports `turbojpeg.dll`; DLL packages no
  longer contain `turbojpeg-static.lib`.
- **Switching modes rebuilds automatically**: MSVC `/MT` and `/MD` objects and
  the CEF wrapper static library are incompatible. `CommonSettings.props`
  records the CRT mode in each project's `IntDir` and deletes stale
  `.obj`/`.pch` files when it changes; `build.py` records the mode in the build
  directory and cleans the tree on a switch. You no longer need to delete
  `build_temp/` or rebuild `libcef_dll_wrapper` by hand.

In DLL mode `pack.py` collects the runtime DLLs (`duilib*.dll`,
`turbojpeg.dll`), picks the matching Skia variant, and appends `-dll` to the
package name.
DLL-mode programs depend on the MSVC dynamic runtime (`msvcp140.dll`,
`vcruntime140.dll`, etc.), so the target machine needs the Visual C++
2015-2022 Redistributable matching the compiler version. Static builds (`/MT`)
have no such dependency. If the system runtime is older than the compiler
(e.g. 14.29 with a 14.4x toolset), ship the newer runtime with the program;
otherwise startup may crash.

Package names have the form
`nim_duilib-<version>-<system>-<arch>[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`,
so feature packages of the same version can coexist:

```
dist/<version>/nim_duilib-<version>-win-x64.zip
dist/<version>/nim_duilib-<version>-win-x64-debug.zip
dist/<version>/nim_duilib-<version>-win-x64-dll.zip
dist/<version>/nim_duilib-<version>-win-x64-mingw-gcc.zip
dist/<version>/nim_duilib-<version>-win-x64-mingw-llvm.zip
dist/<version>/nim_duilib-<version>-win-x64-cef109-examples-debug.zip
```

- `-mingw-gcc` / `-mingw-llvm`: added automatically when the library directory
  holds MinGW artifacts (or set explicitly with `--mingw-variant`). gcc static
  libraries bind libstdc++ while llvm-mingw binds libc++; the two are not
  interchangeable and their Skia directories must match. MSYS2 MINGW64 (msvcrt)
  and UCRT64 (ucrt) both produce `-mingw-gcc` packages, but their C runtimes
  differ, so those packages are also not interchangeable and cannot be archived
  into the same directory (same name, one overwrites the other); the static and
  `DUILIB_MINGW_STATIC=OFF` dynamic packages of the same toolchain also share a
  name, so the later build overwrites the earlier one;
- `-sdl`: only on Windows with an explicit `--with-sdl`; Unix always ships SDL
  and gains no suffix;
- `-cef` / `-cef109`: added by `--with-cef` according to `--cef-version`;
- `-examples`: added by `--with-examples`;
- `-dll`: added automatically when `bin/` contains the `duilib*.dll` matching the
  target architecture and configuration (DLL mode), keeping it distinct from the
  static package; a leftover DLL from another architecture/configuration does
  not trigger it;
- `-debug`: always last, keeping the existing Debug package naming.

## Package layout

```
nim_duilib-<version>-<system>-<arch>[-feature]/
  VERSION               Version number, parsed from duilib/duilib_version.h
  MANIFEST.txt          Package contents and caveats
  SHA256SUMS            SHA256 of package regular files, excluding MANIFEST.txt, VERSION
                        and symlinks; see "Verifying a release package"
  LICENSE               Main license
  include/duilib/       Public headers (plus include/SDL3/ when SDL is used)
  lib/                  Static libraries (5 duilib libs + all Skia libs + third-party link libs)
  LICENSES/             Third-party licenses
  THIRD-PARTY-NOTICES.md     Third-party component notices (Chinese)
  THIRD-PARTY-NOTICES.en.md  Third-party component notices (English)
  docs/                 User documentation (top level only; links rewritten for the package layout)
  msvc/                 Downstream integration: props/targets/manifest (x64, x86 and arm64)
  lib/cmake/nim_duilib/ Downstream integration: CMake find_package config
  bin/                  Runtime DLLs; example programs with --with-examples
  bin/resources/        Theme, language and font resources (next to the example programs)
```

### SDK usage contract

To let downstream builds **compile, link and run**, `MANIFEST.txt` records:

1. **Include path**: `include/` (`#include "duilib/duilib.h"`). When CEF is
   included, also add
   `include/duilib/third_party/libcef/<libcef_win|libcef_win_109|libcef_linux>`.
2. **Library path**: `lib/` (flat).
3. **Link list** (MSVC uses `xxx.lib`; MinGW artifacts are `.a` / `.dll.a`,
   written as `-lxxx`):
   - Core: `duilib`, `duilib-cximage`, `duilib-webp`, `duilib-png`, `duilib-zlib`
   - Skia: `skia`, `svg`, `skshaper`, `skottie`, `sksg`, `jsonreader`
     (`bentleyottmann`, `expat`, `skcms`, `skresources` are shipped; add them
     if unresolved symbols appear)
   - WebView2: MSVC packages ship `WebView2LoaderStatic`,
     `WebView2Loader.dll.lib` and `bin/WebView2Loader.dll`; MinGW packages ship
     only `WebView2Loader.dll.lib` (written as `-lWebView2Loader.dll`) plus
     `bin/WebView2Loader.dll`. The loader mode is chosen when duilib is built
     (independent of whether duilib itself is a static library or a DLL):
     CMake (`build.py` default flow) and MinGW use the dynamic loader and need
     `bin/WebView2Loader.dll` next to the executable at runtime; the native
     Visual Studio solution (static-library or DLL mode) uses the static loader
     and needs no DLL at runtime
   - JPEG (Windows MSVC): static packages ship `turbojpeg-static` (`/MT`);
     DLL packages link `turbojpeg.lib` inside duilib.dll and ship only
     `bin/turbojpeg.dll` (no static library); MinGW packages omit this
     MSVC-only library
   - SDL (optional): non-DLL builds keep the static library — MSVC ships
     `SDL3-static`, MinGW ships `libSDL3.a`; DLL builds use the shared library —
     MSVC ships the `SDL3` import library plus `bin/SDL3.dll` (MinGW does not
     support DLL mode); on Unix `SDL3`
   - CEF (optional): on Windows `libcef` + `libcef_dll_wrapper[_109]`; on
     Linux `-L<SDK>/bin/libcef_linux -lcef -lcef_dll_wrapper` (`libcef.so` ships
     in `bin/libcef_linux/` and is not duplicated into `lib/`); macOS does not
     ship it in the SDK package and is configured downstream
4. **Platform system libraries**: with SDL on Windows add
   `Version/Winmm/Imm32/Setupapi` (`-lversion -lwinmm -limm32 -lsetupapi`
   for MinGW); on Unix `X11`/`freetype`/`fontconfig` come from the system and
   are not packaged.
5. **Runtime**: `bin/resources/` must sit next to the executable (inside the
   package's `bin/`); the CEF runtime ships with `--with-cef` (Windows keeps
   `bin/libcef_win[_109]/<arch>/`, Linux uses `bin/libcef_linux/`), and on macOS
   it is deployed downstream; otherwise configure it manually; WebView2 only
   provides a loader and depends on the Microsoft Edge WebView2 Evergreen
   Runtime installed on the system;
   `bin/duilib*.dll` must sit next to the executable when duilib
   is built in DLL mode; DLL packages also need `bin/turbojpeg.dll`;
   copy `bin/SDL3.dll` for Windows DLL packages that use the shared SDL3
   (static packages do not need it);
   on Unix `libSDL3.so*` must be findable (`LD_LIBRARY_PATH`
   etc.); for macOS App Bundles `duilib_cef_macos.cmake` copies the dylib into
   `Contents/Frameworks/` and sets a relative rpath (see
   "macOS: configuring CEF downstream").
6. **Configuration consistency**: a Debug package serves Debug downstream
   builds only, and a Release package serves Release only. Never mix the two.
   The MSVC runtime is fixed by the package: `/MT` (Debug `/MTd`) for static
   mode, `/MD` (Debug `/MDd`) for DLL mode. The integration layer aligns it
   for consumers by default.

### Downstream integration

The SDK ships two integration layers driven by the same package metadata
(arch, configuration, toolchain, DLL mode, SDL/WebView2/JPEG/CEF, MSVC
runtime, runtime DLLs). Packages are single-arch and single-config: a Debug
build must use the `-debug` package and a Release build the normal package.

#### Visual Studio (MSVC)

**Minimal setup**: import once near the end of the `.vcxproj` (before
`Microsoft.Cpp.targets`):

```xml
<Import Project="<extracted SDK root>\msvc\nim_duilib.targets" />
```

The property sheets handle:

- include paths: `include` (plus the CEF wrapper root when present);
- defines: `DUILIB_SDL/CEF/WEBVIEW2/JPEG_TURBO/LIB_PAG`, `UNICODE`, and
  `DUILIB_DLL` in DLL mode;
- language/encoding: `stdcpp20`, `/utf-8`;
- linking: the full static set or the DLL import library plus system libraries;
- MSVC runtime alignment to the package;
- manifest: `msvc/manifest/duilib.x64.manifest`, `duilib.x86.manifest` or
  `duilib.arm64.manifest`, selected by the project's Platform (all three ship,
  so x86/arm64 programs can be built on an x64 machine; the Windows arm64 Release
  packages have been built and verified, while run verification still needs Windows
  on ARM hardware);
- post-build copy of `bin/*.dll` into `$(OutDir)`.

**When the SDK path is not fixed**, define the property before the import:

```xml
<PropertyGroup>
  <NimDuilibDir><extracted SDK root>\</NimDuilibDir>
  <NimDuilibCopyResources>1</NimDuilibCopyResources>
</PropertyGroup>
<Import Project="$(NimDuilibDir)msvc\nim_duilib.targets" />
```

`NimDuilibDir` must end with a backslash. It can also live in
`Directory.Build.props` or an environment variable of the same name.

**Key project-file fragment** (order matters):

```xml
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <!-- usual ProjectConfigurations / Globals settings -->

  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />

  <!-- your sources and project settings -->
  <ItemGroup>
    <ClCompile Include="main.cpp" />
  </ItemGroup>

  <!-- nim_duilib integration: before Microsoft.Cpp.targets -->
  <PropertyGroup>
    <NimDuilibDir><extracted SDK root>\</NimDuilibDir>
  </PropertyGroup>
  <Import Project="$(NimDuilibDir)msvc\nim_duilib.targets" />

  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
```

**Compile/link settings without the copy step**: import only the props file:

```xml
<Import Project="$(NimDuilibDir)msvc\nim_duilib.props" />
```

Available properties:

| Property | Default | Meaning |
| :--- | :--- | :--- |
| `NimDuilibDir` | `<SDK root>` | SDK root directory, trailing `\` required |
| `NimDuilibCopyRuntime` | `1` | Copy `bin/*.dll` after build |
| `NimDuilibCopyResources` | `0` | Copy `bin/resources/` to `resources/` after build |
| `NimDuilibForceRuntimeLibrary` | `1` | Align MSVC runtime; set `0` to opt out |
| `NimDuilibUseManifest` | `1` | Embed `msvc/manifest/duilib.<arch>.manifest` for the project Platform; `0` disables it |
| `NimDuilibSkipValidation` | `0` | Skip toolchain/arch/config/library checks |

The property sheet also derives the link inputs from the package metadata. These are
**assigned inside the property sheet**, so setting `NimDuilibSystemLibs` /
`NimDuilibLinkLibs` before the import has no effect (append your extra libraries through
`AdditionalDependencies` in your own project instead):

- system libraries: `Comctl32`, `Imm32`, `Opengl32`, `User32`, `shlwapi`; SDL packages add
  `Version`/`Winmm`/`Setupapi`/`Hid`/`Mincore`/`Dinput8`, WebView2 packages add `WinInet`;
- static packages: the whole Skia set (`skia`/`svg`/`skshaper`/`skottie`/`sksg`/`jsonreader`,
  plus `bentleyottmann`/`expat`/`skcms`/`skresources` when present in the package), the
  optional `SDL3-static` (static packages) / `turbojpeg-static` / `WebView2LoaderStatic` /
  `libcef` + `libcef_dll_wrapper[_109]`, and
  `duilib`/`duilib-cximage`/`duilib-png`/`duilib-webp`/`duilib-zlib`;
- DLL packages link only the `duilib.lib` import library plus the system libraries; every
  other dependency already lives inside `duilib.dll`; when SDL3 is shared they also link the
  `SDL3` import library so application code can call SDL APIs directly and share the one
  `SDL3.dll` with `duilib.dll`;
- static + CEF packages add `/DELAYLOAD:libcef.dll`; static Debug packages add
  `/NODEFAULTLIB:"libcmt.lib"` so third-party prebuilt libraries do not trigger LNK4098.

Common errors:

| Error | Cause | Fix |
| :--- | :--- | :--- |
| `duilib\duilib.h` not found | `NimDuilibDir` is not the package root, or misses the trailing `\` | Point it at the extracted `nim_duilib-...` directory |
| SDK arch/config mismatch | Wrong arch or wrong configuration package | Use the matching package; Debug needs the `-debug` one |
| "SDK is a MinGW build" | An MSVC project imported a MinGW package | Use the MSVC package |
| LNK2038 / runtime mismatch | The project overrides `RuntimeLibrary` | Keep the default alignment, or set `NimDuilibForceRuntimeLibrary=0` and align manually |

#### CMake (all platforms)

**Minimal CMakeLists.txt**:

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_app LANGUAGES CXX)

# Extracted SDK root (not the lib/cmake subdirectory)
list(APPEND CMAKE_PREFIX_PATH "<extracted SDK root>")
find_package(nim_duilib CONFIG REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)

# Copy bin/*.dll next to the executable after build
nim_duilib_copy_runtime(my_app)
```

**Configure and build**:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug ^
      -DCMAKE_PREFIX_PATH=<extracted SDK root>
cmake --build build
```

Alternatively point directly at the config directory:

```
cmake -S . -B build -Dnim_duilib_DIR=C:/SDK/nim_duilib-...-debug/lib/cmake/nim_duilib
```

**Copy resources on demand / choose the destination**:

```cmake
# Also copy bin/resources/ to resources/ in the output dir
# (overwrites an existing resources/ there)
nim_duilib_copy_runtime(my_app RESOURCES)

# Share one output directory between targets
nim_duilib_copy_runtime(my_app DESTINATION "${CMAKE_BINARY_DIR}/bin")
nim_duilib_copy_runtime(my_tool RESOURCES DESTINATION "${CMAKE_BINARY_DIR}/bin")
```

**macOS App Bundle (dynamic SDL3)**: SDL3 is a dynamic library in macOS packages.
When building an `.app`, pass `FRAMEWORKS`: the helper copies the SDK's
`lib/libSDL3*.dylib` into `.app/Contents/Frameworks` and sets the executable's
rpath (`BUILD_WITH_INSTALL_RPATH`, so the bundle's copies win; consumer-set
rpath entries are kept after it, so set your own rpath properties before
calling `nim_duilib_copy_runtime`) to
`@executable_path/../Frameworks`:

```cmake
add_executable(my_app MACOSX_BUNDLE main.cpp)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
nim_duilib_copy_runtime(my_app RESOURCES FRAMEWORKS)
```

For a `MACOSX_BUNDLE` target without an explicit `DESTINATION`, `RESOURCES`
copies into `my_app.app/Contents/Resources/duilib/resources/` (isomorphic to the
plain `resources/`), not `Contents/MacOS/resources`. On macOS,
`GlobalManager::GetResourceRootPath(true)` (the default argument) returns that
directory, so no call-site changes are required. See `build/sdk_test/bundle_main.cpp` and
`build/sdk_test/CMakeLists.txt` (scenario C11 of the package test suite) for a
complete, runnable bundle integration sample.

A Helper executable lives in `Contents/Frameworks/<Helper>.app/Contents/MacOS`
and needs the rpath `@executable_path/../../..` added by the consumer (the
helper only handles the main executable). If the package ships static SDL
(`libSDL3.a`), `FRAMEWORKS` only warns and copies nothing.

**Validation and switches**: `find_package` validates platform, toolchain,
architecture, configuration and the MSVC runtime, and fails with
`FATAL_ERROR` by default on mismatch:

| Variable | Default | Meaning |
| :--- | :--- | :--- |
| `NIM_DUILIB_SET_MSVC_RUNTIME` | `ON` | Set `CMAKE_MSVC_RUNTIME_LIBRARY` from the package |
| `NIM_DUILIB_ALLOW_ARCH_MISMATCH` | `OFF` | Warn only on arch mismatch (not recommended) |
| `NIM_DUILIB_ALLOW_CONFIG_MISMATCH` | `OFF` | Warn only on config mismatch (not recommended) |

**Multi-config generators (VS)**: packages are single-config.
`CMAKE_BUILD_TYPE` has no effect with the Visual Studio generator, so
building a configuration other than the package's (for example Debug with a
Release package) links an incompatible runtime. Use a separate build
directory and the matching package per configuration (the generator name
follows the installed Visual Studio version, for example
`Visual Studio 17 2022` or `Visual Studio 18 2026`):

```
cmake -S . -B build-debug   -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:/SDK/nim_duilib-...-debug
cmake -S . -B build-release -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:/SDK/nim_duilib-...
```

The CEF runtime (`libcef.dll`, `*.pak`, `icudtl.dat`) still has to be placed
next to the executable manually; `nim_duilib_copy_runtime` only copies the
SDK's `bin/*.dll` and `bin/resources/` (on macOS, `FRAMEWORKS` additionally
copies `lib/libSDL3*.dylib` into the App Bundle, and `RESOURCES` targets
`Contents/Resources/duilib/resources/` for bundle builds). The CEF runtime of a CEF package
lives under `bin/libcef_win[_109]/<arch>/`, not directly in `bin/`, so it is never
flattened; copy that whole subdirectory next to the executable and keep its layout.

### The header path layout must not change

Headers keep the `include/duilib/xxx.h` hierarchy, matching their path
relative to the repository root. Downstream code includes them as:

```cpp
#include "duilib/duilib.h"
```

Therefore there must be a `duilib/` level under `include/`. Flattening it to
`include/duilib.h` breaks every downstream build.

`RenderSkia/` is not exposed: the rendering backend is an implementation
detail and `duilib.h` does not reference it.

### Only the required third_party headers are forwarded

> The single source of truth for the header lists (internal implementation headers,
> image decoder implementation headers, whole-directory exclusions and
> platform-specific directories) is `cmake/sdk_headers.json`: both
> `build/pack.py` and `cmake/duilib_install.cmake` (install tree) read it, so adding
> or removing an entry only touches that file. The lists below explain *why* an
> entry is excluded.

The packaged `Image/` directory keeps only the public base headers
(`Image.h`, `ImageAttribute.h`, `ImageInfo.h`, `ImageLoadParam.h`,
`ImageDecoder.h`, `ImageDecoderFactory.h`, `ImageUtil.h`, `StateImage.h`,
`StateImageMap.h`, `ImagePlayer.h`).

Format-specific decoder implementation headers are **not packaged**: they are
used only by `.cpp` files inside the library, and the `duilib.h` include chain
never references them:

* `Image/ImageDecoder_*.h` (PNG / GIF / JPEG / WEBP / SVG / ICO / Icon /
  LOTTIE / PAG / Common)
* `Image/Image_*.h` (PNG / GIF / JPEG / WEBP / SVG / ICO / LOTTIE / PAG /
  Bitmap / Animation)
* `Image/APngDecoder.h`, `Image/FrameSequence_gif.h`, `Image/ImageDecoderUtil.h`

`Core/ZipStreamIO.h` is likewise internal (only `ZipManager.cpp` includes it;
neither `duilib.h` nor `ZipManager.h` references it), so it is not packaged
either.

The following platform implementation headers are included only by `.cpp` /
`.mm` files inside the library and are not packaged:

* `Core/ControlDropTargetImpl_SDL.h`
* `Core/ControlDropTargetImpl_Windows.h`
* `Core/ControlDropTargetUtils.h`
* `Core/SDL_MacOS.h`
* `Core/WindowDropTarget_SDL.h`
* `Core/WindowDropTarget_Windows.h`
* `Core/SDL_Linux.h`, `Core/MessageLoop_SDL.h`, `Core/MessageLoop_Windows.h`
* `Utils/ProcessSingleton_Linux.h`, `Utils/ProcessSingleton_MacOS.h`, `Utils/ProcessSingleton_Windows.h`
* `Utils/BitmapHelper_SDL.h`, `Utils/BitmapHelper_Windows.h`
* `Utils/ApiWrapper_Windows.h`, `Utils/Macros_Windows.h`
* `Utils/DiskUtils_Windows.h`, `Utils/DllManager_Windows.h`, `Utils/InlineHook_Windows.h`
* `Control/RichEditHost_Windows.h`, `Control/RichEditDragSource_Windows.h`,
  `Control/RichEditDropTarget_Windows.h`, `Control/RichEditDropTarget_SDL.h`

Exception: `Core/ControlDragable.h` conditionally includes
`Core/DragWindowFilter_SDL.h` under `DUILIB_BUILD_FOR_SDL`. That macro is always
defined on non-Windows platforms, so Unix packages keep this header; Windows
packages omit it unless `--with-sdl` is used.

Public headers depend on only one kind of `third_party` headers, which is
forwarded with the package:

| Public header | Depends on | Notes |
| :--- | :--- | :--- |
| `WebView2/WebView2Control.h`, `WebView2/WebView2EnvironmentOptions.h` | `Microsoft.Web.WebView2` | Forwarded on Windows only |

Accordingly, `zlib`, `libpng`, `giflib` and `libjpeg-turbo` headers are no
longer forwarded. In static packages the `duilib-zlib` and `turbojpeg-static`
libraries are still shipped because linking needs them; only their headers are
omitted. DLL packages ship just `bin/turbojpeg.dll` instead (duilib.dll links
the `turbojpeg.lib` import library).

These include relationships were verified one by one: every
`#include "duilib/..."` in the packaged `duilib/` headers resolves, so
downstream code only needs `#include "duilib/duilib.h"` to compile.

## Resource scope differences with --with-examples

This is the easiest thing to get wrong. `bin/resources/themes/default/` holds
both shared resources and per-example private theme directories, and the two
modes differ in what they collect:

| Mode | `bin/resources/` scope |
| :--- | :--- |
| Default (SDK) | Only `themes/default/public/` and `themes/default/global.xml` |
| `--with-examples` | The entire `bin/resources/`, no exclusions |

`global.xml` **must** be kept in SDK mode. It is required at framework
startup: in local-file mode `GlobalManager.cpp` returns `false` outright when
the file is missing, so initialization fails.

Excluded in SDK mode are the 22 per-example private theme directories:
`MultiLang`, `basic`, `cef`, `cef_browser`, `chat`, `child_window`,
`color_theme`, `controls`, `dpi_aware`, `layout`, `list_box`, `list_ctrl`,
`move_control`, `panel`, `render`, `rich_edit`, `threads`, `tree_view`,
`virtual_list_box`, `webview2`, `webview2_browser`, `xml_preview`.

`bin/resources.zip` is never packaged — at 748 bytes it is an empty shell.

## Command-line options

| Option | Description |
| :--- | :--- |
| `--config Release\|Debug` | Library configuration; defaults to `Release` (case-insensitive) |
| `--arch x64\|x86\|arm64` | Library architecture; selects the library directory on Windows and affects the package name everywhere |
| `--lib-dir <path>` | Fully explicit library directory, overriding `--arch`/`--config` path computation; a relative path is resolved against the **repository root** |
| `--deps-root <path>` | Dependency root (holds `skia/` and `SDL3/`; same as `build.py --deps-root`); defaults to the directory next to the repository, and a relative path is resolved against the current directory. `build.py pack` forwards it automatically |
| `--skia-lib-dir <path>` | Skia static library directory; auto-probed per platform/toolchain (MSVC `../skia/out/llvm.<arch>.<config>`, with `.md` added in `--md`/DLL mode and `.mdd` for Debug; MinGW `mingw64-gcc\|llvm.<arch>.release` for standalone MinGW-w64 or `gcc\|llvm.<arch>.release` for MSYS2, plus `gcc.msvcrt.<arch>.release` for MSYS2 MINGW64, validated by the presence of `.a` files); a relative path is resolved against the **repository root** |
| `--sdl-dir <path>` | Explicit SDL3 installation prefix (no variant derivation); by default the `../SDL3` root is used and `<root>/<variant>` is selected from `--arch`/`--config`/runtime (MT, MD, DLL), falling back to `<root>` when the variant is missing; a relative path is resolved against the **repository root** |
| `--with-sdl` | Additionally package SDL3 on Windows (Unix always packages it) |
| `--with-cef` | Package CEF: headers + link library (`libcef.lib` on Windows) + wrapper + runtime (large). On macOS it only decides whether CEF example App Bundles are shipped (the SDK has no macOS CEF development files); FreeBSD is not supported |
| `--cef-version latest\|109` | CEF version for `--with-cef`; defaults to `latest`; `109` is Windows-only |
| `--msvc-runtime auto\|mt\|md` | MSVC runtime recorded in package metadata; `auto` (MD for DLL mode, otherwise MT) by default |
| `--mingw-variant auto\|gcc\|llvm` | C++ runtime variant for MinGW packages; `auto` by default (detected from static-library symbols: gcc binds libstdc++, llvm-mingw binds libc++), specify it when detection fails; the package name gains `-mingw-<variant>` and Skia must come from the matching directory |
| `--with-examples` | Include example programs and all per-example resources |
| `--format zip\|tgz\|tarbz2` | Archive format; defaults to `zip` on Windows, `tgz` elsewhere |
| `--out-dir <path>` | Output directory; defaults to `dist/` |
| `--list` | Print the file list that would be collected without packaging |
| `--allow-missing` | Keep packaging even when critical artifacts are missing (troubleshooting only; do not use for releases) |
| `--verify <package>` | Only verify an existing package: single root directory, presence of `MANIFEST.txt`/`SHA256SUMS`, header and static-library layout, every SHA256, and relative links in SDK docs; returns 0 on success, 1 on errors |
| `--lang auto\|zh_CN\|en` | Message language, default `auto` (`DUILIB_LANG` → `LC_ALL`/`LC_MESSAGES`/`LANG` → system locale → English; a repeated option uses the last value); every `release.py` subcommand accepts it too, including after the subcommand name, and it is forwarded to the `pack.py` it spawns. All messages live in [cmake/i18n/messages.json](../cmake/i18n/messages.json) |

### `release.py flow`: one-command release on Windows

On Windows a single command covers the main line of
[the release checklist](Release-Checklist.en.md) sections 4-9 (build → package ×2 →
verify → convert to 7z → generate notes → tag → sync recipes):

```
python3 build/release.py flow --yes
```

The packaging scope is fixed: the **Release** SDK package and the `--with-examples`
demo package. The Debug package and the feature packages (`--with-sdl`,
`--with-cef`/`--cef109`) are not part of `flow` and still have to be packaged and
verified by hand per sections 6 and 7 of the checklist.

The order is fixed: pre-flight (the four `check` items) → build → package ×2 (the SDK
package and the `--with-examples` package, each verified through
`pack.verify_package`) → `build/testing/sdk_package_test.py` for every archive →
convert to solid 7z (the release assets) → generate `SHA256SUMS.txt` and the
bilingual `RELEASE-NOTES` → create and push the tag → sync the vcpkg / conan
recipes and fast-forward them back into `main`.

Preconditions: the current branch is `main`, the working tree is clean (`dist/` is
ignored), and after `git fetch` `main` points at the same commit as `origin/main`
(allowed to be ahead when the extra commits are recipe syncs only — step 7 pushes
them). An existing `v<version>` tag is accepted when it points at HEAD, or when it is
an ancestor of HEAD and only recipe-sync commits follow it (the state after step 7).
Without `--yes` the build, packaging and verification still run, while `tag` /
`push` / branch switches / recipe commits are only printed. `--dry-run` prints the
whole plan, `--skip-build` skips the build step, `--arch` selects the architecture and
`--scenarios` is forwarded to the package test; `--skip-recipe-test` skips the recipe
install verification and `--skip-7z` publishes the zips instead of converting them.

**The release assets are solid 7z archives**: the zips exist only for verification
(`pack.verify_package` and the SDK package test); each one is then unpacked and
recompressed with `7z a -t7z -m0=lzma2 -mx=9 -ms=on` into
`dist/<version>/<package>.7z`, and the zip is deleted once `7z t` passes.
`SHA256SUMS.txt` and the upload use the 7z files (consistent with previous
releases, roughly half the zip size). The 7z executable is looked up through
`7Z_PATH` → `PATH` → `C:\Program Files\7-Zip\7z.exe`; when it is missing the flow
fails and asks to install 7-Zip or to pass `--skip-7z` (publish the zips instead).
On a rerun where the zip is already gone but the 7z exists, the 7z is reused.
`finalize` then unpacks every 7z and verifies the in-package `SHA256SUMS`, so the
content of the 7z files is covered by the flow as well.

**Recipe install verification (end of step 7, on by default)**: once the recipe
sync has been pushed, `flow` performs four things under
`dist/<version>/recipe-test/`, equivalent to the install and verification part of
section 9 of the checklist:

| Order | Action | Notes |
| --- | --- | --- |
| ① | choose the triplet | `x64`/`x86`/`arm64` → `<arch>-windows-static` (flow only ships the Release static `/MT` package) |
| ② | `vcpkg remove`, then `vcpkg install --no-binarycaching` | uninstall first and disable binary caching, otherwise a cache hit only unpacks the archive and the port's `test_package` never reruns; the install root is `--x-install-root=dist/<version>/recipe-test/installed`, so the regular vcpkg setup is untouched |
| ③ | independent consumer | configure `packaging/vcpkg/ports/nim-duilib/test_package` with the vcpkg toolchain (`VCPKG_INSTALLED_DIR` and `VCPKG_TARGET_TRIPLET`), build it, run it and require exit code 0 |
| ④ | Conan | `conan create packaging/conan --version=<version> -s build_type=Release -s arch=<mapped>` which also runs the recipe's own `test_package` |

② and ③ are mandatory: a missing `vcpkg` or `cmake` fails with a hint to pass
`--skip-recipe-test`. ④ needs the user-provided `NIM_DUILIB_SKIA_ROOT` /
`NIM_DUILIB_SKIA_VARIANT`, `ninja` and an MSVC environment (`cl.exe` in `PATH`);
when a precondition is missing a `[HINT]` is printed and the step is skipped
instead of failing. `vcpkg install` rebuilds Skia, so this step is slow — which is
why it sits at the very end of the flow.

**Repeatable (idempotent)**: every step of `flow` "ensures a state" instead of
"performs an action"; each run probes the current state first and prints
"already …, skipped" for the parts that are done. So when a network operation
fails, fix the network and rerun the same command to continue from that point:

| Current state | What `flow` does |
| --- | --- |
| no local `v<version>` tag | create it (needs `--yes`); when origin already has it, fetch it first and compare the commits instead of creating one silently |
| local tag exists and points at HEAD | skip the creation |
| local tag exists but points elsewhere | fail and tell you to `git tag -d` and retag by hand (never deletes automatically) |
| the `v<version>` tag already exists on origin | skip the push |
| recipe versions / SHA512 already at the target values | print "already at the target value, skipped" per item |
| `packaging/vcpkg/versions/` already up to date | skip `vcpkg_versions.py --update` |
| already on `develop` / `main` | skip the branch switch |
| `git status` shows no changes | skip the commit |
| local branch matches origin | skip the push |
| `main` already contains `develop` | skip the merge |
| a verified source archive already sits in `dist/<version>/src/` | reuse it, no download |

When a git step fails, the recovery command (`python3 build/release.py flow --yes`)
and the manual equivalent of that step are printed.

Network failures are handled in two different ways:

| Failure | Detected by | What flow does |
| --- | --- | --- |
| Network error | cannot connect, timeout, TLS, dropped connection, HTTP 5xx, proxy | **keeps retrying**, no attempt limit; backoff 5/15/45/120 s and then 120 s (`--retry-delay` sets the base, `MAX_RETRY_DELAY` the cap), Ctrl+C interrupts |
| Server refusal | protected branch (`GH006`/`branch protection`), rejected hook, missing write permission or invalid credentials (`Permission to … denied`, `Authentication failed`), non-fast-forward (`non-fast-forward`/`fetch first`), ref lock conflict | **stops immediately** with the reason and the usual fixes; retrying cannot help |

The reason for the split: a flaky network recovers after a few retries, and giving up
only forces a manual restart, while a protected branch or a non-fast-forward push will
fail identically no matter how often it is retried and only hides the real cause.
`main` is usually protected, so a release has to allow direct pushes temporarily in the
GitHub branch protection settings and restore it afterwards.

`--retries N` bounds the attempts: the default 0 retries until success, 1 tries once,
and 2 or more caps the total attempts; `--retry-delay SEC` sets the backoff base
(default 5 s).

The source archive (`v<version>.tar.gz`, used to compute the vcpkg portfile
`SHA512`) is cached in `dist/<version>/src/` and supports resuming: partial
downloads are written to `.part` and continued with a `Range` request; each result
is verified (valid gzip, top-level directory `nim_duilib-<version>`) before it
replaces the cache. The download also retries indefinitely on network errors, but
gives up immediately on HTTP 401/403/404 (the request itself is invalid) and asks
to confirm that the tag has been pushed. If GitHub is unreachable, download it
manually and skip the download with one of:

```
python3 build/release.py flow --yes --source-archive dist/<version>/src/v<version>.tar.gz
python3 build/release.py flow --yes --sha512 <128 hex characters>
```

`--source-archive <path>` hashes the local archive in place (nothing is downloaded
or copied) and is mutually exclusive with `--sha512`; a missing or non-gzip file is
rejected immediately.

## Debug packages

Configuration is determined solely by the directory (`lib/<arch>/Debug` or
`lib/Debug`); the `_d` suffix is no longer inspected.

- With `--config Debug` the package name gains `-debug` and `MANIFEST.txt`
  records `Configuration : Debug`.
- Debug libraries carry the debug CRT (`/MTd`, or `/MDd` in DLL mode) and may
  be used only by Debug downstream builds — **never mix them into a Release
  SDK**.
- With `--with-examples`: Release packages skip `*_d.exe`; Debug packages
  cannot distinguish CMake Debug executables (same name as Release), so the
  script warns that Release executables may be mixed in.
- If the library directory is missing or the main `duilib` library is absent,
  the script exits with code 1 instead of producing a package with no linkable
  libraries.

## Archive semantics

- Regular files: tar entries use the source permissions (group/other write bits
  removed, executable and setuid bits preserved). Windows sources have no POSIX
  bits, so `0755`/`0644` is chosen by extension; zip records the same mode via
  `external_attr` and extracts with it.
- Symbolic links: zip stores `S_IFLNK` entries whose content is the link target,
  tar stores `SYMTYPE` entries, so chains such as
  `libSDL3.so -> libSDL3.so.0 -> libSDL3.so.0.5.0` are restored on extraction;
  directory links (e.g. a macOS Framework `Versions/Current`) are preserved too.
- `SHA256SUMS` covers regular files only; symbolic links are excluded so that
  `sha256sum -c` does not fail by following them.

## Verifying a release package

Verification has two layers, and both criteria are "complete and recomputable":

- the in-package `SHA256SUMS` covers **every regular file** except `MANIFEST.txt`,
  `VERSION` and symbolic links (`MANIFEST.txt` and `VERSION` are generated and validated
  separately; links are not counted so that `sha256sum -c` does not fail by following
  them); after extraction, recomputing every file from the package root must match completely;
- the archive-level `SHA256SUMS.txt` is generated by `release.py finalize` into
  `dist/<version>/`; it uses the same format as the in-package file and covers
  every archive in that directory.

`finalize` also checks the required files of every archive (`MANIFEST.txt`,
`VERSION`, `include/duilib/duilib.h`), that `VERSION` matches the current
version, and the relative links of the packaged documentation; any failing item
ends the run with a non-zero exit code, and no release notes are generated.

The step-by-step procedure and the checkboxes are in
[Release checklist](Release-Checklist.en.md) section 7.

## Reproducible builds

With `SOURCE_DATE_EPOCH` (Unix seconds) set, every archive entry, the gzip
header and the "build time" in `MANIFEST.txt` use that value (rendered in UTC),
so identical inputs produce identical packages on different machines:

```powershell
$env:SOURCE_DATE_EPOCH = 1700000000
python3 build/release.py package --config Release --arch x64
```

```bash
SOURCE_DATE_EPOCH=1700000000 python3 build/release.py package --config Release --arch x64
```

Without it, regular entries use their source mtime, generated files and the
gzip header use the newest mtime among collected artifacts, and entries are
sorted by in-package path — two consecutive packings of unchanged input are
still byte-identical. A non-integer value makes the script exit with code 1.

## CEF packaging

CEF development files (headers, `libcef.lib`/wrapper) are only included with
`--with-cef`; `--cef-version 109` is Windows-only. The same switch also collects
the CEF runtime:

- Windows: `libcef.dll`, `*.pak`, `icudtl.dat`, `v8_context_snapshot.bin`,
  `locales/`, etc. are taken from `bin/libcef_win[/_109]/{x64,Win32,arm64}/` in the
  repository and kept under the same relative path in the package;
- Linux: every runtime file (`libcef.so`, `*.pak`, `icudtl.dat`, `locales/`,
  `chrome-sandbox`, etc.) is taken from the flat `bin/libcef_linux/` directory
  and kept flat in the package; `libcef.so` is not duplicated into `lib/`, so
  link with `-L<SDK>/bin/libcef_linux -lcef -lcef_dll_wrapper`
  (`find_package(nim_duilib)` links it by absolute path), and copy that directory
  next to the executable at runtime;
- `libcef.lib` and `cef_sandbox.lib` inside the runtime directory are not
  packaged (the former is already provided in `lib/`; the latter is unused by
  this project and very large);
- macOS ships CEF as an embedded `.app` Framework, so the SDK package collects
  neither development files nor the runtime (`--with-cef` on macOS only controls
  whether CEF example App Bundles are shipped); see the downstream setup section
  below.

The runtime is loaded from "executable directory + `libcef_win[/_109]/<arch>`"
(`CefManager::AddCefDllToPath`), so with `--with-examples` the `cef` and
`CefBrowser` programs under `bin` run directly; downstream applications must
copy that subdirectory next to their executable. Linux applications copy the
contents of `bin/libcef_linux/` next to their executable and make sure
`libcef.so` can be loaded (same directory or `LD_LIBRARY_PATH`).

When the runtime directory is missing, packaging only warns and still
succeeds; `MANIFEST.txt` then states that the CEF runtime is not included and
that CEF examples cannot run directly.

### macOS: configuring CEF downstream

On macOS the CEF runtime ships as a Framework embedded in the `.app` and cannot
be placed in `bin/` like Windows/Linux. The SDK package therefore includes
neither macOS CEF development files nor the runtime (macOS `--with-cef` only
controls whether the CEF example bundles ship; it collects no development files
or runtime). To use CEF on macOS, build from the source tree:
`cmake/duilib_cef_macos.cmake` wraps the wrapper build, framework copy, Helpers
and resource copying. The SDK's CMake integration does not link CEF on macOS,
so the SDK package alone cannot enable CEF.

Example packaging follows the same flag: `pack.py --with-examples --with-cef`
packages `bin/cef.app` and `bin/CefBrowser.app` as whole App Bundles (including
the CEF framework and Helpers under `Contents/Frameworks`), runnable right after
unpacking; with `--with-examples` alone these two bundles are skipped with a
warning.

#### 1. Prepare the CEF binary distribution

- Download the CEF binary distribution matching the target architecture
  (x64 or arm64; do not mix), and make sure its version matches the wrapper
  sources in `duilib/third_party/libcef/libcef_macos`;
- `CEF_ROOT` points at the distribution root (containing
  `Release/Chromium Embedded Framework.framework`, `Resources/`,
  `cmake/FindCEF.cmake`, `include/`, `libcef_dll/`). Resolution order:
  `-DCEF_ROOT=...` > `CEF_ROOT` environment variable > the `cef_binary/`
  directory next to the source tree;
- Do not confuse it with `duilib/third_party/libcef/libcef_macos`, which only
  holds `cmake/include/libcef_dll` for building `libcef_dll_wrapper` and has no
  runtime Framework or `Resources/`.

#### 2. Build commands

```
# Build inside the repository (examples/cef shown)
cd examples/cef
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
      -DCEF_ROOT=<cef_binary root>
cmake --build build
```

`DUILIB_ENABLE_CEF` defaults to `ON` on CEF-capable platforms and is set
explicitly by `examples/cef` and `examples/CefBrowser`. Downstream projects must
set it in their own `CMakeLists.txt` before including
`.../cmake/duilib_common.cmake`, and follow the same
`cmake/duilib_bin_macos.cmake` → `duilib_cef_macos.cmake` path.

#### 3. Required target configuration

1. The main executable must be a `MACOSX_BUNDLE` with an `Info.plist`
   (`CFBundleIdentifier` must be globally unique; `CFBundleExecutable` must
   match the target name).
2. `COPY_MAC_FRAMEWORK(<target> <CEF_BINARY_DIR> <app>)` must copy
   `Chromium Embedded Framework.framework` into `<app>/Contents/Frameworks/` and
   create the version symlinks inside the framework.
3. Sub-process Helpers are mandatory: the `<App>_Helper` target compiles
   `mac/process_helper_mac.cc` (with
   `CefScopedLibraryLoader::LoadInHelper()` and optionally
   `CefScopedSandboxContext`). Its products are `<App> Helper.app`,
   `Helper (GPU)`, `Helper (Renderer)` and `Helper (Plugin)`, all under
   `Contents/Frameworks/`.
4. The main process must call `CefScopedLibraryLoader::LoadInMain()` before
   initializing CEF (sandbox builds must not link libcef directly). Keep the
   helper names in sync with `CEF_HELPER_APP_SUFFIXES`, otherwise CEF
   sub-processes cannot start.
5. The sandbox is enabled by default (`CEF_USE_SANDBOX`); to disable it, pass
   `-DUSE_SANDBOX=OFF` at configure time and adjust the Helpers and
   entitlements accordingly.
6. SDL3 is a dynamic library on macOS (`cmake/duilib_deps_run.cmake` uses
   `SDL_SHARED=ON`). `duilib_cef_macos.cmake` copies it into
   `<app>/Contents/Frameworks/` after the build, sets the main executable's
   rpath to `@executable_path/../Frameworks`, and sets each Helper's rpath to
   `@executable_path/../../..` (a Helper executable lives in
   `Contents/Frameworks/<Helper>.app/Contents/MacOS`, three levels below the
   outer `Frameworks`). Do not place the dylib in `Contents/MacOS/` by hand:
   that breaks the bundle convention and requires extra packaging and signing
   work.

#### 4. Resource directory

For CEF apps the resource root comes from
`GlobalManager::GetResourceRootPath(true)` (with `false` it falls back to
`resources/` next to the executable): `<app>/Contents/Resources/duilib/resources/`
is the root, with themes under `themes/default/<DUILIB_THEME_DIR_NAME>` and
languages/fonts under `lang/` and `fonts/`. `duilib_cef_macos.cmake` already
copies it this way:

```
MyApp.app/Contents/Resources/duilib/resources/
  themes/default/public/
  themes/default/<theme dir name>/
  themes/default/global.xml
  themes/color_light/global.xml
  themes/color_dark/global.xml
  lang/
  fonts/
```

Ordinary examples built as `.app` use the same standard layout (see
[build/docs/macos-app-bundle.en.md](../build/docs/macos-app-bundle.en.md)). Non-bundle macOS
programs (or `false`) use `resources/` next to the executable.

#### 5. Final layout (all required)

```
MyApp.app/Contents/
  MacOS/MyApp
  Frameworks/Chromium Embedded Framework.framework/   # libcef + Resources (icudtl.dat, *.pak)
  Frameworks/libSDL3*.dylib                           # SDL3 dylib (libSDL3 -> libSDL3.<abi>)
  Frameworks/MyApp Helper.app/
  Frameworks/MyApp Helper (GPU).app/
  Frameworks/MyApp Helper (Renderer).app/
  Frameworks/MyApp Helper (Plugin).app/
  Resources/duilib/resources/                         # theme, language and font resources
```

Do not split the framework or move it into `Contents/MacOS/` at runtime; the
`@rpath` and framework location are guaranteed by `COPY_MAC_FRAMEWORK`, and any
manual move requires re-signing.

#### 6. Signing, notarization and verification

1. Sign from the inside out with the hardened runtime: Helpers → framework
   (including nested binaries) → main app. Add
   `com.apple.security.cs.allow-jit`,
   `com.apple.security.cs.disable-library-validation` and similar entitlements
   when JIT or third-party frameworks are involved (see "Signing and
   notarization / macOS").
2. Gatekeeper refuses to launch an unsigned or incompletely signed `.app`; for
   local testing use `codesign --deep --force --sign - MyApp.app`.
3. Pre-release checks:

   ```
   codesign --verify --deep --strict --verbose=2 MyApp.app
   codesign -dv --verbose=4 MyApp.app          # signature, entitlements, runtime
   spctl -a -vv MyApp.app                      # Gatekeeper (after notarization)
   otool -L "MyApp.app/Contents/MacOS/MyApp"   # no absolute-path leftovers
   otool -L "MyApp.app/Contents/MacOS/MyApp" | grep SDL3   # expect @rpath/libSDL3*.dylib
   otool -l "MyApp.app/Contents/MacOS/MyApp" | grep -A2 LC_RPATH
                                               # expect @executable_path/../Frameworks
   otool -D "MyApp.app/Contents/Frameworks/libSDL3.0.dylib"
                                               # expect @rpath/libSDL3.0.dylib (not absolute)
   DYLD_PRINT_LIBRARIES=1 "MyApp.app/Contents/MacOS/MyApp"
                                               # loaded path should be Contents/Frameworks
   ```

   Like the CEF framework, the `libSDL3*.dylib` copied into the bundle is a
   nested binary: when distributing, sign each dylib
   (`codesign --force --sign <identity> .../libSDL3*.dylib`) and then sign the
   Helpers, the framework and the main app from the inside out.

#### 7. Troubleshooting

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| Exits immediately, no window | Missing Helpers or names not matching the app | Check `Contents/Frameworks/* Helper*.app`; `CFBundleExecutable` must be `"<App> Helper"` |
| Blank page / page never loads | Framework missing or moved | Use `COPY_MAC_FRAMEWORK`; keep it in `Contents/Frameworks/` |
| `Library not loaded: @rpath/libSDL3*.dylib` | SDL3 dylib missing from `Contents/Frameworks`, or rpath still points at the build machine | Rebuild (the script copies it and sets the rpath); check with `otool -L`/`otool -l`, and re-sign if needed |
| `libcef.dylib` fails to load | Main process links libcef directly, or bundle ids mismatch | Use `CefScopedLibraryLoader::LoadInMain()`; share a bundle-id prefix between framework and Helpers |
| Empty window or crash in `CefInitialize` | Sandbox not initialized / incomplete helper args | Keep the sandbox init from `process_helper_mac.cc`, or switch consistently to `USE_SANDBOX=OFF` |
| Theme or fonts not found | Resources not under `Contents/Resources/duilib/resources/` | Check `DUILIB_THEME_DIR_NAME` and the copy destination |
| "Cannot be opened because the developer cannot be verified" | Unsigned / not notarized | Sign and notarize per section 6, or ad-hoc sign for local tests |
| Crash on Apple Silicon | CEF distribution does not match the target architecture | Use an arm64 distribution (or an x64 one with Rosetta throughout) |

## WebView2 runtime

WebView2 is Windows-only. The loader mode is chosen when **duilib is compiled**,
not by which library a downstream project links:

- CMake builds (`build.py` default flow and MinGW packages) define
  `DUILIB_USE_WEBVIEW2_LOADER_DLL`: at runtime `WebView2Loader.dll` is loaded
  with `LoadLibraryW` from the executable directory, so the DLL must be shipped
  next to the executable. The package provides `bin/WebView2Loader.dll`, and
  the integration layers (`nim_duilib.targets` and
  `nim_duilib_copy_runtime(...)`) copy it to the output directory; static and
  DLL modes (`DUILIB_DLL=ON`) of the CMake build behave the same;
- Native Visual Studio solution builds (`msvc/PropertySheets/WebView2Settings.props`)
  link `WebView2LoaderStatic.lib`: the static loader is built into
  `duilib` / `duilib.dll`, so `WebView2Loader.dll` is not needed at runtime.
  Static libraries and DLLs (`duilib_dll.flag` / `EnableDuilibDll=1`) behave the
  same; the loader mode is independent of whether duilib itself is a static
  library or a DLL.

| Build system | duilib form | WebView2 loader | `WebView2Loader.dll` needed at runtime |
| :--- | :--- | :--- | :--- |
| Native Visual Studio solution (`EnableDuilibDll=0`) | Static library `duilib.lib` | Static loader | No |
| Native Visual Studio solution (`EnableDuilibDll=1` / `duilib_dll.flag`) | DLL `duilib.dll` | Static loader | No |
| CMake (`DUILIB_DLL=OFF`) | Static library | Dynamic loader | Yes, next to the executable |
| CMake (`DUILIB_DLL=ON`) | DLL | Dynamic loader | Yes, next to the executable |
| MinGW build | Static library or DLL | Dynamic loader | Yes, next to the executable |

> Note: a Visual Studio project generated by CMake (e.g.
> `cmake -G "Visual Studio 17 2022"`) is still a CMake build and uses the dynamic
> loader. A native VS project can also switch to the dynamic loader by defining
> `DUILIB_USE_WEBVIEW2_LOADER_DLL=1` manually, but the current
> `msvc/PropertySheets` provide no such switch and do not copy
> `WebView2Loader.dll` automatically.

MSVC packages ship `lib/WebView2LoaderStatic.lib`, `lib/WebView2Loader.dll.lib`
and `bin/WebView2Loader.dll`, which supports both build systems (the CMake-built
duilib uses the dynamic loader and does not reference the static loader, but
shipping the library is harmless); MinGW packages ship only
`lib/WebView2Loader.dll.lib` and `bin/WebView2Loader.dll`
(`WebView2LoaderStatic.lib` is an MSVC static library that MinGW cannot link).
The **loader is not the browser engine**: WebView2 depends on the Microsoft Edge
WebView2 Evergreen Runtime installed on the system (Windows 10/11 machines with
Microsoft Edge usually already have it).

- For offline or pinned deployments use the WebView2 Fixed Version Runtime and
  point `WebView2Manager::Initialize(..., browserExecutableFolder)` at its
  directory.

Troubleshooting:

- Blank control or failed initialization with `0x80070002`: the Evergreen
  Runtime is not installed; install it from
  <https://developer.microsoft.com/microsoft-edge/webview2/>;
- "WebView2Loader.dll not found": duilib was built with the dynamic loader
  (CMake/MinGW) but `bin/WebView2Loader.dll` was not copied next to the
  executable; use the integration layers or copy it manually;
- Failure with `0x8007000B`: the loader does not match the process architecture;
  use a package built for the same architecture.

The runtime section of `MANIFEST.txt` states the same dependency.

## Versioning

The single source of truth for the version is the four numeric macros in
`duilib/duilib_version.h`: `DUILIB_VER_MAJOR`, `DUILIB_VER_MINOR`,
`DUILIB_VER_PATCH` and `DUILIB_VER_BUILD`, for example `1.0.2026.1210`.

`pack.py` parses that header line by line and uses the result for the package
name, the in-package `VERSION` and `MANIFEST.txt`. It matches only those four
macros, ignores comments, `#undef` and unrelated macros, and validates each
segment in the range `0..65535`. A missing or duplicated macro, or an
out-of-range value, makes the script exit with an error instead of producing a
half-finished package.

`DUILIB_VER_BUILD` uses `MMDD` semantics but **must not have a leading zero**:
`0105` is octal in C/RC, and `0108` / `0109` are invalid octal literals. Write
January 5 as `105`, which displays as `1.0.2026.105` consistently everywhere.

`msvc/dllRes/version.h` is only a Windows resource-compile adapter: it includes
that header and adds string/product metadata, and no longer stores version
numbers. CMake builds do not compile the RC script, so they are unaffected.

Git tags are recommended in `v<version>` form so they line up with package
names. The existing tags in this repository (such as `2026-06-08(main)`) use a
legacy date-based format that contains parentheses and therefore cannot be
used directly as a package name or CPack version.

The order for updating these four macros and the CHANGELOG during a release is
in [Release checklist](Release-Checklist.en.md) section 2.

## Execution order at a glance

Work through a release in the order below; the maintainer follows only the
[Release checklist](Release-Checklist.en.md) from start to finish. This table is
only for locating which section a step lives in and does not repeat the commands
in it. The automation lives in `build/release.py`: `check/package/finalize` only pre-check,
package and verify; `flow --yes` also creates and pushes the tag, syncs package-manager
recipes and commits the recipe changes (it does not automatically commit source changes
such as version or CHANGELOG edits).

| Order | Step | Where (release checklist) |
| :--- | :--- | :--- |
| 1 | Preparation: target platforms, dependency artifacts, library directories, license compliance (`develop`) | [§1](Release-Checklist.en.md) |
| 2 | Update the version and the changelogs (`develop`) | [§2](Release-Checklist.en.md) |
| 3 | Merge into main | [§3](Release-Checklist.en.md) |
| 4 | Pre-flight check (`release.py check`, on `main`) | [§4](Release-Checklist.en.md) |
| 5 | Build (on `main`) | [§5](Release-Checklist.en.md) |
| 6 | Package (on `main`) | [§6](Release-Checklist.en.md) |
| 7 | Artifact verification (`release.py finalize`) | [§7](Release-Checklist.en.md) |
| 8 | Tag (on `main`) | [§8](Release-Checklist.en.md) |
| 9 | Sync the package-manager recipes (after tagging) | [§9](Release-Checklist.en.md) |
| 10 | Upload and publish (GitHub web page) | [§10](Release-Checklist.en.md) |
| 11 | Archive and clean up | [§11](Release-Checklist.en.md) |

The GitHub web side (Release composition, asset and notes rules, click order) is
in the [Publishing guide](Release-Publishing.en.md).

## Signing and notarization

Currently **not automated**. The following describes the manual procedure.

### Windows

Only executables and DLLs can be signed; static libraries (`.lib`) do not need
it. Static-library SDK packages (only `.lib` files) need no signing. DLL-mode
packages (`--dll`) ship `bin/duilib*.dll` plus runtime DLLs such as `SDL3.dll`,
`turbojpeg.dll` and `WebView2Loader.dll`; sign `bin\*.dll` together when
publishing a DLL package. Example executables can be signed as well:

```
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 ^
    /f <certificate>.pfx /p <password> dist\extracted\bin\*.exe dist\extracted\bin\*.dll
```

Note: static-library example packages contain only executables; for DLL-mode
packages make sure both `bin\*.dll` and the executables are signed with the same
certificate.

### macOS

Sign and notarize the `.app` and `.dylib`:

```
codesign --force --deep --sign "Developer ID Application: <team>" <artifact>
xcrun notarytool submit <artifact>.zip --keychain-profile <profile> --wait
xcrun stapler staple <artifact>.zip
```

### Linux / FreeBSD

Signing is usually unnecessary. If GPG signing is wanted:

```
gpg --detach-sign --armor dist/<version>/nim_duilib-<version>-<system>-<arch>[-feature].tgz
```

Verify after publishing with `gpg --verify`.

## Platform differences

| Platform | Default format | Status |
| :--- | :--- | :--- |
| Windows | `zip` | Verified |
| Linux | `tgz` | Verified (x64 Debug/Release; default SDK, `--with-cef`, `--with-examples`; including example startup) |
| macOS | `tgz` | Verified (x64 Debug/Release; default SDK, `--with-cef`, `--with-examples`; including example startup) |
| FreeBSD | `tgz` | Verified (x64 Debug/Release; default SDK, `--with-examples`; including example startup; no CEF) |

The script itself is cross-platform (standard library only, no external
dependencies) and a single implementation serves all four platforms.
Windows `.lib` and Unix `.a` files are both collected by the directory
whitelist; the Unix `lib` prefix is normalized automatically (e.g.
`libduilib-zlib.a` → `duilib-zlib`). The Windows (all toolchain combinations)
artifacts and the Linux, macOS and FreeBSD (x64, Debug/Release) artifacts have
all been verified, including post-unpack example startup runs. CEF is not
supported on FreeBSD and `--with-cef` fails fast (expected).

## Related documentation

* [Release checklist](Release-Checklist.en.md)
* [Publishing guide](Release-Publishing.en.md)
* [SDK Guide: Installation, Upgrade, Migration and FAQ](Release-Deployment.en.md)
* [Build reference](../build/docs/build-reference.en.md)
* [Artifact layout](../build/docs/artifact-layout.en.md)
* [Quick Start](Getting-Started.en.md)
* [Example Programs](Examples.en.md)
* [CEF Control](CEF.en.md)
