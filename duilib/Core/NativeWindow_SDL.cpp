#include "NativeWindow_SDL.h"
#include "MessageLoop_SDL.h"
#include "VideoDriverUtil_SDL.h"
#include "WaylandWindowHelper_SDL.h"
#include "WindowDropTarget_SDL.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Utils/StringUtil.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/FileUtil.h"
#include "duilib/Utils/PerformanceUtil.h"
#include "duilib/Utils/LogUtil.h"

#ifdef DUILIB_BUILD_FOR_SDL

#include <SDL3/SDL.h>

#if defined DUILIB_BUILD_FOR_MACOS
    #include "SDL_MacOS.h"
#elif defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    #include "SDL_Linux.h"
#elif defined (DUILIB_BUILD_FOR_WIN)
    #include "duilib/Utils/ApiWrapper_Windows.h"
#endif

/** 主动绘制
*/
#define WM_USER_PAINT_MSG (SDL_EVENT_USER + 3)

/** 主动触发窗口的Hover消息
*/
#define WM_USER_HOVER_MSG (SDL_EVENT_USER + 4)

/** 收回父窗口的键盘焦点（用于"不抢焦点"的子窗口意外获得焦点后恢复）
*/
#define WM_USER_RESTORE_FOCUS_MSG (SDL_EVENT_USER + 5)

