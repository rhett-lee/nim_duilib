# 用 AI 写 C++ 桌面 UI：TRAE + nim_duilib 实战

> 记不住 UI 框架的 API 名、文档里的函数名写错一个字母就编译失败——这类重复劳动该交给工具。
> 本文讲怎么用 TRAE 的项目 Skill，让 AI 在 nim_duilib 框架下直接产出**能编译、能运行**的窗口代码：
> 从建窗口到绑事件，全程有模板兜底、有脚本校验、有语法预检。

---

## 一、为什么是 nim_duilib + TRAE

**nim_duilib** 是一个 XML 描述界面 + C++ 写逻辑的跨平台桌面 UI 框架（C++20，渲染基于 Skia），
支持 Windows / Linux / macOS / FreeBSD。窗口外观写在 XML 里，行为写在继承 `ui::WindowImplBase`
的 C++ 类里，两者通过控件 `name` 关联——写起来像前端，跑起来是原生程序。

**TRAE** 是一款 AI 驱动的 IDE，支持项目级 Skill（技能包）。给项目配一个 Skill，等于把
「这个框架的 API 约定、命名规则、常见坑」结构化地交给 AI，让它在对话里直接生成正确代码。

两者结合的效果：**你说「帮我建一个带按钮的窗口」，AI 交付 C++ 头文件、实现、XML 布局、
主线程与入口，并顺手跑一遍语法检查和文档校验。**

> 本文所有命令与路径都以仓库为准；版本号、依赖清单这类会随项目演进的数值不写死在文中，
> 一律指向 `cmake/third_party_versions.json` 与 `README.md`。

---

## 二、环境准备：第一次拉源码后要做的事

仓库里不含编译好的依赖库（Skia、SDL3、CEF 等由脚本按需获取），新克隆后直接开工程会找不到库。
**这一步只做一次**，之后都是增量构建。

```bash
cd <仓库根>

# 第 1 步：环境自检（只检查，不改仓库）
python3 build/build.py doctor

# 第 2 步：准备依赖 + 编译库与示例（默认 Release）
python3 build/build.py
```

- 依赖版本固定在 `cmake/third_party_versions.json`，缓存在仓库同级目录，可用 `--deps-root` 改位置；
- 构建树在 `out/<arch>/<Config>/`，产物落在 `lib/` 与 `bin/`；
- 需要 Debug 就加 `--config Debug`（一次只构建一个配置）；
- Windows 上没有 `python3` 命令时，换成 `py -3 build\build.py`。

只想确认库能编译通过，可以用 `python3 build/build.py build --no-examples --target duilib`；
完整参数见 `build/docs/build-reference.md`，环境要求与实测矩阵见 `README.md`。

> **小贴士**：日常改代码不需要全量链接构建。后面的 `/Zs` 语法检查模式不生成 obj、不链接，
> 几秒钟就能确认 API 用法对不对。

---

## 三、给项目装上 nim_duilib 专用 Skill

Skill 是一组指导 AI 行为的指令文件，放在仓库的 `.trae/skills/` 下。装好之后，对话里提到建窗口、
改 XML、加控件、绑事件，AI 会自动加载对应的参考文档。

### 目录结构

```
.trae/skills/nim-duilib/
├── SKILL.md                  # 入口：路由表 + 必守约束 + 权威源对照表
├── references/               # 按需加载的专题文档（不要一次全读）
│   ├── create-window.md      #   新建窗口（四件套 + 主线程）
│   ├── xml-layout.md         #   XML 布局、容器选择、尺寸写法
│   ├── add-control.md        #   控件属性、动态增删数据
│   ├── event-handler.md      #   事件绑定（XML 内联 / C++ Attach）
│   ├── theme.md              #   主题、语义色、字体、global.xml 的 Class
│   ├── resource-pack.md      #   资源打包：目录 / ZIP / 嵌入 EXE
│   ├── api-reference.md      #   完整速查表（查表时才读）
│   └── pitfalls.md           #   已知坑及是否仍存在
├── assets/templates/         # 已核对可用的骨架文件
│   ├── CMakeLists.txt
│   ├── MyForm.h / MyForm.cpp
│   └── my_form.xml
└── scripts/verify_docs.py    # 文档与源码漂移校验
```

设计上只有两个要点：**单 Skill + 分层参考**（多个描述相近的 Skill 会互相抢触发，拆成入口 +
`references/` 后平时只占极少上下文），以及**模板必须存在**（让 AI 复制已验证骨架，比让它照文档
现写可靠得多）。

