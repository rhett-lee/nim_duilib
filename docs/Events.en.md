English | [简体中文](Events.md)

> Last synced: 2026-11-30

# Event Usage Guide

This guide explains the basic usage, parameters, binding methods, and common event categories of nim_duilib control events. The complete `kEvent*` list is in "Event Reference" at the end.

- For control attributes, see [Control.en.md](Control.en.md).
- For binding events directly in XML, see [XmlEvents.en.md](XmlEvents.en.md).
- For window-level messages (`kWindow*Msg`), see [Window.en.md](Window.en.md).

## Contents

- [0. Quick Start](#0-quick-start)
- [1. Event Arguments](#1-event-arguments)
- [2. Binding Methods](#2-binding-methods)
- [3. Common Event Categories](#3-common-event-categories)
- [4. FAQ](#4-faq)
- [5. Event Reference](#5-event-reference)

---

## 0. Quick Start

```cpp
auto* pButton = dynamic_cast<ui::Button*>(FindControl(_T("btn_ok")));
if (pButton != nullptr) {
    pButton->AttachClick([](const ui::EventArgs& args) {
        auto* pSender = args.GetSender();
        if (pSender != nullptr) {
            // Handle the click
        }
        return true;
    });
}
```

Common binding methods:

| Method | Purpose |
| :--- | :--- |
| `AttachClick()` | Click event; most common |
| `AttachEvent(kEventXxx, callback)` | Bind any event |
| `AttachAllEvents(callback)` | Receive all events from the control; filter with `args.eventType` |
| `AttachBubbledEvent(kEventXxx, callback)` | Listen for bubbled child events on a parent container |
| `DetachEvent(kEventXxx)` | Remove all callbacks for an event |
| `DetachEventByID(callbackID)` / `DetachEventByID(kEventXxx, callbackID)` | Remove callbacks by ID |

The callback signature is:

```cpp
bool callback(const ui::EventArgs& args);
```

Return `true` when the event is handled. The exact effect of returning `false` depends on the control implementation; do not rely on undefined behavior.

---

## 1. Event Arguments

`ui::EventArgs` is defined in [`duilib/Core/EventArgs.h`](../duilib/Core/EventArgs.h):

| Field | Type | Description |
| :--- | :--- | :--- |
| `eventType` | `ui::EventType` | Event type, such as `kEventClick` |
| `wParam` | `WPARAM` | Raw message parameter; meaning depends on the event |
| `lParam` | `LPARAM` | Raw message parameter; meaning depends on the event |
| `ptMouse` | `ui::UiPoint` | Mouse position in client coordinates |
| `vkCode` | `ui::VirtualKeyCode` | Associated virtual key code |
| `modifierKey` | `uint32_t` | Modifier flags such as Ctrl/Shift/Alt |
| `eventData` | `int32_t` | Integer event data |
| `pEventData` | `void*` | Pointer event data; type depends on the event |
| `pExtraData` | `void*` | Additional pointer data; type depends on the event |
| `GetSender()` | `ui::Control*` | Control that raised the event |

Notes:

- `ptMouse` uses client coordinates; call `ClientToScreen()` when screen coordinates are needed.
- `pEventData` / `pExtraData` are usually valid only during the callback; do not store the pointers.
- The meaning of `wParam` / `lParam` varies by event. Prefer the event table or control-specific wrappers.
- `GetSender()` may return `nullptr`; always check before use.

---

## 2. Binding Methods

### 2.1 Typed Helpers

Most controls provide semantic helpers:

```cpp
pButton->AttachClick(...);
pEdit->AttachReturn(...);
pListBox->AttachSelect(...);
```

These helpers are wrappers around `AttachEvent(kEventXxx, ...)` and improve readability.

### 2.2 Generic Interface

```cpp
pControl->AttachEvent(ui::kEventMouseEnter, [](const ui::EventArgs& args) {
    // Mouse entered
    return true;
});
```

### 2.3 Listening to All Events

```cpp
pControl->AttachAllEvents([](const ui::EventArgs& args) {
    if (args.eventType == ui::kEventClick) {
        // Click
    }
    return true;
});
```

`AttachAllEvents` receives many events. Use it only for debugging, logging, or cases that truly need centralized handling.

### 2.4 Bubbled Events on a Parent

```cpp
pParent->AttachBubbledEvent(ui::kEventClick, [](const ui::EventArgs& args) {
    // A child click bubbled up to the parent
    return true;
});
```

This is useful for handling a group of child controls uniformly. If both parent and child handle the event, avoid duplicate handling.

### 2.5 Binding in XML

```xml
<Button name="btn_ok" text="OK">
    <Event type="click" receiver="label_result"
           apply_attribute="text='Clicked'"/>
</Button>
```

XML events are suitable for simple attribute changes. Complex logic should stay in C++. See [XmlEvents.en.md](XmlEvents.en.md) for the full syntax.

---

## 3. Common Event Categories

| Category | Common events | Description |
| :--- | :--- | :--- |
| Lifecycle | `kEventAll`, `kEventDestroy` | Control creation/destruction |
| Mouse | `kEventMouseEnter`, `kEventMouseLeave`, `kEventMouseMove`, `kEventMouseWheel` | Mouse enter/leave, movement, wheel |
| Mouse buttons | `kEventMouseButtonDown`, `kEventMouseButtonUp`, `kEventMouseDoubleClick` | Left/right/middle down, up, double-click |
| Click | `kEventClick`, `kEventRClick`, `kEventContextMenu` | Left click, right click, context menu |
| Keyboard | `kEventKeyDown`, `kEventKeyUp`, `kEventChar` | Key down, key up, character input |
| Focus/IME | `kEventSetFocus`, `kEventKillFocus`, `kEventImeComposition` | Focus changes and IME composition |
| Window | `kEventWindowSize`, `kEventWindowMove`, `kEventWindowClose` | Size, position, and close of the containing window |
| Selection/check | `kEventSelect`, `kEventUnSelect`, `kEventCheck`, `kEventUnCheck`, `kEventTabSelect` | Lists, tabs, check boxes |
| Text/edit | `kEventTextChanged`, `kEventReturn`, `kEventEsc`, `kEventZoom` | Text changes, Enter, Esc, zoom |
| Scroll/layout | `kEventScrollPosChanged`, `kEventPosChanged`, `kEventSizeChanged` | Scroll position, position, and size changes |
| Drag/drop | `kEventDropEnter`, `kEventDropOver`, `kEventDropLeave`, `kEventDropData` | File/data drag and drop |
| Lists/tables | `kEventItemMouseEnter`, `kEventColumnWidthChanged`, `kEventCurrentCellChanged` | List items, table columns, current cell |
| Component-specific | `kEventPopoverOpenChanged`, `kEventUrlChanged`, `kEventTagAdded`, `kEventStepChanged` | Semantic events of individual controls |

See "Event Reference" at the end for the complete list.

---

## 4. FAQ

### 4.1 An event does not fire

- Check whether the control is `enabled` / `mouse_enabled`.
- Check whether the event is bound to the correct control object.
- Check whether another control or a `float` control covers the mouse area.
- If you use `AttachBubbledEvent`, check whether the event actually bubbles to that parent.

### 4.2 sender is null in the callback

- `GetSender()` may be null; always check.
- During destruction, the sender may already be invalid; use `IsSenderExpired()` when needed.

### 4.3 Storing `pEventData` from the callback

`pEventData` / `pExtraData` are usually valid only during the callback. Copy the data into your own object instead of storing the pointer.

### 4.4 Parent and child both handle the event

A child and its parent `AttachBubbledEvent` handler may both receive the same event. Return `true` in the child handler and avoid duplicate parent binding, or centralize handling in the parent and inspect `args.GetSender()`.

### 4.5 XML event does not work

- Check that `type` is a valid XML event name.
- Check that the `receiver` control exists.
- Check the `apply_attribute` attribute and value syntax.
- Move complex logic out of XML events and bind it in C++ instead.

---

## 5. Event Reference

Control events are defined in [`duilib/Core/EventArgs.h`](../duilib/Core/EventArgs.h) and [`duilib/duilib_defs.h`](../duilib/duilib_defs.h). The table below lists parameter meanings by event type. The interpretation of `wParam` / `lParam` follows the corresponding control implementation.

> Window-level events (`kWindow*Msg`, registered via `AttachWindowXxxMsg`) are documented in the "Event callbacks" section of [Window.en.md](Window.en.md). `kWindowActivatedMsg` / `kWindowDeactivatedMsg` have no `Attach` helper; applications observe them by overriding `OnWindowActiveChanged(bool)` or calling `Window::IsWindowActive()`.

| Event (eventType)           | Parameter (wParam)  | Parameter (lParam) | Parameter (ptMouse) | Parameter (vkCode) | Parameter (modifierKey) |Parameter (eventData) | Note     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventAll                  |     |     |     |     |       |     | No parameters; callbacks registered via `AttachAllEvents` receive all events |
|kEventDestroy              |     |     |     |     |       |     | No parameters; the last event fired when a control is destroyed |
|kEventKeyDown              |Original value|Original value|     |    Associated key  |  Key flag  |     |     |
|kEventKeyUp                |Original value|Original value |     |    Associated key  |  Key flag  |     |     |
|kEventChar                 |Original value|Original value|     |    Associated key  |  Key flag  |     |     |
|kEventMouseEnter           |     |     |Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseLeave           |     |     |Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseMove            |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseHover           |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseWheel           |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |  wheelDelta data |     |
|kEventMouseButtonDown      |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseButtonUp        |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseDoubleClick     |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseRButtonDown     |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseRButtonUp       |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseRDoubleClick    |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseMButtonDown     |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     | Middle mouse button pressed |
|kEventMouseMButtonUp       |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     | Middle mouse button released |
|kEventMouseMDoubleClick    |Original value|Original value|Client-area coordinates<br> of the mouse position   |     |  Key flag   |     | Middle mouse button double-clicked |
|kEventContextMenu          |     |Control*<br> The control at the mouse position| Client-area coordinates<br> of the mouse position    |     |       |     | If the user presses SHIFT+F10,<br> then ptMouse is (-1,-1) and lParam is 0 |
|kEventClick                |     |     |Client-area coordinates<br> of the mouse position   | Parameter (vkCode)   |  Key flag   | Old event type  | There are many possible parameters, need to detect  |
|kEventRClick               |     |     |Client-area coordinates<br> of the mouse position   |     |  Key flag   |     |     |
|kEventMouseClickChanged    |     |     |     |     |       |     | No parameters |
|kEventMouseClickEsc        |     |     |     |     |       |     | No parameters |

| Event (eventType)           | Parameter (wParam)  | Parameter (lParam) | Parameter (ptMouse) | Parameter (vkCode) | Parameter (modifierKey) |Parameter (eventData) | Note     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventSetFocus             |     |     |     |     |       |     | No parameters |
|kEventKillFocus            |     |Control*<br> The new focus control<br> or nullptr |     |     |       |     |     |
|kEventSetCursor            |     |     | Client-area<br> coordinates of the mouse   |     |       |     |   |
|kEventCaptureChanged       |     |     |     |     |       |     | No parameters; fired when the mouse capture state changes |
|kEventImeSetContext        |Original value|Original value|     |     |       |     | IME context message (WM_IME_SETCONTEXT) |
|kEventImeStartComposition  |     |     |     |     |       |     |No parameters|
|kEventImeComposition       |Original value|Original value|     |     |       |     | IME composition message (WM_IME_COMPOSITION) |
|kEventImeEndComposition    |     |     |     |     |       |     |No parameters|
|kEventWindowSetFocus       |     |     |     |     |       |     | No parameters; fired when the window of the current focus control gets focus |
|kEventWindowKillFocus      |     |     |     |     |       |     |No parameters |
|kEventWindowSize           |     |     |     |     |       |Window size change type:<br>WindowSizeType|     |
|kEventWindowMove           |     |     | Top-left corner<br> coordinates of the window    |     |       |     |     |
|kEventWindowPosChanged     |     |     |     |     |       |     | No parameters; fired to the current focus control after the window position changes |
|kEventWindowCreate         |     |     |     |     |       |     | No parameters; fired after the drop-down window of Combo/ComboButton/CheckCombo is created |
|kEventWindowClose          |0: normal close <br> 1: cancel close|     |     |     |       |     |     |
|kEventSelect               |ListBox/Combo: <br>New selected index | ListBox/Combo: <br>Old selected index|     |     |       |     | Other classes have no parameters |
|kEventUnSelect             |ListBox: <br>New selected index | ListBox:<br>Old selected index|     |     |       |     |  Other classes have no parameters   |
|kEventCheck                |     |     |     |     |       |     | No parameters |
|kEventUnCheck              |     |     |     |     |       |     | No parameters |
|kEventTabSelect            |New selected index | Old selected index|     |     |    |     |    |
|kEventTabClose             |Tab index|     |     |     |       |     | TabCtrl: fired when the close button is clicked or a tab is middle-clicked; only sends the close request and does not remove the tab (removal is done by the business layer in the callback) |
|kEventTabNew               |     |     |     |     |       |     | TabCtrl: fired when the "new tab" button is clicked; the tab is not created automatically |
|kEventExpand               |     |     |     |     |       |     | No parameters; fired after a Panel finishes expanding |
|kEventCollapse             |     |     |     |     |       |     | No parameters; fired after a Panel finishes collapsing |
|kEventPanelExpanding       |     |     |Client-area coordinates of the mouse |     | Key flags   |     | Fired before a Panel expands; returning false from the handler cancels the expand |
|kEventPanelCollapsing      |     |     |Client-area coordinates of the mouse |     | Key flags   |     | Fired before a Panel collapses; returning false from the handler cancels the collapse |
|kEventNavigationItemClick  |Selectable item index |     |     |     |       |     | Fired when a selectable NavigationView item is clicked; also fires when clicking the currently selected item |
|kEventNavigationSelectionChanged |New selected index | Old selected index |     |     |    |     | Fired when the NavigationView selection changes; Box::InvalidIndex when nothing is selected |
|kEventNavigationPaneToggling |Target state:<br>1=collapsed, 0=expanded |     |Client-area coordinates of the mouse |     | Key flags |     | Fired before the NavigationView pane collapses/expands; returning false from the handler cancels the toggle |
|kEventNavigationPaneToggled |Current state:<br>1=collapsed, 0=expanded |     |     |     |    |     | Fired after the NavigationView pane has collapsed/expanded |
|kEventTimelineItemClick  |Item index (0-based) |     |Client-area coordinates of the mouse |     | Key flags |     | Fired when a Timeline node is clicked |
|kEventTagAdded            |New tag index (0-based) |     |Client-area coordinates of the mouse |     | Key flags |     | Fired after a tag is added to TagInput |
|kEventTagRemoved          |Removed tag index (0-based) |     |Client-area coordinates of the mouse |     | Key flags |     | Fired before a tag is removed from TagInput; its text is still readable via GetTagText in the callback |
|kEventTagClick            |Tag index (0-based) |     |Client-area coordinates of the mouse |     | Key flags |     | Fired when the tag body (not the close button) in TagInput is clicked |
|kEventAutoCompleteSelect  |Selected item index within the current candidate list (0-based) |     |Client-area coordinates of the mouse |     | Key flags |     | Fired after a candidate in AutoComplete is chosen (mouse click or Enter); inline XML event name is `auto_complete_select` |
|kEventUrlChanged           |     |     |     |     |       |     | UrlBar: fired after the user submits a new URL (Enter or choosing a suggestion); no parameters; get the URL via UrlBar::GetUrl(); inline XML event name is `url_changed` |
|kEventUrlCancel            |     |     |     |     |       |     | UrlBar: fired after the user presses Esc to cancel editing and restore the committed URL; no parameters; inline XML event name is `url_cancel` |
|kEventUrlBarIconClick      |     |     |     |     |       |     | UrlBar: fired when the left security-status icon (lock/globe) is clicked; no parameters; inline XML event name is `url_bar_icon_click` |
|kEventUrlBarFavoriteClick  |     |     |     |     |       |     | UrlBar: fired after the favorite button on the far right toggles the favorite (not favorited/favorited) state; no parameters; read the current state with `IsFavorite()`; inline XML event name is `url_bar_favorite_click` |


| Event (eventType)           | Parameter (wParam)  | Parameter (lParam) | Parameter (ptMouse) | Parameter (vkCode) | Parameter (modifierKey) |Parameter (eventData) | Note     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventZoom                 | Scaling ratio numerator [0,64] | Scaling ratio denominator (0,64] |     |     |       |     | RichEdit: Ctrl + wheel: zoom function|
|kEventTextChanged          |     |     |     |     |       |     | No parameters |
|kEventTextLimit            |     |     |     |     |       |     | No parameters; RichEdit2: fired when the input text exceeds the limit_text limit and this modification is discarded |
|kEventSelChanged           |     |     |     |     |       |     | No parameters |
|kEventReturn               |     |     |     |     |       |     | No parameters    |
|kEventTab                  |     |     |     |     |       |     | No parameters   |
|kEventEsc                  |     |     |     |     |       |     | No parameters; fired when input controls such as RichEdit and AddressBar receive ESC |
|kEventLinkClick            | DString.c_str()<br> URL string    |     |     |     |       |     |     |
|kEventLinkHover            | DString.c_str()<br> URL string    |     |     |     |       |     | RichText: fired when the mouse enters a link (the pointer is only valid synchronously) |
|kEventLinkLeave            | DString.c_str()<br> URL string    |     |     |     |       |     | RichText: fired when the mouse leaves a link (the pointer is only valid synchronously) |
|kEventScrollPosChanged     | 0: cy unchanged<br> 1: cy changed   | 0: cx unchanged<br> 1: cx changed    |     |     |       |     |     |
|kEventValueChanged         |New value | Old value |     |     |       |     | Slider: fired when the value changes |
|kEventProgressCompleted    |     |     |     |     |       |     | Progress: fired once when the value reaches the completion endpoint (max forward, min countdown); no parameters |
|kEventPosChanged           |     |     |     |     |       |     | No parameters |
|kEventSizeChanged          |     |     |     |     |       |     | No parameters |
|kEventVisibleChanged       |New state (1=visible, 0=invisible)|     |     |     |       |     | No parameters |
|kEventStateChanged         | New state | Old state   |     |     |       |     | ControlStateType |
|kEventSelectColor          | Selected color |     |     |     |       |     | newColor.GetARGB() |
|kEventViewModeChanged      | New view mode:<br>0=month view<br>1=year view<br>2=decade view | Old view mode |     |     |       |     | Calendar: fired when the view mode changes |
|kEventDisplayDateChanged   |     |     |     |     |       |     | No parameters; Calendar: fired when the displayed date (year/month) changes |
|kEventTreeGridCheckChanged | TreeGridNode*<br>node whose check state changed | 0 (reserved) |     |     |       | TreeGridCheckValue*:<br>node and new check state | TreeGrid: fired when a node's check state changes |
|kEventPopoverOpenChanged   | 1=opened<br>0=closed | PopoverCloseReason:<br>reason for closing |     |     |       |     | Popover: fired when the popover opens or closes |
|kEventPopconfirmConfirm     |     |     |     |     |       |     | No parameters; Popconfirm: fired when the confirm button is clicked |
|kEventPopconfirmCancel      |     |     |     |     |       |     | No parameters; Popconfirm: fired when the cancel button is clicked |
|kEventSplitDragBegin       | Control*: <br>First control interface| Control*:<br>Second control interface|     |     |       |     | Split: fired when dragging the splitter starts; may be nullptr |
|kEventSplitDraged          | Control*: <br>First control interface| Control*:<br>Second control interface|     |     |       |     |  May be nullptr  |
|kEventSplitDragEnd         | Control*: <br>First control interface| Control*:<br>Second control interface|     |     |       |     | Split: fired when dragging the splitter ends; may be nullptr |
|kEventEnterEdit            | ListCtrlEditParam*:<br>Data entering edit state  |     |     |     |       |     | ListCtrl cell editing: fired when entering edit state (row-mode click-to-edit, or F2 in kCell mode which enters editing immediately); pEventData points to ListCtrlEditParam (row index / column ID / original text, etc.); the callback may cancel to prevent entering edit state; this event is also fired before `kEditCombo` pops up its candidate flyout (it may likewise be cancelled in the callback to prevent entering edit state) |
|kEventLeaveEdit            | ListCtrlEditParam*:<br>Data leaving edit state    |     |     |     |       |     | ListCtrl cell editing: fired when leaving edit state (Enter commit / focus-loss commit / Esc cancel); pEventData points to ListCtrlEditParam; on commit, invalid input (number/date columns) is discarded — no write-back and this event is NOT fired; after a successful Enter commit in kCell mode the current cell moves down one row, whereas in kRow mode committing a candidate neither moves the selected row nor sets a current cell nor scrolls the view (check msg.bCancelled in the callback to know whether it was cancelled) |
|kEventColumnWidthChanged   | Column ID (size_t)  | Related column ID (size_t),<br>may be Box::InvalidIndex |     |     |       |     | ListCtrl: a column width changed (triggered by dragging the header splitter, double-click auto-fit, or SetColumnWidth) |
|kEventColumnOrderChanged   |     |     |     |     |       |     | ListCtrl: the column display order changed (triggered when dragging the header to reorder columns); iterate with GetColumnId to get the new order |
|kEventColumnVisibleChanged | Column ID (size_t)  | New state (1 visible / 0 hidden) |     |     |       |     | ListCtrl: a column's show/hide state changed |
|kEventColumnSorted         | Column ID (size_t)  | New state (1 ascending / 0 descending) |     |     |       |     | ListCtrl: a column's sort state changed |
|kEventCurrentCellChanged   | Row display index (size_t) | Column ID (size_t) |     |     |       |     | ListCtrl: the current cell changed (cell selection mode) |
|kEventCellSelectionChanged | Number of selected areas (size_t) | 0 (reserved) |     |     |       | std::vector<ui::ListCtrlCellRange>*:<br>the list of selected areas (possibly multiple; nullptr when there is no selection) | ListCtrl: the cell selection area changed (a list of areas is used because discontiguous selection is supported; the pointer is nullptr and wParam is 0 when there is no valid selection) |
|kEventElementFilled        | Data item index<br>(0-based) | UI element index<br>(0-based) |     |     |       | Control*:<br>the filled element control | VirtualListBox: fired when an element has been filled; does not bubble to parent controls |
|kEventDataItemCountChanged | New data item count | Old data item count |     |     |       |     | ListCtrl: fired when the number of data items changes |
|kEventItemMouseEnter       | Data item index<br>(Box::InvalidIndex when invalid) | 0 (reserved) |Client-area coordinates<br> of the mouse position |     | Key flag |     | ListBox: fired when the mouse enters a data item; the sender is the ListBox |
|kEventItemMouseLeave       | Data item index<br>(Box::InvalidIndex when invalid) | 0 (reserved) |Client-area coordinates<br> of the mouse position |     | Key flag |     | ListBox: fired when the mouse leaves a data item; the sender is the ListBox |
|kEventSubItemMouseEnter    | Row (ListBox) index | Sub-item data index |Client-area coordinates<br> of the mouse position |     | Key flag | ListCtrlSubItem*:<br>the sub-item control | ListCtrl (Report view): fired when the mouse enters a sub-item |
|kEventSubItemMouseLeave    | Row (ListBox) index | Sub-item data index |Client-area coordinates<br> of the mouse position |     | Key flag | ListCtrlSubItem*:<br>the sub-item control | ListCtrl (Report view): fired when the mouse leaves a sub-item |
|kEventReportViewItemFilled | ListBox index | Element index |     |     |       | ListCtrlItem*:<br>nullptr when a whole row is filled | ListCtrl (Report view): fired when a whole row or a single cell has been filled |
|kEventListViewItemFilled   | ListBox index | Data item index |     |     |       | ListCtrlListViewItem*:<br>the filled list item | ListCtrl (ListView view): fired when a list item has been filled |
|kEventIconViewItemFilled   | ListBox index | Data item index |     |     |       | ListCtrlIconViewItem*:<br>the filled icon item | ListCtrl (IconView view): fired when an icon item has been filled |
|kEventViewTypeChanged      | New view type | Old view type |     |     |       | Control*:<br>the current view pointer | ListCtrl: fired when the view type is switched |
|kEventViewPosChanged       |     |     |     |     |       | Control*:<br>the current view pointer | ListCtrl: fired when the view position changes |
|kEventViewSizeChanged      |     |     |     |     |       | Control*:<br>the current view pointer | ListCtrl: fired when the view size changes |

| Event (eventType)           | Parameter (wParam)  | Parameter (lParam) | Parameter (ptMouse) | Parameter (vkCode) | Parameter (modifierKey) |Parameter (eventData) | Note     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventPathChanged          |     |     |     |     |       |     |  No parameters   |
|kEventPathClick            |     |     |     |     |       |     |  No parameters   |
|kEventDropEnter            | ControlDropType|When wParam is kControlDropTypeWindows,<br> lParam is a pointer to ControlDropData_Windows|     |     |       |     |  No parameters   |
|kEventDropOver             | ControlDropType|When wParam is kControlDropTypeWindows,<br> lParam is a pointer to ControlDropData_Windows|     |     |       |     |  No parameters   |
|kEventDropLeave            |     |     |     |     |       |     |  No parameters   |
|kEventDropData             | ControlDropType | When wParam is kControlDropTypeWindows,<br> lParam is a pointer to ControlDropData_Windows; <br>When wParam is kControlDropTypeSDL,<br> lParam is a pointer to ControlDropData_SDL|     |     |       |     |  No parameters   |
|kEventImageAnimationStart  | wParam is a data pointer: ui::ImageAnimationStatus*|     |     |     |       |     |  No parameters   |
|kEventImageAnimationPlayFrame  | wParam is a data pointer: ui::ImageAnimationStatus*|     |     |     |       |     |  No parameters   |
|kEventImageAnimationStop   | wParam is a data pointer: ui::ImageAnimationStatus*|     |     |     |       |     |  No parameters   |
|kEventLoadingStart         | wParam is a data pointer: ui::ControlLoadingStatus*|     |     |     |       |     |  No parameters   |
|kEventLoading              | wParam is a data pointer: ui::ControlLoadingStatus*|     |     |     |       |     |  No parameters   |
|kEventLoadingStop          | wParam is a data pointer: ui::ControlLoadingStatus*|     |     |     |       |     |  No parameters   |
|kEventImageLoad            | wParam is a data pointer: ui::ImageDecodeResult*   |     |     |     |       |     |  No parameters   |
|kEventImageDecode          | wParam is a data pointer: ui::ImageDecodeResult*   |     |     |     |       |     |  No parameters   |
|kEventNone                 |     |     |     |     |       |     | No parameters; invalid event value (internal boundary value) |
|kEventKeyBegin             |     |     |     |     |       |     | No parameters; start of the key event range (internal boundary value) |
|kEventKeyEnd               |     |     |     |     |       |     | No parameters; end of the key event range (internal boundary value) |
|kEventMouseBegin           |     |     |     |     |       |     | No parameters; start of the mouse event range (internal boundary value) |
|kEventMouseEnd             |     |     |     |     |       |     | No parameters; end of the mouse event range (internal boundary value) |
|kEventLast                 |     |     |     |     |       |     |  No parameters   |
