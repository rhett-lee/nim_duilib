#ifndef UI_CORE_NATIVE_WINDOW_SDL_H_
#define UI_CORE_NATIVE_WINDOW_SDL_H_

#include "duilib/Core/INativeWindow.h"
#include "duilib/Core/NativeWindowShadow.h"
#include "duilib/Core/WindowCreateParam.h"
#include "duilib/Core/WindowCreateAttributes.h"
#include "duilib/Utils/FilePath.h"

#ifdef DUILIB_BUILD_FOR_SDL

#include <unordered_map>

//SDL的类型，提前声明
struct SDL_Window;
struct SDL_Renderer;
struct SDL_Point;
typedef uint32_t SDL_WindowID;
typedef uint64_t SDL_WindowFlags;
typedef uint32_t SDL_Keycode;
typedef uint16_t SDL_Keymod;
typedef uint32_t SDL_PropertiesID;
union SDL_Event;

namespace ui {

class WindowDropTarget;

/** 窗口功能的Windows平台实现
*/
class DUILIB_API NativeWindow_SDL
{
public:
    explicit NativeWindow_SDL(INativeWindow* pOwner);
    NativeWindow_SDL(const NativeWindow_SDL& r) = delete;
    NativeWindow_SDL& operator=(const NativeWindow_SDL& r) = delete;
    ~NativeWindow_SDL();

public:
    /** 获取SDL事件关联的窗口ID
    * @return 如果无关联的窗口ID，返回0
    */
    static SDL_WindowID GetWindowIdFromEvent(const SDL_Event& sdlEvent);

    /** 根据窗口ID获取窗口指针
    */
    static NativeWindow_SDL* GetWindowFromID(SDL_WindowID id);

    /** 获取模拟的Hover消息ID
    */
    static uint32_t GetHoverMsgId();

    /** 窗口消息的处理函数, 从系统接收到消息后，进入的第一个处理函数
    * @param [in] sdlEvent 消息数据
    * @return 如果内部处理了该消息返回true，否则返回false
    */
    bool OnSDLWindowEvent(const SDL_Event& sdlEvent);

public:
    /** 创建窗口
    * @param [in] pParentWindow 父窗口
    * @param [in] createParam 创建窗口所需的参数
    * @param [in] createAttributes XML文件中Window的相关属性
    */
    bool CreateWnd(NativeWindow_SDL* pParentWindow,
                  const WindowCreateParam& createParam,
                  const WindowCreateAttributes& createAttributes);

    /** 显示模态窗口
    * @param [in] pParentWindow 父窗口
    * @param [in] createParam 创建窗口所需的参数
    * @param [in] bCloseByEsc 按ESC键的时候，是否关闭窗口
    * @param [in] bCloseByEnter 按Enter键的时候，是否关闭窗口
    * @return 窗口退出时的返回值, 如果失败则返回-1
    */
    int32_t DoModal(NativeWindow_SDL* pParentWindow,
                    const WindowCreateParam& createParam,
                    const WindowCreateAttributes& createAttributes,
                    bool bCloseByEsc = true,
                    bool bCloseByEnter = false);

    /** 创建子窗口（非弹出式子窗口）
    * @param [in] pParentWindow 父窗口
    * @param [in] nX 子窗口的X坐标点（相对于父窗口）
    * @param [in] nY 子窗口的Y坐标点（相对于父窗口）
    * @param [in] nWidth 子窗口的宽度
    * @param [in] nHeight 子窗口的高度
    */
    bool CreateChildWnd(NativeWindow_SDL* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight);

    /** 获取本地实现的窗口句柄
    */
    void* GetWindowHandle() const;

    /** 获取当前窗口实现的驱动名称
    */
    DString GetVideoDriverName() const;

    /** 获取当前Render绘制引擎的名称
    */
    DString GetWindowRenderName() const;

    /** 是否含有有效的窗口句柄
    */
    bool IsWindow() const;

    /** 是否为子窗口
    */
    bool IsChildWindow() const;

    /** 设置或者修改父窗口
    */
    bool SetParentWindow(NativeWindow_SDL* pParentWindow);

#ifdef DUILIB_BUILD_FOR_WIN
    /** 获取窗口句柄
    */
    HWND GetHWND() const;

    /** 获取资源句柄
    */
    HMODULE GetResModuleHandle() const;

    /** 获取窗口的绘制DC句柄
    */
    HDC GetPaintDC() const;
#endif

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    /** 更新自绘阴影区域的鼠标输入区域（仅Wayland平台实现，其它平台为空实现）
    *  Wayland下无法查询其它窗口并激活，因此把自绘阴影区域从窗口的输入区域中排除，
    *  由窗口管理器把点击直接投递给下层的窗口。
    * @param [in] bEnableClickThrough true表示阴影区域不接收鼠标事件（点击穿透到下层窗口）；
    *                                 false表示整个窗口都接收鼠标事件
    */
    void UpdateShadowInputRegion(bool bEnableClickThrough);

    /** 当前窗口后端引擎是否为X11
    */
    bool IsVideoDriverX11() const;

    /** 当前窗口后端引擎是否为Wayland
    */
    bool IsVideoDriverWayland() const;

    /** 获取X11的窗口所在Display指针（对应于X11的::Display*类型）
    */
    size_t GetX11DisplayPointer() const;

    /** 获取X11的Screen标识符（对应于X11的Screen）
    */
    uint64_t GetX11ScreenNumber() const;

    /** 获取X11的窗口标识符（对应于X11的::Window类型）
    */
    uint64_t GetX11WindowNumber() const;

    /** 获取Wayland的窗口所在Display指针（对应于Wayland的wl_display*类型）
    */
    size_t GetWaylandDisplayPointer() const;

    /** 获取Wayland的窗口Surface指针（对应于Wayland的wl_surface*类型）
    */
    size_t GetWaylandSurfacePointer() const;

#endif

#if defined DUILIB_BUILD_FOR_MACOS
    /** 获取NSView*指针
    */
    void* GetNSView() const;

