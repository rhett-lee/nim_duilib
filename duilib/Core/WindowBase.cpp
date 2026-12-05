#include "WindowBase.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Core/WindowCreateAttributes.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/MonitorUtil.h"
#include "duilib/Core/VideoDriverUtil_SDL.h"
#include <random>

namespace ui
{
WindowBase::WindowBase():
    m_pParentWindow(nullptr), 
    m_pNativeWindow(nullptr),
    m_bWindowFirstShown(false),
    m_bWindowActive(true),
    m_bWindowRgnUpdated(false),
    m_bWindowRgnSetFlag(false),
    m_windowSizeState(WindowSizeState::kUnknown),
    m_bSendDragEnterMsg(false),
    m_bLayeredWindowSetFlag(false),
    m_bInitShadowAttached(true)
{
    m_pNativeWindow = new NativeWindow(this);
}

WindowBase::~WindowBase()
{
    ClearWindowBase();
    if (m_pNativeWindow != nullptr) {
        delete m_pNativeWindow;
        m_pNativeWindow = nullptr;
    }
}

bool WindowBase::CreateWnd(WindowBase* pParentWindow, const WindowCreateParam& createParam)
{
    //解析XML，读取窗口的属性参数
    WindowCreateAttributes createAttributes;
    GetCreateWindowAttributes(createAttributes);
    m_bInitShadowAttached = createAttributes.m_bShadowAttached;
    SetWindowId(createParam.m_windowId);
    m_windowClassName = createParam.m_className;
    m_pParentWindow = pParentWindow;

    NativeWindow* pNativeWindow = pParentWindow != nullptr ? pParentWindow->NativeWnd() : nullptr;
    return m_pNativeWindow->CreateWnd(pNativeWindow, createParam, createAttributes);
}

int32_t WindowBase::DoModal(WindowBase* pParentWindow, const WindowCreateParam& createParam,
                            bool bCloseByEsc, bool bCloseByEnter)
{
    //解析XML，读取窗口的属性参数
    WindowCreateAttributes createAttributes;
    GetCreateWindowAttributes(createAttributes);
    m_bInitShadowAttached = createAttributes.m_bShadowAttached;
    SetWindowId(createParam.m_windowId);
    m_windowClassName = createParam.m_className;
    m_pParentWindow = pParentWindow;

    NativeWindow* pNativeWindow = pParentWindow != nullptr ? pParentWindow->NativeWnd() : nullptr;
    return m_pNativeWindow->DoModal(pNativeWindow, createParam, createAttributes, bCloseByEsc, bCloseByEnter);
}

bool WindowBase::CreateChildWnd(WindowBase* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight)
{
    SetWindowId(_T(""));
    m_pParentWindow = pParentWindow;
    NativeWindow* pNativeWindow = pParentWindow != nullptr ? pParentWindow->NativeWnd() : nullptr;
    return m_pNativeWindow->CreateChildWnd(pNativeWindow, nX, nY, nWidth, nHeight);
}

void WindowBase::OnNativeCreateWndMsg(bool bDoModal, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();

    //窗口完成创建，初始化（内部使用）
    InitWindowBase();

    //回调，让子类解析XML文件并与窗口绑定（内部使用，子类可重写）
    if (!windowFlag.expired()) {
        PreInitWindow();
    }
    //调用子类的初始化函数
    if (!windowFlag.expired()) {
        OnInitWindow();
    }
    if (!windowFlag.expired()) {
        //给应用层回调：窗口初始化完成（在窗口显示前初始化窗口布局等）
        SendWindowEvent(kWindowOnInitMsg);
    }
    //内部初始化（内部使用）
    if (!windowFlag.expired()) {
        PostInitWindow();
    }
    if (!windowFlag.expired()) {
        OnWindowCreateMsg(bDoModal, nativeMsg, bHandled);
    }    
    if (!windowFlag.expired()) {
        //给应用层回调
        SendWindowEvent(kWindowCreateMsg, (WPARAM)bDoModal ? 1 : 0);
    }
}

void WindowBase::ClearWindowBase()
{
    m_pParentWindow = nullptr;
    m_dpi.reset();

    //清除Native窗口的资源
    m_pNativeWindow->ClearNativeWindow();
}

void WindowBase::SetUseSystemCaption(bool bUseSystemCaption)
{
    //先更新请求值：Native窗口状态变化后会在回调中按请求值重新Resolve阴影、分层窗口等属性，
    //如果后更新请求值，回调会使用旧值，导致动态切换标题栏时属性恢复错误
    OnRequestedUseSystemCaptionChanged(bUseSystemCaption);
    m_pNativeWindow->SetUseSystemCaption(bUseSystemCaption, true);
    bool bRealUseSystemCaption = m_pNativeWindow->IsUseSystemCaption();
    if (bUseSystemCaption != bRealUseSystemCaption) {
        //没有请求成功，需要恢复
        OnRequestedUseSystemCaptionChanged(bRealUseSystemCaption);
        OnNativeUseSystemCaptionBarChanged();
    }
}

bool WindowBase::IsUseSystemCaption() const
{
    return m_pNativeWindow->IsUseSystemCaption();
}

bool WindowBase::IsSystemShadowSupported() const
{
    return m_pNativeWindow->IsSystemShadowSupported();
}

bool WindowBase::IsUseSystemShadow() const
{
    return m_pNativeWindow->IsSystemShadowEnabled();
}

bool WindowBase::SetLayeredWindowAlpha(int32_t nAlpha)
{
    if (m_pNativeWindow->SetLayeredWindowAlpha(nAlpha)) {
        OnRequestedLayeredWindowAlphaChanged(nAlpha);
        OnWindowAlphaChanged();
        return true;
    }
    return false;
}

uint8_t WindowBase::GetLayeredWindowAlpha() const
{
    return m_pNativeWindow->GetLayeredWindowAlpha();
}

bool WindowBase::SetLayeredWindowOpacity(int32_t nAlpha)
{
    if ((nAlpha >= 0) && (nAlpha < 255)) {
        //OpenGL渲染后端不支持层窗口：需要透明度的窗口无法使用GL绘制，直接忽略该设置
        IRender* pRender = IsRenderCreated() ? GetRender() : nullptr;
        if ((pRender != nullptr) && (pRender->GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType)) {
            return false;
        }
    }
    if (m_pNativeWindow->SetLayeredWindowOpacity(nAlpha)) {
        OnRequestedLayeredWindowOpacityChanged(nAlpha);
        OnWindowAlphaChanged();
        return true;
    }
    return false;
}

uint8_t WindowBase::GetLayeredWindowOpacity() const
{
    return m_pNativeWindow->GetLayeredWindowOpacity();
}

bool WindowBase::SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw)
{
    if (bIsLayeredWindow) {
        //OpenGL渲染后端不支持层窗口：GL绘制的内容无法通过UpdateLayeredWindow提交
        IRender* pRender = IsRenderCreated() ? GetRender() : nullptr;
        if ((pRender != nullptr) && (pRender->GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType)) {
            return false;
        }
    }
    bool bRet = m_pNativeWindow->SetLayeredWindow(bIsLayeredWindow, bRedraw);
    if (bRet) {
        //设置成功后才标记外部设置过该属性，避免设置失败（如Windows 7的子窗口不支持分层属性）后，
        //界面库内部无法再根据阴影等需求自动设置该属性
        m_bLayeredWindowSetFlag = true;
        OnRequestedLayeredWindowChanged(bIsLayeredWindow);
        OnLayeredWindowChanged();
    }
    return bRet;
}

