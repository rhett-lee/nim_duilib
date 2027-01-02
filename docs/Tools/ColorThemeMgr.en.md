English | [简体中文](ColorThemeMgr.md)

> Last updated: 2026-12-01

# ColorThemeMgr Theme Editor Guide

ColorThemeMgr is a single-file theme editor shipped with nim_duilib (`docs/Tools/ColorThemeMgr.html`). It is used to view, edit, generate, and validate color theme XML files. It works directly with color themes such as `bin/resources/themes/color_light/global.xml` and `bin/resources/themes/color_dark/global.xml`. No build step is required; open it in a browser.

## 1. Quick Start

1. Open `docs/Tools/ColorThemeMgr.html` in a browser.
2. Click **Open XML theme file** and select the `global.xml` to edit.
3. Fine-tune colors on the color cards, or expand **Generate new color scheme** for batch generation.
4. Click **Save changes** to download the new theme XML, replace the original file, and verify in the application.

> The generated file is a complete `global.xml`. Try it on a copy of the theme first, and replace the original only after verification.

### UI Areas

| Area | Purpose |
|------|---------|
| Top toolbar | Open/save theme, import/export config, undo/redo, history, generate panel, editor dark mode, grouping, collapse all, search |
| Theme info bar | Theme name, style, type, version, ThemeMeta, and change count |
| Live preview | Four tabs: basic components, interactive controls, data display, status feedback |
| Color cards | Colors grouped by original order, Type, or Category; searchable and collapsible |
| Statistics and relations | Total colors, changed colors, derived relations, contrast pass rate, derivation network |
| Color attribute panel | Set Role and contrast_bg, view type/category/bilingual comments, lock a color |
| Derivation editor | Choose a source color and edit the adjustment formula to create or clear derivation links |

## 2. Theme File and Color Model

### 2.1 XML Structure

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

| Node/attribute | Description |
|----------------|-------------|
| `Theme@style` | `light` or `dark`; determines the light/dark baseline for generation |
| `Theme@accent_support` | Whether the theme supports an accent color |
| `ThemeMeta` | Theme metadata, commonly `base_color`, `accent_color`, `base_luminance`, `contrast_ratio` |
| `ThemeColor@name` | Semantic color name referenced by code |
| `ThemeColor@value` | 8-digit ARGB in `#AARRGGBB` format |
| `ThemeColor@type` | Control/usage type, such as `window`, `button`, `text`, `border` |
| `ThemeColor@category` | Color category, such as `basic_color`, `bg_color`, `text_color`, `border_color`, `accent_color` |
| `ThemeColor@role` | Semantic role, such as `primary`, `neutral`, `semantic_error` |
| `ThemeColor@derived_from` | Source color name; empty means an independent color |
| `ThemeColor@adjust` | Derivation formula; when empty, the source color is inherited (the generator tries to infer the original offset) |
| `ThemeColor@fixed` | `true` locks the color; all generators skip it |
| `ThemeColor@support_accent` | `true` means the color participates in accent theme generation |
| `ThemeColor@contrast_bg` | Background color names for contrast checks, comma-separated |
| `ThemeColor@comment_cn/en` | Bilingual comments; keep both languages in sync when editing |

### 2.2 Color Format and State Suffixes

- All values use 8-digit `#AARRGGBB`, for example `#FF0078D4`.
- A name suffix represents an interaction state. Generators use it to calculate hover/pressed colors:
  - `_normal`
  - `_hovered`, `_hover`
  - `_pressed`, `_press`
  - `_disabled`, `_disable`
  - `_focused`, `_focus`
  - `_selected`, `_checked`
  - `_inactive`, `_visited`
  - `_on`, `_off`
- Suffixes are naming conventions only; the actual semantics are determined by `type`, `category`, `role`, and the color name.

### 2.3 Derivation Formula Syntax

`derived_from` specifies the source color, and `adjust` specifies the adjustment. A formula is a comma-separated list of operations executed in written order:

