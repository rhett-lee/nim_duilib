简体中文 | [English](Box.en.md)

# 容器（Box）使用指南

本文介绍 nim_duilib 中容器（Box）的用途、选择方法、布局规则和常用写法，帮助你在 XML 中快速搭出稳定的界面结构。

> 想先跑起来：看 [0. 快速开始](#0-快速开始)；不确定该用哪个容器：看 [2. 如何选择容器](#2-如何选择容器)；遇到布局问题：看 [7. 常见问题](#7-常见问题与最佳实践)。

---

## 目录

- [0. 快速开始](#0-快速开始)
- [1. 核心概念](#1-核心概念)
- [2. 如何选择容器](#2-如何选择容器)
- [3. 布局基础规则](#3-布局基础规则)
- [4. 常用容器用法](#4-常用容器用法)
- [5. 属性参考](#5-属性参考)
- [6. C++ 动态操作](#6-c-动态操作)
- [7. 常见问题与最佳实践](#7-常见问题与最佳实践)
- [8. 相关文档与示例](#8-相关文档与示例)

---

## 0. 快速开始

下面是一个常见的“上方按钮行 + 下方可滚动内容”的结构。代码片段放在 `Window` 内部使用：

```xml
<VBox width="stretch" height="stretch" padding="16" child_margin_y="12">
    <!-- 顶部按钮行：高度按内容计算 -->
    <HBox width="stretch" height="auto" child_margin_x="8" child_halign="right">
        <Button text="取消" width="88" height="32"/>
        <Button text="确定" width="88" height="32"/>
    </HBox>

    <!-- 内容区：占满剩余高度，内容超出时滚动 -->
    <VScrollBox width="stretch" height="stretch" vscrollbar="true" hscrollbar="false">
        <VBox width="stretch" height="auto" child_margin_y="8">
            <Label text="第一行内容" width="stretch" height="auto"/>
            <Label text="第二行内容" width="stretch" height="auto"/>
            <Label text="更多内容..." width="stretch" height="auto"/>
        </VBox>
    </VScrollBox>
</VBox>
```

这个例子体现了容器的基本用法：

- 外层 `VBox` 负责垂直排列：按钮行在上，内容区在下。
- `HBox` 负责水平排列按钮；`child_halign="right"` 让整行按钮靠右。
- 内容区 `height="stretch"` 占满剩余空间。
- `VScrollBox` 内的 `VBox` 使用 `height="auto"`，内容变高时才会产生滚动。

---

## 1. 核心概念

### 1.1 控件（Control）

`Control` 是所有界面元素的基类，提供位置、大小、边距、背景、可见性、鼠标事件等基础能力。完整属性见 [Control.md](Control.md)。

容器本身也是控件，因此容器可以设置背景、边框、内边距、外边距，也可以响应鼠标事件。

### 1.2 容器（Box）

`Box` 是容器基类，负责管理子控件的位置和大小。它聚合了一个布局对象（`Layout`），由布局对象决定子控件如何排列。

容器可以包含：

- 普通控件，例如 `Button`、`Label`、`Edit`；
- 其他容器，例如 `VBox`、`HBox`、`VScrollBox`；
- 列表项、页签页面、面板内容等特殊子控件。

### 1.3 布局（Layout）

`Layout` 是容器内部的排列算法。应用层通常不需要直接使用布局类，只需要选择正确的容器：

| 容器 | 默认布局 |
| :--- | :--- |
| `Box`、`ScrollBox`、`ListBox` | 浮动布局 |
| `HBox`、`HScrollBox`、`HListBox` | 水平布局 |
| `VBox`、`VScrollBox`、`VListBox` | 垂直布局 |
| `HFlowBox`、`HFlowScrollBox` | 水平流式布局 |
| `VFlowBox`、`VFlowScrollBox` | 垂直流式布局 |
| `HTileBox`、`HTileScrollBox`、`HTileListBox` | 水平瓦片布局 |
| `VTileBox`、`VTileScrollBox`、`VTileListBox` | 垂直瓦片布局 |
| `GridBox`、`GridScrollBox` | 网格布局 |

布局对象由容器管理。自定义布局时，可以继承 `Layout` 并通过 `Box::ResetLayout()` 替换容器当前的布局。

### 1.4 结构示例

```text
Window
└─ VBox（垂直排列）
   ├─ HBox（水平排列按钮）
   │  ├─ Button
   │  └─ Button
   └─ VScrollBox（垂直滚动）
      └─ VBox（实际内容，高度自动）
         ├─ Label
         └─ Label
```

---

## 2. 如何选择容器

### 2.1 基础容器

| 类名 | 基类 | 头文件 | 适用场景 |
| :--- | :--- | :--- | :--- |
| `Box` | `Control` | [duilib/Core/Box.h](../duilib/Core/Box.h) | 浮动布局；子控件不自动排列，常用于浮层、叠放、自定义布局 |
| `HBox` | `Box` | [duilib/Box/HBox.h](../duilib/Box/HBox.h) | 单行水平排列，不换行 |
| `VBox` | `Box` | [duilib/Box/VBox.h](../duilib/Box/VBox.h) | 单列垂直排列，不换行 |
| `HFlowBox` | `Box` | [duilib/Box/HBox.h](../duilib/Box/HBox.h) | 水平排列，空间不足自动换行 |
| `VFlowBox` | `Box` | [duilib/Box/VBox.h](../duilib/Box/VBox.h) | 垂直排列，空间不足自动换列 |
| `HTileBox` | `Box` | [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | 固定行数的水平瓦片，适合卡片、图标网格 |
| `VTileBox` | `Box` | [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | 固定列数的垂直瓦片 |
| `GridBox` | `Box` | [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 二维网格，支持单元格合并 |
| `GridScrollBox` | `ScrollBox` | [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 带滚动条的二维网格 |

### 2.2 滚动容器

| 类名 | 基类 | 头文件 | 适用场景 |
| :--- | :--- | :--- | :--- |
| `ScrollBox` | `Box` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 浮动布局 + 滚动条 |
| `HScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 水平排列 + 滚动条 |
| `VScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 垂直排列 + 滚动条 |
| `HFlowScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 水平流式 + 滚动条 |
| `VFlowScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 垂直流式 + 滚动条 |
| `HTileScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 水平瓦片 + 滚动条 |
| `VTileScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 垂直瓦片 + 滚动条 |

### 2.3 列表容器

| 类名 | 基类 | 头文件 | 适用场景 |
| :--- | :--- | :--- | :--- |
| `ListBox` | `ScrollBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 可选择列表，通常使用垂直或水平子类 |
| `VListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 垂直列表，最常用 |
| `HListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 水平列表 |
| `VTileListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 垂直瓦片列表 |
| `HTileListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 水平瓦片列表 |
| `VirtualListBox` | `ListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表列表基类，适合大数据量 |
| `VirtualVListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表垂直列表 |
| `VirtualHListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表水平列表 |
| `VirtualVTileListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表垂直瓦片列表 |
| `VirtualHTileListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表水平瓦片列表 |

### 2.4 页签、面板和特殊容器

| 类名 | 基类 | 头文件 | 适用场景 |
| :--- | :--- | :--- | :--- |
| `TabBox` | `Box` | [duilib/Box/TabBox.h](../duilib/Box/TabBox.h) | 多页面容器，同一时间只显示一个页面 |
| `Panel` | `Box` | [duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏、可折叠、可分组的面板 |
| `PanelHBox` | `HBox` | [duilib/Box/Panel.h](../duilib/Box/Panel.h) | 水平排列内容的面板 |
| `PanelVBox` | `VBox` | [duilib/Box/Panel.h](../duilib/Box/Panel.h) | 垂直排列内容的面板 |
| `XmlBox` | `Box` | [duilib/Box/XmlBox.h](../duilib/Box/XmlBox.h) | 从外部 XML 文件加载内容 |
| `BoxDragable` | `Box` | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | 支持子控件拖入/拖出、调整顺序 |
| `BoxMovable` | `Box` | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动改变自身位置 |
| `BoxResizable` | `Box` | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变自身大小 |

`HBoxDragable`、`VBoxDragable`、`HBoxMovable`、`VBoxMovable`、`HBoxResizable`、`VBoxResizable` 分别对应水平/垂直版本。

### 2.5 选择建议

| 需求 | 推荐容器 |
| :--- | :--- |
| 从上到下排列 | `VBox` |
| 从左到右排列 | `HBox` |
| 自动换行/换列 | `HFlowBox` / `VFlowBox` |
| 固定行列的卡片、图标 | `HTileBox` / `VTileBox` |
| 二维网格、跨行跨列 | `GridBox` / `GridScrollBox` |
| 内容可能超出、需要滚动 | `VScrollBox` / `HScrollBox` |
| 可选中列表 | `VListBox` / `HListBox` |
| 几万条以上数据 | `VirtualVListBox` / `VirtualHListBox` |
| 多页面切换 | `TabBox` + `TabCtrl` |
| 可折叠、带标题的面板 | `PanelVBox` / `PanelHBox` |
| 复用外部 XML 页面 | `XmlBox` |
| 拖拽排序 | `VBoxDragable` / `BoxDragable` |
| 可拖动、可缩放区域 | `BoxMovable` / `BoxResizable` |
| 叠放、浮层定位 | `Box` + `float="true"` |

---

## 3. 布局基础规则

### 3.1 width 和 height

子控件的 `width`、`height` 支持以下写法：

| 写法 | 含义 |
| :--- | :--- |
| `width="120"` | 固定宽度 120 像素 |
| `width="auto"` | 根据内容、文字、图片计算宽度 |
| `width="stretch"` | 由父容器分配宽度，通常表示占满或参与剩余空间分配 |
| `width="50%"` | 期望宽度为父容器可用宽度的 50% |
| `min_width` / `max_width` | 限制最终宽度范围 |

`height` 同理。

常见默认行为：

- `Control` 的默认宽度和高度是 `stretch`。
- 在 `HBox` 中，多个默认 `stretch` 的子控件会共同分配水平空间；如果不想平分，给子控件设置固定宽度或 `width="auto"`。
- 在 `VBox` 中，多个默认 `stretch` 的子控件会共同分配垂直空间；如果只想让某一行按内容高度显示，设置 `height="auto"`。
- `width="auto"` 的控件会按内容撑开；文字较长时可能挤压其他控件，可以配合 `max_width` 使用。
- 百分比尺寸不包含外边距，设置百分比时要预留 `margin` 和 `child_margin` 的空间。

> XML 中的像素值会按当前 DPI 自动缩放。

### 3.2 margin、padding 和 child_margin

| 属性 | 作用位置 | 说明 |
| :--- | :--- | :--- |
| `padding` | 容器内部 | 容器内容区四周留白，作用于所有子控件 |
| `margin` | 子控件自身 | 子控件四周留白，影响自身在父容器中占用的空间 |
| `child_margin_x` | 容器布局 | 相邻子控件之间的水平间距 |
| `child_margin_y` | 容器布局 | 相邻子控件之间的垂直间距 |
| `child_margin` | 容器布局 | 同时设置水平和垂直间距 |

`margin` 和 `padding` 的顺序都是：左、上、右、下。

```xml
<VBox width="stretch" height="stretch" padding="16" child_margin_y="8">
    <Label text="第一行" width="stretch" height="auto" margin="0,0,0,4"/>
    <Label text="第二行" width="stretch" height="auto"/>
</VBox>
```

`child_margin` 只作用于子控件之间，不会在容器最外侧额外增加间距；最外侧留白使用 `padding`。

### 3.3 child_halign / child_valign 与子控件 halign / valign

这两组属性容易混淆：

| 属性 | 作用对象 | 说明 |
| :--- | :--- | :--- |
| `child_halign` / `child_valign` | 容器布局 | 当所有子控件没有占满容器时，把“整组子控件”靠左/居中/靠右、靠上/居中/靠下 |
| 子控件的 `halign` / `valign` | 单个子控件 | 在分配给自己的单元格或行高内对齐 |

在 `HBox` 中：

- `child_halign` 控制整行在容器水平方向的位置；
- 子控件的 `valign` 控制自己在行高内的垂直位置。

在 `VBox` 中：

- `child_valign` 控制整列在容器垂直方向的位置；
- 子控件的 `halign` 控制自己在列宽内的水平位置。

### 3.4 float 浮层定位

`float="true"` 的控件不参与 `HBox`、`VBox` 等流式布局，而是按自身的 `halign`、`valign`、`margin` 和尺寸定位，常用于角标、浮层、关闭按钮等：

```xml
<Box width="stretch" height="200">
    <Label text="内容" width="stretch" height="stretch"/>
    <Button name="close" float="true" halign="right" valign="top"
            margin="0,8,8,0" width="24" height="24"/>
</Box>
```

注意：

- 普通布局中应尽量少用 `float`，否则容易与其他控件重叠。
- `float` 控件不参与父容器的剩余空间分配。
- 浮动布局（`Box`、`ScrollBox` 等）本身不会自动把子控件排成一行或一列，需要自动排列时应使用 `HBox`、`VBox` 或流式容器。

### 3.5 常见尺寸陷阱

- 父容器 `width="auto"` 或 `height="auto"`，且所有子控件都是 `stretch` 时，容器无法计算内容大小，可能得到 0 尺寸。给父容器设置固定尺寸或 `stretch`，或给子控件设置具体尺寸。
- `VScrollBox` 内的内容容器应使用 `height="auto"`；如果内容容器也是 `height="stretch"`，它会被限制在可视区内，无法产生滚动。
- 给 `HBox` 子控件设置百分比宽度时，百分比之外还要计算 `margin` 和 `child_margin`，否则容易超出容器。
- 子控件 `visible="false"` 或宽度为 0 时不参与布局和间距计算。

---

## 4. 常用容器用法

### 4.1 HBox / VBox：基础行列布局

```xml
<VBox width="stretch" height="stretch" padding="16" child_margin_y="12">
    <HBox width="stretch" height="auto" child_margin_x="8" child_halign="right">
        <Button text="取消" width="88" height="32"/>
        <Button text="确定" width="88" height="32"/>
    </HBox>

    <VBox width="stretch" height="stretch" child_margin_y="8">
        <Label text="标题" width="stretch" height="28"/>
        <Label text="正文内容" width="stretch" height="auto"/>
    </VBox>
</VBox>
```

要点：

- 顶部按钮行使用 `height="auto"`，高度由按钮决定。
- 下方内容区使用 `height="stretch"`，占满剩余高度。
- `child_halign="right"` 让按钮整行靠右；如果只想让某个按钮靠右，可给该按钮设置 `halign` 或使用一个 `stretch` 占位控件。

### 4.2 HFlowBox / VFlowBox：自动换行

```xml
<HFlowBox width="stretch" height="200" child_margin_x="8" child_margin_y="8"
          justify="space-between">
    <Label text="标签1" width="auto" height="28"/>
    <Label text="标签2" width="auto" height="28"/>
    <Label text="标签3" width="auto" height="28"/>
    <Label text="标签4" width="auto" height="28"/>
</HFlowBox>
```

`justify` 用于分配每一行（或每一列）未占满的剩余空间：

| 值 | 效果 |
| :--- | :--- |
| 未设置 | 沿用 `child_halign` / `child_valign` |
| `start` | 靠起始边 |
| `center` | 居中 |
| `end` | 靠结束边 |
| `space-between` | 两端对齐，中间均分 |
| `space-around` | 每个子项两侧均分 |
| `space-evenly` | 所有间隔相等 |
| `none` | 清除显式设置，恢复 `child_halign` / `child_valign` 行为 |

设置 `justify` 后，主轴方向不再受 `child_halign` / `child_valign` 控制。

### 4.3 HTileBox / VTileBox：固定行列的瓦片

```xml
<HTileBox width="stretch" height="260" item_size="120,80" rows="2" scale_down="true">
    <Button text="卡片1" width="120" height="80"/>
    <Button text="卡片2" width="120" height="80"/>
    <Button text="卡片3" width="120" height="80"/>
    <Button text="卡片4" width="120" height="80"/>
</HTileBox>
```

要点：

- `item_size` 是每个瓦片占用的完整尺寸，包含子控件的外边距和内边距。
- `rows` 可以设置为数字，也可以设置为 `auto` 自动计算。
- `scale_down="true"` 时，子控件超出瓦片区域会按比例缩小。
- `VTileBox` 使用 `columns` 控制列数。
- `auto_calc_item_size="true"` 可在固定行数/列数时按容器总尺寸自动计算瓦片尺寸。

### 4.4 GridBox：二维网格与单元格合并

```xml
<GridBox width="stretch" height="260" rows="2" columns="3"
         grid_width="120" grid_height="80">
    <Label text="跨两行" row_span="2" width="120" height="80"/>
    <Label text="B1" width="120" height="80"/>
    <Label text="B2" width="120" height="80"/>
    <Label text="C1" width="120" height="80"/>
    <Label text="C2" width="120" height="80"/>
</GridBox>
```

要点：

- `rows`、`columns` 为 0 时自动计算。
- `grid_width`、`grid_height` 为 0 时根据可用空间和子控件计算。
- 子控件的 `row_span`、`col_span` 控制跨行、跨列，仅在 `GridLayout` 中生效。
- `scale_down="false"`（默认）时，子控件大小被调整为网格大小；`scale_down="true"` 时保留子控件尺寸，超出网格时按比例缩小。

### 4.5 ScrollBox 系列：内容超出时滚动

```xml
<VScrollBox width="stretch" height="240" vscrollbar="true" hscrollbar="false"
            scrollbar_float="true">
    <VBox width="stretch" height="auto" child_margin_y="8">
        <Label text="第一行内容" width="stretch" height="auto"/>
        <Label text="第二行内容" width="stretch" height="auto"/>
        <Label text="第三行内容" width="stretch" height="auto"/>
    </VBox>
</VScrollBox>
```

要点：

- 滚动容器必须有明确的尺寸或 `stretch` 约束，否则无法计算可视区。
- 内容容器使用 `height="auto"`，让内容高度随子控件增长。
- `vscrollbar="true"` / `hscrollbar="true"` 控制是否启用滚动条。
- `scrollbar_float="true"` 时滚动条悬浮在内容上方，不占用内容宽度。
- `ScrollBox` 内置鼠标滚轮、键盘滚动和惯性滚动，通常不需要业务层额外处理。

### 4.6 ListBox / VirtualListBox：可选列表

静态列表：

```xml
<VListBox name="list" width="stretch" height="240" vscrollbar="true"
          multi_select="true" scroll_select="false">
    <ListBoxItem height="36">
        <Label text="Item 1" width="stretch" height="stretch" valign="center"/>
    </ListBoxItem>
    <ListBoxItem height="36">
        <Label text="Item 2" width="stretch" height="stretch" valign="center"/>
    </ListBoxItem>
</VListBox>
```

大数据量列表：

```xml
<VirtualVListBox name="virtual_list" width="stretch" height="300" vscrollbar="true"/>
```

`VirtualListBox` 通过 `SetDataProvider()` 提供数据，只创建当前可见区域的列表项，适合几万条以上的数据。示例见 `examples/VirtualListBox`。

要点：

- `ListBox` 本身支持滚动和选择；`VListBox` 是最常用的垂直列表。
- `multi_select="true"` 支持多选，`scroll_select="true"` 允许滚轮改变选中项（仅单选）。
- 列表项高度可以使用 `auto` 或固定值；固定高度有助于提高虚表性能。
- 数据量大时不要一次性创建所有列表项，使用虚表实现。

### 4.7 TabBox：多页面容器

`TabBox` 只负责页面容器，页签通常由 `TabCtrl` 控制：

```xml
<TabCtrl class="tab_ctrl" tab_box_name="main_tab" selected_id="0">
    <TabCtrlItem class="tab_ctrl_item" title="页面1" tab_box_item_index="0"/>
    <TabCtrlItem class="tab_ctrl_item" title="页面2" tab_box_item_index="1"/>
</TabCtrl>

<TabBox name="main_tab" width="stretch" height="stretch" selected_id="0">
    <VBox width="stretch" height="stretch">
        <Label text="页面1内容"/>
    </VBox>
    <VBox width="stretch" height="stretch">
        <Label text="页面2内容"/>
    </VBox>
</TabBox>
```

要点：

- `TabBox` 的子控件按顺序对应页面索引。
- `selected_id` 指定默认页面。
- `fade_switch` 控制切换动画，`fade_switch_type` 支持 `FadeInOut` 和 `FadeInOutX`。
- `TabCtrl` 的 `tab_box_name` 必须与 `TabBox` 的 `name` 一致。

### 4.8 Panel：带标题栏、可折叠的面板

```xml
<PanelVBox name="advanced_panel" width="stretch" height="auto"
           title="高级设置" collapsible="true" collapsed="false"
           group="settings" collapse_trigger="title">
    <Label text="面板内容1" width="stretch" height="auto"/>
    <Label text="面板内容2" width="stretch" height="auto"/>
</PanelVBox>
```

要点：

- `title` 或 `title_id` 设置标题；`title_id` 支持多语言自动刷新。
- `collapsible="true"` 时显示折叠箭头，点击标题栏或箭头可折叠/展开。
- `group` 用于手风琴分组：同一窗口内同组面板只能展开一个。
- `title_slot` 可以把某个子控件放到标题栏右侧（箭头左侧），该控件建议设置 `float="true"`。
- `padding` 只作用于标题栏下方的内容区，标题栏空间由控件自动预留。

### 4.9 XmlBox：复用外部 XML

```xml
<XmlBox name="content" width="stretch" height="stretch"
        xml_file_path="pages/home.xml" res_path="pages"/>
```

要点：

- `xml_file_path` 指定要加载的 XML 文件。
- `res_path` 指定该 XML 内相对资源路径的根目录，避免图片路径出错。
- 适合把大页面拆成多个 XML，或做局部预览。
- 加载失败时可通过 `XmlBox::GetLastError()` 获取错误信息，详见 [XmlTools.md](XmlTools.md)。

### 4.10 Dragable / Movable / Resizable：交互式容器

| 容器 | 能力 |
| :--- | :--- |
| `BoxDragable` / `HBoxDragable` / `VBoxDragable` | 子控件拖拽排序、拖入/拖出容器 |
| `BoxMovable` / `HBoxMovable` / `VBoxMovable` | 鼠标拖动改变容器自身位置 |
| `BoxResizable` / `HBoxResizable` / `VBoxResizable` | 鼠标拖动改变容器自身大小 |

拖拽排序的容器通过 `drag_out_id` / `drop_in_id` 配对：`drag_out_id` 等于目标容器的 `drop_in_id` 时，才允许拖入。

```xml
<HBoxDragable width="stretch" height="auto" child_margin_x="8"
              drag_order="true" drag_alpha="216" drag_out="true">
    <Button text="可拖动项1" width="120" height="36"/>
    <Button text="可拖动项2" width="120" height="36"/>
</HBoxDragable>
```

---

## 5. 属性参考

> 所有容器都继承 `Control` 的属性，例如 `visible`、`enabled`、`width`、`height`、`margin`、`padding`、`bkcolor`、`bkimage` 等。完整列表见 [Control.md](Control.md)。

### 5.1 Box 通用属性

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `child_margin` | 0 | int | 子控件之间的水平和垂直间距 |
| `child_margin_x` | 0 | int | 子控件之间的水平间距 |
| `child_margin_y` | 0 | int | 子控件之间的垂直间距 |
| `child_halign` | left | string | 子控件整体的水平对齐：`left`、`center`、`right` |
| `child_valign` | top | string | 子控件整体的垂直对齐：`top`、`center`、`bottom` |
| `child_align` |  | string | 同时设置水平和垂直对齐，例如 `hcenter,vcenter`、`right,bottom` |
| `margin` | 0,0,0,0 | rect | 容器自身外边距，顺序为左、上、右、下 |
| `padding` | 0,0,0,0 | rect | 容器内容区内边距，顺序为左、上、右、下 |
| `mouse_child` | true | bool | 子控件是否响应鼠标操作 |
| `drag_out_id` | 0 | int | 非 0 时允许把子控件拖出到 `drop_in_id` 相同的容器 |
| `drop_in_id` | 0 | int | 非 0 时允许接收 `drag_out_id` 相同的容器拖入的子控件 |

### 5.2 布局属性

`HBox`、`VBox` 及其滚动/列表版本继承 `Box` 的通用布局属性。`HFlowBox` / `VFlowBox` 额外支持：

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `justify` | 未设置 | string | 主轴剩余空间分布：`start`、`center`、`end`、`space-between`、`space-around`、`space-evenly`；`none` 表示清除设置 |

瓦片布局（`HTileBox` / `VTileBox` 及其滚动/列表版本）：

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `item_size` | 0,0 | size | 子项完整尺寸，包含外边距和内边距，例如 `100,40` |
| `rows` | 0 | int / string | 水平瓦片的行数；`auto` 表示自动计算 |
| `columns` | 0 | int / string | 垂直瓦片的列数；`auto` 表示自动计算 |
| `scale_down` | true | bool | 子项超出瓦片区域时是否按比例缩小 |
| `auto_calc_item_size` | false | bool | 固定行数/列数时，按容器总高度/宽度自动计算瓦片尺寸 |

网格布局（`GridBox` / `GridScrollBox`）：

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `rows` | 0 | int | 网格行数，0 表示自动计算 |
| `columns` | 0 | int | 网格列数，0 表示自动计算 |
| `grid_width` | 0 | int | 单元格宽度，0 表示自动计算 |
| `grid_height` | 0 | int | 单元格高度，0 表示自动计算 |
| `scale_down` | false | bool | `true`：保留子控件尺寸，超出网格时按比例缩小；`false`：忽略子控件尺寸，使其填满网格 |

网格子控件额外属性：

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `row_span` | 1 | int | 子控件跨几行 |
| `col_span` | 1 | int | 子控件跨几列 |

虚表布局（`VirtualListBox` 及其子类）：

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `item_size` | 0,0 | size | 子项完整尺寸，包含外边距和内边距 |
| `auto_calc_item_size` | false | bool | 按容器总高度/宽度自动计算子项尺寸 |

### 5.3 ScrollBox 属性

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `vscrollbar` | false | bool | 是否启用纵向滚动条 |
| `hscrollbar` | false | bool | 是否启用横向滚动条 |
| `vscrollbar_style` |  | string | 纵向滚动条样式 |
| `hscrollbar_style` |  | string | 横向滚动条样式 |
| `vscrollbar_class` |  | string | 纵向滚动条 Class |
| `hscrollbar_class` |  | string | 横向滚动条 Class |
| `scrollbar_padding` | 0,0,0,0 | rect | 滚动条外边距，可用于让滚动条不占满容器 |
| `vscroll_unit` | 30 | int | 垂直滚动步长；0 表示使用默认步长 |
| `hscroll_unit` | 30 | int | 水平滚动步长；0 表示使用默认步长 |
| `scrollbar_float` | true | bool | 滚动条是否悬浮在子控件上方 |
| `vscrollbar_left` | false | bool | 纵向滚动条是否显示在左侧 |
| `hold_end` | false | bool | 是否保持显示末尾位置 |
| `inertia_scroll` | true | bool | 是否启用惯性滚动 |
| `inertia_friction` | 5.0 | double | 惯性滚动摩擦系数，越大停得越快 |
| `inertia_gain` | 0.6 | double | 惯性增益，额外滑行距离 = 滚轮距离 × 该系数 |

惯性滚动说明：

- 默认开启，可通过 `inertia_scroll="false"` 关闭。
- 滚轮滚动结束后按指数摩擦衰减继续滑行，到内容边界自然停止。
- 受物理动画总开关控制，`PhysicsAnimation::SetEnabled(false)` 后恢复为普通滚动。
- C++ 接口：`SetInertiaScrollEnabled()`、`IsInertiaScrollEnabled()`、`SetInertiaScrollParameters(friction, gain)`。

键盘滚动：

`ScrollBox` 及其子类内置键盘滚动，无需业务层额外代码。当滚动区域内的子控件获得焦点时，按键会冒泡到容器：

| 按键 | 纵向滚动 | 横向滚动 |
| :--- | :--- | :--- |
| `↑` / `↓` | 向上/向下滚动一行 | 向左/向右滚动一行 |
| `PageUp` / `PageDown` | 向上/向下翻一页 | 向左/向右翻一页 |
| `Home` / `End` | 滚动到顶部/底部 | 滚动到最左侧/最右侧 |

纵向和横向同时可滚动时，优先由纵向滚动条响应；纵向不可滚动时才响应横向滚动。

### 5.4 ListBox 属性

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `multi_select` | false | bool | 是否支持多选 |
| `paint_selected_colors` | 默认规则 | bool | 多选时是否绘制选中背景色；有 CheckBox 时默认不绘制 |
| `scroll_select` | false | bool | 滚轮滚动时是否改变选中项（仅单选） |
| `select_next_when_active_removed` |  | bool | 删除当前选中项后是否自动选中下一项（仅单选） |
| `frame_selection` | false | bool | 是否支持鼠标框选，仅多选模式生效 |
| `frame_selection_color` | #FFAACCEE | string | 框选填充颜色 |
| `frame_selection_border_size` | 1 | int | 框选边框大小 |
| `frame_selection_border_color` | #FF0078D7 | string | 框选边框颜色 |
| `frame_selection_alpha` | 128 | int | 框选填充透明度 |
| `select_none_when_click_blank` | true | bool | 点击空白处是否取消选择，仅开启框选时有效 |
| `select_like_list_ctrl` | false | bool | 是否使用类似资源管理器的多选方式 |

### 5.5 TabBox 属性

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `selected_id` | 0 | int | 默认选中的页面索引 |
| `fade_switch` | true | bool | 切换页面时是否播放动画 |
| `fade_switch_type` | FadeInOut | string | `FadeInOut` 淡入淡出；`FadeInOutX` 横向滑动 |
| `fade_switch_frame_interval_ms` | 16 | int | 动画定时器间隔，单位毫秒 |
| `fade_switch_total_ms` | 200 | int | 动画总时长，单位毫秒 |
| `fade_switch_easing_function` | EaseOutCubic | string | 动画缓动函数 |

### 5.6 Panel / PanelHBox / PanelVBox 属性

`Panel`、`PanelHBox`、`PanelVBox` 是同一个模板类 `PanelTemplate` 的三个实例，分别继承 `Box`、`HBox`、`VBox`。

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `title` |  | string | 标题栏文字 |
| `title_id` |  | string | 标题栏多语言资源 ID；切换语言时自动刷新 |
| `title_height` | 28 | int | 标题栏高度，自动按 DPI 缩放 |
| `title_bk_color` |  | string | 标题栏背景色 |
| `title_text_color` | text_default | string | 标题文字颜色 |
| `title_text_align` | left | string | 标题文字对齐：`left`、`hcenter`、`right` |
| `title_font` | system_bold_14 | string | 标题字体 ID |
| `collapsible` | false | bool | 是否允许折叠 |
| `collapsed` | false | bool | 初始是否折叠；初始设置不触发事件、不播放动画 |
| `collapse_trigger` | title | string | 折叠热区：`title` 整个标题栏，`arrow` 仅箭头 |
| `collapse_anim` | 200 | int | 折叠/展开动画时长，0 表示立即切换 |
| `collapse_physics` | false | bool | 是否使用弹簧物理动画 |
| `arrow_align` | right | string | 箭头位置：`right` 或 `left` |
| `group` |  | string | 手风琴分组名；同组同时只展开一个 |
| `title_slot` |  | string | 标题栏槽位，值为子控件 name，建议该子控件 `float="true"` |
| `arrow_expanded_normal_image` |  | string | 展开状态普通图片 |
| `arrow_expanded_hovered_image` |  | string | 展开状态悬停图片 |
| `arrow_expanded_pushed_image` |  | string | 展开状态按下图片 |
| `arrow_expanded_disabled_image` |  | string | 展开状态禁用图片 |
| `arrow_collapsed_normal_image` |  | string | 折叠状态普通图片 |
| `arrow_collapsed_hovered_image` |  | string | 折叠状态悬停图片 |
| `arrow_collapsed_pushed_image` |  | string | 折叠状态按下图片 |
| `arrow_collapsed_disabled_image` |  | string | 折叠状态禁用图片 |
| `padding` | 0,0,0,0 | rect | 内容区内边距，只作用于标题栏下方 |

补充说明：

- 配置 `title_id` 后，标题会随语言自动刷新；如果通过 `SetTitle()` 设置动态文本，切换语言后需要在 `OnLanguageChanged()` 中自行更新。
- 默认箭头使用内置 SVG，可随浅色/深色主题适配；配置 `arrow_*_image` 可覆盖。
- 折叠通过测量、绘制、命中测试屏蔽内容区实现，不修改子控件的 `visible`，也不改变高度模式。
- 折叠/展开完成后触发 `kEventCollapse` / `kEventExpand`；动作前触发 `kEventPanelCollapsing` / `kEventPanelExpanding`，返回 `false` 可取消。
- 主要 C++ 接口：`SetCollapsed()`、`IsCollapsed()`、`SetCollapsible()`、`SetCollapseAnimMillSeconds()`、`SetCollapsePhysicsEnabled()`、`SetGroup()`、`SetTitleId()`、`SetTitleSlotName()`。

### 5.7 Dragable / Movable / Resizable 属性

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `drag_order` | true | bool | 是否允许在同一容器内拖动调整顺序 |
| `drag_alpha` | 216 | int | 拖动时的控件透明度，范围 0~255 |
| `drag_out` | true | bool | 是否允许拖出到同窗口的其他容器 |
| `enable_move_pos` | true | bool | 是否允许拖动改变位置 |
| `move_pos_draggable_border` |  | UiPadding | 可拖动的边框区域，中心不可拖动 |
| `move_pos_non_draggable_margin` |  | UiMargin | 不可拖动的外边区域，仅中心可拖动 |
| `move_parent_pos` | false | bool | 拖动时移动父容器还是移动控件自身 |
| `move_pos_alpha` | 216 | uint8_t | 拖动时的透明度 |
| `move_pos_reserve_width` | 20 | int | 横向移动时在父容器内保留的宽度，避免完全移出 |
| `move_pos_reserve_height` | 20 | int | 纵向移动时在父容器内保留的高度，避免完全移出 |
| `move_pos_keep_within_parent` | false | bool | 移动时是否确保控件完全位于父容器内 |
| `enable_resize` | true | bool | 是否允许拖动改变大小 |
| `resize_size_box` |  | UiRect | 四边可拉伸区域的大小 |
| `resize_reserve_width` | 10 | int | 调整大小时保留的最小宽度 |
| `resize_reserve_height` | 10 | int | 调整大小时保留的最小高度 |
| `resize_keep_within_parent` | false | bool | 调整大小时是否确保控件位于父容器内 |

### 5.8 XmlBox 属性

| 属性名称 | 默认值 | 参数类型 | 用途 |
| :--- | :--- | :--- | :--- |
| `xml_file_path` |  | string | 要加载的 XML 文件路径 |
| `res_path` |  | string | XML 内相对资源路径的根目录 |

---

## 6. C++ 动态操作

除了在 XML 中静态声明，也可以在 C++ 中操作容器：

```cpp
auto* pBox = dynamic_cast<ui::VBox*>(FindControl(_T("content")));
if (pBox != nullptr) {
    // 添加/移除子控件
    pBox->AddItem(pChild);
    pBox->RemoveItem(pChild);

    // 运行时修改布局属性
    pBox->SetAttribute(_T("child_margin_y"), _T("8"));

    // 替换布局实现（高级用法，布局对象由 Box 管理）
    pBox->ResetLayout(new ui::VFlowLayout());
}
```

常用接口：

| 接口 | 用途 |
| :--- | :--- |
| `AddItem` / `AddItemAt` | 添加子控件 |
| `RemoveItem` / `RemoveItemAt` | 移除子控件 |
| `GetItemCount` / `GetItemAt` | 遍历子控件 |
| `SetItemIndex` | 调整子控件顺序 |
| `GetLayout` | 获取当前布局对象 |
| `ResetLayout` | 替换布局对象 |

列表和虚表的 C++ 用法请参考 `examples/ListBox`、`examples/VirtualListBox`。

---

## 7. 常见问题与最佳实践

### 7.1 容器或子控件显示为 0 尺寸

常见原因：

- 父容器是 `auto`，且所有子控件都是 `stretch`，父容器无法计算内容尺寸；
- 子控件没有设置 `width` / `height`，且没有内容可估算；
- 子控件被设置为 `visible="false"`。

处理：给父容器设置固定尺寸或 `stretch`，或给子控件设置具体尺寸、`min_width` / `min_height`。

### 7.2 VScrollBox 不出现滚动条

- 滚动容器本身必须有明确的高度约束（固定值或 `stretch`）。
- 内容容器应使用 `height="auto"`，不要使用 `height="stretch"`。
- 确认 `vscrollbar="true"`。
- 内容高度没有超过可视区时不会显示滚动条，这是正常行为。

### 7.3 HBox 里所有按钮宽度一样

`Control` 默认 `width="stretch"`，`HBox` 会把剩余宽度分配给所有 `stretch` 子控件。给按钮设置固定宽度或 `width="auto"` 即可。

### 7.4 child_halign 和子控件 halign 有什么区别

- `child_halign`：把所有子控件当作一组，在容器剩余空间中整体对齐；
- 子控件 `halign`：单个子控件在自己的位置或单元格内对齐。

### 7.5 margin、padding、child_margin 怎么选

- 容器四周留白：`padding`；
- 单个子控件四周留白：`margin`；
- 相邻子控件之间的间距：`child_margin_x` / `child_margin_y`。

### 7.6 什么时候使用 float

只在需要叠放、角标、浮层时使用 `float="true"`。普通行列布局应使用 `HBox` / `VBox`，不要用 `float` 手工计算位置。

### 7.7 TileBox 的 item_size 为什么包含边距

`item_size` 表示一个瓦片占用的完整空间，包含子控件的外边距和内边距。这样布局时可以直接按固定网格排列，不会因为边距不同而错位。

### 7.8 列表数据很多时卡顿

不要用 `VListBox` 一次性创建几万个列表项。改用 `VirtualVListBox` / `VirtualHListBox`，通过 `SetDataProvider()` 按需创建可见项。

### 7.9 Panel 初始 collapsed 不触发事件

`collapsed="true"` 是初始状态，不触发折叠事件、不播放动画，这是有意设计；需要在初始化完成后执行逻辑时，可以在窗口初始化代码中主动检查 `IsCollapsed()`。

### 7.10 XmlBox 图片路径错误

`xml_file_path` 加载的 XML 中，相对图片路径默认相对于资源根目录。使用 `res_path` 指定该 XML 对应的资源目录，例如：

```xml
<XmlBox xml_file_path="pages/home.xml" res_path="pages"/>
```

---

## 8. 相关文档与示例

- [Control.md](Control.md)：控件基础属性、尺寸、边距、对齐、事件。
- [XmlNode.md](XmlNode.md)：XML 节点与控件类名对照。
- [XmlTools.md](XmlTools.md)：XmlBox 加载与错误定位。
- [Examples.md](Examples.md)：示例程序索引。
- `examples/layout`：HBox、VBox、FlowBox、TileBox、GridBox、TabBox 等布局示例。
- `examples/ListBox`：静态列表、选择、多选示例。
- `examples/VirtualListBox`：虚表列表示例。
- `examples/panel`：Panel 折叠、手风琴分组示例。
- `examples/controls`：各类控件的综合示例。