bool WindowBase::SetLayeredWindowForConfig(bool bIsLayeredWindow, bool bRedraw)
{
    if (bIsLayeredWindow) {
        //OpenGL渲染后端不支持层窗口：与SetLayeredWindow的检查保持一致
        IRender* pRender = IsRenderCreated() ? GetRender() : nullptr;
        if ((pRender != nullptr) && (pRender->GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType)) {
            return false;
        }
    }
    //窗口配置应用：不设置"外部设置"标志，后续内部仍可根据阴影、系统标题栏等需求自动调整
    if (m_pNativeWindow->SetLayeredWindow(bIsLayeredWindow, bRedraw)) {
        OnLayeredWindowChanged();
        return true;
    }
    return false;
}

bool WindowBase::IsLayeredWindow() const
{
    return m_pNativeWindow->IsLayeredWindow();
}

bool WindowBase::IsLayeredWindowSetByUser() const
{
    return m_bLayeredWindowSetFlag;
}

void WindowBase::ResetLayeredWindowSetByUser()
{
    m_bLayeredWindowSetFlag = false;
}

bool WindowBase::OnRequestSetLayeredWindow(bool bIsLayeredWindow, bool bRedraw)
{
    if (bIsLayeredWindow == IsLayeredWindow()) {
        return true;
    }
    if (!m_bLayeredWindowSetFlag) {
        //如果外部未设置分层窗口属性，则内部自动设置
        bool bRet = m_pNativeWindow->SetLayeredWindow(bIsLayeredWindow, bRedraw);
        if (bRet) {
            OnLayeredWindowChanged();
        }
        return bRet;
    }
    else {
        //如果外部设置了分层窗口属性，则内部不自动设置，以外部设置的为准
        return false;
    }
}

void WindowBase::CloseWnd(int32_t nRet)
{
    m_pNativeWindow->CloseWnd(nRet);
}

void WindowBase::Close()
{
    m_pNativeWindow->Close();
}

bool WindowBase::IsClosingWnd() const
{
    return m_pNativeWindow->IsClosingWnd();
}

int32_t WindowBase::GetCloseParam() const
{
    return m_pNativeWindow->GetCloseParam();
}

bool WindowBase::AddMessageFilter(IUIMessageFilter* pFilter)
{
    if (std::find(m_aMessageFilters.begin(), m_aMessageFilters.end(), pFilter) != m_aMessageFilters.end()) {
        ASSERT(false);
        return false;
    }
    if (pFilter != nullptr) {
        m_aMessageFilters.push_back(pFilter);
    }
    return true;
}
bool WindowBase::RemoveMessageFilter(IUIMessageFilter* pFilter)
{
    auto iter = std::find(m_aMessageFilters.begin(), m_aMessageFilters.end(), pFilter);
    if (iter != m_aMessageFilters.end()) {
        m_aMessageFilters.erase(iter);
        return true;
    }
    return false;
}

LRESULT WindowBase::PostMsg(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    return m_pNativeWindow->PostMsg(uMsg, wParam, lParam);
}

void WindowBase::PostQuitMsg(int32_t nExitCode)
{
    return NativeWindow::PostQuitMsg(nExitCode);
}

WindowBase* WindowBase::WindowBaseFromPoint(const UiPoint& pt, bool bIgnoreChildWindow)
{
    WindowBase* pWindowBase = nullptr;
    INativeWindow* pNativeWindow = m_pNativeWindow->WindowBaseFromPoint(pt, bIgnoreChildWindow);
    if (pNativeWindow != nullptr) {
        pWindowBase = dynamic_cast<WindowBase*>(pNativeWindow);
    }
    return pWindowBase;
}

NativeWindow* WindowBase::NativeWnd() const
{
    return m_pNativeWindow;
}

WindowBase* WindowBase::GetParentWindow() const
{
    return m_pParentWindow.get();
}

bool WindowBase::SetParentWindow(WindowBase* pParentWindow)
{
    ASSERT((pParentWindow != nullptr) && pParentWindow->IsWindow());
    if ((pParentWindow == nullptr) || !pParentWindow->IsWindow()) {
        return false;
    }
    m_pParentWindow = pParentWindow;
    return m_pNativeWindow->SetParentWindow(pParentWindow->NativeWnd());
}

bool WindowBase::IsWindow() const
{
    return m_pNativeWindow->IsWindow();
}

bool WindowBase::IsChildWindow() const
{
    return m_pNativeWindow->IsChildWindow();
}

void WindowBase::InitWindowBase()
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return;
    }
    //初始化窗口自身的DPI管理器
    m_dpi = std::make_unique<DpiManager>();
    m_dpi->SetDisplayScaleForWindow(this);
}

void WindowBase::GetClientRect(UiRect& rcClient) const
{
    m_pNativeWindow->GetClientRect(rcClient);
}

void WindowBase::GetWindowRect(UiRect& rcWindow) const
{
    m_pNativeWindow->GetWindowRect(rcWindow);
}

void WindowBase::ScreenToClient(UiPoint& pt) const
{
    m_pNativeWindow->ScreenToClient(pt);
}

void WindowBase::ClientToScreen(UiPoint& pt) const
{
    m_pNativeWindow->ClientToScreen(pt);
}

void WindowBase::ClientToScreen(UiRect& rc) const
{
    UiPoint pt;
    pt.x = rc.left;
    pt.y = rc.top;
    ClientToScreen(pt);

    int32_t cx = rc.Width();
    Dpi().ClientSizeToWindowSize(cx);
    int32_t cy = rc.Height();
    Dpi().ClientSizeToWindowSize(cy);

    rc.right = pt.x + cx;
    rc.left = pt.x;
    rc.bottom = pt.y + cy;
    rc.top = pt.y;
}

void WindowBase::ScreenToClient(UiRect& rc) const
{
    UiPoint pt;
    pt.x = rc.left;
    pt.y = rc.top;
    ScreenToClient(pt);

    int32_t cx = rc.Width();
    Dpi().WindowSizeToClientSize(cx);
    int32_t cy = rc.Height();
    Dpi().WindowSizeToClientSize(cy);

    rc.right = pt.x + cx;
    rc.left = pt.x;
    rc.bottom = pt.y + cy;
    rc.top = pt.y;
}

void WindowBase::GetCursorPos(UiPoint& pt) const
{
    m_pNativeWindow->GetCursorPos(pt);
}

bool WindowBase::GetMonitorRect(UiRect& rcMonitor) const
{
    return m_pNativeWindow->GetMonitorRect(rcMonitor);
}

bool WindowBase::GetPrimaryMonitorWorkRect(UiRect& rcWork)
{
    return NativeWindow::GetPrimaryMonitorWorkRect(rcWork);
}

bool WindowBase::GetMonitorWorkRect(UiRect& rcWork) const
{
    return m_pNativeWindow->GetMonitorWorkRect(rcWork);
}

bool WindowBase::GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const
{
    return m_pNativeWindow->GetMonitorWorkRect(pt, rcWork);
}

void WindowBase::SetCapture()
{
    m_pNativeWindow->SetCapture();
}

void WindowBase::ReleaseCapture()
{
    m_pNativeWindow->ReleaseCapture();
}

bool WindowBase::IsCaptured() const
{
    return m_pNativeWindow->IsCaptured();
}

bool WindowBase::ShowWindow(ShowWindowCommands nCmdShow)
{
    return m_pNativeWindow->ShowWindow(nCmdShow);
}