| Property | Meaning | Example |
|----------|---------|---------|
| `lightness:+/-/*/=` | Lightness, percentage | `lightness:+20`, `lightness:=80` |
| `saturation:+/-/*/=` | Saturation, percentage | `saturation:-30` |
| `hue:+/-/*/=` | Hue, percentage; 100% maps to 360° | `hue:+58` (about +208.8°) |
| `alpha:+/-/*/=` | Alpha, percentage | `alpha:=70` |
| `invert` | RGB inversion | `invert` |

Examples:

```text
derived_from="color_blue" adjust="lightness:+20"
derived_from="bg_window_main" adjust="invert,lightness:+8,alpha:-15"
derived_from="border_control_normal" adjust="lightness:+10,saturation:-30,alpha:=70"
```

Note: `hue` is clamped to `0 ≤ H < 360`; it does not wrap modulo 360.

## 3. Generate New Color Scheme

Click **Generate new color scheme** in the top toolbar. The panel contains three cards: base color theme, accent theme, and high-contrast theme. Common rules:

- Only existing colors are modified; no `ThemeColor` is added or removed.
- Colors with `fixed="true"` are always skipped.
- After generation, the preview, statistics, and contrast results are refreshed and the operation is added to undo history.
- Results are written to XML only after clicking **Save changes**.

### 3.1 Base Color Theme

#### Parameters

| Parameter | Default | Description |
|-----------|---------|-------------|
| Base color | `#3B82F6` | Hue basis for the whole theme. After loading XML it is initialized from `ThemeMeta.base_color`; the color input can be changed manually |
| Scheme type | Monochromatic | Monochromatic, complementary, split complementary, analogous, triadic, tetradic, square |
| Brightness step | `12` | Range 3–25; controls the lightness difference of scheme and state colors |
| Saturation level | `100` | Range 10–120; only effective when **Smart generation** is off |
| Color temperature | No adjustment | Warm +15°, warm +30°, cool −15°, cool −30°; shifts the base hue |
| Smart generation | On | When on, colors are generated by control type/semantics; when off, all colors use the selected scheme |
| Protect contrast | On | Contrast fallback for text/background and SVG/window background |
| Keep grayscale colors | On | Grayscale colors only change lightness, not hue (semantic, interactive, and accent colors are excluded) |
| Button style | Neutral | `neutral` uses white/gray buttons; `accent` uses accent-colored buttons |
| Red close button | On | Close buttons use red semantics; ignored when the color is `fixed="true"` |
| Save derivation formulas to XML | On | Writes the formulas used in this run back to `adjust` |

#### Generation Flow

1. Read the base color, convert it to HSL, apply the temperature shift, and obtain the base hue/saturation.
2. With smart generation off, all colors are computed from the selected scheme.
3. With smart generation on, colors are classified by name, `type`, and `category`:

| Category | Recognition (examples) | Strategy |
|----------|------------------------|----------|
| Window/card/title bar/container/content/list/menu/edit backgrounds | `bg_*` with the corresponding `type` | Surface lightness comes from the theme `style` (light/dark); the base color only contributes hue and a small amount of saturation, so a vivid base color does not turn surfaces into mid-tones |
| Text | `text_*`, `category="text_color"` | Primary, secondary, disabled, and link tiers; links and accent text follow the accent color |
| Borders | `border_*` | Separate tiers for controls, windows, buttons, split lines, and focus rings |
| Semantic colors | `color_success/error/warning/accent/...` | Success green, error/danger red, warning amber; `color_accent` follows the accent color |
| Interactive elements | `*_btn_*`, `primary`, `selected`, `focused` | Generated by button style; hover/pressed/disabled/focused/selected use lightness offsets |
| SVG | `border_svg_*` | Inverted and kept contrasted with the window background |
| New controls | `switch`, `badge`, `avatar`, `tag` | Switch tracks, badges, avatars, and tags use their own lightness tiers |
| Others | No rule matched | Computed from the selected scheme |

4. Derived colors are handled in a second pass:
   - Computed by derivation depth from shallow to deep, so multi-level chains never use stale sources.
   - When `adjust` is empty, the generator infers a formula from the original source/target relationship; if inference fails, the source color is inherited.
   - With **Save derivation formulas to XML** enabled, non-empty inferred/used formulas are written back to `adjust`.
