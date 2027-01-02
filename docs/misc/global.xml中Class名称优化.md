> 状态：**已完成**（2026-11-30）。第一/二/三组共 42 个类已按建议重命名；仅 `main` 分支已发布的旧名保留 Alias，未发布的临时类名别名已精简删除；复核阶段另补充修复 4 个遗漏类名（见第七节）；`switch` 采用注释说明方案；`list` / `menu` 经评估保持原名。详细执行记录见 [global.xml注释精简与Global文档重写计划.md](./global.xml注释精简与Global文档重写计划.md) 的 2026-11-30 条目。

## 总体判断
`global.xml` 目前有 244 个 Class，基本保持小写蛇形命名，分组也清晰。主要问题不是“难看”，而是 同类命名规则不统一、个别名称语义缺失 ，后续维护和查找成本较高。

## 一、语义不清，建议优先改（已完成，2026-11-29）
当前类名	实际问题	建议
simple / simple_border / simple_border_bottom / prompt	都是 RichEdit 样式，却使用全局泛化名，脱离上下文无法判断用途	rich_edit_simple / rich_edit_simple_border / rich_edit_simple_border_bottom / rich_edit_prompt
option_default / option_small	实际是单选框样式，“option”不能表达控件类型	radio_default / radio_small（或按外观 radio_circle / radio_square_small）
checkbox_toggle_1 / checkbox_toggle_2	数字后缀无语义	checkbox_toggle_default / checkbox_toggle_accent
vscrollbar2 / hscrollbar2	数字后缀无语义	按实际差异命名，如 vscrollbar_with_button / hscrollbar_with_button，或 vscrollbar_standard / hscrollbar_standard
rich_edit_clear_btn_class / rich_edit_show_password_btn_class	类名再带 _class 后缀，语义重复	rich_edit_clear_btn_icon / rich_edit_show_password_btn_icon
calendar_day_range	实际表示范围选择中的“中间日期”，容易误解为区间端点	calendar_day_range_middle
menu_selected_dot / menu_selected_circle_dot / menu_selected_check_line	dot 与 circle_dot 难以区分实心/空心	menu_mark_dot / menu_mark_ring / menu_mark_check
combo_basic / combo_base	两级都叫“基础”，职责难区分	combo_visual（或 combo_style）+ 保留 combo_base
cascading_select / cascader / cascading_select_popup	同一功能出现两套词根	统一为 cascader_inline / cascader / cascader_popup

## 二、按钮命名两套体系（已完成，2026-11-30）
目前同时存在`btn_*` 前缀和`*_btn` /`*_button` 后缀：

- 前缀：`btn_common_base` 、`btn_window_*` 、`btn_global*`
- 后缀：`toolbar_button` 、`pagination_button` 、`address_bar_reset_button` 、`popconfirm_cancel` 等
建议统一约定：

1. 通用/窗口级按钮统一`btn_` 前缀 ，组件内部按钮保持“组件名_部位_btn”后缀。
2. `_button` 统一改为`_btn` ：
   - `toolbar_button` →`toolbar_btn`
   - `pagination_button` →`pagination_page` （它实际是页码 CheckBox，不是 Button）
   - `pagination_nav_button` →`pagination_nav_btn`
   - `address_bar_reset_button` /`address_bar_history_button` →`..._btn`
3. `popconfirm` 系列补齐按钮词根：
   - `popconfirm_cancel` →`popconfirm_btn_cancel`
   - `popconfirm_ok_default` /`_primary` /`_danger` →`popconfirm_btn_ok_default` 等
4. `toolbar_check` →`toolbar_checkbox` ，与`checkbox_*` 家族一致。
## 三、词序与缩写不一致（已完成，2026-11-30）
- `btn_primary_global` 与`btn_global_primary_image` 词序相反。建议统一到`btn_global_*` 家族：`btn_global_primary` 。
- `btn_global_primary_image` 这类命名建议把`image` 改为`icon` 并提前：`btn_global_icon_primary` 、`btn_global_icon_secondary` 等，语义更明确。
- `splitline_hor_level1` /`splitline_ver_level1` ：
  - `hor` /`ver` 与`progress_horizontal` 、`slider_vertical` 不一致；
  - `splitline` 与`menu_split_line` 的复合词写法也不一致。
  - 建议`split_line_horizontal_level1` /`split_line_vertical_level1` 。
