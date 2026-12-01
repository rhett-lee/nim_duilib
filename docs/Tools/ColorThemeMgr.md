简体中文 | [English](ColorThemeMgr.en.md)

> 最后更新：2026-12-01

# ColorThemeMgr 主题配色编辑器使用说明

ColorThemeMgr 是 nim_duilib 自带的单文件主题配色编辑器（`docs/Tools/ColorThemeMgr.html`），用于查看、编辑、生成和校验颜色主题 XML。它直接处理 `bin/resources/themes/color_light/global.xml`、`bin/resources/themes/color_dark/global.xml` 这类颜色主题文件，无需编译，用浏览器打开即可使用。

## 一、快速开始

1. 用浏览器打开 `docs/Tools/ColorThemeMgr.html`。
2. 点击顶部「打开XML主题文件」，选择需要修改的 `global.xml`。
3. 通过颜色卡片手动微调，或展开「生成新配色方案」批量生成。
4. 点击「保存修改」下载新的主题 XML，替换原文件后运行程序验证效果。

> 生成的 XML 是完整的 `global.xml`。建议先在主题副本上试验，确认无误后再覆盖原文件。

### 界面区域

| 区域 | 作用 |
|------|------|
| 顶部工具栏 | 打开/保存主题、导入/导出配置、撤销/重做、历史、生成新配色方案、编辑器深色模式、分组方式、全部折叠、搜索 |
| 主题信息栏 | 显示主题名、style、type、版本、ThemeMeta 和修改数量 |
| 实时预览 | 基础组件、交互控件、数据展示、状态反馈四个页签，使用当前颜色实时渲染 |
| 颜色卡片区 | 按原始顺序、Type 或 Category 分组显示颜色，可搜索、折叠 |
| 统计与关系区 | 颜色总数、修改数、派生关系数、对比度达标率、派生关系网络入口 |
| 颜色属性面板 | 设置 Role、contrast_bg，查看类型/类别/中英文注释，锁定颜色 |
| 派生关系编辑器 | 选择源颜色并编写调整公式，快速建立或清除派生关系 |

## 二、主题文件与颜色模型

### 2.1 XML 结构

```xml
<Global>
    <Theme name="Light" type="color" style="light" accent_support="true" version="2.0"/>
    <ThemeMeta>
        <Property name="base_color" value="#FFF4F4F4"/>
        <Property name="accent_color" value="#FF0078D4"/>
        <Property name="base_luminance" value="light"/>
    </ThemeMeta>

    <ThemeColor name="bg_window_main" value="#FFF4F4F4"
                type="window" category="bg_color" role="neutral"
                derived_from="" adjust="" fixed="false"
                support_accent="false" contrast_bg=""
                comment_cn="主窗口/面板背景" comment_en="Main window/panel background"/>
</Global>
```

| 节点/属性 | 说明 |
|-----------|------|
| `Theme@style` | `light` 或 `dark`，决定生成时的明暗基准 |
| `Theme@accent_support` | 主题是否支持强调色 |
| `ThemeMeta` | 主题元信息，常用 `base_color`、`accent_color`、`base_luminance`、`contrast_ratio` |
| `ThemeColor@name` | 语义色名，代码中通过该名称引用 |
| `ThemeColor@value` | 8 位 ARGB，格式 `#AARRGGBB` |
| `ThemeColor@type` | 控件/使用场景类型，如 `window`、`button`、`text`、`border` |
| `ThemeColor@category` | 颜色类别，如 `basic_color`、`bg_color`、`text_color`、`border_color`、`accent_color` |
| `ThemeColor@role` | 语义角色，如 `primary`、`neutral`、`semantic_error` |
| `ThemeColor@derived_from` | 派生源颜色名；为空表示独立颜色 |
| `ThemeColor@adjust` | 派生调整公式；为空时默认继承源颜色（生成器会尝试推断原始偏移） |
| `ThemeColor@fixed` | `true` 表示锁定颜色，所有生成功能都会跳过 |
| `ThemeColor@support_accent` | `true` 表示参与强调色主题生成 |
| `ThemeColor@contrast_bg` | 需要检查对比度的背景色名，多个用逗号分隔 |
| `ThemeColor@comment_cn/en` | 中英文注释；编辑时应保持两种语言同步 |