### SKILL.md 的 frontmatter

```yaml
---
name: nim-duilib
description: nim_duilib C++ desktop UI framework guide. Use when creating windows,
  XML layouts, adding controls, binding events, theming, or packaging resources.
  Also for diagnosing render or style issues.
---
```

`description` 是 AI 路由器唯一看到的触发文本，关键动词要放进去。几条硬规则：

- `name` 必须与目录名一致，kebab-case；
- `description` 里不要出现 `<`、`>`、`: `（YAML 冲突）；
- 尽量控制在 200 字符以内。

---

## 四、实战：一个带按钮的窗口

需求：标题栏 + 一个文字标签 + 一个按钮，点击按钮后标签文字改变。

### 第 1 步：描述需求

```
帮我开发一个简单的应用程序，界面中包含一个按钮。
```

AI 命中「开发应用程序」「按钮」关键词，触发 `nim-duilib` Skill，加载 `references/create-window.md`
与模板文件。

### 第 2 步：AI 产出的文件

从 `assets/templates/` 复制四件套骨架，替换标识符后的工程结构（以 `examples/<你的工程名>/` 为例）：

```
examples/<你的工程名>/
├── CMakeLists.txt            # 构建配置，只 include 公共 cmake 模块
├── XxxForm.h / .cpp          # 窗口类：查控件、绑事件
├── MainThread.h / .cpp       # 主线程：初始化资源 + 创建窗口
├── TestApplication.h / .cpp  # 应用入口：启动消息循环
├── main_windows.cpp          # Windows 入口（wWinMain）
└── (Windows 资源：resource.h / .rc / .ico 等)
bin/resources/themes/default/<皮肤目录名>/
└── <布局文件名>.xml          # 界面布局，与代码通过控件 name 关联
```

**XML 布局**（节选，标题栏直接引用公共 Class）：

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window size="400,200" min_size="240,100"
        caption="0,0,0,36" use_system_caption="false"
        snap_layout_menu="true" sys_menu="true" sys_menu_rect="0,0,36,36"
        shadow_type="default" size_box="4,4,4,4">
    <VBox bkcolor="bg_window_main">
        <HBox class="window_title_bar">
            <Label text="Simple Button Demo" valign="center" margin="8" mouse_enabled="false"/>
            <Control />
            <Button class="btn_window_min" margin="0,2,0,2"/>
            <Button class="btn_window_close" margin="0"/>
        </HBox>
        <Box padding="20,20,20,20" bkcolor="bg_container">
            <VBox valign="center" halign="center" child_margin_y="20">
                <Label name="lbl_msg" text="Click the button!"
                       font="system_regular_14"
                       normal_text_color="text_default"
                       text_align="hcenter,vcenter"/>
                <Button class="btn_global_icon_primary" name="btn_click"
                        text="Click Me" width="120" height="36"/>
            </VBox>
        </Box>
    </VBox>
</Window>
```

**窗口类实现**：

```cpp
#include "MyForm.h"

void MyForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    if (auto* btn = dynamic_cast<ui::Button*>(FindControl(_T("btn_click")))) {
        btn->AttachClick([this](const ui::EventArgs& args) {
            if (args.GetSender() == nullptr) {
                return true;   // 控件已销毁
            }
            if (auto* label = dynamic_cast<ui::Label*>(FindControl(_T("lbl_msg")))) {
                label->SetText(_T("Button clicked!"));
            }
            return true;
        });
    }
}
```

**主线程**：

```cpp
bool MainThread::OnInit()
{
    // 资源根目录按平台自动定位（macOS Bundle 自动落到 Contents/Resources/duilib/resources/）
    ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
    ui::GlobalManager::Instance().Startup(ui::LocalFilesResParam(resourcePath));

    MyForm* window = new MyForm();
    window->CreateWnd(nullptr, ui::WindowCreateParam(_T("Simple Button Demo"), true));
    window->PostQuitMsgWhenClosed(true);
    window->ShowWindow(ui::kSW_SHOW_NORMAL);
    return true;   // 返回 bool，不是 void
}
```

### 第 3 步：自动校验

**文档漂移校验**——确认代码里出现的 API 名、控件名、颜色名、字体 ID 都真实存在于源码：

```bash
python3 .trae/skills/nim-duilib/scripts/verify_docs.py --repo . \
    --extra examples/<你的工程名> bin/resources/themes/default/<皮肤目录名>
