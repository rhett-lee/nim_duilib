简体中文 | [English](Summary.en.md)

## 项目关联内容链接

* [文档导航（新用户从这里开始）](README.md)
* [全局样式：字体、颜色、图片等资源](Global.md)
* [环境准备（从源码编译，仅源码仓库维护）](../build/docs/environment.md)
* [快速上手（Windows + Visual Studio）](Getting-Started.md)
* [快速上手（CMake，Windows/Linux/macOS/FreeBSD）](Getting-Started-CMake.md)
* [第一个应用：从窗口到可分发程序](FirstApp.md)
* [示例程序说明](Examples.md)
* [多语言（界面文本与语言切换）](MultiLang.md)
* [窗口的样式](Window.md)
* [自绘制标题栏规范](TitleBar.md)
* [窗口阴影参考文档](WindowShadow.md)
* [容器的样式](Box.md)
* [控件的样式](Control.md)
* [菜单的样式](Menu.md)
* [浏览器地址栏（UrlBar）](UrlBar.md)
* [模态消息框（MessageBoxWnd）](MessageBox.md)
* [非模态通知框（ToastWnd）](Toast.md)
* [系统原生通知（SystemNotification）](SystemNotification.md)
* [控件的事件/消息](Events.md)
* [XML文件中各控件的节点名称](XmlNode.md)
* [XML文件中直接响应控件的事件](XmlEvents.md)
* [XML 界面编辑辅助工具（错误定位、静态检查、编辑器补全）](XmlTools.md)
* [主题参考文档](Theme.md)
* [主题颜色配置规范](ThemeColor.md)
* [CEF控件](CEF.md)
* [SDK 使用说明：安装、升级、迁移与常见问题](Release-Deployment.md)
* [通过 vcpkg / Conan 使用 nim_duilib](Package-Manager-Usage.md)
* [与旧版 DuiLib 的差异](Differences.md)
* [发布与打包](Release.md)
* [发布 checklist](Release-Checklist.md)
* [发布操作指导（GitHub Release）](Release-Publishing.md)

## 项目中主要类的简表
各个类的详细接口说明请参考关联头文件，有较详细的注释。    
* 基本数据类型

| 类名称 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| UiSize | [duilib/Core/UiSize.h](../duilib/Core/UiSize.h) | 32位Size类型的封装|
| UiSize64 | [duilib/Core/UiSize64.h](../duilib/Core/UiSize64.h) | 64位Size类型的封装|
| UiPoint | [duilib/Core/UiPoint.h](../duilib/Core/UiPoint.h) | 整型Point类型的封装|
| UiPointF | [duilib/Core/UiPointF.h](../duilib/Core/UiPointF.h) | 浮点型Point类型的封装|
| UiFixedInt | [duilib/Core/UiFixedInt.h](../duilib/Core/UiFixedInt.h) | 控件设置长度（或宽度）数值类型的封装|
| UiEstInt | [duilib/Core/UiEstInt.h](../duilib/Core/UiEstInt.h) | 控件估算长度（或宽度）数值类型的封装|
| UiFixedSize | [duilib/Core/UiTypes.h](../duilib/Core/UiTypes.h) | 设置的控件大小|
| UiEstSize | [duilib/Core/UiTypes.h](../duilib/Core/UiTypes.h) | 估算的控件大小（相比UiFixedSize，没有Auto类型）|
| UiEstResult | [duilib/Core/UiTypes.h](../duilib/Core/UiTypes.h) | 估算控件大小的结果|
| UiPadding | [duilib/Core/UiPadding.h](../duilib/Core/UiPadding.h) | 内边距类型的封装|
| UiMargin | [duilib/Core/UiMargin.h](../duilib/Core/UiMargin.h) | 外边距类型的封装|
| UiString | [duilib/Core/UiString.h](../duilib/Core/UiString.h) | 控件使用的字符串，用于替代std::wstring，以减少控件的内存占用，该类适合用于较低的内存空间来存储字符串，性能方面由于字符串复制偏多，性能偏弱|
| UiRect | [duilib/Core/UiRect.h](../duilib/Core/UiRect.h) | 32位Rect类型的封装|
| UiFont | [duilib/Core/UiFont.h](../duilib/Core/UiFont.h) | 字体类型的封装|
| UiColor | [duilib/Core/UiColor.h](../duilib/Core/UiColor.h) | 颜色类型的封装|
| UiColors | [duilib/Core/UiColors.h](../duilib/Core/UiColors.h) | 常见颜色值常量(ARGB格式)|

* 窗口相关

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| Window | [duilib/Core/Window.h](../duilib/Core/Window.h) | duilib核心窗口的封装|
| WindowBuilder | [duilib/Core/WindowBuilder.h](../duilib/Core/WindowBuilder.h) | 解析XML文件，并创建窗口、容器布局和控件等|
| Shadow | [duilib/Core/Shadow.h](../duilib/Core/Shadow.h) | 窗口阴影属性|
| WindowImplBase | [duilib/Utils/WinImplBase.h](../duilib/Utils/WinImplBase.h) | 提供给应用层的窗口基类，实现一个带有标题栏的窗体，带有最大化、最小化、还原按钮的支持，提供带有 WS_EX_LAYERED 属性窗口阴影|
| EventType | [duilib/duilib_defs.h](../duilib/duilib_defs.h) | 定义所有消息类型|
| EventArgs | [duilib/Core/EventArgs.h](../duilib/Core/EventArgs.h) | 窗口消息与控件事件通知的参数|
| WindowDropTarget | [duilib/Core/WindowDropTarget_Windows.h](../duilib/Core/WindowDropTarget_Windows.h) | 窗口中控件的拖放支持（Windows；SDL 构建为 [WindowDropTarget_SDL.h](../duilib/Core/WindowDropTarget_SDL.h)）|
| Windows版本兼容性 | [duilib/duilib_config.h](../duilib/duilib_config.h) | Windows版本兼容性定义，默认配置兼容Win7以上操作系统|

