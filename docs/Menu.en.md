English | [简体中文](Menu.md)

> Last synced: 2026-11-30

# Menu Usage Guide

<img width="900" src="./Images/Menu.png"/>

This guide explains how to use popup menus (`Menu`), menu items (`MenuItem`), and menu bars (`MenuBar`) in nim_duilib, including XML structure, C++ usage, event handling, submenus, context menus, and common issues.

- Menu XML files are usually placed under the window resource directory, for example `menu/settings_menu.xml`.
- Shared menu styles and the submenu template are usually placed under `public/menu`.
- A menu is also a window, so it supports shadows, rounded corners, and intelligent screen-edge alignment.

---

## Table of Contents

- [0. Quick Start](#0-quick-start)
- [1. Menu Components](#1-menu-components)
- [2. Menu XML](#2-menu-xml)
- [3. C++ Usage](#3-c-usage)
- [4. Skins and Resources](#4-skins-and-resources)
- [5. FAQ](#5-faq)
- [6. API Reference](#6-api-reference)
- [7. Examples](#7-examples)

---

## 0. Quick Start

### 0.1 Bind a Context Menu to a Control (Recommended)

The simplest approach is `Control::AttachPopupMenu()`, which creates the menu, converts coordinates, and binds the callback in one call:

```cpp
auto* pButton = dynamic_cast<ui::Button*>(FindControl(_T("btn_menu")));
if (pButton != nullptr) {
    pButton->AttachPopupMenu(
        _T("menu/settings_menu.xml"),
        [this](const DString& itemName, size_t itemIndex) {
            if (itemName == _T("open")) {
                // Handle "Open"
            }
            else if (itemName == _T("about")) {
                // Handle "About"
            }
        },
        [this](ui::Menu* pMenu, ui::Control* pSender) {
            // The menu has been created; update checked/disabled states here
            auto* pItem = pMenu->GetMenuItemByName(_T("open"));
            if (pItem != nullptr) {
                pItem->SetEnabled(true);
            }
        });
}
```

Notes:

- `menu/settings_menu.xml` is resolved relative to the window resource path (`Window::GetResourcePath()`).
- A menu item's `name` is passed to the callback as `itemName`; use it as the command ID.
- The third argument is optional; omit it when no dynamic adjustment is needed.
- Calling `AttachPopupMenu()` again replaces the previous binding. Call `DetachPopupMenu()` to remove it.

### 0.2 Create and Show a Menu Manually

Create a menu manually when you need to control the menu object, use multi-level submenus, or show it at a custom position:

```cpp
// ptScreen must be in screen coordinates
UiPoint ptScreen = clientPoint;
ClientToScreen(ptScreen);

auto* pMenu = new ui::Menu(this, pAnchorControl);
pMenu->SetSkinFolder(GetResourcePath().ToString());
pMenu->AttachMenuItemActivated(
    [this](const DString& menuName, int32_t level,
           const DString& itemName, size_t itemIndex) {
        // menuName: name of the MenuListBox
        // level: 0 for the first menu level
        // itemName: name of the MenuItem
        if (itemName == _T("open")) {
            // Handle the command
        }
    });
pMenu->ShowMenu(_T("menu/settings_menu.xml"), ptScreen,
                ui::MenuPopupPosType::RIGHT_BOTTOM);
```

Notes:

- The `point` parameter of `ShowMenu()` is in screen coordinates, not window client coordinates.
- The framework destroys the menu after it closes; do not `delete pMenu` yourself.
- If `SetSkinFolder()` is not called, the default is `"menu"`. If menu paths are relative to the window resource directory, set it to `GetResourcePath().ToString()`.

### 0.3 Menu Bar

Declare a menu bar in XML, then add top-level menus with `MenuBarItem` or from C++:

```xml
<MenuBar name="menu_bar" height="36" bkcolor="bg_menu_bar" padding="4,0,0,0">
    <MenuBarItem id="file" text="File" xml_path="menu/file_menu.xml"/>
    <MenuBarItem id="edit" text="Edit" xml_path="menu/edit_menu.xml"/>
</MenuBar>
```

C++ event handling:

```cpp
auto* pMenuBar = dynamic_cast<ui::MenuBar*>(FindControl(_T("menu_bar")));
if (pMenuBar != nullptr) {
    pMenuBar->AttachMenuBarItemActivated(
        [](const DString& menuItemId, const DString& menuName, int32_t level,
           const DString& itemName, size_t itemIndex) {
            // menuItemId: id of the MenuBarItem
            // itemName: name of the activated MenuItem
        });
}
```

---

## 1. Menu Components

| Class/Node | Purpose |
| :--- | :--- |
| `Menu` | Popup menu window; loads menu XML, positions, shows, and closes the menu |
| `MenuListBox` | Container for menu items in menu XML; its `name` becomes `menuName` in callbacks |
| `MenuItem` | Menu item; its `name` is the command ID and it can contain text, icons, submenus, or normal controls |
| `SubMenu` | Submenu container; recommended new format that supports normal controls inside submenus |
| Nested `MenuItem` | Legacy-compatible format that nests `MenuItem` directly under a parent `MenuItem` |
| `MenuBar` | Menu bar at the top of a window; manages multiple top-level menus |
| `MenuBarItem` | Top-level menu item in a menu bar; binds a menu XML file or an inline `Menu` |

Relationship between popup menus and menu bars:

- Popup menus use `Menu` plus menu XML; suitable for context menus, dropdowns, and tray menus.
- Menu bars use `MenuBar`; each top-level menu still opens a `Menu` window.
- When a menu item is activated (mouse click or Enter key), the event is reported through `AttachMenuItemActivated()`.

---

## 2. Menu XML

### 2.1 Root Node

The root node of a menu XML is `Window`, with a `MenuListBox` inside:

```xml
<?xml version="1.0" encoding="utf-8"?>
<Window class="menu_window">
    <MenuListBox class="menu" name="main_menu" padding="0,4,0,4">
        <!-- Menu items -->
    </MenuListBox>
</Window>
```

- `Window class="menu_window"`: menu window style, usually including shadows and rounded corners.
- `MenuListBox class="menu"`: menu item container style.
- `MenuListBox name`: becomes `menuName` in callbacks, useful for distinguishing menus.
- `padding`: top/bottom padding of the menu content, usually `0,4,0,4`.

### 2.2 Simple Text Menu Item

If the theme's `menu_element` already defines text styling, `text` can be used directly:

```xml
<MenuItem class="menu_element" name="open" text="Open" width="180"/>
<MenuItem class="menu_element" name="save" text="Save" width="180"/>
```

`name` is the command ID used by business code to identify the selected item.

### 2.3 Icon and Text Menu Item

Use child controls when the item needs an icon, shortcut text, or a custom layout:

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

Key points:

- Child controls intercept mouse input by default, so the menu item may not receive clicks. Disable input on decorative controls with `mouse_enabled="false"` and `keyboard_enabled="false"`.
- Use `margin` to control the gap between the icon and text.
- For multilingual text, replace `text` with `text_id`.

### 2.4 Submenus

`SubMenu` is recommended because it supports normal controls inside the submenu:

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

The legacy-compatible format nests `MenuItem` directly:

```xml
<MenuItem class="menu_element" name="recent" width="180">
    <MenuItem class="menu_element" name="recent_1" text="File 1" width="220"/>
    <MenuItem class="menu_element" name="recent_2" text="File 2" width="220"/>
</MenuItem>
```

Differences:

- `SubMenu` is the newer format and allows normal controls inside the submenu.
- Directly nested `MenuItem` is the legacy format, kept for compatibility.
- New projects should use `SubMenu`.

Submenus use a separate template, `submenu.xml` by default. Change it with `SetSubMenuXml()`:

```cpp
pMenu->SetSubMenuXml(_T("submenu.xml"), _T("submenu"));
```

### 2.5 Separator

```xml
<Box class="menu_split_box">
    <Control class="menu_split_line"
             mouse_enabled="false" keyboard_enabled="false"/>
</Box>
```

### 2.6 Checkable Menu Items

A menu item can contain a `CheckBox`:

```xml
<MenuItem class="menu_element" name="sort_asc" width="180">
    <CheckBox class="menu_checkbox" name="check_sort_asc"
              text="Sort ascending" selected="true"
              mouse_enabled="false" keyboard_enabled="false"/>
</MenuItem>
```

Notes:

- `mouse_enabled="false"` lets clicks reach the `MenuItem` and trigger the menu item callback.
- Checked state is business state; read and update it in the callback. `CheckBox` does not persist it automatically.
- If the check box should handle mouse input itself, keep `mouse_enabled="true"`, but the menu item callback may not fire; handle the `CheckBox` event instead.

### 2.7 Inserting Normal Controls

Menus can contain normal controls such as `HBox`, `Slider`, and `Label`, for example to implement volume or color controls:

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

Notes:

- Keep `mouse_enabled="true"` for interactive controls such as `Slider`.
- Disable input for display-only controls so they do not interfere with menu item clicks.
- Match the width and height of normal controls to the menu row height.

### 2.8 Multilingual Text

Menu text supports multilingual attributes:

- `text_id`: multilingual resource ID for menu item text.
- `MenuBarItem` uses `text_id` for the top-level menu text.
- Icons and shortcut text can also use `text_id` on `Label` / `Button`.

---

## 3. C++ Usage

### 3.1 Context Menu: AttachPopupMenu

`Control::AttachPopupMenu()` is the recommended way to bind a context menu:

```cpp
pControl->AttachPopupMenu(
    _T("menu/settings_menu.xml"),
    [](const DString& itemName, size_t itemIndex) {
        // A menu item was activated
    },
    [](ui::Menu* pMenu, ui::Control* pSender) {
        // The menu was created; adjust items dynamically
    });
```

Features:

- Handles right-click coordinates, screen-edge alignment, and menu lifetime automatically.
- Supports the keyboard context-menu key and `Shift+F10`.
- Menu XML paths are relative to the window resource directory.
- `pMenu` in `creatingCallback` is valid only during the callback; do not store it.

Remove the binding with:

```cpp
pControl->DetachPopupMenu();
```

### 3.2 Create and Show Manually

```cpp
auto* pMenu = new ui::Menu(this, pAnchorControl);

// Menu resource root; defaults to "menu" when not set
pMenu->SetSkinFolder(GetResourcePath().ToString());

// Submenu template; defaults to "submenu.xml" with insert node name "submenu"
pMenu->SetSubMenuXml(_T("submenu.xml"), _T("submenu"));

// Menu item activation callback
pMenu->AttachMenuItemActivated(
    [](const DString& menuName, int32_t level,
       const DString& itemName, size_t itemIndex) {
        // Handle the menu command
    });

// Show the menu; point is in screen coordinates
pMenu->ShowMenu(_T("menu/settings_menu.xml"), screenPoint,
                ui::MenuPopupPosType::RIGHT_BOTTOM);
```

After `ShowMenu()` returns, you can find menu items with `FindControl()` for further operations. The framework destroys the menu after it closes; do not `delete` it yourself.

### 3.3 Menu Item Events

Common callback:

```cpp
pMenu->AttachMenuItemActivated(
    [](const DString& menuName, int32_t level,
       const DString& itemName, size_t itemIndex) {
        // menuName: name of the MenuListBox
        // level: 0 for the first level, 1 for the second level, and so on
        // itemName: name of the MenuItem
        // itemIndex: index of the menu item
    });
```

You can also bind a single menu item directly:

```cpp
auto* pItem = pMenu->GetMenuItemByName(_T("open"));
if (pItem != nullptr) {
    pItem->AttachClick([](const ui::EventArgs&) {
        // Handle the click
        return true;
    });
}
```

Prefer `AttachMenuItemActivated` for centralized command dispatch instead of binding every item individually.

### 3.4 Adding and Removing Items Dynamically

```cpp
auto* pItem = new ui::MenuItem(pMenu);
pItem->SetClass(_T("menu_element"));
pItem->SetName(_T("dynamic_item"));
pItem->SetText(_T("Dynamic item"));
pMenu->AddMenuItem(pItem);
pMenu->RefreshMenuLayout();
```

Common methods:

- `Menu::AddMenuItem()` / `AddMenuItemAt()`: add menu items.
- `Menu::RemoveMenuItem()` / `RemoveMenuItemAt()`: remove menu items.
- `Menu::GetMenuItemByName()`: find an item by `name`.
- `Menu::RefreshMenuLayout()`: refresh layout after dynamic changes.
- `MenuItem::AddSubMenuItem()` / `RemoveSubMenuItem()`: add or remove submenu items.

The menu owns its menu items; usually you do not need to delete items added through `AddMenuItem()`.

### 3.5 Menu Bar

XML approach:

```xml
<MenuBar name="menu_bar" height="36" bkcolor="bg_menu_bar" padding="4,0,0,0">
    <MenuBarItem id="file" text="File" xml_path="menu/file_menu.xml"/>
    <MenuBarItem id="edit" text="Edit" text_id="STRID_MENU_EDIT"
                 xml_path="menu/edit_menu.xml"/>
</MenuBar>
```

Inline menu:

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

C++ approach:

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
            // menuItemId: id of the top-level menu
            // itemName: name of the activated MenuItem
        });
}
```

Menu bar features:

- Click to open; hovering switches between top-level menus.
- Keyboard `F10` / `Alt` activates the menu bar; arrow keys switch menus.
- `AddTopMenu` / `InsertTopMenu` / `RemoveTopMenu` add or remove top-level menus dynamically.
- `SetTopMenuText` / `SetTopMenuEnabled` / `SetTopMenuVisible` update top-level menu state.
- `SetActiveTopMenuIndex` opens a specific top-level menu; `ClosePopupMenu` closes the popup.

### 3.6 Popup Position and Focus

`ShowMenu()` position types:

| Value | Meaning |
| :--- | :--- |
| `RIGHT_BOTTOM` | Bottom-right of the point, with intelligent screen-edge avoidance |
| `RIGHT_TOP` | Top-right of the point, with intelligent avoidance |
| `LEFT_BOTTOM` | Bottom-left of the point, with intelligent avoidance |
| `LEFT_TOP` | Top-left of the point, with intelligent avoidance |
| `RIGHT_BOTTOM_N` | Bottom-right, non-intelligent alignment |
| `RIGHT_TOP_N` | Top-right, non-intelligent alignment |
| `LEFT_BOTTOM_N` | Bottom-left, non-intelligent alignment |
| `LEFT_TOP_N` | Top-left, non-intelligent alignment |

- Types ending in `_N` do not avoid screen edges and may go off-screen.
- `point` is in screen coordinates; prefer `AttachPopupMenu()` for context menus.
- With `noFocus=true`, the menu does not activate the window and does not steal focus, but keyboard operation may be limited. The default is `false`.

---

## 4. Skins and Resources

- `Menu::SetSkinFolder()` sets the menu resource root; the default is `"menu"`.
- Images, fonts, colors, and other resources referenced by menu XML are resolved relative to this root.
- The submenu template defaults to `submenu.xml`, and the insertion node defaults to `submenu`.
- Menu windows usually use the `menu_window` style, menu items use `menu_element`, and separators use `menu_split_box` / `menu_split_line`.
- Shadows and rounded corners are controlled by the `menu_window` style; usually you do not need to configure a layered window manually.

Common resource locations:

- `bin/resources/themes/default/public/menu/`: shared menu styles and `submenu.xml`.
- `bin/resources/themes/default/controls/menu/`: example menu XML files.
- `bin/resources/themes/default/controls/menu/settings_menu.xml`: complete menu example.

---

## 5. FAQ

### 5.1 The context menu does not appear

- Check that `AttachPopupMenu()` is called on the control and `menuXml` is not empty.
- Check that the menu XML exists relative to the window resource directory.
- Check that the control's `enabled` / `mouse_enabled` are `true`.
- Check whether the parent container has `mouse_child="false"`.

### 5.2 Clicking a menu item does not trigger the callback

- Check that the menu item has a `name`; `name` is the command ID passed to the callback.
- Check whether child controls intercept mouse input; decorative controls should use `mouse_enabled="false"`.
- Check that you are using the right callback: the action callback of `AttachPopupMenu` for context menus, or `AttachMenuItemActivated()` for manually created menus.
- Check whether the menu item is disabled.

### 5.3 A submenu does not appear

- Use `<SubMenu>` for the new format or directly nested `<MenuItem>` for the legacy format; do not mix the hierarchy incorrectly.
- Check that the submenu template `submenu.xml` exists.
- When using `SetSubMenuXml()`, make sure the file name and insertion node name are correct.

### 5.4 Checked state does not update

- `CheckBox` state is not synchronized to business data automatically; read and store it in the callback.
- When the menu opens again, set `selected` in the `creatingCallback` of `AttachPopupMenu` or after creating the `Menu`.
- If the `CheckBox` handles mouse input itself, the menu item callback may not fire; decide which layer should handle the click.

### 5.5 The menu position is wrong

- `ShowMenu()` uses screen coordinates, not client coordinates.
- Convert client coordinates with `ClientToScreen()` first.
- Prefer `AttachPopupMenu()` for context menus; it handles coordinates and screen edges automatically.

### 5.6 The menu bar does not show menus

- Each `MenuBarItem` must have `text` or `text_id`, and must have `xml_path` or a child `<Menu>`.
- When adding menus from C++, check the `menuXmlPath` passed to `AddTopMenu()`.
- Check the `MenuBar` height and whether its parent allocates space for it.

### 5.7 Dynamically added items do not appear

- Call `RefreshMenuLayout()` after modifying menu items.
- Make sure new menu items have `class` and a size.
- Items added in the `creatingCallback` of `AttachPopupMenu` apply to the current popup; do not store `pMenu` after the callback returns.

### 5.8 Menu item text is clipped

- Set a sufficient `width`, or use `width="auto"`.
- Check the `margin`, font, and `textpadding` of `menu_text`.
- Reserve more space for English and other languages.

---

## 6. API Reference

### Menu

| Method | Purpose |
| :--- | :--- |
| `Menu(Window*, Control*, MenuBar*)` | Create a menu with a parent window, related control, and menu bar |
| `SetSkinFolder()` | Set the menu resource root |
| `SetSubMenuXml()` | Set the submenu template and insertion node name |
| `ShowMenu()` | Load and show the menu; coordinates are in screen space |
| `CloseMenu()` | Close the menu |
| `AttachMenuItemActivated()` | Menu item activation callback |
| `AddMenuItem()` / `AddMenuItemAt()` | Add menu items |
| `RemoveMenuItem()` / `RemoveMenuItemAt()` | Remove menu items |
| `GetMenuItemByName()` | Find a menu item by name |
| `RefreshMenuLayout()` | Refresh the menu layout |

### MenuItem

| Method | Purpose |
| :--- | :--- |
| `AddSubMenuItem()` / `AddSubMenuItemAt()` | Add submenu items |
| `RemoveSubMenuItem()` / `RemoveSubMenuItemAt()` | Remove submenu items |
| `GetSubMenuItemByName()` | Find a submenu item by name |
| `Activate()` | Activate the menu item |

### MenuBar

| Method | Purpose |
| :--- | :--- |
| `AddTopMenu()` / `InsertTopMenu()` | Add or insert a top-level menu |
| `RemoveTopMenu()` | Remove a top-level menu |
| `GetTopMenu()` | Get top-level menu information |
| `SetTopMenuText()` | Change top-level menu text |
| `SetTopMenuEnabled()` / `SetTopMenuVisible()` | Change top-level menu state |
| `SetActiveTopMenuIndex()` | Open a specific top-level menu |
| `ClosePopupMenu()` | Close the current popup menu |
| `AttachMenuBarItemActivated()` | Menu item activation callback |
| `AttachMenuBarActiveChanged()` | Active top-level menu change callback |

### Control

| Method | Purpose |
| :--- | :--- |
| `AttachPopupMenu()` | Bind a context menu to a control |
| `DetachPopupMenu()` | Remove the context menu binding |

---

## 7. Examples

- [examples/controls/TestForm.cpp](../examples/controls/TestForm.cpp): context menu and `AttachPopupMenu` examples.
- [examples/render/RenderForm.cpp](../examples/render/RenderForm.cpp): `MenuBar` example.
- [settings_menu.xml](../bin/resources/themes/default/controls/menu/settings_menu.xml): complete menu example with icons, submenus, separators, checkable items, and normal controls.
- [submenu.xml](../bin/resources/themes/default/public/menu/submenu.xml): default submenu template.

Related documents:

- [Control.en.md](Control.en.md): common control attributes, events, and C++ operations.
- [Box.en.md](Box.en.md): common containers and layout used in menu XML.
- [XmlNode.en.md](XmlNode.en.md): XML node names and control classes.
- [Theme.en.md](Theme.en.md): menu styles and `Class` configuration.
