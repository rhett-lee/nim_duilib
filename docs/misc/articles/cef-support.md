# nim_duilib 中的 CEF 支持：CefControl 网页控件接入指南

> 桌面客户端里嵌一块网页，CEF 是最常见的选择，但踩坑点也很集中：运行时目录怎么放、初始化和退出按什么顺序、
> 窗口模式和离屏渲染怎么选、JS 互调为什么不生效。
> 本文面向需要在 nim_duilib 应用中嵌入 Chromium 网页的开发者，按“准备运行时 → 初始化 → 在界面中使用 →
> 事件与 JS 交互 → 构建与排错”的顺序，把 `CefControl` 的接入流程与排错线索一次讲清。

> 只想快速跑通示例：直接看下文〈0. 五分钟接入〉；需要手工配置 VC 工程：见下文〈1.5 手工准备 CEF 运行时（可选）〉。

---

## 0. 五分钟接入

### 0.1 选择渲染模式

`CefManager::Initialize` 的第一个参数决定全局渲染模式，初始化后不能修改：

| 模式 | 初始化参数 | 实现类 | 适用场景 | 注意事项 |
| :--- | :--- | :--- | :--- | :--- |
| 窗口模式 | `bEnableOffScreenRendering = false` | `CefControlNative` | 普通单页嵌入、性能优先 | CEF 使用原生子窗口，不支持分层窗口：Windows 下不支持 `WS_EX_LAYERED`，Linux/X11 下不支持带自绘阴影的 `depth=32` 透明窗口 |
| 离屏渲染 | `bEnableOffScreenRendering = true` | `CefControlOffScreen` | 多标签浏览器、需要圆角/阴影/裁剪、复杂 z-order | 渲染与输入由 duilib 接管 |

两种模式的差异：

- **窗口模式**：CEF 直接创建原生子窗口绘制网页，性能更好；但窗口不能是分层窗口（Windows 下不能有 `WS_EX_LAYERED`，Linux/X11 下不能带自绘阴影，否则 CEF 子窗口无法创建、网页不显示），并且原生子窗口总在其他 duilib 控件之上，无法被遮挡。
- **离屏渲染**：CEF 将网页渲染为位图后交给 duilib 绘制，支持圆角、阴影、透明、裁剪和任意 z-order，适合多标签浏览器等复杂界面，性能略低于窗口模式。
- **Wayland 自动切换**：Linux + SDL 且使用 Wayland 视频驱动时，真窗口模式无法嵌入（CEF 只支持嵌入 X11 窗口），程序会自动切换为离屏渲染；实际生效的模式可通过 `CefManager::IsEnableOffScreenRendering()` 查询。

示例对应关系：

