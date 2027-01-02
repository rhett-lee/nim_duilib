English | [简体中文](README.md)

> Last synced: 2026-09-29

# nim_duilib MSVC Property Configuration Guide

This document details the purpose and usage of the VS property configuration files (*.props) and script files (*.bat) in the `nim_duilib\msvc\PropertySheets` directory, for reference by maintainers.

## Directory File Overview

```
PropertySheets/
├── CommonSettings.props           # Base configuration (required)
├── DuilibSettings.props          # duilib library's own configuration
├── BinCommonSettings.props       # Executable program public configuration
├── BinCommonSettingsCEF.props     # Executable program configuration with CEF support
├── BinCommonSettingsWebView2.props # Executable program configuration with WebView2 support
├── BinOutSettings.props          # Output directory configuration
├── BinManifestSettings.props     # Manifest configuration
├── SDLSettings.props             # SDL3 support configuration
├── SkiaSettings.props            # Skia graphics library configuration (required)
├── JpegTurboSettings.props        # libjpeg-turbo configuration
├── LibPagSettings.props          # libpag configuration
├── CEFSettings.props             # libCEF configuration
├── WebView2Settings.props         # WebView2 configuration
├── DuilibUseDynamicRuntime.bat    # Switch to dynamic runtime mode
└── DuilibUseStaticRuntime.bat     # Switch to static runtime mode
```

## Property Configuration Files Explained

### 1. CommonSettings.props (base configuration)

**Function:** Base configuration shared by all projects, including basic compiler and linker settings.

**Main content:**

- **Platform toolset selection:** Automatically select the corresponding toolset based on the VS version
  - VS2026 (18.0) → v145
  - VS2022 (17.0) → v143
  - VS2019 (16.0) → v142
  - VS2017 (15.0) → v141

- **SDK version configuration:** Windows 10.0 target platform

- **C++ standard configuration:**
  - VS2022/VS2026: Use C++20 standard
  - VS2019/VS2017: Use C++17 standard

- **Runtime library configuration:** Automatically switch between MT/MTd or MD/MDd mode by detecting the `duilib_dll.flag` file.
  Each project records `duilib_crt_mode.txt` in `IntDir` (content: `<PlatformToolset>/<mode>`);
  after a runtime-mode change or a Visual Studio version switch (e.g. v143 ↔ v145), the next
  build deletes stale `.obj/.pch` files (including the CEF wrapper), so there is no
  need to clean `build_temp/` manually

- **Base library list** (after CM-5 the names are unified; Debug no longer adds `_d`,
  the configuration is distinguished by the output directory):
  ```xml
  duilib.lib              # Main library
  duilib-zlib.lib         # Compression library
  duilib-cximage.lib      # Image processing library
  duilib-png.lib          # PNG image library
  duilib-webp.lib         # WebP image library
  ```

**Important variables:**
- `EnableDuilibDll`: Whether to use DLL mode (1=DLL, 0=static library)
- `DuilibSystemLibs`: System dependency library list
- `DuilibThirdLibs`: Third-party dependency library list
- `DuilibMainLib`: duilib main library name

---

### 2. DuilibSettings.props (duilib library's own configuration)

**Function:** Property configuration specifically for building the duilib library itself.

**Import relationships:**
```
DuilibSettings.props
├── CommonSettings.props
├── SkiaSettings.props
├── SDLSettings.props
├── CEFSettings.props
├── WebView2Settings.props
├── JpegTurboSettings.props
└── LibPagSettings.props
```

**Main features:**

- **Project type switching:** Decide whether to build as DLL or static library based on the `EnableDuilibDll` variable
  ```xml
  <ConfigurationType>DynamicLibrary</ConfigurationType>  <!-- DLL mode -->
  <ConfigurationType>StaticLibrary</ConfigurationType>   <!-- Static library mode -->
  ```

