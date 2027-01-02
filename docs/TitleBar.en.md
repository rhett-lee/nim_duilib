English | [简体中文](TitleBar.md)

## Self-Drawn Title Bar Usage Guide

This document defines the unified size, structure, and window-button guidelines for self-drawn
title bars, along with common issues and a checklist. Following it keeps title bars aligned and
non-overlapping in both Chinese and English layouts.

When a window uses a self-drawn title bar (`use_system_caption="false"`, or it contains a
`window_title_bar`), follow the unified specification below for the title bar size, font,
icon, and window buttons. All sample windows in the repository follow this specification;
see the window XML files under `bin/resources/themes/default`.

For the meaning of title-bar-related window attributes (`caption`, `sys_menu`,
`sys_menu_rect`, etc.), see the window attributes document: [Window.en.md](Window.en.md).

## Contents

* [1. Unified Specification](#1-unified-specification)
* [2. Standard Structure](#2-standard-structure)
* [3. Window Button Classes and Control Names](#3-window-button-classes-and-control-names)
* [4. Key Rules](#4-key-rules)
* [5. Common Issues](#5-common-issues)
* [6. Checklist](#6-checklist)
* [7. Reference Files](#7-reference-files)

## 1. Unified Specification

| Item | Where to configure | Unified value | Notes |
| :--- | :--- | :--- | :--- |
| Title bar height | `caption` of `Window` | `0,0,0,${SIZE_TITLEBAR_HEIGHT}` | Defines both the draggable area and the visual height; they must match |
| System menu area | `sys_menu_rect` of `Window` | `0,0,${SIZE_TITLEBAR_HEIGHT},${SIZE_TITLEBAR_HEIGHT}` | Must match the title bar height; the feature is disabled if not set |
| Title bar container | `HBox class="window_title_bar"` | Shared class in `global.xml` | Already contains the control name `window_title_bar`, `width="stretch"`, `height="${SIZE_TITLEBAR_HEIGHT}"`, `bkcolor="bg_titlebar"`, and the inactive background color |
| Top-left icon | `Control class="title_bar_logo"` | Shared class in `global.xml` | Already contains `${SIZE_TITLE_LOGO}` (18), `margin="8,0,0,0"`, `valign="center"`, and the logo image |
| Title text | `Label class="title_bar_title"` | Shared class in `global.xml` | Already contains the control name `title_bar_title`, `font="system_regular_14"`, `margin="8,0,0,0"`, `valign="center"`; stretched titles override `margin="8,0,8,0"` |
| Normal window buttons | `Button` referencing a window button class | Size defined by the class in `global.xml` | `btn_window_base` provides `${SIZE_WND_BTN_WIDTH}`×`${SIZE_WND_BTN_HEIGHT}` (40×32); the window XML only writes `margin="0,2,0,2"` |
| Maximize/Restore | `Box` + two `Button`s | The outer `Box` sets the size; the classes provide `stretch` | `Box` is `${SIZE_WND_BTN_WIDTH}`×`${SIZE_WND_BTN_HEIGHT}` with `margin="0,2,0,2"`; stretching and `margin="0"` come from the classes |
| Close button | `Button` referencing a window button class | `btn_window_close` sets `height="stretch"` | Width comes from the base class and the height fills the bar; the window XML only writes `margin="0"` |

The `${SIZE_*}` variables are defined in the "size and path variables" section of
[global.xml](../bin/resources/themes/default/global.xml). Attributes of the `Window` node
(`caption`, `sys_menu_rect`, etc.) also expand variables, so write
`caption="0,0,0,${SIZE_TITLEBAR_HEIGHT}"` and changing `SIZE_TITLEBAR_HEIGHT` updates all
windows at once.

The **inactive appearance is built into the shared classes**: the container uses
`wndinactive_bkcolor="bg_titlebar_inactive"`, the title uses
`wndinactive_text_color="text_default_inactive"`, and the 9 window-button classes use
`wndinactive_normal_image` (SVG replacement color `${SVG_COLOR_INACTIVE}`). Window XML files
do not need any `wndinactive_*` attributes; override them on an instance only when a window
needs a different inactive look. See the "Inactive window attributes" section in
[Control.en.md](Control.en.md) for attributes and fallback rules.

## 2. Standard Structure

```xml
<Window size="900,600" caption="0,0,0,${SIZE_TITLEBAR_HEIGHT}"
        snap_layout_menu="true" sys_menu="true"
        sys_menu_rect="0,0,${SIZE_TITLEBAR_HEIGHT},${SIZE_TITLEBAR_HEIGHT}"
        shadow_type="default" size_box="4,4,4,4" icon="public/caption/logo.ico">
    <VBox bkcolor="bg_window_main">
        <!-- Title bar (name, width/height, background and inactive background come from the shared class) -->
        <HBox class="window_title_bar">
            <!-- Left: icon + title (shared classes; control names come from the classes) -->
            <HBox margin="0,0,30,0" valign="center" width="auto" height="auto" mouse_enabled="false">
                <Control class="title_bar_logo"/>
                <Label class="title_bar_title" text_id="STRID_XXX_WINDOW_TITLE"/>
            </HBox>
            <!-- Middle spacer: takes the remaining width -->
            <Control mouse_enabled="false"/>
            <!-- Right: window buttons (add/remove as needed; do not change existing button types) -->
            <HBox margin="0,0,0,0" valign="center" width="auto" height="${SIZE_TITLEBAR_HEIGHT}">
                <Button class="btn_switch_theme" margin="0,2,0,2"/>
                <Button class="btn_switch_language" margin="0,2,0,2"/>
                <Button class="btn_window_min" margin="0,2,0,2"/>
                <!-- Maximize/Restore: stacked in the same cell; the framework toggles visibility -->
                <Box height="${SIZE_WND_BTN_HEIGHT}" width="${SIZE_WND_BTN_WIDTH}" margin="0,2,0,2">
                    <Button class="btn_window_max" margin="0"/>
                    <Button class="btn_window_restore" visible="false" margin="0"/>
                </Box>
                <!-- Close button: full height, flush right, no gaps -->
                <Button class="btn_window_close" margin="0"/>
            </HBox>
        </HBox>

        <!-- Content area -->
        <VBox bkcolor="bg_window_main" padding="10,8,10,10">
        </VBox>
    </VBox>
</Window>
```

## 3. Window Button Classes and Control Names

Both button appearance and control names are defined by classes in the theme (see
[global.xml](../bin/resources/themes/default/global.xml)). Window XML only writes `class`
and layout attributes; it no longer writes `name`.

| Button class | Control name in the class (`control_name`) | Purpose | Size |
| :--- | :--- | :--- | :--- |
| `btn_window_min` | `btn_window_min` | Minimize | 40×32 |
| `btn_window_max` | `btn_window_max` | Maximize | Inside a 40×32 `Box`, stretched |
| `btn_window_restore` | `btn_window_restore` | Restore | Stacked with maximize, initially `visible="false"` |
| `btn_window_fullscreen` | `btn_window_fullscreen` | Full screen | 40×32 |
| `btn_window_close` | `btn_window_close` | Close | 40×`stretch` |
| `btn_switch_theme` | `btn_window_theme` | Switch theme (framework binds the menu) | 40×32 |
| `btn_switch_language` | `btn_window_language` | Switch language (framework binds the menu) | 40×32 |
| `btn_window_settings` | `settings` | Settings entry | 40×32 |
| `btn_page_fullscreen` | `btn_view_fullscreen` | Page full screen (not window full screen) | 40×32 |

Notes:

- On `<Class>`, `name` is the class name; the control name is specified with `control_name`.
  In `Control::SetAttribute`, `control_name` is an alias of `name`. An instance can still
  override it by writing `name`.
- The control names `btn_window_min`, `btn_window_max`, `btn_window_restore`,
  `btn_window_close`, `btn_window_fullscreen`, `btn_window_theme`, and
  `btn_window_language` are recognized and bound by `WindowImplBase`
  (see [WinImplBase.cpp](../duilib/Utils/WinImplBase.cpp)).
- The `_11` suffix in class names is a style version suffix; the icon size is controlled
  by `SIZE_WND_ICON` (default 20).
- Window button width and height are defined by the classes in `global.xml`
  (`btn_window_base` is 40×32; the close class uses `stretch` height), so the window XML
  no longer writes `width`/`height`.
- Keep the existing set of title bar buttons unchanged; only adjust appearance attributes
  such as size and margins according to this specification.

## 4. Key Rules

1. **`caption` must match the title bar height**
   The last value of `caption` is the distance from the top of the window to the draggable
   area, i.e. the title bar height. If they differ, you get either "buttons clickable but
   the window cannot be dragged" or extra blank space below the title bar. Both `caption`
   and `sys_menu_rect` expand variables, so always write
   `caption="0,0,0,${SIZE_TITLEBAR_HEIGHT}"` and
   `sys_menu_rect="0,0,${SIZE_TITLEBAR_HEIGHT},${SIZE_TITLEBAR_HEIGHT}"`.

2. **The close button must fill the height and sit flush to the edges**
   `btn_window_close` already sets `height="stretch"`; write only `margin="0"` in the
   window XML. The button then matches the title bar height and sits flush with the top
   and right edges. Do not use `margin="0,0,0,2"` or override the height in XML,
   otherwise gaps appear above or to the right of the close button.

3. **Normal buttons keep 2 px above and below**
   Title bar 36, button height 32, `margin="0,2,0,2"` — the three values align vertically.
   Button width and height come from the classes; do not override them in window XML.
   To resize the whole bar, change `SIZE_TITLEBAR_HEIGHT` and `SIZE_WND_BTN_HEIGHT`
   (keeping a difference of 4).

4. **Maximize/Restore use a stacked container**
   The outer `Box` uses `${SIZE_WND_BTN_WIDTH}`×`${SIZE_WND_BTN_HEIGHT}` and
   `margin="0,2,0,2"`; the inner buttons' `width="stretch" height="stretch" margin="0"`
   come from their classes, so the window XML only writes `class`, `visible`, and
   similar attributes. The framework toggles their `visible` state by window state, so both
   are never shown at the same time.

5. **Use the shared class for title text**
   The title `Label` uses `class="title_bar_title"` directly (defined in `global.xml`
   with `font="system_regular_14"`, `margin="8,0,0,0"`, and `valign="center"`).
   Stretched titles override `margin="8,0,8,0"`; do not repeat the font and alignment
   attributes in each XML.

6. **Percent-width titles must override the margin**
   If the title `Label` uses `width="100%"`, add `margin="0"`; otherwise the left margin
   from the class makes the title overflow and squeeze the right-side buttons. Use
   `text_padding` to indent the text instead.

7. **Title bars with tabs or other complex content**
   See `cef_browser.xml` / `webview2_browser.xml`: the outer bar also uses
   `class="window_title_bar"` (the control name comes from the class), and the window buttons
   go into an inner `HBox width="auto" height="${SIZE_TITLEBAR_HEIGHT}"` (no `name` needed).
   Both use `${SIZE_TITLEBAR_HEIGHT}`.

8. **Floating title bars**
   Some windows (e.g. `chat/login.xml`) have no title bar background and only float buttons
   in the top-right corner. They still follow the same button size and margin rules, and
   the close button is still 40 wide with full height.

9. **Where the shared classes live**
   `title_bar_logo` and `title_bar_title` are defined in
   [global.xml](../bin/resources/themes/default/global.xml). If a window needs its own
   logo image (e.g. `chat/wechat.xml`), keep `class="title_bar_logo"` and override
   `bkimage`.

## 5. Common Issues

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| 2–4 px gap above/right of the close button | Button height is fixed, or bottom/right margin is not 0 | Reference `btn_window_close` (height is already `stretch`) and write only `margin="0"` in the window XML |
| Blank space below the title bar after shrinking it | Only `caption` was changed, not the container height | Update both `caption` and `SIZE_TITLEBAR_HEIGHT` |
| Too little space between title and right buttons | Title right margin is 0 and there is no spacer | Use `margin="8,0,8,0"`, or keep the middle `<Control/>` spacer |
| Title text hidden behind buttons | Percent/fixed title width is too large | Remove `margin` from percent-width titles, or use `width="stretch"` |
| Title font differs from other windows | `title_bar_title` is not used, or `font` is overridden | Use `class="title_bar_title"` |
| Maximize and restore buttons shown together | No stacked `Box`, or neither is hidden | Use a `${SIZE_WND_BTN_WIDTH}`×`${SIZE_WND_BTN_HEIGHT}` stacked `Box` and set the restore button to `visible="false"` initially |

## 6. Checklist

- [ ] `caption="0,0,0,${SIZE_TITLEBAR_HEIGHT}"`, `sys_menu_rect="0,0,${SIZE_TITLEBAR_HEIGHT},${SIZE_TITLEBAR_HEIGHT}"` (if the system menu is enabled)
- [ ] Title bar container uses `class="window_title_bar"`; the right-side button group has the same height `${SIZE_TITLEBAR_HEIGHT}`
- [ ] Logo uses `class="title_bar_logo"` (override `bkimage` for custom images)
- [ ] Title uses `class="title_bar_title"`; stretched titles override `margin="8,0,8,0"` and no `name` is written
- [ ] Normal buttons reference the window button classes; sizes come from the classes, so write only `margin="0,2,0,2"`
- [ ] Maximize/Restore are inside a `${SIZE_WND_BTN_WIDTH}`×`${SIZE_WND_BTN_HEIGHT}` `Box`; the classes provide the stretching
- [ ] Close button references `btn_window_close` (height `stretch` is in the class); write only `margin="0"`
- [ ] Titles neither wrap nor overlap buttons in both Chinese and English UI
- [ ] The types and number of existing title bar buttons are unchanged

## 7. Reference Files

| File | Description |
| :--- | :--- |
| [Window.en.md](Window.en.md) | Window attributes (`caption`, `use_system_caption`, `sys_menu_rect`, etc.) |
| [global.xml](../bin/resources/themes/default/global.xml) | Window button classes and icon size definitions |
| [label.xml](../bin/resources/themes/default/controls/label.xml) | Minimal title bar example |
| [controls.xml](../bin/resources/themes/default/controls/controls.xml) | Title bar with a full set of buttons |
| [cef_browser.xml](../bin/resources/themes/default/cef_browser/cef_browser.xml) | Title bar with tabs and window buttons |
| [login.xml](../bin/resources/themes/default/chat/login.xml) | Floating title bar example |