    /** 获取NSWindow*指针
    */
    void* GetNSWindow() const;
#endif 

public:
    /** 关闭窗口, 异步关闭，当函数返回后，IsClosing() 状态为true
    * @param [in] nRet 关闭的参数，参见：enum WindowCloseParam
    */
    void CloseWnd(int32_t nRet = kWindowCloseNormal);

    /** 关闭窗口, 同步关闭
    */
    void Close();

    /** 是否将要关闭
    */
    bool IsClosingWnd() const;

    /** 获取窗口关闭的参数
    * @return 参见enum WindowCloseParam, 也可能是自定义值
    */
    int32_t GetCloseParam() const;

public:
    /** 设置是否启用SDL透明窗口
    *   说明：SDL构建下不使用Windows的 WS_EX_LAYERED 分层窗口属性，
    *         该接口实际控制 SDL_WINDOW_TRANSPARENT（窗口透明），与"分层窗口"不是同一个概念。
    *         SDL_WINDOW_TRANSPARENT 只能在创建窗口时指定：
    *         （1）创建窗口前调用：记录请求值，创建窗口时优先于XML配置；
    *         （2）创建窗口后调用：仅校验请求值与窗口实际状态是否一致，不支持修改。
    * @param [in] bIsLayeredWindow true表示启用SDL透明窗口，false表示使用非透明窗口
    * @param [in] bRedraw 是否重绘窗口（属性更改后，如果不重绘，则界面可能显示异常）
    */
    bool SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw);

    /** 是否启用了SDL透明窗口（对应SDL_WINDOW_TRANSPARENT）
    * @note 该值不代表Windows的 WS_EX_LAYERED 分层窗口属性
    */
    bool IsLayeredWindow() const;

    /** 设置窗口透明度(仅当IsLayeredWindow()为true的时候有效)
    * @param [in] nAlpha 透明度数值[0, 255]，当 nAlpha 为 0 时，窗口是完全透明的。 当 nAlpha 为 255 时，窗口是不透明的。
    *             该参数在UpdateLayeredWindow函数中作为参数使用。
    */
    bool SetLayeredWindowAlpha(int32_t nAlpha);

    /** 获取窗口透明度(仅当IsLayeredWindow()为true的时候有效)
    * @param [in] nAlpha 透明度数值[0, 255]，当 nAlpha 为 0 时，窗口是完全透明的。 当 nAlpha 为 255 时，窗口是不透明的。
    */
    uint8_t GetLayeredWindowAlpha() const;

    /** 设置窗口不透明度(仅当IsLayeredWindow()为true的时候有效；该函数不会自动设置分层窗口属性，设置分层窗口的工作由调用方负责)
    * @param [in] nAlpha 透明度数值[0, 255]，当 nAlpha 为 0 时，窗口是完全透明的。 当 nAlpha 为 255 时，窗口是不透明的。
    *             该参数在SetLayeredWindowAttributes函数中作为参数使用(bAlpha)。
    */
    bool SetLayeredWindowOpacity(int32_t nAlpha);

    /** 获取窗口不透明度(仅当IsLayeredWindow()为true的时候有效)
    * @param [in] nAlpha 透明度数值[0, 255]，当 nAlpha 为 0 时，窗口是完全透明的。 当 nAlpha 为 255 时，窗口是不透明的。
    */
    uint8_t GetLayeredWindowOpacity() const;

    /** 设置是否使用系统标题栏（设置结果是否成功，需要通过IsUseSystemCaption查询，某些情况下不支持系统标题栏，会设置不成功）
    * @param [in] bUseSystemCaption true表示使用系统标题栏，false表示不使用系统标题栏
    * @param [in] bTrigerChangedCallback true表示触发回调函数，false表示不触发回调函数
    */
    void SetUseSystemCaption(bool bUseSystemCaption, bool bTrigerChangedCallback);

    /** 获取是否使用系统标题栏
    */
    bool IsUseSystemCaption() const;

public:
    /** 窗口的显示、隐藏、最大化、还原、最小化操作
     * @param [in] nCmdShow 显示或者隐藏窗口的命令
    */
    bool ShowWindow(ShowWindowCommands nCmdShow);

    /** 显示模态对话框(父窗口在创建的时候指定)
    */
    void ShowModalFake(NativeWindow_SDL* pParentWindow);

    /** 模态对话框关闭，同步状态
    */
    void OnCloseModalFake(NativeWindow_SDL* pParentWindow);

    /** 是否是模拟的模态显示窗口（通过ShowModalFake函数显示的窗口）
    */
    bool IsFakeModal() const;

    /** 是否是模态对话框模式（通过DoModal函数显示的对话框窗口）
    */
    bool IsDoModal() const;

    /** 获取可见的模态子窗口（其父窗口为当前窗口）
    * @return 返回可见的模态子窗口，没有时返回nullptr
    */
    NativeWindow_SDL* GetVisibleModalChildWindow() const;

    /** 居中窗口，支持扩展屏幕
    */
    void CenterWindow();

    /** 是否将窗口设置为置顶窗口
    * @param [in] bOnTop true表示设置为置顶窗口，false表示取消置顶窗口
    */
    void SetWindowAlwaysOnTop(bool bOnTop);

    /** 判断当前窗口是否为置顶窗口
    * @return true表示当前为置顶窗口，false表示当前不是置顶窗口
    */
    bool IsWindowAlwaysOnTop() const;

    /** 设置窗口为前端窗口
    */
    bool SetWindowForeground();

    /** 当前窗口是否为前端窗口
    */
    bool IsWindowForeground() const;

    /** 设置窗口为焦点窗口
    */
    bool SetWindowFocus();

    /** 让窗口失去焦点
    */
    bool KillWindowFocus();

    /** 当前窗口是否为输入焦点窗口
    */
    bool IsWindowFocused() const;