namespace ui {

namespace {
    /** WS_EX_LAYERED 的原始值：SDL构建下不使用该样式，仅用于从窗口创建参数中清除，避免误用
    */
    constexpr uint32_t kExStyleLayered = 0x00080000L;
}

/** 获取窗口在屏幕坐标系中的位置
*   Wayland下SDL弹出窗口(xdg_popup)需要沿父窗口链累加偏移量，
*   由WaylandWindowHelper实现；其它平台直接使用SDL接口获取
*   @return 返回false表示无法获取窗口位置
*/
static bool GetWindowPositionInScreen(SDL_Window* pWindow, int32_t& nXPos, int32_t& nYPos)
{
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    return WaylandWindowHelper::GetWindowPositionInScreen(pWindow, nXPos, nYPos);
#else
    nXPos = 0;
    nYPos = 0;
    return SDL_GetWindowPosition(pWindow, &nXPos, &nYPos);
#endif
}

//窗口指针与SDL窗口ID的映射关系，用于转接消息
std::unordered_map<SDL_WindowID, NativeWindow_SDL*> NativeWindow_SDL::s_windowIDMap;

void NativeWindow_SDL::SetWindowFromID(SDL_WindowID id, NativeWindow_SDL* pNativeWindow)
{
    ASSERT(id != 0);
    if (id == 0) {
        return;
    }
    ASSERT(pNativeWindow != nullptr);
    if (pNativeWindow == nullptr) {
        return;
    }
    ASSERT(pNativeWindow->m_sdlWindow != nullptr);
    if (pNativeWindow->m_sdlWindow == nullptr) {
        return;
    }
    ASSERT(SDL_GetWindowFromID(id) == pNativeWindow->m_sdlWindow);
    if (SDL_GetWindowFromID(id) != pNativeWindow->m_sdlWindow) {
        return;
    }
    s_windowIDMap[id] = pNativeWindow;
}

void NativeWindow_SDL::ClearWindowFromID(SDL_WindowID id, NativeWindow_SDL* pNativeWindow)
{
    ASSERT(id != 0);
    NativeWindow_SDL* pOldNativeWindow = nullptr;
    auto iter = s_windowIDMap.find(id);
    if (iter != s_windowIDMap.end()) {
        pOldNativeWindow = iter->second;
        s_windowIDMap.erase(iter);
    }
    if (pNativeWindow != nullptr) {
        ASSERT_UNUSED_VARIABLE(pNativeWindow == pOldNativeWindow);
    }
}

uint32_t NativeWindow_SDL::GetModifiers(SDL_Keymod keymod)
{
    uint32_t modifierKey = 0;
    if (keymod & SDL_KMOD_CTRL) {
        modifierKey |= ModifierKey::kControl;
    }
    if (keymod & SDL_KMOD_SHIFT) {
        modifierKey |= ModifierKey::kShift;
    }
    if (keymod & SDL_KMOD_ALT) {
        modifierKey |= ModifierKey::kAlt;
    }
    if (keymod & SDL_KMOD_GUI) {
        modifierKey |= ModifierKey::kWin;
    }
    return modifierKey;
}

NativeWindow_SDL* NativeWindow_SDL::GetWindowFromID(SDL_WindowID id)
{
    ASSERT(id != 0);
    auto iter = s_windowIDMap.find(id);
    if (iter != s_windowIDMap.end()) {
        return iter->second;
    }
    return nullptr;
}

uint32_t NativeWindow_SDL::GetHoverMsgId()
{
    return WM_USER_HOVER_MSG;
}

SDL_WindowID NativeWindow_SDL::GetWindowIdFromEvent(const SDL_Event& sdlEvent)
{
    SDL_Window* sdlWindow = SDL_GetWindowFromEvent(&sdlEvent);
    if (sdlWindow != nullptr) {
        //优先使用SDL的API获取窗口ID
        return SDL_GetWindowID(sdlWindow);
    }

    if ((sdlEvent.type >= SDL_EVENT_WINDOW_FIRST) && (sdlEvent.type <= SDL_EVENT_WINDOW_LAST)) {
        //窗口事件
        return sdlEvent.window.windowID;
    }

    SDL_WindowID windowID = 0;
    switch (sdlEvent.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        //键盘事件
        windowID = sdlEvent.key.windowID;
        break;
    case SDL_EVENT_TEXT_EDITING:
        //键盘事件
        windowID = sdlEvent.edit.windowID;
        break;
    case SDL_EVENT_TEXT_INPUT:
        //键盘事件
        windowID = sdlEvent.text.windowID;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        //鼠标事件
        windowID = sdlEvent.motion.windowID;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        //鼠标事件
        windowID = sdlEvent.button.windowID;
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        //鼠标事件
        windowID = sdlEvent.wheel.windowID;
        break;
    case SDL_EVENT_DROP_BEGIN:
    case SDL_EVENT_DROP_POSITION:
    case SDL_EVENT_DROP_TEXT:
    case SDL_EVENT_DROP_FILE:
    case SDL_EVENT_DROP_COMPLETE:
        //拖放事件
        windowID = sdlEvent.drop.windowID;
        break;
    default:
        if ((sdlEvent.type > SDL_EVENT_USER) && (sdlEvent.type < SDL_EVENT_LAST)) {
            //用户自定义消息
            windowID = sdlEvent.user.windowID;
        }
        break;
    }

    return windowID;
}

/** 绘制的辅助类
*/
class NativeWindowRenderPaint :
    public IRenderPaint
{
public:
    NativeWindow_SDL* m_pNativeWindow = nullptr;
    INativeWindow* m_pOwner = nullptr;
    NativeMsg m_nativeMsg;
    bool m_bHandled = false;
    bool m_bPresentOnly = false;

public:
    /** 通过回调接口，完成绘制
    * @param [in] rcPaint 需要绘制的区域（客户区坐标）
    */
    virtual bool DoPaint(const UiRect& rcPaint) override
    {
        if (m_pOwner != nullptr) {
            m_pOwner->OnNativePaintMsg(rcPaint, m_nativeMsg, m_bHandled);
            return true;
        }
        return false;
    }

    /** 是否只需要重新提交后备缓冲内容（不重新绘制界面）
    */
    virtual bool IsPresentOnly() const override
    {
        return m_bPresentOnly;
    }

    /** 回调接口，获取当前窗口的透明度值
    */
    virtual uint8_t GetLayeredWindowAlpha() override
    {
        return m_pNativeWindow->GetLayeredWindowAlpha();
    }

    /** 获取界面需要绘制的区域，以实现局部绘制
    * @param [out] rcUpdate 返回需要绘制的区域矩形范围
    * @return 返回true表示支持局部绘制，返回false表示不支持局部绘制
    */
    virtual bool GetUpdateRect(UiRect& rcUpdate) const override
    {
        rcUpdate = m_pNativeWindow->GetUpdateRect();
        return !rcUpdate.IsEmpty();
    }

    /** 获取界面需要绘制的区域列表（多个不连续的脏矩形），以实现更精细的局部绘制
    * @param [out] rcUpdateList 返回需要绘制的矩形列表
    * @return 返回true表示支持局部绘制，返回false表示不支持局部绘制
    */
    virtual bool GetUpdateRects(std::vector<UiRect>& rcUpdateList) const override
    {
        rcUpdateList = m_pNativeWindow->GetUpdateRects();
        return !rcUpdateList.empty();
    }
};

void NativeWindow_SDL::CheckWindowSnap(SDL_Window* window)
{
    if (IsUseSystemCaption() || IsSystemShadowEnabled()) {
        //使用系统标题栏或者系统阴影时，不需要执行自己实现的snap功能
        return;
    }
    // 检查窗口是否最大化或最小化
    if ((window == nullptr) || IsChildWindow()) {
        return;
    }
    SDL_WindowFlags flags = SDL_GetWindowFlags(window);
    if ((flags & SDL_WINDOW_MAXIMIZED) || (flags & SDL_WINDOW_MINIMIZED) || (flags & SDL_WINDOW_FULLSCREEN) ) {
        return;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (IsVideoDriverWayland()) {
        //Wayland协议不允许客户端获取窗口的真实位置(SDL_GetWindowPosition返回的是无效值，
        //通常是0,0)，无法进行贴边检测：否则窗口会被误判为贴边，导致贴边那一侧的阴影不显示
        if (m_pOwner != nullptr) {
            m_pOwner->OnNativeWindowPosSnapped(false, false, false, false);
        }
        return;
    }
#endif

    // 获取窗口所在显示器信息
    SDL_DisplayID displayID = SDL_GetDisplayForWindow(window);
    SDL_Rect displayBounds;
    SDL_GetDisplayUsableBounds(displayID, &displayBounds);

    // 获取DPI信息
    float fDisplayContentScale = SDL_GetDisplayContentScale(displayID);
    if (fDisplayContentScale < 1.0f) {
        fDisplayContentScale = 1.0f;
    }
    const int snapThreshold = static_cast<int>(3 * fDisplayContentScale + 0.5f);

    // 获取窗口位置和大小
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    if (!SDL_GetWindowPosition(window, &x, &y)) {
        return;
    }
    if (!SDL_GetWindowSize(window, &w, &h)) {
        return;
    }

    // 贴边检测逻辑
    bool bLeftSnap = (std::abs(x - displayBounds.x) < snapThreshold);
    bool bRightSnap = (std::abs((x + w) - (displayBounds.x + displayBounds.w)) < snapThreshold);
    bool bTopSnap = (std::abs(y - displayBounds.y) < snapThreshold);
    bool bBottomSnap = (std::abs((y + h) - (displayBounds.y + displayBounds.h)) < snapThreshold);

    // 调用回调函数通知贴边状态
    if (m_pOwner != nullptr) {
        m_pOwner->OnNativeWindowPosSnapped(bLeftSnap, bRightSnap, bTopSnap, bBottomSnap);
    }
}

namespace {
    /** 判断SDL事件是否为鼠标输入事件
    */
    bool IsSDLMouseInputEvent(uint32_t eventType)
    {
        return (eventType == SDL_EVENT_MOUSE_MOTION) ||
               (eventType == SDL_EVENT_MOUSE_BUTTON_DOWN) ||
               (eventType == SDL_EVENT_MOUSE_BUTTON_UP) ||
               (eventType == SDL_EVENT_MOUSE_WHEEL);
    }

    /** 获取鼠标事件在窗口内的坐标（窗口坐标系）
    */
    UiPoint GetSDLMouseEventPoint(const SDL_Event& sdlEvent)
    {
        UiPoint pt;
        if (sdlEvent.type == SDL_EVENT_MOUSE_MOTION) {
            pt.x = (int32_t)sdlEvent.motion.x;
            pt.y = (int32_t)sdlEvent.motion.y;
        }
        else if ((sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN) || (sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_UP)) {
            pt.x = (int32_t)sdlEvent.button.x;
            pt.y = (int32_t)sdlEvent.button.y;
        }
        else {
            pt.x = (int32_t)sdlEvent.wheel.mouse_x;
            pt.y = (int32_t)sdlEvent.wheel.mouse_y;
        }
        return pt;
    }

    /** 将鼠标事件的坐标平移到目标窗口，并更新其窗口ID
    */
    void OffsetSDLMouseEvent(SDL_Event& sdlEvent, SDL_WindowID targetWindowID, int nOffsetX, int nOffsetY)
    {
        if (sdlEvent.type == SDL_EVENT_MOUSE_MOTION) {
            sdlEvent.motion.windowID = targetWindowID;
            sdlEvent.motion.x += (float)nOffsetX;
            sdlEvent.motion.y += (float)nOffsetY;
        }
        else if ((sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN) || (sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_UP)) {
            sdlEvent.button.windowID = targetWindowID;
            sdlEvent.button.x += (float)nOffsetX;
            sdlEvent.button.y += (float)nOffsetY;
        }
        else if (sdlEvent.type == SDL_EVENT_MOUSE_WHEEL) {
            sdlEvent.wheel.windowID = targetWindowID;
            sdlEvent.wheel.mouse_x += (float)nOffsetX;
            sdlEvent.wheel.mouse_y += (float)nOffsetY;
        }
    }
}

bool NativeWindow_SDL::OnSDLWindowEvent(const SDL_Event& sdlEvent)
{
    INativeWindow* pOwner = m_pOwner;
    ASSERT(pOwner != nullptr);
    if (pOwner == nullptr) {
        return false;
    }
    //接口的生命周期标志
    std::weak_ptr<WeakFlag> ownerFlag = pOwner->GetWeakFlag();

    //Wayland下：如果有待应用的阴影输入区域更新，先尝试应用(等待wl_compositor对象就绪)
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE) && defined (DUILIB_HAS_WAYLAND_CLIENT)
    if (m_bWaylandInputRegionPending) {
        UpdateWaylandInputRegion();
    }
#endif

    //窗口的某些区域（例如浮层窗口的阴影区域）不接收鼠标消息：
    //将这些区域上的鼠标消息转发给父窗口处理，与Windows平台命中测试的"穿透"效果一致
    if (IsSDLMouseInputEvent(sdlEvent.type) && (m_sdlWindow != nullptr)) {
        UiPoint pt = GetSDLMouseEventPoint(sdlEvent);
        pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
        if (pOwner->OnNativeIsHitTestTransparent(pt)) {
            SDL_Window* pParentWindow = SDL_GetWindowParent(m_sdlWindow);
            if (pParentWindow != nullptr) {
                NativeWindow_SDL* pParentNative = GetWindowFromID(SDL_GetWindowID(pParentWindow));
                if (pParentNative != nullptr) {
                    int nThisX = 0;
                    int nThisY = 0;
                    int nParentX = 0;
                    int nParentY = 0;
                    //父窗口可能是多级弹出窗口，需要与本窗口使用相同的屏幕坐标语义，
                    //这样两者的差值才是本窗口相对父窗口的偏移量
                    GetWindowPositionInScreen(m_sdlWindow, nThisX, nThisY);
                    GetWindowPositionInScreen(pParentWindow, nParentX, nParentY);
                    SDL_Event newEvent = sdlEvent;
                    OffsetSDLMouseEvent(newEvent, SDL_GetWindowID(pParentWindow),
                                        nThisX - nParentX, nThisY - nParentY);
                    return pParentNative->OnSDLWindowEvent(newEvent);
                }
            }
            //无法转发时，不处理该消息
            return true;
        }
    }

    //消息首先转给过滤器(全部消息)
    bool bHandled = false;
    LRESULT lResult = pOwner->OnNativeWindowMessage(sdlEvent.type, (WPARAM)&sdlEvent, 0, bHandled);
    if (bHandled || ownerFlag.expired()) {
        return true;
    }

    if (sdlEvent.type != SDL_EVENT_WINDOW_DESTROYED) {
        if (m_sdlWindow == nullptr) {
            return false;
        }
    }

    //派发消息到处理函数
    switch (sdlEvent.type) {
    case SDL_EVENT_WINDOW_SHOWN:
        {
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
            if (IsChildWindow() && WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
                //Wayland下子窗口的xdg_popup会因合成器的dismiss/重建产生隐藏/显示事件，
                //这不是逻辑上的可见性变化(子窗口的可见性由父窗口的布局决定)，忽略该事件，
                //避免duilib把子窗口标记为不可见后，布局不再更新其位置和尺寸
                bHandled = true;
                lResult = 0;
                break;
            }
#endif
            lResult = pOwner->OnNativeShowWindowMsg(true, NativeMsg(SDL_EVENT_WINDOW_SHOWN, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_WINDOW_HIDDEN:
        {
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
            if (IsChildWindow() && WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
                //Wayland下子窗口的xdg_popup会因合成器的dismiss/重建产生隐藏/显示事件，
                //这不是逻辑上的可见性变化，忽略该事件(原因同上)
                bHandled = true;
                lResult = 0;
                break;
            }
#endif
            lResult = pOwner->OnNativeShowWindowMsg(false, NativeMsg(SDL_EVENT_WINDOW_HIDDEN, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_WINDOW_RESIZED:
        {
            //窗口大小改变
            WindowSizeType sizeType = WindowSizeType::kSIZE_RESTORED;
            SDL_WindowFlags nFlags = SDL_GetWindowFlags(m_sdlWindow);
            if (nFlags & SDL_WINDOW_FULLSCREEN) {
                sizeType = WindowSizeType::kSIZE_MAXIMIZED;
            }
            else if (nFlags & SDL_WINDOW_MAXIMIZED) {
                sizeType = WindowSizeType::kSIZE_MAXIMIZED;
            }
            else if (nFlags & SDL_WINDOW_MINIMIZED) {
                sizeType = WindowSizeType::kSIZE_MINIMIZED;
            }
            UiSize newWindowSize;
            newWindowSize.cx = sdlEvent.window.data1;
            newWindowSize.cy = sdlEvent.window.data2;
            lResult = pOwner->OnNativeSizeMsg(sizeType, newWindowSize, NativeMsg(SDL_EVENT_WINDOW_RESIZED, 0, 0), bHandled);
            if (!ownerFlag.expired()) {
                CheckWindowSnap(m_sdlWindow);
            }            
        }
        break;
    case SDL_EVENT_WINDOW_MINIMIZED:
        {
            //窗口最小化
            WindowSizeType sizeType = WindowSizeType::kSIZE_MINIMIZED;
            UiSize newWindowSize;
            SDL_GetWindowSize(m_sdlWindow, &newWindowSize.cx, &newWindowSize.cy);            
            lResult = pOwner->OnNativeSizeMsg(sizeType, newWindowSize, NativeMsg(SDL_EVENT_WINDOW_MINIMIZED, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_WINDOW_MAXIMIZED:
        {
            //窗口最大化
            WindowSizeType sizeType = WindowSizeType::kSIZE_MAXIMIZED;
            UiSize newWindowSize;
            SDL_GetWindowSize(m_sdlWindow, &newWindowSize.cx, &newWindowSize.cy);
            lResult = pOwner->OnNativeSizeMsg(sizeType, newWindowSize, NativeMsg(SDL_EVENT_WINDOW_MAXIMIZED, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_WINDOW_RESTORED:
        {
            //窗口还原
            WindowSizeType sizeType = WindowSizeType::kSIZE_RESTORED;
            UiSize newWindowSize;
            SDL_GetWindowSize(m_sdlWindow, &newWindowSize.cx, &newWindowSize.cy);
            lResult = pOwner->OnNativeSizeMsg(sizeType, newWindowSize, NativeMsg(SDL_EVENT_WINDOW_RESTORED, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        {
            //窗口显示的DPI变化, 触发DPI发生变化的事件
            float fNewDisplayScale = SDL_GetWindowDisplayScale(m_sdlWindow);
            float fNewPixelDensity = SDL_GetWindowPixelDensity(m_sdlWindow);
#ifdef DUILIB_HDPI_TEST_PIXEL_DENSITY
            //TEST ONLY
            fNewPixelDensity = DUILIB_HDPI_TEST_PIXEL_DENSITY;
#endif
            uint32_t nOldDisplayScale = pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
            pOwner->OnNativeProcessDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
            uint32_t nNewDisplayScale = pOwner->OnNativeGetDpi().GetDisplayScaleFactor();

            if (!ownerFlag.expired() && (nOldDisplayScale != nNewDisplayScale)) {
                //界面显示比例发生了变化
                m_ptLastMousePos = pOwner->OnNativeGetDpi().GetScalePoint(m_ptLastMousePos, nOldDisplayScale);

                //需要按DPI比例调整窗口大小，避免界面显示比例失衡
                if ((nNewDisplayScale != 0) && (nOldDisplayScale != 0)) {
                    int w = 0;
                    int h = 0;
                    if (SDL_GetWindowSize(m_sdlWindow, &w, &h)) {
                        w = pOwner->OnNativeGetDpi().MulDiv(w, (int)nNewDisplayScale, (int)nOldDisplayScale);
                        h = pOwner->OnNativeGetDpi().MulDiv(h, (int)nNewDisplayScale, (int)nOldDisplayScale);
                        SDL_SetWindowSize(m_sdlWindow, w, h);
                    }
                }
            }
            if (!ownerFlag.expired()) {
                pOwner->OnNativeDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
            }
        }
        break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        {
            if (GlobalManager::Instance().Dpi().IsPixelDensityEnabled()) {
                //窗口像素密度发生变化, 触发DPI发生变化的事件
                float fNewDisplayScale = SDL_GetWindowDisplayScale(m_sdlWindow);
                float fNewPixelDensity = SDL_GetWindowPixelDensity(m_sdlWindow);
#ifdef DUILIB_HDPI_TEST_PIXEL_DENSITY
                //TEST ONLY
                fNewPixelDensity = DUILIB_HDPI_TEST_PIXEL_DENSITY;
#endif
                uint32_t nOldDisplayScale = pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
                pOwner->OnNativeProcessDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
                if (!ownerFlag.expired() && (nOldDisplayScale != pOwner->OnNativeGetDpi().GetDisplayScaleFactor())) {
                    m_ptLastMousePos = pOwner->OnNativeGetDpi().GetScalePoint(m_ptLastMousePos, nOldDisplayScale);
                }                
                if (!ownerFlag.expired()) {
                    pOwner->OnNativeDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
                }
            }
        }
        break;
    case SDL_EVENT_WINDOW_MOVED:
        {
            //窗口移动
            UiPoint ptTopLeft;
            ptTopLeft.x = sdlEvent.window.data1;
            ptTopLeft.y = sdlEvent.window.data2;
            lResult = pOwner->OnNativeMoveMsg(ptTopLeft, NativeMsg(SDL_EVENT_WINDOW_MOVED, 0, 0), bHandled);
            if (!ownerFlag.expired()) {
                CheckWindowSnap(m_sdlWindow);
            }
        }
        break;
    case SDL_EVENT_WINDOW_EXPOSED:
        //异步窗口绘制消息: 系统发生的消息已经进行了同步绘制，此处不重新绘制
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
        if (!m_bInitWindowPosFlag) {
            m_bInitWindowPosFlag = true;
            if (IsVideoDriverWayland()) {
                uint32_t uFlags = WindowPosFlags::kSWP_NOZORDER;
                if ((m_ptInitWindow.x == kCW_USEDEFAULT) || (m_ptInitWindow.y == kCW_USEDEFAULT)) {
                    uFlags |= WindowPosFlags::kSWP_NOMOVE;
                }
                SetWindowPos(nullptr, InsertAfterFlag::kHWND_DEFAULT,
                             m_ptInitWindow.x, m_ptInitWindow.y,
                             m_szInitWindow.cx, m_szInitWindow.cy,
                             uFlags);
            }
        }
#endif
        break;
    case WM_USER_PAINT_MSG:
        //主动发起的窗口绘制消息
        //先清除"绘制消息已投递"的标记：绘制过程中若产生新的更新区域，会重新投递绘制消息，
        //否则这些新的更新区域要等到下一个事件才会被绘制
        m_bPaintMsgQueued = false;
        PaintWindow(false);
        break;
    case WM_USER_HOVER_MSG:
        //主动触发的Hover消息
        {
            UiPoint pt;
            GetCursorPos(pt);
            ScreenToClient(pt);
            lResult = pOwner->OnNativeMouseHoverMsg(pt, 0, NativeMsg(WM_USER_HOVER_MSG, 0, 0), bHandled);
        }
        break;
    case WM_USER_RESTORE_FOCUS_MSG:
        //收回键盘焦点（用于"不抢焦点"的子窗口意外获得焦点后恢复父窗口的焦点）
        {
#if defined (DUILIB_BUILD_FOR_WIN)
            HWND hWnd = GetHWND();
            if (hWnd != nullptr) {
                //父窗口可能被"不抢焦点"的子窗口抢走了前台状态，需要一并恢复
                if (::GetForegroundWindow() != hWnd) {
                    ::SetForegroundWindow(hWnd);
                }
                ::SetFocus(hWnd);
            }
#else
            SDL_RaiseWindow(m_sdlWindow);
#endif
        }
        break;
    case SDL_EVENT_WINDOW_MOUSE_ENTER:
        //不需要处理，Windows没有这个消息
        break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        {
            //鼠标离开窗口
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
            //记录离开时间：Wayland下按住标题栏/边框开始交互式移动或缩放时，
            //合成器会让鼠标离开窗口并清空键盘焦点，需要据此识别并忽略该次失焦
            m_nLastMouseLeaveTick = SDL_GetTicks();
#endif
            lResult = pOwner->OnNativeMouseLeaveMsg(NativeMsg(SDL_EVENT_WINDOW_MOUSE_LEAVE, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        {
            UiPoint pt;
            pt.x = (int32_t)sdlEvent.motion.x;
            pt.y = (int32_t)sdlEvent.motion.y;
            pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
            uint32_t modifierKey = GetModifiers(SDL_GetModState());
            lResult = pOwner->OnNativeMouseMoveMsg(pt, modifierKey, false, NativeMsg(SDL_EVENT_MOUSE_MOTION, 0, 0), bHandled);

            //由于SDL没有WM_SETCURSOR消息，在鼠标移动的时候，触发设置光标消息
            if (!ownerFlag.expired()) {
                bool bNativeHandled = false;
                pOwner->OnNativeSetCursorMsg(NativeMsg(SDL_EVENT_MOUSE_MOTION, 0, 0), bNativeHandled);
            }
#if !defined (DUILIB_BUILD_FOR_WIN)
            //SDL的命中测试会吞掉标题栏的按下与抬起事件（Windows由系统处理双击）：
            //鼠标悬停在标题栏时启动定时器轮询鼠标按键状态，用于识别标题栏双击
            if (!ownerFlag.expired()) {
                if (IsPtInCaptionBar(pt)) {
                    StartCaptionPoll();
                }
                else if (!m_bCaptionPollButtonDown) {
                    StopCaptionPoll();
                }
            }
#endif
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        {
#ifdef DUILIB_BUILD_FOR_WIN
            #define WHEEL_DELTA     120
#else
            //TODO: 确认其他平台应该时什么值
            #define WHEEL_DELTA     120
#endif
            int32_t wheelDelta = (int32_t)(sdlEvent.wheel.y * WHEEL_DELTA);
            pOwner->OnNativeGetDpi().WindowSizeToClientSize(wheelDelta);
            UiPoint pt;
            pt.x = (int32_t)sdlEvent.wheel.mouse_x;
            pt.y = (int32_t)sdlEvent.wheel.mouse_y;
            pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
            uint32_t modifierKey = GetModifiers(SDL_GetModState());
            lResult = pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_WHEEL, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        {
            UiPoint pt;
            pt.x = (int32_t)sdlEvent.button.x;
            pt.y = (int32_t)sdlEvent.button.y;
            pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);

#if defined (DUILIB_BUILD_FOR_MACOS)
            //MacOS平台：当存在CEF子窗口时，先点击页面，然后再点击主界面，此时SDL给出的pt值不正确，所以进行修正
            UiPoint mousePt;
            GetCursorPos(mousePt);
            ScreenToClient(mousePt);
            if ((mousePt.x != pt.x) || (mousePt.y != pt.y)) {
                pt.x = mousePt.x;
                pt.y = mousePt.y;
            }
#endif

            uint32_t modifierKey = GetModifiers(SDL_GetModState());
            if (sdlEvent.button.button == SDL_BUTTON_LEFT) {
                //鼠标左键
                lResult = pOwner->OnNativeMouseLButtonDownMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_DOWN, 0, 0), bHandled);
            }
            else if (sdlEvent.button.button == SDL_BUTTON_RIGHT) {
                //鼠标右键
                lResult = pOwner->OnNativeMouseRButtonDownMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_DOWN, 0, 0), bHandled);
            }
            else if (sdlEvent.button.button == SDL_BUTTON_MIDDLE) {
                //鼠标中键
                lResult = pOwner->OnNativeMouseMButtonDownMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_DOWN, 0, 0), bHandled);
            }
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            UiPoint pt;
            pt.x = (int32_t)sdlEvent.button.x;
            pt.y = (int32_t)sdlEvent.button.y;
            pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
            uint32_t modifierKey = GetModifiers(SDL_GetModState());
            bool bDoubleClick = (sdlEvent.button.clicks == 2) ? true : false;//是否为双击
            if (sdlEvent.button.button == SDL_BUTTON_LEFT) {
                //鼠标左键: 先触发左键弹起消息，然后再触发左键双击消息，避免左键弹起消息丢失的现象
                lResult = pOwner->OnNativeMouseLButtonUpMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_UP, 0, 0), bHandled);
                if (!bHandled && bDoubleClick && !ownerFlag.expired()) {
                    lResult = pOwner->OnNativeMouseLButtonDbClickMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_UP, 0, 0), bHandled);
                }
            }
            else if (sdlEvent.button.button == SDL_BUTTON_RIGHT) {
                //鼠标右键: 先触发右键弹起消息，然后再触发右键双击消息，避免右键弹起消息丢失的现象
                lResult = pOwner->OnNativeMouseRButtonUpMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_UP, 0, 0), bHandled);
                if (!bHandled && !ownerFlag.expired() && (sdlEvent.button.clicks == 1)) {
                    //模拟Windows，触发一次Context Menu事件
                    bool bMenuHandled = false;
                    pOwner->OnNativeContextMenuMsg(pt, NativeMsg(0, 0, 0), bMenuHandled);
                }
                if (!bHandled && bDoubleClick && !ownerFlag.expired()) {
                    lResult = pOwner->OnNativeMouseRButtonDbClickMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_UP, 0, 0), bHandled);
                }
            }
            else if (sdlEvent.button.button == SDL_BUTTON_MIDDLE) {
                //鼠标中键: 先触发中键弹起消息，然后再触发中键双击消息，避免中键弹起消息丢失的现象
                lResult = pOwner->OnNativeMouseMButtonUpMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_UP, 0, 0), bHandled);
                if (!bHandled && bDoubleClick && !ownerFlag.expired()) {
                    lResult = pOwner->OnNativeMouseMButtonDbClickMsg(pt, modifierKey, NativeMsg(SDL_EVENT_MOUSE_BUTTON_UP, 0, 0), bHandled);
                }
            }
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        {
            if (!IsWindowNoActivate()) {
                //上报窗口激活状态（与键盘焦点逻辑并行，互不替代）
                bool bActivateHandled = false;
                pOwner->OnNativeActivateMsg(true, NativeMsg(SDL_EVENT_WINDOW_FOCUS_GAINED, 0, 0), bActivateHandled);
                if (ownerFlag.expired()) {
                    return true;
                }
            }
            if (!IsWindowNoActivate()) {
                //应用从其它程序切回时，系统可能把键盘焦点给到父窗口；
                //若本窗口有可见的模态子窗口（显示模态子窗口时，父窗口会被系统禁用），
                //把焦点转给模态子窗口，否则禁用的父窗口成为前台窗口，整个界面无法操作
                NativeWindow_SDL* pModalChild = GetVisibleModalChildWindow();
                if ((pModalChild != nullptr) && pModalChild->SetWindowForeground()) {
                    break;
                }
                if (ownerFlag.expired()) {
                    //窗口在激活回调中被销毁，不能再访问成员
                    return true;
                }
            }
            //获取键盘输入焦点
            INativeWindow* pLostFocusWindow = nullptr;//此参数得不到（目前无影响，代码中目前没有使用这个参数的）
            if (IsWindowNoActivate()) {
                //"不抢焦点"的窗口（浮层、弹出层等）不持有键盘焦点：
                //SDL 在鼠标点击此类窗口时仍会把键盘焦点移到这个窗口，这里把焦点还给父窗口，
                //避免父窗口（例如地址栏所在的窗口）误判为失去焦点而提前关闭浮层、中断编辑框输入
                SDL_Window* pParentWindow = SDL_GetWindowParent(m_sdlWindow);
                if (pParentWindow != nullptr) {
                    NativeWindow_SDL* pParentNative = GetWindowFromID(SDL_GetWindowID(pParentWindow));
                    if (pParentNative != nullptr) {
                        //焦点收回过程中系统可能额外产生一次瞬时的失焦通知，通知父窗口忽略
                        pParentNative->m_nIgnoreFocusLostUntil = SDL_GetTicks() + 300;
                        //延后到当前事件批次处理完再收回焦点：SDL 在本次鼠标点击过程中还可能
                        //再次把键盘焦点设置到本窗口，同步收回会被覆盖而失效
                        pParentNative->PostMsg(WM_USER_RESTORE_FOCUS_MSG, 0, 0);
                    }
                }
                break;
            }
            if (ownerFlag.expired()) {
                //窗口在激活回调中被销毁，不能再访问成员
                return true;
            }
            //正常获得焦点：清除"忽略失焦通知"的标记
            m_nIgnoreFocusLostUntil = 0;
            //注意：不能在这里清除缓存的命中测试结果：
            //点击未激活窗口的标题栏时，顺序是"获得焦点 -> 鼠标离开 -> 失焦"，
            //若此时清除了命中测试结果，后面的失焦就无法识别为"交互式移动"而被误判
            m_nLastMouseLeaveTick = 0;
            lResult = pOwner->OnNativeSetFocusMsg(pLostFocusWindow, NativeMsg(SDL_EVENT_WINDOW_FOCUS_GAINED, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        {
            if (!IsWindowNoActivate() && (m_nIgnoreFocusLostUntil != 0) &&
                (SDL_GetTicks() < m_nIgnoreFocusLostUntil) && (SDL_GetKeyboardFocus() == nullptr)) {
                //不抢焦点的子窗口（浮层）获得焦点后，本窗口会把焦点重新收回：
                //该过程中系统可能额外产生瞬时的"失焦且无新焦点窗口"的通知，
                //此时窗口仍处于前台，不属于真正的焦点转移，忽略该通知（否则输入框会失焦、
                //浮层被提前关闭）。该标记在窗口重新获得焦点时清除，或者超时后自动失效
                break;
            }
            m_nIgnoreFocusLostUntil = 0;
            //新的焦点窗口：用于判断本次焦点转移是否属于"失去激活"
            SDL_Window* pNewFocusWindow = SDL_GetKeyboardFocus();
            //焦点转移给自己所拥有的弹出窗口(菜单、下拉框、浮层、Toast等)时，
            //本窗口只是把焦点让给了自己的子窗口，不属于真正的"失去激活"
            //Wayland下，按住标题栏或窗口边框时，合成器会开始交互式移动/缩放：
            //此过程中合成器会让鼠标离开窗口并清空键盘焦点(产生一次"鼠标离开 + 失焦"的通知)，
            //但窗口并未真正失去激活(松开鼠标后会立即恢复)。
            //依据"失焦时鼠标刚离开窗口"且"鼠标最后位于标题栏/边框"来识别这种情况，忽略此次失活通知
            bool bIgnoreDeactivate = false;
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
            if (IsVideoDriverWayland() && (pNewFocusWindow == nullptr) &&
                (m_nLastMouseLeaveTick != 0) && ((SDL_GetTicks() - m_nLastMouseLeaveTick) <= 100) &&
                ((m_nLastHitTestResult == SDL_HITTEST_DRAGGABLE) ||
                 ((m_nLastHitTestResult >= SDL_HITTEST_RESIZE_TOPLEFT) && (m_nLastHitTestResult <= SDL_HITTEST_RESIZE_LEFT)))) {
                bIgnoreDeactivate = true;
                //只忽略一次，避免后续真正的失活被误判
                m_nLastHitTestResult = SDL_HITTEST_NORMAL;
                m_nLastMouseLeaveTick = 0;
            }
#endif
            const bool bRealDeactivate = !IsOwnedWindow(pNewFocusWindow) && !bIgnoreDeactivate;
            if (bRealDeactivate) {
                //真正失活：通知Parent链上的窗口同步更新激活状态
                NotifyParentChainDeactivated(pNewFocusWindow);
                if (ownerFlag.expired()) {
                    //窗口在失活回调中被销毁，不能再访问成员
                    return true;
                }
            }
            if (!IsWindowNoActivate()) {
                //真正的失活才上报；否则避免主窗口标题栏、边框等错误地切换为非激活外观
                if (bRealDeactivate) {
                    //上报窗口失去激活（与键盘焦点逻辑并行，互不替代）
                    bool bActivateHandled = false;
                    pOwner->OnNativeActivateMsg(false, NativeMsg(SDL_EVENT_WINDOW_FOCUS_LOST, 0, 0), bActivateHandled);
                    if (ownerFlag.expired()) {
                        return true;
                    }
                }
            }
            //失去焦点时结束输入法组合态，否则焦点切换后会一直停留在「组合中」，
            //导致下次输入时不再触发 kEventImeStartComposition。
            //注意必须派发 EndComposition 通知焦点控件：否则控件侧的组合态标志
            //（如 RichEdit2::m_bIsComposition）会停留在 true，重新获得焦点后文本光标不再显示。
            if (m_bImeComposing) {
                m_bImeComposing = false;
                pOwner->OnNativeImeEndCompositionMsg(
                    NativeMsg(SDL_EVENT_WINDOW_FOCUS_LOST, 0, 0), bHandled);
                //派发给用户回调后，窗口可能已被销毁，需要检查接口生命周期标志
                if (ownerFlag.expired()) {
                    return true;
                }
            }
            INativeWindow* pSetFocusWindow = nullptr;//此参数得不到，只能间接获取（这个参数代码中使用的较多，需要获取到）
            SDL_Window* pKeyboardFocus = SDL_GetKeyboardFocus();
            if (pKeyboardFocus != nullptr) {
                SDL_WindowID id = SDL_GetWindowID(pKeyboardFocus);
                if (id != 0) {
                    NativeWindow_SDL* pNativeWindow = GetWindowFromID(id);
                    if ((pNativeWindow != nullptr) && (pNativeWindow != this)) {
                        pSetFocusWindow = pNativeWindow->m_pOwner;
                    }
                }
            }
            lResult = pOwner->OnNativeKillFocusMsg(pSetFocusWindow, NativeMsg(SDL_EVENT_WINDOW_FOCUS_LOST, 0, 0), bHandled);
        }
        break;
    case SDL_EVENT_KEY_DOWN:
        {            
            VirtualKeyCode vkCode = Keycode::GetVirtualKeyCode(sdlEvent.key.key);
            uint32_t modifierKey = GetModifiers(sdlEvent.key.mod);
            lResult = pOwner->OnNativeKeyDownMsg(vkCode, modifierKey, NativeMsg(SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_DOWN, (WPARAM)(SDL_KeyboardEvent*)&sdlEvent.key), bHandled);
        }
        break;
    case SDL_EVENT_KEY_UP:
        {
            VirtualKeyCode vkCode = Keycode::GetVirtualKeyCode(sdlEvent.key.key);
            uint32_t modifierKey = GetModifiers(sdlEvent.key.mod);
            lResult = pOwner->OnNativeKeyUpMsg(vkCode, modifierKey, NativeMsg(SDL_EVENT_KEY_UP, SDL_EVENT_KEY_UP, (WPARAM)(SDL_KeyboardEvent*)&sdlEvent.key), bHandled);
        }
        break;
    case SDL_EVENT_TEXT_INPUT:
        {
            //相当于Windows下的WM_CHAR消息
            if (sdlEvent.text.text != nullptr) {
                //该文本为UTF-8编码的
                DStringW textW = StringConvert::UTF8ToWString(sdlEvent.text.text);
                if (!textW.empty()) {
                    //转换成WM_CHAR事件, 多个字符时，通过NativeMsg传递
                    VirtualKeyCode vkCode = VirtualKeyCode::kVK_None;
                    uint32_t modifierKey = GetModifiers(SDL_GetModState());
                    NativeMsg nativeMsg(SDL_EVENT_TEXT_INPUT, (WPARAM)textW.c_str(), (LPARAM)textW.size());//wParam: 整个字符串的地址，lParam：字符数量
                    lResult = m_pOwner->OnNativeCharMsg(vkCode, modifierKey, nativeMsg, bHandled);
                }
            }
        }
        break;
    case SDL_EVENT_TEXT_EDITING:
        {
            //输入法组合输入（拼音/假名等）的中间态。
            //相当于Windows下的WM_IME_STARTCOMPOSITION / WM_IME_COMPOSITION / WM_IME_ENDCOMPOSITION，
            //但SDL只有一个事件，所以需要自行维护组合态的进入与退出：
            //  - text 非空且之前不在组合中 -> 开始组合
            //  - text 非空且已在组合中   -> 组合内容更新（相当于WM_IME_COMPOSITION）
            //  - text 为nullptr或空字符串 -> 组合结束（组合被提交或被取消）
            //注意：本事件只传递组合过程中的中间文本，不修改控件的文本内容，
            //      组合完成后SDL会另外发出SDL_EVENT_TEXT_INPUT，那时才真正插入字符。
            if (m_pOwner != nullptr) {
                const char* pEditingText = sdlEvent.edit.text;
                bool bComposing = (pEditingText != nullptr) && (pEditingText[0] != '\0');
                if (!bComposing) {
                    //组合结束；仅在确实处于组合态时才派发，避免重复触发
                    if (m_bImeComposing) {
                        m_bImeComposing = false;
                        lResult = m_pOwner->OnNativeImeEndCompositionMsg(
                            NativeMsg(SDL_EVENT_TEXT_EDITING, 0, 0), bHandled);
                    }
                }
                else if (!m_bImeComposing) {
                    //开始组合：同时传递组合文本（首个组合字符也需要内联显示）
                    m_bImeComposing = true;
                    DStringW textW = StringConvert::UTF8ToWString(pEditingText);
                    lResult = m_pOwner->OnNativeImeStartCompositionMsg(
                        NativeMsg(SDL_EVENT_TEXT_EDITING, (WPARAM)textW.c_str(), (LPARAM)textW.size()), bHandled);
                }
                else {
                    //组合内容更新：wParam传组合文本的地址，lParam传字符数量
                    DStringW textW = StringConvert::UTF8ToWString(pEditingText);
                    lResult = m_pOwner->OnNativeImeCompositionMsg(
                        NativeMsg(SDL_EVENT_TEXT_EDITING, (WPARAM)textW.c_str(), (LPARAM)textW.size()), bHandled);
                }
            }
        }
        break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        {
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
            if (IsChildWindow() && WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
                //Wayland下，子窗口的xdg_popup被合成器关闭(dismiss)时，SDL会发送
                //WINDOW_CLOSE_REQUESTED事件；这是弹出窗口的正常行为(如点击了窗口外部，
                //或者同一父窗口下显示了其他弹出窗口)，不是真正的关闭请求。
                //因此不关闭子窗口，而是重建该弹出窗口，恢复显示
                //隐藏时SDL会销毁xdg_popup，重新显示时按当前窗口尺寸重建。
                //注意：此处不能修改窗口尺寸：布局设置的尺寸已经保存在SDL窗口中，
                //而GetClientRect返回的是SDL/合成器当前尺寸(像素单位)，并非布局期望的尺寸，
                //用它重设尺寸会导致子窗口尺寸被固定为错误的值。
                SDL_HideWindow(m_sdlWindow);
                SDL_ShowWindow(m_sdlWindow);
                bHandled = true;
                lResult = 0;
                break;
            }
#endif
            //回调关闭事件
            bHandled = false;
            pOwner->OnNativeWindowCloseMsg((uint32_t)m_closeParam, NativeMsg(SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0, 0), bHandled);
            if (bHandled && !ownerFlag.expired()) {
                //拦截了关闭事件, 恢复关闭前的状态
                m_bCloseing = false;
            }
            else if(!ownerFlag.expired()) {
                //PreClose事件
                pOwner->OnNativePreCloseWindow();

                //关闭窗口
                if (!ownerFlag.expired()) {
                    ClearNativeWindow();
                }
            }
        }
        break;
    case SDL_EVENT_WINDOW_DESTROYED:
        {
            //窗口已经销毁
            SDL_WindowID windowID = NativeWindow_SDL::GetWindowIdFromEvent(sdlEvent);
            ClearWindowFromID(windowID, this);

            //窗口已经关闭（关闭后）
            pOwner->OnNativePostCloseWindow();
            if (!ownerFlag.expired()) {
                OnFinalMessage();
            }
        }
        break;
    case SDL_EVENT_DROP_BEGIN:
        {
            bHandled = true;
            if (m_pWindowDropTarget != nullptr) {
                m_pWindowDropTarget->OnDropBegin();
            }
        }
        break;
    case SDL_EVENT_DROP_POSITION:
        {
            bHandled = true;
            if (m_pWindowDropTarget != nullptr) {
                UiPoint pt((int32_t)sdlEvent.drop.x, (int32_t)sdlEvent.drop.y);
                pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
                m_pWindowDropTarget->OnDropPosition(pt);
            }
        }
        break;
    case SDL_EVENT_DROP_TEXT:
        {
            bHandled = true;
            if (m_pWindowDropTarget != nullptr) {
                DStringA dropText;
                if (sdlEvent.drop.data != nullptr) {
                    dropText = sdlEvent.drop.data;
                }
                m_pWindowDropTarget->OnDropText(dropText);
            }
        }
        break;
    case SDL_EVENT_DROP_FILE:
        {
            bHandled = true;
            if (m_pWindowDropTarget != nullptr) {
                DStringA dropSource;
                DStringA dropFile;
                if (sdlEvent.drop.data != nullptr) {
                    dropFile = sdlEvent.drop.data;
                }
                if (sdlEvent.drop.source != nullptr) {
                    dropSource = sdlEvent.drop.source;
                }
                m_pWindowDropTarget->OnDropFile(dropSource, dropFile);
            }
        }
        break;
    case SDL_EVENT_DROP_COMPLETE:
        {
            bHandled = true;
            if (m_pWindowDropTarget != nullptr) {
                m_pWindowDropTarget->OnDropComplete();
            }
        }
        break;
    default:
        break;
    }
    UNUSED_VARIABLE(lResult);
    return true;
}

static bool SDLCALL OnNativeWindowExposedEvent(void* userdata, SDL_Event* event)
{
    //窗口绘制事件：同步绘制，避免黑屏现象
    if ((userdata != nullptr) && (event != nullptr)) {
        SDL_EventType eventType = (SDL_EventType)event->type;
        if (eventType == SDL_EVENT_WINDOW_EXPOSED) {
            NativeWindow_SDL* pNativeWindow = (NativeWindow_SDL*)userdata;
            if ((SDL_Window*)pNativeWindow->GetWindowHandle() == SDL_GetWindowFromEvent(event)) {
                pNativeWindow->PaintWindow(true);
            }
        }
    }
    return true;
}

NativeWindow_SDL::NativeWindow_SDL(INativeWindow* pOwner):
    m_pOwner(pOwner),
    m_sdlWindow(nullptr),
    m_sdlRenderer(nullptr),
    m_bIsLayeredWindow(true),
    m_bLayeredWindowSetBeforeCreate(false),
    m_nLayeredWindowAlpha(255),
    m_nLayeredWindowOpacity(255),
    m_bUseSystemCaption(false),
    m_bMouseCapture(false),
    m_nIgnoreFocusLostUntil(0),
    m_nLastHitTestResult(SDL_HITTEST_NORMAL),
    m_nLastMouseLeaveTick(0),
    m_nLastCaptionClickTick(0),
    m_ptLastCaptionClick(-1, -1),
    m_nCaptionPollTimerId(0),
    m_bCaptionPollButtonDown(false),
    m_bCaptionPendingMaximize(false),
    m_nCaptionFocusLostCount(0),
    m_bCaptionLastFocusOk(true),
    m_bCloseing(false),
    m_bChildWindow(false),
    m_closeParam(kWindowCloseNormal),
    m_bEnableDragDrop(true),
    m_bFakeModal(false),
    m_bDoModal(false),
    m_bFullscreen(false),
    m_bFullscreenExiting(false),
    m_bFullscreenMaximized(false),
    m_ptLastMousePos(-1, -1),
    m_bInitWindowPosFlag(false),
    m_bImeComposing(false),
    m_nUpdateSeq(0),
    m_bPaintMsgQueued(false),
    m_systemShadowType(NativeWindowShadowType::kShadowSystemDisabled),
    m_bWaylandClickThrough(false),
    m_bWaylandInputRegionPending(false),
    m_bWaylandInvalidRegion(false)
{
    ASSERT(m_pOwner != nullptr);    
}

NativeWindow_SDL::~NativeWindow_SDL()
{
    //取消标题栏双击检测的定时器（通过取消标志让定时器回调失效，避免窗口销毁后回调访问无效对象）
    m_captionPollFlag.reset();
    m_nCaptionPollTimerId = 0;
    m_bCaptionPollButtonDown = false;
    m_bCaptionPendingMaximize = false;
    m_nCaptionFocusLostCount = 0;

    //取消同步绘制窗口的watchers(确保取消，避免出现异常)
    SDL_RemoveEventWatch(OnNativeWindowExposedEvent, this);

    ASSERT(m_sdlWindow == nullptr);
    ClearNativeWindow();
}

bool NativeWindow_SDL::CreateWnd(NativeWindow_SDL* pParentWindow,
                                 const WindowCreateParam& createParam,
                                 const WindowCreateAttributes& createAttributes)
{
    //获取DiplayMode，避免在底层出现错误时，出现卡死现象
    {
        SDL_DisplayID id = SDL_GetPrimaryDisplay();
        const SDL_DisplayMode* mode1 = SDL_GetDesktopDisplayMode(id);
        const SDL_DisplayMode* mode2 = SDL_GetCurrentDisplayMode(id);
        if (mode1 == mode2) {
            id = 0;
        }
    }

    ASSERT(m_sdlWindow == nullptr);
    if (m_sdlWindow != nullptr) {
        return false;
    }
    ASSERT(m_sdlRenderer == nullptr);
    if (m_sdlRenderer != nullptr) {
        return false;
    }
    //初始化SDL
    if (!MessageLoop_SDL::CheckInitSDL()) {
        return false;
    }

    //保存参数
    m_createParam = createParam;

    //设置默认风格
    if (m_createParam.m_dwStyle == 0) {
        m_createParam.m_dwStyle = kWS_OVERLAPPEDWINDOW;
    }

    //创建SDL窗口和Render
    if (!CreateWindowAndRender(pParentWindow, createAttributes)) {
        return false;
    }

    if (m_pOwner != nullptr) {
        bool bHandled = false;
        m_pOwner->OnNativeCreateWndMsg(false, NativeMsg(0, 0, 0), bHandled);

        bool bMinimizeBox = false;
        bool bMaximizeBox = false;
        if (m_pOwner->OnNativeHasMinMaxBox(bMinimizeBox, bMaximizeBox)) {
            //如果有最大化按钮，设置可调整窗口大小的属性
            if (bMaximizeBox) {
                SDL_SetWindowResizable(m_sdlWindow, true);
            }
        }
    }
    return true;
}

bool NativeWindow_SDL::CreateWindowAndRender(NativeWindow_SDL* pParentWindow, const WindowCreateAttributes& createAttributes)
{
#if defined (DUILIB_BUILD_FOR_WIN)
    //创建新窗口前，记录当前拥有键盘焦点的窗口：
    //SDL的Windows后端在创建任意新窗口时会调用 WIN_StopTextInput(新窗口)，而其内部的 IME_Init
    //在已初始化时直接返回，不会把 ime_hwnd_current 切换到新窗口，于是 IME_Disable 执行的是
    //ImmAssociateContext(当前主窗口, NULL)，即解除了【主窗口】的输入法上下文关联；
    //但主窗口的 text_input_active 标志仍为 true，所以现象是"英文/ASCII可输入、中文不可输入"，
    //并且 duilib 侧的 SetImeOpenStatus(true) 会因 SDL_TextInputActive() 为 true 而直接返回，
    //无法自行恢复（SDL_StartTextInput 在已激活时也不会调用后端的 StartTextInput）。
    SDL_Window* pPrevFocusWnd = SDL_GetKeyboardFocus();
#endif

    //创建SDL窗口
    m_sdlWindow = CreateSdlWindow(pParentWindow, createAttributes);
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }

#if defined (DUILIB_BUILD_FOR_WIN)
    //创建新窗口后，对创建前的键盘焦点窗口做一次 Stop/Start 往返：
    //Stop 使 text_input_active 变为 false，随后的 Start 才能真正执行后端的
    //WIN_StartTextInput -> IME_Enable -> ImmAssociateContext(hwnd, ime_himc)，
    //从而把输入法上下文重新关联回主窗口（该问题仅Windows平台的IMM32实现存在）。
    if ((pPrevFocusWnd != nullptr) && (pPrevFocusWnd != m_sdlWindow) && SDL_TextInputActive(pPrevFocusWnd)) {
        SDL_StopTextInput(pPrevFocusWnd);
        SDL_StartTextInput(pPrevFocusWnd);
    }
#endif

    //创建SDL渲染接口
    m_sdlRenderer = CreateSdlRenderer(createAttributes.m_sdlRenderName);
    ASSERT(m_sdlRenderer != nullptr);
    if (m_sdlRenderer == nullptr) {
        SDL_DestroyWindow(m_sdlWindow);
        m_sdlWindow = nullptr;
        return false;
    }

    //初始化
    InitNativeWindow();
    return true;
}

SDL_Window* NativeWindow_SDL::CreateSdlWindow(NativeWindow_SDL* pParentWindow, const WindowCreateAttributes& createAttributes)
{
    bool bOpenGL = false;
    bool bSupportTransparent = true;
#ifndef DUILIB_BUILD_FOR_WIN
    //macOS/Linux/FreeBSD平台
    bool bOpenGLES2 = false;    
    QueryRenderProperties(createAttributes.m_sdlRenderName, bOpenGL, bOpenGLES2, bSupportTransparent);
#endif

    //同步XML文件中Window的属性，在创建窗口的时候带着这些属性
    SyncCreateWindowAttributes(createAttributes, bSupportTransparent);

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //X11下，透明窗口必须由窗口管理器合成后才能保留逐像素Alpha：
    //SDL默认给窗口设置_NET_WM_BYPASS_COMPOSITOR=1(允许合成器跳过该窗口)，
    //UKUI等窗口管理器会因此跳过合成，导致窗口阴影等透明区域显示为不透明黑色。
    //这里显式禁止绕过合成器(该属性在创建窗口时写入)
    if (IsLayeredWindow() && !VideoDriverUtil::IsWayland()) {
        SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "false");
    }
#endif

    if (m_createParam.m_bCenterWindow) {
        //窗口居中时，计算窗口的起始位置，避免窗口弹出时出现窗口位置变动的现象
        int32_t xPos = 0;
        int32_t yPos = 0;
        SDL_Window* pCenterWindow = pParentWindow != nullptr ? pParentWindow->m_sdlWindow : nullptr;
        if (CalculateCenterWindowPos(pCenterWindow, xPos, yPos)) {
            m_createParam.m_nX = xPos;
            m_createParam.m_nY = yPos;
        }
    }

    //创建属性
    SDL_PropertiesID props = SDL_CreateProperties();
    SetCreateWindowProperties(props, pParentWindow, createAttributes, bOpenGL);

    SDL_Window* pSdlWindow = nullptr;
#ifndef DUILIB_BUILD_FOR_WIN
    //Linux平台
    std::vector<DString> renderNames;
    GetRenderNameList(createAttributes.m_sdlRenderName, renderNames);
    DString firstRenderName;
    if (!renderNames.empty()) {
        firstRenderName = renderNames.front();
    }
    if (bSupportTransparent && (firstRenderName == _T("opengles2"))) {
        //设置标志，以创建支持透明窗口的Render
        bool bOldValue = SDL_GetHintBoolean(SDL_HINT_VIDEO_FORCE_EGL, false);
        if (!bOldValue) {
            SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "true");
            pSdlWindow = SDL_CreateWindowWithProperties(props);
            SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "false");
        }
        if (pSdlWindow == nullptr) {
            pSdlWindow = SDL_CreateWindowWithProperties(props);
        }
    }
    else {
        pSdlWindow = SDL_CreateWindowWithProperties(props);
    }
#else
    //Windows平台
    pSdlWindow = SDL_CreateWindowWithProperties(props);
#endif

    ASSERT(SDL_GetWindowProperties(pSdlWindow) != props);
    SDL_DestroyProperties(props);

    if (pSdlWindow != nullptr) {
        if (createAttributes.m_bSizeBoxDefined && !createAttributes.m_rcSizeBox.IsZero()) {
            SDL_SetWindowResizable(pSdlWindow, true);
        }

        //设置watchers，以实现同步绘制窗口
        bool bRet = SDL_AddEventWatch(OnNativeWindowExposedEvent, this);
        ASSERT_UNUSED_VARIABLE(bRet);
    }
    return pSdlWindow;
}

int32_t NativeWindow_SDL::DoModal(NativeWindow_SDL* pParentWindow,
                                  const WindowCreateParam& createParam,
                                  const WindowCreateAttributes& createAttributes,
                                  bool bCloseByEsc, bool bCloseByEnter)
{
    ASSERT(m_sdlWindow == nullptr);
    if (m_sdlWindow != nullptr) {
        return -1;
    }
    ASSERT(m_sdlRenderer == nullptr);
    if (m_sdlRenderer != nullptr) {
        return -1;
    }
    //初始化SDL
    if (!MessageLoop_SDL::CheckInitSDL()) {
        return -1;
    }

    //保存参数
    m_createParam = createParam;

    //设置默认风格
    if (m_createParam.m_dwStyle == 0) {
        m_createParam.m_dwStyle = kWS_OVERLAPPEDWINDOW;
    }

    //创建SDL窗口和Render
    if (!CreateWindowAndRender(pParentWindow, createAttributes)) {
        return -1;
    }
    
    //标记为模式对话框状态
    m_bDoModal = true;

    if (m_pOwner != nullptr) {
        bool bHandled = false;
        m_pOwner->OnNativeCreateWndMsg(true, NativeMsg(0, 0, 0), bHandled);

        bool bMinimizeBox = false;
        bool bMaximizeBox = false;
        if (m_pOwner->OnNativeHasMinMaxBox(bMinimizeBox, bMaximizeBox)) {
            //如果有最大化按钮，设置可调整窗口大小的属性
            if (bMaximizeBox) {
                SDL_SetWindowResizable(m_sdlWindow, true);
            }
        }
    }

    SDL_WindowID currentWindowId = SDL_GetWindowID(m_sdlWindow);
    if (currentWindowId == 0) {
        m_bDoModal = false;
        return -1;
    }

    //设置未模态对话框
    if (pParentWindow != nullptr) {
        SDL_SetWindowParent(m_sdlWindow, pParentWindow->m_sdlWindow);
        SDL_SetWindowModal(m_sdlWindow, true);
    }

    //显示窗口
    m_bCloseing = false;
    m_closeParam = kWindowCloseNormal;
    ShowSdlWindow();

    //进入内部消息循环
    MessageLoop_SDL messageLoop;
    messageLoop.RunDoModal(*this, bCloseByEsc, bCloseByEnter);

    m_bDoModal = false;
    return m_closeParam;
}

bool NativeWindow_SDL::CreateChildWnd(NativeWindow_SDL* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight)
{
    ASSERT(m_sdlWindow == nullptr);
    if (m_sdlWindow != nullptr) {
        return false;
    }
    ASSERT(m_sdlRenderer == nullptr);
    if (m_sdlRenderer != nullptr) {
        return false;
    }
    SDL_Window* sdlParentWindow = nullptr;
    if (pParentWindow != nullptr) {
        sdlParentWindow = pParentWindow->m_sdlWindow;
    }
    ASSERT(sdlParentWindow != nullptr);
    if (sdlParentWindow == nullptr) {
        return false;
    }

    SDL_PropertiesID props = SDL_CreateProperties();

    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, nX);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, nY);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, nWidth);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, nHeight);

