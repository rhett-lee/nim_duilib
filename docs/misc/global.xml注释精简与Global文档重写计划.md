# global.xml 注释精简与 Global.md 重写计划

> 状态：**已完成**（2026-11-30 收尾）。P1/P2/P3/P4 可读性改进、文件头命名速查、Class 分组重排、Class 属性排版统一、`docs/Global.md` 重写、`global.xml` 注释精简与 `docs/Global.en.md` 同步均已完成；Class 名称优化三组共 42 个类及复核补充 4 个类已落地，`main` 已发布的旧名保留 Alias，未发布别名已精简删除，短名 `list` / `menu` / `switch` 保持原名；全量 Class 引用一致性核对通过（0 不一致）；按 `global.main.xml` 精简后 Alias 62 条；全项目文档漂移检查通过（类名表、链接与中英结构一致）。
>
> 关联文件：
> - `bin/resources/themes/default/global.xml`
> - `docs/Global.md`
> - `docs/Global.en.md`

## 1. 背景

`global.xml` 中的 Class、Var 分组注释对阅读 XML 有帮助，但属性含义、命名规则、继承关系、使用示例等“知识性内容”堆在 XML 里会让资源文件不断变长，且与文档重复维护。

约定如下分工：

| 位置 | 承载内容 |
| --- | --- |
| `global.xml` | 结构导航：分组横幅、一句话摘要、非显而易见的变体差异/组合用法 |
| `docs/Global.md` | 属性字典、命名规范、继承关系、内置 Class 目录、示例、FAQ |

## 2. 已决策：不做的事项

### 2.1 不按控件族拆分文件（Include）

框架本身支持 `<Include src="..."/>` 引用其它 `<Global>` 资源文件（见 `WindowBuilder::ParseGlobalIncludeXmlNode`），但本项目**不采用**拆分方案。

原因：拆分后 Class 的继承关系、`Var` 的依赖顺序会跨文件分布，查找或修改一个类需要在多个文件间跳转，维护难度不会降低。

### 2.2 已采用：续行 4 空格 + 固定属性顺序 + 属性数大于 3 时每行一个

2026-11-29 起对 `global.xml` 的 `<Class>` 定义采用统一的属性排版：

- `name`、`class`、`control_name` 依次排在最前；`class` 必须紧跟 `name`，因为解析时会立即应用基类属性，放在后面会被基类覆盖；
- 其余属性按固定类别排序：几何布局 → 状态行为 → 文本字体 → 颜色 → 图片 → 类引用 → 其他；
- 属性数大于 3（或属性值含换行）时，每行一个属性，续行缩进 4 空格；
- 多行属性值（如图片路径 + SVG 换色参数）按属性值起始列对齐续行；
- 属性值内容保持不变，仅调整折行与缩进。

同时保留以下格式约定：

- 删除多余空格（如 `btn_global_neutral_image`、`btn_global_color_red`、`checkbox_outline` 中的双空格）；
- 删除行尾空白；
- 统一同级分组之间的空行数量。

以上均已完成（2026-11-29）。

## 3. global.xml 注释精简原则（已完成）

1. 每个分组保留“横幅 + 一行摘要”，摘要说明本组放什么、基类是谁；
2. 每个 Class 上方注释不超过 1 行，只写非显而易见的信息：
   - 变体之间的差异（如 `_round`、`_collapsible`）；
   - 需要组合使用的写法（如 `class="tab_ctrl tab_ctrl_indicator"`）；
   - 与默认值不同的特殊参数及原因（如窗口按钮图片的 `margin` 差异）；
3. 删除可从属性名直接读出的解释（如“背景色为白色”）；
4. 详细说明迁移到 `docs/Global.md` 对应章节，XML 注释只留一句“详见 docs/Global.md”；
5. 文件头保留一份“命名速查”：
   - 控件前缀（`btn_`、`combo_`、`list_ctrl_`、`tab_ctrl_` 等）；
   - `_base` 表示基类；
   - `control_name` 是 `name` 的别名，Class 中的 `name` 表示类名；
   - 非激活属性统一使用 `wndinactive_` 前缀。

## 4. docs/Global.md 重写计划

### 4.1 目标结构（目录草案）

1. 概述与加载流程
   - `<Global>` 根节点、`Theme`、`Include`、`Var` 的展开时机与顺序
2. 默认字体名称（DefaultFontFamilyNames）
3. 字体（Font）与字体文件（FontFile）
4. 颜色（ThemeColor / TextColor）
   - 颜色命名规范、主题切换解析、非激活颜色（`*_inactive`）的约定
5. 变量（Var）与 `${}` 展开
   - 定义、引用、覆盖规则、作用域、与 Class 的配合
6. 图片（普通图片、动画图片、SVG）
   - 状态图、`svg_replace_colors`、图片内联属性写法
7. 通用样式（Class）
   - 7.1 基本用法：`class` 必须写在最前、实例属性覆盖规则
   - 7.2 继承：`class` 引用另一个 Class（如 `btn_base → btn_window_base → btn_window_*`）
   - 7.3 `control_name`：与 `name` 等价；Class 的 `name` 表示类名，控件名用 `control_name`
   - 7.4 命名规范：前缀、`_base`、变体后缀、禁止魔法数字/尺寸/颜色入名
   - 7.5 内置 Class 目录：按控件族列出类名、用途、继承关系、`control_name`
   - 7.6 组合用法：需要多个 Class 叠加的样式（如 `tab_ctrl` + `tab_ctrl_indicator`）
   - 7.7 非激活状态：`wndinactive_*` 属性、回退规则、公共标题栏 Class 示例