void WindowBase::ShowModalFake()
{
    NativeWindow* pNativeWindow = GetParentWindow() != nullptr ? GetParentWindow()->NativeWnd() : nullptr;
    m_pNativeWindow->ShowModalFake(pNativeWindow);
}

bool WindowBase::IsFakeModal() const
{
    return m_pNativeWindow->IsFakeModal();
}

bool WindowBase::IsDoModal() const
{
    return m_pNativeWindow->IsDoModal();
}

void WindowBase::CenterWindow()
{
    m_pNativeWindow->CenterWindow();
}

void WindowBase::SetWindowAlwaysOnTop(bool bOnTop)
{
    m_pNativeWindow->SetWindowAlwaysOnTop(bOnTop);
}

bool WindowBase::IsWindowAlwaysOnTop() const
{
    return m_pNativeWindow->IsWindowAlwaysOnTop();
}

bool WindowBase::SetWindowForeground()
{
    return m_pNativeWindow->SetWindowForeground();
}

bool WindowBase::IsWindowForeground() const
{
    return m_pNativeWindow->IsWindowForeground();
}

bool WindowBase::SetWindowFocus()
{
    return m_pNativeWindow->SetWindowFocus();
}

bool WindowBase::KillWindowFocus()
{
    return m_pNativeWindow->KillWindowFocus();
}

bool WindowBase::IsWindowFocused() const
{
    return m_pNativeWindow->IsWindowFocused();
}

void WindowBase::CheckSetWindowFocus()
{
    return m_pNativeWindow->CheckSetWindowFocus();
}

bool WindowBase::EnterFullscreen()
{
    return m_pNativeWindow->EnterFullscreen();
}

bool WindowBase::ExitFullscreen()
{
    return m_pNativeWindow->ExitFullscreen();
}

bool WindowBase::IsWindowMaximized() const
{
    return m_pNativeWindow->IsWindowMaximized();
}

bool WindowBase::IsWindowMaximizable() const
{
    return m_pNativeWindow->IsWindowMaximizable();
}

bool WindowBase::IsWindowFullscreenSupported() const
{
    return m_pNativeWindow->IsWindowFullscreenSupported();
}

bool WindowBase::IsWindowMinimized() const
{
    return m_pNativeWindow->IsWindowMinimized();
}

bool WindowBase::IsWindowFullscreen() const
{
    return m_pNativeWindow->IsWindowFullscreen();
}

bool WindowBase::EnableWindow(bool bEnable)
{
    return m_pNativeWindow->EnableWindow(bEnable);
}

bool WindowBase::IsWindowEnabled() const
{
    return m_pNativeWindow->IsWindowEnabled();
}

bool WindowBase::IsWindowVisible() const
{
    return m_pNativeWindow->IsWindowVisible();
}

bool WindowBase::SetWindowPos(const InsertAfterWnd& insertAfter, int32_t X, int32_t Y, int32_t cx, int32_t cy, uint32_t uFlags)
{
    NativeWindow* pNativeWindow = insertAfter.m_pWindow != nullptr ? insertAfter.m_pWindow->NativeWnd() : nullptr;
    return m_pNativeWindow->SetWindowPos(pNativeWindow, insertAfter.m_hwndFlag, X, Y, cx, cy, uFlags);
}

bool WindowBase::MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint)
{
    return m_pNativeWindow->MoveWindow(X, Y, nWidth, nHeight, bRepaint);
}

bool WindowBase::SetPopupWindowPos(const UiRect& rcWindow, ShowWindowCommands nShowCmd)
{
    if (!IsWindow() || rcWindow.IsEmpty()) {
        return false;
    }
#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
    if (IsWindowVisible() && (NativeWnd() != nullptr) && VideoDriverUtil::IsWayland()) {
        //Wayland下，弹出窗口(xdg_popup)在显示时会固定窗口尺寸，显示后再调整窗口尺寸不会生效
        //(参见 ToolTip_SDL.cpp 中的说明)。
        //当窗口尺寸需要变化时（例如FilterCombo过滤列表后高度变化、AutoComplete候选项数量变化），
        //先隐藏窗口（隐藏时SDL会销毁xdg_popup），更新位置和尺寸后再重新显示，
        //使合成器按新的尺寸重新创建弹出窗口。
        UiRect rcClient;
        GetClientRect(rcClient);
        int32_t nClientWidth = rcWindow.Width();
        int32_t nClientHeight = rcWindow.Height();
        Dpi().WindowSizeToClientSize(nClientWidth);
        Dpi().WindowSizeToClientSize(nClientHeight);
        if ((rcClient.Width() != nClientWidth) || (rcClient.Height() != nClientHeight)) {
            ShowWindow(kSW_HIDE);
            SetWindowPos(InsertAfterWnd(), rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), kSWP_NOZORDER | kSWP_NOACTIVATE);
            ShowWindow(nShowCmd);
            return true;
        }
    }
#else
    (void)nShowCmd;
#endif
    return SetWindowPos(InsertAfterWnd(), rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), kSWP_NOZORDER | kSWP_NOACTIVATE);
}

UiRect WindowBase::GetWindowPos(bool bContainShadow) const
{
    ASSERT(IsWindow());
    UiRect rcPos;
    GetWindowRect(rcPos);
    if (!bContainShadow) {
        UiPadding rcShadow;
        GetCurrentShadowCorner(rcShadow);
        //GetWindowRect返回的是屏幕坐标(窗口坐标)，而阴影边距是布局坐标(物理像素)，
        //两者之间存在像素密度差异，必须先换算到同一坐标系再扣除，否则像素密度>1时定位会偏移
        Dpi().ClientSizeToWindowSize(rcShadow);
        rcPos.Deflate(rcShadow);
    }
    return rcPos;
}

void WindowBase::Resize(int cx, int cy, bool bContainShadow, bool bNeedDpiScale)
{
    ASSERT(cx >= 0 && cy >= 0);
    if (cx < 0) {
        cx = 0;
    }
    if (cy < 0) {
        cy = 0;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleWindowSize(cy);
        Dpi().ScaleWindowSize(cx);
    }

    if (!bContainShadow) {
        UiPadding rcShadow;
        GetShadowCorner(rcShadow);
        Dpi().ScaleWindowSize(rcShadow.left);
        Dpi().ScaleWindowSize(rcShadow.top);
        Dpi().ScaleWindowSize(rcShadow.right);
        Dpi().ScaleWindowSize(rcShadow.bottom);
        cx += rcShadow.left + rcShadow.right;
        cy += rcShadow.top + rcShadow.bottom;
    }
    ASSERT(IsWindow());
    WindowBase::SetWindowPos(InsertAfterWnd(), 0, 0, cx, cy, kSWP_NOZORDER | kSWP_NOMOVE | kSWP_NOACTIVATE);
}

bool WindowBase::SetWindowIcon(const FilePath& iconFilePath)
{
    return m_pNativeWindow->SetWindowIcon(iconFilePath);
}

bool WindowBase::SetWindowIcon(const std::vector<uint8_t>& iconFileData, const DString& iconFileName)
{
    return m_pNativeWindow->SetWindowIcon(iconFileData, iconFileName);
}

void WindowBase::SetText(const DString& strText)
{
    m_pNativeWindow->SetText(strText);
}

DString WindowBase::GetText() const
{
    return m_pNativeWindow->GetText();
}

