简体中文 | [English](Menu.en.md)

# 菜单使用指南

<img width="900" src="./Images/Menu.png"/>

本文介绍 nim_duilib 中弹出菜单（`Menu`）、菜单项（`MenuItem`）和菜单栏（`MenuBar`）的使用方式，包括 XML 结构、C++ 调用、事件处理、子菜单、右键菜单和常见问题。

- 菜单通常放在窗口资源目录下，例如 `menu/settings_menu.xml`。
- 菜单的公共样式和子菜单模板通常放在 `public/menu` 下。
- 菜单也是窗口，支持阴影、圆角和智能屏幕边缘对齐。

---

## 目录

- [0. 快速开始](#0-快速开始)
- [1. 菜单的组成](#1-菜单的组成)
- [2. 菜单 XML](#2-菜单-xml)
- [3. C++ 使用](#3-c-使用)
- [4. 皮肤与资源](#4-皮肤与资源)
- [5. 常见问题](#5-常见问题)
- [6. API 速查](#6-api-速查)
- [7. 示例](#7-示例)

---

## 0. 快速开始

### 0.1 为控件绑定右键菜单（推荐）

最简单的用法是调用 `Control::AttachPopupMenu()`，一行代码完成菜单创建、坐标换算和事件绑定：

```cpp
auto* pButton = dynamic_cast<ui::Button*>(FindControl(_T("btn_menu")));
if (pButton != nullptr) {
    pButton->AttachPopupMenu(
        _T("menu/settings_menu.xml"),
        [this](const DString& itemName, size_t itemIndex) {
            if (itemName == _T("open")) {
                // 处理“打开”
            }
            else if (itemName == _T("about")) {
                // 处理“关于”
            }
        },
        [this](ui::Menu* pMenu, ui::Control* pSender) {
            // 菜单已弹出，可在这里动态设置勾选、禁用状态等
            auto* pItem = pMenu->GetMenuItemByName(_T("open"));
            if (pItem != nullptr) {
                pItem->SetEnabled(true);
            }
        });
}
```

说明：

- `menu/settings_menu.xml` 相对于窗口的资源路径（`Window::GetResourcePath()`）查找。
- 菜单项的 `name` 就是回调中的 `itemName`，建议作为命令 ID 使用。
- 第三个参数可以为空；不需要动态调整菜单时省略即可。
- 重复调用会覆盖之前的绑定；解除绑定调用 `DetachPopupMenu()`。

### 0.2 手动创建和显示菜单

需要自己控制菜单对象、多级菜单或特殊位置时，可以手动创建：

```cpp
// ptScreen 必须是屏幕坐标
UiPoint ptScreen = clientPoint;
ClientToScreen(ptScreen);

auto* pMenu = new ui::Menu(this, pAnchorControl);
pMenu->SetSkinFolder(GetResourcePath().ToString());
pMenu->AttachMenuItemActivated(
    [this](const DString& menuName, int32_t level,
           const DString& itemName, size_t itemIndex) {
        // menuName：MenuListBox 的 name
        // level：0 表示一级菜单
        // itemName：MenuItem 的 name
        if (itemName == _T("open")) {
            // 处理命令
        }
    });
pMenu->ShowMenu(_T("menu/settings_menu.xml"), ptScreen,
                ui::MenuPopupPosType::RIGHT_BOTTOM);
```

注意：

- `ShowMenu()` 的 `point` 参数是屏幕坐标，不是窗口客户区坐标。
- 菜单关闭后由框架自动销毁，不要手动 `delete pMenu`。
- `SetSkinFolder()` 不设置时默认为 `"menu"`；如果菜单路径相对窗口资源目录，通常设置为 `GetResourcePath().ToString()`。

### 0.3 菜单栏

菜单栏先在 XML 中声明，再通过 `MenuBarItem` 或 C++ 添加顶级菜单：

```xml
<MenuBar name="menu_bar" height="36" bkcolor="bg_menu_bar" padding="4,0,0,0">
    <MenuBarItem id="file" text="File" xml_path="menu/file_menu.xml"/>
    <MenuBarItem id="edit" text="Edit" xml_path="menu/edit_menu.xml"/>
</MenuBar>
```

对应的 C++ 事件：

```cpp
auto* pMenuBar = dynamic_cast<ui::MenuBar*>(FindControl(_T("menu_bar")));
if (pMenuBar != nullptr) {
    pMenuBar->AttachMenuBarItemActivated(
        [](const DString& menuItemId, const DString& menuName, int32_t level,
           const DString& itemName, size_t itemIndex) {
            // menuItemId：MenuBarItem 的 id
            // itemName：被点击菜单项的 name
        });
}
```

---

## 1. 菜单的组成

| 类/节点 | 作用 |
| :--- | :--- |
| `Menu` | 弹出菜单窗口，负责加载菜单 XML、定位、显示和关闭 |
| `MenuListBox` | 菜单 XML 中的菜单项容器，它的 `name` 会作为回调中的 `menuName` |
| `MenuItem` | 菜单项，`name` 作为命令 ID，可以包含文字、图标、子菜单或普通控件 |
| `SubMenu` | 子菜单容器，推荐的新写法，可在子菜单中放普通控件 |
| 嵌套 `MenuItem` | 旧版兼容写法，直接在父 `MenuItem` 中嵌套 `MenuItem` |
| `MenuBar` | 窗口顶部的菜单栏，管理多个顶级菜单 |
| `MenuBarItem` | 菜单栏中的顶级菜单项，绑定菜单 XML 或内联 `Menu` |

弹出菜单和菜单栏的关系：

- 弹出菜单使用 `Menu` + 菜单 XML，适合右键菜单、下拉菜单、托盘菜单。
- 菜单栏使用 `MenuBar`，每个顶级菜单最终仍然弹出 `Menu` 窗口。
- 菜单项被激活后（鼠标点击或键盘回车），通过 `AttachMenuItemActivated()` 通知业务层。

---

## 2. 菜单 XML

### 2.1 根节点

菜单 XML 的根节点是 `Window`，内部放一个 `MenuListBox`：

```xml
<?xml version="1.0" encoding="utf-8"?>
<Window class="menu_window">
    <MenuListBox class="menu" name="main_menu" padding="0,4,0,4">
        <!-- 菜单项 -->
    </MenuListBox>
</Window>
```

- `Window class="menu_window"`：菜单窗口样式，通常已包含阴影和圆角。
- `MenuListBox class="menu"`：菜单项容器样式。
- `MenuListBox name`：会作为回调中的 `menuName`，便于区分不同菜单。
- `padding`：菜单内容区上下留白，通常为 `0,4,0,4`。

### 2.2 简单文本菜单项

如果主题的 `menu_element` 已配置文本样式，可以直接使用 `text`：

```xml
<MenuItem class="menu_element" name="open" text="Open" width="180"/>
<MenuItem class="menu_element" name="save" text="Save" width="180"/>
```

`name` 是命令 ID，业务层通过它判断用户点了哪一项。

### 2.3 图标 + 文字菜单项

需要图标、快捷键文字或自定义布局时，在 `MenuItem` 中放子控件：

```xml
<MenuItem class="menu_element" name="open" width="180">
    <Button name="icon_open" width="auto" height="auto"
            bkimage="file='menu_item.svg' valign='center' halign='center'"
            valign="center"
            mouse_enabled="false" keyboard_enabled="false"/>
    <Label class="menu_text" text="Open" margin="30,0,0,0"
           mouse_enabled="false" keyboard_enabled="false"/>
</MenuItem>
```

关键点：

- 子控件默认会拦截鼠标，导致菜单项本身收不到点击；装饰性控件要设置 `mouse_enabled="false"` 和 `keyboard_enabled="false"`。
- 图标与文字之间的间距通过 `margin` 控制。
- 需要多语言时，把 `text` 换成 `text_id`。

### 2.4 子菜单

推荐使用 `SubMenu`，它可以在子菜单中放普通控件：

```xml
<MenuItem class="menu_element" name="recent" width="180">
    <Label class="menu_text" text="Recent files" margin="30,0,0,0"
           mouse_enabled="false" keyboard_enabled="false"/>
    <SubMenu>
        <MenuItem class="menu_element" name="recent_1" text="File 1" width="220"/>
        <MenuItem class="menu_element" name="recent_2" text="File 2" width="220"/>
    </SubMenu>
</MenuItem>
```

旧版兼容写法是直接在 `MenuItem` 中嵌套 `MenuItem`：

```xml
<MenuItem class="menu_element" name="recent" width="180">
    <MenuItem class="menu_element" name="recent_1" text="File 1" width="220"/>
    <MenuItem class="menu_element" name="recent_2" text="File 2" width="220"/>
</MenuItem>
```

两者区别：

- `SubMenu` 是新增格式，适合在子菜单中插入普通控件。
- 直接嵌套 `MenuItem` 是旧格式，主要用于兼容旧资源。
- 新项目建议统一使用 `SubMenu`。

子菜单的弹出窗口使用独立模板，默认是 `submenu.xml`；可通过 `SetSubMenuXml()` 修改：

```cpp
pMenu->SetSubMenuXml(_T("submenu.xml"), _T("submenu"));
```

### 2.5 分隔线

```xml
<Box class="menu_split_box">
    <Control class="menu_split_line"
             mouse_enabled="false" keyboard_enabled="false"/>
</Box>
```

### 2.6 勾选菜单项

菜单项中可以放 `CheckBox`：

```xml
<MenuItem class="menu_element" name="sort_asc" width="180">
    <CheckBox class="menu_checkbox" name="check_sort_asc"
              text="Sort ascending" selected="true"
              mouse_enabled="false" keyboard_enabled="false"/>
</MenuItem>
```

说明：

- `mouse_enabled="false"` 让点击事件落到 `MenuItem` 上，从而触发菜单项回调。
- 勾选状态需要业务层在回调中读取和更新；`CheckBox` 不会自动保存业务状态。
- 如果希望勾选项自己处理鼠标，可以保留 `mouse_enabled="true"`，但此时菜单项回调可能不会触发，需要自行处理 `CheckBox` 的事件。

### 2.7 插入普通控件

菜单中可以插入 `HBox`、`Slider`、`Label` 等普通控件，实现音量调节、颜色选择等功能：

```xml
<HBox class="menu_split_box" height="36">
    <Label class="menu_text" text="Volume" textpadding="0,0,6,0"
           mouse_enabled="false" keyboard_enabled="false"/>
    <Control width="auto" height="auto"
             bkimage="file='menu_speaker.svg' valign='center' halign='center'"
             valign="center"
             mouse_enabled="false" keyboard_enabled="false"/>
    <Slider class="slider_horizontal_image" value="70"/>
</HBox>
```

注意：

- 需要交互的控件（如 `Slider`）保留 `mouse_enabled="true"`。
- 纯展示控件设置 `mouse_enabled="false"`，避免影响菜单项点击。
- 普通控件的高度、宽度要和菜单行高匹配。

### 2.8 多语言

菜单文本支持多语言属性：

- `text_id`：菜单项文本的多语言资源 ID。
- `MenuBarItem` 使用 `text_id` 设置顶级菜单文本。
- 图标、快捷键文字等也可以放在 `Label` / `Button` 的 `text_id` 中。

---

## 3. C++ 使用

### 3.1 右键菜单：AttachPopupMenu

`Control::AttachPopupMenu()` 是推荐的右键菜单绑定方式：

```cpp
pControl->AttachPopupMenu(
    _T("menu/settings_menu.xml"),
    [](const DString& itemName, size_t itemIndex) {
        // 菜单项被激活
    },
    [](ui::Menu* pMenu, ui::Control* pSender) {
        // 菜单创建后，可动态调整菜单项
    });
```

特点：

- 自动处理右键坐标、屏幕边缘对齐和菜单生命周期。
- 支持键盘上下文菜单键和 `Shift+F10`。
- 菜单 XML 路径相对于窗口资源目录。
- `creatingCallback` 中的 `pMenu` 只在该回调期间有效，不要保存。

解除绑定：

```cpp
pControl->DetachPopupMenu();
```

### 3.2 手动创建和显示

```cpp
auto* pMenu = new ui::Menu(this, pAnchorControl);

// 菜单资源根目录；不设置时默认为 "menu"
pMenu->SetSkinFolder(GetResourcePath().ToString());

// 子菜单模板；不设置时默认为 "submenu.xml"，节点名为 "submenu"
pMenu->SetSubMenuXml(_T("submenu.xml"), _T("submenu"));

// 菜单项激活回调
pMenu->AttachMenuItemActivated(
    [](const DString& menuName, int32_t level,
       const DString& itemName, size_t itemIndex) {
        // 处理菜单命令
    });

// 显示菜单，point 为屏幕坐标
pMenu->ShowMenu(_T("menu/settings_menu.xml"), screenPoint,
                ui::MenuPopupPosType::RIGHT_BOTTOM);
```

`ShowMenu()` 返回后，可以通过 `FindControl()` 找到菜单项进行后续操作。菜单关闭后由框架销毁，不要手动 `delete`。

### 3.3 菜单项事件

统一回调：

```cpp
pMenu->AttachMenuItemActivated(
    [](const DString& menuName, int32_t level,
       const DString& itemName, size_t itemIndex) {
        // menuName：MenuListBox 的 name
        // level：0 表示一级菜单，1 表示二级菜单
        // itemName：MenuItem 的 name
        // itemIndex：菜单项索引
    });
```

针对单个菜单项，也可以直接绑定：

```cpp
auto* pItem = pMenu->GetMenuItemByName(_T("open"));
if (pItem != nullptr) {
    pItem->AttachClick([](const ui::EventArgs&) {
        // 处理点击
        return true;
    });
}
```

一般建议使用 `AttachMenuItemActivated` 统一分发命令，避免为每个菜单项单独绑定。

### 3.4 动态增删菜单项

```cpp
auto* pItem = new ui::MenuItem(pMenu);
pItem->SetClass(_T("menu_element"));
pItem->SetName(_T("dynamic_item"));
pItem->SetText(_T("Dynamic item"));
pMenu->AddMenuItem(pItem);
pMenu->RefreshMenuLayout();
```

常用接口：

- `Menu::AddMenuItem()` / `AddMenuItemAt()`：添加菜单项。
- `Menu::RemoveMenuItem()` / `RemoveMenuItemAt()`：删除菜单项。
- `Menu::GetMenuItemByName()`：按 `name` 查找菜单项。
- `Menu::RefreshMenuLayout()`：动态修改后刷新布局。
- `MenuItem::AddSubMenuItem()` / `RemoveSubMenuItem()`：增删子菜单项。

菜单对象拥有菜单项的生命周期，通常不需要手动删除通过 `AddMenuItem()` 添加的项。

### 3.5 菜单栏

XML 方式：

```xml
<MenuBar name="menu_bar" height="36" bkcolor="bg_menu_bar" padding="4,0,0,0">
    <MenuBarItem id="file" text="File" xml_path="menu/file_menu.xml"/>
    <MenuBarItem id="edit" text="Edit" text_id="STRID_MENU_EDIT"
                 xml_path="menu/edit_menu.xml"/>
</MenuBar>
```

内联菜单：

```xml
<MenuBar name="menu_bar" height="36">
    <MenuBarItem id="view" text="View">
        <Menu>
            <MenuItem class="menu_element" name="zoom_in" text="Zoom in" width="180"/>
            <MenuItem class="menu_element" name="zoom_out" text="Zoom out" width="180"/>
        </Menu>
    </MenuBarItem>
</MenuBar>
```

C++ 方式：

```cpp
auto* pMenuBar = dynamic_cast<ui::MenuBar*>(FindControl(_T("menu_bar")));
if (pMenuBar != nullptr) {
    pMenuBar->AddTopMenu(_T("file"), _T("File"), _T(""),
                         _T("menu/file_menu.xml"));
    pMenuBar->AddTopMenu(_T("edit"), _T("Edit"), _T("STRID_MENU_EDIT"),
                         _T("menu/edit_menu.xml"));

    pMenuBar->AttachMenuBarItemActivated(
        [](const DString& menuItemId, const DString& menuName, int32_t level,
           const DString& itemName, size_t itemIndex) {
            // menuItemId：顶级菜单的 id
            // itemName：被点击菜单项的 name
        });
}
```

菜单栏支持：

- 鼠标点击展开，悬停时在顶级菜单之间切换。
- 键盘 `F10` / `Alt` 激活菜单栏，方向键切换菜单。
- `AddTopMenu` / `InsertTopMenu` / `RemoveTopMenu` 动态增删顶级菜单。
- `SetTopMenuText` / `SetTopMenuEnabled` / `SetTopMenuVisible` 修改顶级菜单状态。
- `SetActiveTopMenuIndex` 展开指定顶级菜单，`ClosePopupMenu` 关闭弹出菜单。

### 3.6 弹出位置与焦点

`ShowMenu()` 的位置类型：

| 值 | 含义 |
| :--- | :--- |
| `RIGHT_BOTTOM` | 菜单显示在点的右下，智能避让屏幕边缘 |
| `RIGHT_TOP` | 菜单显示在点的右上，智能避让 |
| `LEFT_BOTTOM` | 菜单显示在点的左下，智能避让 |
| `LEFT_TOP` | 菜单显示在点的左上，智能避让 |
| `RIGHT_BOTTOM_N` | 右下，非智能对齐 |
| `RIGHT_TOP_N` | 右上，非智能对齐 |
| `LEFT_BOTTOM_N` | 左下，非智能对齐 |
| `LEFT_TOP_N` | 左上，非智能对齐 |

- 带 `_N` 的类型不进行屏幕边缘避让，可能超出屏幕。
- `point` 是屏幕坐标；右键菜单建议直接使用 `AttachPopupMenu()`。
- `noFocus=true` 时菜单不激活窗口，避免抢焦点；但键盘操作可能受限，默认 `false`。

---

## 4. 皮肤与资源

- `Menu::SetSkinFolder()` 设置菜单资源根目录，默认 `"menu"`。
- 菜单 XML 中的图片、字体、颜色等资源都相对于这个根目录查找。
- 子菜单模板默认 `submenu.xml`，插入节点默认名为 `submenu`。
- 菜单窗口样式通常使用 `menu_window`，菜单项使用 `menu_element`，分隔线使用 `menu_split_box` / `menu_split_line`。
- 菜单窗口的阴影和圆角由 `menu_window` 样式控制，通常不需要手动设置分层窗口。

常用资源位置：

- `bin/resources/themes/default/public/menu/`：公共菜单样式和 `submenu.xml`。
- `bin/resources/themes/default/controls/menu/`：示例菜单 XML。
- `bin/resources/themes/default/controls/menu/settings_menu.xml`：完整菜单示例。

---

## 5. 常见问题

### 5.1 右键菜单没有弹出

- 检查控件是否已调用 `AttachPopupMenu()`，且 `menuXml` 不为空。
- 检查菜单 XML 是否相对于窗口资源目录存在。
- 检查控件 `enabled` / `mouse_enabled` 是否为 `true`。
- 检查父容器是否设置了 `mouse_child="false"`。

### 5.2 菜单项点击没有回调

- 检查菜单项是否有 `name`；`name` 是回调中的命令 ID。
- 检查 `MenuItem` 的子控件是否拦截了鼠标；装饰性控件应设置 `mouse_enabled="false"`。
- 检查是否使用了错误的回调：右键菜单用 `AttachPopupMenu` 的 action 回调，手动菜单用 `AttachMenuItemActivated()`。
- 检查菜单项是否被禁用。

### 5.3 子菜单不显示

- 新格式使用 `<SubMenu>` 包裹子菜单项，旧格式直接嵌套 `<MenuItem>`，不要混用错误层级。
- 检查子菜单模板 `submenu.xml` 是否存在。
- 使用 `SetSubMenuXml()` 自定义模板时，确认文件名和插入节点名正确。

### 5.4 勾选状态不更新

- `CheckBox` 的勾选状态不会自动同步到业务数据，需要在回调中读取并保存。
- 菜单再次弹出时，可以在 `AttachPopupMenu` 的 `creatingCallback` 或 `Menu` 创建后设置 `selected`。
- 如果 `CheckBox` 自己处理鼠标，菜单项回调可能不触发；需要根据业务决定由谁处理点击。

### 5.5 菜单位置不对

- `ShowMenu()` 的坐标是屏幕坐标，不是客户区坐标。
- 从客户区坐标转换时先调用 `ClientToScreen()`。
- 右键菜单优先使用 `AttachPopupMenu()`，它会自动处理坐标和屏幕边缘。

### 5.6 菜单栏不显示菜单

- XML 中每个 `MenuBarItem` 必须有 `text` 或 `text_id`，并且要有 `xml_path` 或子节点 `<Menu>`。
- 使用 C++ 添加时，确认 `AddTopMenu()` 的 `menuXmlPath` 正确。
- 检查 `MenuBar` 的高度和父容器是否给它分配了空间。

### 5.7 动态添加菜单项后不显示

- 修改菜单项后调用 `RefreshMenuLayout()`。
- 确认新菜单项已设置 `class` 和尺寸。
- 在 `AttachPopupMenu` 的 `creatingCallback` 中添加的菜单项会在本次弹出中生效；回调结束后不要保存 `pMenu`。

### 5.8 菜单项文字被截断

- 设置足够的 `width`，或使用 `width="auto"`。
- 检查 `menu_text` 的 `margin`、字体和 `textpadding`。
- 英文/多语言文本应预留更宽的空间。

---

## 6. API 速查

### Menu

| 接口 | 说明 |
| :--- | :--- |
| `Menu(Window*, Control*, MenuBar*)` | 创建菜单，指定父窗口、关联控件和菜单栏 |
| `SetSkinFolder()` | 设置菜单资源根目录 |
| `SetSubMenuXml()` | 设置子菜单模板和插入节点名 |
| `ShowMenu()` | 加载并显示菜单，坐标是屏幕坐标 |
| `CloseMenu()` | 关闭菜单 |
| `AttachMenuItemActivated()` | 菜单项激活回调 |
| `AddMenuItem()` / `AddMenuItemAt()` | 添加菜单项 |
| `RemoveMenuItem()` / `RemoveMenuItemAt()` | 删除菜单项 |
| `GetMenuItemByName()` | 按名称查找菜单项 |
| `RefreshMenuLayout()` | 刷新菜单布局 |

### MenuItem

| 接口 | 说明 |
| :--- | :--- |
| `AddSubMenuItem()` / `AddSubMenuItemAt()` | 添加子菜单项 |
| `RemoveSubMenuItem()` / `RemoveSubMenuItemAt()` | 删除子菜单项 |
| `GetSubMenuItemByName()` | 按名称查找子菜单项 |
| `Activate()` | 激活菜单项 |

### MenuBar

| 接口 | 说明 |
| :--- | :--- |
| `AddTopMenu()` / `InsertTopMenu()` | 添加/插入顶级菜单 |
| `RemoveTopMenu()` | 删除顶级菜单 |
| `GetTopMenu()` | 获取顶级菜单信息 |
| `SetTopMenuText()` | 修改顶级菜单文字 |
| `SetTopMenuEnabled()` / `SetTopMenuVisible()` | 修改顶级菜单状态 |
| `SetActiveTopMenuIndex()` | 展开指定顶级菜单 |
| `ClosePopupMenu()` | 关闭当前弹出菜单 |
| `AttachMenuBarItemActivated()` | 菜单项激活回调 |
| `AttachMenuBarActiveChanged()` | 当前激活顶级菜单变化回调 |

### Control

| 接口 | 说明 |
| :--- | :--- |
| `AttachPopupMenu()` | 为控件绑定右键菜单 |
| `DetachPopupMenu()` | 解除右键菜单绑定 |

---

## 7. 示例

- [examples/controls/TestForm.cpp](../examples/controls/TestForm.cpp)：右键菜单、`AttachPopupMenu` 示例。
- [examples/render/RenderForm.cpp](../examples/render/RenderForm.cpp)：菜单栏 `MenuBar` 示例。
- [settings_menu.xml](../bin/resources/themes/default/controls/menu/settings_menu.xml)：包含图标、子菜单、分隔线、勾选项和普通控件的完整菜单示例。
- [submenu.xml](../bin/resources/themes/default/public/menu/submenu.xml)：默认子菜单模板。

相关文档：

- [Control.md](Control.md)：控件通用属性、事件和 C++ 操作。
- [Box.md](Box.md)：菜单 XML 中常用容器和布局。
- [XmlNode.md](XmlNode.md)：XML 节点与控件类名对照。
- [Theme.md](Theme.md)：菜单样式和 `Class` 配置。
