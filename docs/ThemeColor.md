简体中文 | [English](ThemeColor.en.md)

# 主题颜色配置参考（ThemeColor）

本文说明如何编写 nim_duilib 的主题颜色 XML，包括 `global.xml` 的结构、`ThemeColor` 属性、命名规范、强调色派生、主题扩展和校验方法。

- 主题的目录结构、启动参数和运行时切换，请先阅读 [Theme.md](Theme.md)。
- 本文主要面向需要新增/修改主题颜色、制作自定义主题的开发者。
- 运行时只读取 `ThemeColor` 的 `value`；`role`、`derived_from`、`adjust`、`support_accent` 主要由主题生成器/主题编辑器使用。

---

## 目录

- [1. 文件结构](#1-文件结构)
- [2. 快速示例](#2-快速示例)
- [3. 命名规范](#3-命名规范)
- [4. 节点与属性](#4-节点与属性)
- [5. adjust 调整公式](#5-adjust-调整公式)
- [6. 强调色派生（可选）](#6-强调色派生可选)
- [7. 新增或修改主题](#7-新增或修改主题)
- [8. 校验与工具](#8-校验与工具)
- [9. 常见错误](#9-常见错误)

---

## 1. 文件结构

主题颜色定义在主题目录的 `global.xml` 中。典型的主题目录：

```text
resources/
└── themes/
    ├── default/
    │   └── global.xml          # 公用资源（Class、字体、变量等）
    ├── color_light/
    │   └── global.xml          # 浅色主题颜色
    └── color_dark/
        └── global.xml          # 深色主题颜色
```

`global.xml` 的根节点是 `<Global>`，主题相关节点包括：

```xml
<Global>
    <Theme .../>
    <ThemeMeta>...</ThemeMeta>
    <ThemeColor .../>
    <ThemeColor .../>
</Global>
```

- `default/global.xml`：所有主题共享的 Class、字体、变量等资源。
- `color_light/global.xml`、`color_dark/global.xml`：各自定义一套同名颜色。
- 同一个颜色名应在深色和浅色主题中都存在，避免切换主题后颜色缺失。
- 颜色名可以理解为“语义变量”，窗口 XML 只引用名称，不直接绑定具体色值。

---

## 2. 快速示例

一个最小的浅色主题颜色文件：

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Global>
    <Theme name="Light" type="color" style="light" version="2.0"/>

    <ThemeColor name="color_blue" value="#FF0078D4"
                type="common" category="basic_color" role="primary"/>

    <ThemeColor name="bg_window_main" value="#FFF4F4F4"
                type="window" category="bg_color" role="neutral"/>

    <ThemeColor name="text_default" value="#FF1A1A1A"
                type="text" category="text_color" role="neutral"/>
</Global>
```

在窗口 XML 中按颜色名引用：

```xml
<VBox bkcolor="bg_window_main">
    <Label text="Hello" normal_text_color="text_default"/>
</VBox>
```

切换主题时，`bg_window_main`、`text_default` 这些名称不变，duilib 会从当前主题中取同名 `ThemeColor` 的 `value`。

---

## 3. 命名规范

### 3.1 属性名

所有 XML 属性名使用 `snake_case`：

```text
derived_from
support_accent
contrast_bg
comment_cn
```

不要写成 `derivedFrom`、`supportAccent`。

### 3.2 颜色名

推荐格式：

```text
{用途前缀}_{组件名}[_{子组件}][_{状态}]
```

| 部分 | 规则 | 示例 |
| :--- | :--- | :--- |
| 用途前缀 | `bg_` 背景 | `bg_window_main`、`bg_btn_normal` |
| | `border_` 边框 | `border_btn_normal`、`border_window` |
| | `text_` 文本/前景 | `text_default`、`text_btn_disabled` |
| | `color_` 基础调色板 | `color_blue`、`color_gray` |
| 状态后缀 | `_normal` 常态 | `bg_btn_normal` |
| | `_hovered` 悬停 | `bg_btn_hovered` |
| | `_pressed` 按下 | `bg_btn_pressed` |
| | `_disabled` 禁用 | `text_btn_disabled` |
| | `_focused` 聚焦 | `border_control_focused` |
| | `_selected` 选中 | `bg_tab_ctrl_item_selected` |
| | `_inactive` 窗口非激活 | `bg_titlebar_inactive` |

约定：

- 新增状态统一使用 `_hovered` / `_focused`；少量历史颜色保留 `_hover`，只用于兼容旧 XML。
- 颜色名全局唯一，不要用 `color1`、`temp` 这类无语义名称。
- 同一个颜色在浅色/深色主题中使用完全相同的 `name`。

---

## 4. 节点与属性

### 4.1 `<Theme>` 主题元信息

```xml
<Theme name="Light" type="color" style="light" accent_support="true" version="2.0"/>
```

| 属性 | 必填 | 取值 | 说明 |
| :--- | :---: | :--- | :--- |
| `name` | ✅ | `Light` / `Dark` 等 | 主题显示名 |
| `type` | ✅ | `color` / `icon` / `combined` / `base` | 主题类型 |
| `style` | ✅ | `light` / `dark` / `base` / `combined` | 主题风格 |
| `accent_support` | - | `true` / `false` | 主题级能力声明；生成器实际按每个颜色的 `support_accent` 处理 |
| `version` | - | `2.0` | XML 格式版本号 |

`style="dark"` 时，duilib 会将当前主题识别为深色主题，影响阴影、SVG 替换色等默认行为。

### 4.2 `<ThemeMeta>` 主题元数据

```xml
<ThemeMeta>
    <Property name="author" value="nim_duilib"/>
    <Property name="contrast_ratio" value="7.2"/>
    <Property name="accent_color" value="#FF0078D4"/>
    <Property name="base_luminance" value="light"/>
    <Property name="description" value="Light theme"/>
</ThemeMeta>
```

`ThemeMeta` 保存任意键值，常用约定：

| Property name | 说明 |
| :--- | :--- |
| `author` | 主题作者或来源 |
| `contrast_ratio` | 主题默认对比度，用于无障碍检查 |
| `accent_color` | 主题出厂强调色锚点 |
| `base_luminance` | 整体明暗基调：`light` / `dark` |
| `description` | 主题说明 |

这些属性主要用于主题编辑器和检查工具，运行时不会改变颜色查找规则。

### 4.3 `<ThemeColor>` 颜色定义

```xml
<ThemeColor
    name="bg_btn_normal"
    value="#FF0078D4"
    type="button"
    category="bg_color"
    role="primary"
    derived_from="color_blue"
    adjust="lightness:+10"
    fixed="false"
    support_accent="true"
    contrast_bg="bg_window_main"
    comment_cn="主按钮背景"
    comment_en="Primary button background"/>
```

| 属性 | 必填 | 类型 | 说明 |
| :--- | :---: | :--- | :--- |
| `name` | ✅ | string | 颜色唯一标识，程序中按此名称引用 |
| `value` | ✅ | ARGB | 颜色值，格式 `#AARRGGBB`，Alpha 在前 |
| `type` | ✅ | string | 控件类型分组，如 `common`、`button`、`menu`、`window` |
| `category` | ✅ | string | 用途分类：`basic_color`、`bg_color`、`text_color`、`border_color` |
| `role` | - | enum | 颜色角色，见下文 |
| `derived_from` | - | string | 派生来源颜色名 |
| `adjust` | - | string | 派生调整公式 |
| `fixed` | - | bool | `true` 表示不参与强调色/派生计算 |
| `support_accent` | - | bool | 是否使用主题强调色生成 |
| `contrast_bg` | - | string | 对比度检查使用的背景色名，仅检查工具使用 |
| `comment_cn` / `comment_en` | - | string | 中英文注释 |

`type` 是组件分组，取值可随控件扩展，例如：

```text
common, text, window, button, menu, menu_bar,
list_ctrl, combo, tab_ctrl, richedit,
property_grid, address_bar, scroll_bar
```

`category` 建议固定为以下四类：

| 取值 | 说明 |
| :--- | :--- |
| `basic_color` | 基础调色板色，如 `color_blue`、`color_red` |
| `bg_color` | 所有控件/窗口的背景色 |
| `text_color` | 文本/前景色 |
| `border_color` | 边框、分割线颜色 |

### 4.4 `role` 取值

| role | 语义 | 强调色替换 |
| :--- | :--- | :--- |
| `primary` | 主色锚点 | 被新强调色替换 |
| `primary_light` | 主色亮变体 | 从主色重新派生 |
| `primary_dark` | 主色暗变体 | 从主色重新派生 |
| `semantic_success` | 成功语义色 | 保持不变 |
| `semantic_success_light` | 成功语义色亮变体 | 保持不变 |
| `semantic_error` | 错误语义色 | 保持不变 |
| `semantic_error_light` | 错误语义色亮变体 | 保持不变 |
| `semantic_error_dark` | 错误语义色暗变体 | 保持不变 |
| `semantic_warning` | 警告语义色 | 保持不变 |
| `neutral` | 中性灰度/固定色 | 保持不变 |

强调色派生是**可选功能**。如果只是维护浅色/深色两套固定颜色，可以只使用 `name`、`value`、`type`、`category`。

---

## 5. adjust 调整公式

`adjust` 只在 `derived_from` 存在时使用，由主题生成器计算最终颜色值。

语法：

```text
属性:符号数值[,属性:符号数值]*
```

支持属性：

| 属性 | 颜色空间 | 说明 | 示例 |
| :--- | :--- | :--- | :--- |
| `lightness` | HSL | 明度调整 | `lightness:+15` |
| `saturation` | HSL | 饱和度调整 | `saturation:-10` |
| `chroma` | HCL | 感知彩度调整 | `chroma:+20` |
| `luminance` | CIE | 感知明度调整 | `luminance:-5` |
| `alpha` | ARGB | 透明度调整，0~255 | `alpha:128` |

示例：

```xml
<!-- 明度提高 15 -->
adjust="lightness:+15"

<!-- 明度降低 12，同时提高饱和度 -->
adjust="lightness:-12,saturation:+5"

<!-- 深色主题按钮悬停态 -->
adjust="lightness:+20,saturation:-15"
```

注意：

- 数值范围通常为 0~100；`alpha` 为 0~255。
- 多个调整项用英文逗号分隔。
- 公式写错时，主题检查工具应给出错误；运行时只使用生成后的 `value`。

---

## 6. 强调色派生（可选）

强调色派生用于“用户选择一个主色，整套主题自动生成”的场景，通常由 `ThemeGenerator` 或 [ColorThemeMgr.html](Tools/ColorThemeMgr.html) 完成。

核心概念：

- **锚点（Anchor）**：`role="primary"` 的颜色，是派生链的根。
- **派生（Derive）**：`derived_from` 指向源颜色，`adjust` 描述如何计算。
- **固定（Fixed）**：`fixed="true"` 的颜色不参与生成。
- **强调色开关（support_accent）**：`true` 时该颜色使用主题强调色。

示例：

```xml
<!-- 主色锚点 -->
<ThemeColor name="color_blue" value="#FF0078D4"
            role="primary" fixed="false"/>

<!-- 主色亮变体 -->
<ThemeColor name="color_blue_light" value="#FF3D9EFF"
            role="primary_light"
            derived_from="color_blue"
            adjust="lightness:+15"
            fixed="false"/>

<!-- 主色暗变体 -->
<ThemeColor name="color_blue_dark" value="#FF005A9E"
            role="primary_dark"
            derived_from="color_blue"
            adjust="lightness:-15"
            fixed="false"/>

<!-- 语义红色：不参与强调色替换 -->
<ThemeColor name="color_red" value="#FFDC2626"
            role="semantic_error" fixed="true"/>
```

派生顺序：

1. 找到 `role="primary"` 的锚点，替换成新的强调色。
2. 按 `derived_from` 依赖关系排序。
3. 依次计算派生色；`fixed="true"` 的颜色跳过。
4. 循环引用或缺失的 `derived_from` 应被视为配置错误。

> 运行时不会重新计算派生链；主题切换只是加载另一份已生成好的 `global.xml`。如果希望运行时替换强调色，需要先用主题生成器生成目标主题，再调用 `SwitchColorTheme()`。

---

## 7. 新增或修改主题

新增一套颜色主题：

1. 复制 `themes/color_light` 为 `themes/color_mytheme`。
2. 修改 `themes/color_mytheme/global.xml` 中的 `<Theme>`：

```xml
<Theme name="MyTheme" type="color" style="light" version="2.0"/>
```

3. 修改 `<ThemeColor>` 的 `value`，或调整 `derived_from` / `adjust`。
4. 如果同时维护深色版本，复制并修改 `style="dark"`。
5. 启动时指定：

```cpp
resParam.colorThemePath = ui::FilePath(_T("color_mytheme"));
```

或者在运行时切换：

```cpp
ui::GlobalManager::Instance().Theme().SwitchColorTheme(
    ui::FilePath(_T("color_mytheme")));
```

6. 运行主题检查工具，确认浅色/深色颜色矩阵一致。

新增颜色时：

- 必须同时添加到 `color_light/global.xml` 和 `color_dark/global.xml`，名称保持一致。
- 在窗口 XML 或 Class 中引用颜色名，不要直接写死 ARGB。
- 颜色名一旦发布，尽量只增不改，避免破坏已有主题资源。

---

## 8. 校验与工具

### 8.1 推荐命令

```bash
# 校验深/浅主题颜色矩阵、ThemeColor 字段、Alias、SVG 颜色映射
python docs/Tools/check_theme.py

# 校验布局 XML 中的颜色、字体、图片等资源引用
python docs/Tools/lint_xml.py
```

工具使用说明见 [XmlTools.md](XmlTools.md)。

### 8.2 检查清单

| 检查项 | 预期 |
| :--- | :--- |
| 颜色名唯一 | 同一个 `global.xml` 中 `name` 不重复 |
| 深浅主题一致 | `color_light` 与 `color_dark` 的颜色名集合一致 |
| ARGB 格式 | 所有 `value` 匹配 `#AARRGGBB` |
| 派生源存在 | 每个 `derived_from` 都能找到同名颜色 |
| 派生无环 | `derived_from` 依赖没有循环 |
| adjust 合法 | 公式符合 `属性:符号数值` 语法 |
| fixed/support_accent | 取值只使用 `true` / `false` |
| role 合法 | 使用本文列出的枚举值 |
| 引用存在 | XML 中引用的颜色名都已在主题中定义 |

---

## 9. 常见错误

### 9.1 `type` / `style` 大小写错误

`<Theme>` 的 `type` 和 `style` 使用小写：

```xml
<Theme name="Light" type="color" style="light"/>
```

不要写成 `type="Color"`、`style="Light"`。

### 9.2 只改了一个主题

只修改 `color_light`，忘记修改 `color_dark`，切换主题后会出现颜色缺失或旧颜色。新增颜色时务必同时更新两套主题。

### 9.3 颜色名重复

同名 `ThemeColor` 会导致后定义覆盖前定义。用 `check_theme.py` 或编辑器搜索确认名称唯一。

### 9.4 ARGB 格式错误

正确格式是 `#AARRGGBB`，Alpha 在最前面。例如半透明黑色：

```xml
<ThemeColor name="bg_overlay" value="#80000000" .../>
```

### 9.5 派生链断裂

`derived_from="color_blue"` 时，必须存在 `name="color_blue"` 的颜色。删除或重命名锚点后，要同步更新所有派生项。

### 9.6 运行时切换后仍显示旧颜色

- 确认新主题目录已放到 `themes/` 下。
- 确认 `SwitchColorTheme()` 的路径与目录名一致。
- 单窗口通过 `OpenColorTheme()` 加载了独立颜色时，全局切换不会影响它。
- 必要时清理主题缓存后重新加载。

---

相关文档：

- [Theme.md](Theme.md)：主题目录、启动参数、切换和跟随系统。
- [Global.md](Global.md)：`global.xml` 中的字体、Class、变量和图片。
- [Control.md](Control.md)：控件颜色属性。
- [XmlTools.md](XmlTools.md)：主题检查和 XML 校验工具。