void WindowBase::SetTextId(const DString& strTextId)
{
    ASSERT(IsWindow());
    m_textId = strTextId;
    m_pNativeWindow->SetText(GlobalManager::Instance().Lang().GetStringByID(strTextId));  
}

const DString& WindowBase::GetTextId() const
{
    return m_textId;
}

const DString& WindowBase::GetWindowId() const
{
    return m_windowId;
}

//生成12位的随机字符串
static std::string generate_12digit_random()
{
    std::random_device rd;
    std::mt19937_64 generator(rd());
    std::uniform_int_distribution<int64_t> distribution(
        100000000000,  // 最小12位数
        999999999999   // 最大12位数
    );

    return std::to_string(distribution(generator));
}

void WindowBase::SetWindowId(const DString& windowId)
{
    m_windowId = windowId;
    if (m_windowId.empty()) {
        //随机生成一个Id
        m_windowId = StringConvert::UTF8ToT(generate_12digit_random());
    }
}

const DString& WindowBase::GetWindowClassName() const
{
    return m_windowClassName;
}

const DpiManager& WindowBase::Dpi() const
{
    return (m_dpi != nullptr) ? *m_dpi : GlobalManager::Instance().Dpi();
}

bool WindowBase::ChangeDisplayScale(uint32_t nNewDisplayScaleFactor, bool bDisableDpiAware)
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    //DPI缩放比值限制在60到300之间(小于50的时候，会出问题，比如原来是1的，经过DPI转换后，会变成0，导致很多逻辑失效)
    const uint32_t nDisplayScaleFactorMin = (uint32_t)(DUILIB_DISPLAY_SCALE_MIN * 100 + 0.5f);
    const uint32_t nDisplayScaleFactorMax = (uint32_t)(DUILIB_DISPLAY_SCALE_MAX * 100 + 0.5f);
    ASSERT((nNewDisplayScaleFactor >= nDisplayScaleFactorMin) && (nNewDisplayScaleFactor <= nDisplayScaleFactorMax)) ;
    if ((nNewDisplayScaleFactor < nDisplayScaleFactorMin) || (nNewDisplayScaleFactor > nDisplayScaleFactorMax)) {
        return false;
    }

    uint32_t nOldScaleFactor = Dpi().GetDisplayScaleFactor();
    if (m_dpi == nullptr) {
        m_dpi = std::make_unique<DpiManager>();
    }
    //更新窗口的DPI值为新值
    m_dpi->SetDisplayScale(nNewDisplayScaleFactor / 100.0f, m_dpi->GetPixelDensity());

    //标记为用户自定义DPI，不再跟随屏幕DPI变化
    if (bDisableDpiAware) {
        m_dpi->SetUserDefinedDpi(true);
    }

    uint32_t nNewScaleFactor = m_dpi->GetDisplayScaleFactor();

    //按新的DPI更新窗口布局
    OnDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);
    OnWindowDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);

    //更新窗口大小：需要按照显示比例大小同比例缩放，但不需要按窗口像素密度处理
    if (nNewScaleFactor != nOldScaleFactor) {
        UiRect rcOldWindow;
        GetWindowRect(rcOldWindow);
        int32_t cx = Dpi().GetScaleInt(rcOldWindow.Width(), nOldScaleFactor);
        int32_t cy = Dpi().GetScaleInt(rcOldWindow.Height(), nOldScaleFactor);
        m_pNativeWindow->MoveWindow(rcOldWindow.left, rcOldWindow.top, cx, cy, true);
    }

    //重绘窗口内容
    UiRect rcClient;
    GetClientRect(rcClient);
    Invalidate(rcClient);
    return true;
}

void WindowBase::OnProcessDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity)
{
    if ((fNewDisplayScale < 0.9999f) || (fNewPixelDensity < 0.9999f)) {
        //无效值
        return;
    }
    //更新全局DPI管理器的DPI值
    float fMonitorDisplayScale = MonitorUtil::GetPrimaryMonitorDisplayScale();
    DpiManager& dpi = GlobalManager::Instance().Dpi();
    if (!dpi.IsUserDefinedDpi() && dpi.IsDpiAware() && !IsFloatEqual(fMonitorDisplayScale, dpi.GetDisplayScale())) {
        dpi.SetDisplayScale(fMonitorDisplayScale, dpi.GetPixelDensity());
    }

    //此消息必须处理，否则窗口大小与界面的比例将失调
    uint32_t nOldScaleFactor = 0;
    uint32_t nNewScaleFactor = 0;
    if (m_dpi != nullptr) {
        nOldScaleFactor = m_dpi->GetDisplayScaleFactor();
        nNewScaleFactor = nOldScaleFactor;
    }
    if ((m_dpi != nullptr) && !m_dpi->IsUserDefinedDpi() && m_dpi->IsDpiAware()) {
        if (!m_dpi->IsDisplayScaleChanged(fNewDisplayScale, fNewPixelDensity)) {
            //无变化，不处理
            return;
        }
        //更新窗口的DPI缩放比为新值
        nOldScaleFactor = m_dpi->GetDisplayScaleFactor();
        m_dpi->SetDisplayScale(fNewDisplayScale, fNewPixelDensity);
        nNewScaleFactor = m_dpi->GetDisplayScaleFactor();

        //按新的DPI更新窗口布局
        if (nOldScaleFactor != nNewScaleFactor) {
            OnDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);            
        }
    }

    //该回调，无论是否变化，都需要通知应用层
    OnWindowDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);
}

void WindowBase::OnDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor)
{
    if ((nOldScaleFactor == nNewScaleFactor) || (nNewScaleFactor == 0)) {
        return;
    }
    if (!Dpi().CheckDisplayScaleFactor(nNewScaleFactor)) {
        return;
    }
    UiSize szMinWindow = NativeWnd()->GetWindowMinimumSize();
    szMinWindow = Dpi().GetScaleSize(szMinWindow, nOldScaleFactor);
    NativeWnd()->SetWindowMinimumSize(szMinWindow);

    UiSize szMaxWindow = NativeWnd()->GetWindowMaximumSize();
    szMaxWindow = Dpi().GetScaleSize(szMaxWindow, nOldScaleFactor);
    NativeWnd()->SetWindowMaximumSize(szMaxWindow);

    m_rcSizeBox = Dpi().GetScaleRect(m_rcSizeBox, nOldScaleFactor);
    m_rcCaption = Dpi().GetScaleRect(m_rcCaption, nOldScaleFactor);
}

bool WindowBase::NeedSetWindowRgn()
{
    if (IsChildWindow()) {
        //子窗口，不自动设置RGN
        return false;
    }
    return true;
}


void WindowBase::UpdateWindowRGN(bool bRedraw)
{
    m_bWindowRgnUpdated = true;
    //此函数的主要功能：设置窗口的RGN，从而实现窗口的圆角或者直角功能
    if (!NeedSetWindowRgn()) {
        //不支持，立即返回
        if (m_bWindowRgnSetFlag) {
            ClearWindowRgn(bRedraw);
        }
        return;
    }
    if (IsUseSystemCaption() || IsUseSystemShadow() || IsWindowMinimized() || IsWindowMaximized()) {
        //使用系统工具栏，窗口最小化，窗口最大化的情况下，关闭RGN设置
        ClearWindowRgn(bRedraw);
    }
    else {
        //其他情况下
        UiSize szRoundCorner = GetWindowRgnRoundCorner();
        if (szRoundCorner.cx > 0 && szRoundCorner.cy > 0) {
            //该窗口的配置为圆角窗口
            UiRect rcWnd;
            GetWindowRect(rcWnd);
            //进行DPI缩放
            float rx = Dpi().GetScaleFloat((float)szRoundCorner.cx);
            float ry = Dpi().GetScaleFloat((float)szRoundCorner.cy);
            SetWindowRoundRectRgn(rcWnd, rx, ry, bRedraw);
        }
        else {
            //配置为直角窗口
            //不需要设置RGN的时候，使用与窗口大小相同的矩形RGN，而不是使用默认值（因为默认情况下，窗口的左上角和右上角是圆角，左下角和右下角是直角）
            UiRect rcWnd;
            GetWindowRect(rcWnd);
            rcWnd.Offset(-rcWnd.left, -rcWnd.top);
            rcWnd.right++;
            rcWnd.bottom++;
            SetWindowRectRgn(rcWnd, bRedraw);
        }
    }
}