* 控件与容器的基类

| 类名称 | 基类名称 |关联头文件| 用途 |
| :--- | :--- |:--- | :--- |
| PlaceHolder | SupportWeakCallback | [duilib/Core/PlaceHolder.h](../duilib/Core/PlaceHolder.h) | 所有控件和容器的顶层基类，封装了控件的位置、大小、外观形状等基本数据|
| Control | PlaceHolder | [duilib/Core/Control.h](../duilib/Core/Control.h) | 一个基本的控件，也是所有控件和容器的基类，包含了控件的位置、大小、状态、颜色、图片资源、动画、绘制、光标、鼠标、键盘、焦点、快捷键操作等基本功能|
| Box | Control| [duilib/Core/Box.h](../duilib/Core/Box.h) | 所有容器的基类，封装了容器的位置、大小、外观形状、子控件管理（添加、删除、修改、绘制、操作、拖放、布局等）|

* 布局

| 类名称 | 基类名称 |关联头文件| 用途 |
| :--- | :--- |:--- | :--- |
| Layout | |[duilib/Layout/Layout.h](../duilib/Layout/Layout.h) | 浮动布局|
| HLayout |Layout |[duilib/Layout/HLayout.h](../duilib/Layout/HLayout.h) | 水平布局|
| VLayout |Layout |[duilib/Layout/VLayout.h](../duilib/Layout/VLayout.h) | 垂直布局|
| HFlowLayout |Layout |[duilib/Layout/HFlowLayout.h](../duilib/Layout/HFlowLayout.h) | 水平流式布局|
| VFlowLayout |Layout |[duilib/Layout/VFlowLayout.h](../duilib/Layout/VFlowLayout.h) | 垂直流式布局|
| HTileLayout |Layout| [duilib/Layout/HTileLayout.h](../duilib/Layout/HTileLayout.h) | 水平瓦片布局|
| VTileLayout |Layout| [duilib/Layout/VTileLayout.h](../duilib/Layout/VTileLayout.h) | 垂直瓦片布局|
| VirtualHLayout |HLayout| [duilib/Layout/VirtualHLayout.h](../duilib/Layout/VirtualHLayout.h) | 虚表水平布局|
| VirtualVLayout |VLayout| [duilib/Layout/VirtualVLayout.h](../duilib/Layout/VirtualVLayout.h) | 虚表垂直布局|
| VirtualHTileLayout |HTileLayout| [duilib/Layout/VirtualHTileLayout.h](../duilib/Layout/VirtualHTileLayout.h) | 虚表水平瓦片布局|
| VirtualVTileLayout |VTileLayout| [duilib/Layout/VirtualVTileLayout.h](../duilib/Layout/VirtualVTileLayout.h) | 虚表垂直瓦片布局|
| GridLayout |Layout |[duilib/Layout/GridLayout.h](../duilib/Layout/GridLayout.h) | 网格布局|

* 容器

