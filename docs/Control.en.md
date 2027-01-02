English | [简体中文](Control.md)

> Last synced: 2026-11-30

# Control Usage Guide

This guide explains the basic usage, selection, and common patterns of nim_duilib controls. The complete per-control attribute tables are in "Control Attribute Reference" at the end. Read this guide first, then look up attributes by control name.

- For containers and layout (`HBox`, `VBox`, `ScrollBox`, `ListBox`, etc.), see [Box.en.md](Box.en.md).
- For control events, see [Events.en.md](Events.en.md). For binding events directly in XML, see [XmlEvents.en.md](XmlEvents.en.md).
- For themes, colors, and fonts, see [Theme.en.md](Theme.en.md), [ThemeColor.en.md](ThemeColor.en.md), and [Global.en.md](Global.en.md).

## Contents

- [0. Quick Start](#0-quick-start)
- [1. Control Basics](#1-control-basics)
- [2. Choosing a Control](#2-choosing-a-control)
- [3. Common Patterns](#3-common-patterns)
- [4. Styles and Themes](#4-styles-and-themes)
- [5. Operating Controls from C++](#5-operating-controls-from-c)
- [6. FAQ](#6-faq)
- [7. Control Attribute Reference](#7-control-attribute-reference)

---

## 0. Quick Start

A typical form fragment:

```xml
<!-- The example omits class; use a control Class defined in your theme -->
<VBox width="stretch" height="auto" child_margin_y="8">
    <HBox width="stretch" height="auto" child_margin_x="8" child_margin_y="8">
        <Label text="Name:" width="auto" height="28" valign="center"/>
        <RichEdit class="rich_edit_simple rich_edit_simple_border" name="edit_name" width="stretch" height="28"/>
        <Button name="btn_ok" text="OK" width="88" height="32"/>
    </HBox>
    <Label name="label_result" width="stretch" height="auto"/>
</VBox>
```

Corresponding C++ code:

```cpp
void MyForm::OnInitWindow()
{
    auto* pButton = dynamic_cast<ui::Button*>(FindControl(_T("btn_ok")));
    if (pButton != nullptr) {
        pButton->AttachClick([this](const ui::EventArgs&) {
            auto* pEdit = dynamic_cast<ui::RichEdit*>(FindControl(_T("edit_name")));
            auto* pLabel = dynamic_cast<ui::Label*>(FindControl(_T("label_result")));
            if (pEdit != nullptr && pLabel != nullptr) {
                pLabel->SetText(pEdit->GetText());
            }
            return true;
        });
    }
}
```

Integration steps:

1. Declare the control in the window XML and set `class`, `name`, `width`, `height`, and other attributes.
2. To operate on it from C++, use `FindControl()` with its `name` and cast to the concrete control type.
3. Bind events with `AttachClick()` and similar methods; see [Events.en.md](Events.en.md) for the full event list.
4. Change text, attributes, and visibility with `SetText()`, `SetAttribute()`, `SetVisible()`, and related methods.
5. Keep visual appearance in the theme's `Class`; keep layout and business-related attributes in the window XML.

---

## 1. Control Basics

### 1.1 XML Declaration

All controls derive from `Control`. The basic XML form is:

```xml
<Button class="btn_primary"
        name="btn_ok"
        text="OK"
        width="88"
        height="32"
        margin="0,0,8,0"
        tooltip_text="Confirm"/>
```

Notes:

- `class`: style name, usually a `<Class>` defined in the theme. Multiple styles are separated by spaces and must be the first attribute.
- `name`: control name, preferably unique within the window; `FindControl()` looks up controls by name.
- `width` / `height`: supports fixed values, `auto`, `stretch`, and percentages.
- For the mapping between XML node names and control classes, see [XmlNode.en.md](XmlNode.en.md).

### 1.2 Common Attributes

| Attribute | Description |
| :--- | :--- |
| `class` | Control style: colors, images, fonts, rounded corners, and other defaults |
| `name` | Control name used by `FindControl()` |
| `width` / `height` | Size; `stretch` is allocated by the parent, `auto` uses content size, and fixed values or percentages are also supported |
| `min_width` / `max_width` | Width bounds; the final width is clamped during layout |
| `min_height` / `max_height` | Height bounds |
| `margin` / `padding` | Outer/inner spacing, in left, top, right, bottom order |
| `halign` / `valign` | Alignment inside the parent container or cell |
| `visible` | Whether the control is visible |
| `enabled` | Whether the control is enabled; disabled controls do not respond to mouse or keyboard input |
| `mouse_enabled` | Whether the control responds to the mouse; can disable mouse input while `enabled=true` |
| `alpha` | Overall opacity, 0–255 |
| `tooltip_text` / `tooltip_text_id` | Tooltip text / multilingual resource ID |
| `cursor_type` | Mouse cursor type, such as `hand`, `ibeam`, or `size_we` |
| `tab_stop` | Whether the control participates in TAB focus navigation |
| `no_focus` | Whether to prevent focus; `true` also removes it from TAB focus navigation |
| `show_focused_rect` | Whether to draw the keyboard focus rectangle |
| `state` | Current state: `normal`, `hovered`, `pressed`, or `disabled` |
| `normal_image` / `hovered_image` / `pressed_image` / `disabled_image` | Background images for each state |
| `normal_color` / `hovered_color` / `pressed_color` / `disabled_color` | Colors for each state |
| `loading` | XML configuration for the loading state; see "ControlLoading and Skeleton Screens" at the end |

For more common attributes, see the `Control` basic attribute table below. All pixel values in XML are scaled according to the current DPI.

### 1.3 States and Styles

Controls usually have four states: `normal`, `hovered`, `pressed`, and `disabled`. A theme `Class` normally defines colors or images for these states:

```xml
<Class name="btn_primary"
       normal_image="file='button/normal.png'"
       hovered_image="file='button/hovered.png'"
       pressed_image="file='button/pressed.png'"
       disabled_image="file='button/disabled.png'"
       text_color="white"
       font="system_bold_14"/>
```

Business XML only needs to reference the style:

```xml
<Button class="btn_primary" name="btn_ok" text="OK" width="88" height="32"/>
```

Recommendations:

- Put colors, images, fonts, rounded corners, and other appearance attributes in `Class` instead of repeating them in every window.
- When a control needs multiple styles, separate the class names with spaces.
- Use `wndinactive_*` attributes for alternate appearance when the window is inactive; see "Inactive State Attributes" below.
- See [Theme.en.md](Theme.en.md) and [ThemeColor.en.md](ThemeColor.en.md) for theme and color conventions.

### 1.4 Event Binding

Bind events from C++ with `AttachXXX()`:

```cpp
auto* pButton = dynamic_cast<ui::Button*>(FindControl(_T("btn_ok")));
if (pButton != nullptr) {
    pButton->AttachClick([](const ui::EventArgs& args) {
        // args.pSender is the control that raised the event
        return true;
    });
}
```

Common events:

- `AttachClick`: button, check box, option, and similar clicks.
- `AttachSelect`: list item, tree node, tab, and similar selection changes.
- `AttachReturn`: Enter key in an edit control.
- For other events, search the corresponding control header for `Attach` methods or see [Events.en.md](Events.en.md).

For the complete event types, callbacks, and XML binding, see [Events.en.md](Events.en.md) and [XmlEvents.en.md](XmlEvents.en.md).

---

## 2. Choosing a Control

| Requirement | Recommended control | Notes |
| :--- | :--- | :--- |
| Display text | `Label`, `LabelBox`, `LabelHBox`, `LabelVBox` | Single/multi-line text with color, font, and alignment |
| Scrolling text | `Marquee` | Scrolls when text is too long |
| Single-line input | `RichEdit` | Single-line by default; set `multiline="true"` for multiple lines |
| Multi-line/rich text input | `RichEdit`, `RichEdit2` | Multi-line editing / cross-platform rich text editing |
| IP address input | `IPAddress` | Segmented IPv4 input |
| Hotkey input | `HotKey` | Records key combinations |
| Numeric input | `SpinBox` | Numeric input with plus/minus buttons |
| Search input | `SearchBox` | Input box with a search icon |
| Tag input | `TagInput` | Multi-tag input |
| Autocomplete | `AutoComplete` | Shows suggestions while typing |
| Button | `Button` | Normal and icon buttons |
| Multi-select/single-select | `CheckBox`, `Option`, `RadioButton` | Check box / radio button (`RadioButton` is equivalent to `Option`; prefer `RadioButton` for new code) |
| Switch | `Switch` | On/off toggle |
| Rating | `Rating` | Star rating |
| Dropdown selection | `Combo`, `FilterCombo`, `CheckCombo` | Normal / searchable / multi-select dropdown |
| Date and time | `DateTime`, `Calendar` | Date selection and calendar flyout |
| List | `VListBox`, `HListBox`, `VTileListBox`, `HTileListBox` | Selectable lists |
| Large list | `VirtualVListBox`, `VirtualHListBox` | Virtual lists that create visible items on demand |
| Tree | `TreeView`, `TreeNode`, `DirectoryTree` | Tree structures and directory trees |
| Table | `ListCtrl`, `TreeGrid`, `PropertyGrid` | Multi-column table, tree table, property table |
| Tabs | `TabCtrl` + `TabBox` | Multi-page switching |
| Menus | `Menu`, `MenuBar` | Popup menus and menu bars |
| Toolbar/status bar | `ToolBar`, `StatusBar` | Tool items and status information |
| Navigation | `NavigationView`, `Breadcrumb`, `Pagination`, `Stepper` | Side navigation, breadcrumbs, pagination, steps |
| Progress/sliders | `Progress`, `CircleProgress`, `Slider`, `RangeSlider` | Progress display and value adjustment |
| Tips/overlays | `Badge`, `Mask`, `Popover`, `Popconfirm`, `Flyout` | Badges, masks, bubble cards, overlays |
| Charts/media | `Chart`, `Timeline`, `Carousel`, `Avatar` | Charts, timelines, carousels, avatars |
| Web content | `CefControl`, `WebView2Control` | Embedded Chromium / WebView2 pages |

> The XML node for text input is `RichEdit`; there is no `Edit` node. Use the default `RichEdit` for single-line input and set `multiline="true"` for multi-line input.

For container selection, see [Box.en.md](Box.en.md).

---

## 3. Common Patterns

### 3.1 Form Rows

```xml
<HBox width="stretch" height="auto" child_margin_x="8" child_margin_y="8">
    <Label text="User name:" width="auto" height="28" valign="center"/>
    <RichEdit class="rich_edit_simple rich_edit_simple_border" name="edit_user" width="stretch" height="28"/>
</HBox>
```

- Use `width="auto"` for labels to avoid clipping in English or other languages.
- Use `width="stretch"` for input controls so they fill the remaining width.
- Row height can use `height="auto"` or a fixed value; place the whole form in a `VBox`.

### 3.2 Buttons and Selection Controls

```xml
<HBox width="stretch" height="auto" child_margin_x="8">
    <CheckBox name="check_remember" text="Remember me" width="auto" height="28"/>
    <Button name="btn_ok" text="OK" width="88" height="32"/>
</HBox>
```

- Handle `CheckBox`, `Option` and `RadioButton` state changes with `AttachClick` or `AttachSelect`.
- Prefer `Switch` for on/off states instead of simulating one with two buttons.
- Put normal, hovered, pressed, and disabled button styles in `class`.

### 3.3 Lists, Trees, and Tables

```xml
<VListBox name="list" width="stretch" height="240" vscrollbar="true">
    <ListBoxItem height="36">
        <Label text="Item 1" width="stretch" height="stretch" valign="center"/>
    </ListBoxItem>
    <ListBoxItem height="36">
        <Label text="Item 2" width="stretch" height="stretch" valign="center"/>
    </ListBoxItem>
</VListBox>
```

- Use `VListBox` / `HListBox` for small data sets.
- Use `VirtualVListBox` / `VirtualHListBox` for large data sets and provide data through `SetDataProvider()`.
- Use `ListCtrl` for multi-column tables, `TreeGrid` for tree tables, and `PropertyGrid` for property editing.
- See [Box.en.md](Box.en.md) for list layout, scrolling, and selection attributes. Examples: `examples/ListBox`, `examples/VirtualListBox`, and `examples/ListCtrl`.

### 3.4 Tabs and Navigation

```xml
<TabCtrl class="tab_ctrl" tab_box_name="main_tab" selected_id="0">
    <TabCtrlItem class="tab_ctrl_item" title="General" tab_box_item_index="0"/>
    <TabCtrlItem class="tab_ctrl_item" title="Advanced" tab_box_item_index="1"/>
</TabCtrl>

<TabBox name="main_tab" width="stretch" height="stretch" selected_id="0">
    <VBox width="stretch" height="stretch"/>
    <VBox width="stretch" height="stretch"/>
</TabBox>
```

- `TabCtrl` manages the tabs and `TabBox` manages page content; `tab_box_name` must match `TabBox::name`.
- Prefer `NavigationView` for side navigation instead of simulating it with many buttons.
- Use `ToolBar` and `StatusBar` for toolbars and status bars.

### 3.5 Progress, Loading, and Feedback

- Use `Progress` or `CircleProgress` when progress can be calculated.
- Use the `loading` attribute or `ControlLoading` for unknown-duration loading; see "ControlLoading and Skeleton Screens" below for skeleton screens.
- Use `Tooltip` / `Toast` / `Popover` for temporary tips and `Popconfirm` for confirmation.
- Use `Mask` for non-interactive overlay areas.

---

## 4. Styles and Themes

- `<Class>` entries in theme XML define default control styles; instances reference them through `class`.
- Put the `class` attribute first; separate multiple styles with spaces.
- Prefer putting colors, fonts, images, rounded corners, and borders in `Class`.
- For text that changes with language, use multilingual attributes such as `text_id` / `title_id` instead of hard-coded text.
- When variable expansion is enabled, `${VAR}` can be used in attribute values; see [Global.en.md](Global.en.md) for variable definitions.
- See [Theme.en.md](Theme.en.md) and [ThemeColor.en.md](ThemeColor.en.md) for theme, color, and font conventions.

---

## 5. Operating Controls from C++

```cpp
// Find a control by name
auto* pLabel = dynamic_cast<ui::Label*>(FindControl(_T("label_result")));

// Modify attributes
pLabel->SetText(_T("Done"));
pLabel->SetVisible(true);
pLabel->SetAttribute(_T("tooltip_text"), _T("Result"));

// Bind an event
pLabel->AttachClick([this](const ui::EventArgs&) {
    return true;
});
```

Common methods:

| Method | Description |
| :--- | :--- |
| `FindControl()` | Find a control by `name` |
| `SetAttribute()` | Set an attribute by name |
| `SetVisible()` / `SetEnabled()` | Show/hide, enable/disable |
| `SetText()` / `GetText()` | Read/write text |
| `AttachClick()` / `AttachSelect()` | Bind click/selection events |
| `SetFocus()` / `KillFocus()` | Set/clear focus |
| `SetAlpha()` | Set overall opacity |

For add/remove item methods on lists, trees, and tables, see the corresponding headers and examples.

---

## 6. FAQ

### 6.1 A control is not visible

- Check whether the parent container has zero size or clips its children.
- Check whether `visible` is `false` or `alpha` is 0.
- Check whether `width` / `height` is 0, especially when an `auto` parent has only `stretch` children.
- Check whether `class` exists and whether theme images and colors loaded correctly.

### 6.2 A control does not respond to clicks

- Check whether `enabled` and `mouse_enabled` are `true`.
- Check whether another control covers it; `float="true"` controls may be above normal controls.
- Check whether the click position is inside the control's drawable area.
- Check whether the parent container has `mouse_child="false"`.

### 6.3 Hover/pressed states do not change

- Check whether `class` defines the corresponding `hovered_*` / `pressed_*` states.
- Check whether `state` is fixed to `normal`.
- Check whether `enabled` is `false`; disabled controls do not enter hovered/pressed states.

### 6.4 Text is clipped or incomplete

- For single-line text, check whether `width` is sufficient; use `auto` or `min_width` when needed.
- For multi-line text, check `height` and line-wrapping settings.
- Reserve more width for English and other languages than for Chinese.
- Use `tooltip_text` for additional hints.

### 6.5 TAB does not focus the control

- Check whether `tab_stop` is `true`.
- Check whether `no_focus` is `true`.
- Note that Box containers (`HBox`, `VBox`, `ListBox`, `Combo`, etc.) do not support TAB focus.

### 6.6 Assertions do not fire in Release

`ASSERT` only works in Debug builds and performs no validation in Release. Do not use `ASSERT` to validate external input such as XML attributes, user input, or network data; see "Scope of `ASSERT`" below.

---

## 7. Control Attribute Reference

The following content lists complete attributes, defaults, and related C++ functions by control name. Use your editor's search (`Ctrl+F`) to find a control, for example `Button`, `ListCtrl`, or `NavigationView`.

The "Related function" column contains C++ setter methods; in XML, use the attribute name directly.

---

## Attributes of `Control` (Basic Control)

`Control` is the base class of all available controls, containing commonly used control attributes such as width, height, and margin. Generally it is not used as a concrete usable control, but often used as a placeholder; please refer to the example.

```xml
<!-- A Control that auto-stretches according to the parent container's width, generally used as a placeholder -->
<Control width="stretch"/>
```

| Attribute name | Default value | Parameter type | Function in [Control.h](../duilib/Core/Control.h) | Purpose |
| :--- | :--- | :--- | :---| :--- |
| class |  | string | SetClass|Control style; uses the attribute values defined in the style to set this control's attributes, e.g. "btn_default"; multiple styles can be specified at the same time, separated by spaces, and must be written in the first attribute position |
| enable_vars | true | bool | SetEnableVars| Whether variable expansion is supported in attribute values.<br> Example: suppose you add a variable definition line in globle.xml: `<Define name="SIZE_ICON_SMALL" value="16"/>` <br> The variable can be used in the control attribute string in XML like this: `width="${SIZE_ICON_SMALL}"` <br> In code you can also call the function to set the attribute like this: `Control::SetAttribute(_T("width"), _T("${SIZE_ICON_SMALL}"));`|
| name |  | string | SetName|Control name; it is recommended to keep it unique within the same window, otherwise it affects query efficiency and may fail to find the correct result |
| width | stretch | int / string | SetFixedWidth|Can be set to an int or string value. When the value is int, it sets the control's width value, e.g. "100"; when the value is string, "stretch" means the parent container calculates the control width, "auto" means the width is automatically calculated based on content, and if it is a percentage value like "50%", it means the expected width of the control is 50% of the parent control's width |
| height | stretch | int / string | SetFixedHeight|Can be set to an int or string value. When the value is int, it sets the control's height value, e.g. "100"; when the value is string, "stretch" means the parent container calculates the control height, "auto" means the height is automatically calculated based on content, and if it is a percentage value like "30%", it means the expected height of the control is 30% of the parent control's height  |
| min_width | -1 | int | SetMinWidth|Minimum width of the control, e.g. "30" |
| min_height | -1 | int | SetMinHeight|Minimum height of the control, e.g. "30" |
| max_width | INT32_MAX | int / string | SetMaxWidth|Maximum width of the control; description same as width |
| max_height | INT32_MAX | int / string | SetMaxHeight|Maximum height of the control; description same as height |

> **Note**: during layout the actual control size is clamped via `std::clamp(size, GetMinWidth(), GetMaxWidth())`.
> So if you change a control that already has `min_width`/`max_width` set back to `stretch` at runtime,
> you must release the bounds as well (`SetMinWidth(0)` + `SetMaxWidth(INT32_MAX)`), otherwise the size stays
> clamped to the old value; and if the bounds are set to 0, the control width becomes 0 and it is completely invisible.
| margin | 0,0,0,0 | rect | SetMargin|Margin, e.g. "2,2,2,2" |
| padding | 0,0,0,0 | rect | SetPadding|Padding, e.g. "2,2,2,2" |
| control_padding | true | bool | SetEnableControlPadding|Whether the control itself is allowed to use padding |
| halign | left | string | SetHorAlignType|Horizontal alignment of the control, e.g. "center"; supports left, center, right positions |
| valign | top | string | SetVerAlignType|Vertical alignment of the control, e.g. "center"; supports top, center, bottom positions |
| align | left,top | string | SetHorAlignType<br>SetVerAlignType |Set both horizontal and vertical alignment of the control at the same time, same function as valign and halign.<br>Optional values: left, right, hcenter, top, vcenter, bottom, separated by commas, e.g. "hcenter,vcenter" |
| float | false | bool | SetFloat|Whether to use absolute positioning, e.g. "true"|
| keep_float_pos | false | bool | SetKeepFloatPos|Set whether to keep the floating control's position relative to the parent control unchanged when the parent control's position and size are adjusted, e.g. "true"|
| bkcolor |  | string | SetBkColor|Background color string constant, e.g. "white" |
| bkcolor2 |  | string | SetBkColor2|Second background color string constant; if the second background color is set, background color gradient is supported, e.g. "blue" |
| bkcolor2_direction | "1" | string | SetBkColor2Direction|Direction of the second background color, "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left|
| fore_color |  | string | SetForeColor|Foreground color string; the foreground color is generally set to a semi-transparent color, e.g. "#10006DD9" |
| normal_color |  | string | SetStateColor|Color in normal state, e.g. "white" |
| hovered_color |  | string | SetStateColor|Color in hovered state, e.g. "white" |
| pressed_color |  | string | SetStateColor|Color in pressed state, e.g. "white" |
| disabled_color |  | string | SetStateColor|Color in disabled state, e.g. "white" |
| normal_color_margin |  | UiMargin | SetStateColorMargin|Set the color margin of the control in normal state |
| hovered_color_margin |  | UiMargin | SetStateColorMargin|Set the color margin of the control in hovered state |
| pressed_color_margin |  | UiMargin | SetStateColorMargin|Set the color margin of the control in pressed state |
| disabled_color_margin |  | UiMargin | SetStateColorMargin|Set the color margin of the control in disabled state |
| state_color_min_width |  | float | SetStateColorMinWidth|Set the minimum width of the state color area (solves the problem of line width distortion caused by DPI scaling precision loss after setting Margin) |
| state_color_min_height |  | float | SetStateColorMinHeight|Set the minimum height of the state color area (solves the problem of line width distortion caused by DPI scaling precision loss after setting Margin) |
| normal_color_round |  | UiSize | SetStateColorRound|Set the color rounded-corner size of the control in normal state |
| hovered_color_round |  | UiSize | SetStateColorRound|Set the color rounded-corner size of the control in hovered state |
| pressed_color_round |  | UiSize | SetStateColorRound|Set the color rounded-corner size of the control in pressed state |
| disabled_color_round |  | UiSize | SetStateColorRound|Set the color rounded-corner size of the control in disabled state |
| border_color |  | string | SetBorderColor|Set the border color in all states, e.g. "blue" |
| normal_border_color |  | string | SetBorderColor|Border color in normal state, e.g. "blue" |
| hovered_border_color |  | string | SetBorderColor|Border color in hovered state, e.g. "blue" |
| pressed_border_color |  | string | SetBorderColor|Border color in pressed state, e.g. "blue" |
| disabled_border_color |  | string | SetBorderColor|Border color in disabled state, e.g. "blue" |
| focused_border_color |  | string | SetFocusedBorderColor|Border color in focused state, e.g. "blue" |
| border_size | 0 | int / rect | SetBorderSize|Can be set to an int or rect value. When the value is int, the left, top, right and bottom all use this value as the width. When the value is rect type, the left, top, right and bottom borders are set respectively |
| border_dash_style |"solid"| string | SetBorderDashStyle |Line shape, optional values:<br>"solid": solid line<br>"dash": dashed line composed of short dashes<br>"dot": dotted line composed of dots<br>"dash_dot": alternating dash-dot line<br>"dash_dot_dot": alternating dash-dot-dot line|
| borders_on_top | true | bool | SetBordersOnTop|Whether the border is on the top layer (i.e. child controls are drawn first, then the border, to avoid the border being covered by child controls)|
| left_border_size | 0 | int | SetLeftBorderSize|Left border size, e.g. "1"; if this value is set greater than 0, the border_size attribute setting will be ignored |
| top_border_size | 0 | int | SetTopBorderSize|Top border size, e.g. "1"; if this value is set greater than 0, the border_size attribute setting will be ignored |
| right_border_size | 0 | int | SetRightBorderSize|Right border size, e.g. "1"; if this value is set greater than 0, the border_size attribute setting will be ignored |
| bottom_border_size | 0 | int | SetBottomBorderSize|Bottom border size, e.g. "1"; if this value is set greater than 0, the border_size attribute setting will be ignored |
| border_round | 0,0 | size | SetBorderRound|Border corner radius, e.g. "2,2" |
| bkimage |  | string | SetBkImage|Background image, e.g. "bk.bmp or file='aaa.jpg' res='' dest='0,0,0,0' source='0,0,0,0' corner='0,0,0,0' fade='255' xtiled='false' ytiled='false'" |
| normal_image |  | string | SetStateImage|Normal state image |
| hovered_image |  | string | SetStateImage|State image in hovered state |
| pressed_image |  | string | SetStateImage|State image in pressed state |
| disabled_image |  | string | SetStateImage|State image in disabled state |
| fore_normal_image |  | string | SetForeStateImage |Normal state foreground image |
| fore_hovered_image |  | string | SetForeStateImage |State foreground image in hovered state |
| fore_pressed_image |  | string | SetForeStateImage|State foreground image in pressed state |
| fore_disabled_image |  | string | SetForeStateImage|State foreground image in disabled state |
| tooltip_text |  | string | SetToolTipText|Mouse hover tooltip, e.g. "Please enter your password here" |
| tooltip_text_id |  | string | SetToolTipTextId|Mouse hover tooltip, specifies the ID of the multilingual module; when tooltip_text is empty, this attribute is displayed, e.g. "TOOL_TIP_ID" |
| tooltip_width |  | int | SetToolTipWidth| Width occupied by the mouse hover tooltip (specified in logical pixels and scaled automatically; 0 means no width limit) |
| data_id |  | string | SetDataID|Custom string data, an auxiliary function for user use |
| user_data_id |  | size_t | SetUserDataID|Custom integer data, for user use |
| enabled | true | bool | SetEnabled|Whether it can respond to user operations, e.g. "true"|
| mouse_enabled | true | bool | SetMouseEnabled|Whether this control can respond to mouse operations, e.g. "true"|
| keyboard_enabled | true | bool | SetKeyboardEnabled|Non-CButtonUI classes ignore this value; when false, TAB_STOP is not supported, and the object does not process keyboard messages |
| visible | true | bool | SetVisible|Whether visible, e.g. "true"|
| fade_visible | true | bool | SetFadeVisible|Whether visible, e.g. "true"; this attribute triggers the control animation effect |
| menu | false | bool | |Whether a right-click menu is needed, e.g. "true"|
| no_focus | false | bool | SetNoFocus|Whether it can acquire focus, e.g. "true"; when true, the control is also excluded from TAB focus navigation |
| tab_stop | false | bool | SetTabStop| Whether it is allowed to switch to this control by pressing the TAB key. Defaults to false so non-interactive controls such as Label do not become invisible focus stops; interactive controls (`Button`/`CheckBox`/`Option`/`Slider`/`RichEdit`/`NavigationViewItem`) enable it by default. Note: Box-derived controls (HBox/VBox/ListBox/Combo, etc.) do not support TAB focus |
| show_focused_rect | false| bool | SetShowFocusedRect| Whether to display the focus rect (an accent-colored rounded outline by default, matching the native Windows focus indicator); drawn only while the window is active and the latest input came from the keyboard. Enabled by default for `Button`/`CheckBox`/`Option`/`Combo`/`Slider`/`RichEdit`/`IPAddress`/`DateTime` |
| focused_rect_color | | string | SetFocusedRectColor| Color of the focus rect outline (falls back to color_accent, then border_focus_ring when empty) |
| alpha | 255 | int | SetAlpha|Overall opacity of the control, e.g. alpha="128"; valid values are 0-255 |
| state | normal | string | SetState|Current state of the control: supports normal, hovered, pressed, disabled states |
| cursor_type | arrow | string | SetCursorType|Mouse cursor when the mouse moves over the control: <br>"arrow": arrow<br>"hand": hand<br>"wait": busy<br>"cross": crosshair<br>"ibeam": I-beam cursor, text cursor<br>"size_we": horizontal resize<br>"size_ns": vertical resize<br>"size_nwse": diagonal resize, northwest-southeast<br>"size_nesw": diagonal resize, northeast-southwest<br>"size_all": move, four-way resize<br>"no": forbidden cursor<br>"progress": progress, application startup cursor|
| render_offset | 0,0 | size | SetRenderOffset|Offset when drawing the control, e.g. "10,10"; generally used for drawing animations |
| fade_hovered | false | bool |SetFadeHovered |Whether to enable the transparent gradient animation in the control's mouse hover state, e.g. "true"|
| fade_hovered_frame_interval_ms | 16 | int |SetFadeHoveredFrameIntervalMillSeconds |Set the timer interval (milliseconds) for playing the Hovered state animation|
| fade_hovered_total_ms | 180 | int |SetFadeHoveredTotalMillSeconds |Set the total playback time (milliseconds) of the Hovered state animation|
| fade_hovered_easing_function | EaseInOutCubic | string |SetFadeHoveredEasingFunctionType |Set the easing function type of the Hovered state animation; for the supported easing function types, see the EasingFunctions::GetEasingFunctionType implementation function|
| fade_alpha | false | bool/int | GetAnimationManager().SetFadeAlpha|Whether to enable the control's transparent gradient animation. Valid values are as follows:<br>fade_alpha="false": do not enable the control's transparent gradient animation <br>fade_alpha="true": enable the control's transparent gradient animation, and the final Alpha value of the control is set to 255 <br>fade_alpha="128": enable the control's transparent gradient animation, and the final Alpha value of the control is set to 128; the valid value in this case is 1-255.|
| fade_width | false | bool | GetAnimationManager().SetFadeWidth|Whether to enable the control's width gradient animation, e.g. "true". The control width cannot be of stretch type, and this attribute must be written after the width attribute|
| fade_height | false | bool | GetAnimationManager().SetFadeHeight|Whether to enable the control's height gradient animation, e.g. "true". The control height cannot be of stretch type, and this attribute must be written after the height attribute|
| fade_size | false | bool | GetAnimationManager().SetFadeSize|Whether to enable the control's size (height and width) gradient animation, e.g. "true". The control height and width cannot be of stretch type, and this attribute must be written after the height and width attributes|
| fade_in_out_x_from_left | false | bool | GetAnimationManager().SetFadeInOutX|Whether to enable the control's left-to-right animation, e.g. "true"|
| fade_in_out_x_from_right | false | bool | GetAnimationManager().SetFadeInOutX|Whether to enable the control's right-to-left animation, e.g. "true"| 
| fade_in_out_y_from_top | false | bool | GetAnimationManager().SetFadeInOutY|Whether to enable the control's top-to-bottom animation, e.g. "true"| 
| fade_in_out_y_from_bottom | false | bool | GetAnimationManager().SetFadeInOutY|Whether to enable the control's bottom-to-top animation, e.g. "true"|
| fade_frame_interval_ms | 16 | int |GetAnimationManager().SetFrameIntervalMillSeconds |Set the timer interval (milliseconds) for playing the animation|
| fade_total_ms | 180 | int |GetAnimationManager().SetTotalMillSeconds |Set the total playback time (milliseconds) of the animation|
| fade_easing_function | EaseInOutCubic | string |GetAnimationManager().SetEasingFunctionType |Set the easing function type of the animation; for the supported easing function types, see the EasingFunctions::GetEasingFunctionType implementation function|
| loading     | | string | SetLoadingAttribute| Set the UI display-related attributes for the control's loading state; the usage is similar to the Image attribute.<br>Usage example: loading="file='loading.xml' width='0' height='0' offset_x='-1' offset_y='-1' valign='center' halign='center' fade='255' animation_control='loading_animation' auto_stop='true'" <br> The available attributes of loading are as follows:<br> "file": XML resource file name; based on this setting, the XML resource is loaded and finally displayed in a Box container<br>"width": display width of the loading control, in pixels<br>"height": display height of the loading control, in pixels <br> "offset_x": X-direction offset of the loading control's position, relative to the top-left corner of the associated control; valid value: >= 0 <br> "offset_y": Y-direction offset of the loading control's position, relative to the top-left corner of the associated control; valid value: >= 0  <br> "halign": horizontal alignment, optional values: "left" "center" "right", only takes effect when offset_x has no valid value <br>  "valign": vertical alignment, optional values: "top" "center" "bottom", only takes effect when offset_y has no valid value<br>"fade": transparency of the loading control, valid value: 0 - 255<br>"auto_stop": after the loading animation finishes playing, automatically stop the loading state (automatically call the StopLoading() function)<br>"animation_control": name of the animation control, used for the interaction between the Loading function and the animation control on the loading control<br><br>For a complete demonstration of the loading function, please refer to the `examples/ListCtrl` example program|
| paint_order | | string | SetPaintOrder| Set the drawing order: 0 means normal drawing, non-zero means a specified drawing order; the larger the value, the later the drawing |
| start_image_animation     | | string | StartImageAnimation   | Play animation, up to 3 parameters, each separated by ',', see the function's parameter list for details |
| stop_image_animation      | | string | StopImageAnimation    | Stop animation, up to 3 parameters, each separated by ',', see the function's parameter list for details |
| set_image_animation_frame | | string | SetImageAnimationFrame| Set the current frame of the animation, up to 2 parameters, each separated by ',', see the function's parameter list for details|
| box_shadow | | string | SetBoxShadow|Set the control's shadow attribute, example: boxshadow="color='red' offset='0,0' blurradius='8' spreadradius='8'" |
| enable_drag_drop |false| bool | SetEnableDragDrop | Whether to allow drag-and-drop operations, including dropping files and dropping text|
| enable_drop_file |false| bool | SetEnableDropFile | Whether to allow dropping files|
| drop_file_types  || string | SetDropFileTypes  | List of supported file extensions for drag-and-drop file operations, e.g. ".txt;.csv" means only txt and csv files are supported; if empty, all files are supported|
| row_span  | 1 | int | SetRowSpan  | Cell merging attribute, spanning how many rows (default 1 row), only takes effect in GridLayout |
| col_span  | 1 | int | SetColumnSpan  | Cell merging attribute, spanning how many columns (default 1 column), only takes effect in GridLayout |

## Inactive window (unfocused) attributes

When the window is not active (not the foreground window), controls that define `wndinactive_*` attributes are painted with the inactive values. **Controls without these attributes keep exactly the same appearance and memory footprint.** The `wndinactive_` prefix means "the replacement value used while the window is inactive"; it is unrelated to RichEdit's `inactive_` (edit focus) attributes.

| Attribute | Type | Replaces | Notes |
| :--- | :--- | :--- | :--- |
| wndinactive_bkcolor | string | bkcolor | Inactive background; only used when `bkcolor` is set; an ARGB value of 0 (fully transparent, e.g. `#00000000`) is treated as invalid and falls back |
| wndinactive_normal_color / hovered_color / pressed_color / disabled_color | string | normal_color etc. | Inactive state colors |
| wndinactive_border_color | string | border_color | Sets the inactive border color for all four states |
| wndinactive_normal_border_color / hovered_border_color / pressed_border_color / disabled_border_color | string | normal_border_color etc. | Inactive border colors per state |
| wndinactive_text_color / normal_text_color / hovered_text_color / pressed_text_color / disabled_text_color | string | Corresponding text color attributes | Inactive text color (Label/Button/LabelBox, etc.) |
| wndinactive_normal_image / hovered_image / pressed_image / disabled_image | string | normal_image etc. | Inactive images per state (including SVG) |

Fallback rules:

1. State/text/border colors and state images: inactive + current state → inactive normal → active current state;
2. An empty color value, or a color name missing from the current theme (e.g. a custom theme without the new `*_inactive` colors), falls back to the active value;
3. The background is replaced only on controls that define `bkcolor`; `focused_border_color` keeps its priority regardless of activation;
4. Activation only affects painting; it does not modify control attributes or raise state-change events.

> **Prefer configuring these in a Class** (such as the `window_title_bar` container or the `btn_window_*` window buttons) instead of repeating them on every window instance.

```xml
<Class name="btn_window_close" class="btn_window_base" control_name="btn_window_close"
       normal_image="file='public/caption/window_close.svg'"
       wndinactive_normal_image="file='public/caption/window_close.svg' svg_replace_colors='${SVG_COLOR_INACTIVE}'"/>
```

C++ API ([Control.h](../duilib/Core/Control.h)):

| API | Description |
| :--- | :--- |
| `bool IsWindowActive() const` | Whether the owning window is active; returns `true` if the control has no window |
| `bool HasInactiveState() const` | Whether any inactive appearance data is configured (used to decide whether the inactive paint path is needed) |
| `DString GetInactiveStateColor(ControlStateType) const` | Reads the inactive state color (pure data read, does not check activation) |
| `DString GetInactiveTextColor(ControlStateType) const` | Reads the inactive text color (pure data read) |
| `DString GetInactiveBorderColor(ControlStateType) const` | Reads the inactive border color (pure data read) |
| `bool HasInactiveStateColor(ControlStateType) const` | Whether an inactive state color is configured |

> `GetInactive*` only reads configured values (the `inactive current state → inactive normal` fallback is built in). **Check `IsWindowActive()` at the paint entry first**, then decide whether to use the inactive value.

## Scope of `ASSERT`

`ASSERT(expr)` is defined in `duilib/duilib_config.h` and **expands identically on all four platforms: active in Debug, not checked in Release**.

| Platform | Debug | Release |
| :--- | :--- | :--- |
| Windows | `_ASSERTE(expr)`, pops an assertion dialog on failure | `((void)(0))`, no-op |
| Linux / macOS / FreeBSD | `assert(expr)` | `((void)(0))`, no-op |

**What this means for you**:

- **A failing assertion does not stop the program in Release**. Execution continues with an invalid state, which may surface as wrong styling, corrupted data, or a later crash instead of a clear assertion dialog. Argument validation covered by assertions (for example an illegal `halign` / `valign` value) should therefore be treated as **unprotected in Release**.
- **Do not use `ASSERT` as runtime validation.** It is meant for preconditions that "should never happen"; it does not validate external input (XML attributes, user input, network data). Handle those explicitly in your own code.
- The expression inside `ASSERT` **is not evaluated in Release**, so never put side effects in it.

**How to write a check that must also run in Release**: use a plain `if` with a handling branch instead of `ASSERT`. If the check is needed in both builds, put it in an ordinary function and call that function from both paths.

The companion macro `ASSERT_UNUSED_VARIABLE(expr)` expands to `UNUSED_VARIABLE(expr)` (i.e. `((void)(expr))`) in Release, which references the expression without checking it — this prevents "variable used only inside an assertion" warnings.

## ControlLoading and Skeleton Screens

Every control derives from `Control`, so all of them support the `loading` attribute plus the `StartLoading` / `StopLoading` interfaces, which can be used for loading placeholders over lists, tables and card areas.

### How skeleton screens differ from other loading states

| State | When to use | How to implement |
| :--- | :--- | :--- |
| Spinner | Layout structure unknown, or loading takes only a few hundred ms | `loading*.xml` + auto-playing json animation |
| Progress-bar loading | Progress is computable (download, upload, batch tasks) | Static-frame json + `SetImageAnimationFrame` driven manually in `kEventLoading` |
| **Skeleton screen** | Structure is known and the layout should be previewed up front | Grey placeholder blocks (see below); **the business side must implement a timeout fallback** |
| Empty state | Loading finished but there is no data | A real control, not loading |
| Error state | Loading failed | A real control plus a retry entry |

### Four hard constraints for skeleton screens

All four have been hit in practice; follow them when writing skeleton XML or code.

**① The loading layer is painted on top, not used as a mask.**
`ControlLoading` creates a standalone Box via `GlobalManager::CreateBox`. It is attached to the Window but is not part of the control tree, and is drawn above the target control through `Control::PaintLoading` → `AlphaPaint`. Therefore the **root container must have an opaque `bkcolor`**, otherwise the existing content underneath shows through.

**② Size: use `width='0' height='0'` together with a `stretch` root container to fill the target control.**
In `UpdateLoadingPos`, `stretch` is neither `IsAuto()` nor `IsInt32()`, so the computed size stays 0 and is then replaced by `if (nBoxWidth <= 0 || nBoxWidth > ctrlWidth) nBoxWidth = ctrlWidth`, i.e. the full control size — exactly the "fill the control including the header" effect, with no size calculation needed in C++. Use `auto` only when the size should follow the content (that path goes through `EstimateSize()`).

**③ A skeleton screen has no "animation finished" moment, so the business side must time it out.**
Spinners and progress bars can stop automatically via `auto_stop='true'`, but a skeleton is a static placeholder. So **do not set `animation_control` or `auto_stop`**; instead check the timeout inside `kEventLoading`:

```cpp
const uint64_t nTimeoutMs = 5000;
if (pLoadingStatus->m_nElapsedTimeMs >= nTimeoutMs) {
    pLoadingStatus->m_bStopLoading = true;
}
```

Note that `nMaxCount` in `StartLoading(nIntervalMs, nMaxCount)` is a **callback count limit, not a timeout**; the only way to time out is to inspect `ControlLoadingStatus::m_nElapsedTimeMs`. A skeleton screen without a timeout fallback is worse than a spinner, because the user loses the certainty that loading is still in progress.

**④ Do not call `SetAlpha` on the root container for the breathing animation.**
`Control::SetAlpha` applies to the **entire subtree**, and the root container's `bkcolor` is the only thing masking the content below (see ①). As soon as alpha drops the mask fails and the old content shows through. Keep the root at 255 and only animate the placeholder children:

```cpp
// Keep the root opaque; only the placeholder blocks breathe
const uint8_t nAlpha = (uint8_t)(197.5 + 57.5 * std::sin(fSeconds * 3.1415926));
for (size_t i = 0; i < pLoadingUiRootBox->GetItemCount(); ++i) {
    ui::Control* pChild = pLoadingUiRootBox->GetItemAt(i);
    if (pChild != nullptr) {
        pChild->SetAlpha(nAlpha);
    }
}
```

The child-control API on `Box` is `GetItemCount()` / `GetItemAt(i)` — there is **no** `GetChildCount()` / `GetChildAt()`. An alpha range of roughly 140~255 keeps the placeholders clearly readable. Changing a child's alpha does not trigger layout recalculation.

### Two more XML gotchas

- **`valign` only accepts `top` / `center` / `bottom`.** `vcenter` is only valid for the `text_align` attribute. An invalid value hits `else { ASSERT(0); }` at the end of `Control::SetAttribute`, which crashes debug builds outright. `halign` likewise only accepts `left` / `center` / `right`.
- **Sibling nodes at the same level should uniformly use `height="stretch"`, or uniformly use `auto` — do not mix them.** Mixing causes one row to be stretched while another follows its content height, producing asymmetric whitespace. Use margin for row spacing (top row `margin="0,0,0,12"`, bottom row `margin="0,12,0,0"`).

### Sample code

Starting a skeleton screen from C++:

```cpp
const DString strSkin = _T("loading_skeleton_list.xml");
const DString strLoading = _T("file='") + strSkin + _T("' width='0' height='0' "
    _T("offset_x='-1' offset_y='-1' valign='center' halign='center' fade='255'"));
pListCtrl->SetLoadingAttribute(strLoading);   // returns bool — check for failure

pListCtrl->AttachLoading([pListCtrl](const ui::EventArgs& args) {
    ui::ControlLoadingStatus* pStatus = (ui::ControlLoadingStatus*)args.wParam;
    if (pStatus == nullptr) {
        return false;
    }
    if (pStatus->m_nElapsedTimeMs >= 5000) {   // timeout fallback
        pStatus->m_bStopLoading = true;
        return true;
    }
    ui::ControlPtrT<ui::Box> pRootBox = pStatus->m_pLoadingUiRootBox;
    const uint8_t nAlpha = (uint8_t)(197.5 + 57.5 * std::sin(
        (double)pStatus->m_nElapsedTimeMs / 1000.0 * 3.1415926));
    for (size_t i = 0; i < pRootBox->GetItemCount(); ++i) {
        ui::Control* pChild = pRootBox->GetItemAt(i);
        if (pChild != nullptr) {
            pChild->SetAlpha(nAlpha);
        }
    }
    return true;
});

pListCtrl->StartLoading(33, -1);   // 33 ms heartbeat, -1 means "no count-based stop"
```

Skeleton XML skeleton (see `bin/resources/themes/default/list_ctrl/loading_skeleton_list.xml` for the full version):

```xml
<Loading>
    <VBox height="stretch" width="stretch" bkcolor="bg_list" mousechild="false" padding="8,6,8,6">
        <HBox height="24" width="stretch" margin="0,0,0,6">
            <Control width="16" height="16" bkcolor="bg_progress_track" border_round="3,3" valign="center"/>
            <VBox width="stretch" height="auto" margin="12,0,0,0" valign="center">
                <Control width="180" height="11" bkcolor="bg_progress_track" border_round="3,3"/>
                <Control width="110" height="9" bkcolor="bg_progress_track" border_round="3,3" margin="0,5,0,0"/>
            </VBox>
        </HBox>
    </VBox>
</Loading>
```

### Available skeleton skins

Located under `bin/resources/themes/default/list_ctrl/`:

- `loading_skeleton_list.xml` — list skeleton (toolbar placeholder + 12 rows)
- `loading_skeleton_card.xml` — card skeleton (3 columns × 2 rows, each card = large image slot + title + subtitle)

See the "Skeleton Test (List)", "Skeleton Test (Card)" and "Stop Loading" buttons in the `examples/ListCtrl` demo.

**Note:** `StopLoading()` destroys the loading Box, and the next `StartLoading` re-parses the XML, so a skeleton skin must be independently parseable every time. Also, `Control::StartLoading` internally calls `SetEnabled(false)`; if loading gets stuck, the control stays disabled and the whole area becomes unclickable, so provide an unconditional "StopLoading" escape hatch while debugging.

## Attributes of ScrollBar
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| button1_normal_image |  | string | Normal state image of the left or top button |
| button1_hovered_image |  | string | State image of the left or top button in hovered state |
| button1_pressed_image |  | string | State image of the left or top button in pressed state |
| button1_disabled_image |  | string | Disabled state image of the left or top button |
| button2_normal_image |  | string | Normal state image of the right or bottom button |
| button2_hovered_image |  | string | State image of the right or bottom button in hovered state |
| button2_pressed_image |  | string | State image of the right or bottom button in pressed state |
| button2_disabled_image |  | string | Disabled state image of the right or bottom button |
| thumb_normal_image |  | string | Normal state image of the slider |
| thumb_hovered_image |  | string | State image of the slider in hovered state |
| thumb_pressed_image |  | string | State image of the slider in pressed state |
| thumb_disabled_image |  | string | Disabled state image of the slider |
| rail_normal_image |  | string | Normal state image of the slider's middle indicator |
| rail_hovered_image |  | string | State image of the slider's middle indicator in hovered state |
| rail_pressed_image |  | string | State image of the slider's middle indicator in pressed state |
| rail_disabled_image |  | string | Disabled state image of the slider's middle indicator |
| bk_normal_image |  | string | Normal state background image |
| bk_hovered_image |  | string | Background image in hovered state |
| bk_pressed_image |  | string | Background image in pressed state |
| bk_disabled_image |  | string | Disabled state background image |
| horizontal | false | bool | Horizontal or vertical, e.g. "true"|
| line_size | 8 | int | Size of scrolling one line, e.g. "8" |
| thumb_min_length | 30 | int | Minimum length of the slider |
| range | 100 | int | Scroll range, e.g. "100" |
| value | 0 | int | Scroll position, e.g. "0" |
| show_button1 | true | bool | Whether to display the left or top button, e.g. "true"|
| show_button2 | true | bool | Whether to display the right or bottom button, e.g. "true"|
| auto_hide_scroll | true | bool | Whether to automatically hide the scrollbar, e.g. "true"|

The ScrollBar control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

Note: keyboard operations on the scrollbar (arrow keys, PageUp / PageDown, Home / End) are not handled by ScrollBar itself,
but by the ScrollBox container that uses the scrollbar. See the "Keyboard navigation" section of ScrollBox in the `Box.md` documentation.

## Attributes of Label
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| text |  | string | Display text |
| text_id |  | string | Text ID for the multilingual function |
| rich_text | false | bool | Set whether the text content is RichText <br> Usage example: `<Label rich_text="true" text="A simple &lt;b&gt;window&lt;/b&gt;&lt;br/&gt;with a &lt;u&gt;title bar&lt;/u&gt; and &lt;u&gt;normal buttons&lt;/u&gt;, &lt;b&gt;bold, &lt;font color='#FF0000'&gt;red font&lt;/font&gt;&lt;/b&gt;" />`<br>Note: when writing rich-text markup in an XML attribute, escape `<` and `>` as `&lt;` and `&gt;` <br> Note: in RichText mode, the following functions are not supported:<br> (1) The path_ellipsis attribute is not supported<br>(2) When combined with vertical_text, the rich_text attribute is ignored and the text is displayed as plain text (rich text markup is removed)<br>(3) The auto_tooltip attribute works, and the tooltip shows plain text with the markup removed|
| text_align | "left,vcenter" | string | Set the horizontal and vertical alignment of the text, separated by a half-width comma, e.g. "hcenter,vcenter". <br>Horizontal alignment values: left (align left), hcenter (center align), right (align right), hjustify (justify) <br>Vertical alignment values: top (align top), vcenter (center align), bottom (align bottom), vjustify (justify)<br>Note: when multiple values are given for the same direction, they are matched in the order hcenter, right, left, hjustify (e.g. if both "left" and "hjustify" are present, left wins); the vertical direction follows the same rule with top, vcenter, bottom, vjustify |
| text_padding | 0,0,0,0 | rect | Padding of the displayed text, in the format "left,top,right,bottom", representing the padding values set on the left, top, right and bottom of the target area, e.g. "2,2,2,2" |
| font | | string | Font ID; this font ID must exist in global.xml |
| end_ellipsis | true | bool | Whether to use ... to replace incomplete end-of-line display |
| path_ellipsis | false | bool | For paths, whether to use ... to replace the middle of the path when display is incomplete |
| text_color |  | string | Normal font color; if not specified, the default color is used, e.g. "blue" |
| normal_text_color |  | string | Normal font color; if not specified, the default color is used, e.g. "blue"; this attribute is the same as the `text_color` attribute |
| hovered_text_color |  | string | Font color in hovered state; if not specified, the default color is used, e.g. "blue" |
| pressed_text_color |  | string | Font color in pressed state; if not specified, the default color is used, e.g. "blue" |
| disabled_text_color |  | string | Disabled font color; if not specified, the default color is used, e.g. "blue" |
| single_line | true | bool | Whether to output text in a single line |
| multi_line | false | bool | Whether to output text in multiple lines; mutually exclusive with the single_line attribute |
| auto_tooltip | false | bool | Whether the tooltip text displayed when hovering over the control is shown only when an ellipsis appears|
| replace_newline | false | bool | Whether to replace newline characters in the text: replace the string "\\n" with the newline character "\n", so that the two characters (\n) in brackets can be used as newlines in XML to support multi-line text. Example: the original string is "first line\\nsecond line"; when true, the two characters "\\n" are replaced with the newline character "\n", and the final string becomes "first line\nsecond line" |
| spacing_mul | 1.0f | float | Multiple of the row (column) spacing, which is a proportion of the font size (default is usually 1.0, i.e. 100% font size), used to adjust the line spacing proportionally <br> After setting, the actual line spacing is: font size * spacing_mul + spacing_add |
| spacing_add | 0 | float | Additional amount of row (column) spacing: a fixed additional pixel value (default is usually 0), used to add a fixed offset (pixels) on top of proportional adjustment <br> After setting, the actual line spacing is: font size * spacing_mul + spacing_add |
| word_spacing | 0 | float | Set the spacing (in pixels) between two adjacent characters|
| vertical_text | false | bool | Set text direction: true for vertical text, false for horizontal text <br> Horizontal text drawing direction: from left to right, top to bottom <br> Vertical text drawing direction: from top to bottom, right to left|
| use_font_height | true | bool | When drawing text vertically, set the character spacing to use the default height of the font, rather than the actual height of each character (all characters are displayed at equal height) |
| ascii_rotate_90 | true | bool | When drawing text vertically, rotate letters, digits and other characters 90 degrees clockwise for display|

The Label control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of Marquee
Marquee is a text marquee (scrolling text) control derived from Label (reusing all text attributes: `text`/`text_id`/`font`/`text_color`/`vertical_text`/`text_padding`, etc.). Header file: `duilib/Control/Marquee.h`. It scrolls text horizontally/vertically in a loop: when the text exceeds the control's display area it scrolls automatically in a seamless loop; otherwise it is displayed statically (aligned by `text_align`).

In addition to the Label attributes, the following attributes are added:

| Attribute | Default | Type | Description |
| :--- | :--- | :--- | :--- |
| scroll_direction | left | string | Scroll direction: "left" horizontal leftward / "right" horizontal rightward / "up" vertical upward / "down" vertical downward. Also determines the text orientation (left/right = horizontal text, up/down = vertical text) |
| scroll_speed | 50 | int | Scroll speed (pixels/second, auto DPI-scaled); 0 means no scrolling |
| scroll_interval | 30 | int | Scroll timer frame interval (ms, 5~1000), affects smoothness and CPU usage |
| hover_pause | true | bool | Whether to pause scrolling when the mouse hovers over the control |

Notes:
- **Loop scrolling**: when text exceeds the display area, two copies of the text are drawn end-to-end for a seamless loop; when it fits, the text is displayed statically (aligned by `text_align`) without using a timer.
- **Text orientation**: `left`/`right` scroll horizontal text, `up`/`down` scroll vertical text (sets `vertical_text` internally).
- **Dynamic update**: `SetText`/`SetTextId` resets the scroll position automatically; language switching via `text_id` works as well.
- **Pause/resume**: `Pause()`/`Resume()`/`SetPaused()` control manual pause; hover pause is controlled by `hover_pause` (enabled by default).

C++ API: `SetScrollDirection/GetScrollDirection`, `SetScrollSpeed/GetScrollSpeed`, `SetScrollInterval/GetScrollInterval`, `SetHoverPause/IsHoverPause`, `Pause/Resume/SetPaused/IsPaused`, `IsScrolling`.

### XML Usage Example

```xml
<!-- Horizontal leftward scroll (loops when text exceeds the control width) -->
<Marquee width="200" height="28" text_id="STRID_NEWS_TICKER"
          scroll_direction="left" scroll_speed="60"
          text_color="text_default"/>

<!-- Vertical upward scroll (vertical text) -->
<Marquee width="28" height="300" text="A vertically scrolling announcement"
          scroll_direction="up" scroll_speed="40" font="system_regular_14"/>

<!-- Horizontal rightward scroll, no hover pause -->
<Marquee width="300" height="24" text="Text scrolling to the right"
          scroll_direction="right" hover_pause="false"/>
```

### C++ Usage Example

```cpp
ui::Marquee* pMarquee = dynamic_cast<ui::Marquee*>(pWindow->FindControl(_T("marquee")));
if (pMarquee != nullptr) {
    // Dynamically update text (resets scroll position automatically)
    pMarquee->SetText(_T("New scrolling announcement content"));

    // Adjust speed and direction
    pMarquee->SetScrollSpeed(80);
    pMarquee->SetScrollDirection(ui::MarqueeDirection::kLeft);

    // Pause / resume
    pMarquee->Pause();
    pMarquee->Resume();
}
```

## Attributes of LabelBox
LabelBox and Label are classes based on the same template; please refer to the `Label` attributes.    
The LabelBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of LabelHBox
LabelHBox and Label are classes based on the same template; please refer to the `Label` attributes.    
The LabelHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of LabelVBox
LabelVBox and Label are classes based on the same template; please refer to the `Label` attributes.    
The LabelVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

## Attributes of Button
The Button control inherits the `Label` attributes. For more available attributes, please refer to the `Label` attributes.

## Attributes of ButtonBox
ButtonBox and Button are classes based on the same template; please refer to the `Button` attributes.    
The ButtonBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of ButtonHBox
ButtonHBox and Button are classes based on the same template; please refer to the `Button` attributes.    
The ButtonHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of ButtonVBox
ButtonVBox and Button are classes based on the same template; please refer to the `Button` attributes.    
The ButtonVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

## Attributes of CheckBox
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| selected | false | bool | Whether selected |
| selected_normal_image |  | string | Image in normal state when selected |
| selected_hovered_image |  | string | State image in hovered state when selected |
| selected_pressed_image |  | string | State image in pressed state when selected |
| selected_disabled_image |  | string | Disabled state image when selected |
| selected_fore_normal_image |  | string | Foreground image in normal state when selected |
| selected_fore_hovered_image |  | string | Foreground image in hovered state when selected |
| selected_fore_pressed_image |  | string | Foreground image in pressed state when selected |
| selected_fore_disabled_image |  | string | Foreground image in disabled state when selected |
| part_selected_normal_image |  | string | Normal state image when partially selected |
| part_selected_hovered_image |  | string | State image in hovered state when partially selected |
| part_selected_pressed_image |  | string | State image in pressed state when partially selected |
| part_selected_disabled_image |  | string | Disabled state image when partially selected |
| part_selected_fore_normal_image |  | string | Foreground image in normal state when partially selected |
| part_selected_fore_hovered_image |  | string | Foreground image in hovered state when partially selected |
| part_selected_fore_pressed_image |  | string | Foreground image in pressed state when partially selected |
| part_selected_fore_disabled_image |  | string | Foreground image in disabled state when partially selected |
| selected_text_color |  | string | Font color in selected state; if not specified, the default color is used, e.g. "blue" |
| selected_normal_text_color |  | string | Font color in normal state when selected; if not specified, the default color is used, e.g. "blue" |
| selected_hovered_text_color |  | string | Font color in hovered state when selected; if not specified, the default color is used, e.g. "blue" |
| selected_pressed_text_color |  | string | Font color in pressed state when selected; if not specified, the default color is used, e.g. "blue" |
| selected_disabled_text_color |  | string | Font color in disabled state when selected; if not specified, the default color is used, e.g. "blue" |
| normal_first | false | bool | When the control is in the selected state and no background color or background image is set, draw using the corresponding attribute of the non-selected state |
| support_check_mode | false | bool | Enables check mode: images are drawn based on the check state (IsChecked), and partial check is supported (part_selected_* images require IsChecked to be true) |

The CheckBox control inherits the `Button` attributes. For more available attributes, please refer to the `Button` attributes.

## Attributes of CheckBoxBox
CheckBoxBox and CheckBox are classes based on the same template; please refer to the `CheckBox` attributes.    
The CheckBoxBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of CheckBoxHBox
CheckBoxHBox and CheckBox are classes based on the same template; please refer to the `CheckBox` attributes.    
The CheckBoxHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of CheckBoxVBox
CheckBoxVBox and CheckBox are classes based on the same template; please refer to the `CheckBox` attributes.    
The CheckBoxVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

## Attributes of Option
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| group |  | string | Name of the group it belongs to; under the same group name, single selection is maintained |

The Option control inherits the `CheckBox` attributes. For more available attributes, please refer to the `CheckBox` attributes.

## Attributes of OptionBox
OptionBox and Option are classes based on the same template; please refer to the `Option` attributes.    
The OptionBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of OptionHBox
OptionHBox and Option are classes based on the same template; please refer to the `Option` attributes.    
The OptionHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of OptionVBox
OptionVBox and Option are classes based on the same template; please refer to the `Option` attributes.    
The OptionVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

> **Note**: `Option`, `OptionBox`, `OptionHBox` and `OptionVBox` are all registered as XML nodes, corresponding to the `Control`, `Box`, `HBox` and `VBox` inheritance forms respectively; pick whichever fits the layout.

## Attributes of RadioButton
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| group |  | string | Name of the group it belongs to; under the same group name, single selection is maintained |

The RadioButton control inherits the `CheckBox` attributes. For more available attributes, please refer to the `CheckBox` attributes.

> **Note**: `RadioButton` and `Option` are two tags for the same implementation (`RadioButtonTemplate<T>` derives from `OptionTemplate<T>` and only overrides `GetType()`); attributes, events and behavior are identical, so the `Option` description above applies to both.
> - New code should prefer `<RadioButton>`; existing skins may keep `<Option>` — both are supported permanently.
> - Both share the same group table: `<RadioButton group="g">` and `<Option group="g">` exclude each other, so do not mix them in one group name expecting two independent groups.
> - There is no behavioral difference between them; never add a feature to only one of them.

## Attributes of RadioButtonBox
RadioButtonBox and RadioButton are classes based on the same template; please refer to the `RadioButton` attributes.    
The RadioButtonBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of RadioButtonHBox
RadioButtonHBox and RadioButton are classes based on the same template; please refer to the `RadioButton` attributes.    
The RadioButtonHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of RadioButtonVBox
RadioButtonVBox and RadioButton are classes based on the same template; please refer to the `RadioButton` attributes.    
The RadioButtonVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

> **Note**: `RadioButton`, `RadioButtonBox`, `RadioButtonHBox` and `RadioButtonVBox` map one-to-one onto the four forms of `Option` (`Control`/`Box`/`HBox`/`VBox`), are all registered as XML nodes, and are interchangeable with them.

## Attributes of GroupBox
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| corner_size | "0,0" | size | Corner radius |
| line_width | 1.0 | float | Line width |
| line_color | | string | Line color (when empty it follows the theme: translucent white in dark mode, translucent gray in light mode) |
| text_gap | 4 | int | Gap between the title text and the border line (added on both sides so the line does not touch the glyphs) |
| collapsible | false | bool | Whether collapsing is allowed (click the title area to collapse/expand) |
| collapsed | false | bool | Whether the control is collapsed (only effective when collapsible="true") |
| collapse_icon_expanded | | string | Icon shown when expanded (SVG image supported); a default arrow is drawn when not set |
| collapse_icon_collapsed | | string | Icon shown when collapsed (SVG image supported); a default arrow is drawn when not set |
| collapse_anim | 200 | int | Duration of the collapse/expand animation in milliseconds; 0 disables the animation (switches immediately) |
| text | | string | Text content (shown at the top-left; the border line is interrupted behind the text) |

The GroupBox control inherits the `Label` attributes. For more available attributes, please refer to the `Label` attributes.

## Attributes of GroupVBox
GroupVBox and GroupBox are implemented with the same template; for available attributes, please refer to the `GroupBox` attributes.    
The GroupVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

## Attributes of GroupHBox
GroupHBox and GroupBox are implemented with the same template; for available attributes, please refer to the `GroupBox` attributes.    
The GroupHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

> **Tip**: The default theme provides a collapsible group style class `group_box_collapsible` in `global.xml`. It bundles the collapse switch, animation duration, and collapse icons (the icons live in the common resource directory `public/groupbox/`), so it can be used directly:
>
> ```xml
> <GroupVBox class="group_box_round group_box_collapsible" text="Group title" height="auto">
>     <!-- content -->
> </GroupVBox>
> ```
>
> You can also use only `class="group_box_collapsible"` (keeping the control's default line style) and override attributes such as `collapsed` or `collapse_anim` on the element as needed.

## Attributes of Combo
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| combo_type | "drop_down" | string | Type of the combo box: "drop_list" means a non-editable list, "drop_down" means an editable list|
| dropbox_size | | string | Size of the drop-down list (width and height)|
| popup_top | false | bool | Whether the drop-down list pops up upward |
| combo_tree_view_class | | string | Class attribute of the drop-down TreeView; for the definition method, please refer to the corresponding content in `global.xml` |
| combo_tree_node_class | | string | Class attribute of the drop-down TreeView node; for the definition method, please refer to the corresponding content in `global.xml` |
| combo_icon_class | | string | Class attribute for displaying the icon; for the definition method, please refer to the corresponding content in `global.xml` |
| combo_edit_class | | string | Class attribute of the edit control; for the definition method, please refer to the corresponding content in `global.xml` |
| combo_button_class | | string | Class attribute of the button control; for the definition method, please refer to the corresponding content in `global.xml` |
| shadow_type        | "menu" | string | Set the shadow type of the drop-down window:<br> "default": default shadow <br> "big": large shadow, right angle (suitable for normal windows)<br> "big_round": large shadow, rounded corner (suitable for normal windows)<br> "small": small shadow, right angle (suitable for normal windows)<br> "small_round": small shadow, rounded corner (suitable for normal windows)<br> "menu": small shadow, right angle (suitable for popup windows, such as menus)<br> "menu_round": small shadow, rounded corner (suitable for popup windows, such as menus)<br> "none": no shadow|

The Combo control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of FilterCombo
The FilterCombo control does not support the "combo_type" attribute.    
The FilterCombo control inherits the `Combo` attributes. For more available attributes, please refer to the `Combo` attributes.

## Attributes of ComboButton
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| dropbox_size | | string | Size of the drop-down list (width and height)|
| popup_top | false | bool | Whether the drop-down list pops up upward |
| combo_box_class | | string | Class attribute of the drop-down combo box; for the definition method, please refer to the corresponding content in `global.xml` |
| left_button_class | | string | Class attribute of the left button control; for the definition method, please refer to the corresponding content in `global.xml` |
| left_button_top_label_class | | string | Class attribute of the Label control on the upper side of the left button; for the definition method, please refer to the corresponding content in `global.xml` |
| left_button_bottom_label_class | | string | Class attribute of the Label control on the lower side of the left button; for the definition method, please refer to the corresponding content in `global.xml` |
| left_button_top_label_text | | string | Text of the Label control on the upper side of the left button |
| left_button_bottom_label_text | | string | Text of the Label control on the lower side of the left button |
| left_button_top_label_bkcolor | | string | Background color of the Label control on the upper side of the left button |
| left_button_bottom_label_bkcolor | | string | Background color of the Label control on the lower side of the left button |
| right_button_class | | string | Class attribute of the right button control; for the definition method, please refer to the corresponding content in `global.xml` |
| shadow_type        | "menu" | string | Set the shadow type of the drop-down window:<br> "default": default shadow <br> "big": large shadow, right angle (suitable for normal windows)<br> "big_round": large shadow, rounded corner (suitable for normal windows)<br> "small": small shadow, right angle (suitable for normal windows)<br> "small_round": small shadow, rounded corner (suitable for normal windows)<br> "menu": small shadow, right angle (suitable for popup windows, such as menus)<br> "menu_round": small shadow, rounded corner (suitable for popup windows, such as menus)<br> "none": no shadow|

The ComboButton control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of CheckCombo
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| dropbox | | string | Attribute information of the drop-down box; for specific settings, please refer to the example program|
| dropbox_size | | string | Size of the drop-down list (width and height)|
| popup_top | false | bool | Whether the drop-down list pops up upward |
| dropbox_item_class | | string | Attribute of each list item in the drop-down list; for specific settings, please refer to the example program|
| selected_item_class | | string | Attribute of each sub-item in the selected item; for specific settings, please refer to the example program|
| shadow_type        | "menu" | string | Set the shadow type of the drop-down window:<br> "default": default shadow <br> "big": large shadow, right angle (suitable for normal windows)<br> "big_round": large shadow, rounded corner (suitable for normal windows)<br> "small": small shadow, right angle (suitable for normal windows)<br> "small_round": small shadow, rounded corner (suitable for normal windows)<br> "menu": small shadow, right angle (suitable for popup windows, such as menus)<br> "menu_round": small shadow, rounded corner (suitable for popup windows, such as menus)<br> "none": no shadow|

The CheckCombo control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of DateTime
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| format | | string | Date format; for details, please refer to the function descriptions in `DateTime.h` |
| edit_format | | string | Edit format of the date when editing, optional values: "date_calendar": year-month-day, modify the date by displaying a month calendar in a drop-down box; "date_time_calendar": year-month-day hour:minute:second, calendar + time picker flyout, committed by "OK"; "time_calendar": hour:minute:second, time-only flyout (no calendar); "date_up_down": when editing, display year-month-day, modify the date via an up-down control placed on the right side of the control; "date_time_up_down": when editing, display year-month-day hour:minute:second; "date_minute_up_down": when editing, display year-month-day hour:minute; "time_up_down": when editing, display hour:minute:second; "minute_up_down": when editing, display hour:minute|
| spin_class | | string | Class attribute of the Spin control in the date; only valid when using SDL; default value: "rich_edit_spin_box,rich_edit_spin_btn_up,rich_edit_spin_btn_down" |
| min_date | | string | Minimum selectable date (yyyy-mm-dd, empty means no limit); calendar edit formats only |
| max_date | | string | Maximum selectable date (yyyy-mm-dd, empty means no limit); calendar edit formats only |
| disabled_dates | | string | Business-disabled date list; calendar edit formats only; items separated by `,` or `;`, each `yyyy-mm-dd` or `yyyy-mm-dd~yyyy-mm-dd` (inclusive range) |
| first_day_of_week | "monday" | string | First day of week: "monday", "sunday", or 0~6 (0=Sunday); calendar edit formats only |
| show_seconds | "true" | bool | Whether the time picker shows seconds; when false the format is `%H:%M`; only effective for `date_time_calendar` / `time_calendar` |
| current_time | | bool | Initialize to the current local time (effective when `"true"` or `"1"`), convenient to use without manually calling `InitLocalTime()` in code; when used together with the `text` attribute, `current_time` takes precedence |

The DateTime control inherits the `Label` attributes. For more available attributes, please refer to the `Label` attributes.

> Reuse note: after the calendar flyout closes, the `DateTime` control suppresses "immediate reopen caused by focus falling back". When the control is reused as an editor (for example, the `ListCtrl` `kEditDate` cell editor), call `ResetCalendarFlyoutState()` before entering editing each time to clear that state; otherwise the calendar flyout will not pop up automatically when the control regains focus (a second mouse click is required). Also, if the control is hidden while the calendar flyout is still open (e.g. when leaving edit mode), call `CloseCalendarFlyout()` first to close it, avoiding a dangling topmost calendar window left behind because the anchor control is no longer visible.

### DateTime date limits and time-picker interfaces
| Interface | Description |
| :--- | :--- |
| `SetDateLimit(minDate, maxDate)` | Set selectable date range (yyyy-mm-dd, empty = unlimited); applies immediately if the flyout is open |
| `GetMinDate()` / `GetMaxDate()` | Read the current date limits |
| `SetDisabledDates(disabledDates)` | Set business-disabled dates (`;`/`,` separated, single date or `start~end`) |
| `GetDisabledDates()` | Read the disabled date list text |
| `SetFirstDayOfWeek(dayOfWeek)` | Set first day of week: 0=Sunday, 1=Monday |
| `GetFirstDayOfWeek()` | Read first day of week |
| `SetShowSeconds(bShow)` | Whether the time picker shows seconds; refreshes the displayed text when `format` is not explicitly set |
| `IsShowSeconds()` | Whether seconds are shown |

Commit semantics for `date_time_calendar` / `time_calendar`: clicking a date only updates the calendar selection and does not close the flyout; "OK" commits the complete date-time; "Cancel", Esc, or clicking outside does not commit. `date_calendar` keeps its original "click date = commit and close" behavior.

Keyboard: when the calendar has focus, arrow keys / PageUp / PageDown / Home / End navigate dates; when a time input (hour/minute/second) has focus, Up / Down adjust its value by the step and Left / Right move the caret.

## Attributes of Calendar
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| calendar_mode | "single" | string | Selection mode: "single" for single date, "range" for date range selection |
| first_day_of_week | "monday" | string | First day of week: "monday" or "sunday" |
| min_date | | string | Minimum selectable date (yyyy-mm-dd), empty means no limit |
| max_date | | string | Maximum selectable date (yyyy-mm-dd), empty means no limit |
| disabled_dates | | string | Business-disabled date list; items separated by `,` or `;`, each `yyyy-mm-dd` or `yyyy-mm-dd~yyyy-mm-dd` (inclusive range) |

The Calendar control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

Calendar also provides `AddDisabledDate` / `AddDisabledDateRange` / `AddDisabledDates` / `ClearDisabledDates` / `IsDateDisabled` for maintaining disabled dates dynamically; disabled dates are merged with `min_date` / `max_date` into the same non-selectable state.

The Calendar control triggers the `kEventViewModeChanged` event when its view mode (month/year/decade) changes (wParam = new view mode 0/1/2, lParam = old view mode 0/1/2), which can be subscribed via `AttachViewModeChanged`; it triggers the `kEventDisplayDateChanged` event when the displayed period (the month in month-view, the year in year/decade-view) changes, which can be subscribed via `AttachDisplayDateChanged` (typically used to refresh the flyout title bar on page-turn or cross-month focus moves); it also triggers `kEventValueChanged` when the selected date or date range changes (consistent with DateTime).

The calendar flyout supports the following keyboard interactions (effective once the flyout opens and takes focus; Esc closes the flyout):

| Shortcut | Month view | Year view | Decade view |
| :--- | :--- | :--- | :--- |
| ← / → | Move focus ±1 day | Move focus ±1 month | Move focus ±1 year |
| ↑ / ↓ | Move focus ±1 week | Move focus ±3 months | Move focus ±3 years |
| Ctrl + ← / → / ↑ / ↓ | Move focus ±1 year | Move focus ±10 years (prev/next decade) | Move focus ±100 years (prev/next century) |
| Home | Jump to first day of month | Jump to first month of year (Jan) | Jump to first year of decade |
| End | Jump to last day of month | Jump to last month of year (Dec) | Jump to last year of decade |
| PageUp / PageDown | Prev / next month | Prev / next year | Prev / next decade |
| Enter / Space | Select focused date (single: confirm directly; range: enter "awaiting end" or confirm range) | Drill down to month view | Drill down to year view |
| Shift + ← / → / ↑ / ↓ (range mode) | Extend range from focused anchor (live highlight of start/end), Enter/Space again to confirm | — | — |

Additional notes:
- Focus movement and page-turning are both clamped to the `min_date`/`max_date` limits and skip business-disabled dates in `disabled_dates`, so the focus ring never lands on a disabled date; page-turning stops at the earliest/latest selectable period boundary.
- Keyboard range extension in range mode shares the same start/end logic and live-preview drawing with mouse dragging.

## CalendarFlyout
CalendarFlyout is a date picker flyout based on Flyout hosting a Calendar control, corresponding to header `duilib/Control/CalendarFlyout.h`. It displays a calendar panel around an anchor control, supporting single/range selection, month/year/decade navigation, and "calendar + time" or "time only" selection.

Key features:
- Inherits Flyout: 8 placement directions, auto-flip on insufficient space, click-outside/Esc to close;
- Built-in XML layout is generated dynamically per mode: date mode has header navigation (prev year/prev month/title/next month/next year) + Calendar + footer buttons (Today/Clear); time mode adds an hour:minute[:second] row plus Cancel/OK; time-only mode does not create a Calendar;
- Single mode: auto-close and trigger `AttachDateSelected` after date selection;
- Range mode: drag to select start/end dates, auto-close and trigger `AttachDateSelected`;
- Time mode (`SetTimeMode`): clicking a date does not close; only "OK" triggers `AttachDateTimeSelected` and closes; "Cancel"/Esc/click-outside do not commit;
- Three-level navigation: click title to cycle month/year/decade views.
- In month view the header shows previous-year ("«") / next-year ("»") buttons for direct year jumps; they are hidden in year/decade views, where the single arrows page by year/decade. Days outside the displayed month are drawn in a lighter gray to distinguish them from the current month.

### C++ Interfaces

| Interface | Description |
| :--- | :--- |
| `CalendarFlyout(Window* pParentWindow)` | Construct flyout with parent window (anchor must belong to it) |
| `bool ShowAt(Control* anchor, const struct tm& initDate, Placement = Bottom)` | Show calendar flyout around anchor; returns false if creation failed (object auto-destroyed) |
| `SetMode(int32_t mode)` | Set selection mode: 0=single, 1=range |
| `GetMode()` | Get selection mode |
| `SetInitRange(start, end)` | Set initial range for range mode |
| `SetFirstDayOfWeek(dayOfWeek)` | Set first day of week: 0=Sunday, 1=Monday (default 1) |
| `SetDateLimit(minDate, maxDate)` | Set min/max date limit (yyyy-mm-dd) |
| `SetTimeMode(bShowCalendar, bShowSeconds)` | Enable time-selection mode (must be called before `ShowAt`): `bShowCalendar=true` for calendar + time, `false` for time only; `bShowSeconds` controls the seconds column |
| `SetDisabledDates(disabledDates)` | Set business-disabled dates (`;`/`,` separated, single date or `start~end` inclusive range) |
| `ClearDisabledDates()` | Clear business-disabled dates |
| `AttachDateTimeSelected(callback)` | Register the date-time commit callback `(const struct tm& dateTime)`; triggered by "OK" in time mode |
| `AttachDateSelected(callback)` | Register date selection callback (two-arg signature, single mode only) with `(WPARAM wParam, LPARAM lParam)`; wParam=0 single, 1 range; lParam is time_t for single, meaningless for range |
| `AttachDateSelectedEx(callback)` | Register date selection callback (three-arg signature, recommended) with `(WPARAM wParam, LPARAM lParam, const Calendar::DateRange* pRange)`; read full 64-bit start/end from pRange for range mode |
| `AttachDateCleared(callback)` | Register clear callback (triggered by "Clear" button) |

### Usage Example

```cpp
//Single date selection
ui::CalendarFlyout* pFlyout = new ui::CalendarFlyout(this);
pFlyout->SetMode(0);
struct tm today = ui::Calendar::GetToday();
pFlyout->ShowAt(pAnchor, today, ui::Flyout::Placement::Bottom);
pFlyout->AttachDateSelected([this](WPARAM wParam, LPARAM lParam) {
    if (wParam == 0) {
        time_t t = (time_t)lParam;
        struct tm date = ui::Calendar::TimeTToDate(t);
        DString text = ui::Calendar::FormatDateString(date);
        //Handle selected date
    }
});

//Range selection
ui::CalendarFlyout* pFlyout = new ui::CalendarFlyout(this);
pFlyout->SetMode(1);
pFlyout->ShowAt(pAnchor, today, ui::Flyout::Placement::Bottom);
pFlyout->AttachDateSelectedEx([this](WPARAM wParam, LPARAM lParam, const ui::Calendar::DateRange* pRange) {
    if (wParam == 1) {
        //Range mode: read full 64-bit start/end from pRange
        struct tm start = ui::Calendar::TimeTToDate(pRange->start);
        struct tm end = ui::Calendar::TimeTToDate(pRange->end);
        //Handle selected range
    }
});

//Calendar + time (or time only when bShowCalendar=false)
ui::CalendarFlyout* pFlyout = new ui::CalendarFlyout(this);
pFlyout->SetTimeMode(true, false);      //Show calendar, hide seconds
pFlyout->SetDateLimit(_T("2026-01-01"), _T("2026-12-31"));
pFlyout->SetDisabledDates(_T("2026-10-01~2026-10-07,2026-12-25"));
pFlyout->SetFirstDayOfWeek(1);
pFlyout->AttachDateTimeSelected([this](const struct tm& dateTime) {
    ui::DateTime* pDateTime = dynamic_cast<ui::DateTime*>(pAnchor);
    if (pDateTime != nullptr) {
        pDateTime->SetDateTime(dateTime);
    }
});
pFlyout->ShowAt(pAnchor, today, ui::Flyout::Placement::Bottom);
```

The DateTime control (`edit_format="date_calendar"` / `"date_time_calendar"` / `"time_calendar"`) already uses CalendarFlyout internally; no manual creation needed.

## Attributes of HotKey
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| default_text | | string | Placeholder text shown (in gray) when no hot key is set |
| default_text_id | | string | Placeholder text ID shown (in gray) when no hot key is set |

The HotKey control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

### Interaction behavior of HotKey
- After the control gets focus, press a key combination to record it, displayed as `Ctrl + C`; a single key without modifiers (e.g., `F5`) is also allowed.
- Modifier keys always use the fixed names `Ctrl` / `Shift` / `Alt` (independent of platform and language, so the Alt key is never displayed as `Menu`).
- Pressing only a modifier key (Ctrl/Shift/Alt) shows a preview only and rolls back on release, so an invalid "modifier-only" hot key is never produced.
- `Esc` cancels the current input and restores the committed hot key; `Delete`/`Backspace` clears the hot key and restores the placeholder text.
- The `Win` key and system combinations such as `Alt + F4`, `Alt + Tab`, `Alt + Space` are not recorded.
- Limited by the framework's focus traversal, `Tab` cannot be used as a hot key (pressing Tab switches focus).
- On non-Windows platforms (SDL backend) the "extended key" flag cannot be obtained, so the `kHotKey_Ext` bit is always 0.

### C++ interfaces of HotKey
- `SetHotKey(uint8_t vk, uint8_t modifiers)` / `SetHotKey(uint16_t value)`: sets the hot key; a `vk` of 0 clears it.
- `GetHotKey(uint8_t& vk, uint8_t& modifiers)` / `GetHotKey()`: reads the virtual key code and modifiers.
- `ClearHotKey()`: clears the hot key.
- `GetHotKeyName()` / `SetHotKeyName(name)`: converts between the hot key value and its display name; `SetHotKeyName("")` clears the hot key.
- `kEventTextChanged` is dispatched whenever the hot key value changes (not repeated for the same value), covering user input, `SetHotKey` and `ClearHotKey`.

## Attributes of HyperLink
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| url | | string | URL |
| show_url_tooltip | true | bool | Whether to display the URL as a ToolTip |

The HyperLink control inherits the `Label` attributes. For more available attributes, please refer to the `Label` attributes.

## Attributes of IPAddress
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| ip | | string | IP address, e.g. "192.168.0.0" |
| allow_empty | false | bool | Whether an empty value is allowed: when true and all four segments are empty, GetIPAddress returns an empty string |
| segment_width | 28 | int | Width of each segment edit box (logical pixels) |

The IPAddress control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

IPAddress consists of four numeric edit boxes (each ranging from 0 to 255) and three separators. Keyboard handling follows normal text editing:

- After three digits are entered, focus moves to the next segment and its text is selected;
- Typing `.` moves to the next segment without inserting a character;
- Enter moves to the next segment, and Enter in the last segment wraps back to the first one;
- Backspace, Delete, `←` and `→` edit the text around the caret natively, and only cross to the neighbouring segment when the caret is at the start (Backspace, `←`) or at the end (`→`) of a segment;
- `↑`/`↓` increments/decrements the current segment value, clamped to 0~255;
- `Ctrl + V` pastes a complete address in `a.b.c.d` form into the four segments at once;
- `Ctrl + C` copies the complete address (as `a.b.c.d`) when all four segments are filled; otherwise it copies the text selected in the current segment.

The focused segment is highlighted; `IsFocused()` returns true when any segment has focus.

```cpp
bool IsComplete() const;                        //Whether all four segments are filled
bool IsValid() const;                           //Whether all four segments are digits in 0~255 (complete and valid address)
DString GetIPAddress() const;                   //Get the address, e.g. "192.168.0.1"
void SetIPAddress(const DString& ipAddress);    //Set the address: four numeric segments separated by '.'; ignored when malformed; segments outside 0~255 are clamped to 0~255; an empty string clears the address
void ClearIPAddress();                          //Clear all four segments
```

## Attributes of Line
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| vertical | false | bool | Whether it is a vertical line |
| line_color | | string | Color of the line |
| line_width | 1.0 | float | Width of the line |
| dash_style | | string | Line shape, optional values: "solid": solid line; "dash": dashed line composed of short dashes; "dot": dotted line composed of dots; "dash_dot": alternating dash-dot line; "dash_dot_dot": alternating dash-dot-dot line|

The Line control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of Menu
Menu is a standalone window (based on `WindowImplBase`); for specific usage, please refer to [Menu](Menu.en.md) and the menu in the example program.

Common nodes in a menu XML (for the mapping between node names and C++ classes, see [XML node names](XmlNode.en.md)):

| Node name | Description |
| :--- | :--- |
| MenuListBox | Root container of a menu (`MenuListBox` inherits `VListBox`), used to host menu items |
| MenuItem | Menu item (`MenuItem` inherits `ListBoxItem`); can host icons, text, check boxes, and other controls |
| SubMenu | Sub-menu container placed inside a `MenuItem` to organize multi-level menus |

Menus are also commonly used together with `MenuBar`: `MenuBar` displays the top-level menus, and clicking one pops up the menu window described by the menu XML.

The Menu control inherits the `Window` attributes. For more available attributes, please refer to the `Window` attributes.

## Attributes of MenuBar (inherits HBox attributes)
MenuBar is a menu bar control inside a window. It displays top-level menu items. Clicking a top-level menu (by mouse, or by pressing Enter/Space when focused) pops up the corresponding menu window. While a menu is open, hovering another top-level menu switches to it. After a menu item is activated (by mouse click or Enter key), the callback registered with `AttachMenuBarItemActivated` is invoked.

Keyboard: press F10 or Alt to move focus to the menu bar (press again to clear the focus); with a button focused, press Enter/Space to open (press again to close), press Down to open, and press Left/Right to move focus between the visible top-level menu buttons; while a menu is open, use Left/Right to switch top-level menus and Esc to close it and return focus to the menu button. The focus ring is shown only when focus is acquired through the keyboard (F10/Alt/Enter, etc.); it is an accent-colored outline that follows the button's rounded corners and is not shown for mouse clicks. An accent indicator line is drawn under the open top-level menu.

The `MenuBarItem` node in XML can only be a child of `MenuBar`. Its supported attributes are:

### Attributes of MenuBarItem

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| id | | string | ID of the top-level menu item, used in the callback to identify the menu source |
| text | | string | Text displayed by the top-level menu item |
| text_id | | string | Multi-language ID for the top-level menu text (used when `text` is empty) |
| xml_path | | string | Resource path of the menu XML for this top-level menu |
| class | menu_bar_btn | string | Style class name of the top-level menu button (a `Class` in `global.xml`) |
| attributes | | string | Extra attribute list for the top-level menu button (e.g. `text_padding='10,4,10,4'`) |

A `MenuBarItem` node can also define its menu content inline with a child `<Menu>` node (in that case `xml_path` is not needed). Example:

```xml
<MenuBar name="menu_bar_test" class="menu_bar">
    <MenuBarItem id="menu_file" text="File" class="menu_bar_btn">
        <Menu class="menu" bkcolor="bg_menu" height="auto" width="auto">
            <MenuItem class="menu_element" text="New" height="28" width="auto" />
            <MenuItem class="menu_element" text="Open" height="28" width="auto" />
        </Menu>
    </MenuBarItem>
</MenuBar>
```

Top-level menu text uses the `menu_bar_btn` style in `global.xml` by default; the C++ interface also allows specifying a style class and extra attributes for each top-level menu.

Common C++ interfaces:

| Interface | Description |
| :--- | :--- |
| AddTopMenu / InsertTopMenu | Add (or insert at the specified position) a top-level menu; returns its index on success |
| GetTopMenu / RemoveTopMenu | Get/remove the top-level menu at the specified index |
| SetActiveTopMenuIndex / GetActiveTopMenuIndex | Set/get the index of the currently active (expanded) top-level menu |
| SetTopMenuText | Update the text of a top-level menu at runtime (`menuTextId` takes precedence when non-empty) |
| SetTopMenuEnabled / SetTopMenuVisible | Enable/disable or show/hide a top-level menu at runtime; the popup is closed first when it is disabled or hidden |
| ClosePopupMenu | Close the currently expanded popup menu |
| AttachMenuBarItemActivated / ClearMenuBarItemActivated | Register/clear the menu item activation callback |
| AttachMenuBarActiveChanged / ClearMenuBarActiveChanged | Register/clear the callback for changes of the active top-level menu |

Callback prototypes:

```cpp
typedef std::function<void (const DString& menuItemId,
                            const DString& menuName, int32_t nMenuLevel,
                            const DString& itemName, size_t nItemIndex)> MenuBarItemActivatedEvent;

typedef std::function<void (int32_t nOldIndex, int32_t nNewIndex)> MenuBarActiveChangedEvent;
```

`menuItemId` is the `id` of the `MenuBarItem`, `menuName` is the `name` of the root node in the menu XML, `nMenuLevel` is the menu level (0 means the top-level menu), `itemName` is the `name` of the activated menu item, and `nItemIndex` is the menu item index (starting from 0). For `MenuBarActiveChangedEvent`, `nOldIndex` / `nNewIndex` are the active indexes before and after the change; `-1` means no active menu.

For a complete example, see the `examples/render` sample program and the "Menu bar (MenuBar)" section of [Menu](Menu.en.md).

## Attributes of Progress
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| horizontal | true | bool | Whether horizontal; "true" means horizontal, "false" means vertical |
| min | 0 | int | Minimum progress value, e.g. "0" |
| max | 100 | int | Maximum progress value, e.g. "100" |
| value | 0 | double | Progress value (supports floating point), e.g. "50" or "0.5" |
| progress_image |  | string | Foreground image of the progress bar |
| stretch_fore_image | true | bool | Specify whether the progress bar foreground image is scaled for display |
| progress_color |  | string | Foreground color of the progress bar (semantic color name or value), e.g. "bg_progress" |
| progress_radius | 0 | int | Corner radius of the solid-color foreground (px, auto DPI-scaled, 0 = square) |
| buffer_value | -1 | double | Secondary progress value (buffer, usually slightly ahead of the main value, e.g. cached position; not drawn when <= min) |
| buffer_color |  | string | Secondary progress color (semantic color name or value; empty = a lighter shade of the foreground color) |
| show_percent | false | bool | Whether to auto-display the percentage text (overrides the control text) |
| animation_enabled | true | bool | Whether to enable value-change animation (default on) |
| animation_duration | 300 | int | Value-change animation duration (ms) |
| animation_easing | EaseOutQuad | string | Easing curve of the value-change animation; values are exactly the `EasingFunctionType` enum names, e.g. "EaseLinear", "EaseOutQuad", "EaseOutElastic", "EaseInOutBounce" (first letter case-insensitive; unrecognized values fall back to `EaseLinear`) |
| marquee | false | bool | Whether to scroll/marquee display |
| marquee_width | | int | Marquee width |
| marquee_step | | int | Marquee step |
| reverse | false | bool | Whether the fill direction is inverted: with `false`, value=min is empty and value=max is full; with `true` it is the opposite (value=min is full). The ratio is converted correctly even when `min != 0` |

The Progress control inherits the `Label` attributes. For more available attributes, please refer to the `Label` attributes.

Notes:
- `value` supports floating-point values (XML parsed as double; `SetValue(double)` likewise), suitable for 0~1 range scenarios such as download progress or volume.
- Use either `progress_color` or `progress_image` as the foreground; the solid-color foreground can be rounded via `progress_radius`. The track background uses `bkcolor` (a common Control attribute).
- `buffer_value` sets the secondary progress (the "buffered + played" dual progress of video/download), drawn as a lighter bar under the main progress; when `buffer_color` is not specified, a lighter shade (about 40% opacity) of the foreground color is used.
- With `show_percent` enabled, the control text is auto-updated to "xx%" (following the value-change animation); customize the format via `SetTextFormatCallback` (e.g. "5/10", "3.2 GB").
- `animation_enabled` is on by default: `SetValue` eases from the current value to the new value (duration `animation_duration`, easing curve given by `animation_easing`, default `EaseOutQuad`); Slider/RangeSlider drags are instant, so their constructors disable this animation.
- Changing `min`/`max` at runtime **automatically clamps the current value back into the new range** (including `buffer_value` and the animation intermediate value), so `GetValue()` is always within `[min, max]` and the member value never diverges from what is drawn. Call `ClampCurrentValue()` to clamp manually.
- `progress_radius` now applies to the **solid main progress, the buffer progress, and the marquee block alike**, so all three share the same style.
- The marquee wraps with a period of "track length + block width" (modulo, with negative-value handling) and resets to 0 when the track length is <= 0.
- Value-change event: `AttachValueChanged` (`EventArgs::wParam` = new value, `lParam` = old value, both truncated to integer; read the exact floating-point value via `GetValue()`).
- When syncing values inside the framework or application code, use `SetValueNoEvent()`: it sets the value without firing `kEventValueChanged` (same semantics as `SetTextNoEvent` for text controls). Intended for the case where one event source drives several controls at once, so value-change callbacks are not re-triggered into a loop; `Slider` and `ColorSlider` inherit this API.
- Completion event: `AttachProgressCompleted` — fired once when the value reaches the completion endpoint (max for forward, min for countdown).
- Recommended semantic colors: foreground `bg_progress`, track `bg_progress_track` (auto-switch with light/dark theme).

### Animation easing curve
`animation_easing` reuses the framework's existing `ui::EasingFunctionType` enum (see `duilib/Animation/EasingFunctions.h`), which provides 31 curves:

```xml
<!-- linear -->
<Progress name="p1" min="0" max="100" value="70" animation_enabled="true" animation_duration="600" animation_easing="EaseLinear"/>
<!-- ease out quad (default) -->
<Progress name="p2" min="0" max="100" value="70" animation_enabled="true" animation_duration="600" animation_easing="EaseOutQuad"/>
<!-- elastic -->
<Progress name="p3" min="0" max="100" value="70" animation_enabled="true" animation_duration="900" animation_easing="EaseOutElastic"/>
```

Curve groups: `EaseLinear`, `Ease{In|Out|InOut}{Sine|Quad|Cubic|Quart|Quint|Expo|Circ|Back|Elastic|Bounce}`.
It can be changed at any time and takes effect on the next animation (the currently playing one is unaffected).

C++ interfaces: `SetAnimationEasing(EasingFunctionType)`, `SetAnimationEasingName(const DString&)`, `GetAnimationEasing()`, `GetAnimationEasingName()`.

### Reverse fill (reverse)
With `reverse="true"` the fill direction is inverted: `value=min` is full and `value=max` is empty.
Internally the value is **first normalized to a 0~1 ratio and then inverted**, rather than flipping the absolute value as `(max-min)-value` — the latter produces out-of-range or even negative ratios when `min != 0` (e.g. `min="10" max="100"`).

`Progress` and `CircleProgress` share the same reverse conversion semantics.

### Runtime range clamping
`SetMinValue`/`SetMaxValue` pull the current value back into the new range automatically, avoiding divergence between the member value and the rendered result:

```cpp
pProgress->SetValue(80.0);
pProgress->SetMaxValue(50);
// GetValue() == 50 here, not 80
```

`m_fCurrentValue`, the animation intermediate value `m_fDisplayValue`, and `buffer_value` are all clamped (an unset buffer value stays untouched).
When the range is invalid (`min > max`) nothing is changed, and the existing rendering logic handles it.
C++ interface: `ClampCurrentValue()`.

## Attributes of Slider
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| thumb_normal_image |  | string | Normal state image of the drag slider |
| thumb_hovered_image |  | string | State image of the drag slider in hovered state |
| thumb_pressed_image |  | string | State image of the drag slider in pressed state |
| thumb_disabled_image |  | string | Disabled state image of the drag slider |
| thumb_size | 10,10 | size | Size of the drag slider, e.g. "10,10" |
| step | 1 | int | Progress step, e.g. "1" |
| page_step | 0 | int | Big step for PageUp/PageDown (and Shift+arrow); 0 means auto = (max-min)/10 |
| click_to_jump | true | bool | Whether clicking the track jumps **on mouse down**; false keeps the legacy "jump on mouse up" behavior |
| progress_bar_padding | 0,0,0,0 | rect | Padding reduced when drawing the slider bar |
| show_ticks | false | bool | Whether tick marks (a ruler) are drawn |
| tick_count | 5 | int | Number of ticks (at least 2, including both endpoints) |
| tick_length | 4 | int | Tick length in pixels (DPI-scaled internally) |
| tick_color | text_muted | string | Tick color (semantic color name or color value) |
| tick_pos | bottom | string | Tick position: bottom/top (horizontal), right/left (vertical) |
| show_tick_labels | false | bool | Whether tick value labels are drawn (requires show_ticks) |
| tick_label_interval | 1 | int | Draw a value label every N ticks |
| tick_font | system_regular_12 | string | Font ID for tick value labels |
| tick_label_color | text_muted | string | Color for tick value labels |

The Slider control inherits the `Progress` attributes. For more available attributes, please refer to the `Progress` attributes.

### Keyboard operation (accessibility)
Slider joins the Tab focus loop (`GetControlFlags` returns `UIFLAG_TABSTOP`) and handles `kEventKeyDown`:

| Key | Behavior |
| :--- | :--- |
| Left/Right (horizontal), Up/Down (vertical) | Step forward/backward by `step` |
| Shift + arrow | Step by `page_step` (big step) |
| PageUp / PageDown | Step by `page_step` (big step), independent of the slider axis |
| Home / End | Jump directly to `min` / `max` |
| Mouse wheel | Step forward/backward by `step` |

All keyboard operations clamp to `[min, max]` and fire `kEventValueChanged`.
When `page_step` is 0 (the default) it is computed as `(max-min)/10`, and never smaller than `step`.

### Ticks and ruler
Slider can draw tick lines and tick values like Chart axis ticks — typical for volume bars and timeline handles:

```xml
<Slider name="volume" min="0" max="100" value="30" height="42" width="stretch"
        show_ticks="true" tick_count="11" tick_length="5" tick_pos="bottom"
        tick_color="border_control_normal"
        show_tick_labels="true" tick_label_interval="2"
        tick_font="system_regular_12" tick_label_color="text_muted"/>
```

Tick positions are computed over the thumb's **travel range**, so they align exactly with the thumb center; horizontal sliders draw ticks above or below the track, vertical sliders draw them to the left or right.
Integer tick values drop the decimal part by default (showing `20` instead of `20.00`); non-integer ticks keep two decimals.

Visual rules:
- **Major/minor tick layering**: ticks that carry a label (`i % tick_label_interval == 0`) are drawn as longer major ticks; the rest are minor ticks at roughly half the length, producing the visual hierarchy of a ruler
- **Adaptive label width**: the label half-width shrinks to the actual tick spacing (never more than half a spacing), which by design prevents adjacent labels from overlapping
- **Edge alignment for first/last**: the first label is left-aligned and the last is right-aligned (top/bottom for vertical sliders), with the text expanding inward. This keeps end labels from being shifted out of bounds — which would otherwise encroach on the neighbouring label's space — and guarantees the text is never clipped

Customize tick text (e.g. `03:20` for a timeline) with `SetTickLabelCallback`:

```cpp
pSlider->SetTickLabelCallback([](double value, int32_t /*index*/) {
    int nTotal = (int)value;
    return ui::StringUtil::Printf(_T("%02d:%02d"), nTotal / 60, nTotal % 60);
    });
```

### Track click behavior
`click_to_jump=true` (the default) jumps **on mouse down**: pressing the left mouse button anywhere on the track immediately moves the value there and enters the dragging state (you can keep holding to drag). This is the more common desktop interaction.
`click_to_jump=false` keeps the legacy behavior: the value jumps to the release position on mouse up.

## Attributes of RangeSlider (inherits Progress attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| low_value | 0 | double | Low value (floating point), e.g. "200" |
| high_value | max | double | High value (floating point), equivalent to the base `value` |
| min_range | 0 | double | Minimum distance between low and high (low must not exceed high - min_range) |
| range_color |  | string | Color of the highlighted selected range (semantic color name or color value; falls back to `progress_color` when empty) |
| range_radius | 0 | int | Corner radius of the highlighted range (pixels, auto DPI scaled, 0 = square corners) |
| click_to_jump | true | bool | Whether clicking the track jumps **on mouse down**; false keeps the legacy "jump on mouse up" behavior |
| thumb_size | 10,10 | size | Shared size of both thumbs, e.g. "10,10" |
| thumb_normal_image / thumb_hovered_image / thumb_pressed_image / thumb_disabled_image |  | string | State images of the low thumb |
| high_thumb_normal_image / high_thumb_hovered_image / high_thumb_pressed_image / high_thumb_disabled_image |  | string | State images of the high thumb (fall back to the low thumb images when empty) |
| tooltip_open | false | bool | Whether the value tooltip of both thumbs is always shown (false = shown while dragging or hovering that thumb, and hidden automatically 1 second after the mouse is released) |
| tooltip_format / tooltip_format_id |  | string | Value tooltip text format (e.g. `%.0f`) / its multi-language ID (takes precedence, refreshed on language change) |
| tooltip_bkcolor | bg_tooltip | string | Tooltip background color |
| tooltip_text_color | text_tooltip | string | Tooltip text color |
| marks |  | string | Mark list, syntax `value=label@color\|value=label\|value`, separated by `\|`, e.g. `0=0°C\|100=100°C@color_error` |
| mark_color | text_disabled | string | Color of the mark dots |
| mark_label_color | text_muted | string | Default color of the mark labels (`@color` in `marks` overrides a single label) |
| mark_dot_size | 6 | int | Mark dot diameter (pixels, DPI scaled) |
| mark_label_gap | 6 | int | Distance between a mark label and the track (pixels, DPI scaled) |
| snap_to_marks | false | bool | Whether values snap to the nearest mark (dragging, track clicks and `SetXXX` all follow this) |
| included | true | bool | true highlights the range between the thumbs; false highlights the two outer segments |

RangeSlider inherits the `Progress` attributes; for more available attributes, please refer to the `Progress` attributes.

A range slider places two thumbs (low / high) on a single track and highlights the selected range; it is commonly used for price / time range filtering.
The high value reuses the base progress value (`value` / `GetValue`), while the low value is maintained separately (`low_value` / `GetLowValue`); the `min` / `max` bounds reuse the base attributes.
Both values are clamped automatically: the low value stays within `[min, high - min_range]` and the high value within `[low + min_range, max]`; dragging, track clicks and `SetXXX` all follow this rule.

XML example:
```xml
<RangeSlider class="range_slider_horizontal" name="price_range" min="0" max="1000"
             low_value="200" value="800" min_range="50" width="stretch"/>

<!-- marks + always-open value tooltip; the 100°C label uses a custom color -->
<RangeSlider class="range_slider_horizontal" min="0" max="100" low_value="26" value="37"
             marks="0=0°C|26=26°C|37=37°C|100=100°C@color_error" tooltip_open="true"/>

<!-- highlight the outer segments and only allow mark values -->
<RangeSlider class="range_slider_horizontal" min="0" max="100" low_value="25" value="75"
             included="false" snap_to_marks="true" marks="0=0|25=25|50=50|75=75|100=100"/>
```

> The value tooltips and mark labels may be painted outside the control rect, so the control and its containers need `clip="false"` (the `range_slider_horizontal` / `range_slider_vertical` theme classes already do this). In horizontal mode the tooltip sits above the thumb; in vertical mode the tooltip is placed to the left of the thumb while mark labels stay on the right of the track. When both thumbs coincide at the minimum/maximum, continuing to drag automatically switches to the other thumb.

Corresponding C++ API:
```cpp
double GetLowValue() const;                          //low value
void SetLowValue(double fValue);                     //set low value (clamped, fires value-change event)
void SetLowValueNoEvent(double fValue);              //set low value (no event)
double GetHighValue() const;                         //high value (same as GetValue())
void SetHighValue(double fValue);                    //set high value (clamped, fires event)
void SetHighValueNoEvent(double fValue);             //set high value (no event)
void SetRange(double fLowValue, double fHighValue);  //set both low and high (fires one event)
void SetRangeNoEvent(double fLowValue, double fHighValue);
double GetMinRange() const;                          //minimum distance
void SetMinRange(double fMinRange);
void SetThumbSize(UiSize szXY, bool bNeedDpiScale);  //thumb size
UiSize GetThumbSize() const;
UiRect GetLowThumbRect() const;                      //low thumb rect
UiRect GetHighThumbRect() const;                     //high thumb rect
DString GetThumbStateImage(ControlStateType stateType) const;       //low thumb image
void SetThumbStateImage(ControlStateType stateType, const DString& strImage);
DString GetHighThumbStateImage(ControlStateType stateType) const;   //high thumb image
void SetHighThumbStateImage(ControlStateType stateType, const DString& strImage);
void SetRangeColor(const DString& strColor);         //highlighted range color
const DString& GetRangeColor() const;
void SetRangeRadius(int32_t nRadius);                //highlighted range corner radius
int32_t GetRangeRadius() const;
void SetClickToJump(bool bEnable);                   //whether clicking the track jumps on mouse down
bool IsClickToJump() const;

//value tooltip
bool IsTooltipOpen() const; void SetTooltipOpen(bool bOpen);          //always show the tooltips
const DString& GetTooltipFormat() const; void SetTooltipFormat(const DString& strFormat);
void SetTooltipFormatId(const DString& strFormatId);                  //takes precedence over tooltip_format
void SetTooltipBkColor(const DString& strColor);
void SetTooltipTextColor(const DString& strColor);

//marks
struct SliderMark { double value; DString label; DString labelColor; };
const std::vector<SliderMark>& GetMarks() const;
void SetMarks(const std::vector<SliderMark>& marks);
void SetMarks(const DString& strMarks);              //"value=label@color|value=label|value"
void SetMarkColor(const DString& strColor);          //mark dot color
void SetMarkLabelColor(const DString& strColor);     //default mark label color
void SetMarkDotSize(int32_t nSize, bool bNeedDpiScale);
void SetMarkLabelGap(int32_t nGap, bool bNeedDpiScale);
void SetSnapToMarks(bool bSnap); bool IsSnapToMarks() const;          //snap values to the nearest mark

//highlight mode
void SetIncluded(bool bIncluded); bool IsIncluded() const;            //false highlights the outer segments
void AttachRangeChanged(const EventCallback& callback, EventCallbackID callbackID = 0); //range-change event
```

Value-change event: `AttachRangeChanged` — fired when the range changes; encoded as `kEventValueChanged` (`wParam` is `1`), with the low and high values carried through `EventArgs::pEventData` (pointing to `RangeSlider::RangeValue` with `lowValue` / `highValue`; valid only during the callback dispatch, do not store the pointer):
```cpp
pRange->AttachRangeChanged([](const ui::EventArgs& msg) {
    if (msg.pEventData != nullptr) {
        auto* pRange = static_cast<const ui::RangeSlider::RangeValue*>(msg.pEventData);
        // read pRange->lowValue / pRange->highValue
    }
    return true;
});
```

## Attributes of Stepper (wizard step indicator)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| step_title |  | string | Title of each step, items separated by `|`, e.g. "Choose location\|License\|Installing\|Finish" |
| step_title_id |  | string | Multi-language ID of each step title (`|` separated), refreshed on language change |
| step_desc |  | string | Description of each step, items separated by `|` |
| step_desc_id |  | string | Multi-language ID of each step description (`|` separated), refreshed on language change |
| current / current_index | 0 | int | Current step index (0-based); steps before it are shown as completed |
| direction / orientation | horizontal | string | Layout direction: `horizontal` (default) / `vertical` |
| click_to_jump | true | bool | Whether clicking a step jumps to it |
| node_size | 24 | int | Node diameter (pixels, auto DPI scaled) |
| disabled_steps |  | string | Disabled step index list, separated by `|` or `,`, e.g. "2\|3" (disabled steps cannot be jumped to) |
| node_color_pending / node_color_active / node_color_completed / node_color_disabled | text_muted / color_accent / color_success / border_control_normal | string | Node color of each state (semantic color name or color value) |
| connector_color | border_control_normal | string | Connector color of unfinished segments |
| connector_active_color | color_success | string | Connector color of finished segments |
| title_color_active / title_color_completed / title_color_pending | text_default / color_success / text_muted | string | Title color of each state |
| desc_color | text_muted | string | Description text color |
| title_font / desc_font | system_bold_14 / system_regular_12 | string | Title / description font ID |
| node_hovered_image |  | string | Hovered-state image of the node, optional; shown when the mouse hovers a clickable step (painted below the node circle) |
| node_pressed_image |  | string | Pressed-state image of the node, optional; shown when the mouse presses a clickable step, falls back to the hovered image when unset |

Stepper inherits the `Control` attributes; for more available attributes, please refer to the `Control` attributes.

A stepper is used for install / register / config wizards, approval flows and other "process state machine" scenarios (`Timeline` is time-axis semantics and does not carry process steps).
The step state is derived from the "current index + disabled set": steps before the current index are completed (the node shows a check mark), the current step is active, and the following ones are pending; an explicitly disabled step takes precedence and is shown as disabled. Connectors are colored by finished segments.

The hovered/pressed images are shown only for "interactive steps" (control enabled, `click_to_jump` on, and the step not disabled) when the mouse hovers/presses, providing an accent glow/outline feedback without affecting the node color or the number/check mark. The default skin's `stepper_node` class already ships a set of glow-ring icons (colored via `svg_replace_colors` to follow the theme accent color); just reference it as `class="stepper_node"`.

XML example:
```xml
<Stepper class="stepper_node" name="stepper_demo" width="stretch" height="stretch" node_size="28" current="1"
         step_title_id="STRID_S1_TITLE|STRID_S2_TITLE|STRID_S3_TITLE|STRID_S4_TITLE"
         step_desc_id="STRID_S1_DESC|STRID_S2_DESC|STRID_S3_DESC|STRID_S4_DESC"/>
```

Corresponding C++ API:
```cpp
size_t GetStepCount() const;                          //number of steps
const Step* GetStepAt(size_t index) const;            //step data
void AddStep(const Step& step);                       //append a step
void AddStep(const DString& title, const DString& description = DString());
bool InsertStep(size_t index, const Step& step);
bool RemoveStepAt(size_t index);
void ClearSteps();
void SetSteps(const std::vector<Step>& steps);
size_t GetCurrentIndex() const;                       //current step index (clamped)
void SetCurrentIndex(size_t nIndex);                  //set current step (clamped, fires event when it changes)
void SetCurrentIndexNoEvent(size_t nIndex);           //set current step (no event)
bool Next();  bool NextNoEvent();                     //advance to next step (skips disabled steps, false on failure)
bool Back();  bool BackNoEvent();                     //go back to previous step
bool GoTo(size_t nIndex);  bool GoToNoEvent(size_t nIndex); //jump to a step (false for a disabled step)
void SetStepDisabled(size_t index, bool bDisabled);   //set whether a step is disabled
bool IsStepDisabled(size_t index) const;
void SetDisabledSteps(const std::vector<size_t>& disabledSteps);
StepStatus GetStepStatus(size_t index) const;         //derived state: kPending/kActive/kCompleted/kDisabled
void SetHorizontal(bool bHorizontal);                 //layout direction
bool IsHorizontal() const;
void SetNodeSize(int32_t nSize);                      //node diameter
int32_t GetNodeSize() const;
void SetClickToJump(bool bEnable);                    //whether clicking a step jumps
bool IsClickToJump() const;
void SetStateColor(StepStatus status, const DString& strColor);   //node color of each state
void SetTitleColor(StepStatus status, const DString& strColor);   //title color of each state
void SetConnectorColor(const DString& strColor);                  //connector color of unfinished segments
void SetConnectorActiveColor(const DString& strColor);            //connector color of finished segments
void SetDescColor(const DString& strColor);                       //description text color
void SetNodeStateImage(ControlStateType stateType, const DString& strImage); //node hovered/pressed image
DString GetNodeStateImage(ControlStateType stateType) const;
void AttachStepChanged(const EventCallback& callback, EventCallbackID callbackID = 0); //step-change event
```

Value-change event: `AttachStepChanged` — fired when the current step changes; encoded as `kEventValueChanged` (`wParam` is `2`), with the new / old index carried through `EventArgs::pEventData` (pointing to `Stepper::StepValue` with `currentIndex` / `oldIndex`; valid only during the callback dispatch, do not store the pointer):
```cpp
pStepper->AttachStepChanged([](const ui::EventArgs& msg) {
    if (msg.pEventData != nullptr) {
        auto* pValue = static_cast<const ui::Stepper::StepValue*>(msg.pEventData);
        // read pValue->currentIndex / pValue->oldIndex
    }
    return true;
});
```

## Attributes of Rating (star rating)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| value | 0 | double | Current rating value, clamped to `[0, max]` and aligned to the step |
| max | 5 | int | Number of stars |
| allow_half | false | bool | Whether half stars are allowed (step 0.5, otherwise 1) |
| read_only | false | bool | Read-only display mode, mouse interaction disabled |
| star_size | 20 | int | Diameter of a single star in pixels (auto DPI scaled) |
| star_gap | 4 | int | Gap between stars in pixels (auto DPI scaled) |
| star_filled_image |  | string | Filled star image |
| star_half_image |  | string | Half star image (optional; when absent, the filled star is drawn clipped to its left half) |
| star_empty_image |  | string | Empty star image |
| star_hovered_image |  | string | Star hover-state icon, optional (drawn under the star as an outer glow / outline) |
| star_pressed_image |  | string | Star pressed-state icon, optional; falls back to the hovered-state icon when absent |

The Rating control inherits the `Control` attributes; for more available attributes, please refer to the `Control` attributes.

Star rating is used for review / scoring / satisfaction surveys; it supports read-only display, half stars, mouse hover preview, and click / drag rating. The appearance is entirely driven by SVG images (no code-drawn stars):

- The star content images (filled / half / empty) are mapped to theme semantic colors via `svg_replace_colors` and follow theme changes automatically;
- The hover / pressed icons are optional state-feedback images drawn under the star (forming an outer glow / outline); they are shown only for interactive stars (control enabled, not read-only, and mouse enabled) when hovered / pressed.

The default skin's `rating` class already ships five images (filled / half / hovered / pressed map to `color_accent`, empty maps to `border_control_normal`), so `class="rating"` can be referenced directly.

XML example:
```xml
<Rating class="rating" name="rating_demo" value="3" star_size="28" star_gap="6" width="170" height="40"/>
```

Corresponding C++ interfaces:
```cpp
double GetValue() const;
void SetValue(double fValue);                  //clamp + step alignment, fires the event on change
void SetValueNoEvent(double fValue);           //set value (no event)
int32_t GetMax() const;                        //star count
void SetMax(int32_t nMax);                     //smaller max also clamps the value
bool IsAllowHalf() const;  void SetAllowHalf(bool bAllow);
bool IsReadOnly() const;   void SetReadOnly(bool bReadOnly);
int32_t GetStarSize() const;  void SetStarSize(int32_t nSize);
int32_t GetStarGap() const;   void SetStarGap(int32_t nGap);
void SetStarImage(StarImageType type, const DString& strImage);  //StarImageType: kFilled/kHalf/kEmpty
DString GetStarImage(StarImageType type) const;
void SetFilledImage(const DString& strImage);  //filled star image
void SetHalfImage(const DString& strImage);    //half star image
void SetEmptyImage(const DString& strImage);   //empty star image
void SetStarStateImage(ControlStateType stateType, const DString& strImage); //star state icon: kControlStateHovered/kControlStatePressed
DString GetStarStateImage(ControlStateType stateType) const;
void SetHoveredImage(const DString& strImage); //star hover-state icon
void SetPressedImage(const DString& strImage); //star pressed-state icon
void AttachRatingChanged(const EventCallback& callback, EventCallbackID callbackID = 0); //rating-change event
```

Value-change event: `AttachRatingChanged` — fired when the rating value changes; encoded as `kEventValueChanged`, with the new / old value carried through `EventArgs::pEventData` (pointing to `RatingValue` with `value` / `oldValue`; valid only during the callback dispatch, do not store the pointer):
```cpp
pRating->AttachRatingChanged([](const ui::EventArgs& msg) {
    if (msg.pEventData != nullptr) {
        auto* pValue = static_cast<const ui::RatingValue*>(msg.pEventData);
        // read pValue->value / pValue->oldValue
    }
    return true;
});
```

## Attributes of Carousel (image carousel)

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| item_image |  | string | Slide image list: `\|`-separated image attribute strings, each item like `file='.../slide1.png'` |
| current_index | 0 | int | Current slide index (0-based), clamped to `[0, count-1]` |
| loop | true | bool | Whether to loop (wrap around for infinite scrolling) |
| auto_play | false | bool | Whether to auto-play |
| interval | 3000 | int | Auto-play interval (milliseconds) |
| hover_pause | true | bool | Pause auto-play while the mouse hovers over the control |
| transition_ms | 300 | int | Transition animation duration (milliseconds; 0 = switch immediately) |
| transition_easing | EaseLinear | string | Easing curve name for the transition (`EasingFunctionType` enumerator, e.g. `EaseOutCubic`); defaults to linear, matching the previous behavior |
| show_indicator | true | bool | Whether to show the page indicator dots |
| indicator_normal_image |  | string | Image for a normal indicator dot |
| indicator_active_image |  | string | Image for the active (current page) indicator dot |
| indicator_size | 8 | int | Indicator dot size (pixels, DPI-scaled automatically) |
| indicator_gap | 8 | int | Gap between indicator dots (pixels, DPI-scaled automatically) |
| indicator_bottom | 10 | int | Distance from the dots to the bottom of the content area (pixels, DPI-scaled automatically) |
| show_nav_button | true | bool | Whether to show the previous / next navigation buttons |
| btn_prev_image / btn_next_image |  | string | Images for the previous / next buttons |
| btn_prev_hovered_image / btn_next_hovered_image |  | string | Hover-state images for the buttons (optional) |
| btn_prev_pressed_image / btn_next_pressed_image |  | string | Pressed-state images for the buttons (optional; falls back to hovered / normal) |
| btn_size | 32 | int | Navigation button size (pixels, DPI-scaled automatically) |
| btn_margin | 12 | int | Distance from the navigation buttons to the content-area edge (pixels, DPI-scaled automatically) |

Carousel inherits the `Control` attributes; for more available attributes please refer to the attributes of `Control`.

The image carousel is used for home banners, ad slots, image galleries, and similar scenarios, displaying one slide at a time. Its appearance is fully driven by SVG images (no self-drawn graphics):

- Slides, the previous/next buttons, and the bottom page indicator dots are all carried by images; `svg_replace_colors` maps placeholder colors to theme semantic colors, so switching themes takes effect automatically;
- Supports previous/next navigation, clickable bottom indicator dots (with the current page highlighted), `loop` infinite cycling, `auto_play` with `hover_pause`, `transition_ms` horizontal sliding animation (curve configured by `transition_easing`, linear by default), and press-and-drag horizontal paging.

The `carousel` class in the default skin already provides the navigation buttons, indicator dots, and semantic color mapping; reference it directly with `class="carousel"`.

XML example:
```xml
<Carousel class="carousel" name="carousel_demo" width="stretch" height="150"
          item_image="file='.../slide1.svg'|file='.../slide2.svg'|file='.../slide3.svg'"
          auto_play="true" interval="2500" loop="true" transition_ms="350"/>
```

Corresponding C++ interface:
```cpp
int32_t GetCurrentIndex() const;                 // current index, -1 when there are no slides
void SetCurrentIndex(int32_t nIndex);            // clamps + dispatches event on change
void SetCurrentIndexNoEvent(int32_t nIndex);
int32_t GetItemCount() const;
void AddItem(const DString& strImage);           // append one slide (image attribute string)
void InsertItem(int32_t nIndex, const DString& strImage);
bool RemoveItem(int32_t nIndex);
void ClearItems();
void SetItems(const std::vector<DString>& items);
DString GetItem(int32_t nIndex) const;
bool Next();  bool Prev();  bool GoTo(int32_t nIndex);       // loop wraps around at ends; non-loop out-of-range returns false
bool NextNoEvent();  bool PrevNoEvent();  bool GoToNoEvent(int32_t nIndex);
bool IsLoop() const;       void SetLoop(bool bLoop);
bool IsAutoPlay() const;   void SetAutoPlay(bool bAutoPlay);
int32_t GetInterval() const; void SetInterval(int32_t nIntervalMs);
void SetTransitionEasingFunctionType(EasingFunctionType easingFunctionType); // transition easing curve, EaseLinear by default
EasingFunctionType GetTransitionEasingFunctionType() const;
bool IsHoverPause() const; void SetHoverPause(bool bHoverPause);
int32_t GetTransitionMs() const; void SetTransitionMs(int32_t nMs);
void AttachCarouselChanged(const EventCallback& callback, EventCallbackID callbackID = 0); // index-change event
```

Index-change event: `AttachCarouselChanged` — fired when the current index changes; encoded as `kEventValueChanged`, with the new / old index carried through `EventArgs::pEventData` (pointing to `CarouselValue` with `index` / `oldIndex`; valid only during the callback dispatch, do not store the pointer):
```cpp
pCarousel->AttachCarouselChanged([](const ui::EventArgs& msg) {
    if (msg.pEventData != nullptr) {
        auto* pValue = static_cast<const ui::CarouselValue*>(msg.pEventData);
        // read pValue->index / pValue->oldIndex
    }
    return true;
});
```

## Attributes of Pagination (pager)

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| page_count | 0 | int | Total number of pages |
| current_page | 1 | int | Current page number (1-based), clamped to `[1, page_count]` |
| total_count | 0 | int | Total number of records (combined with `page_size` to derive `page_count`; optional) |
| page_size | 0 | int | Records per page (optional; when `total_count` + `page_size` > 0, derived from them first) |
| show_page_size | false | bool | Whether to show the "records per page" selector (optional feature, off by default) |
| page_size_options | 10,20,50,100 | string | Candidate page sizes, separated by `,` or `\|` |
| page_size_format / page_size_format_id | %d | string | Text format of each candidate (contains the `%d` placeholder, e.g. `%d / page`); the ID takes precedence and supports multiple languages |
| page_size_class | pagination_page_size | string | Skin Class referenced by the page-size selector (`Combo`) |
| page_size_width | 112 | int | Width of the page-size selector (pixels, DPI-scaled automatically; 0 = auto-size) |
| max_visible_count | 7 | int | Maximum number of page buttons shown in the number area (including first/last); extra ones are collapsed with `…` |
| show_prev_next | true | bool | Whether to show the previous / next buttons |
| show_first_last | false | bool | Whether to show the first / last page buttons |
| prev_text / next_text | ‹ / › | string | Previous / next button text |
| first_text / last_text | « / » | string | First / last button text |
| ellipsis_text | … | string | Ellipsis text |
| button_class | pagination_page | string | Skin Class referenced by page buttons (with normal / hovered / selected states) |
| button_width / button_height | 32 / 32 | int | Page button size (pixels, DPI-scaled automatically; 0 = auto-size) |

Pagination inherits all layout attributes of `HBox` (such as `child_margin` / `padding` / `halign`); the page buttons are created dynamically by the control based on the data.

The pager is used for page navigation in reports / tables / lists: previous / next plus page buttons, with the current page button highlighted; when pages exceed the display limit they are collapsed with `…`, always keeping the first / last pages and the area near the current page. Colors are determined by the skin style referenced by `button_class` (using semantic colors); no color values are hard-coded in C++.

XML example:
```xml
<Pagination name="pagination_demo" width="stretch" height="40" child_margin="2"
            page_count="10" current_page="3" show_prev_next="true" max_visible_count="7"/>

<!-- Optional: show the page-size selector (off by default) -->
<Pagination name="pagination_pagesize" width="stretch" height="40" child_margin="2"
            total_count="995" page_size="10" show_page_size="true"
            page_size_options="10,20,50,100"
            page_size_format="%d / page"/>
```

Corresponding C++ interface:
```cpp
int32_t GetPageCount() const;    void SetPageCount(int32_t nPageCount);
int32_t GetCurrentPage() const;  void SetCurrentPage(int32_t nPage);     // clamps + dispatches event on change
void SetCurrentPageNoEvent(int32_t nPage);
void SetTotalCount(int32_t nTotalCount, int32_t nPageSize);             // derive page_count from the total
bool Next();  bool Prev();  bool GoTo(int32_t nPage);
int32_t GetMaxVisibleCount() const; void SetMaxVisibleCount(int32_t nCount);
void SetButtonClass(const DString& strClass);  DString GetButtonClass() const;
// page-size selector (optional feature, off by default)
bool IsShowPageSize() const;     void SetShowPageSize(bool bShow);
int32_t GetPageSize() const;     void SetPageSize(int32_t nPageSize);    // resets to page 1 + dispatches event on change
const std::vector<int32_t>& GetPageSizeOptions() const;
void SetPageSizeOptions(const std::vector<int32_t>& options);
void SetPageSizeOptions(const DString& strOptions);                   // separated by , or |
void SetPageSizeFormat(const DString& strFormat);  void SetPageSizeFormatId(const DString& strFormatId);
void SetPageSizeClass(const DString& strClass);    void SetPageSizeWidth(int32_t nWidth);
void AttachPageChanged(const EventCallback& callback, EventCallbackID callbackID = 0); // page / page-size change event
```

Page-change event: `AttachPageChanged` — fired when the current page or the page size changes; encoded as `kEventValueChanged`, with `pEventData` pointing to `PaginationValue` (`page` / `oldPage` / `pageSize` / `oldPageSize`); valid only during the callback dispatch, do not store the pointer.

Page-size selector notes: with `show_page_size` enabled, a `Combo` selector is appended at the end of the pager; the candidate text is produced from `page_size_format` (or the language ID). When the user changes the page size, the control re-derives `page_count` from `total_count`, resets the current page to 1, and dispatches one `kEventValueChanged`. If `page_size` is not in the candidate list, it is inserted at the head of the list so the selector can display it correctly. The feature is off by default and does not affect the original layout.

## Attributes of Breadcrumb (breadcrumb navigation)

Breadcrumb is a breadcrumb navigation control derived from `Control`, fully self-drawn (no child controls are created). Header file: `duilib/Control/Breadcrumb.h`. It is used for file/directory paths, site hierarchies, settings-page hierarchies and similar scenarios: one line shows a clickable ancestor path plus the current item, and clicking an ancestor switches the current item and fires an event. It differs semantically from `AddressBar` (browser address bar) and `Stepper` (process state machine), so it is implemented as a standalone control.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| item_text | empty | string | Item texts separated by `\|`, e.g. `Home\|Products\|Docs` |
| item_text_id | empty | string | Multi-language IDs of item texts separated by `\|`; refreshed automatically on language change |
| current | -1 | int | Current item index (0-based); -1 means follow the last item automatically |
| separator | › | string | Text placed between items |
| spacing | 4 | int | Gap on both sides of the separator (pixels, auto DPI scaled) |
| item_padding | 6 | int | Horizontal padding of each item's clickable area (pixels, auto DPI scaled) |
| item_round | 4 | int | Corner radius of the hover/pressed pill background (pixels, auto DPI scaled) |
| click_to_jump | true | bool | Whether clicking an ancestor item switches the current item |
| disabled_items | empty | string | Disabled item indexes separated by `\|` or `,`, e.g. `1\|2` |
| item_color | color_blue | string | Color of clickable ancestor items (semantic color name or color value) |
| current_color | text_default | string | Color of the current item |
| hovered_color | color_blue_light | string | Hover color of ancestor items |
| pressed_color | color_blue | string | Pressed color of ancestor items |
| disabled_color | text_disabled | string | Color of disabled items |
| separator_color | color_gray | string | Color of the separator text |
| hover_bg_color | bg_btn_hovered | string | Pill background of the hovered item (leave empty to disable) |
| pressed_bg_color | bg_btn_pressed | string | Pill background of the pressed item (leave empty to disable) |
| font | system_regular_14 | string | Font ID for normal items and separators |
| current_font | system_bold_14 | string | Font ID of the current item (bold emphasis) |

XML example (`class` must be the first attribute):

```xml
<!-- Basic usage: the current item follows the last item by default -->
<Breadcrumb class="breadcrumb" name="breadcrumb_demo" width="stretch" height="32"
            item_text="Home|Products|Docs|Controls"/>

<!-- Multi-language + custom separator + explicit current item + disabled third item -->
<Breadcrumb class="breadcrumb" name="breadcrumb_custom" separator="&gt;" current="1" disabled_items="2"
            item_text_id="STRID_HOME|STRID_NETWORK|STRID_PROXY|STRID_DETAIL"/>
```

Corresponding C++ interfaces:

```cpp
void AddItem(const DString& text);                 bool InsertItem(size_t index, const DString& text);
bool RemoveItemAt(size_t index);                   void ClearItems();
void SetItems(const std::vector<Item>& items);     size_t GetItemCount() const;
const Item* GetItemAt(size_t index) const;
size_t GetCurrentIndex() const;                    void SetCurrentIndex(size_t index);      // clamps and fires the event on change
void SetCurrentIndexNoEvent(size_t index);         bool GoTo(size_t index);                // returns false when disabled/out of range
bool GoToNoEvent(size_t index);
void SetItemEnabled(size_t index, bool bEnabled);  bool IsItemEnabled(size_t index) const;
void SetDisabledItems(const std::vector<size_t>& items);
void SetSeparator(const DString& strSeparator);    void SetSpacing(int32_t nSpacing);
void SetItemPadding(int32_t nPadding);             void SetClickToJump(bool bEnable);
void SetItemRound(int32_t nRound);                 void SetFont(const DString& strFontId);
void SetCurrentFont(const DString& strFontId);
//Colors: SetItemColor / SetCurrentColor / SetHoveredColor / SetPressedColor / SetDisabledColor / SetSeparatorColor
//Backgrounds: SetHoveredBgColor / SetPressedBgColor (leave empty to disable the pill background)
void AttachCurrentChanged(const EventCallback& callback, EventCallbackID callbackID = 0);
```

Current-item change event: `AttachCurrentChanged` fires when the current item changes. The event type is `kEventValueChanged`, `wParam` is 3 (breadcrumb mode marker), and the new/old indexes are carried in `EventArgs::pEventData` (pointing to `BreadcrumbValue` with `currentIndex` / `oldIndex`; valid only during the callback dispatch, do not store the pointer). `SetCurrentIndexNoEvent` / `GoToNoEvent` do not fire the event.

Behavior notes:
- With the default `current="-1"`, the current item follows the last item automatically; `GetCurrentIndex()` returns the resolved, clamped index.
- Only ancestor items that satisfy "control enabled + mouse enabled + `click_to_jump` on + item not disabled + not the current item" are clickable, and they show hover/pressed colors plus a hand cursor.
- Ancestor items use link blue (`color_blue`) by default, the current item is dark and bold (`current_font`), and separators are gray `›`, making "clickable path / current level" visually clear.
- Hover/pressed items draw a rounded pill background (`hover_bg_color` / `pressed_bg_color`); leave the color empty to disable it.
- Text color priority: disabled > pressed > hovered > current > normal.
- When the width is insufficient, the content is drawn right-aligned and clipped on the left, so the last/current item stays visible; for very long paths, shorten the path on the business side.
- The default skin defines a `breadcrumb` class in global.xml (colors and font only, no image resources), adapting automatically to light/dark themes.

## Attributes of CascadingSelect (cascading selector)

CascadingSelect is a cascading selection control derived from `Control`, fully self-drawn (no child controls are created). Header file: `duilib/Control/CascadingSelect.h`. It draws multiple columns inside its own rectangle according to the data depth: after a column item is clicked, the child columns are filtered to that node's subset and deeper old selections are reset immediately. This is the core semantic difference from `Combo` (whose Tree form can only simulate two levels by hand) and `TreeView` (tree expansion, not columns).

The control supports two forms:
- Inline form (default): the columns are drawn directly inside the control rectangle, so it can be placed in any panel;
- Dropdown form (`dropdown="true"`): the control paints a trigger box (placeholder, clear button and chevron); clicking it pops up the same cascading columns in a `Flyout`, which suits compact form layouts.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| items | empty | string | Literal paths separated by `\|`; levels inside a path are separated by `path_separator`, e.g. `East/Shanghai/Pudong\|South/Shenzhen/Nanshan` |
| items_id | empty | string | Localized paths in the same format as `items`, where every segment is a language ID; refreshed on language change |
| path_separator | / | string | Separator between levels |
| value_separator | " / " | string | Connector used by `GetSelectionText()` |
| column_width | 0 | int | Fixed column width (pixels, auto DPI scaled); 0 divides the control width equally |
| row_height | 28 | int | Row height (pixels, auto DPI scaled) |
| text_padding | 10 | int | Horizontal text padding inside a row (pixels, auto DPI scaled) |
| disabled_paths | empty | string | Disabled paths separated by `\|`; a path equal to a node's text path or ID path, or a prefix of it, disables that node and its whole subtree |
| item_color | text_default | string | Text color of normal rows (semantic color name or color value) |
| selected_color | color_accent | string | Text color of the selected row |
| disabled_color | text_disabled | string | Text color of disabled rows |
| hover_bg_color | bg_list_item_hovered | string | Background of the hovered row (leave empty to disable) |
| selected_bg_color | bg_list_item_selected | string | Background of the selected row (leave empty to disable) |
| divider_color | border_split_level1 | string | Color of the column divider lines |
| chevron_color | color_gray | string | Color of the right arrow drawn for nodes with children |
| scrollbar_color | color_gray | string | Color of the per-column scrollbar shown when a column overflows |
| font | system_regular_14 | string | Font ID of the text |

Extra attributes of the dropdown form (`dropdown="true"`):

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| dropdown | false | bool | true = dropdown form (trigger box + flyout); false = inline columns |
| placeholder | empty | string | Placeholder text shown when nothing is selected (literal) |
| placeholder_id | empty | string | Placeholder text as a language ID (takes precedence over `placeholder`) |
| allow_clear | true | bool | Show the clear button (×) on hover when a selection exists |
| expand_on_hover | false | bool | Expand the child column when hovering a parent item (expand only, does not commit) |
| popup_width | 0 | int | Flyout width (pixels); 0 = computed from "columns × column width", and an explicit value that is too small is widened to fit all columns |
| popup_max_rows | 8 | int | Maximum visible rows in the flyout; extra rows scroll within the column |
| popup_class | cascader_popup | string | Style class used by the cascading list inside the flyout |
| text_color | text_default | string | Text color when a value is selected |
| placeholder_color | text_muted | string | Placeholder text color |
| disabled_text_color | text_disabled | string | Text color when the control is disabled |
| bg_color | bg_window_card | string | Trigger box background (leave empty to disable) |
| border_color | border_control_normal | string | Trigger box border color |
| hover_border_color | border_btn_hovered | string | Border color while hovered or while the flyout is open |
| clear_color | color_gray | string | Clear button color |
| clear_hover_color | text_default | string | Clear button hover color |
| border_round | 4 | int | Trigger box corner radius (pixels, auto DPI scaled) |
| border_size | 1 | int | Trigger box border width (pixels, auto DPI scaled) |

XML example (`class` must be the first attribute):

```xml
<!-- Basic usage: three levels + localized paths (common prefixes are merged automatically) -->
<CascadingSelect class="cascader_inline" name="cascading_basic" width="stretch" height="174"
                 items_id="STRID_CS_EAST/STRID_CS_SHANGHAI/STRID_CS_PUDONG|STRID_CS_EAST/STRID_CS_SHANGHAI/STRID_CS_XUHUI|STRID_CS_SOUTH/STRID_CS_SHENZHEN/STRID_CS_NANSHAN"/>

<!-- Custom path separator + fixed column width + disabled path (ID path) -->
<CascadingSelect class="cascader_inline" path_separator="&gt;" column_width="150"
                 disabled_paths="STRID_CS_SYSTEM&gt;STRID_CS_NETWORK&gt;STRID_CS_DNS"
                 items_id="STRID_CS_SYSTEM&gt;STRID_CS_NETWORK&gt;STRID_CS_PROXY|STRID_CS_SYSTEM&gt;STRID_CS_DISPLAY&gt;STRID_CS_THEME"/>

<!-- Dropdown form: trigger box + multi-column flyout -->
<CascadingSelect class="cascader" name="cascader_basic" dropdown="true" width="stretch" height="32"
                 placeholder_id="STRID_CASCADING_SELECT_PLACEHOLDER"
                 items_id="STRID_CS_EAST/STRID_CS_SHANGHAI/STRID_CS_PUDONG|STRID_CS_SOUTH/STRID_CS_SHENZHEN/STRID_CS_NANSHAN"/>

<!-- Expand on hover + disabled path + custom flyout width -->
<CascadingSelect class="cascader" dropdown="true" width="stretch" height="32"
                 placeholder="Please select" expand_on_hover="true" popup_width="440"
                 disabled_paths="STRID_CS_SYSTEM&gt;STRID_CS_NETWORK&gt;STRID_CS_DNS"
                 items_id="STRID_CS_SYSTEM&gt;STRID_CS_NETWORK&gt;STRID_CS_PROXY|STRID_CS_SYSTEM&gt;STRID_CS_DISPLAY&gt;STRID_CS_THEME"/>
```

Corresponding C++ interfaces:

```cpp
void SetItems(const std::vector<DString>& paths);       // literal paths, replaces all data and clears the selection
void SetItemIds(const std::vector<DString>& pathIds);   // every segment is a language ID
void AddPath(const DString& path);                      // every segment is a language ID in items_id mode
void ClearItems();
size_t GetDepth() const;                                // number of columns
size_t GetItemCount(size_t level) const;                // visible item count of that column
bool GetItemText(size_t level, size_t index, DString& text) const;
const std::vector<int32_t>& GetSelection() const;       // index per level, -1 = unselected
bool SetSelection(const std::vector<size_t>& indexes, bool bTriggerEvent = true);
bool SetSelectionByText(const DString& strText, bool bTriggerEvent = true);  // matches with value_separator
void ClearSelection(bool bTriggerEvent = true);
DString GetSelectionText() const;                       // joined with value_separator
DString GetSelectionPath() const;                       // joined with path_separator
void SetDisabledPaths(const std::vector<DString>& paths);  bool IsItemDisabled(size_t level, size_t index) const;
void SetPathSeparator(const DString& strSeparator);     void SetValueSeparator(const DString& strSeparator);
void SetColumnWidth(int32_t nWidth);                    void SetRowHeight(int32_t nHeight);
void SetTextPadding(int32_t nPadding);                  void SetFont(const DString& strFontId);
//Colors: SetItemColor / SetSelectedColor / SetDisabledColor / SetDividerColor / SetChevronColor / SetScrollbarColor
//Backgrounds: SetHoverBgColor / SetSelectedBgColor (leave empty to disable)
void AttachSelectionChanged(const EventCallback& callback, EventCallbackID callbackID = 0);
//Dropdown form
void SetDropdown(bool bDropdown);                       bool IsDropdown() const;
void SetPlaceholder(const DString& strText);            void SetPlaceholderId(const DString& strTextId);
void SetExpandOnHover(bool bExpand);                    void SetAllowClear(bool bAllow);
void SetPopupWidth(int32_t nWidth);                     void SetPopupMaxRows(int32_t nRows);
void SetPopupClass(const DString& strClass);
DString GetDisplayText() const;                         // current trigger text
void AttachDisplayText(const DisplayTextEvent& callback); // empty string falls back to the default text
DString GetSelectionText() const;                       // default text (joined with value_separator)
//Trigger box style: SetTextColor / SetPlaceholderColor / SetDisabledTextColor / SetBgColor
//                   SetBorderColor / SetHoverBorderColor / SetClearColor / SetClearHoverColor
//                   SetBorderRound / SetBorderSize
```

Selection change event: `AttachSelectionChanged` fires once when the selection actually changes. The event type is `kEventValueChanged`, `wParam` is 4 (cascading-select mode marker), and the new selection is carried in `EventArgs::pEventData` (pointing to `CascadingSelectValue` with `indexes` / `text` / `path`; valid only during the callback dispatch, do not store the pointer). `SetSelection(..., false)` / `ClearSelection(false)` do not fire the event.

Behavior notes:
- The number of columns equals the maximum data depth; items of column `i` are determined by selections at levels `0..i-1`, and the column stays empty until its prefix is fully selected.
- Path lists merge common prefixes in first-appearance order; selection only affects display and never reorders the data.
- After clicking a row, the selection is truncated to that level (deeper old selections reset immediately), the child columns switch content in the same frame, and one event is fired afterwards (no event when the value is unchanged).
- Disabled wins over every other state: when `disabled_paths` matches a node, that node and its whole subtree are grayed out and unclickable; if a disabled node was selected before, the selection is truncated to its parent and one event is fired.
- When a column overflows, the mouse wheel over that column scrolls it (3 rows per notch) and a proportional scrollbar is drawn on the right edge.
- Text is truncated with `TEXT_END_ELLIPSIS`; nodes with children draw a vector arrow on the right, independent of font glyphs.
- Language switching only rebuilds the display texts; the tree shape and selection indexes stay unchanged. `items` (literal paths) does not participate in localization refresh.
- In the dropdown form, clicking the trigger box opens the flyout; clicking it again, or selecting a complete path, closes it. Column content, disabled paths, expand-on-hover and wheel scrolling all reuse the inline form logic.
- The clear button is shown only when "clearing is allowed + a selection exists + the trigger box is hovered"; clicking it clears the selection and fires one event. With `allow_clear="false"` it is never shown.
- With `expand_on_hover="true"`, hovering a parent expands its child column immediately, but only clicking a leaf commits the selection and closes the flyout.
- The trigger text can be customized with `AttachDisplayText` (e.g. "Selected: East / Shanghai / Pudong"); returning an empty string falls back to the default `value_separator` text. Option texts inside the flyout are unaffected.
- The flyout size is estimated from "columns × column width (or `popup_width`)" and `popup_max_rows`; columns with more rows scroll with the wheel.
- Keyboard navigation is not implemented; the business side can forward arrow keys / Enter to `SetSelection` if needed.
- The default skin defines `cascader_inline` (inline), `cascader` (dropdown) and `cascader_popup` (flyout list) classes in global.xml (colors, font and sizes only, no image resources), adapting automatically to light/dark themes.

## Attributes of TreeGrid (tree grid)

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| column_title |  | string | Column title list, separated by `\|` (each item may be a language ID or literal text) |
| column_width |  | string | Column width list, separated by `\|` (raw pixels, DPI-scaled automatically) |
| column_id |  | string | Column ID list, separated by `\|` (defaults to the column index from 0) |
| column_align |  | string | Column alignment list, separated by `\|`: left / center / right |
| default_column_width | 120 | int | Default column width used when no explicit width is given (raw pixels) |
| tree_column | 0 | int | Index of the tree column that carries the indent and the expand toggle |
| indent | 20 | int | Indent per level (raw pixels, DPI-scaled automatically) |
| header_height | 30 | int | Header height (raw pixels, DPI-scaled automatically) |
| row_height | 28 | int | Data row height (raw pixels, DPI-scaled automatically) |
| show_header | true | bool | Whether to show the header |
| multi_select | false | bool | Whether multiple rows can be selected |
| check_mode | false | bool | Whether to show a checkbox at the start of each row |
| check_cascade | true | bool | Whether parent/child checkboxes cascade (when off, only the node itself changes) |
| expand_image_class | tree_grid_expand | string | Skin Class referenced by the expand / collapse toggle (two-state images) |
| check_image_class | tree_grid_check | string | Skin Class referenced by the row checkbox (tri-state images) |
| header_cell_class | tree_grid_header_cell | string | Skin Class referenced by the header title cell |
| cell_class | tree_grid_cell | string | Skin Class referenced by the data cell |
| row_class | tree_grid_row | string | Skin Class referenced by the data row |

TreeGrid inherits all layout attributes of `VBox`; the header is fixed and does not scroll, while the list body has its own vertical scrollbar.

The tree grid presents "expandable / collapsible hierarchical rows + a multi-column table" in a single control, for file trees, reports, org charts, and similar scenarios:

- Internally it consists of a "fixed non-scrolling header + a list body with its own scrollbar"; the header and data rows share the same column-width array, so they align column by column by construction, and the last column reserves the scrollbar width on the right to avoid overlap;
- Expand / collapse is implemented by toggling the visibility of descendant rows (hidden rows take no space), so there is no need to rebuild rows;
- Indentation is implemented via an "indent placeholder nested inside the tree-column cell" rather than padding on the whole row, so other columns never shift with the level;
- Column titles support language IDs: resolved via the language manager first, otherwise the literal text is shown.

XML example:
```xml
<TreeGrid class="tree_grid" name="tree_grid_demo" width="stretch" height="230"
          column_title="Name|Size|Type" column_width="260|120|140" column_align="left|right|left"
          tree_column="0" indent="18" header_height="30" row_height="26"
          multi_select="true" check_mode="true" check_cascade="true"/>
```

Corresponding C++ interface:
```cpp
// Column management
void AddColumn(const TreeGridColumn& column);            // appends a column (rebuilds the header and refreshes all rows)
size_t GetColumnCount() const;
bool GetColumn(size_t nColumnIndex, TreeGridColumn& column) const;
bool SetColumnWidthById(size_t nColumnId, int32_t nWidth);
int32_t GetColumnWidthById(size_t nColumnId) const;
bool SetColumnTitleById(size_t nColumnId, const DString& title);
void ClearColumns();

// Nodes and data
TreeGridNode* GetRootNode() const;                       // virtual root (invisible)
TreeGridNode* AddNode(TreeGridNode* pParent);            // creates and returns a node under the parent
bool RemoveNode(TreeGridNode* pNode);
void RemoveAllNodes();
bool SetCellText(TreeGridNode* pNode, size_t nColumnId, const DString& text);
DString GetCellText(TreeGridNode* pNode, size_t nColumnId) const;
bool SetNodeRowHeight(TreeGridNode* pNode, int32_t nHeight);  // 0 = use the global row_height

// Expand / collapse
bool SetNodeExpand(TreeGridNode* pNode, bool bExpand, bool bTriggerEvent = false);
bool IsNodeExpand(TreeGridNode* pNode) const;
bool ExpandNode(TreeGridNode* pNode);                    // expands ancestors + the node itself
bool EnsureNodeVisible(TreeGridNode* pNode);             // expands ancestors and scrolls into view

// Selection
void SetMultiSelect(bool bMultiSelect);   bool IsMultiSelect() const;
size_t GetSelectNodeCount() const;        TreeGridNode* GetSelectNodeAt(size_t nIndex) const;
std::vector<TreeGridNode*> GetSelectNodes() const;
bool IsNodeSelected(TreeGridNode* pNode) const;
bool SelectNode(TreeGridNode* pNode, bool bSelect = true, bool bTriggerEvent = true);
void SelectAllNodes(bool bSelect = true); void ClearSelectNodes();

// Checkbox (cascading tri-state)
bool IsCheckMode() const;      void SetCheckMode(bool bCheckMode);
bool IsCheckCascade() const;   void SetCheckCascade(bool bCascade);
bool IsNodeChecked(TreeGridNode* pNode) const;
bool SetNodeChecked(TreeGridNode* pNode, bool bChecked, bool bTriggerEvent = true);
TreeGridCheck GetNodeCheckState(TreeGridNode* pNode) const;  // UnCheck / CheckedAll / CheckedPartly
void SetAllNodesChecked(bool bChecked);
std::vector<TreeGridNode*> GetCheckedNodes() const;
```

Common `TreeGridNode` (data node, does not inherit `Control`) interfaces:
```cpp
TreeGridNode* AddChildNode(TreeGridNode* pNode);   bool RemoveChildNode(TreeGridNode* pNode);
void RemoveAllChildNodes();
size_t GetChildNodeCount() const;                  TreeGridNode* GetChildNode(size_t iIndex) const;
size_t GetChildNodeIndex(TreeGridNode* pNode) const;
size_t GetDescendantNodeCount() const;             bool IsChildOf(TreeGridNode* pNode) const;
TreeGridNode* GetParentNode() const;               size_t GetDepth() const;
bool IsExpand() const;   bool SetExpand(bool bExpand);
bool IsChecked() const;  bool SetChecked(bool bChecked);   TreeGridCheck GetCheckState() const;
bool IsSelected() const; bool SetSelected(bool bSelected);
bool SetCellText(size_t nColumnId, const DString& text);   DString GetCellText(size_t nColumnId) const;
void SetUserData(void* pData);                     void* GetUserData() const;
```

Interaction and events:

- Click the expand toggle → toggles expansion and fires `kEventExpand` / `kEventCollapse`;
- Click the row checkbox → cascading check (does not change row selection); when `check_cascade` is on, descendants cascade down and ancestors are updated up the chain;
- Click a row → selects that row and fires `kEventClick`;
- Keyboard `Left` / `Right` → collapses / expands the currently selected node (up/down keep the native `ListBox` navigation).

```cpp
void AttachNodeExpanded(const EventCallback& callback, EventCallbackID callbackID = 0);  // kEventExpand
void AttachNodeCollapsed(const EventCallback& callback, EventCallbackID callbackID = 0); // kEventCollapse
void AttachNodeClick(const EventCallback& callback, EventCallbackID callbackID = 0);     // kEventClick
void AttachNodeSelect(const EventCallback& callback, EventCallbackID callbackID = 0);   // kEventSelect
void AttachNodeUnSelect(const EventCallback& callback, EventCallbackID callbackID = 0); // kEventUnSelect
void AttachSelectChanged(const EventCallback& callback, EventCallbackID callbackID = 0); // kEventSelChanged
void AttachCheckChanged(const EventCallback& callback, EventCallbackID callbackID = 0); // kEventTreeGridCheckChanged
```

For the first 6 events above, `EventArgs::pEventData` is a `TreeGridNode*` (the data node on which the event occurred); the check-change event carries a `TreeGridCheckValue` (with `pNode` and `bChecked`; valid only during the callback dispatch, do not store the pointer):

```cpp
pTreeGrid->AttachCheckChanged([](const ui::EventArgs& msg) {
    if (msg.pEventData != nullptr) {
        auto* pValue = static_cast<const ui::TreeGridCheckValue*>(msg.pEventData);
        // read pValue->pNode / pValue->bChecked
    }
    return true;
});
```

The default skin's `tree_grid` class and its sub-classes (`tree_grid_header_cell` / `tree_grid_cell` / `tree_grid_row` / `tree_grid_expand` / `tree_grid_check`) all use semantic colors; the expand arrow and the tri-state checkbox reuse the existing SVGs under `${PATH_TREE}` / `${PATH_CHECKBOX}`.

## Attributes of CircleProgress
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| circular | true | bool | Feature switch: whether it is a ring-shaped progress bar |
| circle_width | 1 | int | Width of the ring-shaped progress bar, e.g. "10" |
| indicator |  | string | Set the moving icon for progress indication |
| clockwise | true | bool |Set the increment direction |
| bgcolor |  | string | Set the progress bar background color |
| fgcolor |  | string | Set the progress bar foreground color |
| gradient_color |  | string | Set the progress bar foreground gradient color; used together with fgcolor; if not set, there is no gradient effect |
| indeterminate | false | bool | Whether it is an indeterminate progress (ignores value, a segment of arc keeps rotating) |
| start_angle | 270 | float | Start angle of the arc (degrees), 0 is the 12 o'clock direction and increases clockwise; 360 is normalized to 0 |
| span_angle | 360 | float | Total sweep span of the arc (degrees), range (0, 360]; less than 360 means a gap ring / gauge |
| indeterminate_arc | 90 | float | Arc length of the rotating segment in indeterminate mode (degrees) |
| indeterminate_speed | 6 | float | Rotation step per refresh in indeterminate mode (degrees) |
| indeterminate_interval | 16 | int | Refresh interval in indeterminate mode (milliseconds), about 60 FPS by default |
| center_ratio | 100 | float | Size of the center content area as a percentage of the control (0~100), e.g. "70" means 70% of the control |
| center_padding | 0,0,0,0 | rect | Inner padding of the center content area, e.g. "4,4,4,4" (DPI-scaled in XML) |

The CircleProgress control inherits the `Progress` attributes. For more available attributes, please refer to the `Progress` attributes.

### Gauge and gap ring (start_angle / span_angle)

The ring used to always start at 270° and sweep the full 360°, which cannot express a "half-round gauge" or a "ring with a gap". Now both the start angle and the span are configurable:

```xml
<!-- 180° half-round speedometer: 0~240 km/h -->
<CircleProgress name="gauge_half" circular="true" width="170" height="110" valign="bottom"
                circle_width="10" start_angle="270" span_angle="180"
                min="0" max="240" value="120" show_percent="true"/>

<!-- 270° gap ring: 90° gap, for scoring / completion -->
<CircleProgress name="gauge_gap" circular="true" width="140" height="140"
                circle_width="12" start_angle="135" span_angle="270"
                gradient_color="color_accent" min="0" max="100" value="65"/>
```

Behavior notes:
- The **foreground arc** sweeps `(value-min)/(max-min) * span_angle`, while the **background arc** always paints the full `span_angle`, so the gap area stays in the track color
- **The center is auto-centered on the arc's bounding box**: for non-full circles it does not simply use the control center. It samples the start/end angles plus the 0/90/180/270 quadrant extremes passed along the way, computes the bounding box, and places the center at that box's center. This keeps the upper half of a 180° gauge fully inside the control instead of clipping it
- The radius takes the maximum radius required in each direction, so the arc neither overflows nor shrinks excessively
- `start_angle`/`span_angle` apply to the background arc, the foreground arc and the indicator at the same time; the indicator follows the progress end
- `clockwise="false"` reverses the sweep direction (start angle and span unchanged)
- C++ interfaces: `SetStartAngle/GetStartAngle`, `SetSpanAngle/GetSpanAngle`

### Custom center content (draw callback)

The ring center could only hold text (inherited from Label). Gauge scenarios often need a needle, an icon, or a composed number in the center, which can be done with `SetCenterCallback`:

```cpp
pGauge->SetCenterCallback([pGauge](ui::IRender* pRender, const ui::UiRect& rcCenter, double fValue) {
    if (pRender == nullptr || rcCenter.IsEmpty()) {
        return true;
    }
    const int nWidth = rcCenter.right - rcCenter.left;
    const int nHeight = rcCenter.bottom - rcCenter.top;
    const float fCx = rcCenter.left + nWidth / 2.0f;
    const float fCy = rcCenter.top + nHeight / 2.0f;
    const float fLen = (nWidth < nHeight ? nWidth : nHeight) * 0.42f;
    // start 135°, span 270°, clockwise; derive the needle angle from fValue
    const float fRad = (135.0f + 270.0f * (float)(fValue / 100.0)) * 3.14159265f / 180.0f;
    const ui::UiPointF ptEnd(fCx + fLen * std::cos(fRad), fCy + fLen * std::sin(fRad));
    pRender->DrawLine({fCx, fCy}, ptEnd, pGauge->GetUiColor(_T("bg_progress")), 2.0f);
    pRender->FillCircle({fCx, fCy}, 3.0f, pGauge->GetUiColor(_T("text_default")));
    return true;
    });
```

- Callback signature: `bool(IRender* pRender, const UiRect& rcCenter, double fValue)`; return `true` when drawing is done
- `rcCenter` is a rectangle in **control-relative coordinates**, determined by `center_ratio` (shrink by ratio) and `center_padding` (inner padding); it can be passed directly to `IRender`
- `fValue` is the display value clamped to `[min, max]` with `reverse` already applied
- **Behavior is unchanged when no callback is set**: the center text is still painted by the base `text`/`text_padding`/`show_percent` flow, so text and custom content never stack up
- To place real child controls (buttons, images, etc.) in the center, overlay a centered child control instead; this callback only handles self-drawn content
- C++ interfaces: `SetCenterCallback`, `GetCenterRect()`, `SetCenterRatio/GetCenterRatio`, `SetCenterPadding/GetCenterPadding`

### Indeterminate tuning

Indeterminate mode used to be fixed at a 90° arc and 6°/16ms rotation. All three are now configurable:

```xml
<CircleProgress name="loading" circular="true" indeterminate="true" width="140" height="140"
                start_angle="135" span_angle="270"
                indeterminate_arc="240" indeterminate_speed="3" indeterminate_interval="24"/>
```

| Attribute | Default | Effect |
| :--- | :--- | :--- |
| `indeterminate_arc` | 90 | Arc length of the rotating segment. When it is smaller than `span_angle`, a visible trailing gap appears |
| `indeterminate_speed` | 6 | Degrees advanced per refresh. Smaller means slower |
| `indeterminate_interval` | 16 | Refresh interval in milliseconds. The default 16ms is about 60 FPS; 24~33ms gives a more "stepped" mechanical feel |

Changing any of them at runtime restarts the timer automatically, so there is **no need to re-set `indeterminate`**. `span_angle` also applies to the rotating arc.
C++ interfaces: `SetIndeterminateArc/GetIndeterminateArc`, `SetIndeterminateSpeed/GetIndeterminateSpeed`, `SetIndeterminateInterval/GetIndeterminateInterval`.

## Attributes of RichEdit/RichEdit2
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| vscrollbar | false | bool | Whether to use a vertical scrollbar, e.g. "true"|
| hscrollbar | false | bool | Whether to use a horizontal scrollbar, e.g. "true"|
| auto_vscroll | false | bool | Whether to scroll vertically with input, e.g. "true" (native RichEdit only; not supported by RichEdit2)|
| auto_hscroll | false | bool | Whether to scroll horizontally with input, e.g. "true" (native RichEdit only; not supported by RichEdit2)|
| want_tab | false | bool | Whether to accept the TAB key message, e.g. "true" |
| want_return | false | bool | Whether to accept the Enter key message, e.g. "true" |
| want_ctrl_return | false | bool | Whether to accept the Ctrl+Return key message, e.g. "true"|
| rich_text | false | bool | Whether to use rich format, e.g. "true" (native RichEdit only; ignored by RichEdit2, which always draws plain text)|
| single_line | true | bool | Whether to use a single line, e.g. "true"|
| multi_line | false | bool | Whether to use multiple lines; this attribute is mutually exclusive with single_line, e.g. "true"|
| readonly | false | bool | Whether read-only, e.g. "false" |
| password | false | bool | Whether in password mode, e.g. "true"|
| show_password | false | bool | Whether to display the password character, e.g. "true"|
| password_char || string | Set the password character; default is "*", changeable via this attribute (masking is counted in UTF-16 code units: one emoji or other supplementary-plane character is displayed as 2 mask characters) |
| flash_password_char | false | bool | Briefly reveals the actual character after input (only the last character, about 1.5 seconds), then restores the password character; only valid in password mode|
| number_only | false | bool | Whether only signed integers are allowed (minus sign + digits); a decimal point and a plus sign are not supported. Use SpinBox (`decimals`/`step` etc.) for decimal or formatted numbers |
| max_number | INT64_MAX | int64 | Maximum allowed number (only valid when number_only is true) |
| min_number | INT64_MIN | int64 | Minimum allowed number (only valid when number_only is true) |
| text_align | "left,top" | string | Horizontal and vertical alignment of the text, optional values: left, right, hcenter, top, vcenter, bottom, separated by commas, e.g. "hcenter,vcenter"; values are case-sensitive (must be lowercase) and hjustify / vjustify are not supported |
| text_padding |  | rect | Text padding, e.g. "2,2,2,2" |
| text |  | string | Display text |
| text_id |  | string | Multilingual function ID of the displayed text |
| font | | string | Font ID |
| normal_text_color |  | string | Normal state text color; if not specified, the default color is used, e.g. "blue" |
| disabled_text_color |  | string | Disabled state text color; if not specified, the default color is used, e.g. "blue" |
| caret_color |  | string | Color of the caret |
| prompt_mode | false | bool | Whether to display prompt text, e.g. "true"|
| prompt_text |  | string | Prompt text inside the text box; displayed when the text box's text is empty |
| prompt_text_id |  | string | Multilingual function ID, e.g. "TEXT_OUT" |
| prompt_color |  | string | Color of the prompt text inside the text box |
| focused_image |  | string | Image in focused state |
| auto_detect_url | false | bool | Whether to automatically detect URLs; if it is a URL, display it as a hyperlink (native RichEdit only; not supported by RichEdit2)|
| limit_text | | int | Limit the maximum number of characters (counted in UTF-16 code units: one emoji or other supplementary-plane character counts as 2); RichEdit2 fires `kEventTextLimit` (no parameters, bind with `AttachTextLimit`) when this modification is discarded because the limit would be exceeded |
| limit_chars | | string | Restrict which characters are allowed to be entered, e.g. "abc" means only a, b, c characters are allowed, other characters are not allowed; matching is per UTF-16 code unit (an emoji or other supplementary-plane character consists of 2 code units and cannot be configured as a single allowed character) |
| allow_beep | false | bool | Whether to allow the Beep sound (native RichEdit only; not supported by RichEdit2)|
| word_wrap | false| bool | Whether to automatically wrap lines |
| no_caret_readonly |false| bool | Read-only mode, do not display the caret |
| save_selection |false| bool | If true, the boundaries of the selection are saved when the control is inactive (native RichEdit only; not supported by RichEdit2)|
| hide_selection | true | bool | Whether to hide the selection highlight when the control is inactive (not focused); default true; when false, the selection stays visible while inactive. The current-row background is controlled separately by current_row_bkcolor / inactive_current_row_bkcolor |
| zoom | | size | Set the zoom ratio: wParam: numerator of the zoom ratio, lParam: denominator of the zoom ratio. "wParam,lParam" means zooming displayed according to numerator/denominator of the zoom ratio; value range: 1/64 < (wParam / lParam) < 64. Example: "0,0" means disable the zoom function, "2,1" means enlarge to 200%, "1,2" means shrink to 50% |
| wheel_zoom | | bool | Whether to allow Ctrl + wheel to adjust the zoom ratio |
| default_context_menu | false | bool | Whether to use the default right-click menu |
| spin_class | | string | Set the Class name of the Spin function; if not empty, the Spin button is displayed; for detailed usage, please refer to the example program|
| clear_btn_class | | string | Set the Class name of the clear button function; if not empty, the clear button is displayed; for detailed usage, please refer to the example program |
| show_password_btn_class | | string |Set the Class name of the show-password button function; if not empty, the show-password button is displayed; for detailed usage, please refer to the example program |
| selection_bkcolor | "CornflowerBlue" | string |Background color of the selected text (focused state); if empty, it is not displayed|
| inactive_selection_bkcolor | "" | string | Background color of the selected text (unfocused state); if empty, it is derived from the focused-state color with reduced opacity (avoids low contrast on dark themes) |
| current_row_bkcolor | "" | string | Background color of the current row (focused state); if empty, the current row's background color is not displayed in the focused state|
| inactive_current_row_bkcolor | "" | string |Background color of the current row (unfocused state); if empty, the current row's background color is not displayed in the unfocused state  |
| select_all_on_focused |false| bool | Whether to select all when gaining focus |
| focused_bottom_border_size |0| int | Size of the bottom border in the focused state |
| focused_bottom_border_color || string | Color of the bottom border in the focused state |
| enable_drag_drop |false| bool   | Whether to allow drag-and-drop operations|
| enable_drop_file |false| bool   | Whether to allow drag-and-drop file operations|
| enable_drag_out  |true | bool   | Whether to allow text drag-out function (as a drag source); only supported on the Windows platform, not on other platforms; this option is only supported in RichEdit2|
| drop_file_types  |     | string | List of supported file extensions for drag-and-drop file operations, e.g. ".txt;.csv" means only txt and csv files are supported; if empty, all files are supported|
| row_spacing_mul  | 1.0 | float  | Line spacing multiple, e.g. 1.5 means 1.5x line spacing<br>Windows platform: native RichEdit only supports it when rich_text="true" (RichEdit2 always supports it);<br>When using SDL, it is always valid, i.e. on other platforms the line spacing attributes are all valid|
| row_spacing_add  |0    | float  | Line spacing additional amount: a fixed additional pixel value (default is usually 0), used to add a fixed offset (pixels) on top of proportional adjustment; only supported by RichEdit2 (ignored by native RichEdit)|

The RichEdit control inherits the `ScrollBox` attributes. For more available attributes, please refer to the `ScrollBox` attributes.    
Functional description of the RichEdit2 class:    
(1) On the Windows platform, the RichEdit class is implemented using the Windows system's own ITextServices interface, while RichEdit2 is implemented by this project itself; the two have different implementation methods but basically the same functionality.    
(2) On non-Windows platforms, RichEdit is an alias of RichEdit2, and the two are identical.    
(3) RichEdit2 is a self-drawn control and does not implement accessibility interfaces: the caret position, selection range, and link regions are not exposed to screen readers through IAccessible / UI Automation. The framework currently has no accessibility infrastructure; to support accessibility, handle WM_GETOBJECT at the window level and implement a read-only IAccessible text role (this is a known limitation for now).    

Pasting in single-line mode: RichEdit2 replaces `\r\n`, `\r`, and `\n` in the clipboard text with a single space (no line break is inserted), consistent with a system single-line edit control; native RichEdit is handled by the system edit control, and line breaks are not inserted into the text.

### RichEdit vs RichEdit2 differences

| Item | Native RichEdit (Windows, ITextServices) | RichEdit2 (self-drawn) |
| :--- | :--- | :--- |
| Paste filtering | Handled by the system edit control; line breaks are not inserted in single-line mode | In password mode, carriage returns, line breaks and TAB are stripped on paste; in single-line mode `\r\n`/`\r`/`\n` are replaced with one space |
| Numeric clamping | Clamped to `min_number`/`max_number` after text changes | Clamped to `min_number`/`max_number` after text changes (also applies to paste) |
| Undo granularity | Uses the system undo stack; consecutive input is grouped by system rules | Consecutive typing/deleting is merged into one undo record, split when the position or operation type changes |
| Line spacing | `row_spacing_mul` only valid when `rich_text="true"`; `row_spacing_add` ignored | Both `row_spacing_mul` and `row_spacing_add` always valid |
| Alignment | `text_align` supports left/hcenter/right and top/vcenter/bottom; values are case-sensitive; justification not supported | Same as the left column |
| IME | Composition text and candidate window handled by the system RichEdit | Composition text drawn inline (underlined); candidate window position computed by the control |
| Focused underline | Not drawn in read-only state | Also drawn in read-only state, inset by the border corner radius |
| Password scrolling | Scrolling handled by the system edit control | Masked text goes through formatted drawing, supporting horizontal scrolling and clipping; `flash_password_char` briefly reveals only the last character |
| Text overflow | No ellipsis is drawn by default (`EM_SETELLIPSISMODE` defaults to `ELLIPSIS_NONE`; it must be enabled explicitly and is only shown when the control is inactive); content beyond the display area is clipped | Same as native: no ellipsis is drawn, overflow is clipped, and hidden content can be viewed via horizontal scrolling |
| Native-only attributes | `auto_vscroll`, `auto_hscroll`, `save_selection`, `allow_beep`, `rich_text`, `auto_detect_url` | The above attributes are ignored (no rich text, URL detection, auto scrolling, or system beep) |
| Text limit event | No dedicated event (the system edit control truncates silently) | Fires `kEventTextLimit` (no parameters) when this modification is discarded because `limit_text` would be exceeded |
| Accessibility | Exposes an IAccessible text interface | Not exposed (known limitation) |

## Attributes of SpinBox
SpinBox is a numeric input control derived from RichEdit. It enables `number_only` mode by default and provides numeric input plus spin buttons and up/down arrow key adjustment.    
When `decimals` is greater than 0, or a prefix/suffix/group separator is set, the control switches to formatted input mode: digits, sign, decimal point, group separator, and characters used by the prefix/suffix are accepted; on focus loss the text is regenerated in the current format, and unparsable input falls back to the last valid value.    
In addition to RichEdit's common attributes (`spin_class`, `limit_text`, etc.), it adds the following attributes:    

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| decimals | 0 | int(0~10) | Number of decimal places; 0 keeps the plain integer SpinBox behavior |
| step | 1 | double | Step value (must be > 0); the amount added/subtracted by each spin button click or up/down arrow key press |
| value | 0 | double | Initial value (clamped to the min/max range and rounded to `decimals`) |
| min_number / max_number | unlimited | double | Value range |
| prefix | "" | string | Display prefix (e.g. `"$ "`) |
| suffix | "" | string | Display suffix (e.g. `" kg"`) |
| group_separator | "" | string | Thousands separator (e.g. `","`); empty means no grouping |

Corresponding C++ interfaces: `SetStep/GetStep/GetStepDouble`, `SetValue/GetValue/GetValueDouble`, `SetRange(min, max)`, `SetMinValue/GetMinValue`, `SetMaxValue/GetMaxValue`, `SetDecimals/GetDecimals`, `SetPrefix/GetPrefix`, `SetSuffix/GetSuffix`, `SetGroupSeparator/GetGroupSeparator`.    
The `kEventTextChanged` event is fired when the value changes (same as RichEdit).    
Example (see the rich_edit example program):    

```xml
<SpinBox class="rich_edit_simple rich_edit_simple_border rich_edit_spin" min_number="0" max_number="100" step="5" value="50"/>
<!-- Decimal + grouping + prefix/suffix: displays "$ 1,234.50 kg" -->
<SpinBox class="rich_edit_simple rich_edit_simple_border rich_edit_spin" min_number="-10000" max_number="10000"
         step="0.25" decimals="2" value="1234.5" group_separator=","
         prefix="$ " suffix=" kg"/>
```

The `spin_class` styles (rich_edit_spin_box / rich_edit_spin_btn_up / rich_edit_spin_btn_down) are defined in the `rich_edit_spin` class of global.xml.    
Note: the spin buttons are only shown when the `spin_class` attribute is set; otherwise only the up/down arrow keys can adjust the value. If `limit_chars` is set explicitly, the control no longer generates its own input character set.    

## Attributes of SearchBox
SearchBox is a composite search input control derived from HBox. It combines a search icon on the left, a text edit box (RichEdit), and a clear button on the right, intended for keyword input and search scenarios. Header file: `duilib/Control/SearchBox.h`.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| text | "" | string | Initial text of the search box |
| text_id | "" | string | Multi-language string ID of the initial search box text (when set together with `text`, the last-set attribute takes effect) |
| prompt_text | "" | string | Placeholder text shown when the edit box is empty |
| prompt_text_id | "" | string | Multi-language string ID of the placeholder text |
| prompt_color | "" | string | Color of the placeholder text (semantic color name) |
| debounce_interval | 0 | int(ms) | Debounce interval (milliseconds): when search text changes continuously, `kEventTextChanged` is fired only after typing pauses for this interval; 0 = fire immediately on every change (default, backward compatible), used to avoid triggering a search request on every keystroke |
| suggestions | "" | string | Suggestion data source, multiple items separated by ";". (Search history is recorded automatically by the control when a search is committed, and need not be configured here) |
| max_visible | 8 | int | Maximum number of visible candidate rows in the dropdown (a scrollbar appears beyond this) |
| history_enabled | true | bool | Whether to record and display search history (history is also shown as candidates) |
| max_history | 10 | int | Maximum number of retained search history entries (oldest dropped beyond this, most-recently-used promoted to top) |
| filter_enabled | true | bool | Whether to filter candidates by the typed text: when true (default), candidates are filtered by `match_mode`/`ignore_case` only after the input reaches `min_chars`; when false the full list is always shown (no filtering), suitable when there are few candidates or a full overview is wanted |
| min_chars | 1 | int | Minimum input length to trigger filtering in filter mode; when empty or shorter, the full list is shown (focus state) |
| match_mode | prefix | string | Filter matching mode: `prefix` matches candidates starting with the input; `contains` matches candidates containing the input anywhere |
| ignore_case | true | bool | Whether to ignore case while filtering |

Corresponding C++ interfaces: `SetSearchText/GetSearchText`, `GetEditControl()` (returns the inner RichEdit control), `SetDebounceInterval/GetDebounceInterval` (debounce interval in milliseconds).
Suggestion (suggestion + history) related interfaces: `SetCandidates/GetCandidates/AddCandidate/ClearCandidates` (suggestion data source), `SetMaxVisible/GetMaxVisible`, `SetHistoryEnabled/IsHistoryEnabled`, `SetMaxHistory/GetMaxHistory`, `GetHistory/ClearHistory/AddSearchHistory` (search history), `SetFilterEnabled/IsFilterEnabled`, `SetMinChars/GetMinChars`, `SetMatchMode/GetMatchMode`, `SetIgnoreCase/IsIgnoreCase` (filter parameters).
The `kEventTextChanged` event is fired when the text changes (use `debounce_interval` to set a debounce interval so it fires only after typing pauses, avoiding a search on every keystroke); **Enter semantics**: if the user has not navigated candidates with the Up/Down arrow keys (i.e. no candidate is highlighted), Enter commits the "current text in the edit box" and fires `kEventReturn` (can be used to start a search); if the user has navigated and highlighted a candidate with the arrow keys, Enter chooses that candidate (writing it back to the edit box) and fires `kEventAutoCompleteSelect`, with its WPARAM being the candidate's index in the current candidate list and `GetSearchText()` already filled with the chosen candidate text.
The dropdown suggestion flyout reuses `AutoComplete`'s skin classes `auto_complete_flyout`/`auto_complete_list`/`auto_complete_item` (defined in global.xml), popping up below the search box following its width, without stealing focus.

Dropdown flyout display rules (clear and consistent):
- **Evaluate on focus**: when the edit box gains focus it is evaluated immediately; the flyout opens if there is content to show, otherwise it does not pop up.
- **Refresh on typing**: the flyout refreshes on every text change; it closes when there is no content to show.
- **Filter switch `filter_enabled` (default true)**: when enabled, candidates are filtered by `match_mode`/`ignore_case` only after the input reaches `min_chars`; when the input is empty or shorter than `min_chars`, the full list is shown (history first, most-recently-used on top). When disabled, the full merged/deduplicated list (history + suggestions) is always shown without filtering, suitable when there are few candidates.
- **No focus stealing**: the flyout does not take focus, and edit-box blur is not a close condition; the flyout closes automatically when a mouse button is pressed outside the flyout and the search box.
- **Focus returned after select**: when a candidate is clicked with the mouse, the framework first moves the native keyboard focus to the flyout window; before the flyout closes, the focus is returned to the search box's window, so keyboard input continues to work right after selection (the same applies when dismissing the flyout with Esc, which also does not re-pop it).
- **No reopen after select**: choosing a candidate writes the text back and will not re-pop the flyout due to the regained focus (avoids flicker right after selection).
- **No mis-selection on Enter**: pressing Enter without navigating candidates commits the typed text, so the list's default-highlighted first item is never mistaken for the search term.
- Re-submitting the same search term does not create duplicate entries in the list (deduplication).
The clear button reuses RichEdit's built-in `clear_btn_class` mechanism: it is shown when the edit box is focused and has text, clears the text when clicked, and is automatically hidden after losing focus.
Example (see the rich_edit example program):

```xml
<SearchBox class="search_box" prompt_text="Type to search"/>
```

The default skin defines four classes in global.xml: `search_box` (outer frame), `search_box_icon` (magnifier icon), `search_box_edit` (inner edit box), and `search_box_clear_btn` (clear button).

## Attributes of TagInput
TagInput is a composite tag input control derived from Box. Using a horizontal flow layout, it combines a set of tags (HBox + text Label + close button) and a text edit box (RichEdit). Type text and press Enter to create a tag; click the X button on a tag or press Backspace in the empty edit box to remove a tag. When tags fill a row the control wraps automatically and grows in height. It is commonly used for recipients, tag picking, and keyword entry. Header file: `duilib/Control/TagInput.h`.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| prompt_text | "" | string | Placeholder text shown when the edit box is empty |
| prompt_text_id | "" | string | Multi-language string ID of the placeholder text |
| prompt_color | "" | string | Color of the placeholder text (semantic color name) |
| allow_duplicate | false | bool | Whether duplicate tags are allowed (when false, tags with duplicated text are not added) |
| max_count | 0 | int | Maximum number of tags; 0 means unlimited |
| delimiter | "" | string | Delimiter that commits a tag while typing (e.g. `,`); empty means tags are only created with Enter |
| tags | "" | string | Initial tag texts, multiple tags separated by semicolons `;` |

Corresponding C++ interfaces: `AddTag` (adds a tag; returns false when text is empty, duplicated, or the limit is reached), `RemoveTagAt`, `RemoveAllTags`, `GetTagCount`, `GetTagText`, `SetAllowDuplicate/IsAllowDuplicate`, `SetMaxCount/GetMaxCount`, `GetEditControl` (returns the inner RichEdit), `SetFocus` (sets focus to the inner edit box).

Events:
- `kEventTagAdded`: fired after a tag is added, WPARAM is the new tag index (starting from 0);
- `kEventTagRemoved`: fired before a tag is removed, WPARAM is the removed tag index; its text is still readable via `GetTagText` inside the callback;
- `kEventTagClick`: fired when the tag body (not the close button) is clicked, WPARAM is the tag index;
- `kEventTextChanged`: forwarded when the inner edit box text changes.

Example (see the controls example program):

```xml
<!-- Commit tags with Enter, with 3 initial tags -->
<TagInput class="tag_input" tags="nim_duilib;C++;desktop-ui" prompt_text="Type and press Enter to add a tag"/>

<!-- Comma or Enter commits tags; up to 5 tags, duplicates allowed -->
<TagInput class="tag_input" delimiter="," max_count="5" allow_duplicate="true" prompt_text="Press Enter or comma to add a tag"/>
```

The default skin defines five classes in global.xml: `tag_input` (outer container), `tag_input_tag` (tag background), `tag_input_tag_text` (tag text), `tag_input_tag_close` (tag close button), and `tag_input_edit` (inner edit box). Tag backgrounds use the semantic colors `bg_tag`/`bg_tag_hover`; on hover/press the close button shows the `bg_tag_close_hover`/`bg_tag_close_pressed` circular background with a white X icon. All adapt to light/dark themes automatically.

## Attributes of AutoComplete
AutoComplete is an auto-complete composite control derived from Box, containing a single-line edit box (RichEdit) that fills the whole control. Once the input reaches `min_chars` characters, a non-focus-stealing suggestion popup (`AutoCompleteFlyout`, built on Flyout) opens below the edit box. The popup is as wide as the edit box, takes no layout space, and resizes its height as the number of candidates changes. The Up/Down keys move the selection, Enter confirms, Esc closes the popup; mouse hover highlights and a click confirms directly. On confirmation the chosen candidate text is filled back into the edit box (this programmatic fill does not re-trigger suggestions). Difference from FilterCombo: AutoComplete is edit-box-centric, filters in real time while typing and the popup follows the edit box, whereas FilterCombo is combo-box-centric with a fixed option list opened by a button. Typical uses include search history and city/address completion. Header file: `duilib/Control/AutoComplete.h`.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| items | "" | string | Initial candidate data source, multiple items separated by semicolons `;` (can also be set via `SetCandidates`) |
| prompt_text | "" | string | Placeholder text shown when the edit box is empty |
| prompt_text_id | "" | string | Multi-language string ID of the placeholder text |
| prompt_color | "" | string | Color of the placeholder text (semantic color name) |
| min_chars | 1 | int | Number of characters required before suggestions appear |
| max_visible | 8 | int | Maximum number of visible candidate rows in the popup; a scrollbar appears when exceeded |
| match_mode | prefix | string | Matching mode: `prefix` (candidate starts with the input) or `contains` (candidate contains the input anywhere) |
| ignore_case | true | bool | Whether matching is case-insensitive |

Corresponding C++ interfaces: `SetCandidates`/`GetCandidates` (set/get the full candidate data source), `AddCandidate` (appends a candidate; duplicates are ignored), `ClearCandidates`, `SetText`/`GetText` (setting text programmatically does not open the popup), `SetMinChars`/`GetMinChars`, `SetMaxVisible`/`GetMaxVisible`, `SetMatchMode`/`GetMatchMode` (parameter is `AutoCompleteMatchMode::kPrefix/kContains`), `SetIgnoreCase`/`IsIgnoreCase`, `GetEditControl` (returns the inner RichEdit), `SetFocus` (sets focus to the inner edit box).

Events:
- `kEventAutoCompleteSelect`: fired after a candidate is chosen (mouse click or Enter), WPARAM is the selected item index within the current candidate list (starting from 0); the inline XML event name is `select`;
- `kEventTextChanged`: forwarded when the inner edit box text changes (not fired for programmatic fill-back).

Example (see the controls example program):

```xml
<!-- Prefix matching over 18 cities; type a prefix such as b / sh -->
<AutoComplete class="auto_complete" name="auto_complete"
              items="Beijing;Berlin;Budapest;Bangkok;Boston;Brisbane;Chicago;London"
              prompt_text="Type a city prefix, e.g. b / sh"/>

<!-- Contains matching, at most 6 rows; the data source can also be provided entirely via SetCandidates -->
<AutoComplete class="auto_complete" name="auto_complete2" width="260" margin="8,2,0,2"
              match_mode="contains" max_visible="6" prompt_text="Type a keyword (contains match)"/>
```

The default skin defines two control classes in global.xml, `auto_complete` (outer container) and `auto_complete_edit` (inner edit box), plus three popup classes: `auto_complete_flyout` (popup card), `auto_complete_list` (candidate list), and `auto_complete_item` (candidate row). Candidate hover/selection backgrounds reuse the list semantic colors `bg_list_item_hovered`/`bg_list_item_selected`, and the popup card uses `bg_window_card`/`border_window`, adapting to light/dark themes automatically.

## Attributes of Switch
Switch is a toggle switch control derived from CheckBox, used for on/off state switching. Header file: `duilib/Control/Switch.h`.
Both the track and the thumb can be self-drawn with semantic colors or skinned with SVG images: when images are configured, the off/on images cross-fade with the animation progress while the thumb image slides along the track; when no images are configured, colors are self-drawn.

In addition to the common attributes of CheckBox, the following new attributes are added:

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| switch_animation_ms | 160 | int | Transition animation duration in milliseconds (0 disables animation) |
| track_off_color | bg_switch_track_off | string | Track color in unselected state (semantic color name, effective without track images) |
| track_on_color | bg_switch_track_on | string | Track color in selected state (semantic color name, effective without track images) |
| thumb_off_color | bg_switch_thumb_off | string | Thumb color in unselected state (semantic color name, effective without thumb images) |
| thumb_on_color | bg_switch_thumb_on | string | Thumb color in selected state (semantic color name, effective without thumb images) |
| track_off_image | | string | Track image in unselected state (image attribute string, paired with track_on_image) |
| track_on_image | | string | Track image in selected state (image attribute string, paired with track_off_image) |
| thumb_off_image | | string | Thumb image in unselected state (square image, paired with thumb_on_image) |
| thumb_on_image | | string | Thumb image in selected state (square image, paired with thumb_off_image) |
| thumb_padding | 0 | int | Distance between the thumb image square box and the track edges (auto DPI scaled). The square box side equals the track height; shadow padding must be drawn inside the image itself |
| switch_text_on | | string | Text drawn inside the track in selected state (Ant Design's checkedChildren) |
| switch_text_off | | string | Text drawn inside the track in unselected state (Ant Design's unCheckedChildren) |
| switch_text_on_color | bg_switch_thumb_on | string | Text color inside the track in selected state (semantic color name) |
| switch_text_off_color | text_default | string | Text color inside the track in unselected state (semantic color name) |
| switch_image_on | | string | Icon drawn inside the track in selected state (image attribute string, can be combined with text) |
| switch_image_off | | string | Icon drawn inside the track in unselected state (image attribute string, can be combined with text) |
| switch_loading | false | bool | Loading state: draws a spinning indicator inside the thumb and blocks user clicks from toggling |
| switch_loading_color | color_accent | string | Loading indicator color (semantic color name) |
| track_disabled_color | bg_switch_track_off | string | Track color in disabled state (semantic color name, effective without track images) |
| thumb_disabled_color | bg_switch_thumb_on | string | Thumb color in disabled state (semantic color name, effective without thumb images) |

Notes:
- Track images are stretched to fill the whole track rectangle; thumb images translate inside a square box as high as the track. Do not set width/height/valign/halign in the image attribute string, otherwise the draw position will be fixed.
- Fixed colors inside images can be replaced with semantic colors via `svg_replace_colors` (multiple replacements separated by semicolons) to adapt to light/dark themes.
- Track and thumb layers are independent: when only thumb images are configured, the track is still self-drawn with colors (this is how the iOS-style skin works).
- In-track text/icons are drawn in the left/right areas not occupied by the thumb and cross-fade with the toggle animation progress; when both an icon and text are configured they are laid out horizontally as "icon + 2px gap + text" and centered as a whole.
- All attribute strings support `${VAR}` variable expansion (e.g. `switch_image_on="file='${PATH_SWITCH}/switch_demo_sun.svg'"`), consistent with Class attributes.
- Icon size is `max(8px, track height / 2)` and scales with the control; in disabled state text switches to `text_disabled` and icon opacity is halved.
- In disabled state the thumb position follows the current selected state directly (no animation interpolation); with track/thumb images configured, the disabled track always draws `track_off_image` while the thumb uses the image matching the selected state.

Corresponding C++ interfaces: `SetAnimationDuration/GetAnimationDuration`, `SetTrackOffColor/GetTrackOffColor`, `SetTrackOnColor/GetTrackOnColor`, `SetThumbOffColor/GetThumbOffColor`, `SetThumbOnColor/GetThumbOnColor`, `SetTrackOffImage/GetTrackOffImage`, `SetTrackOnImage/GetTrackOnImage`, `SetThumbOffImage/GetThumbOffImage`, `SetThumbOnImage/GetThumbOnImage`, `SetThumbPadding/GetThumbPadding`.
In-track text/icons and loading state: `SetTextOn/GetTextOn`, `SetTextOff/GetTextOff`, `SetTextOnColor/GetTextOnColor`, `SetTextOffColor/GetTextOffColor`, `SetImageOn/GetImageOn`, `SetImageOff/GetImageOff`, `SetLoading/IsLoading`, `SetLoadingColor/GetLoadingColor`, `SetTrackDisabledColor/GetTrackDisabledColor`, `SetThumbDisabledColor/GetThumbDisabledColor`.
Loading only blocks user clicks; programmatic `Selected()`/`SetSelected()` still changes the state, and the loading timer runs only while this state is enabled.
Selection state changes trigger `kEventSelect`/`kEventUnSelect` events (same as CheckBox).

### XML Usage Example (see the controls and color_theme example programs)

```xml
<!-- Using default skins (classes defined in global.xml) -->
<Switch class="switch" selected="false"/>
<Switch class="switch_fluent" selected="true"/>
<Switch class="switch_material" selected="true"/>

<!-- Pure color self-drawing: no images configured, specify track/thumb colors (semantic color names or color values) -->
<Switch width="51" height="31" selected="true"
        track_off_color="bg_switch_track_off" track_on_color="bg_switch_track_on"
        thumb_off_color="bg_switch_thumb_off" thumb_on_color="bg_switch_thumb_on"/>

<!-- Custom image skin: off/on track images filling the track + off/on square thumb images (see switch_fluent) -->
<Switch width="48" height="24" padding="2,2,2,2" cursor_type="hand"
        track_off_image="file='public/switch/switch_fluent_track_off.svg' svg_replace_colors='#E9E9EA|bg_switch_track_off;#8A8886|bg_switch_thumb_off'"
        track_on_image="file='public/switch/switch_fluent_track_on.svg' svg_replace_colors='#0078D4|bg_switch_track_on'"
        thumb_off_image="file='public/switch/switch_fluent_thumb_off.svg' svg_replace_colors='#8A8886|bg_switch_thumb_off'"
        thumb_on_image="file='public/switch/switch_fluent_thumb_on.svg'"/>

<!-- XML events: link other controls on state change (type is select/unselect, same as CheckBox) -->
<Switch class="switch">
    <Event type="select" receiver="target_control" apply_attribute="visible='true'"/>
    <Event type="unselect" receiver="target_control" apply_attribute="visible='false'"/>
</Switch>

<!-- In-track text: "On" when selected, "Off" when unselected -->
<Switch class="switch" switch_text_on="On" switch_text_off="Off"/>
<Switch class="switch" selected="true" switch_text_on="1" switch_text_off="0"
        switch_text_on_color="bg_switch_thumb_on" switch_text_off_color="text_default"/>

<!-- In-track icons (can be combined with text: icon left, text right) -->
<Switch class="switch" selected="true"
        switch_image_on="file='public/switch/switch_demo_sun.svg'"
        switch_image_off="file='public/switch/switch_demo_moon.svg'"/>

<!-- Loading: spinning indicator inside the thumb, clicks do not toggle -->
<Switch class="switch" selected="true" switch_loading="true"
        switch_loading_color="color_accent"/>

<!-- Disabled state: dedicated track/thumb colors -->
<Switch class="switch" enabled="false" switch_text_off="Off"
        track_disabled_color="bg_switch_track_off"
        thumb_disabled_color="bg_switch_thumb_on"/>
```

Four skin classes are defined in global.xml by default (SVG assets are in the `public/switch/` directory):
- `switch`: iOS style, 51x31, large white thumb with soft shadow, track color follows the theme accent color;
- `switch_fluent`: Windows 11 Fluent style, 48x24 (padding=2, track 44x20), outlined small track + 14px small thumb;
- `switch_material`: Material Design 3 style, 52x32; unselected shows an outlined track with a 16px small thumb, selected shows an accent-filled track with a 24px large thumb carrying a check mark;
- `switch_small`: small size, 40x20, font `system_regular_12`, other styles follow the iOS skin.

Semantic colors are defined in the `color_light` and `color_dark` global.xml files as `bg_switch_track_on/off` and `bg_switch_thumb_on/off`; SVG colors in the Fluent/Material skins are mapped to these semantic colors or `color_accent` via `svg_replace_colors`.

### C++ Usage Example

```cpp
// Get the control pointer (name="switch_test" in XML)
ui::Switch* pSwitch = dynamic_cast<ui::Switch*>(pWindow->FindControl(_T("switch_test")));
if (pSwitch != nullptr) {
    // Listen for state change events (same as CheckBox)
    pSwitch->AttachSelect([](const ui::EventArgs& args) {
        // Switched to selected state
        return true;
        });
    pSwitch->AttachUnSelect([](const ui::EventArgs& args) {
        // Switched to unselected state
        return true;
        });

    // Read/toggle the selected state dynamically (plays the slide animation and fires select/unselect events)
    bool bSelected = pSwitch->IsSelected();
    pSwitch->Selected(!bSelected);

    // Set the appearance dynamically (color self-drawing; use SetTrackXxxImage/SetThumbXxxImage for image skins)
    pSwitch->SetTrackOnColor(_T("#FF0078D4"));
    pSwitch->SetAnimationDuration(200);

    // In-track text and icons (text only when no icon; when both are set the icon is left of the text)
    pSwitch->SetTextOn(_T("On"));
    pSwitch->SetTextOff(_T("Off"));
    pSwitch->SetImageOn(_T("file='public/switch/switch_demo_sun.svg'"));
    pSwitch->SetImageOff(_T("file='public/switch/switch_demo_moon.svg'"));

    // Loading: spinning indicator inside the thumb; user clicks no longer toggle (Selected still works programmatically)
    pSwitch->SetLoading(true);
}
```

## Attributes of Badge
Badge is a badge control derived from Label, used to display unread counts/new message counts/red dots on TabCtrl tabs, buttons, icons and other controls. Header file: `duilib/Control/Badge.h`.
Two forms: count badge (rounded capsule background + number, shows "99+" when exceeding the limit) and dot badge (dot mode, a small round dot). The count badge is automatically hidden when count <= 0 (no badge when there are no unread items); the dot badge is unaffected by count, and its visibility is controlled by the visible attribute.
Badge inherits the text attributes of Label (font, normal_text_color, text_padding, etc.); the background is a rounded capsule self-drawn with semantic colors (corner radius = half the height), automatically adapting to light/dark themes.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| count | 0 | int64 | Badge count: in count mode, shows the badge when greater than 0 and automatically hides when less than or equal to 0 (dot mode is unaffected) |
| max_count | 99 | int64 | Count limit, shows "limit+" (e.g. "99+") when exceeded |
| dot | false | bool | Dot mode: true shows a pure small round dot without a number |
| badge_color | bg_badge | string | Badge background color (semantic color name or color value) |

Notes:
- Badge is used as a child control inside any Box container; to float it on the corner of a host control, use `float="true"` with the `margin` attribute.
- The count bubble width adapts to the number of digits (`width="auto"`); a single digit appears as a circle; the dot size is determined by the XML width/height (default skin 8x8).
- Child controls are clipped at the parent container boundary; ensure the parent container is large enough for a floating badge (see the controls example: parent Box width = button width + badge overhang).
- Badge does not respond to the mouse (`mouse_enabled="false"`), so it does not block clicks on the host control.

Corresponding C++ interfaces: `SetCount/GetCount`, `SetMaxCount/GetMaxCount`, `SetDotMode/IsDotMode`, `SetBadgeColor/GetBadgeColor`.
Usage example (see the controls example program):

```xml
<!-- Default skin: count badge (automatically hidden when count <= 0) -->
<Badge class="badge" count="5"/>
<Badge class="badge" count="120"/>   <!-- Shows "99+" -->

<!-- Dot badge -->
<Badge class="badge_dot"/>

<!-- Floating on the button's top-right corner: parent Box width = button width + badge overhang, positioned with float+margin -->
<Box width="66" height="30">
    <Button class="btn_global" text="Messages" width="48" height="30"/>
    <Badge class="badge" count="6" float="true" margin="42,0,0,0"/>
</Box>

<!-- Badge on a TabCtrl tab: TabCtrlItem has built-in badge_count/badge_dot/badge_class attributes, no manual nesting needed -->
<TabCtrlItem class="tab_ctrl_item" title="Messages" badge_count="3"/>
```

Updating the unread count dynamically in C++:

```cpp
ui::Badge* pBadge = dynamic_cast<ui::Badge*>(pWindow->FindControl(_T("badge_msg")));
if (pBadge != nullptr) {
    pBadge->SetCount(pBadge->GetCount() + 1);   // Unread +1, shows "99+" when exceeding 99
    pBadge->SetCount(0);                        // Reset to zero, the badge is hidden automatically
}
```

Two skin classes are defined in global.xml by default:
- `badge`: count badge, height 18, white text on red background (semantic colors `text_badge`/`bg_badge`), width adapts to the digits, text_padding="5,0,5,0";
- `badge_dot`: dot badge, 8x8, dot="true".

The semantic color `bg_badge` is defined in the color_light and color_dark global.xml files, derived from `color_error` (red); the count text color `text_badge` is white.

## Chart Attributes
Chart is a lightweight chart control derived from Control, self-drawn (no third-party chart library, no CEF embedding). Header file: `duilib/Control/Chart.h`. It supports three forms — line, bar and pie, with data bound via XML attributes or C++ API.

In addition to the common Control attributes, the following attributes are added:

| Attribute | Default | Type | Description |
| :--- | :--- | :--- | :--- |
| chart_type | line | string | Chart type: "line" / "bar" / "pie" |
| data | empty | string | Comma-separated numeric series, e.g. data="12,35,28,40" (single series) |
| data_labels | empty | string | Comma-separated category labels, used for the category axis (X axis) of line/bar charts and the legend of pie charts |
| title | empty | string | Chart title (centered at the top) |
| x_axis_title | empty | string | X-axis title (below the category axis) |
| y_axis_title | empty | string | Y-axis title (vertical, on the left) |
| title_id | empty | string | Language ID (text_id) for the chart title (multi-language, takes precedence over title) |
| x_axis_title_id | empty | string | Language ID for the X-axis title (multi-language) |
| y_axis_title_id | empty | string | Language ID for the Y-axis title (multi-language) |
| data_labels_id | empty | string | Language ID for category labels (comma-separated STRIDs, multi-language, takes precedence over data_labels) |
| series_color | color_accent | string | Series color (semantic color name or color value); pie slices derive same-hue brightness gradients from it by index |
| axis_color | border_control_normal | string | Axis/grid line color (line and bar charts) |
| label_color | text_default | string | Text label color |
| show_value | true | bool | Whether to show the value next to data points / bar tops / slices |
| show_grid | true | bool | Whether to show grid lines (line and bar charts) |
| show_axis_values | true | bool | Whether to show Y-axis tick values |
| axis_divisions | 4 | int | Number of Y-axis divisions (1~10) |
| legend_visible | pie:true, others:false | bool | Whether to show the legend (pie shows by default; line/bar can enable it for multi-series) |
| line_width | 2 | int | Line thickness (line chart, auto DPI-scaled) |
| line_mode | straight | string | Line drawing mode: "straight" / "curve" (Bézier smooth) |
| area_fill | false | bool | Whether to fill a semi-transparent area under the line (line chart) |
| show_data_points | true | bool | Whether to draw data-point dots (line chart) |
| bar_mode | grouped | string | Bar layout: "grouped" side-by-side / "stacked" cumulative |
| donut | false | bool | Whether the pie chart is a donut ring |
| show_percent | false | bool | Whether the pie chart shows percentages (instead of raw values) |
| bar_radius | 3 | int | Bar corner radius (px, 0 for square corners, auto DPI-scaled) |
| bar_gradient | true | bool | Whether bars use gradient fill (bright top, dark bottom) |
| line_glow | false | bool | Whether the line chart draws a glow/shadow effect |
| animation_enabled | true | bool | Whether data-update animation is enabled (bar grow / line fade-in) |
| animation_duration | 300 | int | Data-update animation duration (ms) |

Notes:
- The three forms share the same data (`data`); switching `chart_type` changes the presentation without rebuilding the data.
- **Multi-series**: line/bar charts support multiple overlaid series (C++ `SetSeriesData`/`AddSeries`); when a series has no explicit color it is auto-assigned from a built-in 8-color palette; the legend can be enabled to show series names.
- Colors use semantic color names (ThemeColor in the color_light/color_dark global.xml files), automatically adapting to light/dark themes; a direct color value (e.g. `#FF0078D4`) is also accepted.
- Bar charts support negative values: a zero baseline is drawn automatically, negative bars extend downward; grouped mode lays series side-by-side, stacked mode accumulates positive values and subtracts negative ones.
- Negative values in a pie chart are ignored (not summed, not drawn); an empty or all-zero dataset renders an empty chart.
- The data range of line/bar charts is computed automatically (with headroom), no manual axis range needed.
- Value labels are auto-formatted: integers drop decimals, non-integers keep two decimal places.
- **Interactivity**: ① data-point hover tooltip (shows "series / category: value"); ② click-to-select (pie slice separates with highlight + leader-line external label, bar gets an outline highlight; click again to deselect); ③ line chart wheel zoom + drag pan (for real-time curves). Tooltip/select can be toggled via `SetEnableTooltip`/`SetEnableSelect`.
- **Visual polish**: bars support rounded corners (`bar_radius`) and gradient fill (`bar_gradient`); line charts support glow/shadow (`line_glow`); data updates animate bar growth / line fade-in (`animation_enabled`/`animation_duration`).
- **Incremental update (real-time monitoring)**: in addition to the full `SetSeriesData`, per-series point-level incremental APIs are provided — `AddDataPoint`/`InsertDataPoint`/`SetDataPoint`/`RemoveDataPoint` (return `false` safely on out-of-range), plus `ClearSeries`/`RemoveSeries`, `GetDataPoint`/`GetSeriesData` (read-only; return empty / 0.0 on out-of-range). Combined with `SetMaxDataPoints` you can set a rolling window (oldest points are dropped automatically beyond the cap) to avoid unbounded growth, ideal for real-time curves / monitoring.
- **Axis label formatter**: `SetYAxisLabelFormatter`/`SetXAxisLabelFormatter` (signature `std::function<DString(double value, int32_t index)>`, analogous to Slider's TickLabelCallback) let you custom-format Y-axis tick values (e.g. `"50%"`, `"1.2k"`) and X-axis category labels (e.g. relative time). When the callback is cleared, the default `FormatValue` numeric format is restored (X axis falls back to the `data_labels` string).

C++ API: `SetChartType/GetChartType`, `SetTitle`, `SetXAxisTitle`, `SetYAxisTitle`, `SetTitleId`, `SetXAxisTitleId`, `SetYAxisTitleId`, `SetData/AddData/ClearData/GetData`, `SetSeriesData/AddSeries/GetSeries/GetSeriesCount`, `SetDataLabels/GetDataLabels`, `SetDataLabelsId`, `SetSeriesColor`, `SetAxisColor`, `SetLabelColor`, `SetShowValue`, `SetShowGrid`, `SetShowAxisValues`, `SetAxisDivisions`, `SetLegendVisible`, `SetLineWidth`, `SetLineMode`, `SetAreaFill`, `SetShowDataPoints`, `SetBarMode`, `SetDonut`, `SetShowPercent`, `SetBarRadius`, `SetBarGradient`, `SetLineGlow`, `SetAnimationEnabled`, `SetAnimationDuration`; incremental update: `AddDataPoint/InsertDataPoint/SetDataPoint/RemoveDataPoint/GetDataPoint/GetSeriesData/ClearSeries/RemoveSeries/SetMaxDataPoints/GetMaxDataPoints`; axis formatter: `SetYAxisLabelFormatter/GetYAxisLabelFormatter/SetXAxisLabelFormatter/GetXAxisLabelFormatter`; interactivity: `SetEnableTooltip/IsEnableTooltip`, `SetEnableSelect/IsEnableSelect`, `GetSelected/ClearSelection`, `AttachPointClick/AttachPointHover`, `GetHitFromEvent`.

### XML Usage Example

```xml
<!-- Line chart: weekly visits -->
<Chart width="stretch" height="200" chart_type="line"
       data="120,356,280,410,398,452,380"
       data_labels="Mon,Tue,Wed,Thu,Fri,Sat,Sun"
       series_color="color_accent" show_value="true"/>

<!-- Bar chart: quarterly sales (with title and axis titles) -->
<Chart width="stretch" height="220" chart_type="bar"
       title="Quarterly Sales" x_axis_title="Quarter" y_axis_title="Sales (10k)"
       data="82,116,98,135"
       data_labels="Q1,Q2,Q3,Q4"
       series_color="color_accent"/>

<!-- Bar chart: with negative values (auto zero baseline) -->
<Chart width="stretch" height="220" chart_type="bar"
       data="45,-18,62,-25,38,80" data_labels="Jan,Feb,Mar,Apr,May,Jun"/>

<!-- Pie chart: donut + percentage (legend auto-drawn on the right) -->
<Chart width="300" height="300" chart_type="pie"
       data="45,30,15,10"
       data_labels="Product A,Product B,Product C,Others"
       series_color="color_accent" legend_visible="true"
       donut="true" show_percent="true"/>
```

### C++ Usage Example

```cpp
// Get the control pointer (name="chart_sales" in XML)
ui::Chart* pChart = dynamic_cast<ui::Chart*>(pWindow->FindControl(_T("chart_sales")));
if (pChart != nullptr) {
    // Single series: dynamically bind data (replaces existing data)
    pChart->SetData({ 82.0, 116.0, 98.0, 135.0 });
    pChart->SetDataLabels({ _T("Q1"), _T("Q2"), _T("Q3"), _T("Q4") });

    // Multi-series: overlaid comparison (line/bar)
    std::vector<ui::Chart::Series> series;
    ui::Chart::Series s1; s1.name = _T("This year"); s1.data = { 82.0, 116.0, 98.0, 135.0 }; s1.color = _T("color_accent");
    ui::Chart::Series s2; s2.name = _T("Last year"); s2.data = { 70.0, 90.0, 110.0, 120.0 }; //color auto-assigned
    series.push_back(s1); series.push_back(s2);
    pChart->SetSeriesData(series);
    pChart->SetLegendVisible(true);

    // Switch chart type / curve + area fill
    pChart->SetChartType(ui::ChartType::kLine);
    pChart->SetLineMode(ui::ChartLineMode::kCurve);
    pChart->SetAreaFill(true);

    // Append a data point (real-time curve scenario)
    pChart->AddData(152.0);
}
```

### Incremental Update & Axis Formatter Example

```cpp
ui::Chart* pChart = dynamic_cast<ui::Chart*>(pWindow->FindControl(_T("chart_rt")));
if (pChart != nullptr) {
    // ① Incremental update: build two series, then append points one by one
    //    (no need to replace the full dataset each time)
    pChart->SetSeriesData({
        { _T("CPU"),   { 30.0, 32.0, 28.0 }, _T("color_accent") },
        { _T("Memory"), { 55.0, 57.0, 53.0 }, _T("color_warning") }
    });
    pChart->AddDataPoint(0, 36.0);    // append to series 0 (returns true)
    pChart->AddDataPoint(1, 60.0);    // append to series 1
    pChart->SetDataPoint(0, 1, 40.0); // in-place update of point 1 in series 0
    double v = pChart->GetDataPoint(0, 2); // read point 2 in series 0

    // Rolling window: keep at most the latest 60 points, dropping the oldest
    // automatically beyond the cap (bounded memory for real-time monitoring)
    pChart->SetMaxDataPoints(60);

    // ③ Axis formatter callbacks: Y ticks as percent, X labels as relative time
    pChart->SetYAxisLabelFormatter([](double value, int32_t /*index*/) {
        return ui::StringUtil::Printf(_T("%.0f%%"), value);
    });
    pChart->SetXAxisLabelFormatter([](double /*value*/, int32_t index) {
        return ui::StringUtil::Printf(_T("%.1fs"), static_cast<double>(index) * 0.25);
    });
}
```

> Note: incremental APIs (e.g. `AddDataPoint`) safely return `false` on out-of-range; `GetDataPoint`/`GetSeriesData` return `0.0`/empty on out-of-range. Clearing the axis formatter restores the default numeric format.

### Interaction Usage Example

```cpp
// Hover tooltip and click-select are enabled by default; toggle via these setters
pChart->SetEnableTooltip(true);
pChart->SetEnableSelect(true);

// Listen for data-point clicks (line point / bar / pie slice / legend item)
pChart->AttachPointClick([](const ui::EventArgs& args) {
    ui::Chart::HitResult hit = ui::Chart::GetHitFromEvent(args);
    if (hit.type == ui::Chart::HitType::kSlice) {
        // The hit.dataIndex-th slice of the pie chart was clicked
        // ... business logic
    }
    else if (hit.type == ui::Chart::HitType::kBar) {
        // The hit.dataIndex-th bar of the hit.seriesIndex-th series was clicked
    }
    return true;
});

// Query the current selection
ui::Chart::HitResult sel = pChart->GetSelected();
if (sel.type != ui::Chart::HitType::kNone) {
    pChart->ClearSelection(); // clear selection
}
```

> Note: `HitResult` contains `type` (kPoint/kBar/kSlice/kLegend), `seriesIndex` (series index) and `dataIndex` (data index). Line charts support wheel zoom (around the mouse position) and left-button drag pan.

## Timeline Attributes
Timeline is a vertical timeline control derived from Control and fully self-drawn. Header file: `duilib/Control/Timeline.h`. It is used for logs, task flows and approval flows: nodes and status connector lines on the left, content (time/title/body) on the right. Data-driven rendering, supports forward/reverse ordering, node status colors, line styles, node click events, empty/loading states, and scrolling.

In addition to the common Control attributes, the following attributes are added:

| Attribute | Default | Type | Description |
| :--- | :--- | :--- | :--- |
| item_time | empty | string | Time/date text, `\|`-separated for multiple items (data binding) |
| item_title | empty | string | Title, `\|`-separated (data binding) |
| item_content | empty | string | Body content (supports line breaks), `\|`-separated (data binding) |
| item_status | empty | string | Node status, `\|`-separated: pending / inprogress / completed / failed (data binding) |
| item_color | empty | string | Custom node color, `\|`-separated (used when status is custom) |
| item_time_id | empty | string | Multi-language data binding: time field, `\|`-separated STRID list, auto-refreshed on language switch |
| item_title_id | empty | string | Multi-language data binding: title field, `\|`-separated STRID list |
| item_content_id | empty | string | Multi-language data binding: body field, `\|`-separated STRID list |
| node_color_pending | text_muted | string | Pending node color (semantic color name or value) |
| node_color_inprogress | color_accent | string | In-progress node color |
| node_color_completed | color_success | string | Completed node color |
| node_color_failed | color_error | string | Failed node color |
| line_color | border_control_normal | string | Connector line color |
| line_style | solid | string | Line style: "solid" / "dashed" |
| scrollbar_track_color | bg_scrollbar_normal | string | Scrollbar track color (semantic color name or value) |
| scrollbar_thumb_color | bg_scrollbar_thumb_normal | string | Scrollbar thumb color (semantic color name or value) |
| auto_hide_scrollbar | true | bool | Whether to show the scrollbar only on mouse hover (default on, cleaner look) |
| reverse | false | bool | Whether to display in reverse order (default false = forward) |
| node_size | 12 | int | Node diameter (px, auto DPI-scaled, 4~64) |
| item_spacing | 24 | int | Spacing between adjacent items (px, auto DPI-scaled) |
| empty_text | empty | string | Empty-state hint text (centered when there are no items) |
| empty_text_id | empty | string | Multi-language ID of the empty-state hint text (auto-refreshed on language switch) |
| loading | false | bool | Whether to show a loading state |

Notes:
- **Data binding**: `item_time`/`item_title`/`item_content`/`item_status` are `\|`-separated item lists, aligned by the longest one (missing fields become empty); alternatively drive them dynamically via the C++ `AddItem`/`SetItems` APIs.
- **Multi-language data binding**: `item_time_id`/`item_title_id`/`item_content_id` (and `empty_text_id`) take `\|`-separated STRID lists, resolved to actual texts from the language file; they are re-parsed and refreshed automatically on language switch (via the `OnLanguageChanged` override). When mixed with the direct-text attributes, whichever is set later takes effect.
- **Node status**: four states — pending (gray), in-progress (accent), completed (green), failed (red), all customizable.
- **Scrolling**: mouse-wheel scrolling when the content exceeds the control height, with a right-side scrollbar (with a draggable thumb) shown automatically; the track/thumb colors are customizable via `scrollbar_track_color`/`scrollbar_thumb_color`, defaulting to the theme scrollbar semantic colors (`bg_scrollbar_normal`/`bg_scrollbar_thumb_normal`); by default the scrollbar is only shown on mouse hover (`auto_hide_scrollbar`); body width wraps responsively with the control width.
- **Append visibility**: after `AddItem`, the view scrolls automatically to make the new item visible (scrolls to the bottom in forward order, to the top in reverse order).
- **Events**: clicking a node fires `kEventTimelineItemClick` (`EventArgs::wParam` is the item index).
- **Custom rendering**: `SetItemDrawCallback` can override the default rendering of a single item.

C++ API: `AddItem`, `InsertItem`, `RemoveItemAt`, `ClearItems`, `SetItems`, `GetItemCount`, `GetItemAt`, `GetItems`, `SetNodeColor/GetNodeColor`, `SetLineColor/GetLineColor`, `SetLineStyle`, `SetScrollbarTrackColor/GetScrollbarTrackColor`, `SetScrollbarThumbColor/GetScrollbarThumbColor`, `SetAutoHideScrollbar/IsAutoHideScrollbar`, `SetReverse/IsReverse`, `SetNodeSize`, `SetItemSpacing`, `SetEmptyText`, `SetEmptyTextId`, `SetLoading/IsLoading`, `SetItemDrawCallback`, `AttachItemClick`, `GetScrollPos/SetScrollPos`, `ScrollToItem`.

### XML Usage Example

```xml
<!-- Approval-flow timeline (data binding with status colors) -->
<Timeline width="360" height="320"
          item_time="2026-10-01|2026-10-02|2026-10-03"
          item_title="Submitted|Approved|Rejected"
          item_content="Application submitted, awaiting review.|Materials complete, passed.|Missing supplementary materials, rejected."
          item_status="completed|completed|failed"
          line_style="solid" reverse="false"/>

<!-- Task-flow timeline (reverse order + dashed line) -->
<Timeline width="stretch" height="260"
          item_time="09:00|10:30|11:00"
          item_title="Started|Running|Pending"
          item_content="Task started.|Executing core logic.|Waiting for the next stage."
          item_status="completed|inprogress|pending"
          line_style="dashed" reverse="true"/>
```

### C++ Usage Example

```cpp
ui::Timeline* pTimeline = dynamic_cast<ui::Timeline*>(pWindow->FindControl(_T("timeline")));
if (pTimeline != nullptr) {
    // Data-driven rendering
    pTimeline->AddItem(_T("2026-10-01"), _T("Submitted"), _T("Application submitted, awaiting review."), ui::TimelineNodeStatus::kCompleted);
    pTimeline->AddItem(_T("2026-10-02"), _T("Approved"), _T("Materials complete, passed."), ui::TimelineNodeStatus::kCompleted);
    pTimeline->AddItem(_T("2026-10-03"), _T("Reviewing"), _T("Under review."), ui::TimelineNodeStatus::kInProgress);

    // Reverse order + dashed line
    pTimeline->SetReverse(true);
    pTimeline->SetLineStyle(ui::TimelineLineStyle::kDashed);

    // Node click event (args.wParam is the item index)
    pTimeline->AttachItemClick([](const ui::EventArgs& args) {
        size_t index = static_cast<size_t>(args.wParam);
        // ... handle the click
        return true;
    });

    // Empty hint and loading state
    pTimeline->SetEmptyText(_T("No data"));
    pTimeline->SetLoading(true);
}
```

## ChatMessageList properties
ChatMessageList is a chat message list control, derived from ScrollBox with custom painting for the message area. The corresponding header file is `duilib/Control/ChatMessageList.h`. It simulates the message area of a real IM client: message bubbles are laid out in left/right columns, bubble width adapts to the text and wraps automatically, avatars can be text avatars or image avatars, and an optional time divider can be shown. The framework scrollbar is used when the content overflows and the view scrolls to the bottom automatically; mouse text selection, double-click word selection and Ctrl+C copy are supported; messages sent by the user can show a status (sending / failed / delivered / read) and click, double-click and right-click callbacks are provided. Besides text messages, image messages, quoted messages and message recall are supported.

In addition to the common Control properties, the following properties are added:

| Property | Default | Type | Description |
| :--- | :--- | :--- | :--- |
| avatar_size | 36 | int | Avatar diameter (pixels, DPI scaled) |
| bubble_max_width | 480 | int | Maximum bubble width (pixels, DPI scaled); longer text wraps |
| bubble_padding_h | 12 | int | Bubble horizontal padding (pixels, DPI scaled) |
| bubble_padding_v | 8 | int | Bubble vertical padding (pixels, DPI scaled) |
| bubble_radius | 10 | int | Bubble corner radius (pixels, DPI scaled) |
| bubble_spacing | 14 | int | Spacing between adjacent messages (pixels, DPI scaled) |
| show_time | true | bool | Whether the time divider is shown |
| show_new_message_tip | true | bool | Whether to show the "N new messages" hint while not scrolled to the bottom |
| avatar_font | system_bold_14 | string | Avatar text font |
| text_font | system_regular_14 | string | Message body font |
| time_font | system_regular_12 | string | Time text font |
| bubble_color_self | color_accent | string | Bubble background of own messages (semantic color name or color value) |
| bubble_color_other | bg_window_card | string | Bubble background of peer messages (semantic color name or color value) |
| text_color_self | color_white | string | Text color of own messages (semantic color name or color value) |
| text_color_other | text_default | string | Text color of peer messages (semantic color name or color value) |
| avatar_text_color | color_white | string | Avatar text color (semantic color name or color value) |
| system_text_color | text_muted | string | System notice text color (semantic color name or color value) |
| scrollbar_track_color | bg_scrollbar_normal | string | Scrollbar track color (semantic color name or color value) |
| scrollbar_thumb_color | bg_scrollbar_thumb_normal | string | Scrollbar thumb color (semantic color name or color value) |
| auto_hide_scrollbar | true | bool | Whether the scrollbar is shown only while the mouse hovers |
| selection_bk_color | bg_list_item_selected | string | Background color of the selected text region (semantic color name or color value) |
| selection_text_color | text_selected | string | Text color of the selected text region (semantic color name or color value) |
| enable_selection | true | bool | Whether mouse text selection is allowed |
| show_status | true | bool | Whether the message status text is shown |
| status_font | system_regular_12 | string | Font of the message status text |
| status_text_color | text_muted | string | Color of the message status text (semantic color name or color value) |
| status_failed_color | color_error | string | Color of the status text when sending failed (semantic color name or color value) |
| image_folder | (empty) | string | Resource folder of image messages and image avatars (relative to the folder of the window XML); when empty the path in the message is used as is (same rule as `normal_image` on other controls) |
| image_max_width | 180 | int | Maximum display width of an image message (pixels, DPI scaled) |
| image_max_height | 180 | int | Maximum display height of an image message (pixels, DPI scaled) |
| quote_text_color | text_muted | string | Color of the quote block text (semantic color name or color value) |
| quote_bk_color | bg_window_main | string | Background color of the quote block (semantic color name or color value) |
| recalled_text_color | text_muted | string | Color of the recall notice text (semantic color name or color value) |
| highlight_color | color_accent | string | Outline color of the locate highlight (semantic color name or color value) |

Notes:
- **Message side**: the `ChatMessageSide` enum contains `kOther` (peer, left column), `kSelf` (own, right column) and `kSystem` (system notice, centered small text).
- **Bubble adaptation**: the bubble width is computed from the natural text width and wraps automatically when it exceeds `bubble_max_width` (English text prefers to break at spaces, CJK text breaks per character); the bubble height is computed from the actual line count after wrapping.
- **Wrap and selection alignment**: the wrap result (line count and the character range of each line) is computed once by the control, and text drawing, selection highlighting and hit testing all share that same line data, so the selection highlight of a multi-line message is aligned line by line, with no cross-line blocks, shifted text or highlights outside the bubble.
- **Avatar color**: the avatar text is hashed and mapped to a fixed palette of 8 colors, so the same person always shows the same color.
- **Time divider**: a divider is inserted only when two adjacent messages have different `time` values, so the same moment is not repeated.
- **Scrolling and auto-scroll**: when the content exceeds the control height, the framework vertical scrollbar is used (wheel scrolling, dragging the thumb, clicking the track and keyboard scrolling); after `AddMessage` the control scrolls to the bottom **only when the view is already at the bottom**, so a new message never yanks the view away while the user is reading history (auto-scroll can be turned off with `SetAutoScrollToBottom`). Messages sent by the local user (`ChatMessageSide::kSelf`) are the exception: they always scroll to the bottom so the user immediately sees what was just sent.
- **New message hint**: when a message arrives while the view is not at the bottom, the control draws a centered pill reading "N new messages" near the bottom of the content area; clicking it jumps to the latest message. The unread count is derived from a "read position" (a message counts as read once it is fully inside the viewport), so it decreases as the user scrolls down, drops to zero at the bottom or after `ClearUnreadBelowCount`, and never grows again just by scrolling up. The pill uses a neutral dark gray background (`color_gray_dark`) with white text, so it stays distinguishable from the accent-colored own-message bubbles. The text comes from the `STRID_PUBLIC_CHAT_NEW_MESSAGES` resource (`%d` is the count) and can be disabled with `SetShowNewMessageTip(false)`.
- **Inserting messages and selection**: when `InsertMessage` inserts a message before or inside the current selection, the message indices of the selection and of the drag anchor are shifted accordingly, so the selected text stays the same.
- **Keep visible**: `AddMessage` defers the scroll to the next message loop iteration, ensuring that the layout has completed and the content height is accurate by then.
- **Text selection**: drag with the left mouse button to select text; the press does not have to land on a glyph - the bubble padding and the blank space to the left/right of a line are clamped to the nearest character, so a drag can start from either side of the text. Pressing again while a selection exists starts a new selection, and pressing without moving is treated as a click and clears it.
- **Cross-message drag and auto-scroll**: when the pointer crosses the blank space or the time divider between messages, the selection is clamped to the nearest character instead of breaking; when the pointer leaves the top or bottom edge of the message area the content scrolls automatically at a fixed interval and the selection keeps extending until the content reaches its boundary.
- **Shortcuts**: the control takes focus while dragging, so `Ctrl+C` copies the selected text, `Ctrl+A` selects all and `Esc` clears the selection. A double-click selects a whole word (the application can override it by returning true from the `AttachMessageDoubleClick` callback).
- **Context menu**: call `AttachPopupMenu` to bind a right-click menu; when no menu file is given the message-list menu `public/menu/chat_message_menu.xml` is used (only copy / select all, already localized). The message list is read-only, so cut / paste / delete are not offered; when `actionCallback` is not passed, the menu items are handled inside the control (copy / select all) and the application does not need to wire anything. Copy is disabled when there is no selection and Select All is disabled when the list is empty, so a click never silently does the wrong thing; if nothing is selected when the menu opens and the right-click landed on a message, the control selects that message first.
- **Message status**: the `ChatMessageStatus` enum contains `kNone` (not shown), `kSending`, `kFailed`, `kDelivered` and `kRead`. The status text is painted below the bubble of the user message, right aligned with the bubble edge, and it participates in the message height calculation. Default texts come from the language resources (`STRID_PUBLIC_CHAT_STATUS_*`) and can be overridden with `SetStatusText`.
- **Click event**: `AttachMessageClick` fires on left-button release when no text drag happened during the press. The callback receives the message index, id, status, hit area (bubble / avatar / status text) and mouse position. Clicking the status text of a failed message reports hit area `kStatus`, which allows a "click to retry" flow.
- **Double-click event**: returning `true` from `AttachMessageDoubleClick` means the application handled it, so the default "select the word under the cursor" is skipped.
- **Right-click event**: returning `true` from `AttachMessageRightClick` means the application handles the right click itself, so the default menu is not shown.
- **Layout cache**: each message height is cached per message (only dirty messages are measured again) and a message-top offset table is maintained; painting, hit testing and scroll positioning all use a binary search over that table, so a long list never iterates every message per frame.
- **Message identity**: each message can carry an `id` (0 means auto-generated) so it can be updated or removed later; the `ChatMessageType` enum contains `kText` (normal message), `kSystem` (system hint) and `kImage` (image message).
- **Image message**: when the type is `kImage` and `imagePath` is set, the image is drawn inside the bubble (no bubble background). The image path can be absolute or relative to the image folder; when the folder is empty the path is resolved relative to the folder of the window XML (same rule as `normal_image` on other controls), and `SetImageFolder` can set it explicitly. The display size comes from `imageWidth`/`imageHeight` (logical pixels) first; when they are not given the original image size is used, limited by `image_max_width`/`image_max_height`. Vector images (SVG) have no readable original size, so give the display size explicitly.
- **Image avatar**: when `avatarImage` is not empty the avatar is drawn from that image, otherwise the control falls back to the colored circle generated from the avatar text; the path is resolved like an image message.
- **Quoted message**: when `quoteText` is not empty a quote block is drawn at the top of the bubble (light background + left bar + "name: content" summary, truncated with an ellipsis). `quoteId` records the id of the quoted message; double-clicking the quote block reports the hit area `kQuote` so the application can jump to the original message (together with `ScrollToMessage`).
- **Recalled message**: `RecallMessage` marks a message as recalled and replaces it with the notice text; the bubble background is no longer drawn, the notice uses `recalled_text_color`, and the message is no longer selectable or copyable. `IsMessageRecalled` reports the state.
- **Locate highlight**: `ScrollToMessage` scrolls to the given message and draws a `highlight_color` outline around it (it fades away automatically after about 1.5 seconds).
- **Hit areas**: the `ChatMessageHitArea` enum contains `kNone`, `kBubble` (bubble), `kAvatar` (avatar), `kStatus` (status text) and `kQuote` (quote block).

Corresponding C++ interfaces: `AddMessage` (plus a convenience overload), `InsertMessage`, `UpdateMessage`, `RemoveMessage`, `GetMessageById`, `ClearMessages`, `GetMessageCount`, `GetMessageAt`, `ScrollToBottom`, `GetChatScrollPos/SetChatScrollPos`, `SetAutoScrollToBottom/IsAutoScrollToBottom`, `IsNearBottom`, `GetUnreadBelowCount/ClearUnreadBelowCount`, `SetShowNewMessageTip/IsShowNewMessageTip`, `SetAvatarSize/GetAvatarSize`, `SetBubbleMaxWidth/GetBubbleMaxWidth`, `SetBubbleRadius/GetBubbleRadius`, `SetShowTime/IsShowTime`, `SetBubbleColor`, `SetTextColor`, `SetAvatarTextColor`, `SetSystemTextColor`, `SetSelectionBkColor`, `SetSelectionTextColor`, `SetScrollbarTrackColor`, `SetScrollbarThumbColor`, `SetAutoHideScrollbar/IsAutoHideScrollbar`, `SetEnableSelection/IsEnableSelection`, `SetShowStatus/IsShowStatus`, `SetMessageStatus`, `SetMessageStatusAt`, `GetMessageStatus`, `SetStatusText`, `GetStatusText`, `AttachMessageClick`, `AttachMessageDoubleClick`, `AttachMessageRightClick`, `HasSelection`, `GetSelectedText`, `ClearSelection`, `SelectAll`, `SelectMessageText`, `CopySelectedText`, `CopyAllText`, `AttachPopupMenu`, `SetImageFolder`/`GetImageFolder`, `SetImageMaxSize`/`GetImageMaxSize`, `SetQuoteTextColor`, `SetQuoteBkColor`, `SetRecalledTextColor`, `SetHighlightColor`, `RecallMessage`, `IsMessageRecalled`, `ScrollToMessage`, `GetMessageIdAtCursor`, `GetContextMenuMessageId`.

### XML example

```xml
<!-- Chat message area: accent bubble on the right (own messages), card bubble on the left (peer messages) -->
<ChatMessageList name="message_list" width="stretch" height="stretch" bkcolor="bg_window_main"
                 padding="16,14,16,14"
                 vscrollbar="true" vscrollbar_class="chat_vscrollbar"
                 avatar_size="36" bubble_max_width="460" bubble_radius="10"
                 bubble_spacing="14" show_time="true" enable_selection="true"
                 bubble_color_self="color_accent" bubble_color_other="bg_window_card"
                 text_color_self="color_white" text_color_other="text_default"/>
```

### C++ example

```cpp
ui::ChatMessageList* pMsgList = dynamic_cast<ui::ChatMessageList*>(pWindow->FindControl(_T("message_list")));
if (pMsgList != nullptr) {
    // Peer message (left bubble)
    pMsgList->AddMessage(ui::ChatMessageSide::kOther, _T("Good afternoon, the new interface is ready"), _T("A"), _T("10:24"));
    // Own message (right bubble)
    pMsgList->AddMessage(ui::ChatMessageSide::kSelf, _T("Great, I will take a look now"), _T("Me"), _T("10:24"));
    // System notice (centered small text)
    pMsgList->AddMessage(ui::ChatMessageSide::kSystem, _T("You have joined the Design Team"), _T(""), _T(""));

    // Scroll to the bottom after appending messages
    pMsgList->ScrollToBottom();

    // Update a message by id (e.g. turn "sending" into "failed")
    ui::ChatMessageList::Message msg;
    msg.side = ui::ChatMessageSide::kSelf;
    msg.status = ui::ChatMessageStatus::kFailed;
    msg.text = _T("Failed to send, click to retry");
    msg.avatarText = _T("Me");
    pMsgList->UpdateMessage(nMsgId, msg);

    // Change only the status (only this message height cache is invalidated)
    pMsgList->SetMessageStatus(nMsgId, ui::ChatMessageStatus::kRead);

    // Click: resend when the failed status text is hit
    pMsgList->AttachMessageClick([pMsgList](const ui::ChatMessageEvent& e) {
        if ((e.hitArea == ui::ChatMessageHitArea::kStatus) &&
            (e.status == ui::ChatMessageStatus::kFailed)) {
            pMsgList->SetMessageStatus(e.id, ui::ChatMessageStatus::kSending);
        }
        });

    // Right click: return false to keep the default menu
    pMsgList->AttachMessageRightClick([](const ui::ChatMessageEvent& /*e*/) {
        return false;
        });

    // Bind the right-click menu (framework copy/select-all menu when no file is given)
    pMsgList->AttachPopupMenu();
    pMsgList->ScrollToBottom();
}
```

## Flyout Window
Flyout is a general-purpose popup (flying card) window derived from WindowImplBase. Header file: `duilib/Control/Flyout.h`. It is used to pop up arbitrary Box content around an anchor control (action panels, confirmation cards, rich-content tips, etc.), and serves as the common base for calendar popups, search suggestions and settings bubbles.

Key features:
- Anchor positioning: 8 placements (bottom/top/left/right x start/end aligned); when the preferred side has no room it automatically flips to the opposite side, and is finally clamped inside the monitor work area;
- Non-focus-stealing by default (`WS_EX_NOACTIVATE`): the parent window stays active while the flyout is shown and can keep receiving input;
- Automatically closed by clicking outside or pressing Esc by default; `Dismiss` closes it manually;
- Modeless window: the framework deletes the object automatically after the window closes, callers do not need to delete it;
- Only one active flyout at a time: showing a new flyout closes the previous one;
- The flyout is a layered popup window with shadow (`WS_POPUP | WS_EX_LAYERED`); the content XML is drawn with current-theme semantic colors, adapting to light/dark themes automatically;
- The window shadow does not intercept the mouse (Windows only): mouse messages over the shadow are passed through to the window below, and the shadow is excluded from "is the pointer inside the flyout" checks (see `GetVisualRect`).
- Show animation: on by default (`PopupAnimation::SetEnabled(false)` turns it off); the flyout fades in by animating the layered window alpha from 0 to 255 (disable the switch for instant show; duration and easing are configurable via `PopupAnimation::SetTotalMillSeconds()` / `SetEasingFunctionType()`, and Menu and Combo drop-down windows share the same switch).

### C++ Interfaces

| Interface | Description |
| :--- | :--- |
| `Flyout(Window* pParentWindow)` | Constructs a flyout with the parent window (the anchor control must belong to it) |
| `SetSkinFolder(path)` | Resource folder of the content XML; defaults to the parent window's resource path |
| `bool ShowAt(Control* anchor, const DString& xmlFile, Placement = Bottom)` | Shows the flyout around the anchor; on failure the object is already deleted and must not be accessed |
| `Dismiss()` | Closes the flyout manually (reason kManual) |
| `SetAutoDismiss(bool)` / `IsAutoDismiss()` | Whether click-outside/Esc closes automatically, default true |
| `SetClickOutsideDismiss(bool)` / `IsClickOutsideDismiss()` | Whether clicking outside the flyout closes it, default true (Esc is still controlled by `SetAutoDismiss`); disable it in controlled scenarios so the flyout is not closed when the mouse goes down on an outside button |
| `SetShadowClickThrough(bool)` / `IsShadowClickThrough()` | Whether mouse input over the window shadow passes through to the window below (Windows only), default true |
| `GetVisualRect(rcVisual)` / `IsPointInVisualArea(pt)` | Gets/tests the visual rect of the flyout (screen physical pixels, shadow excluded) |
| `SetFollowAnchor(bool)` / `IsFollowAnchor()` | Whether the flyout follows the anchor, default false. When enabled, the anchor position is checked about every 50ms: the flyout is repositioned when the anchor moves (scrolling/layout changes) keeping the original placement (no flip, clamped into the work area), and when the anchor is scrolled out of the window client area or the scroll container (`ScrollBox`) visual area the flyout window is hidden temporarily (object and open state are kept, no close callback fires) and restored at the new position once the anchor becomes visible again; a press on the scrollbar of the anchor's scroll container counts as a scroll operation and does not dismiss the flyout as an outside click |
| `IsAnchorVisible()` | Tests whether the anchor control is currently visible (not clipped by the window client area or a scroll container) |
| `UpdateAnchorPosition()` | Repositions the flyout according to the anchor's current position (reuses the window and re-triggers the `AttachLayouted` callbacks); returns whether the actual placement changed |
| `SetNoFocus(bool)` / `IsNoFocus()` | Whether to avoid taking focus, default true; when false, focus loss is used to detect outside clicks |
| `SetGap(int)` / `GetGap()` | Gap between the flyout and the anchor (unscaled logical pixels), default 6 |
| `SetAllowFlip(bool)` / `IsAllowFlip()` | Whether flipping to the opposite side is allowed, default true |
| `GetAnchor()` | Returns the anchor control (may be nullptr after close or anchor destruction) |
| `GetPlacement()` | Returns the preferred placement |
| `IsOpen()` | Whether the flyout is open |
| `AttachOpened(callback)` / `AttachClosed(callback)` | Registers opened/about-to-close callbacks with a `CloseReason` argument |
| `static GetActiveFlyout()` | Returns the current active flyout, or nullptr |
| `static DismissActive()` | Dismisses the current active flyout (no-op if none) |

`Placement` enum: `Bottom` (below, start-aligned, default), `BottomEnd` (below, end-aligned), `Top`, `TopEnd`, `Right`, `RightEnd`, `Left`, `LeftEnd`, `BottomCenter`, `TopCenter`, `RightCenter`, `LeftCenter`.

`CloseReason` enum: `kManual` (manual close), `kClickOutside` (click outside / focus loss), `kEscape` (Esc key), `kAnchorLost` (anchor or parent window invalidated: destroyed/hidden/minimized/DPI changed).

### Writing the Content XML

The flyout window itself is created and styled in C++; the caller only provides a **content XML**. Its root is an ordinary `<Window>` with a fixed size fitting the content (shadow and layered window are derived automatically by the framework, which wraps a shadow around it):

```xml
<Window size="240,210" caption="0,0,0,0" use_system_caption="false"
        shadow_type="default" size_box="0,0,0,0">
    <VBox class="flyout" width="240" height="auto">
        <Label class="flyout_title" text="Flyout Title"/>
        <Label class="flyout_description" text="Description text..." margin="0,6,0,10"/>
        <Button class="btn_global_primary" name="flyout_action" text="Primary Action"
                width="stretch" height="30" border_round="4,4"/>
    </VBox>
</Window>
```

Notes:
- The window size is in unscaled logical pixels; make the height large enough for all content (overflow would be painted over the shadow area);
- Name interactive controls with `name` and bind events via `FindControl` after `ShowAt` succeeds;
- The default skin defines 3 classes in global.xml: `flyout` (240-wide card, `bg_window_card` background, `border_window` border, corner radius 8), `flyout_title` (14pt bold title), `flyout_description` (12pt `text_muted` multiline description).

### Usage Example

```cpp
//Called when the anchor button is clicked (clicking the same anchor again closes it)
void ShowFlyout(ui::Control* pAnchor)
{
    ui::Flyout* pActive = ui::Flyout::GetActiveFlyout();
    if (pActive != nullptr) {
        if (pActive->GetAnchor() == pAnchor) {
            pActive->Dismiss();      // Same anchor: toggle off
            return;
        }
        pActive->Dismiss();          // Different anchor: the old flyout closes
    }

    ui::Flyout* pFlyout = new ui::Flyout(this);
    pFlyout->SetSkinFolder(GetResourcePath().ToString());
    //The XML file name is resolved relative to SkinFolder, without a subfolder prefix
    if (!pFlyout->ShowAt(pAnchor, _T("my_flyout.xml"), ui::Flyout::Placement::Bottom)) {
        return;                      // On failure the object is already deleted
    }

    ui::Button* pAction = dynamic_cast<ui::Button*>(pFlyout->FindControl(_T("flyout_action")));
    if (pAction != nullptr) {
        pAction->AttachClick([pFlyout](const ui::EventArgs&) {
            //Do the action, then close the flyout
            pFlyout->Dismiss();
            return true;
            });
    }
}
```

Remarks:
- In no-focus mode, controls inside the flyout still receive clicks, but keyboard focus stays on the parent window; call `SetNoFocus(false)` when text input inside the flyout is required;
- Outside-click detection polls the global mouse button state (Windows only); on non-Windows platforms use the focus mode via `SetNoFocus(false)`;
- When the anchor is nested inside scrollable containers, the accumulated scroll offset is automatically removed, so the flyout always pops at the control's visual position after scrolling;
- When the parent window uses a private color theme via `OpenColorTheme` (e.g. the dark window in the ColorTheme demo), the flyout automatically inherits the same color set without extra setup;
- When the display DPI changes (e.g. moving across monitors), the flyout closes automatically with reason `kAnchorLost` to avoid wrong position/size.

See the controls demo (the "Flyout" group with 4 placement buttons) and the ColorTheme demo for complete examples.

<a name="popover"></a>
## Popover Control (bubble card)

`Popover` is a bubble-card control whose anchor is the trigger element itself. It derives from `Label` (XML node `Popover`) and lives in `duilib/Control/Popover.h`.
After the anchor text is clicked, hovered or focused, a card with a title and a body pops up around it. The semantics follow the Ant Design Popover component.

Difference from Flyout: `Flyout` is a generic overlay that the caller creates and feeds with a whole-window XML; `Popover` wraps "the control is the anchor, the card content is described by properties/APIs, and the lifetime is managed by the control" into a single leaf control.
Difference from Tooltip: a tooltip only shows plain text and follows the mouse; `Popover` is a structured card with a title that can host rich content.

Key features:
- The card can be placed in 12 positions around the anchor (same semantics as Ant Design `placement`); when space is not enough it flips to the opposite side and is clamped into the monitor work area;
- 4 trigger modes: click, hover, focus and manual;
- The card is a separate layered window (`WS_POPUP | WS_EX_LAYERED`, no focus stealing); the anchor window stays interactive and clicking outside the card or pressing Esc dismisses the card;
- The card body is either plain text (`title` / `content`) or a rich-content XML fragment (`content_xml`);
- The card window is released by the framework after it closes; the control holds no pointer and closes the card when the anchor is destroyed or hidden;
- All colors and fonts come from semantic color names, so light and dark themes adapt automatically.

### XML Attributes

Besides the common `Label` attributes (`text`, `text_id`, `font`, `text_align`, `cursor_type`, ...), `Popover` supports:

| Attribute | Default | Type | Function in [Popover.h](../duilib/Control/Popover.h) | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| title | | string | SetTitle | Card title (literal text, optional) |
| title_id | | string | SetTitleId | Localization ID of the card title (wins over `title`) |
| content | | string | SetContent | Card body (literal text, `\n` means a line break, optional) |
| content_id | | string | SetContentId | Localization ID of the card body (wins over `content`) |
| content_xml | | string | SetContentXml | Rich-content XML fragment inserted as children of the card root container |
| trigger | click | string | SetTrigger | Trigger mode: `click` / `hover` / `focus` / `manual` |
| placement | top | string | SetPlacement | Placement: `top` / `top_left` / `top_right` / `bottom` / `bottom_left` / `bottom_right` / `left` / `left_top` / `left_bottom` / `right` / `right_top` / `right_bottom` (underscores are optional; `topLeft` also works) |
| gap | 6 | int | SetGap | Gap between card and anchor (pixels, DPI-scaled); with the pointed arrow shown, this is the distance from the arrow tip to the anchor |
| card_width | 240 | int | SetCardWidth | Card width (pixels, DPI-scaled, minimum 120); the body wraps automatically |
| arrow | true | bool | SetArrow | Whether to draw the pointed arrow aiming at the anchor; the arrow direction follows the placement and turns with the card when it flips |
| auto_dismiss | true | bool | SetAutoDismiss | Whether the card dismisses on outside click / Esc. For `trigger="manual"`, the outside-click behavior is off by default (Esc still follows this attribute); set it explicitly to restore |
| hover_delay | 100 | int | SetHoverDelay | Open delay in ms for `trigger="hover"` after the pointer enters the anchor |
| close_delay | 200 | int | SetCloseDelay | Close delay in ms for `trigger="hover"` after the pointer leaves both anchor and card |

### C++ API

| API | Description |
| :--- | :--- |
| `SetTitle(text)` / `GetTitle()` | Sets/gets the card title (localization ID wins) |
| `SetTitleId(id)` / `GetTitleId()` | Sets/gets the title localization ID |
| `SetContent(text)` / `GetContent()` | Sets/gets the card body (localization ID wins) |
| `SetContentId(id)` / `GetContentId()` | Sets/gets the body localization ID |
| `SetContentXml(xml)` / `GetContentXml()` | Sets/gets the rich-content XML fragment (empty string disables rich content) |
| `SetTrigger(PopoverTrigger)` / `GetTrigger()` | Trigger mode, see `PopoverTrigger` |
| `SetPlacement(PopoverPlacement)` / `GetPlacement()` | Placement, see `PopoverPlacement` |
| `SetGap(int)` / `GetGap()` | Gap between card and anchor (unscaled logical pixels) |
| `SetCardWidth(int)` / `GetCardWidth()` | Card width (unscaled logical pixels, minimum 120) |
| `SetArrow(bool)` / `IsArrow()` | Whether to draw the pointed arrow aiming at the anchor (default `true`) |
| `SetAutoDismiss(bool)` / `IsAutoDismiss()` | Whether outside click / Esc closes the card (outside click is off by default for `trigger="manual"` until this API is called) |
| `SetHoverDelay(int)` / `GetHoverDelay()` | Hover open delay in ms |
| `SetCloseDelay(int)` / `GetCloseDelay()` | Hover close delay in ms |
| `Show()` / `Hide()` / `Toggle()` | Opens/closes/toggles the card (the only entry point for `trigger="manual"`) |
| `IsOpen()` | Whether the card is currently shown |
| `GetCardWindow()` | Returns the card window when shown (`nullptr` otherwise; the card is rebuilt on every open) |
| `FindCardControl(name)` | Finds a control inside the shown card by name, to bind events of buttons/links in the card |
| `AttachOpenChanged(callback, id)` | Listens to the open-state change event |

Enums:
- `PopoverTrigger`: `kClick` (click the anchor to open, click again or click outside to close, default), `kHover` (open on enter, close with a delay after leaving both anchor and card), `kFocus` (open when the anchor gets focus, close on focus loss), `kManual` (only `Show()` / `Hide()` / `Toggle()` apply).
- `PopoverPlacement`: `kTop` (above, horizontally centered, default), `kTopLeft`, `kTopRight`, `kBottom`, `kBottomLeft`, `kBottomRight`, `kLeft` (left, vertically centered), `kLeftTop`, `kLeftBottom`, `kRight`, `kRightTop`, `kRightBottom`.
- `PopoverCloseReason`: `kManual` (closed by API / anchor click / hover leave), `kClickOutside` (clicked outside card and anchor), `kEscape` (Esc pressed), `kAnchorLost` (anchor control or its window became invalid), `kConfirm` (pressed the in-card "OK" button, used by `Popconfirm`), `kCancel` (pressed the in-card "Cancel" button, used by `Popconfirm`).

### Event

`kEventPopoverOpenChanged`: fired when the open state changes. `wParam` is `1` (opened) or `0` (closed); `lParam` is the close reason (`PopoverCloseReason`, 0 when opening).
The same event is also fired when a close is triggered by a button inside the card (the reason is then `kConfirm` (4) or `kCancel` (5)).

Inline XML event:

```xml
<Popover class="popover_trigger" name="anchor" trigger="click" placement="top"
         text="Click me" title="Card title" content="Card body"
         event="popover_open_changed='OnPopoverOpenChanged'"/>
```

C++ binding:

```cpp
pPopover->AttachOpenChanged([](const ui::EventArgs& args) {
    //args.wParam: 1=opened, 0=closed; args.lParam: close reason
    return true;
    });
```

### Skin Classes

The default skin provides 10 classes in `global.xml`:

| Class | Purpose |
| :--- | :--- |
| `popover_trigger` | Anchor appearance (link-colored text, hand cursor; good for "learn more" entries) |
| `popover_anchor` | Anchor appearance as a button (`bg_btn_*` background, 1px `border_btn_*` border, radius 6, 96x28, centered text) |
| `popover_anchor_primary` | Anchor appearance as a filled primary button (derives from `popover_anchor`, 112 wide; matches the Ant Design basic demo) |
| `popover_card` | Card root container (`bg_window_card` background, `border_window` border, radius 8, padding 12) |
| `popover_arrow_up` | Pointed arrow aiming up (16x9, filled with the card background color and stroked with the card border color; includes a 1px overlap that covers the card border line there) |
| `popover_arrow_down` | Pointed arrow aiming down (16x9) |
| `popover_arrow_left` | Pointed arrow aiming left (9x16) |
| `popover_arrow_right` | Pointed arrow aiming right (9x16) |
| `popover_title` | Card title (14px bold, `text_default`) |
| `popover_content` | Card body (14px, `text_muted`, multi-line wrapping, `\n` line breaks) |

The arrow images live in `public/popover/` (`popover_arrow_up.svg`, `popover_arrow_down.svg`, `popover_arrow_left.svg`, `popover_arrow_right.svg`);
their colors are mapped to semantic colors through `svg_replace_colors` (fill -> `bg_window_card`, stroke -> `border_window`), so light and dark themes adapt automatically.
The card window shadow picks `public/shadow/shadow_popover_arrow_{up,down,left,right}.svg` according to the arrow side (`shadow_popover.svg` when the arrow is off):
the shadow body is inset by 8px on that side (matching the arrow band the card reserves), so the shadow body edge coincides with the card edge;
the arrow band then only shows the shadow gradient, with no white solid band and no hard cut between the arrow band and the window shadow band.
The shadow itself still uses blur radius 4, offset 2 and 12/14 margins, tighter than the generic `small_round` shadow.

### Example

```xml
<!-- Click the anchor button to open the card; title and body come from localization IDs -->
<Popover class="popover_anchor" name="popover_click" trigger="click" placement="right"
         text_id="STRID_POPOVER_ANCHOR_CLICK"
         title_id="STRID_POPOVER_TITLE" content_id="STRID_POPOVER_CLICK_CONTENT"/>
```

Rich `content_xml` fragments are easier to build in C++ (quotes must be escaped in an XML attribute):

```cpp
//Card body made of two text lines plus an in-card button ("close from inside")
DString strContentXml;
strContentXml += _T("<VBox width=\"stretch\" height=\"auto\">");
strContentXml += _T("<Label class=\"popover_content\" width=\"stretch\" height=\"auto\" text=\"First line\"/>");
strContentXml += _T("<Label class=\"popover_content\" width=\"stretch\" height=\"auto\" margin=\"0,6,0,0\" text=\"Second line\"/>");
strContentXml += _T("<Button class=\"btn_global\" name=\"popover_close\" width=\"120\" height=\"28\" text=\"Close\"/>");
strContentXml += _T("</VBox>");
pPopover->SetContentXml(strContentXml);
```

```cpp
//Controlled mode: the card is driven by buttons and reports its state
ui::Popover* pPopover = dynamic_cast<ui::Popover*>(FindControl(_T("popover_controlled")));
if (pPopover != nullptr) {
    pPopover->SetTrigger(ui::PopoverTrigger::kManual);
    pPopover->SetContentXml(_T("<Label class=\"popover_content\" text=\"Rich content\" width=\"stretch\" height=\"auto\"/>"));
    pPopover->AttachOpenChanged([](const ui::EventArgs& args) {
        return true;
        });
}

//Close from inside: the card is rebuilt on every open, so bind the in-card button in the open event
ui::Popover* pAnchor = pPopover;
pPopover->AttachOpenChanged([pAnchor](const ui::EventArgs& args) {
    if (static_cast<int32_t>(args.wParam) == 0) {
        return true;
    }
    ui::Button* pCloseBtn = dynamic_cast<ui::Button*>(pAnchor->FindCardControl(_T("popover_close")));
    if (pCloseBtn != nullptr) {
        pCloseBtn->AttachClick([pAnchor](const ui::EventArgs& /*args*/) {
            pAnchor->Hide();
            return true;
            });
    }
    return true;
    });
```

Notes:
- The card XML is generated when it opens, so a language change closes a currently visible card; the next open rebuilds it with the new language;
- The card draws a pointed arrow aiming at the anchor by default (`arrow="true"`): the point sits on the card edge facing the anchor and aims at the anchor center. The arrow is positioned after the flyout layout using the card's actual rect (clamped into the valid range and kept clear of the card corners) and overlaps the card border by 1px to cover the border line there;
  when the card flips to the opposite side because of insufficient space, it is rebuilt for the actual placement so the arrow keeps aiming at the anchor (`arrow="false"` turns the arrow off);
- The card window shadow is tighter than the generic window shadow (12/14 margins); with the arrow visible the card reserves an 8px arrow band on the arrow side, and the shadow area does not intercept the mouse, so the pointer can move from the anchor into the card and keep interacting;
- The hover close decision checks whether the cursor is still inside the anchor or the card's **visual rect** (the window shadow is excluded), so the pointer can move from the anchor into the card and keep interacting; moving out closes it after `close_delay`;
- In no-focus mode, non-Windows platforms cannot detect outside clicks (same limitation as `Flyout`); use `trigger="manual"` or `auto_dismiss="false"` there;
- For `trigger="manual"` (controlled mode) the outside-click close is off by default: otherwise the card would be closed at the moment the mouse goes down on an outside controlled button, and that button's `Click` handler would read a stale (closed) state (making `Toggle()` always open the card and card rebuilds appear ineffective). Set `auto_dismiss="true"` explicitly if outside-click closing is wanted;
- When the anchor sits inside scrollable containers, the card position removes the accumulated scroll offset; the card follows the anchor (`SetFollowAnchor(true)`): when the scroll container scrolls or the anchor moves due to layout changes, the card is repositioned within about 50ms and its arrow keeps pointing at the anchor center (the placement used at open time is kept without flipping; the window is clamped into the work area when space is insufficient); when the anchor is scrolled out of the scroll area (window client area or `ScrollBox` visual area), the card window is hidden temporarily (`IsOpen()` stays `true`) and is restored at the new position once the anchor becomes visible again, so scrolling back and forth never loses the card; pressing or dragging the scrollbar of the anchor's scroll container counts as a scroll operation and does not dismiss the card as an outside click;
- With `trigger="focus"`, clicking an anchor that already holds the keyboard focus still opens the card (clicking an already-focused control does not fire another focus event, so the control opens the card itself when it is focused but not open).

See the controls demo (the "Popover" group mirrors the Ant Design demos: basic usage, three trigger modes, 12 placements, controlled Show/Hide/Toggle, rich content with "close from inside").

<a name="popconfirm"></a>
## Popconfirm Control (confirmation popover card)

`Popconfirm` is the "confirm in place" anchor control; it derives from `Popover` (XML node `Popconfirm`) and lives in `duilib/Control/Popconfirm.h`.
After the anchor is clicked, a card made of "icon + title + description + Cancel/OK buttons" pops up around it; pressing a button closes the card and reports the user's choice to the caller. The semantics follow the Ant Design Popconfirm component.

Difference from Popover: `Popover` shows information (title + body); `Popconfirm` asks for a confirmation, so its card carries a button row and distinguishes "OK" from "Cancel" when closing.
Difference from MessageBoxWnd: `MessageBoxWnd` is a modal, centered dialog; `Popconfirm` is a non-modal overlay attached to the triggering control, so it does not interrupt the user's flow or steal focus.

Key features:
- Inherits all `Popover` capabilities: 12 placements, the pointed arrow, the `click` / `hover` / `focus` / `manual` triggers, following the anchor while it scrolls, suspend/restore when the anchor is scrolled out, and outside-click / Esc dismissal;
- The card body is generated by the control: icon (optional) + title (`title` / `title_id`) + description (`description` / `description_id`) + a right-aligned Cancel/OK button row;
- Pressing "OK" fires `kEventPopconfirmConfirm` and closes the card (`close_on_ok="false"` keeps it open); pressing "Cancel" fires `kEventPopconfirmCancel` and closes the card;
- The close reason is extended with `PopoverCloseReason::kConfirm` (4) / `kCancel` (5), so `kEventPopoverOpenChanged` tells apart "closed by a card button";
- The default button labels come from the framework language IDs `STRID_PUBLIC_STRING_OK` / `STRID_PUBLIC_STRING_CANCEL`, so a language change takes effect automatically.

### XML Attributes

Besides all `Popover` attributes (`trigger`, `placement`, `gap`, `card_width`, `arrow`, `auto_dismiss`, `hover_delay`, `close_delay`, `title`, `title_id`, ...), `Popconfirm` supports:

| Attribute | Default | Type | Function in [Popconfirm.h](../duilib/Control/Popconfirm.h) | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| description | | string | SetDescription | Card description (literal text, `\n` means a line break, optional) |
| description_id | | string | SetDescriptionId | Localization ID of the card description (wins over `description`) |
| icon | warning | string | SetIcon | Icon kind: `warning` / `info` / `success` / `error` / `none` (no icon) |
| ok_text | | string | SetOkText | Literal label of the "OK" button (defaults to the language ID `STRID_PUBLIC_STRING_OK`) |
| ok_text_id | | string | SetOkTextId | Localization ID of the "OK" button (wins over `ok_text`) |
| cancel_text | | string | SetCancelText | Literal label of the "Cancel" button (defaults to the language ID `STRID_PUBLIC_STRING_CANCEL`) |
| cancel_text_id | | string | SetCancelTextId | Localization ID of the "Cancel" button (wins over `cancel_text`) |
| show_cancel | true | bool | SetShowCancel | Whether the "Cancel" button is shown |
| ok_type | primary | string | SetOkType | "OK" button style: `primary` / `default` / `danger` |
| close_on_ok | true | bool | SetCloseOnOk | Whether pressing "OK" closes the card |

### C++ API

| API | Description |
| :--- | :--- |
| `SetDescription(text)` / `GetDescription()` | Sets/gets the card description (localization ID wins) |
| `SetDescriptionId(id)` / `GetDescriptionId()` | Sets/gets the description localization ID |
| `SetIcon(PopconfirmIcon)` / `GetIcon()` | Icon kind, see `PopconfirmIcon` |
| `SetOkText(text)` / `GetOkText()` | Sets/gets the "OK" label (an empty string falls back to the default language ID) |
| `SetOkTextId(id)` / `GetOkTextId()` | Sets/gets the "OK" localization ID |
| `SetCancelText(text)` / `GetCancelText()` | Sets/gets the "Cancel" label (an empty string falls back to the default language ID) |
| `SetCancelTextId(id)` / `GetCancelTextId()` | Sets/gets the "Cancel" localization ID |
| `SetShowCancel(bool)` / `IsShowCancel()` | Whether the "Cancel" button is shown (default `true`) |
| `SetOkType(PopconfirmOkType)` / `GetOkType()` | "OK" button style, see `PopconfirmOkType` |
| `SetCloseOnOk(bool)` / `IsCloseOnOk()` | Whether pressing "OK" closes the card (default `true`) |
| `Confirm()` | Same as pressing "OK": fires `kEventPopconfirmConfirm` and closes the card according to `close_on_ok` |
| `Cancel()` | Same as pressing "Cancel": fires `kEventPopconfirmCancel` and closes the card |
| `AttachConfirm(callback, id)` / `AttachCancel(callback, id)` | Listens to the "OK" / "Cancel" events |
| `Show()` / `Hide()` / `Toggle()` / `IsOpen()` / `GetCardWindow()` / `FindCardControl(name)` / `AttachOpenChanged(...)` | Inherited from `Popover`, same semantics |

Enums:
- `PopconfirmIcon`: `kWarning` (warning-colored circle with an exclamation mark, default), `kInfo` (accent color), `kSuccess` (success color), `kError` (error color), `kNone` (no icon).
- `PopconfirmOkType`: `kPrimary` (accent-filled button, default), `kDefault` (secondary button, same look as "Cancel"), `kDanger` (dangerous operation button, red).

### Event

| Event | Fired when | Arguments |
| :--- | :--- | :--- |
| `kEventPopconfirmConfirm` | The in-card "OK" is pressed, or `Confirm()` is called | none |
| `kEventPopconfirmCancel` | The in-card "Cancel" is pressed, or `Cancel()` is called | none |
| `kEventPopoverOpenChanged` (inherited) | The card opens / closes | `wParam` is `1` / `0`; `lParam` is the close reason (`kConfirm` / `kCancel` when a button triggered it) |

Event order: `kEventPopconfirmConfirm` first, then `kEventPopoverOpenChanged(wParam=0, lParam=kConfirm)`;
so `IsOpen()` still returns `true` inside the confirm handler, which is convenient for a pre-close validation.

Inline XML event:

```xml
<Popconfirm class="popover_anchor" name="delete_btn" placement="top"
            text="Delete" title="Are you sure you want to delete?" description="This cannot be undone."
            icon="error" ok_type="danger" ok_text="Delete"
            event="popconfirm_confirm='OnConfirm' popconfirm_cancel='OnCancel'"/>
```

C++ binding:

```cpp
ui::Popconfirm* pConfirm = dynamic_cast<ui::Popconfirm*>(FindControl(_T("delete_btn")));
if (pConfirm != nullptr) {
    pConfirm->AttachConfirm([](const ui::EventArgs& /*args*/) {
        //the user pressed "OK" (the card is already closed here)
        return true;
        });
    pConfirm->AttachCancel([](const ui::EventArgs& /*args*/) {
        return true;
        });
    //other close paths (outside click, Esc, programmatic close) can be told apart too
    pConfirm->AttachOpenChanged([](const ui::EventArgs& args) {
        if (static_cast<int32_t>(args.wParam) == 0) {
            const ui::PopoverCloseReason reason =
                static_cast<ui::PopoverCloseReason>(static_cast<uint32_t>(args.lParam));
            (void)reason;
        }
        return true;
        });
}
```

### Skin Classes and Icon Resources

The default skin provides 11 classes in `global.xml`:

| Class | Purpose |
| :--- | :--- |
| `popconfirm_icon_warning` | Warning icon (16x16, warning-colored circle + white exclamation mark) |
| `popconfirm_icon_info` | Info icon (accent-colored circle + white letter i) |
| `popconfirm_icon_success` | Success icon (success-colored circle + white check mark) |
| `popconfirm_icon_error` | Error/danger icon (error-colored circle + white cross) |
| `popconfirm_title` | Title (derives from `popover_title`: 14px bold, `text_default`; long titles wrap instead of being cut off with an ellipsis) |
| `popconfirm_description` | Description (derives from `popover_content`, 12px, `text_muted`, multi-line wrapping) |
| `popconfirm_btn` | Button size base (height 28, radius 6, 13px, hand cursor; width fits the label, `min_width=64`) |
| `popconfirm_btn_cancel` | "Cancel" button (secondary colors, derives from `btn_global`; auto width, `min_width=64`) |
| `popconfirm_btn_ok_default` | "OK" button (secondary look, same as "Cancel") |
| `popconfirm_btn_ok_primary` | "OK" button (accent look, derives from `btn_global_primary`; auto width, `min_width=64`) |
| `popconfirm_btn_ok_danger` | "OK" button (danger look, fixed red palette consistent with `btn_global_color_red`) |

The icon resources live in `public/popconfirm/` (`popconfirm_icon_{warning,info,success,error}.svg`);
their colors are mapped to semantic colors through `svg_replace_colors` (circle fill -> `color_warning` / `color_accent` / `color_success` / `color_error`, glyph -> `color_white`), so light and dark themes adapt automatically.
The card frame, shadow and pointed arrow fully reuse `popover_card` / `popover_arrow_*` and the per-side shadows in `public/shadow/`.

### Example

```xml
<!-- Basic usage: a confirmation card; title/description come from localization IDs, labels use the framework defaults -->
<Popconfirm class="popover_anchor" name="confirm_basic" placement="top"
            text_id="STRID_POPCONFIRM_ANCHOR_BASIC"
            title_id="STRID_POPCONFIRM_QUESTION"
            description_id="STRID_POPCONFIRM_DESCRIPTION"/>

<!-- Dangerous operation: red icon + red OK button + custom labels -->
<Popconfirm class="popover_anchor" name="confirm_danger" placement="top"
            text="Delete" title="Are you sure you want to delete this record?" description="This cannot be undone."
            icon="error" ok_type="danger" ok_text="Delete"/>

<!-- Only an "OK" button; the card stays open after OK (the caller closes it) -->
<Popconfirm class="popover_anchor" name="confirm_keep" placement="top"
            text="Submit" title="Confirm submission?" show_cancel="false" close_on_ok="false"/>
```

```cpp
//Controlled usage: an outside button triggers "OK"/"Cancel"
ui::Popconfirm* pConfirm = dynamic_cast<ui::Popconfirm*>(FindControl(_T("confirm_keep")));
if (pConfirm != nullptr) {
    pConfirm->Confirm();   //same as pressing "OK"
    pConfirm->Cancel();    //same as pressing "Cancel"
}
```

See the controls demo (the "Popconfirm" group: basic usage, the four icons plus no icon, OK button styles and no Cancel button, a longer description, keep-open with controlled calls).

Notes:
- `Popconfirm` does not use the inherited `content_xml` (the card body is generated by the control); use `Popover` for rich content, or derive from `Popconfirm` and override `BuildCardBodyXml()`;
- The icon, `show_cancel`, `ok_type` and `close_on_ok` are applied when the card opens, so runtime changes take effect on the next open;
- Buttons size themselves to their label (`width="auto"` + `padding="10,0,10,0"` + `min_width="64"`), so short labels keep a 64px minimum and longer labels (e.g. a localized "Delete") are not clipped; set a fixed width by customizing the skin classes (`popconfirm_btn_cancel` / `popconfirm_btn_ok_*`);
- The card window does not take focus, so "OK"/"Cancel" only react to mouse clicks (keyboard Enter/Esc are not supported; Esc closes the card as a `Popover` with reason `kEscape`).

<a name="avatar"></a>
## Avatar Control (avatar)

Avatar is a circular / rounded-square avatar control (XML node `Avatar`), header `duilib/Control/Avatar.h`.
One control renders image, icon and text avatars with shape clipping and centering; the semantics follow Ant Design's Avatar.

Division of labor: use `Button` for clickable icons with per-state images, `BitmapControl` for a standalone image of any size, and `Label` for rich text.
Avatar only renders an avatar inside a fixed square area and raises no dedicated events (attach `kEventClick` outside if you need clicks).

Key features:
- Shape: `shape="circle"` (default) draws a circle or an ellipse inside the control rect, `shape="square"` draws a rounded square whose radius follows `corner`;
- Size: `size` accepts the `small`(24), `default`/`medium`(32) and `large`(40) presets or a pixel value (e.g. 64); the control applies a fixed square size that scales with the DPI;
- Content priority: `image` (cover fill clipped by the shape) -> `icon` (contained and centered) -> `text`/`text_id` -> empty (background only);
- Text: the font size is derived from the short side percentage (`text_scale`); when the text is too wide the font shrinks first (down to 30% of the initial size) and finally an ellipsis is used;
- Colors: background priority is `color` (explicit) > `bkcolor` (generic attribute) > auto palette (text avatars pick `bg_avatar_1..6` from a text hash) > `bg_avatar`; light and dark themes adapt automatically;
- Localization: `text_id` repaints automatically after a language switch.

### XML attributes

| Attribute | Default | Type | Maps to [Avatar.h](../duilib/Control/Avatar.h) | Description |
| :--- | :--- | :--- | :--- | :--- |
| size | 32 | string | SetSize | Avatar size: `small`(24) / `default` or `medium`(32) / `large`(40) / numeric pixels; also sets the fixed width and height |
| shape | circle | string | SetShape | Shape: `circle` (default) / `square` |
| corner | 8 | int | SetCorner | Corner radius of square avatars (DPI aware) |
| image | | string | SetImage | Avatar image (a full image attribute string such as `file='xxx.png' svg_replace_colors='...'`), filled with cover and clipped |
| icon | | string | SetIcon | Avatar icon (a full image attribute string), contained and centered |
| icon_scale | 50 | int | SetIconScale | Icon edge length as a percentage of the short side (1~100) |
| text | | string | SetText | Text content (wins over `text_id`) |
| text_id | | string | SetTextId | Localization ID of the text content |
| font / font_id | system_regular_14 | string | SetFontId | Font ID (selects the family and bold/italic; the size comes from `text_scale`) |
| text_color | text_avatar | string | SetTextColor | Text color (semantic color name) |
| text_scale | 50 | int | SetTextScale | Font size as a percentage of the short side (1~100) |
| color / avatar_color | | string | SetColor | Avatar background (semantic color name) with the highest priority |
| palette | true | bool | SetAutoPalette | Whether text avatars use the automatic palette (`bg_avatar_1..6`) |

### C++ interface

| API | Description |
| :--- | :--- |
| `SetSize(nSize)` / `GetSize()` | Set/get the avatar size in raw pixels; setting it also updates the fixed width/height and triggers a parent re-layout |
| `SetShape(shape)` / `GetShape()` | Set/get the shape, see `AvatarShape` |
| `SetCorner(nCorner)` / `GetCorner()` | Set/get the square corner radius |
| `SetImage(strImage)` / `GetImage()` | Set/get the avatar image (image attribute string) |
| `SetIcon(strIcon)` / `GetIcon()` | Set/get the avatar icon (image attribute string) |
| `SetIconScale(nPercent)` / `GetIconScale()` | Set/get the icon edge percentage |
| `SetText(text)` / `GetText()` | Set/get the text (`GetText()` returns `text` first, then the resolved `text_id`) |
| `SetTextId(id)` / `GetTextId()` | Set/get the localization ID of the text |
| `SetFontId(fontId)` / `GetFontId()` | Set/get the font ID |
| `SetTextColor(colorName)` / `GetTextColor()` | Set/get the semantic text color name |
| `SetTextScale(nPercent)` / `GetTextScale()` | Set/get the font size percentage |
| `SetColor(colorName)` / `GetColor()` | Set/get the background color (semantic name; empty falls back to the priority chain) |
| `SetAutoPalette(bool)` / `IsAutoPalette()` | Set/get whether text avatars use the auto palette (default `true`) |
| `ClearImageCache()` | Clears the image cache (reloads the avatar image and icon after a theme switch) |
| `GetEstimateImage()` | Returns the image used to estimate the control size (image > icon > base) |

Enums:
- `AvatarShape`: `kCircle` (circle/ellipse, default), `kSquare` (rounded square).

### Skin classes and resources

The default skin provides 10 classes in `global.xml`:

| Class | Purpose |
| :--- | :--- |
| `avatar` | Base style: 32x32, circle, radius 8, 14px font, `text_avatar`, `text_scale=50`, `icon_scale=50`, auto palette |
| `avatar_small` | Small size (24x24) |
| `avatar_large` | Large size (40x40) |
| `avatar_xlarge` | Extra-large size (64x64) |
| `avatar_square` | Rounded square (radius 8) |
| `avatar_large_square` | Rounded square, large (40x40) |
| `avatar_user` | Built-in user icon (SVG glyph color mapped to `text_avatar`, follows the theme) |
| `avatar_user_large` | Built-in user icon, large (40x40) |
| `avatar_photo` | Built-in sample image (demonstrates cover fill and shape clipping for `image`) |
| `avatar_text` | Bold text avatar (`system_bold_14`) |

Semantic colors (defined in the `color_light` / `color_dark` theme `global.xml`):
- `bg_avatar`: default background of text avatars (fallback when the palette is off, also the empty-content background);
- `bg_avatar_1`~`bg_avatar_6`: the six palette colors, chosen by a stable text hash;
- `text_avatar`: the text color inside avatars (`contrast_bg` lists every `bg_avatar*`).

Resources live in `public/avatar/`: `avatar_icon_user.svg` (built-in user icon) and `avatar_picture_demo.svg` (sample image).

### Example

```xml
<!-- Text avatar: auto palette by default, the same text keeps the same color -->
<Avatar class="avatar" text="Zhang Wei"/>

<!-- Large + user icon (icon is contained and centered) -->
<Avatar class="avatar_user_large"/>

<!-- Image avatar: cover fill clipped by the shape -->
<Avatar class="avatar_photo"/>

<!-- Rounded square with a custom radius; an explicit background overrides the palette -->
<Avatar class="avatar_large" shape="square" corner="12" text="A" color="color_accent"/>

<!-- Localized text + icon scaled to 80% of the short side -->
<Avatar class="avatar_large" text_id="STRID_AVATAR_SAMPLE_TEXT"/>
<Avatar class="avatar_large" icon="file='public/avatar/avatar_icon_user.svg'" icon_scale="80"/>
```

```cpp
//Runtime changes: size / shape / text / image / palette toggle
ui::Avatar* pAvatar = dynamic_cast<ui::Avatar*>(FindControl(_T("avatar_dynamic")));
if (pAvatar != nullptr) {
    pAvatar->SetSize(64);                                    //switch to 64x64
    pAvatar->SetShape(ui::AvatarShape::kSquare);             //rounded square
    pAvatar->SetText(_T("Lucy"));                            //text avatar
    pAvatar->SetImage(_T("file='public/avatar/avatar_picture_demo.svg'")); //image wins over text
    pAvatar->SetAutoPalette(false);                          //turn the palette off, fall back to bg_avatar
}
```

See the controls demo (the "Avatar" group: size, shape, content types, auto palette, custom colors, dynamic changes).

Notes:
- Avatars are laid out with a fixed square size, so never set `width="stretch"` / `height="stretch"` on an `Avatar`; for a rectangle (ellipse avatar) set `width`/`height` explicitly (when both `size` and width/height are present, the last one wins);
- Do not set `bkcolor` on the `avatar` skin classes, otherwise it overrides the auto palette (background priority: `color` > `bkcolor` > palette > `bg_avatar`);
- `image` uses cover clipping (keeps the ratio, fills and center-crops); use `icon` (contain) when the whole picture must stay visible;
- Text size is converted to a font zoom percentage from `text_scale`, so it is not limited by the 22px theme font cap; `font` only selects the family and bold/italic;
- `text_id` repaints automatically after a language switch, whereas a literal `text` does not change with the language;
- `size` scales with the DPI, so corners, clipping and text proportions stay identical at 100% / 150% / 200%;
- This is a leaf self-drawn control with no children; `Avatar.Group` (stacked/expandable avatars), `srcSet`, remote URLs and `fallback` are not supported.

## Mask Attributes
Mask (the mask/overlay layer) is a container control derived from `Box` (XML node `Mask`) used to overlay a semi-transparent mask on top of other controls. It covers three typical popup-system scenarios:

- **Modal-dialog background dimming**: the mask fills the whole area and blocks mouse input (default `mouse_enabled=true`), making the controls underneath non-interactive;
- **Onboarding mask**: use `highlight_control` to "punch out" a highlight over a target control while the rest stays semi-transparent; with `click_through="true"`, clicks inside the highlight pass through to the target control to guide the user;
- **Loading overlay**: the mask covers the content area and blocks interaction; you can place any child controls on it (loading animation, hint text, buttons, etc.).

Mask is a container, so any child controls can be placed on top of it. When used as a floating overlay, configure `float="true" width="stretch" height="stretch"` (the built-in `mask` Class already does this) and place it as the last child of its parent (or use `paint_order`) so it is drawn on top and hit-tested first.

| Attribute | Type | Default | Description |
|-----------|------|---------|-------------|
| mask_color | String | semantic color `bg_overlay` | Mask color (semantic color name or color value); empty means no mask fill is drawn |
| highlight_control | String | empty | Name of the control to punch out (highlight), looked up by name across the whole window (the target may be any control outside the Mask); empty means no hole — the whole area is masked |
| highlight_padding | int | 4 | Inset of the highlight rect relative to the highlighted control (DPI-aware) |
| highlight_corner | int | 0 | Corner radius of the highlight rect (DPI-aware) |
| click_through | bool | false | Whether clicks inside the highlight pass through to the control underneath; typically used with `highlight_control` for onboarding |

> Note: `mouse_enabled` (inherited from the container base) controls whether the mask blocks the mouse; the default `true` makes it a modal mask, while `false` means "visual dimming only, mouse not blocked".

### C++ API

| Method | Description |
|--------|-------------|
| `SetMaskColor(strColor)` / `GetMaskColor()` | Set/get the mask color (semantic color name) |
| `SetHighlightControl(strName)` / `GetHighlightControl()` | Set/get the name of the control to punch out |
| `SetHighlightPadding(nPadding)` / `GetHighlightPadding()` | Set/get the highlight inset (DPI-aware) |
| `SetHighlightCorner(nCorner)` / `GetHighlightCorner()` | Set/get the highlight corner radius (DPI-aware) |
| `SetClickThrough(bool)` / `IsClickThrough()` | Set/get whether clicks inside the highlight pass through |
| `Mask::ShowOverWindow(pWindow)` (static) | Convenience API: overlay a full-window, mouse-blocking mask on the given window; returns the mask pointer (or `nullptr` on failure) |
| `Remove()` | Detach this mask from its parent (if the parent auto-destroys children, the object is destroyed right after the call and must not be accessed again) |

### XML example

```xml
<!-- (1) Modal mask: fills the parent and blocks the mouse; a centered card is placed on the mask -->
<Mask class="mask">
    <VBox bkcolor="bg_window_card" border_round="6,6" float="true" halign="center" valign="center"
          width="300" height="170" padding="20,20,20,20">
        <Label text_id="STRID_MASK_MODAL_TITLE" width="stretch" height="auto" font="system_bold_14"/>
        <Button class="btn_global_icon_primary" name="mask_modal_close" text_id="STRID_MASK_CLOSE"
                float="true" halign="center" valign="bottom" width="90" height="30" border_round="3,3"/>
    </VBox>
</Mask>

<!-- (2) Onboarding mask: punch out a highlight over btn_guide_target; clicks inside it pass through -->
<Mask class="mask" highlight_control="btn_guide_target" highlight_padding="6" highlight_corner="6"
      click_through="true">
    <Label text="Click the highlighted button to continue" float="true" halign="center" valign="bottom"
           width="auto" height="auto" margin="0,0,0,60"/>
</Mask>

<!-- (3) Loading overlay: covers the content area and blocks interaction; a loading animation is placed on it -->
<Mask class="mask" visible="false">
    <VBox float="true" halign="center" valign="center" width="220" height="70">
        <Progress class="progress_horizontal" marquee="true" marquee_width="60" height="6"/>
        <Label text="Loading..." width="stretch" height="auto" margin="0,16,0,0" text_align="center"/>
    </VBox>
</Mask>
```

### C++ example

```cpp
// Programmatically overlay a mask on the whole window (default color bg_overlay, blocks the mouse)
ui::Mask* pMask = ui::Mask::ShowOverWindow(this);
if (pMask != nullptr) {
    // Append content: a hint label at the center of the mask
    ui::Label* pLabel = new ui::Label(this);
    pLabel->SetText(_T("Loading..."));
    pLabel->SetFloat(true);
    pLabel->SetHorAlignType(ui::HorAlignType::kAlignCenter);
    pLabel->SetVerAlignType(ui::VerAlignType::kAlignCenter);
    pMask->AddItem(pLabel);

    // Remove when no longer needed (if the parent auto-destroys children, the object is destroyed)
    // pMask->Remove();
}
```

See the controls demo (the "Mask / Overlay" group with three buttons: modal mask / onboarding / loading mask) for a complete example.

## Attributes of RichText
RichText is formatted text whose format is similar to HTML tags; the formatted text starts with `<RichText>` and ends with `</RichText>`.    
Example: <RichText>RichText demo: <a href="URL">text</a></RichText>    
List of supported tags:    
```cpp
   // List of supported tags (compatible with HTML tags):
   // Hyperlink:   <a href="URL" title="tooltip">text</a> (other format tags can be nested inside the link, e.g. <a href="URL"><b>text</b></a>; title is the hover tooltip, and the URL is used when it is not specified)
   // Bold:      <b> </b>
   // Italic:      <i> </i>
   // Strikethrough:      <s> </s>  or <del> </del>  or <strike> </strike>
   // Underline:    <u> </u>
   // Set background color:  <bgcolor color="#000000"> </bgcolor>
   // Set font:    <font face="SimSun" size="12" color="#000000"> (size range is 1~512; out-of-range values are clamped)
   // Line break tag:   <br/>
   // Alias tag:   <span color="#000000"> </span> (equivalent to a <font> that only sets the color)
   // Paragraph:   <p align="left|center|right|justify"> </p> (starts a new line; supports per-paragraph alignment)
   // Headings:    <h1> </h1> ~ <h6> </h6> (font scale 2.0/1.6/1.3/1.1/1.0/0.9, bold, supports the align attribute)
   // Lists:       <li> </li> inside <ul> </ul> / <ol> </ol> (a bullet is added before each item)
   // Superscript/subscript:   <sup> </sup> / <sub> </sub> (smaller font, shifted up/down)
   // Horizontal rule: <hr color="#000000"/> (occupies a full line; color is optional)
   // Inline image: <img src="resource path" width="width" height="height"/> (width/height are pixels at 96 DPI; omit them to use the original image size; the image bottom is aligned to the text baseline, and the line height grows when the image is taller than the text)
```
Unknown tags are ignored, but their inner text content is still preserved and displayed.
Tag names are case-insensitive (e.g. `<B>`, `<Font>` and `<richtext>` are all accepted), and the values of the `align` attribute are case-insensitive too.
When `word_wrap="false"` (no automatic wrapping), text exceeding the control width is handled according to `text_overflow`: an ellipsis is shown by default (or the text is clipped when it is `clip`).
See also the controls demo: the "Open test page" button in the "RichText layout sample" card opens a dedicated
test page (`examples/controls/RichTextForm`, layout `controls/rich_text.xml`) that covers every attribute and
interaction of this control (inline formats, links and tooltips, paragraphs and block tags, layout control,
inline images, text selection, and the runtime APIs).
Block-level tags (`<p>`/`<h1>`~`<h6>`/`<ul>`/`<ol>`/`<li>`/`<hr>`) start a new line before the block; after such a block ends, inline content that follows also starts a new paragraph.

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| text_align | "left,vcenter" | string | Horizontal and vertical alignment of the text, optional values: left, right, hcenter, center, justify, top, vcenter, bottom, separated by commas, e.g. "hcenter,vcenter" ("center" is equivalent to "hcenter"; "justify" stretches all lines except the last line of each paragraph; `textalign` is an accepted alias; vertical alignment defaults to center, consistent with Label) |
| text_padding |  | rect | Text padding, e.g. "2,2,2,2" |
| font | | string | Font ID |
| text_color | | string | Default text color |
| replace_brace | true | bool | When setting the text attribute, whether to allow replacing '{' with '<' and '}' with '>'; this attribute must be placed before the text attribute to take effect, e.g. replace_brace="false" means replace is disabled |
| text | | string | Set the formatted text content, where '{' can be used instead of '<' and '}' instead of '>', thus avoiding escape characters and making it easier to read |
| text_id | | string | Set the formatted text content ID, where the corresponding content allows using '{' instead of '<' and '}' instead of '>', thus avoiding escape characters and making it easier to read |
| trim_policy | "all" | string | Set the text trim policy: "all" trims the leading/trailing whitespace of each text node while keeping one space between words (also across nodes); "none" leaves the text untouched; "keep_one" collapses consecutive whitespace into one space. Carriage returns and line feeds are replaced with spaces, while TAB ("\t") is preserved for tab-stop alignment (each tab stop is 4 standard character widths). This attribute takes effect when parsing the text/text_id content, so it must be placed before the text/text_id attribute. If the formatted text fails to parse, it falls back to plain text so the content is not lost |
| default_link_font_color | | string | Hyperlink: normal text color value |
| hovered_link_font_color | | string | Hyperlink: Hover state text color value |
| pressed_link_font_color | | string | Hyperlink: pressed state text color value |
| visited_link_font_color | | string | Hyperlink: visited state text color value (links that have been clicked) |
| link_font_underline | true | bool | Hyperlink: whether to use underlined font (when true, the normal state is always underlined; when false, the normal state is not underlined, but hover/pressed states still draw an underline as clickable feedback) |
| row_spacing_mul | 1.0 | float | Line spacing multiple, e.g. 1.5 means 1.5x line spacing |
| row_spacing_add  |0    | float  | Line spacing additional amount: a fixed additional pixel value (default is usually 0), used to add a fixed offset (pixels) on top of proportional adjustment|
| letter_spacing | 0 | float | Letter spacing (pixels): when greater than 0, text is drawn glyph by glyph; 0 uses the font default spacing |
| text_indent | 0 | int | First-line indent (pixels), applies only to the first line of each paragraph |
| paragraph_spacing | 0 | int | Paragraph spacing (pixels), additional spacing between `<p>`/`<h1>`~`<h6>`/`<ul>`/`<li>`/`<hr>` blocks |
| max_lines | 0 | int | Maximum number of displayed lines; 0 means unlimited; overflow is handled according to text_overflow |
| text_overflow | "ellipsis" | string | Overflow handling: "ellipsis" appends an ellipsis at the end of the line; "clip" clips the text directly. Overflow includes two cases: exceeding the max_lines limit, and a single line exceeding the control width when word_wrap="false" |
| word_wrap | true| bool | Whether to automatically wrap; if false, line breaks only occur at the `<br/>` tag, and text exceeding the control width is handled according to text_overflow (an ellipsis is shown by default) |
| selection_bg_color | | string | Background color of the selected text while dragging with the mouse, e.g. "#660099FF" (AARRGGBB); a default light blue is used when not set |
| enable_text_select | true | bool | Whether text can be selected by dragging with the mouse |

Content runtime APIs: `SetText`/`SetTextId` (set formatted text / text ID), `Clear` (clear the content),
`AppendText` (append rich text, optionally with an immediate redraw), `AppendTextSlice` (append one parsed
text slice; pass `bRedraw=false` for batch appends and call `Redraw()` once at the end), `ToString` (emit
formatted text that can be parsed again, including attributes such as the link `title` and paragraph `align`).

Link runtime APIs: `SetLinkColor` (set normal/hovered/pressed/visited link colors), `GetLinkCount`/`GetLinkUrl`/`GetLinkRect` (query the count, URL and hit rectangle by link index).
Link accessibility APIs: `GetLinkTitle` (returns the link tooltip, falling back to the URL), `GetHoveredLinkIndex`/`GetFocusedLinkIndex` (index of the hovered/focused link, useful for showing the current link in a status bar).
Links support keyboard focus with Tab/Shift+Tab and activation with Enter; hovering/leaving a link dispatches `kEventLinkHover`/`kEventLinkLeave`, and the context menu supports "Copy link address".
Link tooltips are shown only when the link sets a `title`, or when the link text differs substantially from its URL (the comparison ignores `http://`, `https://`, `www.` and a trailing `/`), avoiding meaningless tooltips on hover.

Text selection APIs: `HasSelection` (whether any text is selected), `GetSelectedText` (returns the selected text, with line breaks normalized to "\r\n"), `CopySelectedText` (copy to clipboard), `SelectAll`, `ClearSelection`, `SetEnableTextSelect`/`IsEnableTextSelect`.
Press and drag the left mouse button on a non-link area to select text (across lines, wrapped lines, and mixed with alignment and inline images); when the control has focus, `Ctrl+A` selects all and `Ctrl+C` copies. The selected text is highlighted per line with a translucent background aligned to individual characters.

The theme provides two optional style classes: `rich_text` (link normal/hover/pressed/visited colors and underline, the default behavior) and `rich_text_paragraph` (inherits `rich_text`, uses a larger line spacing and text padding with word wrap enabled, suitable for paragraph text). Both can be adjusted in `themes/<theme>/global.xml`.

The RichText control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of RichTextBox
RichTextBox and RichText are classes based on the same template; please refer to the `RichText` attributes.    
The RichTextBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of RichTextHBox
RichTextHBox and RichText are classes based on the same template; please refer to the `RichText` attributes.    
The RichTextHBox control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of RichTextVBox
RichTextVBox and RichText are classes based on the same template; please refer to the `RichText` attributes.    
The RichTextVBox control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

## Attributes of Split
The splitter control can change the width or height of the left/right or top/bottom controls by dragging the splitter. Application method:     
If placed in a horizontal layout (HLayout), drag left and right.    
If placed in a vertical layout (VLayout), drag up and down.    

When dragging, the fixed width or fixed height of the two visible (non-float) sibling controls adjacent to the splitter in the same parent container is adjusted:
- When both controls have fixed sizes, their total size stays unchanged, and neither control exceeds its own `min_width`/`max_width` (`min_height`/`max_height`);
- When only one of them is stretch type, only the other control is adjusted, and the stretch control is sized by the parent container automatically;
- When both controls are stretch type, the left (top) control is converted to a fixed size when the mouse is pressed, after which dragging works normally.

If the parent container's layout is not `HLayout` or `VLayout`, dragging is not supported and no resize cursor is shown. The `size_we`/`size_ns` cursor is shown on mouse enter only when the control is enabled and the adjacent controls meet the drag conditions; otherwise the default cursor is restored.

Drag-related events (`wParam` is the left/top control, `lParam` is the right/bottom control, both may be `nullptr`):

| Event | When it is fired | Recommended attach function | Notes |
| :--- | :--- | :--- | :--- |
| kEventSplitDragBegin | When dragging starts (mouse button pressed and drag conditions met) | AttachSplitDragBegin | Always paired with `kEventSplitDragEnd`; can be used to pause UI refreshes |
| kEventSplitDraged | After the control sizes change during dragging | AttachSplitDragged | Can be used to save the layout in real time |
| kEventSplitDragEnd | When dragging ends (mouse button released or the window loses focus) | AttachSplitDragEnd | Can be used to refresh the UI and persist sizes |

`AttachSplitDragged` is the recommended spelling (`AttachSplitDraged` is kept for compatibility with old code). Even if no size changes, one `kEventSplitDragBegin` and one `kEventSplitDragEnd` are fired after dragging starts.

When the `double_click_reset` attribute is `true`, double-clicking the splitter restores both adjacent controls to the sizes they had before the first drag: the splitter records the sizes of the two controls before the first drag starts (including fixed value, stretch and auto types) and restores them by their original type and value on double click, then re-layouts. Dragging can continue afterwards, and double-clicking again still restores the sizes from before the first drag. This attribute defaults to `false` so that scenarios handling double-click themselves (such as `ListCtrlHeader`) are not affected.

Reset is animated by default with a short size transition (ease-out, fast then slow). The duration is controlled by the `reset_anim` attribute in milliseconds (default `150`; `0` disables the animation and resets immediately). During the animation both controls are temporarily driven as fixed sizes, and their original fixed/stretch/auto types are restored when the animation finishes; if the user presses the mouse to start a new drag or presses an arrow key to adjust the size before the animation ends, the animation stops immediately and the drag/keyboard operation takes over. When the final size cannot be predicted (for example, there is only one control and it is restored to stretch type), the animation is skipped and the reset is applied immediately.

The `drag_threshold` attribute sets the drag threshold: after the mouse button is pressed, sizes are adjusted only when the pointer has moved along the layout direction (horizontal for left/right dragging, vertical for up/down dragging) by more than the threshold, which prevents accidental size changes caused by slight mouse jitter. The threshold is expressed in 96 DPI logical pixels and is scaled by the current DPI automatically (for example, at 175% scaling a threshold of 2 corresponds to about 4 physical pixels). It defaults to `2`; setting it to `0` disables the threshold (sizes follow the mouse immediately after pressing). Once the threshold is exceeded, the full mouse offset is applied for the rest of the drag until the button is released.

The `left_top_ctrl_name` / `right_bottom_ctrl_name` attributes explicitly specify the names of the two controls to resize (looked up within the same window). When empty, the left/top side uses the visible control preceding the splitter in the same parent container, and the right/bottom side uses the following one; when a name is set, the named control is resized instead, which allows resizing across containers (the splitter and the target control do not share the same parent). The drag direction is still determined by the layout of the splitter's parent container (`HLayout` for left/right dragging, `VLayout` for up/down dragging), and the target controls must be resized along the same direction. If the named control does not exist, is invisible or is not a valid target, that side is treated as having no target control.

Once the splitter has focus (it takes focus automatically on mouse down), keyboard operation is supported: use `←` / `→` in a horizontal layout and `↑` / `↓` in a vertical layout to fine-tune the sizes of both controls, by `keyboard_step` 96 DPI logical pixels per press (default `10`, scaled by the current DPI); hold `Shift` for a large step (10 times the step). Setting the `keyboard_step` attribute to `0` disables keyboard operation. Keyboard adjustment fires the `kEventSplitDraged` event but not the drag begin/end events.

When `drag_size_tip` is `true`, a floating tooltip is shown near the middle of the splitter while dragging with the mouse, displaying the current size of the control being adjusted along the layout direction in real time (in 96 DPI logical pixels, the same unit used in XML). In a horizontal layout the tooltip appears to the right of the splitter; in a vertical layout it appears below the splitter. When there is not enough space it moves to the other side and is always kept inside the parent container. The tooltip is hidden automatically when the mouse button is released, the window loses focus, or the attribute is set to `false`. It defaults to `false` (no tooltip) and is not shown for keyboard adjustments.

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| enable_split_single | false | bool | Whether to allow adjusting its width when there is only one control |
| double_click_reset | false | bool | Whether double-clicking the splitter restores both adjacent controls to the sizes they had before the first drag |
| reset_anim | 150 | int | Duration of the double-click reset transition animation in milliseconds; 0 disables the animation and resets immediately |
| drag_threshold | 2 | int | Drag threshold (96 DPI logical pixels); sizes are adjusted only after the mouse moves farther than this distance; 0 disables the threshold |
| drag_size_tip | false | bool | Whether to show a tooltip with the current size near the splitter while dragging with the mouse |
| left_top_ctrl_name | | string | Name of the left/top target control (looked up in the same window); when empty, the preceding visible control in the same parent container is used |
| right_bottom_ctrl_name | | string | Name of the right/bottom target control (looked up in the same window); when empty, the following visible control in the same parent container is used |
| keyboard_step | 10 | int | Size adjustment per arrow-key press during keyboard operation (96 DPI logical pixels); 0 disables keyboard operation; Shift + arrow key uses 10 times the step |

The Split control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of SplitBox
SplitBox and Split are implemented with the same template; for available attributes, please refer to the `Split` attributes.    
The SplitBox control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of TabCtrl
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| selected_id | | int | Default selected child item |
| tab_box_name| | string | Name of the bound TabBox control; after binding, when the TabCtrl's selected item changes, the TabBox's selected item changes accordingly |
| drag_order  | true | bool | Whether to support drag to adjust order (within the same tab); enabled by default. This is the tab-bar-level master switch; a tab item can only be dragged when its own `drag_order` is also enabled |
| drag_out_id | 0 | int | Whether to support drag-out of this container: if not 0, dragging out is supported; otherwise it is not (dragged out to a container whose drop_in_id == drag_out_id)|
| drop_in_id | 0 | int | Whether to support drag-and-drop into this container: if not 0, dragging in is supported; otherwise it is not (dragged in from a container whose drag_out_id == drop_in_id)|
| selected_tab_item_outline_width  | 0 | float  | Width of the outer outline of the selected tab item |
| selected_tab_item_outline_color  |   | string | Color of the outer outline of the selected tab item |
| tab_ctrl_bottom_line_height      | 0 | float  | Height of the bottom line of the tab bar (this line is not drawn in the selected tab area, but drawn in other areas) |
| tab_ctrl_bottom_line_color       |   | string | Set the color of the bottom line of the tab bar |
| selected_tab_item_show_bg | true | bool | Whether to draw the background of the selected tab; `false` disables the selected background (usually used together with the bottom indicator) |
| selected_tab_item_indicator_width | 0 | string | Width of the bottom indicator of the selected tab: a number means a fixed width (not DPI-scaled); `auto` makes it follow the title text width; `0` disables the indicator |
| selected_tab_item_indicator_height | 3 | float | Height of the bottom indicator of the selected tab (not DPI-scaled) |
| selected_tab_item_indicator_color |   | string | Color of the bottom indicator of the selected tab; empty disables the indicator |
| selected_tab_item_indicator_animation | true | bool | Whether the indicator uses a position/width interpolation animation when the selection changes; when off it jumps immediately |
| selected_tab_item_indicator_animation_duration | 200 | int | Duration of the indicator sliding animation in milliseconds (0–2000); `0` disables the animation |
| tab_ctrl_bottom_line_mode | auto | string | Break policy of the bottom line at the selected tab: `auto` (breaks when a selected background is drawn) / `break` (always breaks) / `full` (always continuous) |
| tab_ctrl_orientation | horz | string | Layout direction of the tab bar: `horz` (horizontal, default) / `vert` (vertical). In vertical mode, tabs are on the left and the content area on the right, and the selected-item outline and divider are automatically adapted to the right side |
| overflow_scroll | true | bool | Whether to enable overflow scrolling: when the total tab width (horizontal) or total height (vertical) exceeds the visible area, a scrollbar is shown automatically. The scrollbar floats above child controls and does not take up layout space; dragging a tab near the visible edge auto-scrolls |
| overflow_buttons | true | bool | Whether to show scroll arrow buttons at both ends of the tab bar (left/right, or top/bottom in vertical mode) when tabs overflow. Clicking them scrolls by one visible page. When enabled, the floating scrollbar is hidden (the two are mutually exclusive); the scroll position is still maintained by the internal scrollbar object |
| wheel_switch | false | bool | Whether the mouse wheel switches tabs: rolling the wheel selects the previous/next tab. Defaults to `false`, so the wheel scrolls the tab bar |
| middle_click_close | true | bool | Whether middle-click closes a tab: middle-clicking a tab sends `kEventTabClose` (the tab is not removed automatically) |
| drag_insert_color | #FF2D7FF9 | string | Color of the insertion indicator line shown while drag-reordering; empty means the line is not drawn |
| tab_item_justify | false | bool | Whether tabs fill the bar evenly: when `true`, each tab gets an equal share of the available width (or height in vertical mode), and the scrollbar is disabled; the item's `min_width`/`max_width` can further constrain the size |
| new_tab_button | false | bool | Whether to show a "new tab" button ("+") at the end of the tab bar. Clicking it sends `kEventTabNew`; the tab is not created automatically |

**Corresponding C++ interfaces:** `SetSelectedTabItemShowBg`/`IsSelectedTabItemShowBg`, `SetSelectedTabItemIndicatorWidth`/`GetSelectedTabItemIndicatorWidth`, `SetSelectedTabItemIndicatorAutoWidth`/`IsSelectedTabItemIndicatorAutoWidth`, `SetSelectedTabItemIndicatorHeight`/`GetSelectedTabItemIndicatorHeight`, `SetSelectedTabItemIndicatorColor`/`GetSelectedTabItemIndicatorColor`, `SetEnableIndicatorAnimation`/`IsEnableIndicatorAnimation`, `SetIndicatorAnimationDuration`/`GetIndicatorAnimationDuration`, `SetTabCtrlBottomLineMode`/`GetTabCtrlBottomLineMode`, `SetTabCtrlOrientation`/`GetTabCtrlOrientation`, `SetEnableOverflowScroll`/`IsEnableOverflowScroll`, `SetEnableOverflowButtons`/`IsEnableOverflowButtons`, `SetEnableWheelSwitch`/`IsEnableWheelSwitch`, `SetEnableMiddleClickClose`/`IsEnableMiddleClickClose`, `SetDragInsertColor`/`GetDragInsertColor`, `SetTabItemJustify`/`IsTabItemJustify`, `SetEnableNewTabButton`/`IsEnableNewTabButton`, `GetSelectedTabItem`/`SetSelectedTabItem`, `GetTabItemAt`, `AddTabItemToEnd`, `SelectNextTab`/`SelectPrevTab`.

**Interaction and events:**
- When the selected tab changes, it is automatically scrolled into view (keyboard/programmatic selection never lands outside the visible area).
- Keyboard: `Ctrl+Tab` selects the next tab, `Ctrl+Shift+Tab` selects the previous tab, and `Ctrl+1`–`Ctrl+9` select the tab at that index. Arrow keys/PageUp/PageDown/Home/End keep the `ListBox` behavior.
- Two-way synchronization with `TabBox`: when `tab_box_name` is bound, TabCtrl selection changes are synced to TabBox, and `TabBox::SelectItem` is also synced back to TabCtrl (re-entrancy protection prevents infinite loops).
- `kEventTabClose` (WPARAM is the tab index): sent when the close button is clicked or a tab is middle-clicked. TabCtrl only sends the request and does not remove the tab; removal is up to the business layer.
- `kEventTabNew`: sent when the "new tab" button is clicked. TabCtrl does not create the tab automatically.
- Focus rect: TabCtrl defaults to `show_focused_rect="false"` (no focus rect is drawn by default). Set it to `true` to enable it; when focus is inside the tab bar (including tab items/close button), the focus rect is drawn on the selected tab, and its color comes from `focused_rect_color`. TabCtrl itself does not draw a focus rect around the whole bar, so it never overlaps the selected indicator.
- Selected + hover: hovering an already selected tab still overlays the hover background, and `selected_hovered_title_color` of the tab item can change the title color.

```cpp
// Listen for close requests: the business layer decides whether to remove the tab
pTabCtrl->AttachTabClose([pTabCtrl](const ui::EventArgs& msg) {
    pTabCtrl->RemoveItemAt((size_t)msg.wParam);
});
pTabCtrl->AttachTabNew([](const ui::EventArgs&) {
    // Create and append a new tab
});
```

The TabCtrl control inherits the `ListBox` attributes. For more available attributes, please refer to the `ListBox` attributes.

## Attributes of TabCtrlItem
| Attribute name | Default value | Parameter type | Purpose |
| :---     | :---   | :---     | :--- |
| tab_box_item_index | | int | Index number of the bound TabBox child item (i.e. clicking this tab switches to the TabBox page with this index number) |
| title | | string | Title text of the tab page |
| title_id | | string | Title text ID of the tab page (for multilingual support) |
| title_class | | string | Class value of the title text resource attribute of the tab page |
| title_color | | string | Title text color in the normal state (empty means no override; the original color is kept) |
| hovered_title_color | | string | Title text color in the hovered/pressed state (empty uses the normal-state color) |
| selected_title_color | | string | Title text color in the selected state (empty uses the normal-state color) |
| selected_hovered_title_color | | string | Title text color in the "selected and hovered" state (empty uses the selected-state color) |
| disabled_title_color | | string | Title text color in the disabled state (empty means no override) |
| selected_title_font | | string | Font ID used by the title in the selected state (e.g. `system_bold_12`); empty uses the font from `title_class` |
| icon | | string | Icon resource string of the tab page |
| icon_class | | string | Class value of the icon resource attribute of the tab page |
| close_button_class | | string | Class value of the close button resource attribute of the tab page |
| line_class | | string | Class value of the divider resource attribute of the tab page |
| selected_round_corner | | size | Rounded corner size of the tab page in selected state|
| hovered_round_corner | | size | Rounded corner size of the tab page in hovered state|
| hovered_padding | | UiPadding | Padding of the background color of the tab page in hovered state|
| auto_hide_close_button | false | bool | Whether the close button is automatically hidden|
| close_button_show_mode | auto | string | Close button show policy: `auto` (follows `auto_hide_close_button`: visible when selected or hovered) / `hover` (only while hovered; not always shown on the selected tab; good for indicator style) / `always` |
| closable | true | bool | Whether the tab is closable: when `false`, the close button is hidden and middle-clicking the tab does not send a close request |
| drag_order | true | bool | Whether the tab supports drag to reorder (within the same tab bar); it also requires the TabCtrl's `drag_order` master switch to be on. While the tab is fixed this switch is temporarily disabled, and it is restored from this value when the tab is unfixed (`SetFixed(false)`) |
| fixed | false | bool | Whether the tab is a fixed tab: a fixed tab cannot be dragged, cannot be a drop target, and shows no close button; multiple fixed tabs always stay at the front of the tab bar, forming a "fixed block" (normal tabs can only move after the fixed block and cannot cross it)|
| badge_count | 0 | int64 | Badge count: shows the badge when greater than 0, automatically hidden when less than or equal to 0; the badge control is not created unless badge_class is set |
| badge_max_count | 99 | int64 | Badge count limit; when exceeded, "limit+" is displayed (e.g. "99+") |
| badge_dot | false | bool | Badge dot mode: true for a plain dot without digits; should be used together with badge_class or the badge attribute |
| badge_class | | string | Class value of the badge control (e.g. `tab_ctrl_item_badge`); the badge control is not created when empty |
| badge_float | false | bool | Whether the badge floats at the top-right corner of the tab (`float=true`, right/top aligned) instead of taking title layout width; useful for long titles or fixed narrow tabs |

**Notes:**
- TabCtrlItem has built-in badge support: specify a `Badge`-based Class via `badge_class`, then configure the display with `badge_count`/`badge_dot`/`badge_max_count`. Without `badge_class`, badge attributes only store values and no Badge child control is created.
- The default skin defines `tab_ctrl_item_badge` (count badge, height 16, white text on red background) and `tab_ctrl_item_badge_dot` (dot badge, 8x8) in global.xml, already attached to `badge_class` of `tab_ctrl_item`.
- With `badge_float="true"` the badge floats at the top-right corner and does not participate in the title flow layout, so it is not clipped by long titles or narrow tabs; the default skin also provides `tab_ctrl_item_badge_float`.
- The badge child control does not handle mouse events (`mouse_enabled="false"`), so it does not block tab clicks.

**Corresponding C++ interfaces:** `SetTitleColor`/`GetTitleColor`, `SetHoveredTitleColor`/`GetHoveredTitleColor`, `SetSelectedTitleColor`/`GetSelectedTitleColor`, `SetSelectedHoveredTitleColor`/`GetSelectedHoveredTitleColor`, `SetDisabledTitleColor`/`GetDisabledTitleColor`, `SetSelectedTitleFont`/`GetSelectedTitleFont`, `SetBadgeCount`/`GetBadgeCount`, `SetBadgeMaxCount`/`GetBadgeMaxCount`, `SetBadgeDot`/`IsBadgeDot`, `SetBadgeClass`/`GetBadgeClass`, `SetBadgeFloat`/`IsBadgeFloat`, `SetCloseButtonShowMode`/`GetCloseButtonShowMode`, `GetBadgeControl`, `SetEnableDragOrder`/`IsEnableDragOrder` (`IsEnableDragOrder` is overridden: it also requires the TabCtrl's `drag_order` master switch to be on).

**XML example:**

```xml
<TabCtrl class="tab_ctrl" width="stretch" height="36">
    <!-- Count badge (count=5) -->
    <TabCtrlItem class="tab_ctrl_item" title="Messages" badge_count="5"/>
    <!-- Overflow badge (shows "99+") -->
    <TabCtrlItem class="tab_ctrl_item" title="Notifications" badge_count="120"/>
    <!-- Dot badge (use the dedicated dot Class) -->
    <TabCtrlItem class="tab_ctrl_item" title="Feed" badge_class="tab_ctrl_item_badge_dot" badge_dot="true"/>
    <!-- No badge -->
    <TabCtrlItem class="tab_ctrl_item" title="Settings"/>
</TabCtrl>
```

Updating the badge dynamically in C++:

```cpp
ui::TabCtrlItem* pTabItem = dynamic_cast<ui::TabCtrlItem*>(pWindow->FindControl(_T("tab_msg")));
if (pTabItem != nullptr) {
    pTabItem->SetBadgeCount(pTabItem->GetBadgeCount() + 1);   // Unread +1
    pTabItem->SetBadgeCount(0);                               // Reset to zero, the badge is hidden automatically
}
```

**Vertical tab bar, fixed tabs and overflow scrolling:**

```xml
<!-- Vertical tab bar: tabs on the left, content area on the right; the selected-item outline and divider adapt to the right side automatically -->
<TabCtrl class="tab_ctrl" tab_ctrl_orientation="vert" width="160" height="stretch">
    <!-- Fixed tabs: always at the front, not draggable, no close button -->
    <TabCtrlItem class="tab_ctrl_item" title="Home" fixed="true"/>
    <TabCtrlItem class="tab_ctrl_item" title="Favorites" fixed="true"/>
    <!-- Normal tabs: draggable to reorder, but cannot cross the front fixed block -->
    <TabCtrlItem class="tab_ctrl_item" title="Messages" badge_count="5"/>
    <TabCtrlItem class="tab_ctrl_item" title="Settings"/>
</TabCtrl>

<!-- Horizontal tab bar + overflow scrolling: a scrollbar appears automatically when there are too many tabs -->
<TabCtrl class="tab_ctrl" overflow_scroll="true" width="stretch" height="36">
    <TabCtrlItem class="tab_ctrl_item" title="Tab1"/>
    <TabCtrlItem class="tab_ctrl_item" title="Tab2"/>
    <TabCtrlItem class="tab_ctrl_item" title="Tab3"/>
    ...
</TabCtrl>
```

- `tab_ctrl_orientation="vert"` switches the tab bar to a vertical layout (internally uses `VLayout`; the selected-item outline and divider adapt to the right side automatically).
- `fixed="true"` tabs form the front "fixed block": they cannot be dragged, cannot be drop targets, and show no close button; normal tabs can only move after the fixed block and cannot cross it; fixed tabs always stay at the front of the tab bar (even when appended via `AddItem`, they are inserted at the end of the fixed block).
- `overflow_scroll="true"` (default) shows a scrollbar automatically when the total tab size exceeds the visible area. The scrollbar floats above child controls and does not take up layout space; dragging a tab near the visible edge auto-scrolls.

**Prerequisite for overflow: tab items need a definite width**

The default skin's `tab_ctrl_item` class does not define `width`, and the control base class defaults to `stretch`
(see the `PlaceHolder` constructor). Tab items are therefore **divided equally to fill** the tab bar — in that case the
content width never exceeds the visible width no matter how many tabs exist, so the scrollbar never appears.
To make overflow scrolling work, give each tab item a definite width (e.g. `width="96"`) or let it size to its content (`width="auto"`).

- Horizontal overflow: `TabCtrl` width < sum of tab item widths.
- Vertical overflow: `TabCtrl` height < sum of tab item heights (with `tab_ctrl_orientation="vert"`, `SetTabCtrlOrientation` enables the vertical scrollbar automatically).

```xml
<!-- Horizontal overflow: tab bar is 300 wide, items are 96 wide, overflow starts at the 4th tab -->
<TabCtrl class="tab_ctrl" width="300" height="36" overflow_scroll="true">
    <TabCtrlItem class="tab_ctrl_item" title="Tab1" width="96"/>
    ...
</TabCtrl>
```

**Fixed block positioning rules** (also honored when toggling at runtime via `SetFixed`):

- The fixed block is always a contiguous range at the front of the tab bar; if the XML does not list fixed tabs first, they are normalized during initialization (their relative order is preserved).
- Calling `TabCtrlItem::SetFixed(true)` at runtime moves that tab to the end of the fixed block; `SetFixed(false)` moves it to the first position after the fixed block.
- Insertion and moving are constrained: `AddItem` inserts fixed tabs at the end of the fixed block and normal tabs at the end; `AddItemAt`/`SetItemIndex` only allow fixed tabs within `[0, fixed count]` and normal tabs within `[fixed count, item count]`.

```cpp
ui::TabCtrl* pTabCtrl = dynamic_cast<ui::TabCtrl*>(pWindow->FindControl(_T("tab_ctrl")));
if (pTabCtrl != nullptr) {
    // Toggle fixed: the tab moves to the corresponding block boundary automatically
    ui::TabCtrlItem* pItem = dynamic_cast<ui::TabCtrlItem*>(pTabCtrl->GetItemAt(0));
    if (pItem != nullptr) {
        pItem->SetFixed(true);
    }
    const size_t nFixedCount = pTabCtrl->GetFixedItemCount();   // number of fixed tabs
}
```

**Bottom indicator (Ant Design Tabs style):**

The default skin provides this style in `global.xml`: `tab_ctrl_indicator` (tab bar), `tab_ctrl_item_indicator` (tab item) and `tab_ctrl_item_indicator_title` (tab title). Combine them directly:

```xml
<TabCtrl class="tab_ctrl tab_ctrl_indicator" tab_box_name="main_view_tab" selected_id="0">
    <TabCtrlItem class="tab_ctrl_item tab_ctrl_item_indicator" title="Box" width="47" tab_box_item_index="0"/>
    <TabCtrlItem class="tab_ctrl_item tab_ctrl_item_indicator" title="HBox" width="56" tab_box_item_index="1"/>
    <TabCtrlItem class="tab_ctrl_item tab_ctrl_item_indicator" title="VBox" width="55" tab_box_item_index="2"/>
</TabCtrl>
```

Characteristics: no selected background, no vertical dividers, a 1px bottom divider; a theme-colored rounded indicator is drawn under the selected tab and its width follows the title text automatically; the title text uses `text_default` normally and `color_accent` when hovered/selected.

- To customize, follow the attribute combination in `tab_ctrl_indicator` and override the `selected_tab_item_*` attributes as needed.
- `selected_tab_item_indicator_width="auto"`: the indicator width equals the title text width (centered under the text by default); a numeric value means a fixed width.
- The indicator is painted after child controls (in the `PaintForeColor` stage), so it is not clipped by the tab item rectangle.
- Use an empty string to clear background/divider from a parent Class (e.g. `bkcolor=""`, `line_class=""`); do not use `#00000000` (an ARGB value of 0 is treated as an empty color and triggers an assertion).
- Indicator width/height are logical pixels and are DPI-scaled at runtime.
- `selected_tab_item_indicator_animation` (default `true`): when the selection changes, the indicator slides smoothly with position/width interpolation; `selected_tab_item_indicator_animation_duration` sets the duration (default 200 ms). If the selection changes again during the animation, it smoothly re-targets from the current position instead of jumping.
- `tab_ctrl_bottom_line_mode`: controls whether the bottom line breaks at the selected tab. `auto` breaks only when a selected background is drawn (card style); `break` always breaks; `full` is always continuous (line style). It also works in vertical mode.

The TabCtrlItem control inherits the `ControlDragableT` attributes. For more available attributes, please refer to the `ControlDragableT` attributes.

## Attributes of ControlDragableT (template class)
| Attribute name | Default value | Parameter type | Purpose |
| :---     | :---   | :---     | :--- |
| drag_order  | true | bool | Whether to support drag to adjust order (within the same container), enabled by default |
| drag_out    | true| bool | Whether to support drag-out operation (between different containers in the same window), enabled by default |
| drag_alpha  | 216 | uint8_t | Opacity of the control when dragging to reorder |

## Attributes of ControlDragable
The ControlDragable control inherits `ControlDragableT` and `Control` attributes. For more available attributes, please refer to the `ControlDragableT` and `Control` attributes.

## Attributes of BoxDragable
The BoxDragable control inherits `ControlDragableT` and `Box` attributes. For more available attributes, please refer to the `ControlDragableT` and `Box` attributes.

## Attributes of HBoxDragable
The HBoxDragable control inherits `ControlDragableT` and `HBox` attributes. For more available attributes, please refer to the `ControlDragableT` and `HBox` attributes.

## Attributes of VBoxDragable
The VBoxDragable control inherits `ControlDragableT` and `VBox` attributes. For more available attributes, please refer to the `ControlDragableT` and `VBox` attributes.

## Attributes of ControlMovableT (template class)
| Attribute name | Default value | Parameter type | Purpose |
| :---     | :---   | :---     | :--- |
| enable_move_pos  | true | bool    | Whether to support drag to adjust the control's position, enabled by default |
| move_pos_draggable_border |   | UiPadding | The border range of the control's movable rectangle (the surrounding area can be clicked to drag, but the center area cannot be dragged) |
| move_pos_non_draggable_margin |  | UiMargin | The margin of the control's movable rectangle (the surrounding area defined by the margin cannot be clicked to drag, only the center area can be dragged) |
| move_parent_pos  | false| bool    | When performing the drag-to-adjust-position operation, whether to adjust the parent container's position; "true" means adjust the parent container's position, "false" means adjust the control's own position |
| move_pos_alpha   | 216  | uint8_t | Opacity of the control when dragging to adjust position |
| move_pos_reserve_width   | 20  | int | When moving horizontally, the height reserved within the parent container to avoid the control completely overflowing the parent container (not DPI-scaled) |
| move_pos_reserve_height   | 20  | int | When moving vertically, the width reserved within the parent container to avoid the control completely overflowing the parent container (not DPI-scaled) |
| move_pos_keep_within_parent   | false  | bool | When moving the control, ensure the child control is within the parent container without overflow |

## Attributes of ControlMovable
The ControlMovable control inherits `ControlMovableT` and `Control` attributes. For more available attributes, please refer to the `ControlMovableT` and `Control` attributes.

## Attributes of BoxMovable
The BoxMovable control inherits `ControlMovableT` and `Box` attributes. For more available attributes, please refer to the `ControlMovableT` and `Box` attributes.

## Attributes of HBoxMovable
The HBoxMovable control inherits `ControlMovableT` and `HBox` attributes. For more available attributes, please refer to the `ControlMovableT` and `HBox` attributes.

## Attributes of VBoxMovable
The VBoxMovable control inherits `ControlMovableT` and `VBox` attributes. For more available attributes, please refer to the `ControlMovableT` and `VBox` attributes.

## Attributes of ControlResizableT (template class)
| Attribute name | Default value | Parameter type | Purpose |
| :---     | :---   | :---     | :--- |
| enable_resize   | true  | bool | Whether to support mouse dragging to change the control's size |
| enable_move_pos  | false | bool    | Whether to support drag to adjust the control's position, disabled by default; if enabled, related attributes can refer to `ControlMovableT` |
| resize_size_box   | | UiRect | Set the stretch range size when resizing the control on its four edges |
| resize_reserve_width   | 10| int | Set the minimum width reserved when resizing (not DPI-scaled) |
| resize_reserve_height   | 10| int | Set the minimum height reserved when resizing (not DPI-scaled) |
| resize_keep_within_parent| false | bool | Set whether to ensure the child control is within the parent container without overflow when resizing |

The ControlResizableT control inherits the `ControlMovableT` attributes. For more available attributes, please refer to the `ControlMovableT` attributes.

## Attributes of ControlResizable
The ControlResizable control inherits `ControlResizableT` and `Control` attributes. For more available attributes, please refer to the `ControlResizableT` and `Control` attributes.

## Attributes of BoxResizable
The BoxResizable control inherits `ControlResizableT` and `Box` attributes. For more available attributes, please refer to the `ControlResizableT` and `Box` attributes.

## Attributes of HBoxResizable
The HBoxResizable control inherits `ControlResizableT` and `HBox` attributes. For more available attributes, please refer to the `ControlResizableT` and `HBox` attributes.

## Attributes of VBoxResizable
The VBoxResizable control inherits `ControlResizableT` and `VBox` attributes. For more available attributes, please refer to the `ControlResizableT` and `VBox` attributes.

## Attributes of ListBoxItem
ListBoxItem is a concrete implementation of the template class ListBoxItemTemplate, defined in the file `duilib/Box/ListBoxItem.h`. There are three related type definitions:    
```
typedef ListBoxItemTemplate<Box> ListBoxItem;
typedef ListBoxItemTemplate<HBox> ListBoxItemH;
typedef ListBoxItemTemplate<VBox> ListBoxItemV;
```
As a child item in the ListBox container, ListBoxItem itself does not define any attributes.
The ListBoxItem inherits the `Option` attributes. For more available attributes, please refer to the `Option` attributes.

## Attributes of TreeView
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| indent | | int | Indentation of tree nodes (each level of node is indented by one indent unit) |
| multi_select | false | bool | Whether to support multi-selection |
| check_box_class | | string | Class attribute for displaying the CheckBox; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| expand_image_class | | string | Class attribute for displaying the expand/collapse icon; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| show_icon | | string | Class attribute for displaying the icon; for the definition method, please refer to the corresponding content in `global.xml` and the example program|

The TreeView control inherits the `ListBox` attributes. For more available attributes, please refer to the `ListBox` attributes.

## Attributes of TreeNode
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| expand_normal_image | | string | Image in normal state when expanded; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| expand_hovered_image | | string | Image in hovered state when expanded; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| expand_pressed_image | | string | Image in pressed state when expanded; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| expand_disabled_image | | string | Image in disabled state when expanded; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| collapse_normal_image | | string | Image in normal state when collapsed; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| collapse_hovered_image | | string | Image in hovered state when collapsed; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| collapse_pressed_image | | string | Image in pressed state when collapsed; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| collapse_disabled_image | | string | Image in disabled state when collapsed; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| expand_image_right_space | | int | Space on the right side of the expand image |
| check_box_image_right_space | | int | Space on the right side of the CheckBox image |
| icon_image_right_space | | int | Space on the right side of the icon |

The TreeNode control inherits the `ListBoxItem` attributes. For more available attributes, please refer to the `ListBoxItem` attributes.

## Attributes of DirectoryTree (inherits TreeView attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| small_icon_size | 16 | int | Icon size of tree nodes |
| large_icon_size | 32 | int | Large icon size, used to display the content inside the directory; the tree node itself does not use this attribute |
| show_hiden_files | false | bool | Whether to show hidden files |
| show_system_files | false | bool | Whether to show system files |

The DirectoryTree control inherits the `TreeView` attributes. For more available attributes, please refer to the `TreeView` attributes.

## Attributes of ListCtrl (inherits VBox attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| type | "report" | string | Type, optional values: "report", "icon", "list" |
| header_class | | string | Class attribute of ListCtrlHeader; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| header_item_class | | string | Class attribute of ListCtrlHeaderItem; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| header_split_box_class | | string | Class attribute of ListCtrlHeader/SplitBox; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| header_split_control_class | | string | Class attribute of ListCtrlHeader/SplitBox/Control; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| enable_header_drag_order | true | bool | Whether to support dragging the list header to change column order|
| check_box_class | | string | Class attribute of CheckBox (applied to Header and ListCtrl data); for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| data_item_class | | string | Class attribute of ListCtrlItem; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| data_sub_item_class | | string | Class attribute of ListCtrlItem/ListCtrlSubItem; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| row_grid_line_width | 1.0 | float | Width of horizontal grid lines|
| row_grid_line_color | | int | Color of horizontal grid lines|
| column_grid_line_width | 1.0 | float | Width of vertical grid lines|
| column_grid_line_color | | int | Color of vertical grid lines|
| report_view_class | | string | Class attribute of the ListBox in the data Report view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| header_height | | int | Height of the header control|
| data_item_height | | int | Default height of data items (row height)|
| show_header | true | bool | Whether to display the header control|
| multi_select | true | bool | Whether to support multi-selection|
| enable_column_width_auto | true | bool | Whether to support double-clicking the header's split bar to automatically adjust column width|
| auto_check_select | false | bool | Whether to automatically check the selected data items (applies to the Header and each row)|
| show_header_checkbox | false | bool | Whether to display a CheckBox at the far left of the header|
| show_data_item_checkbox | false | bool | Whether to display a CheckBox at the start of each row|
| icon_view_class | | string | Class attribute of the ListBox in the data Icon view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| icon_view_item_image_class | | string | Class attribute of the image in the ListBox's sub-items in the data Icon view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| icon_view_item_label_class | | string | Class attribute of the Label in the ListBox's sub-items in the data Icon view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| list_view_class | | string | Class attribute of the ListBox in the data List view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| list_view_item_class | | string | Class attribute of the ListBox's sub-item in the data List view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| list_view_item_image_class | | string | Class attribute of the image in the ListBox's sub-item in the data List view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| list_view_item_label_class | | string | Class attribute of the Label in the ListBox's sub-item in the data List view; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| enable_item_edit | true | bool | Whether to support sub-item editing|
| list_ctrl_richedit_class | | string | Class attribute of the edit box; for the definition method, please refer to the corresponding content in `global.xml` and the example program|
| frozen_column_count | 0 | int | Number of frozen columns: the first N columns on the left are fixed and do not move when scrolling horizontally (0 means no frozen columns)|
| selection_mode | "row" | string | Selection mode; optional values: "row" (row selection, default), "cell" (cell selection)|
| enable_copy | true | bool | Whether to support copying the selected content to the clipboard (`Ctrl+C` copies as TSV: row mode copies the selected rows, cell mode copies the selected area)|
| enable_csv_export | true | bool | Whether to support CSV export (`Ctrl+Shift+C` copies CSV to the clipboard, and `ExportToCsvFile` exports to a file)|

The ListCtrl control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.    
Each view of the ListCtrl control inherits the `ListBox` attributes; for more available attributes, please refer to the `ListBox` attribute settings: [Box.md](Box.en.md); the view attributes need to be set in `global.xml`.
The cell editor type is not set through an XML attribute; it is declared in code via `ListCtrlColumn::nEditorType` (see "Per-column editor type" under "ListCtrl Table Enhancements" below).

### ListCtrl Table Enhancements

For report-style scenarios (similar to Qt QTableView / WPF DataGrid), ListCtrl provides the following enhancements in Report view:

| Capability | Interface / Attribute | Description |
| :--- | :--- | :--- |
| Drag to resize columns | Header split bar (`enable_column_width_auto` controls double-click auto-fit) | Existing capability: drag the header split bar to resize a column; double-click to auto-fit by content |
| Drag header to reorder | `enable_header_drag_order` | Existing capability: drag the header to change column order (enabled by default) |
| Cell icon | `SetSubItemImageId(ById)` | Existing capability: set an icon for a cell |
| Frozen columns (freeze first column) | `frozen_column_count` / `SetFrozenColumnCount` / `GetFrozenColumnCount` | Freeze the first N columns on the left; they stay fixed when scrolling horizontally. The header is frozen as well, and grid lines and mouse hit testing are adapted |
| Cell progress bar | `SetSubItemProgress(ById)` / `GetSubItemProgress(ById)` | Displays a cell as a progress bar. Valid range is `[0, 100]`; `-1` turns off the progress bar (renders as plain text) |
| Cell rich text | `SetSubItemRichText(ById)` / `IsSubItemRichText(ById)` | Renders cell text as rich text (supports tags such as `<b>/<i>/<u>/<font>/<a>`, see [RichText attributes](#richtext-attributes)) |
| Cell word wrap | `SetSubItemSingleLine(ById)` / `IsSubItemSingleLine(ById)` | Control single/multi-line per cell: `true` = single line (ellipsis on overflow, default), `false` = word wrap (row height must be enlarged via `SetDataItemHeight`, otherwise clipped). Report view only |
| Single-cell refresh | `RefreshSubItem` / `RefreshSubItemById` | Refresh only the specified cell (partial update for progress/status columns), avoiding a full row refresh |
| Column show/hide | `SetColumnVisible(ById)` / `IsColumnVisible(ById)` | ListCtrl-level column visibility API (equivalent to the header item's visibility; the data columns are synchronized automatically) |
| Column layout events | `AttachColumnWidthChanged` / `AttachColumnOrderChanged` / `AttachColumnVisibleChanged` / `AttachColumnSorted` | Notify the application when column width/order/visibility/sort changes, for persisting the column layout |
| Cell selection mode | `selection_mode` (XML, `row`/`cell`) / `SetSelectionMode` / `GetSelectionMode` | Selection mode: `row` (row selection, default, existing behavior unchanged) / `cell` (cell selection); switching to `cell` clears the row selection, switching back to `row` clears the cell selection |
| Cell selection | `SetCurrentCell` / `GetCurrentCell` / `SetCellSelection` / `ClearCellSelection` / `GetCellSelection` / `SetSelectedCells` / `GetSelectedCells` / `IsCellSelected` / `IsCellCurrent` | Current cell and selection set in cell selection mode: the selected state is stored per cell at the data layer, indexed by row identity (RowId) + column ID (decoupled from display order, so it does not drift after sorting), supporting **discontiguous** selection. A plain click replaces the selection with that cell (anchor = focus), `Ctrl+click` toggles that cell, `Shift+click`/dragging replaces the selection with a rectangle, `Ctrl+drag`/`Ctrl+Shift+click` appends a rectangle; `GetSelectedCells` expands it to a cell list, and `SetSelectedCells` is the cell equivalent of the row API `SetSelectedDataItems` |
| Cell selection events | `AttachCurrentCellChanged` / `AttachCellSelectionChanged` | `kEventCurrentCellChanged` (current cell changed, wParam = row display index, lParam = column ID) / `kEventCellSelectionChanged` (selection area changed, wParam = number of areas, pEventData points to `std::vector<ui::ListCtrlCellRange>*` (the list of selected areas, possibly multiple, empty means no selection)); XML inline event names `on_current_cell_changed` / `on_cell_selection_changed` |
| Row/cell mode dispatch | `SetSelectAll` / `SetSelectNone`; `SetSelectedDataItems` / `GetSelectedDataItems` | `SetSelectAll` / `SetSelectNone` dispatch by the current mode (`row` selects/clears rows, `cell` selects/clears cells); the row-only APIs `SetSelectedDataItems` / `GetSelectedDataItems` **keep their original behavior** (they still read/write the underlying row-selection state normally), and `SetSelectedCells` / `GetSelectedCells` are available as cell equivalents. In `cell` mode isolation is not achieved by suppressing APIs but by suppressing the row-selected visual at the **paint layer** (`ListCtrlReportView::CanPaintSelectedColors` returns false), so no matter which entry point changes the row-selection state (right-click, keyboard, APIs), the UI never shows a row as selected |
| Copy / export | `enable_copy` / `SetEnableCopy` / `IsEnableCopy`, `enable_csv_export` / `SetEnableCsvExport` / `IsEnableCsvExport`, `CopySelectionToClipboard(bCsvFormat)`, `ExportToCsvFile(path, bSelectedOnly)` | TSV copy (`Ctrl+C`: row mode copies the selected rows, cell mode copies the selected area) and CSV export (`Ctrl+Shift+C` copies CSV to the clipboard; `ExportToCsvFile` writes a UTF-8 BOM CSV file that Excel opens directly without garbled Chinese). For multi-area selection in `kCell` mode the **union bounding rectangle** is used, and unselected cells inside it are written as empty strings to keep rows/columns aligned; whole-table export does not include the header row; mutually exclusive with the editing state (commit the edit first, then copy). Both switches default to on; when off, the corresponding shortcuts and APIs are inert (return `false` and change neither the editing state nor the data) |
| Column-level compare mode | `SetColumnSortFlag(ById)` / `GetColumnSortFlag(ById)`, flags in `ListCtrlSubItemSortFlag` | Declares the comparison mode per column (text/number/date/progress, etc.); clicking that column's header uses it automatically. `kSortByProgress` sorts by progress value, `kSortByTextAsNumber` compares text numerically (`"10" > "9"`), `kSortByTextAsDate` compares text chronologically (`"2024-3-7" < "2024-10-1"`) |
| Batch row deletion | `DeleteDataItems(const std::vector<size_t>&)` | Deletes many rows at once (indices may be unordered and may include out-of-range/duplicate entries, which are ignored); deduplicates by row identity and performs a single-pass compaction of the display-order table, avoiding the O(K×N) shifting of row-by-row deletion; returns the number of rows actually deleted |
| Storage compaction | `CompactStorage()` | An explicit whole-table maintenance operation: renumbers row identities and compacts the storage pages, reclaiming the tombstone slots and empty pages left by repeated insert/delete. Call it only when no fill/paint is in progress; afterwards all outstanding internal cell raw pointers become invalid. During single/batch deletion, a storage page whose slots are all tombstones is released automatically |
| Cell editing | `EnterCellEdit` / `EnterCurrentCellEdit` / `IsCellEditing` / `GetEditingCell` | kCell mode + Report view; enter editing with `F2` or "a single click after the cell is selected" (the click path is unchanged); `Enter` commits and moves down one row (kCell mode only; in kRow row mode committing a candidate neither moves the selected row nor sets a current cell nor scrolls the view), `Esc` cancels, focus loss commits without moving; requires `enable_item_edit="true"` |
| Per-column editor type | `SetColumnEditorType` / `SetColumnEditorTypeById` / `GetColumnEditorType` / `GetColumnEditorTypeById` | Enum `ListCtrlEditorType { kEditText, kEditNumber, kEditDate, kEditCombo }`; column declaration field `ListCtrlColumn::nEditorType` (defaults to `kEditText`); input is validated on commit by the declared type (an empty string clears the cell and is always valid; a number column accepts decimal numbers; a date column accepts `yyyy-mm-dd` / `yyyy/mm/dd`, reusing `Calendar::ParseDateString`); invalid input is discarded (no write-back, and `kEventLeaveEdit` is not fired); `kEditCombo` is the dropdown-candidate editor (configure candidates with `SetColumnCandidates(ById)`, supported in both kCell and row selection modes); **no XML attribute is introduced** (columns are declared in code) |
| Per-column candidates (dropdown editor) | `SetColumnCandidates` / `SetColumnCandidatesById` / `GetColumnCandidates` / `GetColumnCandidatesById` | Stores a plain-text candidate list per column (`std::vector<DString>`, stored by column ID) for `kEditCombo`; passing an empty list clears the candidates; a `kEditCombo` column with no candidates does not enter editing on `F2` / click; the candidate flyout reuses `Flyout` + `VListBox` (theme classes `list_ctrl_combo_flyout` / `list_ctrl_combo_list` / `list_ctrl_combo_item`); commit with a mouse click or `Enter`, move the highlight with `↑`/`↓`, and cancel without write-back with `Esc` or by clicking outside |

Demo: the four groups "Cell Selection & Check", "Copy & Export", "Progress & Editor" and "Event & State" in the left settings panel of `examples/ListCtrl` provide manual test entries for the capabilities above — cell-selection APIs and cell-selection events (also showing the current cell / selected-cell count), row-selection events (`Select` / `SelChanged`, also showing the selected-row count and row indices), the CheckBox checking APIs and `auto_check_select`, copy as CSV, export the whole table as CSV, the copy / CSV-export toggles, runtime switching of `progress_text_pos` / `progress_color` and single-cell progress updates, per-column editor-type switching (text / number / date / combo), custom sorting with `SetSortCompareFunction`, edit-state events, and the column-layout events (shown live by the "recent column event" label). Column references in the on-screen labels and message boxes are shown as the **column index (ColumnIndex)** rather than the column ID for readability.

**Column-level compare mode (sorting):**

The comparison mode is declared per column; clicking a column header sorts by that column's declared mode (determined by the column's semantics, not inferred from the current cell state):

```cpp
// Column 2 (index 1) sorts by progress value; column 4 sorts text numerically; column 5 sorts text chronologically
pListCtrl->SetColumnSortFlag(1, ui::ListCtrlSubItemSortFlag::kSortByProgress);
pListCtrl->SetColumnSortFlag(3, ui::ListCtrlSubItemSortFlag::kSortByTextAsNumber);
pListCtrl->SetColumnSortFlag(4, ui::ListCtrlSubItemSortFlag::kSortByTextAsDate);
uint8_t flag = pListCtrl->GetColumnSortFlag(3); // read the column's compare mode
```

Common flags (`ListCtrlSubItemSortFlag`, bitwise-combinable): `kSortByText` (default, lexicographic text), `kSortByTextAsNumber` (numeric text, `"10" > "9"`), `kSortByTextAsDate` (chronological text, e.g. `"2024-3-7" < "2024-10-1"`; fields may be separated by any non-digit characters and month/day need not be zero-padded; text that cannot be parsed as a date is treated as the minimum value), `kSortByProgress` (by `nProgress`), `kSortByUserDataN` / `kSortByUserDataS` (by user data), `kSortByGroup` (group by `nSortGroup` first), `kSortNoCase` (case-insensitive strings).

**Sort stability:**

Sorting is stable (`std::stable_sort`): elements that compare equal keep their original relative order, in both ascending and descending order. So rows in the same group (e.g. folders/files) or with equal values will not be disordered or interleaved by sorting; descending order is produced by a transposed comparison rather than "sort ascending then reverse the whole list" (the latter would also reverse the relative order of equal rows). Rows with no cell data in the sort column are uniformly treated as the minimum value: first in ascending order, last in descending order. A custom compare function (`SetSortCompareFunction`, or the `pfnCompareFunc` argument of `SortDataItems`) only needs to implement the `(a < b)` semantics; stability is guaranteed by the sorter.

**Frozen columns (freeze first column):**

```cpp
// Fix the first column on the left; it stays fixed when scrolling horizontally
pListCtrl->SetFrozenColumnCount(1);
size_t nCount = pListCtrl->GetFrozenColumnCount();
```

It can also be configured in XML: `<ListCtrl class="list_ctrl" name="list_ctrl" frozen_column_count="1"/>`

**Cell progress bar:**

The progress bar style is controlled by the `progress_color` (foreground) and `progress_bkcolor` (background track) semantic color attributes of `ListCtrlSubItem`; the defaults are configured in the `list_ctrl_sub_item` Class in `global.xml` (`bg_progress` / `bg_progress_track`). The bar is a rounded capsule, vertically centered, and its height automatically fits the text. If text is also set for the cell, the text is drawn on top of the progress bar (useful for showing a percentage); its position is controlled by `progress_text_pos`:

| Attribute | Default | Purpose |
| :--- | :--- | :--- |
| `progress_text_pos` | `center` | Text position: `center` (centered in the cell) / `left` (left-aligned in the cell) / `right` (right-aligned in the cell) / `outside` (to the right of the bar, which shrinks accordingly). C++: `SetProgressTextPos()` / `GetProgressTextPos()` |

```cpp
// Display column 2 (columnIndex=1) as a progress bar with value 60
pListCtrl->SetSubItemProgress(0, 1, 60);
int32_t nProgress = pListCtrl->GetSubItemProgress(0, 1); // returns 60

// Turn off the progress bar for this cell (back to plain text)
pListCtrl->SetSubItemProgress(0, 1, -1);
```

It can also be set at once when filling data:

```cpp
ui::ListCtrlSubItemData subItemData;
subItemData.text = _T("60%");
subItemData.nProgress = 60;      // -1 means no progress bar
pListCtrl->SetSubItemData(itemIndex, columnIndex, subItemData);
```

**Cell editing (C3):**

Only effective in kCell mode + Report view, and requires `enable_item_edit="true"`. Enter editing with `F2` (equivalent to `EnterCurrentCellEdit`, entering editing immediately, bypassing the 600 ms delay; the row is scrolled into view first if it is off-screen) or with "a single click after the cell is selected" (the existing click path is reused); `Enter` commits and moves the current cell down one row (kCell mode only; in kRow row mode committing a candidate neither moves the selected row nor sets a current cell nor scrolls the view), `Esc` cancels without moving, and clicking elsewhere to lose focus commits without moving; pressing `F2` on a pinned row / a non-editable cell / when `enable_item_edit="false"` has no effect.

```cpp
// Declare column 2 as a number column and column 5 as a date column (column index starts at 0)
pListCtrl->SetColumnEditorType(1, ui::ListCtrlEditorType::kEditNumber);
pListCtrl->SetColumnEditorType(4, ui::ListCtrlEditorType::kEditDate);
// Or by column ID (unaffected when the column order changes)
// pListCtrl->SetColumnEditorTypeById(columnId, ui::ListCtrlEditorType::kEditNumber);
// Enter editing on the current cell (equivalent to pressing F2)
pListCtrl->EnterCurrentCellEdit();
```

On commit the input is validated by the column's declared editor type: an empty string is always valid (it clears the cell), `kEditText` is always valid, `kEditNumber` accepts only a valid decimal number, and `kEditDate` accepts only `yyyy-mm-dd` / `yyyy/mm/dd` (reusing `Calendar::ParseDateString`); invalid input is discarded (no write-back, and `kEventLeaveEdit` is not fired). For `kEditNumber` columns the input is also restricted while editing: only digits, a sign and a decimal point can be entered (implemented with the RichEdit character whitelist, effective for both typing and pasting), so non-numeric characters cannot be typed. A `kEditDate` column is edited with the `DateTime` control (edit format `date_calendar`, theme class `list_ctrl_datetime`; the RichEdit is no longer reused): entering editing automatically pops up the month-calendar flyout; picking a date in the calendar commits immediately (in kCell mode the current cell moves down one row on success), clicking the calendar's "Clear" writes back an empty cell, and `Esc` closes the calendar without write-back; before commit the text is still validated with `Calendar::ParseDateString` and invalid dates are discarded. The existing events `kEventEnterEdit` / `kEventLeaveEdit` are reused — no new event is added; `kEditText` / `kEditNumber` share the same RichEdit editor, while `kEditDate` uses the `DateTime` control.

**Cell editor: dropdown candidates (kEditCombo):**

Candidates are configured per column (a plain-text list, stored by column ID). It does not use a RichEdit; instead it pops up a candidate flyout below the cell (internally reusing `Flyout` + `VListBox` without stealing focus: the parent window stays active and keyboard events are still handled by the `ListCtrl`).

```cpp
// Declare column 8 as a dropdown-candidate editor and configure its candidates (column index starts at 0)
std::vector<DString> candidates = { _T("Red"), _T("Green"), _T("Blue") };
pListCtrl->SetColumnCandidates(7, candidates);
pListCtrl->SetColumnEditorType(7, ui::ListCtrlEditorType::kEditCombo);

// By column ID (column IDs are stable while the column order may change)
// pListCtrl->SetColumnCandidatesById(columnId, candidates);
// std::vector<DString> items = pListCtrl->GetColumnCandidatesById(columnId);
// Passing an empty list clears the candidates: pListCtrl->SetColumnCandidates(7, std::vector<DString>());
```

Interaction:
- Enter editing: press `F2` or "a single click after the cell is selected", the same path as the other editors; the initially highlighted candidate is the index of the current cell text in the candidate list (the first item if there is no match).
- Click a candidate or press `Enter`: commits immediately and closes the flyout, writing the text back to the cell (in kCell mode the current cell moves down one row on success, matching the `Enter` semantics of the RichEdit editor; in kRow row mode committing a candidate neither moves the selected row nor sets a current cell nor scrolls the view).
- Press `↑` / `↓`: moves the candidate highlight; press `Esc`, click outside the flyout, or click/scroll elsewhere in the list: closes the flyout **without write-back** (treated as abandoning this edit).
- When the column has no candidates configured, pressing `F2` / clicking does not enter editing (no empty flyout is shown).
- Effective in both kCell and row selection modes + Report view, and still subject to `enable_item_edit="true"` and the cell's editable attribute; in row selection mode editing is entered through the existing "a single click after the cell is selected" path, while the `F2` shortcut is still supported only in kCell mode.

**Cell rich text:**

```cpp
ui::ListCtrlSubItemData subItemData;
subItemData.bRichText = true;
subItemData.text = _T("<b>Title</b> <font color=\"#1E90FF\">desc</font>");
pListCtrl->SetSubItemData(itemIndex, columnIndex, subItemData);

// Or set it separately:
pListCtrl->SetSubItemRichText(0, 2, true);
bool bRichText = pListCtrl->IsSubItemRichText(0, 2); // returns true
```

**Cell word wrap (Report view):**

Cells in the Report view default to `single_line="true"` (single line with a trailing ellipsis). Use the API below to switch a cell to multi-line (word wrap):

```cpp
// Enable word wrap for the cell at row 0, column 1
pListCtrl->SetSubItemSingleLine(0, 1, false);
bool bSingleLine = pListCtrl->IsSubItemSingleLine(0, 1); // returns false

// By column ID
size_t nColumnId = pListCtrl->GetColumnId(1);
pListCtrl->SetSubItemSingleLineById(0, nColumnId, false);
```

Notes:
- Report view only (for List / Icon views, wrapping is controlled by the view's own `SetTextSingleLine`); in non-Report views `Set*` returns `false`.
- Because the view is virtual, the property is stored in the data model and applied when the cell is filled, so scrolling and control reuse never mix up the property.
- Word wrap requires a taller row height, otherwise the overflow is clipped. Call `SetDataItemHeight(itemIndex, height, true)` (per row) or `SetDataItemHeight(height, true)` (default row height) as needed:

```cpp
// Enable wrap and enlarge the default row height to fit multiple lines
pListCtrl->SetSubItemSingleLine(0, 1, false);
pListCtrl->SetDataItemHeight(64, true);
```

**Single-cell refresh:**

When only individual cells change (e.g. progress or status columns), use `RefreshSubItem` to update just that cell instead of the whole row:

```cpp
// Scenario: a progress/status column is advanced by a background task, with the value maintained by the app
// 1) Wrap the "data write" with SetEnableRefresh(false) so the change does not trigger a full-row auto refresh; restore afterwards
bool bOldRefresh = pListCtrl->SetEnableRefresh(false);
pListCtrl->SetSubItemProgress(0, 1, 42);   // write data only, no UI refresh
pListCtrl->SetEnableRefresh(bOldRefresh);

// 2) After refresh is restored, update this one cell only (the fill callback writes the latest value into it)
pListCtrl->RefreshSubItem(0, 1);

// Or refresh by column ID
size_t nColumnId = pListCtrl->GetColumnId(1);
pListCtrl->RefreshSubItemById(0, nColumnId);
```

Note: this API is for Report view only. It returns `false` while `IsEnableRefresh()` is `false` (i.e. still inside the `SetEnableRefresh(false)` "no-refresh window"), so restore refresh before calling it. It also returns `false` if the cell is currently outside the visible range (no UI control exists for it); the data itself is already updated and will be shown when scrolled into view.

> Note: the per-cell filled event `kEventReportViewSubItemFilled` has been removed (it fired too frequently and had a noticeable performance impact); the same functionality can be achieved with `kEventReportViewItemFilled` (`pEventData` is `ListCtrlItem*`; `pExtraData` is the `ListCtrlSubItem*` filled this time — `nullptr` for a whole-row fill, and pointing to the cell when `RefreshSubItem` refreshes a single cell; a cell can also be obtained from the item via `GetSubItem(columnIndex)`).

**Column show/hide:**

```cpp
// Hide column 2
pListCtrl->SetColumnVisible(1, false);
bool bVisible = pListCtrl->IsColumnVisible(1); // returns false

// By column ID
pListCtrl->SetColumnVisibleById(nColumnId, true);
```

**Column layout events (persist column layout):**

Events are fired when column width, order, visibility or sort state changes, so the application can save the layout:

```cpp
// Column width changed: wParam is the column ID, lParam is the related column ID (may be Box::InvalidIndex)
pListCtrl->AttachColumnWidthChanged([](const ui::EventArgs& args) {
    size_t nColumnId = (size_t)args.wParam;
    // Save width: pListCtrl->GetColumnWidthById(nColumnId);
    return true;
});

// Column order changed (after dragging the header)
pListCtrl->AttachColumnOrderChanged([](const ui::EventArgs& args) {
    // Iterate with GetColumnId(columnIndex) to save the order
    return true;
});

// Column visibility changed: wParam is the column ID, lParam is the new state (1 visible, 0 hidden)
pListCtrl->AttachColumnVisibleChanged([](const ui::EventArgs& args) {
    size_t nColumnId = (size_t)args.wParam;
    bool bVisible = (args.lParam != 0);
    return true;
});

// Column sort changed: wParam is the column ID, lParam is the new state (1 ascending, 0 descending)
pListCtrl->AttachColumnSorted([](const ui::EventArgs& args) {
    size_t nColumnId = (size_t)args.wParam;
    bool bSortedUp = (args.lParam != 0);
    return true;
});
```

**Cell selection mode (C1 / C1b):**

The default is `selection_mode="row"` (row selection); the existing row selection, keyboard navigation and event behavior remain completely unchanged. Set it to `cell` to enter cell selection mode:

```cpp
// Switch to cell selection mode
pListCtrl->SetSelectionMode(ui::ListCtrlSelectionMode::kCell);
ui::ListCtrlSelectionMode mode = pListCtrl->GetSelectionMode(); // returns kCell

// Current cell: the cell hit by a click becomes the current cell (and also the area anchor)
ui::ListCtrlCellId cell = pListCtrl->GetCurrentCell(); // cell.nRowIndex / cell.nColumnId; use IsValid() to test validity
pListCtrl->SetCurrentCell(0, nColumnId); // replace semantics: clear other cells and select only this one

// Set / get / clear the selection area: anchorCell is the anchor, focusCell is the focus
ui::ListCtrlCellId anchorCell, focusCell;
pListCtrl->SetCellSelection(anchorCell, focusCell, false); // third parameter: true = append this rectangle (keep existing), false = clear first then set
pListCtrl->GetCellSelection(anchorCell, focusCell);       // get the anchor and focus
pListCtrl->ClearCellSelection(); // repaints and fires kEventCellSelectionChanged only when there is real selection state (selected cells or a current cell); no event when nothing changed

// Cell equivalents of the row APIs SetSelectedDataItems / GetSelectedDataItems
std::vector<ui::ListCtrlCellId> cellList;
pListCtrl->SetSelectedCells(cellList, true); // batch-select cells; true = clear others first
pListCtrl->GetSelectedCells(cellList);       // expand to a list of selected cells

// Queries (for the application's custom paint / edit decisions)
bool bSelected = pListCtrl->IsCellSelected(0, nColumnId); // whether the cell is selected
bool bCurrent  = pListCtrl->IsCellCurrent(0, nColumnId);  // whether the cell is the current cell

// Select-all / clear: dispatched by the current mode (cells in cell mode, rows in row mode)
pListCtrl->SetSelectAll();
pListCtrl->SetSelectNone(); // in cell mode it reuses ClearCellSelection's conditional dispatch: no kEventCellSelectionChanged when nothing is selected

// Events
pListCtrl->AttachCurrentCellChanged([](const ui::EventArgs& args) {
    size_t nRowIndex = (size_t)args.wParam; // row display index
    size_t nColumnId = (size_t)args.lParam; // column ID
    return true;
});
pListCtrl->AttachCellSelectionChanged([](const ui::EventArgs& args) {
    // wParam is the number of selected areas; when there is no selection wParam is 0 and pEventData is nullptr
    auto* pRangeList = (std::vector<ui::ListCtrlCellRange>*)args.pEventData;
    if (pRangeList != nullptr) {
        // the result may contain multiple discontiguous areas, each with nRowBegin / nRowEnd / nColumnIdBegin / nColumnIdEnd
        for (const ui::ListCtrlCellRange& range : *pRangeList) {
            if (range.IsValid()) {
                // use range ...
            }
        }
    }
    return true;
});
```

It can be configured and bound to inline events directly in XML: `<ListCtrl class="list_ctrl" selection_mode="cell"><Event type="current_cell_changed" .../><Event type="cell_selection_changed" .../></ListCtrl>`.

Interaction notes (aligned with Windows Explorer): in `cell` mode,
- Mouse: a plain click replaces the selection with that cell (clearing others); `Ctrl+click` toggles that cell (clicking again deselects, supporting discontiguous selection); `Shift+click` extends from the anchor to that cell (replace); `Ctrl+Shift+click` extends from the anchor to that cell (append); holding the **left or right button** and dragging shows a light-blue translucent rubber-band overlay **identical** to row-selection mode (reusing `ListBoxHelper`: same color, same alpha, same DPI-scaled border, top clipped at the header bottom); on release the cells inside the rectangle are selected (replace), while `Ctrl+drag` appends (without clearing the existing selection); dragging to the viewport edge auto-scrolls the view (same as row-selection mode).
- Keyboard: arrow keys move the current cell (replacing the selection with that cell), `Shift+arrow` extends the area (replace), `Ctrl+arrow` moves the focus only without changing the selection, `Ctrl+Shift+arrow` appends an extension; `Home`/`End` go to the first/last column of the current row, `Ctrl+Home`/`Ctrl+End` go to the first/last cell of the table; `PageUp`/`PageDown` page; `Ctrl+A` selects all cells (multi-select only, ignored in single-select); `Ctrl+Space` toggles the current cell (multi-select only, consistent with row mode, ignored in single-select).
- Mode isolation: in `cell` mode all row-selection entry points (clicking a row, row Hover/Pushed highlight, `Ctrl+A`/arrow keys, row frame selection, `SetSelectedDataItems`, etc.) do not affect row selection (mouse operations never change the row-selection state, so switching back to `row` mode shows no leftover selected rows); clicking a blank area clears the cell selection. Note: cell-mode rubber-band selection reuses the ListBox frame-selection capability and therefore requires `multi_select == true` (ListCtrl defaults to `true`).
- Paint: the selected area is filled translucent, the current cell gets a focus rectangle; frozen-column cells participate in the selection as well.
- Pinned rows: the header and pinned rows (non-selectable rows) do not participate in cell selection or highlight painting; clicking/hovering on them does not "pierce through" to select the cells underneath that they occlude, and the cell highlight is never painted over pinned-row content.
- Single-select semantics: when `multi_select="false"`, the `cell` mode matches the row mode — **at most one cell is selected**: `Shift+click` / `Ctrl+click` behave like a plain click, `Shift+arrow` degrades to plain movement of the current cell, `Ctrl+A`/`Ctrl+Space` change nothing (row mode does not support `Ctrl+Space` either), and no drag-box selection is started; `SetSelectedCells` / `SetCellSelection` keep only the first (or the focus) cell; switching from multi- to single-select trims the selection down to the first cell (symmetric with `OnSwitchToSingleSelect` in row mode). The "current cell" focus box is still kept — only the selection set is limited to one.

See the ListCtrl example program for a full demo (the table freezes the first column by default, column 2 is a progress bar, column 3 is rich text).

## Attributes of PropertyGrid (inherits VBox attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| property_grid_xml |   | string | Configuration file XML; if empty, defaults to: "public/property_grid/property_grid.xml" |
| row_grid_line_width | 1.0 | float | Width of horizontal grid lines |
| row_grid_line_color |   | string | Color of horizontal grid lines |
| column_grid_line_width | 1.0 | float | Width of vertical grid lines |
| column_grid_line_color |   | string | Color of vertical grid lines |
| header_class |   | string | Class attribute of the header; for the definition method, please refer to the corresponding content in `global.xml` and the example program |
| group_class |   | string | Class attribute of the group; for the definition method, please refer to the corresponding content in `global.xml` and the example program |
| group_label_class |   | string | Class of the group's text control |
| property_class |   | string | Class attribute of the property; for the definition method, please refer to the corresponding content in `global.xml` and the example program |
| property_name_label_class |   | string | Class of the property name text control |
| property_value_label_class |   | string | Class of the property value text control |
| left_column_width |   | int | Width of the left column |
| property_font_normal |   | string | Set the font Id of the property value (normal state) |
| property_font_modified |   | string | Set the font Id of the property value (modified state) |
| property_check_box_class | property_grid_check_box | string | Class of the checkbox used by boolean properties |
| property_multi_line_edit_class | property_grid_property_multiline_edit | string | Class of the edit box used by multi-line text properties |
| show_description_tooltip | false | bool | Show the property description when the mouse hovers over the property name |
| enable_filter_box | false | bool | Show the filter box (requires the search box control declared in `property_grid.xml`) |

The PropertyGrid control inherits the `VBox` attributes. For more available attributes, please refer to the `VBox` attributes.

### Edit interaction

- Left-click on the property value area to start editing (read-only and disabled properties do not respond).
- While editing, press `ESC` to cancel and restore the previous value; press `Enter` to apply the result and leave edit mode.
- The property value areas participate in `Tab` navigation: `Tab` moves to the next editable value and starts editing,
  `Shift+Tab` navigates backwards; read-only, disabled properties and properties in collapsed groups are skipped.
- The property being edited temporarily leaves the `Tab` chain, so `Shift+Tab` cannot return to itself.
- When a property row is selected (or the property value area has focus), `F2` or `Enter` also starts editing.
- Password properties are masked with `●`.

### Property types

Besides the existing text, combo, font, font size, color, date/time, IP address, hot key, file and folder properties,
three new property types are available:

| Factory method | Property type | Edit control | Notes |
| :--- | :--- | :--- | :--- |
| AddBoolProperty / AddBoolPropertyById | PropertyGridBoolProperty | CheckBox | The value must be `true`/`false`; only the checkbox is shown while editing |
| AddNumberProperty / AddNumberPropertyById | PropertyGridNumberProperty | RichEdit (integer type can have Spin) | Supports integer/float, value range, decimal places and Spin step |
| AddMultiLineTextProperty / AddMultiLineTextPropertyById | PropertyGridMultiLineTextProperty | Multi-line RichEdit | `Enter` inserts a new line, `Ctrl+Enter` commits; the value is also displayed on multiple lines when not editing, and the property row has a fixed height of 90 DIP (the key behavior is guaranteed by the implementation and does not depend on `want_return_msg`/`want_ctrl_return` in the theme) |

```cpp
ui::PropertyGridBoolProperty* pBool = pPropertyGrid->AddBoolProperty(pGroup, _T("Enabled"), _T("true"), _T("Whether enabled"));
pBool->SetDefaultValue(_T("true"));

ui::PropertyGridNumberProperty* pInt = pPropertyGrid->AddNumberProperty(pGroup, _T("Width"), _T("10"));
pInt->SetNumberRange(true, 0, 100, 0, 5);          // Integer: range [0,100], step 5

ui::PropertyGridNumberProperty* pFloat = pPropertyGrid->AddNumberProperty(pGroup, _T("Ratio"), _T("1.5"));
pFloat->SetNumberRange(false, 0.0, 10.0, 2, 1.0);  // Float: two decimal places

ui::PropertyGridMultiLineTextProperty* pText = pPropertyGrid->AddMultiLineTextProperty(pGroup, _T("Comment"), _T("Line1\nLine2"));
```

Notes:
- A number property does not limit its range until `SetNumberRange` is called; after that, both edit commits and
  `SetPropertyNewValue` clamp to the range and format according to the precision.
- Spin buttons of number properties are enabled by default only for the integer type; the step is set by `fStep` of `SetNumberRange`.
- The default value and the `SetPropertyNewValue` argument of a boolean property must be the `true`/`false` text.

### Data and state

| Interface | Description |
| :--- | :--- |
| SetDefaultValue / GetDefaultValue | Set/get the default value of a property |
| ResetPropertyValue | Reset the property to its default value (or to the original value if no default is set) |
| IsModified | Whether the current value differs from the original value (the "modified" font is used when different) |
| SetValueValidator / GetLastErrorText | Set a value validator (empty string means accepted, otherwise the error text); on failure the previous value is restored and the error is shown in the description area |
| SetPropertyNewValue | Set the current value (simulates an edit result, e.g. loading a configuration); returns `false` when read-only, and when rejected by the validator it returns `false`, keeps the previous value and records the error text |
| ResetAllValues | Reset the values of all properties in the grid |
| IsModified / GetModifiedProperties | Grid level: whether any property is modified / get all modified properties |
| SaveValuesToFile / LoadValuesFromFile | Save/load the current values of all properties as XML (name IDs are saved too and matched first when loading, so loading still works after switching language) |
| PropertyGridGroup::SetReadOnly / IsReadOnly | Group-level read-only (applied to all properties in the group, including properties added later) |
| PropertyGridGroup::SetEnableProperties / IsPropertiesEnabled | Group-level enable/disable (applied to all properties in the group, including properties added later) |

Value-changed events at grid level and property level (the event bubbles up the parent chain, and `args.GetSender()` is the property control that changed):

```cpp
// Grid level: any property value changed (implemented with AttachBubbledEvent internally)
pPropertyGrid->AttachValueChanged([](const ui::EventArgs& args) {
    ui::PropertyGridProperty* pProperty = dynamic_cast<ui::PropertyGridProperty*>(args.GetSender());
    // args.wParam points to the old value string, args.lParam points to the new value string
    return true;
});

// Property level: a single property value changed
pProperty->AttachValueChanged([](const ui::EventArgs& args) { return true; });
```

### Usability

| Interface | Description |
| :--- | :--- |
| ExpandAllGroups / CollapseAllGroups / SetExpandAllGroups | Expand/collapse all groups |
| SortProperties(bool bAscending) | Sort properties inside each group by property name |
| SetFilterText / GetFilterText | Filter by property name or group name (case insensitive); matched groups are expanded automatically |
| SetEnableFilterBox / IsFilterBoxVisible | Show/hide the filter box (requires the filter control declared in `property_grid.xml`; the default layout includes a "×" close button that hides the filter box and clears the filter text) |
| SetShowDescriptionToolTip / IsShowDescriptionToolTip | Show the property description when hovering over the property name |
| ShowDescriptionMessage | Show a message (e.g. a validation error) in the description area |

The filter box must be declared in `property_grid.xml` (included by default; the control name is fixed to
`duilib_property_grid_search_box`, and its parent row is `duilib_property_grid_filter_area` with `visible="false"` by default;
the close button is fixed to `duilib_property_grid_filter_close` and is not created when it is absent):

```xml
<HBox name="duilib_property_grid_filter_area" width="100%" height="32" padding="6,4,6,4" visible="false">
    <RichEdit class="property_grid_search_edit" name="duilib_property_grid_search_box" width="stretch"/>
    <Button class="property_grid_filter_close" name="duilib_property_grid_filter_close"
            tooltip_text_id="STRID_PUBLIC_PROPERTY_SEARCH_CLOSE"/>
</HBox>
```

## Attributes of ColorPicker (inherits Window attributes)
ColorPicker is a standalone window (based on `WindowImplBase`) used to select a color. Its default skin folder is `public` and its skin file is `public/color/color_picker.xml`.
The `examples/ColorPicker` and `examples/controls` sample programs demonstrate both non-modal and modal usage:

```cpp
ui::ColorPicker* pColorPicker = new ui::ColorPicker;
ui::WindowCreateParam createParam;
createParam.m_dwStyle = ui::kWS_POPUP;
// By default the window is positioned according to the create param (see m_bCenterWindow in the Window doc),
// keeping the original positioning behavior unchanged
pColorPicker->CreateWnd(this, createParam);   // Non-modal window; ShowModalFake() can be called afterwards
// pColorPicker->DoModal(this, createParam); // Modal window
```

> `kWS_EX_LAYERED` has been removed: the code that set the layered-window bit through `m_dwExStyle`
> has been deleted. The layered window is derived internally from `layered_window`, shadow,
> `opacity` and `alpha` settings; no manual setup is required.

By default the window does **not** adjust its position automatically; it is positioned entirely according to the
create param (e.g. `m_bCenterWindow`), so the original behavior for other callers (such as the PropertyGrid color
property and the `examples/controls` sample) is preserved.

If you want the window to attach itself next to the parent window and **avoid fully covering it**, call
`SetAdjustWindowPos(true)` before `CreateWnd` to enable the switch (only the `examples/ColorPicker` sample enables it):

```cpp
pColorPicker->SetAdjustWindowPos(true);       // Enable the "do not cover the parent" side-placement
createParam.m_bCenterWindow = false;          // Also disable centering so the side-placement is final (no center-then-move flicker)
pColorPicker->CreateWnd(this, createParam);
```

When enabled, the window attaches next to the parent: on the right when it fits, otherwise on the left.
When the parent is centered and there is not enough room on either side, ColorPicker nudges
the parent window a little to the left first and then sits on its right, so the parent is **not covered at all**
(this only triggers when the parent is centered with tight space, and is a minimal move; on very small screens it
falls back to the work-area edge, covering as little as possible).
Note: when the switch is enabled you must set `m_bCenterWindow` to `false`; otherwise the framework centers the
window once more after creation and the picker corrects its position afterwards (the window briefly appears in the
middle before moving aside).

Main interfaces:

| Interface | Description |
| :--- | :--- |
| SetAdjustWindowPos | Enable/disable the "do not cover the parent" side-placement (default `false`, keeps the original positioning logic; set to `true` so the window attaches next to the parent after creation to avoid covering it) |
| SetSelectedColor / GetSelectedColor | Set the initial color (may also be called before the window is created; it is applied once creation finishes) / get the finally selected color |
| AttachSelectColor | Color change callback; `wParam` is the new color and `lParam` is the old color (convert with `UiColor((uint32_t)wParam)`) |
| AttachWindowClose | Window close callback; `wParam` is the close reason (`kWindowCloseNormal`, `kWindowCloseOK`, `kWindowCloseCancel`) |

The window has two built-in "Copy color value" buttons (on the ARGB input row and in the new-color preview area). Clicking one writes the current color text (e.g. `#AARRGGBB`) to the system clipboard and shows a non-modal Toast ("Copied") as feedback; the toast disappears after about 1.5 seconds and never steals focus from the parent window.

The ColorPicker window is composed of the following child controls, which can also be used separately in XML.

### ColorControl (inherits Control attributes)
A color-spectrum picker that displays a color bitmap; clicking or dragging the mouse selects a color. It has no dedicated XML attributes; its appearance is controlled by the `Control` attributes.

```cpp
void SelectColor(const UiColor& color); // Set the current color
void AttachSelectColor(const EventCallback& callback, EventCallbackID callbackID = 0); // Color selection changed
```

Selecting a color sends the `kEventSelectColor` event: `wParam` is the new color value and `lParam` is the old color value.

### ColorSlider (inherits Slider attributes)
A color channel slider used to adjust one channel of ARGB / HSV / HSL. It has no dedicated XML attributes; its appearance and behavior inherit from `Slider`, and the gradient background is drawn internally according to the current color.

```cpp
void SetColorInfo(const UiColor& color, ColorAdjustMode adjustMode);
void SetColorInfo(const ColorHSV& color, ColorAdjustMode adjustMode);
void SetColorInfo(const ColorHSL& color, ColorAdjustMode adjustMode);
```

### ColorPickerRegular (inherits VirtualVTileListBox attributes)
A regularly arranged common-color panel. Supported attributes:

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| color_type | "default" | string | Color data source: "default" uses the default color table, "basic" uses the basic color table |
| item_size | | size | Size of each color block, e.g. "40,20" (inherited from VirtualVTileListBox) |
| columns | | int | Number of displayed columns, e.g. "10" (inherited from VirtualVTileListBox) |

C++ interfaces: `SelectColor`, `GetSelectedColor`, `SetColumns`, `AttachSelectColor`; selecting a color sends the `kEventSelectColor` event.

### ColorPickerStandard (inherits Control attributes)
A standard color map (hexagonal color gamut) picker. It has no dedicated XML attributes. C++ interfaces: `SelectColor`, `AttachSelectColor`.

### ColorPickerStandardGray (inherits Control attributes)
A standard gray map (lightness hexagonal gamut) picker. It has no dedicated XML attributes. C++ interfaces: `SelectColor`, `AttachSelectColor`.

### ColorPickerCustom (inherits Box attributes)
A custom color panel combining spectrum picking, common colors, ARGB/HSV/HSL numeric editing, and sliders. It has no dedicated XML attributes, but it looks up child controls by fixed names, so the child controls' `name` values must match the following:

| Purpose | Child control names |
| :--- | :--- |
| Spectrum picking | color_picker_custom_spectrum (`ColorControl`) |
| Common colors | color_picker_custom_regular (`ColorPickerRegular`) |
| Color text | color_picker_new_color_edit (`RichEdit`) |
| ARGB channels | color_picker_edit_RGB_A / color_picker_slider_RGB_A |
| RGB channels | color_picker_edit_RGB_R/G/B and color_picker_slider_RGB_R/G/B |
| HSV channels | color_picker_edit_HSV_H/S/V and color_picker_slider_HSV_H/S/V |
| HSL channels | color_picker_edit_HSL_H/S/L and color_picker_slider_HSL_H/S/L |

C++ interfaces: `SelectColor`, `AttachSelectColor`. For the complete layout, see `public/color/color_picker.xml`.

The ColorPicker control inherits the `Window` attributes. For more available attributes, please refer to the `Window` attributes.

## Attributes of ControlDragable (inherits Control attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| drag_order | true | bool | Whether to support drag to adjust order (within the same container) |
| drag_alpha | 216 | int | Opacity of the control when dragging to reorder (0 - 255) |
| drag_out | true | bool | Whether to support drag-out operation (between different containers in the same window) |

The ControlDragable control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of CefControl (inherits Control attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| url |  | string | After the control is created successfully, navigate to this URL |
| url_is_local_file |  | string | Whether the URL specified by url is a local file; if it is a local file and a relative path is specified, the root directory is the directory where the executable program is located |
| F11 | true | bool | Whether to allow the F11 shortcut key (page fullscreen / exit page fullscreen) |
| F12 | true | bool | Whether to allow the F12 shortcut key (show/hide developer tools) |
| download_favicon_image | false | bool | Whether to download the website's FavIcon |

The CefControl control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of WebView2Control (inherits Control attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| url |  | string | After the control is created successfully, navigate to this URL |
| url_is_local_file |  | string | Whether the URL specified by url is a local file; if it is a local file and a relative path is specified, the root directory is the directory where the executable program is located |
| F11 | true | bool | Whether to allow the F11 shortcut key (page fullscreen / exit page fullscreen) |
| F12 | true | bool | Whether to allow the F12 shortcut key (show/hide developer tools) |
| devtools_enabled | true | bool | Whether to allow opening developer tools |

The WebView2Control control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of IconControl (inherits Control attributes)
The IconControl control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

## Attributes of BitmapControl (inherits Box attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| bitmap_halign  | left | string | Horizontal alignment of the image, optional values: "left", "center", "right" |
| bitmap_valign  | top | string | Vertical alignment of the image, optional values: "top", "center", "bottom" |
| bitmap_alpha  | 255 | int | Opacity when drawing the image, optional values: 0 - 255 |
| bitmap_dest  |  | rect | Position and size of the image drawing destination area (relative to the control area)|
| bitmap_src  |  | rect | Position and size of the image drawing source area|
| bitmap_margin  |  | rect | Margin in the drawing destination area (if the dest value is specified, this value is invalid)|
| bitmap_adaptive_dest_rect  | false | bool | Whether to automatically adapt to the destination area when drawing (scale the image proportionally)|
| bitmap_stretch  | false | bool | Whether to stretch the image when drawing (mutually exclusive with IsAdaptiveDestRect(), and lower priority than IsAdaptiveDestRect())|
| bitmap_multi_thread  | true | bool | Whether to support multi-threaded operation of bitmap data (if not called, defaults to true, meaning multi-threaded bitmap data operation is supported by default)|

The BitmapControl control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of AddressBar (inherits HBox attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| address_path |  | string | Set the path |
| path_tooltip | true | bool | Set whether to display the path tooltip |
| return_update_ui | true | bool | Set to automatically update the display control when Enter is pressed |
| esc_update_ui | true | bool | Set to automatically update the display control when ESC is pressed |
| kill_focus_update_ui | true | bool | Set to automatically update the display control when focus is lost |
| rich_edit_class | "address_bar_edit" | string | Set the Class of the edit box |
| reset_button_class | "address_bar_reset_btn" | string | Set the Class of the "restore current path" button on the right side of the edit box |
| sub_path_hbox_class | "address_bar_sub_path_hbox"| string | Set the Class of the container (HBox) for the address bar path; each sub-path has one HBox container |
| sub_path_button_class | "address_bar_sub_path_btn"| string | Set the Class of the address bar sub-path button |
| sub_path_root_class | "address_bar_sub_path_root" | string | Set the Class of the address bar root path ("/" path) |
| sub_path_drive_class | "address_bar_sub_path_drive" | string | Set the Class of the drive path |
| sub_path_current_class | "address_bar_sub_path_btn_current" | string | Set the Class of the current path button |
| collapse_button_class | "address_bar_sub_path_collapse" | string | Set the Class of the path collapse button |
| path_separator_class | "address_bar_path_separator" | string | Set the Class of the address bar path separator |
| right_padding | 16 | int | Set the right padding |
| empty_display_text |  | string | Set the text displayed when the path is empty |
| empty_display_text_id |  | string | Set the multi-language ID of the text displayed when the path is empty |
| history_enabled | true | bool | Whether history is enabled |
| max_history | 20 | int | Maximum number of history entries |
| drop_navigation | true | bool | Whether drag-and-drop navigation is enabled |
| default_context_menu | false | bool | Whether to use the default context menu |
| history_file |  | string | History file path |

The AddressBar control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

## Attributes of ChildWindow (inherits Box attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| child_window_margin |   | UiMargin | Set the margin of the child window; other controls can be placed in the margin space |

The ChildWindow control inherits the `Box` attributes. For more available attributes, please refer to the `Box` attributes.

## Attributes of StatusBar (inherits HBox attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| separator_width | 1 | int | Width of the separator line between adjacent status panes (pixels; 0 disables the separator) |
| separator_color | "border_window" | string | Separator line color (semantic color name or color value) |
| size_grip | false | bool | Whether to draw a size grip at the bottom-right corner |
| size_grip_resize | true | bool | Whether the size grip participates in window drag-resize. When true and the status bar sits at the bottom-right corner of the window client area, the window's bottom-right resize area (the right/bottom of `size_box`) is enlarged automatically to cover the grip, so the window can really be resized by dragging. When false the grip is only a visual hint. Note the effect is window-level: after enlarging, a strip along the window bottom edge also becomes resizable. The window must be resizable in the first place: Windows is by default; on SDL and similar platforms declare a non-zero `size_box` on the Window in XML |
| size_grip_color | "border_window" | string | Size grip color (semantic color name or color value) |

The StatusBar control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

A status bar shows status hints such as cursor position, character count, connection state and background progress; it is a common element in editors, IDEs and communication apps.
StatusBar is a horizontal container (it inherits from `HBox`); each child control is a "status pane" (usually a `Label` / `IconControl` / `Progress`):
panes can use a fixed width or stretch (width="stretch") and otherwise keep all the layout capabilities of `HBox`. Vertical separators are drawn automatically
between adjacent panes, and can be disabled or resized via `separator_width` and recolored via `separator_color`. An optional size grip (`size_grip`) can be drawn at the bottom-right corner.

Status panes can also be addressed **by index**: indexes start at 0, follow layout order, and count only visible panes (invisible panes do not occupy an index), so they match the pane order you see.
Application code no longer needs `FindControl` + `dynamic_cast` to reach a child `Label`; pane contents can be read and written by index directly.
Indexes are renumbered whenever the pane set changes (children added/removed, visibility changed).

XML example:
```xml
<StatusBar name="status_bar" width="stretch" height="30" bkcolor="bg_window_card" border_size="0,1,0,0" bordercolor="border_window" size_grip="true">
    <Label name="sb_state" text="Ready" width="110" valign="center" padding="10,0,10,0"/>
    <Label name="sb_conn" text="Connected" width="140" valign="center" padding="10,0,10,0"/>
    <Progress name="sb_progress" width="stretch" min="0" max="100" value="60" valign="center" bkcolor="bg_progress_track" progress_color="bg_progress"/>
</StatusBar>
```

Related C++ APIs:
```cpp
// separators
void SetSeparatorWidth(int32_t nWidth);      // separator width (0 disables it)
void SetSeparatorColor(const DString& strColor);

// size grip
void SetShowSizeGrip(bool bShow);            // bottom-right size grip
void SetSizeGripResize(bool bResize);        // whether the grip drag-resizes the window (default true)
bool  IsSizeGripResize() const;
void SetSizeGripColor(const DString& strColor);

// status pane (cell) index APIs
size_t   GetPanelCount() const;                          // pane count (visible panes only)
Control* GetPanel(size_t nIndex) const;                  // pane by index; nullptr when out of range
int32_t  GetPanelIndex(Control* pPanel) const;           // index of a pane; -1 when not a pane
Control* FindPanel(const DString& strName) const;        // pane by name
bool     SetPanelText(size_t nIndex, const DString& strText); // set pane text (Label/RichEdit-like panes)
DString  GetPanelText(size_t nIndex) const;              // get pane text
```

Using the pane index APIs:
```cpp
ui::StatusBar* pStatusBar = dynamic_cast<ui::StatusBar*>(FindControl(_T("status_bar")));
if (pStatusBar != nullptr) {
    //pane 0 is the "state" pane: set its text by index, no need to FindControl the child Label
    pStatusBar->SetPanelText(0, _T("State: Busy"));

    //read back and reverse lookup
    DString strText = pStatusBar->GetPanelText(0);
    ui::Control* pPanel = pStatusBar->GetPanel(0);
    int32_t nIndex = pStatusBar->GetPanelIndex(pPanel);   // 0
}
```

## Attributes of ToolBar (inherits HBox attributes)
| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| overflow | true | bool | Whether to enable overflow collapsing (automatically hide trailing children when there is not enough width) |
| overflow_button_class |  | string | Style Class of the "more" button on the right (a style from global.xml; empty means no style) |
| overflow_button_width | 0 | int | Width of the "more" button in pixels (0 means auto-size to content) |
| overflow_button_text | ">>" | string | Text shown on the "more" button |
| tool_class |  | string | Default style Class used when creating tool buttons dynamically |
| tool_checkbox_class |  | string | Default style Class used when creating checkable tool items dynamically (falls back to `tool_class` when empty) |
| tool_separator_class |  | string | Default style Class used when creating separators dynamically |

The ToolBar control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

A toolbar holds a row of tool buttons and is a common shell element in editors, IDEs and office apps.
ToolBar is a horizontal container (it inherits from `HBox`); its children are laid out horizontally and keep all the layout capabilities of `HBox`.
Separators inside a toolbar can simply use the `Line` control (`vertical="true"`).
When there is not enough width for trailing children, they are hidden automatically and a "more" button (default text `>>`) is shown at the right end.
Clicking that button pops up a flyout listing the collapsed children; clicking an item in the flyout fires the callback registered via `AttachOverflowItemActivated`
(its argument is the `name` of the clicked child), so the application layer can dispatch commands.
Collapsing is recalculated automatically when the window width changes, and previously collapsed items are restored when there is enough width again.

### Tool item management

Besides writing `Button` / `CheckBox` / `Line` directly in XML, ToolBar provides item management APIs for dynamic creation and removal:

- `AddToolButton` / `AddToolCheckBox` / `AddToolSeparator` / `AddTool` / `InsertTool`: create and append/insert items;
- `RemoveTool` / `RemoveToolAt` / `RemoveAllTools`: remove items (the controls are destroyed);
- `FindTool` / `GetToolAt` / `GetToolCount` / `GetToolIndex`: query by name or index;
- `SetToolChecked` / `IsToolChecked`, `SetToolEnabled` / `IsToolEnabled`, `SetToolVisible` / `IsToolVisible`: state control.

Conventions:

- when `name` is empty, `tool_1`, `tool_2`... is generated automatically; adding an item with an existing name fails;
- index-based APIs (`GetToolAt` / `RemoveToolAt` / `GetToolIndex`) count tool items only and **exclude the internal "more" button**;
- a checkable tool item uses the `CheckBox` **selected state** (`IsSelected` / `Selected`) rather than the check-icon mode;
- items created through `AddTool*` and static `Button` / `CheckBox` children in XML are both bound to the tool item events automatically.

Tool item events:

```cpp
// A tool item was clicked (directly or activated from the "more" flyout); the argument is the item name
void AttachToolItemClick(ToolItemClickEvent callback);
void ClearToolItemClick();

// The checked state of a checkable tool item changed
void AttachToolItemCheckedChanged(ToolItemCheckedChangedEvent callback);
void ClearToolItemCheckedChanged();
```

When a checkable item is activated from the "more" flyout, its selected state is toggled first, then the click and checked-changed callbacks fire, and finally `OverflowItemActivated` is still dispatched.

XML example:
```xml
<ToolBar name="main_toolbar" width="stretch" height="36" padding="8,0,8,0" child_margin_x="4"
         overflow_button_class="btn_global" overflow_button_width="28" overflow_button_text="&#187;">
    <Button class="btn_global" name="tb_new" text="New" width="64" height="28"/>
    <Button class="btn_global" name="tb_open" text="Open" width="64" height="28"/>
    <Line vertical="true" line_color="border_window" line_width="1" width="9" height="18" valign="center"/>
    <Button class="btn_global" name="tb_save" text="Save" width="64" height="28"/>
</ToolBar>
```

Dynamic creation example:
```xml
<ToolBar name="dynamic_toolbar" width="stretch" height="30"
         tool_class="toolbar_btn" tool_checkbox_class="toolbar_checkbox"
         tool_separator_class="toolbar_separator"/>
```

```cpp
ui::ToolBar* pToolBar = dynamic_cast<ui::ToolBar*>(FindControl(_T("dynamic_toolbar")));
pToolBar->AttachToolItemClick([](const DString& itemName) {
    // itemName is the tool item name
});
pToolBar->AttachToolItemCheckedChanged([](const DString& itemName, bool bChecked) {
    // checked state changed
});
pToolBar->AddToolButton(_T("tb_bold"), _T("Bold"));
pToolBar->AddToolCheckBox(_T("tb_italic"), _T("Italic"), false);
pToolBar->AddToolSeparator();
pToolBar->SetToolChecked(_T("tb_italic"), true);       // does not fire callbacks
pToolBar->RemoveTool(_T("tb_bold"));                   // removes and destroys the control
```

Related C++ APIs:
```cpp
// Tool item management and queries
Button* AddToolButton(const DString& strName, const DString& strText,
                      const DString& strClass = DString(), bool bTextId = false);
CheckBox* AddToolCheckBox(const DString& strName, const DString& strText,
                          bool bChecked = false, const DString& strClass = DString(),
                          bool bTextId = false);
Line* AddToolSeparator(const DString& strName = DString(), const DString& strClass = DString());
bool AddTool(Control* pControl, const DString& strName = DString());
bool InsertTool(size_t nIndex, Control* pControl, const DString& strName = DString());

size_t GetToolCount() const;                           // tool item count (excluding the "more" button)
Control* GetToolAt(size_t nIndex) const;               // get a tool item by index
Control* FindTool(const DString& strName) const;       // find by name
size_t GetToolIndex(const DString& strName) const;     // index by name; Box::InvalidIndex when not found
bool HasTool(const DString& strName) const;

bool RemoveTool(const DString& strName);               // remove and destroy the control
bool RemoveToolAt(size_t nIndex);
void RemoveAllTools();

// Tool item state
bool SetToolChecked(const DString& strName, bool bChecked, bool bTriggerEvent = false);
bool IsToolChecked(const DString& strName) const;
bool SetToolEnabled(const DString& strName, bool bEnabled);
bool IsToolEnabled(const DString& strName) const;
bool SetToolVisible(const DString& strName, bool bVisible);
bool IsToolVisible(const DString& strName) const;

// Tool item events
void AttachToolItemClick(ToolItemClickEvent callback);
void ClearToolItemClick();
void AttachToolItemCheckedChanged(ToolItemCheckedChangedEvent callback);
void ClearToolItemCheckedChanged();

// Default style Classes
void SetToolClass(const DString& strClass);
void SetToolCheckBoxClass(const DString& strClass);
void SetToolSeparatorClass(const DString& strClass);

// Callback invoked when an overflow item is activated (its argument is the name of the clicked child)
void AttachOverflowItemActivated(OverflowItemActivatedEvent callback);
void ClearOverflowItemActivated();

void SetOverflowEnabled(bool bEnabled);                // enable overflow collapsing (enabled by default)
bool IsOverflowEnabled() const;
void SetOverflowButtonClass(const DString& strClass);  // style Class of the "more" button
DString GetOverflowButtonClass() const;
void SetOverflowButtonWidth(int32_t nWidth);           // "more" button width (0 means auto)
int32_t GetOverflowButtonWidth() const;
void SetOverflowButtonText(const DString& strText);    // text of the "more" button
DString GetOverflowButtonText() const;

bool IsOverflowing() const;                            // whether any child is currently collapsed
```

## Attributes of NavigationView (inherits HBox attributes)

NavigationView is a sidebar navigation container that combines "a left navigation pane + a right content area (page header + TabBox pages)" internally:
the pane holds a hamburger button, a pane title, a vertically scrollable nav item list and an optional bottom settings item;
clicking a nav item switches the content page by its `page` name and updates the page header;
the hamburger button toggles between expanded and compact states (compact mode shows icons only, hides group headers/separators,
and shows the full item text as a tooltip). It fits settings pages and desktop clients with "multiple pages + sidebar navigation".

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| pane_width | 220 | int | Pane width in the expanded state (pixels, DPI-aware; only positive values are accepted, <= 0 keeps the default) |
| compact_pane_width | 48 | int | Pane width in the compact state (pixels, DPI-aware; only positive values are accepted, <= 0 keeps the default) |
| pane_title |  | string | Pane title text (hidden automatically in the compact state) |
| pane_title_id |  | string | Pane title text ID (localized; takes precedence over pane_title) |
| toggle_icon |  | string | Image attribute string of the hamburger button icon, e.g. file='nav/hamburger.svg' width='16' height='16' |
| collapsed | false | bool | Whether the initial state is compact (true = icons only) |
| show_header | true | bool | Whether to show the content-area page header (shows the current item text) |
| settings_item | false | bool | Whether to show a settings item at the bottom of the pane (does not scroll with the list, excluded from index counting) |
| settings_page | settings | string | Content page name associated with the settings item |
| settings_text_id |  | string | Settings item text ID (localized; provided by the user) |
| settings_icon |  | string | Image attribute string of the settings item icon (provided by the user) |
| selected_id |  | string | Page name of the initially selected item; when empty or not found, the first selectable item (excluding the settings item) is selected |

The NavigationView control inherits the `HBox` attributes. For more available attributes, please refer to the `HBox` attributes.

### Routing rules for direct children

NavigationView overrides `AddItem`; direct children are routed by type:

- `NavigationViewItem`: goes to the nav item list in the left pane (header/separator also enter the list, only their rendering differs);
- `TabBox`: taken over as the content-area page container (only one is allowed; providing one explicitly lets the application drive page switching directly);
- other controls: enter the content area as pages; a TabBox is created automatically when none is provided explicitly.

Nav items and content pages are linked by `name`: the `page` attribute of a `NavigationViewItem` is the `name` of the content page control;
selecting that nav item switches the content-area TabBox to the matching page and syncs the page header text.
**Index convention**: indices returned by APIs such as `GetSelectedIndex` count only selectable items of the `item` form
(header/separator and the bottom settings item are excluded); `Box::InvalidIndex` is returned when nothing is selected.

### Attributes of NavigationViewItem (inherits Control attributes)

`NavigationViewItem` is the nav item control, used as a direct child of NavigationView. It custom-draws an "icon + text" row and supports three forms:

- `item` (default): a clickable nav item; when selected it shows a gray rounded pill + accent-colored text;
- `header`: a group header (small, muted color, not clickable, hidden in the compact state);
- `separator`: a separator line (hidden in the compact state).

Each form uses a fixed height (DIP, DPI-aware): item 36, header 32, separator 9.
Keyboard navigation is supported: items of the `item` form can receive focus via `Tab`, the Up/Down arrow keys move focus cyclically
among selectable items, and Enter/Space activates the current item; the disabled state (`enabled="false"`) ignores clicks and keys,
dims the text and icon, and disabling the currently selected item clears its selection and the page header (no implicit switch to another item).

| Attribute name | Default value | Parameter type | Purpose |
| :--- | :--- | :--- | :--- |
| text |  | string | Item text |
| text_id |  | string | Item text ID (localized; takes precedence over text) |
| icon |  | string | Image attribute string, e.g. file='nav/home.svg' width='16' height='16' |
| page |  | string | Name of the associated content page control (linked to the content area) |
| item_type | item | string | Form: item (default, clickable nav item) / header (group header; group_header is also accepted) / separator (separator line; sep is also accepted) |
| icon_size | 16 | int | Icon size (DIP, DPI-aware; only positive values are accepted) |
| icon_left | 16 | int | Left margin of the icon in the expanded state (DIP) |
| text_left | 44 | int | Left margin of the text in the expanded state (DIP) |
| text_right | 8 | int | Right margin of the text in the expanded state (DIP) |
| pill_radius | 6 | int | Corner radius of the selected/hovered pill (DIP) |
| pill_inset_x | 6 | int | Horizontal inset of the pill (DIP) |
| pill_inset_y | 3 | int | Vertical inset of the pill (DIP) |
| selected_bg_color | bg_list_item_selected | string | Selected background color name |
| hovered_bg_color | bg_list_item_hovered | string | Hovered background color name |
| selected_text_color | color_accent | string | Selected text color name |
| normal_text_color | text_default | string | Normal text color name |
| disabled_text_color | text_disabled | string | Disabled text color name |
| header_text_color | text_muted | string | Group header text color name |
| separator_color | border_window | string | Separator line color name |

The NavigationViewItem control inherits the `Control` attributes. For more available attributes, please refer to the `Control` attributes.

### XML example

```xml
<NavigationView name="nav" height="stretch"
                pane_width="220" compact_pane_width="48"
                pane_title_id="STRID_NAV_DEMO_TITLE" show_header="true"
                toggle_icon="file='nav/hamburger.svg' width='16' height='16'"
                settings_item="true" settings_page="page_settings"
                settings_text_id="STRID_NAV_SETTINGS"
                settings_icon="file='nav/settings.svg' width='16' height='16'"
                selected_id="page_home">
    <!-- Clickable nav items: page matches the content page name, clicking switches the page -->
    <NavigationViewItem text_id="STRID_NAV_PAGE_HOME"
                        icon="file='nav/home.svg' width='16' height='16'"
                        page="page_home"/>
    <NavigationViewItem text_id="STRID_NAV_PAGE_DASHBOARD"
                        icon="file='nav/dashboard.svg' width='16' height='16'"
                        page="page_dashboard"/>

    <!-- Group header and separator: not clickable, excluded from index counting -->
    <NavigationViewItem item_type="header" text_id="STRID_NAV_GROUP_WORKSPACE"/>
    <NavigationViewItem item_type="separator"/>

    <!-- Content area: an explicit TabBox hosts all pages, so the application can drive the page container directly -->
    <TabBox name="nav_content">
        <VBox name="page_home" bkcolor="bg_window_main">
            <Label text_id="STRID_NAV_PAGE_HOME" font="system_bold_16" text_color="text_default"/>
        </VBox>
        <VBox name="page_dashboard" bkcolor="bg_window_main">
            <Label text_id="STRID_NAV_PAGE_DASHBOARD" font="system_bold_16" text_color="text_default"/>
        </VBox>
        <VBox name="page_settings" bkcolor="bg_window_main">
            <Label text_id="STRID_NAV_SETTINGS" font="system_bold_16" text_color="text_default"/>
        </VBox>
    </TabBox>
</NavigationView>
```

For a full demo, see the "Nav Test" button in the controls sample (`bin/resources/themes/default/controls/navigation.xml`):
11 clickable nav items, 2 group headers, 2 separators and a bottom settings item, an explicit TabBox with multiple pages,
plus demos of dynamically adding/removing nav items and programmatic selection.

### C++ example

```cpp
ui::NavigationView* pNav = dynamic_cast<ui::NavigationView*>(FindControl(_T("nav")));

//Event listeners (all fired with NavigationView itself as the sender)
//Selection changed: wParam = new index, lParam = old index (Box::InvalidIndex when nothing was selected)
pNav->AttachNavSelectionChanged([](const ui::EventArgs& args) {
    size_t nNewIndex = (size_t)args.wParam;
    size_t nOldIndex = (size_t)args.lParam;
    return true;
});
//Also fires when clicking the already-selected item (useful for "refresh/scroll to top"): wParam = selectable item index
pNav->AttachNavItemClick([](const ui::EventArgs& args) {
    size_t nIndex = (size_t)args.wParam;
    return true;
});
//Pane about to collapse/expand: wParam = target state (1=collapsed, 0=expanded); returning false cancels the toggle
pNav->AttachNavPaneToggling([](const ui::EventArgs& args) {
    return true;
});
//Pane collapse/expand completed: wParam = current state (1=collapsed, 0=expanded)
pNav->AttachNavPaneToggled([](const ui::EventArgs& args) {
    return true;
});

//Programmatic selection: by content page name / by selectable index / by control pointer
pNav->SelectItem(_T("page_tools"));
pNav->SelectItemByIndex(0);

//Read back the current selection
size_t nIndex = pNav->GetSelectedIndex();       //Box::InvalidIndex when nothing is selected
DString strPage = pNav->GetSelectedPage();

//Expand/collapse the navigation pane
pNav->SetCollapsed(!pNav->IsCollapsed());

//Dynamically append a nav item: when the 4th argument is a page control, it is attached to the content area
//and linked with the nav item by name
ui::VBox* pPage = new ui::VBox(pNav->GetWindow());
pPage->SetName(_T("page_dynamic"));
ui::NavigationViewItem* pItem = pNav->AddNavItem(DString(),
                                                 _T("file='nav/star.svg' width='16' height='16'"),
                                                 _T("page_dynamic"), pPage);
if (pItem != nullptr) {
    pItem->SetItemText(_T("Dynamic item"));
    pNav->SelectItem(pItem);   //select the new item immediately
}

//Remove a nav item: the 2nd argument true also removes the associated content page.
//Note: containers default to auto_destroy_child=true, so the pointer is invalid after removal
pNav->RemoveNavItem(pItem, true);
```

### Events

| Event | wParam | lParam | Description |
| :--- | :--- | :--- | :--- |
| kEventNavigationItemClick | Selectable item index |  | Fired when a selectable nav item is clicked; also fires when clicking the already-selected item |
| kEventNavigationSelectionChanged | New index | Old index | Fired when the selection changes; Box::InvalidIndex when nothing is selected |
| kEventNavigationPaneToggling | Target state: 1=collapsed, 0=expanded |  | Fired before the pane collapses/expands; returning false from the handler cancels the toggle |
| kEventNavigationPaneToggled | Current state: 1=collapsed, 0=expanded |  | Fired after the pane has collapsed/expanded |

Main C++ APIs:

```cpp
//Selection
bool SelectItem(NavigationViewItem* pItem, bool bFireEvent = true);  //select by control pointer
bool SelectItem(const DString& strPageName);                          //select by content page name
bool SelectItemByIndex(size_t nIndex);                                //select by selectable index
NavigationViewItem* GetSelectedItem() const;                          //current item (nullptr when nothing is selected)
size_t GetSelectedIndex() const;                                      //current index (Box::InvalidIndex when nothing is selected)
DString GetSelectedPage() const;                                      //content page name of the current item

//Pane state
void SetCollapsed(bool bCollapsed);   //expand/collapse the navigation pane
bool IsCollapsed() const;

//Event listeners (equivalent to AttachEvent; event parameters see the table above)
void AttachNavItemClick(const EventCallback& callback, EventCallbackID callbackID = 0);
void AttachNavSelectionChanged(const EventCallback& callback, EventCallbackID callbackID = 0);
void AttachNavPaneToggling(const EventCallback& callback, EventCallbackID callbackID = 0);  //return false to cancel
void AttachNavPaneToggled(const EventCallback& callback, EventCallbackID callbackID = 0);

//Dynamically add/remove nav items
NavigationViewItem* AddNavItem(const DString& strTextId, const DString& strIcon,
                               const DString& strPage, Control* pPage = nullptr);
bool AddPage(Control* pPage);                                            //add a page to the content area alone
bool RemoveNavItem(NavigationViewItem* pItem, bool bRemovePage = false); //also remove the associated content page
void RemoveAllNavItems();                                                //remove all nav items (content pages are kept)
void SetItemEnabled(NavigationViewItem* pItem, bool bEnabled);           //disabled items ignore clicks/keys
```

Common NavigationViewItem APIs:

```cpp
void SetItemText(const DString& strText);        DString GetItemText() const;
void SetItemTextId(const DString& strTextId);    DString GetItemTextId() const;
DString GetDisplayText() const;                  //resolves text_id to the current language text first
void SetIconAttr(const DString& strIcon);        DString GetIconAttr() const;
void SetPageName(const DString& strPage);        DString GetPageName() const;
void SetItemType(ItemType itemType);             ItemType GetItemType() const;  //kItem/kHeader/kSeparator
bool IsSelectable() const;                       //whether it can be clicked/selected (item form only)
void SetSelected(bool bSelected);                bool IsSelected() const;       //selection is managed by NavigationView
void SetCompact(bool bCompact);                  bool IsCompact() const;        //compact state is switched by NavigationView
```
