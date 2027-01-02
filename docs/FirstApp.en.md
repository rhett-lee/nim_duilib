English | [简体中文](FirstApp.md)

> Last synced: 2026-12-30

# Your First App: From a Window to a Distributable Program

> Prerequisite: you have finished [Quick Start (Windows + Visual Studio)](Getting-Started.en.md) (or [Quick Start (CMake)](Getting-Started-CMake.en.md)) and `MyDuilibApp` shows an empty window.

This document extends `MyDuilibApp` into a small application: **an edit box, an "Add" button, a list, a "Clear" button, and a status line**, with Chinese/English and theme switching, and finally explains how to ship the program to other people. The code is small, but covers the main line of application development: **describe the UI in XML → find controls and bind events in C++ → read/write data → multi-language → package**.

For complete implementations, see `examples/basic` (minimal window), `examples/ListBox` (list and item template), and `examples/MultiLang` (language switching).

## Contents

- [0. Application Structure and the Two Integration Modes](#0-application-structure-and-the-two-integration-modes)
- [1. UI XML: Edit Box, Buttons and List](#1-ui-xml-edit-box-buttons-and-list)
- [2. C++: Find Controls, Bind Events, Read/Write Data](#2-c-find-controls-bind-events-readwrite-data)
- [3. Images and Icons](#3-images-and-icons)
- [4. Chinese/English Support](#4-chineseenglish-support)
- [5. Packaging and Distribution](#5-packaging-and-distribution)
- [6. Related Documents](#6-related-documents)

---

## 0. Application Structure and the Two Integration Modes

### 0.1 File Structure

The application itself only needs these files (`Getting-Started` already created the C++ entry and window class; this document modifies `MyDuilibForm.xml` and `MainForm.h/.cpp`, and adds the item template and two language part files):

```text
MyDuilibApp/
├── main.cpp              # Entry file (the cpp edited in Getting-Started; any file name works): wWinMain or cross-platform main
├── MainThread.h / .cpp   # UI main thread: initialize resources, create the main window, run the message loop
├── MainForm.h / .cpp     # Main window class: all application logic lives here
└── (UI resources, under resources/, next to the executable)
    ├── themes/default/my_duilib_app/MyDuilibForm.xml   # Main window UI
    ├── themes/default/my_duilib_app/task_item.xml      # List item template
    └── lang/zh_CN-app.txt, en_US-app.txt               # Application-specific multi-language text
```

> In the source-tree mode, `resources/` is `bin/resources/` in the repository; for the SDK mode see 0.2.

### 0.2 Source Tree vs SDK Package: the Application Code Is Identical

The application code (`MainThread`, `MainForm`, XML, language files) is **exactly the same** in both integration modes; only the project setup (headers, libraries, resources) differs:

| Scenario | Project setup | Notes |
| :--- | :--- | :--- |
| Source tree + Visual Studio | Reference the `duilib` project + import `BinCommonSettings.props` | See [Getting-Started.md](Getting-Started.en.md); the executable goes to the repository `bin/` |
| Source tree + CMake | `include(".../cmake/duilib_bin.cmake")` | See [Getting-Started-CMake.md](Getting-Started-CMake.en.md); the executable goes to the repository `bin/` |
| SDK package + CMake | `find_package(nim_duilib CONFIG REQUIRED)` | SDK's `lib/cmake/nim_duilib`; use `nim_duilib_copy_runtime()` to copy runtime files |
| SDK package + Visual Studio | Import `<SDK root>\msvc\nim_duilib.targets` at the end of `.vcxproj` | Configures include dirs, link libraries and runtime copying automatically |

A complete `CMakeLists.txt` for SDK + CMake (see [Release-Deployment.md](Release-Deployment.en.md) for getting the SDK):

```cmake
cmake_minimum_required(VERSION 3.25)
project(MyDuilibApp CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(MyDuilibApp
    main.cpp
    MainThread.cpp
    MainForm.cpp)

find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(MyDuilibApp PRIVATE nim_duilib::duilib)

# Copy runtime DLLs (DLL packages) next to the executable
nim_duilib_copy_runtime(MyDuilibApp)
```

With the SDK there are two ways to prepare resources; pick either:

- **Use the resources bundled with the SDK**: put the skin and language files from this document into the corresponding locations under the SDK's `bin/resources/` (or directly under `resources/` in the build output directory), and change `nim_duilib_copy_runtime(MyDuilibApp)` above to `nim_duilib_copy_runtime(MyDuilibApp RESOURCES)`;
- **Ship your own resources**: copy the SDK's `bin/resources/` to your project's `resources/` directory (delete the sample skins you do not need), and append the following post-build copy to `CMakeLists.txt`:

```cmake
add_custom_command(TARGET MyDuilibApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "$<TARGET_FILE_DIR:MyDuilibApp>/resources"
    COMMENT "Copying application resources")
```

> Remember one rule: **the program always looks for `resources/` next to the executable**, independent of the current working directory.

---

## 1. UI XML: Edit Box, Buttons and List

Replace `bin/resources/themes/default/my_duilib_app/MyDuilibForm.xml` with the following. All styles reuse built-in classes from `global.xml` (`window_title_bar`, `rich_edit_simple_border`, `btn_global_primary`, `btn_global`, `list`, etc.; see section 7.5 in [Global.md](Global.en.md) for the complete list):

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window size="640,480" min_size="480,360"
        caption="0,0,0,36" use_system_caption="false" snap_layout_menu="true" sys_menu="true" sys_menu_rect="0,0,36,36"
        shadow_type="default" shadow_snap="true"
        size_box="4,4,4,4" icon="public/caption/logo.ico" text_id="STRID_MY_TODO_TITLE">
    <VBox bkcolor="bg_window_main">
        <!-- Title bar -->
        <HBox class="window_title_bar">
            <HBox margin="0,0,30,0" valign="center" width="auto" height="auto" mouse_enabled="false">
                <Control class="title_bar_logo"/>
                <Label class="title_bar_title" text_id="STRID_MY_TODO_TITLE"/>
            </HBox>
            <Control mouse_enabled="false"/>
            <HBox margin="0,0,0,0" valign="center" width="auto" height="${SIZE_TITLEBAR_HEIGHT}">
                <Button class="btn_switch_theme" margin="0,2,0,2"/>
                <Button class="btn_switch_language" margin="0,2,0,2"/>
                <Button class="btn_window_fullscreen" margin="0,2,0,2"/>
                <Button class="btn_window_min" margin="0,2,0,2"/>
                <Box height="${SIZE_WND_BTN_HEIGHT}" width="${SIZE_WND_BTN_WIDTH}" margin="0,2,0,2">
                    <Button class="btn_window_max" margin="0"/>
                    <Button class="btn_window_restore" visible="false" margin="0"/>
                </Box>
                <Button class="btn_window_close" margin="0"/>
            </HBox>
        </HBox>

        <!-- Work area: input row, list, status text from top to bottom -->
        <VBox bkcolor="bg_container" width="stretch" height="stretch" padding="16,12,16,16" child_margin="10">
            <HBox width="stretch" height="32" child_margin="8">
                <RichEdit class="rich_edit_simple_border" name="edit_task" width="stretch" height="100%"
                          prompt_mode="true" prompt_text_id="STRID_MY_TODO_EDIT_PROMPT"/>
                <Button class="btn_global_primary" name="btn_add" width="88" height="100%" text_id="STRID_MY_TODO_ADD_BTN"/>
                <Button class="btn_global" name="btn_clear" width="88" height="100%" text_id="STRID_MY_TODO_CLEAR_BTN"/>
            </HBox>
            <VListBox class="list" name="list_tasks" width="stretch" height="stretch"/>
            <Label name="label_status" width="stretch" height="20"
                   text_align="left,vcenter" text_color="text_muted" font="system_regular_12"/>
        </VBox>
    </VBox>
</Window>
```

Key points:

- **`name` is how C++ finds a control** (`FindControl(_T("name"))`); names must be unique within one XML file. The `name`s inside the item template and inside the window have different scopes and may coincide;
- **The text input control is `RichEdit`**; there is no `Edit` node (see section 3.4 in [XmlNode.md](XmlNode.en.md));
- `btn_switch_theme` / `btn_switch_language` on the right side of the title bar are built-in button classes; `WindowImplBase` already binds their click handlers, so they work as soon as they are in the XML;
- The status label `label_status` **intentionally has no `text_id`**: its content is generated from the item count in code and must handle language switching itself (see section 4).

Then create the list item template `bin/resources/themes/default/my_duilib_app/task_item.xml`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window>
    <ListBoxItem class="list_item" height="36" width="stretch">
        <Label name="task_title" width="stretch" height="100%" margin="12,0,12,0"
               text_align="left,vcenter" single_line="true" end_ellipsis="true" font="system_regular_13"/>
    </ListBoxItem>
</Window>
```

Template rules (`GlobalManager::FillBoxWithCache`, same shape as `bin/resources/themes/default/list_box/item.xml`):

- The root node is `<Window>` (attributes are optional);
- The second-level node must be a container; its attributes are applied to the `ListBoxItem` passed from code, **the node itself is not created**;
- Third-level nodes (the `Label` here) are created and added as child controls.

After writing both XML files, run the static checker (`text_id` existence, color/font names, image existence, etc.):

```bash
python docs/Tools/lint_xml.py bin/resources/themes/default/my_duilib_app
```

---

## 2. C++: Find Controls, Bind Events, Read/Write Data

### 2.1 MainForm.h

```cpp
#ifndef EXAMPLES_MAIN_FORM_H_
#define EXAMPLES_MAIN_FORM_H_

// duilib
#include "duilib/duilib.h"

/** Implementation of the application's main window
*/
class MainForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;

public:
    MainForm();
    virtual ~MainForm() override;

    /** Called when the window is created; returns the window skin directory
    */
    virtual DString GetSkinFolder() override;

    /** Called when the window is created; returns the window skin XML file
    */
    virtual DString GetSkinFile() override;

    /** Initialization after the window has been created
    */
    virtual void OnInitWindow() override;

    /** Called after a language switch: text set via text_id in XML is refreshed
    *   by the framework, while text set in code must be re-assigned here
    */
    virtual bool OnLanguageChanged() override;

private:
    /** Click handler for the "Add" button (or pressing Enter in the edit box)
    */
    bool OnAddClick(const ui::EventArgs& args);

    /** Click handler for the "Clear" button
    */
    bool OnClearClick(const ui::EventArgs& args);

    /** Refresh the status label from the current number of list items
    */
    void UpdateStatusText();

private:
    ui::RichEdit* m_pEditTask;     // Edit box
    ui::ListBox* m_pListTasks;     // List
    ui::Label* m_pLabelStatus;     // Status label
};

#endif //EXAMPLES_MAIN_FORM_H_
```

### 2.2 MainForm.cpp

```cpp
#include "MainForm.h"

MainForm::MainForm():
    m_pEditTask(nullptr),
    m_pListTasks(nullptr),
    m_pLabelStatus(nullptr)
{
}

MainForm::~MainForm()
{
}

DString MainForm::GetSkinFolder()
{
    return _T("my_duilib_app");
}

DString MainForm::GetSkinFile()
{
    return _T("MyDuilibForm.xml");
}

void MainForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    //Find controls by their name in the XML; returns nullptr when not found, so always check
    m_pEditTask = dynamic_cast<ui::RichEdit*>(FindControl(_T("edit_task")));
    m_pListTasks = dynamic_cast<ui::ListBox*>(FindControl(_T("list_tasks")));
    m_pLabelStatus = dynamic_cast<ui::Label*>(FindControl(_T("label_status")));

    //Bind the click handler of the "Add" button
    ui::Button* pBtnAdd = dynamic_cast<ui::Button*>(FindControl(_T("btn_add")));
    if (pBtnAdd != nullptr) {
        pBtnAdd->AttachClick([this](const ui::EventArgs& args) {
            return OnAddClick(args);
            });
    }

    //Bind the click handler of the "Clear" button
    ui::Button* pBtnClear = dynamic_cast<ui::Button*>(FindControl(_T("btn_clear")));
    if (pBtnClear != nullptr) {
        pBtnClear->AttachClick([this](const ui::EventArgs& args) {
            return OnClearClick(args);
            });
    }

    //Pressing Enter in the edit box is equivalent to clicking "Add"
    if (m_pEditTask != nullptr) {
        m_pEditTask->AttachReturn([this](const ui::EventArgs& args) {
            return OnAddClick(args);
            });
    }

    UpdateStatusText();
}

bool MainForm::OnAddClick(const ui::EventArgs& /*args*/)
{
    if ((m_pEditTask == nullptr) || (m_pListTasks == nullptr)) {
        return true;
    }
    const DString text = m_pEditTask->GetText();
    if (text.empty()) {
        return true;
    }

    //Every list item is generated from the XML template task_item.xml
    ui::ListBoxItem* pItem = new ui::ListBoxItem(this);
    ui::GlobalManager::Instance().FillBoxWithCache(pItem, ui::FilePath(_T("my_duilib_app/task_item.xml")));

    //Find the label in the item template (use FindSubControl inside a container) and fill in the content
    ui::Label* pTitle = dynamic_cast<ui::Label*>(pItem->FindSubControl(_T("task_title")));
    if (pTitle != nullptr) {
        pTitle->SetText(text);
    }
    m_pListTasks->AddItem(pItem);

    //Clear the edit box and keep focus there for continuous input
    m_pEditTask->SetText(_T(""));
    m_pEditTask->SetFocus();
    UpdateStatusText();
    return true;
}

bool MainForm::OnClearClick(const ui::EventArgs& /*args*/)
{
    if (m_pListTasks != nullptr) {
        m_pListTasks->RemoveAllItems();
    }
    UpdateStatusText();
    return true;
}

bool MainForm::OnLanguageChanged()
{
    bool bRet = BaseClass::OnLanguageChanged();
    //text_id in XML has already been refreshed by the framework; refresh code-generated text here
    UpdateStatusText();
    return bRet;
}

void MainForm::UpdateStatusText()
{
    if (m_pLabelStatus == nullptr) {
        return;
    }
    const size_t nCount = (m_pListTasks != nullptr) ? m_pListTasks->GetItemCount() : 0;
    ui::GlobalManager& gm = ui::GlobalManager::Instance();
    DString text;
    if (nCount == 0) {
        text = gm.Lang().GetStringByID(_T("STRID_MY_TODO_EMPTY"));
    }
    else {
        const DString fmt = gm.Lang().GetStringByID(_T("STRID_MY_TODO_COUNT_FMT"));
        text = ui::StringUtil::Printf(fmt.c_str(), (int32_t)nCount);
    }
    m_pLabelStatus->SetText(text);
}
```

`MainThread` and the entry file need no changes. After building and running:

- Type text in the edit box and press Enter or click "Add": an item appears in the list and the status shows "N task(s)";
- Click "Clear": the list is emptied and the status returns to "No tasks yet";
- Click the language/theme buttons in the title bar: texts and colors switch immediately.

Key points:

- **Finding controls**: use `FindControl(name)` inside a window (`WindowImplBase`); inside a container (for example finding child controls in a list item template via `ListBoxItem`) use `FindSubControl(name)`;
- **Event callbacks**: `AttachClick` / `AttachReturn` callbacks have the signature `bool(const ui::EventArgs&)`; return `true` when handled. For more events and `AttachEvent`, see [Events.md](Events.en.md); simple actions can also be bound in XML with `<Event>` (see [XmlEvents.md](XmlEvents.en.md));
- **List containers**: `VListBox`, `HListBox`, `VTileListBox`, `VirtualVListBox`, etc. all derive from `ListBox`; use `ui::ListBox*` in C++. For large data sets, switch to the virtual variants such as `VirtualVListBox` (see `examples/VirtualListBox`);
- **Reading and setting text**: `GetText()` reads and `SetText()` sets; `prompt_text`/`prompt_text_id` on the edit box is placeholder text, not actual content;
- **Object lifetime**: list items created with `new ui::ListBoxItem(this)` are owned by the list container; `RemoveAllItems()` / `RemoveItem()` destroy them, so do not `delete` them yourself.

---

## 3. Images and Icons

Images in the UI are configured through control attributes such as `bkimage`, supporting SVG/PNG/JPG/GIF/BMP/ICO/WebP/APNG and more. Paths may be relative to the current XML file, relative to the resource root (such as `public/...`), or absolute. For example, add an icon to the left of the input row:

```xml
<HBox width="stretch" height="32" child_margin="8">
    <Control width="20" height="20" valign="center"
             bkimage="file='public/button/switch_lang.svg' width='20' height='20' svg_replace_colors='${SVG_COLOR_BORDER}'"/>
    <RichEdit class="rich_edit_simple_border" name="edit_task" width="stretch" height="100%"
              prompt_mode="true" prompt_text_id="STRID_MY_TODO_EDIT_PROMPT"/>
    ...
</HBox>
```

- **Prefer SVG**: scalable without loss; combine with `svg_replace_colors` to remap a color in the SVG to a theme color (such as `${SVG_COLOR_BORDER}`, `${SVG_COLOR_ACCENT}`), so one icon file works for both light and dark themes. See section 6.4 in [Global.md](Global.en.md);
- **Window icon**: `<Window icon="public/caption/logo.ico">` sets the title bar and taskbar icon; `.ico` supports `icon_size` selection;
- **Nine-patch stretching**: for bitmap backgrounds that need stretching (button/edit backgrounds), use `corner='4,4,4,4'` (left, top, right, bottom) to mark corners that must not stretch;
- Put your own images under `themes/default/my_duilib_app/` and reference them with `file='my_icon.svg'`; put shared images under `themes/default/public/` and reference them as `public/...`. For all image attributes and animations, see section 6 of [Global.md](Global.en.md).

---

## 4. Chinese/English Support

The XML above already uses `text_id` everywhere; only the language files are missing. Create two files under `bin/resources/lang/`:

```text
# zh_CN-app.txt
STRID_MY_TODO_TITLE       = 待办列表
STRID_MY_TODO_ADD_BTN     = 添加
STRID_MY_TODO_CLEAR_BTN   = 清空
STRID_MY_TODO_EDIT_PROMPT = 输入待办事项，回车或点“添加”
STRID_MY_TODO_EMPTY       = 还没有待办事项
STRID_MY_TODO_COUNT_FMT   = 共 %d 项
```

```text
# en_US-app.txt
STRID_MY_TODO_TITLE       = My Tasks
STRID_MY_TODO_ADD_BTN     = Add
STRID_MY_TODO_CLEAR_BTN   = Clear
STRID_MY_TODO_EDIT_PROMPT = Enter a task and press Enter or click Add
STRID_MY_TODO_EMPTY       = No tasks yet
STRID_MY_TODO_COUNT_FMT   = %d task(s)
```

Then add them to the include list of both main language files:

```text
# zh_CN.txt
INCLUDE_LANGUAGE_FILES = zh_CN-public.txt ; zh_CN-examples.txt ; zh_CN-app.txt

# en_US.txt
INCLUDE_LANGUAGE_FILES = en_US-public.txt ; en_US-examples.txt ; en_US-app.txt
```

Run the program again: the `btn_switch_language` button in the title bar opens the language menu and all text switches immediately. Text driven by `text_id` in XML refreshes automatically; `label_status` set in code is refreshed by `MainForm::OnLanguageChanged()`.

For the full mechanism (file format, precedence of `text` vs `text_id`, adding a language, default language selection, troubleshooting table), see the dedicated document: [Multi-Language (UI Text and Language Switching)](MultiLang.en.md).

---

## 5. Packaging and Distribution

### 5.1 Files to Ship at Runtime

| File/directory | When required | Notes |
| :--- | :--- | :--- |
| Application executable | Always | For example `MyDuilibApp.exe` |
| `resources/` (next to the exe) | Always | Themes, language files, fonts and images; the program reads `themes/default/global.xml` and `lang/` from here at startup |
| `duilib*.dll`, `turbojpeg.dll` | DLL mode only | Not needed for static builds (the default) |
| `SDL3.dll` | DLL packages using shared SDL3 on Windows | Static (non-DLL) builds use static SDL3 and do not need this DLL |
| `WebView2Loader.dll` | When using WebView2 and duilib was built with the dynamic loader (CMake/official SDK packages, MinGW packages) | Shipped in the package's `bin/` and copied by the integration layers; not needed with the static loader (native Visual Studio solution builds, both static-library and DLL modes); the system also needs the WebView2 Runtime |
| `libcef_win/<arch>/` or `libcef_win_109/<arch>/` | When using CEF | Copy the whole directory next to the exe; do not flatten it. Linux uses `libcef_linux/`; macOS ships it inside the `.app` |
| VC++ runtime | With `/MD` builds | Not needed with the default static runtime (`/MT`) |

Copy actions per build mode:

- **Source tree + Visual Studio**: output goes to the repository `bin\`, next to `bin\resources\`. To distribute, copy `MyDuilibApp.exe` (Debug builds are `MyDuilibApp_d.exe`) together with `bin\resources\`;
- **Source tree + CMake**: output goes to the repository `bin/`; likewise copy the executable and `bin/resources/`;
- **SDK + CMake**: `nim_duilib_copy_runtime(MyDuilibApp RESOURCES)` copies runtime DLLs and resources next to the executable; with the "ship your own resources" option, copy your `resources/` as shown by the `copy_directory` snippet in 0.2;
- **SDK + Visual Studio**: import `nim_duilib.targets` and set `NimDuilibCopyResources=1` in the project to copy `bin/resources/` as well.

### 5.2 Trimming Resources (Optional)

Keep the full `resources/` at first and trim only after everything works. At minimum keep:

- `themes/default/global.xml` (global fonts, colors and class definitions);
- `themes/default/public/` (shared images used by built-in controls);
- `themes/default/my_duilib_app/` (your own window and item XML);
- `themes/color_light/global.xml`, `themes/color_dark/global.xml` (color definitions for the light/dark themes);
- `lang/` (language files) and `fonts/` (font files).

Sample skin directories no longer used (such as `themes/default/basic`, `themes/default/controls`) may be removed; after each cleanup run `python docs/Tools/lint_xml.py` and start the program once to verify.

### 5.3 Pre-Distribution Checklist

1. Copy the executable and `resources/` into a brand-new empty directory (for example `D:\demo\`) and **start it from a different working directory** (`cd D:\` in a command prompt, then run `D:\demo\MyDuilibApp.exe`): the window, images and texts must all be correct;
2. Switch between light/dark themes and Chinese/English, then exercise add and clear once each; no blank items and no broken layout;
3. If distributing a DLL-mode package, make sure `duilib*.dll` sits next to the exe;
4. If the program crashes on startup or reports that `global.xml` cannot be read on the target machine, the cause is almost always a missing `resources/` next to the executable or a missing `themes/default/global.xml` inside it. For more symptoms and fixes, see section 6 "FAQ" in [Release-Deployment.md](Release-Deployment.en.md).

> For production publishing, upgrades and multi-platform distribution, see [Release-Deployment.md](Release-Deployment.en.md). The packaging tooling (`pack.py` / `release.py`) is for maintaining SDK release packages and is not needed by ordinary applications.

---

## 6. Related Documents

- [Quick Start (Windows + Visual Studio)](Getting-Started.en.md) / [Quick Start (CMake)](Getting-Started-CMake.en.md): set up a project and run the first window
- [Multi-Language (UI Text and Language Switching)](MultiLang.en.md): language file format, switching languages, adding a language
- [Containers and Layouts](Box.en.md), [Control Reference](Control.en.md), [Events Guide](Events.en.md), [Global Styles](Global.en.md): look up attributes and APIs
- [XML Events](XmlEvents.en.md) and [XML Editing Helper Tools](XmlTools.en.md): bind simple events in XML, static checks and editor completion
- [Theme](Theme.en.md), [Theme Color Specification](ThemeColor.en.md): custom colors and light/dark themes
- [SDK Guide](Release-Deployment.en.md): SDK integration, runtime deployment and FAQ
- [Sample Programs](Examples.en.md): pick more samples by goal (tables, trees, rich text, CEF/WebView2, chat UI, etc.)