5. Post-processing:
   - With **Protect contrast** on, body text is checked against surfaces at WCAG AA 4.5:1; SVG is checked separately against the window background.
   - With **Keep grayscale colors** on, grayscale colors are not tinted.
   - Badges, avatars, switches, buttons, progress bars, scrollbars, split lines, selection states, and semi-transparent overlays/stripes are excluded from body-text contrast checks to avoid incorrectly lightening text.
6. Refresh preview, statistics, and contrast results, add an undo entry, and report the number of modified colors.

> In smart mode, the scheme type mainly affects colors without explicit semantics; windows, text, and borders still follow control rules. To make the scheme type more visible, turn off **Smart generation**.

### 3.2 Accent Theme

| Parameter | Default | Description |
|-----------|---------|-------------|
| Accent base color | `#0078D4` | Initialized from `ThemeMeta.accent_color` after loading XML |
| Accent intensity | `80` | Range 10–100, step 5; used as the blend ratio |
| Blend mode | HSL blend | `hue`: replace hue with the accent color while keeping original lightness; saturation uses the larger of the original and accent values (fully preserved when **Keep original saturation** is on); `hsl`: blend hue/saturation and keep or smart-adjust lightness; `rgb`: linear RGB blend; `overlay`: accent hue, max saturation, average lightness |
| Scope | All accent-enabled colors | Can be limited to buttons, links, or borders |
| Auto brightness | On | In HSL mode, adjusts brightness by the original lightness for visibility |
| Keep original saturation | Off | When on, the original saturation is preserved |
| Red close button | On | Red close-button semantics; ignored when `fixed="true"` |

Rules:

- Only colors with `support_accent="true"` that are not locked are processed.
- Scope further filters buttons, links, borders, or interactive elements such as buttons/links/primary/selected/focused/switch/slider/progress/icons.
- hover/pressed/disabled/focused/selected apply additional lightness adjustments to the blended result.
- Contrast protection: at least 3.0:1 against `bg_window_main`; if the color declares `contrast_bg`, an additional 4.5:1 check is applied.

### 3.3 High-Contrast Theme

| Preset | Background | Text | Accent | Border |
|--------|------------|------|--------|--------|
| Night Sky | `#FF121212` | `#FFFFFFFF` | `#FF4FC1FF` | `#FF333333` |
| Aquatic (default) | `#FF1A2C42` | `#FFFFFFFF` | `#FF00A6FF` | `#FF2A4466` |
| Desert | `#FF3A2E2A` | `#FFF5E8D8` | `#FFFFA54D` | `#FF5C4F46` |
| Dusk | `#FF2A2438` | `#FFF2D388` | `#FFFFB44F` | `#FF4A425C` |

Rules:

- The panel labels the contrast level as WCAG 2.1 AAA (≥7:1); the preset values are not customizable.
- Backgrounds, text, borders, and accent colors are overridden by category:
  - Normal backgrounds use the preset background.
  - Text uses the preset text color.
  - Borders and split lines use the preset border color.
  - Badges, switch "on" tracks, and scrollbar thumbs use the accent color; switch "off" tracks use the border color.
  - Scrollbar tracks stay semi-transparent; thumbs/buttons are opaque.
- hover/pressed/disabled/focused/selected use lightness offsets based on the preset background lightness.
- A second pass enforces a 4.5:1 fallback for text colors that declare `contrast_bg`.
- `fixed="true"` colors are still skipped. In the current light/dark themes the window close-button colors are fixed, so they do not turn red under this preset.

### 3.4 Generation Results

- Values are normalized to 8-digit uppercase ARGB.
- The status message reports the number of modified colors; if nothing changes, it reports that no color needs modification.
- Generation can be reverted with **Undo**.
- Generation changes color values and derivation formulas only; identifiers such as `Theme@name` and `style` are not modified.

## 4. Manual Editing and Auxiliary Features

### 4.1 Color Cards

- The left part of the swatch is the current value; the right part compares with the original value.
- Edit directly with the color picker or the ARGB input.
- Cards show Type, Category, Role, derivation source, lock state, and change marker.
- Click **Attributes** to open the right-side panel.

### 4.2 Color Attribute Panel