    //父窗口
    SDL_SetPointerProperty(props, SDL_PROP_WINDOW_CREATE_PARENT_POINTER, sdlParentWindow);

    //窗口属性
    SDL_WindowFlags windowFlags = 0;

    //创建的时候，窗口保持隐藏状态，需要调用API显示窗口，避免创建窗口的时候闪烁
    windowFlags |= SDL_WINDOW_HIDDEN;

    //支持Hight DPI，参见SDL文档：docs/README-highdpi.md
    windowFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    //只要没有使用系统标题栏，就需要设置此属性，否则窗口就会带系统标题栏
    windowFlags |= SDL_WINDOW_BORDERLESS;

    SDL_WindowFlags sdlParentFlag = SDL_GetWindowFlags(sdlParentWindow);
    if (sdlParentFlag & SDL_WINDOW_TRANSPARENT) {
        //设置透明属性（跟随父窗口），这个属性必须在创建窗口时传入，窗口创建完成后，不支持修改
        windowFlags |= SDL_WINDOW_TRANSPARENT;
#ifdef DUILIB_BUILD_FOR_WIN
        //Windows下，透明窗口（分层窗口）会遮盖原生子窗口：子窗口的绘制虽然成功，
        //但屏幕上看不到内容（空白）。此时应让父窗口使用非透明窗口创建（layered_window="false"）
        LogUtil::OutputLine(_T("NativeWindow_SDL: the parent window is transparent, "
                               "native child windows may not be visible on Windows"));
#endif
    }

    //该窗口不需要焦点
    windowFlags |= SDL_WINDOW_NOT_FOCUSABLE; //SDL_WINDOW_INPUT_FOCUS

    //添加OpenGL标志（SDL窗口的创建标志，与渲染后端RenderBackendType::kNativeGL_BackendType无关）
    windowFlags |= SDL_WINDOW_OPENGL;

    //不能包含此标志，否则子窗口会跑到主窗口后面去（SDL内部实现时，未真正使用父子窗口关系）
    windowFlags &= ~SDL_WINDOW_UTILITY;

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下，只有带SDL_WINDOW_POPUP_MENU或SDL_WINDOW_TOOLTIP标志的窗口才会被创建为
    //xdg_popup(相对父窗口的弹出窗口，位置可设置)；否则会创建为普通顶层窗口(xdg_toplevel)，
    //而Wayland不允许客户端设置顶层窗口的位置，窗口会被合成器放到屏幕中间
    if (VideoDriverUtil::IsWayland()) {
        windowFlags |= SDL_WINDOW_POPUP_MENU;
    }
#endif

#ifdef DUILIB_BUILD_FOR_WIN
    //Windows平台，使用外部创建的子窗口句柄关联SDL窗口
    SDL_PropertiesID propID = SDL_GetWindowProperties(sdlParentWindow);
    HMODULE hModule = (HMODULE)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, nullptr);
    ASSERT(hModule != nullptr);
    if (hModule == nullptr) {
        hModule = (HMODULE)GlobalManager::Instance().GetPlatformData();
    }
    if (hModule == nullptr) {
        hModule = ::GetModuleHandle(nullptr);
    }
    HWND hChild = nullptr;
    HWND hParent = (HWND)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    if (hParent != nullptr) {
        const DString className = _T("duilib_child_window");
        WNDCLASS wc = { 0 };
        wc.lpfnWndProc = ::DefWindowProc;
        wc.hInstance = hModule;
        wc.lpszClassName = className.c_str();
        ATOM ret = RegisterClass(&wc);
        ASSERT(ret != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS);

        //在模块退出时，注销该ATOM
        static bool bAddAtExitFunction = false;
        if (!bAddAtExitFunction) {
            bAddAtExitFunction = true;
            GlobalManager::Instance().AddAtExitFunction([className, hModule]() {
                ::UnregisterClass(className.c_str(), hModule);
                });
        }
        // 创建Windows子窗口（WS_CHILD样式）
        hChild = ::CreateWindowEx( 0,
                                   className.c_str(),
                                   0,
                                   WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                                   nX, nY, nWidth, nHeight,
                                   hParent,
                                   nullptr,
                                   hModule,
                                   nullptr);
    }
    if (hChild != nullptr) {
        SDL_SetPointerProperty(props, SDL_PROP_WINDOW_CREATE_WIN32_HWND_POINTER, hChild);
    }
#endif

    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, windowFlags);

    m_bChildWindow = true;
    m_sdlWindow = SDL_CreateWindowWithProperties(props);
    ASSERT(SDL_GetWindowProperties(m_sdlWindow) != props);
    SDL_DestroyProperties(props);

    if (m_sdlWindow != nullptr) {
        //创建SDL渲染接口（这是必要的，否则在Linux下会出现子窗口无法正常显示的现象）
        m_sdlRenderer = CreateSdlRenderer(_T(""));
        ASSERT(m_sdlRenderer != nullptr);
        if (m_sdlRenderer == nullptr) {
            SDL_DestroyWindow(m_sdlWindow);
            m_sdlWindow = nullptr;
            return false;
        }
        ASSERT(SDL_GetRenderer(m_sdlWindow) == m_sdlRenderer);
#ifdef DUILIB_BUILD_FOR_WIN
        SDL_PropertiesID childPropID = SDL_GetWindowProperties(m_sdlWindow);
        ASSERT((HWND)SDL_GetPointerProperty(childPropID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr) == hChild);
        UNUSED_VARIABLE(childPropID);
#endif

        SDL_WindowID id = SDL_GetWindowID(m_sdlWindow);
        SetWindowFromID(id, this);

        //SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "true");

        //设置watchers，以实现同步绘制窗口
        bool bRet = SDL_AddEventWatch(OnNativeWindowExposedEvent, this);
        ASSERT_UNUSED_VARIABLE(bRet);

        //关联拖放操作
        SetEnableDragDrop(IsEnableDragDrop());

        if (m_pOwner != nullptr) {
            bool bHandled = false;
            m_pOwner->OnNativeCreateWndMsg(false, NativeMsg(0, 0, 0), bHandled);
        }
        return true;
    }
    else {
#ifdef DUILIB_BUILD_FOR_WIN
        if (hChild != nullptr) {
            ::DestroyWindow(hChild);
            hChild = nullptr;
        }
#endif
        return false;
    }    
}

SDL_Renderer* NativeWindow_SDL::CreateSdlRenderer(const DString& sdlRenderName) const
{
    std::vector<DString> renderNames;
    GetRenderNameList(sdlRenderName, renderNames);

    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return nullptr;
    }

    SDL_Renderer* sdlRenderer = nullptr;
    for (auto iter = renderNames.begin(); iter != renderNames.end(); ++iter) {
        const DStringA renderName = StringConvert::TToUTF8(*iter);
        sdlRenderer = SDL_CreateRenderer(m_sdlWindow, renderName.c_str());
        if (sdlRenderer != nullptr) {
            break;
        }
    }
    if (sdlRenderer == nullptr) {
        //如果创建失败，则使用默认的Render引擎
        sdlRenderer = SDL_CreateRenderer(m_sdlWindow, nullptr);
    }
    ASSERT(sdlRenderer != nullptr);
    return sdlRenderer;
}

void NativeWindow_SDL::GetRenderNameList(const DString& externalRenderName, std::vector<DString>& renderNames) const
{
    //以下为可用的Render名称列表（并不是每个名称的Render都可用，比如有的不能工作，有的不支持半透明窗口等特性）：
    //Windows平台："gpu,direct3d11,direct3d12,direct3d,opengl,opengles2,vulkan,software"
    //Linux平台  ："gpu,opengl,opengles2,vulkan,software"

    //需要创建的Render名称列表，按优先级排列
    renderNames.clear();
    if (m_sdlRenderer != nullptr) {
        //当前的Render为第一优先级
        const char* renderName = SDL_GetRendererName(m_sdlRenderer);
        if (renderName != nullptr) {
            std::string name = renderName;
            renderNames.push_back(StringConvert::UTF8ToT(name));
        }
    }

    if (renderNames.empty()) {
        //如果已经有窗口，则优先使用已有窗口的Render Name，避免同时存在的窗口使用不同的Render Name
        int32_t nWindowCount = 0;
        SDL_Window** ppSdlWindow = SDL_GetWindows(&nWindowCount);
        if ((nWindowCount > 0) && (ppSdlWindow != nullptr)) {
            for (int32_t nWindow = 0; nWindow < nWindowCount; ++nWindow) {
                SDL_Renderer* pSdlRender = nullptr;
                SDL_Window* pSdlWindow = ppSdlWindow[nWindow];
                if (pSdlWindow != nullptr) {
                    pSdlRender = SDL_GetRenderer(pSdlWindow);                    
                }
                if (pSdlRender != nullptr) {
                    const char* pRenderName = SDL_GetRendererName(pSdlRender);
                    if ((pRenderName != nullptr) && (pRenderName[0] != '\0')) {
                        //作为第一优先级的Render名称
                        DString name = StringConvert::UTF8ToT(std::string(pRenderName));
                        renderNames.push_back(name);
                        break;
                    }
                }
            }
        }
    }

    //外部设置的Render名称优先
    if (!externalRenderName.empty()) {
        std::vector<DString> renderNameList = StringUtil::Split(externalRenderName, _T(","));
        for (auto iter = renderNameList.begin(); iter != renderNameList.end(); ++iter) {
            DString name = *iter;
            StringUtil::Trim(name);
            if (!name.empty()) {
                renderNames.push_back(name);
            }
        }
    }

    //优先级最低：默认的取值，按优先级顺序排列
#if defined DUILIB_BUILD_FOR_WIN
    //备注：当前平台支持透明的（属性：SDL_WINDOW_TRANSPARENT）
    renderNames.push_back(_T("direct3d11"));
    renderNames.push_back(_T("opengles2"));
    renderNames.push_back(_T("vulkan"));
    renderNames.push_back(_T("opengl"));
#elif defined (DUILIB_BUILD_FOR_MACOS)
    //macOS平台：当前平台支持透明的（属性：SDL_WINDOW_TRANSPARENT）
    renderNames.push_back(_T("metal"));
    renderNames.push_back(_T("opengles2"));
    renderNames.push_back(_T("vulkan"));
    renderNames.push_back(_T("opengl"));
#else
    //Linux平台：当前平台支持透明的（属性：SDL_WINDOW_TRANSPARENT）
    renderNames.push_back(_T("opengles2"));
    renderNames.push_back(_T("vulkan"));
    renderNames.push_back(_T("opengl"));
#endif

    //剔除不存在的
    std::vector<DString> renderDrivers;
    int32_t nRenderCount = SDL_GetNumRenderDrivers();
    for (int32_t nRenderIndex = 0; nRenderIndex < nRenderCount; ++nRenderIndex) {
        const char* renderName = SDL_GetRenderDriver(nRenderIndex);
        if (renderName != nullptr) {
            DString name = StringConvert::UTF8ToT(std::string(renderName));
            if (!name.empty()) {
                renderDrivers.push_back(name);
            }
        }
    }
    auto iter = renderNames.begin();
    while ( iter != renderNames.end()) {
        const DString& name = *iter;
        if (std::find(renderDrivers.begin(), renderDrivers.end(), name) == renderDrivers.end()) {
            //不存在，移除
            iter = renderNames.erase(iter);
        }
        else {
            ++iter;
        }
    }
}

void NativeWindow_SDL::QueryRenderProperties(const DString& externalRenderName, bool& bOpenGL, bool& bOpenGLES2, bool& bSupportTransparent) const
{
    bOpenGL = false;
    bOpenGLES2 = false;
    bSupportTransparent = false;

    if (m_sdlRenderer != nullptr) {
        //当前的Render为第一优先级
        const char* renderName = SDL_GetRendererName(m_sdlRenderer);
        if (renderName != nullptr) {
            std::string name = renderName;
            bSupportTransparent = IsRenderSupportTransparent(StringConvert::UTF8ToT(name));
            if (name == "opengles2") {
                bOpenGL = true;
                bOpenGLES2 = true;
            }
            else if (name == "opengl") {
                bOpenGL = true;
            }
            else if (name == "vulkan") {
                //需要添加SDL_WINDOW_OPENGL标志，否则vulkan无法工作，原因未知
                bOpenGL = true;
            }
            return;
        }
    }

    std::vector<DString> renderNames;
    GetRenderNameList(externalRenderName, renderNames);
    for (auto iter = renderNames.begin(); iter != renderNames.end(); ++iter) {
        const DString& name = *iter;
        if (name.empty()) {
            continue;
        }
        if (name == _T("opengles2")) {
            bOpenGL = true;
            bOpenGLES2 = true;
        }
        else if (name == _T("opengl")) {
            bOpenGL = true;
        }
        else if (name == _T("vulkan")) {
            //需要添加SDL_WINDOW_OPENGL标志，否则vulkan无法工作，原因未知
            bOpenGL = true;
        }
        if (!bSupportTransparent) {
            bSupportTransparent = IsRenderSupportTransparent(name);
        }
        //只取首个
        break;
    }
}

bool NativeWindow_SDL::IsRenderSupportTransparent(const DString& renderName) const
{
    bool bSupportTransparent = false;
#ifdef DUILIB_BUILD_FOR_WIN
    if (renderName == _T("direct3d11")) {
        bSupportTransparent = true;
    }
    else if (renderName == _T("opengl")) {
        bSupportTransparent = true;
    }
    else if (renderName == _T("vulkan")) {
        bSupportTransparent = true;
    }
    else if (renderName == _T("opengles2")) {
        bSupportTransparent = true;
    }
#else
    if (renderName == _T("opengles2")) {
        bSupportTransparent = true;
    }
    else if (renderName == _T("opengl")) {
        bSupportTransparent = true;
    }
    else if (renderName == _T("vulkan")) {
        bSupportTransparent = true;
    }
    else if (renderName == _T("metal")) {
        bSupportTransparent = true;
    }
#endif
    return bSupportTransparent;
}