| 类名称 | 基类名称 |布局类型|关联头文件| 名称/用途 |
| :--- | :--- |:--- |:--- | :--- |
| Box | Control|[Layout](../duilib/Layout/Layout.h)|[duilib/Core/Box.h](../duilib/Core/Box.h) | 自由布局容器，所有容器的基类，封装了容器的位置、大小、外观形状、子控件管理（添加、删除、修改、绘制、操作、拖放、布局等）|
| XmlBox | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Box/XmlBox.h](../duilib/Box/XmlBox.h) | 按 xml_file_path/res_path 属性加载 XML 内容作为子控件的容器 |
| VBox | Box|[VLayout](../duilib/Layout/VLayout.h)| [duilib/Box/VBox.h](../duilib/Box/VBox.h) | 垂直布局容器 |
| HBox | Box|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Box/HBox.h](../duilib/Box/HBox.h) | 水平布局容器 |
| VFlowBox | Box|[VFlowLayout](../duilib/Layout/VFlowLayout.h)| [duilib/Box/VBox.h](../duilib/Box/VBox.h) | 垂直流式布局容器 |
| HFlowBox | Box|[HFlowLayout](../duilib/Layout/HFlowLayout.h)|[duilib/Box/HBox.h](../duilib/Box/HBox.h) | 水平流式布局容器 |
| TabBox | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Box/TabBox.h](../duilib/Box/TabBox.h) | 多标签布局容器 |
| VTileBox | Box|[VTileLayout](../duilib/Layout/VTileLayout.h)|[duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | 垂直瓦片布局容器|
| HTileBox | Box|[HTileLayout](../duilib/Layout/HTileLayout.h)|[duilib/Box/TileBox.h](../duilib/Box/TileBox.h) | 水平瓦片布局容器|
| ScrollBox | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 自由布局可滚动容器，带有垂直或水平滚动条|
| VScrollBox | ScrollBox|[VLayout](../duilib/Layout/VLayout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 垂直布局可滚动容器，带有垂直或水平滚动条|
| HScrollBox | ScrollBox|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 水平布局可滚动容器，带有垂直或水平滚动条|
| VFlowScrollBox | ScrollBox|[VFlowLayout](../duilib/Layout/VFlowLayout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 垂直流式布局可滚动容器|
| HFlowScrollBox | ScrollBox|[HFlowLayout](../duilib/Layout/HFlowLayout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 水平流式布局可滚动容器|
| VTileScrollBox |ScrollBox|[VTileLayout](../duilib/Layout/VTileLayout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 垂直瓦片布局可滚动容器，带有垂直或水平滚动条|
| HTileScrollBox |ScrollBox|[HTileLayout](../duilib/Layout/HTileLayout.h)|[duilib/Box/ScrollBox.h](../duilib/Box/ScrollBox.h) | 水平瓦片布局可滚动容器，带有垂直或水平滚动条|
| ListBox | ScrollBox|[Layout](../duilib/Layout/Layout.h)|[duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 自由布局的列表容器|
| VListBox | ListBox|[VLayout](../duilib/Layout/VLayout.h)|[duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 垂直布局的列表容器|
| HListBox | ListBox|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 水平布局的列表容器|
| VTileListBox | ListBox|[VTileLayout](../duilib/Layout/VTileLayout.h)|[duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 垂直瓦片布局的列表容器|
| HTileListBox | ListBox|[HTileLayout](../duilib/Layout/HTileLayout.h)|[duilib/Box/ListBox.h](../duilib/Box/ListBox.h) | 水平布局的列表容器|
| VirtualListBox | ListBox|[Layout](../duilib/Layout/Layout.h)|[duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表实现的自由布局的列表容器|
| VirtualVListBox | VirtualListBox|[VirtualVLayout](../duilib/Layout/VirtualVLayout.h)|[duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表实现的垂直布局的列表容器|
| VirtualHListBox | VirtualListBox|[VirtualHLayout](../duilib/Layout/VirtualHLayout.h)|[duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表实现的水平布局的列表容器|
| VirtualVTileListBox | VirtualListBox|[VirtualVTileLayout](../duilib/Layout/VirtualVTileLayout.h)|[duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表实现的垂直瓦片布局的列表容器|
| VirtualHTileListBox | VirtualListBox|[VirtualHTileLayout](../duilib/Layout/VirtualHTileLayout.h)|[duilib/Box/VirtualListBox.h](../duilib/Box/VirtualListBox.h) | 虚表实现的水平布局的列表容器|
| MenuListBox | VListBox|[VLayout](../duilib/Layout/VLayout.h)|[duilib/Control/MenuListBox.h](../duilib/Control/MenuListBox.h) | 菜单列表容器，由 Menu 在运行时创建，用于承载菜单项 |
| GridBox | Box|[GridLayout](../duilib/Layout/GridLayout.h)|[duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 网格布局容器 |
| GridScrollBox | ScrollBox|[GridLayout](../duilib/Layout/GridLayout.h)|[duilib/Box/GridBox.h](../duilib/Box/GridBox.h) | 网格布局容器（支持滚动条） |
| Panel | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏的面板容器（PanelTemplate模板实例），支持标题栏样式、折叠/展开动画与手风琴分组 |
| PanelHBox | HBox|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏的水平布局面板容器 |
| PanelVBox | VBox|[VLayout](../duilib/Layout/VLayout.h)|[duilib/Box/Panel.h](../duilib/Box/Panel.h) | 带标题栏的垂直布局面板容器 |
| BoxMovable | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动移动位置的容器（`ControlMovableT<Box>`） |
| HBoxMovable | HBox|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动移动位置的容器（`ControlMovableT<HBox>`） |
| VBoxMovable | VBox|[VLayout](../duilib/Layout/VLayout.h)|[duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持拖动移动位置的容器（`ControlMovableT<VBox>`） |
| BoxResizable | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变大小的容器（`ControlResizableT<Box>`） |
| HBoxResizable | HBox|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变大小的容器（`ControlResizableT<HBox>`） |
| VBoxResizable | VBox|[VLayout](../duilib/Layout/VLayout.h)|[duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持拖动改变大小的容器（`ControlResizableT<VBox>`） |
| ChildWindow | Box|[Layout](../duilib/Layout/Layout.h)|[duilib/Control/ChildWindow.h](../duilib/Control/ChildWindow.h) | 子窗口容器，用于在控件树中嵌入其他窗口的内容 |
| NavigationView | HBox|[HLayout](../duilib/Layout/HLayout.h)|[duilib/Control/NavigationView.h](../duilib/Control/NavigationView.h) | 侧边栏导航容器（左侧导航窗格+右侧内容区），支持导航项分组、底部设置项、窗格收起/展开 |

* 图片

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| Image | [duilib/Image/Image.h](../duilib/Image/Image.h) | 图片相关封装，支持的文件格式：SVG/PNG/GIF/JPG/BMP/APNG/WEBP/ICO/Lottie-JSON/PAG|
| ImageAttribute | [duilib/Image/ImageAttribute.h](../duilib/Image/ImageAttribute.h) | 图片属性|
| ImageLoadParam | [duilib/Image/ImageLoadParam.h](../duilib/Image/ImageLoadParam.h) | 图片加载属性，用于加载一个图片|
| ImageInfo | [duilib/Image/ImageInfo.h](../duilib/Image/ImageInfo.h) | 图片信息|
| ImageDecoder | [duilib/Image/ImageDecoder.h](../duilib/Image/ImageDecoder.h) | 支持多线程解码的接口（底层解码使用，支持延迟解码，可以在多线程中解码，避免在UI线程解码图片导致卡顿）|
| ImagePlayer | [duilib/Image/ImagePlayer.h](../duilib/Image/ImagePlayer.h) | 控件图片动画播放的逻辑封装（支持GIF/WebP/APNG/Lottie-JSON/PAG动画）|
| StateImage | [duilib/Image/StateImage.h](../duilib/Image/StateImage.h) | 控件状态与图片的映射|
| StateImageMap | [duilib/Image/StateImageMap.h](../duilib/Image/StateImageMap.h) | 控件图片类型与状态图片的映射|
| ImageManager | [duilib/Core/ImageManager.h](../duilib/Core/ImageManager.h) | 图片资源管理器|
| IconManager | [duilib/Core/IconManager.h](../duilib/Core/IconManager.h) | 图标资源管理器（线程安全，适合图标类的小图片资源），支持Windows平台的HICON句柄|
| ImageList | [duilib/Core/ImageList.h](../duilib/Core/ImageList.h) | 图片列表|

* 动画

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| AnimationManager | [duilib/Animation/AnimationManager.h](../duilib/Animation/AnimationManager.h) | 图片动画管理器|
| AnimationPlayer | [duilib/Animation/AnimationPlayer.h](../duilib/Animation/AnimationPlayer.h) | 控件动画播放状态管理（缓动函数/弹簧/惯性三种播放方式）|
| PhysicsAnimation | [duilib/Animation/PhysicsAnimation.h](../duilib/Animation/PhysicsAnimation.h) | 物理动画：弹簧积分器与惯性积分器，以及全局总开关|
| PopupAnimation | [duilib/Animation/PopupAnimation.h](../duilib/Animation/PopupAnimation.h) | 弹出层淡入动画（默认开启）：Flyout/Popover、Menu、Combo 下拉的全局开关与参数|

* 颜色

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| UiColor | [duilib/Core/UiColor.h](../duilib/Core/UiColor.h) | 颜色类型的封装|
| UiColors | [duilib/Core/UiColors.h](../duilib/Core/UiColors.h) | 常见颜色值常量(ARGB格式)|
| StateColorMap | [duilib/Core/StateColorMap.h](../duilib/Core/UiColors.h) | 控件状态与颜色值的映射|

* 字体

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| UiFont | [duilib/Core/UiFont.h](../duilib/Core/UiFont.h) | 字体类型的封装|
| FontManager | [duilib/Core/FontManager.h](../duilib/Core/FontManager.h) | 字体管理器|

* 渲染引擎接口

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| IRenderFactory | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 渲染工厂接口，用于创建Font、Pen、Brush、Path、Matrix、Bitmap、Render等渲染实现对象 |
| IFont | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 字体接口 |
| IBitmap | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 位图接口 |
| IPen | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 画笔接口 |
| IBrush | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 画刷接口 |
| IPath | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 路径接口 |
| IMatrix | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 矩阵接口 |
| IRender | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 渲染接口，用于画图、绘制文字等 |

* Skia渲染引擎

| 类名称/说明 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| RenderFactory_Skia | [duilib/RenderSkia/RenderFactory_Skia.h](../duilib/RenderSkia/RenderFactory_Skia.h) | 渲染工厂接口的实现 |
| Font_Skia | [duilib/RenderSkia/Font_Skia.h](../duilib/RenderSkia/Font_Skia.h) | 字体接口的实现 |
| Bitmap_Skia | [duilib/RenderSkia/Bitmap_Skia.h](../duilib/RenderSkia/Bitmap_Skia.h) | 位图接口的实现 |
| Pen_Skia | [duilib/RenderSkia/Pen_Skia.h](../duilib/RenderSkia/Pen_Skia.h) | 画笔接口的实现 |
| Brush_Skia | [duilib/RenderSkia/Brush_Skia.h](../duilib/RenderSkia/Brush_Skia.h) | 画刷接口的实现 |
| Path_Skia | [duilib/RenderSkia/Path_Skia.h](../duilib/RenderSkia/Path_Skia.h) | 路径接口的实现 |
| Matrix_Skia | [duilib/RenderSkia/Matrix_Skia.h](../duilib/RenderSkia/Matrix_Skia.h) | 矩阵接口的实现 |
| FontMgr_Skia | [duilib/RenderSkia/FontMgr_Skia.h](../duilib/RenderSkia/FontMgr_Skia.h) | 字体管理器的接口实现 |
| Render_Skia | [duilib/RenderSkia/Render_Skia.h](../duilib/RenderSkia/Render_Skia.h) | 渲染接口的实现，用于画图、绘制文字等 |
| Render_Skia_Windows | [duilib/RenderSkia/Render_Skia_Windows.h](../duilib/RenderSkia/Render_Skia_Windows.h) | 渲染接口的Windows相关功能的实现 |
| Render_Skia_SDL | [duilib/RenderSkia/Render_Skia_SDL.h](../duilib/RenderSkia/Render_Skia_SDL.h) | 渲染接口的SDL相关功能的实现，主要用于Linux，Windows也支持 |

* 控件/功能组件

| 类名称/功能组件 | 基类 | 关联头文件| 用途 |
| :--- | :--- | :---| :--- |
| ScrollBar | Control| [duilib/Core/ScrollBar.h](../duilib/Core/ScrollBar.h) | 滚动条控件 |
| Label | Control| [duilib/Control/Label.h](../duilib/Control/Label.h) | 标签控件（模板），用于显示文本 |
| LabelBox | Box| [duilib/Control/Label.h](../duilib/Control/Label.h) | 标签容器（模板），用于显示文本 |
| LabelHBox | HBox| [duilib/Control/Label.h](../duilib/Control/Label.h) | 水平布局的标签容器（`LabelTemplate<HBox>`） |
| LabelVBox | VBox| [duilib/Control/Label.h](../duilib/Control/Label.h) | 垂直布局的标签容器（`LabelTemplate<VBox>`） |
| Badge | Label| [duilib/Control/Badge.h](../duilib/Control/Badge.h) | 角标控件，支持未读数/小红点，数量超限显示"99+"，count<=0 自动隐藏 |
| Marquee | Label| [duilib/Control/Marquee.h](../duilib/Control/Marquee.h) | 文本跑马灯控件（横向/纵向循环滚动，支持速度/方向/暂停/悬停暂停），详见[Control.md](Control.md#marquee的属性) |
| Button | Control| [duilib/Control/Button.h](../duilib/Control/Button.h) | 按钮控件（模板实现） |
| ButtonBox | Box| [duilib/Control/Button.h](../duilib/Control/Button.h) | 按钮容器控件（模板实现） |
| ButtonHBox | HBox| [duilib/Control/Button.h](../duilib/Control/Button.h) | 水平布局的按钮容器（`ButtonTemplate<HBox>`） |
| ButtonVBox | VBox| [duilib/Control/Button.h](../duilib/Control/Button.h) | 垂直布局的按钮容器（`ButtonTemplate<VBox>`） |
| CheckBox | Control| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | 复选框控件（模板实现） |
| CheckBoxBox | Box| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | 复选框容器（模板实现） |
| CheckBoxHBox | HBox| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | 水平布局的复选框容器（`CheckBoxTemplate<HBox>`） |
| CheckBoxVBox | VBox| [duilib/Control/CheckBox.h](../duilib/Control/CheckBox.h) | 垂直布局的复选框容器（`CheckBoxTemplate<VBox>`） |
| Switch | CheckBox| [duilib/Control/Switch.h](../duilib/Control/Switch.h) | 滑块开关控件，自带滑动动画与颜色过渡 |
| Option | Control| [duilib/Control/Option.h](../duilib/Control/Option.h) | 单选按钮控件|
| OptionBox | Box| [duilib/Control/Option.h](../duilib/Control/Option.h) | 单选按钮容器|
| OptionHBox | HBox| [duilib/Control/Option.h](../duilib/Control/Option.h) | 水平布局的单选按钮容器（`OptionTemplate<HBox>`） |
| OptionVBox | VBox| [duilib/Control/Option.h](../duilib/Control/Option.h) | 垂直布局的单选按钮容器（`OptionTemplate<VBox>`） |
| RadioButton | Control| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 单选按钮控件（与 Option 同一实现，推荐新代码使用）|
| RadioButtonBox | Box| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 单选按钮容器（与 OptionBox 同一实现）|
| RadioButtonHBox | HBox| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 水平布局的单选按钮容器（`RadioButtonTemplate<HBox>`） |
| RadioButtonVBox | VBox| [duilib/Control/RadioButton.h](../duilib/Control/RadioButton.h) | 垂直布局的单选按钮容器（`RadioButtonTemplate<VBox>`） |
| GroupBox | Box| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | 分组容器（模板） |
| GroupVBox | VBox| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | 垂直分组容器（模板） |
| GroupHBox | HBox| [duilib/Control/GroupBox.h](../duilib/Control/GroupBox.h) | 水平分组容器（模板） |
| Combo | Box| [duilib/Control/Combo.h](../duilib/Control/Combo.h) | 组合框 |
| ComboButton | Box| [duilib/Control/ComboButton.h](../duilib/Control/ComboButton.h) | 带有下拉组合框的按钮 |
| CheckCombo | Control| [duilib/Control/CheckCombo.h](../duilib/Control/CheckCombo.h) | 带复选框的组合框 |
| FilterCombo | Combo| [duilib/Control/FilterCombo.h](../duilib/Control/FilterCombo.h) | 带有过滤功能的组合框 |
| DateTime | Label| [duilib/Control/DateTime.h](../duilib/Control/DateTime.h) | 日期时间选择控件 |
| Calendar | Control| [duilib/Control/Calendar.h](../duilib/Control/Calendar.h) | 日历控件，支持月/年/十年视图切换与日期选择 |
| HotKey | HBox| [duilib/Control/HotKey.h](../duilib/Control/HotKey.h) | 热键控件 |
| HyperLink | Label| [duilib/Control/HyperLink.h](../duilib/Control/HyperLink.h) | 带有超级链接的文字, 如果URL为空的话，可以当作普通的文字按钮使用 |
| IPAddress | HBox| [duilib/Control/IPAddress.h](../duilib/Control/IPAddress.h) | IP地址控件 |
| Line | Control| [duilib/Control/Line.h](../duilib/Control/Line.h) | 画线控件 |
| NavigationViewItem | Control| [duilib/Control/NavigationView.h](../duilib/Control/NavigationView.h) | NavigationView的导航项，支持item/header/separator三种形态 |
| Menu | WindowImplBase| [duilib/Control/Menu.h](../duilib/Control/Menu.h) | 菜单，独立窗口 |
| MenuBar | HBox| [duilib/Control/MenuBar.h](../duilib/Control/MenuBar.h) | 菜单栏控件，可挂载顶级菜单，详见[Menu.md](Menu.md) |
| Progress | Label| [duilib/Control/Progress.h](../duilib/Control/Progress.h) | 进度条控件（水平/垂直、浮点值、圆角、缓冲 buffer、百分比、值动画、marquee），详见[Control.md](Control.md#progress的属性) |
| Slider | Progress| [duilib/Control/Slider.h](../duilib/Control/Slider.h) | 滑块控件（可拖动、步长、键盘无障碍操作、刻度标尺、点击轨道跳转、值变化事件），详见[Control.md](Control.md#slider的属性) |
| RangeSlider | Progress| [duilib/Control/RangeSlider.h](../duilib/Control/RangeSlider.h) | 双滑块范围选择控件（下限/上限两个滑块 + 高亮选中区间，支持最小间距、区间颜色/圆角、点击轨道跳值、值气泡 Tooltip、marks 刻度与标签、`included` 外侧高亮、`snap_to_marks` 刻度吸附；范围变化事件 `AttachRangeChanged` 的 `pEventData` 携带 low/high），详见[Control.md](Control.md#rangeslider-控件继承-progress-属性) |
| Stepper | Control| [duilib/Control/Stepper.h](../duilib/Control/Stepper.h) | 向导步骤条控件（水平/垂直排列，节点显示序号或对勾，状态由当前索引+禁用集合派生：待开始/进行中/已完成/禁用，连接线按完成度着色；支持 Next/Back/GoTo 与点击跳转、多语言标题/描述；步骤变化事件 `AttachStepChanged` 的 `pEventData` 携带 currentIndex/oldIndex），详见[Control.md](Control.md#stepper-控件向导步骤条) |
| Breadcrumb | Control| [duilib/Control/Breadcrumb.h](../duilib/Control/Breadcrumb.h) | 面包屑导航控件（`\|` 分隔条目、当前项高亮、点击祖先项跳转、禁用项、自定义分隔符与语义色；当前项变化事件 `AttachCurrentChanged` 的 `pEventData` 携带 currentIndex/oldIndex），详见[Control.md](Control.md#breadcrumb-控件面包屑导航) |
| CascadingSelect | Control | [duilib/Control/CascadingSelect.h](../duilib/Control/CascadingSelect.h) | 级联选择器（内嵌多列 / 下拉列表框两种形态、父项变更自动过滤子列并重置深层选择、任意层级、`items`/`items_id` 路径数据、禁用路径、固定/等分列宽、列内滚轮滚动、清空按钮、自定义显示文本、移入展开；选择变化事件 `AttachSelectionChanged` 的 `pEventData` 携带 indexes/text/path），详见[Control.md](Control.md#cascadingselect-控件级联选择器) |
| CircleProgress | Progress| [duilib/Control/CircleProgress.h](../duilib/Control/CircleProgress.h) | 环形进度条（渐变、指示图标、逆时针、indeterminate 转圈、仪表盘/缺口环、中心自定义内容），详见[Control.md](Control.md#circleprogress的属性) |
| Popover | Label| [duilib/Control/Popover.h](../duilib/Control/Popover.h) | 气泡卡片控件（锚点自身即触发元素，点击/悬停/聚焦/手动四种触发方式，12 种弹出方位且空间不足自动翻转，标题+正文或富内容 XML，不抢焦点的层窗口卡片，点击外部/Esc 自动关闭；`kEventPopoverOpenChanged` 事件携带打开状态与关闭原因），详见[Control.md](Control.md#popover-控件气泡卡片) |
| Popconfirm | Popover | [duilib/Control/Popconfirm.h](../duilib/Control/Popconfirm.h) | 确认气泡卡片控件（继承 Popover，点击锚点弹出"图标 + 标题 + 描述 + 取消/确定"卡片；四种图标语义、三种确定按钮样式、可隐藏取消按钮、可保持打开；`kEventPopconfirmConfirm`/`kEventPopconfirmCancel` 事件，关闭原因扩展 `kConfirm`/`kCancel`），详见[Control.md](Control.md#popconfirm) |
| Avatar | Control | [duilib/Control/Avatar.h](../duilib/Control/Avatar.h) | 头像控件（圆形/圆角方形，`size` 预设或数值、`corner` 圆角；内容优先级 image（cover 裁剪）> icon（contain 居中）> text/text_id；文字按控件短边百分比自动换算字号，超宽先缩小再省略；文字头像按文本哈希取 `bg_avatar_1..6` 自动配色，可用 `color` 覆盖；`text_id` 随语言切换刷新），详见[Control.md](Control.md#avatar) |
| Chart | Control| [duilib/Control/Chart.h](../duilib/Control/Chart.h) | 轻量图表控件（折线/柱状/饼图自绘，支持数据绑定），详见[Control.md](Control.md#chart的属性) |
| Timeline | Control| [duilib/Control/Timeline.h](../duilib/Control/Timeline.h) | 垂直时间轴控件（节点+连接线+内容，数据驱动、状态配色、正序/倒序、多语言绑定、滚动条），详见[Control.md](Control.md#timeline的属性) |
| Carousel | Control| [duilib/Control/Carousel.h](../duilib/Control/Carousel.h) | 轮播控件 |
| ChatMessageList | Control| [duilib/Control/ChatMessageList.h](../duilib/Control/ChatMessageList.h) | 聊天消息列表控件（气泡左右分栏、宽度自适应并自动换行、文字/图片头像、时间分隔条、滚动并自动滚到底部；支持图片消息、引用消息与消息撤回），详见[Control.md](Control.md#chatmessagelist的属性) |
| Rating | Control| [duilib/Control/Rating.h](../duilib/Control/Rating.h) | 评分控件 |
| Pagination | HBox| [duilib/Control/Pagination.h](../duilib/Control/Pagination.h) | 分页控件 |
| ControlLoading 与骨架屏 | Control 基类能力| [duilib/Core/ControlLoading.h](../duilib/Core/ControlLoading.h) | 所有控件通用：`loading` 属性 + `StartLoading`/`StopLoading` 加载占位；骨架屏（列表/卡片）四要点与超时兜底，详见[Control.md](Control.md#controlloading-与骨架屏) |
| RichEdit | ScrollBox| [duilib/Control/RichEdit.h](../duilib/Control/RichEdit.h) | 富文本编辑框控件 |
| SpinBox | RichEdit| [duilib/Control/SpinBox.h](../duilib/Control/SpinBox.h) | 数字输入框，支持步长、范围与步进按钮 |
| SearchBox | HBox| [duilib/Control/SearchBox.h](../duilib/Control/SearchBox.h) | 搜索框组合控件，左侧图标+编辑框+清除按钮 |
| RichEdit实现类 | | [duilib/Control/RichEditCtrl_Windows.h](../duilib/Control/RichEditCtrl_Windows.h) | 富文本编辑框的主要功能封装（Windows） |
| RichEdit实现类 | | [duilib/Control/RichEditHost_Windows.h](../duilib/Control/RichEditHost_Windows.h) | 富文本编辑框的主要功能实现（Windows） |
| RichEdit实现类 | | [duilib/Control/RichEdit2.h](../duilib/Control/RichEdit2.h) | 跨平台自绘的富文本编辑框实现（所有平台；Windows 非 SDL 构建另用 [RichEdit_Windows.h](../duilib/Control/RichEdit_Windows.h)） |
| RichText | Control| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 格式化文本（类HTML格式） |
| RichTextBox | Box| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 富文本容器（`RichTextT<Box>`） |
| RichTextHBox | HBox| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 富文本容器（`RichTextT<HBox>`） |
| RichTextVBox | VBox| [duilib/Control/RichText.h](../duilib/Control/RichText.h) | 富文本容器（`RichTextT<VBox>`） |
| Split | Control| [duilib/Control/Split.h](../duilib/Control/Split.h) | 分割条控件 |
| SplitBox | Box| [duilib/Control/Split.h](../duilib/Control/Split.h) | 分割条容器 |
| TabCtrl | ListBox| [duilib/Control/TabCtrl.h](../duilib/Control/TabCtrl.h) | 多标签控件（类似浏览器的多标签） |
| TabCtrlItem | ListBoxItemH| [duilib/Control/TabCtrl.h](../duilib/Control/TabCtrl.h) | 多标签控件的标签项（`ControlDragableT<ListBoxItemH>`） |
| TagInput | Box| [duilib/Control/TagInput.h](../duilib/Control/TagInput.h) | 标签输入框组合控件（流式标签+RichEdit，回车/分隔符成标签、可删除、去重与数量限制、自动换行），详见[Control.md](Control.md#taginput的属性) |
| AutoComplete | Box| [duilib/Control/AutoComplete.h](../duilib/Control/AutoComplete.h) | 自动完成输入框组合控件（编辑框+跟随浮层，边输入边联想，前缀/包含匹配、键盘导航、回填不重弹），详见[Control.md](Control.md#autocomplete的属性) |
| Mask | Box| [duilib/Control/Mask.h](../duilib/Control/Mask.h) | 遮罩/蒙版层控件（模态遮罩/新手引导蒙层/加载遮罩，镂空高亮指定控件、镂空区点击穿透），详见[Control.md](Control.md#mask的属性) |
| TreeView | ListBox| [duilib/Control/TreeView.h](../duilib/Control/TreeView.h) | 树控件 |
| TreeNode | ListBoxItem| [duilib/Control/TreeView.h](../duilib/Control/TreeView.h) | 树控件的节点 |
| ListBoxItemH | HBox| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | 水平布局的列表项（`ListBoxItemTemplate<HBox>`） |
| ListBoxItemV | VBox| [duilib/Box/ListBoxItem.h](../duilib/Box/ListBoxItem.h) | 垂直布局的列表项（`ListBoxItemTemplate<VBox>`） |
| DirectoryTree | TreeView| [duilib/Control/DirectoryTree.h](../duilib/Control/DirectoryTree.h) | 目录树控件，用于显示文件系统的目录结构 |
| TreeGrid | VBox| [duilib/Control/TreeGrid.h](../duilib/Control/TreeGrid.h) | 树形表格控件，支持复选与多列 |
| ListCtrl | VBox| [duilib/Control/ListCtrl.h](../duilib/Control/ListCtrl.h) | 列表控件 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlDefs.h](../duilib/Control/ListCtrlDefs.h) | 列表控件的基本类型定义 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlHeader.h](../duilib/Control/ListCtrlHeader.h) | 列表控件的表头 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlHeaderItem.h](../duilib/Control/ListCtrlHeaderItem.h) | 列表控件的表头子项 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlItem.h](../duilib/Control/ListCtrlItem.h) | 列表控件数据项 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlSubItem.h](../duilib/Control/ListCtrlSubItem.h) | 列表控件数据项的子项 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlView.h](../duilib/Control/ListCtrlView.h) | 列表控件视图基类 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlReportView.h](../duilib/Control/ListCtrlReportView.h) | 列表控件Report视图 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlIconView.h](../duilib/Control/ListCtrlIconView.h) | 列表控件Icon/List视图 |
| ListCtrl实现类 | | [duilib/Control/ListCtrlData.h](../duilib/Control/ListCtrlData.h) | 列表控件的数据管理器 |
| PropertyGrid | VBox| [duilib/Control/PropertyGrid.h](../duilib/Control/PropertyGrid.h) | 属性表控件，支持文本、数字、复选框、字体、颜色、日期、IP地址、热键、文件路径、文件夹等属性 |
| ColorPicker | WindowImplBase| [duilib/Control/ColorPicker.h](../duilib/Control/ColorPicker.h) | 拾色器，独立窗口 |
| 拾色器实现类 | | [duilib/Control/ColorControl.h](../duilib/Control/ColorControl.h) | ColorPicker的实现类，自定义颜色控件 |
| 拾色器实现类 | | [duilib/Control/ColorConvert.h](../duilib/Control/ColorConvert.h) | ColorPicker的实现类，颜色类型（RGB/HSV/HSL）转换类 |
| 拾色器实现类 | | [duilib/Control/ColorPickerCustom.h](../duilib/Control/ColorPickerCustom.h) | ColorPicker的实现类，自定义颜色 |
| 拾色器实现类 | | [duilib/Control/ColorPickerRegular.h](../duilib/Control/ColorPickerRegular.h) | ColorPicker的实现类，常用颜色 |
| 拾色器实现类 | | [duilib/Control/ColorPickerStandard.h](../duilib/Control/ColorPickerStandard.h) | ColorPicker的实现类，标准颜色 |
| 拾色器实现类 | | [duilib/Control/ColorPickerStandardGray.h](../duilib/Control/ColorPickerStandardGray.h) | ColorPicker的实现类，标准颜色，灰色 |
| 拾色器实现类 | | [duilib/Control/ColorSlider.h](../duilib/Control/ColorSlider.h) | ColorPicker的实现类 |
| MessageBoxWnd | WindowImplBase | [duilib/Utils/MessageBoxWnd.h](../duilib/Utils/MessageBoxWnd.h) | 自绘皮肤的模态消息框，独立窗口，详见[MessageBox.md](MessageBox.md) |
| Dialog | WindowImplBase | [duilib/Utils/Dialog.h](../duilib/Utils/Dialog.h) | 通用模态对话框：内容区接受任意 XML 片段，底部按钮由调用方自定义，`DoModal` 返回按钮索引 |
| ToastWnd | WindowImplBase | [duilib/Utils/ToastWnd.h](../duilib/Utils/ToastWnd.h) | 自绘皮肤的非模态通知框，独立窗口，自动消失、可堆叠，详见[Toast.md](Toast.md) |
| SystemNotification | 静态工具类 | [duilib/Utils/SystemNotification.h](../duilib/Utils/SystemNotification.h) | 系统原生通知：SDL 构建走 SDL 系统通知，非 SDL 的 Windows 构建走托盘气泡（Win7+），与 ToastWnd 相互独立，详见[SystemNotification.md](SystemNotification.md) |
| ControlDragable | Control | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | 支持相同Box内的子控件通过拖动来调整顺序 |
| ControlMovable | Control | [duilib/Core/ControlMovable.h](../duilib/Core/ControlMovable.h) | 支持用鼠标拖动移动位置的控件 |
| ControlResizable | Control | [duilib/Core/ControlResizable.h](../duilib/Core/ControlResizable.h) | 支持用鼠标拖动改变大小的控件 |
| BoxDragable | Box | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | 支持相同Box内的子控件通过拖动来调整顺序 |
| HBoxDragable | HBox | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | 支持相同Box内的子控件通过拖动来调整顺序 |
| VBoxDragable | VBoxDragable | [duilib/Core/ControlDragable.h](../duilib/Core/ControlDragable.h) | 支持相同Box内的子控件通过拖动来调整顺序 |
| IconControl | Control | [duilib/Control/IconControl.h](../duilib/Control/IconControl.h) | 用于显示图标的控件，如果不设置图标数据，则兼容基类Control的所有功能|
| BitmapControl | Box | [duilib/Control/BitmapControl.h](../duilib/Control/BitmapControl.h) | 位图控件，用于显示位图内容 |
| AddressBar | HBox | [duilib/Control/AddressBar.h](../duilib/Control/AddressBar.h) | 地址栏控件，用于显示本地文件系统的路径 |
| UrlBar | HBox | [duilib/Control/UrlBar.h](../duilib/Control/UrlBar.h) | 浏览器地址栏控件（安全状态图标 + 网址编辑框 + 收藏按钮 + 历史联想下拉），点击图标/收藏按钮均会触发事件，详见[UrlBar.md](UrlBar.md) |
| StatusBar | HBox | [duilib/Control/StatusBar.h](../duilib/Control/StatusBar.h) | 状态栏控件，相邻状态面板之间自动绘制分隔线；支持按索引读写状态面板（GetPanelCount/GetPanel/SetPanelText）；右下角尺寸手柄可真正拖拽调整窗口大小（size_grip_resize），详见[Control.md](Control.md#statusbar-控件继承-hbox-属性) |
| ToolBar | HBox | [duilib/Control/ToolBar.h](../duilib/Control/ToolBar.h) | 工具条（工具栏）控件，承载工具按钮与分隔线，宽度不足时自动收纳尾部子控件并在右端显示"更多"按钮，详见[Control.md](Control.md#toolbar-控件继承-hbox-属性) |

* 全局资源

| 类名称 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| GlobalManager | [duilib/Core/GlobalManager.h](../duilib/Core/GlobalManager.h) | 全局属性管理工具类，用于管理一些全局属性的工具类，包含全局样式（global.xml）和语言设置等 |
| IRenderFactory | [duilib/Render/IRender.h](../duilib/Render/IRender.h) | 渲染接口的管理类，渲染接口管理，用于创建Font、Pen、Brush、Path、Matrix、Bitmap、Render等渲染实现对象 |
| FontManager | [duilib/Core/FontManager.h](../duilib/Core/FontManager.h) | 字体的管理类 |
| ImageManager | [duilib/Core/ImageManager.h](../duilib/Core/ImageManager.h) | 图片的管理类 |
| IconManager | [duilib/Core/IconManager.h](../duilib/Core/IconManager.h) | 图标资源管理器（线程安全，适合图标类的小图片资源），支持Windows平台的HICON句柄 |
| ZipManager | [duilib/Core/ZipManager.h](../duilib/Core/ZipManager.h) | ZIP压缩包管理器 |
| DpiManager | [duilib/Core/DpiManager.h](../duilib/Core/DpiManager.h) | DPI管理器，用于支持DPI自适应等功能 |
| TimerManager | [duilib/Core/TimerManager.h](../duilib/Core/TimerManager.h) | 定时器管理器 |
| LangManager | [duilib/Core/LangManager.h](../duilib/Core/LangManager.h) | 多语言支持管理器 |
| CursorManager | [duilib/Core/CursorManager.h](../duilib/Core/CursorManager.h) | 光标管理器 |
| ThreadManager | [duilib/Core/ThreadManager.h](../duilib/Core/ThreadManager.h) | 线程管理器 |
| ColorManager | [duilib/Core/ColorManager.h](../duilib/Core/ColorManager.h) | 颜色管理器 |
| ThemeManager | [duilib/Core/ThemeManager.h](../duilib/Core/ThemeManager.h) | 主题管理器 |
| WindowManager | [duilib/Core/WindowManager.h](../duilib/Core/WindowManager.h) | 窗口管理器 |
| ImageDecoderFactory | [duilib/Image/ImageDecoderFactory.h](../duilib/Image/ImageDecoderFactory.h) | 图片解码器的管理 |

* libcef控件封装相关

| 类名称 | 关联头文件| 用途 |
| :--- | :--- | :--- |
| CefManager | [duilib/CEFControl/CefManager.h](../duilib/CEFControl/CefManager.h) | CEF控件管理器，负责CEF模块的初始化和反初始化相关工作 |
| CefControl | [duilib/CEFControl/CefControl.h](../duilib/CEFControl/CefControl.h) | CEF控件接口，提供网页浏览相关的基本功能及事件的接受等功能 |
| CefControlEvent | [duilib/CEFControl/CefControlEvent.h](../duilib/CEFControl/CefControlEvent.h) | CEF控件的网页浏览相关事件接收接口 |
| CefControlNative | [duilib/CEFControl/CefControlNative.h](../duilib/CEFControl/CefControlNative.h) | CEF控件窗口模式的封装 |
| CefControlOffScreen | [duilib/CEFControl/CefControlOffScreen.h](../duilib/CEFControl/CefControlOffScreen.h) | CEF控件离屏渲染模式的封装 |