    /** 当前窗口是否为激活状态（前台活动窗口）
    * @note SDL没有独立的"窗口激活"事件，使用键盘焦点事件作为等效信号
    */
    bool IsWindowActive() const;

    /** 检查并确保当前窗口为焦点窗口
    */
    void CheckSetWindowFocus();

    /** 窗口是否为"不抢焦点"窗口（创建时带 kWS_EX_NOACTIVATE 属性）
    */
    bool IsWindowNoActivate() const;

    /** 投递一个消息到消息队列
    * @param [in] uMsg 消息类型
    * @param [in] wParam 消息附加参数
    * @param [in] lParam 消息附加参数
    * @return 返回窗口对消息的处理结果, 如果发生错误，返回-1
    */
    LRESULT PostMsg(UINT uMsg, WPARAM wParam = 0, LPARAM lParam = 0L);

    /** 向消息队列发送退出消息
    * @param [in] nExitCode 退出码
    */
    static void PostQuitMsg(int32_t nExitCode);

public:
    /** 使窗口进入全屏状态
    */
    bool EnterFullscreen();

    /** 使窗口退出全屏状态 (默认按ESC键时，退出全屏)
    */
    bool ExitFullscreen();

    /** 窗口是否为最大化状态
    */
    bool IsWindowMaximized() const;

    /** 窗口是否支持最大化
    *  SDL 没有提供“能否最大化”的查询接口，此处按窗口的静态属性(窗口类型、尺寸约束)判定：
    *  1) 弹出窗口(菜单/下拉框/Tooltip)：X11 下为 override-redirect 窗口，Wayland 下为 xdg_popup，不受窗口管理器管理；
    *  2) 不支持调整大小的窗口(固定尺寸)：X11 的 WM_NORMAL_HINTS 中 PMinSize == PMaxSize，
    *     Wayland 的 xdg_toplevel 尺寸约束为 min == max，macOS 无 NSWindowStyleMaskResizable，窗口管理器都会拒绝最大化；
    *  3) X11 下的工具窗口(WS_EX_TOOLWINDOW)：窗口类型为 _NET_WM_WINDOW_TYPE_UTILITY 且带 WM_TRANSIENT_FOR，
    *     Mutter/KWin 等窗口管理器认为此类窗口不可最大化；
    *  4) SDL 的子窗口(嵌入到父窗口中的窗口)。
    *  说明：该判定是静态的(无副作用)，WM 的最终行为仍可能受具体窗口管理器配置影响；
    *        进入全屏时 SDL 会临时去掉 SDL_WINDOW_RESIZABLE 属性，因此全屏期间本函数返回 false
    *        (全屏时标题栏是隐藏的，不影响界面；退出全屏会先恢复该属性，再回调上层刷新按钮状态)；
    *        注意：macOS/Wayland 下全屏比最大化的要求宽松(不要求窗口可调整大小)，
    *              X11 下两者一致(窗口管理器对不可调整大小的窗口同时关闭最大化和全屏)。
    */
    bool IsWindowMaximizable() const;

    /** 窗口是否支持全屏
    *  与 IsWindowMaximizable() 的判据不完全相同(全屏不要求窗口可最大化/可调整大小)：
    *  1) 不受窗口管理器管理的窗口(弹出窗口、X11 工具窗口、嵌入的子窗口)不能全屏；
    *  2) X11 下窗口管理器会关闭“不可调整大小”窗口的全屏能力
    *     (Mutter 的 recalc_window_features: !has_resize_func 时 has_fullscreen_func = FALSE，
    *      仅当 size hints 恰好等于整屏时才保留)，因此 X11 下仍要求窗口可调整大小；
    *  3) Wayland 与 macOS 无上述限制，固定尺寸的窗口可以正常全屏。
    *  说明：该判定是静态的(无副作用)；已处于全屏状态的窗口直接返回true。
    */
    bool IsWindowFullscreenSupported() const;

    /** 窗口是否为最小化状态
    */
    bool IsWindowMinimized() const;

    /** 窗口是否为全屏状态
    */
    bool IsWindowFullscreen() const;

    /** 将窗口的Enable状态
    * @param [in] bEnable true表示设置为Enable状态，false表示设置为disable状态
    */
    bool EnableWindow(bool bEnable);

    /** 获取窗口的Enable状态
    */
    bool IsWindowEnabled() const;

    /** 窗口是否可见
    */
    bool IsWindowVisible() const;

public:
    /** 设置窗口位置（对 ::SetWindowPos API 的一层封装，内部无DPI缩放）
    * @param [in] pInsertAfterWindow 对应 SetWindowPos 的 hWndInsertAfter 选项
    * @param [in] insertAfterFlag 对应 SetWindowPos 的 hWndInsertAfter 选项, 仅当pWindow为nullptr时有效
    * @param [in] X 窗口的X坐标
    * @param [in] Y 窗口的Y坐标
    * @param [in] cx 窗口的宽度
    * @param [in] cy 窗口的高度
    * @param [in] uFlags 参考 enum WindowPosFlags 选项
    */
    bool SetWindowPos(const NativeWindow_SDL* pInsertAfterWindow,
                      InsertAfterFlag insertAfterFlag,
                      int32_t X, int32_t Y, int32_t cx, int32_t cy, uint32_t uFlags);