void NativeWindow_SDL::SyncCreateWindowAttributes(const WindowCreateAttributes& createAttributes, bool bSupportTransparent)
{
    m_bUseSystemCaption = false;
    if (createAttributes.m_bUseSystemCaptionDefined && createAttributes.m_bUseSystemCaption) {
        //使用系统标题栏
        m_bUseSystemCaption = true;
    }    
#ifndef DUILIB_BUILD_FOR_WIN
    if (!bSupportTransparent) {
        //由于有些系统尚不支持透明，所以强制使用系统标题栏，避免自绘阴影出现黑边
        m_bUseSystemCaption = true;
    }
#else
    bSupportTransparent = true;
#endif

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (IsVideoDriverWayland()) {
        //Wayland协议没有统一的系统标题栏：
        //  1. GNOME等合成器不支持服务端装饰(xdg-decoration)，不会绘制标题栏；
        //  2. SDL只在加载到libdecor(含装饰插件)时才绘制客户端装饰，而它是可选依赖，无法保证存在。
        //系统标题栏不可用时窗口会完全没有标题栏(仅显示空白区域)，且无法拖动/调整大小，
        //因此Wayland下统一使用duilib自绘标题栏(拖动/缩放由SDL HitTest转成xdg_toplevel的移动/缩放请求)。
        m_bUseSystemCaption = false;
    }
#endif

    if (IsUseSystemCaption()) {
        //使用系统标题栏
        //注意：SDL后端不使用这些窗口style位（窗口边框/标题栏由IsUseSystemCaption()与SDL flags决定），
        //这里保留写入是为了与Windows后端语义一致，并供GetWindowStyle()查询。
        if (m_createParam.m_dwStyle & kWS_POPUP) {
            //弹出式窗口
            m_createParam.m_dwStyle |= (kWS_CAPTION | kWS_SYSMENU);
        }
        else {
            m_createParam.m_dwStyle |= (kWS_CAPTION | kWS_SYSMENU | kWS_MINIMIZEBOX | kWS_MAXIMIZEBOX);
        }
    }

    //初始化SDL透明窗口状态：
    //SDL构建下，m_bIsLayeredWindow 表示是否启用SDL透明窗口（SDL_WINDOW_TRANSPARENT），
    //与Windows的WS_EX_LAYERED分层窗口属性无关。
    //优先级从高到低：创建前用户显式设置 > 窗口XML显式配置 > 默认值（true）
    bool bRequestLayeredWindow = true;
    if (createAttributes.m_bIsLayeredWindowDefined) {
        bRequestLayeredWindow = createAttributes.m_bIsLayeredWindow;
    }
    if (m_bLayeredWindowSetBeforeCreate) {
        //创建窗口前，用户显式调用过SetLayeredWindow，以其值为准
        bRequestLayeredWindow = m_bIsLayeredWindow;
    }
    m_bIsLayeredWindow = bRequestLayeredWindow && bSupportTransparent;
    //本次创建已消费"创建前设置"的请求值，后续创建窗口时重新按XML/API设置决定
    m_bLayeredWindowSetBeforeCreate = false;
    if (bRequestLayeredWindow && !bSupportTransparent) {
        LogUtil::OutputLine(_T("NativeWindow_SDL: the current platform or renderer does not support transparent windows, use a non-transparent window"));
    }

    //SDL构建不使用Windows的分层窗口属性(WS_EX_LAYERED)：
    //窗口透明由SDL_WINDOW_TRANSPARENT实现，这里清除外部传入的分层窗口标记，避免两种机制混用
    m_createParam.m_dwExStyle &= ~kExStyleLayered;

    if (createAttributes.m_bInitSizeDefined) {
        if (createAttributes.m_szInitSize.cx > 0) {
            m_createParam.m_nWidth = createAttributes.m_szInitSize.cx;
        }
        if (createAttributes.m_szInitSize.cy > 0) {
            m_createParam.m_nHeight = createAttributes.m_szInitSize.cy;
        }
    }
}

void NativeWindow_SDL::SetCreateWindowProperties(SDL_PropertiesID props, NativeWindow_SDL* pParentWindow,
                                                 const WindowCreateAttributes& createAttributes, bool bUseOpenGL)
{
    //设置关闭窗口的时候，不自动退出消息循环
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "false");

    //需要提前设置这个属性，在无边框的情况下，可以保持调整窗口大小的功能
    SDL_SetHint("SDL_BORDERLESS_RESIZABLE_STYLE", "true");

    if (!m_createParam.m_windowTitle.empty()) {
        std::string windowTitle = StringConvert::TToUTF8(m_createParam.m_windowTitle);
        SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, windowTitle.c_str());
    }

    //窗口的位置和大小
    int32_t x = kCW_USEDEFAULT;
    int32_t y = kCW_USEDEFAULT;
    int32_t cx = kCW_USEDEFAULT;
    int32_t cy = kCW_USEDEFAULT;

    if ((m_createParam.m_nX != kCW_USEDEFAULT) && (m_createParam.m_nY != kCW_USEDEFAULT)) {
        x = m_createParam.m_nX;
        y = m_createParam.m_nY;
    }
    //窗口的初始位置(窗口坐标)：Wayland的SDL弹出窗口需要使用相对父窗口的偏移量，
    //此处先保存原始的窗口坐标，供后续窗口位置计算使用(保持与其他平台一致的语义)
    const int32_t xInit = x;
    const int32_t yInit = y;

    //是否为弹出式窗口(菜单、下拉框、浮层等)
    const bool bPopupWindow = (m_createParam.m_dwStyle & kWS_POPUP) != 0;

    //Wayland下，弹出式窗口必须创建为SDL的弹出窗口(xdg_popup)才能设置窗口位置，
    //否则窗口位置会被窗口管理器忽略(显示在父窗口中心)
    bool bWaylandPopupWindow = false;
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //带标题栏的弹出式窗口(对话框类的窗口，例如controls示例中的子窗口)创建为顶层窗口：
    //Wayland的弹出窗口(xdg_popup)不支持交互式移动、会被钳位在父窗口范围内，
    //创建为顶层窗口后，标题栏拖动由窗口管理器处理，可以自由移动
    const bool bCaptionWindow = (m_createParam.m_dwStyle & (kWS_CAPTION | kWS_SYSMENU | kWS_THICKFRAME)) != 0;
    if (bPopupWindow && !bCaptionWindow && (pParentWindow != nullptr) && (pParentWindow->m_sdlWindow != nullptr) &&
        VideoDriverUtil::IsWayland()) {
        bWaylandPopupWindow = true;
        if ((x != kCW_USEDEFAULT) && (y != kCW_USEDEFAULT)) {
            //SDL弹出窗口的位置是相对父窗口的偏移量，需要减去父窗口的位置
            int32_t nParentX = 0;
            int32_t nParentY = 0;
            GetWindowPositionInScreen(pParentWindow->m_sdlWindow, nParentX, nParentY);
            x -= nParentX;
            y -= nParentY;
        }
    }
#endif

    if ((m_createParam.m_nWidth != kCW_USEDEFAULT) && (m_createParam.m_nHeight != kCW_USEDEFAULT)) {
        cx = m_createParam.m_nWidth;
        cy = m_createParam.m_nHeight;
    }
    if (x != kCW_USEDEFAULT) {
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, x);
    }
    if (y != kCW_USEDEFAULT) {
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, y);
    }
    if (cx != kCW_USEDEFAULT) {
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, cx);
    }
    if (cy != kCW_USEDEFAULT) {
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, cy);
    }

    m_bInitWindowPosFlag = false;
    m_ptInitWindow.x = xInit;
    m_ptInitWindow.y = yInit;
    m_szInitWindow.cx = cx;
    m_szInitWindow.cy = cy;

    //父窗口
    if ((pParentWindow != nullptr) && (pParentWindow->m_sdlWindow != nullptr)) {
        SDL_SetPointerProperty(props, SDL_PROP_WINDOW_CREATE_PARENT_POINTER, pParentWindow->m_sdlWindow);
    }

    //窗口属性
    SDL_WindowFlags windowFlags = SDL_WINDOW_INPUT_FOCUS;
    if (createAttributes.m_bSizeBoxDefined && !createAttributes.m_rcSizeBox.IsZero()) {
        windowFlags |= SDL_WINDOW_RESIZABLE;
    }

    //创建的时候，窗口保持隐藏状态，需要调用API显示窗口，避免创建窗口的时候闪烁
    windowFlags |= SDL_WINDOW_HIDDEN;

    //支持Hight DPI，参见SDL文档：docs/README-highdpi.md
    windowFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    if (IsLayeredWindow()) {
        //设置透明属性，这个属性必须在创建窗口时传入，窗口创建完成后，不支持修改
        windowFlags |= SDL_WINDOW_TRANSPARENT;
    }

    //如果是弹出窗口，并且无阴影和标题栏，则默认为无边框
    if (!IsUseSystemCaption()) {
        //只要没有使用系统标题栏，就需要设置此属性，否则窗口就会带系统标题栏
        windowFlags |= SDL_WINDOW_BORDERLESS;
    }

    if (bPopupWindow && (m_createParam.m_dwExStyle & kWS_EX_TOOLWINDOW)) {
        windowFlags |= SDL_WINDOW_UTILITY;
    }
    else if (bPopupWindow && (pParentWindow != nullptr)) {
        //SDL窗口的父子窗口关系：在系统层面，并未设置父子关系，所以弹出窗口需要设置这个属性，避免任务栏出现多个窗口的现象
        //但由于SDL未使用系统的父子窗口关系，弹出窗口后，主窗口便失去焦点，任务栏上显示的是非激活状态，体验不佳
        windowFlags |= SDL_WINDOW_UTILITY;
    }
    if (m_createParam.m_dwExStyle & kWS_EX_NOACTIVATE) {
        windowFlags |= SDL_WINDOW_NOT_FOCUSABLE;
    }
    if (m_createParam.m_dwExStyle & kWS_EX_TOOLTIP_WINDOW) {
        //Tooltip窗口
        windowFlags &= ~SDL_WINDOW_UTILITY;
        windowFlags |= SDL_WINDOW_TOOLTIP;
    }
    if (m_createParam.m_dwExStyle & kWS_EX_TOPMOST) {
        windowFlags |= SDL_WINDOW_ALWAYS_ON_TOP;
    }
    if (bWaylandPopupWindow) {
        //Wayland下使用SDL的弹出窗口(xdg_popup)：不能同时使用UTILITY类型；
        //弹出窗口天然位于父窗口之上，且不支持置顶属性
        windowFlags &= ~SDL_WINDOW_UTILITY;
        windowFlags &= ~SDL_WINDOW_ALWAYS_ON_TOP;
        if ((m_createParam.m_dwExStyle & kWS_EX_TOOLTIP_WINDOW) == 0) {
            //需要接收输入的弹出窗口(菜单、下拉框、浮层等)
            windowFlags |= SDL_WINDOW_POPUP_MENU;
        }
    }

#ifdef DUILIB_BUILD_FOR_WIN
    bUseOpenGL = false;
#endif
    if (bUseOpenGL) {
        //添加OpenGL标志（SDL窗口的创建标志，与渲染后端RenderBackendType::kNativeGL_BackendType无关）
        windowFlags |= SDL_WINDOW_OPENGL;
    }

    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, windowFlags);
}

static SDL_HitTestResult SDLCALL NativeWindow_SDL_HitTest(SDL_Window* win,
                                                          const SDL_Point* area,
                                                          void* data)
{
    NativeWindow_SDL* pWindow = (NativeWindow_SDL*)data;
    if (pWindow == nullptr) {
        return SDL_HITTEST_NORMAL;
    }
    const int32_t nHitTestResult = pWindow->SDL_HitTest(win, area, data);
    pWindow->SetLastHitTestResult(nHitTestResult);
    return (SDL_HitTestResult)nHitTestResult;
}

/** 计算调整窗口大小的命中结果
* @param [in] pt 鼠标位置(客户区坐标)
* @param [in] rcClient 客户区矩形(已排除阴影区域)
* @param [in] rcSizeBox 调整大小的边框范围
* @param [in] bIncludeShadow 是否允许阴影区域参与调整大小(仅Wayland平台需要)
* @param [out] nHitTest 命中结果
* @return true 表示命中调整大小的边框，false 表示未命中
*/
static bool GetResizeHitTestResult(const UiPoint& pt, const UiRect& rcClient, const UiRect& rcSizeBox,
                                   bool bIncludeShadow, int32_t& nHitTest)
{
    //阴影区域不属于客户区，只有Wayland平台允许在阴影区域调整窗口大小
    if (!bIncludeShadow && !rcClient.ContainsPt(pt)) {
        return false;
    }
    //边框命中区域：客户区边界向内rcSizeBox的范围，水平/垂直方向可两两组合成四个角
    const bool bTop = pt.y < (rcClient.top + rcSizeBox.top);
    const bool bBottom = pt.y > (rcClient.bottom - rcSizeBox.bottom);
    const bool bLeft = pt.x < (rcClient.left + rcSizeBox.left);
    const bool bRight = pt.x > (rcClient.right - rcSizeBox.right);
    if (bTop && bLeft) {
        nHitTest = SDL_HITTEST_RESIZE_TOPLEFT;//在窗口边框的左上角
    }
    else if (bTop && bRight) {
        nHitTest = SDL_HITTEST_RESIZE_TOPRIGHT;//在窗口边框的右上角
    }
    else if (bBottom && bLeft) {
        nHitTest = SDL_HITTEST_RESIZE_BOTTOMLEFT;//在窗口边框的左下角
    }
    else if (bBottom && bRight) {
        nHitTest = SDL_HITTEST_RESIZE_BOTTOMRIGHT;//在窗口边框的右下角
    }
    else if (bTop) {
        nHitTest = SDL_HITTEST_RESIZE_TOP;//在窗口的上水平边框中
    }
    else if (bBottom) {
        nHitTest = SDL_HITTEST_RESIZE_BOTTOM;//在窗口的下水平边框中
    }
    else if (bLeft) {
        nHitTest = SDL_HITTEST_RESIZE_LEFT;//在窗口的左边框中
    }
    else if (bRight) {
        nHitTest = SDL_HITTEST_RESIZE_RIGHT;//在窗口的右边框中
    }
    else {
        return false;
    }
    return true;
}

int32_t NativeWindow_SDL::SDL_HitTest(SDL_Window* win, const SDL_Point* area, void* data)
{
    //基本校验：只处理本窗口；使用系统标题栏时由系统处理，不使用自定义命中测试
    if (((NativeWindow_SDL*)data != this) ||
        (area == nullptr) || (win != GetWindowHandle()) ||
        IsUseSystemCaption() || (m_pOwner == nullptr)) {
        return SDL_HITTEST_NORMAL;
    }

    //全屏状态下，整个窗口都在工作区中
    if (IsWindowFullscreen()) {
        return SDL_HITTEST_NORMAL;
    }

    //把鼠标位置转换为客户区坐标
    UiPoint pt;
    pt.x = area->x;
    pt.y = area->y;
    m_pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下的SDL弹出窗口(xdg_popup)不支持交互式移动和缩放：
    //此处返回NORMAL，使鼠标消息能够派发给duilib，由duilib自己实现标题栏拖动
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
        return SDL_HITTEST_NORMAL;
    }
#endif

    //客户区域：排除阴影部分区域
    UiRect rcClient;
    GetClientRect(rcClient);
    UiPadding rcCorner;
    m_pOwner->OnNativeGetShadowCorner(rcCorner);
    rcClient.Deflate(rcCorner);

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland平台：窗口阴影是绘制在窗口表面内部(不是系统的边框)，而且右侧/下方的
    //阴影边距比左侧/上方更大，用户会在窗口可见边缘附近(包含阴影区域)调整窗口大小；
    //如果只允许客户区内部参与，右侧/下方几乎无法命中调整大小的边框。
    //其他平台(Windows/X11/macOS)保持原有行为：只有客户区内部的边框可调整大小
    const bool bIncludeShadow = VideoDriverUtil::IsWayland();
#else
    const bool bIncludeShadow = false;
#endif

    //1. 调整窗口大小的边框(最大化状态不可调整)
    int32_t nHitTest = SDL_HITTEST_NORMAL;
    if (!IsWindowMaximized() &&
        GetResizeHitTestResult(pt, rcClient, m_pOwner->OnNativeGetSizeBox(), bIncludeShadow, nHitTest)) {
        return nHitTest;
    }

    //2. 阴影区域不属于窗口的可交互区域(不能拖动、不能双击)，统一返回NORMAL
    if (!rcClient.ContainsPt(pt)) {
        return SDL_HITTEST_NORMAL;
    }

    //3. 标题栏区域：返回DRAGGABLE，拖动由SDL实现
    if (!IsPtInCaptionBar(pt)) {
        //其他，在工作区中
        return SDL_HITTEST_NORMAL;
    }
#if !defined (DUILIB_BUILD_FOR_WIN)
    //X11/macOS平台：SDL在鼠标按下时会调用命中测试函数(此时左键状态为按下)，
    //但按下事件被命中测试吞掉、不会派发给应用，因此在这里识别点击。
    //(Windows平台由系统默认处理双击标题栏；Wayland平台不会在按下时调用命中测试，
    // 由NativeWindow_SDL::OnCaptionPollTimer识别)
    //注意：命中测试在鼠标移动时也会被调用，用m_bCaptionPollButtonDown避免同一次按下被重复记录
    if ((m_nCaptionPollTimerId != 0) && !m_bCaptionPollButtonDown) {
        float fGlobalX = 0.0f;
        float fGlobalY = 0.0f;
        const SDL_MouseButtonFlags nButtons = SDL_GetGlobalMouseState(&fGlobalX, &fGlobalY);
        if ((nButtons & SDL_BUTTON_LMASK) != 0) {
            m_bCaptionPollButtonDown = true;
            ProcessCaptionDoubleClick(pt);
        }
    }
#endif
    //在标题栏范围内（SDL不支持HTSYSMENU和HTMAXBUTTON，此处实现与Windows默认的不同）
    return SDL_HITTEST_DRAGGABLE;
}

bool NativeWindow_SDL::IsPtInCaptionBar(const UiPoint& pt)
{
    if (IsUseSystemCaption() || IsWindowFullscreen() || (m_pOwner == nullptr)) {
        return false;
    }
    UiRect rcClient;
    GetClientRect(rcClient);

    //客户区域，排除掉阴影部分区域
    UiPadding rcCorner;
    m_pOwner->OnNativeGetShadowCorner(rcCorner);
    rcClient.Deflate(rcCorner);

    UiRect rcCaption;
    m_pOwner->OnNativeGetCaptionRect(rcCaption);
    //标题栏区域的矩形范围
    UiRect rcCaptionRect;
    rcCaptionRect.left = rcClient.left + rcCaption.left;
    rcCaptionRect.right = rcClient.right - rcCaption.right;
    rcCaptionRect.top = rcClient.top + rcCaption.top;
    rcCaptionRect.bottom = rcClient.top + rcCaption.bottom;
    if (!rcCaptionRect.ContainsPt(pt)) {
        return false;
    }
    //放在标题栏上的控件，视为工作区
    return !m_pOwner->OnNativeIsPtInCaptionBarControl(pt);
}

void NativeWindow_SDL::ProcessCaptionDoubleClick(const UiPoint& pt)
{
    if (m_pOwner == nullptr) {
        return;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland弹出窗口(xdg_popup)不支持交互式移动，未设置命中测试：
    //鼠标按下事件会正常派发给应用，双击由SDL自己识别，此处不再处理
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
        return;
    }
#endif
    if (!IsPtInCaptionBar(pt)) {
        //点击位置不在标题栏：清除记录，避免与后续点击组成误判的双击
        m_nLastCaptionClickTick = 0;
        return;
    }

    //SDL的命中测试会吞掉标题栏区域的鼠标按下事件，SDL无法统计双击次数，
    //这里根据连续两次点击的时间间隔和位置偏移自行判断双击
    const uint64_t nNow = SDL_GetTicks();
    const uint64_t nDoubleClickTime = 500;   //双击的时间间隔(毫秒)
    const int32_t nDoubleClickDistance = 4;  //双击时允许的位置偏移(像素)
    const int32_t nDx = pt.x - m_ptLastCaptionClick.x;
    const int32_t nDy = pt.y - m_ptLastCaptionClick.y;
    //去重：同一次按下可能被"按键状态"和"焦点丢失"两种方式各检测到一次，只按一次点击处理
    const bool bSameClick = (m_nLastCaptionClickTick != 0) &&
                            (nNow >= m_nLastCaptionClickTick) &&
                            ((nNow - m_nLastCaptionClickTick) <= 80) &&
                            (nDx >= -10) && (nDx <= 10) &&
                            (nDy >= -10) && (nDy <= 10);
    if (bSameClick) {
        return;
    }
    const bool bDoubleClick = (m_nLastCaptionClickTick != 0) &&
                              (nNow >= m_nLastCaptionClickTick) &&
                              ((nNow - m_nLastCaptionClickTick) <= nDoubleClickTime) &&
                              (nDx >= -nDoubleClickDistance) && (nDx <= nDoubleClickDistance) &&
                              (nDy >= -nDoubleClickDistance) && (nDy <= nDoubleClickDistance);
    if (!bDoubleClick) {
        m_nLastCaptionClickTick = (nNow != 0) ? nNow : 1;
        m_ptLastCaptionClick = pt;
        return;
    }

    //双击标题栏：由于此时窗口正处于交互式移动状态(xdg_toplevel_move/_NET_WM_MOVERESIZE)，
    //立即请求最大化会被窗口管理器忽略，需要等按键释放、移动结束后再执行
    m_nLastCaptionClickTick = 0;
    m_bCaptionPendingMaximize = true;
}

void NativeWindow_SDL::DoCaptionMaximizeRestore()
{
    if ((m_pOwner == nullptr) || !IsWindow()) {
        return;
    }
    //与Windows平台双击标题栏的默认行为一致：已最大化则还原，否则最大化
    const bool bRestore = IsWindowMaximized();
    if (bRestore) {
        ShowWindow(kSW_RESTORE);
    }
    else {
        ShowWindow(kSW_SHOW_MAXIMIZED);
    }
}

void NativeWindow_SDL::StartCaptionPoll()
{
#if !defined (DUILIB_BUILD_FOR_WIN)
    if ((m_sdlWindow == nullptr) || (m_pOwner == nullptr) || !IsWindow()) {
        return;
    }
    if (IsUseSystemCaption()) {
        return;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland弹出窗口未设置命中测试，鼠标事件正常派发，无需轮询
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
        return;
    }
#endif
    if (m_nCaptionPollTimerId != 0) {
        return;
    }
    if (!m_captionPollFlag) {
        m_captionPollFlag = std::make_shared<WeakFlag>();
    }
    //注意：不要清空上次点击的记录(m_nLastCaptionClickTick)，因为窗口交互移动会导致
    //轮询被反复停止/启动，清空后双击的第一次点击会被丢弃，导致双击无法识别
    m_bCaptionPollButtonDown = false;
    m_bCaptionPendingMaximize = false;
    m_nCaptionFocusLostCount = 0;
    m_bCaptionLastFocusOk = (SDL_GetMouseFocus() == m_sdlWindow);
    //4毫秒轮询一次：Wayland下鼠标按下的瞬间会启动交互式移动，合成器随后发送leave事件
    //(鼠标焦点变为空,且SDL会清空按键状态)，按下事件只在leave到达前的这一小段时间内可被采样到，
    //因此采样间隔必须远小于一帧(约16毫秒)，否则大部分按下会被漏掉
    m_nCaptionPollTimerId = GlobalManager::Instance().Timer().AddTimer(m_captionPollFlag,
        [this]() { OnCaptionPollTimer(); }, 4);
#endif
}

void NativeWindow_SDL::StopCaptionPoll()
{
    if (m_nCaptionPollTimerId != 0) {
        GlobalManager::Instance().Timer().RemoveTimer(m_nCaptionPollTimerId);
        m_nCaptionPollTimerId = 0;
    }
    m_captionPollFlag.reset();
    //保留上次点击的记录：双击判定依赖时间间隔(500毫秒内)，旧记录不会造成误判
    m_bCaptionPollButtonDown = false;
    m_bCaptionPendingMaximize = false;
    m_nCaptionFocusLostCount = 0;
    m_bCaptionLastFocusOk = true;
}

void NativeWindow_SDL::OnCaptionPollTimer()
{
    if ((m_sdlWindow == nullptr) || (m_pOwner == nullptr) || !IsWindow()) {
        StopCaptionPoll();
        return;
    }
    const bool bFocusOk = (SDL_GetMouseFocus() == m_sdlWindow);

    //获取鼠标位置：即使鼠标焦点丢失，SDL_GetMouseState仍返回最后一次的位置
    float fX = 0.0f;
    float fY = 0.0f;
    SDL_GetMouseState(&fX, &fY);
    UiPoint pt((int32_t)fX, (int32_t)fY);
    m_pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
    const bool bInCaption = IsPtInCaptionBar(pt);

    //焦点从本窗口变为空：在Wayland下，按下标题栏会启动交互式移动并立即丢失鼠标焦点，
    //而按下事件被SDL的命中测试吞掉（连按键状态也会被SDLK清空），
    //因此"焦点丢失"是按下事件唯一可靠的痕迹。正常把鼠标移出窗口也会失焦，
    //但此时最后位置不在标题栏区域，可据此区分。
    if (!bFocusOk && m_bCaptionLastFocusOk && !m_bCaptionPollButtonDown && bInCaption) {
        ProcessCaptionDoubleClick(pt);
    }
    m_bCaptionLastFocusOk = bFocusOk;

    if (!bFocusOk) {
        //鼠标焦点不在本窗口(Wayland窗口交互移动期间会短暂失焦)：
        //不能立即停止轮询，否则停止期间发生的下一次按下会被漏掉(导致双击识别失败)；
        //只有长时间失焦(约2秒，按4毫秒轮询间隔计算)才停止，避免定时器一直空转
        if (++m_nCaptionFocusLostCount > 500) {
            StopCaptionPoll();
        }
        return;
    }
    m_nCaptionFocusLostCount = 0;

    float fGlobalX = 0.0f;
    float fGlobalY = 0.0f;
    SDL_MouseButtonFlags nButtons = SDL_GetGlobalMouseState(&fGlobalX, &fGlobalY);
    const bool bLeftDown = (nButtons & SDL_BUTTON_LMASK) != 0;

    const bool bWasDown = m_bCaptionPollButtonDown;
    if (bLeftDown && !bWasDown) {
        //检测到左键按下：记录为一次标题栏点击（连续两次触发时进入待执行状态）
        ProcessCaptionDoubleClick(pt);
    }
    m_bCaptionPollButtonDown = bLeftDown;
    if (!bLeftDown && bWasDown) {
        //按键状态由按下变为松开：执行待执行的最大化/还原
        if (m_bCaptionPendingMaximize) {
            m_bCaptionPendingMaximize = false;
            DoCaptionMaximizeRestore();
        }
    }
    if (m_bCaptionPendingMaximize && !bLeftDown) {
        //双击由"焦点丢失"识别时，按键状态可能始终为0(已被SDL清空)，
        //此时焦点已恢复，说明交互式移动已结束，可以执行最大化/还原
        m_bCaptionPendingMaximize = false;
        DoCaptionMaximizeRestore();
    }
    if (!bLeftDown && !bInCaption) {
        //按键已释放且鼠标不在标题栏区域：停止轮询
        StopCaptionPoll();
    }
}

