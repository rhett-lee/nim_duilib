English | [简体中文](XmlNode.md)

> Last synced: 2026-11-30

# XML Node Name Reference

This document lists the control node names available in window XML and their mapping to C++ classes.

- An XML node name creates a control; the `class` attribute selects its style. They are different concepts.
- Not every C++ template type is registered as an XML node; unregistered types cannot be used directly in XML.
- Node names are case-sensitive. Copy the names from the tables below.

## Contents

- [1. Control Nodes](#1-control-nodes)
- [2. Window-Related Nodes](#2-window-related-nodes)
- [3. Common Conventions](#3-common-conventions)

## 1. Control Nodes
| Class name | XML node name | Associated header file | Remarks |
| :--- | :--- |:--- | :--- |
| Control | "Control" | [duilib/Core/Control.h](../duilib/Core/Control.h) | |
| ControlDragable | "ControlDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| ControlMovable | "ControlMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | Control that can be moved by dragging with the mouse |
| ControlResizable | "ControlResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | Control whose size can be changed by dragging with the mouse |
| Box | "Box"| [duilib/Core/Box.h](../duilib/Core/Box.h) | |
| XmlBox | "XmlBox"| [duilib/Box/XmlBox.h](../duilib/Box/XmlBox.h) | Container that loads XML content from the xml_file_path/res_path attribute |
| VBox | "VBox"| [duilib/Box/VBox.h](../duilib/Box/VBox.h) | |
| HBox | "HBox"| [duilib/Box/HBox.h](../duilib/Box/HBox.h) | |
| VFlowBox | "VFlowBox"| [duilib/Box/VBox.h](../duilib/Box/VBox.h) | |
| HFlowBox | "HFlowBox"| [duilib/Box/HBox.h](../duilib/Box/HBox.h) | |
| Panel | "Panel"| [duilib/Box/Panel.h](../duilib/Box/Panel.h) | Titled, collapsible panel container (float layout) |
| PanelHBox | "PanelHBox"| [duilib/Box/Panel.h](../duilib/Box/Panel.h) | Titled, collapsible panel container (horizontal layout) |
| PanelVBox | "PanelVBox"| [duilib/Box/Panel.h](../duilib/Box/Panel.h) | Titled, collapsible panel container (vertical layout) |
| BoxDragable | "BoxDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| HBoxDragable | "HBoxDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| VBoxDragable | "VBoxDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| BoxMovable | "BoxMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | Container that can be moved by dragging (float layout) |
| HBoxMovable | "HBoxMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | Container that can be moved by dragging (horizontal layout) |
| VBoxMovable | "VBoxMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | Container that can be moved by dragging (vertical layout) |
| BoxResizable | "BoxResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | Container resizable by dragging (float layout) |
| HBoxResizable | "HBoxResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | Container resizable by dragging (horizontal layout) |
| VBoxResizable | "VBoxResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | Container resizable by dragging (vertical layout) |
| TabBox | "TabBox"| [duilib/Box/TabBox.h](../duilib/Box/TabBox.h) | |
| VTileBox | "VTileBox"| [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | |
| HTileBox | "HTileBox"| [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | |
| GridBox | "GridBox"| [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | Grid layout container with cell merging |
| GridScrollBox | "GridScrollBox"| [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | Grid layout container with cell merging and scroll bars |
| ScrollBox | "ScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| VScrollBox | "VScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| HScrollBox | "HScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| VFlowScrollBox | "VFlowScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| HFlowScrollBox | "HFlowScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| VTileScrollBox | "VTileScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| HTileScrollBox | "HTileScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| ListBoxItem | "ListBoxItem"| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | |
| ListBoxItemH | "ListBoxItemH"| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | List item with horizontal layout |
| ListBoxItemV | "ListBoxItemV"| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | List item with vertical layout |
| VListBox | "VListBox"| [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | |
| HListBox | "HListBox"| [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | |
| VTileListBox | "VTileListBox"| [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | |
| HTileListBox | "HTileListBox"| [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | |
| VirtualVListBox | "VirtualVListBox"| [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | |
| VirtualHListBox | "VirtualHListBox"| [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | |
| VirtualVTileListBox | "VirtualVTileListBox"| [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | |
| VirtualHTileListBox | "VirtualHTileListBox"| [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | |
| ScrollBar | "ScrollBar"| [duilib/Core/ScrollBar.h](../duilib/Core/ScrollBar.h) | |
| Label | "Label"| [duilib/Control/Label.h](../duilib/Control/Label.h) | |
| LabelBox | "LabelBox"| [duilib/Control/Label.h](../duilib/Control/Label.h) | |
| LabelHBox | "LabelHBox"| [duilib/Control/Label.h](../duilib/Control/Label.h) | |
| LabelVBox | "LabelVBox"| [duilib/Control/Label.h](../duilib/Control/Label.h) | |
| Button | "Button"| [duilib/Control/Button.h](../duilib/Control/Button.h) | |
| ButtonBox | "ButtonBox"| [duilib/Control/Button.h](../duilib/Control/Button.h) | |
| ButtonHBox | "ButtonHBox"| [duilib/Control/Button.h](../duilib/Control/Button.h) | |
| ButtonVBox | "ButtonVBox"| [duilib/Control/Button.h](../duilib/Control/Button.h) | |
| CheckBox | "CheckBox"| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | |
| CheckBoxBox | "CheckBoxBox"| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | |
| CheckBoxHBox | "CheckBoxHBox"| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | |
| CheckBoxVBox | "CheckBoxVBox"| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | |
| Option | "Option"| [duilib/Control/Option.h](../duilib/Control/Option.h) | |
| OptionBox | "OptionBox"| [duilib/Control/Option.h](../duilib/Control/Option.h) | |
| OptionHBox | "OptionHBox"| [duilib/Control/Option.h](../duilib/Control/Option.h) | Radio button container with horizontal layout, derived from HBox |
| OptionVBox | "OptionVBox"| [duilib/Control/Option.h](../duilib/Control/Option.h) | Radio button container with vertical layout, derived from VBox |
| RadioButton | "RadioButton"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | Radio button control, same implementation as Option; preferred for new code |
| RadioButtonBox | "RadioButtonBox"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | Radio button container, derived from Box |
| RadioButtonHBox | "RadioButtonHBox"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | Radio button container with horizontal layout, derived from HBox |
| RadioButtonVBox | "RadioButtonVBox"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | Radio button container with vertical layout, derived from VBox |
| GroupBox | "GroupBox"| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | |
| GroupVBox | "GroupVBox"| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | |
| GroupHBox | "GroupHBox"| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | |
| Combo | "Combo"| [duilib/Control/Combo.h](../duilib/Control/Combo.h) | |
| ComboButton | "ComboButton"| [duilib/Control/ComboButton.h](../duilib/Control/ComboButton.h) | |
| CheckCombo | "CheckCombo"| [duilib/Control/CheckCombo.h](../duilib/Control/CheckCombo.h) | |
| FilterCombo | "FilterCombo"| [duilib/Control/FilterCombo.h](../duilib/Control/FilterCombo.h) | |
| DateTime | "DateTime"| [duilib/Control/DateTime.h](../duilib/Control/DateTime.h) | |
| Calendar | "Calendar"| [duilib/Control/Calendar.h](../duilib/Control/Calendar.h) | Calendar control with month/year/decade views and date selection |
| HotKey | "HotKey"| [duilib/Control/HotKey.h](../duilib/Control/HotKey.h) | |
| HyperLink | "HyperLink"| [duilib/Control/HyperLink.h](../duilib/Control/HyperLink.h) | |
| IPAddress | "IPAddress"| [duilib/Control/IPAddress.h](../duilib/Control/IPAddress.h) | |
| Line | "Line"| [duilib/Control/Line.h](../duilib/Control/Line.h) | |
| NavigationView | "NavigationView"| [duilib/Control/NavigationView.h](../duilib/Control/NavigationView.h) | Sidebar navigation control (left navigation pane + right content area), extends HBox |
| NavigationViewItem | "NavigationViewItem"| [duilib/Control/NavigationView.h](../duilib/Control/NavigationView.h) | Navigation item of NavigationView; supports item/header/separator forms |
| Progress | "Progress"| [duilib/Control/Progress.h](../duilib/Control/Progress.h) | |
| Slider | "Slider"| [duilib/Control/Slider.h](../duilib/Control/Slider.h) | |
| RangeSlider | "RangeSlider"| [duilib/Control/RangeSlider.h](../duilib/Control/RangeSlider.h) | Dual-handle range selection control |
| CircleProgress | "CircleProgress"| [duilib/Control/CircleProgress.h](../duilib/Control/CircleProgress.h) | |
| RichEdit | "RichEdit"| [duilib/Control/RichEdit.h](../duilib/Control/RichEdit.h) | |
| RichEdit2 | "RichEdit2"| [duilib/Control/RichEdit2.h](../duilib/Control/RichEdit2.h) | Rich text editor with document flow, derived from ScrollBox |
| SpinBox | "SpinBox"| [duilib/Control/SpinBox.h](../duilib/Control/SpinBox.h) | Numeric input box, derived from RichEdit, supports step/range/spin buttons |
| SearchBox | "SearchBox"| [duilib/Control/SearchBox.h](../duilib/Control/SearchBox.h) | Composite search box with left icon, edit box and clear button, derived from HBox |
| TagInput | "TagInput"| [duilib/Control/TagInput.h](../duilib/Control/TagInput.h) | Composite tag input: commits tags on Enter/delimiter with removable tags and auto wrapping, derived from Box |
| AutoComplete | "AutoComplete"| [duilib/Control/AutoComplete.h](../duilib/Control/AutoComplete.h) | Auto-complete input: shows a candidate popup below the edit box as you type (using Flyout), supports prefix/contains matching, derived from Box |
| Switch | "Switch"| [duilib/Control/Switch.h](../duilib/Control/Switch.h) | Toggle switch control derived from CheckBox with sliding animation and color transition |
| Badge | "Badge"| [duilib/Control/Badge.h](../duilib/Control/Badge.h) | Badge control derived from Label for unread counts/red dots; shows "99+" when exceeding the limit, hidden automatically when count<=0 |
| Avatar | "Avatar"| [duilib/Control/Avatar.h](../duilib/Control/Avatar.h) | Avatar control with circular/square clipping and a placeholder image |
| Mask | "Mask"| [duilib/Control/Mask.h](../duilib/Control/Mask.h) | Mask/overlay layer control for modal dimming, onboarding masks and loading overlays; supports punching out a highlight over a control and click-through inside the highlight, derived from Box |
| RichText | "RichText"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | |
| RichTextBox | "RichTextBox"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | Rich text container (float layout) |
| RichTextHBox | "RichTextHBox"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | Rich text container (horizontal layout) |
| RichTextVBox | "RichTextVBox"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | Rich text container (vertical layout) |
| Split | "Split"| [duilib/Control/Split.h](../duilib/Control/Split.h) | |
| SplitBox | "SplitBox"| [duilib/Control/Split.h](../duilib/Control/Split.h) | |
| TabCtrl | "TabCtrl"| [duilib/Control/TabCtrl.h](../duilib/Control/TabCtrl.h) | |
| TabCtrlItem | "TabCtrlItem"| [duilib/Control/TabCtrl.h](../duilib/Control/TabCtrl.h) | |
| TreeNode | "TreeNode"| [duilib/Control/TreeView.h](../duilib/Control/TreeView.h) | |
| TreeView | "TreeView"| [duilib/Control/TreeView.h](../duilib/Control/TreeView.h) | |
| DirectoryTree | "DirectoryTree"| [duilib/Control/DirectoryTree.h](../duilib/Control/DirectoryTree.h) | |
| ListCtrl | "ListCtrl"| [duilib/Control/ListCtrl.h](../duilib/Control/ListCtrl.h) | |
| PropertyGrid | "PropertyGrid"| [duilib/Control/PropertyGrid.h](../duilib/Control/PropertyGrid.h) | |
| ColorControl | "ColorControl"| [duilib/Control/ColorControl.h](../duilib/Control/ColorControl.h) | Control that displays a color and opens a picker when clicked |
| ColorSlider | "ColorSlider"| [duilib/Control/ColorSlider.h](../duilib/Control/ColorSlider.h) | Color channel slider (ARGB/HSV/HSL) |
| ColorPickerRegular | "ColorPickerRegular"| [duilib/Control/ColorPickerRegular.h](../duilib/Control/ColorPickerRegular.h) | Color palette arranged in a regular grid |
| ColorPickerStandard | "ColorPickerStandard"| [duilib/Control/ColorPickerStandard.h](../duilib/Control/ColorPickerStandard.h) | Standard color map picker |
| ColorPickerStandardGray | "ColorPickerStandardGray"| [duilib/Control/ColorPickerStandardGray.h](../duilib/Control/ColorPickerStandardGray.h) | Standard gray map picker |
| ColorPickerCustom | "ColorPickerCustom"| [duilib/Control/ColorPickerCustom.h](../duilib/Control/ColorPickerCustom.h) | Custom color picker panel |
| Chart | "Chart"| [duilib/Control/Chart.h](../duilib/Control/Chart.h) | Chart control |
| Marquee | "Marquee"| [duilib/Control/Marquee.h](../duilib/Control/Marquee.h) | Marquee/scrolling text control |
| Timeline | "Timeline"| [duilib/Control/Timeline.h](../duilib/Control/Timeline.h) | Timeline control |
| Stepper | "Stepper"| [duilib/Control/Stepper.h](../duilib/Control/Stepper.h) | Steps control |
| Rating | "Rating"| [duilib/Control/Rating.h](../duilib/Control/Rating.h) | Rating control |
| Carousel | "Carousel"| [duilib/Control/Carousel.h](../duilib/Control/Carousel.h) | Carousel control |
| Pagination | "Pagination"| [duilib/Control/Pagination.h](../duilib/Control/Pagination.h) | Pagination control |
| Breadcrumb | "Breadcrumb"| [duilib/Control/Breadcrumb.h](../duilib/Control/Breadcrumb.h) | Breadcrumb navigation control |
| CascadingSelect | "CascadingSelect"| [duilib/Control/CascadingSelect.h](../duilib/Control/CascadingSelect.h) | Cascading selection control |
| Popover | "Popover"| [duilib/Control/Popover.h](../duilib/Control/Popover.h) | Floating layer control that can be anchored to another control |
| Popconfirm | "Popconfirm"| [duilib/Control/Popconfirm.h](../duilib/Control/Popconfirm.h) | Bubble confirmation control (confirm/cancel) |
| TreeGrid | "TreeGrid"| [duilib/Control/TreeGrid.h](../duilib/Control/TreeGrid.h) | Tree grid control with check boxes and multiple columns |
| IconControl | "IconControl"| [duilib/Control/IconControl.h](../duilib/Control/IconControl.h) | Icon control |
| BitmapControl | "BitmapControl"| [duilib/Control/BitmapControl.h](../duilib/Control/BitmapControl.h) | Bitmap control, derived from Box |
| AddressBar | "AddressBar"| [duilib/Control/AddressBar.h](../duilib/Control/AddressBar.h) | Address bar control |
| UrlBar | "UrlBar"| [duilib/Control/UrlBar.h](../duilib/Control/UrlBar.h) | Browser address bar control, derived from HBox; see [UrlBar.en.md](UrlBar.en.md) |
| MenuBar | "MenuBar"| [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | Menu bar control, derived from HBox, hosts top-level menus |
| StatusBar | "StatusBar"| [duilib/Control/StatusBar.h](../duilib/Control/StatusBar.h) | Status bar control |
| ToolBar | "ToolBar"| [duilib/Control/ToolBar.h](../duilib/Control/ToolBar.h) | Tool bar control |
| ChildWindow | "ChildWindow"| [duilib/Control/ChildWindow.h](../duilib/Control/ChildWindow.h) | Child window control, derived from Box, embeds other window content |
| CefControl | "CefControl"| [duilib/CEFControl/CefControl.h](../duilib/CEFControl/CefControl.h) | Registered and created by CefManager at runtime |
| WebView2Control | "WebView2Control"| [duilib/WebView2/WebView2Control.h](../duilib/WebView2/WebView2Control.h) | Registered and created by WebView2Manager at runtime |

> **Note**: node names of the `Option` / `RadioButton` family match their `GetType()` return values exactly — mixing tags breaks that invariant; all container forms such as `<OptionHBox>` and `<RadioButtonVBox>` are registered, so there is no need to fall back to a `<Option>` wrapping an `<HBox>`.

## 2. Window-Related Nodes
| Class name | XML node name | Associated header file | Remarks |
| :--- | :--- |:--- | :--- |
| Window (Window) | "Window" | [duilib/Core/Window.h](../duilib/Core/Window.h) | |
| Menu (Menu) | "Menu" | [duilib/Control/Menu.h](../duilib/Control/Menu.h) | |
| SubMenu (SubMenu) | "SubMenu" | [duilib/Control/Menu.h](../duilib/Control/Menu.h) | |
| MenuItem (MenuItem) | "MenuItem" | [duilib/Control/Menu.h](../duilib/Control/Menu.h) | |
| Menu list (MenuListBox) | "MenuListBox" | [duilib/Control/MenuListBox.h](../duilib/Control/MenuListBox.h) | Created by `Menu::CreateControl`, derived from VListBox, hosts menu items |
| Menu bar (MenuBar) | "MenuBar" | [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | Can also be used as a normal control inside a window |
| Menu bar item (MenuBarItem) | "MenuBarItem" | [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | Only valid as a child of `MenuBar`, parsed specially by `WindowBuilder` |
## 3. Common Conventions

### 3.1 XML node vs class

```xml
<Button class="btn_primary" name="btn_ok" text="OK"/>
```

- `Button` is the XML node name and determines which C++ control class is created.
- `btn_primary` is the `class`, which selects the control's style, colors, images, and other appearance.
- The same node can use different classes, but the node name cannot be replaced with an arbitrary class name.

### 3.2 Template types and node names

`WindowBuilder` registers **concrete types produced by instantiating the templates**; a template itself cannot be used as an XML node name:

- Do not write `<OptionTemplate>` or `<CheckBoxTemplate>`; use the instantiated node names instead, such as `Option`, `OptionBox`, `OptionHBox`, `OptionVBox`.
- Whether a type can be used in XML is determined solely by the registration table in `WindowBuilder`.

### 3.3 Nodes registered at runtime

The following nodes are registered by their managers at runtime; they may fail to create if initialization order is wrong:

- `CefControl`: registered by `CefManager`.
- `WebView2Control`: registered by `WebView2Manager`.
- `MenuListBox`: created by `Menu` when a menu is created; usually not written directly in normal window XML.

### 3.4 Common mistakes

- Treating a class as a node, for example `<btn_primary .../>`.
- Using a nonexistent `Edit` node; text input uses `RichEdit`.
- Wrong node-name case, such as `button` or `vbox`.
- Using `MenuListBox` or `MenuBarItem` in normal window XML without the corresponding `Menu` / `MenuBar` parent.