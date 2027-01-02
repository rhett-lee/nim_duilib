# TrayIcon 接口与 SDL/Windows 实现审查报告

## 1. 审查范围

- 头文件：`duilib/Utils/TrayIcon.h`
- 公共基类实现：`duilib/Utils/TrayIcon.cpp`
- Windows 原生实现：`duilib/Utils/TrayIcon_Windows.cpp`（`DUILIB_BUILD_FOR_WIN && !DUILIB_BUILD_FOR_SDL`）
- SDL 实现：`duilib/Utils/TrayIcon_SDL.cpp`（`DUILIB_BUILD_FOR_SDL`，包含 Windows + SDL 构建）
- 对照参考：
  - SDL 源码 `E:\develop\SDL\include\SDL3\SDL_tray.h`
  - SDL 托盘实现 `E:\develop\SDL\src\tray\`（Windows/Cocoa/Unix 后端）
  - Windows API：`Shell_NotifyIcon`、`NOTIFYICONDATA`、`LoadImage`/`LoadIcon`/`DestroyIcon`、`TaskbarCreated`
- 审查方式：静态审查接口设计与两套实现，并与当前 SDL 3.6 接口、Win32 文档行为逐项对照

## 2. 总体结论

接口抽象整体合理：`Create` 工厂 + 薄封装 + 统一的消息回调，能够覆盖托盘图标的主要使用场景。主要问题集中在三类：

1. **平台能力差异没有在接口层表达**：SDL 与 Windows 原生支持的消息集、气泡行为、线程约束不同，但头文件注释与接口没有完整描述。
2. **生命周期和状态语义不严谨**：`Hide`/`Show`/`Remove` 的状态更新与返回值、隐藏期间的 `SetIcon`/`SetTooltip`、`Remove` 后能否继续调用等，两套实现不一致。
3. **实现层存在若干真实缺陷**：SDL 隐藏托盘可能触发 `SDL_EVENT_QUIT`；Windows 未处理 `TaskbarCreated`；Windows 对共享图标调用 `DestroyIcon`。

## 3. 高优先级缺陷

### 3.1 SDL 的 `Hide()` 通过销毁托盘实现，可能触发 SDL 自动退出（高，已修复）

- 位置：`duilib/Utils/TrayIcon_SDL.cpp` 的 `TrayIconImpl::Hide()`、`Show()`
- 现象：
  - `Hide()` 调用 `SDL_DestroyTray`，而 SDL 的 `SDL_DestroyTray` 会走 `SDL_UnregisterTray`；
  - `SDL_UnregisterTray`（`src/tray/SDL_tray_utils.c`）在“最后一个托盘被销毁 + 没有可见顶层窗口 + `SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE`（默认 true）”时会调用 `SDL_SendQuit()`；
  - duilib 隐藏窗口使用 `SDL_HideWindow`（`NativeWindow_SDL.cpp` 的 `ShowWindow` 实现），窗口带 `SDL_WINDOW_HIDDEN` 标记，正好落入“没有可见顶层窗口”的条件。
- 影响：用户把窗口隐藏到托盘后，如果程序再调用 `Hide()`（或 `Remove()`，析构也会调用），消息循环会收到 `SDL_EVENT_QUIT` 而直接退出。
- 建议：SDL 3.6 已提供 `SDL_SetTrayVisible`/`SDL_GetTrayVisible`，各后端均已实现。`Hide()`/`Show()` 应改为调用这两个接口，而不是销毁/重建托盘：

```cpp
bool TrayIconImpl::Hide()
{
    if (m_sdlTray == nullptr) {
        return false;
    }
    if (!SDL_SetTrayVisible(m_sdlTray, false)) {
        return false;
    }
    m_bHidden = true;
    return true;
}
```

`Show()` 同理。该改法还能避免隐藏/显示后托盘顺序变化、隐藏期间 `SetIcon`/`SetTooltip` 失效等问题。`Remove()` 仍可销毁托盘释放资源，但应在文档中说明其副作用，并建议只在退出流程中调用。

**修复结果**：`Hide()`/`Show()` 已改用 `SDL_SetTrayVisible`，不再销毁/重建托盘；`IsTrayVisible()` 改为通过 `SDL_GetTrayVisible` 查询真实状态。

### 3.2 Windows 实现未处理 `TaskbarCreated` 消息（高，已修复）

- 位置：`duilib/Utils/TrayIcon_Windows.cpp` 的 `TrayIconWndProc`
- 现象：未注册 `RegisterWindowMessage(_T("TaskbarCreated"))`。Windows Explorer 重启后会广播该消息，应用必须重新执行 `NIM_ADD`（以及 `NIM_SETVERSION`），否则托盘图标永久消失。
- 对照：SDL 的 Windows 后端内部已经处理了该消息（`src/tray/windows/SDL_tray.c`），原生实现缺失。
- 建议：
  - 首次初始化时注册 `TaskbarCreated` 消息 ID；
  - 在窗口过程中收到该消息时，若托盘处于显示状态则重新 `NIM_ADD` 并 `NIM_SETVERSION`；
  - 若采用 `NIS_HIDDEN` 实现隐藏，重新添加时保持隐藏状态。

**修复结果**：`Initialize` 中注册 `TaskbarCreated` 消息；窗口过程收到该消息且托盘未隐藏时重新执行 `NIM_ADD`。同时将消息窗口从 `HWND_MESSAGE` 改为不可见的顶层窗口，原因是消息窗口收不到 `TaskbarCreated` 广播。

### 3.3 Windows 对共享图标调用 `DestroyIcon`（高，已修复）

- 位置：`duilib/Utils/TrayIcon_Windows.cpp` 的 `LoadIconFromFile`、`Initialize`、`SetIcon`、`Remove`
- 现象：
  - `LoadImage(..., LR_SHARED)` 返回的是共享图标；
  - 图标加载失败时 `LoadIcon(nullptr, IDI_APPLICATION)` 同样是共享图标；
  - `SetIcon`、`Remove`、析构函数中无条件调用 `DestroyIcon`。
- 依据：MSDN `DestroyIcon` 明确说明“不要销毁共享图标”，`LoadIcon` 和带 `LR_SHARED` 的 `LoadImage` 得到的图标都不应销毁。只有 `CreateIconsFromData` 返回的图标归调用方所有。
- 建议：增加图标所有权标记（如 `m_bIconOwned`），仅对自有图标调用 `DestroyIcon`；或统一改为加载后 `CopyIcon`，明确由调用方管理生命周期。

**修复结果**：新增 `m_bIconOwned` 标记和 `DestroyCurrentIcon()`：`LoadImage(..., LR_SHARED)`、`LoadIcon(IDI_APPLICATION)` 等共享图标不再销毁；仅 `CreateIconsFromData` 创建的图标调用 `DestroyIcon`。

## 4. 中优先级问题

### 4.1 `Hide`/`Show` 在 API 成功前修改状态（中，已修复）

- 位置：Windows `Hide()`/`Show()`；SDL `Show()`
- 现象：先修改 `m_bHidden`，再调用底层接口；当 `Shell_NotifyIcon` 或 `SDL_CreateTrayWithProperties` 失败时，`IsTrayVisible()` 会与实际状态相反。
- 建议：在底层调用成功后再更新状态；失败时保持原状态并返回 false。
- 修复结果：SDL 与 Windows 的 `Hide()`/`Show()` 均已改为在底层接口成功后才更新 `m_bHidden`。

### 4.2 `Remove()` 后对象状态未定义，两平台行为不一致（中，已修复）

- 现象：
  - Windows：`Remove()` 已销毁 `m_hIcon`，之后再 `Show()` 会用空图标执行 `NIM_ADD`，行为未定义；
  - SDL：`Remove()` 清空了图标表面，再 `Show()` 会用默认图标重建托盘。
- 建议：增加 `m_bRemoved`/`IsValid()`，明确 `Remove` 为终结操作（后续调用返回 false）；或在头文件中明确“`Remove` 后不可再 `Show`”。
- 修复结果：两套实现均增加 `m_bRemoved`；`Remove()` 成功后 `SetIcon`/`SetTooltip`/`Hide`/`Show`/`ShowBalloon` 返回 false，重复 `Remove()` 返回 true；`GetTrayHandle()` 返回 nullptr。`TrayIcon.h` 已补充相应说明。

### 4.3 隐藏期间 `SetIcon`/`SetTooltip` 行为不一致（中，已修复）

- SDL：此前因 `Hide()` 销毁了托盘，`SetIcon`/`SetTooltip` 直接返回 false，且不会缓存新值；改用 `SDL_SetTrayVisible` 后托盘在隐藏期间仍然有效，`SetIcon`/`SetTooltip` 可正常工作；
- Windows：会缓存新值但 `NIM_MODIFY` 返回 false。
- 修复结果：Windows 在隐藏期间调用 `SetIcon`/`SetTooltip` 时只更新缓存并返回 true，重新 `Show()` 后生效；SDL 因托盘仍然存在可直接生效。`TrayIcon.h` 已补充“隐藏期间缓存、显示后生效”的说明。

### 4.4 `ShowBalloon` 跨平台语义不一致（中，已处理：文档明确差异）

- Windows：隐藏时直接返回 false；气泡被点击会上报 `kShowBalloon`；`timeoutMs` 近似生效但系统会限制范围；
- SDL：隐藏时仍能弹出系统通知；没有点击回调；`timeoutMs` 不生效。
- 建议：在头文件中把以下能力差异写清楚：
  - 是否要求托盘可见；
  - 是否支持点击回调；
  - `timeoutMs` 在哪些实现中生效；
  - macOS 需要 `*.app`、Linux/FreeBSD 需要通知守护进程等平台限制。
- 可选：SDL 路径首次显示通知前调用 `SystemNotification::RequestPermission()`（macOS 首次通知可能需要）。
- 修复结果：`TrayIcon.h` 的 `ShowBalloon` 注释已按平台列出差异（Windows 原生要求托盘可见并支持点击回调；SDL 实现隐藏时仍可显示、无点击回调、`timeoutMs` 不生效），并修正了原“非Windows平台”的表述。

### 4.5 Windows 右键可能重复上报（中低，已修复）

- 位置：`TrayIconWndProc` 中 `WM_RBUTTONUP` 与 `WM_CONTEXTMENU` 均触发 `kRightClick`
- 现象：当前默认版本下通常只收到 `WM_RBUTTONUP`，但若系统行为变化或以后启用 `NOTIFYICON_VERSION_4`，一次右键可能收到两次回调。
- 建议：增加状态去重，或在版本语义明确后只保留一种消息路径。
- 修复结果：通过 `NIM_SETVERSION(NOTIFYICON_VERSION)` 固定经典回调语义，并移除 `WM_CONTEXTMENU` 分支，右键点击只由 `WM_RBUTTONUP` 上报。

### 4.6 Windows 未显式 `NIM_SETVERSION`，键盘激活时菜单坐标不准（中，已修复）

- 现象：
  - 未调用 `NIM_SETVERSION` 时，回调语义依赖系统默认（经典 v1/0）行为，鼠标消息、双击、`WM_MOUSEMOVE` 等能力没有被显式固定；
  - 键盘访问托盘菜单（Shift+F10）时，`GetCursorPos` 得到的是鼠标位置，不是托盘图标位置，右键菜单会弹在错误位置。
- 建议：
  - 显式调用 `NIM_SETVERSION(NOTIFYICON_VERSION)`（3）固定经典消息语义；
  - 或升级 `NOTIFYICON_VERSION_4`，改用 `NIN_SELECT`/`NIN_KEYSELECT` 并重写消息处理（但 v4 下没有双击和鼠标移动消息）；
  - 键盘场景使用 `Shell_NotifyIconGetRect` 计算图标矩形定位菜单；SDL 侧对应 `SDL_GetTrayIconRect`，可作为可选接口补充。
- 修复结果：每次 `NIM_ADD` 成功后调用 `NIM_SETVERSION(NOTIFYICON_VERSION)` 固定经典语义；新增 `GetTrayIconRect()`（动态加载 `Shell_NotifyIconGetRect`），当点击消息的光标位置不在托盘图标矩形内时（通常是键盘激活），改用图标位置作为回调坐标。

### 4.7 头文件平台能力注释不准确（中低，已修复）

- 位置：`TrayIcon.h` 的 `TrayIconMessageType`、`ShowBalloon`
- 现象：注释写“非 Windows 平台，使用 SDL 时，无此消息”，但当前仓库的 `--sdl` 构建是 **Windows + SDL**，同样没有 `kLeftDoubleClick`、`kRightDoubleClick`、`kMouseMove`、`kShowBalloon`。
- 建议：改为“使用 SDL 实现时（包括 Windows 上的 SDL 构建）无此消息”；`ShowBalloon` 的 `timeoutMs` 说明同理。
- 修复结果：`TrayIconMessageType` 各消息注释、`ShowBalloon` 的参数说明均已改为“使用 SDL 实现时”，不再使用“非 Windows 平台”的表述。

## 5. 接口设计改进建议

1. **线程模型**（已完成）：SDL 的 `SDL_CreateTrayWithProperties` 内部要求主线程；Windows 要求创建线程有消息循环。已在 `TrayIcon` 类注释中明确所有接口与回调的运行线程；SDL 实现的 `Create` 增加 `ASSERT(SDL_IsMainThread())`。
2. **生命周期**（已完成）：增加内部 `m_bRemoved`，明确 `Remove` 后对象不可再使用；`TrayIcon.h` 已补充说明。
3. **能力查询**（已完成）：增加 `static bool TrayIcon::IsMessageSupported(TrayIconMessageType)`，使用 SDL 实现时仅单击类消息返回 true。
4. **补充图标矩形接口**（已完成）：新增 `virtual bool GetTrayRect(UiRect&) const`；SDL 使用 `SDL_GetTrayIconRect`，Windows 使用 `Shell_NotifyIconGetRect`。
5. **回调内自毁约束**（已完成）：在回调类型、类注释和 `SetMessageCallback` 中明确“回调同步调用，禁止在回调中销毁 `TrayIcon` 对象”。
6. **次级清理项**（已完成）：
   - 移除 SDL 实现中未使用的 `m_pWindow`；
   - Windows 的 `m_nextID` 改为 `std::atomic<UINT>`；
   - Windows 窗口类名改为包含模块句柄的唯一名称，避免与同进程其他模块冲突。

## 6. 建议修复顺序

1. SDL `Hide`/`Show` 改用 `SDL_SetTrayVisible`/`SDL_GetTrayVisible`（消除误退出、统一隐藏期间行为）。**已完成**
2. Windows 处理 `TaskbarCreated`，并修正图标所有权。**已完成**
3. Windows 显式 `NIM_SETVERSION`，并用 `Shell_NotifyIconGetRect` 修正键盘菜单坐标。**已完成**
4. 修正状态更新顺序与 `Remove` 生命周期语义。**已完成**
5. 更新 `TrayIcon.h` 的能力说明、线程模型与平台差异注释。**已完成**

## 7. 修复记录与验证

修复日期：2026-12-07

修改文件：

- `duilib/Utils/TrayIcon.h`
- `duilib/Utils/TrayIcon.cpp`
- `duilib/Utils/TrayIcon_SDL.cpp`
- `duilib/Utils/TrayIcon_Windows.cpp`
- `docs/misc/TrayIcon接口与实现审查报告.md`（本文档）

高优先级缺陷修复状态：

| 缺陷 | 状态 | 修改要点 |
| --- | --- | --- |
| 3.1 SDL `Hide()` 可能触发 `SDL_EVENT_QUIT` | 已修复 | `Hide`/`Show` 改用 `SDL_SetTrayVisible`，`IsTrayVisible` 改用 `SDL_GetTrayVisible` |
| 3.2 Windows 未处理 `TaskbarCreated` | 已修复 | 注册并处理 `TaskbarCreated`；消息窗口改为不可见顶层窗口以接收广播 |
| 3.3 Windows 共享图标被 `DestroyIcon` | 已修复 | 新增 `m_bIconOwned` 与 `DestroyCurrentIcon()`，仅释放自建图标 |

中优先级问题修复状态：

| 问题 | 状态 | 修改要点 |
| --- | --- | --- |
| 4.1 `Hide`/`Show` 先改状态后调 API | 已修复 | 两平台均在底层调用成功后才更新 `m_bHidden` |
| 4.2 `Remove` 后对象状态未定义 | 已修复 | 增加 `m_bRemoved`；`Remove` 为终结操作，重复调用返回 true |
| 4.3 隐藏期间 `SetIcon`/`SetTooltip` 不一致 | 已修复 | Windows 隐藏时缓存新值并返回 true，显示后生效；SDL 托盘在隐藏期间仍有效 |
| 4.4 `ShowBalloon` 跨平台语义不一致 | 已明确文档差异 | `TrayIcon.h` 按平台说明可见性要求、点击回调与 `timeoutMs` 是否生效 |
| 4.5 Windows 右键可能重复上报 | 已修复 | 固定 `NIM_SETVERSION(NOTIFYICON_VERSION)`，移除 `WM_CONTEXTMENU` 分支，仅由 `WM_RBUTTONUP` 上报 |
| 4.6 未显式 `NIM_SETVERSION`，键盘激活坐标不准 | 已修复 | 每次 `NIM_ADD` 后设置版本；新增 `GetTrayIconRect()`，键盘激活时用图标矩形定位 |
| 4.7 头文件能力注释不准确 | 已修复 | 统一改为“使用 SDL 实现时”，并补充隐藏期间缓存、`Remove` 生命周期等说明 |

接口设计改进：

| 改进项 | 状态 | 修改要点 |
| --- | --- | --- |
| 线程模型说明与断言 | 已完成 | `TrayIcon` 类注释明确线程模型；SDL `Create` 增加 `ASSERT(SDL_IsMainThread())` |
| 生命周期 | 已完成 | 内部 `m_bRemoved`，`Remove` 后对象失效 |
| 能力查询 | 已完成 | 新增 `TrayIcon::IsMessageSupported()` |
| 图标矩形接口 | 已完成 | 新增 `GetTrayRect()`，SDL/Windows 分别使用系统接口获取 |
| 回调内自毁约束 | 已完成 | 回调与类注释中明确禁止在回调中销毁对象 |
| 次级清理项 | 已完成 | 移除未用成员、`m_nextID` 原子化、窗口类名唯一化 |

构建验证：

- Windows 原生 Debug（`python3 build/build.py --config Debug --no-sdl`）：通过
- Windows + SDL Debug（`python3 build/build.py --config Debug --sdl`）：通过