8. 引用其它全局资源文件（Include）
9. 全局渲染后端配置（render_backend_type）
10. 全局资源管理接口
11. 常见问题与迁移
    - 旧属性别名、`_11` 后缀含义、自定义主题缺色时的 Debug 断言/Release 回退

### 4.2 每章写法约定

- 属性表统一列：`属性 | 默认值 | 类型 | 取值示例 | 说明`（现有表格缺少“取值示例”列，重写时补齐）；
- 每个标签给出“最小可用片段 + 实际项目示例”；
- 内置 Class 目录使用表格：`类名 | 用途 | 继承 | control_name | 备注`；
- 所有示例优先引用仓库中真实存在的类（如 `window_title_bar`、`btn_global_icon_primary`）。

### 4.3 与 global.xml 的分工

- `global.xml`：只保留导航和一句话说明，读者能快速定位；
- `Global.md`：承担完整说明，避免同一细节在两处重复维护。

## 5. 其它待改进项（来自可读性分析）

按优先级排列，进度见“状态”列：

| 优先级 | 项目 | 位置 | 处理方案 | 状态 |
| --- | --- | --- | --- | --- |
| P1 | 文件头补全命名规范 | `global.xml` 文件头 | 补充前缀、`_base`、变体后缀、`control_name`、`wndinactive_*` 的完整速查 | **已完成**（2026-11-29） |
| P1 | `btn_global_base` 名不副实 | `btn_global_base` / `btn_global` | 改名为 `btn_common_base`（旧名保留 Alias；2026-11-30 进一步改为 `btn_base`；`btn_global_base` / `btn_common_base` 未在 main 发布，别名已删除） | **已完成**（2026-11-29） |
| P1 | `control_name` 取值不统一 | `btn_wnd_settings_11` | 类名改为 `btn_window_settings`，`control_name` 由 `settings` 改为 `btn_window_settings`，同步 `ControlForm.cpp` 查找 | **已完成**（2026-11-29） |
| P2 | `_11` 后缀含义不明且不统一 | `btn_wnd_*_11` | 删除 `_11` 后缀，`btn_wnd_*` 统一改为 `btn_window_*` | **已完成**（2026-11-29） |
| P2 | 两种“全屏”易混淆 | `btn_wnd_fullscreen_11` / `btn_view_fullscreen_11` | 窗口全屏改为 `btn_window_fullscreen`；页面全屏改为 `btn_page_fullscreen`（`control_name` 仍为 `btn_view_fullscreen`） | **已完成**（2026-11-29） |
| P2 | 类名写死颜色/尺寸 | `btn_global_*_80x30`、`progress_horizontal_blue`、`slider_*_blue` | 图片按钮改为语义角色：`btn_global_primary_image` / `secondary_image` / `danger_image` / `neutral_image`；图片皮肤进度条与滑块改为 `progress_*_image`、`slider_*_image`（旧名保留 Alias；2026-11-30 图片按钮进一步改为 `btn_global_icon_primary` 等；其中 `slider_*_blue`、`btn_global_*_image` 等未在 main 发布的别名已删除，main 已发布的 `btn_global_*_80x30` 等仍保留 Alias） | **已完成**（2026-11-29） |
| P2 | 拼写风格不一致 | `richedit_base` 与 `rich_edit_*` | 统一为 `rich_edit_*`：`richedit_base` → `rich_edit_base`（旧名保留 Alias） | **已完成**（2026-11-29） |
| P2 | 无意义数字后缀 | `option_1/2`、`checkbox_1/2`、`rich_edit_spin2` | `radio_default` / `radio_small`、`checkbox_fill` / `checkbox_outline`、`rich_edit_spin_border`（含 `*_btn_up_border` / `*_btn_down_border`），旧名保留 Alias | **已完成**（2026-11-29） |
| P2 | 同类命名规则不统一 | `global.xml` Class 名称 | 按 `docs/misc/global.xml中Class名称优化.md` 分三组重命名 42 个类（语义化、按钮后缀 `_btn`、词序/缩写统一），复核阶段另补充 4 个遗漏类名，main 已发布的旧名保留 Alias；未发布的临时类名别名已于 2026-11-30 精简删除 | **已完成**（2026-11-30） |
| P2 | 短名 `list` / `menu` / `switch` 风险 | 30+ 资源 XML | 评估后保持原名；`switch` / `switch_ios` 补充注释说明用途与建议，避免误用 | **已完成（评估后保留）**（2026-11-30） |
| P3 | 继承树不可见 | 按钮、下拉框分组 | 在分组摘要中写明继承链 | **已完成**（2026-11-29） |
| P3 | 同类变体重复定义 | `progress_*`、`slider_*` | 让变体类继承默认类，只覆盖差异属性 | **已完成**（2026-11-29） |
| P3 | 一次性样式混入通用区 | `btn_exit_fullscreen`、`btn_recycle` | 集中到分组末尾或单独小节 | **已完成**（2026-11-29） |
| P3 | 窗口级 Class 与控件级混排 | `popup_window`、`menu_window` | 单列“窗口级样式”并标注作用对象 | **已完成**（2026-11-29） |
| P4 | 双空格/行尾空白/分组空行 | 多处 | 清理双空格、行尾空白，统一同级分组空行（唯一保留的格式类修改） | **已完成**（2026-11-29） |

