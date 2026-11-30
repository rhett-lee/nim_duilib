简体中文 | [English](Events.en.md)

# 事件使用指南

本文说明 nim_duilib 控件事件的基本用法、事件参数、绑定方式和常用事件分类。完整的 `kEvent*` 列表放在文末“事件参考”中。

- 控件属性见 [Control.md](Control.md)。
- 在 XML 中直接绑定事件见 [XmlEvents.md](XmlEvents.md)。
- 窗口级消息（`kWindow*Msg`）见 [Window.md](Window.md)。

## 目录

- [0. 快速开始](#0-快速开始)
- [1. 事件参数](#1-事件参数)
- [2. 绑定方式](#2-绑定方式)
- [3. 常用事件分类](#3-常用事件分类)
- [4. 常见问题](#4-常见问题)
- [5. 事件参考](#5-事件参考)

---

## 0. 快速开始

```cpp
auto* pButton = dynamic_cast<ui::Button*>(FindControl(_T("btn_ok")));
if (pButton != nullptr) {
    pButton->AttachClick([](const ui::EventArgs& args) {
        auto* pSender = args.GetSender();
        if (pSender != nullptr) {
            // 处理点击
        }
        return true;
    });
}
```

常用绑定接口：

| 接口 | 用途 |
| :--- | :--- |
| `AttachClick()` | 点击事件，最常用 |
| `AttachEvent(kEventXxx, callback)` | 绑定任意事件 |
| `AttachAllEvents(callback)` | 接收该控件的所有事件；回调中用 `args.eventType` 过滤 |
| `AttachBubbledEvent(kEventXxx, callback)` | 在父容器上监听子控件冒泡上来的事件 |
| `DetachEvent(kEventXxx)` | 解除指定事件的全部回调 |
| `DetachEventByID(callbackID)` / `DetachEventByID(kEventXxx, callbackID)` | 按回调 ID 解除绑定 |

回调签名为：

```cpp
bool callback(const ui::EventArgs& args);
```

通常返回 `true` 表示已处理。返回 `false` 时事件是否继续传递由具体控件实现决定，业务代码不要依赖未定义行为。

---

## 1. 事件参数

`ui::EventArgs` 定义在 [`duilib/Core/EventArgs.h`](../duilib/Core/EventArgs.h)：

| 字段 | 类型 | 说明 |
| :--- | :--- | :--- |
| `eventType` | `ui::EventType` | 事件类型，如 `kEventClick` |
| `wParam` | `WPARAM` | 原始消息参数；具体含义见事件表 |
| `lParam` | `LPARAM` | 原始消息参数；具体含义见事件表 |
| `ptMouse` | `ui::UiPoint` | 鼠标位置，客户区坐标 |
| `vkCode` | `ui::VirtualKeyCode` | 关联的虚拟键码 |
| `modifierKey` | `uint32_t` | 按键标志，如 Ctrl/Shift/Alt |
| `eventData` | `int32_t` | 事件关联的整型数据 |
| `pEventData` | `void*` | 事件关联的指针数据，类型由事件决定 |
| `pExtraData` | `void*` | 附加指针数据，类型由事件决定 |
| `GetSender()` | `ui::Control*` | 触发事件的控件 |

注意：

- `ptMouse` 是客户区坐标，需要屏幕坐标时调用 `ClientToScreen()`。
- `pEventData` / `pExtraData` 的生命周期通常只在回调期间有效，不要保存指针。
- `wParam` / `lParam` 的含义随事件变化，优先使用事件表或控件提供的封装接口。
- `GetSender()` 可能返回 `nullptr`，使用前应判空。

---

## 2. 绑定方式

### 2.1 使用封装接口

大多数控件提供语义化封装：

```cpp
pButton->AttachClick(...);
pEdit->AttachReturn(...);
pListBox->AttachSelect(...);
```

封装接口内部仍然是 `AttachEvent(kEventXxx, ...)`，可读性更好。

### 2.2 使用通用接口

```cpp
pControl->AttachEvent(ui::kEventMouseEnter, [](const ui::EventArgs& args) {
    // 鼠标进入
    return true;
});
```

### 2.3 监听所有事件

```cpp
pControl->AttachAllEvents([](const ui::EventArgs& args) {
    if (args.eventType == ui::kEventClick) {
        // 点击
    }
    return true;
});
```

`AttachAllEvents` 会收到大量事件，只建议用于调试、日志或确实需要统一处理的场景。

### 2.4 父容器监听冒泡事件

```cpp
pParent->AttachBubbledEvent(ui::kEventClick, [](const ui::EventArgs& args) {
    // 子控件点击事件冒泡到父容器
    return true;
});
```

适合统一处理一组子控件的点击、选择等事件；如果父子都需要处理，注意避免重复处理。

### 2.5 XML 中直接绑定

```xml
<Button name="btn_ok" text="OK">
    <Event type="click" receiver="label_result"
           apply_attribute="text='Clicked'"/>
</Button>
```

XML 事件适合简单的属性修改；复杂业务逻辑仍建议在 C++ 中绑定。完整语法见 [XmlEvents.md](XmlEvents.md)。

---

## 3. 常用事件分类

| 分类 | 常用事件 | 说明 |
| :--- | :--- | :--- |
| 生命周期 | `kEventAll`、`kEventDestroy` | 控件创建后/销毁时 |
| 鼠标 | `kEventMouseEnter`、`kEventMouseLeave`、`kEventMouseMove`、`kEventMouseWheel` | 鼠标进出、移动、滚轮 |
| 鼠标按键 | `kEventMouseButtonDown`、`kEventMouseButtonUp`、`kEventMouseDoubleClick` | 左/右/中键按下、抬起、双击 |
| 点击 | `kEventClick`、`kEventRClick`、`kEventContextMenu` | 左键点击、右键点击、上下文菜单 |
| 键盘 | `kEventKeyDown`、`kEventKeyUp`、`kEventChar` | 键盘按下、抬起、字符输入 |
| 焦点/输入法 | `kEventSetFocus`、`kEventKillFocus`、`kEventImeComposition` | 焦点变化、输入法组合 |
| 窗口 | `kEventWindowSize`、`kEventWindowMove`、`kEventWindowClose` | 控件所在窗口的尺寸、位置、关闭 |
| 选择/勾选 | `kEventSelect`、`kEventUnSelect`、`kEventCheck`、`kEventUnCheck`、`kEventTabSelect` | 列表、页签、复选框等 |
| 文本/编辑 | `kEventTextChanged`、`kEventReturn`、`kEventEsc`、`kEventZoom` | 文本变化、回车、Esc、缩放 |
| 滚动/布局 | `kEventScrollPosChanged`、`kEventPosChanged`、`kEventSizeChanged` | 滚动位置、位置、尺寸变化 |
| 拖放 | `kEventDropEnter`、`kEventDropOver`、`kEventDropLeave`、`kEventDropData` | 文件/数据拖放 |
| 列表/表格 | `kEventItemMouseEnter`、`kEventColumnWidthChanged`、`kEventCurrentCellChanged` | 列表项、表格列、当前单元格 |
| 组件专用 | `kEventPopoverOpenChanged`、`kEventUrlChanged`、`kEventTagAdded`、`kEventStepChanged` | 各控件自己的语义事件 |

完整列表见文末“事件参考”。

---

## 4. 常见问题

### 4.1 事件没有触发

- 检查控件是否 `enabled` / `mouse_enabled`。
- 检查事件是否绑定到了正确的控件对象。
- 检查鼠标事件是否被上层控件或 `float` 控件遮挡。
- 检查是否使用 `AttachBubbledEvent` 但事件没有冒泡到该父容器。

### 4.2 回调中 sender 为空

- `GetSender()` 可能为空；使用前判空。
- 控件销毁过程中收到的事件，sender 可能已失效，可用 `IsSenderExpired()` 判断。

### 4.3 回调中保存了 `pEventData`

`pEventData` / `pExtraData` 通常只在回调期间有效。需要保留数据时，应复制到自己的对象中，而不是保存指针。

### 4.4 父子控件重复处理

子控件和父容器的 `AttachBubbledEvent` 都可能收到同一事件。可以在子控件回调中返回 `true` 并避免父容器重复绑定，或在父容器中统一判断 `args.GetSender()`。

### 4.5 XML 事件不生效

- 检查 `type` 名称是否在 XML 事件列表中。
- 检查 `receiver` 名称是否存在。
- 检查 `apply_attribute` 的属性和值格式。
- 复杂逻辑不要写在 XML 事件中，改用 C++ 绑定。

---

## 5. 事件参考

控件事件定义在 [`duilib/Core/EventArgs.h`](../duilib/Core/EventArgs.h) 和 [`duilib/duilib_defs.h`](../duilib/duilib_defs.h)。下表按事件类型列出参数含义；`wParam` / `lParam` 的解释以对应控件实现为准。

> 窗口级事件（`kWindow*Msg`，通过 `AttachWindowXxxMsg` 注册）见 [Window.md](Window.md) 的“事件回调”一节；其中 `kWindowActivatedMsg` / `kWindowDeactivatedMsg` 没有 `Attach` 封装，应用层通过重写 `OnWindowActiveChanged(bool)` 或调用 `Window::IsWindowActive()` 处理。

| 事件(eventType)           | 参数(wParam)  | 参数(lParam) | 参数(ptMouse) | 参数(vkCode) | 参数(modifierKey) |参数(eventData) | 备注     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventAll                  |     |     |     |     |       |     | 无参数；通过`AttachAllEvents`注册的回调可收到所有事件 |
|kEventDestroy              |     |     |     |     |       |     | 无参数；控件销毁时派发的最后一条事件 |
|kEventKeyDown              |原始值|原始值|     |   关联的按键  |  按键标志  |     |     |
|kEventKeyUp                |原始值|原始值 |     |   关联的按键  |  按键标志  |     |     |
|kEventChar                 |原始值|原始值|     |   关联的按键  |  按键标志  |     |     |
|kEventMouseEnter           |     |     |鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseLeave           |     |     |鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseMove            |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseHover           |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseWheel           |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |  wheelDelta数据 |     |
|kEventMouseButtonDown      |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseButtonUp        |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseDoubleClick     |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseRButtonDown     |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseRButtonUp       |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseRDoubleClick    |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseMButtonDown     |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     | 鼠标中键按下 |
|kEventMouseMButtonUp       |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     | 鼠标中键抬起 |
|kEventMouseMDoubleClick    |原始值|原始值|鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     | 鼠标中键双击 |
|kEventContextMenu          |     |Control*<br> 鼠标所在位置的控件| 鼠标所在位置<br>的客户区坐标    |     |       |     | 如果用户键入 SHIFT+F10，<br> 则ptMouse为(-1,-1)，lParam为0 |
|kEventClick                |     |     |鼠标所在位置<br>的客户区坐标   | 参数(vkCode)   | 按键标志   | 旧的事件类型  | 参数可能性较多，需要检测  |
|kEventRClick               |     |     |鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     |     |
|kEventMouseClickChanged    |     |     |     |     |       |     | 无参数 |
|kEventMouseClickEsc        |     |     |     |     |       |     | 无参数 |

| 事件(eventType)           | 参数(wParam)  | 参数(lParam) | 参数(ptMouse) | 参数(vkCode) | 参数(modifierKey) |参数(eventData) | 备注     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventSetFocus             |     |     |     |     |       |     | 无参数 |
|kEventKillFocus            |     |Control*<br> 新的焦点控件<br>或者为nullptr |     |     |       |     |     |
|kEventSetCursor            |     |     | 鼠标的<br>客户区坐标   |     |       |     |   |
|kEventCaptureChanged       |     |     |     |     |       |     | 无参数；鼠标捕获状态发生变化时派发 |
|kEventImeSetContext        |原始值|原始值|     |     |       |     | 输入法上下文消息（WM_IME_SETCONTEXT） |
|kEventImeStartComposition  |     |     |     |     |       |     |无参数|
|kEventImeComposition       |原始值|原始值|     |     |       |     | 输入法组合消息（WM_IME_COMPOSITION） |
|kEventImeEndComposition    |     |     |     |     |       |     |无参数|
|kEventWindowSetFocus       |     |     |     |     |       |     | 无参数；当前焦点控件所在窗口获得焦点时派发 |
|kEventWindowKillFocus      |     |     |     |     |       |     |无参数 |
|kEventWindowSize           |     |     |     |     |       |窗口大小变化类型：<br>WindowSizeType|     |
|kEventWindowMove           |     |     | 窗口的<br>左上角坐标    |     |       |     |     |
|kEventWindowPosChanged     |     |     |     |     |       |     | 无参数；窗口位置变化后，向当前焦点控件派发 |
|kEventWindowCreate         |     |     |     |     |       |     | 无参数；Combo/ComboButton/CheckCombo的下拉窗口创建完成后派发 |
|kEventWindowClose          |0: 正常关闭 <br> 1: 取消关闭|     |     |     |       |     |     |
|kEventSelect               |ListBox/Combo: <br>新选择的索引号 | ListBox/Combo: <br>旧选项择索引号|     |     |       |     | 其他类无参数 |
|kEventUnSelect             |ListBox: <br>新选择的索引号 | ListBox：<br>旧选项择索引号|     |     |       |     |  其他类无参数   |
|kEventCheck                |     |     |     |     |       |     | 无参数 |
|kEventUnCheck              |     |     |     |     |       |     | 无参数 |
|kEventTabSelect            |新选择的索引号 | 旧选项择索引号|     |     |    |     |    |
|kEventTabClose             |标签索引号|     |     |     |       |     | TabCtrl：点击关闭按钮或鼠标中键点击标签时触发；只发送关闭请求，不删除标签（删除由业务层在事件回调中完成） |
|kEventTabNew               |     |     |     |     |       |     | TabCtrl：点击"新建标签"按钮时触发；不会自动创建标签 |
|kEventExpand               |     |     |     |     |       |     | 无参数；Panel面板展开完成后触发 |
|kEventCollapse             |     |     |     |     |       |     | 无参数；Panel面板折叠完成后触发 |
|kEventPanelExpanding       |     |     |鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     | Panel面板即将展开时触发，事件回调返回false可取消本次展开 |
|kEventPanelCollapsing      |     |     |鼠标所在位置<br>的客户区坐标   |     | 按键标志   |     | Panel面板即将折叠时触发，事件回调返回false可取消本次折叠 |
|kEventNavigationItemClick  |可选项序号 |     |     |     |       |     | NavigationView点击可选择导航项时触发，重复点击已选中项也会触发 |
|kEventNavigationSelectionChanged |新选择的索引号 | 旧选择的索引号 |     |     |    |     | NavigationView选中项发生变化时触发，无选中时为Box::InvalidIndex |
|kEventNavigationPaneToggling |目标状态：<br>1=收起，0=展开 |     |鼠标所在位置<br>的客户区坐标 |     | 按键标志 |     | NavigationView窗格即将收起/展开时触发，事件回调返回false可取消本次切换 |
|kEventNavigationPaneToggled |当前状态：<br>1=收起，0=展开 |     |     |     |    |     | NavigationView窗格收起/展开完成时触发 |
|kEventTimelineItemClick  |节点序号（从0开始）|     |鼠标所在位置<br>的客户区坐标 |     | 按键标志 |     | Timeline点击节点时触发 |
|kEventTagAdded            |新标签序号（从0开始）|     |鼠标所在位置<br>的客户区坐标 |     | 按键标志 |     | TagInput新增标签后触发 |
|kEventTagRemoved          |被删除标签序号（从0开始）|     |鼠标所在位置<br>的客户区坐标 |     | 按键标志 |     | TagInput删除标签前触发，回调中仍可通过GetTagText读取该标签文本 |
|kEventTagClick            |标签序号（从0开始）|     |鼠标所在位置<br>的客户区坐标   |     | 按键标志 |     | TagInput点击标签正文区域（非关闭按钮）时触发 |
|kEventAutoCompleteSelect  |选中项在当前候选列表中的序号（从0开始）|     |鼠标所在位置<br>的客户区坐标   |     | 按键标志 |     | AutoComplete选中候选项（鼠标点击或键盘回车）后触发，XML内联事件名为auto_complete_select |
|kEventUrlChanged           |     |     |     |     |       |     | UrlBar提交新网址（回车或选中联想项）后触发，无参数；网址通过UrlBar::GetUrl()获取，XML内联事件名为url_changed |
|kEventUrlCancel            |     |     |     |     |       |     | UrlBar按Esc取消编辑、恢复为已提交网址后触发，无参数，XML内联事件名为url_cancel |
|kEventUrlBarIconClick      |     |     |     |     |       |     | UrlBar点击左侧安全状态图标（锁/地球）时触发，无参数，XML内联事件名为url_bar_icon_click |
|kEventUrlBarFavoriteClick  |     |     |     |     |       |     | UrlBar点击最右侧收藏按钮切换收藏（未收藏/已收藏）状态后触发，无参数，当前状态用IsFavorite()获取，XML内联事件名为url_bar_favorite_click |


| 事件(eventType)           | 参数(wParam)  | 参数(lParam) | 参数(ptMouse) | 参数(vkCode) | 参数(modifierKey) |参数(eventData) | 备注     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventZoom                 | 按缩放比例分子[0,64] | 按缩放比例分母(0,64] |     |     |       |     | RichEdit: Ctrl + 滚轮：缩放功能|
|kEventTextChanged          |     |     |     |     |       |     | 无参数 |
|kEventTextLimit            |     |     |     |     |       |     | 无参数；RichEdit2：输入文本超过limit_text限制、本次修改被丢弃时触发 |
|kEventSelChanged           |     |     |     |     |       |     | 无参数 |
|kEventReturn               |     |     |     |     |       |     | 无参数    |
|kEventTab                  |     |     |     |     |       |     | 无参数   |
|kEventEsc                  |     |     |     |     |       |     | 无参数；RichEdit、AddressBar等输入类控件收到ESC键时派发 |
|kEventLinkClick            | DString.c_str()<br> URL字符串    |     |     |     |       |     |     |
|kEventLinkHover            | DString.c_str()<br> URL字符串    |     |     |     |       |     | RichText类：鼠标进入链接时触发（指针仅同步有效）|
|kEventLinkLeave            | DString.c_str()<br> URL字符串    |     |     |     |       |     | RichText类：鼠标离开链接时触发（指针仅同步有效）|
|kEventScrollPosChanged     | 0: cy无变化<br> 1: cy有变化   | 0: cx无变化<br> 1: cx有变化    |     |     |       |     |     |
|kEventValueChanged         |新值 | 旧值 |     |     |       |     | Slider类：值发生变化时触发 |
|kEventProgressCompleted    |     |     |     |     |       |     | Progress类：进度值到达完成端点（正向到max、倒数到min）时触发一次，无参数 |
|kEventPosChanged           |     |     |     |     |       |     | 无参数 |
|kEventSizeChanged          |     |     |     |     |       |     | 无参数 |
|kEventVisibleChanged       |新状态（1可见/0不可见）|     |     |     |       |     | 无参数 |
|kEventStateChanged         | 新状态 | 旧状态   |     |     |       |     | ControlStateType |
|kEventSelectColor          | 所选颜色 |     |     |     |       |     | newColor.GetARGB() |
|kEventViewModeChanged      | 新的视图模式：<br>0=月视图<br>1=年视图<br>2=十年视图 | 旧的视图模式 |     |     |       |     | Calendar：视图模式变化时派发 |
|kEventDisplayDateChanged   |     |     |     |     |       |     | 无参数；Calendar：显示的日期（年月）变化时派发 |
|kEventTreeGridCheckChanged | TreeGridNode*<br>复选状态变化的节点 | 0（保留） |     |     |       | TreeGridCheckValue*：<br>节点与新复选状态 | TreeGrid：节点复选状态变化时派发 |
|kEventPopoverOpenChanged   | 1=打开<br>0=关闭 | PopoverCloseReason：<br>关闭原因 |     |     |       |     | Popover：浮层打开/关闭时派发 |
|kEventPopconfirmConfirm     |     |     |     |     |       |     | 无参数；Popconfirm：点击确认按钮时派发 |
|kEventPopconfirmCancel      |     |     |     |     |       |     | 无参数；Popconfirm：点击取消按钮时派发 |
|kEventSplitDragBegin       | Control*: <br>第1个控件接口| Control*:<br>第2个控件接口|     |     |       |     | Split：开始拖动分割条时派发；可能是nullptr |
|kEventSplitDraged          | Control*: <br>第1个控件接口| Control*:<br>第2个控件接口|     |     |       |     |  可能是nullptr  |
|kEventSplitDragEnd         | Control*: <br>第1个控件接口| Control*:<br>第2个控件接口|     |     |       |     | Split：结束拖动分割条时派发；可能是nullptr |
|kEventEnterEdit            | ListCtrlEditParam*:<br>进入编辑状态的数据  |     |     |     |       |     | ListCtrl 单元格编辑：进入编辑状态时派发（行模式单击进入编辑、kCell 模式按 F2 立即进入编辑）；pEventData 指向 ListCtrlEditParam（行索引 / 列ID / 原文本等）；可在此回调中否决（cancel）以阻止进入编辑；kEditCombo 弹出候选浮层前也会派发本事件（同样可在此回调中 cancel 阻止进入编辑） |
|kEventLeaveEdit            | ListCtrlEditParam*:<br>离开编辑状态的数据    |     |     |     |       |     | ListCtrl 单元格编辑：离开编辑状态时派发（Enter 提交 / 失焦提交 / Esc 取消）；pEventData 指向 ListCtrlEditParam；提交时若输入不合法（数值/日期列）则不派发本事件且不写回数据；Enter 提交成功后 kCell 模式当前格下移一行、kRow 行模式提交候选不移动选中行/不设置当前格/不滚动视图（应用可在事件回调的 bCancelled 上判断是否被取消） |
|kEventColumnWidthChanged   | 列ID(size_t)  | 关联的另一个列ID(size_t)，<br>可能为Box::InvalidIndex |     |     |       |     | ListCtrl: 列的宽度发生变化（拖动表头分割条、双击自适应或调用SetColumnWidth时触发） |
|kEventColumnOrderChanged   |     |     |     |     |       |     | ListCtrl: 列的显示顺序发生变化（拖动表头调整列顺序时触发），可通过GetColumnId遍历获取最新顺序 |
|kEventColumnVisibleChanged | 列ID(size_t)  | 新状态(1显示/0隐藏) |     |     |       |     | ListCtrl: 列的显示/隐藏状态发生变化 |
|kEventColumnSorted         | 列ID(size_t)  | 新状态(1升序/0降序) |     |     |       |     | ListCtrl: 列的排序状态发生变化 |
|kEventCurrentCellChanged   | 行的显示索引(size_t) | 列ID(size_t) |     |     |       |     | ListCtrl: 当前单元格发生变化（单元格选择模式） |
|kEventCellSelectionChanged | 选中区域个数(size_t) | 0（保留） |     |     |       | std::vector<ui::ListCtrlCellRange>*:<br>选中的区域列表（可能多项；无选择时为 nullptr） | ListCtrl: 单元格的选择区域发生变化（支持不连续选择，故为区域列表；无有效选择时该指针为 nullptr，wParam 为 0） |
|kEventElementFilled        | 数据项索引<br>（从0开始） | UI元素索引<br>（从0开始） |     |     |       | Control*:<br>填充的元素控件 | VirtualListBox：元素填充完成时派发；不支持冒泡到父控件 |
|kEventDataItemCountChanged | 新的数据项个数 | 旧的数据项个数 |     |     |       |     | ListCtrl：数据项个数变化时派发 |
|kEventItemMouseEnter       | 数据项索引<br>（无效时为Box::InvalidIndex） | 0（保留） |鼠标所在位置<br>的客户区坐标 |     | 按键标志 |     | ListBox：鼠标进入某个数据项时派发，sender为ListBox |
|kEventItemMouseLeave       | 数据项索引<br>（无效时为Box::InvalidIndex） | 0（保留） |鼠标所在位置<br>的客户区坐标 |     | 按键标志 |     | ListBox：鼠标离开某个数据项时派发，sender为ListBox |
|kEventSubItemMouseEnter    | 行(ListBox)索引 | 子项数据索引 |鼠标所在位置<br>的客户区坐标 |     | 按键标志 | ListCtrlSubItem*:<br>子项控件 | ListCtrl（Report视图）：鼠标进入某个子项时派发 |
|kEventSubItemMouseLeave    | 行(ListBox)索引 | 子项数据索引 |鼠标所在位置<br>的客户区坐标 |     | 按键标志 | ListCtrlSubItem*:<br>子项控件 | ListCtrl（Report视图）：鼠标离开某个子项时派发 |
|kEventReportViewItemFilled | ListBox索引 | 元素索引 |     |     |       | ListCtrlItem*:<br>整行填充时为nullptr | ListCtrl（Report视图）：整行或单个单元格填充完成时派发 |
|kEventListViewItemFilled   | ListBox索引 | 数据项索引 |     |     |       | ListCtrlListViewItem*:<br>填充的列表项 | ListCtrl（ListView视图）：列表项填充完成时派发 |
|kEventIconViewItemFilled   | ListBox索引 | 数据项索引 |     |     |       | ListCtrlIconViewItem*:<br>填充的图标项 | ListCtrl（IconView视图）：图标项填充完成时派发 |
|kEventViewTypeChanged      | 新的视图类型 | 旧的视图类型 |     |     |       | Control*:<br>当前视图指针 | ListCtrl：视图类型切换时派发 |
|kEventViewPosChanged       |     |     |     |     |       | Control*:<br>当前视图指针 | ListCtrl：视图的位置变化时派发 |
|kEventViewSizeChanged      |     |     |     |     |       | Control*:<br>当前视图指针 | ListCtrl：视图的大小变化时派发 |

| 事件(eventType)           | 参数(wParam)  | 参数(lParam) | 参数(ptMouse) | 参数(vkCode) | 参数(modifierKey) |参数(eventData) | 备注     |
| :---                      | :---          | :---         |:---           |:---          |:---               |:---            |:---      |
|kEventPathChanged          |     |     |     |     |       |     |  无参数   |
|kEventPathClick            |     |     |     |     |       |     |  无参数   |
|kEventDropEnter            | ControlDropType|当wParam为kControlDropTypeWindows时，<br>lParam是ControlDropData_Windows的指针|     |     |       |     |  无参数   |
|kEventDropOver             | ControlDropType|当wParam为kControlDropTypeWindows时，<br>lParam是ControlDropData_Windows的指针|     |     |       |     |  无参数   |
|kEventDropLeave            |     |     |     |     |       |     |  无参数   |
|kEventDropData             | ControlDropType | 当wParam为kControlDropTypeWindows时，<br>lParam是ControlDropData_Windows的指针; <br>当wParam为kControlDropTypeSDL时，<br>lParam是ControlDropData_SDL的指针|     |     |       |     |  无参数   |
|kEventImageAnimationStart  | wParam 为数据指针：ui::ImageAnimationStatus*|     |     |     |       |     |  无参数   |
|kEventImageAnimationPlayFrame  | wParam 为数据指针：ui::ImageAnimationStatus*|     |     |     |       |     |  无参数   |
|kEventImageAnimationStop   | wParam 为数据指针：ui::ImageAnimationStatus*|     |     |     |       |     |  无参数   |
|kEventLoadingStart         | wParam 为数据指针：ui::ControlLoadingStatus*|     |     |     |       |     |  无参数   |
|kEventLoading              | wParam 为数据指针：ui::ControlLoadingStatus*|     |     |     |       |     |  无参数   |
|kEventLoadingStop          | wParam 为数据指针：ui::ControlLoadingStatus*|     |     |     |       |     |  无参数   |
|kEventImageLoad            | wParam 为数据指针：ui::ImageDecodeResult*   |     |     |     |       |     |  无参数   |
|kEventImageDecode          | wParam 为数据指针：ui::ImageDecodeResult*   |     |     |     |       |     |  无参数   |
|kEventNone                 |     |     |     |     |       |     | 无参数；无效事件值（内部边界值） |
|kEventKeyBegin             |     |     |     |     |       |     | 无参数；键盘事件区间的起始值（内部边界值） |
|kEventKeyEnd               |     |     |     |     |       |     | 无参数；键盘事件区间的结束值（内部边界值） |
|kEventMouseBegin           |     |     |     |     |       |     | 无参数；鼠标事件区间的起始值（内部边界值） |
|kEventMouseEnd             |     |     |     |     |       |     | 无参数；鼠标事件区间的结束值（内部边界值） |
|kEventLast                 |     |     |     |     |       |     |  无参数   |
