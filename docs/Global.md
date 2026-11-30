简体中文 | [English](Global.en.md)

# Global（全局样式）

`global.xml` 是主题的全局样式资源：集中定义字体、颜色、变量和通用控件样式（Class），避免同一段样式在多个窗口 XML 中重复书写。

调用 `GlobalManager::Startup` 后，框架会在皮肤资源目录下查找 [global.xml](../bin/resources/themes/default/global.xml) 并加载。仓库内置的 `default` 主题只定义“结构样式”（字体、尺寸变量、Class），颜色值放在 `themes/color_dark`、`themes/color_light` 中，样式只引用颜色名，便于切换主题。

## 按任务查找

| 我想做什么 | 建议阅读 |
| :--- | :--- |
| 新增/修改颜色 | 本文第 4 节，以及 [ThemeColor.md](ThemeColor.md) |
| 新增字体或字体文件 | 本文第 2、3 节 |
| 复用控件样式、理解 `Class` | 本文第 7 节 |
| 定义 `${变量}` | 本文第 5 节 |
| 引用其它全局资源文件 | 本文第 8 节 |
| 配置渲染后端 | 本文第 9 节 |
| 排查颜色/Class 不生效 | 本文第 11 节 |
| 修改控件自身颜色属性 | [Control.md](Control.md) |
| 修改主题目录和切换主题 | [Theme.md](Theme.md) |

## 目录

1. 概述与加载流程
2. 默认字体名称与回退字体
3. 字体（Font）与字体文件（FontFile）
4. 颜色（ThemeColor / TextColor）
5. 变量（Var）与 `${}` 展开
6. 图片（普通图片、动画图片、SVG）
7. 通用样式（Class）
8. 引用其它全局资源文件（Include）
9. 全局渲染后端配置（render_backend_type）
10. 全局资源管理接口
11. 常见问题与迁移

## 1. 概述与加载流程

### 1.1 加载流程

