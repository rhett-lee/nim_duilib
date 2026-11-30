English | [简体中文](Global.md)

# Global (Global Styles)

`global.xml` is the theme's global style resource: it defines fonts, colors, variables, and reusable control styles (Class) in one place, so the same style is not repeated across window XML files.

After `GlobalManager::Startup`, the framework loads [global.xml](../bin/resources/themes/default/global.xml) from the skin resource directory. The bundled `default` theme defines only "structural styles" (fonts, size variables, Class); color values live in `themes/color_dark` and `themes/color_light`, and styles reference color names so themes can be switched.

## Find by Task

| What I want to do | Where to read |
| :--- | :--- |
| Add or change colors | Section 4 below and [ThemeColor.en.md](ThemeColor.en.md) |
| Add fonts or font files | Sections 2 and 3 below |
| Reuse control styles and understand `Class` | Section 7 below |
| Define `${variables}` | Section 5 below |
| Include other global resource files | Section 8 below |
| Configure the render backend | Section 9 below |
| Troubleshoot colors/Classes not taking effect | Section 11 below |
| Change control-specific color attributes | [Control.en.md](Control.en.md) |
| Change theme directories or switch themes | [Theme.en.md](Theme.en.md) |

## Contents

1. Overview and Loading Flow
2. Default Font Names and Fallback Fonts
3. Fonts (Font) and Font Files (FontFile)
4. Colors (ThemeColor / TextColor)
5. Variables (Var) and `${}` Expansion
6. Images (Normal, Animated, SVG)
7. Reusable Styles (Class)
8. Including Other Global Resource Files (Include)
9. Global Render Backend Configuration (render_backend_type)
10. Global Resource Management Interfaces
11. FAQ and Migration

## 1. Overview and Loading Flow

### 1.1 Loading flow