- **Output configuration:** In DLL mode output to `bin\`; in static library mode output to
  `lib\<platform arch>\$(Configuration)\` (where `DuilibLibPlatform` maps `Win32` to `x86`)

- **Feature module macro definitions:**
  - `DUILIB_SDL`: SDL support switch
  - `DUILIB_WEBVIEW2`: WebView2 support switch
  - `DUILIB_CEF`: CEF support switch
  - `DUILIB_JPEG_TURBO`: libjpeg-turbo support switch
  - `DUILIB_LIB_PAG`: libpag support switch

---

### 3. BinCommonSettings.props (executable program public configuration)

**Function:** Common configuration for all executable programs (exe).

**Import relationships:**
```
BinCommonSettings.props
├── CommonSettings.props
├── BinManifestSettings.props
├── BinOutSettings.props
├── SDLSettings.props
├── SkiaSettings.props
├── JpegTurboSettings.props
└── LibPagSettings.props
```

**Main features:**

- **Include directory configuration:**
  ```xml
  $(SolutionDir)\..;$(ProjectDir)
  ```

- **Library file path configuration:** Select different library paths based on whether DLL mode is enabled

- **Preprocessor definitions:**
  - `DUILIB_SDL`
  - `DUILIB_JPEG_TURBO`
  - `DUILIB_LIB_PAG`

---

### 4. BinCommonSettingsCEF.props (CEF executable program configuration)

**Function:** Configuration for executable programs that need libCEF support.

**Import relationships:**
```
BinCommonSettingsCEF.props
└── BinCommonSettings.props (contains the complete public configuration)
    └── CEFSettings.props
```

**Special configuration:**
- **Delay-load DLL:** `libcef.dll` uses the delay-load mechanism
- **Preprocessor definition:** `DUILIB_CEF=$(LibCefEnabled)`

---

### 5. BinCommonSettingsWebView2.props (WebView2 executable program configuration)

**Function:** Configuration for executable programs that need WebView2 support.

**Import relationships:**
```
BinCommonSettingsWebView2.props
└── BinCommonSettings.props (contains the complete public configuration)
    └── WebView2Settings.props
```

**Special configuration:**
- **Preprocessor definition:** `DUILIB_WEBVIEW2=$(WebView2Enabled)`

---

### 6. BinOutSettings.props (output directory configuration)

**Function:** Unified management of the output directory and intermediate directory of executable programs.

**Configuration rules:**

| Config/Platform | Output directory | Intermediate directory | Target name |
|-----------|----------|----------|----------|
| Release x64 | `..\bin\` | `build_temp\x64\$(ProjectName)\Release\` | `$(ProjectName)` |
| Debug x64 | `..\bin\` | `build_temp\x64\$(ProjectName)\Debug\` | `$(ProjectName)_d` |
| Release Win32 | `..\bin\` | `build_temp\x86\$(ProjectName)\Release\` | `$(ProjectName)32` |
| Debug Win32 | `..\bin\` | `build_temp\x86\$(ProjectName)\Debug\` | `$(ProjectName)32_d` |
| Release ARM64 | `..\bin\` | `build_temp\ARM64\$(ProjectName)\Release\` | `$(ProjectName)` |
| Debug ARM64 | `..\bin\` | `build_temp\ARM64\$(ProjectName)\Debug\` | `$(ProjectName)_d` |

> ARM64 shares the same `bin\` output directory and target names as x64. Copy the
> artifacts if you need to keep the two architectures side by side, or use the
> `out/arm64/...` directories produced by `build/build.py --arch arm64`.

---

### 7. SDLSettings.props (SDL3 support configuration)

**Function:** Configure support options for the SDL3 graphics/input library.

**Configuration items:**
- `SDLEnabled`: SDL support switch (0=disabled, 1=enabled)
- `SDL3RootDir`: SDL3 installation root directory (`$(SolutionDir)\..\..\SDL3`)
- `SDLVariant`: variant directory selected by `$(Configuration)|$(Platform)`
  (`msvc.x64.debug`/`msvc.x64.release` and so on; `.mdd`/`.md` is appended when
  `duilib_dll.flag` exists); it stays empty and falls back to the root directory
  when the variant directory does not exist
- `SDLIncludeDir`: `$(SDL3RootDir)\$(SDLVariant)\include` (`$(SDL3RootDir)\include`
  when there is no variant)
- `SDLLibDir`: `$(SDL3RootDir)\$(SDLVariant)\lib` (`$(SDL3RootDir)\lib` when there
  is no variant)
- `SDLLibs`: SDL dependency library list
  (`SDL3-static.lib;Version.lib;Winmm.lib;Imm32.lib;Setupapi.lib`; DLL mode switches
  to the `SDL3.lib` import library)
- `SDLRuntimeDir` / `SDLCopyRuntime`: in DLL mode, copy that prefix's `bin\SDL3.dll`
  into `$(SolutionDir)\..\bin` after building `duilib` (a warning is emitted when
  missing; static mode does not copy it)

**Note:** SDL3 does not set `DEBUG_POSTFIX`, so the Debug and Release static
libraries share the same file name, and the `RuntimeLibrary` of `MT/MTd/MD/MDd`
is mutually exclusive (mixing them fails with LNK2038). Each configuration and
runtime is therefore installed into `<SDLSettings root>/<variant>` by
`build.py deps` (rules in `cmake/duilib_sdl_variants.cmake`, identical to the
CMake side).

**Non-DLL (static) mode checklist:**

- Keep `msvc/PropertySheets/duilib_dll.flag` absent; its presence switches to DLL
  mode (shared `SDL3.lib` and /MD). Delete the file to return to static mode.
- `SDLEnabled=1` applies to both `duilib` and the examples: examples import this
  property sheet through `BinCommonSettings.props`, and projects that include
  `SDL3/SDL.h` directly (such as `ChildWindow`) use `$(SDLIncludeDir)` instead
  of a hard-coded SDL path.
- Static mode uses `/MT` and links `SDL3-static.lib`; `SDL3.dll` is neither
  copied nor needed at runtime.
- `deps --sdl` installs one configuration at a time, so install the matching
  variant (`msvc.x64.debug` / `msvc.x64.release`) before switching
  Debug/Release.

**Preparation before enabling (solutions do not install dependencies):**

```bash
# Static mode: install the Release / Debug variants you need
python build/build.py deps --sdl --config Release
python build/build.py deps --sdl --config Debug

