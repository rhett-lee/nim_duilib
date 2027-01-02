#include "CefControlNative.h"

#ifdef DUILIB_BUILD_FOR_CEF

#include "duilib/CEFControl/CefWindowUtils.h"
#include "duilib/CEFControl/internal/CefBrowserHandler.h"

#include "duilib/Core/Box.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Utils/LogUtil.h"

#if defined (DUILIB_BUILD_FOR_SDL)
    #include "duilib/Core/VideoDriverUtil_SDL.h"
#endif

namespace ui {

CefControlNative::CefControlNative(ui::Window* pWindow):
    CefControl(pWindow),
    m_bWindowFirstShown(false),
    m_bSetCefWindowParentNull(false),
    m_bInGotFocusEvent(false)
{
}

CefControlNative::~CefControlNative(void)
{
    DoCloseAllNativeBrowsers(true);
    if (m_pBrowserHandler.get()) {
        m_pBrowserHandler->SetHostWindow(nullptr);
        m_pBrowserHandler->SetHandlerDelegate(nullptr);
    }
}

void CefControlNative::Init()
{
    GlobalManager::Instance().AssertUIThread();
    if (m_pBrowserHandler.get() == nullptr) {
#ifdef DUILIB_BUILD_FOR_WIN
        //检测是否在分层窗口中创建控件
        HWND hWnd = GetWindow()->NativeWnd()->GetHWND();
        LONG style = ::GetWindowLong(hWnd, GWL_STYLE);
        ::SetWindowLong(hWnd, GWL_STYLE, style | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);
        //无法在分层窗口内使用本控件, Native模式不支持分层窗口
        ASSERT((::GetWindowLong(hWnd, GWL_EXSTYLE) & WS_EX_LAYERED) == 0 && _T("CefControlNative::Init WS_EX_LAYERED error!"));

        //CEF控件是原生子窗口模式：CEF页面(子窗口)获得键盘焦点后，SDL平台会误认为窗口仍有焦点，
        //导致点击地址栏等普通控件时，键盘焦点无法从页面切换回该控件(现象是页面与控件双焦点、
        //地址栏无法输入中文)；开启该开关后，设置普通控件焦点时会把窗口焦点一并设置回来
        //(设置CEF控件自身的焦点时，不会与原生子窗口争抢输入焦点)
        GetWindow()->SetCheckSetWindowFocus(true);
#elif defined (DUILIB_BUILD_FOR_LINUX_LIKE) && defined (DUILIB_BUILD_FOR_SDL)
        //CEF的真窗口(子窗口)模式不支持分层窗口：
        //Linux(X11)下分层窗口是32位ARGB窗口(depth=32)，CEF创建的子窗口(depth=24)会失败，导致网页无法显示。
        //此类窗口需要关闭自绘阴影(layered_window="false"、shadow_attached="false")
        const bool bIsLayeredWindow = GetWindow()->NativeWnd()->IsLayeredWindow();
        if (bIsLayeredWindow) {
            LogUtil::OutputLine(_T("CefControlNative::Init: CEF真窗口模式不支持分层窗口(Linux/X11)，")
                                _T("请为该窗口设置 shadow_attached=\"false\"、layered_window=\"false\"，")
                                _T("或改用离屏渲染模式(bEnableOffScreenRendering = true)"));
        }
        ASSERT(!bIsLayeredWindow && _T("CefControlNative::Init layered window error!"));
#endif
        m_pBrowserHandler = new CefBrowserHandler;
        m_pBrowserHandler->SetHostWindow(GetWindow());
        m_pBrowserHandler->SetHandlerDelegate(this);

        //异步创建Browser对象, 避免阻塞主界面的解析和显示速度
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefControlNative::ReCreateBrowser, this));
    }

    if (!m_jsBridge.get()) {
        m_jsBridge.reset(new ui::CefJSBridge);
    }
    BaseClass::Init();
}

void CefControlNative::ReCreateBrowser()
{
    GlobalManager::Instance().AssertUIThread();
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow == nullptr) {
        return;
    }
    ASSERT(pWindow->IsWindow());
    ASSERT(m_pBrowserHandler != nullptr);
    if (m_pBrowserHandler == nullptr) {
        return;
    }
    if (m_pBrowserHandler->GetBrowser() != nullptr) {
        //已经完成创建，不再重复创建Browser对象
        return;
    }

    //如果窗口没有完成首次显示，则等首次显示时再创建，避免出现闪黑屏现象
    if (!pWindow->IsWindowFirstShown()) {
        if (!m_bWindowFirstShown) {
            std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
            pWindow->AttachWindowFirstShown([weakFlag, this](const EventArgs& /*args*/) {
                if (!weakFlag.expired()) {
                    ReCreateBrowser();
                }
                return true;
                });
            m_bWindowFirstShown = true;
        }
        return;
    }

    // 使用有窗模式
    CefWindowInfo window_info;
    //该参数必须显示初始化，不能使用默认值
#if CEF_VERSION_MAJOR > 109
    window_info.runtime_style = CEF_RUNTIME_STYLE_ALLOY;
#endif
    UiRect rc = GetRect();
    Dpi().ClientSizeToWindowSize(rc);
    //注意：CefRect 的第三个/第四个参数是宽和高，不能传入 UiRect 的 right/bottom
    CefRect rect = { rc.left, rc.top, rc.Width(), rc.Height() };
