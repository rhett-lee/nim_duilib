# 从 duilib 到 nim_duilib：一个 Win32 UI 框架的现代化改造实录

> 面向读者的说明：本文是项目维护者的技术复盘，讲清楚一个 2010 年代的 Windows UI 库，如何在保留 XML 布局基因的前提下，换成 Skia 渲染、补齐跨平台与工程化。文中数字与命令均可在仓库中复现。
>
> 发布渠道建议：掘金 / 知乎 / V2EX / Reddit r/cpp。英文版见 `nim-duilib-modernization.en.md`。

## 一、2026 年了，为什么还在用 C++ 写桌面界面

先说结论：**不是所有桌面程序都适合 Web 技术栈**。

以下场景里，原生 C++ 界面仍然更划算：

- **交付一个双击即用的 exe**，不带动辄上百 MB 的运行时；
- **内网/离线环境**，不允许跑本地 HTTP 服务或升级浏览器内核；
- **重度交互的表格、树、编辑器**，需要精确控制每帧绘制与输入处理；
- **内存与启动时间敏感**，比如常驻托盘的工具类客户端。

这类需求在工业软件、运维工具、IM 客户端里非常普遍。而它们在 Windows 上的传统选择之一，就是 **duilib**：用 XML 描述界面，用 C++ 写逻辑，编译出来是一个体积很小的原生窗口程序。

## 二、duilib 的三个历史包袱

duilib 的设计很优雅：窗口、布局、控件、皮肤资源全部用 XML 描述，业务代码只处理事件与数据。但它停留在 GDI/GDI+ 时代，留下了三个包袱：

1. **渲染能力受限**：圆角、阴影、渐变、透明度、动画都要靠贴图与手工绘制拼接；高 DPI 下缩放容易发虚。
2. **只服务 Windows**：窗口消息、拖拽、托盘、输入法全部绑定 Win32，一套界面代码无法复用到 Linux/macOS。
3. **构建与交付原始**：年代久远的 VS 工程 + 手工拷贝 DLL，没有统一的依赖管理与 SDK 交付方式。

NIM_Duilib_Framework 曾经做过一轮增强（新增控件、样式体系、CEF 集成），但上述三点依旧存在。

nim_duilib 的目标就是把这三点逐个拆掉，同时**不破坏 XML 布局这一核心约定**——因为对存量项目来说，XML 与资源文件就是最大的迁移成本。

## 三、改造一：渲染层换成 Skia

渲染是整个改造的地基。做法是把所有控件的绘制从 GDI 搬到 **Skia 的离屏画布**：

- 控件树先画到 Skia 的 surface 上，再统一提交到窗口，天然支持**双缓冲**，不再闪烁；
- 抗锯齿、圆角、阴影、渐变、图层混合、透明度都变成基础能力，皮肤资源不再需要为每种效果切图；
- 文字渲染走 Skia 的字体后端，配合 DPI 缩放，**多屏不同缩放比例**下也不会发虚。

代价是需要编译 Skia（首次构建建议预留 10 GB 磁盘与 8 GB 内存，之后走增量），这也是 `build.py` 把依赖缓存放在仓库同级目录的原因。

## 四、改造二：抽出平台层，Windows 之外用 SDL3

跨平台的关键不是"重写一遍界面"，而是**把平台相关的东西收进薄薄一层**：

| 能力 | Windows | Linux / macOS / FreeBSD |
| :--- | :--- | :--- |
| 窗口与消息循环 | Win32 | SDL3 |
| 拖拽、托盘、系统通知 | 原生 API | 平台适配实现 |
| 渲染 | Skia | Skia |
| 界面结构与样式 | XML | XML（同一份） |

于是同一套 XML 与 C++ 逻辑可以构建到四个平台：Windows 7/10/11（x86/x64/arm64）、Linux x64、macOS x64/arm64、FreeBSD x64。Windows 7 通过 CEF 109 分支保持可用。

这里有一个容易被忽略的收益：**平台层变薄之后，新增平台不再是"再写一个 UI 框架"**，而是补一个后端。

## 五、改造三：构建与交付工程化

老项目的通病是"能编译但没人敢改构建"。nim_duilib 把构建收敛成一条命令：

```bash
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor   # 只做环境自检，不改仓库
python3 build/build.py          # 构建库 + 示例
```

四个平台共用同一个入口：Windows 上它调用 CMake + VS，Unix 上调用 CMake + Ninja，依赖（Skia、SDL3、CEF、WebView2）由脚本按需下载与缓存。`doctor` 的输出会逐项告诉你编译器、CMake、Ninja、依赖根目录是否就绪，把"环境问题"从"代码问题"里剥离开。