/** 设置窗口的Hit Test函数
* @param [in] pWindow 窗口
* @param [in] pOwner 自定义Hit Test的回调上下文(为nullptr时，使用系统默认的Hit Test)
*/
static void SetWindowHitTest(SDL_Window* pWindow, NativeWindow_SDL* pOwner)
{
    if (pWindow == nullptr) {
        return;
    }
    bool bRet = false;
    if (pOwner != nullptr) {
        bRet = SDL_SetWindowHitTest(pWindow, NativeWindow_SDL_HitTest, pOwner);
    }
    else {
        bRet = SDL_SetWindowHitTest(pWindow, nullptr, nullptr);
    }
    ASSERT_UNUSED_VARIABLE(bRet);
}

bool NativeWindow_SDL::IsEnableWindowHitTest() const
{
    if ((m_sdlWindow == nullptr) || IsUseSystemCaption()) {
        //使用系统标题栏时，使用系统默认的Hit Test
        return false;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下SDL弹出窗口(xdg_popup)不支持拖动/调整大小，无需设置Hit Test
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
        return false;
    }
#endif
    return true;
}

void NativeWindow_SDL::UpdateWindowHitTest()
{
    if (m_sdlWindow == nullptr) {
        return;
    }
    SetWindowHitTest(m_sdlWindow, IsEnableWindowHitTest() ? this : nullptr);
}

void NativeWindow_SDL::InitNativeWindow()
{
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return;
    }

    SDL_WindowID id = SDL_GetWindowID(m_sdlWindow);
    SetWindowFromID(id, this);

    //设置Hit Test函数
    UpdateWindowHitTest();

    if (!m_createParam.m_windowTitle.empty()) {
        std::string windowTitle = StringConvert::TToUTF8(m_createParam.m_windowTitle);
        bool nRet = SDL_SetWindowTitle(m_sdlWindow, windowTitle.c_str());
        ASSERT_UNUSED_VARIABLE(nRet);
    }

    if (m_createParam.m_bCenterWindow) {
        if ((m_createParam.m_nWidth <= 0) || (m_createParam.m_nHeight <= 0)) {
            //如果创建窗口时无法设置窗口居中，则在创建完成后设置窗口居中
            CenterWindow();
        }
    }

    //关联拖放操作
    SetEnableDragDrop(IsEnableDragDrop());
}

void NativeWindow_SDL::ClearNativeWindow()
{
    SDL_Renderer* sdlRenderer = m_sdlRenderer;
    SDL_Window* sdlWindow = m_sdlWindow;
    m_sdlRenderer = nullptr;
    m_sdlWindow = nullptr;

    //窗口已销毁：重置透明窗口状态，避免后续查询到过期的状态
    m_bIsLayeredWindow = true;
    m_bLayeredWindowSetBeforeCreate = false;

    //在销毁窗口之前，先记录父窗口：窗口销毁后，父窗口被遮挡的区域需要整窗重绘
    NativeWindow_SDL* pParentWindow = nullptr;
    if (sdlWindow != nullptr) {
        SDL_Window* sdlParentWindow = SDL_GetWindowParent(sdlWindow);
        if (sdlParentWindow != nullptr) {
            pParentWindow = NativeWindow_SDL::GetWindowFromID(SDL_GetWindowID(sdlParentWindow));
        }
    }

    if (sdlWindow != nullptr) {
        //销毁窗口前，先清除Hit Test函数，避免回调访问已释放的对象
        SetWindowHitTest(sdlWindow, nullptr);
        SDL_DestroyWindow(sdlWindow);
        sdlWindow = nullptr;
    }
    if (sdlRenderer != nullptr) {
        SDL_DestroyRenderer(sdlRenderer);
        sdlRenderer = nullptr;
    }

    //窗口销毁后，通知父窗口整窗重绘（仅macOS平台有效）：
    //弹出式窗口(例如DoModal对话框)销毁时，系统不会通知父窗口重绘被遮挡的区域，
    //父窗口会残留弹出式窗口的旧内容，因此需要通知父窗口重绘一次
    RepaintWindow(pParentWindow);

    m_pWindowDropTarget.reset();
}

void* NativeWindow_SDL::GetWindowHandle() const
{
    return m_sdlWindow;
}

DString NativeWindow_SDL::GetVideoDriverName() const
{
    return VideoDriverUtil::GetName();
}

DString NativeWindow_SDL::GetWindowRenderName() const
{
    DString renderName;
    if (m_sdlWindow != nullptr) {
        SDL_Renderer* sdlRenderer = SDL_GetRenderer(m_sdlWindow);
        if (sdlRenderer != nullptr) {
            const char* name = SDL_GetRendererName(sdlRenderer);
            if (name != nullptr) {
                renderName = StringConvert::UTF8ToT(std::string(name));
            }
        }
    }
    return renderName;
}

bool NativeWindow_SDL::IsWindow() const
{
    return (m_sdlWindow != nullptr) && (SDL_GetWindowID(m_sdlWindow) != 0);
}

bool NativeWindow_SDL::IsChildWindow() const
{
    return m_bChildWindow;
}

bool NativeWindow_SDL::SetParentWindow(NativeWindow_SDL* pParentWindow)
{
    ASSERT((pParentWindow != nullptr) && pParentWindow->IsWindow());
    if ((pParentWindow == nullptr) || !pParentWindow->IsWindow()) {
        return false;
    }
    if (!IsWindow()) {
        return false;
    }
    bool bRet = SDL_SetWindowParent(m_sdlWindow, pParentWindow->m_sdlWindow);
#ifdef DUILIB_BUILD_FOR_WIN
    ::SetParent(GetHWND(), pParentWindow->GetHWND());
#endif
    return bRet;
}

#ifdef DUILIB_BUILD_FOR_WIN

HWND NativeWindow_SDL::GetHWND() const
{
    if (!IsWindow()) {
        return nullptr;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    HWND hWnd = (HWND)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    if (!::IsWindow(hWnd)) {
        hWnd = nullptr;
    }
    return hWnd;
}

HMODULE NativeWindow_SDL::GetResModuleHandle() const
{
    if (!IsWindow()) {
        return nullptr;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    HMODULE hModule = (HMODULE)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, nullptr);
    ASSERT(hModule != nullptr);
    if (hModule == nullptr) {
        hModule = (HMODULE)GlobalManager::Instance().GetPlatformData();
    }
    if (hModule == nullptr) {
        hModule = ::GetModuleHandle(nullptr);
    }
    return hModule;
}

HDC NativeWindow_SDL::GetPaintDC() const
{
    if (!IsWindow()) {
        return nullptr;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    HDC hDC = (HDC)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HDC_POINTER, nullptr);
    ASSERT(hDC != nullptr);
    return hDC;
}

#endif //DUILIB_BUILD_FOR_WIN

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
bool NativeWindow_SDL::IsVideoDriverX11() const
{
    return VideoDriverUtil::IsX11();
}

bool NativeWindow_SDL::IsVideoDriverWayland() const
{
    return VideoDriverUtil::IsWayland();
}

size_t NativeWindow_SDL::GetX11DisplayPointer() const
{
    if (!IsWindow()) {
        return 0;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    size_t nWindowDisplay = (size_t)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
    return nWindowDisplay;
}

uint64_t NativeWindow_SDL::GetX11ScreenNumber() const
{
    if (!IsWindow()) {
        return 0;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    uint64_t nScreenNumber = (uint64_t)SDL_GetNumberProperty(propID, SDL_PROP_WINDOW_X11_SCREEN_NUMBER, 0);
    return nScreenNumber;
}

uint64_t NativeWindow_SDL::GetX11WindowNumber() const
{
    if (!IsWindow()) {
        return 0;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    uint64_t nWindowNumber = (uint64_t)SDL_GetNumberProperty(propID, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    return nWindowNumber;
}

size_t NativeWindow_SDL::GetWaylandDisplayPointer() const
{
    if (!IsWindow()) {
        return 0;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    size_t nWaylandDisplay = (size_t)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
    return nWaylandDisplay;
}

size_t NativeWindow_SDL::GetWaylandSurfacePointer() const
{
    if (!IsWindow()) {
        return 0;
    }
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    size_t nWaylandSurface = (size_t)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
    return nWaylandSurface;
}

void NativeWindow_SDL::UpdateShadowInputRegion(bool bEnableClickThrough)
{
#if defined (DUILIB_HAS_WAYLAND_CLIENT)
    if (!IsWindow() || !IsVideoDriverWayland()) {
        return;
    }
    m_bWaylandClickThrough = bEnableClickThrough;
    m_bWaylandInputRegionPending = true;
    UpdateWaylandInputRegion();
#else
    (void)bEnableClickThrough;
#endif
}

void NativeWindow_SDL::UpdateWaylandInputRegion()
{
#if defined (DUILIB_HAS_WAYLAND_CLIENT)
    if (!IsWindow() || !m_bWaylandInputRegionPending) {
        return;
    }
    const bool bClickThrough = m_bWaylandClickThrough;

    //获取阴影边距：阴影边距为空时(例如未启用阴影)，整个窗口都接收鼠标事件，不需要排除阴影区域
    UiPadding rcShadowCorner;
    if (m_pOwner != nullptr) {
        m_pOwner->OnNativeGetShadowCorner(rcShadowCorner);
    }
    const bool bApplyClickThrough = bClickThrough && !rcShadowCorner.IsEmpty();

    //计算应接收鼠标事件的区域：客户区去掉阴影部分，使用surface局部坐标
    //说明：surface局部坐标等于SDL窗口的逻辑坐标，而duilib的窗口坐标在启用像素密度时为物理像素，需要按比例换算
    UiRect rcInput;
    if (bApplyClickThrough) {
        int nWindowWidth = 0;
        int nWindowHeight = 0;
        if (!SDL_GetWindowSize(m_sdlWindow, &nWindowWidth, &nWindowHeight)) {
            return;
        }
        UiRect rcClient;
        GetClientRect(rcClient);
        if ((rcClient.Width() <= 0) || (rcClient.Height() <= 0) || (nWindowWidth <= 0) || (nWindowHeight <= 0)) {
            return;
        }
        //客户区大小，不含阴影大小，已经做过DPI缩放的值
        UiRect rcClientSize = rcClient;
        rcClientSize.Deflate(rcShadowCorner);

        //wl_region的坐标是surface局部坐标，不包含DPI缩放：
        //合成器内部会按DPI缩放比例把该区域换算为实际的像素区域，
        //因此阴影边距(已按DPI缩放)需要还原为未缩放的原值后再传入，
        //否则在非100%缩放下输入区域会偏离实际阴影区域，导致窗口边缘点击穿透
        uint32_t nDpiScale = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
        if (nDpiScale == 0) {
            nDpiScale = 100;
        }
        const float fDpiScale = 100.0f / (float)nDpiScale;
        const float fScaleX = (float)nWindowWidth / (float)rcClient.Width() * fDpiScale;
        const float fScaleY = (float)nWindowHeight / (float)rcClient.Height() * fDpiScale;
        rcInput.left = (int32_t)(rcShadowCorner.left * fScaleX);
        rcInput.top = (int32_t)(rcShadowCorner.top * fScaleY);
        rcInput.right = rcInput.left + (int32_t)(rcClientSize.Width() * fScaleX);
        rcInput.bottom = rcInput.top + (int32_t)(rcClientSize.Height() * fScaleY);

        //安全检查：输入区域必须有效，并且必须覆盖窗口的主要部分。
        //避免窗口尺寸/阴影信息未同步时计算出异常区域，导致整个窗口都无法接收鼠标事件
        //注意：输入区域使用未缩放的surface局部坐标，窗口尺寸需要换算到同一坐标系后再比较，
        //否则在非100%缩放下会误判(例如200%缩放下，窗口尺寸是输入区域坐标系的2倍)
        const int32_t nInputWindowWidth = (int32_t)((float)nWindowWidth * fDpiScale);
        const int32_t nInputWindowHeight = (int32_t)((float)nWindowHeight * fDpiScale);
        const bool bInvalidRegion = rcInput.IsEmpty() ||
                                    (rcInput.Width() * 2 < nInputWindowWidth) ||
                                    (rcInput.Height() * 2 < nInputWindowHeight);
        if (bInvalidRegion) {
            if (!m_bWaylandInvalidRegion) {
                //仅在状态发生变化时输出一次日志，避免窗口反复刷新时日志刷屏
                //(小窗口的阴影边距接近窗口尺寸时，会持续进入该分支，属于正常的兜底处理)
                m_bWaylandInvalidRegion = true;
                LogUtil::OutputLine(StringUtil::Printf(
                    _T("UpdateShadowInputRegion: 计算的输入区域无效，保持整个窗口接收鼠标事件")
                    _T(" (window=%dx%d, client=%dx%d, shadow=%d,%d,%d,%d, input=%d,%d,%d,%d)"),
                    nWindowWidth, nWindowHeight,
                    rcClient.Width(), rcClient.Height(),
                    rcShadowCorner.left, rcShadowCorner.top, rcShadowCorner.right, rcShadowCorner.bottom,
                    rcInput.left, rcInput.top, rcInput.right, rcInput.bottom));
            }
            rcInput.Clear();
        }
        else {
            m_bWaylandInvalidRegion = false;
        }
    }

    if (WaylandInputRegion::SetInputRegion(m_sdlWindow, bApplyClickThrough, rcInput)) {
        //设置成功，清除待处理状态；否则等后续事件中重试(等待wl_compositor对象就绪)
        m_bWaylandInputRegionPending = false;
    }
#endif
}

#endif

#if defined DUILIB_BUILD_FOR_MACOS
/** 获取NSView*指针
*/
void* NativeWindow_SDL::GetNSView() const
{
    if (!IsWindow()) {
        return nullptr;
    }
    return GetSDLWindowContentView(m_sdlWindow);
}

/** 获取GetNSWindow*指针
*/
void* NativeWindow_SDL::GetNSWindow() const
{
    if (!IsWindow()) {
        return nullptr;
    }
    SDL_PropertiesID propID = ::SDL_GetWindowProperties(m_sdlWindow);
    return ::SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
}
#endif

void NativeWindow_SDL::CloseWnd(int32_t nRet)
{
    m_closeParam = nRet;
    m_bCloseing = true;

    //异步关闭
    if (m_sdlWindow != nullptr) {
        SDL_Event sdlEvent;
        sdlEvent.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        sdlEvent.common.timestamp = 0;
        sdlEvent.window.data1 = 0;
        sdlEvent.window.data2 = 0;
        sdlEvent.window.windowID = SDL_GetWindowID(m_sdlWindow);
        bool nRetE = SDL_PushEvent(&sdlEvent);
        ASSERT_UNUSED_VARIABLE(nRetE);
    }
}

void NativeWindow_SDL::Close()
{
    //同步关闭
    m_bCloseing = true;
    if (m_pOwner == nullptr) {
        return;
    }

    //回调关闭事件
    bool bHandled = false;
    m_pOwner->OnNativeWindowCloseMsg(0, NativeMsg(0, 0, 0), bHandled);
    if (bHandled) {
        //拦截了关闭事件
        m_bCloseing = false;
        return;
    }

    //PreClose事件
    if (m_pOwner) {
        m_pOwner->OnNativePreCloseWindow();
    }

    //macOS平台：关闭窗口前，通知父窗口重绘被遮挡的区域，避免留下残影
    RepaintParentWindow();

    //关闭窗口
    ClearNativeWindow();
}

bool NativeWindow_SDL::IsClosingWnd() const
{
    return m_bCloseing;
}

int32_t NativeWindow_SDL::GetCloseParam() const
{
    return m_closeParam;
}

bool NativeWindow_SDL::IsLayeredWindow() const
{
    return m_bIsLayeredWindow;
}

bool NativeWindow_SDL::SetLayeredWindowAlpha(int32_t nAlpha)
{
    ASSERT(nAlpha >= 0 && nAlpha <= 255);
    if ((nAlpha < 0) || (nAlpha > 255)) {
        return false;
    }
    m_nLayeredWindowAlpha = static_cast<uint8_t>(nAlpha);
    return true;
}

uint8_t NativeWindow_SDL::GetLayeredWindowAlpha() const
{
    return m_nLayeredWindowAlpha;
}

bool NativeWindow_SDL::SetLayeredWindowOpacity(int32_t nAlpha)
{
    ASSERT(nAlpha >= 0 && nAlpha <= 255);
    if ((nAlpha < 0) || (nAlpha > 255)) {
        return false;
    }
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    m_nLayeredWindowOpacity = static_cast<uint8_t>(nAlpha);
    float opacity = 1.0f;//完全不透明
    if (m_nLayeredWindowOpacity != 255) {
        //支持不透明度设置
        opacity = 1.0f * nAlpha / 255.0f;
    }
    bool nRet = SDL_SetWindowOpacity(m_sdlWindow, opacity);
    ASSERT_UNUSED_VARIABLE(nRet);
    return nRet;
}

uint8_t NativeWindow_SDL::GetLayeredWindowOpacity() const
{
    return m_nLayeredWindowOpacity;
}

void NativeWindow_SDL::SetUseSystemCaption(bool bUseSystemCaption, bool bTrigerChangedCallback)
{
    ASSERT(!IsChildWindow());
    if (IsChildWindow()) {
        //子窗口模式下，不支持系统标题栏
        return;
    }
    //记录设置前的状态：属性值未变化时，跳过对窗口的重复设置（回调仍需执行）
    const bool bOldUseSystemCaption = IsUseSystemCaption();
    m_bUseSystemCaption = bUseSystemCaption;
    if (!IsWindow()) {
        return;
    }

#ifndef DUILIB_BUILD_FOR_WIN
    //目前Linux系统只有OpenGLES2这个Render支持窗口半透明，所以如果不支持时，强制使用系统标题栏
    bool bHasOpenGL = false;
    bool bOpenGLES2 = false;
    bool bSupportTransparent = true;
    QueryRenderProperties(_T(""), bHasOpenGL, bOpenGLES2, bSupportTransparent);
    if (!bSupportTransparent) {
        m_bUseSystemCaption = true;
    }
#endif

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (IsVideoDriverWayland()) {
        //Wayland下无法保证系统标题栏可用(详见SyncCreateWindowAttributes中的说明)，
        //统一使用duilib自绘标题栏，避免出现没有标题栏且无法拖动窗口的情况
        m_bUseSystemCaption = false;
    }
#endif

    //窗口创建时已按该状态设置过标题栏与Hit Test，状态未变化时无需重复设置
    bool bSkipWindowStyle = false;
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下SDL弹出窗口(xdg_popup)不支持系统标题栏，也不支持设置Hit Test
    bSkipWindowStyle = WaylandWindowHelper::IsPopupWindow(m_sdlWindow);
#endif
    if (!bSkipWindowStyle && (IsUseSystemCaption() != bOldUseSystemCaption)) {
        if (IsUseSystemCaption()) {
            //使用系统默认标题栏, 需要增加标题栏风格
            bool nRet = SDL_SetWindowBordered(m_sdlWindow, true);
            ASSERT_UNUSED_VARIABLE(nRet);

            //设置Hit Test函数为默认
            UpdateWindowHitTest();
        }
        else {
            //需要提前设置这个属性，在无边框的情况下，可以保持调整窗口大小的功能
            SDL_SetHint("SDL_BORDERLESS_RESIZABLE_STYLE", "true");
            bool nRet = SDL_SetWindowBordered(m_sdlWindow, false);
            ASSERT_UNUSED_VARIABLE(nRet);

            //设置Hit Test函数
            UpdateWindowHitTest();
        }
    }
    if (bTrigerChangedCallback) {
        m_pOwner->OnNativeUseSystemCaptionBarChanged();
    }
}

bool NativeWindow_SDL::IsUseSystemCaption() const
{
    return m_bUseSystemCaption;
}

bool NativeWindow_SDL::ShowSdlWindow()
{
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }
#if defined (DUILIB_BUILD_FOR_MACOS)
    //macOS平台：SDL(Cocoa)在窗口显示时，会把带父窗口的窗口重新排列，
    //导致窗口先出现在初始位置(父窗口左上角/创建时的位置)，然后再跳转到目标位置，并留下绘制残留；
    //另外SDL(Cocoa)在设置窗口大小时，会使用创建窗口时的初始坐标重新定位窗口。
    //因此在显示窗口的前后，各设置一次窗口位置（显示前同时设置窗口大小），确保窗口首次可见时就在目标位置。
    SDL_Window* sdlParentWindow = SDL_GetWindowParent(m_sdlWindow);
    const bool bAdjustPos = !IsChildWindow() &&
                            ((sdlParentWindow != nullptr) || ((m_createParam.m_dwStyle & kWS_POPUP) != 0)) &&
                            (m_ptInitWindow.x != kCW_USEDEFAULT) && (m_ptInitWindow.y != kCW_USEDEFAULT);
    if (!bAdjustPos) {
        return SDL_ShowWindow(m_sdlWindow);
    }
    const bool bAdjustSize = (m_szInitWindow.cx > 0) && (m_szInitWindow.cy > 0);
    //先设置窗口大小，再设置窗口位置：SDL(Cocoa)设置窗口大小时，会使用创建时的初始坐标重新定位窗口
    if (bAdjustSize) {
        SDL_SetWindowSize(m_sdlWindow, m_szInitWindow.cx, m_szInitWindow.cy);
    }
    SDL_SetWindowPosition(m_sdlWindow, m_ptInitWindow.x, m_ptInitWindow.y);
    SDL_SyncWindow(m_sdlWindow);
    bool bRet = SDL_ShowWindow(m_sdlWindow);
    //窗口显示后，再修正一次窗口位置(此时窗口内容尚未绘制，用户看不到窗口的位置变化)
    //注意：此处不能设置窗口大小，否则SDL(Cocoa)会使用创建窗口时的初始坐标重新定位已经显示的窗口，
    //导致窗口闪跳，并在原地留下绘制残留
    SDL_SetWindowPosition(m_sdlWindow, m_ptInitWindow.x, m_ptInitWindow.y);
    SDL_SyncWindow(m_sdlWindow);
    //窗口显示并定位完成后，异步通知父窗口整窗重绘：
    //macOS(Cocoa)显示带父窗口的窗口时，会先按创建位置合成一帧，然后再移动到目标位置；
    //窗口移走后，父窗口在该区域留下的旧像素不会被系统可靠修复，
    //用户移动鼠标触发父窗口局部绘制时，就会看到弹出式窗口的残影。
    //此处必须使用异步重绘(Invalidate)，不能在AppKit的绘制周期内同步提交绘制结果
    RepaintParentWindow();
    return bRet;
#else
    bool bRet = SDL_ShowWindow(m_sdlWindow);
    //X11/Wayland平台的窗口映射由窗口管理器异步完成，而 SDL_ShowWindow 内部会同步派发一个
    //EXPOSED 事件（此时窗口尚未真正映射），在该事件的回调中绘制的首帧会被X服务器丢弃；
    //窗口真正映射后，系统通常不会再补发暴露事件，导致界面一直空白，直到最小化还原等
    //操作再次触发 EXPOSED 才显示（部分界面带定时器/动画时，靠后续局部绘制掩盖了这个问题）。
    //这里先等待窗口状态（映射）生效，再请求一次完整绘制，确保首帧在窗口可显示之后提交。
    SDL_SyncWindow(m_sdlWindow);
    UiRect rcClient;
    GetClientRect(rcClient);
    if (!rcClient.IsEmpty()) {
        Invalidate(rcClient);
    }
    return bRet;
#endif
}

void NativeWindow_SDL::AdjustPopupWindowPosition()
{
#if defined (DUILIB_BUILD_FOR_MACOS)
    if ((m_sdlWindow == nullptr) || IsChildWindow() || !IsWindowVisible()) {
        return;
    }
    SDL_Window* sdlParentWindow = SDL_GetWindowParent(m_sdlWindow);
    if ((sdlParentWindow == nullptr) && ((m_createParam.m_dwStyle & kWS_POPUP) == 0)) {
        return;
    }
    if ((m_ptInitWindow.x == kCW_USEDEFAULT) || (m_ptInitWindow.y == kCW_USEDEFAULT)) {
        return;
    }
    //只修正窗口的位置：窗口大小已经在显示前设置，此处设置窗口大小会导致窗口位置被重置
    SDL_SetWindowPosition(m_sdlWindow, m_ptInitWindow.x, m_ptInitWindow.y);
    //窗口位置被修正后，父窗口被让出的区域也需要重绘（原因同ShowSdlWindow中的说明）
    RepaintParentWindow();
#endif
}

void NativeWindow_SDL::RepaintParentWindow()
{
#if defined (DUILIB_BUILD_FOR_MACOS)
    if (m_sdlWindow == nullptr) {
        return;
    }
    SDL_Window* sdlParentWindow = SDL_GetWindowParent(m_sdlWindow);
    if (sdlParentWindow == nullptr) {
        return;
    }
    RepaintWindow(NativeWindow_SDL::GetWindowFromID(SDL_GetWindowID(sdlParentWindow)));
#endif
}

void NativeWindow_SDL::RepaintWindow(NativeWindow_SDL* pWindow)
{
#if defined (DUILIB_BUILD_FOR_MACOS)
    if (pWindow == nullptr) {
        return;
    }
    //使用窗口自己的客户区坐标（开启像素密度时是像素坐标，与绘制时使用的坐标一致），
    //不能直接使用SDL_GetWindowSize返回的逻辑尺寸，否则高DPI下只会重绘左上角的一部分区域
    UiRect rcClient;
    pWindow->GetClientRect(rcClient);
    if (rcClient.IsEmpty()) {
        return;
    }
    //通知窗口整窗重绘：窗口可能只做过局部绘制，被弹出式窗口遮挡的区域会残留旧内容
    pWindow->Invalidate(rcClient);
#else
    UNUSED_VARIABLE(pWindow);
#endif
}

bool NativeWindow_SDL::ShowWindow(ShowWindowCommands nCmdShow)
{
    ASSERT(IsWindow());
    if (m_sdlWindow == nullptr) {
        return false;
    }
    if (m_bFullscreen) {
        //先退出全屏
        ExitFullscreen();
    }
    if (IsChildWindow()) {
        //子窗口：只支持显示和隐藏
        if (nCmdShow != kSW_HIDE) {
            nCmdShow = kSW_SHOW;
        }
    }
    bool nRet = false;
    switch(nCmdShow)
    {
    case kSW_HIDE:
        nRet = SDL_HideWindow(m_sdlWindow);
        //macOS平台：窗口隐藏后，通知父窗口重绘被遮挡的区域，避免留下残影
        RepaintParentWindow();
        break;
    case kSW_SHOW:
    case kSW_SHOW_NORMAL:
        {
            const bool bActivate = SDL_GetHintBoolean(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, true);
            //"不抢焦点"的窗口（浮层、弹出层等）不能激活：否则会抢走宿主窗口的键盘焦点，
            //导致宿主窗口先失焦、随后又收回焦点，浮层因此被遮挡或被提前关闭
            const bool bKeepActivate = !IsWindowNoActivate();
            if (bActivate != bKeepActivate) {
                SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, bKeepActivate ? "true" : "false");
            }
            nRet = ShowSdlWindow();
            if (bActivate != bKeepActivate) {
                SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, bActivate ? "true" : "false");
            }
            if (bKeepActivate) {
                //调整窗口的Z-Order，避免有时候窗口不显示的问题
                SDL_RaiseWindow(m_sdlWindow);
            }
            else {
                //不激活的前提下把窗口置顶（SDL_RaiseWindow 会激活窗口，此处不能使用）
                SetWindowPos(nullptr, InsertAfterFlag::kHWND_TOP, 0, 0, 0, 0,
                             kSWP_NOMOVE | kSWP_NOSIZE | kSWP_NOACTIVATE);
            }
            //macOS平台：窗口激活后，再修正一次弹出式窗口的位置
            AdjustPopupWindowPosition();
        }        
        break;
    case kSW_SHOW_NA:
    case kSW_SHOW_NOACTIVATE:
        {
            const bool bActivate = SDL_GetHintBoolean(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, true);
            if (bActivate) {
                SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "false");
                ASSERT(SDL_GetHintBoolean(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, true) == false);
            }
            nRet = ShowSdlWindow();
            if (bActivate) {
                SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "true");
                ASSERT(SDL_GetHintBoolean(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, true) == true);
            }
        }
        break;
    case kSW_MINIMIZE:
    case kSW_SHOW_MINIMIZED:
        nRet = SDL_MinimizeWindow(m_sdlWindow);
        break;
    case kSW_SHOW_MAXIMIZED:
        if (!IsWindowMaximizable()) {
            //不支持最大化的窗口(弹出窗口、固定尺寸窗口、工具窗口等)：不执行最大化操作
            return false;
        }
        nRet = SDL_MaximizeWindow(m_sdlWindow);
        break;
    case kSW_SHOW_MIN_NOACTIVE:
        //不支持No Active
        nRet = SDL_MinimizeWindow(m_sdlWindow);
        break;
    case kSW_RESTORE:
        //不按“是否支持最大化”拦截：窗口可能被窗口管理器外部最大化(如平铺式窗口管理器)，
        //此时必须允许还原；SDL_RestoreWindow 同时承担“还原最大化窗口”、“还原最小化窗口”
        //和“重新显示窗口”的职责
        nRet = SDL_RestoreWindow(m_sdlWindow);
        break;
    default:
        ASSERT(false);
        break;
    }
    return nRet;
}

void NativeWindow_SDL::ShowModalFake(NativeWindow_SDL* pParentWindow)
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return;
    }
    ASSERT(!IsChildWindow());
    if (IsChildWindow()) {
        return;
    }
    if ((pParentWindow != nullptr) && !pParentWindow->IsWindow()) {
        pParentWindow = nullptr;
    }
    if (pParentWindow != nullptr) {
        pParentWindow->EnableWindow(false);
        //设置父窗口和模态属性(必须在显示窗口之前设置：窗口显示后修改父子关系，
        //macOS(Cocoa)会重新排列窗口，导致窗口出现位置异常)
        bool nRet = SDL_SetWindowParent(m_sdlWindow, pParentWindow->m_sdlWindow);
        ASSERT_UNUSED_VARIABLE(nRet);
        nRet = SDL_SetWindowModal(m_sdlWindow, true);
        ASSERT_UNUSED_VARIABLE(nRet);
        m_bFakeModal = true;
    }
    ShowWindow(kSW_SHOW_NORMAL);
}