### 2.2 颜色格式与状态后缀

- 所有颜色值统一为 `#AARRGGBB`，例如 `#FF0078D4`。
- 颜色名后缀表示交互状态，生成器会据此计算 hover/pressed 等颜色：
  - `_normal`
  - `_hovered`、`_hover`
  - `_pressed`、`_press`
  - `_disabled`、`_disable`
  - `_focused`、`_focus`
  - `_selected`、`_checked`
  - `_inactive`、`_visited`
  - `_on`、`_off`
- 后缀只是命名约定；真正的语义仍由 `type`、`category`、`role` 和颜色名共同决定。

### 2.3 派生公式语法

`derived_from` 指定源颜色，`adjust` 指定调整方式。公式由逗号分隔的若干操作组成，按书写顺序执行：

| 属性 | 含义 | 示例 |
|------|------|------|
| `lightness:+/-/*/=` | 亮度，百分比 | `lightness:+20`、`lightness:=80` |
| `saturation:+/-/*/=` | 饱和度，百分比 | `saturation:-30` |
| `hue:+/-/*/=` | 色相，百分比；100% 对应 360° | `hue:+58`（约 +208.8°） |
| `alpha:+/-/*/=` | 透明度，百分比 | `alpha:=70` |
| `invert` | RGB 反相 | `invert` |

示例：

```text
derived_from="color_blue" adjust="lightness:+20"
derived_from="bg_window_main" adjust="invert,lightness:+8,alpha:-15"
derived_from="border_control_normal" adjust="lightness:+10,saturation:-30,alpha:=70"
```

注意：`hue` 会被严格限制在 `0 ≤ H < 360`，不做取模回绕。

## 三、生成新配色方案

点击顶部「生成新配色方案」展开面板。面板包含三张卡片：基础色主题、强调色主题、高对比度主题。三者的共同规则：

- 只修改已存在的颜色，不新增或删除 `ThemeColor`。
- `fixed="true"` 的颜色一律跳过。
- 完成后会刷新预览、统计、对比度检查，并写入撤销历史。
- 生成结果需要点击「保存修改」才会写入 XML 文件。

### 3.1 基础色主题生成

#### 参数

| 参数 | 默认值 | 说明 |
|------|--------|------|
| 基础主色 | `#3B82F6` | 整个主题的色相基准。加载 XML 后会由 `ThemeMeta.base_color` 初始化；纯色值输入框可手动修改 |
| 配色类型 | 单色系 | 单色系、互补色、分裂互补色、邻近色、三角色、四色配色、四方配色 |
| 亮度步长 | `12` | 范围 3–25，控制方案色与状态色的明暗差异幅度 |
| 饱和度级别 | `100` | 范围 10–120；仅在关闭「智能生成模式」时生效 |
| 色温调整 | 不调整 | 偏暖 +15°、暖色 +30°、偏冷 -15°、冷色 -30°，作用于基础色色相 |
| 智能生成模式 | 开启 | 开启时按控件类型/语义分类生成；关闭时所有颜色统一走配色方案计算 |
| 保护对比度 | 开启 | 文本与背景、SVG 与窗口背景的对比度兜底 |
| 保持灰度色不变 | 开启 | 原始为灰阶的颜色只调整亮度，不强行染色（语义色、交互色、强调色除外） |
| 按钮风格 | 中性色 | `neutral` 为白/灰系按钮；`accent` 为强调色按钮 |
| 窗口关闭按钮使用红色 | 开启 | 关闭按钮使用红色语义；该颜色若为 `fixed="true"` 则不会改变 |
| 保存派生公式到XML | 开启 | 把本次计算使用的派生公式写回 `adjust`，便于后续维护 |