交付侧做了两件事：

1. **SDK 包**：头文件、静态库、CMake 包配置（`find_package(nim_duilib)`）与 MSVC 的 `props/targets` 一起打包，下游工程不必再关心库路径；
2. **体验包**：23 个示例程序打包成免编译压缩包，解压即可运行，用于快速评估。

最新一版把两个 Windows 包从 zip 换成 7z 固实压缩：SDK 从 38.9 MB 降到 16.4 MB，含示例的体验包从 139.4 MB 降到 33.1 MB。

## 六、改造四：补齐现代桌面能力

框架能否落地，往往取决于这些"不性感但必须有"的能力：

- **高 DPI 感知**：按显示器缩放比例渲染，窗口跨屏拖动时自动适配；
- **多语言与动态换肤**：语言、字体、配色都来自 `bin/resources` 下的 XML 皮肤资源，替换资源即可换一套视觉；
- **网页控件**：Windows 提供 WebView2 与 CEF 两条路径，CEF 同时维护 156 与 109 两个版本（后者用于 Windows 7）；
- **控件规模**：在原有基础上新增 50+ 控件与容器（虚拟列表、富文本、树、标签页、消息气泡等），并配 23 个示例；
- **AI 辅助**：仓库内置 Claude / WorkBuddy / TRAE 三套同源技能，让 AI 直接产出窗口、XML 布局与事件代码。

## 七、迁移建议：从 duilib / NIM 过来的项目怎么走

存量项目最关心"要改多少代码"。实际路径是：

1. **XML 与资源**：大部分可直接复用，Skin 目录结构保持不变；
2. **控件 API**：类名与接口有意与上游保持接近，差异集中在渲染与平台相关部分，仓库提供 `docs/Differences.md` 逐项说明；
3. **编译环境**：必须 VS2017/VS2019 的项目走 `develop-cpp17` 分支（C++17）；
4. **需要 Windows 7**：使用 CEF 109 的构建路径；
5. **渐进替换**：先替换基础窗口与常用控件，跑通后再处理自定义绘制较多的模块。

## 八、能力边界（这些事它不做）

客观地说清楚边界，比堆功能更有用：

- 它是**界面层**：网络、数据库、业务逻辑仍由你的代码或第三方库负责；
- **不提供可视化拖拽设计器**：界面靠 XML 手写 + 热加载调试；
- 首次构建需要编译 Skia，**对磁盘与内存有要求**；只想快速看效果的话，用体验包；
- 不适合想完全避开 C++ 工具链的团队——那种场景 Electron / Web 技术栈更合适。

## 九、五分钟上手

```xml
<!-- 一个带标题栏与按钮的窗口（节选） -->
<Window caption="0,0,0,32" size="800,600" bkcolor="#FFFFFFFF">
  <VBox>
    <HBox height="32">
      <Label text="Hello nim_duilib" />
    </HBox>
    <Button name="btn_hello" text="点我" width="120" height="32" />
  </VBox>
</Window>
```

```cpp
Button* btn = static_cast<Button*>(FindControl("btn_hello"));
btn->AttachClick([this](const EventArgs&) {
    ShowMsgBox(m_pWindow, _T("来自 nim_duilib 的问候"));
    return true;
});
```

不想编译也可以直接下载 Windows 体验包，解压运行 `bin\basic.exe` 看一眼效果。

## 十、结语

这类"老框架现代化"的工作，价值不在于造新轮子，而在于**让已有资产继续可用**：如果团队手里有一批 duilib 时代的 XML 与控件代码，换成 Skia、补上跨平台与工程化，往往比推倒重写便宜得多。

项目是 MIT 许可，代码、文档、示例都在仓库里；如果你也在维护类似的存量 UI 代码，欢迎在 Discussions 里聊聊你遇到的坑。

- 仓库：https://github.com/rhett-lee/nim_duilib
- 官网（中英）：https://rhett-lee.github.io/
- 下载：https://github.com/rhett-lee/nim_duilib/releases
- 文档索引：https://github.com/rhett-lee/nim_duilib/blob/main/docs/Summary.md

## 附：发布时的编辑提示

- 首图建议用官网首屏截图（`controls.webp`），第二张用主题切换图；
- 标签建议：C++、Skia、桌面开发、UI 框架、跨平台；
- 发布后把文章链接补到仓库 README 的"社区与贡献"区块，形成回链。
