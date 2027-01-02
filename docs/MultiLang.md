简体中文 | [English](MultiLang.en.md)

# 多语言（界面文本与语言切换）

本文说明 nim_duilib 多语言功能的完整用法：语言文件放在哪里、怎么写、XML 与 C++ 如何引用文本、如何切换语言、如何新增一种语言。可运行的示例见 `examples/MultiLang`，配套语言资源在 `bin/resources/lang/`。

## 目录

- [0. 快速开始](#0-快速开始)
- [1. 语言文件的组织与格式](#1-语言文件的组织与格式)
- [2. 在 XML 中使用 text_id](#2-在-xml-中使用-text_id)
- [3. 在 C++ 中读取文本与响应语言切换](#3-在-c-中读取文本与响应语言切换)
- [4. 切换语言](#4-切换语言)
- [5. 新增一种语言](#5-新增一种语言)
- [6. 启动时默认语言的选择规则](#6-启动时默认语言的选择规则)
- [7. 常见问题排查](#7-常见问题排查)

---

## 0. 快速开始

以 [快速上手](Getting-Started.md) 中的 `MyDuilibApp` 为例，三步启用多语言：

1. **界面 XML 中用 `text_id` 代替 `text`**：

```xml
<Button class="btn_global_primary" name="btn_add" text_id="STRID_MY_TODO_ADD_BTN" width="88" height="100%"/>
```

2. **在语言文件里加键值**。仓库自带的两个主文件是 `bin/resources/lang/zh_CN.txt` 与 `en_US.txt`，分别包含了语言分片文件。给示例单独加一份即可（文件名可自定），例如新建 `zh_CN-app.txt` 与 `en_US-app.txt`：

```text
# zh_CN-app.txt
STRID_MY_TODO_ADD_BTN = 添加

# en_US-app.txt
STRID_MY_TODO_ADD_BTN = Add
```

然后在两个主文件的 `INCLUDE_LANGUAGE_FILES` 中追加这两个文件名：

```text
# zh_CN.txt
INCLUDE_LANGUAGE_FILES = zh_CN-public.txt ; zh_CN-examples.txt ; zh_CN-app.txt

# en_US.txt
INCLUDE_LANGUAGE_FILES = en_US-public.txt ; en_US-examples.txt ; en_US-app.txt
```

3. **运行程序**：启动时按系统语言自动加载语言文件；在标题栏加入 `<Button class="btn_switch_language" margin="0,2,0,2"/>` 后，点击即可在已安装的语言间切换，所有通过 `text_id` 设置的文本会自动刷新。

说明：`zh_CN-examples.txt` / `en_US-examples.txt` 中已经包含 `examples` 示例的文案，自己的应用请使用独立的文件（如上面的 `zh_CN-app.txt`），避免修改示例资源后互相影响。

---

## 1. 语言文件的组织与格式

### 1.1 目录与文件角色

语言文件的目录由 `ResourceParam::languagePath` 决定，默认是资源根目录下的 `lang/`（即 `bin/resources/lang/`）。

| 文件 | 作用 | 是否出现在语言切换菜单 |
| :--- | :--- | :--- |
| `zh_CN.txt`、`en_US.txt` | 每种语言一个**主语言文件**，记录语言名称、显示名称与被包含的分片文件 | 是（必须定义 `LANGUAGE_DISPLAY_NAME`） |
| `zh_CN-public.txt`、`zh_CN-examples.txt` 等 | 分片文件，按模块存放 `键 = 值` | 否（被 `INCLUDE_LANGUAGE_FILES` 引用后自动从菜单中排除） |

仓库自带的语言文件组成：

- `zh_CN.txt` 包含 `zh_CN-public.txt`（公共控件文案）与 `zh_CN-examples.txt`（示例文案）；
- `en_US.txt` 包含 `en_US-public.txt` 与 `en_US-examples.txt`。

### 1.2 主语言文件格式

```text
# 注释行以 "#" 或 ";" 开头
LANGUAGE_NAME = zh_CN
LANGUAGE_DISPLAY_NAME = Chinese Simplified(简体中文)

# 包含的语言文件列表，多个文件用分号 ";" 分隔
INCLUDE_LANGUAGE_FILES = zh_CN-public.txt ; zh_CN-examples.txt
```

| 键 | 说明 |
| :--- | :--- |
| `LANGUAGE_NAME` | 语言标识（仅用于标识，实际按文件名加载） |
| `LANGUAGE_DISPLAY_NAME` | 语言切换菜单中显示的名称；主文件缺少该键时不会出现在菜单中 |
| `INCLUDE_LANGUAGE_FILES` | 需要一并加载的分片文件，相对语言目录，分号分隔；只展开一层，不支持嵌套包含 |

### 1.3 键值写法

```text
# 注释行以 "#" 或 ";" 开头，空行会被忽略
STRID_MY_TODO_ADD_BTN     = 添加
STRID_MY_TODO_TITLE       = 我的待办
STRID_MY_TODO_HELLO       = 第一行\n第二行
STRID_MY_TODO_PATH        = C:\\Users\\demo
STRID_MY_TODO_SPACE       = A\sB
```

- 每行一个 `键 = 值`，等号两侧的空格会被裁剪；值可以为空；
- 支持转义：`\n` 换行、`\r` 回车、`\s` 空格、`\\` 反斜杠；其他转义序列（如 `\t`）保持原样；
- 文件编码为 UTF-8，带不带 BOM 均可，中英文建议各用一份同结构文件；
- 加载顺序：先加载主文件，再按 `INCLUDE_LANGUAGE_FILES` 中的顺序依次加载分片文件；**后加载的同名键会覆盖先加载的键**。

### 1.4 命名约定

仓库现有文案统一使用 `STRID_` 前缀，并按模块/页面分组（如 `STRID_BASIC_TITLE`、`STRID_LISTBOX_TASK_FMT`）。建议沿用该前缀并加上自己的模块名，减少与公共文案冲突。

---

## 2. 在 XML 中使用 text_id

常用文本控件的多语言属性（完整列表见 [Control.md](Control.md) 各控件属性表与 [Window.md](Window.md)）：

| 控件 | 属性 | 说明 |
| :--- | :--- | :--- |
| `Window` | `text_id` | 窗口标题 |
| `Label`、`Button`、`CheckBox`、`Option`、`RadioButton` 等文本控件 | `text_id` | 控件文本 |
| `RichEdit` | `text_id`、`prompt_text_id` | 编辑框内容、占位提示（占位提示还需 `prompt_mode="true"`） |
| `Control`（所有控件） | `tooltip_text_id` | 鼠标悬浮提示 |
| `PanelHBox` / `PanelVBox` / `Panel` | `title_id` | 面板标题 |
| `MenuBarItem`（`MenuBar` 的顶级菜单项） | `text_id` | 顶级菜单项文本（`text` 为空时使用） |
| 其它控件 | `title_id`、`item_text_id`、`empty_text_id` 等 | 见对应控件的属性表 |

示例：

```xml
<Window size="720,520" text_id="STRID_MY_TODO_TITLE" ...>
    <Label text_id="STRID_MY_TODO_HEADLINE" width="stretch" height="auto"/>
    <RichEdit class="rich_edit_simple_border" name="edit_task" width="stretch" height="32"
              prompt_mode="true" prompt_text_id="STRID_MY_TODO_EDIT_PROMPT"/>
</Window>
```

注意事项：

- **`text` 与 `text_id` 不要同时写**：对 `Label` 及复用同一文本实现的 `Button`、`CheckBox` 等控件，`text` 优先于 `text_id`，同时写会导致 `text_id` 不生效、切换语言时文本不变；
- **`text_id` 必须在语言文件中存在**：找不到键时取值返回空字符串，界面上该文本为空白（Debug 版会触发断言提示）。可以用 `python docs/Tools/lint_xml.py` 检查 `text_id` 是否存在（规则 5，级别为 error）；
- `text_id` 对应的文本在语言切换后由框架自动重新解析并刷新，无需写代码处理。

---

## 3. 在 C++ 中读取文本与响应语言切换

### 3.1 读取语言文件中的文本

```cpp
//读取指定 ID 的文本（未找到时返回空字符串，Debug 版会触发断言）
DString text = ui::GlobalManager::Instance().Lang().GetStringByID(_T("STRID_MY_TODO_ADD_BTN"));

//代码中设置带多语言 ID 的文本：语言切换后自动刷新
pLabel->SetTextId(_T("STRID_MY_TODO_ADD_BTN"));
```

### 3.2 动态生成的文本：覆盖 OnLanguageChanged

用 `SetText` 或 `Printf` 拼出来的文本不会自动变化，需要在窗口的 `OnLanguageChanged()` 中重新赋值（可参考 `examples/MultiLang/MainForm.cpp`）：

```cpp
bool MainForm::OnLanguageChanged()
{
    bool bRet = BaseClass::OnLanguageChanged();
    //语言已经切换完成，重新填充由代码设置的文本
    UpdateLanguageInfo();
    return bRet;
}
```

说明：语言切换由 `GlobalManager::ReloadLanguage()` 触发，它会对所有窗口调用 `Window::NotifyLanguageChanged()`：重新解析 `text_id`/`title_id` 等属性、调用窗口与控件的 `OnLanguageChanged()`，并向窗口发送 `kWindowLanguageChangedMsg` 消息。

---

## 4. 切换语言

### 4.1 使用内置按钮（最简单）

在标题栏右侧区域加一个按钮：

```xml
<Button class="btn_switch_language" margin="0,2,0,2"/>
```

`btn_switch_language` 这个内置 Class 把 `control_name` 设为 `btn_window_language`；`WindowImplBase` 会自动为它绑定点击事件，弹出语言选择菜单（列表来自 `GlobalManager::GetLanguageList()`），选中后调用 `ReloadLanguage()` 并刷新所有窗口。可参考 `bin/resources/themes/default/basic/basic.xml`。

### 4.2 直接调用接口

```cpp
ui::GlobalManager& gm = ui::GlobalManager::Instance();

//立即切换为英文，并刷新所有窗口
gm.ReloadLanguage(ui::FilePath(), _T("en_US.txt"), true);
```

| 参数 | 说明 |
| :--- | :--- |
| `languagePath` | 语言目录；传空表示使用启动时 `ResourceParam::languagePath` 对应的目录 |
| `languageFileName` | 主语言文件名（不含路径），如 `zh_CN.txt`、`en_US.txt` |
| `bInvalidate` | `true`：加载完成后广播语言变化并刷新所有窗口；`false`：只更新字符串表（适合启动阶段或批量切换后自行统一刷新） |

- 加载失败（文件不存在或解析失败）时会保留原来的字符串表，不会出现半英文半中文；
- 传入当前正在使用的文件名再次调用，可以重新加载该语言文件（适合修改语言文件后热更新）。

只刷新某个窗口：

```cpp
gm.ReloadLanguage(ui::FilePath(), _T("en_US.txt"), false); //只更新字符串表
pWindow->NotifyLanguageChanged();                         //只刷新这个窗口
```

获取可选语言列表（也可用于自己绘制语言菜单）：

```cpp
std::vector<std::pair<DString, DString>> languageList; //first: 语言文件名；second: 显示名称
ui::GlobalManager::Instance().GetLanguageList(languageList);
```

---

## 5. 新增一种语言

以新增日文为例，不需要修改任何 C++ 代码：

1. 在 `bin/resources/lang/` 下新建主文件 `ja_JP.txt`：

```text
LANGUAGE_NAME = ja_JP
LANGUAGE_DISPLAY_NAME = Japanese(日本語)
INCLUDE_LANGUAGE_FILES = ja_JP-public.txt ; ja_JP-examples.txt ; ja_JP-app.txt
```

2. 至少把公共文案对应文件补齐：`ja_JP-public.txt`（可从 `zh_CN-public.txt` 复制后翻译，键名保持完全一致）。只关心自己的应用时，也可以只建 `ja_JP-app.txt` 并在主文件里只包含它。
3. 运行程序后，语言切换菜单会自动多出「Japanese(日本語)」一项；点击后 `text_id` 文本立即变为日文。

注意：

- 某个键在新语言文件中缺失时，界面文本会显示为空，因此建议复制现有语言文件后逐项翻译，保证键集合一致；
- 非中文字符（如日文假名、阿拉伯文等）如果系统字体缺字，需要补充字体回退列表，见 [Global.md](Global.md) 第 2 节“默认字体名称与回退字体”；
- 若语言文件的显示名称为空（缺少 `LANGUAGE_DISPLAY_NAME`），该文件不会出现在切换菜单里。

---

## 6. 启动时默认语言的选择规则

在 `MainThread::OnInit()` 中初始化资源时，`ResourceParam::languageFileName` 默认是空字符串，此时框架按以下顺序选择默认语言：

1. 系统/环境语言（Windows 取 `GetUserDefaultLocaleName`，如 `zh-CN` 会归一化为 `zh_CN`；Linux/macOS/FreeBSD 依次读取 `LC_ALL`、`LC_MESSAGES`、`LANG`），查找 `<系统语言>.txt`；
2. 找不到时，按代码页/平台回退：Windows 中文系统（代码页 936）优先 `zh_CN.txt` 再 `en_US.txt`，其他系统优先 `en_US.txt` 再 `zh_CN.txt`；
3. 都不存在时，中文系统回退到 `zh_CN.txt`，其他系统回退到 `en_US.txt`。

需要强制指定启动语言时，在调用 `Startup()` 前设置 `ResourceParam::languageFileName`：

```cpp
ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
ui::LocalFilesResParam param(resourcePath);
param.languageFileName = _T("en_US.txt"); //强制以英文启动
if (!ui::GlobalManager::Instance().Startup(param)) {
    return false;
}
```

---

## 7. 常见问题排查

| 现象 | 可能原因与处理 |
| :--- | :--- |
| 某个控件文本显示为空白 | 该 `text_id` 在当前语言文件中缺失或拼写不一致；运行 `python docs/Tools/lint_xml.py` 检查（规则 5），并确认该键在中英文语言文件中都存在 |
| 控件写了多语言属性，但切换语言后文本不变 | 同时写了 `text` 和 `text_id`，`text` 优先；删掉 `text` 即可 |
| 切换语言后部分文本没变 | 这些文本是用 `SetText()` 在代码里赋值的；改为 `SetTextId()`，或在 `OnLanguageChanged()` 中重新赋值 |
| 语言切换菜单里没有目标语言 | 主语言文件缺少 `LANGUAGE_DISPLAY_NAME`；或被包含的分片文件被误当成主文件（分片文件不需要、也不会出现在菜单中） |
| 切换后界面出现中英混杂 | 当前语言文件缺少部分键（框架会按当前语言取值为空），检查中英文语言文件的键集合是否一致 |
| 修改语言文件后界面没变化 | 已加载的字符串表在内存中；重新调用一次 `ReloadLanguage()`（传入当前语言文件名）即可重新加载 |
| 启动语言不是预期的语言 | 检查系统区域设置，或按第 6 节显式设置 `ResourceParam::languageFileName` |

## 相关文档

- [全局样式（Global.md）](Global.md)：字体、颜色、`Class` 与变量
- [控件参考（Control.md）](Control.md)：各控件的多语言属性
- [窗口（Window.md）](Window.md)：窗口标题 `text_id` 与语言变化通知
- [事件（Events.md）](Events.md)：`kEvent*` 与窗口消息
- [XML 界面编辑辅助工具（XmlTools.md）](XmlTools.md)：`lint_xml.py` 的 `text_id` 检查
- 示例：`examples/MultiLang`、`examples/basic`