1. 读取 `<Global>` 根节点上的全局渲染配置（`render_backend_type`、`vsync`、`msaa`），见 [§9](#9-全局渲染后端配置render_backend_type)；
2. 按**文档顺序**遍历子节点，依次注册 `Var`、`FontFile`、`DefaultFontFamilyNames`、`FallbackFontFamilyNames`、`Font`、`ThemeColor`/`TextColor`、`Class`、`Alias`；
3. 遇到 `Include` 时立即递归解析被引用的文件（见 [§8](#8-引用其它全局资源文件include)）；
4. `Theme` 只提供主题元信息（名称/类型/风格/版本），资源注册阶段跳过；
5. 注册完成后，窗口 XML 中的 `class`、颜色名、字体 ID、`${变量}` 才能被正确解析。

> **顺序很重要**：颜色、字体文件等解析期展开的配置，其 `Var` 必须先定义；`Class` 的继承（`class="基类"`）要求基类已经注册。受 `Include` 影响，跨文件复用时也遵循“后加载覆盖先加载”。

### 1.2 根节点可用的子标签

| 标签 | 作用 | 必需 |
| --- | --- | --- |
| `Theme` | 主题元信息：名称、类型、风格、版本 | 是 |
| `ThemeMeta` | 主题附加元数据（作者、描述），仅作说明 | 否 |
| `Var` | 定义变量，供 `${NAME}` 展开 | 否 |
| `DefaultFontFamilyNames` | 默认正文字体列表 | 否 |
| `FallbackFontFamilyNames` | 回退字体列表（Emoji、扩展汉字等） | 否 |
| `FontFile` | 注册随程序分发的字体文件 | 否 |
| `Font` | 定义字体 ID | 否 |
| `ThemeColor` / `TextColor` | 定义颜色名与颜色值 | 否 |
| `Class` | 定义通用控件样式 | 否 |
| `Alias` | 名称兼容别名（旧名 → 新名） | 否 |
| `Include` | 引用其它 `<Global>` 资源文件 | 否 |

### 1.3 主题元信息（Theme）

```xml
<Theme name="Default" type="base" style="combined" version="2.0"/>
```

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `Default` | 主题名称，供 `ThemeManager` 识别 |
| type | | string | `base` | 主题类型，取值与含义见 [Theme.md](./Theme.md) §5.1 |
| style | | string | `combined` | 主题风格，取值与含义见 [Theme.md](./Theme.md) §5.2 |
| version | | string | `2.0` | 主题格式版本，仅作标识 |

### 1.4 主题元数据（ThemeMeta）

```xml
<ThemeMeta>
    <Property name="author" value="nim_duilib"/>
    <Property name="description" value="Default theme with base control styles"/>
</ThemeMeta>
```

`ThemeMeta` 下的 `Property` 只用于描述主题，不参与样式解析，可以自由增删。

## 2. 默认字体名称与回退字体

### 2.1 DefaultFontFamilyNames

```xml
<DefaultFontFamilyNames
    windows="Microsoft YaHei, SimSun"
    macos="PingFang SC"
    linux="Noto Sans CJK SC"
    freebsd="Noto Sans CJK SC"/>
```

按平台配置默认字体列表，列表内按顺序匹配，第一个系统里存在的字体生效；多个字体名用半角逗号分隔。

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| windows | | string | `Microsoft YaHei, SimSun` | Windows 平台使用的字体列表 |
| macos | | string | `PingFang SC` | macOS 平台使用的字体列表 |
| linux | | string | `Noto Sans CJK SC` | Linux 平台使用的字体列表 |
| freebsd | | string | `Noto Sans CJK SC` | FreeBSD 平台使用的字体列表 |
| value | | string | `微软雅黑,宋体` | 未定义平台宏的构建中作为通用属性读取；Windows/macOS/Linux/FreeBSD 构建只读取对应平台的属性 |

### 2.2 FallbackFontFamilyNames

当默认字体缺少某个字符（如 Emoji、扩展汉字）时，按该列表依次寻找能显示该字符的字体；列表中所有字体都无法显示时，回退到默认正文字体。

```xml
<FallbackFontFamilyNames
    windows="Segoe UI Emoji, MingLiU-ExtB, SimSun-ExtB"
    macos="Apple Color Emoji, PingFang SC"
    linux="Noto Color Emoji, Source Han Serif CN"/>
```

属性与 `DefaultFontFamilyNames` 相同（`windows`/`macos`/`linux`/`freebsd`/`value`）。

## 3. 字体（Font）与字体文件（FontFile）

### 3.1 内置字体 ID

主题预置一组字体 ID，命名规则为 `system_<样式>_<字号>`：

- 样式：`regular`、`bold`、`underline`、`italic`、`strikeout`、`fullstyle`；
- 字号：12、13、14、15、16、18、20、22；
- 默认字体：`system_regular_14`。

旧式 ID（`system_12` ~ `system_22`）仅为兼容旧版 XML 保留，新代码请使用新式 ID。

### 3.2 定义新字体

```xml
<Font id="example_font_12" name="system" size="12" bold="true" underline="true"/>
```

```xml
<Button text="Hello Button" font="example_font_12"/>
```

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| id | | string | `system_bold_14` | 字体 ID，控件通过 `font` 属性引用 |
| name | | string | `system` / `Microsoft YaHei` | 字体名称；`system` 表示系统默认字体 |
| size | 12 | int | `14` | 字号；12≈小五、14≈五号、16≈小四、19≈四号、20≈小三、21≈三号 |
| bold | false | bool | `true` | 是否粗体 |
| underline | false | bool | `true` | 是否下划线 |
| strikeout | false | bool | `true` | 是否删除线 |
| italic | false | bool | `true` | 是否斜体 |
| default | false | bool | `true` | 是否为默认字体；控件未指定字体时使用 |

字体解析代码见 `WindowBuilder::ParseFontXmlNode`。

### 3.3 字体文件（FontFile）

默认主题只使用系统字体。需要随程序分发字体（无需安装到系统）时：

1. 把字体文件放入资源根目录的 `fonts` 目录（如 `bin/resources/fonts`；zip 打包资源时放入包内同一目录）；
2. 在 `global.xml` 中注册字体文件（一个完整字族通常包含常规、粗体、斜体、粗斜体 4 个文件）：

```xml
<FontFile file="MyFont-Regular.ttf" desc="MyFont，常规字体"/>
<FontFile file="MyFont-Bold.ttf" desc="MyFont，粗体"/>
<FontFile file="MyFont-Italic.ttf" desc="MyFont，斜体"/>
<FontFile file="MyFont-BoldItalic.ttf" desc="MyFont，粗斜体"/>
```

3. 用 `Font` 定义字体 ID，`name` 必须填写字体文件**内部**的字体名称（不是文件名）：

```xml
<Font id="my_font_12" name="MyFont" size="12" bold="true"/>
```

4. 控件通过 `font` 使用该 ID：

```xml
<Button text="Hello Button" font="my_font_12"/>
```

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| file | | string | `MyFont-Regular.ttf` | 字体文件名；默认相对资源根目录的 `fonts` 目录，也可写 `fonts/MyFont-Regular.ttf` |
| desc | | string | `MyFont，常规字体` | 描述信息，无其他用途 |

注意事项：

- `file` 先按 `<资源根目录>/fonts` 查找，找不到再到资源根目录查找；
- `name` 与字体内部名称必须完全一致（含空格与大小写），否则无法使用；
- 字体必须包含界面需要的字符（简体中文、英文）。只含拉丁字符的字体（如 Roboto Mono）不要用于中文，否则会回退到默认字体或显示异常；仓库 `bin/resources/fonts` 下的 RobotoMono 可作为加载参考；
- 也可在代码中动态加载：`GlobalManager::Instance().Font().AddFontFile(fileName, desc)`；
- 多语言界面：切换语言后应确认字号、行高与换行没有超出布局。

## 4. 颜色（ThemeColor / TextColor）

### 4.1 定义与使用

```xml
<ThemeColor name="text_default" value="#FFE5E7EB" type="text" category="text_color"
            fixed="false" comment_cn="主要文本/浅灰白" comment_en="Primary text/light gray white"/>
```

```xml
<Label text="Hello Label" normal_text_color="text_default"/>
```

`ThemeColor` 与 `TextColor` 的解析完全一致，新代码统一使用 `ThemeColor`。

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `text_default` | 颜色名，控件属性通过该名称引用颜色 |
| value | | string | `#FFE5E7EB` | 颜色值，格式见 §4.2 |
| type | | string | `text` | 按功能划分的类型：`common`、`text`、`window`、`button`、`menu_bar`、`list_ctrl` 等（供主题生成工具分类，运行时忽略） |
| category | | string | `text_color` | 按类别划分：`basic_color`、`text_color`、`border_color`、`bg_color` 等（供主题生成工具分类，运行时忽略） |
| fixed | false | bool | `true` | 为 `true` 时颜色值固定，主题生成器不会重新生成该颜色（运行时忽略） |
| comment_cn | | string | `主要文本/浅灰白` | 中文注释（供工具与文档使用） |
| comment_en | | string | `Primary text/light gray white` | 英文注释（供工具与文档使用） |

> 运行时解析只读取 `name` 与 `value`；`type`、`category`、`fixed`、`comment_cn`、`comment_en` 由 `ThemeGenerator` 与 `docs/Tools` 使用。

### 4.2 合法颜色值

1. `#AARRGGBB`：8 位十六进制，ARGB；
2. `#RRGGBB`：6 位十六进制，RGB，按不透明处理；
3. 预定义颜色别名：如 `Blue`、`Aqua`；名称与数值定义见 [UiColors.cpp](../duilib/Core/UiColors.cpp) 与 [UiColors.h](../duilib/Core/UiColors.h)；
4. `0xAARRGGBB` / `0xRRGGBB` 形式同样可用。

```xml
<Label text="Hello Label" normal_text_color="Aqua"/>
<Label text="Hello Label" normal_text_color="0xFF00FFFF"/>
<Label text="Hello Label" normal_text_color="0x00FFFF"/>
```

如果程序支持切换主题，应使用 `ThemeColor` 定义的颜色名，而不是裸颜色值，这样颜色才能随主题变化。

### 4.3 颜色命名规范

- 使用 `snake_case`，格式为“用途前缀_组件[_子组件][_状态]”；
- 用途前缀：`bg_`、`border_`、`text_`、`color_`；
- 状态后缀：`_normal`、`_hovered`、`_pressed`、`_disabled`、`_focused`、`_selected`；
- 窗口非激活状态的颜色统一以 `_inactive` 结尾（如 `bg_titlebar_inactive`、`text_default_inactive`），详见 [Theme.md](./Theme.md) §4.5；
- 默认主题的颜色值维护在 `bin/resources/themes/color_dark`、`color_light` 中，新增颜色必须两套主题同时添加且名称一致；修改颜色矩阵后运行 `python docs/Tools/check_theme.py` 校验。

## 5. 变量（Var）与 `${}` 展开

### 5.1 定义与引用

```xml
<Var name="SIZE_TITLEBAR_HEIGHT" value="36"/>
<Var name="PATH_BUTTON" value="public/button"/>
```

```xml
<Class name="window_title_bar" height="${SIZE_TITLEBAR_HEIGHT}" .../>
<Class name="btn_global_icon_primary"
       normal_image="file='${PATH_BUTTON}/btn_global_blue_80x30_normal.svg'"/>
```

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `SIZE_TITLEBAR_HEIGHT` | 变量名，区分大小写 |
| value | | string | `36` | 变量值；引用时写 `${name}` |

### 5.2 展开规则

- 展开发生在**解析配置时**：`ThemeColor`、`FontFile`、`DefaultFontFamilyNames`、`FallbackFontFamilyNames` 等会先展开再注册；
- 上述配置必须在引用它的 `Var` 之后；`Class` 的属性在解析和应用时各展开一次，顺序要求较宽松，但仍建议先定义变量；
- 支持多层引用（`A` 的值里引用 `B`），最多展开 100 次；自引用或循环引用（如 `A=${A}`）超过上限后保留原样，不会死循环；
- 变量值本身在定义时不展开，只在使用时展开；
- 变量只在 `Global` 资源范围内生效，不会注入控件属性；`${}` 未匹配到变量时保持原样。

## 6. 图片（普通图片、动画图片、SVG）

图片通过属性值的内联写法配置，例如 `bkimage="file='...' width='24'"`。属性值外层用双引号，内层用单引号（也可用花括号 `{}`），避免转义。

### 6.1 基本属性

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| file | | string | `file='public/button/window-minimize.svg'` | 图片路径：相对 XML 目录、相对资源根目录（如 `public/...`）或绝对路径 |
| name | | string | `name='logo'` | 图片资源名，控件内唯一；可用 `Control::FindImageByName` 获取 |
| width | | string | `width='24'` / `width='75%'` | 显示宽度（像素或百分比）；只设宽度时高度等比缩放 |
| height | | string | `height='24'` | 显示高度；只设高度时宽度等比缩放 |
| src | | rect | `src='10,5,60,40'` | 取源图片的部分区域（left,top,right,bottom），用于状态图合并 |
| corner | | rect | `corner='4,2,6,9'` | 九宫格拉伸区域（左、上、右、下），四值互相独立 |
| dest | | rect | `dest='10,20,60,70'` | 相对控件左上角的绘制目标区域；只写两个值表示左上角坐标 |
| dest_scale | true | bool | `dest_scale='false'` | `dest` 是否按 DPI 缩放 |
| dpi_scale | true | bool | `dpi_scale='false'` | 图片是否随屏幕 DPI 缩放；同时影响 `width`/`height`/`src`/`corner` 的 DPI 处理 |
| adaptive_dest_rect | false | bool | `adaptive_dest_rect='true'` | 图片等比缩放以适应目标区域，配合 `halign`/`valign` 对齐 |
| margin | | rect | `margin='2,0,2,0'` | 图片在目标区域内的外边距 |
| halign | | string | `halign='center'` | 横向对齐：`left`、`center`、`right` |
| valign | | string | `valign='center'` | 纵向对齐：`top`、`center`、`bottom` |
| fade | 255 | int | `fade='80'` | 透明度，0 - 255 |

九宫格说明（`corner`）：四个角不拉伸，四个边在一个方向拉伸，中间区域默认拉伸（也可改为平铺）。`src`、`corner` 的基准都是源图片矩形；如果同时设置了 `width`/`height`，基准变为缩放后的尺寸。

### 6.2 平铺绘制

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| xtiled | false | bool | `xtiled='true'` | 横向平铺 |
| full_xtiled | false | bool | `full_xtiled='true'` | 横向平铺时保证整张图片绘制，仅 `xtiled='true'` 时有效 |
| ytiled | false | bool | `ytiled='true'` | 纵向平铺 |
| full_ytiled | false | bool | `full_ytiled='true'` | 纵向平铺时保证整张图片绘制，仅 `ytiled='true'` 时有效 |
| tiled_margin | 0 | int | `tiled_margin='4'` | 平铺间隔，同时设置 `tiled_margin_x`/`tiled_margin_y` |
| tiled_margin_x | 0 | int | `tiled_margin_x='4'` | 横向平铺间隔 |
| tiled_margin_y | 0 | int | `tiled_margin_y='4'` | 纵向平铺间隔 |
| tiled_padding | | UiPadding | `tiled_padding='2,2,2,2'` | 平铺时目标区域的内边距，与 `tiled_margin` 配合形成网格 |
| window_shadow_mode | false | bool | `window_shadow_mode='true'` | 九宫格绘制时跳过中间区域（窗口阴影只需边框） |

### 6.3 动画图片与 ICO

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| auto_play | true | bool | `auto_play='false'` | 动画图片是否自动播放 |
| play_count | -1 | int | `play_count='3'` | 播放次数：`-1` 一直播放，`0` 使用图片默认值，`>0` 达到次数后停止 |
| pag_max_frame_rate | 30 | int | `pag_max_frame_rate='24'` | PAG 文件的动画帧率 |
| icon_size | 32 | int | `icon_size='48'` | ICO 加载时选择的图片尺寸 |
| icon_as_animation | false | bool | `icon_as_animation='true'` | ICO 是否按多帧动画加载；未开启时多目录项 ICO 只按 `icon_size` 选最匹配的一项 |
| icon_frame_delay | 1000 | int | `icon_frame_delay='100'` | ICO 多帧播放的帧间隔（毫秒） |
| async_load | true | bool | `async_load='false'` | 是否在图片解码线程异步加载，避免主界面卡顿 |

`async_load` 补充说明：

- 默认值可通过 `GlobalManager::Instance().Image().SetImageAsyncLoad()` 修改；
- 解码线程数由 `GlobalManager::Instance().SetImageDecodeThreadCount()` 配置（默认按 CPU 核数计算，范围 2~4）；
- 多帧图片使用预解码窗口，只保留播放位置前方若干帧的数据。

### 6.4 SVG 换色

`svg_replace_colors` 用一个 SVG 文件适配不同主题颜色，避免每种颜色各存一份文件。

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| svg_replace_colors | | string | `#B5B5B5\|color_gray_light` | 将颜色 A 替换为颜色 B；多组用分号分隔 |
| assert | true | bool | `assert='false'` | 图片加载失败时，Debug 模式下是否触发断言 |

- 格式为 `原值|目标值`，多组用 `;` 分隔，例如 `#B5B5B5|color_gray_light;#B2B2B2|color_gray_dark`；
- 目标值可以是在 `global.xml` 中定义的颜色名，也可以是颜色值；目标不是颜色值时按字符串替换；
- 仓库中把常用映射写成了变量（`SVG_COLOR_BORDER`、`SVG_COLOR_INACTIVE`、`SVG_COLOR_DISABLED`、`SVG_COLOR_ACCENT`、`SVG_COLOR_DARK`），写法如 `svg_replace_colors='${SVG_COLOR_BORDER}'`。

### 6.5 使用示例

```xml
<!-- 图片与 XML 同目录 -->
<Control bkimage="logo_18x18.png"/>

<!-- 相对资源根目录 -->
<Control bkimage="public/animation/loading1.json"/>

<!-- 内联属性 + 九宫格 -->
<Control bkimage="file='public/input/bg.png' corner='4,4,4,4'"/>

<!-- 动画图片 -->
<Control width="auto" height="auto"
         bkimage="file='gif_test.gif' width='150' play_count='-1'"
         valign="center" margin="8"/>
```

```xml
<!-- 用 Event 控制动画启停（render 示例） -->
<Control width="80" height="80" bkimage="file='fan.gif' width='80' height='80' play_count='0'">
    <Event type="mouse_enter" receiver="" apply_attribute="start_image_animation={}"/>
    <Event type="mouse_leave" receiver="" apply_attribute="stop_image_animation={}"/>
</Control>
```

## 7. 通用样式（Class）

### 7.1 基本用法

```xml
<Class name="btn_global_icon_primary"
       font="system_bold_14"
       normal_text_color="color_white"
       normal_image="file='${PATH_BUTTON}/btn_global_blue_${SIZE_BTN_GLOBAL_DEFAULT}_normal.svg'"
       hovered_image="file='${PATH_BUTTON}/btn_global_blue_${SIZE_BTN_GLOBAL_DEFAULT}_hovered.svg'"
       pressed_image="file='${PATH_BUTTON}/btn_global_blue_${SIZE_BTN_GLOBAL_DEFAULT}_pressed.svg'"/>
```

```xml
<Button class="btn_global_icon_primary" text="确定" tooltip_text="ui::Button"/>
```

- **`class` 必须写在最前面**：解析时先应用 Class 中的属性，后面的实例属性才能覆盖它；
- 实例只需覆盖差异属性，例如 `class="btn_global_icon_primary" font="system_bold_12"`；
- 属性值外层双引号内不能再写双引号，可改用单引号或花括号（`padding='1,1,1,1'`、`padding={1,0,0,0}`）。

### 7.2 继承（Class 引用另一个 Class）

在 `Class` 定义中写 `class="基类名"` 即可继承基类，只写差异属性。内置按钮的继承链：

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

- 基类必须已注册（定义在派生类之前）；
- `class` 在 `Class` 中的含义与控件实例一致：**先应用基类属性，再应用自身属性**，因此 `class` 必须紧跟 `name`；
- 派生类只覆盖差异项，避免重复定义尺寸、字体、圆角等公共属性。

### 7.3 control_name

`control_name` 为引用该样式的控件指定控件名，等价于在实例上写 `name`：

```xml
<Class name="btn_window_settings" ... control_name="btn_window_settings"/>
```

```xml
<Button class="btn_window_settings" tooltip_text="设置"/>
<!-- 等价于 <Button name="btn_window_settings" class="btn_window_settings"/> -->
```

- 用于标题栏、窗口按钮等“名字固定”的控件，便于用 `FindControl` 查找；
- 实例上的 `name` 优先于 Class 的 `control_name`；
- `btn_page_fullscreen` 是例外：类名为 `btn_page_fullscreen`，`control_name` 保留为 `btn_view_fullscreen`，以兼容 cef / WebView2 示例的查找代码。

### 7.4 命名规范

| 规则 | 说明 | 示例 |
| --- | --- | --- |
| 控件前缀 | 类名以控件族开头，便于查找 | `btn_`、`combo_`、`list_ctrl_`、`tab_ctrl_`、`rich_edit_` |
| `_base` | 表示基类，供派生类继承 | `btn_base`、`combo_base`、`rich_edit_base` |
| 变体后缀 | 描述形态或语义，而不是具体数值 | `_image`（图片皮肤）、`_round`（圆角）、`_collapsible`（可折叠） |
| 语义角色 | 按钮用语义命名，不写颜色/尺寸 | `btn_global_icon_primary`、`btn_global_icon_danger` |
| 禁止魔法数字 | 类名不写 `80x30`、`_11` 等实现细节 | 用 `SIZE_BTN_GLOBAL_DEFAULT` 变量表达尺寸 |
| 非激活属性 | 统一使用 `wndinactive_` 前缀 | `wndinactive_bkcolor`、`wndinactive_normal_image` |

### 7.5 内置 Class 目录

以下按 `global.xml` 的分组顺序列出全部内置 Class；“继承”列只列出直接基类，“-”表示没有显式基类。

#### 7.5.1 窗口级样式

只用于 `Window` 节点的 `class`，不能用在普通控件上。

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `popup_window` | 普通弹出窗口（菜单、提示、下拉列表、Toast、浮层卡片、MessageBox） | - | - | 窗口级样式 |
| `menu_window` | 菜单窗口（菜单、子菜单、上下文菜单） | - | - | 使用圆角阴影 |

#### 7.5.2 窗口标题栏与窗口按钮

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `window_title_bar` | 标题栏容器 | - | `window_title_bar` | 统一高度、背景与非激活背景 |
| `title_bar_logo` | 标题栏左上角 Logo | - | - | - |
| `title_bar_title` | 标题栏标题文本 | - | `title_bar_title` | 统一字体与左边距 |
| `btn_base` | 按钮基类 | - | - | 所有窗口按钮的根基类 |
| `btn_window_base` | 窗口按钮基类 | `btn_base` | - | 统一定义宽高 |
| `btn_window_min` | 最小化按钮 | `btn_window_base` | `btn_window_min` | - |
| `btn_window_max` | 最大化按钮 | `btn_window_base` | `btn_window_max` | - |
| `btn_window_restore` | 还原按钮 | `btn_window_base` | `btn_window_restore` | - |
| `btn_window_close` | 关闭按钮 | `btn_window_base` | `btn_window_close` | 悬停为红色 |
| `btn_window_fullscreen` | 窗口全屏按钮 | `btn_window_base` | `btn_window_fullscreen` | 与页面全屏区分 |
| `btn_window_settings` | 设置按钮 | `btn_window_base` | `btn_window_settings` | - |
| `btn_page_fullscreen` | 页面全屏按钮 | `btn_window_base` | `btn_view_fullscreen` | 保持旧控件名以兼容示例 |
| `btn_switch_theme` | 切换主题按钮 | `btn_window_base` | `btn_window_theme` | - |
| `btn_switch_language` | 切换语言按钮 | `btn_window_base` | `btn_window_language` | - |

#### 7.5.3 按钮

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `btn_global` | 主题色纯色按钮 | - | - | 颜色随主题变化 |
| `btn_global_primary` | 主色实心按钮 | - | - | 强调色背景 |
| `toolbar_btn` | 工具条按钮 | `btn_global` | - | 64×28 |
| `toolbar_checkbox` | 工具条复选按钮 | `btn_global` | - | 含选中态颜色 |
| `toolbar_separator` | 工具条分隔条 | - | - | 垂直 1px 线 |
| `btn_global_icon_primary` | 主操作图片按钮 | - | - | 蓝色图片皮肤 |
| `btn_global_icon_secondary` | 次要操作图片按钮 | - | - | 白色图片皮肤 |
| `btn_global_icon_danger` | 危险操作图片按钮 | - | - | 红色图片皮肤 |
| `btn_global_icon_neutral` | 中性操作图片按钮 | - | - | 灰色图片皮肤 |
| `btn_global_color_gray` | 固定灰色按钮 | - | - | 颜色不随主题变化 |
| `btn_global_color_white` | 固定白色按钮 | - | - | 颜色不随主题变化 |
| `btn_global_color_blue` | 固定蓝色按钮 | - | - | 颜色不随主题变化 |
| `btn_global_color_red` | 固定红色按钮 | - | - | 颜色不随主题变化 |
| `btn_exit_fullscreen` | 退出全屏按钮 | - | - | 浮层形式，带淡入淡出 |
| `btn_recycle` | 删除/回收按钮 | - | - | SVG 换色 |

#### 7.5.4 文本框与编辑框

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `rich_edit_base` | 编辑框基类 | - | - | 单行、文字与光标颜色 |
| `rich_edit_simple` | 无边框编辑框 | `rich_edit_base` | - | - |
| `rich_edit_simple_border` | 全边框编辑框 | - | - | 悬停/聚焦边框 |
| `rich_edit_simple_border_bottom` | 仅底部边框编辑框 | - | - | 聚焦时底边加粗 |
| `rich_edit_prompt` | 占位提示编辑框 | - | - | 显示 `prompt_color` 提示文字 |
| `rich_edit_spin` | 数字步进编辑框 | - | - | 引用 Spin 子控件类 |
| `rich_edit_spin_box` | 步进按钮容器 | - | - | 右对齐 |
| `rich_edit_spin_btn_up` | 步进上按钮 | - | - | 箭头 SVG |
| `rich_edit_spin_btn_down` | 步进下按钮 | - | - | 箭头 SVG |
| `rich_edit_spin_border` | 全边框步进编辑框 | - | - | 按钮仅上/下边框 |
| `rich_edit_spin_btn_up_border` | 全边框步进上按钮 | - | - | - |
| `rich_edit_spin_btn_down_border` | 全边框步进下按钮 | - | - | - |
| `rich_edit_clear_btn` | 带清除按钮的编辑框 | - | - | 引用清除按钮样式 |
| `rich_edit_clear_btn_icon` | 清除按钮本体 | - | - | 22×24，右侧对齐 |
| `rich_edit_show_password_btn` | 带显示密码按钮的编辑框 | - | - | 密码模式 |
| `rich_edit_show_password_btn_icon` | 显示密码按钮本体 | - | - | 眼睛图标 |
| `search_box` | 搜索框 | - | - | 图标 + 输入 + 清除 |
| `search_box_icon` | 搜索框图标 | - | - | - |
| `search_box_edit` | 搜索框输入区 | `rich_edit_base` | - | - |
| `search_box_clear_btn` | 搜索框清除按钮 | - | - | - |
| `url_bar` | 浏览器地址栏 | - | - | 安全状态、历史、重置 |
| `url_bar_icon_secure` | 安全连接图标 | - | - | - |
| `url_bar_icon_insecure` | 不安全连接图标 | - | - | - |
| `url_bar_edit` | 地址栏输入区 | `rich_edit_base` | - | - |
| `url_bar_clear_btn` | 地址栏清除按钮 | - | - | - |
| `url_bar_fav_btn` | 地址栏收藏按钮 | - | - | - |
| `tag_input` | 标签输入框 | - | - | 标签 + 输入区 |
| `tag_input_tag` | 标签容器 | - | - | - |
| `tag_input_tag_text` | 标签文字 | - | - | - |
| `tag_input_tag_close` | 标签关闭按钮 | - | - | - |
| `tag_input_edit` | 标签输入区 | `rich_edit_base` | - | - |
| `auto_complete` | 自动完成输入框 | - | - | 输入 + 候选浮层 |
| `auto_complete_edit` | 自动完成输入区 | `rich_edit_base` | - | - |
| `auto_complete_flyout` | 候选浮层容器 | - | - | - |
| `auto_complete_list` | 候选列表 | - | - | - |
| `auto_complete_item` | 候选列表项 | - | - | - |
| `auto_complete_item_match` | 候选匹配前缀 | - | - | 强调色 |
| `auto_complete_item_text` | 候选剩余文本 | - | - | - |
| `rich_text` | 富文本基本属性 | - | - | - |
| `rich_text_paragraph` | 富文本段落 | `rich_text` | - | 大行距、自动换行 |
| `ip_address` | IP 地址输入控件 | - | - | - |
| `hot_key` | 热键输入控件 | - | - | - |
| `hyper_link` | 超链接控件 | - | - | - |

#### 7.5.5 选择类控件

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `checkbox_toggle_default` | 复选框（切换样式 1） | - | - | 图标皮肤 |
| `checkbox_toggle_accent` | 复选框（切换样式 2） | - | - | 图标皮肤 |
| `checkbox_fill` | 实心图标复选框 | - | - | - |
| `checkbox_outline` | 描边图标复选框 | - | - | - |
| `radio_default` | 默认尺寸单选 | - | - | 20px 圆形 |
| `radio_small` | 小号单选 | - | - | 16px 圆形 |
| `switch` | 滑块开关（iOS 默认） | - | - | 51×31 |
| `switch_ios` | iOS 风格开关 | - | - | 白色大滑块 + 投影 |
| `switch_small` | 小号开关 | - | - | 20×40 |
| `switch_fluent` | Fluent(Win11) 风格开关 | - | - | 48×24 |
| `switch_material` | Material Design 3 开关 | - | - | 52×32 |

#### 7.5.6 下拉框与级联选择

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `combo_list_item` | 下拉列表项 | - | - | 悬停/选中 4px 圆角胶囊 |
| `check_combo_item` | 多选下拉列表项 | `combo_list_item` | - | 叠加复选框 |
| `combo_visual` | 下拉框基类 | - | - | 继承链起点 |
| `combo_base` | 下拉框基类 | `combo_visual` | - | - |
| `combo` | 标准下拉框 | `combo_base` | - | - |
| `filter_combo` | 可过滤下拉框 | `combo` | - | - |
| `check_combo` | 可勾选下拉框 | `combo_visual` | - | - |
| `combo_button` | 下拉框右侧箭头按钮 | - | - | 被 `combo` 等引用 |
| `cascader_inline` | 级联选择器（内嵌多列） | - | - | 父项变更过滤子项 |
| `cascader` | 级联选择器（下拉形态） | - | - | 选择框 + 弹出多列 |
| `cascader_popup` | 级联下拉浮层内的多列列表 | - | - | - |

#### 7.5.7 列表、树与树表

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `list` | ListBox 列表 | - | - | 背景 + 垂直滚动条 |
| `list_item` | 列表项 | - | - | 悬停/选中背景 |
| `tree_view` | 树形控件 | - | - | 背景 + 垂直滚动条 |
| `tree_node` | 树节点 | - | - | - |
| `tree_node_checkbox` | 树节点复选框 | - | - | - |
| `tree_node_expand` | 树节点展开/折叠图标 | - | - | - |
| `tree_grid` | 树表格 | - | - | - |
| `tree_grid_header_cell` | 树表头单元格 | - | - | - |
| `tree_grid_cell` | 树表单元格 | - | - | - |
| `tree_grid_row` | 树表行 | - | - | - |
| `tree_grid_expand` | 树表展开/折叠图标 | - | - | 宽度须与固定宽度一致，勿加 margin |
| `tree_grid_check` | 树表复选框 | - | - | - |

#### 7.5.8 ListCtrl 列表控件

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `list_ctrl` | ListCtrl 主体 | - | - | 报表/图标/列表视图 |
| `list_ctrl_header` | 表头容器 | - | - | - |
| `list_ctrl_header_item` | 表头单元格 | - | - | - |
| `list_ctrl_header_split_box` | 表头列宽拖动容器 | - | - | - |
| `list_ctrl_header_split_control` | 表头列宽拖动手柄 | - | - | - |
| `list_ctrl_checkbox` | ListCtrl 复选框 | - | - | - |
| `list_ctrl_report_view` | 报表视图 | - | - | - |
| `list_ctrl_item` | 报表视图行 | - | - | - |
| `list_ctrl_sub_item` | 报表视图单元格 | - | - | - |
| `list_ctrl_icon_view` | 图标视图 | - | - | - |
| `list_ctrl_icon_view_item` | 图标视图项 | - | - | - |
| `list_ctrl_icon_view_item_image` | 图标视图图片 | - | - | 水平居中 |
| `list_ctrl_icon_view_item_label` | 图标视图文字 | - | - | - |
| `list_ctrl_list_view` | 列表视图 | - | - | - |
| `list_ctrl_list_view_item` | 列表视图项 | - | - | - |
| `list_ctrl_list_view_item_image` | 列表视图图片 | - | - | 垂直居中 |
| `list_ctrl_list_view_item_label` | 列表视图文字 | - | - | - |
| `list_ctrl_richedit` | 单元格编辑框 | `rich_edit_simple_border` | - | - |
| `list_ctrl_datetime` | 单元格日期编辑框 | `rich_edit_simple_border` | - | - |
| `list_ctrl_combo_flyout` | 单元格下拉候选浮层 | - | - | `kEditCombo` 使用 |
| `list_ctrl_combo_list` | 单元格下拉候选列表 | - | - | - |
| `list_ctrl_combo_item` | 单元格下拉候选项 | - | - | - |

#### 7.5.9 TabCtrl 与徽标

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `tab_ctrl` | TabCtrl 主体 | - | - | - |
| `tab_ctrl_item` | 标签项 | - | - | - |
| `tab_ctrl_item_icon` | 标签图标 | - | - | - |
| `tab_ctrl_item_title` | 标签标题 | - | - | - |
| `tab_ctrl_item_close` | 标签关闭按钮 | - | - | - |
| `tab_ctrl_item_line` | 标签底部分隔线 | - | - | - |
| `tab_ctrl_item_badge` | 标签角标 | - | - | 挤压标题模式 |
| `tab_ctrl_item_badge_float` | 标签浮动角标 | - | - | 右上角浮动，不挤压标题 |
| `tab_ctrl_item_badge_dot` | 标签小圆点 | - | - | - |
| `tab_ctrl_indicator` | 指示条风格 TabCtrl | - | - | 与 `tab_ctrl` 组合使用 |
| `tab_ctrl_item_indicator` | 指示条风格标签项 | - | - | 与 `tab_ctrl_item` 组合使用 |
| `tab_ctrl_item_indicator_title` | 指示条风格标签标题 | - | - | 水平居中 |
| `badge` | 未读数角标 | - | - | `count<=0` 自动隐藏 |
| `badge_dot` | 小红点 | - | - | - |

#### 7.5.10 菜单与菜单栏

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `menu` | 菜单容器 | - | - | - |
| `menu_element` | 菜单项 | - | - | 悬停/选中 4px 圆角 |
| `menu_text` | 菜单文字 | - | - | - |
| `menu_text_shortcut` | 菜单快捷键文字 | - | - | - |
| `menu_split_box` | 菜单分隔容器 | - | - | - |
| `menu_split_line` | 菜单分隔线 | - | - | - |
| `menu_checkbox` | 菜单复选标记 | - | - | 勾选图标 |
| `menu_mark_dot` | 菜单选中标记（圆点） | - | - | - |
| `menu_mark_square` | 菜单选中标记（方块） | - | - | - |
| `menu_mark_ring` | 菜单选中标记（圆圈点） | - | - | - |
| `menu_mark_check` | 菜单选中标记（对勾） | - | - | - |
| `menu_bar` | 菜单栏容器 | - | - | - |
| `menu_bar_btn` | 菜单栏按钮 | - | - | 含焦点框 |

#### 7.5.11 分割线与分组框

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `split_line_horizontal_level1` | 一级水平分割线 | - | - | 1px |
| `split_line_horizontal_level2` | 二级水平分割线 | - | - | 1px |
| `split_line_vertical_level1` | 一级垂直分割线 | - | - | 1px |
| `split_line_vertical_level2` | 二级垂直分割线 | - | - | 1px |
| `split_vertical` | 垂直拖动分割条 | - | - | 5px 宽，三态 |
| `split_horizontal` | 水平拖动分割条 | - | - | 5px 高，三态 |
| `group_box` | 分组框 | - | - | 直角 |
| `group_box_round` | 圆角分组框 | - | - | - |
| `group_box_collapsible` | 可折叠分组框 | - | - | 与 `group_box_round` 组合 |

#### 7.5.12 滚动条

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `scrollbar_base` | 滚动条基类 | - | - | 关闭淡入淡出 |
| `vscrollbar` | 垂直滚动条（简约） | `scrollbar_base` | - | 无上下按钮 |
| `hscrollbar` | 水平滚动条（简约） | `scrollbar_base` | - | 无左右按钮 |
| `vscrollbar_with_button` | 垂直滚动条（标准） | `scrollbar_base` | - | 含上下按钮 |
| `hscrollbar_with_button` | 水平滚动条（标准） | `scrollbar_base` | - | 含左右按钮 |

#### 7.5.13 进度条与滑块

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `progress_horizontal` | 水平进度条（纯色） | - | - | - |
| `progress_vertical` | 垂直进度条（纯色） | - | - | - |
| `progress_horizontal_image` | 水平进度条（图片） | `progress_horizontal` | - | 清空颜色，只覆盖图片 |
| `progress_vertical_image` | 垂直进度条（图片） | `progress_vertical` | - | 清空颜色，只覆盖图片 |
| `slider_horizontal` | 水平滑块（纯色） | - | - | 三态缩略图 |
| `slider_vertical` | 垂直滑块（纯色） | - | - | 三态缩略图 |
| `slider_horizontal_image` | 水平滑块（图片） | `slider_horizontal` | - | 清空颜色，只覆盖图片 |
| `slider_vertical_image` | 垂直滑块（图片） | `slider_vertical` | - | 清空颜色，只覆盖图片 |
| `range_slider_horizontal` | 水平双滑块范围选择 | - | - | 允许在控件外绘制气泡 |
| `range_slider_vertical` | 垂直双滑块范围选择 | - | - | 允许在控件外绘制气泡 |

#### 7.5.14 其他控件

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `stepper_node` | 步骤条节点 | - | - | 悬停/按下光晕 SVG |
| `rating` | 星级评分 | - | - | SVG 星形，跟随主题 |
| `carousel` | 图片轮播 | - | - | 切换按钮与指示点 SVG |

#### 7.5.15 导航类控件

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `pagination_page` | 分页页码按钮 | - | - | 含选中态 |
| `pagination_nav_btn` | 分页导航/省略按钮 | - | - | - |
| `pagination_page_size` | 每页条数选择器 | `combo` | - | 圆角描边 |
| `breadcrumb` | 面包屑导航 | - | - | 链接层级 + 胶囊反馈 |
| `address_bar` | 地址栏 | - | - | 历史、重置、折叠 |
| `address_bar_edit` | 地址栏输入区 | `rich_edit_base` | - | - |
| `address_bar_sub_path_hbox` | 路径片段容器 | - | - | - |
| `address_bar_sub_path_btn` | 路径片段按钮 | - | - | - |
| `address_bar_sub_path_btn_current` | 当前路径片段 | - | - | 强调色文字 |
| `address_bar_sub_path_root` | 根目录片段 | - | - | 文件夹图标 |
| `address_bar_sub_path_drive` | 磁盘片段 | - | - | 磁盘图标 |
| `address_bar_sub_path_computer` | 计算机片段 | - | - | 计算机图标 |
| `address_bar_sub_path_collapse` | 路径折叠按钮 | - | - | 省略号图标 |
| `address_bar_reset_btn` | 地址栏重置按钮 | - | - | - |
| `address_bar_history_btn` | 地址栏历史按钮 | - | - | - |
| `address_bar_path_separator` | 路径分隔符 | - | - | 右箭头图标 |

#### 7.5.16 浮层组件与遮罩

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `flyout` | Flyout 浮层内容容器 | - | - | 窗口属性由 `popup_window` 提供 |
| `flyout_title` | Flyout 标题 | - | - | - |
| `flyout_description` | Flyout 说明文字 | - | - | 自动换行 |
| `popover_trigger` | Popover 文本锚点 | - | - | 链接外观 |
| `popover_anchor` | Popover 按钮锚点 | - | - | 96×28 |
| `popover_anchor_primary` | Popover 主色锚点 | `popover_anchor` | - | 112 宽 |
| `popover_card` | Popover 卡片容器 | - | - | 阴影由窗口根节点配置 |
| `popover_arrow_up` | 向上箭头 | - | - | 16×9 |
| `popover_arrow_down` | 向下箭头 | - | - | 16×9 |
| `popover_arrow_left` | 向左箭头 | - | - | 9×16 |
| `popover_arrow_right` | 向右箭头 | - | - | 9×16 |
| `popover_title` | Popover 标题 | - | - | - |
| `popover_content` | Popover 正文 | - | - | 自动换行 |
| `popconfirm_icon_warning` | Popconfirm 警告图标 | - | - | - |
| `popconfirm_icon_info` | Popconfirm 信息图标 | - | - | - |
| `popconfirm_icon_success` | Popconfirm 成功图标 | - | - | - |
| `popconfirm_icon_error` | Popconfirm 错误图标 | - | - | - |
| `popconfirm_title` | Popconfirm 标题 | `popover_title` | - | 超长自动换行 |
| `popconfirm_description` | Popconfirm 描述 | `popover_content` | - | - |
| `popconfirm_btn` | Popconfirm 按钮基类 | - | - | 宽度自适应 |
| `popconfirm_btn_cancel` | Popconfirm 取消按钮 | `btn_global` | - | - |
| `popconfirm_btn_ok_default` | Popconfirm 确认（默认） | `popconfirm_btn_cancel` | - | - |
| `popconfirm_btn_ok_primary` | Popconfirm 确认（主色） | `btn_global_primary` | - | - |
| `popconfirm_btn_ok_danger` | Popconfirm 确认（危险） | `popconfirm_btn` | - | danger 语义色 |
| `mask` | 遮罩/蒙版层 | - | - | 可镂空高亮控件 |

#### 7.5.17 属性表格

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `property_grid` | Property Grid 属性表格 | - | - | 部分子类在 `public/property_grid/property_grid.xml` 中定义 |

#### 7.5.18 Avatar 与 Calendar

| 类名 | 用途 | 继承 | control_name | 备注 |
| --- | --- | --- | --- | --- |
| `avatar` | 头像基类（圆形 32×32） | - | - | 文字字号取短边 50% |
| `avatar_small` | 小头像（24×24） | `avatar` | - | - |
| `avatar_large` | 大头像（40×40） | `avatar` | - | - |
| `avatar_xlarge` | 超大头像（64×64） | `avatar` | - | - |
| `avatar_square` | 圆角方形头像 | `avatar` | - | 圆角 8 |
| `avatar_large_square` | 圆角方形大头像 | `avatar_square` | - | - |
| `avatar_user` | 内置用户图标头像 | `avatar` | - | SVG 换色 |
| `avatar_user_large` | 内置用户图标大头像 | `avatar_large` | - | - |
| `avatar_photo` | 图片头像 | `avatar_large` | - | cover 填充 + 形状裁剪 |
| `avatar_text` | 粗体文字头像 | `avatar` | - | - |
| `calendar` | 日历面板容器 | - | - | 280×240 |
| `calendar_weekday` | 星期标题 | - | - | - |
| `calendar_day` | 当月日期格 | - | - | - |
| `calendar_day_muted` | 非当月日期格 | - | - | 灰色文字 |
| `calendar_day_today` | 今天日期格 | - | - | 强调色文字 |
| `calendar_day_selected` | 选中日期格 | - | - | 强调色背景 |
| `calendar_day_range_middle` | 范围中间日期格 | - | - | 浅色背景 |
| `calendar_day_hovered` | 悬停日期格 | - | - | - |

### 7.6 组合用法

有些控件需要叠加两个 Class：第一个提供控件主体样式，第二个提供外观变体。此时 `class` 中**先写主体，再写变体**，后写的属性覆盖先写的：

```xml
<!-- 指示条风格的 TabCtrl -->
<TabCtrl class="tab_ctrl tab_ctrl_indicator"/>

<!-- 指示条风格的标签项 -->
<TabCtrlItem class="tab_ctrl_item tab_ctrl_item_indicator"/>

<!-- 圆角 + 可折叠分组框 -->
<GroupBox class="group_box_round group_box_collapsible"/>
```

### 7.7 非激活状态（wndinactive_*）

窗口失去激活时，配置了 `wndinactive_*` 的控件改用非激活取值绘制；**未配置的控件外观完全不变**。

```xml
<Class name="window_title_bar"
       bkcolor="bg_titlebar"
       wndinactive_bkcolor="bg_titlebar_inactive"/>

<Button class="btn_window_close"
        wndinactive_normal_image="file='public/caption/window_close_inactive.svg' ..."/>
```

回退规则（详见 [Control.md](./Control.md) 的“非激活状态属性”）：

1. 状态色/文字色/边框色/状态图片：先取“非激活 + 当前状态”，没有则取“非激活 normal”，仍没有则回退到激活态当前状态；
2. 非激活只影响绘制，不修改控件属性，也不触发状态变化事件。

### 7.8 Class 可用属性

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `btn_window_close` | 类名（Class 定义中的 `name` 表示类名，不是控件名） |
| class | | string | `btn_window_base` | 继承的基类名；必须紧跟 `name` |
| control_name | | string | `btn_window_close` | 引用该样式的控件的默认控件名，等价于实例上的 `name` |
| wndinactive_* | | string | `wndinactive_bkcolor="bg_titlebar_inactive"` | 窗口非激活时的替代属性，清单见 [Control.md](./Control.md) |
| 任意控件属性 | | string | `font="system_bold_14"` | 属性值必须做 XML 转义，或用单引号/花括号替代双引号 |

## 8. 引用其它全局资源文件（Include）

全局资源较多时，可以把 `Var`、`Font`、`FontFile`、`ThemeColor`、`Class`、`Alias` 拆分到同目录的其它 XML 文件，再用 `Include` 引用：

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

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| src / source | | string | `my_vars.xml` | 被引用文件名；优先在 `global.xml` 同目录查找 |

注意事项：

- 被引用文件的根节点必须为 `Global`，否则 Debug 下断言失败；
- 引用是递归的，被引用文件中可以继续 `Include`；
- 同名资源按“后加载覆盖先加载”处理，与写在同一个文件中的顺序语义一致；
- 仓库的 `default` 主题**不采用**拆分方案：Class 的继承链与变量依赖都集中在一处，便于查找。

## 9. 全局渲染后端配置（render_backend_type）

在 `<Global>` 根节点设置 `render_backend_type`、`vsync`、`msaa`，作为**窗口未显式设置时的默认值**：

```xml
<Global render_backend_type="GL" vsync="true" msaa="4">
    <Theme name="Default" type="base" style="combined" version="2.0"/>
</Global>
```

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| render_backend_type | | string | `GL` | `CPU`：CPU 绘制；`GL`/`GPU`：OpenGL 绘制。设置后启用全局默认配置 |
| vsync | false | bool | `true` | 是否垂直同步，仅 GL 有效（默认禁用，`kDefaultDisableVsync=true`） |
| msaa | 0 | int | `4` | MSAA 采样数，0 表示不启用，仅 GL 有效 |

优先级与回退：

- 窗口 XML（含 `class` 继承）显式设置的字段优先；三个字段分别独立判断；
- 运行时调用 `Window::SetRenderBackendType()` / `SetAttribute()` 优先级最高；
- 全局配置只影响**之后新建**的窗口，不切换已存在窗口；
- GL/GPU 仅在 Windows 平台且非 SDL 构建模式可用；SDL、非 Windows、Windows ARM64 自动回退 CPU；
- 无法创建 GL 上下文（远程桌面、虚拟机、缺少驱动）时回退 CPU，实际后端以 `Window::GetRenderBackendType()` 为准；
- 层窗口（`layered_window="true"`、`opacity < 255`、`alpha < 255`）不支持 OpenGL，自动使用 CPU。

```cpp
// 启用全局默认配置（仅影响之后新建的窗口）
GlobalManager::Instance().SetGlobalRenderBackendType(RenderBackendType::kNativeGL_BackendType, 4, false, true);

// 关闭全局默认配置（不影响已创建窗口）
GlobalManager::Instance().ClearGlobalRenderBackendType();
```

## 10. 全局资源管理接口

| 类名称 | 关联头文件 | 用途 |
| :--- | :--- | :--- |
| GlobalManager | [duilib/Core/GlobalManager.h](../duilib/Core/GlobalManager.h) | 全局属性管理：global.xml、变量、别名、语言设置等 |
| IRenderFactory | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 渲染对象管理：Font、Pen、Brush、Path、Matrix、Bitmap、Render |
| FontManager | [duilib/Core/FontManager.h](../duilib/Core/FontManager.h) | 字体管理 |
| ColorManager | [duilib/Core/ColorManager.h](../duilib/Core/ColorManager.h) | 颜色管理 |
| IconManager | [duilib/Core/IconManager.h](../duilib/Core/IconManager.h) | HICON 句柄管理 |
| ZipManager | [duilib/Core/ZipManager.h](../duilib/Core/ZipManager.h) | ZIP 压缩包管理 |
| DpiManager | [duilib/Core/DpiManager.h](../duilib/Core/DpiManager.h) | DPI 管理 |
| TimerManager | [duilib/Core/TimerManager.h](../duilib/Core/TimerManager.h) | 定时器管理 |
| LangManager | [duilib/Core/LangManager.h](../duilib/Core/LangManager.h) | 多语言管理 |
| ImageManager | [duilib/Core/ImageManager.h](../duilib/Core/ImageManager.h) | 图片管理 |
| ImageDecoderFactory | [duilib/Image/ImageDecoderFactory.h](../duilib/Image/ImageDecoderFactory.h) | 图片解码器管理，可扩展图片格式 |
| ThreadManager | [duilib/Core/ThreadManager.h](../duilib/Core/ThreadManager.h) | 线程间通信 |
| CursorManager | [duilib/Core/CursorManager.h](../duilib/Core/CursorManager.h) | 光标管理 |
| WindowManager | [duilib/Core/WindowManager.h](../duilib/Core/WindowManager.h) | 窗口管理 |
| ThemeManager | [duilib/Core/ThemeManager.h](../duilib/Core/ThemeManager.h) | 主题管理 |

## 11. 常见问题与迁移

### 11.1 旧属性别名（Alias）

`Alias` 用于兼容旧版 XML，新代码不要引用：

```xml
<Alias name="bk_wnd_darkcolor" value="bg_window_main"/>
<Alias name="btn_wnd_close_11" value="btn_window_close"/>
```

| 属性 | 默认值 | 类型 | 取值示例 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `btn_wnd_close_11` | 旧名称 |
| value | | string | `btn_window_close` | 新名称（颜色名、类名等） |

### 11.2 `_11` 后缀的含义

`_11` 是旧版窗口按钮类名的遗留后缀，与 Windows 11 无关，现已全部删除：`btn_wnd_min_11` → `btn_window_min`，旧名保留在别名表中。

### 11.3 旧类名迁移对照

| 旧类名 | 新类名 |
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

### 11.4 颜色缺失

- 自定义颜色主题缺少某个颜色名时，Debug 模式会触发断言，Release 模式回退到默认值；
- 新增颜色必须同时加到 `color_dark` 与 `color_light`，名称保持一致；
- 修改颜色矩阵后运行 `python docs/Tools/check_theme.py`。

### 11.5 Class 覆盖不生效

- 检查 `class` 是否写在所有属性最前面；
- 检查实例属性是否写在 `class` 之后；
- 检查基类是否在派生类之前定义。

### 11.6 `${变量}` 未被替换

- 检查 `Var` 是否定义在使用它的 `Class` 之前；
- 检查变量名大小写是否一致；
- 循环引用超过 100 次会停止展开，保留原样。

### 11.7 相关文档

- [Theme.md](./Theme.md)：主题目录、颜色定义、主题切换、强调色；
- [Control.md](./Control.md)：控件属性、`wndinactive_*` 回退规则；
- [XmlNode.md](./XmlNode.md)：控件 XML 节点与布局属性；
- [Window.md](./Window.md)：窗口 XML 与 `Window` 节点属性。