    /** 设置窗口位置和大小
    * @param [in] X 窗口的X坐标
    * @param [in] Y 窗口的Y坐标
    * @param [in] nWidth 窗口的宽度
    * @param [in] nHeight 窗口的高度
    * @param [in] bRepaint 是否重绘窗口
    */
    bool MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint);

    /** 设置窗口图标（支持*.ico格式，其他格式也支持，但推荐ICO格式）
    *  @param [in] iconFilePath ico文件的路径（绝对路径）
    */
    bool SetWindowIcon(const FilePath& iconFilePath);

    /** 设置窗口图标（支持*.ico格式，其他格式也支持，但推荐ICO格式）
    *  @param [in] iconFileData 图标文件的数据
    *  @param [in] iconFileName 包含扩展名的文件名，用于识别图片类型
    */
    bool SetWindowIcon(const std::vector<uint8_t>& iconFileData, const DString& iconFileName);

    /** 设置窗口标题栏文本
    * @param [in] strText 窗口标题栏文本
    */
    void SetText(const DString& strText);

    /** 获取窗口标题栏文本
    */
    DString GetText() const;

    /** 设置窗口大小的最小值（宽度和高度，内部不按DPI调整大小，DPI自适应需要调用方来做）
    * @param [in] szMaxWindow 窗口的最大宽度和最小高度，如果值为0，表示不做限制
    */
    void SetWindowMaximumSize(const UiSize& szMaxWindow);

    /** 获取窗口大小的最小值（宽度和高度）
    */
    const UiSize& GetWindowMaximumSize() const;

    /** 设置窗口大小的最大值（宽度和高度，内部不按DPI调整大小，DPI自适应需要调用方来做）
    * @param [in] szMinWindow 窗口的最小宽度和最小高度，如果值为0，表示不做限制
    */
    void SetWindowMinimumSize(const UiSize& szMinWindow);

    /** 获取窗口大小的最大值（宽度和高度）
    */
    const UiSize& GetWindowMinimumSize() const;

public:
    /** 设置当要捕获的鼠标窗口句柄为当前绘制窗口
    * @param [in]
    */
    void SetCapture();

    /** 当窗口不需要鼠标输入时释放资源
    */
    void ReleaseCapture();

    /** 判断当前是否捕获鼠标输入
    */
    bool IsCaptured() const;

    /** 设置窗口的形状为圆角矩形（仅Windows平台支持）
    * @param [in] rcWnd 需要设置RGN的区域，坐标为屏幕坐标
    * @param [in] rx 圆角的宽度，其值不能为0
    * @param [in] ry 圆角的高度，其值不能为0
    * @param [in] bRedraw 是否重绘
    */
    bool SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw);

    /** 设置窗口的形状为直角矩形（仅Windows平台支持）
    * @param [in] rcWnd 需要设置RGN的区域，坐标为屏幕坐标
    * @param [in] bRedraw 是否重绘
    */
    bool SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw);

    /** 清除窗口的形状设置, 恢复为系统默认形状（仅Windows平台支持）
    * @param [in] bRedraw 是否重绘
    */
    void ClearWindowRgn(bool bRedraw);

    /** 发出重绘消息
    * @param [in] rcItem 重绘范围，为客户区坐标
    */
    void Invalidate(const UiRect& rcItem);

    /** 更新窗口，执行重绘
    */
    bool UpdateWindow() const;

    /** 使父窗口保持激活状态
    */
    void KeepParentActive();

    /** 获取当前窗口的客户区矩形
    * @param [out] rcClient 返回窗口的客户区坐标
    */
    void GetClientRect(UiRect& rcClient) const;

    /** 获取当前窗口的窗口区矩形
    * @param [out] rcWindow 返回窗口左上角和右下角的屏幕坐标
    */
    void GetWindowRect(UiRect& rcWindow) const;

    /** 将屏幕坐标转换为当前窗口的客户区坐标
    * @param [out] pt 返回客户区坐标
    */
    void ScreenToClient(UiPoint& pt) const;

    /** 将当前窗口的客户区坐标转换为屏幕坐标
    * @param [out] pt 返回屏幕坐标
    */
    void ClientToScreen(UiPoint& pt) const;

    /** 获取当前鼠标所在坐标
    * @param [out] pt 返回屏幕坐标
    */
    void GetCursorPos(UiPoint& pt) const;

    /** 获取指定窗口所在显示器的显示器矩形
    * @param [out] rcMonitor 显示器的矩形区域
    */
    bool GetMonitorRect(UiRect& rcMonitor) const;

    /** 获取当前主显示器的工作区矩形
    * @param [out] rcWork 返回主屏幕坐标
    */
    static bool GetPrimaryMonitorWorkRect(UiRect& rcWork);

    /** 获取当前窗口所在显示器的工作区矩形，以虚拟屏幕坐标表示。
        请注意，如果显示器不是主显示器，则一些矩形的坐标可能是负值。
    * @param [out] rcWork 返回屏幕坐标
    */
    bool GetMonitorWorkRect(UiRect& rcWork) const;

    /** 获取指定点所在显示器的工作区矩形，以虚拟屏幕坐标表示。
        请注意，如果显示器不是主显示器，则一些矩形的坐标可能是负值。
    * @param [out] pt 输入为屏幕坐标
    * @param [out] rcWork 返回屏幕坐标
    */
    bool GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const;

    /** 获取鼠标最后的坐标
    */
    const UiPoint& GetLastMousePos() const;

    /** 设置鼠标最后的坐标
    */
    void SetLastMousePos(const UiPoint& pt);

    /** 获取一个点对应的窗口接口
    * @param [in] pt 屏幕坐标点
    * @param [in] bIgnoreChildWindow true表示忽略子窗口，false表示不忽略子窗口
    */
    INativeWindow* WindowBaseFromPoint(const UiPoint& pt, bool bIgnoreChildWindow = false);

    /** 设置是否支持显示贴靠布局菜单（Windows 11新功能：通过将鼠标悬停在窗口的最大化按钮上或按 Win + Z，可以轻松访问对齐布局。）
    *   该功能默认是开启的。
    * @param [in] bEnable true表示支持，false表示不支持
    */
    void SetEnableSnapLayoutMenu(bool bEnable);

    /** 判断是否支持显示贴靠布局菜单(仅Windows 11及以后版本支持)
    */
    bool IsEnableSnapLayoutMenu() const;

    /** 设置在右键点击标题栏时，是否显示系统的窗口菜单（可进行调整窗口状态，关闭窗口等操作）
    * @param [in] bEnable true表示支持，false表示不支持
    */
    void SetEnableSysMenu(bool bEnable);

    /** 获取在右键点击标题栏时，是否显示系统的窗口菜单
    */
    bool IsEnableSysMenu() const;