#ifdef DUILIB_BUILD_FOR_WIN
    //Windows
    window_info.SetAsChild(pWindow->NativeWnd()->GetHWND(), rect);
#elif defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    //Linux
    CefWindowHandle hParenWindow = (CefWindowHandle)pWindow->NativeWnd()->GetX11WindowNumber();
    if (VideoDriverUtil::IsWayland()) {
        hParenWindow = (CefWindowHandle)pWindow->NativeWnd()->GetWaylandDisplayPointer();
    }
    window_info.SetAsChild(hParenWindow, rect);
#elif defined DUILIB_BUILD_FOR_MACOS
    //MacOS
    window_info.SetAsChild(pWindow->NativeWnd()->GetNSView(), rect);
#endif

    CefBrowserSettings browser_settings;
    CefString url = GetInitURL();//创建成功后，立即加载的URL
    CefBrowserHost::CreateBrowser(window_info, m_pBrowserHandler, url, browser_settings, nullptr, nullptr);
}

void CefControlNative::SetPos(ui::UiRect rc)
{
    GlobalManager::Instance().AssertUIThread();
    BaseClass::SetPos(rc);

    //更新页面子窗口的位置
    SetCefWindowPos(GetCefWindowHandle(), this);
}

void CefControlNative::OnGotFocus()
{
    if (!IsVisible() || !IsEnabled()) {
        return;
    }

    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        //页面获取焦点时，禁止主界面输入文字（解决的问题：macOS下：在页面输入文字，按键一次，会触发多次输入，应该是SDL内部又触发了输入）
        pWindow->NativeWnd()->SetImeOpenStatus(false);
        pWindow->NativeWnd()->SetTextInputArea(nullptr, 0);
    }

    if (!IsFocused()) {
        //避免双焦点控件的出现
        m_bInGotFocusEvent = true;
        SetFocus();
        m_bInGotFocusEvent = false;
    }
}

bool CefControlNative::OnSetFocus(const EventArgs& msg)
{
    if (!m_bInGotFocusEvent) {
        //避免在OnGotFocus回调函数中调用CefBrowserHost::SetFocus，容易产生死循环
        CefRefPtr<CefBrowserHost> browserHost = GetCefBrowserHost();
        if (browserHost != nullptr) {
            browserHost->SetFocus(true);
        }
    }
    return BaseClass::OnSetFocus(msg);
}

bool CefControlNative::OnKillFocus(const EventArgs& msg)
{
    CefRefPtr<CefBrowserHost> browserHost = GetCefBrowserHost();
    if (browserHost != nullptr) {
        browserHost->SetFocus(false);
    }
    return BaseClass::OnKillFocus(msg);
}

void CefControlNative::OnSetVisible(bool bChanged)
{
    GlobalManager::Instance().AssertUIThread();
    BaseClass::OnSetVisible(bChanged);

    //更新页面子窗口的可见性
    SetCefWindowVisible(GetCefWindowHandle(), this);
}

void CefControlNative::UpdateCefWindowPos()
{
    if (GetCefWindowHandle() == 0) {
        //CEF页面的窗口还没完成创建
        return;
    }

    BaseClass::UpdateCefWindowPos();
    //在Browser控件创建完成后，更新窗口位置和可见性
    SetPos(GetPos());
    SetVisible(IsVisible());
}

void CefControlNative::DoCloseAllNativeBrowsers(bool bForceClose)
{
    //解除CEF子窗口与父窗口的父子关系（避免其关闭的时候，同时也关闭父窗口，导致程序退出）
    if (!m_bSetCefWindowParentNull) {
        m_bSetCefWindowParentNull = true;
        RemoveCefWindowFromParent(GetCefWindowHandle());
    }
    DoCloseAllBrowsers(bForceClose);
}

void CefControlNative::CloseAllBrowsers()
{
    DoCloseAllNativeBrowsers(true);
}

void CefControlNative::SetWindow(ui::Window* pWindow)
{
    GlobalManager::Instance().AssertUIThread();
    if ((pWindow == nullptr) || (BaseClass::GetWindow() == pWindow)) {
        return;
    }
    BaseClass::SetWindow(pWindow);

    if (m_pBrowserHandler) {
        m_pBrowserHandler->SetHostWindow(pWindow);
        m_pBrowserHandler->SetHandlerDelegate(this);
    }

    //更新页面子窗口的父窗口
    SetCefWindowParent(GetCefWindowHandle(), this);
}

std::shared_ptr<IBitmap> CefControlNative::MakeImageSnapshot()
{
    std::vector<uint8_t> bitmap;
    int32_t width = 0;
    int32_t height = 0;
    bool bRet = CaptureCefWindowBitmap(GetCefWindowHandle(), bitmap, width, height);
    if (bRet && (width > 0) && (height > 0) && (bitmap.size() == (size_t)width * height * 4)) {
        std::shared_ptr<IBitmap> spBitmap;
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory != nullptr) {
            spBitmap.reset(pRenderFactory->CreateBitmap());
            if (spBitmap != nullptr) {
                if (!spBitmap->Init(width, height, bitmap.data())) {
                    spBitmap.reset();
                }
            }
        }
        return spBitmap;
    }
    return nullptr;
}

} //namespace ui

#endif //DUILIB_BUILD_FOR_CEF
