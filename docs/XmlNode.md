简体中文 | [English](XmlNode.en.md)

# XML 节点名称参考

本文列出窗口 XML 中可用的控件节点名称，以及节点与 C++ 类的对应关系。

- XML 节点名用于创建控件，`class` 属性用于指定控件样式，两者不是一回事。
- 并不是所有 C++ 模板类型都注册了 XML 节点；没有注册的类型不能直接写在 XML 中。
- 节点名称区分大小写，建议直接复制本文表格中的名称。

## 目录

- [1. 控件节点](#1-控件节点)
- [2. 窗口相关节点](#2-窗口相关节点)
- [3. 常见约定](#3-常见约定)

## 1. 控件节点
| 类名称 | XML节点名称 |关联头文件| 备注 |
| :--- | :--- |:--- | :--- |
| Control | "Control" | [duilib/Core/Control.h](../duilib/Core/Control.h) | |
| ControlDragable | "ControlDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| ControlMovable | "ControlMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持用鼠标拖动移动位置的控件 |
| ControlResizable | "ControlResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持用鼠标拖动改变大小的控件 |
| Box | "Box"| [duilib/Core/Box.h](../duilib/Core/Box.h) | |
| XmlBox | "XmlBox"| [duilib/Box/XmlBox.h](../duilib/Box/XmlBox.h) | 按xml_file_path/res_path属性加载XML作为内容的容器 |
| VBox | "VBox"| [duilib/Box/VBox.h](../duilib/Box/VBox.h) | |
| HBox | "HBox"| [duilib/Box/HBox.h](../duilib/Box/HBox.h) | |
| VFlowBox | "VFlowBox"| [duilib/Box/VBox.h](../duilib/Box/VBox.h) | |
| HFlowBox | "HFlowBox"| [duilib/Box/HBox.h](../duilib/Box/HBox.h) | |
| Panel | "Panel"| [duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏、可折叠的面板容器（浮动布局） |
| PanelHBox | "PanelHBox"| [duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏、可折叠的面板容器（水平布局） |
| PanelVBox | "PanelVBox"| [duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏、可折叠的面板容器（垂直布局） |
| BoxDragable | "BoxDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| HBoxDragable | "HBoxDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| VBoxDragable | "VBoxDragable" | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | |
| BoxMovable | "BoxMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动移动位置的容器（浮动布局） |
| HBoxMovable | "HBoxMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动移动位置的容器（水平布局） |
| VBoxMovable | "VBoxMovable" | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动移动位置的容器（垂直布局） |
| BoxResizable | "BoxResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变大小的容器（浮动布局） |
| HBoxResizable | "HBoxResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变大小的容器（水平布局） |
| VBoxResizable | "VBoxResizable" | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变大小的容器（垂直布局） |
| TabBox | "TabBox"| [duilib/Box/TabBox.h](../duilib/Box/TabBox.h) | |
| VTileBox | "VTileBox"| [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | |
| HTileBox | "HTileBox"| [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | |
| GridBox | "GridBox"| [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 网格布局容器，支持单元格合并 |
| GridScrollBox | "GridScrollBox"| [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 网格布局容器，支持单元格合并与滚动条 |
| ScrollBox | "ScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| VScrollBox | "VScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| HScrollBox | "HScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| VFlowScrollBox | "VFlowScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| HFlowScrollBox | "HFlowScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| VTileScrollBox | "VTileScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| HTileScrollBox | "HTileScrollBox"| [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | |
| ListBoxItem | "ListBoxItem"| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | |
| ListBoxItemH | "ListBoxItemH"| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | 水平布局的列表项 |
| ListBoxItemV | "ListBoxItemV"| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | 垂直布局的列表项 |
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
| OptionHBox | "OptionHBox"| [duilib/Control/Option.h](../duilib/Control/Option.h) | 水平布局的单选按钮容器，继承HBox |
| OptionVBox | "OptionVBox"| [duilib/Control/Option.h](../duilib/Control/Option.h) | 垂直布局的单选按钮容器，继承VBox |
| RadioButton | "RadioButton"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 单选按钮控件，与Option为同一实现，新代码推荐使用 |
| RadioButtonBox | "RadioButtonBox"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 单选按钮容器，继承Box |
| RadioButtonHBox | "RadioButtonHBox"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 水平布局的单选按钮容器，继承HBox |
| RadioButtonVBox | "RadioButtonVBox"| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 垂直布局的单选按钮容器，继承VBox |
| GroupBox | "GroupBox"| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | |
| GroupVBox | "GroupVBox"| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | |
| GroupHBox | "GroupHBox"| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | |
| Combo | "Combo"| [duilib/Control/Combo.h](../duilib/Control/Combo.h) | |
| ComboButton | "ComboButton"| [duilib/Control/ComboButton.h](../duilib/Control/ComboButton.h) | |
| CheckCombo | "CheckCombo"| [duilib/Control/CheckCombo.h](../duilib/Control/CheckCombo.h) | |
| FilterCombo | "FilterCombo"| [duilib/Control/FilterCombo.h](../duilib/Control/FilterCombo.h) | |
| DateTime | "DateTime"| [duilib/Control/DateTime.h](../duilib/Control/DateTime.h) | |
| Calendar | "Calendar"| [duilib/Control/Calendar.h](../duilib/Control/Calendar.h) | 日历控件，支持月/年/十年视图与日期选择 |
| HotKey | "HotKey"| [duilib/Control/HotKey.h](../duilib/Control/HotKey.h) | |
| HyperLink | "HyperLink"| [duilib/Control/HyperLink.h](../duilib/Control/HyperLink.h) | |
| IPAddress | "IPAddress"| [duilib/Control/IPAddress.h](../duilib/Control/IPAddress.h) | |
| Line | "Line"| [duilib/Control/Line.h](../duilib/Control/Line.h) | |
| NavigationView | "NavigationView"| [duilib/Control/NavigationView.h](../duilib/Control/NavigationView.h) | 侧边栏导航控件（左侧导航窗格+右侧内容区），继承HBox |
| NavigationViewItem | "NavigationViewItem"| [duilib/Control/NavigationView.h](../duilib/Control/NavigationView.h) | NavigationView的导航项，支持item/header/separator三种形态 |
| Progress | "Progress"| [duilib/Control/Progress.h](../duilib/Control/Progress.h) | |
| Slider | "Slider"| [duilib/Control/Slider.h](../duilib/Control/Slider.h) | |
| RangeSlider | "RangeSlider"| [duilib/Control/RangeSlider.h](../duilib/Control/RangeSlider.h) | 双滑块的范围选择控件 |
| CircleProgress | "CircleProgress"| [duilib/Control/CircleProgress.h](../duilib/Control/CircleProgress.h) | |
| RichEdit | "RichEdit"| [duilib/Control/RichEdit.h](../duilib/Control/RichEdit.h) | |
| RichEdit2 | "RichEdit2"| [duilib/Control/RichEdit2.h](../duilib/Control/RichEdit2.h) | 支持文档流的富文本编辑控件，继承ScrollBox |
| SpinBox | "SpinBox"| [duilib/Control/SpinBox.h](../duilib/Control/SpinBox.h) | 数字输入框，继承RichEdit，支持步长/范围/步进按钮 |
| SearchBox | "SearchBox"| [duilib/Control/SearchBox.h](../duilib/Control/SearchBox.h) | 搜索框组合控件，左侧图标+编辑框+清除按钮，继承HBox |
| TagInput | "TagInput"| [duilib/Control/TagInput.h](../duilib/Control/TagInput.h) | 标签输入框组合控件，回车/分隔符成标签、可删除标签，标签过多自动换行，继承Box |
| AutoComplete | "AutoComplete"| [duilib/Control/AutoComplete.h](../duilib/Control/AutoComplete.h) | 自动完成输入框组合控件，边输入边在编辑框下方弹出候选浮层（复用Flyout），支持前缀/包含匹配，继承Box |
| Switch | "Switch"| [duilib/Control/Switch.h](../duilib/Control/Switch.h) | 滑块开关控件，继承CheckBox，自带滑动动画与颜色过渡 |
| Badge | "Badge"| [duilib/Control/Badge.h](../duilib/Control/Badge.h) | 角标控件，继承Label，未读数/小红点，数量超限显示"99+"，count<=0 自动隐藏 |
| Avatar | "Avatar"| [duilib/Control/Avatar.h](../duilib/Control/Avatar.h) | 头像控件，支持圆形/方形裁剪与占位图 |
| Mask | "Mask"| [duilib/Control/Mask.h](../duilib/Control/Mask.h) | 遮罩/蒙版层控件，用于模态遮罩/新手引导蒙层/加载遮罩，支持镂空高亮指定控件与镂空区点击穿透，继承Box |
| RichText | "RichText"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | |
| RichTextBox | "RichTextBox"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 富文本容器（浮动布局） |
| RichTextHBox | "RichTextHBox"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 富文本容器（水平布局） |
| RichTextVBox | "RichTextVBox"| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 富文本容器（垂直布局） |
| Split | "Split"| [duilib/Control/Split.h](../duilib/Control/Split.h) | |
| SplitBox | "SplitBox"| [duilib/Control/Split.h](../duilib/Control/Split.h) | |
| TabCtrl | "TabCtrl"| [duilib/Control/TabCtrl.h](../duilib/Control/TabCtrl.h) | |
| TabCtrlItem | "TabCtrlItem"| [duilib/Control/TabCtrl.h](../duilib/Control/TabCtrl.h) | |
| TreeNode | "TreeNode"| [duilib/Control/TreeView.h](../duilib/Control/TreeView.h) | |
| TreeView | "TreeView"| [duilib/Control/TreeView.h](../duilib/Control/TreeView.h) | |
| DirectoryTree | "DirectoryTree"| [duilib/Control/DirectoryTree.h](../duilib/Control/DirectoryTree.h) | |
| ListCtrl | "ListCtrl"| [duilib/Control/ListCtrl.h](../duilib/Control/ListCtrl.h) | |
| PropertyGrid | "PropertyGrid"| [duilib/Control/PropertyGrid.h](../duilib/Control/PropertyGrid.h) | |
| ColorControl | "ColorControl"| [duilib/Control/ColorControl.h](../duilib/Control/ColorControl.h) | 显示颜色的控件，点击后可选色 |
| ColorSlider | "ColorSlider"| [duilib/Control/ColorSlider.h](../duilib/Control/ColorSlider.h) | 颜色通道滑块（ARGB/HSV/HSL） |
| ColorPickerRegular | "ColorPickerRegular"| [duilib/Control/ColorPickerRegular.h](../duilib/Control/ColorPickerRegular.h) | 规则排列的取色面板 |
| ColorPickerStandard | "ColorPickerStandard"| [duilib/Control/ColorPickerStandard.h](../duilib/Control/ColorPickerStandard.h) | 标准色图取色面板 |
| ColorPickerStandardGray | "ColorPickerStandardGray"| [duilib/Control/ColorPickerStandardGray.h](../duilib/Control/ColorPickerStandardGray.h) | 标准灰色图取色面板 |
| ColorPickerCustom | "ColorPickerCustom"| [duilib/Control/ColorPickerCustom.h](../duilib/Control/ColorPickerCustom.h) | 自定义取色面板 |
| Chart | "Chart"| [duilib/Control/Chart.h](../duilib/Control/Chart.h) | 图表控件 |
| Marquee | "Marquee"| [duilib/Control/Marquee.h](../duilib/Control/Marquee.h) | 跑马灯/滚动文字控件 |
| Timeline | "Timeline"| [duilib/Control/Timeline.h](../duilib/Control/Timeline.h) | 时间线控件 |
| Stepper | "Stepper"| [duilib/Control/Stepper.h](../duilib/Control/Stepper.h) | 步骤条控件 |
| Rating | "Rating"| [duilib/Control/Rating.h](../duilib/Control/Rating.h) | 评分控件 |
| Carousel | "Carousel"| [duilib/Control/Carousel.h](../duilib/Control/Carousel.h) | 轮播控件 |
| Pagination | "Pagination"| [duilib/Control/Pagination.h](../duilib/Control/Pagination.h) | 分页控件 |
| Breadcrumb | "Breadcrumb"| [duilib/Control/Breadcrumb.h](../duilib/Control/Breadcrumb.h) | 面包屑导航控件 |
| CascadingSelect | "CascadingSelect"| [duilib/Control/CascadingSelect.h](../duilib/Control/CascadingSelect.h) | 级联选择控件 |
| Popover | "Popover"| [duilib/Control/Popover.h](../duilib/Control/Popover.h) | 浮层控件，可锚定到其他控件显示 |
| Popconfirm | "Popconfirm"| [duilib/Control/Popconfirm.h](../duilib/Control/Popconfirm.h) | 气泡确认框控件（确认/取消） |
| TreeGrid | "TreeGrid"| [duilib/Control/TreeGrid.h](../duilib/Control/TreeGrid.h) | 树形表格控件，支持复选与多列 |
| IconControl | "IconControl"| [duilib/Control/IconControl.h](../duilib/Control/IconControl.h) | 图标控件 |
| BitmapControl | "BitmapControl"| [duilib/Control/BitmapControl.h](../duilib/Control/BitmapControl.h) | 位图控件，继承Box |
| AddressBar | "AddressBar"| [duilib/Control/AddressBar.h](../duilib/Control/AddressBar.h) | 地址栏控件 |
| UrlBar | "UrlBar"| [duilib/Control/UrlBar.h](../duilib/Control/UrlBar.h) | 浏览器地址栏控件，继承HBox，详见[UrlBar.md](UrlBar.md) |
| MenuBar | "MenuBar"| [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | 菜单栏控件，继承HBox，可挂载顶级菜单 |
| StatusBar | "StatusBar"| [duilib/Control/StatusBar.h](../duilib/Control/StatusBar.h) | 状态栏控件 |
| ToolBar | "ToolBar"| [duilib/Control/ToolBar.h](../duilib/Control/ToolBar.h) | 工具栏控件 |
| ChildWindow | "ChildWindow"| [duilib/Control/ChildWindow.h](../duilib/Control/ChildWindow.h) | 子窗口控件，继承Box，用于嵌入其他窗口内容 |
| CefControl | "CefControl"| [duilib/CEFControl/CefControl.h](../duilib/CEFControl/CefControl.h) | 由CefManager在运行时注册创建 |
| WebView2Control | "WebView2Control"| [duilib/WebView2/WebView2Control.h](../duilib/WebView2/WebView2Control.h) | 由WebView2Manager在运行时注册创建 |

> **说明**：`Option` / `RadioButton` 系列的节点名与 `GetType()` 返回值严格一致，混用标签名会破坏这一约定；`<OptionHBox>`、`<RadioButtonVBox>` 等容器形态均已注册，无需退化成 `<Option>` 套 `<HBox>`。

## 2. 窗口相关节点
| 类名称 | XML节点名称 |关联头文件| 备注 |
| :--- | :--- |:--- | :--- |
| 窗口(Window) | "Window" | [duilib/Core/Window.h](../duilib/Core/Window.h) | |
| 菜单(Menu) | "Menu" | [duilib/Control/Menu.h](../duilib/Control/Menu.h) | |
| 子菜单(SubMenu) | "SubMenu" | [duilib/Control/Menu.h](../duilib/Control/Menu.h) | |
| 菜单项(MenuItem) | "MenuItem" | [duilib/Control/Menu.h](../duilib/Control/Menu.h) | |
| 菜单列表(MenuListBox) | "MenuListBox" | [duilib/Control/MenuListBox.h](../duilib/Control/MenuListBox.h) | 由`Menu::CreateControl`创建，继承VListBox，用于承载菜单项 |
| 菜单栏(MenuBar) | "MenuBar" | [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | 也可放在一般窗口中作为普通控件使用 |
| 菜单栏项(MenuBarItem) | "MenuBarItem" | [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | 仅作为`MenuBar`的子节点，由`WindowBuilder`专门解析 |
## 3. 常见约定

### 3.1 XML 节点名与 class 的区别

```xml
<Button class="btn_primary" name="btn_ok" text="OK"/>
```

- `Button` 是 XML 节点名，决定创建哪个 C++ 控件类。
- `btn_primary` 是 `class`，决定控件的样式、颜色、图片等外观。
- 同一个节点可以使用多个不同的 `class`，但节点名不能随意替换成类名。

### 3.2 模板类型与节点名

`WindowBuilder` 注册的是**模板实例化后的具体类型**，模板本身不能作为 XML 节点名：

- 不能写 `<OptionTemplate>`、`<CheckBoxTemplate>`，只能写实例化后的节点名，例如 `Option`、`OptionBox`、`OptionHBox`、`OptionVBox`。
- 某个类型能否写在 XML 中，以 `WindowBuilder` 的注册表为唯一依据。

### 3.3 运行时动态注册的节点

以下节点由对应的管理器在运行时注册，初始化顺序不正确时可能无法创建：

- `CefControl`：由 `CefManager` 注册。
- `WebView2Control`：由 `WebView2Manager` 注册。
- `MenuListBox`：由 `Menu` 在创建菜单时创建，通常不直接写在普通窗口 XML 中。

### 3.4 常见错误

- 把 `class` 当成节点名，例如写成 `<btn_primary .../>`。
- 使用不存在的 `Edit` 节点；文本输入应使用 `RichEdit`。
- 节点名大小写错误，例如 `button`、`vbox`。
- 在普通窗口 XML 中直接使用 `MenuListBox` 或 `MenuBarItem`，而没有对应的 `Menu` / `MenuBar` 父节点。