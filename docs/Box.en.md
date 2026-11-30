English | [简体中文](Box.md)

> Last synced: 2026-11-30

# Container (Box) Usage Guide

This guide explains the purpose, selection, layout rules, and common XML patterns for nim_duilib containers (Box), so you can build stable UI structures quickly.

> To get started: see [0. Quick Start](#0-quick-start). If you are not sure which container to use: see [2. Choosing a Container](#2-choosing-a-container). If a layout is not behaving as expected: see [7. FAQ and Best Practices](#7-faq-and-best-practices).

---

## Table of Contents

- [0. Quick Start](#0-quick-start)
- [1. Core Concepts](#1-core-concepts)
- [2. Choosing a Container](#2-choosing-a-container)
- [3. Layout Basics](#3-layout-basics)
- [4. Common Container Recipes](#4-common-container-recipes)
- [5. Attribute Reference](#5-attribute-reference)
- [6. Dynamic Operations in C++](#6-dynamic-operations-in-c)
- [7. FAQ and Best Practices](#7-faq-and-best-practices)
- [8. Related Documents and Examples](#8-related-documents-and-examples)

---

## 0. Quick Start

The following structure is a common "button row on top + scrollable content below" layout. The fragment is placed inside a `Window`:

```xml
<VBox width="stretch" height="stretch" padding="16" child_margin_y="12">
    <!-- Top button row: height is determined by its content -->
    <HBox width="stretch" height="auto" child_margin_x="8" child_halign="right">
        <Button text="Cancel" width="88" height="32"/>
        <Button text="OK" width="88" height="32"/>
    </HBox>

    <!-- Content area: fills remaining height and scrolls when needed -->
    <VScrollBox width="stretch" height="stretch" vscrollbar="true" hscrollbar="false">
        <VBox width="stretch" height="auto" child_margin_y="8">
            <Label text="First line" width="stretch" height="auto"/>
            <Label text="Second line" width="stretch" height="auto"/>
            <Label text="More content..." width="stretch" height="auto"/>
        </VBox>
    </VScrollBox>
</VBox>
```

This example demonstrates the basic usage:

- The outer `VBox` arranges content vertically: the button row first, then the content area.
- The `HBox` arranges buttons horizontally; `child_halign="right"` aligns the whole row to the right.
- The content area uses `height="stretch"` to fill the remaining height.
- The `VBox` inside `VScrollBox` uses `height="auto"`, so scrolling appears when the content grows.

---

## 1. Core Concepts

### 1.1 Control

`Control` is the base class of all UI elements. It provides position, size, margin, background, visibility, mouse events, and other basic capabilities. See [Control.md](Control.md) for the complete attribute list.

A container is also a control, so it can have a background, border, padding, margin, and mouse events.

### 1.2 Box (Container)

`Box` is the container base class. It manages the position and size of its child controls. It owns a layout object (`Layout`) that determines how children are arranged.

A container can hold:

- Normal controls such as `Button`, `Label`, and `Edit`;
- Other containers such as `VBox`, `HBox`, and `VScrollBox`;
- Special children such as list items, tab pages, and panel content.

### 1.3 Layout

`Layout` is the arrangement algorithm inside a container. Application code usually does not need to use layout classes directly; choose the right container instead:

| Container | Default layout |
| :--- | :--- |
| `Box`, `ScrollBox`, `ListBox` | Float layout |
| `HBox`, `HScrollBox`, `HListBox` | Horizontal layout |
| `VBox`, `VScrollBox`, `VListBox` | Vertical layout |
| `HFlowBox`, `HFlowScrollBox` | Horizontal flow layout |
| `VFlowBox`, `VFlowScrollBox` | Vertical flow layout |
| `HTileBox`, `HTileScrollBox`, `HTileListBox` | Horizontal tile layout |
| `VTileBox`, `VTileScrollBox`, `VTileListBox` | Vertical tile layout |
| `GridBox`, `GridScrollBox` | Grid layout |

The container owns the layout object. For a custom layout, derive from `Layout` and replace the container's layout with `Box::ResetLayout()`.

### 1.4 Structure Example

```text
Window
└─ VBox (vertical)
   ├─ HBox (horizontal buttons)
   │  ├─ Button
   │  └─ Button
   └─ VScrollBox (vertical scrolling)
      └─ VBox (actual content, auto height)
         ├─ Label
         └─ Label
```

---

## 2. Choosing a Container

### 2.1 Basic Containers

| Class | Base class | Header | When to use |
| :--- | :--- | :--- | :--- |
| `Box` | `Control` | [duilib/Core/Box.h](../duilib/Core/Box.h) | Float layout; children are not arranged automatically. Useful for overlays, stacked content, and custom layouts |
| `HBox` | `Box` | [duilib/Box/HBox.h](../duilib/Box/HBox.h) | Single row, no wrapping |
| `VBox` | `Box` | [duilib/Box/VBox.h](../duilib/Box/VBox.h) | Single column, no wrapping |
| `HFlowBox` | `Box` | [duilib/Box/HBox.h](../duilib/Box/HBox.h) | Horizontal flow with wrapping |
| `VFlowBox` | `Box` | [duilib/Box/VBox.h](../duilib/Box/VBox.h) | Vertical flow with column wrapping |
| `HTileBox` | `Box` | [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | Horizontal tiles with a fixed row count; useful for cards and icon grids |
| `VTileBox` | `Box` | [duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | Vertical tiles with a fixed column count |
| `GridBox` | `Box` | [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 2D grid with cell spanning |
| `GridScrollBox` | `ScrollBox` | [duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | Scrollable 2D grid |

### 2.2 Scroll Containers

| Class | Base class | Header | When to use |
| :--- | :--- | :--- | :--- |
| `ScrollBox` | `Box` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Float layout with scrollbars |
| `HScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Horizontal layout with scrollbars |
| `VScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Vertical layout with scrollbars |
| `HFlowScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Horizontal flow layout with scrollbars |
| `VFlowScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Vertical flow layout with scrollbars |
| `HTileScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Horizontal tile layout with scrollbars |
| `VTileScrollBox` | `ScrollBox` | [duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | Vertical tile layout with scrollbars |

### 2.3 List Containers

| Class | Base class | Header | When to use |
| :--- | :--- | :--- | :--- |
| `ListBox` | `ScrollBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | Selectable list; usually use a vertical or horizontal subclass |
| `VListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | Vertical list, most common |
| `HListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | Horizontal list |
| `VTileListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | Vertical tile list |
| `HTileListBox` | `ListBox` | [duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | Horizontal tile list |
| `VirtualListBox` | `ListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | Virtual list base class for large data sets |
| `VirtualVListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | Virtual vertical list |
| `VirtualHListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | Virtual horizontal list |
| `VirtualVTileListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | Virtual vertical tile list |
| `VirtualHTileListBox` | `VirtualListBox` | [duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | Virtual horizontal tile list |

### 2.4 Tabs, Panels, and Special Containers

| Class | Base class | Header | When to use |
| :--- | :--- | :--- | :--- |
| `TabBox` | `Box` | [duilib/Box/TabBox.h](../duilib/Box/TabBox.h) | Multi-page container; only one page is visible at a time |
| `Panel` | `Box` | [duilib/Box/Panel.h](../duilib/Box/Panel.h) | Panel with a title bar, collapsible content, and grouping |
| `PanelHBox` | `HBox` | [duilib/Box/Panel.h](../duilib/Box/Panel.h) | Panel whose content is arranged horizontally |
| `PanelVBox` | `VBox` | [duilib/Box/Panel.h](../duilib/Box/Panel.h) | Panel whose content is arranged vertically |
| `XmlBox` | `Box` | [duilib/Box/XmlBox.h](../duilib/Box/XmlBox.h) | Loads its content from an external XML file |
| `BoxDragable` | `Box` | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | Drag children in/out and reorder them |
| `BoxMovable` | `Box` | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | Move the container itself by dragging |
| `BoxResizable` | `Box` | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | Resize the container by dragging |

`HBoxDragable`, `VBoxDragable`, `HBoxMovable`, `VBoxMovable`, `HBoxResizable`, and `VBoxResizable` are the horizontal/vertical variants.

### 2.5 Selection Guide

| Requirement | Recommended container |
| :--- | :--- |
| Arrange from top to bottom | `VBox` |
| Arrange from left to right | `HBox` |
| Wrap rows/columns automatically | `HFlowBox` / `VFlowBox` |
| Fixed-row/column cards or icons | `HTileBox` / `VTileBox` |
| 2D grid with row/column spanning | `GridBox` / `GridScrollBox` |
| Content may overflow and needs scrolling | `VScrollBox` / `HScrollBox` |
| Selectable list | `VListBox` / `HListBox` |
| Tens of thousands of rows or more | `VirtualVListBox` / `VirtualHListBox` |
| Multi-page switching | `TabBox` + `TabCtrl` |
| Collapsible panel with a title | `PanelVBox` / `PanelHBox` |
| Reuse an external XML page | `XmlBox` |
| Drag to reorder | `VBoxDragable` / `BoxDragable` |
| Movable/resizable area | `BoxMovable` / `BoxResizable` |
| Overlays and floating content | `Box` + `float="true"` |

---

## 3. Layout Basics

### 3.1 width and height

The `width` and `height` of a child control support:

| Value | Meaning |
| :--- | :--- |
| `width="120"` | Fixed width of 120 pixels |
| `width="auto"` | Calculate width from content, text, or image |
| `width="stretch"` | The parent container allocates the width; usually fills or shares remaining space |
| `width="50%"` | Desired width is 50% of the parent's available width |
| `min_width` / `max_width` | Clamp the final width to a range |

`height` works the same way.

Common defaults:

- `Control` defaults to `stretch` for both width and height.
- In an `HBox`, multiple children with the default `stretch` share the horizontal space. Set a fixed width or `width="auto"` if you do not want them to split evenly.
- In a `VBox`, multiple children with the default `stretch` share the vertical space. Set `height="auto"` for rows that should use their content height.
- A control with `width="auto"` expands to fit its content. Long text may squeeze other controls; use `max_width` when necessary.
- Percentage sizes do not include margins. Leave room for `margin` and `child_margin` when using percentages.

> Pixel values in XML are scaled automatically according to the current DPI.

### 3.2 margin, padding, and child_margin

| Attribute | Applies to | Description |
| :--- | :--- | :--- |
| `padding` | Inside the container | Space around the container's content area, affecting all children |
| `margin` | The child itself | Space around a child, affecting the space it occupies in the parent |
| `child_margin_x` | Container layout | Horizontal spacing between adjacent children |
| `child_margin_y` | Container layout | Vertical spacing between adjacent children |
| `child_margin` | Container layout | Sets both horizontal and vertical spacing |

Both `margin` and `padding` use the order: left, top, right, bottom.

```xml
<VBox width="stretch" height="stretch" padding="16" child_margin_y="8">
    <Label text="First line" width="stretch" height="auto" margin="0,0,0,4"/>
    <Label text="Second line" width="stretch" height="auto"/>
</VBox>
```

`child_margin` only applies between children. It does not add space at the outer edges of the container; use `padding` for that.

### 3.3 child_halign/child_valign vs. child halign/valign

These two groups are easy to confuse:

| Attribute | Applies to | Description |
| :--- | :--- | :--- |
| `child_halign` / `child_valign` | Container layout | When children do not fill the container, align the whole group left/center/right or top/center/bottom |
| Child `halign` / `valign` | Individual child | Align one child inside its assigned cell or row height |

In an `HBox`:

- `child_halign` positions the whole row horizontally within the container;
- A child's `valign` positions that child vertically within the row height.

In a `VBox`:

- `child_valign` positions the whole column vertically within the container;
- A child's `halign` positions that child horizontally within the column width.

### 3.4 float Overlays

A control with `float="true"` does not participate in flow layouts such as `HBox` and `VBox`. It is positioned by its own `halign`, `valign`, `margin`, and size. This is commonly used for badges, overlays, and close buttons:

```xml
<Box width="stretch" height="200">
    <Label text="Content" width="stretch" height="stretch"/>
    <Button name="close" float="true" halign="right" valign="top"
            margin="0,8,8,0" width="24" height="24"/>
</Box>
```

Notes:

- Use `float` sparingly in normal layouts; otherwise controls may overlap.
- A floating control does not participate in the parent's remaining-space distribution.
- Float layouts (`Box`, `ScrollBox`, etc.) do not automatically arrange children into a row or column. Use `HBox`, `VBox`, or a flow container when automatic arrangement is needed.

### 3.5 Common Sizing Pitfalls

- If a parent container uses `width="auto"` or `height="auto"` and all children are `stretch`, the parent cannot calculate its content size and may end up with zero size. Give the parent a fixed size or `stretch`, or give the children explicit sizes.
- The content container inside a `VScrollBox` should use `height="auto"`. If it also uses `height="stretch"`, it is constrained to the viewport and cannot scroll.
- When giving children percentage widths in an `HBox`, account for `margin` and `child_margin`; otherwise they may overflow.
- Children with `visible="false"` or zero width do not participate in layout or spacing calculations.

---

## 4. Common Container Recipes

### 4.1 HBox / VBox: Basic Rows and Columns

```xml
<VBox width="stretch" height="stretch" padding="16" child_margin_y="12">
    <HBox width="stretch" height="auto" child_margin_x="8" child_halign="right">
        <Button text="Cancel" width="88" height="32"/>
        <Button text="OK" width="88" height="32"/>
    </HBox>

    <VBox width="stretch" height="stretch" child_margin_y="8">
        <Label text="Title" width="stretch" height="28"/>
        <Label text="Body content" width="stretch" height="auto"/>
    </VBox>
</VBox>
```

Key points:

- The top button row uses `height="auto"`, so its height is determined by the buttons.
- The content area uses `height="stretch"` to fill the remaining height.
- `child_halign="right"` aligns the whole button row to the right. To align only one button, set its `halign` or insert a `stretch` spacer.

### 4.2 HFlowBox / VFlowBox: Automatic Wrapping

```xml
<HFlowBox width="stretch" height="200" child_margin_x="8" child_margin_y="8"
          justify="space-between">
    <Label text="Tag 1" width="auto" height="28"/>
    <Label text="Tag 2" width="auto" height="28"/>
    <Label text="Tag 3" width="auto" height="28"/>
    <Label text="Tag 4" width="auto" height="28"/>
</HFlowBox>
```

`justify` distributes the remaining space in each row (or column):

| Value | Effect |
| :--- | :--- |
| Not set | Uses `child_halign` / `child_valign` |
| `start` | Align to the start edge |
| `center` | Center |
| `end` | Align to the end edge |
| `space-between` | Align both ends; distribute space between items |
| `space-around` | Equal space on both sides of each item |
| `space-evenly` | Equal spacing everywhere |
| `none` | Clear the explicit setting and restore `child_halign` / `child_valign` behavior |

Once `justify` is set, the main-axis behavior is no longer controlled by `child_halign` / `child_valign`.

### 4.3 HTileBox / VTileBox: Fixed Rows or Columns

```xml
<HTileBox width="stretch" height="260" item_size="120,80" rows="2" scale_down="true">
    <Button text="Card 1" width="120" height="80"/>
    <Button text="Card 2" width="120" height="80"/>
    <Button text="Card 3" width="120" height="80"/>
    <Button text="Card 4" width="120" height="80"/>
</HTileBox>
```

Key points:

- `item_size` is the full tile size, including the child's margin and padding.
- `rows` can be a number or `auto`.
- With `scale_down="true"`, a child that exceeds the tile is scaled down proportionally.
- `VTileBox` uses `columns` to control the column count.
- `auto_calc_item_size="true"` calculates the tile size from the container size when the row/column count is fixed.

### 4.4 GridBox: 2D Grid and Cell Spanning

```xml
<GridBox width="stretch" height="260" rows="2" columns="3"
         grid_width="120" grid_height="80">
    <Label text="Spans two rows" row_span="2" width="120" height="80"/>
    <Label text="B1" width="120" height="80"/>
    <Label text="B2" width="120" height="80"/>
    <Label text="C1" width="120" height="80"/>
    <Label text="C2" width="120" height="80"/>
</GridBox>
```

Key points:

- `rows` and `columns` are calculated automatically when set to 0.
- `grid_width` and `grid_height` are calculated from available space and children when set to 0.
- A child's `row_span` and `col_span` control row/column spanning and only apply to `GridLayout`.
- With `scale_down="false"` (default), the child is resized to fit the grid cell. With `scale_down="true"`, the child keeps its size and is scaled down when it exceeds the cell.

### 4.5 ScrollBox: Scrolling When Content Overflows

```xml
<VScrollBox width="stretch" height="240" vscrollbar="true" hscrollbar="false"
            scrollbar_float="true">
    <VBox width="stretch" height="auto" child_margin_y="8">
        <Label text="First line" width="stretch" height="auto"/>
        <Label text="Second line" width="stretch" height="auto"/>
        <Label text="Third line" width="stretch" height="auto"/>
    </VBox>
</VScrollBox>
```

Key points:

- A scroll container must have a definite size or `stretch` constraint; otherwise the viewport cannot be calculated.
- The content container should use `height="auto"` so its height grows with its children.
- `vscrollbar="true"` / `hscrollbar="true"` enable the scrollbars.
- With `scrollbar_float="true"`, the scrollbar floats above the content instead of taking content width.
- `ScrollBox` includes mouse-wheel, keyboard, and inertia scrolling; business code usually does not need to implement them.

### 4.6 ListBox / VirtualListBox: Selectable Lists

Static list:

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

Large data set:

```xml
<VirtualVListBox name="virtual_list" width="stretch" height="300" vscrollbar="true"/>
```

`VirtualListBox` gets data from `SetDataProvider()` and only creates the items in the visible area, which is suitable for tens of thousands of rows. See `examples/VirtualListBox`.

Key points:

- `ListBox` supports scrolling and selection; `VListBox` is the most common vertical variant.
- `multi_select="true"` enables multiple selection. `scroll_select="true"` allows the wheel to change the selection (single-select only).
- List item heights can be `auto` or fixed. Fixed heights help virtual-list performance.
- Do not create all items up front for large data sets; use a virtual list implementation.

### 4.7 TabBox: Multi-Page Container

`TabBox` only manages pages; the tabs are usually controlled by `TabCtrl`:

```xml
<TabCtrl class="tab_ctrl" tab_box_name="main_tab" selected_id="0">
    <TabCtrlItem class="tab_ctrl_item" title="Page 1" tab_box_item_index="0"/>
    <TabCtrlItem class="tab_ctrl_item" title="Page 2" tab_box_item_index="1"/>
</TabCtrl>

<TabBox name="main_tab" width="stretch" height="stretch" selected_id="0">
    <VBox width="stretch" height="stretch">
        <Label text="Page 1 content"/>
    </VBox>
    <VBox width="stretch" height="stretch">
        <Label text="Page 2 content"/>
    </VBox>
</TabBox>
```

Key points:

- `TabBox` children correspond to pages in order.
- `selected_id` selects the initial page.
- `fade_switch` controls the transition animation. `fade_switch_type` supports `FadeInOut` and `FadeInOutX`.
- `TabCtrl::tab_box_name` must match `TabBox::name`.

### 4.8 Panel: Title Bar and Collapsible Content

```xml
<PanelVBox name="advanced_panel" width="stretch" height="auto"
           title="Advanced Settings" collapsible="true" collapsed="false"
           group="settings" collapse_trigger="title">
    <Label text="Panel content 1" width="stretch" height="auto"/>
    <Label text="Panel content 2" width="stretch" height="auto"/>
</PanelVBox>
```

Key points:

- Use `title` or `title_id` for the title. `title_id` supports automatic multilingual refresh.
- With `collapsible="true"`, the collapse arrow is shown and clicking the title bar or arrow toggles the panel.
- `group` creates an accordion group: within the same window, only one panel in the group can be expanded.
- `title_slot` places a child control on the right side of the title bar (left of the arrow). The child should use `float="true"`.
- `padding` only applies to the content area below the title bar; the title bar space is reserved automatically.

### 4.9 XmlBox: Reusing External XML

```xml
<XmlBox name="content" width="stretch" height="stretch"
        xml_file_path="pages/home.xml" res_path="pages"/>
```

Key points:

- `xml_file_path` specifies the XML file to load.
- `res_path` specifies the resource root for relative resource paths inside that XML, avoiding broken image paths.
- Useful for splitting large pages into multiple XML files or for local previews.
- When loading fails, use `XmlBox::GetLastError()` to get the error. See [XmlTools.md](XmlTools.md).

### 4.10 Dragable / Movable / Resizable: Interactive Containers

| Container | Capability |
| :--- | :--- |
| `BoxDragable` / `HBoxDragable` / `VBoxDragable` | Drag children to reorder; drag into/out of containers |
| `BoxMovable` / `HBoxMovable` / `VBoxMovable` | Move the container itself with the mouse |
| `BoxResizable` / `HBoxResizable` / `VBoxResizable` | Resize the container with the mouse |

Drag containers are paired through `drag_out_id` / `drop_in_id`: a child can be dropped into a target container only when the source's `drag_out_id` equals the target's `drop_in_id`.

```xml
<HBoxDragable width="stretch" height="auto" child_margin_x="8"
              drag_order="true" drag_alpha="216" drag_out="true">
    <Button text="Draggable 1" width="120" height="36"/>
    <Button text="Draggable 2" width="120" height="36"/>
</HBoxDragable>
```

---

## 5. Attribute Reference

> All containers inherit `Control` attributes such as `visible`, `enabled`, `width`, `height`, `margin`, `padding`, `bkcolor`, and `bkimage`. See [Control.md](Control.md) for the complete list.

### 5.1 Common Box Attributes

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `child_margin` | 0 | int | Horizontal and vertical spacing between children |
| `child_margin_x` | 0 | int | Horizontal spacing between children |
| `child_margin_y` | 0 | int | Vertical spacing between children |
| `child_halign` | left | string | Horizontal alignment of the child group: `left`, `center`, `right` |
| `child_valign` | top | string | Vertical alignment of the child group: `top`, `center`, `bottom` |
| `child_align` |  | string | Sets both alignments, for example `hcenter,vcenter` or `right,bottom` |
| `margin` | 0,0,0,0 | rect | Container margin: left, top, right, bottom |
| `padding` | 0,0,0,0 | rect | Container content padding: left, top, right, bottom |
| `mouse_child` | true | bool | Whether children respond to mouse input |
| `drag_out_id` | 0 | int | When non-zero, allows children to be dragged into a container with the same `drop_in_id` |
| `drop_in_id` | 0 | int | When non-zero, accepts children dragged from a container with the same `drag_out_id` |

### 5.2 Layout Attributes

`HBox`, `VBox`, and their scroll/list variants inherit the common Box layout attributes. `HFlowBox` / `VFlowBox` add:

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `justify` | Not set | string | Main-axis distribution: `start`, `center`, `end`, `space-between`, `space-around`, `space-evenly`; `none` clears the setting |

Tile layouts (`HTileBox` / `VTileBox` and their scroll/list variants):

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `item_size` | 0,0 | size | Full tile size, including margin and padding, such as `100,40` |
| `rows` | 0 | int / string | Row count for horizontal tiles; `auto` calculates it automatically |
| `columns` | 0 | int / string | Column count for vertical tiles; `auto` calculates it automatically |
| `scale_down` | true | bool | Whether to scale down a child that exceeds the tile |
| `auto_calc_item_size` | false | bool | Calculates tile size from the container height/width when rows/columns are fixed |

Grid layouts (`GridBox` / `GridScrollBox`):

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `rows` | 0 | int | Row count; 0 means automatic |
| `columns` | 0 | int | Column count; 0 means automatic |
| `grid_width` | 0 | int | Cell width; 0 means automatic |
| `grid_height` | 0 | int | Cell height; 0 means automatic |
| `scale_down` | false | bool | `true`: keep child size and scale down when it exceeds the cell; `false`: ignore child size and fill the cell |

Additional child attributes for grid layouts:

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `row_span` | 1 | int | Number of rows the child spans |
| `col_span` | 1 | int | Number of columns the child spans |

Virtual layouts (`VirtualListBox` and its subclasses):

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `item_size` | 0,0 | size | Full item size, including margin and padding |
| `auto_calc_item_size` | false | bool | Calculates item size from the container height/width |

### 5.3 ScrollBox Attributes

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `vscrollbar` | false | bool | Enables the vertical scrollbar |
| `hscrollbar` | false | bool | Enables the horizontal scrollbar |
| `vscrollbar_style` |  | string | Vertical scrollbar style |
| `hscrollbar_style` |  | string | Horizontal scrollbar style |
| `vscrollbar_class` |  | string | Vertical scrollbar class |
| `hscrollbar_class` |  | string | Horizontal scrollbar class |
| `scrollbar_padding` | 0,0,0,0 | rect | Scrollbar margin; can keep the scrollbar away from the container edges |
| `vscroll_unit` | 30 | int | Vertical scroll step; 0 uses the default |
| `hscroll_unit` | 30 | int | Horizontal scroll step; 0 uses the default |
| `scrollbar_float` | true | bool | Whether the scrollbar floats above children |
| `vscrollbar_left` | false | bool | Whether the vertical scrollbar is on the left |
| `hold_end` | false | bool | Whether to keep showing the end position |
| `inertia_scroll` | true | bool | Enables inertia scrolling |
| `inertia_friction` | 5.0 | double | Inertia friction coefficient; higher stops sooner |
| `inertia_gain` | 0.6 | double | Inertia gain: extra distance = wheel distance × this value |

Inertia scrolling:

- Enabled by default; disable with `inertia_scroll="false"`.
- After the wheel stops, content continues with exponential friction decay and stops naturally at the content boundary.
- Controlled by the global physics-animation switch; `PhysicsAnimation::SetEnabled(false)` reverts to normal scrolling.
- C++ methods: `SetInertiaScrollEnabled()`, `IsInertiaScrollEnabled()`, `SetInertiaScrollParameters(friction, gain)`.

Keyboard scrolling:

`ScrollBox` and its subclasses include built-in keyboard scrolling. When a child in the scroll area has focus, key events bubble up to the container:

| Key | Vertical scrolling | Horizontal scrolling |
| :--- | :--- | :--- |
| `↑` / `↓` | Scroll up/down one line | Scroll left/right one line |
| `PageUp` / `PageDown` | Scroll up/down one page | Scroll left/right one page |
| `Home` / `End` | Scroll to top/bottom | Scroll to far left/right |

If both directions can scroll, vertical scrolling takes priority; horizontal scrolling is used only when vertical scrolling is not possible.

### 5.4 ListBox Attributes

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `multi_select` | false | bool | Enables multiple selection |
| `paint_selected_colors` | Default rule | bool | Whether to paint the selected background in multi-select mode; when CheckBoxes are present, it is off by default |
| `scroll_select` | false | bool | Whether wheel scrolling changes the selection (single-select only) |
| `select_next_when_active_removed` |  | bool | Whether to select the next item after the selected item is removed (single-select only) |
| `frame_selection` | false | bool | Enables rubber-band selection; only in multi-select mode |
| `frame_selection_color` | #FFAACCEE | string | Rubber-band fill color |
| `frame_selection_border_size` | 1 | int | Rubber-band border size |
| `frame_selection_border_color` | #FF0078D7 | string | Rubber-band border color |
| `frame_selection_alpha` | 128 | int | Rubber-band fill alpha |
| `select_none_when_click_blank` | true | bool | Whether clicking blank space clears the selection; only when rubber-band selection is enabled |
| `select_like_list_ctrl` | false | bool | Uses File Explorer-like multi-select behavior |

### 5.5 TabBox Attributes

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `selected_id` | 0 | int | Initial page index |
| `fade_switch` | true | bool | Whether to animate page switching |
| `fade_switch_type` | FadeInOut | string | `FadeInOut` fades; `FadeInOutX` slides horizontally |
| `fade_switch_frame_interval_ms` | 16 | int | Animation timer interval in milliseconds |
| `fade_switch_total_ms` | 200 | int | Total animation duration in milliseconds |
| `fade_switch_easing_function` | EaseOutCubic | string | Animation easing function |

### 5.6 Panel / PanelHBox / PanelVBox Attributes

`Panel`, `PanelHBox`, and `PanelVBox` are three instances of the `PanelTemplate` class and derive from `Box`, `HBox`, and `VBox`, respectively.

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `title` |  | string | Title bar text |
| `title_id` |  | string | Title multilingual resource ID; refreshes automatically when the language changes |
| `title_height` | 28 | int | Title bar height; scaled by DPI |
| `title_bk_color` |  | string | Title bar background color |
| `title_text_color` | text_default | string | Title text color |
| `title_text_align` | left | string | Title text alignment: `left`, `hcenter`, `right` |
| `title_font` | system_bold_14 | string | Title font ID |
| `collapsible` | false | bool | Whether the panel can be collapsed |
| `collapsed` | false | bool | Initial collapsed state; the initial state does not fire events or play animations |
| `collapse_trigger` | title | string | Collapse hot area: `title` for the whole title bar, `arrow` for the arrow only |
| `collapse_anim` | 200 | int | Collapse/expand animation duration; 0 switches immediately |
| `collapse_physics` | false | bool | Whether to use spring physics animation |
| `arrow_align` | right | string | Arrow position: `right` or `left` |
| `group` |  | string | Accordion group name; only one panel in the group can be expanded |
| `title_slot` |  | string | Title bar slot: a child control name, preferably with `float="true"` |
| `arrow_expanded_normal_image` |  | string | Expanded-state normal image |
| `arrow_expanded_hovered_image` |  | string | Expanded-state hovered image |
| `arrow_expanded_pushed_image` |  | string | Expanded-state pushed image |
| `arrow_expanded_disabled_image` |  | string | Expanded-state disabled image |
| `arrow_collapsed_normal_image` |  | string | Collapsed-state normal image |
| `arrow_collapsed_hovered_image` |  | string | Collapsed-state hovered image |
| `arrow_collapsed_pushed_image` |  | string | Collapsed-state pushed image |
| `arrow_collapsed_disabled_image` |  | string | Collapsed-state disabled image |
| `padding` | 0,0,0,0 | rect | Content padding; applies only below the title bar |

Notes:

- With `title_id`, the title refreshes automatically when the language changes. If you set dynamic text through `SetTitle()`, update it yourself in `OnLanguageChanged()`.
- The default arrow uses a built-in SVG that adapts to light/dark themes. `arrow_*_image` can override it.
- Collapsing works by skipping the content area during measurement, painting, and hit testing. It does not change children's `visible` state or the panel's height mode.
- `kEventCollapse` / `kEventExpand` fire after collapse/expand completes. `kEventPanelCollapsing` / `kEventPanelExpanding` fire before the action; returning `false` cancels it.
- Main C++ methods: `SetCollapsed()`, `IsCollapsed()`, `SetCollapsible()`, `SetCollapseAnimMillSeconds()`, `SetCollapsePhysicsEnabled()`, `SetGroup()`, `SetTitleId()`, and `SetTitleSlotName()`.

### 5.7 Dragable / Movable / Resizable Attributes

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `drag_order` | true | bool | Allows reordering by dragging within the same container |
| `drag_alpha` | 216 | int | Opacity while dragging, 0–255 |
| `drag_out` | true | bool | Allows dragging out to another container in the same window |
| `enable_move_pos` | true | bool | Allows moving by dragging |
| `move_pos_draggable_border` |  | UiPadding | Draggable border area; the center is not draggable |
| `move_pos_non_draggable_margin` |  | UiMargin | Non-draggable outer area; only the center is draggable |
| `move_parent_pos` | false | bool | Whether dragging moves the parent container or the control itself |
| `move_pos_alpha` | 216 | uint8_t | Opacity while dragging |
| `move_pos_reserve_width` | 20 | int | Width kept inside the parent during horizontal movement, so the control cannot be moved completely out |
| `move_pos_reserve_height` | 20 | int | Height kept inside the parent during vertical movement, so the control cannot be moved completely out |
| `move_pos_keep_within_parent` | false | bool | Whether the control must remain completely inside the parent while moving |
| `enable_resize` | true | bool | Allows resizing by dragging |
| `resize_size_box` |  | UiRect | Size of the draggable area on each edge |
| `resize_reserve_width` | 10 | int | Minimum width kept when resizing |
| `resize_reserve_height` | 10 | int | Minimum height kept when resizing |
| `resize_keep_within_parent` | false | bool | Whether the control must remain inside the parent while resizing |

### 5.8 XmlBox Attributes

| Attribute | Default | Type | Purpose |
| :--- | :--- | :--- | :--- |
| `xml_file_path` |  | string | XML file to load |
| `res_path` |  | string | Resource root for relative resource paths inside the XML |

---

## 6. Dynamic Operations in C++

Besides declaring containers in XML, you can also operate them from C++:

```cpp
auto* pBox = dynamic_cast<ui::VBox*>(FindControl(_T("content")));
if (pBox != nullptr) {
    // Add/remove children
    pBox->AddItem(pChild);
    pBox->RemoveItem(pChild);

    // Change layout attributes at runtime
    pBox->SetAttribute(_T("child_margin_y"), _T("8"));

    // Replace the layout implementation (advanced; the Box owns the layout object)
    pBox->ResetLayout(new ui::VFlowLayout());
}
```

Common methods:

| Method | Purpose |
| :--- | :--- |
| `AddItem` / `AddItemAt` | Add a child control |
| `RemoveItem` / `RemoveItemAt` | Remove a child control |
| `GetItemCount` / `GetItemAt` | Iterate over children |
| `SetItemIndex` | Reorder a child |
| `GetLayout` | Get the current layout object |
| `ResetLayout` | Replace the layout object |

For C++ usage of lists and virtual lists, see `examples/ListBox` and `examples/VirtualListBox`.

---

## 7. FAQ and Best Practices

### 7.1 Container or child has zero size

Common causes:

- The parent is `auto` and all children are `stretch`, so the parent cannot calculate its content size.
- The child has no `width` / `height` and no content from which to estimate a size.
- The child is `visible="false"`.

Fix: give the parent a fixed size or `stretch`, or give the child explicit sizes or `min_width` / `min_height`.

### 7.2 VScrollBox does not show a scrollbar

- The scroll container must have a definite height constraint (fixed or `stretch`).
- The content container should use `height="auto"`, not `height="stretch"`.
- Make sure `vscrollbar="true"` is set.
- If the content height does not exceed the viewport, no scrollbar is shown; this is expected.

### 7.3 All buttons in an HBox have the same width

`Control` defaults to `width="stretch"`, and `HBox` distributes the remaining width among all `stretch` children. Set a fixed width or `width="auto"` on the buttons.

### 7.4 What is the difference between child_halign and a child's halign?

- `child_halign`: treats all children as one group and aligns the group in the container's remaining space.
- Child `halign`: aligns one child inside its own position or cell.

### 7.5 When should I use margin, padding, or child_margin?

- Space around the container's content: `padding`.
- Space around one child: `margin`.
- Spacing between adjacent children: `child_margin_x` / `child_margin_y`.

### 7.6 When should I use float?

Use `float="true"` only for overlays, badges, floating layers, and similar cases. Use `HBox` / `VBox` for normal row/column layouts; do not calculate positions manually with `float`.

### 7.7 Why does TileBox item_size include margins?

`item_size` is the complete space occupied by one tile, including the child's margin and padding. This keeps the grid aligned even when margins differ.

### 7.8 Lists become slow with large data sets

Do not create tens of thousands of items in a `VListBox`. Use `VirtualVListBox` / `VirtualHListBox` and provide data through `SetDataProvider()` so only visible items are created.

### 7.9 Panel with initial collapsed does not fire an event

`collapsed="true"` is an initial state; it does not fire collapse events or play animations. This is intentional. If initialization logic must run, check `IsCollapsed()` after window initialization.

### 7.10 XmlBox images use the wrong path

Relative image paths inside an XML loaded by `xml_file_path` are resolved from the resource root by default. Use `res_path` to specify the resource directory for that XML:

```xml
<XmlBox xml_file_path="pages/home.xml" res_path="pages"/>
```

---

## 8. Related Documents and Examples

- [Control.md](Control.md): control attributes, sizing, margins, alignment, and events.
- [XmlNode.md](XmlNode.md): XML node names and control classes.
- [XmlTools.md](XmlTools.md): XmlBox loading and error diagnostics.
- [Examples.md](Examples.md): example program index.
- `examples/layout`: HBox, VBox, FlowBox, TileBox, GridBox, and TabBox examples.
- `examples/ListBox`: static lists, selection, and multi-select examples.
- `examples/VirtualListBox`: virtual list examples.
- `examples/panel`: Panel collapsing and accordion grouping examples.
- `examples/controls`: comprehensive control examples.
