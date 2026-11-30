English | [简体中文](XmlEvents.md)

> Last synced: 2026-11-30

# XML Event Usage Guide

This guide explains how to respond to control events directly in window XML, including `<Event>` / `<BubbledEvent>` syntax, `receiver` forms, `apply_attribute` usage, available event names, and common issues.

XML events are suitable for simple cases such as "change another control's attribute when this control is clicked". For complex business logic, bind events in C++ with `AttachClick()` / `AttachEvent()` instead.

## Contents

- [0. Quick Reference](#0-quick-reference)
- [1. Usage Examples](#1-usage-examples)
- [2. Usage Method](#2-usage-method)
- [3. Available Event List](#3-available-event-list)
- [4. FAQ](#4-faq)

---

## 0. Quick Reference

```xml
<!-- When this control is clicked, change another control's attribute -->
<Button name="btn_ok" text="OK">
    <Event type="click" receiver="label_result"
           apply_attribute="text='Clicked'"/>
</Button>

<!-- Listen for bubbled child clicks on a parent container -->
<HBox name="toolbar">
    <BubbledEvent type="click" receiver="label_result"
                  apply_attribute="text='Child clicked'"/>
    <Button name="btn_child" text="Child"/>
</HBox>
```

Core rules:

| Item | Description |
| :--- | :--- |
| `type` | Event name; both `Click` and `click` are accepted; see section 3 for the full list |
| `receiver` | Target control whose attribute is changed; empty means the current control, `#window#` means the window |
| `apply_attribute` | Attribute to set, in `name=value` form |
| `<Event>` | Listen for an event on the current control |
| `<BubbledEvent>` | Listen on a parent container for events bubbled from children |
| Multiple targets | Separate control names in `receiver` with spaces |
| Multiple attributes | Separate `attribute=value` pairs in `apply_attribute` with spaces |
| Value quoting | `'value'`, `"value"`, and `{value}` are equivalent |

---

## 1. Usage Examples
In XML files, you can directly write response code for control events. Here are a few usage examples.    
Example 1: In the `examples/layout` example program, the following XML snippet demonstrates how to use the Event tag to attach an event on an Option tag to set the container's alignment:    
```xml
<HBox height="28">            
    <Label text="Container content horizontal alignment:" valign="center"/>
    <Option class="option_default" group="gridbox_group_halign" text="Align left (left)" height="28" valign="center" margin="8,0,0,0" selected="false">
        <Event type="select" receiver="gridbox_test" apply_attribute="child_halign='left'" />
    </Option>
    <Option class="option_default" group="gridbox_group_halign" text="Center align (center)" height="28" valign="center" margin="8,0,0,0" selected="true">
        <Event type="select" receiver="gridbox_test" apply_attribute="child_halign='center'" />
    </Option>
    <Option class="option_default" group="gridbox_group_halign" text="Align right (right)" height="28" valign="center" margin="8,0,0,0" selected="false">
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
Example 2: In the `examples/render` example program, the following XML snippet demonstrates how to use the Event tag to attach an event on an Option tag to switch the window's shadow effect:    
```xml
<VBox>
    <Label text="Window shadow feature test:" valign="center" margin="12,30,10,0"/>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: default, default shadow" selected="true" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={default}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: big, large shadow, square corners (suitable for ordinary windows)" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={big}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: big_round, large shadow, rounded corners (suitable for ordinary windows)" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={big_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: small, small shadow, square corners (suitable for ordinary windows)" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={small}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: small_round, small shadow, rounded corners (suitable for ordinary windows)" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={small_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: menu, small shadow, square corners (suitable for popup windows, such as menus)" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={menu}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: menu_round, small shadow, rounded corners (suitable for popup windows, such as menus)" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={menu_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: none, no shadow, with border, square corners" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={none}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Shadow type: none_round, no shadow, with border, rounded corners" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_type={none_round}" />
    </Option>
    <Option class="checkbox_outline" group="shadow_type" text="Disable shadow feature" selected="false" valign="center" margin="30,4,0,2">
        <Event type="select" receiver="#window#" apply_attribute="shadow_attached={false}" />
    </Option>
</VBox>
```
Example 3: In the `examples/render` example program, the following XML snippet demonstrates how to use the Event tag to attach an event on a Control tag to play an animation when the mouse is over the image:    
```xml
<VBox width="200" height="220">
    <Control width="100%" height="100%" bkimage="file='fan.gif' width='190' height='190' auto_play='false' play_count='-1' valign='center' halign='center'">
        <Event type="mouse_enter" receiver="" apply_attribute="start_image_animation={}" />
        <Event type="mouse_leave" receiver="" apply_attribute="stop_image_animation={}" />
    </Control>
    <Label width="100%" height="20" text="Play animation when mouse is over the image" text_align="center" margin="8"/>
</VBox>
```

## 2. Usage Method
1. Under the tag of a control/container, add a child tag of the form    
`<Event type="event_name" receiver="receiver_name" apply_attribute="attribute_name='attribute_value'"/>` or    
`<BubbledEvent type="event_name" receiver="receiver_name" apply_attribute="attribute_name='attribute_value'"/>`     
child tag, each child tag responds to one event.    
`<Event />` tags correspond to the control's `Control::AttachXmlEvent` function    
`<BubbledEvent />` tags correspond to the control's `Control::AttachXmlBubbledEvent` function    
The related parsing logic can be referred to in the code of the `WindowBuilder::AttachXmlEvent` function, in the `duilib/Core/WindowBuilder.cpp` file.    

The code logic implemented by the examples above is shown in the following pseudocode:    
```
EventArgs msg; // Assume a certain event is triggered on the container/control that is the parent node of <Event>
ui::EventType eventType = ui::EventUtils::StringToEventType("event_name");
if (msg.eventType == eventType) {
    ui::Control* pControl = FindControl("receiver_name");
    if (pControl != nullptr) {
        pControl->SetAttribute("attribute_name", "attribute_value");
    }
}
```   
2. Each Event tag contains three attributes: `type`, `receiver`, `apply_attribute`, whose meanings are as follows:    
 - Event type (type)    
   The string form of the event type; see the `Available Event List` document below. This string value is finally converted to the event type value corresponding to `ui::EventType`.
 - Name of the target control (receiver)    
   Set the name of the target control through this attribute (corresponding to the name attribute of the target control). Through this name, find the interface of the target control. The several application forms of this attribute:    
   `receiver="name"`: Find the control by control name under the associated window (looked up via the `Window::FindControl(const DString& name)` function)    
   `receiver="./name"`: Find the child control within the current container (looked up via the `Box::FindSubControl(const DString& name)` function)    
   `receiver=""`: receiver is the control itself, no need to look up by name       
   `receiver="#window#"`: receiver is the window associated with the control; the `Window::SetAttribute` of the window supports relatively few attributes, so the functionality it can achieve is limited        
   The related parsing code can be referred to in the following function: `Control::OnApplyAttributeList`, located in the `duilib/Core/Control.cpp` file.    
   If receiver is multiple target controls, their names need to be separated by spaces.    
   
 - Apply attribute parameter (apply_attribute)    
   The form of this attribute parameter value is: `attribute_name=attribute_value`. The several application forms of this attribute:    
   `apply_attribute="child_halign='left'"`: will finally be converted to the call: `Control::SetAttribute("child_halign", "left");`    
   `apply_attribute="child_halign={left}"`: will finally be converted to the call: `Control::SetAttribute("child_halign", "left");`    
   In the examples above, using braces `{ or }` and using single quotes `' or '` are equivalent and can be mixed.    
   If `apply_attribute` contains multiple attributes, the different attributes need to be separated by spaces.    
   
## 3. Available Event List    
The available event list is defined in the `InitEventStringMap` function in the `duilib/Core/EventArgs.cpp` file; the details are as follows:    
| Event type | XML name 1 of the event | XML name 2 of the event|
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

In the list above, either "XML name 1 of the event" or "XML name 2 of the event" can be used in XML; both names are recognized.

> Note: the `kEventReportViewSubItemFilled` event has been removed (the old per-cell filled event fired too frequently and had a noticeable performance impact); the same functionality can be achieved with `kEventReportViewItemFilled` (`pEventData` is `ListCtrlItem*`; `pExtraData` is the `ListCtrlSubItem*` filled this time — `nullptr` for a whole-row fill, and pointing to the cell when `RefreshSubItem` refreshes a single cell; a cell can also be obtained from the item via `GetSubItem(columnIndex)`).

## 4. FAQ

### 4.1 The XML event does not respond

- Check that `type` is an event name listed in section 3; both CamelCase and snake_case are accepted.
- Check that the `receiver` control exists and that multiple targets are separated by spaces.
- Check that the trigger condition is met, for example the control is enabled and actually clicked.
- Check that the target control supports the attribute used in `apply_attribute`.

### 4.2 `receiver="#window#"` supports very few attributes

`Window::SetAttribute()` supports fewer attributes than controls. For complex window state changes, handle them in C++ instead of relying on XML events.

### 4.3 `Event` and `BubbledEvent` are mixed up

- `<Event>` is written inside the control that raises the event.
- `<BubbledEvent>` is written on a parent container to listen for events bubbled from children.
- For "click myself, change another control", prefer `<Event>`.

### 4.4 Attribute values contain spaces

`apply_attribute` uses spaces to separate attributes, so values containing spaces can be ambiguous. Prefer:

- Use `'value'` or `{value}` for simple values.
- Use C++ events for complex text.
- Escape XML attributes when necessary.

### 4.5 Do not put complex logic in XML

XML events are only for simple attribute changes. For conditions, data access, network requests, or navigation, bind events in C++ for easier debugging and maintenance.