```

脚本会先打印本次扫描的文档数与源码索引规模（宏、事件、类名、字体、色名的实际数量以输出为准），
末尾给出是否命中漂移。命中就是真错，改掉再跑。

**语法检查**（MSVC `/Zs`：只编译不链接，几秒出结果）：

```bash
cl.exe -nologo -std:c++20 -utf-8 -EHsc -Zs -W3 \
    -DWIN32 -D_WINDOWS -DUNICODE -D_UNICODE \
    -I<仓库根> -I<源码目录> -I<MSVC include> -I<Windows SDK include> \
    XxxForm.cpp
```

退出码 0 即通过。`UiBind`、`AttachClick` 这类模板错误在这一步就能暴露，不必等全量构建。

---

## 五、六条必守约束——违反了不报错，只静默失效

这是 nim_duilib 开发中代价最高的六类错误。Skill 里内置了这六条，但理解原理更重要。

### 1. `class` 属性必须写在所有属性最前面

```xml
<!-- 正确 -->
<Button class="btn_global_icon_primary" name="ok" text="确定"/>

<!-- 错误：整个 class 的样式被忽略 -->
<Button name="ok" text="确定" class="btn_global_icon_primary"/>
```

框架解析到 `class` 属性时会立刻应用样式，后面的属性再覆盖同名项；`class` 写在后面，
先设的属性会被 class 覆盖回去，等于白写。

### 2. 标题栏与按钮直接引用公共 Class

```xml
<!-- 正确：Class 内已提供固定 name（control_name），实例无需再写 name -->
<HBox class="window_title_bar">...</HBox>
<Button class="btn_window_min"/>
<Button class="btn_window_max"/>
<Button class="btn_window_restore"/>
<Button class="btn_window_close"/>

<!-- 错误：旧名只是兼容 fallback，新代码不要用 -->
<HBox name="window_caption_bar">...</HBox>
<Button name="minbtn"/>
<Button name="closebtn"/>
```

`control_name` 与 `name` 等价，见 `Control::SetAttribute`；Class 定义在
`bin/resources/themes/default/global.xml`。

### 3. 颜色一律写语义色名

```xml
<!-- 正确：语义色名，深浅色主题自动跟随 -->
<VBox bkcolor="bg_window_main">
    <Label normal_text_color="text_default"/>
</VBox>

<!-- 错误：写死色值，深色主题失效 -->
<VBox bkcolor="#FFFFFFFF">
    <Label normal_text_color="#FF000000"/>
</VBox>
```

语义色的真实取值在 `bin/resources/themes/color_light/global.xml` 与 `color_dark/global.xml`；
`themes/default/global.xml` 里只剩旧名→新名的 `<Alias>` 映射。**打包时必须带上 `color_light/`
和 `color_dark/`，否则整屏无色。**

### 4. 取事件发送者用 `args.GetSender()`

```cpp
// 正确
ui::Control* pSender = args.GetSender();
if (pSender == nullptr) return true;   // 控件已销毁

// 错误：pSender 是 private，编译不过
ui::Control* pSender = args.pSender;
```

### 5. `FrameworkThread::OnInit()` 返回 `bool`

```cpp
bool MainThread::OnInit()
{
    // ... 初始化 ...
    return true;
}
```

返回 `void` 编译能过，但框架拿不到初始化结果。

### 6. 资源初始化用 `GetResourceRootPath()`

```cpp
// 正确：自动处理平台差异
ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
ui::GlobalManager::Instance().Startup(ui::LocalFilesResParam(resourcePath));

// 错误：硬编码反斜杠，Linux / macOS 上路径就是错的
std::wstring path = GetCurrentModuleDirectory() + L"\\resources\\";
```

---

## 六、CMakeLists.txt 里的一个隐藏陷阱（现已消除）

早期模板要求每个工程自己算 `DUILIB_SKIA_LIB_SUBPATH` 的默认值，并且**必须写在**
`include(duilib_common.cmake)` **之前**：

```cmake
# 必须放在 include(duilib_common.cmake) 之前！
if(WIN32 AND NOT DEFINED DUILIB_SKIA_LIB_SUBPATH)
    set(DUILIB_SKIA_LIB_SUBPATH "llvm.<CPU_ARCH>.release")