void NativeWindow_SDL::OnCloseModalFake(NativeWindow_SDL* pParentWindow)
{
    if (IsFakeModal()) {
        if (pParentWindow != nullptr) {
            pParentWindow->EnableWindow(true);
            pParentWindow->SetWindowFocus();
        }
        m_bFakeModal = false;
    }
}

bool NativeWindow_SDL::IsFakeModal() const
{
    return m_bFakeModal;
}

bool NativeWindow_SDL::IsDoModal() const
{
    return m_bDoModal;
}

NativeWindow_SDL* NativeWindow_SDL::GetVisibleModalChildWindow() const
{
    if (m_sdlWindow == nullptr) {
        return nullptr;
    }
    for (const auto& iter : s_windowIDMap) {
        NativeWindow_SDL* pNativeWindow = iter.second;
        if ((pNativeWindow == nullptr) || (pNativeWindow == this) || (pNativeWindow->m_sdlWindow == nullptr)) {
            continue;
        }
        //只处理直接子窗口
        if (SDL_GetWindowParent(pNativeWindow->m_sdlWindow) != m_sdlWindow) {
            continue;
        }
        //只处理可见的模态子窗口
        SDL_WindowFlags nFlags = SDL_GetWindowFlags(pNativeWindow->m_sdlWindow);
        if ((nFlags & SDL_WINDOW_MODAL) && ((nFlags & SDL_WINDOW_HIDDEN) == 0)) {
            return pNativeWindow;
        }
    }
    return nullptr;
}

void NativeWindow_SDL::CenterWindow()
{  
    ASSERT(IsWindow());
    SDL_Window* pCenterWindow = SDL_GetWindowParent(m_sdlWindow);
    int32_t xLeft = 0;
    int32_t yTop = 0;
    if (CalculateCenterWindowPos(pCenterWindow, xLeft, yTop)) {
        SetWindowPos(nullptr, InsertAfterFlag(), xLeft, yTop, -1, -1, kSWP_NOSIZE | kSWP_NOZORDER | kSWP_NOACTIVATE);
    }    
}

bool NativeWindow_SDL::CalculateCenterWindowPos(SDL_Window* pCenterWindow, int32_t& xPos, int32_t& yPos) const
{
    //当前窗口的宽度和高度
    int32_t nWindowWidth = 0;
    int32_t nWindowHeight = 0;
    if (IsWindow()) {
        UiRect rcDlg;
        GetWindowRect(rcDlg);
        nWindowWidth = rcDlg.Width();
        nWindowHeight = rcDlg.Height();
    }
    else {
        if ((m_createParam.m_nWidth <= 0) || (m_createParam.m_nHeight <= 0)) {
            //当前的窗口宽度未知，无法计算
            return false;
        }
        nWindowWidth = m_createParam.m_nWidth;
        nWindowHeight = m_createParam.m_nHeight;
    }

    UiRect rcArea;
    UiRect rcCenter;
    UiRect rcMonitor;
    GetMonitorRect(pCenterWindow != nullptr ? pCenterWindow : m_sdlWindow, rcMonitor, rcArea);
    if (pCenterWindow == nullptr) {
        rcCenter = rcArea;
    }
    else if (SDL_GetWindowFlags(pCenterWindow) & SDL_WINDOW_MINIMIZED) {
        rcCenter = rcArea;
    }
    else {
        GetWindowRect(pCenterWindow, rcCenter);
    }

    // Find dialog's upper left based on rcCenter
    int32_t xLeft = rcCenter.CenterX() - nWindowWidth / 2;
    int32_t yTop = rcCenter.CenterY() - nWindowHeight / 2;

    // The dialog is outside the screen, move it inside
    if (xLeft < rcArea.left) {
        xLeft = rcArea.left;
    }
    else if (xLeft + nWindowWidth > rcArea.right) {
        xLeft = rcArea.right - nWindowWidth;
    }
    if (yTop < rcArea.top) {
        yTop = rcArea.top;
    }
    else if (yTop + nWindowHeight > rcArea.bottom) {
        yTop = rcArea.bottom - nWindowHeight;
    }
    xPos = xLeft;
    yPos = yTop;
    return true;
}

void NativeWindow_SDL::SetWindowAlwaysOnTop(bool bOnTop)
{
    ASSERT(IsWindow() && !IsChildWindow());
    if (!IsWindow() || IsChildWindow()) {
        return;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow)) {
        //Wayland下SDL弹出窗口(xdg_popup)天然位于父窗口之上，且不支持置顶属性
        return;
    }
#endif
    bool nRet = SDL_SetWindowAlwaysOnTop(m_sdlWindow, bOnTop ? true : false);
    ASSERT_UNUSED_VARIABLE(nRet);
}

bool NativeWindow_SDL::IsWindowAlwaysOnTop() const
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    SDL_WindowFlags nFlags = SDL_GetWindowFlags(m_sdlWindow);
    return (nFlags & SDL_WINDOW_ALWAYS_ON_TOP) ? true : false;
}

bool NativeWindow_SDL::SetWindowForeground()
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    //窗口对象的生命周期标志：激活过程可能触发回调并销毁窗口
    const bool bHasOwner = (m_pOwner != nullptr);
    const std::weak_ptr<WeakFlag> ownerFlag = bHasOwner ? m_pOwner->GetWeakFlag() : std::weak_ptr<WeakFlag>();
    //使用局部窗口指针：回调中窗口可能被销毁，之后不能再访问成员变量m_sdlWindow
    SDL_Window* pWindow = m_sdlWindow;
    if (IsWindowNoActivate()) {
        //"不抢焦点"的窗口不能激活：只做不激活的置顶。
        //SDL_RaiseWindow 内部会调用 SetForegroundWindow 激活窗口，抢走宿主窗口的键盘焦点，
        //使宿主窗口先失焦、随后又收回焦点，导致弹层被遮挡或被提前关闭
        bool bRet = SetWindowPos(nullptr, InsertAfterFlag::kHWND_TOP, 0, 0, 0, 0,
                                 kSWP_NOMOVE | kSWP_NOSIZE | kSWP_NOACTIVATE);
        return bRet;
    }
    bool bRet = SDL_RaiseWindow(pWindow);
    ASSERT(bRet);
    if (bHasOwner && ownerFlag.expired()) {
        //窗口在激活回调中被销毁，不再访问成员
        return bRet;
    }
    //macOS平台：窗口激活后，再修正一次弹出式窗口的位置
    AdjustPopupWindowPosition();
//#ifdef _DEBUG
//    备注：这里有时候会出现条件不成立的情况，暂时未发现影响功能
//    auto pKeyboardFocus = SDL_GetKeyboardFocus();
//    ASSERT(pKeyboardFocus == m_sdlWindow);
//#endif
    return bRet;
}

bool NativeWindow_SDL::IsWindowForeground() const
{
    if (!IsWindow()) {
        return false;
    }
    return (SDL_GetKeyboardFocus() == m_sdlWindow) ? true : false;
}

bool NativeWindow_SDL::SetWindowFocus()
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    //窗口对象的生命周期标志：激活过程可能触发回调并销毁窗口
    const bool bHasOwner = (m_pOwner != nullptr);
    const std::weak_ptr<WeakFlag> ownerFlag = bHasOwner ? m_pOwner->GetWeakFlag() : std::weak_ptr<WeakFlag>();
    //使用局部窗口指针：回调中窗口可能被销毁，之后不能再访问成员变量m_sdlWindow
    SDL_Window* pWindow = m_sdlWindow;
    SDL_Window* pKeyboardFocus = SDL_GetKeyboardFocus();
    if (pKeyboardFocus != pWindow) {
        SetWindowForeground();
        if (bHasOwner && ownerFlag.expired()) {
            //窗口在激活回调中被销毁
            return false;
        }
        pKeyboardFocus = SDL_GetKeyboardFocus();
    }
    return (pKeyboardFocus == pWindow) ? true : false;
}

bool NativeWindow_SDL::IsWindowFocused() const
{
    if (!IsWindow()) {
        return false;
    }
    return (SDL_GetKeyboardFocus() == m_sdlWindow) ? true : false;
}

bool NativeWindow_SDL::IsWindowActive() const
{
    if (!IsWindow()) {
        return false;
    }
    //SDL没有独立的"窗口激活"查询接口，使用键盘输入焦点作为等效信号
    return (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_INPUT_FOCUS) != 0;
}

void NativeWindow_SDL::CheckSetWindowFocus()
{
    //先保存平台窗口句柄：SetWindowFocus会派发焦点事件，回调中窗口可能被销毁
#if defined (DUILIB_BUILD_FOR_WIN)
    HWND hWnd = GetHWND();
#elif defined (DUILIB_BUILD_FOR_MACOS)
    void* pNSWindow = GetNSWindow();
#elif defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    uint64_t nX11Window = GetX11WindowNumber();
#endif
    if (!IsWindowFocused()) {
        const bool bHasOwner = (m_pOwner != nullptr);
        const std::weak_ptr<WeakFlag> ownerFlag = bHasOwner ? m_pOwner->GetWeakFlag() : std::weak_ptr<WeakFlag>();
        SetWindowFocus();
        if (bHasOwner && ownerFlag.expired()) {
            //窗口在激活回调中被销毁
            return;
        }
    }
#if defined (DUILIB_BUILD_FOR_WIN)
    //当存在子窗口时，SDL获取的焦点窗口存在问题，不正确，需要补充检查（影响RichEdit输入）
    if (::GetFocus() != hWnd) {
        ::SetFocus(hWnd);
    }
#elif defined (DUILIB_BUILD_FOR_MACOS)
    SetFocus_MacOS(pNSWindow);
#elif defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    SetFocus_Linux(nX11Window);
#endif
}

bool NativeWindow_SDL::IsWindowNoActivate() const
{
    return (m_createParam.m_dwExStyle & kWS_EX_NOACTIVATE) != 0;
}

bool NativeWindow_SDL::IsOwnedWindow(SDL_Window* pWindow) const
{
    if ((pWindow == nullptr) || (m_sdlWindow == nullptr)) {
        return false;
    }
    //沿SDL窗口的Parent链向上查找，最大深度作为保护，避免异常数据导致死循环
    const int32_t kMaxParentDepth = 64;
    SDL_Window* pParent = pWindow;
    for (int32_t nDepth = 0; (nDepth < kMaxParentDepth) && (pParent != nullptr); ++nDepth) {
        pParent = SDL_GetWindowParent(pParent);
        if (pParent == nullptr) {
            return false;
        }
        if (pParent == m_sdlWindow) {
            return true;
        }
    }
    return false;
}

void NativeWindow_SDL::NotifyParentChainDeactivated(SDL_Window* pNewFocusWindow)
{
    if (m_pOwner == nullptr) {
        return;
    }
    //当前窗口的生命周期标志：通知回调中可能把当前窗口一并销毁
    const std::weak_ptr<WeakFlag> selfFlag = m_pOwner->GetWeakFlag();
    //沿SDL窗口的Parent链向上查找，最大深度作为保护，避免异常数据导致死循环
    const int32_t kMaxParentDepth = 64;
    SDL_Window* pParent = SDL_GetWindowParent(m_sdlWindow);
    for (int32_t nDepth = 0; (nDepth < kMaxParentDepth) && (pParent != nullptr); ++nDepth) {
        NativeWindow_SDL* pParentNative = GetWindowFromID(SDL_GetWindowID(pParent));
        if ((pParentNative != nullptr) && (pParentNative->m_pOwner != nullptr)) {
            //新焦点窗口属于该Parent(是其自身或被其拥有的窗口)时，该Parent保持激活；
            //否则该Parent确实已不在前台，需要同步切换为非激活状态
            if ((pNewFocusWindow != pParent) && !pParentNative->IsOwnedWindow(pNewFocusWindow)) {
                //祖先窗口的生命周期标志：回调中可能销毁该祖先窗口
                const std::weak_ptr<WeakFlag> parentFlag = pParentNative->m_pOwner->GetWeakFlag();
                bool bHandled = false;
                pParentNative->m_pOwner->OnNativeActivateMsg(false, NativeMsg(SDL_EVENT_WINDOW_FOCUS_LOST, 0, 0), bHandled);
                if (selfFlag.expired() || parentFlag.expired()) {
                    //回调中窗口被销毁，Parent链已不可靠，停止继续访问
                    return;
                }
            }
        }
        pParent = SDL_GetWindowParent(pParent);
    }
}

LRESULT NativeWindow_SDL::PostMsg(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    //ASSERT(IsWindow());
    if (!IsWindow()) {
        return -1;
    }

    ASSERT((uMsg > SDL_EVENT_USER) && (uMsg < SDL_EVENT_LAST));
    if ((uMsg <= SDL_EVENT_USER) || (uMsg >= SDL_EVENT_LAST)) {
        return -1;
    }
    
    SDL_Event sdlEvent;
    sdlEvent.type = uMsg;
    sdlEvent.common.timestamp = 0;
    sdlEvent.user.type = uMsg;
    sdlEvent.user.reserved = 0;
    sdlEvent.user.timestamp = 0;
    sdlEvent.user.code = uMsg;
    sdlEvent.user.data1 = (void*)wParam;
    sdlEvent.user.data2 = (void*)lParam;
    sdlEvent.user.windowID = SDL_GetWindowID(m_sdlWindow);
    bool nRet = SDL_PushEvent(&sdlEvent);
    ASSERT(nRet);
    return nRet ? 0 : -1;
}

void NativeWindow_SDL::PostQuitMsg(int32_t /*nExitCode*/)
{
    SDL_Event sdlEvent;
    sdlEvent.type = SDL_EVENT_QUIT;
    sdlEvent.common.timestamp = 0;
    bool nRet = SDL_PushEvent(&sdlEvent);
    ASSERT_UNUSED_VARIABLE(nRet);
}

bool NativeWindow_SDL::EnterFullscreen()
{
    ASSERT(IsWindow());
    if (m_sdlWindow == nullptr) {
        return false;
    }
    if (IsWindowMinimized() || IsChildWindow()) {
        //最小化或者子窗口，不允许激活全屏
        return false;
    }
    if (m_bFullscreen) {
        return true;
    }
    if (!IsWindowFullscreenSupported()) {
        //不受窗口管理器管理的窗口(弹出窗口、X11 工具窗口等)、嵌入的子窗口，
        //以及 X11 下不可调整大小的窗口，不允许进入全屏
        return false;
    }
    m_bFullscreen = true;
    m_bFullscreenExiting = false;
    m_bFullscreenMaximized = IsWindowMaximized();
    if (m_bFullscreenMaximized) {
        //如果窗口最大化，先还原，再进入全屏（因部分平台在最大化进入全屏后，退出全面时逻辑异常），退出全屏时再重新最大化
        SDL_RestoreWindow(m_sdlWindow);
    }

    m_lastWindowFlags = ::SDL_GetWindowFlags(m_sdlWindow);
    if (m_lastWindowFlags & SDL_WINDOW_RESIZABLE) {
        //需要去掉可调整窗口大小的属性，否则在部分平台下无法正常设置全屏
        SDL_SetWindowResizable(m_sdlWindow, false);
    }
#if defined (DUILIB_BUILD_FOR_WIN)
    //全屏时，必须禁用系统阴影，否则内容显示不全
    if (IsSystemShadowEnabled()) {
        ModifyDwmStyle(GetHWND(), NativeWindowShadowType::kShadowSystemDisabled);
    }
#endif

#if defined (__APPLE__)
    //设置特定显示模式，使 SDL 使用独占全屏（绕过 Spaces），避免全屏拉伸动画
    //同时 allow_spaces 保持默认 1，日常窗口正常有系统阴影
    SDL_DisplayID displayID = SDL_GetDisplayForWindow(m_sdlWindow);
    if (displayID != 0) {
        const SDL_DisplayMode* desktopMode = SDL_GetDesktopDisplayMode(displayID);
        if (desktopMode) {
            SDL_SetWindowFullscreenMode(m_sdlWindow, desktopMode);
        }
    }
#endif

    bool nRet = SDL_SetWindowFullscreen(m_sdlWindow, true);
    ASSERT_UNUSED_VARIABLE(nRet);

    m_pOwner->OnNativeWindowEnterFullscreen();
    return true;
}

bool NativeWindow_SDL::ExitFullscreen()
{
    ASSERT(IsWindow());
    if (m_sdlWindow == nullptr) {
        return false;
    }
    if (!m_bFullscreen) {
        return false;
    }
    if (m_bFullscreenExiting) {
        return false;
    }
    m_bFullscreenExiting = true;//避免重复进入退出流程

    bool nRet = SDL_SetWindowFullscreen(m_sdlWindow, false);
    ASSERT_UNUSED_VARIABLE(nRet);

#if defined (__APPLE__)
    //清除独占全屏模式，恢复默认的桌面全屏行为（Spaces）
    SDL_SetWindowFullscreenMode(m_sdlWindow, nullptr);
    //退出全屏后需要恢复窗口阴影（SDL 在独占全屏退出时可能未正确恢复）
    ModifyNsWindowShadowType(GetNSWindow(), m_systemShadowType, IsUseSystemCaption());
    //延迟再设置一次，确保 SDL 异步重置 style mask 后依然能恢复系统圆角
    RestoreWindowShadowAfterFullscreen(GetNSWindow(), m_systemShadowType, IsUseSystemCaption());
#endif

    if (m_lastWindowFlags & SDL_WINDOW_RESIZABLE) {
        //需要恢复可调整窗口大小的属性
        SDL_SetWindowResizable(m_sdlWindow, true);
    }

    m_bFullscreen = false;
    m_bFullscreenExiting = false;

    if (m_bFullscreenMaximized) {
        m_bFullscreenMaximized = false;
        //如果窗口最大化，先还原，再进入全屏（因部分平台在最大化进入全屏后，退出全面时逻辑异常），退出全屏时再重新最大化
        SDL_MaximizeWindow(m_sdlWindow);
    }

#if defined (DUILIB_BUILD_FOR_WIN)
    if (IsSystemShadowEnabled()) {
        ModifyDwmStyle(GetHWND(), m_systemShadowType);
    }
#endif
    m_pOwner->OnNativeWindowExitFullscreen();
    return true;
}

bool NativeWindow_SDL::IsWindowMaximized() const
{
    ASSERT(IsWindow());
    bool bWindowMaximized = false;
    if (m_sdlWindow != nullptr) {
        SDL_WindowFlags nFlags = SDL_GetWindowFlags(m_sdlWindow);
        bWindowMaximized = nFlags & SDL_WINDOW_MAXIMIZED;
    }
    return bWindowMaximized;
}

