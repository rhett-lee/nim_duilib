简体中文 | [English](README.en.md)

# nim_duilib 文档导航

这是 `docs/` 的入口页，帮助你按顺序上手并找到需要的参考文档。

> 说明：`docs/misc/` 目录保存的是项目内部的设计稿、代码审查、性能分析与路线图等开发者资料，普通使用者不需要阅读；本文与下面的“文档地图”只列出面向使用者的文档。

## 第一次使用：按顺序读这 5 篇

1. **准备环境并跑通示例**：从源码编译才需要准备编译环境，各平台（Windows / macOS / Linux 各发行版 / FreeBSD）的安装命令与要求只在源码仓库的 [环境准备](../build/docs/environment.md) 维护（SDK 包内不含该文档）；装完后运行 `python3 build/build.py doctor` 确认没有 `[ERROR]`。随后按 [快速上手（Windows + Visual Studio）](Getting-Started.md) 或 [快速上手（CMake）](Getting-Started-CMake.md) 编译并运行示例。
   只用 SDK 包开发自己的应用时不需要编译环境，只需支持 C++20 的编译器；使用 CMake 接入时需 CMake 3.25+（Windows MSVC 也可直接用 `.vcxproj` 接入），Linux 上仍需 X11、Freetype、Fontconfig 开发包。只想先看运行效果，可以在 GitHub Releases 下载体验包，不必先编译。
2. **做自己的应用**：[第一个应用：从窗口到可分发程序](FirstApp.md) —— 在空窗口基础上完成输入框、按钮、事件、列表、多语言与打包分发，并对照说明“源码树链接”与“SDK 包接入”两种工程写法。
3. **按需查手册**：[窗口](Window.md)、[容器与布局](Box.md)、[控件](Control.md)、[事件](Events.md)、[全局样式](Global.md)。
4. **对照示例改界面**：[示例程序说明](Examples.md)，按“你想做什么”挑一个最接近的示例。
5. **分发给别人**：[SDK 使用说明](Release-Deployment.md)（运行期要带哪些文件、安装、升级与常见问题）。

## 按任务查找

| 我想…… | 读这些 |
| :--- | :--- |
| 搭环境、编译库与示例 | [环境准备](../build/docs/environment.md)（先 `python3 build/build.py doctor`）、[快速上手（VS）](Getting-Started.md)、[快速上手（CMake）](Getting-Started-CMake.md)、[示例程序说明](Examples.md) |
| 创建自己的工程（源码树或 SDK 包） | [第一个应用](FirstApp.md)、[快速上手（VS）](Getting-Started.md)、[快速上手（CMake）](Getting-Started-CMake.md)、[SDK 使用说明](Release-Deployment.md)、[通过 vcpkg / Conan 使用](Package-Manager-Usage.md) |
| 写窗口与界面布局 | [窗口](Window.md)、[容器与布局](Box.md)、[自绘制标题栏规范](TitleBar.md)、[窗口阴影](WindowShadow.md) |
| 使用控件与处理事件 | [控件](Control.md)、[XML 节点名称](XmlNode.md)、[事件](Events.md)、[XML 事件](XmlEvents.md) |
| 改字体、颜色、图片与通用样式 | [全局样式](Global.md)、[主题](Theme.md)、[主题颜色配置规范](ThemeColor.md) |
| 做中英文多语言 | [多语言](MultiLang.md)、[全局样式](Global.md)、[控件](Control.md) 中各控件的多语言属性 |
| 消息框、Toast、系统通知 | [消息框](MessageBox.md)、[Toast](Toast.md)、[系统通知](SystemNotification.md) |
| 内嵌网页（CEF / WebView2） | [CEF 控件](CEF.md)、[示例程序说明](Examples.md)（WebView2 示例章节） |
| 菜单、浏览器地址栏、面板容器 | [菜单](Menu.md)、[浏览器地址栏](UrlBar.md)、[容器与布局](Box.md) |
| 检查 XML、编辑器补全 | [XML 编辑辅助工具](XmlTools.md)、[XML 节点名称](XmlNode.md)、[XML 事件](XmlEvents.md) |
| 从旧版 DuiLib / 上游 duilib 迁移 | [与旧版 DuiLib 的差异](Differences.md)、[SDK 使用说明](Release-Deployment.md) |
| 打包、发布与维护 SDK 包 | [发布与打包](Release.md)、[发布 checklist](Release-Checklist.md)、[发布操作指导](Release-Publishing.md) |

## 文档地图

**入门**

- [快速上手（Windows + Visual Studio）](Getting-Started.md)
- [快速上手（CMake，Windows/Linux/macOS/FreeBSD）](Getting-Started-CMake.md)
- [第一个应用：从窗口到可分发程序](FirstApp.md)
- [示例程序说明](Examples.md)
- [多语言（界面文本与语言切换）](MultiLang.md)

**界面基础**

- [窗口](Window.md) ｜ [自绘制标题栏规范](TitleBar.md) ｜ [窗口阴影](WindowShadow.md)
- [容器与布局](Box.md) ｜ [控件](Control.md) ｜ [菜单](Menu.md) ｜ [浏览器地址栏](UrlBar.md)
- [事件](Events.md) ｜ [XML 事件](XmlEvents.md) ｜ [XML 节点名称](XmlNode.md) ｜ [XML 编辑辅助工具](XmlTools.md)

**样式与主题**

- [全局样式（字体、颜色、图片等资源）](Global.md) ｜ [主题](Theme.md) ｜ [主题颜色配置规范](ThemeColor.md)

**内置组件**

- [模态消息框](MessageBox.md) ｜ [非模态通知](Toast.md) ｜ [系统原生通知](SystemNotification.md) ｜ [CEF 控件](CEF.md)

**接入、构建与发布**

- 从源码编译 nim_duilib（仅源码仓库维护，SDK 包不含）：[环境准备](../build/docs/environment.md) ｜ [编译参考手册](../build/docs/build-reference.md) ｜ [编译产物目录](../build/docs/artifact-layout.md)
- [SDK 使用说明（安装、升级、迁移与常见问题）](Release-Deployment.md)
- [通过 vcpkg / Conan 使用](Package-Manager-Usage.md)
- [发布与打包](Release.md) ｜ [发布 checklist](Release-Checklist.md) ｜ [发布操作指导（GitHub Release）](Release-Publishing.md)

**总览与差异**

- [文档汇总与主要类简表](Summary.md) ｜ [与旧版 DuiLib 的差异](Differences.md)

## 文档约定

- 中英文成对：`X.md` 为简体中文，`X.en.md` 为英文；每篇顶部都有语言切换链接，英文版顶部还带 `Last synced` 日期。
- 文档中的代码片段是精简版，完整可运行版本在 `examples/`；界面与语言资源在 `bin/resources/`。示例说明见 [示例程序说明](Examples.md)。
- 界面 XML 的静态检查工具在 [XML 编辑辅助工具](XmlTools.md)：`python docs/Tools/lint_xml.py`、`python docs/Tools/check_theme.py`。
- 文档与程序实际行为不一致时，以源码与随包 `MANIFEST.txt` 为准；欢迎通过 Issues 指出。