UiSize WindowBase::GetWindowRgnRoundCorner() const
{
    return GetRoundCorner();
}

bool WindowBase::SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw)
{
    m_bWindowRgnSetFlag = true;
    return m_pNativeWindow->SetWindowRoundRectRgn(rcWnd, rx, ry, bRedraw);
}

bool WindowBase::SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw)
{
    m_bWindowRgnSetFlag = true;
    return m_pNativeWindow->SetWindowRectRgn(rcWnd, bRedraw);
}

void WindowBase::ClearWindowRgn(bool bRedraw)
{
    m_bWindowRgnSetFlag = false;
    m_pNativeWindow->ClearWindowRgn(bRedraw);
}

void WindowBase::Invalidate(const UiRect& rcItem)
{
    GlobalManager::Instance().AssertUIThread();
    m_pNativeWindow->Invalidate(rcItem);
}

bool WindowBase::UpdateWindow() const
{
    return m_pNativeWindow->UpdateWindow();
}

void WindowBase::KeepParentActive()
{
    m_pNativeWindow->KeepParentActive();
}

const UiRect& WindowBase::GetSizeBox() const
{
    return m_rcSizeBox;
}

void WindowBase::SetSizeBox(const UiRect& rcSizeBox, bool bNeedDpiScale)
{
    m_rcSizeBox = rcSizeBox;
    if (bNeedDpiScale) {
        Dpi().ScaleRect(m_rcSizeBox);
    }
    if (m_rcSizeBox.left < 0) {
        m_rcSizeBox.left = 0;
    }
    if (m_rcSizeBox.top < 0) {
        m_rcSizeBox.top = 0;
    }
    if (m_rcSizeBox.right < 0) {
        m_rcSizeBox.right = 0;
    }
    if (m_rcSizeBox.bottom < 0) {
        m_rcSizeBox.bottom = 0;
    }
}

const UiRect& WindowBase::GetCaptionRect() const
{
    return m_rcCaption;
}

void WindowBase::SetCaptionRect(const UiRect& rcCaption, bool bNeedDpiScale)
{
    m_rcCaption = rcCaption;
    if (bNeedDpiScale) {
        Dpi().ScaleRect(m_rcCaption);
    }
}

const UiRect& WindowBase::GetSysMenuRect() const
{
    return m_rcSysMenuRect;
}

void WindowBase::SetSysMenuRect(const UiRect& rcSysMenuRect, bool bNeedDpiScale)
{
    m_rcSysMenuRect = rcSysMenuRect;
    if (bNeedDpiScale) {
        Dpi().ScaleRect(m_rcSysMenuRect);
    }
}

void WindowBase::SetEnableSnapLayoutMenu(bool bEnable)
{
    m_pNativeWindow->SetEnableSnapLayoutMenu(bEnable);
}

bool WindowBase::IsEnableSnapLayoutMenu() const
{
    return m_pNativeWindow->IsEnableSnapLayoutMenu();
}

void WindowBase::SetEnableSysMenu(bool bEnable)
{
    m_pNativeWindow->SetEnableSysMenu(bEnable);
}

bool WindowBase::IsEnableSysMenu() const
{
    return m_pNativeWindow->IsEnableSysMenu();
}

const UiSize& WindowBase::GetRoundCorner() const
{
    return m_szRoundCorner;
}

void WindowBase::SetRoundCorner(int32_t cx, int32_t cy)
{
    ASSERT(cx >= 0);
    ASSERT(cy >= 0);
    if ((cx < 0) || (cy < 0)) {
        return;
    }
    //两个参数要么同时等于0，要么同时大于0，否则参数无效
    ASSERT(((cx > 0) && (cy > 0)) || ((cx == 0) && (cy == 0)));
    if (cx == 0) {
        if (cy != 0) {
            return;
        }
    }
    else {
        if (cy == 0) {
            return;
        }
    }
    m_szRoundCorner.cx = cx;
    m_szRoundCorner.cy = cy;
}

void WindowBase::SetWindowMaximumSize(const UiSize& szMinWindow, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        NativeWnd()->SetWindowMaximumSize(Dpi().GetScaleWindowSize(szMinWindow));
    }
    else {
        NativeWnd()->SetWindowMaximumSize(szMinWindow);
    }
}

const UiSize& WindowBase::GetWindowMaximumSize() const
{
    return NativeWnd()->GetWindowMaximumSize();
}

void WindowBase::SetWindowMinimumSize(const UiSize& szMaxWindow, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        NativeWnd()->SetWindowMinimumSize(Dpi().GetScaleWindowSize(szMaxWindow));
    }
    else {
        NativeWnd()->SetWindowMinimumSize(szMaxWindow);
    }
}

const UiSize& WindowBase::GetWindowMinimumSize() const
{
    return NativeWnd()->GetWindowMinimumSize();
}

int32_t WindowBase::SetWindowHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    return m_pNativeWindow->SetWindowHotKey(wVirtualKeyCode, wModifiers);
}

bool WindowBase::GetWindowHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const
{
    return m_pNativeWindow->GetWindowHotKey(wVirtualKeyCode, wModifiers);
}

bool WindowBase::RegisterHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers, int32_t id)
{
    return m_pNativeWindow->RegisterHotKey(wVirtualKeyCode, wModifiers, id);
}

bool WindowBase::UnregisterHotKey(int32_t id)
{
    return m_pNativeWindow->UnregisterHotKey(id);
}

const UiPoint& WindowBase::GetLastMousePos() const
{
    return m_pNativeWindow->GetLastMousePos();
}

void WindowBase::SetLastMousePos(const UiPoint& pt)
{
    m_pNativeWindow->SetLastMousePos(pt);
}

void* WindowBase::GetWindowHandle() const
{
    return m_pNativeWindow->GetWindowHandle();
}

#ifdef DUILIB_BUILD_FOR_SDL
DString WindowBase::GetVideoDriverName() const
{
    return m_pNativeWindow->GetVideoDriverName();
}

DString WindowBase::GetWindowRenderName() const
{
    return m_pNativeWindow->GetWindowRenderName();
}
#endif

void WindowBase::OnNativeWindowEnterFullscreen()
{
    NotifyWindowEnterFullscreen(); //供Window子类处理业务
    OnWindowEnterFullscreen();     //供应用层处理业务

    m_windowSizeState = WindowSizeState::kFullscreen;
    SendWindowEvent(kWindowEnterFullscreenMsg);
}

void WindowBase::OnNativeWindowExitFullscreen()
{
    NotifyWindowExitFullscreen();   //供Window子类处理业务
    OnWindowExitFullscreen();       //供应用层处理业务
    SendWindowEvent(kWindowExitFullscreenMsg);
}