#### 生成流程

1. 读取基础色并转为 HSL，应用色温偏移，得到本次生成的基准色相和饱和度。
2. 关闭智能模式时，所有颜色按所选配色类型计算色相和亮度。
3. 开启智能模式时，按颜色名称、`type`、`category` 分类处理：

| 分类 | 识别方式（示例） | 生成策略 |
|------|------------------|----------|
| 窗口/卡片/标题栏/容器/内容/列表/菜单/编辑框背景 | `bg_*` 且属于对应 `type` | 表面亮度由主题 `style`（light/dark）决定；基础色只提供色相和少量饱和度，避免鲜艳基础色把背景压成中间调 |
| 文本 | `text_*`、`category="text_color"` | 正文、次要、禁用、链接分档；链接与强调文本跟随强调色 |
| 边框 | `border_*` | 按控件、窗口、按钮、分割线、焦点环分档，保持与背景的层次 |
| 语义色 | `color_success/error/warning/accent/...` | 成功绿、错误/危险红、警告琥珀；`color_accent` 跟随强调色 |
| 交互元素 | `*_btn_*`、`primary`、`selected`、`focused` | 按按钮风格生成；hover/pressed/disabled/focused/selected 做亮度偏移 |
| SVG | `border_svg_*` | 反相并提高与窗口背景的对比度 |
| 新控件 | `switch`、`badge`、`avatar`、`tag` | 开关轨道、角标、头像、标签按各自明暗层级生成 |
| 其他 | 未命中上述规则 | 使用所选配色方案兜底计算 |

4. 派生色统一在第二阶段处理：
   - 按派生深度从浅到深计算，避免多级派生使用旧源色。
   - `adjust` 为空时，优先根据源色与目标色的原始关系推断公式；无法推断则直接继承源色。
   - 勾选「保存派生公式到XML」时，推断/使用的非空公式会写回 `adjust`。
5. 后处理：
   - 「保护对比度」开启时，正文文本与表面背景按 WCAG AA 4.5:1 兜底；SVG 与窗口背景单独检查。
   - 「保持灰度色不变」开启时，灰阶颜色不被强行染色。
   - 角标、头像、开关、按钮、进度条、滚动条、分割线、选中态、半透明蒙层/斑马纹不参与正文对比度判断，避免正文被错误提亮。
6. 刷新预览、统计、对比度检查，写入撤销历史，并提示本次修改的颜色数量。

> 智能模式下，配色类型主要影响没有明确语义的颜色；窗口、文本、边框等仍按控件规则生成。若希望配色类型对整体影响更明显，可关闭「智能生成模式」。

### 3.2 强调色主题生成

| 参数 | 默认值 | 说明 |
|------|--------|------|
| 强调色基础色 | `#0078D4` | 加载 XML 后由 `ThemeMeta.accent_color` 初始化 |
| 强调色强度 | `80` | 范围 10–100，步长 5，作为混合比例 |
| 混合模式 | HSL 混合 | `hue` 用强调色替换色相并保留原亮度，饱和度取原色与强调色的较大值（勾选「保持原饱和度」时完全保留）；`hsl` 混合色相/饱和度并保留或智能调整亮度；`rgb` 三通道线性混合；`overlay` 色相取强调色、饱和取较大值、亮度取平均 |
| 应用范围 | 所有支持强调色的颜色 | 也可限定为按钮、链接、边框 |
| 自动调整亮度 | 开启 | HSL 模式下根据原颜色亮度调整，保证可见性 |
| 保持原饱和度 | 关闭 | 开启后不改变原颜色饱和度 |
| 窗口关闭按钮使用红色 | 开启 | 关闭按钮红色语义；`fixed="true"` 时无效 |

