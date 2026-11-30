简体中文 | [English](XmlEvents.en.md)

# XML 事件使用指南

本文说明如何在窗口 XML 中直接响应控件事件，包括 `<Event>` / `<BubbledEvent>` 的语法、`receiver` 的写法、`apply_attribute` 的用法、可用事件名和常见问题。

XML 事件适合“点击后修改另一个控件的属性”这类简单场景；复杂业务逻辑仍建议在 C++ 中通过 `AttachClick()` / `AttachEvent()` 处理。

## 目录

- [0. 快速参考](#0-快速参考)
- [1. 使用示例](#1-使用示例)
- [2. 使用方法](#2-使用方法)
- [3. 可用事件列表](#3-可用事件列表)
- [4. 常见问题](#4-常见问题)

---

## 0. 快速参考

```xml
<!-- 当前控件被点击时，修改另一个控件的属性 -->
<Button name="btn_ok" text="OK">
    <Event type="click" receiver="label_result"
           apply_attribute="text='Clicked'"/>
</Button>

<!-- 在父容器上监听子控件冒泡上来的点击事件 -->
<HBox name="toolbar">
    <BubbledEvent type="click" receiver="label_result"
                  apply_attribute="text='Child clicked'"/>
    <Button name="btn_child" text="Child"/>
</HBox>
```

核心规则：

| 项目 | 说明 |
| :--- | :--- |
| `type` | 事件名，支持 `Click` / `click` 两种写法，完整列表见第 3 节 |
| `receiver` | 要修改属性的目标控件；为空表示当前控件，`#window#` 表示窗口 |
| `apply_attribute` | 要设置的属性，格式为 `属性名=属性值` |
| `<Event>` | 在当前控件上监听事件 |
| `<BubbledEvent>` | 在父容器上监听子控件冒泡上来的事件 |
| 多个目标 | `receiver` 中用空格分隔多个控件名 |
| 多个属性 | `apply_attribute` 中用空格分隔多个 `属性=值` |
| 属性值引号 | `'value'`、`"value"`、`{value}` 三种写法等价 |

---

## 1. 使用示例
在XML文件中，支持直接写控件事件的响应代码，看几个使用示例。    
示例1：`examples/layout`示例程序中，以下XML文件片段，演示如何使用Event标签在Option标签上挂载事件，实现容器的对齐方式设置：    
```xml
<HBox height="28">            
    <Label text="容器内容水平对齐方式：" valign="center"/>
    <Option class="option_default" group="gridbox_group_halign" text="靠左对齐(left)" height="28" valign="center" margin="8,0,0,0" selected="false">
        <Event type="select" receiver="gridbox_test" apply_attribute="child_halign='left'" />
    </Option>
    <Option class="option_default" group="gridbox_group_halign" text="居中对齐(center)" height="28" valign="center" margin="8,0,0,0" selected="true">
        <Event type="select" receiver="gridbox_test" apply_attribute="child_halign='center'" />
    </Option>
    <Option class="option_default" group="gridbox_group_halign" text="靠右对齐(right)" height="28" valign="center" margin="8,0,0,0" selected="false">
        <Event type="select" receiver="gridbox_test" apply_attribute="child_halign='right'" />
    </Option>
</HBox>
<HBox child_margin="2">
    <GridBox name="gridbox_test" padding="8,8,8,8" width="70%" height="100%"
             grid_width="120" grid_height="90" rows="0" columns="0" scale_down="false"
             child_margin_x="1" child_margin_y="1" child_halign="center" child_valign="top" 
             bkcolor="gray" border_size="1" border_color="red">
    </GridBox>
</HBox>
```
示例2：`examples/render`示例程序中，以下XML文件片段，演示如何使用Event标签在Option标签上挂载事件，实现窗口的阴影效果切换：    
```xml
<VBox>
    <Label text="窗口阴影的功能测试：" valign="center" margin="12,30,10,0"/>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：default, 默认阴影" selected="true" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={default}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：big, 阴影(大)，直角（适合普通窗口）" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={big}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：big_round, 阴影(大)，圆角（适合普通窗口）" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={big_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：small, 阴影(小)，直角（适合普通窗口）" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={small}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：small_round, 阴影(小)，圆角（适合普通窗口）" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={small_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：menu, 阴影(小)，直角（适合弹出式窗口，比如菜单等）" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={menu}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：menu_round, 阴影(小)，圆角（适合弹出式窗口，比如菜单等）" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={menu_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：none, 无阴影, 有边框, 直角" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={none}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="阴影类型：none_round, 无阴影, 有边框, 圆角" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={none_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="关闭阴影功能" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_attached={false}" />
    </Option>
</VBox>
```
示例3：`examples/render`示例程序中，以下XML文件片段，演示如何使用Event标签在Control标签上挂载事件，实现鼠标在图片上时播放动画：    
```xml
<VBox width="200" height="220">
    <Control width="100%" height="100%" bkimage="file='fan.gif' width='190' height='190' auto_play='false' play_count='-1' valign='center' halign='center'">
        <Event type="mouse_enter" receiver="" apply_attribute="start_image_animation={}" />
        <Event type="mouse_leave" receiver="" apply_attribute="stop_image_animation={}" />
    </Control>
    <Label width="100%" height="20" text="鼠标在图片上时播放动画" text_align="center" margin="8"/>
</VBox>
```

## 2. 使用方法
1. 在控件/容器的标签下，添加形如    
`<Event type="event_name" receiver="receiver_name" apply_attribute="attribute_name='attribute_value'"/>` 或者    
`<BubbledEvent type="event_name" receiver="receiver_name" apply_attribute="attribute_name='attribute_value'"/>`     
的子标签，每个子标签响应一个事件。    
`<Event />` 标签对应于控件的`Control::AttachXmlEvent`函数    
`<BubbledEvent />` 标签对应于控件的`Control::AttachXmlBubbledEvent`函数    
相关解析逻辑，可以参考代码`WindowBuilder::AttachXmlEvent`函数，代码在`duilib/Core/WindowBuilder.cpp`文件中。    

上述示例实现的代码逻辑，其伪代码如下：    
```
EventArgs msg; //假定在<Event>父节点的容器/控件上触发了某个事件
ui::EventType eventType = ui::EventUtils::StringToEventType("event_name");
if (msg.eventType == eventType) {
    ui::Control* pControl = FindControl("receiver_name");
    if (pControl != nullptr) {
        pControl->SetAttribute("attribute_name", "attribute_value");
    }
}
```   
2. 每个Event标签包含三个属性：`type`、`receiver`、`apply_attribute`，属性的含义如下：    
 - 事件类型(type)    
   事件类型的字符串形式，详见下面的`可用事件列表`文档，该字符串的值最终转换为事件类型为`ui::EventType`对应的属性值。
 - 目标控件的名称(receiver)    
   通过该属性设置目标控件的名称（对应于目标控件的name属性），通过该名称，找到目标控件的接口，该属性的几种应用形式：    
   `receiver="name"`: 在关联的窗口下，按控件名称查找控件（`通过Window::FindControl(const DString& name)`函数查找）    
   `receiver="./name"`: 在当前容器内查找子控件（`通过Box::FindSubControl(const DString& name)`函数查找）    
   `receiver=""`: receiver 是控件自身，不需要按名称查找       
   `receiver="#window#"`: receiver 控件关联的窗口，窗口的`Window::SetAttribute`支持的属性比较少，能实现的功能有限        
   相关的解析代码可以参考以下函数：`Control::OnApplyAttributeList`，位于`duilib/Core/Control.cpp`文件中。    
   如果receiver是多个目标控件，其名称需要用空格作为分隔符。    
   
 - 应用属性参数(apply_attribute)    
   该属性参数值的形式为：`attribute_name=attribute_value`，该属性的几种应用形式：    
   `apply_attribute="child_halign='left'"`: 最终会转换成调用代码：`Control::SetAttribute("child_halign", "left");`    
   `apply_attribute="child_halign={left}"`: 最终会转换成调用代码：`Control::SetAttribute("child_halign", "left");`    
    上述示例中，使用括号`{ 或者 }` 和使用单引号`' 或者 '` 是等效的，可以混合使用。    
    如果apply_attribute中包含多个属性，其不同属性之间需要用空格作为分隔符。    
   
## 3. 可用事件列表
可用事件列表在`duilib/Core/EventArgs.cpp`文件中的`InitEventStringMap`函数中定义，详细内容如下：    
| 事件类型 | 事件的XML名称1 | 事件的XML名称2|
| :---     | :---           |:---           |
|kEventAll|"All"|"all"|
|kEventDestroy|"Destroy"|"destroy"|
|kEventKeyDown|"KeyDown"|"key_down"|
|kEventKeyUp|"KeyUp"|"key_up"|
|kEventChar|"Char"|"char"|
|kEventMouseEnter|"MouseEnter"|"mouse_enter"|
|kEventMouseLeave|"MouseLeave"|"mouse_leave"|
|kEventMouseMove|"MouseMove"|"mouse_move"|
|kEventMouseHover|"MouseHover"|"mouse_hover"|
|kEventMouseWheel|"MouseWheel"|"mouse_wheel"|
|kEventMouseButtonDown|"MouseButtonDown"|"mouse_button_down"|
|kEventMouseButtonUp|"MouseButtonUp"|"mouse_button_up"|
|kEventMouseDoubleClick|"MouseDoubleClick"|"mouse_double_click"|
|kEventMouseRButtonDown|"MouseRButtonDown"|"mouse_rbutton_down"|
|kEventMouseRButtonUp|"MouseRButtonUp"|"mouse_rbutton_up"|
|kEventMouseRDoubleClick|"MouseRDoubleClick"|"mouse_rdouble_click"|
|kEventMouseMButtonDown|"MouseMButtonDown"|"mouse_mbutton_down"|
|kEventMouseMButtonUp|"MouseMButtonUp"|"mouse_mbutton_up"|
|kEventMouseMDoubleClick|"MouseMDoubleClick"|"mouse_mdouble_click"|
|kEventContextMenu|"ContextMenu"|"context_menu"|
|kEventSetFocus|"SetFocus"|"set_focus"|
|kEventKillFocus|"KillFocus"|"kill_focus"|
|kEventSetCursor|"SetCursor"|"set_cursor"|
|kEventCaptureChanged|"CaptureChanged"|"capture_changed"|
|kEventImeSetContext|"ImeSetContext"|"ime_set_context"|
|kEventImeStartComposition|"ImeStartComposition"|"ime_start_composition"|
|kEventImeComposition|"ImeComposition"|"ime_composition"|
|kEventImeEndComposition|"ImeEndComposition"|"ime_end_composition"|
|kEventWindowSetFocus|"WindowSetFocus"|"window_set_focus"|
|kEventWindowKillFocus|"WindowKillFocus"|"window_kill_focus"|
|kEventWindowPosChanged|"WindowPosChanged"|"window_pos_changed"|
|kEventWindowSize|"WindowSize"|"window_size"|
|kEventWindowMove|"WindowMove"|"window_move"|
|kEventWindowCreate|"WindowCreate"|"window_create"|
|kEventWindowClose|"WindowClose"|"window_close"|
|kEventClick|"Click"|"click"|
|kEventRClick|"RClick"|"rclick"|
|kEventMouseClickChanged|"MouseClickChanged"|"mouse_click_changed"|
|kEventMouseClickEsc|"MouseClickEsc"|"mouse_click_esc"|
|kEventSelect|"Select"|"select"|
|kEventUnSelect|"UnSelect"|"unselect"|
|kEventCheck|"Check"|"check"|
|kEventUnCheck|"UnCheck"|"uncheck"|
|kEventTabSelect|"TabSelect"|"tab_select"|
|kEventExpand|"Expand"|"expand"|
|kEventCollapse|"Collapse"|"collapse"|
|kEventPanelExpanding|"PanelExpanding"|"panel_expanding"|
|kEventPanelCollapsing|"PanelCollapsing"|"panel_collapsing"|
|kEventNavigationItemClick|"NavigationItemClick"|"navigation_item_click"|
|kEventNavigationSelectionChanged|"NavigationSelectionChanged"|"navigation_selection_changed"|
|kEventNavigationPaneToggling|"NavigationPaneToggling"|"navigation_pane_toggling"|
|kEventNavigationPaneToggled|"NavigationPaneToggled"|"navigation_pane_toggled"|
|kEventTimelineItemClick|"TimelineItemClick"|"timeline_item_click"|
|kEventTagAdded|"TagAdded"|"tag_added"|
|kEventTagRemoved|"TagRemoved"|"tag_removed"|
|kEventTagClick|"TagClick"|"tag_click"|
|kEventAutoCompleteSelect|"AutoCompleteSelect"|"auto_complete_select"|
|kEventUrlChanged|"UrlChanged"|"url_changed"|
|kEventUrlCancel|"UrlCancel"|"url_cancel"|
|kEventUrlBarIconClick|"UrlBarIconClick"|"url_bar_icon_click"|
|kEventUrlBarFavoriteClick|"UrlBarFavoriteClick"|"url_bar_favorite_click"|
|kEventTabClose|"TabClose"|"tab_close"|
|kEventTabNew|"TabNew"|"tab_new"|
|kEventZoom|"Zoom"|"zoom"|
|kEventTextChanged|"TextChanged"|"text_changed"|
|kEventTextLimit|"TextLimit"|"text_limit"|
|kEventSelChanged|"SelChanged"|"sel_changed"|
|kEventReturn|"Return"|"return"|
|kEventEsc|"Esc"|"esc"|
|kEventTab|"Tab"|"tab"|
|kEventLinkClick|"LinkClick"|"link_click"|
|kEventLinkHover|"LinkHover"|"link_hover"|
|kEventLinkLeave|"LinkLeave"|"link_leave"|
|kEventScrollPosChanged|"ScrollPosChanged"|"scroll_pos_changed"|
|kEventValueChanged|"ValueChanged"|"value_changed"|
|kEventProgressCompleted|"ProgressCompleted"|"progress_completed"|
|kEventPosChanged|"PosChanged"|"pos_changed"|
|kEventSizeChanged|"SizeChanged"|"size_changed"|
|kEventVisibleChanged|"VisibleChanged"|"visible_changed"|
|kEventStateChanged|"StateChanged"|"state_changed"|
|kEventSelectColor|"SelectColor"|"select_color"|
|kEventSplitDragBegin|"SplitDragBegin"|"split_drag_begin"|
|kEventSplitDraged|"SplitDraged"|"split_draged"|
|kEventSplitDragEnd|"SplitDragEnd"|"split_drag_end"|
|kEventElementFilled|"ElementFilled"|"element_filled"|
|kEventEnterEdit|"EnterEdit"|"enter_edit"|
|kEventLeaveEdit|"LeaveEdit"|"leave_edit"|
|kEventDataItemCountChanged|"DataItemCountChanged"|"data_item_count_changed"|
|kEventItemMouseEnter|"ItemMouseEnter"|"item_mouse_enter"|
|kEventItemMouseLeave|"ItemMouseLeave"|"item_mouse_leave"|
|kEventSubItemMouseEnter|"SubItemMouseEnter"|"sub_item_mouse_enter"|
|kEventSubItemMouseLeave|"SubItemMouseLeave"|"sub_item_mouse_leave"|
|kEventReportViewItemFilled|"ReportViewItemFilled"|"report_view_item_filled"|
|kEventListViewItemFilled|"ListViewItemFilled"|"list_view_item_filled"|
|kEventIconViewItemFilled|"IconViewItemFilled"|"icon_view_item_filled"|
|kEventViewTypeChanged|"ViewTypeChanged"|"view_type_changed"|
|kEventViewPosChanged|"ViewPosChanged"|"view_pos_changed"|
|kEventViewSizeChanged|"ViewSizeChanged"|"view_size_changed"|
|kEventColumnWidthChanged|"ColumnWidthChanged"|"column_width_changed"|
|kEventColumnOrderChanged|"ColumnOrderChanged"|"column_order_changed"|
|kEventColumnVisibleChanged|"ColumnVisibleChanged"|"column_visible_changed"|
|kEventColumnSorted|"ColumnSorted"|"column_sorted"|
|kEventCurrentCellChanged|"CurrentCellChanged"|"current_cell_changed"|
|kEventCellSelectionChanged|"CellSelectionChanged"|"cell_selection_changed"|
|kEventPathChanged|"PathChanged"|"path_changed"|
|kEventPathClick|"PathClick"|"path_click"|
|kEventDropEnter|"DropEnter"|"drop_enter"|
|kEventDropOver|"DropOver"|"drop_over"|
|kEventDropLeave|"DropLeave"|"drop_leave"|
|kEventDropData|"DropData"|"drop_data"|
|kEventImageAnimationStart|"ImageAnimationStart"|"image_animation_start"|
|kEventImageAnimationPlayFrame|"ImageAnimationPlayFrame"|"image_animation_play_frame"|
|kEventImageAnimationStop|"ImageAnimationStop"|"image_animation_stop"|
|kEventLoadingStart|"LoadingStart"|"loading_start"|
|kEventLoading|"Loading"|"loading"|
|kEventLoadingStop|"LoadingStop"|"loading_stop"|
|kEventImageLoad|"ImageLoad"|"image_load"|
|kEventImageDecode|"ImageDecode"|"image_decode"|
|kEventViewModeChanged|"ViewModeChanged"|"view_mode_changed"|
|kEventDisplayDateChanged|"DisplayDateChanged"|"display_date_changed"|
|kEventTreeGridCheckChanged|"TreeGridCheckChanged"|"tree_grid_check_changed"|
|kEventPopoverOpenChanged|"PopoverOpenChanged"|"popover_open_changed"|
|kEventPopconfirmConfirm|"PopconfirmConfirm"|"popconfirm_confirm"|
|kEventPopconfirmCancel|"PopconfirmCancel"|"popconfirm_cancel"|

以上列表中，在XML中使用"事件的XML名称1"或者"事件的XML名称2"均可，两个名称都认。

> 说明：事件 `kEventReportViewSubItemFilled` 已移除（原逐格填充事件，触发过于频繁、对性能影响较大），原有功能可使用 `kEventReportViewItemFilled` 替代（`pEventData` 为 `ListCtrlItem*`；`pExtraData` 为本次填充的 `ListCtrlSubItem*`：整行填充时为 `nullptr`，调用 `RefreshSubItem` 单格刷新时指向该单元格；可再通过 `GetSubItem(columnIndex)` 取到单元格）。

## 4. 常见问题

### 4.1 XML 事件没有反应

- 检查 `type` 是否是第 3 节中的事件名；CamelCase 和 snake_case 都可以。
- 检查 `receiver` 名称是否存在，多个目标是否用空格分隔。
- 检查触发事件的条件是否满足，例如控件是否可用、是否真的被点击。
- 检查 `apply_attribute` 中的属性名是否被目标控件支持。

### 4.2 `receiver="#window#"` 能设置的属性很少

窗口的 `Window::SetAttribute()` 支持的属性比控件少。需要修改窗口的复杂状态时，建议在 C++ 中处理，而不是依赖 XML 事件。

### 4.3 `Event` 和 `BubbledEvent` 用错

- `<Event>` 写在触发事件的控件内部。
- `<BubbledEvent>` 写在父容器上，用于监听子控件冒泡上来的事件。
- 如果只是“点击自己，修改别人”，优先使用 `<Event>`。

### 4.4 属性值中包含空格

`apply_attribute` 使用空格分隔多个属性，属性值中再包含空格容易产生歧义。建议：

- 简单值使用 `'value'` 或 `{value}`。
- 需要复杂文本时改用 C++ 事件。
- 必要时对 XML 属性做转义。

### 4.5 复杂逻辑不要写在 XML 中

XML 事件只适合简单的属性修改。涉及条件判断、数据读写、网络请求、页面跳转等逻辑时，请在 C++ 中绑定事件，便于调试和维护。