public:
    /** 设置系统激活窗口热键，注册后按此热键，系统可以自动激活本窗口
    * @param [in] wVirtualKeyCode 虚拟键盘码，比如：kVK_DOWN等，可参考：https://learn.microsoft.com/zh-cn/windows/win32/inputdev/virtual-key-codes
    *             如果wVirtualKeyCode为0，表示取消管理窗口激活热键
    * @param [in] wModifiers 热键组合键标志位，参见HotKeyModifiers枚举类型的值
    * @return 返回值说明:
       -1: 函数不成功;热键无效。
        0: 函数不成功;窗口无效。
        1: 函数成功，并且没有其他窗口具有相同的热键。
        2: 函数成功，但另一个窗口已具有相同的热键。
    */
    int32_t SetWindowHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers);

    /** 获取系统激活窗口热键
    * @param [out] wVirtualKeyCode 虚拟键盘码，比如：kVK_DOWN等
    * @param [out] wModifiers 热键组合键标志位，参见HotKeyModifiers枚举类型的值
    * @return 如果返回false表示没有注册窗口激活热键，否则表示有注册窗口激活热键
    */
    bool GetWindowHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const;

    /** 注册系统全局热键，注册成功后，按此热键后，该窗口会收到WM_HOTKEY消息
    * @param [in] wVirtualKeyCode 虚拟键盘码，比如：kVK_DOWN等
    * @param [in] wModifiers 热键组合键标志位，参见HotKeyModifiers枚举类型的值
    * @param [in] id 命令ID，应用程序必须在0x0000到0xBFFF的范围内指定 ID 值。
                  为了避免与其他共享 DLL 定义的热键标识符冲突，DLL 应使用 GlobalAddAtom 函数获取热键标识符。
    */
    bool RegisterHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers, int32_t id);

    /** 注销系统全局热键
    * @param [in] id 命令ID，即注册时使用的命令ID
    */
    bool UnregisterHotKey(int32_t id);

    /** 清理窗口资源
    */
    void ClearNativeWindow();

public:
    /** 调用系统默认的窗口处理函数，对 CallWindowProc API 的一层封装
    * @param [in] uMsg 消息体
    * @param [in] wParam 消息附加参数
    * @param [in] lParam 消息附加参数
    * @return 返回消息处理结果
    */
    LRESULT CallDefaultWindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** SDL的Hit Test回调函数
    */
    int32_t SDL_HitTest(SDL_Window* win, const SDL_Point* area, void* data);
    /** 判断客户区坐标是否位于标题栏(可拖动区域)
    * @param [in] pt 客户区坐标
    * @return true 表示位于标题栏且不在标题栏上的控件内
    */
    bool IsPtInCaptionBar(const UiPoint& pt);

    /** 记录最近一次鼠标命中测试的结果
    * @param [in] nHitTestResult SDL_HITTEST_* 的值
    */
    void SetLastHitTestResult(int32_t nHitTestResult) { m_nLastHitTestResult = nHitTestResult; }

    /** 处理标题栏区域的双击操作（最大化/还原窗口）
    * Windows平台的双击标题栏由系统默认处理；SDL构建下，命中测试会吞掉标题栏区域的
    * 鼠标按下事件，SDL无法统计双击次数，这里根据连续两次点击的位置和时间间隔自行判断
    * 注意：双击识别后不会立即执行，而是等到按键释放时再执行（避免与窗口拖动冲突）
    * @param [in] pt 客户区坐标
    */
    void ProcessCaptionDoubleClick(const UiPoint& pt);

    /** 执行标题栏双击的动作（最大化或还原窗口）
    */
    void DoCaptionMaximizeRestore();

    /** 启动标题栏双击检测的定时器
    *   SDL的命中测试会吞掉标题栏的按下事件，只能通过轮询鼠标按键状态、
    *   以及按下导致鼠标焦点丢失的特征来识别点击
    */
    void StartCaptionPoll();

    /** 停止标题栏双击检测的定时器
    */
    void StopCaptionPoll();

    /** 标题栏双击检测的定时器回调（在UI线程执行）
    */
    void OnCaptionPollTimer();

    /** 绘制窗口
    * @param [in] bPaintAll true表示消息由系统触发，需要全部绘制； false表示程序自己通过Invalidate函数触发，可支持局部绘制
    */
    void PaintWindow(bool bPaintAll);

    /** 窗口更新的区域（需要绘制）
    *   返回值为所有更新区域的并集边界，用于兼容单矩形绘制的场景
    */
    const UiRect& GetUpdateRect() const;

    /** 窗口更新的区域列表（需要绘制，多个不连续的矩形）
    */
    const std::vector<UiRect>& GetUpdateRects() const;

    /** 设置输入法的开关状态（关闭再打开以后，能够保持原输入法状态）
    * @param [in] bOpen true标识打开输入法，false标识关闭输入法
    */
    void SetImeOpenStatus(bool bOpen);

    /** 设置输入区域
    * @param [in] rect 文本输入矩形区域
    * @param [in] nCursor 文本输入的位置(相对于rect.left的偏移)
    */
    void SetTextInputArea(const UiRect* rect, int32_t nCursor);

    /** 设置是否允许拖放操作
    * @param [in] bEnable true表示允许拖放操作，false表示禁止拖放操作
    */
    void SetEnableDragDrop(bool bEnable);

    /** 注销一个拖放接口
    */
    bool IsEnableDragDrop() const;

    /** 获取指定坐标点的控件接口
    * @param [in] pt 客户区坐标点
    */
    Control* FindControl(const UiPoint& pt) const;

    /** 创建窗口时，是否需要居中窗口
    */
    bool NeedCenterWindowAfterCreated() const;