规则：

- 只处理 `support_accent="true"` 且未锁定的颜色。
- 应用范围会进一步筛选：按钮类、链接类、边框类，或按钮/链接/主色/选中/焦点/开关/滑块/进度/图标等交互元素。
- hover/pressed/disabled/focused/selected 在上述结果上再做状态亮度调整。
- 对比度保护：与 `bg_window_main` 保证至少 3.0:1；若颜色声明了 `contrast_bg`，再按 4.5:1 检查。

### 3.3 高对比度主题生成

| 预设 | 背景 | 文字 | 强调色 | 边框 |
|------|------|------|--------|------|
| 夜空 Night Sky | `#FF121212` | `#FFFFFFFF` | `#FF4FC1FF` | `#FF333333` |
| 水生 Aquatic（默认） | `#FF1A2C42` | `#FFFFFFFF` | `#FF00A6FF` | `#FF2A4466` |
| 沙漠 Desert | `#FF3A2E2A` | `#FFF5E8D8` | `#FFFFA54D` | `#FF5C4F46` |
| 黄昏 Dusk | `#FF2A2438` | `#FFF2D388` | `#FFFFB44F` | `#FF4A425C` |

规则：

- 面板标注对比度等级为 WCAG 2.1 AAA（≥7:1），色值不可自定义。
- 按类别覆盖背景、文本、边框和强调色：
  - 普通背景使用预设背景色。
  - 文本使用预设文字色。
  - 边框、分隔线使用预设边框色。
  - 角标、开关选中轨道、滚动条滑块使用强调色；开关未选中轨道使用边框色。
  - 滚动条轨道保持半透明，滑块/按钮不透明。
- hover/pressed/disabled/focused/selected 根据预设背景的明暗做亮度偏移。
- 第二阶段会对声明了 `contrast_bg` 的文本执行 4.5:1 兜底校正。
- `fixed="true"` 的颜色仍然跳过；当前浅色/深色主题中的窗口关闭按钮颜色是固定的，因此该预设下不会自动变为红色。

### 3.4 生成结果说明

- 生成后颜色值统一为 8 位大写 ARGB。
- 状态提示会给出本次修改的颜色数量；若没有颜色变化，会提示「没有颜色需要修改」。
- 生成操作可通过「撤销」回退。
- 生成只改变颜色值和派生公式，不修改 `Theme@name`、`style` 等主题标识。

## 四、手动编辑与辅助功能

### 4.1 颜色卡片

- 颜色块左侧为当前值，右侧为原始值对比。
- 支持颜色选择器和 ARGB 输入框直接修改。
- 卡片会显示 Type、Category、Role、派生来源、锁定状态和修改标记。
- 点击「属性」打开右侧属性面板。

### 4.2 颜色属性面板

- **Role**：颜色角色，下拉项会根据当前主题中实际存在的 Role 动态补齐。
- **contrast_bg**：选择该颜色需要检查对比度的背景色，可多选；留空表示不检查。
- **锁定颜色**：等价于 `fixed="true"`，锁定后生成和派生计算都会跳过该颜色。
- 面板同时显示类型、类别和中英文注释。

### 4.3 派生关系编辑器与关系网络

- 选择源颜色，填写 `adjust` 公式后应用，可建立或更新 `derived_from`。
- 提供常用公式预设，也可以直接清空派生关系。
- 「派生关系网络」以图形方式展示源颜色与派生颜色的连接，便于检查派生链。
- 「AI识别派生关系」会给出基于颜色差异的派生建议，应用前请人工确认。

### 4.4 对比度检查（WCAG 2.1）

- 仅对声明了 `contrast_bg` 的颜色计算。
- 判定等级：`AAA`（≥7:1）、`AA`（≥4.5:1）、`AA Large`（≥3:1，大文本）、不达标。
- 统计区显示整体达标率；可对单条不达标项执行修复。

