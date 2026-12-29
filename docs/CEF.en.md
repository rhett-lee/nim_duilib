English | [简体中文](CEF.md)

> Last synced: 2026-11-30

# CEF Control (CefControl) Usage Guide

This guide is for developers who need to embed Chromium-based web pages in a nim_duilib application. It covers runtime preparation, initialization, UI integration, events and JavaScript interop, build configuration, and troubleshooting.

> To get the examples running quickly, see [0. Quick Start](#0-quick-start). For manual VC project configuration, see [1.5 Manual CEF Runtime Setup](#15-manual-cef-runtime-setup-optional).

---

## 0. Quick Start

### 0.1 Choose a Rendering Mode

The first parameter of `CefManager::Initialize` selects the global rendering mode. It cannot be changed after initialization.

| Mode | Initialize parameter | Implementation | Typical use | Notes |
| :--- | :--- | :--- | :--- | :--- |
| Window mode | `bEnableOffScreenRendering = false` | `CefControlNative` | Simple single-page embedding, performance-oriented | CEF uses a native child window and does not support layered windows: no `WS_EX_LAYERED` on Windows, and no self-drawn-shadow `depth=32` transparent window on Linux/X11 |
| Off-screen rendering | `bEnableOffScreenRendering = true` | `CefControlOffScreen` | Multi-tab browsers, rounded corners/shadows/clipping, complex z-order | Rendering and input are handled by duilib |

Differences between the two modes:

- **Window mode**: CEF draws the page directly into a native child window, which is faster. However, the window must not be layered (no `WS_EX_LAYERED` on Windows; no self-drawn shadow on Linux/X11, otherwise the CEF child window cannot be created and the page stays blank), and the native child window always stays above other duilib controls, so it cannot be occluded.
- **Off-screen rendering**: CEF renders the page into a bitmap and duilib draws it, supporting rounded corners, shadows, transparency, clipping and arbitrary z-order. It fits complex UIs such as multi-tab browsers, with slightly lower performance than window mode.
- **Automatic switch on Wayland**: on Linux + SDL with the Wayland video driver, window mode cannot embed (CEF only embeds X11 windows), so the program automatically switches to off-screen rendering. Query the effective mode with `CefManager::IsEnableOffScreenRendering()`.

Examples:

- [examples/cef](../examples/cef): `IsEnableOffScreenRendering()` selects the mode per platform (window mode on Windows, off-screen rendering elsewhere); a single browser control plus JavaScript interop and DevTools.
- [examples/CefBrowser](../examples/CefBrowser): off-screen rendering; a multi-tab browser.

### 0.2 Minimal Integration Steps

1. Build nim_duilib with CEF support (see [1. Environment and Build](#1-environment-and-build)).
2. Make sure the CEF runtime directory exists: `bin/libcef_win/<arch>/` on Windows, `bin/libcef_linux/` on Linux, or the `.app` bundle on macOS.
3. Call `CefManager::InitEnv()` and `CefManager::Initialize()` in the application entry point.
4. Add `<CefControl name="cef_control" .../>` to the window XML.
5. Find the control during window initialization and call `LoadURL()`.
6. Call `CefManager::ProcessWindowCloseEvent()` before closing a window, and `UnInitialize()` before the application exits.

---

## 1. Environment and Build

### 1.1 Platforms and Versions

| Platform | Support | Recommended CEF version |
| :--- | :--- | :--- |
| Windows x86/x64/arm64 | Supported | CEF 156 by default; requires Windows 10 or later |
| Windows 7 | Supported | CEF 109 is required |
| Linux x64 | Supported | CEF 156 by default |
| macOS x64/arm64 | Supported | CEF 156 by default |
| MinGW / FreeBSD | CEF not supported | CEF is forced off during the build |

A single process must use only one CEF version. Do not mix CEF 109 and 156 runtime files.

### 1.2 Recommended: Let build.py Prepare Dependencies

Run the following commands from the repository root:

```bash
# Prepare Skia / SDL3 / CEF and other dependencies
python3 build/build.py deps

# Build the library and examples (Release by default)
python3 build/build.py

# Windows 7 requires CEF 109
python3 build/build.py --cef-version 109

# Disable CEF when it is not needed
python3 build/build.py --no-cef
```

`build.py` downloads and prepares the CEF runtime according to [third_party_versions.json](../cmake/third_party_versions.json), so manual archive downloads are usually unnecessary. On Windows, if `python3` is not available, use `py -3 build\build.py deps`.

### 1.3 CMake Projects

Enable CEF in your own CMake project:

```cmake
set(DUILIB_ENABLE_CEF ON)
# Needed only when building the examples; not required for normal applications
# set(DUILIB_EXAMPLE_CEF ON)

add_subdirectory(path/to/nim_duilib)
target_link_libraries(MyApp PRIVATE duilib)
```

To use CEF 109:

```cmake
set(DUILIB_ENABLE_CEF ON)
set(DUILIB_CEF_VERSION 109)
```

On Windows, enable delay loading for `libcef.dll` on the executable (the example projects do this automatically):

```cmake
if(DUILIB_ENABLE_CEF)
    target_link_options(MyApp PRIVATE "/DELAYLOAD:libcef.dll")
endif()
```

See [cmake/README.md](../cmake/README.md) for all CMake options.

### 1.4 Visual Studio Solutions

The example projects in this repository use `msvc/PropertySheets/CEFSettings.props` to control CEF:

- `LibCefEnabled`: whether CEF is enabled.
- `LibCefVersion109`: `0` for the latest version, `1` for CEF 109.

Modify [CEFSettings.props](../msvc/PropertySheets/CEFSettings.props) and rebuild. The example projects already configure include paths, library paths, delay loading, and runtime copying, so they can be used as a reference.

### 1.5 Manual CEF Runtime Setup (Optional)

Manual download is needed only for offline builds, custom projects, or when you must pin a specific CEF version. Download the CEF binary package for your platform from [Appendix A](#appendix-a-manual-libcef-download) and extract it.

#### Windows

For the latest version, place the files in:

```text
${NIM_DUILIB_ROOT}\bin\libcef_win\x64
${NIM_DUILIB_ROOT}\bin\libcef_win\Win32
```

For CEF 109, place the files in:

```text
${NIM_DUILIB_ROOT}\bin\libcef_win_109\x64
${NIM_DUILIB_ROOT}\bin\libcef_win_109\Win32
```

Copy the contents of the CEF package's `Release/` and `Resources/` directories into the corresponding directory. Keep the runtime directory complete; do not copy only `libcef.dll`. For x64, the directory should contain at least:

```text
chrome_elf.dll
libcef.dll
chrome_100_percent.pak
chrome_200_percent.pak
icudtl.dat
resources.pak
locales/            (contains language packs such as zh-CN.pak and en-US.pak)
v8_context_snapshot.bin
```

Depending on the CEF version, the package may also contain `d3dcompiler_47.dll`, `vk_swiftshader.dll`, `vulkan-1.dll`, and other dependencies. Keep the package contents as they are.

For a manual VC project configuration:

1. Add `duilib\third_party\libcef\libcef_win` to the include directories (`libcef_win_109` for CEF 109).
2. Add `duilib\third_party\libcef\libcef_win\lib\$(Platform)` to the library directories (the corresponding `_109` directory for CEF 109).
3. Link `libcef.lib` and the `libcef_dll_wrapper` wrapper library provided by duilib. The wrapper library name is the same for Debug and Release; the configuration directory distinguishes them, and the `_d` suffix is no longer used.
4. Add `libcef.dll` to Delay Loaded DLLs.
5. Copy the complete runtime directory next to the executable.

> Prefer reusing `CEFSettings.props` or the CMake configuration to avoid missing the wrapper library, delay loading, or runtime files.

#### Linux

Copy the contents of the CEF package's `Release/` and `Resources/` directories into:

```text
${NIM_DUILIB_ROOT}/bin/libcef_linux/
```

Your project needs:

- Include directory: `duilib/third_party/libcef/libcef_linux`
- Library directory: `bin/libcef_linux`
- Link libraries: `libcef.so`, `cef_dll_wrapper`, `X11`, `dl`

The runtime directory should contain at least `libcef.so`, `chrome-sandbox`, `libvk_swiftshader.so`, `libvulkan.so.1`, `icudtl.dat`, `resources.pak`, `locales/`, and other files. When distributing the application, ship the entire `bin/libcef_linux` directory and make sure the dynamic loader can find it.

#### macOS

On macOS, use the complete CEF binary distribution and extract it to a directory next to `nim_duilib`:

```text
<parent>/cef_binary/
```

You can also specify the location in the following ways (highest priority first):

- CMake option: `-DCEF_ROOT=/path/to/cef_binary`
- Environment variable: `CEF_ROOT`
- Variable: `DUILIB_CEF_ROOT`

CEF examples are built as `.app` bundles on macOS, and CMake copies `Chromium Embedded Framework.framework` into `Contents/Frameworks/`. CEF distributions usually provide the framework only in `Release/`; Debug builds automatically fall back to `Release`, so no manual copying is required.

---

## 2. Initialization and Shutdown

The CEF lifecycle is longer than that of a normal control. Initialize and clean up in the following order.

### 2.1 Initialization Order

1. `CefManager::InitEnv()`: pre-initialize and prepare to load the libcef module.
2. Parse the command line and determine the current process type.
3. Non-browser process: call `Initialize()` and return immediately. Do not create any UI.
4. Browser process:
   - Initialize `GlobalManager` and the resource system.
   - Set the CEF cache directory, language, startup switches, and so on.
   - Call `CefManager::Initialize()`.
   - If `IsMultiThreadedMessageLoop()` is `false`, start `ScheduleCefDoMessageLoopWork()`.
   - Enter the main message loop.

### 2.2 Initialization Code

The following code is based on [TestApplication.cpp](../examples/cef/TestApplication.cpp); main-thread and resource initialization details are omitted:

```cpp
#include "duilib/duilib_cef.h"

int Run(int argc, char** argv)
{
    ui::CefManager* cef = ui::CefManager::GetInstance();

    // 1. Pre-initialize CEF
    cef->InitEnv();

    // 2. Determine the process type
    CefRefPtr<CefCommandLine> cmd = CefCommandLine::CreateCommandLine();
#ifdef DUILIB_BUILD_FOR_WIN
    cmd->InitFromString(::GetCommandLineW());
#else
    cmd->InitFromArgv(argc, argv);
#endif

    if (ui::CefManager::GetProcessType(cmd) != ui::CefManager::BrowserProcess) {
        // Non-browser process: initialize and return immediately
        int32_t exitCode = 1;
        return cef->Initialize(false, _T("my_app"), argc, argv, nullptr, exitCode)
                   ? 0 : exitCode;
    }

    // 3. Browser process: initialize the duilib resource system first
    //    See examples/cef/TestApplication.cpp for the complete implementation
    // ui::GlobalManager::Instance().Startup(...);

    // 4. Initialize CEF
    int32_t exitCode = 1;
    if (!cef->Initialize(false, _T("my_app"), argc, argv, nullptr, exitCode)) {
        return exitCode;
    }

    // 5. If multi-threaded message loop is not enabled, drive CEF messages with a timer
    if (!cef->IsMultiThreadedMessageLoop()) {
        cef->ScheduleCefDoMessageLoopWork();
    }

    // 6. Enter the main message loop
    // RunMessageLoop();

    // 7. Clean up before exit
    cef->UnInitialize();
    return 0;
}
```

Key points:

- `appName` passed to `Initialize()` must not be empty. It is used to generate the cache path and process identity.
- `Initialize()` must be called after `GlobalManager` has been initialized, because CEF initialization uses the resource system.
- `Initialize()` must be called only once per process; a second call fails.
- The `CefControl` type is registered during `Initialize()`. Do not create windows containing `CefControl`, or parse their XML, before `Initialize()`.
- `bEnableOffScreenRendering` is a global switch and cannot be changed after initialization.
- If initialization fails, the function returns `false`; exit immediately instead of creating windows.

### 2.3 Window Close and Application Exit

If a window contains a CefControl, close the browser objects belonging to that window before the window closes:

```cpp
void MyForm::OnPreCloseWindow()
{
    ui::CefManager::GetInstance()->ProcessWindowCloseEvent(this);
}

void MyForm::OnCloseWindow()
{
    // Exit the message loop after the last window closes
    ui::CefManager::GetInstance()->PostQuitMessage(0);
}
```

Call `CefManager::UnInitialize()` once before the application exits. Do not call `CefShutdown()` directly.

### 2.4 Common Initialization Options

All of the following settings should be applied before `Initialize()`:

```cpp
ui::CefManager* cef = ui::CefManager::GetInstance();

// Cache directory; defaults to ${executable_dir}/cef_cache/${appName}
cef->SetCefCachePath(_T("cef_cache/my_app"));

// UI language; defaults to zh-CN
cef->SetCefLanguage(_T("zh-CN"));

// Log level
cef->SetLogSeverity(LOGSEVERITY_INFO);

// Append Chromium startup switches
cef->AppendSwitchWithValue(_T("proxy-server"), _T("socks5://127.0.0.1:1080"));

// Enable or disable F12 (DevTools) and F11 (page fullscreen)
cef->SetEnableF12(true);
cef->SetEnableF11(true);
```

On Windows, `SetCefMoudlePath()` can be used to specify the libcef runtime directory. If it is not set, the default rules apply.

For Windows with CEF 109, handle "already running" launches with:

```cpp
cef->SetAlreadyRunningAppRelaunch([](const std::vector<DString>& args) {
    // Handle the arguments from the second launch
});
```

CEF 133 and later have built-in single-instance control, so this callback is usually unnecessary.

---

## 3. Using CefControl in the UI

### 3.1 Declaring the Control in XML

Remote page:

```xml
<CefControl name="cef_control" url="https://www.example.com"/>
```

Local page (relative to the resource directory):

```xml
<CefControl name="cef_control"
            url_is_local_file="true"
            url="cef.html"
            download_favicon_image="true"/>
```

Notes:

- `url`: the initial page address.
- `url_is_local_file`: when `true`, load the URL as a local resource file.
- `download_favicon_image`: whether to download the page favicon. Multi-tab browsers usually enable this.
- In off-screen rendering mode, set `bkcolor="white"` to avoid a transparent flash before the page is rendered.

### 3.2 Getting the Control and Navigating

```cpp
void MyForm::OnInitWindow()
{
    auto* pCef = dynamic_cast<ui::CefControl*>(FindControl(_T("cef_control")));
    if (pCef == nullptr) {
        return;
    }

    // Use the event interface
    pCef->SetCefEventHandler(this); // MyForm derives from ui::CefControlEvent

    // Load a page
    pCef->LoadURL(_T("https://www.example.com"));
    pCef->SetFocus();
}
```

Common navigation methods:

```cpp
pCef->LoadURL(url);
pCef->GoBack();
pCef->GoForward();
pCef->Refresh();
pCef->StopLoad();
bool loading = pCef->IsLoading();
```

### 3.3 Event Handling

CefControl supports two mutually exclusive event styles:

1. Derive from `ui::CefControlEvent` and call `SetCefEventHandler(this)`.
2. Bind individual callbacks with `AttachXXX()`, for example:

```cpp
pCef->AttachLoadEnd(UiBind(&MyForm::OnLoadEnd, this,
                           std::placeholders::_1,
                           std::placeholders::_2,
                           std::placeholders::_3));
pCef->AttachTitleChange(UiBind(&MyForm::OnTitleChange, this,
                               std::placeholders::_1,
                               std::placeholders::_2));
```

If both `AttachXXX()` and the corresponding interface method are set for the same event, `AttachXXX()` takes priority.

Common events include:

- Page loading: `OnLoadStart`, `OnLoadEnd`, `OnLoadError`, `OnLoadingStateChange`.
- Page information: `OnTitleChange`, `OnUrlChange`, `OnMainUrlChange`, `OnFaviconURLChange`.
- Interaction: `OnBeforeBrowse`, `OnBeforePopup`, `OnBeforeContextMenu`, `OnFileDialog`.
- Downloads: `OnCanDownload`, `OnBeforeDownload`, `OnDownloadUpdated`.
- DevTools: `OnDevToolAttachedStateChange`.
- Drag and drop: `OnDragEnter`, `OnDraggableRegionsChanged`.

See [CefControlEvent.h](../duilib/CEFControl/CefControlEvent.h) for complete callback signatures.

> Threading: resource-loading callbacks run on CEF's IO thread; context menu, download, and popup callbacks run on CEF's UI thread; page-loaded and title-change callbacks usually run on the main UI thread. When manipulating duilib controls from a callback, make sure you are on the main UI thread. The examples use `GlobalManager::AssertUIThread()` for this check.

### 3.4 DevTools and Page Fullscreen

```cpp
// Enable F12 to open or close DevTools
pCef->SetEnableF12(true);

// Show DevTools in a dedicated control (off-screen rendering mode only)
pCef->SetDevToolsView(pDevToolsCefControl);
pCef->AttachDevTools();

// Close DevTools
pCef->DettachDevTools();
```

Page fullscreen (HTML5 fullscreen) can be implemented with `SetEnableF11(true)` and the window's `SetFullscreenControl()`. See [CefForm.cpp](../examples/cef/CefForm.cpp).

### 3.5 C++ and JavaScript Interop

Register a C++ method for the page to call:

```cpp
// Usually called from OnLoadEnd, after the page has loaded
pCef->RegisterCppFunc(
    _T("ShowMessageBox"),
    ToWeakCallback([](const std::string& params, ui::ReportResultFunction callback) {
        // params is the JSON string sent by the page
        callback(false, R"({"message":"ok"})");
    }));
```

Call it from JavaScript:

```javascript
NimCefWebInstance.call('ShowMessageBox', { message: 'hello' }, (error, result) => {
    console.log(error, result);
});
```

Call a JavaScript method from C++:

```cpp
pCef->CallJSFunction(_T("jsFunctionName"),
                     R"({"key":"value"})",
                     [](const std::string& result) {
                         // JSON string returned by the page
                     });
```

Call `UnRegisterCppFunc(_T("ShowMessageBox"))` when the method is no longer needed.

### 3.6 Native Window Mode Notes

In window mode, CEF uses a native child window and does not support `WS_EX_LAYERED` windows. If the UI requires rounded corners, transparency, layered windows, or complex occlusion, use off-screen rendering instead.

On Linux (X11) there is no system shadow, so duilib's self-drawn shadow makes the window a 32-bit ARGB layered window (depth=32). A CEF child window (depth=24) cannot be created inside such a window, which shows up as a blank page and `XGetWindowAttributes failed` in the log. When using native window mode on Linux, disable the self-drawn shadow for that window (`shadow_attached="false"`, `layered_window="false"`), or switch to off-screen rendering (`bEnableOffScreenRendering = true`).

---

## 4. Key Classes and API Reference

| Class/Interface | Header | Purpose |
| :--- | :--- | :--- |
| CEF entry header | [duilib_cef.h](../duilib/duilib_cef.h) | Include this header to use CEF controls |
| `CefManager` | [CefManager.h](../duilib/CEFControl/CefManager.h) | Initialization, shutdown, cache path, language, startup switches, message loop |
| `CefControl` | [CefControl.h](../duilib/CEFControl/CefControl.h) | Web control base class: navigation, events, JS interop, DevTools |
| `CefControlEvent` | [CefControlEvent.h](../duilib/CEFControl/CefControlEvent.h) | Event callback interface |
| `CefControlNative` | [CefControlNative.h](../duilib/CEFControl/CefControlNative.h) | Window-mode implementation |
| `CefControlOffScreen` | [CefControlOffScreen.h](../duilib/CEFControl/CefControlOffScreen.h) | Off-screen rendering implementation |

Common methods:

| Category | Methods |
| :--- | :--- |
| Navigation | `LoadURL`, `GoBack`, `GoForward`, `CanGoBack`, `CanGoForward`, `Refresh`, `StopLoad`, `IsLoading`, `GetURL` |
| Page | `SetZoomLevel`, `StartDownload`, `MakeImageSnapshot` |
| JS interop | `RegisterCppFunc`, `UnRegisterCppFunc`, `CallJSFunction` |
| DevTools | `SetDevToolsView`, `AttachDevTools`, `DettachDevTools`, `SetEnableF12` |
| Events | `AttachXXX` methods or `SetCefEventHandler` |
| Lifecycle | `InitEnv`, `Initialize`, `UnInitialize`, `ProcessWindowCloseEvent`, `PostQuitMessage` |

---

## 5. Examples

| Example | Description | Entry points |
| :--- | :--- | :--- |
| `examples/cef` | Window mode on Windows, off-screen rendering on other platforms; single-page browsing, address bar, back/forward, DevTools, C++/JS interop | [TestApplication.cpp](../examples/cef/TestApplication.cpp), [CefForm.cpp](../examples/cef/CefForm.cpp) |
| `examples/CefBrowser` | Off-screen rendering: multi-tab browser with tab dragging, address bar, back/forward | [TestApplication.cpp](../examples/CefBrowser/TestApplication.cpp), [BrowserForm.cpp](../examples/CefBrowser/browser/BrowserForm.cpp) |

The UI resources for these examples are located in:

- `bin/resources/themes/default/cef/`
- `bin/resources/themes/default/cef_browser/`

When running the examples, start them from the `bin` directory, or make sure the `resources/` and CEF runtime directories next to the executable are complete.

---

## 6. Troubleshooting

| Symptom | Possible cause | Solution |
| :--- | :--- | :--- |
| Crash on startup or a blank page | The CEF runtime directory is missing, flattened, or mixes 156/109 files | Copy the complete `bin/libcef_win[_109]/<arch>/` directory next to the executable; use only one CEF version per process |
| `CefManager::Initialize` returns `false` | Runtime version mismatch, missing pak/locale files, or architecture mismatch | Verify the runtime directory; enable CEF logging; ensure the architecture matches the application |
| `0xc000007b` on startup | Executable and DLL architectures do not match | Use the same architecture for the CEF runtime and the build configuration |
| CEF fails to start on Windows 7 | CEF 156 is being used | Switch to CEF 109: `build.py --cef-version 109`, or set `LibCefVersion109=1` |
| Linker cannot find the wrapper library | Debug/Release or version mismatch | Use the wrapper library for the current configuration; wrapper names no longer use `_d` and are distinguished by configuration directory |
| Page loads, but JS calls into C++ have no effect | Registered too early, or the page has not finished loading | Call `RegisterCppFunc` in `OnLoadEnd`; verify the method name used by the page |
| Native child window covers other controls | z-order limitations of window mode | Switch to off-screen rendering, or adjust the control hierarchy and window structure |
| DevTools do not appear | F12 is disabled, or no DevTools control is bound | Call `SetEnableF12(true)`; in off-screen mode, call `SetDevToolsView()` and `AttachDevTools()` |
| macOS reports that the CEF framework is missing | The `cef_binary` directory does not exist | Place the distribution in `cef_binary` next to `nim_duilib`, or set `-DCEF_ROOT` |
| Linux cannot find `libcef.so` | Runtime directory or rpath is incorrect | Ship `bin/libcef_linux` with the application and set `LD_LIBRARY_PATH` or configure rpath |
| The application hangs or crashes on exit | Browser objects associated with windows were not closed | Call `ProcessWindowCloseEvent(this)` in `OnPreCloseWindow`, and call `UnInitialize()` before exit |

---

## 7. Deployment Checklist

Before shipping an application that uses CEF, verify the following:

- [ ] The executable, CEF runtime, and duilib libraries use the same architecture (x86/x64/arm64).
- [ ] Windows ships the complete `bin/libcef_win[_109]/<arch>/` directory, not just `libcef.dll`.
- [ ] Linux ships `bin/libcef_linux/` and configures the dynamic library search path.
- [ ] The macOS `.app` contains Chromium Embedded Framework under `Contents/Frameworks/`.
- [ ] `resources/` is located next to the executable.
- [ ] The CEF cache directory is writable (default: `${executable_dir}/cef_cache/${appName}`).
- [ ] Every window that uses CefControl calls `ProcessWindowCloseEvent()` before closing.
- [ ] `CefManager::UnInitialize()` is called exactly once before the application exits.

---

## Appendix A: Manual libcef Download

> Manual download is not needed when using `build.py`; the links below are for offline builds or custom integration. CEF versions change frequently. If a link is unavailable, find the same version on the official CEF build site.

### CEF 156 (Windows 10 and later)

- Windows x64: [cef_binary_156.0.14+chromium-156.0.8078.48_windows64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_windows64.tar.bz2)
- Windows x86: [cef_binary_156.0.14+chromium-156.0.8078.48_windows32](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_windows32.tar.bz2)
- Linux x64: [cef_binary_156.0.14+chromium-156.0.8078.48_linux64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_linux64.tar.bz2)
- Linux arm64: [cef_binary_156.0.14+chromium-156.0.8078.48_linuxarm64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_linuxarm64.tar.bz2)
- macOS x64: [cef_binary_156.0.14+chromium-156.0.8078.48_macosx64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_macosx64.tar.bz2)
- macOS arm64: [cef_binary_156.0.14+chromium-156.0.8078.48_macosarm64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_macosarm64.tar.bz2)

### CEF 109 (Windows 7 support)

- Windows x64: [cef_binary_109.1.18+gf1c41e4+chromium-109.0.5414.120_windows64](https://cef-builds.spotifycdn.com/cef_binary_109.1.18%2Bgf1c41e4%2Bchromium-109.0.5414.120_windows64.tar.bz2)
- Windows x86: [cef_binary_109.1.18+gf1c41e4+chromium-109.0.5414.120_windows32](https://cef-builds.spotifycdn.com/cef_binary_109.1.18%2Bgf1c41e4%2Bchromium-109.0.5414.120_windows32.tar.bz2)

---

Related documents:

- [Getting Started](Getting-Started.md)
- [Getting Started with CMake](Getting-Started-CMake.md)
- [Deployment](Release-Deployment.md)
- [Example Programs](Examples.md)
- [CMake Options](../cmake/README.md)