## 6. 建议执行顺序

1. 先重写 `docs/Global.md`，把命名规范、继承关系、`control_name`、`wndinactive_*` 等内容落成文档；
2. 再按第 3 节精简 `global.xml` 注释，逐组替换为“一句话 + 指向文档”；
3. 最后处理第 5 节的命名类改进（涉及类名变更时，同步示例 XML 与少量 C++ 查找代码）；
4. 每完成一类改动即构建 Debug x64，并抽样截图验证外观（basic / panel）。

## 7. 约束与未决问题

- **已完成**：`Global.md` 重写后已同步提供英文版 `docs/Global.en.md`；
- **已完成**：命名类改进保留旧类名别名（`<Alias>`），保证旧版 XML 继续可用；
- **已完成**：`Global.en.md` 已与重写后的 `Global.md` 同步，章节结构、表格列与示例类名保持一致。

## 8. 执行记录

> 说明：以下执行记录保留当时的类名。后续 2026-11-30 的第三组优化已将其中部分类名进一步调整（如 `btn_common_base` → `btn_base`、图片按钮 → `btn_global_icon_*`、`toolbar_button` → `toolbar_btn`），当前仅 main 已发布的旧名保留 Alias；未发布别名已在文末“精简”记录中删除，当前规范名以本文件 2026-11-30 记录与 `docs/Global.md` §7.5 为准。

### 2026-11-29：P1/P2 命名改进

类名变更（旧名均已在 `bin/resources/themes/default/global.xml` 增加 `<Alias name="旧名" value="新名"/>`）：

| 旧类名 | 新类名 |
| --- | --- |
| `btn_global_base` | `btn_common_base` |
| `btn_wnd_base` | `btn_window_base` |
| `btn_wnd_min_11` | `btn_window_min` |
| `btn_wnd_max_11` | `btn_window_max` |
| `btn_wnd_restore_11` | `btn_window_restore` |
| `btn_wnd_close_11` | `btn_window_close` |
| `btn_wnd_fullscreen_11` | `btn_window_fullscreen` |
| `btn_wnd_settings_11` | `btn_window_settings` |
| `btn_view_fullscreen_11` | `btn_page_fullscreen` |

配套改动：

- `btn_window_settings` 的 `control_name` 由 `settings` 改为 `btn_window_settings`，`examples/controls/ControlForm.cpp` 的 `FindControl` 同步修改；
- `btn_page_fullscreen` 的 `control_name` 保持 `btn_view_fullscreen`（cef / WebView2 示例按该控件名查找，未变更）；
- 全量替换 95 个文件：主题 XML、示例 XML、C++ 源码、`docs/` 与三套 skills 文档。

验证结果：

- Debug x64（非 DLL）编译 73/73 通过；
- 主题 XML lint：137 个文件，0 错误（6 个为既有自定义控件警告）；
- `controls.exe`、`basic.exe`、`panel.exe`、`cef.exe` 启动冒烟通过（标题栏正常显示，说明新类名解析成功）；
- `test_attribute_util`、`test_label`、`test_layout`、`test_box` 通过；
- `test_window_attributes` 在 Debug 下因既有负向用例 `<NotWindow/>` 触发 `WindowBuilder.cpp:601` 断言（与本次改名无关，未修改该用例）；
- `Global.en.md` 按约定未修改，待 `Global.md` 重写后统一更新。

### 2026-11-29：P2 语义化命名（颜色/尺寸、拼写、数字后缀）

类名变更（旧名均已在 `global.xml` 的“Class 名称兼容别名”块增加 Alias）：

| 旧类名 | 新类名 | 说明 |
| --- | --- | --- |
| `btn_global_blue_80x30` | `btn_global_primary_image` | 蓝色主操作图片按钮 |
| `btn_global_white_80x30` | `btn_global_secondary_image` | 白色次要操作图片按钮 |
| `btn_global_red_80x30` | `btn_global_danger_image` | 红色危险操作图片按钮 |
| `btn_global_gray_80x30` | `btn_global_neutral_image` | 灰色中性图片按钮 |
| `progress_horizontal_blue` | `progress_horizontal_image` | 图片皮肤进度条（水平） |
| `progress_vertical_blue` | `progress_vertical_image` | 图片皮肤进度条（垂直） |
| `slider_horizontal_blue` | `slider_horizontal_image` | 图片皮肤滑块（水平） |
| `slider_vertical_blue` | `slider_vertical_image` | 图片皮肤滑块（垂直） |
| `richedit_base` | `rich_edit_base` | 统一 `rich_edit_*` 前缀 |
| `rich_edit_spin2` | `rich_edit_spin_border` | 全边框 Spin 变体 |
| `rich_edit_spin_btn_up2` | `rich_edit_spin_btn_up_border` | 全边框 Spin 上按钮 |
| `rich_edit_spin_btn_down2` | `rich_edit_spin_btn_down_border` | 全边框 Spin 下按钮 |
| `option_1` | `radio_default` | 默认尺寸单选（20px 圆形图标） |
| `option_2` | `radio_small` | 小号单选（16px 图标） |
| `checkbox_1` | `checkbox_fill` | 实心图标复选框 |
| `checkbox_2` | `checkbox_outline` | 描边图标复选框 |