### 4.5 撤销、重做与历史

- 「撤销 / 重做」支持 `Ctrl+Z` / `Ctrl+Y`。
- 「历史」保存操作快照，可回到某个编辑或生成步骤。
- 生成配色、导入配置、手动改色都会写入历史。

### 4.6 导入与导出配置

**导出配置**（顶部「导出配置」下拉）：

- JSON：包含颜色值、原始值、Role、派生来源、公式。
- CSS / SCSS / LESS：把颜色名转为变量名（`_` → `-`）并输出变量。
- 仅导出已修改的颜色：JSON，每个颜色含 `originalValue`、`value`、`isChanged` 等字段。

**导入配置**：

- JSON：支持标准配置、仅修改颜色配置、键值对配置。
- XML：与「打开XML主题文件」行为一致，会重新加载整个主题。

## 五、保存与验证

点击「保存修改」后：

1. 写回每个 `ThemeColor` 的 `value`、`comment_cn/en`、`role`、`derived_from`、`adjust`、`contrast_bg`、`support_accent`、`fixed`。
2. 同步 `ThemeMeta`：
   - `base_color` 更新为当前 `bg_window_main` 的值。
   - `accent_color` 更新为当前 `color_accent` 的值。
   - `base_luminance` 按当前主题样式写为 `light` 或 `dark`。
3. 下载文件名格式为 `<主题名>_global.xml`，例如 `Light_global.xml`、`Dark_global.xml`。

验证建议：

- 将下载的 XML 放回 `bin/resources/themes/color_light/` 或 `color_dark/`，保留原文件备份。
- 运行 ThemeColor 示例或实际程序，切换浅色/深色主题检查效果。
- 当前浅色主题和深色主题各有 206 个 `ThemeColor`，生成后颜色数量应保持不变。

## 六、常见问题

| 问题现象 | 原因与解决方法 |
|----------|----------------|
| 应用后部分颜色没有变化 | 该颜色可能 `fixed="true"`；或开启了「保持灰度色不变」；或它是有派生源的颜色，实际变化体现在源色上。可先解除锁定，再检查 `derived_from`/`adjust` |
| 窗口关闭按钮仍是红色/没有变化 | 当前主题中关闭按钮颜色是 `fixed="true"`，所有生成功能都会跳过。需要手动解锁并修改 |
| 切换配色类型后整体变化不明显 | 智能生成模式开启时，窗口、文本、边框等按控件规则生成，配色类型主要影响无语义颜色。可关闭「智能生成模式」再对比 |
| 选了鲜艳的基础色，背景仍然很浅/很深 | 这是预期行为：表面亮度由主题明暗决定，基础色只影响色相和少量饱和度，避免背景变成中间调 |
| 正文或链接变成灰色/白色 | 检查「保持灰度色不变」和「保护对比度」；对比度保护会在背景过暗/过亮时调整文本亮度。必要时调整 `contrast_bg` 或关闭保护后手动微调 |
| 派生颜色调整没有写入 XML | 需要勾选「保存派生公式到XML」；公式为空或无法推断时不会写入 |
| 保存后找不到文件 | 浏览器会下载 `<主题名>_global.xml`；请检查浏览器下载目录 |
| 修改数量为 0 | 当前参数生成的结果与现有颜色一致，或所有颜色都被锁定；可调整基础色/配色类型/亮度步长后重试 |

## 七、注意事项

- 主题 XML 中的颜色应使用语义色名，不要在窗口 XML 中硬编码色值。
- `fixed="true"` 是强约束：生成、强调色、高对比度、派生重算都会跳过。
- `adjust` 中的 `hue` 是百分比，不是角度；`hue:+58` 表示约 +208.8°。
- 中英文注释应同步维护，避免 `comment_cn` 与 `comment_en` 语义不一致。
- 生成结果是整套主题文件，覆盖前请先备份并运行示例验证。