endif()
```

原因：`duilib_common.cmake` 内部用 `option()` 声明这个变量，而 `option()` 执行后变量必然已定义
（值为 `OFF`）。所以 `set()` 写在 `include()` 之后时，`NOT DEFINED` 恒为假，设置永远不生效。

**这段冗余代码已经下沉到 `duilib_common.cmake` 内部**：在每个工程 include 它之后自动计算默认值，
声明方式从 `option()` 换成 `set(... CACHE STRING ...)`——同样不覆盖已有缓存项，所以外部
`-DDUILIB_SKIA_LIB_SUBPATH=...` 依旧优先。于是工程的 `CMakeLists.txt` 只剩两行：

```cmake
include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_common.cmake")
include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_bin.cmake")
```

坑本身没有消失（凡 `option()` 声明过的变量，事后判断「未定义」都恒为假），只是不再需要每个工程各自规避。

---

## 七、日常开发流程

| 你想做的事 | 操作 |
|------------|------|
| 新建窗口 | 复制模板四件套 → 替换标识符 → 补主线程与入口 |
| 加控件 | XML 里写 `<Button>` / `<Label>`，`class` 属性放最前 |
| 绑事件 | C++ 里 `FindControl` + `AttachClick`，回调里用 `GetSender()` |
| 改主题 | 编辑 `global.xml` 的 `<ThemeColor>` / `<Font>` / `<Class>` |
| 打包发布 | 把 `bin/resources/` 打成 ZIP 或嵌入 EXE |
| 验证语法 | `cl.exe /Zs` 只编译不链接 |
| 校验文档 | `python3 verify_docs.py --repo . --extra <你的目录>` |

### 权威源对照表——写不确定的名字前先查

| 要确认 | 权威源 |
|--------|--------|
| XML 节点名 | `duilib/duilib_defs.h` 的 `DUI_CTR_*` 宏 |
| 控件属性名 | 该控件 `.h/.cpp` 里 `strName == _T("...")` 分支 |
| 事件枚举名 | `duilib/duilib_defs.h` 的 `enum EventType` |
| XML 内联事件 type 字符串 | `duilib/Core/EventArgs.cpp` 的 `InitEventStringMap` |
| 语义色真实取值 | `bin/resources/themes/color_light/global.xml` 的 `<ThemeColor>` |
| 字体 ID / Class 样式名 | `bin/resources/themes/default/global.xml` |
| C++ 类声明 | `duilib/` 下对应头文件 |

---

## 八、这套方案为什么有效

项目历史上出现过一批文档与源码不一致——错误的事件枚举名、不存在的字体 ID、写死的错误色值。
靠人工审计成本极高。Skill 方案从三个层面解决：

1. **模板优于记忆**：AI 不凭记忆写代码，而是从已核对的模板复制再改；
2. **自动校验**：`verify_docs.py` 把文档里的 `DUI_CTR_*`、`kEvent*`、类名、字体 ID、颜色名
   逐一对照源码，跑一次就知道有没有漂移；
3. **语法预检**：`/Zs` 完成语义分析与模板实例化，不需要链接 Skia 就能确认 API 用法对不对。

三者形成闭环：**AI 生成 → 文档校验 → 语法检查**，错误在生成阶段就被拦下，而不是等全量构建。

---

## 小结

- **nim_duilib** 是 XML 描述皮肤 + C++ 写逻辑的跨平台桌面 UI 框架；
- **TRAE Skill** 让 AI 理解框架的 API 约定与命名规则，对话即产出代码；
- **六条必守约束**是框架的暗坑，违反不报错、只静默出问题，Skill 已内置；
- **模板 + 校验 + 语法预检**三重保障，把「文档与代码不一致」消灭在生成阶段。

Skill 文件随仓库走，团队成员拉取即生效——AI 辅助开发的门槛，本来可以这么低。

以上代码与 Skill 文件可在仓库的 `.trae/skills/nim-duilib/`、`.workbuddy/skills/nim-duilib/`
与 `docs/` 下找到；`examples/panel/` 是一个带完整标题栏与多语言的参照工程。

---

*本文档的权威版本以仓库文档为准：`README.md`、`docs/Summary.md` 与仓库内 Skill 文件持续更新，
若本文与仓库不一致，请以仓库为准。*

## 资源链接

- nim_duilib 代码库：https://github.com/rhett-lee/nim_duilib
- 文档索引：`docs/Summary.md`

nim_duilib 是基于 C++ 开发的跨平台界面库，源于经典 duilib 并做了深度优化与功能扩展，
支持 Windows / Linux / macOS / FreeBSD，Linux 侧覆盖 OpenEuler、OpenKylin、UbuntuKylin、
统信 UOS、中科方德、Ubuntu、Fedora、Debian 等发行版，专注于简化桌面应用的高效开发。
其设计融合 DirectUI 理念，通过 XML 描述界面布局，实现视觉与逻辑分离。