配套改动：

- `slider_horizontal_green` / `slider_vertical_green` 两个既有别名的目标值同步改为 `slider_*_image`；
- `MessageBoxWnd.cpp`、`Dialog.cpp` 中通过 `SetClass` 使用的按钮类名同步替换；
- 全量替换 66 个文件（主题/示例 XML、C++ 源码、docs 与 skills）；
- 示例页面的样式说明文案（`bin/resources/lang/*-examples.txt`）同步更新为新类名；
- 图片资源文件名保持不变（`slider_blue_fg.png`、`progress_blue_bg.png` 等仍为资源内部实现），仅类名语义化。

验证结果：

- Debug x64（非 DLL）编译 73/73 通过；
- 主题 XML lint：137 个文件，0 错误；
- `controls.exe`、`basic.exe`、`panel.exe`、`cef.exe` 启动冒烟通过；
- 相关单元测试通过；
- `Global.en.md` 按约定仍未修改。

### 2026-11-29：P3 变体继承 + P4 空白清理

P3：`progress_*`、`slider_*` 消除重复定义，图片皮肤变体改为继承默认（纯色）类：

| 变体类 | 继承 | 只覆盖的差异属性 |
| --- | --- | --- |
| `progress_horizontal_image` | `progress_horizontal` | `progress_color=""`、`bkcolor=""`、`bkimage`、`progress_image` |
| `progress_vertical_image` | `progress_vertical` | 同上（垂直方向图片） |
| `slider_horizontal_image` | `slider_horizontal` | `progress_color=""`、`bkcolor=""`、`progress_image`、`bkimage` |
| `slider_vertical_image` | `slider_vertical` | 同上（垂直方向图片） |

说明：

- 几何尺寸、`thumb_size`、`min/max`、`progress_bar_padding`、三态滑块缩略图全部由默认类继承，变体不再重复书写；
- 变体以空串显式清空继承来的 `progress_color`/`bkcolor`，保证画面与改造前一致（`Control::SetBkColor` 允许空串，`PaintBkColor` 遇空直接跳过）；
- 类名、别名与外部 XML/C++ 引用均未变化，无需同步其他文件。

P4：清理 `global.xml` 中的格式噪声（唯一保留的格式类改动）：

- 删除全部行尾空白与仅含空白的行；
- 合并属性之间多余的空格（4 处：`btn_global_neutral_image`、`btn_global_color_red`、`checkbox_outline`、`tab_ctrl_item`）；
- 保留原有缩进与“按类名对齐 + 同类连续排列”的写法，不改变属性顺序与内容。

验证结果：

- Debug x64（非 DLL）编译 71/71 通过；
- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- `controls.exe`、`ColorTheme.exe` 启动冒烟通过（后者界面直接使用图片皮肤进度条/滑块，用于验证继承类解析）；
- `git diff -w` 确认除 P3 重构外，其余差异仅为空白。

### 2026-11-29：P3 分组结构与继承链注释

继承链写入分组摘要：

| 分组 | 摘要中写明的继承链 |
| --- | --- |
| 一、按钮与窗口标题栏 | `btn_common_base → btn_window_base → btn_window_*`（含 `btn_page_fullscreen`；2026-11-30 后基类现名 `btn_base`） |
| 二、工具条与状态类控件 | `btn_global → toolbar_btn / toolbar_checkbox`（2026-11-30 由 `toolbar_button` / `toolbar_check` 改名） |
| 三、复选框与下拉框 | `combo_visual → combo_base → combo → filter_combo`；`check_combo` 直接继承 `combo_visual`；`check_combo_item → combo_list_item`；`combo_button` 独立 |

布局调整：

- `btn_exit_fullscreen`、`btn_recycle` 从“标题栏”与“通用按钮”之间移到按钮分组末尾，统一标注为“专用按钮”，避免一次性样式混入通用区；
- 第六节标题改为“窗口级样式、菜单与分组框”，并拆分为：
  - `6.1 窗口级样式`：`popup_window`（普通弹出窗口）、`menu_window`（菜单窗口），注明“仅用于 Window 节点的 class 属性，不能用在控件上”；
  - `6.2 控件级样式`：菜单、分割线与分组框。
- 仅调整注释与类的排列顺序，类名、属性值与全部引用均未变化。

验证结果：

- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- Debug x64 增量编译无错误（`ninja: no work to do`）；
- `controls.exe`、`ColorTheme.exe`、`chat.exe` 启动冒烟通过。

### 2026-11-29：文件头命名速查与注释精简（第 3 节部分）

`global.xml` 文件头新增“命名速查”：

