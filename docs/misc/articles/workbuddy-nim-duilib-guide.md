# 用 WorkBuddy 开发 nim_duilib 应用：把踩过的坑固化成 AI 的肌肉记忆

> 一个 C++ 桌面 UI 框架，上百个 XML 控件节点、近百种事件、几十个字体 ID、数百个语义色名。
> 靠人脑记住它们不现实，靠通用大模型现编则会写出**能编译、但界面全废**的代码。
> 本文记录我们如何把项目知识做成 WorkBuddy 的 Skill，让 AI 第一次接手就产出可直接编译的窗口代码。

---

## 一、先说结论

我们做的不是「用 AI 写代码」，而是**在用 AI 写代码之前，先把项目的领域知识喂给它**：

1. 写一份项目入口文档（本文对应 `WORKBUDDY.md`），说清环境、目录、构建方式、硬约束；
2. 把框架知识拆成一个 Skill（入口 + 若干按需加载的专题参考 + 一套可复制的模板四件套）；
3. 配一个**文档漂移自检脚本**，让 AI 每次改完文档都能自己验证有没有写错名字。

结果：让 AI 从零写一个「带标题栏和一个计数按钮」的窗口，四个 C++ 源文件一次通过编译，
XML 里引用的控件、类名、语义色、字体 ID 全部命中源码，没有一处需要人工返工。

---

## 二、nim_duilib 是什么，难在哪