# DLL mode: install the /MD shared SDL3 variant and ensure duilib_dll.flag exists
python build/build.py deps --sdl --dll --config Release
python build/build.py build --dll --config Release
```

After setting `SDLEnabled` to 1, a missing variant now fails in `SDLValidate`
before compilation, printing the expected path
(`$(SDL3RootDir)\<variant>\include\SDL3\SDL.h`, etc.) and the command to run,
instead of a hard-to-diagnose `C1083` or `LNK1104`.

**Macro definition:** `DUILIB_SDL=$(SDLEnabled)`

---

### 8. SkiaSettings.props (Skia graphics library configuration)

**Function:** Configure support options for the Skia vector graphics rendering engine.

**Configuration items:**
- `SkiaPreprocessorDefinitions`: Skia preprocessor definitions (`SK_GANESH;SK_GL;SK_RELEASE`)
- `SkiaIncludeDir`: Skia include directory (`$(SolutionDir)\..\..\skia`)
- `SkiaLibDir`: Skia lib directory (release/debug selected based on platform and configuration)
- `SkiaLibs`: Skia dependency library list (`skia.lib;svg.lib;skshaper.lib;skottie.lib;sksg.lib;jsonreader.lib`)

**Note:** Skia is a required component; all configurations depend on Skia.

---

### 9. JpegTurboSettings.props (libjpeg-turbo configuration)

**Function:** Configure support options for the libjpeg-turbo JPEG image codec library.

**Configuration items:**
- `JpegTurboEnabled`: libjpeg-turbo support switch (0=disabled, 1=enabled)
- `JpegTurboIncludeDir`: libjpeg-turbo include directory
- `JpegTurboLibDir`: libjpeg-turbo lib directory
- `JpegTurboLibs`: Dependency library list; static mode uses
  `turbojpeg-static.lib` (/MT), DLL mode automatically switches to the
  `turbojpeg.lib` import library to avoid LNK4098

**DLL mode runtime:** after building, `turbojpeg.dll` is copied to the shared
`bin/` directory by the `JpegTurboCopyRuntime` target; `pack.py` ships that DLL
instead of the static library in DLL packages.

**Macro definition:** `DUILIB_JPEG_TURBO=$(JpegTurboEnabled)`

---

### 10. LibPagSettings.props (libpag configuration)

**Function:** Configure support options for the libpag animated image codec library.

**Configuration items:**
- `LibPagEnabled`: libpag support switch (0=disabled, 1=enabled)
- `LibPagIncludeDir`: libpag include directory
- `LibPagLibDir`: libpag lib directory
- `LibPagLibs`: Dependency library list (`libpag.lib`)

**Macro definition:** `DUILIB_LIB_PAG=$(LibPagEnabled)`

---

### 11. CEFSettings.props (libCEF configuration)

**Function:** Configure support options for the libCEF (Chromium Embedded Framework).

**Configuration items:**
- `LibCefEnabled`: libCEF support switch (0=disabled, 1=enabled)
- `LibCefVersion109`: Version selection (0=latest, 1=109)
  - Version 109: Supports Win7 and above
  - Latest version: Supports Win10 and above only
- `LibCefSrcDir`: libCEF source subdirectory
- `LibCefDllWrapperName`: CEF wrapper library name
- `LibCefDllName`: CEF DLL name (`libcef.dll`)
- `LibCefIncludeDir`: libCEF include directory
- `LibCefLibDir`: libCEF lib directory
- `LibCefLibs`: Dependency library list

**Macro definition:** `DUILIB_CEF=$(LibCefEnabled)`

---

### 12. WebView2Settings.props (WebView2 configuration)

**Function:** Configure support options for the Microsoft WebView2 control.

**Configuration items:**
- `WebView2Enabled`: WebView2 support switch (0=disabled, 1=enabled)
- `WebView2LibDir`: WebView2 lib directory
- `WebView2Libs`: Dependency library list (`WebView2LoaderStatic.lib`)

**Macro definition:** `DUILIB_WEBVIEW2=$(WebView2Enabled)`

---

## Script File Description

### 1. DuilibUseDynamicRuntime.bat (switch to dynamic runtime mode)

**Function:** Switch the duilib project to dynamic runtime mode (MD/MDd).

**Operation steps:**
1. Create the `duilib_dll.flag` file
2. Prompt the user to close and reopen the VS project

**Scope of effect:**
- The `EnableDuilibDll` variable in `CommonSettings.props` becomes 1
- All projects are compiled with `/MD` (Release) or `/MDd` (Debug)
- duilib itself is compiled as a DLL

---

### 2. DuilibUseStaticRuntime.bat (switch to static runtime mode)

**Function:** Switch the duilib project to static runtime mode (MT/MTd).

**Operation steps:**
1. Delete the `duilib_dll.flag` file
2. Prompt the user to close and reopen the VS project

**Scope of effect:**
- The `EnableDuilibDll` variable in `CommonSettings.props` becomes 0
- All projects are compiled with `/MT` (Release) or `/MTd` (Debug)
- duilib itself is compiled as a static library

---

## Usage Guide

### How to reference property configuration in a project

#### Building the duilib library itself
```xml
<Import Project="$(SolutionDir)\..\msvc\PropertySheets\DuilibSettings.props" />
```

#### Building executable programs (basic version)
```xml
<Import Project="$(SolutionDir)\..\msvc\PropertySheets\BinCommonSettings.props" />
```

#### Building executable programs (with CEF support)
```xml
<Import Project="$(SolutionDir)\..\msvc\PropertySheets\BinCommonSettingsCEF.props" />
```

#### Building executable programs (with WebView2 support)
```xml
<Import Project="$(SolutionDir)\..\msvc\PropertySheets\BinCommonSettingsWebView2.props" />
```

---

### How to switch static/dynamic runtime

1. **Switch to dynamic runtime mode:**
   ```batch
   cd nim_duilib\msvc\PropertySheets
   DuilibUseDynamicRuntime.bat
   ```

2. **Switch to static runtime mode:**
   ```batch
   cd nim_duilib\msvc\PropertySheets
   DuilibUseStaticRuntime.bat
   ```

3. **Reload the project:**
   - Close Visual Studio
   - Reopen the solution file (*.sln)
   - Wait for the properties to finish reloading

4. **Mode or Visual Studio version switches rebuild automatically:**
   - `CommonSettings.props` writes `duilib_crt_mode.txt` into each project's
     `IntDir`, recording `<PlatformToolset>/<static|dll>`;
   - if the toolset or mode differs on the next build, that project's `.obj`/`.pch`
     files are deleted, including `libcef_dll_wrapper`; no manual `build_temp/`
     cleanup is needed;
   - when the command-line build (`build.py`) detects a compiler switch it also
     removes stale outputs from `lib/`, `build/build_temp` and `bin/` (runtime
     assets in `bin/` are kept);
   - the solution's project dependencies already build the wrapper before
     duilib.

---

### How to enable/disable optional features

Edit the corresponding configuration file and modify the switch variable:

| Feature module | Configuration file | Variable name | Optional values |
|----------|----------|--------|--------|
| SDL support | SDLSettings.props | `SDLEnabled` | 0 (disabled), 1 (enabled) |
| libjpeg-turbo | JpegTurboSettings.props | `JpegTurboEnabled` | 0 (disabled), 1 (enabled) |
| libpag | LibPagSettings.props | `LibPagEnabled` | 0 (disabled), 1 (enabled) |
| libCEF | CEFSettings.props | `LibCefEnabled` | 0 (disabled), 1 (enabled) |
| libCEF version | CEFSettings.props | `LibCefVersion109` | 0 (latest), 1 (109) |
| WebView2 | WebView2Settings.props | `WebView2Enabled` | 0 (disabled), 1 (enabled) |

---

## Configuration Dependency Graph

```
┌─────────────────────────────────────────────────────────────┐
│                    DuilibSettings.props                      │
│                   (duilib library's own config)               │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐   │
│  │   Common     │    │    Skia      │    │     SDL      │   │
│  │  Settings    │◄───│  Settings    │    │  Settings    │   │
│  └──────┬───────┘    └──────────────┘    └──────────────┘   │
│         │                     │                              │
│         │              ┌──────┴───────┐                     │
│         │              │  JpegTurbo   │                     │
│         │              │  Settings    │                     │
│         │              └──────────────┘                     │
│         │                                                   │
│         │              ┌──────────────┐                     │
│         │              │    LibPag    │                     │
│         │              │  Settings    │                     │
│         │              └──────────────┘                     │
│         │                                                   │
│         │              ┌──────────────┐                     │
│         │              │     CEF      │                     │
│         │              │  Settings    │                     │
│         │              └──────────────┘                     │
│         │                                                   │
│         │              ┌──────────────┐                     │
│         │              │   WebView2   │                     │
│         │              │  Settings    │                     │
│         │              └──────────────┘                     │
└─────────┼───────────────────────────────────────────────────┘
          │
          ▼
┌─────────────────────────────────────────────────────────────┐
│                  BinCommonSettings.props                     │
│                 (executable program public config)           │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐   │
│  │   Common     │    │    BinOut    │    │   BinMani-   │   │
│  │  Settings    │    │  Settings    │    │   fest       │   │
│  └──────────────┘    └──────────────┘    └──────────────┘   │
│                                                              │
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐   │
│  │     SDL      │    │    Skia      │    │  JpegTurbo   │   │
│  │  Settings    │    │  Settings    │    │  Settings    │   │
│  └──────────────┘    └──────────────┘    └──────────────┘   │
│                                                              │
│  ┌──────────────┐                                           │
│  │    LibPag    │                                           │
│  │  Settings    │                                           │
│  └──────────────┘                                           │
└─────────────────────────────────────────────────────────────┘
          │
          ▼
┌─────────────────────────┐    ┌─────────────────────────────┐
│BinCommonSettingsCEF.props│    │BinCommonSettingsWebView2.props│
│ (CEF program)            │    │ (WebView2 program)              │
├─────────────────────────┤    ├─────────────────────────────┤
│ BinCommonSettings.props  │    │  BinCommonSettings.props    │
│ └─ CEFSettings.props      │    │  └─ WebView2Settings.props   │
└─────────────────────────┘    └─────────────────────────────┘
```

---

## Maintenance Notes

### 1. Configuration files must be reloaded after modification

After modifying any `.props` file, you must **close Visual Studio and reopen the solution**, otherwise the changes may not take effect.

### 2. Runtime library mode switching

- After switching the static/dynamic runtime mode, **the entire solution must be rebuilt**
- It is recommended to clean all intermediate files (build_temp directory) and output files (bin, lib directories) before rebuilding

### 3. Adding a new dependency library

If you need to add a new third-party library dependency, it is recommended to:

1. Create a standalone `XXXSettings.props` configuration file in the `PropertySheets` directory
2. Add `Import` statements in `DuilibSettings.props` and `BinCommonSettings.props`
3. Configure the corresponding Include directory, Lib directory, library file list, and other variables
4. Add the corresponding macro definitions to control the switches

### 4. Path variable conventions

- `$(SolutionDir)`: Points to the directory where the `.sln` file is located
- `$(ProjectDir)`: Points to the current project directory
- All third-party library paths should use relative paths, following the form `$(SolutionDir)\..\`

### 5. Debug/Release configuration differences

- Static library names no longer carry `_d`; the configuration is distinguished only by the
  output directory: `lib\<x64|x86|arm64>\Debug\` vs `lib\<x64|x86|arm64>\Release\`
- In Debug mode, executable target names still get a `_d` suffix (executables only, not libraries)
- In Debug mode, the `libcmt.lib` default library is disabled
- Skia uses different directories for Debug/Release (`llvm.<arch>.debug` / `llvm.<arch>.release`);
  SDL and libjpeg-turbo each have a single library path regardless of configuration

### 6. Windows ARM64 platform

All solutions (`build/duilib.sln`, `build/duilib_no_cef.sln`, `build/examples.sln`,
`build/examples_no_cef.sln`) and the projects they reference contain `Debug|ARM64` and
`Release|ARM64` configurations. Select `ARM64` in the Visual Studio configuration manager,
or build from the command line:

```bat
msbuild build\duilib.sln /p:Configuration=Release /p:Platform=ARM64 /m
msbuild build\examples.sln /p:Configuration=Release /p:Platform=ARM64 /m:2
```

Notes:

- `DuilibLibPlatform` maps the VS platform `ARM64` to `arm64`, so libraries land in the same
  directory as the CMake build (`lib/arm64/...`, `out/arm64/...`); the manifest comes from
  `msvc/manifest/duilib.arm64.manifest`.
- Prebuilt arm64 dependencies: Skia (`skia/out/llvm.arm64.release|debug`),
  CEF (`libcef_win{,_109}/lib/arm64`), WebView2 (`build/native/arm64`),
  libjpeg-turbo (`libjpeg-turbo6-win-vc-arm64`).
- The in-repo SDL3 and libpag packages only ship x64/x86 libraries, so
  `SDLSettings.props` / `LibPagSettings.props` force `SDLEnabled=0` / `LibPagEnabled=0`
  on ARM64. libpag on ARM64 is untested and not followed up (no longer tracked).
  Build the arm64 dependencies with `build/build.py` first if you need SDL3.
- ARM64 has no WGL: `duilib\RenderSkia\SkGLWindowContext_Windows.cpp` is excluded from the
  build for `Debug|ARM64` and `Release|ARM64` through `ExcludedFromBuild`.
- `libwebp.vcxproj` lists the NEON sources (`src\dsp\*_neon.c`); on non-NEON platforms they
  compile to `WEBP_DSP_INIT_STUB` stubs, so they can be listed unconditionally.
- Building all 23 examples with `/m` plus an LTCG static library can trigger
  `C1060: not enough space for compiler heap`; use `/m:2` for the examples solution
  (or lower "maximum number of parallel project builds" in Visual Studio).
- Verified: all four solutions build for both `Release|ARM64` and `Debug|ARM64`
  (23 examples with CEF, 19 examples for the `_no_cef` variants); executables are PE
  `AA64` with an `ARM64` embedded manifest.

---

## Version Compatibility

| VS version | Toolset | C++ standard | Support status |
|---------|--------|----------|----------|
| VS2026 | v145 | C++20 | Main branch supported |
| VS2022 | v143 | C++20 | Main branch supported |
| VS2019 | v142 | C++17 | develop-cpp17 branch supported |
| VS2017 | v141 | C++17 | develop-cpp17 branch supported |

---

## Common Issues / Troubleshooting

### Q: Modified the .props file but the configuration did not take effect
**A:** You must close VS and reopen the solution so that MSBuild reloads the property files.

### Q: Build reports that xxx.lib cannot be found
**A:** Check whether the path configuration in the corresponding `XXXSettings.props` file is correct, and ensure the library file exists in the specified directory.

### Q: Want to enable an optional feature but don't know how
**A:** Edit the corresponding `XXXSettings.props` file and set the switch variable to 1.

### Q: Build fails after switching between different VS versions
**A:** Make sure to use the corresponding branch (main branch or develop-cpp17 branch); different branches support different VS versions.