bool NativeWindow_SDL::IsWMManagedWindow() const
{
    if (!IsWindow() || (m_sdlWindow == nullptr)) {
        return false;
    }
    //子窗口(嵌入到父窗口中的窗口)：不具备最大化和全屏的能力
    if (IsChildWindow()) {
        return false;
    }

    const SDL_WindowFlags windowFlags = SDL_GetWindowFlags(m_sdlWindow);

    //弹出窗口(菜单/下拉框/Tooltip)：X11 下为 override-redirect 窗口，Wayland 下为 xdg_popup，
    //不受窗口管理器管理，不存在最大化和全屏的概念
    if ((windowFlags & (SDL_WINDOW_POPUP_MENU | SDL_WINDOW_TOOLTIP)) != 0) {
        return false;
    }

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //X11 下的工具窗口(WS_EX_TOOLWINDOW)：窗口类型为 _NET_WM_WINDOW_TYPE_UTILITY，且设置了 WM_TRANSIENT_FOR，
    //Mutter/KWin 等窗口管理器认为此类窗口不可最大化、不可全屏，收到请求后会直接忽略
    //(Wayland 下没有窗口类型的概念，SDL 的 UTILITY 窗口仍是 xdg_toplevel，可以最大化，因此不做限制)
    if (!VideoDriverUtil::IsWayland() && ((windowFlags & SDL_WINDOW_UTILITY) != 0)) {
        return false;
    }
#endif
    return true;
}

bool NativeWindow_SDL::IsWindowMaximizable() const
{
    if (!IsWMManagedWindow()) {
        return false;
    }

    //不支持调整窗口大小的窗口(固定尺寸)：
    //  X11：SDL 把 WM_NORMAL_HINTS 中的 PMinSize 和 PMaxSize 设置为相同值，窗口管理器按 fixed-size 处理；
    //  Wayland：xdg_toplevel 的尺寸约束为 min == max，最大化请求不会改变窗口尺寸；
    //  macOS：NSWindow 没有 NSWindowStyleMaskResizable，zoom 按钮不可用
    if ((SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_RESIZABLE) == 0) {
        return false;
    }
    return true;
}

bool NativeWindow_SDL::IsWindowFullscreenSupported() const
{
    if (!IsWindow() || (m_sdlWindow == nullptr)) {
        //窗口尚未创建或已经销毁
        return false;
    }
    if (IsWindowFullscreen()) {
        //已处于全屏状态：全屏能力已被实际验证
        //(X11 下进入全屏时 SDL 会临时去掉 RESIZABLE 属性，不能再用该属性判定)
        return true;
    }
    if (!IsWMManagedWindow()) {
        return false;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //X11(非 Wayland)下，窗口管理器会对“不可调整大小”的窗口关闭全屏能力：
    //  Mutter(recalc_window_features): !has_resize_func 时 has_fullscreen_func = FALSE，
    //  仅当窗口的 size hints 恰好等于整个屏幕尺寸时才保留全屏能力；
    //  而 SDL 在窗口不可调整大小时会把 WM_NORMAL_HINTS 的 PMinSize 和 PMaxSize 设为相同值，
    //  因此这类窗口在 X11 下无法全屏。
    //Wayland 与 macOS 没有该限制，固定尺寸的窗口依然可以正常全屏。
    if (!VideoDriverUtil::IsWayland() && ((SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_RESIZABLE) == 0)) {
        return false;
    }
#endif
    return true;
}

bool NativeWindow_SDL::IsWindowMinimized() const
{
    ASSERT(IsWindow());
    bool bWindowMinimized = false;
    if (m_sdlWindow != nullptr) {
        SDL_WindowFlags nFlags = SDL_GetWindowFlags(m_sdlWindow);
        bWindowMinimized = nFlags & SDL_WINDOW_MINIMIZED;
    }
    return bWindowMinimized;
}

bool NativeWindow_SDL::IsWindowFullscreen() const
{
    ASSERT(IsWindow());
    bool bFullscreen = false;
    if (m_sdlWindow != nullptr) {
        SDL_WindowFlags nFlags = SDL_GetWindowFlags(m_sdlWindow);
        bFullscreen = nFlags & SDL_WINDOW_FULLSCREEN;
    }
    return bFullscreen;
}

bool NativeWindow_SDL::IsWindowVisible() const
{
    if (!IsWindow()) {
        return false;
    }
    SDL_WindowFlags windowFlags = SDL_GetWindowFlags(m_sdlWindow);
    return (windowFlags & SDL_WINDOW_HIDDEN) ? false : true;
}

bool NativeWindow_SDL::SetWindowPos(const NativeWindow_SDL* pInsertAfterWindow,
                                   InsertAfterFlag insertAfterFlag,
                                   int32_t X, int32_t Y, int32_t cx, int32_t cy,
                                   uint32_t uFlags)
{
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }
    bool bRet = true;
    bool bModified = false;
    ASSERT(IsWindow());
    if (!(uFlags & kSWP_NOMOVE)) {
        if (!m_bInitWindowPosFlag) {
            m_ptInitWindow.x = X;
            m_ptInitWindow.y = Y;
        }
    }
    if (!(uFlags & kSWP_NOSIZE)) {
        if (!m_bInitWindowPosFlag) {
            m_szInitWindow.cx = cx;
            m_szInitWindow.cy = cy;
        }
    }

#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下弹出窗口(xdg_popup)在显示后无法可靠调整尺寸：
    //尺寸变化时，先隐藏窗口(隐藏时SDL会销毁xdg_popup)，更新尺寸和位置后再重新显示，
    //使合成器按新的尺寸重新创建弹出窗口
    bool bRecreateWaylandPopup = false;
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow) && IsWindowVisible() &&
        ((uFlags & (kSWP_NOSIZE | kSWP_NOMOVE)) == 0)) {
        int32_t nOldWidth = 0;
        int32_t nOldHeight = 0;
        if (SDL_GetWindowSize(m_sdlWindow, &nOldWidth, &nOldHeight) &&
            ((nOldWidth != cx) || (nOldHeight != cy))) {
            bRecreateWaylandPopup = true;
            SDL_HideWindow(m_sdlWindow);
        }
    }
#endif

    //先设置窗口大小，再设置窗口位置：SDL(Cocoa)设置窗口大小时，会使用创建时的初始坐标重新定位窗口
    if (!(uFlags & kSWP_NOSIZE)) {
        bool nRet = SDL_SetWindowSize(m_sdlWindow, cx, cy);
        ASSERT_UNUSED_VARIABLE(nRet);
        if (!nRet) {
            bRet = false;
        }
        else {
            bModified = true;
        }
    }
    if (!(uFlags & kSWP_NOMOVE)) {
        int32_t nPosX = X;
        int32_t nPosY = Y;
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
        //Wayland下SDL弹出窗口(xdg_popup)的位置是相对父窗口的偏移量；普通窗口无法设置位置。
        //菜单、下拉框等弹出窗口的位置是屏幕坐标，需要减去父窗口的位置进行转换；
        //子窗口(ChildWindow)传入的已经是相对父窗口客户区的坐标，无需转换
        bool bWaylandPopupWindow = WaylandWindowHelper::IsPopupWindow(m_sdlWindow);
        if (bWaylandPopupWindow && !IsChildWindow()) {
            int32_t nParentX = 0;
            int32_t nParentY = 0;
            WaylandWindowHelper::GetPopupParentPosition(m_sdlWindow, nParentX, nParentY);
            nPosX -= nParentX;
            nPosY -= nParentY;
        }
#endif
        bool nRet = SDL_SetWindowPosition(m_sdlWindow, nPosX, nPosY);
        ASSERT_UNUSED_VARIABLE(nRet);
        if (!nRet) {
            bRet = false;
        }
        else {
            bModified = true;
        }
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (bRecreateWaylandPopup) {
        //重新显示窗口，使合成器按新的尺寸创建弹出窗口(xdg_popup)
        SDL_ShowWindow(m_sdlWindow);
        bModified = true;
    }
#endif
    //同步窗口
    if (bModified) {
        SDL_SyncWindow(m_sdlWindow);
        bModified = false;
    }
    if (uFlags & kSWP_HIDEWINDOW) {
        if (!ShowWindow(ShowWindowCommands::kSW_HIDE)) {
            bRet = false;
        }
        else {
            bModified = true;
        }
    }
    if (uFlags & kSWP_SHOWWINDOW) {
        ShowWindowCommands showCommand = ShowWindowCommands::kSW_SHOW;
        if (uFlags & kSWP_NOACTIVATE) {
            showCommand = ShowWindowCommands::kSW_SHOW_NA;
        }
        if (!ShowWindow(showCommand)) {
            bRet = false;
        }
        else {
            bModified = true;
        }
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下SDL弹出窗口(xdg_popup)始终位于父窗口之上，不支持置顶/提升操作
    const bool bWaylandPopupWindow = WaylandWindowHelper::IsPopupWindow(m_sdlWindow);
#else
    const bool bWaylandPopupWindow = false;
#endif
    if (!(uFlags & kSWP_NOZORDER) && (pInsertAfterWindow == nullptr) && !bWaylandPopupWindow) {
        //仅支持pInsertAfterWindow为nullptr的情况
        if (insertAfterFlag == InsertAfterFlag::kHWND_TOPMOST) {
            SDL_SetWindowAlwaysOnTop(m_sdlWindow, true);
        }
        else if (insertAfterFlag == InsertAfterFlag::kHWND_NOTOPMOST) {
            SDL_SetWindowAlwaysOnTop(m_sdlWindow, false);
        }
        else if (insertAfterFlag == InsertAfterFlag::kHWND_TOP) {
            bool bForce = SDL_GetHintBoolean(SDL_HINT_FORCE_RAISEWINDOW, false);
            bool bActivate = SDL_GetHintBoolean(SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED, true);
            SDL_SetHint(SDL_HINT_FORCE_RAISEWINDOW, "false");
            SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED, "false");
            SDL_RaiseWindow(m_sdlWindow);
            SDL_SetHint(SDL_HINT_FORCE_RAISEWINDOW, bForce ? "true" : "false");
            SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED, bActivate ? "true" : "false");
        }
    }
    if (bRet) {
        SDL_SyncWindow(m_sdlWindow);
    }    
    if (uFlags & kSWP_SHOWWINDOW) {
        //macOS平台：窗口显示后，再修正一次弹出式窗口的位置
        AdjustPopupWindowPosition();
    }
    return bRet;
}

bool NativeWindow_SDL::MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint)
{
    ASSERT(IsWindow());
    if (!m_bInitWindowPosFlag) {
        m_ptInitWindow.x = X;
        m_ptInitWindow.y = Y;
        m_szInitWindow.cx = nWidth;
        m_szInitWindow.cy = nHeight;
    }
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下弹出窗口(xdg_popup)的尺寸在创建时固定，显示后修改尺寸不会生效：
    //尺寸变化时，先隐藏窗口(隐藏时SDL会销毁xdg_popup)，更新尺寸和位置后再重新显示，
    //使合成器按新的尺寸重新创建弹出窗口
    bool bRecreateWaylandPopup = false;
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow) && IsWindowVisible()) {
        int32_t nOldWidth = 0;
        int32_t nOldHeight = 0;
        if (SDL_GetWindowSize(m_sdlWindow, &nOldWidth, &nOldHeight) &&
            ((nOldWidth != nWidth) || (nOldHeight != nHeight))) {
            bRecreateWaylandPopup = true;
            SDL_HideWindow(m_sdlWindow);
        }
    }
#endif
    //先设置窗口大小，再设置窗口位置：SDL(Cocoa)设置窗口大小时，会使用创建时的初始坐标重新定位窗口
    bool nRet = SDL_SetWindowSize(m_sdlWindow, nWidth, nHeight);
    ASSERT_UNUSED_VARIABLE(nRet);
    int32_t nPosX = X;
    int32_t nPosY = Y;
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Wayland下SDL弹出窗口(xdg_popup)的位置是相对父窗口的偏移量。
    //菜单、下拉框等弹出窗口的位置是屏幕坐标，需要减去父窗口的位置进行转换；
    //子窗口(ChildWindow)传入的已经是相对父窗口客户区的坐标，无需转换
    if (WaylandWindowHelper::IsPopupWindow(m_sdlWindow) && !IsChildWindow()) {
        int32_t nParentX = 0;
        int32_t nParentY = 0;
        WaylandWindowHelper::GetPopupParentPosition(m_sdlWindow, nParentX, nParentY);
        nPosX -= nParentX;
        nPosY -= nParentY;
    }
#endif
    bool bRet = SDL_SetWindowPosition(m_sdlWindow, nPosX, nPosY);
    ASSERT_UNUSED_VARIABLE(bRet);
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (bRecreateWaylandPopup) {
        //重新显示窗口，使合成器按新的尺寸创建弹出窗口(xdg_popup)
        SDL_ShowWindow(m_sdlWindow);
    }
#endif
    SDL_SyncWindow(m_sdlWindow);
    if (bRepaint) {
        UiRect rect;
        GetClientRect(rect);
        Invalidate(rect);
    }
    return nRet;
}

void NativeWindow_SDL::SetText(const DString& strText)
{
    ASSERT(IsWindow());
    //转为UTF-8编码
    DStringA utf8Text = StringConvert::TToUTF8(strText);
    bool nRet = SDL_SetWindowTitle(m_sdlWindow, utf8Text.c_str());
    ASSERT_UNUSED_VARIABLE(nRet);
}

DString NativeWindow_SDL::GetText() const
{
    DString windowText;
    if (m_sdlWindow != nullptr) {
        const char* szText = SDL_GetWindowTitle(m_sdlWindow);
        if (szText != nullptr) {
            windowText = StringConvert::UTF8ToT(szText);
        }
    }
    return windowText;
}

void NativeWindow_SDL::SetWindowMaximumSize(const UiSize& szMaxWindow)
{
    m_szMaxWindow = szMaxWindow;
    if (m_szMaxWindow.cx < 0) {
        m_szMaxWindow.cx = 0;
    }
    if (m_szMaxWindow.cy < 0) {
        m_szMaxWindow.cy = 0;
    }
    ASSERT(IsWindow());
    if (m_sdlWindow != nullptr) {
        SDL_SetWindowMaximumSize(m_sdlWindow, m_szMaxWindow.cx, m_szMaxWindow.cy);
    }
}

const UiSize& NativeWindow_SDL::GetWindowMaximumSize() const
{
    return m_szMaxWindow;
}

void NativeWindow_SDL::SetWindowMinimumSize(const UiSize& szMinWindow)
{
    m_szMinWindow = szMinWindow;
    if (m_szMinWindow.cx < 0) {
        m_szMinWindow.cx = 0;
    }
    if (m_szMinWindow.cy < 0) {
        m_szMinWindow.cy = 0;
    }
    ASSERT(IsWindow());
    if (m_sdlWindow != nullptr) {
        SDL_SetWindowMinimumSize(m_sdlWindow, m_szMinWindow.cx, m_szMinWindow.cy);
    }
}

const UiSize& NativeWindow_SDL::GetWindowMinimumSize() const
{
    return m_szMinWindow;
}

void NativeWindow_SDL::SetCapture()
{
    //ASSERT(SDL_GetMouseFocus() == m_sdlWindow);
    if (SDL_GetMouseFocus() == m_sdlWindow) {
        //SDL_CaptureMouse 在部分场景下会返回失败（例如鼠标未按下、窗口未获得鼠标焦点等），
        //这属于可以预期的运行时状态，此处不做断言，只记录捕获状态
        bool nRet = SDL_CaptureMouse(true);
        if (nRet) {
            m_bMouseCapture = true;
        }
    }
}

void NativeWindow_SDL::ReleaseCapture()
{
    if (m_bMouseCapture) {
        if (SDL_GetMouseFocus() == m_sdlWindow) {
            //与 SetCapture 一致：SDL_CaptureMouse 失败属于可预期的运行时状态，不做断言
            SDL_CaptureMouse(false);
        }
        m_bMouseCapture = false;
    }
}

bool NativeWindow_SDL::IsCaptured() const
{
    return m_bMouseCapture;
}

void NativeWindow_SDL::Invalidate(const UiRect& rcItem)
{
    if (m_sdlWindow == nullptr) {
        return;
    }

    UiRect rcClient;
    GetClientRect(rcClient);

    //判断是否需要完整绘制：
    //1. 空矩形：与Win32的InvalidateRect(hwnd, NULL)语义一致，表示整个客户区无效；
    //2. 矩形与客户区大小相同：同样按完整绘制处理；
    //完整绘制会覆盖整个客户区，此时再叠加增量绘制的脏区没有意义，因此只保留一个整窗脏区，
    //避免"完整绘制 + 增量绘制"同时进行。
    const bool bFullPaint = rcItem.IsEmpty() ||
        ((rcItem.left == rcClient.left) && (rcItem.top == rcClient.top) &&
         (rcItem.right == rcClient.right) && (rcItem.bottom == rcClient.bottom));

    //记录更新的区域列表（多个不连续的矩形，避免合并为单矩形后导致重绘面积被放大）
    UiRect rcUpdate = bFullPaint ? rcClient : rcItem;
    if (!rcUpdate.IsEmpty()) {
        if (!bFullPaint && !rcClient.ContainsRect(rcUpdate)) {
            //与客户区求交：客户区之外的脏区不会被执行绘制，但会把脏区并集撑大，
            //导致局部刷新被放大成全窗绘制
            rcUpdate.Intersect(rcClient);
        }
        if (bFullPaint) {
            //完整绘制：脏区列表只保留一个整窗矩形
            const bool bSameRect = (m_updateRects.size() == 1) &&
                (m_updateRects[0].left == rcUpdate.left) && (m_updateRects[0].top == rcUpdate.top) &&
                (m_updateRects[0].right == rcUpdate.right) && (m_updateRects[0].bottom == rcUpdate.bottom) &&
                (m_rcUpdateRect.left == rcUpdate.left) && (m_rcUpdateRect.top == rcUpdate.top) &&
                (m_rcUpdateRect.right == rcUpdate.right) && (m_rcUpdateRect.bottom == rcUpdate.bottom);
            if (!bSameRect) {
                m_updateRects.clear();
                m_updateRects.push_back(rcUpdate);
                m_rcUpdateRect = rcUpdate;
                ++m_nUpdateSeq;
            }
        }
        else {
            bool bContained = false;
            for (const UiRect& rcOld : m_updateRects) {
                if (rcOld.ContainsRect(rcUpdate)) {
                    //已经包含在已有的更新区域中，无需重复记录
                    bContained = true;
                    break;
                }
            }
            if (!bContained) {
                m_updateRects.push_back(rcUpdate);
                ++m_nUpdateSeq;
                if (m_rcUpdateRect.IsZero()) {
                    m_rcUpdateRect = rcUpdate;
                }
                else {
                    m_rcUpdateRect.Union(rcUpdate);
                }
                /** 更新区域的数量上限：超过上限时合并为一个矩形，
                *   避免控件绘制时需要判断的脏矩形数量过多，反而降低性能
                */
                constexpr size_t kMaxUpdateRects = 12;
                if (m_updateRects.size() > kMaxUpdateRects) {
                    m_updateRects.clear();
                    m_updateRects.push_back(m_rcUpdateRect);
                }
            }
        }
    }
    if (m_updateRects.empty() && m_rcUpdateRect.IsZero()) {
        //没有需要绘制的区域
        return;
    }

    //窗口不可见（隐藏或最小化）时不需要绘制：此时投递的绘制消息会被跳过，
    //更新区域已经记录，窗口恢复显示时（EXPOSED/SHOWN）会触发完整绘制
    if (!IsWindowVisible() || IsWindowMinimized()) {
        return;
    }

    //投递绘制消息：使用成员变量记录队列中是否已有本窗口的绘制消息，避免每次遍历事件队列
    if (!m_bPaintMsgQueued) {
        SDL_Event sdlEvent;
        sdlEvent.type = WM_USER_PAINT_MSG;
        sdlEvent.common.timestamp = 0;
        sdlEvent.user.data1 = 0;
        sdlEvent.user.data2 = 0;
        sdlEvent.user.windowID = SDL_GetWindowID(m_sdlWindow);
        m_bPaintMsgQueued = SDL_PushEvent(&sdlEvent);
        if (!m_bPaintMsgQueued) {
            //投递失败：保持更新区域不清空，后续的界面更新会重新尝试投递绘制消息
            ASSERT(0);
        }
    }
}

void NativeWindow_SDL::PaintWindow(bool bPaintAll)
{
    PerformanceUtil statPerformance(_T("PaintWindow 0, NativeWindow_SDL::PaintWindow(Total)"));

    //是否可能"只重新提交后备缓冲，不重新绘制界面"：
    //仅当没有待绘制的脏区时才成立（窗口暴露、遮挡恢复、最小化还原等场景）
    bool bHasUpdateRect = !m_updateRects.empty() || !m_rcUpdateRect.IsZero();
    //是否存在内容变化：即使接下来按"绘制全部"处理，只要存在待绘制的脏区，内容就是变化的，
    //不能降级为"只提交后备缓冲"，否则本次界面变化会被丢弃
    bool bContentDirty = bHasUpdateRect;
    if (bPaintAll && bHasUpdateRect) {
        //绘制全部
        m_rcUpdateRect.Clear();
        m_updateRects.clear();
        bHasUpdateRect = false;
    }
    //记录绘制前更新区域的变更序号：绘制过程中若又产生新的更新区域，结束时不能清空
    const uint32_t nUpdateSeqBeforePaint = m_nUpdateSeq;
    bool bPaintDone = false;
    INativeWindow* pOwner = m_pOwner;
    ASSERT(pOwner != nullptr);
    if (pOwner == nullptr) {
        return;
    }
    //接口的生命周期标志
    std::weak_ptr<WeakFlag> ownerFlag = pOwner->GetWeakFlag();
    bool bPaint = pOwner->OnNativePreparePaint();
    if (bPaint && !ownerFlag.expired()) {
        if (IsChildWindow()) {
            //子窗口模式，完全由应用层负责绘制
            if (pOwner != nullptr) {
                UiRect rcPaint = GetUpdateRect();
                bool bHandled = false;
                NativeMsg nativeMsg = NativeMsg(SDL_EVENT_WINDOW_EXPOSED, (WPARAM)m_sdlWindow, 0);
                pOwner->OnNativePaintMsg(rcPaint, nativeMsg, bHandled);
                bPaintDone = true;
            }
        }
        else {
            //正常模式，由内部负责绘制流程管理
            IRenderWindow* pRender = pOwner->OnNativeGetRender();
            ASSERT(pRender != nullptr);
            if ((pRender != nullptr) && !ownerFlag.expired()) {
                NativeWindowRenderPaint renderPaint;
                renderPaint.m_pNativeWindow = this;
                renderPaint.m_pOwner = pOwner;
                renderPaint.m_nativeMsg = NativeMsg(SDL_EVENT_WINDOW_EXPOSED, 0, 0);
                renderPaint.m_bHandled = false;

                //准备绘制阶段可能产生新的脏区（如布局调整），需要重新检查
                bHasUpdateRect = bHasUpdateRect || !m_updateRects.empty() || !m_rcUpdateRect.IsZero();
                bContentDirty = bContentDirty || bHasUpdateRect;
                //只有后备缓冲内容完整有效、且没有待绘制的脏区时，才可以跳过界面重绘
                renderPaint.m_bPresentOnly = CanPresentBackBufferOnly(pRender->IsBackBufferValid(), bContentDirty, bHasUpdateRect);

                bPaint = pRender->PaintAndSwapBuffers(&renderPaint);
                bPaintDone = bPaint;
            }
        }
    }
    if (bPaintDone && (m_nUpdateSeq == nUpdateSeqBeforePaint)) {
        //绘制已完成，且绘制过程中没有产生新的更新区域：清空已处理的更新区域
        m_rcUpdateRect.Clear();
        m_updateRects.clear();
    }
    //绘制失败，或绘制过程中产生了新的更新区域：保留更新区域，下次绘制时继续处理
}

const UiRect& NativeWindow_SDL::GetUpdateRect() const
{
    return m_rcUpdateRect;
}

const std::vector<UiRect>& NativeWindow_SDL::GetUpdateRects() const
{
    return m_updateRects;
}

void NativeWindow_SDL::SetImeOpenStatus(bool bOpen)
{
    if (m_sdlWindow == nullptr) {
        return;
    }
    if (bOpen) {
        if (!SDL_TextInputActive(m_sdlWindow)) {
            SDL_StartTextInput(m_sdlWindow);
            SDL_SetTextInputArea(m_sdlWindow, nullptr, 0);
        }
    }
    else {
        //关闭输入法时结束组合态，与失焦保持一致。
        //同样需要派发 EndComposition 通知焦点控件，否则控件侧的组合态标志会残留，
        //重新获得焦点后该控件的文本光标将不再显示。
        if (m_bImeComposing) {
            m_bImeComposing = false;
            if (m_pOwner != nullptr) {
                //派发给用户回调后，窗口可能已被销毁，需要检查接口生命周期标志
                std::weak_ptr<WeakFlag> ownerFlag = m_pOwner->GetWeakFlag();
                bool bHandled = false;
                m_pOwner->OnNativeImeEndCompositionMsg(
                    NativeMsg(SDL_EVENT_TEXT_EDITING, 0, 0), bHandled);
                if (ownerFlag.expired()) {
                    return;
                }
            }
        }
        SDL_SetTextInputArea(m_sdlWindow, nullptr, 0);
        SDL_StopTextInput(m_sdlWindow);
    }
}