- **Role**: color role. The dropdown is dynamically completed with roles actually present in the current theme.
- **contrast_bg**: background colors used for contrast checks; multi-select. Empty means no check.
- **Lock color**: equivalent to `fixed="true"`; generation and derivation recalculation skip the color.
- The panel also displays type, category, and bilingual comments.

### 4.3 Derivation Editor and Network

- Choose a source color and enter an `adjust` formula to create/update `derived_from`.
- Common formula presets are available; derivation can also be cleared.
- The **derivation network** visualizes source-to-derived links for chain inspection.
- **AI derivation suggestions** propose relationships based on color differences; review before applying.

### 4.4 Contrast Check (WCAG 2.1)

- Only colors that declare `contrast_bg` are checked.
- Levels: `AAA` (≥7:1), `AA` (≥4.5:1), `AA Large` (≥3:1 for large text), and failing.
- The statistics area shows the overall pass rate; individual failing entries can be fixed.

### 4.5 Undo, Redo, and History

- **Undo / Redo** support `Ctrl+Z` / `Ctrl+Y`.
- **History** stores operation snapshots so you can return to an edit or generation step.
- Generation, config import, and manual color edits are all recorded.

### 4.6 Import and Export

**Export config** (top **Export config** dropdown):

- JSON: color values, original values, Role, derivation source, and formula.
- CSS / SCSS / LESS: color names become variable names (`_` → `-`).
- Changed colors only: JSON where each color contains `originalValue`, `value`, `isChanged`, and related fields.

**Import config**:

- JSON: standard config, changed-colors config, or key-value config.
- XML: behaves like **Open XML theme file** and reloads the whole theme.

## 5. Save and Verify

After clicking **Save changes**:

1. Each `ThemeColor` writes back `value`, `comment_cn/en`, `role`, `derived_from`, `adjust`, `contrast_bg`, `support_accent`, and `fixed`.
2. `ThemeMeta` is synchronized:
   - `base_color` becomes the current `bg_window_main` value.
   - `accent_color` becomes the current `color_accent` value.
   - `base_luminance` becomes `light` or `dark` according to the theme style.
3. The download file name is `<theme name>_global.xml`, for example `Light_global.xml` or `Dark_global.xml`.

Verification:

- Put the downloaded XML back under `bin/resources/themes/color_light/` or `color_dark/`, keeping a backup of the original.
- Run the ThemeColor example or the real application and switch between light/dark themes.
- The current light and dark themes each contain 206 `ThemeColor` entries; generation must not change that count.

## 6. Troubleshooting

| Symptom | Cause and solution |
|---------|--------------------|
| Some colors do not change | The color may be `fixed="true"`; **Keep grayscale colors** may be on; or it is a derived color whose source changed instead. Unlock it first and check `derived_from`/`adjust` |
| Window close button stays red/unchanged | Close-button colors in the current themes are `fixed="true"`, so all generators skip them. Unlock and edit manually if needed |
| Scheme type barely changes the result | With smart generation on, windows/text/borders follow control rules and the scheme mainly affects non-semantic colors. Turn off **Smart generation** to compare |
| A vivid base color still produces light/dark surfaces | Expected: surface lightness comes from the theme style; the base color only contributes hue and a little saturation |
| Text or links become gray/white | Check **Keep grayscale colors** and **Protect contrast**. Contrast protection adjusts text lightness on very dark/light backgrounds. Adjust `contrast_bg` or disable protection and fine-tune manually |
| Derived adjustments are not written to XML | Enable **Save derivation formulas to XML**; empty or uninferable formulas are not written |
| Cannot find the saved file | The browser downloads `<theme name>_global.xml`; check the download folder |
| Change count is 0 | The parameters produce the same colors as the current theme, or all colors are locked. Change the base color/scheme/brightness step and retry |

## 7. Notes

- Use semantic color names in theme XML; do not hard-code color values in window XML.
- `fixed="true"` is a hard constraint: generation, accent themes, high-contrast themes, and derivation recalculation all skip it.
- `hue` in `adjust` is a percentage, not degrees; `hue:+58` means about +208.8°.
- Keep `comment_cn` and `comment_en` semantically consistent.
- The generated output is a complete theme file. Back it up and verify with the example before replacing the original.