public:
    /** 系统是否支持系统级别的窗口阴影（仅判断系统能力：DWM合成是否已开启）
    * @note 该函数不判断具体窗口是否能够显示系统阴影，窗口级判断请使用 IsSystemShadowSupported()
    */
    static bool IsSystemShadowSupportedBySystem();

    /** 当前窗口是否支持系统级别的窗口阴影
    *   Windows平台：系统支持（DWM合成已开启）、不是子窗口，
    *                且窗口样式包含 WS_THICKFRAME 或完整的 WS_CAPTION（DWM 只为含有非客户区边框的窗口绘制阴影）；
    *   macOS平台：系统支持系统阴影，与窗口边框无关。
    *   窗口尚未创建时，按系统能力判断（创建后由窗口属性应用流程按实际样式重新推导）。
    */
    bool IsSystemShadowSupported() const;

    /** 当前是否正在使用系统级别的窗口阴影（支持，并且已经开启）
    */
    bool IsSystemShadowEnabled() const;

    /** 设置系统级别的窗口阴影
    */
    bool SetSystemShadowType(NativeWindowShadowType nativeShadowType);

    /** 获取系统级别的窗口阴影
    */
    NativeWindowShadowType GetSystemShadowType() const;

    /** 获取系统阴影的边框线条宽度（视觉边线）
    */
    int32_t GetSystemShadowFrameBorderSize() const;

public:
    //几组支持高分屏的API接口
    bool GetWindowSize(int32_t* w, int32_t* h) const;
    bool GetWindowSizeInPixels(int32_t* w, int32_t* h) const;
    float GetDisplayContentScale() const;   //获取窗口所在屏幕的内容显示比例
    float GetWindowDisplayScale() const;    //获取该窗口的内容显示比例（与窗口所在屏幕的内容显示比例不一定相同）
    float GetWindowPixelDensity() const;    //获取该窗口的像素密度值

private:
    /** 创建窗口和渲染接口
    */
    bool CreateWindowAndRender(NativeWindow_SDL* pParentWindow, const WindowCreateAttributes& createAttributes);

    /** 初始化窗口资源
    */
    void InitNativeWindow();

    /** 是否需要设置自定义的Hit Test函数(无边框窗口，且不是Wayland的弹出窗口时需要)
    */
    bool IsEnableWindowHitTest() const;

    /** 按当前窗口状态更新Hit Test函数(使用系统标题栏或Wayland弹出窗口时，使用系统默认的Hit Test)
    */
    void UpdateWindowHitTest();

    /** 在窗口销毁时会被调用，这是该窗口的最后一个消息（该类默认实现是清理资源，并调用OnDeleteSelf函数销毁该窗口对象）
    */
    void OnFinalMessage();

    /** 获取指定窗口所在显示器的显示器矩形和工作区矩形
    * @param [out] rcMonitor 显示器的矩形区域
    * @param [out] rcWork 显示器的工作区矩形
    */
    bool GetMonitorRect(SDL_Window* sdlWindow, UiRect& rcMonitor, UiRect& rcWork) const;

    /** 获取当前窗口的窗口区矩形
    * @param [out] rcWindow 返回窗口左上角和右下角的屏幕坐标
    */
    void GetWindowRect(SDL_Window* sdlWindow, UiRect& rcWindow) const;

    /** 同步创建窗口的属性
    * @param [in] bSupportTransparent 是否支持透明，仅非Windows系统有效
    */
    void SyncCreateWindowAttributes(const WindowCreateAttributes& createAttributes, bool bSupportTransparent);

    /** 根据创建窗口的输入参数，设置创建窗口的属性
    * @param [in] bUseOpenGL 是否使用OpenGL的渲染接口，仅非Windows系统有效
    *       （这里的OpenGL指SDL窗口的创建标志/透明窗口支持，与渲染后端RenderBackendType::kNativeGL_BackendType无关）
    */
    void SetCreateWindowProperties(SDL_PropertiesID props,
                                   NativeWindow_SDL* pParentWindow,
                                   const WindowCreateAttributes& createAttributes,
                                   bool bUseOpenGL);

    /** 创建SDL窗口关联的Render
    */
    SDL_Renderer* CreateSdlRenderer(const DString& sdlRenderName) const;

    /** 获取Render名称列表（按优先级排列）
    */
    void GetRenderNameList(const DString& externalRenderName, std::vector<DString>& renderNames) const;

    /** 读取即将使用的Render属性
    * @param [in] 外部传入的Render名称
    * @param [out] bOpenGL 是否支持OpenGL
    * @param [out] bOpenGLES2 是否支持OpenGL ES2
    * @param [out] bSupportTransparent 是否支持透明
    */
    void QueryRenderProperties(const DString& externalRenderName, bool& bOpenGL, bool& bOpenGLES2, bool& bSupportTransparent) const;

    /** 判断一个Render是否支持透明度
    */
    bool IsRenderSupportTransparent(const DString& renderName) const;

    /** 创建SDL窗口
    */
    SDL_Window* CreateSdlWindow(NativeWindow_SDL* pParentWindow, const WindowCreateAttributes& createAttributes);

    /** 计算窗口居中的位置
    */
    bool CalculateCenterWindowPos(SDL_Window* pCenterWindow, int32_t& xPos, int32_t& yPos) const;

    /** 检查窗口贴边操作，并给应用层回调
    */
    void CheckWindowSnap(SDL_Window* window);

    /** 显示SDL窗口
    *  macOS平台：在显示窗口的前后修正弹出式窗口的位置，
    *  避免窗口先出现在父窗口左上角，然后再跳转到目标位置
    */
    bool ShowSdlWindow();

    /** 修正弹出式窗口的位置（仅macOS平台有效，其它平台为空实现）
    *  macOS平台：Cocoa在显示、激活带父窗口的弹出式窗口时，会重新排列该窗口，
    *  导致窗口先出现在父窗口左上角，然后再跳转到目标位置，并留下绘制残留；
    *  因此在显示、激活、调整Z-Order之后，按最近一次请求的位置再修正一次窗口位置。
    *  注意：此处只修正窗口位置，不设置窗口大小（SDL设置窗口大小时，
    *  会使用创建窗口时的初始坐标重新定位窗口）
    */
    void AdjustPopupWindowPosition();

    /** 通知父窗口整窗重绘（仅macOS平台有效，其它平台为空实现）
    *  macOS平台：弹出式窗口关闭/隐藏后，系统不会通知父窗口重绘被遮挡的区域，
    *  而父窗口可能只做过局部绘制，会在父窗口上留下残影，因此需要通知父窗口重绘一次
    */
    void RepaintParentWindow();

    /** 通知指定窗口整窗重绘（仅macOS平台有效，其它平台为空实现）
    * @param [in] pWindow 需要重绘的窗口，可以为空
    */
    static void RepaintWindow(NativeWindow_SDL* pWindow);