[nim_duilib](https://github.com/rhett-lee/nim_duilib) 是基于 Skia 的跨平台 C++ UI 框架，
支持 Windows 7/10/11、Linux、macOS、FreeBSD，采用 **XML 描述界面 + C++ 写逻辑**的模式：

```xml
<Button class="btn_global_icon_primary" name="btn_ok" text="确定" width="80" height="32"/>
```

```cpp
ui::Button* btn = dynamic_cast<ui::Button*>(FindControl(_T("btn_ok")));
btn->AttachClick([this](const ui::EventArgs& args) { /* ... */ return true; });
```

它好用，但有三道门槛：

**门槛一：编译链重。** Skia 的源码在仓库外（与 nim_duilib 同级目录），一次完整编译要数小时，
还要配 LLVM/Clang。日常开发不可能反复全量构建。

**门槛二：API 面太广。** XML 节点名、事件名、字体 ID、语义色名、C++ 类与函数模板加起来几千个符号。
靠记忆写，出错是常态。

**门槛三：错误大多是「静默失效」。** 这类框架最难的不是编译报错，而是：
`class` 属性写错位置 → 控件没样式；颜色写死色值 → 深色主题下界面全黑；
标题栏按钮用旧名 → 最小化/关闭点了没反应。**代码能编译，界面是废的。**

第三点正是通用大模型最容易翻车的地方——它没有项目知识，只能按「看起来合理」的方式写。

---

## 三、环境准备：第一次拉源码要做的事

仓库里**没有**编译好的依赖库，直接开工程会找不到库。第一次（以及升级依赖、切换架构时）执行即可。

```bash
cd <仓库根>

# 第 1 步：环境自检（只检查，不改仓库）
python3 build/build.py doctor

# 第 2 步：准备依赖 + 编译第三方库、duilib 与示例（默认 Release）
python3 build/build.py
```

- 依赖按 `cmake/third_party_versions.json` 获取（Skia 的提交号、CEF 的版本、SDL3 的分支都在这里），
  缓存在仓库同级目录，`--deps-root` 可改位置；
- 前置条件是 `git`、Python 3、CMake、Ninja 与对应编译器（Windows 需 VS 2022+，Skia 使用 VS 自带 clang）；
- 产物在 `lib/` 与 `bin/`，构建树在 `out/<arch>/<Config>/`，可随时 `build.py clean` 清理；
- 需要 Debug 加 `--config Debug`；运行库默认 `/MT`，`--md` 切到 `/MD`，**选定后中途不要混用**；
- 只想确认库能编过：`python3 build/build.py build --no-examples --target duilib`；
- 需要 Windows 7 兼容：`python3 build/build.py --cef-version 109`（CEF 默认版本见版本清单）。

环境要求与实测矩阵见 `README.md`，完整参数见 `build/docs/build-reference.md`。

---

## 四、给 AI 装上项目记忆：入口文档 + Skill

### 4.1 入口文档 `WORKBUDDY.md`

放在仓库根目录，与 `CLAUDE.md`、`TRAE.md` 平级。它不是教程，而是**给 AI 看的项目说明书**：
预编译步骤、Skill 位置、开发流程、必守约束、验证手段、路径约定、权威源对照表。

其中最有价值的一张表是「写不确定的名字前，先查这里」：

| 要确认的东西 | 权威源 |
| --- | --- |
| XML 节点名 | `duilib/duilib_defs.h` 的 `DUI_CTR_*` |
| 控件支持的属性名 | 该控件 `.h/.cpp` 里的 `strName == _T("...")` 分支 |
| 事件枚举名 | `duilib/duilib_defs.h` 的 `enum EventType` |
| XML 内联事件的 type 字符串 | `duilib/Core/EventArgs.cpp` 的 `InitEventStringMap` |
| 主题色真实取值 | `bin/resources/themes/color_light/global.xml` |
| 字体 ID / Class 样式名 | `bin/resources/themes/default/global.xml` |

### 4.2 Skill：一份入口 + 若干专题 + 一套模板

```
.workbuddy/skills/nim-duilib/
├── SKILL.md                  # 入口：路由表 + 必守约束 + 权威源对照表
├── references/               # 按需加载，不要一次全读
│   ├── create-window.md      #   新建窗口（四件套 + 主线程）
│   ├── xml-layout.md         #   布局、容器选择、尺寸写法
│   ├── add-control.md        #   控件属性、动态增删数据
│   ├── event-handler.md      #   事件绑定（XML 内联 / C++ Attach）
│   ├── theme.md              #   主题、语义色、字体、Class
│   ├── resource-pack.md      #   打包：目录 / ZIP / 嵌入 EXE
│   ├── api-reference.md      #   速查表（只在查表时才读）
│   └── pitfalls.md           #   已知坑及是否已修复
├── assets/templates/         # CMakeLists.txt + MyForm.h/.cpp + my_form.xml
└── scripts/verify_docs.py    # 文档与源码漂移校验
```

设计上有两个关键点：

- **单 Skill + 分层参考**，而不是按功能拆成 6 个 Skill。AI 靠语义匹配触发 Skill，
  多个描述相近的 Skill 会互相抢触发；分成入口 + `references/` 后，平时只占极少上下文，
  用到哪份读哪份（这就是 Skill 的按需加载机制）。
- **模板必须存在**。让 AI「照文档写」和「复制已验证的骨架再改」，后者可靠得多。
  模板里的 CMakeLists、窗口类、XML 都是已核对过、能跑通的状态。

同一个 Skill 放两份：项目级 `.workbuddy/skills/nim-duilib/`（随仓库走）与用户级
`~/.workbuddy/skills/nim-duilib/`（跨项目可用），改动后互相同步。

---

## 五、实战：一句话需求到一个能编译的窗口

需求：「写一个窗口，带标题栏、一个 Label 和一个按钮，点按钮显示点击次数。」

AI 的动作序列：加载 `SKILL.md` → 读 `create-window.md` → 复制 `assets/templates/` 四件套 →
替换类名与皮肤名 → 补主线程与入口 → 编译自检。

**完整工程结构**（`examples/<你的工程名>/`）：

```
examples/<你的工程名>/
├── CMakeLists.txt        # 工程定义（四件套之一）
├── HelloForm.h / .cpp    # 窗口类：查控件 + 绑事件 + 点击计数
├── MainThread.h / .cpp   # 主线程：初始化资源 + 创建窗口
├── TestApplication.h/.cpp# 应用入口：启动消息循环
└── main_windows.cpp      # Windows 平台 wWinMain 入口
bin/resources/themes/default/<皮肤目录名>/
└── <布局文件名>.xml      # 界面布局，与代码通过控件 name 关联
```

下面逐个列出。所有 `.cpp` 都经过 `cl.exe /Zs` 语法检查，XML 里引用的控件、`class`、
语义色名、字体 ID 也都通过了漂移校验，可以直接拷进仓库编译运行。

**① 工程定义 `CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 3.18)

set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)

# 工程名需与 examples/ 下的目录名一致
project(<project_name> CXX)

get_filename_component(DUILIB_SRC_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../" ABSOLUTE)
get_filename_component(DUILIB_PROJECT_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/" ABSOLUTE)

# Windows 资源文件名（*.rc），非 Windows 平台忽略
set(DUILIB_WINRES_FILE_NAME "${PROJECT_NAME}.rc")

# 可选开关必须写在 include(duilib_common.cmake) 之前，写在之后不生效
# set(DUILIB_ENABLE_SDL ON)
# set(DUILIB_ENABLE_CEF ON)
# set(DUILIB_WEBVIEW2_EXE ON)

include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_common.cmake")
include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_bin.cmake")
```

**② 窗口类 `HelloForm.h`**

```cpp
#ifndef EXAMPLES_HELLO_FORM_H_
#define EXAMPLES_HELLO_FORM_H_

#include "duilib/duilib.h"

// 基类 ui::WindowImplBase 的声明在 duilib/Utils/WinImplBase.h（文件名不带 Window 前缀）
class HelloForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;
public:
    HelloForm();
    virtual ~HelloForm() override;

    // 返回皮肤目录名：bin/resources/themes/default/<此处返回值>/
    virtual DString GetSkinFolder() override;
    // 返回布局文件名：bin/resources/themes/default/<skin_folder>/<此处返回值>
    virtual DString GetSkinFile() override;

    // 窗口控件就绪后调用，在这里查找控件并绑定事件
    virtual void OnInitWindow() override;

private:
    int32_t m_clickCount = 0;   // 按钮点击次数
};

#endif // EXAMPLES_HELLO_FORM_H_
```

**③ 窗口类实现 `HelloForm.cpp`**

```cpp
#include "HelloForm.h"

HelloForm::HelloForm()
{
}

HelloForm::~HelloForm()
{
}

DString HelloForm::GetSkinFolder()
{
    return _T("hello_button");
}

DString HelloForm::GetSkinFile()
{
    return _T("hello_button.xml");
}

void HelloForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    // 查找控件务必 dynamic_cast 并判空：引用不存在的 name 不会报错，只会拿到 nullptr
    ui::Label* label = dynamic_cast<ui::Label*>(FindControl(_T("label_tip")));

    if (auto* btn = dynamic_cast<ui::Button*>(FindControl(_T("btn_click")))) {
        // 也可在 XML 里写 <Event type="click" ...> 内联绑定
        btn->AttachClick([this, label](const ui::EventArgs& args) {
            // 取发送者控件用 GetSender()，不是 pSender（后者是 private）
            if (args.GetSender() == nullptr) {
                return true;
            }
            ++m_clickCount;
            if (label != nullptr) {
                // 数字转文本用 StringUtil::Printf，避免手写 DString 拼接出错
                label->SetText(ui::StringUtil::Printf(_T("你已点击 %d 次"), m_clickCount));
            }
            return true;   // 返回 true 表示事件已处理
        });
    }
}
```

**④ 界面布局 `hello_button.xml`**

放在 `bin/resources/themes/default/hello_button/hello_button.xml`：

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window size="480,320" min_size="240,100"
        caption="0,0,0,36" use_system_caption="false"
        snap_layout_menu="true" sys_menu="true" sys_menu_rect="0,0,36,36"
        shadow_type="default" size_box="4,4,4,4"
        icon="public/caption/logo.ico">
    <VBox bkcolor="bg_window_main">
        <!-- 标题栏：引用公共类 window_title_bar（类内已含固定 name、宽高、背景色与非激活外观） -->
        <HBox class="window_title_bar">
            <Control width="18" height="18" bkimage="public/caption/logo.svg" valign="center" margin="8"/>
            <Label text="Hello nim_duilib" valign="center" margin="8" mouse_enabled="false"/>
            <Control />
            <Button class="btn_window_min" margin="0,2,0,2"/>
            <!-- 最大化/还原成对出现：restore 默认隐藏，框架在最大化时自动切换显隐 -->
            <Box height="${SIZE_WND_BTN_HEIGHT}" width="${SIZE_WND_BTN_WIDTH}" margin="0,2,0,2">
                <Button class="btn_window_max" margin="0"/>
                <Button class="btn_window_restore" visible="false" margin="0"/>
            </Box>
            <Button class="btn_window_close" margin="0"/>
        </HBox>

        <!-- 内容区域 -->
        <Box padding="16,16,16,16">
            <VBox halign="center" valign="center">
                <Label name="label_tip" text="点一下下面的按钮" font="system_regular_14"
                       normal_text_color="text_default" text_align="hcenter"/>
                <HBox height="auto" halign="center" margin="0,20,0,0">
                    <Button class="btn_global_icon_primary" name="btn_click"
                            text="点我" width="80" height="32"/>
                </HBox>
            </VBox>
        </Box>
    </VBox>
</Window>
```

> `<VBox bkcolor="bg_window_main">` 与标题栏用的都是**语义色名**，不是写死色值——
> 浅色/深色主题会自动切换。真实取值在 `color_light/`、`color_dark/` 两套 `global.xml` 里。

**⑤ 主线程 `MainThread.h` / `MainThread.cpp`**

```cpp
// MainThread.h
class MainThread : public ui::FrameworkThread
{
public:
    MainThread();
    virtual ~MainThread() override;
private:
    virtual bool OnInit() override;      // 返回 bool，不是 void
    virtual void OnCleanup() override;
};
```

```cpp
// MainThread.cpp
#include "MainThread.h"
#include "HelloForm.h"

MainThread::MainThread() : FrameworkThread(_T("MainThread"), ui::kThreadUI) {}

bool MainThread::OnInit()
{
    // 资源根目录按平台自动定位（macOS Bundle 自动落到 Contents/Resources/duilib/resources/）
    ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
    ui::GlobalManager::Instance().Startup(ui::LocalFilesResParam(resourcePath));

    // 窗口由框架负责析构，用 new 创建即可，不要手动 delete
    HelloForm* window = new HelloForm();
    window->CreateWnd(nullptr, ui::WindowCreateParam(_T("hello_button"), true));
    window->PostQuitMsgWhenClosed(true);
    window->ShowWindow(ui::kSW_SHOW_NORMAL);
    return true;
}
```

整个过程不需要人去翻 `docs/Control.md` 查属性名，也不需要回忆按钮该叫什么——窗口类、XML、
主线程、入口、CMake 都已由 Skill 提供并验证过，AI 直接取用。

---

## 六、验证三板斧：不做全量构建也能放心

Skia 在仓库外、全量构建耗时长，所以日常用这三层验证，成本都在秒级到分钟级。

**第一层：文档漂移自检。** 改完文档或生成新代码后跑一遍，脚本会把文档里出现的
`DUI_CTR_*`、`kEvent*`、类名、字体 ID、语义色名逐一对照源码：

```bash
python3 .workbuddy/skills/nim-duilib/scripts/verify_docs.py --repo <仓库根>
python3 .workbuddy/skills/nim-duilib/scripts/verify_docs.py --repo <仓库根> --extra <自己生成的文档或目录>
```

它第一次运行就抓出了源文档里的真实错误：一个色名在三份 `global.xml` 里都不存在。
误报的合法名字登记在 `scripts/verify_allowlist.txt` 里，避免豁免范围过大让检查失去敏感度。

**第二层：CMake 配置。** 只配置不构建，就能验证 `CMakeLists.txt` 是否写对，几秒钟出结果。

**第三层：MSVC 语法检查模式 `/Zs`。** 不生成 obj、不链接，但会完成语义分析与模板实例化——
`UiBind`、`AttachClick`、`GetSender()` 的用法错误在这一步就会暴露：

```bash
export MSYS_NO_PATHCONV=1     # Git Bash 必加，否则 /I 被当成源文件（D9024）
"<MSVC>/bin/Hostx64/x64/cl.exe" -nologo -std:c++20 -utf-8 -EHsc -Zs -W3 \
    -DWIN32 -D_WINDOWS -DUNICODE -D_UNICODE \
    -I<仓库根> -I. -I"<MSVC>/include" \
    -I"<Windows SDK>/um" -I"<Windows SDK>/shared" \
    -I"<Windows SDK>/ucrt" -I"<Windows SDK>/winrt" \
    HelloForm.cpp
```

`-utf-8` 不能省（源码有中文注释时否则报 C4819）。退出码 0 即通过。

> 顺带说一个 CMake 的时序坑：`option()` 声明过的变量永远「已定义」，之后再判断「未定义」恒为假。
> `DUILIB_SKIA_LIB_SUBPATH` 就踩过它——旧模板要求工程把它写在 `include(duilib_common.cmake)` 之前。
> 现已下沉到 `duilib_common.cmake` 内部计算，并改用 `set(... CACHE ...)` 声明（外部 `-D` 仍优先），
> 工程 `CMakeLists.txt` 不必再设置该变量。

---

## 七、六条「不报错但静默失效」的硬约束

这六条写进了 `SKILL.md` 最显眼的位置，因为违反后编译器一声不吭：

1. **`class` 属性必须写在所有属性最前面**。写在后面，整个 class 的样式被忽略。
2. **标题栏与按钮直接引用公共 Class**：容器 `class="window_title_bar"`，按钮 `btn_window_min`、
   `btn_window_max`、`btn_window_restore`、`btn_window_close`（Class 内已含固定 name）。
   旧名（`window_caption_bar`、`minbtn`、`closebtn`…）只是兼容 fallback，新代码不要用。
3. **颜色一律写语义色名**，不要写死色值。真实取值在 `bin/resources/themes/color_light/global.xml`
   与 `color_dark/global.xml` 的 `<ThemeColor>` 里；`themes/default/global.xml` 只剩旧名→新名的
   `<Alias>` 映射。**打包发布时必须带上 `color_light/` 与 `color_dark/` 两个目录，否则整屏没有颜色。**
4. **取事件发送者用 `args.GetSender()`**，不是 `args.pSender`（后者是 private，编译不过）；
   返回 `nullptr` 表示控件已销毁，应提前返回。
5. **`FrameworkThread::OnInit()` 返回 `bool`**，不是 `void`，末尾要 `return true;`。
6. **资源初始化用 `ui::GlobalManager::GetResourceRootPath()`**，不要手工拼 `+ "\\resources\\"`——
   硬编码反斜杠在 Linux/macOS 上路径就是错的。

---

## 八、把这套方法搬到你自己的项目

nim_duilib 只是例子。这套做法对任何「API 面广、错误静默、文档会过期」的框架都适用：

1. **先写入口文档，再谈让 AI 写代码。** 内容聚焦：怎么构建、目录在哪、哪些事绝对不能做、
   不确定的东西去哪查。不要写成长篇教程——AI 只会读它需要的部分。
2. **按任务切分参考资料，不要塞进一个文件。** 入口保持精简，用一张路由表指向专题文档，
   让 AI 按需加载。
3. **提供可复制的模板。** 模板比文档可靠，因为它是被验证过的状态。
4. **一定要有自动校验。** 人写的文档会漂，AI 写的文档也会漂。一个能对照源码检查名字的脚本，
   价值远大于十条注意事项。我们正是在做校验时发现：原有文档与代码之间存在一批不一致——
   写错基类、事件枚举用了不存在的名字、字体 ID 引用了早已删除的系列。这些问题靠肉眼审不出来。
5. **AI 也是使用者，也是维护者。** 让它改完文档后自己跑一遍校验，把「防漂移」变成流程的一部分。

---

## 九、结语

大模型不缺通用编程能力，缺的是**你这个项目的具体事实**：按钮该叫什么名字、颜色该引用哪个变量、
哪个返回值其实是 `bool`。把这些事实结构化地放进 Skill，再配上一套自动校验，
AI 就从「会写 C++ 的陌生人」变成「懂这个框架的同事」。

本文涉及的三份产物都在仓库里可以直接看到：根目录的 `WORKBUDDY.md`（使用指南）、
`.workbuddy/skills/nim-duilib/`（Skill 本体）、`scripts/verify_docs.py`（漂移校验脚本）。
同一套内容另有 TRAE 版本（`.trae/skills/nim-duilib/`），两者同源。

如果你也在维护一个有历史包袱的 C++ 项目，不妨从「写一份入口文档 + 建一个校验脚本」开始，
成本比想象中低，收益比想象中大。

---

*本文档的权威版本以仓库文档为准：`README.md`、`WORKBUDDY.md`、`docs/Summary.md` 与仓库内 Skill
文件持续更新，若本文与仓库不一致，请以仓库为准。*

## 十、资源链接

- nim_duilib 代码库：https://github.com/rhett-lee/nim_duilib

nim_duilib 是基于 C++ 开发的跨平台界面库，源于经典 duilib 并做了深度优化与功能扩展，
支持 Windows / Linux / macOS / FreeBSD，Linux 侧覆盖 OpenEuler、OpenKylin、UbuntuKylin、
统信 UOS、中科方德、Ubuntu、Fedora、Debian 等发行版，专注于简化桌面应用的高效开发。
其设计融合 DirectUI 理念，通过 XML 描述界面布局，实现视觉与逻辑分离。