- `btn_switch_lang` →`btn_switch_language` ；`flyout_desc` →`flyout_description` （与`popconfirm_description` 对齐）。
- `avatar_square_large` 与`avatar_large` /`avatar_xlarge` 词序不一致，建议尺寸放最后：`avatar_large_square` 。
- `btn_common_base` 中的 “common” 没有额外信息，建议`btn_base` 。
- `switch` 与`switch_ios` 实际都是 iOS 风格；**已采用注释方案**：保持原名，在 `global.xml` 中说明用途与建议，避免误用。
## 四、可以保持现状的部分（已确认保留）
以下命名已经比较一致，不建议大改：

- `btn_window_min/max/restore/close/fullscreen`
- `auto_complete_*`
- `tab_ctrl_*`
- `address_bar_*` （除`_button` 后缀外）
- `rich_edit_spin_*`
- `checkbox_fill` /`checkbox_outline`
- `switch_fluent` /`switch_material`
- `calendar_*` （除`calendar_day_range` ）
- `popover_*` /`popconfirm_*` （除按钮词根）
## 五、实施注意（已落实）
`<Alias>` 支持样式别名，重命名可保持兼容：

<Alias name="simple" value="rich_edit_simple"/>

参考 WindowAttributes.cpp ：查不到 Class 时会再按 Alias 查一次。

另外注意：

- `btn_global_primary_image` /`btn_global_secondary_image` 在 C++ 中被直接引用（ MessageBoxWnd.cpp 、 Dialog.cpp ），改名需同步代码或加 Alias。
- `list` 、`menu` 、`switch` 等短名在 30 多个 XML 中被引用，属于中高风险改名；**2026-11-30 评估后保持原名**，`switch` / `switch_ios` 仅补注释。
如果想落地，建议先做第一组“语义不清”的低风险重命名，并统一加 Alias；确认无回归后再处理按钮后缀和缩写统一。

## 六、实施结果（2026-11-30）

三组优化已全部落地，实施情况与验证结论如下：

| 项目 | 结果 |
| --- | --- |
| 第一组：语义不清 | 19 个类完成重命名（2026-11-29） |
| 第二组：按钮命名统一 | 10 个类完成：`_button`→`_btn`、`toolbar_check`→`toolbar_checkbox`、popconfirm 补齐按钮词根 |
| 第三组：词序与缩写 | 13 个类完成：`btn_global_icon_*`、`split_line_*`、`btn_switch_language`、`flyout_description`、`avatar_large_square`、`btn_base` |
| 兼容性 | `main` 已发布的旧类名保留 `<Alias>`；仅在开发分支出现过的临时类名不提供别名；既有别名直接指向最终新名，无 Alias 链 |
| 保留项 | `switch` / `switch_ios` 保持原名并补注释；`list` / `menu` 保持原名；`popconfirm_cancel` 事件名与 `popconfirm_ok_*` 控件实例名未改 |
| 验证 | 137 个资源 XML 解析通过；Class 244，无重名/冲突；旧类名零残留；Windows 与 SDL Debug x64 编译通过；按 `global.main.xml` 精简未发布别名后 Alias 62 条 |

详细改名清单、配套改动与验证过程见 [global.xml注释精简与Global文档重写计划.md](./global.xml注释精简与Global文档重写计划.md) 的“2026-11-30：Class 名称优化（三组，共 42 个类）”条目。

## 七、补充遗漏项（2026-11-30）

复核 244 个 Class 后，补充修复以下 4 个类名。旧名中仅 `menu_bar_button`、`address_bar_sub_path_button` 在 `main` 已发布并保留 Alias；`menu_selected_square`、`address_bar_sub_path_button_current` 未在 `main` 出现，别名已精简删除：

| 旧类名 | 新类名 | 说明 |
| --- | --- | --- |
| `menu_selected_square` | `menu_mark_square` | 与 `menu_mark_dot` / `menu_mark_ring` / `menu_mark_check` 家族统一；图片文件名保持不变 |
| `menu_bar_button` | `menu_bar_btn` | 菜单栏内部按钮统一 `_btn` 后缀 |
| `address_bar_sub_path_button` | `address_bar_sub_path_btn` | 地址栏子路径按钮统一 `_btn` 后缀 |
| `address_bar_sub_path_button_current` | `address_bar_sub_path_btn_current` | 同上，当前路径按钮 |