- 常用控件前缀：`btn_`、`toolbar_`、`combo_`、`filter_`、`check_combo_`、`list_ctrl_`、`tab_ctrl_`、`rich_edit_`、`rich_text_`、`radio_`、`checkbox_`、`switch_`、`progress_`、`slider_`、`range_slider_`、`stepper_`、`rating_`、`menu_`、`menu_bar_`、`split_`、`split_line_`、`window_`、`title_bar_` 等；
- `_base` 结尾表示基类（下拉框的基类为 `combo_visual`），派生类用 `class="基类名"` 继承，只写差异属性；
- `name` 在 Class 定义中表示类名；控件实例的 `name` 与 `control_name` 等价；
- `wndinactive_` 前缀表示窗口非激活状态下的同名属性；
- 指向 `docs/Global.md` 的“通用样式（Class）”章节。

配套精简：

- 删除重复的“命名约定”单行注释（内容已并入文件头）；
- 多行 Class 注释压缩为单行，保留非显而易见的信息：TreeGrid 图标宽度、`group_box_collapsible`、`rich_text_paragraph`、`popover_arrow`、`avatar`、字体文件与回退字体说明；
- 删除历史性括注“（修复拼写错误）”；
- 颜色/字体命名规则仍保留在文件头，待 `docs/Global.md` 重写时再迁移，避免提前删除造成信息丢失。

验证结果：

- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- `global.xml` 无行尾空白、纯空白行与多余双空格；
- Debug x64 增量编译无错误（`ninja: no work to do`）；
- `controls.exe`、`ColorTheme.exe`、`chat.exe` 启动冒烟通过。

### 2026-11-29：同级分组空行数量统一

统一规则：

- 每个注释块（分组标题）作为新分组时，前面恰好保留 1 个空行；
- 紧跟上一段注释的连续注释（如分组标题下的子说明）之间不插空行；
- 共在 57 处“类定义后直接跟注释”的位置补充 1 个空行，并在“控件样式类”与“一、按钮与窗口标题栏”两个横幅之间补充 1 个空行；
- 文件内无连续 2 个及以上空行，无行尾空白与多余双空格；
- 仅调整空行，不改变注释与类的内容。

验证结果：

- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- Debug x64 增量编译无错误（`ninja: no work to do`）；
- `controls.exe`、`ColorTheme.exe`、`chat.exe` 启动冒烟通过。

## 9. Class 定义分组顺序（2026-11-29 重排）

`global.xml` 中 244 个 Class 已按“窗口级 → 窗口 → 常用控件 → 专用控件”的顺序重排，同一控件的样式保持连续：

| 序号 | 分组 | 类数量 |
| --- | --- | --- |
| 一 | 窗口级样式 | 2 |
| 二 | 窗口标题栏与窗口按钮 | 14 |
| 三 | 按钮 | 15 |
| 四 | 文本框与编辑框 | 43 |
| 五 | 选择类控件 | 11 |
| 六 | 下拉框与级联选择 | 11 |
| 七 | 列表、树与树表 | 12 |
| 八 | ListCtrl 列表控件 | 22 |
| 九 | TabCtrl 与徽标 | 14 |
| 十 | 菜单与菜单栏 | 13 |
| 十一 | 分割线与分组框 | 9 |
| 十二 | 滚动条 | 5 |
| 十三 | 进度条与滑块 | 10 |
| 十四 | 其他控件 | 3 |
| 十五 | 导航类控件 | 16 |
| 十六 | 浮层组件与遮罩 | 25 |
| 十七 | 属性表格 | 1 |
| 十八 | Avatar 与 Calendar | 18 |

重排原则：

- 窗口级样式（`popup_window`、`menu_window`）放在最前，避免与控件级样式混排；
- 同一控件的类保持连续：例如 `list_ctrl_*` 统一在 ListCtrl 分组，`list_ctrl_combo_*` 从编辑框分组移入；
- 跨控件复用的样式归入所属控件：`badge` 与 TabCtrl 同组，`mask` 归入浮层组件；
- 基类排在派生类之前（如 `combo_visual → combo_base → combo → filter_combo`）；
- Class 内容逐字未改，仅调整位置与分组横幅。

### 2026-11-29：Class 定义按控件族重排

- 244 个 Class 重新排序为 18 个分组，顺序见第 9 节；
- 消除同类控件分散：
  - `btn_*`、`toolbar_*` 集中到“按钮”分组；
  - `checkbox_*`、`option_*`、`switch_*` 集中到“选择类控件”；
  - `list_ctrl_combo_*` 从编辑框分组移入“ListCtrl 列表控件”；
  - `cascader_inline*` 从进度分组移入“下拉框与级联选择”；
  - `pagination_*`、`breadcrumb` 与 `address_bar_*` 集中到“导航类控件”；
  - `badge` 与 TabCtrl 同组，`mask` 归入浮层组件；
- 统一每组横幅为“序号 + 分组名 + 一句话摘要”，并保留原有类注释；
- 校验：重排前后 244 个 Class 定义逐字一致，注释块仅删除旧横幅/摘要/6.x 子标题。

验证结果：

- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- `global.xml` 无行尾空白、多余双空格与连续空行，类名无重复；
- Debug x64 增量编译无错误（`ninja: no work to do`）；
- `controls.exe`、`ColorTheme.exe`、`chat.exe`、`basic.exe`、`panel.exe` 启动冒烟通过。

### 2026-11-29：Class 属性排版统一（续行 4 空格 + 固定顺序）