private:
    /** 判断窗口是否受窗口管理器管理（可用于判定最大化和全屏能力）
    *  以下窗口不受窗口管理器管理，既不能最大化，也不能全屏：
    *  1) SDL 的子窗口(嵌入到父窗口中的窗口)；
    *  2) 弹出窗口(菜单/下拉框/Tooltip)：X11 下为 override-redirect 窗口，Wayland 下为 xdg_popup，
    *     不参与窗口管理器的最小化/最大化/全屏管理；
    *  3) X11 下的工具窗口(WS_EX_TOOLWINDOW)：窗口类型为 _NET_WM_WINDOW_TYPE_UTILITY 且带 WM_TRANSIENT_FOR，
    *     Mutter 等窗口管理器会把它的最小化/最大化/全屏能力全部关闭。
    * @return true表示窗口受窗口管理器管理，可以最大化或全屏
    */
    bool IsWMManagedWindow() const;

    /** 设置窗口ID与窗口指针的关系
    */
    static void SetWindowFromID(SDL_WindowID id, NativeWindow_SDL* pNativeWindow);

    /** 清除窗口ID与窗口指针的关系
    */
    static void ClearWindowFromID(SDL_WindowID id, NativeWindow_SDL* pNativeWindow);

    /** 将SDL的Key 转换成内部的 ModifierKey
    */
    static uint32_t GetModifiers(SDL_Keymod keymod);

    /** 判断指定窗口是否为本窗口所拥有的窗口（沿SDL窗口的Parent链向上查找）
    *   菜单、下拉框、浮层、Toast等弹出窗口以父窗口为Parent，
    *   它们获得焦点时，父窗口只是把焦点让给了自己的子窗口，不属于真正的失活
    * @param [in] pWindow 待判断的SDL窗口
    * @return true表示pWindow的Parent链中包含本窗口
    */
    bool IsOwnedWindow(SDL_Window* pWindow) const;

    /** 窗口真正失活时，把失活状态同步给Parent链上的duilib窗口
    *   弹出窗口(菜单、下拉框、浮层、Toast等)可能是当前持有焦点的窗口，
    *   主窗口此前因"把焦点让给子窗口"而保持激活；若此时不传播，
    *   切换到其它应用后主窗口会残留激活外观
    * @param [in] pNewFocusWindow 新的焦点窗口（可以为nullptr）
    */
    void NotifyParentChainDeactivated(SDL_Window* pNewFocusWindow);

private:
    /** @name 拖拽相关的接口
    * @{ */
    friend class WindowDropTarget;

    /** SDL_EVENT_DROP_BEGIN
    */
    void OnDropBegin();

    /** SDL_EVENT_DROP_POSITION
    * @param [in] pt 客户区坐标
    * @param [out] bHandled 如果返回true表示该事件已经处理，不再转发给界面中的其他UI控件处理
    */
    void OnDropPosition(const UiPoint& pt, bool& bHandled);

    /** SDL_EVENT_DROP_TEXT
    * @param [in] textList 文本内容，容器中每个元素调用代表一行文本
    * @param [out] bHandled 如果返回true表示该事件已经处理，不再转发给界面中的其他UI控件处理
    */
    void OnDropTexts(const std::vector<DString>& textList, const UiPoint& pt, bool& bHandled);

    /** SDL_EVENT_DROP_FILE
    * @param [in] source 拖放源
    * @param [in] fileList 文件路径，容器中每个元素调用代表一个文件
    * @param [out] bHandled 如果返回true表示该事件已经处理，不再转发给界面中的其他UI控件处理
    */
    void OnDropFiles(const DString& source, const std::vector<DString>& fileList, const UiPoint& pt, bool& bHandled);

    /** SDL_EVENT_DROP_COMPLETE 或者 其他导致离开的消息
    */
    void OnDropLeave();

    /** @} */