1. Read global render settings on the `<Global>` root node (`render_backend_type`, `vsync`, `msaa`); see [§9](#9-global-render-backend-configuration-render_backend_type);
2. Walk child nodes **in document order** and register `Var`, `FontFile`, `DefaultFontFamilyNames`, `FallbackFontFamilyNames`, `Font`, `ThemeColor`/`TextColor`, `Class`, `Alias`;
3. When `Include` is encountered, parse the referenced file immediately (see [§8](#8-including-other-global-resource-files-include));
4. `Theme` only carries theme metadata (name/type/style/version) and is skipped during registration;
5. After registration, `class`, color names, font IDs, and `${variable}` in window XML can be resolved.

> **Order matters**: for settings expanded at parse time (colors, font files, etc.), the `Var` must be defined first; `Class` inheritance (`class="base"`) requires the base class to be registered already. With `Include`, the same "later loaded overrides earlier loaded" rule applies across files.

### 1.2 Child tags of the root node

| Tag | Purpose | Required |
| --- | --- | --- |
| `Theme` | Theme metadata: name, type, style, version | Yes |
| `ThemeMeta` | Extra metadata (author, description); informational only | No |
| `Var` | Defines variables for `${NAME}` expansion | No |
| `DefaultFontFamilyNames` | Default body-font list | No |
| `FallbackFontFamilyNames` | Fallback font list (Emoji, extended CJK, etc.) | No |
| `FontFile` | Registers font files shipped with the app | No |
| `Font` | Defines font IDs | No |
| `ThemeColor` / `TextColor` | Defines color names and values | No |
| `Class` | Defines reusable control styles | No |
| `Alias` | Name-compatibility alias (old → new) | No |
| `Include` | Includes another `<Global>` resource file | No |

### 1.3 Theme metadata (Theme)

```xml
<Theme name="Default" type="base" style="combined" version="2.0"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `Default` | Theme name used by `ThemeManager` |
| type | | string | `base` | Theme type; see [Theme.en.md](./Theme.en.md) §5.1 |
| style | | string | `combined` | Theme style; see [Theme.en.md](./Theme.en.md) §5.2 |
| version | | string | `2.0` | Theme format version; informational |

### 1.4 Theme metadata (ThemeMeta)

```xml
<ThemeMeta>
    <Property name="author" value="nim_duilib"/>
    <Property name="description" value="Default theme with base control styles"/>
</ThemeMeta>
```

`Property` entries under `ThemeMeta` are descriptive only and are not parsed as styles; add or remove them freely.

## 2. Default and Fallback Fonts

### 2.1 DefaultFontFamilyNames

```xml
<DefaultFontFamilyNames
    windows="Microsoft YaHei, SimSun"
    macos="PingFang SC"
    linux="Noto Sans CJK SC"
    freebsd="Noto Sans CJK SC"/>
```

Configures the default font list per platform. Names are matched in order and the first installed font wins; separate names with a half-width comma.

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| windows | | string | `Microsoft YaHei, SimSun` | Font list for Windows |
| macos | | string | `PingFang SC` | Font list for macOS |
| linux | | string | `Noto Sans CJK SC` | Font list for Linux |
| freebsd | | string | `Noto Sans CJK SC` | Font list for FreeBSD |
| value | | string | `Microsoft YaHei,SimSun` | Read as a generic attribute only in builds without a platform macro; Windows/macOS/Linux/FreeBSD builds read only the matching platform attribute |

### 2.2 FallbackFontFamilyNames

When the default font lacks a character (Emoji, extended CJK, etc.), fonts in this list are tried in order; if none can display the character, the default body font is used.

```xml
<FallbackFontFamilyNames
    windows="Segoe UI Emoji, MingLiU-ExtB, SimSun-ExtB"
    macos="Apple Color Emoji, PingFang SC"
    linux="Noto Color Emoji, Source Han Serif CN"/>
```

Attributes are the same as `DefaultFontFamilyNames` (`windows`/`macos`/`linux`/`freebsd`/`value`).

## 3. Fonts (Font) and Font Files (FontFile)

### 3.1 Built-in font IDs

The theme provides font IDs named `system_<style>_<size>`:

- Styles: `regular`, `bold`, `underline`, `italic`, `strikeout`, `fullstyle`;
- Sizes: 12, 13, 14, 15, 16, 18, 20, 22;
- Default font: `system_regular_14`.

Legacy IDs (`system_12` to `system_22`) are kept only for old XML; use the new IDs in new code.

### 3.2 Defining a font

```xml
<Font id="example_font_12" name="system" size="12" bold="true" underline="true"/>
```

```xml
<Button text="Hello Button" font="example_font_12"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| id | | string | `system_bold_14` | Font ID referenced by the `font` attribute |
| name | | string | `system` / `Microsoft YaHei` | Font name; `system` means the system default font |
| size | 12 | int | `14` | Font size; 12≈Small Five, 14≈No. 5, 16≈Small Four, 19≈No. 4, 20≈Small Three, 21≈No. 3 |
| bold | false | bool | `true` | Bold |
| underline | false | bool | `true` | Underline |
| strikeout | false | bool | `true` | Strikeout |
| italic | false | bool | `true` | Italic |
| default | false | bool | `true` | Whether this is the default font; used when a control specifies none |

Font parsing is implemented in `WindowBuilder::ParseFontXmlNode`.

### 3.3 Font files (FontFile)

The default theme uses system fonts only. To ship fonts with the app (without installing them):

1. Put the font files in the `fonts` directory under the resource root (e.g. `bin/resources/fonts`; when resources are zipped, put them in the same directory inside the package);
2. Register the font files in `global.xml` (a complete family usually has regular, bold, italic, and bold-italic):

```xml
<FontFile file="MyFont-Regular.ttf" desc="MyFont, regular"/>
<FontFile file="MyFont-Bold.ttf" desc="MyFont, bold"/>
<FontFile file="MyFont-Italic.ttf" desc="MyFont, italic"/>
<FontFile file="MyFont-BoldItalic.ttf" desc="MyFont, bold italic"/>
```

3. Define a font ID with `Font`; `name` must be the font name **inside** the font file (not the file name):

```xml
<Font id="my_font_12" name="MyFont" size="12" bold="true"/>
```

4. Use the ID through the `font` attribute:

```xml
<Button text="Hello Button" font="my_font_12"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| file | | string | `MyFont-Regular.ttf` | Font file name; resolved under the resource root's `fonts` directory by default; `fonts/MyFont-Regular.ttf` also works |
| desc | | string | `MyFont, regular` | Description only |

Notes:

- `file` is first looked up under `<resource root>/fonts`, then under the resource root;
- `name` must match the internal font name exactly, including spaces and case, otherwise the font cannot be used;
- The font must contain the characters used by the UI (Simplified Chinese and English). Latin-only fonts (such as monospaced Roboto Mono) must not be used for Chinese, otherwise characters fall back or render incorrectly; RobotoMono under `bin/resources/fonts` is a reference;
- Fonts can also be loaded in code: `GlobalManager::Instance().Font().AddFontFile(fileName, desc)`;
- For multilingual UIs, verify after switching languages that font size, line height, and wrapping still fit the layout.

## 4. Colors (ThemeColor / TextColor)

### 4.1 Definition and usage

```xml
<ThemeColor name="text_default" value="#FFE5E7EB" type="text" category="text_color"
            fixed="false" comment_cn="Primary text/light gray white" comment_en="Primary text/light gray white"/>
```

```xml
<Label text="Hello Label" normal_text_color="text_default"/>
```

`ThemeColor` and `TextColor` are parsed identically; use `ThemeColor` in new code.

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `text_default` | Color name referenced by control attributes |
| value | | string | `#FFE5E7EB` | Color value; formats in §4.2 |
| type | | string | `text` | Functional type: `common`, `text`, `window`, `button`, `menu_bar`, `list_ctrl`, etc. (used by theme generation tools; ignored at runtime) |
| category | | string | `text_color` | Category: `basic_color`, `text_color`, `border_color`, `bg_color`, etc. (used by theme generation tools; ignored at runtime) |
| fixed | false | bool | `true` | When `true`, the value is fixed and the theme generator will not regenerate it (ignored at runtime) |
| comment_cn | | string | `Primary text` | Chinese comment (for tools and docs) |
| comment_en | | string | `Primary text` | English comment (for tools and docs) |

> Runtime parsing reads only `name` and `value`; `type`, `category`, `fixed`, `comment_cn`, and `comment_en` are used by `ThemeGenerator` and `docs/Tools`.

### 4.2 Valid color values

1. `#AARRGGBB`: 8 hex digits, ARGB;
2. `#RRGGBB`: 6 hex digits, RGB, treated as opaque;
3. Predefined color names: `Blue`, `Aqua`, etc.; names and values are defined in [UiColors.cpp](../duilib/Core/UiColors.cpp) and [UiColors.h](../duilib/Core/UiColors.h);
4. `0xAARRGGBB` / `0xRRGGBB` also work.

```xml
<Label text="Hello Label" normal_text_color="Aqua"/>
<Label text="Hello Label" normal_text_color="0xFF00FFFF"/>
<Label text="Hello Label" normal_text_color="0x00FFFF"/>
```

If the app supports theme switching, reference `ThemeColor` names instead of raw values so colors follow the theme.

### 4.3 Color naming rules

- Use `snake_case` in the form "usage prefix_component[_subcomponent][_state]";
- Usage prefixes: `bg_`, `border_`, `text_`, `color_`;
- State suffixes: `_normal`, `_hovered`, `_pressed`, `_disabled`, `_focused`, `_selected`;
- Inactive-window colors end with `_inactive` (e.g. `bg_titlebar_inactive`, `text_default_inactive`); see [Theme.md](./Theme.md) §4.5;
- The default theme keeps color values in `bin/resources/themes/color_dark` and `color_light`; a new color must be added to both themes with the same name. Run `python docs/Tools/check_theme.py` after changing the color matrix.

## 5. Variables (Var) and `${}` Expansion

### 5.1 Definition and usage

```xml
<Var name="SIZE_TITLEBAR_HEIGHT" value="36"/>
<Var name="PATH_BUTTON" value="public/button"/>
```

```xml
<Class name="window_title_bar" height="${SIZE_TITLEBAR_HEIGHT}" .../>
<Class name="btn_global_icon_primary"
       normal_image="file='${PATH_BUTTON}/btn_global_blue_80x30_normal.svg'"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `SIZE_TITLEBAR_HEIGHT` | Variable name; case-sensitive |
| value | | string | `36` | Variable value; referenced as `${name}` |

### 5.2 Expansion rules

- Expansion happens **while parsing**: `ThemeColor`, `FontFile`, `DefaultFontFamilyNames`, `FallbackFontFamilyNames`, etc. are expanded before registration;
- Those settings must follow the `Var` they reference; `Class` attributes are expanded twice (at parse time and at apply time), so ordering is more forgiving, but defining variables first is still recommended;
- Nested references (a value referencing another variable) are supported, up to 100 expansions; self or circular references (e.g. `A=${A}`) stop after the limit and remain unchanged instead of looping forever;
- Values are not expanded at definition time, only at use time;
- Variables apply only within `Global` resources and are not injected into control attributes; an unmatched `${}` is left as-is.

## 6. Images (Static, Animated, SVG)

Images are configured with inline attributes, e.g. `bkimage="file='...' width='24'"`. Use double quotes outside and single quotes (or braces `{}`) inside to avoid escaping.

### 6.1 Basic attributes

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| file | | string | `file='public/button/window-minimize.svg'` | Image path: relative to the XML file, relative to the resource root (e.g. `public/...`), or absolute |
| name | | string | `name='logo'` | Unique image name inside the control; retrievable with `Control::FindImageByName` |
| width | | string | `width='24'` / `width='75%'` | Display width (pixels or percentage); height scales proportionally if omitted |
| height | | string | `height='24'` | Display height; width scales proportionally if omitted |
| src | | rect | `src='10,5,60,40'` | Source sub-rectangle (left,top,right,bottom) for state images packed into one file |
| corner | | rect | `corner='4,2,6,9'` | Nine-patch stretch margins (left, top, right, bottom); values are independent |
| dest | | rect | `dest='10,20,60,70'` | Destination rectangle relative to the control's top-left; two values mean the top-left point only |
| dest_scale | true | bool | `dest_scale='false'` | Whether `dest` is scaled by DPI |
| dpi_scale | true | bool | `dpi_scale='false'` | Whether the image scales with screen DPI; also affects `width`/`height`/`src`/`corner` DPI handling |
| adaptive_dest_rect | false | bool | `adaptive_dest_rect='true'` | Scales the image proportionally to fit the destination, aligned by `halign`/`valign` |
| margin | | rect | `margin='2,0,2,0'` | Image margin inside the destination area |
| halign | | string | `halign='center'` | Horizontal alignment: `left`, `center`, `right` |
| valign | | string | `valign='center'` | Vertical alignment: `top`, `center`, `bottom` |
| fade | 255 | int | `fade='80'` | Opacity, 0 - 255 |

Nine-patch (`corner`): corners are not stretched, edges stretch along one axis, and the center is stretched by default (or tiled). `src` and `corner` are relative to the source image; if `width`/`height` are set, they are relative to the scaled size.

### 6.2 Tiling

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| xtiled | false | bool | `xtiled='true'` | Tile horizontally |
| full_xtiled | false | bool | `full_xtiled='true'` | Keep the whole image when tiling horizontally; only with `xtiled='true'` |
| ytiled | false | bool | `ytiled='true'` | Tile vertically |
| full_ytiled | false | bool | `full_ytiled='true'` | Keep the whole image when tiling vertically; only with `ytiled='true'` |
| tiled_margin | 0 | int | `tiled_margin='4'` | Gap between tiles; sets both x and y |
| tiled_margin_x | 0 | int | `tiled_margin_x='4'` | Horizontal tile gap |
| tiled_margin_y | 0 | int | `tiled_margin_y='4'` | Vertical tile gap |
| tiled_padding | | UiPadding | `tiled_padding='2,2,2,2'` | Padding inside the destination when tiling; forms a grid with `tiled_margin` |
| window_shadow_mode | false | bool | `window_shadow_mode='true'` | Skip the center in nine-patch drawing (window shadows need only the border) |

### 6.3 Animated images and ICO

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| auto_play | true | bool | `auto_play='false'` | Whether an animated image plays automatically |
| play_count | -1 | int | `play_count='3'` | Play count: `-1` loops forever, `0` uses the image default, `>0` stops after that many plays |
| pag_max_frame_rate | 30 | int | `pag_max_frame_rate='24'` | Animation frame rate for PAG files |
| icon_size | 32 | int | `icon_size='48'` | Image size selected when loading ICO files |
| icon_as_animation | false | bool | `icon_as_animation='true'` | Load ICO as multi-frame animation; when off, a multi-entry ICO loads the single best match for `icon_size` |
| icon_frame_delay | 1000 | int | `icon_frame_delay='100'` | Frame interval (ms) for multi-frame ICO |
| async_load | true | bool | `async_load='false'` | Load/decode asynchronously on the image decode thread to avoid UI stalls |

`async_load` details:

- The default can be changed with `GlobalManager::Instance().Image().SetImageAsyncLoad()`;
- Decode thread count is set by `GlobalManager::Instance().SetImageDecodeThreadCount()` (auto-computed from CPU cores, range 2~4);
- Multi-frame images use a pre-decode window that keeps only a few frames ahead of the play position.

### 6.4 SVG color replacement

`svg_replace_colors` lets one SVG serve multiple theme colors instead of one file per color.

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| svg_replace_colors | | string | `#B5B5B5\|color_gray_light` | Replaces color A with color B; separate groups with semicolons |
| assert | true | bool | `assert='false'` | Whether a failed image load asserts in Debug builds |

- Format is `original|target`, multiple groups separated by `;`, e.g. `#B5B5B5|color_gray_light;#B2B2B2|color_gray_dark`;
- The target may be a color name defined in `global.xml` or a color value; if it is not a color, a plain string replacement is performed;
- The repository defines common mappings as variables (`SVG_COLOR_BORDER`, `SVG_COLOR_INACTIVE`, `SVG_COLOR_DISABLED`, `SVG_COLOR_ACCENT`, `SVG_COLOR_DARK`), used as `svg_replace_colors='${SVG_COLOR_BORDER}'`.

### 6.5 Examples

```xml
<!-- Image in the same directory as the XML -->
<Control bkimage="logo_18x18.png"/>

<!-- Relative to the resource root -->
<Control bkimage="public/animation/loading1.json"/>

<!-- Inline attributes + nine-patch -->
<Control bkimage="file='public/input/bg.png' corner='4,4,4,4'"/>

<!-- Animated image -->
<Control width="auto" height="auto"
         bkimage="file='gif_test.gif' width='150' play_count='-1'"
         valign="center" margin="8"/>
```

```xml
<!-- Start/stop animation with Event (render sample) -->
<Control width="80" height="80" bkimage="file='fan.gif' width='80' height='80' play_count='0'">
    <Event type="mouse_enter" receiver="" apply_attribute="start_image_animation={}"/>
    <Event type="mouse_leave" receiver="" apply_attribute="stop_image_animation={}"/>
</Control>
```

## 7. Common Styles (Class)

### 7.1 Basic usage

```xml
<Class name="btn_global_icon_primary"
       font="system_bold_14"
       normal_text_color="color_white"
       normal_image="file='${PATH_BUTTON}/btn_global_blue_${SIZE_BTN_GLOBAL_DEFAULT}_normal.svg'"
       hovered_image="file='${PATH_BUTTON}/btn_global_blue_${SIZE_BTN_GLOBAL_DEFAULT}_hovered.svg'"
       pressed_image="file='${PATH_BUTTON}/btn_global_blue_${SIZE_BTN_GLOBAL_DEFAULT}_pressed.svg'"/>
```

```xml
<Button class="btn_global_icon_primary" text="OK" tooltip_text="ui::Button"/>
```

- **`class` must come first**: Class attributes are applied first, so instance attributes after it can override them;
- Override only the differences, e.g. `class="btn_global_icon_primary" font="system_bold_12"`;
- Double quotes cannot be nested inside the outer double quotes; use single quotes or braces (`padding='1,1,1,1'`, `padding={1,0,0,0}`).

### 7.2 Inheritance (a Class referencing another Class)

Inside a `Class` definition, `class="base"` inherits the base class and only differences need to be written. Built-in button inheritance:

```text
btn_base → btn_window_base → btn_window_min / max / restore / close / fullscreen / settings
                                   → btn_page_fullscreen / btn_switch_theme / btn_switch_language
```

```xml
<Class name="btn_window_close"
       class="btn_window_base"
       control_name="btn_window_close"
       hovered_color="bg_btn_window_close_hovered"
       pressed_color="bg_btn_window_close_pressed"
       normal_image="file='${PATH_BUTTON}/window-close.svg' width='${SIZE_WND_ICON}' height='${SIZE_WND_ICON}' svg_replace_colors='${SVG_COLOR_BORDER}'"
       hovered_image="file='${PATH_BUTTON}/window-close_hovered.svg' width='${SIZE_WND_ICON}' height='${SIZE_WND_ICON}'"/>
```

- The base class must already be registered (defined earlier);
- In a `Class`, `class` means the same as on a control instance: **base attributes first, then own attributes**, so `class` must follow `name`;
- Derived classes override only what differs, avoiding duplicated size, font, and corner settings.

### 7.3 control_name

`control_name` specifies the control name for controls using the style; it is equivalent to writing `name` on the instance:

```xml
<Class name="btn_window_settings" ... control_name="btn_window_settings"/>
```

```xml
<Button class="btn_window_settings" tooltip_text="Settings"/>
<!-- Equivalent to <Button name="btn_window_settings" class="btn_window_settings"/> -->
```

- Intended for title bars and window buttons whose names are fixed, so they can be found with `FindControl`;
- An instance `name` takes precedence over the Class `control_name`;
- `btn_page_fullscreen` is an exception: the class name is `btn_page_fullscreen`, while `control_name` remains `btn_view_fullscreen` for the cef / WebView2 samples.

### 7.4 Naming rules

| Rule | Description | Example |
| --- | --- | --- |
| Control prefix | Class names start with the control family for easy lookup | `btn_`, `combo_`, `list_ctrl_`, `tab_ctrl_`, `rich_edit_` |
| `_base` | Marks a base class for inheritance | `btn_base`, `combo_base`, `rich_edit_base` |
| Variant suffix | Describes form or semantics, not concrete values | `_image` (image skin), `_round` (rounded), `_collapsible` |
| Semantic roles | Buttons use semantic names, not colors/sizes | `btn_global_icon_primary`, `btn_global_icon_danger` |
| No magic numbers | Avoid `80x30`, `_11` in class names | Express size with `SIZE_BTN_GLOBAL_DEFAULT` |
| Inactive attributes | Always use the `wndinactive_` prefix | `wndinactive_bkcolor`, `wndinactive_normal_image` |

### 7.5 Built-in Class catalog

All built-in Classes are listed below in `global.xml` group order. The "Inherits" column lists only the direct base class; "-" means no explicit base.

#### 7.5.1 Window-level styles

Used only in the `class` of a `Window` node, never on regular controls.

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `popup_window` | Generic popup window (menus, tips, drop-downs, Toast, flyouts, MessageBox) | - | - | Window-level style |
| `menu_window` | Menu window (menus, submenus, context menus) | - | - | Rounded shadow |

#### 7.5.2 Title bar and window buttons

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `window_title_bar` | Title bar container | - | `window_title_bar` | Shared height, background, inactive background |
| `title_bar_logo` | Title bar logo | - | - | - |
| `title_bar_title` | Title bar text | - | `title_bar_title` | Shared font and left margin |
| `btn_base` | Button base class | - | - | Root of all window buttons |
| `btn_window_base` | Window button base | `btn_base` | - | Defines shared width/height |
| `btn_window_min` | Minimize button | `btn_window_base` | `btn_window_min` | - |
| `btn_window_max` | Maximize button | `btn_window_base` | `btn_window_max` | - |
| `btn_window_restore` | Restore button | `btn_window_base` | `btn_window_restore` | - |
| `btn_window_close` | Close button | `btn_window_base` | `btn_window_close` | Red on hover |
| `btn_window_fullscreen` | Window fullscreen button | `btn_window_base` | `btn_window_fullscreen` | Distinct from page fullscreen |
| `btn_window_settings` | Settings button | `btn_window_base` | `btn_window_settings` | - |
| `btn_page_fullscreen` | Page fullscreen button | `btn_window_base` | `btn_view_fullscreen` | Keeps the legacy control name |
| `btn_switch_theme` | Theme switch button | `btn_window_base` | `btn_window_theme` | - |
| `btn_switch_language` | Language switch button | `btn_window_base` | `btn_window_language` | - |

#### 7.5.3 Buttons

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `btn_global` | Themed solid-color button | - | - | Colors follow the theme |
| `btn_global_primary` | Primary solid button | - | - | Accent background |
| `toolbar_btn` | Toolbar button | `btn_global` | - | 64×28 |
| `toolbar_checkbox` | Toolbar check button | `btn_global` | - | Includes selected state |
| `toolbar_separator` | Toolbar separator | - | - | Vertical 1px line |
| `btn_global_icon_primary` | Primary image button | - | - | Blue image skin |
| `btn_global_icon_secondary` | Secondary image button | - | - | White image skin |
| `btn_global_icon_danger` | Danger image button | - | - | Red image skin |
| `btn_global_icon_neutral` | Neutral image button | - | - | Gray image skin |
| `btn_global_color_gray` | Fixed gray button | - | - | Does not follow the theme |
| `btn_global_color_white` | Fixed white button | - | - | Does not follow the theme |
| `btn_global_color_blue` | Fixed blue button | - | - | Does not follow the theme |
| `btn_global_color_red` | Fixed red button | - | - | Does not follow the theme |
| `btn_exit_fullscreen` | Exit-fullscreen button | - | - | Floating, fade in/out |
| `btn_recycle` | Delete/recycle button | - | - | SVG recoloring |

#### 7.5.4 Text boxes and edit controls

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `rich_edit_base` | Edit base class | - | - | Single line, text and caret colors |
| `rich_edit_simple` | Borderless edit | `rich_edit_base` | - | - |
| `rich_edit_simple_border` | Full-border edit | - | - | Hover/focus border |
| `rich_edit_simple_border_bottom` | Bottom-border edit | - | - | Bottom border thickens on focus |
| `rich_edit_prompt` | Placeholder edit | - | - | Shows `prompt_color` text |
| `rich_edit_spin` | Numeric spinner edit | - | - | References spin child classes |
| `rich_edit_spin_box` | Spinner button container | - | - | Right aligned |
| `rich_edit_spin_btn_up` | Spinner up button | - | - | Arrow SVG |
| `rich_edit_spin_btn_down` | Spinner down button | - | - | Arrow SVG |
| `rich_edit_spin_border` | Full-border spinner edit | - | - | Buttons have top/bottom borders |
| `rich_edit_spin_btn_up_border` | Full-border spinner up button | - | - | - |
| `rich_edit_spin_btn_down_border` | Full-border spinner down button | - | - | - |
| `rich_edit_clear_btn` | Edit with clear button | - | - | References clear-button style |
| `rich_edit_clear_btn_icon` | Clear button | - | - | 22×24, right aligned |
| `rich_edit_show_password_btn` | Edit with show-password button | - | - | Password mode |
| `rich_edit_show_password_btn_icon` | Show-password button | - | - | Eye icon |
| `search_box` | Search box | - | - | Icon + input + clear |
| `search_box_icon` | Search icon | - | - | - |
| `search_box_edit` | Search input area | `rich_edit_base` | - | - |
| `search_box_clear_btn` | Search clear button | - | - | - |
| `url_bar` | Browser address bar | - | - | Security state, history, reset |
| `url_bar_icon_secure` | Secure-connection icon | - | - | - |
| `url_bar_icon_insecure` | Insecure-connection icon | - | - | - |
| `url_bar_edit` | Address bar input | `rich_edit_base` | - | - |
| `url_bar_clear_btn` | Address bar clear button | - | - | - |
| `url_bar_fav_btn` | Address bar favorite button | - | - | - |
| `tag_input` | Tag input | - | - | Tags + input area |
| `tag_input_tag` | Tag container | - | - | - |
| `tag_input_tag_text` | Tag text | - | - | - |
| `tag_input_tag_close` | Tag close button | - | - | - |
| `tag_input_edit` | Tag input area | `rich_edit_base` | - | - |
| `auto_complete` | Auto-complete input | - | - | Input + suggestion flyout |
| `auto_complete_edit` | Auto-complete input area | `rich_edit_base` | - | - |
| `auto_complete_flyout` | Suggestion flyout | - | - | - |
| `auto_complete_list` | Suggestion list | - | - | - |
| `auto_complete_item` | Suggestion item | - | - | - |
| `auto_complete_item_match` | Matched prefix | - | - | Accent color |
| `auto_complete_item_text` | Remaining text | - | - | - |
| `rich_text` | Rich text basics | - | - | - |
| `rich_text_paragraph` | Rich text paragraph | `rich_text` | - | Large line spacing, wrapping |
| `ip_address` | IP address input | - | - | - |
| `hot_key` | Hotkey input | - | - | - |
| `hyper_link` | Hyperlink control | - | - | - |

#### 7.5.5 Selection controls

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `checkbox_toggle_default` | Checkbox (toggle style 1) | - | - | Icon skin |
| `checkbox_toggle_accent` | Checkbox (toggle style 2) | - | - | Icon skin |
| `checkbox_fill` | Filled-icon checkbox | - | - | - |
| `checkbox_outline` | Outline-icon checkbox | - | - | - |
| `radio_default` | Default-size radio | - | - | 20px circle |
| `radio_small` | Small radio | - | - | 16px circle |
| `switch` | Switch (iOS default) | - | - | 51×31 |
| `switch_ios` | iOS-style switch | - | - | Large white thumb with shadow |
| `switch_small` | Small switch | - | - | 20×40 |
| `switch_fluent` | Fluent (Win11) switch | - | - | 48×24 |
| `switch_material` | Material Design 3 switch | - | - | 52×32 |

#### 7.5.6 Combo boxes and cascaders

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `combo_list_item` | Drop-down list item | - | - | 4px pill on hover/selection |
| `check_combo_item` | Checkable drop-down item | `combo_list_item` | - | Adds a checkbox |
| `combo_visual` | Combo base class | - | - | Root of the inheritance chain |
| `combo_base` | Combo base class | `combo_visual` | - | - |
| `combo` | Standard combo box | `combo_base` | - | - |
| `filter_combo` | Filterable combo box | `combo` | - | - |
| `check_combo` | Checkable combo box | `combo_visual` | - | - |
| `combo_button` | Combo drop-down arrow button | - | - | Referenced by `combo` etc. |
| `cascader_inline` | Cascader (embedded columns) | - | - | Child columns reset when parent changes |
| `cascader` | Cascader (drop-down form) | - | - | Select box + popup columns |
| `cascader_popup` | Cascader popup columns | - | - | - |

#### 7.5.7 Lists, trees, and tree grids

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `list` | ListBox | - | - | Background + vertical scrollbar |
| `list_item` | List item | - | - | Hover/selected background |
| `tree_view` | Tree view | - | - | Background + vertical scrollbar |
| `tree_node` | Tree node | - | - | - |
| `tree_node_checkbox` | Tree node checkbox | - | - | - |
| `tree_node_expand` | Tree node expand/collapse icon | - | - | - |
| `tree_grid` | Tree grid | - | - | - |
| `tree_grid_header_cell` | Tree grid header cell | - | - | - |
| `tree_grid_cell` | Tree grid cell | - | - | - |
| `tree_grid_row` | Tree grid row | - | - | - |
| `tree_grid_expand` | Tree grid expand/collapse icon | - | - | Width must match the fixed width; do not add margin |
| `tree_grid_check` | Tree grid checkbox | - | - | - |

#### 7.5.8 ListCtrl

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `list_ctrl` | ListCtrl body | - | - | Report/icon/list views |
| `list_ctrl_header` | Header container | - | - | - |
| `list_ctrl_header_item` | Header cell | - | - | - |
| `list_ctrl_header_split_box` | Header split container | - | - | - |
| `list_ctrl_header_split_control` | Header split handle | - | - | - |
| `list_ctrl_checkbox` | ListCtrl checkbox | - | - | - |
| `list_ctrl_report_view` | Report view | - | - | - |
| `list_ctrl_item` | Report view row | - | - | - |
| `list_ctrl_sub_item` | Report view cell | - | - | - |
| `list_ctrl_icon_view` | Icon view | - | - | - |
| `list_ctrl_icon_view_item` | Icon view item | - | - | - |
| `list_ctrl_icon_view_item_image` | Icon view image | - | - | Horizontally centered |
| `list_ctrl_icon_view_item_label` | Icon view label | - | - | - |
| `list_ctrl_list_view` | List view | - | - | - |
| `list_ctrl_list_view_item` | List view item | - | - | - |
| `list_ctrl_list_view_item_image` | List view image | - | - | Vertically centered |
| `list_ctrl_list_view_item_label` | List view label | - | - | - |
| `list_ctrl_richedit` | Cell editor | `rich_edit_simple_border` | - | - |
| `list_ctrl_datetime` | Cell date editor | `rich_edit_simple_border` | - | - |
| `list_ctrl_combo_flyout` | Cell combo flyout | - | - | Used by `kEditCombo` |
| `list_ctrl_combo_list` | Cell combo list | - | - | - |
| `list_ctrl_combo_item` | Cell combo item | - | - | - |

#### 7.5.9 TabCtrl and badges

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `tab_ctrl` | TabCtrl body | - | - | - |
| `tab_ctrl_item` | Tab item | - | - | - |
| `tab_ctrl_item_icon` | Tab icon | - | - | - |
| `tab_ctrl_item_title` | Tab title | - | - | - |
| `tab_ctrl_item_close` | Tab close button | - | - | - |
| `tab_ctrl_item_line` | Tab bottom separator | - | - | - |
| `tab_ctrl_item_badge` | Tab badge | - | - | Inline mode |
| `tab_ctrl_item_badge_float` | Floating tab badge | - | - | Top-right; does not squeeze the title |
| `tab_ctrl_item_badge_dot` | Tab dot badge | - | - | - |
| `tab_ctrl_indicator` | Indicator-style TabCtrl | - | - | Combine with `tab_ctrl` |
| `tab_ctrl_item_indicator` | Indicator-style tab item | - | - | Combine with `tab_ctrl_item` |
| `tab_ctrl_item_indicator_title` | Indicator-style tab title | - | - | Horizontally centered |
| `badge` | Count badge | - | - | Auto-hides when `count<=0` |
| `badge_dot` | Red dot | - | - | - |

#### 7.5.10 Menus and menu bar

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `menu` | Menu container | - | - | - |
| `menu_element` | Menu item | - | - | 4px rounded hover/selection |
| `menu_text` | Menu text | - | - | - |
| `menu_text_shortcut` | Menu shortcut text | - | - | - |
| `menu_split_box` | Menu separator container | - | - | - |
| `menu_split_line` | Menu separator line | - | - | - |
| `menu_checkbox` | Menu check mark | - | - | Check icon |
| `menu_mark_dot` | Menu selection mark (dot) | - | - | - |
| `menu_mark_square` | Menu selection mark (square) | - | - | - |
| `menu_mark_ring` | Menu selection mark (circle dot) | - | - | - |
| `menu_mark_check` | Menu selection mark (check) | - | - | - |
| `menu_bar` | Menu bar container | - | - | - |
| `menu_bar_btn` | Menu bar button | - | - | Focus rectangle |

#### 7.5.11 Splitters and group boxes

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `split_line_horizontal_level1` | Level-1 horizontal line | - | - | 1px |
| `split_line_horizontal_level2` | Level-2 horizontal line | - | - | 1px |
| `split_line_vertical_level1` | Level-1 vertical line | - | - | 1px |
| `split_line_vertical_level2` | Level-2 vertical line | - | - | 1px |
| `split_vertical` | Vertical drag splitter | - | - | 5px wide, three states |
| `split_horizontal` | Horizontal drag splitter | - | - | 5px high, three states |
| `group_box` | Group box | - | - | Square corners |
| `group_box_round` | Rounded group box | - | - | - |
| `group_box_collapsible` | Collapsible group box | - | - | Combine with `group_box_round` |

#### 7.5.12 Scroll bars

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `scrollbar_base` | Scroll bar base | - | - | Fade disabled |
| `vscrollbar` | Vertical scroll bar (simple) | `scrollbar_base` | - | No buttons |
| `hscrollbar` | Horizontal scroll bar (simple) | `scrollbar_base` | - | No buttons |
| `vscrollbar_with_button` | Vertical scroll bar (standard) | `scrollbar_base` | - | With up/down buttons |
| `hscrollbar_with_button` | Horizontal scroll bar (standard) | `scrollbar_base` | - | With left/right buttons |

#### 7.5.13 Progress bars and sliders

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `progress_horizontal` | Horizontal progress bar (solid) | - | - | - |
| `progress_vertical` | Vertical progress bar (solid) | - | - | - |
| `progress_horizontal_image` | Horizontal progress bar (image) | `progress_horizontal` | - | Clears colors, overrides images only |
| `progress_vertical_image` | Vertical progress bar (image) | `progress_vertical` | - | Clears colors, overrides images only |
| `slider_horizontal` | Horizontal slider (solid) | - | - | Three-state thumb |
| `slider_vertical` | Vertical slider (solid) | - | - | Three-state thumb |
| `slider_horizontal_image` | Horizontal slider (image) | `slider_horizontal` | - | Clears colors, overrides images only |
| `slider_vertical_image` | Vertical slider (image) | `slider_vertical` | - | Clears colors, overrides images only |
| `range_slider_horizontal` | Horizontal range slider | - | - | May draw bubbles outside the control |
| `range_slider_vertical` | Vertical range slider | - | - | May draw bubbles outside the control |

#### 7.5.14 Other controls

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `stepper_node` | Stepper node | - | - | Hover/pressed glow SVG |
| `rating` | Star rating | - | - | SVG stars follow the theme |
| `carousel` | Image carousel | - | - | Navigation and indicator SVGs |

#### 7.5.15 Navigation controls

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `pagination_page` | Pagination page button | - | - | Includes selected state |
| `pagination_nav_btn` | Pagination nav/ellipsis button | - | - | - |
| `pagination_page_size` | Page-size selector | `combo` | - | Rounded outline |
| `breadcrumb` | Breadcrumb | - | - | Link hierarchy + pill feedback |
| `address_bar` | Address bar | - | - | History, reset, collapse |
| `address_bar_edit` | Address bar input | `rich_edit_base` | - | - |
| `address_bar_sub_path_hbox` | Path segment container | - | - | - |
| `address_bar_sub_path_btn` | Path segment button | - | - | - |
| `address_bar_sub_path_btn_current` | Current path segment | - | - | Accent text |
| `address_bar_sub_path_root` | Root segment | - | - | Folder icon |
| `address_bar_sub_path_drive` | Drive segment | - | - | Drive icon |
| `address_bar_sub_path_computer` | Computer segment | - | - | Computer icon |
| `address_bar_sub_path_collapse` | Path collapse button | - | - | Ellipsis icon |
| `address_bar_reset_btn` | Address bar reset button | - | - | - |
| `address_bar_history_btn` | Address bar history button | - | - | - |
| `address_bar_path_separator` | Path separator | - | - | Chevron icon |

#### 7.5.16 Overlays and masks

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `flyout` | Flyout content container | - | - | Window properties come from `popup_window` |
| `flyout_title` | Flyout title | - | - | - |
| `flyout_description` | Flyout description | - | - | Wraps |
| `popover_trigger` | Popover text anchor | - | - | Link appearance |
| `popover_anchor` | Popover button anchor | - | - | 96×28 |
| `popover_anchor_primary` | Popover primary anchor | `popover_anchor` | - | 112 wide |
| `popover_card` | Popover card container | - | - | Shadow configured on the window root |
| `popover_arrow_up` | Up arrow | - | - | 16×9 |
| `popover_arrow_down` | Down arrow | - | - | 16×9 |
| `popover_arrow_left` | Left arrow | - | - | 9×16 |
| `popover_arrow_right` | Right arrow | - | - | 9×16 |
| `popover_title` | Popover title | - | - | - |
| `popover_content` | Popover body | - | - | Wraps |
| `popconfirm_icon_warning` | Popconfirm warning icon | - | - | - |
| `popconfirm_icon_info` | Popconfirm info icon | - | - | - |
| `popconfirm_icon_success` | Popconfirm success icon | - | - | - |
| `popconfirm_icon_error` | Popconfirm error icon | - | - | - |
| `popconfirm_title` | Popconfirm title | `popover_title` | - | Long titles wrap |
| `popconfirm_description` | Popconfirm description | `popover_content` | - | - |
| `popconfirm_btn` | Popconfirm button base | - | - | Auto width |
| `popconfirm_btn_cancel` | Popconfirm cancel button | `btn_global` | - | - |
| `popconfirm_btn_ok_default` | Popconfirm OK (default) | `popconfirm_btn_cancel` | - | - |
| `popconfirm_btn_ok_primary` | Popconfirm OK (primary) | `btn_global_primary` | - | - |
| `popconfirm_btn_ok_danger` | Popconfirm OK (danger) | `popconfirm_btn` | - | Danger semantic colors |
| `mask` | Mask/overlay layer | - | - | Can highlight a control |

#### 7.5.17 Property grid

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `property_grid` | Property Grid | - | - | Some child classes are defined in `public/property_grid/property_grid.xml` |

#### 7.5.18 Avatar and Calendar

| Class | Purpose | Inherits | control_name | Notes |
| --- | --- | --- | --- | --- |
| `avatar` | Avatar base (circle 32×32) | - | - | Text size is 50% of the short side |
| `avatar_small` | Small avatar (24×24) | `avatar` | - | - |
| `avatar_large` | Large avatar (40×40) | `avatar` | - | - |
| `avatar_xlarge` | Extra-large avatar (64×64) | `avatar` | - | - |
| `avatar_square` | Rounded-square avatar | `avatar` | - | Corner 8 |
| `avatar_large_square` | Large rounded-square avatar | `avatar_square` | - | - |
| `avatar_user` | Built-in user icon avatar | `avatar` | - | SVG recoloring |
| `avatar_user_large` | Large built-in user icon avatar | `avatar_large` | - | - |
| `avatar_photo` | Photo avatar | `avatar_large` | - | Cover fill + shape clip |
| `avatar_text` | Bold text avatar | `avatar` | - | - |
| `calendar` | Calendar panel container | - | - | 280×240 |
| `calendar_weekday` | Weekday header | - | - | - |
| `calendar_day` | Current-month day cell | - | - | - |
| `calendar_day_muted` | Adjacent-month day cell | - | - | Muted text |
| `calendar_day_today` | Today cell | - | - | Accent text |
| `calendar_day_selected` | Selected day cell | - | - | Accent background |
| `calendar_day_range_middle` | Range-middle day cell | - | - | Light background |
| `calendar_day_hovered` | Hovered day cell | - | - | - |

### 7.6 Combining styles

Some controls combine two Classes: the first provides the body style, the second an appearance variant. List the body first and the variant second; later attributes override earlier ones:

```xml
<!-- Indicator-style TabCtrl -->
<TabCtrl class="tab_ctrl tab_ctrl_indicator"/>

<!-- Indicator-style tab item -->
<TabCtrlItem class="tab_ctrl_item tab_ctrl_item_indicator"/>

<!-- Rounded + collapsible group box -->
<GroupBox class="group_box_round group_box_collapsible"/>
```

### 7.7 Inactive state (wndinactive_*)

When the window becomes inactive, controls configured with `wndinactive_*` use the inactive values; **controls without them are unchanged**.

```xml
<Class name="window_title_bar"
       bkcolor="bg_titlebar"
       wndinactive_bkcolor="bg_titlebar_inactive"/>

<Button class="btn_window_close"
        wndinactive_normal_image="file='public/button/window-close.svg' ..."/>
```

Fallback rules (see [Control.md](./Control.md), "Inactive state attributes"):

1. State color/text color/border color/state image: use "inactive + current state", then "inactive normal", then the active current state;
2. Inactive state affects painting only; it does not modify control attributes or fire state events.

### 7.8 Attributes allowed in a Class

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `btn_window_close` | Class name (in a Class definition, `name` is the class name, not a control name) |
| class | | string | `btn_window_base` | Base class to inherit; must follow `name` |
| control_name | | string | `btn_window_close` | Default control name for controls using the style; equivalent to instance `name` |
| wndinactive_* | | string | `wndinactive_bkcolor="bg_titlebar_inactive"` | Inactive-window substitutes; see [Control.md](./Control.md) |
| Any control attribute | | string | `font="system_bold_14"` | Escape XML, or use single quotes/braces instead of double quotes |

## 8. Including Other Global Resource Files (Include)

When global resources grow, split `Var`, `Font`, `FontFile`, `ThemeColor`, `Class`, and `Alias` into sibling XML files and reference them with `Include`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Global>
    <Var name="SIZE_MY_BTN" value="120x36"/>
    <Var name="PATH_MY_ICON" value="public/my_icon"/>
    <ThemeColor name="my_brand_color" value="#FF3B82F6"/>
    <Class name="btn_my_style" font="system_regular_14" normal_text_color="color_white"/>
</Global>
```

```xml
<Global>
    <Theme name="Default" type="base" style="combined" version="2.0"/>
    <Include src="my_vars.xml"/>
</Global>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| src / source | | string | `my_vars.xml` | Referenced file; looked up next to `global.xml` first |

Notes:

- The included file's root must be `Global`, otherwise a Debug assertion fires;
- Includes are recursive;
- Same-named resources follow "later loaded overrides earlier loaded", the same as ordering within one file;
- The bundled `default` theme deliberately **does not** split files: Class inheritance and variable dependencies stay in one place.

## 9. Global Render Backend Configuration (render_backend_type)

Set `render_backend_type`, `vsync`, and `msaa` on the `<Global>` root to provide **defaults for windows that do not set them**:

```xml
<Global render_backend_type="GL" vsync="true" msaa="4">
    <Theme name="Default" type="base" style="combined" version="2.0"/>
</Global>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| render_backend_type | | string | `GL` | `CPU`: CPU rendering; `GL`/`GPU`: OpenGL rendering. Setting it enables the global default |
| vsync | false | bool | `true` | Vertical sync; GL only (disabled by default, `kDefaultDisableVsync=true`) |
| msaa | 0 | int | `4` | MSAA sample count; 0 disables it; GL only |

Priority and fallback:

- Fields explicitly set in the window XML (including `class` inheritance) win; the three fields are evaluated independently;
- `Window::SetRenderBackendType()` / `SetAttribute()` at runtime have the highest priority;
- Global settings affect **newly created** windows only and never switch existing windows;
- GL/GPU is available only on Windows in non-SDL builds; SDL, non-Windows, and Windows ARM64 fall back to CPU;
- If a GL context cannot be created (remote desktop, VM, missing driver), rendering falls back to CPU; check `Window::GetRenderBackendType()` for the actual backend;
- Layered windows (`layered_window="true"`, `opacity < 255`, `alpha < 255`) do not support OpenGL and use CPU.

```cpp
// Enable the global default (affects only windows created afterwards)
GlobalManager::Instance().SetGlobalRenderBackendType(RenderBackendType::kNativeGL_BackendType, 4, false, true);

// Clear the global default (existing windows are unaffected)
GlobalManager::Instance().ClearGlobalRenderBackendType();
```

## 10. Global Resource Management Interfaces

| Class | Header | Purpose |
| :--- | :--- | :--- |
| GlobalManager | [duilib/Core/GlobalManager.h](../duilib/Core/GlobalManager.h) | Global properties: global.xml, variables, aliases, language |
| IRenderFactory | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | Render objects: Font, Pen, Brush, Path, Matrix, Bitmap, Render |
| FontManager | [duilib/Core/FontManager.h](../duilib/Core/FontManager.h) | Font management |
| ColorManager | [duilib/Core/ColorManager.h](../duilib/Core/ColorManager.h) | Color management |
| IconManager | [duilib/Core/IconManager.h](../duilib/Core/IconManager.h) | HICON handle management |
| ZipManager | [duilib/Core/ZipManager.h](../duilib/Core/ZipManager.h) | ZIP archive management |
| DpiManager | [duilib/Core/DpiManager.h](../duilib/Core/DpiManager.h) | DPI management |
| TimerManager | [duilib/Core/TimerManager.h](../duilib/Core/TimerManager.h) | Timer management |
| LangManager | [duilib/Core/LangManager.h](../duilib/Core/LangManager.h) | Multilingual support |
| ImageManager | [duilib/Core/ImageManager.h](../duilib/Core/ImageManager.h) | Image management |
| ImageDecoderFactory | [duilib/Image/ImageDecoderFactory.h](../duilib/Image/ImageDecoderFactory.h) | Image decoder management and format extension |
| ThreadManager | [duilib/Core/ThreadManager.h](../duilib/Core/ThreadManager.h) | Cross-thread communication |
| CursorManager | [duilib/Core/CursorManager.h](../duilib/Core/CursorManager.h) | Cursor management |
| WindowManager | [duilib/Core/WindowManager.h](../duilib/Core/WindowManager.h) | Window management |
| ThemeManager | [duilib/Core/ThemeManager.h](../duilib/Core/ThemeManager.h) | Theme management |

## 11. FAQ and Migration

### 11.1 Legacy aliases (Alias)

`Alias` keeps old XML working; do not use it in new code:

```xml
<Alias name="bk_wnd_darkcolor" value="bg_window_main"/>
<Alias name="btn_wnd_close_11" value="btn_window_close"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `btn_wnd_close_11` | Old name |
| value | | string | `btn_window_close` | New name (color name, class name, etc.) |

### 11.2 Meaning of the `_11` suffix

`_11` was a legacy suffix on old window-button class names and has nothing to do with Windows 11. It has been removed: `btn_wnd_min_11` → `btn_window_min`; old names remain in the alias table.

### 11.3 Old-to-new class name mapping

| Old class | New class |
| --- | --- |
| `btn_global_base` | `btn_base` |
| `btn_wnd_base` | `btn_window_base` |
| `btn_wnd_min_11` / `max` / `restore` / `close` | `btn_window_min` / `max` / `restore` / `close` |
| `btn_wnd_fullscreen_11` | `btn_window_fullscreen` |
| `btn_wnd_settings_11` | `btn_window_settings` |
| `btn_view_fullscreen_11` | `btn_page_fullscreen` |
| `btn_global_blue_80x30` | `btn_global_icon_primary` |
| `btn_global_white_80x30` | `btn_global_icon_secondary` |
| `btn_global_red_80x30` | `btn_global_icon_danger` |
| `btn_global_gray_80x30` | `btn_global_icon_neutral` |
| `progress_horizontal_blue` / `progress_vertical_blue` | `progress_horizontal_image` / `progress_vertical_image` |
| `slider_horizontal_blue` / `slider_vertical_blue` | `slider_horizontal_image` / `slider_vertical_image` |
| `richedit_base` | `rich_edit_base` |
| `rich_edit_spin2` | `rich_edit_spin_border` |
| `option_1` / `option_2` | `radio_default` / `radio_small` |
| `checkbox_1` / `checkbox_2` | `checkbox_fill` / `checkbox_outline` |
| `simple` / `simple_border` / `simple_border_bottom` / `prompt` | `rich_edit_simple` / `rich_edit_simple_border` / `rich_edit_simple_border_bottom` / `rich_edit_prompt` |
| `option_default` / `option_small` | `radio_default` / `radio_small` |
| `checkbox_toggle_1` / `checkbox_toggle_2` | `checkbox_toggle_default` / `checkbox_toggle_accent` |
| `vscrollbar2` / `hscrollbar2` | `vscrollbar_with_button` / `hscrollbar_with_button` |
| `rich_edit_clear_btn_class` / `rich_edit_show_password_btn_class` | `rich_edit_clear_btn_icon` / `rich_edit_show_password_btn_icon` |
| `calendar_day_range` | `calendar_day_range_middle` |
| `menu_selected_dot` / `menu_selected_circle_dot` / `menu_selected_check_line` | `menu_mark_dot` / `menu_mark_ring` / `menu_mark_check` |
| `combo_basic` | `combo_visual` |
| `cascading_select` / `cascading_select_popup` | `cascader_inline` / `cascader_popup` |
| `toolbar_button` / `toolbar_check` | `toolbar_btn` / `toolbar_checkbox` |
| `pagination_button` / `pagination_nav_button` | `pagination_page` / `pagination_nav_btn` |
| `address_bar_reset_button` / `address_bar_history_button` | `address_bar_reset_btn` / `address_bar_history_btn` |
| `popconfirm_cancel` | `popconfirm_btn_cancel` |
| `popconfirm_ok_default` / `_primary` / `_danger` | `popconfirm_btn_ok_default` / `_primary` / `_danger` |
| `btn_primary_global` | `btn_global_primary` |
| `btn_global_primary_image` / `secondary_image` / `danger_image` / `neutral_image` | `btn_global_icon_primary` / `secondary` / `danger` / `neutral` |
| `splitline_hor_level1` / `hor_level2` / `ver_level1` / `ver_level2` | `split_line_horizontal_level1` / `horizontal_level2` / `vertical_level1` / `vertical_level2` |
| `btn_switch_lang` | `btn_switch_language` |
| `flyout_desc` | `flyout_description` |
| `avatar_square_large` | `avatar_large_square` |
| `btn_common_base` | `btn_base` |
| `menu_selected_square` | `menu_mark_square` |
| `menu_bar_button` | `menu_bar_btn` |
| `address_bar_sub_path_button` / `address_bar_sub_path_button_current` | `address_bar_sub_path_btn` / `address_bar_sub_path_btn_current` |

### 11.4 Missing colors

- If a custom color theme lacks a color name, Debug builds assert and Release builds fall back to the default;
- New colors must be added to both `color_dark` and `color_light` with the same name;
- Run `python docs/Tools/check_theme.py` after changing the color matrix.

### 11.5 Class overrides do not take effect

- Check that `class` is written before all other attributes;
- Check that instance attributes come after `class`;
- Check that the base class is defined before the derived class.

### 11.6 `${variable}` is not replaced

- Check that `Var` is defined before the `Class` that uses it;
- Check variable-name case;
- Circular references stop after 100 expansions and remain as-is.

### 11.7 Related documents

- [Theme.md](./Theme.md): theme directory, colors, theme switching, accent colors;
- [Control.md](./Control.md): control attributes and `wndinactive_*` fallback rules;
- [XmlNode.md](./XmlNode.md): control XML nodes and layout attributes;
- [Window.md](./Window.md): window XML and `Window` attributes.
