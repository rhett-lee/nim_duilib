English | [简体中文](ThemeColor.md)

> Last synced: 2026-11-30

# Theme Color Configuration Reference (ThemeColor)

This document explains how to write nim_duilib theme color XML, including the `global.xml` structure, `ThemeColor` attributes, naming rules, accent color derivation, theme extension, and validation.

- For theme directory structure, startup parameters, and runtime switching, read [Theme.en.md](Theme.en.md) first.
- This document is mainly for developers who add or modify theme colors and create custom themes.
- At runtime, only the `value` of `ThemeColor` is read. `role`, `derived_from`, `adjust`, and `support_accent` are mainly used by the theme generator/editor.

---

## Table of Contents

- [1. File Structure](#1-file-structure)
- [2. Quick Example](#2-quick-example)
- [3. Naming Rules](#3-naming-rules)
- [4. Nodes and Attributes](#4-nodes-and-attributes)
- [5. adjust Formula](#5-adjust-formula)
- [6. Accent Color Derivation (Optional)](#6-accent-color-derivation-optional)
- [7. Adding or Modifying a Theme](#7-adding-or-modifying-a-theme)
- [8. Validation and Tools](#8-validation-and-tools)
- [9. Common Mistakes](#9-common-mistakes)

---

## 1. File Structure

Theme colors are defined in the theme directory's `global.xml`. A typical theme layout:

```text
resources/
└── themes/
    ├── default/
    │   └── global.xml          # Shared resources (Class, fonts, variables, etc.)
    ├── color_light/
    │   └── global.xml          # Light theme colors
    └── color_dark/
        └── global.xml          # Dark theme colors
```

The root node of `global.xml` is `<Global>`. Theme-related nodes include:

```xml
<Global>
    <Theme .../>
    <ThemeMeta>...</ThemeMeta>
    <ThemeColor .../>
    <ThemeColor .../>
</Global>
```

- `default/global.xml`: Classes, fonts, variables, and other resources shared by all themes.
- `color_light/global.xml` and `color_dark/global.xml`: each defines the same set of color names.
- Every color name should exist in both the light and dark themes to avoid missing colors after switching.
- Color names act as semantic variables. Window XML references the name instead of a literal color value.

---

## 2. Quick Example

A minimal light theme color file:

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

Reference colors by name in window XML:

```xml
<VBox bkcolor="bg_window_main">
    <Label text="Hello" normal_text_color="text_default"/>
</VBox>
```

When the theme changes, names such as `bg_window_main` and `text_default` stay the same, and duilib loads the `value` of the same-named `ThemeColor` from the current theme.

---

## 3. Naming Rules

### 3.1 Attribute Names

All XML attribute names use `snake_case`:

```text
derived_from
support_accent
contrast_bg
comment_cn
```

Do not use `derivedFrom` or `supportAccent`.

### 3.2 Color Names

Recommended format:

```text
{purpose_prefix}_{component}[_{subcomponent}][_{state}]
```

| Part | Rule | Example |
| :--- | :--- | :--- |
| Purpose prefix | `bg_` background | `bg_window_main`, `bg_btn_normal` |
| | `border_` border | `border_btn_normal`, `border_window` |
| | `text_` text/foreground | `text_default`, `text_btn_disabled` |
| | `color_` base palette | `color_blue`, `color_gray` |
| State suffix | `_normal` normal | `bg_btn_normal` |
| | `_hovered` hovered | `bg_btn_hovered` |
| | `_pressed` pressed | `bg_btn_pressed` |
| | `_disabled` disabled | `text_btn_disabled` |
| | `_focused` focused | `border_control_focused` |
| | `_selected` selected | `bg_tab_ctrl_item_selected` |
| | `_inactive` inactive window | `bg_titlebar_inactive` |

Conventions:

- Use `_hovered` and `_focused` for new states. A few legacy colors keep `_hover` only for old XML compatibility.
- Color names must be globally unique. Avoid meaningless names such as `color1` or `temp`.
- The same color must use exactly the same `name` in the light and dark themes.

---

## 4. Nodes and Attributes

### 4.1 `<Theme>` Metadata

```xml
<Theme name="Light" type="color" style="light" accent_support="true" version="2.0"/>
```

| Attribute | Required | Value | Description |
| :--- | :---: | :--- | :--- |
| `name` | ✅ | `Light` / `Dark`, etc. | Display name of the theme |
| `type` | ✅ | `color` / `icon` / `combined` / `base` | Theme type |
| `style` | ✅ | `light` / `dark` / `base` / `combined` | Theme style |
| `accent_support` | - | `true` / `false` | Theme-level capability declaration; the generator actually uses each color's `support_accent` |
| `version` | - | `2.0` | XML format version |

When `style="dark"`, duilib treats the current theme as a dark theme, which affects defaults such as shadows and SVG replacement colors.

### 4.2 `<ThemeMeta>` Metadata

```xml
<ThemeMeta>
    <Property name="author" value="nim_duilib"/>
    <Property name="contrast_ratio" value="7.2"/>
    <Property name="accent_color" value="#FF0078D4"/>
    <Property name="base_luminance" value="light"/>
    <Property name="description" value="Light theme"/>
</ThemeMeta>
```

`ThemeMeta` stores arbitrary key-value pairs. Common conventions:

| Property name | Description |
| :--- | :--- |
| `author` | Theme author or source |
| `contrast_ratio` | Default contrast ratio for accessibility checks |
| `accent_color` | Factory accent color anchor |
| `base_luminance` | Overall light/dark base: `light` / `dark` |
| `description` | Theme description |

These properties are mainly used by theme editors and validation tools. They do not change runtime color lookup.

### 4.3 `<ThemeColor>` Color Definition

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

| Attribute | Required | Type | Description |
| :--- | :---: | :--- | :--- |
| `name` | ✅ | string | Unique color identifier used by the program |
| `value` | ✅ | ARGB | Color value in `#AARRGGBB` format; alpha comes first |
| `type` | ✅ | string | Control type group, such as `common`, `button`, `menu`, or `window` |
| `category` | ✅ | string | Purpose category: `basic_color`, `bg_color`, `text_color`, or `border_color` |
| `role` | - | enum | Color role; see below |
| `derived_from` | - | string | Name of the source color |
| `adjust` | - | string | Derivation adjustment formula |
| `fixed` | - | bool | `true` means it does not participate in accent/derivation calculation |
| `support_accent` | - | bool | Whether to generate this color from the theme accent color |
| `contrast_bg` | - | string | Background color name used for contrast checks; validation tools only |
| `comment_cn` / `comment_en` | - | string | Chinese/English comments |

`type` is a component group and may be extended with controls, for example:

```text
common, text, window, button, menu, menu_bar,
list_ctrl, combo, tab_ctrl, richedit,
property_grid, address_bar, scroll_bar
```

`category` should stay within the following four values:

| Value | Description |
| :--- | :--- |
| `basic_color` | Base palette colors such as `color_blue` and `color_red` |
| `bg_color` | Backgrounds of windows and controls |
| `text_color` | Text/foreground colors |
| `border_color` | Borders and separator colors |

### 4.4 `role` Values

| role | Meaning | Accent replacement |
| :--- | :--- | :--- |
| `primary` | Primary color anchor | Replaced by the new accent color |
| `primary_light` | Light primary variant | Re-derived from the primary color |
| `primary_dark` | Dark primary variant | Re-derived from the primary color |
| `semantic_success` | Success semantic color | Unchanged |
| `semantic_success_light` | Light success variant | Unchanged |
| `semantic_error` | Error semantic color | Unchanged |
| `semantic_error_light` | Light error variant | Unchanged |
| `semantic_error_dark` | Dark error variant | Unchanged |
| `semantic_warning` | Warning semantic color | Unchanged |
| `neutral` | Neutral gray/fixed color | Unchanged |

Accent derivation is **optional**. If you only maintain a fixed light/dark pair, you can use just `name`, `value`, `type`, and `category`.

---

## 5. adjust Formula

`adjust` is used only when `derived_from` is present. The theme generator calculates the final color.

Syntax:

```text
property:signed_value[,property:signed_value]*
```

Supported properties:

| Property | Color space | Description | Example |
| :--- | :--- | :--- | :--- |
| `lightness` | HSL | Lightness adjustment | `lightness:+15` |
| `saturation` | HSL | Saturation adjustment | `saturation:-10` |
| `chroma` | HCL | Perceptual chroma adjustment | `chroma:+20` |
| `luminance` | CIE | Perceptual luminance adjustment | `luminance:-5` |
| `alpha` | ARGB | Alpha adjustment, 0–255 | `alpha:128` |

Examples:

```xml
<!-- Increase lightness by 15 -->
adjust="lightness:+15"

<!-- Decrease lightness by 12 and increase saturation -->
adjust="lightness:-12,saturation:+5"

<!-- Dark theme button hover state -->
adjust="lightness:+20,saturation:-15"
```

Notes:

- Values are usually in the 0–100 range; `alpha` uses 0–255.
- Separate multiple adjustments with commas.
- Invalid formulas should be reported by theme validation tools. At runtime, only the generated `value` is used.

---

## 6. Accent Color Derivation (Optional)

Accent derivation is used for scenarios where the user selects one primary color and the whole theme is generated automatically. It is usually performed by `ThemeGenerator` or [ColorThemeMgr.html](Tools/ColorThemeMgr.html).

Core concepts:

- **Anchor**: a color with `role="primary"`; the root of the derivation chain.
- **Derive**: `derived_from` points to the source color and `adjust` describes the calculation.
- **Fixed**: `fixed="true"` colors do not participate in generation.
- **Accent switch**: when `support_accent="true"`, the color uses the theme accent color.

Example:

```xml
<!-- Primary color anchor -->
<ThemeColor name="color_blue" value="#FF0078D4"
            role="primary" fixed="false"/>

<!-- Light primary variant -->
<ThemeColor name="color_blue_light" value="#FF3D9EFF"
            role="primary_light"
            derived_from="color_blue"
            adjust="lightness:+15"
            fixed="false"/>

<!-- Dark primary variant -->
<ThemeColor name="color_blue_dark" value="#FF005A9E"
            role="primary_dark"
            derived_from="color_blue"
            adjust="lightness:-15"
            fixed="false"/>

<!-- Semantic red: not replaced by the accent color -->
<ThemeColor name="color_red" value="#FFDC2626"
            role="semantic_error" fixed="true"/>
```

Derivation order:

1. Find the `role="primary"` anchor and replace it with the new accent color.
2. Sort by `derived_from` dependencies.
3. Calculate derived colors in order; skip colors with `fixed="true"`.
4. Treat circular references or missing `derived_from` values as configuration errors.

> Runtime does not recalculate the derivation chain. Switching themes simply loads another generated `global.xml`. To replace the accent color at runtime, first generate the target theme with the theme generator, then call `SwitchColorTheme()`.

---

## 7. Adding or Modifying a Theme

To add a color theme:

1. Copy `themes/color_light` to `themes/color_mytheme`.
2. Edit the `<Theme>` element in `themes/color_mytheme/global.xml`:

```xml
<Theme name="MyTheme" type="color" style="light" version="2.0"/>
```

3. Change `value` in `<ThemeColor>` entries, or adjust `derived_from` / `adjust`.
4. If you also maintain a dark version, copy and modify it with `style="dark"`.
5. Specify it at startup:

```cpp
resParam.colorThemePath = ui::FilePath(_T("color_mytheme"));
```

Or switch at runtime:

```cpp
ui::GlobalManager::Instance().Theme().SwitchColorTheme(
    ui::FilePath(_T("color_mytheme")));
```

6. Run the theme validation tool to confirm the light/dark color matrix is consistent.

When adding colors:

- Add the color to both `color_light/global.xml` and `color_dark/global.xml` with the same name.
- Reference the color name in window XML or Classes; do not hard-code ARGB values.
- Once published, prefer adding color names over changing them to avoid breaking existing theme resources.

---

## 8. Validation and Tools

### 8.1 Recommended Commands

```bash
# Validate the light/dark color matrix, ThemeColor fields, aliases, and SVG color mappings
python docs/Tools/check_theme.py

# Validate color, font, image, and other resource references in layout XML
python docs/Tools/lint_xml.py
```

See [XmlTools.md](XmlTools.md) for tool usage.

### 8.2 Checklist

| Check | Expected |
| :--- | :--- |
| Unique names | No duplicate `name` values in the same `global.xml` |
| Light/dark consistency | `color_light` and `color_dark` have the same color name set |
| ARGB format | Every `value` matches `#AARRGGBB` |
| Derivation source | Every `derived_from` resolves to an existing color |
| No cycles | `derived_from` dependencies have no cycles |
| Valid adjust | Formulas follow `property:signed_value` syntax |
| fixed/support_accent | Values are only `true` / `false` |
| Valid role | Only roles listed in this document are used |
| Existing references | Every color name referenced by XML is defined in the theme |

---

## 9. Common Mistakes

### 9.1 Incorrect type / style case

`<Theme>` uses lowercase `type` and `style`:

```xml
<Theme name="Light" type="color" style="light"/>
```

Do not write `type="Color"` or `style="Light"`.

### 9.2 Only one theme is updated

If you change `color_light` but forget `color_dark`, switching themes may show missing or stale colors. Always update both themes when adding a color.

### 9.3 Duplicate color names

Duplicate `ThemeColor` names cause later definitions to override earlier ones. Use `check_theme.py` or search the editor to confirm uniqueness.

### 9.4 Invalid ARGB format

The correct format is `#AARRGGBB`, with alpha first. For example, semi-transparent black:

```xml
<ThemeColor name="bg_overlay" value="#80000000" .../>
```

### 9.5 Broken derivation chain

If `derived_from="color_blue"`, a color named `color_blue` must exist. When deleting or renaming an anchor, update all derived entries too.

### 9.6 Old colors remain after switching

- Confirm the new theme directory is under `themes/`.
- Confirm the path passed to `SwitchColorTheme()` matches the directory name.
- If a single window loaded its own colors through `OpenColorTheme()`, a global switch will not affect it.
- Clear the theme cache and reload if necessary.

---

Related documents:

- [Theme.en.md](Theme.en.md): theme directories, startup parameters, switching, and following the system.
- [Global.en.md](Global.en.md): fonts, Classes, variables, and images in `global.xml`.
- [Control.en.md](Control.en.md): control color attributes.
- [XmlTools.en.md](XmlTools.en.md): theme checks and XML validation tools.