- 对 244 个 `<Class>` 定义统一排版：
  - `name`、`class`、`control_name` 依次最前，确保 `class` 先应用基类属性；
  - 其余属性按“几何布局 → 状态行为 → 文本字体 → 颜色 → 图片 → 类引用 → 其他”排序，同类别内保持原相对顺序；
  - 1~3 个属性且无换行值的类保持单行；属性数大于 3 或含换行值时每行一个属性，续行缩进 4 空格；
  - 多行属性值按属性值起始列对齐续行；
- 校验：244 个类的属性名与属性值集合在重排前后完全一致（仅忽略换行/缩进差异）；
- 已检查 `text` 与 `text_id`、`width` 与 `fixed_width` 等可能受顺序影响的组合，均不存在；
- 文件行数由 1770 行增至 2751 行，属于排版展开，类内容未变。

验证结果：

- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- 无行尾空白、多余双空格与连续空行；
- Debug x64 增量编译无错误（`ninja: no work to do`）；
- `controls.exe`、`ColorTheme.exe`、`chat.exe`、`basic.exe`、`panel.exe` 启动冒烟通过。

### 2026-11-29：Global.md 重写 + Global.en.md 同步 + global.xml 注释精简

文档重写：

- `docs/Global.md` 按计划 4.1 重写为 11 章：概述与加载流程、默认字体与回退字体、Font/FontFile、颜色、Var 与 `${}` 展开、图片、Class（7.1~7.8）、Include、render_backend_type、全局接口、FAQ/迁移；
- 属性表统一为 `属性 | 默认值 | 类型 | 取值示例 | 说明`；
- §7.5 内置 Class 目录按 `global.xml` 的 18 个分组列出 244 个类，标注用途、直接继承与 `control_name`；
- 示例统一使用仓库真实类名（`btn_global_primary_image`、`btn_window_close`、`window_title_bar`）与真实变量（`SIZE_TITLEBAR_HEIGHT`、`PATH_BUTTON`、`SVG_COLOR_BORDER`）；
- 补充实际存在的标签与属性：`ThemeMeta`、`FallbackFontFamilyNames`、平台字体属性（`windows`/`macos`/`linux`/`freebsd`）、`Alias`；
- `docs/Global.en.md` 同步为相同的章节结构、表格列与示例，术语与中文版一一对应；
- 文档内部链接统一指向仓库现有文件（`Theme.md`、`Control.md`、`XmlNode.md`、`Window.md`、`UiColors.*`）。

XML 注释精简：

- “文件说明”注释块由 9 行精简为要点式 6 行，补充“完整说明见 docs/Global.md”；
- “颜色与字体规范”注释块由 16 行精简为 8 行，只保留命名格式、颜色主题双份维护、字体 ID 规则与文档指引；
- 标题栏容器、标题栏 Logo、标题栏标题、窗口按钮基类 4 条注释删除“各窗口直接引用该样式”等冗余表述；
- 分组横幅、继承链摘要与类级差异说明保持原样，未改动任何 `Class` 定义。

验证结果：

- 主题 XML lint：137 个文件，0 错误、6 个既有自定义控件警告；
- Debug x64 编译无错误（仅注释/文档改动，`ninja: no work to do`）；
- `controls.exe`、`ColorTheme.exe`、`basic.exe` 启动冒烟通过；
- 中英文文档章节数、表格列结构与内置类目数量一致（各 18 个分组、244 个类）。

### 2026-11-30：Class 名称优化（三组，共 42 个类）

依据 `docs/misc/global.xml中Class名称优化.md`，按“先低风险、后中风险”的顺序分三组实施。旧类名均已在 `global.xml` 兼容别名区增加 `<Alias>`；同时把 `btn_global_base`、`btn_global_*_80x30` 等既有别名的目标直接改为最终新名，避免 Alias 链式解析。

第一组：语义不清（19 个）

| 旧类名 | 新类名 |
| --- | --- |
| `simple` / `simple_border` / `simple_border_bottom` / `prompt` | `rich_edit_simple` / `rich_edit_simple_border` / `rich_edit_simple_border_bottom` / `rich_edit_prompt` |
| `option_default` / `option_small` | `radio_default` / `radio_small` |
| `checkbox_toggle_1` / `checkbox_toggle_2` | `checkbox_toggle_default` / `checkbox_toggle_accent` |
| `vscrollbar2` / `hscrollbar2` | `vscrollbar_with_button` / `hscrollbar_with_button` |
| `rich_edit_clear_btn_class` / `rich_edit_show_password_btn_class` | `rich_edit_clear_btn_icon` / `rich_edit_show_password_btn_icon` |
| `calendar_day_range` | `calendar_day_range_middle` |
| `menu_selected_dot` / `menu_selected_circle_dot` / `menu_selected_check_line` | `menu_mark_dot` / `menu_mark_ring` / `menu_mark_check` |
| `combo_basic` | `combo_visual` |
| `cascading_select` / `cascading_select_popup` | `cascader_inline` / `cascader_popup` |

第二组：按钮命名两套体系（10 个）

