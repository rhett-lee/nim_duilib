简体中文 | [English](FirstApp.en.md)

# 第一个应用：从窗口到可分发程序

> 前置：已完成 [快速上手（Windows + Visual Studio）](Getting-Started.md)（或 [快速上手（CMake）](Getting-Started-CMake.md)），`MyDuilibApp` 能弹出一个空窗口。

本文在 `MyDuilibApp` 的基础上继续做一个小应用：**输入框 + “添加”按钮 + 列表 + “清空”按钮 + 底部状态文本**，并支持中英文和主题切换，最后说明如何把程序分发给别人。代码量很小，但覆盖了应用开发的主线：**XML 描述界面 → C++ 找控件、绑事件 → 读写数据 → 多语言 → 打包**。

完整实现可对照 `examples/basic`（最小窗口）、`examples/ListBox`（列表与列表项模板）、`examples/MultiLang`（语言切换）。

## 目录

- [0. 应用结构与两条接入方式](#0-应用结构与两条接入方式)
- [1. 界面 XML：输入框、按钮与列表](#1-界面-xml输入框按钮与列表)
- [2. C++：找控件、绑事件、读写数据](#2-c找控件绑事件读写数据)
- [3. 图片与图标](#3-图片与图标)
- [4. 支持中英文](#4-支持中英文)
- [5. 打包与分发](#5-打包与分发)
- [6. 相关文档](#6-相关文档)

---

## 0. 应用结构与两条接入方式

### 0.1 文件结构

应用自身只有这些文件（`Getting-Started` 已经建好了 C++ 入口与窗口类，本文修改 `MyDuilibForm.xml`、`MainForm.h/.cpp`，并新增列表项模板与两个语言分片文件）：

```text
MyDuilibApp/
├── main.cpp              # 入口文件（Getting-Started 中改过的那个 cpp，文件名不限）：wWinMain 或跨平台 main
├── MainThread.h / .cpp   # UI 主线程：初始化资源、创建主窗口、进入消息循环
├── MainForm.h / .cpp     # 主窗口类：本应用的全部业务代码
└── (界面资源，放在 resources/ 下，与可执行文件同级)
    ├── themes/default/my_duilib_app/MyDuilibForm.xml   # 主窗口界面
    ├── themes/default/my_duilib_app/task_item.xml      # 列表项模板
    └── lang/zh_CN-app.txt、en_US-app.txt               # 应用自己的多语言文本
```

> 源码树方式下 `resources/` 就是仓库里的 `bin/resources/`；SDK 方式下见 0.2 的说明。

### 0.2 源码树与 SDK 包：应用代码完全相同

应用层代码（`MainThread`、`MainForm`、XML、语言文件）在两种接入方式下**一字不改**，区别只在工程如何找到头文件、库与资源：

| 场景 | 工程方式 | 说明 |
| :--- | :--- | :--- |
| 源码树 + Visual Studio | 引用 `duilib` 项目 + 导入 `BinCommonSettings.props` | 见 [Getting-Started.md](Getting-Started.md)，程序输出到仓库 `bin/` |
| 源码树 + CMake | `include(".../cmake/duilib_bin.cmake")` | 见 [Getting-Started-CMake.md](Getting-Started-CMake.md)，程序输出到仓库 `bin/` |
| SDK 包 + CMake | `find_package(nim_duilib CONFIG REQUIRED)` | SDK 的 `lib/cmake/nim_duilib`，用 `nim_duilib_copy_runtime()` 复制运行期文件 |
| SDK 包 + Visual Studio | `.vcxproj` 末尾导入 `<SDK根>\msvc\nim_duilib.targets` | 会自动配置包含目录、链接库与运行期复制 |

SDK 包 + CMake 的完整 `CMakeLists.txt` 示例（SDK 的安装与获取见 [Release-Deployment.md](Release-Deployment.md)）：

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

# 把运行期 DLL（DLL 包）复制到可执行文件同级
nim_duilib_copy_runtime(MyDuilibApp)
```

SDK 方式下资源的准备有两种做法，任选一种：

- **使用 SDK 自带的主题资源**：把本文的皮肤与语言文件放到 SDK 的 `bin/resources/` 对应位置（或直接放到构建输出目录的 `resources/` 下），并将上面的 `nim_duilib_copy_runtime(MyDuilibApp)` 改为 `nim_duilib_copy_runtime(MyDuilibApp RESOURCES)`；
- **应用自带资源**：把 SDK 的 `bin/resources/` 复制为工程的 `resources/` 目录（删掉用不到的示例皮肤），在 `CMakeLists.txt` 末尾追加构建后复制：

```cmake
add_custom_command(TARGET MyDuilibApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "$<TARGET_FILE_DIR:MyDuilibApp>/resources"
    COMMENT "Copying application resources")
```

> 记住一条规则：**程序总是按可执行文件所在目录查找 `resources/`**，与当前工作目录无关。

---

## 1. 界面 XML：输入框、按钮与列表

把 `bin/resources/themes/default/my_duilib_app/MyDuilibForm.xml` 替换为下面的内容。界面样式全部复用 `global.xml` 的内置 Class（`window_title_bar`、`rich_edit_simple_border`、`btn_global_primary`、`btn_global`、`list` 等，完整清单见 [Global.md](Global.md) 7.5 节）：

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window size="640,480" min_size="480,360"
        caption="0,0,0,36" use_system_caption="false" snap_layout_menu="true" sys_menu="true" sys_menu_rect="0,0,36,36"
        shadow_type="default" shadow_snap="true"
        size_box="4,4,4,4" icon="public/caption/logo.ico" text_id="STRID_MY_TODO_TITLE">
    <VBox bkcolor="bg_window_main">
        <!-- 标题栏 -->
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

        <!-- 工作区域：从上到下依次是输入行、列表、状态文本 -->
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

几个要点：

- **`name` 是 C++ 中找到控件的唯一依据**（`FindControl(_T("name"))`），同一个 XML 内不能重名，列表项模板中的 `name` 与窗口中的 `name` 作用域不同，可以重名；
- **文本输入控件是 `RichEdit`**，不存在 `Edit` 节点（见 [XmlNode.md](XmlNode.md) 3.4 节）；
- 标题栏右侧的 `btn_switch_theme` / `btn_switch_language` 是内置按钮 Class，`WindowImplBase` 已经为它们绑定了点击事件，放进 XML 就能用；
- 底部状态文本 `label_status` **故意不写 `text_id`**：它的内容由代码按列表项数量动态生成，需要自己处理语言切换（见第 4 节）。

再新建列表项模板 `bin/resources/themes/default/my_duilib_app/task_item.xml`：

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window>
    <ListBoxItem class="list_item" height="36" width="stretch">
        <Label name="task_title" width="stretch" height="100%" margin="12,0,12,0"
               text_align="left,vcenter" single_line="true" end_ellipsis="true" font="system_regular_13"/>
    </ListBoxItem>
</Window>
```

模板的约定（`GlobalManager::FillBoxWithCache`，与 `bin/resources/themes/default/list_box/item.xml` 同构）：

- 根节点写 `<Window>`（可以不写属性）；
- 第二级节点必须是容器，它的属性会套用到代码中传入的 `ListBoxItem` 上，**它本身不会被创建**；
- 第三级节点（这里的 `Label`）会作为子控件创建并填充。

写完后可以用工具静态检查这两个 XML（`text_id` 是否存在、颜色/字体名是否合法、图片是否存在等）：

```bash
python docs/Tools/lint_xml.py bin/resources/themes/default/my_duilib_app
```

---

## 2. C++：找控件、绑事件、读写数据

### 2.1 MainForm.h

```cpp
#ifndef EXAMPLES_MAIN_FORM_H_
#define EXAMPLES_MAIN_FORM_H_

// duilib
#include "duilib/duilib.h"

/** 应用程序的主窗口实现
*/
class MainForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;

public:
    MainForm();
    virtual ~MainForm() override;

    /** 创建窗口时被调用，返回窗口皮肤目录
    */
    virtual DString GetSkinFolder() override;

    /** 创建窗口时被调用，返回窗口皮肤 XML 描述文件
    */
    virtual DString GetSkinFile() override;

    /** 窗口创建完成后的初始化
    */
    virtual void OnInitWindow() override;

    /** 语言切换后调用：XML 中 text_id 的文本由框架自动刷新，
    *   代码里设置的文本需要在这里重新赋值
    */
    virtual bool OnLanguageChanged() override;

private:
    /** 点击“添加”按钮（或在输入框按回车）
    */
    bool OnAddClick(const ui::EventArgs& args);

    /** 点击“清空”按钮
    */
    bool OnClearClick(const ui::EventArgs& args);

    /** 按当前列表项数量刷新底部状态文本
    */
    void UpdateStatusText();

private:
    ui::RichEdit* m_pEditTask;     // 输入框
    ui::ListBox* m_pListTasks;     // 列表
    ui::Label* m_pLabelStatus;     // 底部状态文本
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

    //按 XML 中的 name 找到控件；找不到时返回 nullptr，必须判空
    m_pEditTask = dynamic_cast<ui::RichEdit*>(FindControl(_T("edit_task")));
    m_pListTasks = dynamic_cast<ui::ListBox*>(FindControl(_T("list_tasks")));
    m_pLabelStatus = dynamic_cast<ui::Label*>(FindControl(_T("label_status")));

    //绑定“添加”按钮的点击事件
    ui::Button* pBtnAdd = dynamic_cast<ui::Button*>(FindControl(_T("btn_add")));
    if (pBtnAdd != nullptr) {
        pBtnAdd->AttachClick([this](const ui::EventArgs& args) {
            return OnAddClick(args);
            });
    }

    //绑定“清空”按钮的点击事件
    ui::Button* pBtnClear = dynamic_cast<ui::Button*>(FindControl(_T("btn_clear")));
    if (pBtnClear != nullptr) {
        pBtnClear->AttachClick([this](const ui::EventArgs& args) {
            return OnClearClick(args);
            });
    }

    //在输入框按回车，等同于点击“添加”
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

    //每个列表项都由 XML 模板 task_item.xml 生成
    ui::ListBoxItem* pItem = new ui::ListBoxItem(this);
    ui::GlobalManager::Instance().FillBoxWithCache(pItem, ui::FilePath(_T("my_duilib_app/task_item.xml")));

    //找到列表项模板中的文字控件（容器内查找用 FindSubControl），填入内容
    ui::Label* pTitle = dynamic_cast<ui::Label*>(pItem->FindSubControl(_T("task_title")));
    if (pTitle != nullptr) {
        pTitle->SetText(text);
    }
    m_pListTasks->AddItem(pItem);

    //清空输入框，并把焦点留在输入框里，方便连续输入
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
    //XML 里的 text_id 已经由框架刷新，这里刷新代码生成的文本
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

`MainThread` 和入口文件不需要修改。编译运行后：

- 在输入框输入文字，回车或点“添加”，列表中出现一项，底部状态变为“共 N 项”；
- 点“清空”，列表清空，状态变回“还没有待办事项”；
- 点标题栏的语言/主题按钮，界面文本与颜色立即切换。

要点说明：

- **查找控件**：在窗口（`WindowImplBase`）中用 `FindControl(name)`；在容器内部（例如列表项 `ListBoxItem` 中查找模板里的子控件）用 `FindSubControl(name)`；
- **事件回调**：`AttachClick` / `AttachReturn` 的回调签名为 `bool(const ui::EventArgs&)`，返回 `true` 表示已处理；更多事件与 `AttachEvent` 等用法见 [Events.md](Events.md)，也可以在 XML 里用 `<Event>` 直接绑定简单动作（见 [XmlEvents.md](XmlEvents.md)）；
- **列表容器**：`VListBox`、`HListBox`、`VTileListBox`、`VirtualVListBox` 等都是从 `ListBox` 派生，C++ 中统一用 `ui::ListBox*` 接收；数据量大时改用虚表版本 `VirtualVListBox`（见 `examples/VirtualListBox`）；
- **读取与设置文本**：`GetText()` 读取、`SetText()` 设置；输入框的 `prompt_text`/`prompt_text_id` 是占位提示，不是实际内容；
- **对象生命周期**：`new ui::ListBoxItem(this)` 创建的列表项由列表容器接管，`RemoveAllItems()` / `RemoveItem()` 会负责销毁，不要自己 `delete`。

---

## 3. 图片与图标

界面里的图片统一通过控件的 `bkimage` 等属性配置，支持 SVG/PNG/JPG/GIF/BMP/ICO/WebP/APNG 等格式，路径可以是相对当前 XML 目录、相对资源根目录（如 `public/...`）或绝对路径。例如在输入行左侧加一个图标：

```xml
<HBox width="stretch" height="32" child_margin="8">
    <Control width="20" height="20" valign="center"
             bkimage="file='public/button/switch_lang.svg' width='20' height='20' svg_replace_colors='${SVG_COLOR_BORDER}'"/>
    <RichEdit class="rich_edit_simple_border" name="edit_task" width="stretch" height="100%"
              prompt_mode="true" prompt_text_id="STRID_MY_TODO_EDIT_PROMPT"/>
    ...
</HBox>
```

- **优先使用 SVG**：缩放不失真；配合 `svg_replace_colors` 可以把 SVG 里的某个颜色替换成主题色（如 `${SVG_COLOR_BORDER}`、`${SVG_COLOR_ACCENT}`），一份图标文件即可适配浅色/深色主题，写法见 [Global.md](Global.md) 6.4 节；
- **窗口图标**：`<Window icon="public/caption/logo.ico">` 指定标题栏与任务栏图标，`.ico` 可用 `icon_size` 选择尺寸；
- **九宫格拉伸**：按钮/输入框背景这类需要拉伸的位图，用 `corner='4,4,4,4'`（左、上、右、下）指定不拉伸的边角；
- 自己的图片放到 `themes/default/my_duilib_app/` 下，XML 中用 `file='my_icon.svg'` 按相对路径引用；放到 `themes/default/public/` 下则用 `public/...`。图片属性与动画的完整说明见 [Global.md](Global.md) 第 6 节。

---

## 4. 支持中英文

上面的 XML 已经全部使用 `text_id`，只差语言文件。在 `bin/resources/lang/` 下新建两个文件：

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

并把它们加入两个主语言文件的包含列表：

```text
# zh_CN.txt
INCLUDE_LANGUAGE_FILES = zh_CN-public.txt ; zh_CN-examples.txt ; zh_CN-app.txt

# en_US.txt
INCLUDE_LANGUAGE_FILES = en_US-public.txt ; en_US-examples.txt ; en_US-app.txt
```

完成后重新运行程序：标题栏的 `btn_switch_language` 按钮会弹出语言菜单，点击后所有文本立即切换；XML 里 `text_id` 的文本自动刷新，代码里的 `label_status` 由 `MainForm::OnLanguageChanged()` 刷新。

更完整的机制说明（语言文件格式、`text` 与 `text_id` 的优先级、新增语言、默认语言选择规则、排查表）见单独文档：[多语言（界面文本与语言切换）](MultiLang.md)。

---

## 5. 打包与分发

### 5.1 运行需要携带的文件

| 文件/目录 | 何时需要 | 说明 |
| :--- | :--- | :--- |
| 应用可执行文件 | 必须 | 如 `MyDuilibApp.exe` |
| `resources/`（与 exe 同级） | 必须 | 主题、语言、字体、图片资源；程序启动即从这里读取 `themes/default/global.xml` 与 `lang/` |
| `duilib*.dll`、`turbojpeg.dll` | 仅 DLL 模式 | 静态库模式（默认）不需要分发 |
| `SDL3.dll` | Windows 上使用共享 SDL3 的 DLL 包 | 非 DLL 模式使用静态 SDL3，不需要该 DLL |
| `WebView2Loader.dll` | 使用 WebView2 且 duilib 以动态 loader 构建时（CMake/官方 SDK 包、MinGW 包） | 包内 `bin/` 自带，接入层会自动复制；静态 loader（原生 VS 解决方案构建，静态库/DLL 模式均如此）不需要；系统还需安装 WebView2 Runtime |
| `libcef_win/<arch>/` 或 `libcef_win_109/<arch>/` | 使用 CEF 时 | 整体复制到 exe 同级，不要摊平目录结构；Linux 为 `libcef_linux/`，macOS 由 `.app` 携带 |
| VC++ 运行库 | `/MD` 构建时 | 默认静态运行库（`/MT`）不需要 |

各构建方式对应的复制动作：

- **源码树 + Visual Studio**：编译输出在仓库 `bin\`，与 `bin\resources\` 同级；分发时把 `MyDuilibApp.exe`（Debug 为 `MyDuilibApp_d.exe`）与 `bin\resources\` 一起复制；
- **源码树 + CMake**：程序输出在仓库 `bin/`，同样把可执行文件与 `bin/resources/` 一起复制；
- **SDK + CMake**：`nim_duilib_copy_runtime(MyDuilibApp RESOURCES)` 会把运行期 DLL 与资源复制到可执行文件同级；用“应用自带资源”方案时，按 0.2 节的 `copy_directory` 复制自己的 `resources/`；
- **SDK + Visual Studio**：导入 `nim_duilib.targets`，在工程中设置 `NimDuilibCopyResources=1` 可把 `bin/resources/` 一并复制。

### 5.2 精简资源（可选）

刚开始建议保留完整的 `resources/`，跑通后再精简。精简时至少保留：

- `themes/default/global.xml`（全局字体、颜色与 Class 定义）；
- `themes/default/public/`（内置控件使用的公共图片）；
- `themes/default/my_duilib_app/`（本文自己的窗口与列表项 XML）；
- `themes/color_light/global.xml`、`themes/color_dark/global.xml`（浅色/深色主题的颜色定义）；
- `lang/`（语言文件）与 `fonts/`（字体文件）。

其余示例皮肤目录（如 `themes/default/basic`、`themes/default/controls` 等）确认未使用后可以删除；每删一批用 `python docs/Tools/lint_xml.py` 检查并实机启动一次。

### 5.3 分发前自检清单

1. 把可执行文件与 `resources/` 复制到一个全新的空目录（例如 `D:\demo\`），**从其他工作目录启动**（命令行先 `cd D:\` 再执行 `D:\demo\MyDuilibApp.exe`），窗口、图片与文案均正常；
2. 切换浅色/深色主题与中英文后再各操作一次（添加、清空），界面无空白项、无错位；
3. 若分发的是 DLL 模式包，确认 `duilib*.dll` 已与 exe 放在一起；
4. 在目标机器上如果启动即崩溃或提示读不到 `global.xml`，几乎都是 `resources/` 没有放在可执行文件同级，或 `resources/` 中缺少 `themes/default/global.xml`；更多现象与处理见 [Release-Deployment.md](Release-Deployment.md) 第六节“常见问题（FAQ）”。

> 面向正式发布、升级与多平台分发的完整说明见 [Release-Deployment.md](Release-Deployment.md)；打包工具链（`pack.py` / `release.py`）是维护 SDK 发布包用的，普通应用不需要使用。

---

## 6. 相关文档

- [快速上手（Windows + Visual Studio）](Getting-Started.md) / [快速上手（CMake）](Getting-Started-CMake.md)：搭建工程与运行第一个窗口
- [多语言（界面文本与语言切换）](MultiLang.md)：语言文件格式、切换语言、新增语言
- [容器与布局](Box.md)、[控件参考](Control.md)、[事件使用指南](Events.md)、[全局样式](Global.md)：逐项查属性与接口
- [XML 事件](XmlEvents.md) 与 [XML 编辑辅助工具](XmlTools.md)：在 XML 里绑定简单事件、静态检查与编辑器补全
- [主题](Theme.md)、[主题颜色配置规范](ThemeColor.md)：自定义配色与深浅色主题
- [SDK 使用说明](Release-Deployment.md)：SDK 包接入、运行期部署与常见问题
- [示例程序说明](Examples.md)：按目标挑选更多示例（表格、树、富文本、CEF/WebView2、聊天界面等）
