# global.xml 注释精简与 Global.md 重写计划

> 状态：**待执行**。本文档只记录计划与已决策项，尚未修改 `global.xml` 与 `docs/Global.md`。
>
> 关联文件：
> - `bin/resources/themes/default/global.xml`
> - `docs/Global.md`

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

### 2.2 不强制“续行 4 空格 / 固定属性顺序 / 属性数大于 3 时每行一个”

**不做**机械格式化，保持现有“按类名对齐 + 同类样式连续排列”的写法。

原因：XML 属性逐行折开会明显降低同类样式之间的横向对照效率；同类按钮/列表样式并排阅读时，当前写法更直观。

仅保留以下零散修正（不改变排版风格）：

- 删除多余空格（如 `btn_global_gray_80x30`、`btn_global_color_red`、`checkbox_2` 中的双空格）；
- 删除行尾空白；
- 统一同级分组之间的空行数量。

## 3. global.xml 注释精简原则（待执行）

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
   - 7.2 继承：`class` 引用另一个 Class（如 `btn_global_base → btn_wnd_base → btn_wnd_*`）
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
- 所有示例优先引用仓库中真实存在的类（如 `window_title_bar`、`btn_global_blue_80x30`）。

### 4.3 与 global.xml 的分工

- `global.xml`：只保留导航和一句话说明，读者能快速定位；
- `Global.md`：承担完整说明，避免同一细节在两处重复维护。

## 5. 其它待改进项（来自可读性分析）

按优先级排列，均**尚未执行**：

| 优先级 | 项目 | 位置 | 建议 |
| --- | --- | --- | --- |
| P1 | 文件头补全命名规范 | `global.xml` 文件头 | 补充前缀、`_base`、变体后缀、`control_name`、`wndinactive_*` 的完整速查 |
| P1 | `btn_global_base` 名不副实 | `btn_global_base` / `btn_global` | 改名（如 `btn_common_base`），或让 `btn_global` 继承它 |
| P1 | `control_name` 取值不统一 | `btn_wnd_settings_11` | `settings` 改为 `btn_window_settings`（需同步查找该名字的代码） |
| P2 | `_11` 后缀含义不明且不统一 | `btn_wnd_*_11`、`btn_exit_fullscreen` | 统一为 `_win11`，或在文件头说明 |
| P2 | 两种“全屏”易混淆 | `btn_wnd_fullscreen_11` / `btn_view_fullscreen_11` | 后者改为 `btn_page_fullscreen` 一类语义名 |
| P2 | 类名写死颜色/尺寸 | `btn_global_*_80x30`、`progress_horizontal_blue`、`slider_*_blue` | 改用语义化变体名，尺寸/颜色交给属性或主题色 |
| P2 | 拼写风格不一致 | `richedit_base` 与 `rich_edit_*` | 统一为 `rich_edit_*` 或 `richedit_*` |
| P2 | 无意义数字后缀 | `option_1/2`、`checkbox_1/2`、`rich_edit_spin2` | 改为描述性后缀（`_small`、`_compact`、`_border`） |
| P3 | 继承树不可见 | 按钮、下拉框分组 | 在分组摘要中写明继承链 |
| P3 | 同类变体重复定义 | `progress_*`、`slider_*` | 让变体类继承默认类，只覆盖差异属性 |
| P3 | 一次性样式混入通用区 | `btn_exit_fullscreen`、`btn_recycle` | 集中到分组末尾或单独小节 |
| P3 | 窗口级 Class 与控件级混排 | `popup_window`、`menu_window` | 单列“窗口级样式”并标注作用对象 |
| P4 | 双空格/行尾空白 | 多处 | 清理（唯一保留的格式类修改） |

## 6. 建议执行顺序

1. 先重写 `docs/Global.md`，把命名规范、继承关系、`control_name`、`wndinactive_*` 等内容落成文档；
2. 再按第 3 节精简 `global.xml` 注释，逐组替换为“一句话 + 指向文档”；
3. 最后处理第 5 节的命名类改进（涉及类名变更时，同步示例 XML 与少量 C++ 查找代码）；
4. 每完成一类改动即构建 Debug x64，并抽样截图验证外观（basic / panel）。

## 7. 约束与未决问题

- 本文档只是计划，当前不修改任何代码、资源或现有文档；
- 重写 `Global.md` 时是否需要同步提供英文版（`docs/Global.en.md`）待确认；
- 命名类改进若涉及类名删除/重命名，是否需要保留旧类名别名（`Alias`）以兼容第三方项目，待确认。