private:
    /** 窗口指针与SDL窗口ID的映射关系，用于转接消息
    */
    static std::unordered_map<SDL_WindowID, NativeWindow_SDL*> s_windowIDMap;

    /** 接收窗口事件的接口
    */
    INativeWindow* m_pOwner;

    /** SDL窗口
    */
    SDL_Window* m_sdlWindow;

    /** SDL窗口渲染接口
    */
    SDL_Renderer* m_sdlRenderer;

    /** 是否为子窗口
    */
    bool m_bChildWindow;

    /** 窗口已经延迟关闭
    */
    bool m_bCloseing;

    /** 窗口关闭的参数
    */
    int32_t m_closeParam;

    /** 全屏前的窗口标志
    */
    SDL_WindowFlags m_lastWindowFlags;

    /** 窗口是否为全屏状态
    */
    bool m_bFullscreen;

    /** 是否正在退出全屏
    */
    bool m_bFullscreenExiting;

    /** 进入全屏状态时，是否处于最大化状态
    */
    bool m_bFullscreenMaximized;

    /** 窗口大小的最小值（宽度和高度）
    */
    UiSize m_szMinWindow;

    /** 窗口大小的最大值（宽度和高度）
    */
    UiSize m_szMaxWindow;

    /** 窗口的初始化大小和窗口左上角的初始坐标值(Wayland模式下需要使用)
    */
    UiSize m_szInitWindow;
    UiPoint m_ptInitWindow;
    bool m_bInitWindowPosFlag;

    /** 鼠标所在位置
    */
    UiPoint m_ptLastMousePos;

    /** 是否使用系统的标题栏
    */
    bool m_bUseSystemCaption;

    /** 鼠标事件的捕获状态
    */
    bool m_bMouseCapture;

    /** 忽略"失去焦点"通知的截止时间（SDL_GetTicks 计时，0 表示不忽略）
    *   不抢焦点的子窗口（浮层）获得焦点后，本窗口会把焦点重新收回；
    *   此过程中系统可能额外产生一次瞬时的失焦通知（kb=nullptr），需要忽略
    */
    uint64_t m_nIgnoreFocusLostUntil;

    /** 最近一次鼠标命中测试的结果（SDL_HITTEST_* 的值）
    *   用于识别Wayland下"按住标题栏/边框开始交互式移动或缩放"造成的瞬时失焦
    */
    int32_t m_nLastHitTestResult;

    /** 最近一次鼠标离开窗口的时间（SDL_GetTicks 计时，0 表示尚未离开过）
    */
    uint64_t m_nLastMouseLeaveTick;

    /** 最近一次标题栏区域点击的时间（SDL_GetTicks 计时，0 表示无记录）
    */
    uint64_t m_nLastCaptionClickTick;

    /** 最近一次标题栏区域点击的位置（客户区坐标）
    */
    UiPoint m_ptLastCaptionClick;

    /** 标题栏双击检测的定时器ID（0表示未启动，仅Wayland平台使用）
    */
    size_t m_nCaptionPollTimerId;

    /** 标题栏双击检测的定时器取消标志（仅Wayland平台使用）
    */
    std::shared_ptr<WeakFlag> m_captionPollFlag;

    /** 上一次轮询时，鼠标左键是否处于按下状态（仅Wayland平台使用）
    */
    bool m_bCaptionPollButtonDown;

    /** 是否已识别出标题栏双击，等待按键释放后执行最大化/还原
    */
    bool m_bCaptionPendingMaximize;

    /** 轮询期间连续丢失鼠标焦点的次数（用于避免长时间空转）
    */
    uint32_t m_nCaptionFocusLostCount;

    /** 上一次轮询时，鼠标焦点是否在本窗口
    */
    bool m_bCaptionLastFocusOk;

    /** 窗口透明度，该值在Windows平台是UpdateLayeredWindow函数中作为参数使用(BLENDFUNCTION.SourceConstantAlpha)，其他平台功能类似
    */
    uint8_t m_nLayeredWindowAlpha;

    /** 窗口不透明度，该值在Windows平台是SetLayeredWindowAttributes函数中作为参数使用(bAlpha)，其他平台功能类似
    */
    uint8_t m_nLayeredWindowOpacity;

    /** 是否支持拖放操作
    */
    bool m_bEnableDragDrop;

    /** 当前窗口是否显示为模态对话框
    */
    bool m_bFakeModal;

    /** 当前窗口是否显示为模态对话框
    */
    bool m_bDoModal;

    /** 创建窗口时的初始化参数
    */
    WindowCreateParam m_createParam;

    /** 是否启用了SDL透明窗口（SDL_WINDOW_TRANSPARENT）
    *   说明：SDL构建下不使用Windows的 WS_EX_LAYERED 分层窗口属性，
    *         该值仅表示SDL透明窗口的状态，不代表操作系统分层窗口。
    */
    bool m_bIsLayeredWindow;

    /** 创建窗口前，用户是否显式调用过SetLayeredWindow
    *   用于决定创建窗口时 SDL_WINDOW_TRANSPARENT 的优先级：
    *   创建前API设置 > 窗口XML配置 > 默认值（true）
    */
    bool m_bLayeredWindowSetBeforeCreate;

    /** 是否正处于输入法组合输入过程中
    *   SDL 只有一个 SDL_EVENT_TEXT_EDITING 事件，需要靠这个标志区分
    *   「开始组合 / 组合内容更新 / 组合结束」三种状态。
    *   在失去焦点时复位，避免焦点切换后仍停留在组合态。
    */
    bool m_bImeComposing;

    /** 窗口更新的区域（需要绘制，所有更新区域的并集边界）
    */
    UiRect m_rcUpdateRect;

    /** 窗口更新的区域列表（需要绘制，多个不连续的矩形，避免单矩形合并导致重绘面积被放大）
    */
    std::vector<UiRect> m_updateRects;

    /** 更新区域的变更序号：每次新增更新区域时递增
    *   绘制结束后，如果序号发生变化，说明绘制过程中产生了新的更新区域，
    *   此时不能清空更新区域，否则新产生的界面变化会被丢弃
    */
    uint32_t m_nUpdateSeq;

    /** 是否已经向事件队列投递了本窗口的绘制消息
    *   用于避免每次记录更新区域时都遍历事件队列判断（O(1) 代替 O(队列长度)）
    */
    bool m_bPaintMsgQueued;

    /** 拖放的支持
    */
    std::unique_ptr<WindowDropTarget> m_pWindowDropTarget;

    /** 操作系统级别的窗口阴影
    */
    NativeWindowShadowType m_systemShadowType;

    /** 是否启用Wayland下阴影区域的点击穿透
    */
    bool m_bWaylandClickThrough;

    /** 是否有待应用的Wayland输入区域更新（合成器对象尚未就绪时需要重试）
    */
    bool m_bWaylandInputRegionPending;

    /** 上次计算的Wayland输入区域是否为无效状态（用于避免重复输出日志）
    */
    bool m_bWaylandInvalidRegion;

    /** 更新Wayland下阴影区域的输入区域（内部函数，合成器对象尚未就绪时延迟到后续事件中重试）
    */
    void UpdateWaylandInputRegion();
};

/** 定义别名
*/
typedef NativeWindow_SDL NativeWindow;

} // namespace ui

#endif //DUILIB_BUILD_FOR_SDL

#endif // UI_CORE_NATIVE_WINDOW_SDL_H_