| 旧类名 | 新类名 |
| --- | --- |
| `toolbar_button` / `toolbar_check` | `toolbar_btn` / `toolbar_checkbox` |
| `pagination_button` / `pagination_nav_button` | `pagination_page` / `pagination_nav_btn` |
| `address_bar_reset_button` / `address_bar_history_button` | `address_bar_reset_btn` / `address_bar_history_btn` |
| `popconfirm_cancel` | `popconfirm_btn_cancel` |
| `popconfirm_ok_default` / `_primary` / `_danger` | `popconfirm_btn_ok_default` / `_primary` / `_danger` |

第三组：词序与缩写统一（13 个）

| 旧类名 | 新类名 |
| --- | --- |
| `btn_primary_global` | `btn_global_primary` |
| `btn_global_primary_image` / `secondary_image` / `danger_image` / `neutral_image` | `btn_global_icon_primary` / `secondary` / `danger` / `neutral` |
| `splitline_hor_level1` / `hor_level2` / `ver_level1` / `ver_level2` | `split_line_horizontal_level1` / `horizontal_level2` / `vertical_level1` / `vertical_level2` |
| `btn_switch_lang` | `btn_switch_language` |
| `flyout_desc` | `flyout_description` |
| `avatar_square_large` | `avatar_large_square` |
| `btn_common_base` | `btn_base` |

保留项：

- `switch` / `switch_ios` 属性相同且均为 iOS 风格，保持原名，仅在 `global.xml` 注释中说明用途与建议（新代码建议 `switch_ios`）；
- `list` / `menu` 被 30+ XML 引用且分析文档未给出明确新名，评估后保持原名，避免无收益的中高风险改动；
- 保留 `popconfirm_cancel` 事件名与 `popconfirm_ok_*` 控件实例名不变，仅重命名皮肤 Class；
- 文档口径：`docs/misc/specs` 属历史设计记录，保留旧类名（旧名均有 Alias）；`.trae/documents` 计划文档已同步当前类名，当前命名以 `docs/Global.md` §7.5 与本记录为准。

配套改动：

- `global.xml`：Class 定义、继承引用、文件头命名速查（`radio_`、`split_line_`）与 Alias 区同步；
- C++ 默认类名：`AddressBar.cpp`、`Pagination.cpp/.h`、`CalendarFlyout.cpp`、`DirectoryTree.cpp`、`Popconfirm.cpp/.h`、`MessageBoxWnd.cpp`、`Dialog.cpp`，以及 `examples/ColorTheme/MainForm.cpp`；
- 47 个主题 XML（含 `color_theme.xml` 全量预览）；
- `docs/Global.md` / `Global.en.md`（类名表、迁移表新增 12 行）、`Control.md` / `Control.en.md`、`TitleBar.md` / `TitleBar.en.md`、`Theme.md` / `Theme.en.md`，以及 `.trae` / `.workbuddy` / `.claude` 三套 skills 文档。

验证结果：

- 137 个资源 XML 全部解析通过；Class 244 个、Alias 94 条，无重名与 Class/Alias 冲突；
- 旧类名在代码与资源中零残留（仅 Alias 行及保留的控件/事件名）；
- Windows Debug x64 与 SDL Debug x64 的 `duilib` 目标均编译通过（非 DLL 模式）；
- 未执行 `git commit`。

### 2026-11-30（补充）：Class 命名遗漏修复

复核 244 个 Class 后补充修复 4 个类名，旧名均新增 Alias：

| 旧类名 | 新类名 |
| --- | --- |
| `menu_selected_square` | `menu_mark_square` |
| `menu_bar_button` | `menu_bar_btn` |
| `address_bar_sub_path_button` | `address_bar_sub_path_btn` |
| `address_bar_sub_path_button_current` | `address_bar_sub_path_btn_current` |

同步范围：

- C++ 默认类名与注释：`AddressBar.cpp`、`MenuBar.cpp`、`MenuBar.h`；
- 资源：`global.xml`、`color_theme.xml`；`menu_selected_square.svg` 文件名保持不变；
- 文档：`Global.md` / `Global.en.md`（类名表、迁移表）、`Control.md` / `Control.en.md`、`MenuBar菜单栏控件分析报告.md`、`.trae/documents` 两份计划。

验证结果：

- Class 244 个、Alias 98 条（后续按 main 基线精简为 62 条），无重名与 Class/Alias 冲突，Alias 链 0；
- 137 个资源 XML 解析通过；
- Windows Debug x64 与 SDL Debug x64 的 `duilib` 目标均编译通过（非 DLL 模式）；
- 未执行 `git commit`。

### 2026-11-30（复核）：Class 引用全量一致性核对

对 `global.xml`、全部示例/窗口 XML 与 C++ 代码进行全量 Class 名称一致性核对，结论为 **未发现不一致，本轮无需修改**。

核对范围与结果：

| 检查项 | 结果 |
| --- | --- |
| 资源 XML（137 个，按 `Include` 递归解析） | 未解析 Class **0** |
| 全局 Class / Alias | 265 / 98（其中 `global.xml` 244 个，`property_grid.xml` 21 个） |
| 示例/窗口直接引用 Alias | **0** |
| 局部 Class 遮蔽全局 Class | **0** |
| 同一窗口内重复定义局部 Class | **0** |
| Global 资源内部 `class` / `*_class` 引用 | 未解析 **0** |
| C++ `SetClass` / `SetWindowClass` / 成员默认类名 / `GetClass` 比较 | 未知类名 **0**、Alias **0** |
| C++ 内嵌 XML 的 `class="..."` | 未知类名 **0**、Alias **0** |