- [examples/cef](https://github.com/rhett-lee/nim_duilib/tree/main/examples/cef)：由 `IsEnableOffScreenRendering()` 按平台选择模式（Windows 使用窗口模式，非 Windows 使用离屏渲染），单个浏览器控件 + JS 互调 + 开发者工具。
- [examples/CefBrowser](https://github.com/rhett-lee/nim_duilib/tree/main/examples/CefBrowser)：离屏渲染，多标签浏览器。

### 0.2 最小接入步骤

1. 使用支持 CEF 的方式构建 nim_duilib（见下文〈1. 环境与构建〉）。
2. 确认 CEF 运行时目录存在：Windows 为 `bin/libcef_win/<arch>/`，Linux 为 `bin/libcef_linux/`，macOS 由 `.app` 携带。
3. 在程序入口调用 `CefManager::InitEnv()` 和 `CefManager::Initialize()`。
4. 在窗口 XML 中加入 `<CefControl name="cef_control" .../>`。
5. 在窗口初始化时 `FindControl` 获取控件，调用 `LoadURL()`。
6. 窗口关闭前调用 `CefManager::ProcessWindowCloseEvent()`，程序退出前调用 `UnInitialize()`。

---

## 1. 环境与构建

### 1.1 平台与版本

| 平台 | 支持情况 | CEF 版本建议 |
| :--- | :--- | :--- |
| Windows x86/x64/arm64 | 支持 | 默认 CEF 156，要求 Windows 10 及以上 |
| Windows 7 | 支持 | 必须使用 CEF 109 |
| Linux x64 | 支持 | 默认 CEF 156 |
| macOS x64/arm64 | 支持 | 默认 CEF 156 |
| MinGW / FreeBSD | 不支持 CEF | 构建时会被强制关闭 |

同一个进程只能使用一个 CEF 版本，不能混用 109 和 156 的运行时文件。

### 1.2 推荐方式：使用 build.py 自动准备依赖

在仓库根目录执行：

```bash
# 准备 Skia / SDL3 / CEF 等依赖
python3 build/build.py deps

# 构建库和示例（默认 Release）
python3 build/build.py

# Windows 7 需要 CEF 109
python3 build/build.py --cef-version 109

# 不需要 CEF 时关闭，减少依赖和编译时间
python3 build/build.py --no-cef
```

`build.py` 会按 [版本清单](https://github.com/rhett-lee/nim_duilib/blob/main/cmake/third_party_versions.json) 自动下载并准备 CEF 运行时，通常不需要手工下载压缩包。Windows 上如果没有 `python3` 命令，可改用 `py -3 build\build.py deps`。

### 1.3 CMake 工程

在自己的 CMake 工程中启用 CEF：

```cmake
set(DUILIB_ENABLE_CEF ON)
# 仅构建示例时需要；普通应用不需要
# set(DUILIB_EXAMPLE_CEF ON)

add_subdirectory(path/to/nim_duilib)
target_link_libraries(MyApp PRIVATE duilib)
```

使用 CEF 109：

```cmake
set(DUILIB_ENABLE_CEF ON)
set(DUILIB_CEF_VERSION 109)
```

Windows 下需要为可执行文件设置 `libcef.dll` 延迟加载（示例工程会自动处理）：

```cmake
if(DUILIB_ENABLE_CEF)
    target_link_options(MyApp PRIVATE "/DELAYLOAD:libcef.dll")
endif()
```

完整的 CMake 选项见 [cmake/README.md](https://github.com/rhett-lee/nim_duilib/blob/main/cmake/README.md)。

### 1.4 Visual Studio 解决方案

仓库自带的示例工程使用 `msvc/PropertySheets/CEFSettings.props` 控制 CEF：

- `LibCefEnabled`：是否启用 CEF。
- `LibCefVersion109`：`0` 使用最新版，`1` 使用 CEF 109。

修改 [CEFSettings.props](https://github.com/rhett-lee/nim_duilib/blob/main/msvc/PropertySheets/CEFSettings.props) 后重新编译即可。示例工程已经配置好头文件、库目录、延迟加载和运行时复制，直接参考即可。

### 1.5 手工准备 CEF 运行时（可选）

只有离线构建、使用自定义工程或需要固定 CEF 版本时，才需要手工下载。先从文末附录 A 下载对应平台的 CEF 二进制包并解压。

#### Windows

最新版本放到：

```text
${NIM_DUILIB_ROOT}\bin\libcef_win\x64
${NIM_DUILIB_ROOT}\bin\libcef_win\Win32
```

CEF 109 放到：

```text
${NIM_DUILIB_ROOT}\bin\libcef_win_109\x64
${NIM_DUILIB_ROOT}\bin\libcef_win_109\Win32
```

将 CEF 包中 `Release/` 和 `Resources/` 的内容复制到对应目录。运行时目录必须保持完整，不要只复制 `libcef.dll`。以 x64 为例，至少应包含：

```text
chrome_elf.dll
libcef.dll
chrome_100_percent.pak
chrome_200_percent.pak
icudtl.dat
resources.pak
locales/            （包含 zh-CN.pak、en-US.pak 等）
v8_context_snapshot.bin
```

不同 CEF 版本还可能包含 `d3dcompiler_47.dll`、`vk_swiftshader.dll`、`vulkan-1.dll` 等依赖，按压缩包原样保留。

手工配置 VC 工程时：

1. 头文件目录添加 `duilib\third_party\libcef\libcef_win`（109 为 `libcef_win_109`）。
2. 库目录添加 `duilib\third_party\libcef\libcef_win\lib\$(Platform)`（109 为 `_109` 对应目录）。
3. 链接 `libcef.lib` 和 duilib 提供的 `libcef_dll_wrapper` 封装库。封装库的 Debug/Release 名称相同，通过各自配置目录区分，不再使用 `_d` 后缀。
4. 将 `libcef.dll` 加入“延迟加载的 DLL”（Delay Loaded DLLs）。
5. 把运行时目录整体复制到可执行文件同级。

> 推荐直接复用 `CEFSettings.props` 或 CMake 配置，避免手工遗漏 wrapper、延迟加载和运行时复制。

#### Linux

将 CEF 包中 `Release/` 和 `Resources/` 的内容复制到：

```text
${NIM_DUILIB_ROOT}/bin/libcef_linux/
```

工程中需要：

- 头文件目录：`duilib/third_party/libcef/libcef_linux`
- 库目录：`bin/libcef_linux`
- 链接库：`libcef.so`、`cef_dll_wrapper`、`X11`、`dl`

运行时目录至少包含 `libcef.so`、`chrome-sandbox`、`libvk_swiftshader.so`、`libvulkan.so.1`、`icudtl.dat`、`resources.pak`、`locales/` 等文件。发布时需要把 `bin/libcef_linux` 整体带到目标机器，并保证动态库搜索路径能找到它。

#### macOS

macOS 使用完整的 CEF 二进制分发包，解压到与 `nim_duilib` 平级的目录：

```text
<parent>/cef_binary/
```

也可以通过以下方式指定位置（优先级从高到低）：

- CMake 参数：`-DCEF_ROOT=/path/to/cef_binary`
- 环境变量：`CEF_ROOT`
- 变量：`DUILIB_CEF_ROOT`

CEF 示例在 macOS 上输出为 `.app`，CMake 会把 `Chromium Embedded Framework.framework` 复制到 `Contents/Frameworks/`。CEF 分发包通常只在 `Release/` 中提供框架，Debug 构建会自动回退到 `Release`，无需手工复制。

---

## 2. 初始化与退出

CEF 的生命周期比普通控件长，必须按下面的顺序初始化和清理。

### 2.1 初始化顺序

1. `CefManager::InitEnv()`：预初始化，准备加载 libcef 模块。
2. 解析命令行，判断当前进程类型。
3. 非 Browser 进程：调用 `Initialize()` 后立即返回，不要创建界面。
4. Browser 进程：
   - 初始化 `GlobalManager` 和资源系统；
   - 设置 CEF 缓存目录、语言、启动参数等；
   - 调用 `CefManager::Initialize()`；
   - 如果 `IsMultiThreadedMessageLoop()` 为 `false`，启动 `ScheduleCefDoMessageLoopWork()`；
   - 进入主消息循环。

### 2.2 初始化代码

以下代码摘自 [TestApplication.cpp](https://github.com/rhett-lee/nim_duilib/blob/main/examples/cef/TestApplication.cpp)，省略了主线程和资源初始化细节：

```cpp
#include "duilib/duilib_cef.h"

int Run(int argc, char** argv)
{
    ui::CefManager* cef = ui::CefManager::GetInstance();

    // 1. 预初始化
    cef->InitEnv();

    // 2. 判断进程类型
    CefRefPtr<CefCommandLine> cmd = CefCommandLine::CreateCommandLine();
#ifdef DUILIB_BUILD_FOR_WIN
    cmd->InitFromString(::GetCommandLineW());
#else
    cmd->InitFromArgv(argc, argv);
#endif

    if (ui::CefManager::GetProcessType(cmd) != ui::CefManager::BrowserProcess) {
        // 非 Browser 进程：初始化后立即返回
        int32_t exitCode = 1;
        return cef->Initialize(false, _T("my_app"), argc, argv, nullptr, exitCode)
                   ? 0 : exitCode;
    }

    // 3. Browser 进程：先初始化 duilib 资源系统
    //    完整实现见 examples/cef/TestApplication.cpp
    // ui::GlobalManager::Instance().Startup(...);

    // 4. 初始化 CEF
    int32_t exitCode = 1;
    if (!cef->Initialize(false, _T("my_app"), argc, argv, nullptr, exitCode)) {
        return exitCode;
    }

    // 5. 未启用多线程消息循环时，需要定时器驱动 CEF 消息
    if (!cef->IsMultiThreadedMessageLoop()) {
        cef->ScheduleCefDoMessageLoopWork();
    }

    // 6. 进入主消息循环
    // RunMessageLoop();

    // 7. 退出前清理
    cef->UnInitialize();
    return 0;
}
```

关键点：

- `Initialize()` 的 `appName` 不能为空，它用于生成缓存路径和进程标识。
- `Initialize()` 必须在 `GlobalManager` 初始化完成之后调用，因为 CEF 初始化过程会使用资源系统。
- `Initialize()` 每个进程只调用一次；重复调用会返回失败。
- `CefControl` 控件类型是在 `Initialize()` 中注册的，因此在 `Initialize()` 之前不要创建包含 `CefControl` 的窗口或解析对应 XML。
- `bEnableOffScreenRendering` 是全局开关，初始化后不能切换。
- 如果初始化失败，函数返回 `false`，应当直接退出，不要继续创建窗口。

### 2.3 窗口关闭与程序退出

窗口中使用了 CefControl 时，关闭窗口前要先关闭该窗口下的浏览器对象：

```cpp
void MyForm::OnPreCloseWindow()
{
    ui::CefManager::GetInstance()->ProcessWindowCloseEvent(this);
}

void MyForm::OnCloseWindow()
{
    // 最后一个窗口关闭后退出消息循环
    ui::CefManager::GetInstance()->PostQuitMessage(0);
}
```

程序退出前调用一次 `CefManager::UnInitialize()`，不要直接调用 `CefShutdown()`。

### 2.4 常用初始化选项

以下设置都应在 `Initialize()` 之前调用：

```cpp
ui::CefManager* cef = ui::CefManager::GetInstance();

// 缓存目录，默认 ${程序目录}/cef_cache/${appName}
cef->SetCefCachePath(_T("cef_cache/my_app"));

// 界面语言，默认 zh-CN
cef->SetCefLanguage(_T("zh-CN"));

// 日志级别
cef->SetLogSeverity(LOGSEVERITY_INFO);

// 追加 Chromium 启动参数
cef->AppendSwitchWithValue(_T("proxy-server"), _T("socks5://127.0.0.1:1080"));

// 是否允许 F12 打开开发者工具、F11 页面全屏
cef->SetEnableF12(true);
cef->SetEnableF11(true);
```

Windows 下可以通过 `SetCefMoudlePath()` 指定 libcef 运行时目录，不设置时使用默认规则。

Windows + CEF 109 如需处理“重复启动”，可以设置：

```cpp
cef->SetAlreadyRunningAppRelaunch([](const std::vector<DString>& args) {
    // 处理第二次启动的参数
});
```

CEF 133 及以上版本内置单实例控制，通常不需要该回调。

---

## 3. 在界面中使用 CefControl

### 3.1 XML 中声明控件

远程页面：

```xml
<CefControl name="cef_control" url="https://www.example.com"/>
```

本地页面（相对于资源目录）：

```xml
<CefControl name="cef_control"
            url_is_local_file="true"
            url="cef.html"
            download_favicon_image="true"/>
```

说明：

- `url`：初始加载地址。
- `url_is_local_file`：为 `true` 时按本地资源文件加载。
- `download_favicon_image`：是否下载网页 Favicon，多标签浏览器通常会打开。
- 离屏渲染模式下建议设置 `bkcolor="white"`，避免页面渲染前出现透明闪烁。

### 3.2 获取控件并导航

```cpp
void MyForm::OnInitWindow()
{
    auto* pCef = dynamic_cast<ui::CefControl*>(FindControl(_T("cef_control")));
    if (pCef == nullptr) {
        return;
    }

    // 使用事件接口
    pCef->SetCefEventHandler(this); // MyForm 继承 ui::CefControlEvent

    // 加载页面
    pCef->LoadURL(_T("https://www.example.com"));
    pCef->SetFocus();
}
```

常用导航方法：

```cpp
pCef->LoadURL(url);
pCef->GoBack();
pCef->GoForward();
pCef->Refresh();
pCef->StopLoad();
bool loading = pCef->IsLoading();
```

### 3.3 事件处理

CefControl 提供两种事件使用方式，二者功能互斥：

1. 继承 `ui::CefControlEvent`，然后调用 `SetCefEventHandler(this)`。
2. 使用 `AttachXXX()` 绑定单个回调，例如：

```cpp
pCef->AttachLoadEnd(UiBind(&MyForm::OnLoadEnd, this,
                           std::placeholders::_1,
                           std::placeholders::_2,
                           std::placeholders::_3));
pCef->AttachTitleChange(UiBind(&MyForm::OnTitleChange, this,
                               std::placeholders::_1,
                               std::placeholders::_2));
```

如果同一个事件同时设置了 `AttachXXX()` 和接口函数，`AttachXXX()` 优先。

常用事件包括：

- 页面加载：`OnLoadStart`、`OnLoadEnd`、`OnLoadError`、`OnLoadingStateChange`。
- 页面信息：`OnTitleChange`、`OnUrlChange`、`OnMainUrlChange`、`OnFaviconURLChange`。
- 交互：`OnBeforeBrowse`、`OnBeforePopup`、`OnBeforeContextMenu`、`OnFileDialog`。
- 下载：`OnCanDownload`、`OnBeforeDownload`、`OnDownloadUpdated`。
- 开发者工具：`OnDevToolAttachedStateChange`。
- 拖动：`OnDragEnter`、`OnDraggableRegionsChanged`。

完整回调签名见 [CefControlEvent.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/CEFControl/CefControlEvent.h)。

> 线程注意：资源加载类回调在 CEF 的 IO 线程执行，右键菜单/下载/弹出窗口等回调在 CEF 的 UI 线程执行，页面加载完成、标题变化等通常在主 UI 线程执行。在回调中操作 duilib 控件时，要确保处于主 UI 线程；示例中使用 `GlobalManager::AssertUIThread()` 做检查。

### 3.4 开发者工具与页面全屏

```cpp
// F12 打开/关闭开发者工具
pCef->SetEnableF12(true);

// 将开发者工具显示在指定控件中（仅离屏渲染模式有效）
pCef->SetDevToolsView(pDevToolsCefControl);
pCef->AttachDevTools();

// 关闭开发者工具
pCef->DettachDevTools();
```

页面全屏（HTML5 全屏）可以通过 `SetEnableF11(true)` 配合窗口的 `SetFullscreenControl()` 实现，参考 [CefForm.cpp](https://github.com/rhett-lee/nim_duilib/blob/main/examples/cef/CefForm.cpp)。

### 3.5 C++ 与 JavaScript 互调

C++ 注册方法，供网页调用：

```cpp
// 通常放在 OnLoadEnd 中，确保页面已经加载
pCef->RegisterCppFunc(
    _T("ShowMessageBox"),
    ToWeakCallback([](const std::string& params, ui::ReportResultFunction callback) {
        // params 是网页传来的 JSON 字符串
        callback(false, R"({"message":"ok"})");
    }));
```

网页端调用：

```javascript
NimCefWebInstance.call('ShowMessageBox', { message: 'hello' }, (error, result) => {
    console.log(error, result);
});
```

C++ 调用网页方法：

```cpp
pCef->CallJSFunction(_T("jsFunctionName"),
                     R"({"key":"value"})",
                     [](const std::string& result) {
                         // 网页返回的 JSON 字符串
                     });
```

不再需要时调用 `UnRegisterCppFunc(_T("ShowMessageBox"))` 反注册。

### 3.6 窗口模式（Native）注意事项

窗口模式下 CEF 使用原生子窗口，不支持 `WS_EX_LAYERED` 窗口。如果界面需要圆角、透明、分层窗口或复杂遮挡关系，建议改用离屏渲染模式。

Linux（X11）下没有系统阴影，duilib 的自绘阴影会使窗口成为 32 位 ARGB 的分层窗口（depth=32），而 CEF 的子窗口（depth=24）无法在这样的窗口中创建，表现为网页不显示，日志中出现 `XGetWindowAttributes failed`。因此 Linux 下使用真窗口模式时，该窗口需要关闭自绘阴影（`shadow_attached="false"`、`layered_window="false"`），或改用离屏渲染模式（`bEnableOffScreenRendering = true`）。

---

## 4. 关键类与 API 速查

| 类/接口 | 头文件 | 作用 |
| :--- | :--- | :--- |
| CEF 总入口 | [duilib_cef.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/duilib_cef.h) | 应用包含此头文件即可使用 CEF 控件 |
| `CefManager` | [CefManager.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/CEFControl/CefManager.h) | 初始化、退出、缓存路径、语言、启动参数、消息循环 |
| `CefControl` | [CefControl.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/CEFControl/CefControl.h) | 网页控件基类，导航、事件、JS 互调、开发者工具 |
| `CefControlEvent` | [CefControlEvent.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/CEFControl/CefControlEvent.h) | 事件回调接口 |
| `CefControlNative` | [CefControlNative.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/CEFControl/CefControlNative.h) | 窗口模式实现 |
| `CefControlOffScreen` | [CefControlOffScreen.h](https://github.com/rhett-lee/nim_duilib/blob/main/duilib/CEFControl/CefControlOffScreen.h) | 离屏渲染实现 |

常用方法：

| 分类 | 方法 |
| :--- | :--- |
| 导航 | `LoadURL`、`GoBack`、`GoForward`、`CanGoBack`、`CanGoForward`、`Refresh`、`StopLoad`、`IsLoading`、`GetURL` |
| 页面 | `SetZoomLevel`、`StartDownload`、`MakeImageSnapshot` |
| JS 互调 | `RegisterCppFunc`、`UnRegisterCppFunc`、`CallJSFunction` |
| 开发者工具 | `SetDevToolsView`、`AttachDevTools`、`DettachDevTools`、`SetEnableF12` |
| 事件 | `AttachXXX` 系列，或 `SetCefEventHandler` |
| 生命周期 | `InitEnv`、`Initialize`、`UnInitialize`、`ProcessWindowCloseEvent`、`PostQuitMessage` |

---

## 5. 示例程序

| 示例 | 说明 | 入口 |
| :--- | :--- | :--- |
| `examples/cef` | Windows 下窗口模式、非 Windows 默认离屏渲染；单页浏览、地址栏、前进/后退、开发者工具、C++/JS 互调 | [TestApplication.cpp](https://github.com/rhett-lee/nim_duilib/blob/main/examples/cef/TestApplication.cpp)、[CefForm.cpp](https://github.com/rhett-lee/nim_duilib/blob/main/examples/cef/CefForm.cpp) |
| `examples/CefBrowser` | 离屏渲染，多标签浏览器，标签拖拽、地址栏、前进/后退 | [TestApplication.cpp](https://github.com/rhett-lee/nim_duilib/blob/main/examples/CefBrowser/TestApplication.cpp)、[BrowserForm.cpp](https://github.com/rhett-lee/nim_duilib/blob/main/examples/CefBrowser/browser/BrowserForm.cpp) |

两个示例的界面资源分别位于：

- `bin/resources/themes/default/cef/`
- `bin/resources/themes/default/cef_browser/`

运行示例时，请从 `bin` 目录启动，或确保可执行文件同级的 `resources/` 和 CEF 运行时目录完整。

---

## 6. 常见问题

| 现象 | 可能原因 | 处理 |
| :--- | :--- | :--- |
| 启动即崩溃，或页面一直白屏 | CEF 运行时目录缺失、被摊平，或 156/109 文件混用 | 把 `bin/libcef_win[_109]/<arch>/` 整个目录复制到可执行文件同级；同一进程只保留一个 CEF 版本 |
| `CefManager::Initialize` 返回 `false` | 运行时版本不匹配、缺少 pak/locales、架构不一致 | 检查运行时目录是否完整；开启 CEF 日志定位；确认 x86/x64/arm64 与程序一致 |
| 启动报 `0xc000007b` | 可执行文件与 DLL 架构不一致 | 统一使用相同架构的 CEF 运行时和编译配置 |
| Windows 7 上无法启动 | 使用了 CEF 156 | 改用 CEF 109：`build.py --cef-version 109` 或设置 `LibCefVersion109=1` |
| 链接错误找不到 wrapper | Debug/Release 或版本不匹配 | 使用与当前配置对应的 wrapper；wrapper 名称不再带 `_d`，由配置目录区分 |
| 页面能显示，但 JS 调用 C++ 无响应 | 注册时机太早，或页面未加载完成 | 在 `OnLoadEnd` 中调用 `RegisterCppFunc`；确认网页调用的方法名一致 |
| 原生子窗口遮挡其他控件 | 窗口模式下的 z-order 限制 | 改用离屏渲染模式，或调整控件层级与窗口结构 |
| 开发者工具不显示 | 未启用 F12，或未绑定 DevTools 控件 | 调用 `SetEnableF12(true)`；离屏模式可调用 `SetDevToolsView()` 和 `AttachDevTools()` |
| macOS 提示找不到 CEF 框架 | `cef_binary` 目录不存在 | 将分发包放到与 `nim_duilib` 平级的 `cef_binary`，或设置 `-DCEF_ROOT` |
| Linux 提示找不到 `libcef.so` | 运行时目录或 rpath 不正确 | 将 `bin/libcef_linux` 随程序发布，设置 `LD_LIBRARY_PATH` 或配置 rpath |
| 程序退出时卡住或崩溃 | 没有关闭窗口关联的 Browser 对象 | 在 `OnPreCloseWindow` 中调用 `ProcessWindowCloseEvent(this)`，退出前调用 `UnInitialize()` |

---

## 7. 部署检查清单

发布带 CEF 的应用前，逐项确认：

- [ ] 可执行文件、CEF 运行时、duilib 库的架构一致（x86/x64/arm64）。
- [ ] Windows 已携带完整的 `bin/libcef_win[_109]/<arch>/`，不是只复制 `libcef.dll`。
- [ ] Linux 已携带 `bin/libcef_linux/`，并配置好动态库搜索路径。
- [ ] macOS `.app` 的 `Contents/Frameworks/` 中包含 Chromium Embedded Framework。
- [ ] `resources/` 位于可执行文件同级。
- [ ] CEF 缓存目录可写（默认 `${程序目录}/cef_cache/${appName}`）。
- [ ] 所有使用 CefControl 的窗口都在关闭前调用了 `ProcessWindowCloseEvent()`。
- [ ] 程序退出前只调用一次 `CefManager::UnInitialize()`。

---

## 附录 A：手动下载 libcef

> 正常使用 `build.py` 时不需要手工下载；以下链接仅用于离线构建或自定义集成。CEF 版本更新较快，若链接失效，请按相同版本号从 CEF 官方构建站点查找对应平台包。

### CEF 156（Windows 10 及以上）

- Windows x64：[cef_binary_156.0.14+chromium-156.0.8078.48_windows64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_windows64.tar.bz2)
- Windows x86：[cef_binary_156.0.14+chromium-156.0.8078.48_windows32](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_windows32.tar.bz2)
- Linux x64：[cef_binary_156.0.14+chromium-156.0.8078.48_linux64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_linux64.tar.bz2)
- Linux arm64：[cef_binary_156.0.14+chromium-156.0.8078.48_linuxarm64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_linuxarm64.tar.bz2)
- macOS x64：[cef_binary_156.0.14+chromium-156.0.8078.48_macosx64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_macosx64.tar.bz2)
- macOS arm64：[cef_binary_156.0.14+chromium-156.0.8078.48_macosarm64](https://cef-builds.spotifycdn.com/cef_binary_156.0.14%2Bg4fa4ab5%2Bchromium-156.0.8078.48_macosarm64.tar.bz2)

### CEF 109（支持 Windows 7）

- Windows x64：[cef_binary_109.1.18+gf1c41e4+chromium-109.0.5414.120_windows64](https://cef-builds.spotifycdn.com/cef_binary_109.1.18%2Bgf1c41e4%2Bchromium-109.0.5414.120_windows64.tar.bz2)
- Windows x86：[cef_binary_109.1.18+gf1c41e4+chromium-109.0.5414.120_windows32](https://cef-builds.spotifycdn.com/cef_binary_109.1.18%2Bgf1c41e4%2Bchromium-109.0.5414.120_windows32.tar.bz2)

---

## 相关文档

- [构建与运行快速上手](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Getting-Started.md)
- [CMake 快速上手](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Getting-Started-CMake.md)
- [部署说明](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Release-Deployment.md)
- [示例程序说明](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Examples.md)
- [CMake 选项说明](https://github.com/rhett-lee/nim_duilib/blob/main/cmake/README.md)

---

*本文档的权威版本以仓库文档为准：docs/CEF.md。若本文与仓库不一致，请以仓库为准。*

## 资源链接

- nim_duilib 代码库：https://github.com/rhett-lee/nim_duilib

nim_duilib 是基于 C++ 开发的跨平台界面库，源于经典 duilib 并做了深度优化与功能扩展，
支持 Windows / Linux / macOS / FreeBSD，Linux 侧覆盖 OpenEuler、OpenKylin、UbuntuKylin、
统信 UOS、中科方德、Ubuntu、Fedora、Debian 等发行版，专注于简化桌面应用的高效开发。
其设计融合 DirectUI 理念，通过 XML 描述界面布局，实现视觉与逻辑分离。