const DpiManager& WindowBase::OnNativeGetDpi() const
{
    return Dpi();
}

void WindowBase::OnNativeGetShadowCorner(UiPadding& rcShadow) const
{
    GetCurrentShadowCorner(rcShadow);
}

void WindowBase::OnNativeUpdateShadowInputRegion(bool bEnableClickThrough)
{
#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
    NativeWindow* pNativeWnd = NativeWnd();
    if (pNativeWnd != nullptr) {
        pNativeWnd->UpdateShadowInputRegion(bEnableClickThrough);
    }
#else
    (void)bEnableClickThrough;
#endif
}

UiRect WindowBase::OnNativeGetSizeBox() const
{
    return GetSizeBox();
}

void WindowBase::OnNativeUseSystemCaptionBarChanged()
{
    OnUseSystemCaptionBarChanged();
}

void WindowBase::OnNativeGetCaptionRect(UiRect& captionRect) const
{
    captionRect = GetCaptionRect();
}

void WindowBase::OnNativeGetSysMenuRect(UiRect& sysMenuRect) const
{
    sysMenuRect = GetSysMenuRect();
}

bool WindowBase::OnNativeIsPtInCaptionBarControl(const UiPoint& pt) const
{
    return IsPtInCaptionBarControl(pt);
}

bool WindowBase::OnNativeIsHitTestTransparent(const UiPoint& pt) const
{
    return IsHitTestTransparent(pt);
}

bool WindowBase::IsPtInShadowArea(const UiPoint& pt) const
{
    UiRect rcClient;
    GetClientRect(rcClient);
    if (rcClient.IsEmpty() || !rcClient.ContainsPt(pt)) {
        return false;
    }
    UiPadding rcShadow;
    GetCurrentShadowCorner(rcShadow);
    if (rcShadow.IsEmpty()) {
        return false;
    }
    UiRect rcVisual = rcClient;
    rcVisual.Deflate(rcShadow.left, rcShadow.top, rcShadow.right, rcShadow.bottom);
    if (rcVisual.IsEmpty()) {
        return false;
    }
    return !rcVisual.ContainsPt(pt);
}

bool WindowBase::IsPtInBlankArea(const UiPoint& pt) const
{
    //默认只把自绘阴影边距视为空白区域，派生类可以扩展判断范围
    return IsPtInShadowArea(pt);
}

bool WindowBase::OnNativeHasMinMaxBox(bool& bMinimizeBox, bool& bMaximizeBox) const
{
    return HasMinMaxBox(bMinimizeBox, bMaximizeBox);
}

bool WindowBase::OnNativeIsPtInMaximizeRestoreButton(const UiPoint& pt) const
{
    return IsPtInMaximizeRestoreButton(pt);
}

void WindowBase::OnNativePreCloseWindow()
{
    NativeWindow* pNativeWindow = GetParentWindow() != nullptr ? GetParentWindow()->NativeWnd() : nullptr;
    m_pNativeWindow->OnCloseModalFake(pNativeWindow);
    PreCloseWindow();
}

void WindowBase::OnNativePostCloseWindow()
{
    PostCloseWindow();
}

bool WindowBase::OnNativePreparePaint()
{
    return OnPreparePaint();
}

IRenderWindow* WindowBase::OnNativeGetRender() const
{
    //窗口的渲染对象实现IRenderWindow接口；若当前渲染对象不支持（如空实现），则返回nullptr
    return dynamic_cast<IRenderWindow*>(GetRender());
}

Control* WindowBase::OnNativeFindControl(const UiPoint& pt) const
{
    return OnFindControl(pt);
}

bool WindowBase::OnNativeRequestSetLayeredWindow(bool bIsLayeredWindow, bool bRedraw)
{
    return OnRequestSetLayeredWindow(bIsLayeredWindow, bRedraw);
}

void WindowBase::OnNativeDisplayResolutionChangedMsg(int32_t nColorDepth, int32_t nScreenWidth, int32_t nScreenHeight)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDisplayResolutionChangedMsg(nColorDepth, nScreenWidth, nScreenHeight);
    if (!windowFlag.expired()) {
        WindowDisplayResolutionData displayResolution;
        displayResolution.m_nColorDepth = nColorDepth;
        displayResolution.m_nScreenWidth = nScreenWidth;
        displayResolution.m_nScreenHeight = nScreenHeight;
        SendWindowEvent(kWindowDisplayResolutionChangedMsg, (WPARAM)&displayResolution);
    }
}

void WindowBase::OnNativeDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
    if (!windowFlag.expired()) {
        WindowDisplayScaleData displayScale;
        displayScale.m_fNewDisplayScale = fNewDisplayScale;
        displayScale.m_fNewPixelDensity = fNewPixelDensity;
        SendWindowEvent(kWindowDisplayScaleChangedMsg, (WPARAM)&displayScale);
    }
}

void WindowBase::OnNativeDwmCompositionChangedMsg(bool bDwmCompositionEnabled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDwmCompositionChangedMsg(bDwmCompositionEnabled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowDwmCompositionChangedMsg, bDwmCompositionEnabled ? 1 : 0);
    }    
}

void WindowBase::OnNativeProcessDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity)
{
    OnProcessDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
}

void WindowBase::OnNativeFinalMessage()
{
    if (IsChildWindow() || GlobalManager::Instance().Windows().HasWindowBase(this)) {
        //发送一个窗口关闭事件
        std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
        WPARAM wParam = (WPARAM)GetCloseParam();
        SendWindowEvent(kWindowCloseMsg, wParam);
        if (windowFlag.expired()) {
            return;
        }
    }
    FinalMessage();
}