确认有效的疑似项：

- `property_grid_header`、`property_grid_group` 等 6 个类定义在 `public/property_grid/property_grid.xml`（`<Global>`），`PropertyGrid` 通过 `FillBoxWithCache` 加载后由 `ParseGlobalAttributes` 注册到全局；
- `page_vbox.xml` 使用的 `page_hbox` 由 `layout.xml` 在 Include 顺序中先加载 `page_hbox.xml`、再加载 `page_vbox.xml`，运行时可用；
- `menu_language_select_class` / `menu_theme_select_class` 是 `lang_menu.xml` / `theme_menu.xml` 的局部 Class，`WinImplBase` 加载对应菜单后创建 CheckBox 使用，引用一致。

本轮未修改文件。

### 2026-11-30（精简）：按 main 基线删除未发布 Class 别名

以 `themes/default/global.main.xml` 为基线比对（main：100 个 Class、0 条 Alias），删除当前 `global.xml` 中 36 条未在 main 出现过的 Class 别名，Alias 由 98 条精简为 62 条。

删除的别名：

- 窗口/全局按钮：`btn_global_base`、`btn_wnd_base`、`btn_primary_global`、`btn_global_primary_image`、`btn_global_secondary_image`、`btn_global_danger_image`、`btn_global_neutral_image`、`btn_common_base`、`btn_switch_lang`
- 滑块/编辑框/选项：`slider_horizontal_blue`、`slider_vertical_blue`、`richedit_base`、`option_default`、`option_small`、`calendar_day_range`
- 菜单/下拉/级联：`menu_selected_dot`、`menu_selected_circle_dot`、`menu_selected_check_line`、`menu_selected_square`、`combo_basic`、`cascading_select`、`cascading_select_popup`
- 工具条/分页/地址栏：`toolbar_button`、`toolbar_check`、`pagination_button`、`pagination_nav_button`、`address_bar_reset_button`、`address_bar_history_button`、`address_bar_sub_path_button_current`
- Popconfirm：`popconfirm_cancel`、`popconfirm_ok_default`、`popconfirm_ok_primary`、`popconfirm_ok_danger`
- 其他：`splitline_ver_level2`、`flyout_desc`、`avatar_square_large`

保留说明：

- `main` 已发布的旧名继续保留 Alias（如 `simple`、`option_1`、`btn_wnd_min_11`、`btn_global_blue_80x30`、`splitline_hor_level1`、`menu_bar_button`、`address_bar_sub_path_button`）；
- `popconfirm_cancel` 作为事件名/控件实例名仍保留，仅删除其 Class 别名；
- 24 条颜色属性别名不属于 Class 名称别名，本轮未删除；
- `global.xml` 别名区补充说明“仅保留 main 已发布的旧名”。

配套文档：

- `Global.md` / `Global.en.md` 迁移表移除未发布别名项，修正分割线、地址栏子路径两行，并补充 `listitem`、`slider_horizontal_green` / `slider_vertical_green`、`rich_edit_spin_btn_up2` / `down2` 三行遗漏别名；同时恢复因前缀匹配误删的 4 行类名表（`btn_switch_language`、`toolbar_checkbox`、`flyout_description`、`calendar_day_range_middle`）；
- `docs/misc/global.xml中Class名称优化.md` 更新兼容性说明与 Alias 数量。

验证：

- Alias 62 条，无重名、无 Alias 链；所有 Class 别名目标均存在；
- 137 个资源 XML 解析通过；
- 本轮仅资源与文档变更，未重新编译。

### 2026-12-01（复核）：全项目文档漂移检查

对仓库内 Markdown 文档、`global.xml` 与资源 XML 做全量交叉核对，修复以下漂移：

- **类名表**：`Global.md` / `Global.en.md` 与 `global.xml` 的 244 个 Class 完全一致；基类与 `control_name` 列 0 不一致。
- **中英结构**：`Control.md` / `Control.en.md` 补齐英文 RichEdit 差异表中的 "Text overflow" 行；将中文 PropertyGrid 的 4 个新增属性（`property_check_box_class`、`property_multi_line_edit_class`、`show_description_tooltip`、`enable_filter_box`）并入主属性表并删除重复小表；当前中英文表格行数一致。
- **迁移表**：补充 `listitem`、`slider_horizontal_green` / `slider_vertical_green`、`rich_edit_spin_btn_up2` / `down2` 三行遗漏别名。
- **失效链接**：修复 `CMake-Improvement-Plan.md` 的 `duilib.cpp` 路径、`AddressBar-improvement/spec.md` 的已缺失源文档链接、`CM-5-Build-Artifacts-Inventory.md` 的旧构建脚本链接、窗口尺寸分析中的 `cascading_select.xml` 链接，以及 ChildWindow 方案中的绝对路径链接；当前文档本地链接检查为 0 失效。
- **历史文档**：`docs/misc/specs`、进度记录与历史分析中保留的旧名属于历史快照，不做改写；当前参考文档中无已删除别名引用。

本轮仅文档变更，未编译。