void NativeWindow_SDL::SetTextInputArea(const UiRect* rect, int32_t nCursor)
{
    if (m_sdlWindow == nullptr) {
        return;
    }
    if (rect == nullptr) {
        SDL_SetTextInputArea(m_sdlWindow, nullptr, nCursor);
    }
    else {
        SDL_Rect sdlRect;
        sdlRect.x = rect->left;
        sdlRect.y = rect->top;
        sdlRect.w = rect->Width();
        sdlRect.h = rect->Height();
        SDL_SetTextInputArea(m_sdlWindow, &sdlRect, nCursor);
    }
}

void NativeWindow_SDL::GetClientRect(UiRect& rcClient) const
{
    rcClient.Clear();
    ASSERT(IsWindow());
    int nWidth = 0;
    int nHeight = 0;
    bool nRet = false;
    if (GlobalManager::Instance().Dpi().IsPixelDensityEnabled()) {
        nRet = SDL_GetWindowSizeInPixels(m_sdlWindow, &nWidth, &nHeight);
    }
    else {
        nRet = SDL_GetWindowSize(m_sdlWindow, &nWidth, &nHeight);
    }
    
    ASSERT(nRet);
    if (nRet) {
        rcClient.left = 0;
        rcClient.top = 0;
        rcClient.right = rcClient.left + nWidth;
        rcClient.bottom = rcClient.top + nHeight;
    }

#ifdef DUILIB_HDPI_TEST_PIXEL_DENSITY
    //TEST ONLY
    rcClient.right = (int32_t)std::round(rcClient.left + nWidth * DUILIB_HDPI_TEST_PIXEL_DENSITY);
    rcClient.bottom = (int32_t)std::round(rcClient.top + nHeight * DUILIB_HDPI_TEST_PIXEL_DENSITY);
#endif
}

void NativeWindow_SDL::GetWindowRect(UiRect& rcWindow) const
{
    GetWindowRect(m_sdlWindow, rcWindow);
}

void NativeWindow_SDL::GetWindowRect(SDL_Window* sdlWindow, UiRect& rcWindow) const
{
    rcWindow.Clear();
    ASSERT(sdlWindow != nullptr);
    if (sdlWindow == nullptr) {
        return;
    }

    //窗口的左上角坐标值（屏幕坐标）
    int nXPos = 0;
    int nYPos = 0;
    bool bRet = GetWindowPositionInScreen(sdlWindow, nXPos, nYPos);
    if (!bRet) {
        //纯Wayland环境，该函数获取不到窗口的位置
        nXPos = 0;
        nYPos = 0;
    }

    //边框大小
    int nTopBorder = 0;
    int nLeftBorder = 0;
    int nBottomBorder = 0;
    int nRightBorder = 0;
    if (bRet) {
        SDL_GetWindowBordersSize(sdlWindow, &nTopBorder, &nLeftBorder, &nBottomBorder, &nRightBorder);
    }    

    //客户区大小
    int nWidth = 0;
    int nHeight = 0;
    SDL_GetWindowSize(sdlWindow, &nWidth, &nHeight);

    rcWindow.left = nXPos - nLeftBorder;
    rcWindow.top = nYPos - nTopBorder;
    rcWindow.right = rcWindow.left + nWidth + nLeftBorder + nRightBorder;
    rcWindow.bottom = rcWindow.top + nHeight + nTopBorder + nBottomBorder;

//#if defined (DUILIB_BUILD_FOR_WIN) && defined (_DEBUG)
//    {
//        HWND hWnd = GetHWND();
//        if (!::IsIconic(hWnd) && ::IsWindowVisible(hWnd)) {
//            //最小化的时候，或者隐藏的时候，不比对，两者不同
//            RECT rect = { 0, };
//            ::GetWindowRect(hWnd, &rect);
//            if (rect.left != -32000) {
//                ASSERT(rcWindow.left == rect.left);
//                ASSERT(rcWindow.top == rect.top);
//                ASSERT(rcWindow.right == rect.right);
//                ASSERT(rcWindow.bottom == rect.bottom);
//            }            
//        }
//    }
//#endif
}

void NativeWindow_SDL::ScreenToClient(UiPoint& pt) const
{
    int nXPos = 0;
    int nYPos = 0;
    bool nRet = GetWindowPositionInScreen(m_sdlWindow, nXPos, nYPos);
    ASSERT(nRet);
    if (nRet) {
        pt.x -= nXPos;
        pt.y -= nYPos;
    }

    if ((m_pOwner != nullptr) && m_pOwner->OnNativeGetDpi().HasPixelDensity()) {
        m_pOwner->OnNativeGetDpi().WindowSizeToClientSize(pt);
    }
}

void NativeWindow_SDL::ClientToScreen(UiPoint& pt) const
{
    if ((m_pOwner != nullptr) && m_pOwner->OnNativeGetDpi().HasPixelDensity()) {
        m_pOwner->OnNativeGetDpi().ClientSizeToWindowSize(pt);
    }

#if defined (DUILIB_BUILD_FOR_WIN) && defined (_DEBUG)
    POINT ptWnd = { pt.x, pt.y };
#endif

    int nXPos = 0;
    int nYPos = 0;
    bool nRet = GetWindowPositionInScreen(m_sdlWindow, nXPos, nYPos);
    ASSERT(nRet);
    if (nRet) {
        pt.x += nXPos;
        pt.y += nYPos;
    }
#if defined (DUILIB_BUILD_FOR_WIN) && defined (_DEBUG)
    {
        HWND hWnd = GetHWND();
        ::ClientToScreen(hWnd, &ptWnd);
        ASSERT(ptWnd.x == pt.x);
        ASSERT(ptWnd.y == pt.y);
    }
#endif
}

void NativeWindow_SDL::GetCursorPos(UiPoint& pt) const
{
    float x = 0;
    float y = 0;
    SDL_GetGlobalMouseState(&x, &y);
    pt.x = (int32_t)x;
    pt.y = (int32_t)y;
}

bool NativeWindow_SDL::GetMonitorRect(UiRect& rcMonitor) const
{
    UiRect rcWork;
    return GetMonitorRect(m_sdlWindow, rcMonitor, rcWork);
}

bool NativeWindow_SDL::GetMonitorRect(SDL_Window* sdlWindow, UiRect& rcMonitor, UiRect& rcWork) const
{
    rcMonitor.Clear();
    rcWork.Clear();

    SDL_DisplayID displayID = 0;
    if (sdlWindow != nullptr) {
        displayID = SDL_GetDisplayForWindow(sdlWindow);
    }
    if (displayID == 0) {
        displayID = SDL_GetPrimaryDisplay();
    }
    ASSERT(displayID != 0);
    if (displayID == 0) {
        return false;
    }

    SDL_Rect rect = {0, };
    bool nRet = SDL_GetDisplayBounds(displayID, &rect);
    ASSERT(nRet);
    if (nRet) {
        rcMonitor.left = rect.x;
        rcMonitor.top = rect.y;
        rcMonitor.right = rcMonitor.left + rect.w;
        rcMonitor.bottom = rcMonitor.top + rect.h;
    }

    nRet = SDL_GetDisplayUsableBounds(displayID, &rect);
    ASSERT(nRet);
    if (nRet) {
        rcWork.left = rect.x;
        rcWork.top = rect.y;
        rcWork.right = rcWork.left + rect.w;
        rcWork.bottom = rcWork.top + rect.h;
    }
    return !rcMonitor.IsEmpty() && !rcWork.IsEmpty();
}

bool NativeWindow_SDL::GetMonitorWorkRect(UiRect& rcWork) const
{
    UiRect rcMonitor;
    return GetMonitorRect(m_sdlWindow, rcMonitor, rcWork);
}

bool NativeWindow_SDL::GetPrimaryMonitorWorkRect(UiRect& rcWork)
{
    rcWork.Clear();
    //初始化SDL
    if (!MessageLoop_SDL::CheckInitSDL()) {
        return false;
    }

    SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
    ASSERT(displayID != 0);
    if (displayID == 0) {
        return false;
    }
    SDL_Rect rect = { 0, };
    bool nRet = SDL_GetDisplayUsableBounds(displayID, &rect);
    ASSERT(nRet);
    if (nRet) {
        rcWork.left = rect.x;
        rcWork.top = rect.y;
        rcWork.right = rcWork.left + rect.w;
        rcWork.bottom = rcWork.top + rect.h;
    }
    return !rcWork.IsEmpty();
}

bool NativeWindow_SDL::GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const
{
    rcWork.Clear();
    SDL_Point point = {pt.x, pt.y};
    SDL_DisplayID displayID = SDL_GetDisplayForPoint(&point);
    if (displayID == 0) {
        displayID = SDL_GetPrimaryDisplay();
    }
    ASSERT(displayID != 0);
    if (displayID == 0) {
        return false;
    }

    SDL_Rect rect = { 0, };
    bool nRet = SDL_GetDisplayUsableBounds(displayID, &rect);
    ASSERT(nRet);
    if (nRet) {
        rcWork.left = rect.x;
        rcWork.top = rect.y;
        rcWork.right = rcWork.left + rect.w;
        rcWork.bottom = rcWork.top + rect.h;
    }
    return !rcWork.IsEmpty();
}

const UiPoint& NativeWindow_SDL::GetLastMousePos() const
{
    return m_ptLastMousePos;
}

void NativeWindow_SDL::SetLastMousePos(const UiPoint& pt)
{
    m_ptLastMousePos = pt;
}

INativeWindow* NativeWindow_SDL::WindowBaseFromPoint(const UiPoint& pt, bool /*bIgnoreChildWindow*/)
{
    SDL_Window* pKeyboardFocus = SDL_GetKeyboardFocus();
    if (pKeyboardFocus != nullptr) {
        SDL_Window* sdlWindow = pKeyboardFocus;
        UiRect rcWindow;
        GetWindowRect(sdlWindow, rcWindow);
        if (rcWindow.ContainsPt(pt)) {
            NativeWindow_SDL* pWindow = GetWindowFromID(SDL_GetWindowID(sdlWindow));
            if ((pWindow != nullptr) && !pWindow->IsClosingWnd()) {
                return pWindow->m_pOwner;
            }
        }
    }
    SDL_Window* pMouseFocus = SDL_GetMouseFocus();
    if (pMouseFocus != nullptr) {
        SDL_Window* sdlWindow = pMouseFocus;
        UiRect rcWindow;
        GetWindowRect(sdlWindow, rcWindow);
        if (rcWindow.ContainsPt(pt)) {
            NativeWindow_SDL* pWindow = GetWindowFromID(SDL_GetWindowID(sdlWindow));
            if ((pWindow != nullptr) && !pWindow->IsClosingWnd()) {
                return pWindow->m_pOwner;
            }
        }
    }

    int nCount = 0;
    SDL_Window* const* pWindowList = SDL_GetWindows(&nCount);
    if ((nCount <= 0) || (pWindowList == nullptr)){
        return nullptr;
    }
    //TODO: 没考虑Z-Order的问题
    for (int nIndex = 0; nIndex < nCount; ++nIndex) {
        SDL_Window* sdlWindow = pWindowList[nIndex];
        if (sdlWindow != nullptr) {
            UiRect rcWindow;
            GetWindowRect(sdlWindow, rcWindow);
            if (rcWindow.ContainsPt(pt)) {
                NativeWindow_SDL* pWindow = GetWindowFromID(SDL_GetWindowID(sdlWindow));
                if ((pWindow != nullptr) && !pWindow->IsClosingWnd()) {
                    return pWindow->m_pOwner;
                }
            }
        }
    }
    return nullptr;
}

void NativeWindow_SDL::OnFinalMessage()
{
    //取消同步绘制窗口的watchers
    SDL_RemoveEventWatch(OnNativeWindowExposedEvent, this);
    if (m_pOwner) {
        m_pOwner->OnNativeFinalMessage();
    }
}

bool NativeWindow_SDL::SetWindowIcon(const FilePath& iconFilePath)
{
    std::vector<uint8_t> fileData;
    bool bRet = FileUtil::ReadFileData(iconFilePath, fileData);
    ASSERT(bRet);
    if (bRet) {
        bRet = SetWindowIcon(fileData, iconFilePath.ToString());
    }
    return bRet;
}

bool NativeWindow_SDL::SetWindowIcon(const std::vector<uint8_t>& iconFileData, const DString& iconFileName)
{
    ASSERT(!iconFileData.empty());
    if (iconFileData.empty()) {
        return false;
    }
    ASSERT(m_pOwner != nullptr);
    if (m_pOwner == nullptr) {
        return false;
    }
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    ImageDecoderFactory& imageDecoders = GlobalManager::Instance().ImageDecoders();
    float fImageSizeScale = (m_pOwner != nullptr) ? m_pOwner->OnNativeGetDpi().GetDisplayScale() : 1.0f;
    ImageDecodeParam decodeParam;
    decodeParam.m_imageFilePath = iconFileName;
    decodeParam.m_fImageSizeScale = fImageSizeScale;
    decodeParam.m_pFileData = std::make_shared<std::vector<uint8_t>>(iconFileData);
    decodeParam.m_loadLimits = GlobalManager::Instance().GetImageLoadLimits(); //图片加载限制（防止图片解压炸弹）
    std::shared_ptr<IBitmap> pBitmap = imageDecoders.DecodeImageData(decodeParam);
    if (pBitmap == nullptr) {
        return false;
    }
    uint32_t nWidth = pBitmap->GetWidth();
    uint32_t nHeight = pBitmap->GetHeight();
    if ((nWidth < 1) || (nHeight < 1)) {
        return false;
    }

    const void* pPixelBits = pBitmap->GetPixelBits();
    ASSERT(pPixelBits != nullptr);
    if (pPixelBits == nullptr) {
        return false;
    }

#ifdef DUILIB_BUILD_FOR_WIN
    SDL_PixelFormat format = SDL_PIXELFORMAT_BGRA32;
#else
    SDL_PixelFormat format = SDL_PIXELFORMAT_RGBA32;
#endif
    SDL_Surface* cursorSurface = SDL_CreateSurfaceFrom(pBitmap->GetWidth(), pBitmap->GetHeight(), format, (void*)pPixelBits, pBitmap->GetWidth() * sizeof(uint32_t));
    ASSERT(cursorSurface != nullptr);
    if (cursorSurface == nullptr) {
        return false;
    }

    bool nRet = SDL_SetWindowIcon(m_sdlWindow, cursorSurface);
    SDL_DestroySurface(cursorSurface);
    ASSERT(nRet);
    return nRet;
}

void NativeWindow_SDL::SetEnableDragDrop(bool bEnable)
{
    m_bEnableDragDrop = bEnable;
    if (bEnable) {
        m_pWindowDropTarget = std::make_unique<WindowDropTarget>(this);
    }
    else {
        m_pWindowDropTarget.reset();
    }
}

bool NativeWindow_SDL::IsEnableDragDrop() const
{
    return m_bEnableDragDrop;
}

Control* NativeWindow_SDL::FindControl(const UiPoint& pt) const
{
    return m_pOwner->OnNativeFindControl(pt);
}

bool NativeWindow_SDL::NeedCenterWindowAfterCreated() const
{
    return m_createParam.m_bCenterWindow;
}

bool NativeWindow_SDL::GetWindowSize(int32_t* w, int32_t* h) const
{
    if (m_sdlWindow != nullptr) {
        return SDL_GetWindowSize(m_sdlWindow, w, h);
    }
    return false;
}

bool NativeWindow_SDL::GetWindowSizeInPixels(int32_t* w, int32_t* h) const
{
    if (m_sdlWindow != nullptr) {
        return SDL_GetWindowSizeInPixels(m_sdlWindow, w, h);
    }
    return false;
}

float NativeWindow_SDL::GetDisplayContentScale() const
{
    if (m_sdlWindow != nullptr) {
        return SDL_GetDisplayContentScale(SDL_GetDisplayForWindow(m_sdlWindow));
    }
    return 0.0f;    
}

float NativeWindow_SDL::GetWindowDisplayScale() const
{
    if (m_sdlWindow != nullptr) {
        return SDL_GetWindowDisplayScale(m_sdlWindow);
    }
    return 0.0f;
}

float NativeWindow_SDL::GetWindowPixelDensity() const
{
    if (m_sdlWindow != nullptr) {
        return SDL_GetWindowPixelDensity(m_sdlWindow);
    }
    return 0.0f;
}

bool NativeWindow_SDL::SetLayeredWindow(bool bIsLayeredWindow, bool /*bRedraw*/)
{
    if (m_sdlWindow == nullptr) {
        //窗口创建前：记录用户显式设置的请求值，创建窗口时优先于XML配置
        m_bLayeredWindowSetBeforeCreate = true;
        m_bIsLayeredWindow = bIsLayeredWindow;
        return true;
    }

    //SDL_WINDOW_TRANSPARENT 只能在创建窗口时指定，创建后不支持修改：
    //这里只校验请求是否与窗口的实际属性一致，避免内部状态与窗口属性不一致
    const bool bTransparent = (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_TRANSPARENT) != 0;
    if (bIsLayeredWindow != bTransparent) {
        //当前平台或者Render不支持透明窗口，无法修改透明窗口属性
        LogUtil::OutputLine(_T("NativeWindow_SDL: the transparent window flag can only be set when the window is created, ignored"));
        return false;
    }
    m_bIsLayeredWindow = bIsLayeredWindow;
    return true;
}

bool NativeWindow_SDL::SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw)
{
#ifdef DUILIB_BUILD_FOR_WIN
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        return pRender->SetWindowRoundRectRgn(rcWnd, rx, ry, bRedraw);
    }
#else
    //非Windows平台：使用SDL时可以设置窗口为支持透明，无需设置RGN
    (void)rcWnd;
    (void)rx;
    (void)ry;
    (void)bRedraw;
#endif
    return false;
}

bool NativeWindow_SDL::SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw)
{
#ifdef DUILIB_BUILD_FOR_WIN
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        return pRender->SetWindowRectRgn(rcWnd, bRedraw);
    }
#else
    //非Windows平台：使用SDL时可以设置窗口为支持透明，无需设置RGN
    (void)rcWnd;
    (void)bRedraw;
#endif
    return false;
}

void NativeWindow_SDL::ClearWindowRgn(bool bRedraw)
{
#ifdef DUILIB_BUILD_FOR_WIN
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        pRender->ClearWindowRgn(bRedraw);
    }
#else
    //非Windows平台：使用SDL时可以设置窗口为支持透明，无需设置RGN
    (void)bRedraw;
#endif
}

void NativeWindow_SDL::OnDropBegin()
{
    ControlDropData_SDL data;
    data.m_bHandled = false;
    data.m_ptClientX = 0;
    data.m_ptClientY = 0;
    data.m_bTextData = false;
    m_pOwner->OnNativeDropEnterMsg(kControlDropTypeSDL, &data);
}

void NativeWindow_SDL::OnDropPosition(const UiPoint& pt, bool& bHandled)
{
    ControlDropData_SDL data;
    data.m_bHandled = false;
    data.m_ptClientX = pt.x;
    data.m_ptClientY = pt.y;
    data.m_bTextData = false;
    m_pOwner->OnNativeDropOverMsg(kControlDropTypeSDL, &data);
    bHandled = data.m_bHandled;
}

void NativeWindow_SDL::OnDropTexts(const std::vector<DString>& textList, const UiPoint& pt, bool& bHandled)
{
    ControlDropData_SDL data;
    data.m_bHandled = false;
    data.m_ptClientX = pt.x;
    data.m_ptClientY = pt.y;
    data.m_bTextData = true;
    data.m_textList = textList;
    m_pOwner->OnNativeDropMsg(kControlDropTypeSDL, &data);
    bHandled = data.m_bHandled;
}

void NativeWindow_SDL::OnDropFiles(const DString& source, const std::vector<DString>& fileList, const UiPoint& pt, bool& bHandled)
{
    ControlDropData_SDL data;
    data.m_bHandled = false;
    data.m_ptClientX = pt.x;
    data.m_ptClientY = pt.y;
    data.m_bTextData = false;
    data.m_source = source;
    data.m_fileList = fileList;
    m_pOwner->OnNativeDropMsg(kControlDropTypeSDL, &data);
    bHandled = data.m_bHandled;
}

void NativeWindow_SDL::OnDropLeave()
{
    m_pOwner->OnNativeDropLeaveMsg();
}

bool NativeWindow_SDL::IsSystemShadowSupportedBySystem()
{
#if defined DUILIB_BUILD_FOR_WIN
    return IsDwmCompositionEnabled();
#elif defined DUILIB_BUILD_FOR_MACOS
    return true;
#else
    return false;
#endif
}

bool NativeWindow_SDL::IsSystemShadowSupported() const
{
    if (!IsSystemShadowSupportedBySystem()) {
        return false;
    }
#if defined DUILIB_BUILD_FOR_WIN
    //Windows平台：DWM 只为含有非客户区边框的窗口绘制阴影
    const HWND hWnd = GetHWND();
    if (hWnd == nullptr) {
        //窗口尚未创建：无法判断窗口样式，按系统能力判断，创建后由窗口属性应用流程按实际样式重新推导
        return true;
    }
    if (IsChildWindow()) {
        //子窗口无法使用系统阴影
        return false;
    }
    //包含 WS_THICKFRAME（可调整边框），或者同时包含 WS_BORDER 和 WS_DLGFRAME（即完整的 WS_CAPTION）时才有阴影
    const LONG_PTR nStyle = ::GetWindowLongPtr(hWnd, GWL_STYLE);
    return (((nStyle & WS_THICKFRAME) != 0) || ((nStyle & WS_CAPTION) == WS_CAPTION));
#else
    //macOS系统阴影与窗口边框无关
    return true;
#endif
}

bool NativeWindow_SDL::IsSystemShadowEnabled() const
{
    return IsSystemShadowSupported() && (GetSystemShadowType() != NativeWindowShadowType::kShadowSystemDisabled);
}

bool NativeWindow_SDL::SetSystemShadowType(NativeWindowShadowType nativeShadowType)
{
#if defined DUILIB_BUILD_FOR_WIN
    if (ModifyDwmStyle(GetHWND(), nativeShadowType)) {
        m_systemShadowType = nativeShadowType;
        //启用系统阴影时，必须清除RGN，否则显示不正确(由调用方负责处理)
        return true;
    }
#elif defined DUILIB_BUILD_FOR_MACOS
    if (ModifyNsWindowShadowType(GetNSWindow(), nativeShadowType, IsUseSystemCaption())) {
        m_systemShadowType = nativeShadowType;
        //启用系统阴影成功
        return true;
    }
#endif
    return false;
}

NativeWindowShadowType NativeWindow_SDL::GetSystemShadowType() const
{
    return m_systemShadowType;
}

int32_t NativeWindow_SDL::GetSystemShadowFrameBorderSize() const
{
    if (IsChildWindow() || !IsSystemShadowEnabled() || IsUseSystemCaption()) {
        return 0;
    }
#if defined DUILIB_BUILD_FOR_WIN
    UINT outThickness = 0;
    GetDwmVisibleFrameBorderThickness(GetHWND(), outThickness);
    return (int32_t)outThickness;
#else
    return 0;
#endif    
}

bool NativeWindow_SDL::KillWindowFocus()
{
    //不支持此功能
    return false;
}

bool NativeWindow_SDL::EnableWindow(bool /*bEnable*/)
{
    //未能提供此功能
    return true;
}

bool NativeWindow_SDL::IsWindowEnabled() const
{
    //未能提供此功能
    return true;
}

bool NativeWindow_SDL::UpdateWindow() const
{
    //没有此功能
    if (m_sdlWindow != nullptr) {
        SDL_SyncWindow(m_sdlWindow);
    }    
    return true;
}

void NativeWindow_SDL::KeepParentActive()
{
    //不支持此功能
}

int32_t NativeWindow_SDL::SetWindowHotKey(uint8_t /*wVirtualKeyCode*/, uint8_t /*wModifiers*/)
{
    //不支持此功能
    ASSERT(0);
    return -1;
}

bool NativeWindow_SDL::GetWindowHotKey(uint8_t& /*wVirtualKeyCode*/, uint8_t& /*wModifiers*/) const
{
    //不支持此功能
    ASSERT(0);
    return false;
}

bool NativeWindow_SDL::RegisterHotKey(uint8_t /*wVirtualKeyCode*/, uint8_t /*wModifiers*/, int32_t /*id*/)
{
    //不支持此功能
    ASSERT(0);
    return false;
}

bool NativeWindow_SDL::UnregisterHotKey(int32_t /*id*/)
{
    //不支持此功能
    ASSERT(0);
    return false;
}

LRESULT NativeWindow_SDL::CallDefaultWindowProc(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    //不支持此功能
    ASSERT(0);
    return -1;
}

void NativeWindow_SDL::SetEnableSnapLayoutMenu(bool /*bEnable*/)
{
    //不支持此功能
}

bool NativeWindow_SDL::IsEnableSnapLayoutMenu() const
{
    //不支持此功能
    return false;
}

void NativeWindow_SDL::SetEnableSysMenu(bool /*bEnable*/)
{
    //不支持此功能
}

bool NativeWindow_SDL::IsEnableSysMenu() const
{
    //不支持此功能
    return false;
}

} // namespace ui

#endif //DUILIB_BUILD_FOR_SDL