LRESULT WindowBase::OnNativeWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    LRESULT lResult = 0;
    if (!m_aMessageFilters.empty()) {
        //有注册消息过滤器
        std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
        //第一优先级：将消息发给过滤器进行过滤（可以通过设置bHandled为true来截获消息处理）
        //使用快照遍历：过滤器在回调中可能增加/删除其它过滤器，直接遍历成员容器会导致迭代器失效
        const std::vector<IUIMessageFilter*> messageFilters = m_aMessageFilters;
        for (IUIMessageFilter* filter : messageFilters) {
            if (filter == nullptr) {
                continue;
            }
            lResult = filter->FilterMessage(uMsg, wParam, lParam, bHandled);
            if (bHandled || windowFlag.expired()) {
                //过滤器处理后截获此消息，不再进行派发
                return lResult;
            }
        }

        //第二优先级：派发给子类回调函数（子类可以通过设置bHandled为true来截获消息处理）   
        if (!bHandled && !windowFlag.expired()) {
            lResult = OnWindowMessage(uMsg, wParam, lParam, bHandled);
        }
    }
    else {
        //没有注册消息过滤器
        lResult = OnWindowMessage(uMsg, wParam, lParam, bHandled);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeWindowPosChangedMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnWindowPosChangedMsg(nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowPosChangedMsg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    UpdateWindowRGN(true);
    LRESULT lResult = OnSizeMsg(sizeType, newWindowSize, nativeMsg, bHandled);
    if (windowFlag.expired()) {
        return lResult;
    }
    SendWindowEvent(kWindowSizeMsg, (WPARAM)sizeType);
    if (windowFlag.expired()) {
        return lResult;
    }

    //窗口大小改变时，主动触发重绘（避免分层窗口的情况下，窗口不绘制的现象出现）
    UiRect rcClient;
    GetClientRect(rcClient);
    Invalidate(rcClient);

    //通知最终的窗口状态事件
    if (sizeType == WindowSizeType::kSIZE_MAXIMIZED) {
        //最大化
        if (!IsWindowFullscreen()) {
            //非全屏状态
            m_windowSizeState = WindowSizeState::kMaximized;
            SendWindowEvent(kWindowMaximizedMsg);
        }
    }
    else if (sizeType == WindowSizeType::kSIZE_RESTORED) {
        //还原
        if (m_windowSizeState != WindowSizeState::kRestored) {
            m_windowSizeState = WindowSizeState::kRestored;
            SendWindowEvent(kWindowRestoredMsg);
        }
    }
    else if (sizeType == WindowSizeType::kSIZE_MINIMIZED) {
        //最小化
        m_windowSizeState = WindowSizeState::kMinimized;
        SendWindowEvent(kWindowMinimizedMsg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMoveMsg(const UiPoint& ptTopLeft, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMoveMsg(ptTopLeft, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowMoveMsg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeShowWindowMsg(bool bShow, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnShowWindowMsg(bShow, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowShowWindowMsg, bShow ? 1 : 0);
    }
    return lResult;
}

LRESULT WindowBase::OnNativePaintMsg(const UiRect& rcPaint, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnPaintMsg(rcPaint, nativeMsg, bHandled);
    if (windowFlag.expired()) {
        return lResult;
    }
    SendWindowEvent(kWindowPaintMsg);
    if (windowFlag.expired()) {
        return lResult;
    }

    //首次绘制事件, 给一次回调
    if (!IsWindowFirstShown()) {
        m_bWindowFirstShown = true;

        //触发第一次绘制事件
        SendWindowEvent(kWindowFirstShown);
        if (windowFlag.expired()) {
            return lResult;
        }

        //如果未触发窗口大小变化，则触发一次(设置RGN等)
        if (!m_bWindowRgnUpdated) {
            m_bWindowRgnUpdated = true;
            UpdateWindowRGN(false);
        }
    }
    return lResult;
}

LRESULT WindowBase::OnNativeSetFocusMsg(INativeWindow* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    WindowBase* pLostFocusWindowBase = nullptr;
    if (pLostFocusWindow != nullptr) {
        pLostFocusWindowBase = dynamic_cast<WindowBase*>(pLostFocusWindow);
    }
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnSetFocusMsg(pLostFocusWindowBase, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowSetFocusMsg, (WPARAM)pLostFocusWindowBase);
    }    
    return lResult;
}

LRESULT WindowBase::OnNativeKillFocusMsg(INativeWindow* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    WindowBase* pSetFocusWindowBase = nullptr;
    if (pSetFocusWindow != nullptr) {
        pSetFocusWindowBase = dynamic_cast<WindowBase*>(pSetFocusWindow);
    }
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    //焦点转移给本窗口的"不抢焦点"子窗口（例如自动完成浮层）时，不属于窗口失焦：
    //此时不广播窗口级的"失去焦点"事件（该事件用于处理多焦点问题），
    //否则应用层会在此事件中清空控件焦点，导致依赖焦点的浮层被提前关闭
    bool bSendKillFocusEvent = true;
    if ((pSetFocusWindowBase != nullptr) && (pSetFocusWindowBase->GetParentWindow() == this) &&
        (pSetFocusWindowBase->NativeWnd() != nullptr) && pSetFocusWindowBase->NativeWnd()->IsWindowNoActivate()) {
        bSendKillFocusEvent = false;
    }
    LRESULT lResult = OnKillFocusMsg(pSetFocusWindowBase, nativeMsg, bHandled);
    if (!windowFlag.expired() && bSendKillFocusEvent) {
        SendWindowEvent(kWindowKillFocusMsg, (WPARAM)pSetFocusWindowBase);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeActivateMsg(bool bActive, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    //继续默认处理（保持系统原有的激活行为）
    bHandled = false;
    if (IsClosingWnd()) {
        //窗口销毁过程中，不再更新状态和重绘
        return 0;
    }
    if (m_bWindowActive == bActive) {
        //状态未变化，避免重复重绘
        return 0;
    }
    m_bWindowActive = bActive;

    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    //通知子类（Window中实现整窗重绘）
    OnWindowActiveChanged(bActive);
    if (!windowFlag.expired()) {
        //发送窗口级事件，供应用层处理（例如暂停动画、通知CEF等）
        SendWindowEvent(bActive ? kWindowActivatedMsg : kWindowDeactivatedMsg);
    }
    return 0;
}

LRESULT WindowBase::OnNativeImeSetContextMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnImeSetContextMsg(nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeImeStartCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnImeStartCompositionMsg(nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeImeCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnImeCompositionMsg(nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeImeEndCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnImeEndCompositionMsg(nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeSetCursorMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnSetCursorMsg(nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowSetCursorMsg);
    }    
    return lResult;
}

LRESULT WindowBase::OnNativeContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnContextMenuMsg(pt, nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
    if (windowFlag.expired()) {
        return lResult;
    }
    if (!m_windowEventMap.empty()) {
        EventArgs msg;
        msg.SetSenderWeakFlag(GetWeakFlag());
        msg.eventType = kWindowKeyDownMsg;
        msg.vkCode = vkCode;
        msg.modifierKey = modifierKey;
        SendWindowEvent(msg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeKeyUpMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnKeyUpMsg(vkCode, modifierKey, nativeMsg, bHandled);
    if (windowFlag.expired()) {
        return lResult;
    }
    if (!m_windowEventMap.empty()) {
        EventArgs msg;
        msg.SetSenderWeakFlag(GetWeakFlag());
        msg.eventType = kWindowKeyUpMsg;
        msg.vkCode = vkCode;
        msg.modifierKey = modifierKey;
        SendWindowEvent(msg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeCharMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnCharMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeHotKeyMsg(int32_t hotkeyId, VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnHotKeyMsg(hotkeyId, vkCode, modifierKey, nativeMsg, bHandled);
}

LRESULT WindowBase::OnNativeMouseWheelMsg(int32_t wheelDelta, const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseWheelMsg(wheelDelta, pt, modifierKey, nativeMsg, bHandled);
    if (windowFlag.expired()) {
        return lResult;
    }
    if (!m_windowEventMap.empty()) {
        EventArgs msg;
        msg.SetSenderWeakFlag(GetWeakFlag());
        msg.eventType = kWindowMouseWheelMsg;
        msg.ptMouse = pt;
        msg.modifierKey = modifierKey;
        msg.eventData = wheelDelta;
        SendWindowEvent(msg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseMoveMsg(const UiPoint& pt, uint32_t modifierKey, bool bFromNC, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseMoveMsg(pt, modifierKey, bFromNC, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowMouseMoveMsg, pt, modifierKey);
    }    
    return lResult;
}

LRESULT WindowBase::OnNativeMouseHoverMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseHoverMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowMouseHoverMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseLeaveMsg(nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowMouseLeaveMsg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseLButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseLButtonDownMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowLButtonDownMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseLButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseLButtonUpMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowLButtonUpMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseLButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseLButtonDbClickMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowLButtonDbClickMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseRButtonDownMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowRButtonDownMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseRButtonUpMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowRButtonUpMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseRButtonDbClickMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowRButtonDbClickMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseMButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseMButtonDownMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowMButtonDownMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseMButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseMButtonUpMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowMButtonUpMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeMouseMButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnMouseMButtonDbClickMsg(pt, modifierKey, nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowMouseEvent(kWindowMButtonDbClickMsg, pt, modifierKey);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeCaptureChangedMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = OnCaptureChangedMsg(nativeMsg, bHandled);
    if (!windowFlag.expired()) {
        SendWindowEvent(kWindowCaptureChangedMsg);
    }
    return lResult;
}

LRESULT WindowBase::OnNativeWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled)
{
    return OnWindowCloseMsg(wParam, nativeMsg, bHandled);
}

void WindowBase::OnNativeWindowPosSnapped(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap)
{
    OnWindowPosSnapped(bLeftSnap, bRightSnap, bTopSnap, bBottomSnap);
}

/** 辅助函数，判断消息是否已经处理
*/
static bool IsDragDropMsgHandled(ControlDropType dropType, void* pDropData)
{
    bool bHandled = false;
    if (dropType == ui::kControlDropTypeWindows) {
        const ui::ControlDropData_Windows* dropData = (const ui::ControlDropData_Windows*)pDropData;
        if (dropData != nullptr) {
            bHandled = dropData->m_bHandled;
        }
    }
    else if (dropType == ui::kControlDropTypeSDL) {
        const ui::ControlDropData_SDL* dropData = (const ui::ControlDropData_SDL*)pDropData;
        if (dropData != nullptr) {
            bHandled = dropData->m_bHandled;
        }
    }
    return bHandled;
}

void WindowBase::OnNativeDropEnterMsg(ControlDropType dropType, void* pDropData)
{
    ASSERT(!IsDragDropMsgHandled(dropType, pDropData));
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDropEnterMsg(dropType, pDropData);
    if (!windowFlag.expired() && !IsDragDropMsgHandled(dropType, pDropData)) {
        m_bSendDragEnterMsg = true;
        SendWindowEvent(kWindowDropEnterMsg, (WPARAM)dropType, (LPARAM)pDropData);
    }
}
void WindowBase::OnNativeDropOverMsg(ControlDropType dropType, void* pDropData)
{
    ASSERT(!IsDragDropMsgHandled(dropType, pDropData));
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDropOverMsg(dropType, pDropData);
    if (!windowFlag.expired() && !IsDragDropMsgHandled(dropType, pDropData)) {
        SendWindowEvent(kWindowDropOverMsg, (WPARAM)dropType, (LPARAM)pDropData);
    }
}

void WindowBase::OnNativeDropMsg(ControlDropType dropType, void* pDropData)
{
    ASSERT(!IsDragDropMsgHandled(dropType, pDropData));
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDropMsg(dropType, pDropData);
    if (!windowFlag.expired() && !IsDragDropMsgHandled(dropType, pDropData)) {
        SendWindowEvent(kWindowDropMsg, (WPARAM)dropType, (LPARAM)pDropData);
    }
    if (!windowFlag.expired()) {
        //如果已经发送了Drop事件，就不需要DropLeave事件了
        m_bSendDragEnterMsg = false;
    }
}

void WindowBase::OnNativeDropLeaveMsg()
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    OnDropLeaveMsg();
    if (!windowFlag.expired()) {
        if (m_bSendDragEnterMsg) {
            //有Enter才发Leave
            m_bSendDragEnterMsg = false;
            SendWindowEvent(kWindowDropLeaveMsg);
        }
    }
}

bool WindowBase::IsWindowFirstShown() const
{
    return m_bWindowFirstShown;
}

bool WindowBase::SendWindowEvent(EventType eventType, WPARAM wParam, LPARAM lParam)
{
    if (m_windowEventMap.empty()) {
        return true;
    }
    EventArgs msg;
    msg.SetSenderWeakFlag(GetWeakFlag());
    msg.eventType = eventType;
    msg.ptMouse = GetLastMousePos();
    msg.wParam = wParam;
    msg.lParam = lParam;
    return SendWindowEvent(msg);
}

bool WindowBase::SendWindowMouseEvent(EventType eventType, const UiPoint& pt, uint32_t modifierKey)
{
    if (m_windowEventMap.empty()) {
        return true;
    }
    EventArgs msg;
    msg.SetSenderWeakFlag(GetWeakFlag());
    msg.eventType = eventType;
    msg.ptMouse = pt;
    msg.modifierKey = modifierKey;
    return SendWindowEvent(msg);
}

bool WindowBase::SendWindowEvent(const EventArgs& msg)
{
    if (!m_windowEventMap.empty()) {
        auto callback = m_windowEventMap.find(msg.eventType);
        if (callback != m_windowEventMap.end()) {
            callback->second(msg);
        }
    }
    return true;
}

bool WindowBase::HasWindowEventCallback(EventType eventType) const
{
    return m_windowEventMap.find(eventType) != m_windowEventMap.end();
}

bool WindowBase::HasWindowEventCallbackByID(EventCallbackID callbackID) const
{
    for (auto iter = m_windowEventMap.begin(); iter != m_windowEventMap.end(); ++iter) {
        if (iter->second.HasEventCallbackByID(callbackID)) {
            return true;
        }
    }
    return false;
}

void WindowBase::DetachWindowEventCallback(EventType eventType)
{
    auto iter = m_windowEventMap.find(eventType);
    if (iter != m_windowEventMap.end()) {
        m_windowEventMap.erase(iter);
    }
}

void WindowBase::DetachWindowEventCallbackByID(EventCallbackID callbackID)
{
    EventUtils::RemoveEventCallbackByID(m_windowEventMap, callbackID);
}

void WindowBase::AttachWindowOnInitMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowOnInitMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowCreateMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowCreateMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowCloseMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowCloseMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowFirstShown(const EventCallback& callback, EventCallbackID callbackID)
{
    ASSERT(!IsWindowFirstShown());
    m_windowEventMap[kWindowFirstShown].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowEnterFullscreenMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowEnterFullscreenMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowExitFullscreenMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowExitFullscreenMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMaximizedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMaximizedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMinimizedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMinimizedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowRestoredMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowRestoredMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowPosChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowPosChangedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowSizeMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowSizeMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMoveMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMoveMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowShowWindowMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowShowWindowMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowPaintMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowPaintMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowSetFocusMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowSetFocusMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowKillFocusMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowKillFocusMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowSetCursorMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowSetCursorMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowKeyDownMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowKeyDownMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowKeyUpMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowKeyUpMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMouseWheelMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMouseWheelMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMouseMoveMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMouseMoveMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMouseHoverMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMouseHoverMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMouseLeaveMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMouseLeaveMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowLButtonDownMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowLButtonDownMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowLButtonUpMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowLButtonUpMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowLButtonDbClickMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowLButtonDbClickMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowRButtonDownMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowRButtonDownMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowRButtonUpMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowRButtonUpMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowRButtonDbClickMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowRButtonDbClickMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMButtonDownMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMButtonDownMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMButtonUpMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMButtonUpMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowMButtonDbClickMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowMButtonDbClickMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowCaptureChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowCaptureChangedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDropEnterMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDropEnterMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDropOverMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDropOverMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDropMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDropMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDropLeaveMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDropLeaveMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDisplayScaleChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDisplayScaleChangedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDisplayResolutionChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDisplayResolutionChangedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowDwmCompositionChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowDwmCompositionChangedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowLanguageChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowLanguageChangedMsg].AddEventCallback(callback, callbackID);
}

void WindowBase::AttachWindowThemeChangedMsg(const EventCallback& callback, EventCallbackID callbackID)
{
    m_windowEventMap[kWindowThemeChangedMsg].AddEventCallback(callback, callbackID);
}

} // namespace ui
