#include "NativeWindow_Windows.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/FileUtil.h"
#include "duilib/Core/GlobalManager.h"

#if defined (DUILIB_BUILD_FOR_WIN) && !defined (DUILIB_BUILD_FOR_SDL)

#include "duilib/Core/WindowDropTarget_Windows.h"
#include "duilib/Core/ControlDropTargetImpl_Windows.h"
#include "duilib/Utils/ApiWrapper_Windows.h"
#include "duilib/Utils/InlineHook_Windows.h"

#include "duilib/Utils/PerformanceUtil.h"

#include <CommCtrl.h>
#include <Olectl.h>
#include <VersionHelpers.h>
#include <set>

namespace ui {

//系统菜单延迟显示的定时器ID
#define UI_SYS_MEMU_TIMER_ID 711

/** 登记了需要放行 Enter 键的模态窗口句柄集合
*   IsDialogMessageDuiLib 据此判断：仅对集合中的窗口放行 VK_RETURN，
*   避免影响其他模态对话框"按回车关闭"的默认行为。
*/
static std::set<HWND> s_enterKeyPassthroughHwnds;

/** 判断是否登记了放行Enter键
*/
static bool HasEnterKeyPassthrough(HWND hWnd)
{
    try {
        if (!s_enterKeyPassthroughHwnds.empty()) {
            if (s_enterKeyPassthroughHwnds.find(hWnd) != s_enterKeyPassthroughHwnds.end()) {
                return true;
            }
        }
    }
    catch (...) {
    }
    return false;
}

void NativeWindow_Windows::SetEnterKeyPassthrough(HWND hWnd, bool bPassthrough)
{
    if (hWnd == nullptr) {
        return;
    }
    if (bPassthrough) {
        s_enterKeyPassthroughHwnds.insert(hWnd);
    }
    else {
        s_enterKeyPassthroughHwnds.erase(hWnd);
    }
}

NativeWindow_Windows::NativeWindow_Windows(INativeWindow* pOwner):
    m_pOwner(pOwner),
    m_hWnd(nullptr),
    m_hParentWnd(nullptr),
    m_hDcPaint(nullptr),
    m_bIsLayeredWindow(false),
    m_bLayeredWindowSetBeforeCreate(false),
    m_nLayeredWindowAlpha(255),
    m_nLayeredWindowOpacity(255),
    m_bUseSystemCaption(false),
    m_bCloseing(false),
    m_closeParam(kWindowCloseNormal),
    m_bFakeModal(false),
    m_bFullscreen(false),
    m_bFullscreenExiting(false),
    m_dwLastStyle(0),
    m_ptLastMousePos(-1, -1),
    m_pfnOldWndProc(nullptr),
    m_bEnableDragDrop(true),
    m_bDoModal(false),
    m_bCloseByEsc(false),
    m_bCloseByEnter(false),
    m_bSnapLayoutMenu(false),
    m_bSnapLayoutMenuFlag(false),
    m_bEnableSysMenu(true),
    m_bNCLButtonDownOnMaxButton(false),
    m_nSysMenuTimerId(0),
    m_hImc(nullptr),
    m_pWindowDropTarget(nullptr),
    m_nWindowDpiScaleFactor(100),
    m_bChildWindow(false),
    m_bContentDirty(false),
    m_pDataObj(nullptr),
    m_systemShadowType(NativeWindowShadowType::kShadowSystemDisabled)
{
    ASSERT(m_pOwner != nullptr);
    m_rcLastWindowPlacement = { sizeof(WINDOWPLACEMENT), };
}

NativeWindow_Windows::~NativeWindow_Windows()
{
    ASSERT(m_pfnOldWndProc == nullptr);
    ASSERT(m_hWnd == nullptr);
    ClearNativeWindow();
}

bool NativeWindow_Windows::CreateWnd(NativeWindow_Windows* pParentWindow,
                                     const WindowCreateParam& createParam,
                                     const WindowCreateAttributes& createAttributes)
{
    ASSERT(m_hWnd == nullptr);
    if (m_hWnd != nullptr) {
        return false;
    }
    ASSERT(!createParam.m_className.empty());
    if (createParam.m_className.empty()) {
        return false;
    }

    //注册窗口类
    HMODULE hModule = GetResModuleHandle();
    //注意：使用不带A/W后缀的Win32接口，字符串按编译模式转换为该接口期望的编码
    //（Unicode编译时接口为W版、字符串为UTF16；非Unicode编译时接口为A版、字符串为本地Ansi编码）
    StringConvert::DWindowText className = StringConvert::ToWindowText(createParam.m_className);
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = createParam.m_dwClassStyle;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.lpfnWndProc = NativeWindow_Windows::__WndProc;
    wc.hInstance = hModule;
    wc.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = className.c_str();
    wc.hIcon = nullptr;
    wc.hIconSm = nullptr;

    ATOM ret = ::RegisterClassEx(&wc);
    bool bRet = (ret != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS);
    ASSERT(bRet);
    if (!bRet) {
        return false;
    }

    //在模块退出时，注销该ATOM
    GlobalManager::Instance().AddAtExitFunction([className, hModule]() {
        ::UnregisterClass(className.c_str(), hModule);
        });

    //保存参数
    m_createParam = createParam;

    //设置默认风格
    if (m_createParam.m_dwStyle == 0) {
        m_createParam.m_dwStyle = kWS_OVERLAPPEDWINDOW;
    }

    //同步XML文件中Window的属性，在创建窗口的时候带着这些属性
    SyncCreateWindowAttributes(createAttributes);

    if (m_createParam.m_bCenterWindow) {
        //窗口居中时，计算窗口的起始位置，避免窗口弹出时出现窗口位置变动的现象
        int32_t xPos = 0;
        int32_t yPos = 0;
        HWND hCenterWindow = nullptr;
        if (pParentWindow != nullptr) {
            hCenterWindow = pParentWindow->GetHWND();
        }
        if (CalculateCenterWindowPos(hCenterWindow, xPos, yPos)) {
            m_createParam.m_nX = xPos;
            m_createParam.m_nY = yPos;
        }
    }

    //父窗口句柄
    m_hParentWnd = pParentWindow != nullptr ? pParentWindow->GetHWND() : nullptr;

    //窗口标题
    StringConvert::DWindowText windowTitle = StringConvert::ToWindowText(m_createParam.m_windowTitle);
    HWND hWnd = ::CreateWindowEx(m_createParam.m_dwExStyle,
                                 className.c_str(),
                                 windowTitle.c_str(),
                                 m_createParam.m_dwStyle | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                 m_createParam.m_nX, m_createParam.m_nY, m_createParam.m_nWidth, m_createParam.m_nHeight,
                                 m_hParentWnd, nullptr, GetResModuleHandle(), this);
    ASSERT(::IsWindow(hWnd));
    ASSERT(hWnd == m_hWnd);
    if (hWnd != m_hWnd) {
        m_hWnd = hWnd;
    }
    ASSERT(m_hWnd != nullptr);
    if (m_hWnd == nullptr) {
        m_hParentWnd = nullptr;
        return false;
    }
    if (IsLayeredWindow() && IsWindowVisible()) {
        //层窗口，需要手动触发绘制，否则窗口创建后可能不绘制
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }
    return (m_hWnd != nullptr);
}

//使得DoModal的界面中，可以输入文字
#ifdef DUILIB_ENABLE_INLINE_HOOK

/** Hook函数的单例对象
*/
class HookIsDialogMessage: public InlineHook
{
public:
    HookIsDialogMessage() = default;
    ~HookIsDialogMessage() = default;
    HookIsDialogMessage(const HookIsDialogMessage&) = delete;
    HookIsDialogMessage& operator = (const HookIsDialogMessage&) = delete;


    static HookIsDialogMessage& Instance()
    {
        static HookIsDialogMessage self;
        return self;
    }
};


/** 目标函数的类型
*/
typedef BOOL(WINAPI* PfnIsDialogMessage)(_In_ HWND hDlg, _In_ LPMSG lpMsg);

/** 替换后的函数
*/
static BOOL WINAPI IsDialogMessageDuiLib(_In_ HWND hDlg, _In_ LPMSG lpMsg)
{
    // 调用原始函数（通过跳板）
    BOOL bRet = FALSE;
    if ((lpMsg != nullptr) && (lpMsg->message == WM_CHAR)) {
        //不将WM_CHAR识别为对话框消息
        return bRet;
    }
    if ((lpMsg != nullptr) && (lpMsg->message == WM_KEYDOWN) && (lpMsg->wParam == VK_TAB)) {
        //不将TAB键识别为对话框消息：模态窗口（DialogBoxIndirectParam）的消息循环
        //会先调用IsDialogMessage，它会吞掉TAB键（用于在原生子控件间切换焦点），
        //导致窗口过程收不到WM_KEYDOWN，自绘控件的TAB焦点切换无法工作。
        //返回false让消息正常派发给窗口过程，由duilib完成自绘控件间的焦点切换
        //（见 Window::OnKeyDownMsg -> Window::SetNextTabControl）。
        return bRet;
    }
    if ((lpMsg != nullptr) && (lpMsg->message == WM_KEYDOWN) && (lpMsg->wParam == VK_RETURN)) {
        //不将Enter键识别为对话框消息：IsDialogMessage会把Enter转换为WM_COMMAND IDOK，
        //导致窗口过程收不到WM_KEYDOWN，焦点按钮无法响应回车。
        //但该放行只针对需要焦点按钮响应回车的窗口（如MessageBoxWnd），避免影响其他模态对话框的Enter关闭行为。
        if (HasEnterKeyPassthrough(hDlg)) {
            return bRet;
        }
    }
    auto original = HookIsDialogMessage::Instance().GetTrampoline<PfnIsDialogMessage>();
    if (original) {
#if defined (_MSC_VER)
        __try {
            bRet = original(hDlg, lpMsg);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            bRet = false;
        }
#else
        bRet = original(hDlg, lpMsg);
#endif
    }
    return bRet;
}

#endif //DUILIB_ENABLE_INLINE_HOOK

int32_t NativeWindow_Windows::DoModal(NativeWindow_Windows* pParentWindow,
                                      const WindowCreateParam& createParam,
                                      const WindowCreateAttributes& createAttributes,
                                      bool bCloseByEsc, bool bCloseByEnter)
{
    ASSERT(m_hWnd == nullptr);
    if (m_hWnd != nullptr) {
        return -1;
    }

    //保存参数
    m_createParam = createParam;
    m_bCloseByEsc = bCloseByEsc;
    m_bCloseByEnter = bCloseByEnter;

    //设置默认风格
    if (m_createParam.m_dwStyle == 0) {
        m_createParam.m_dwStyle = kWS_POPUPWINDOW;
    }

    //同步XML文件中Window的属性，在创建窗口的时候带着这些属性
    SyncCreateWindowAttributes(createAttributes);

    if (m_createParam.m_bCenterWindow) {
        //窗口居中时，计算窗口的起始位置，避免窗口弹出时出现窗口位置变动的现象
        int32_t xPos = 0;
        int32_t yPos = 0;
        HWND hCenterWindow = nullptr;
        if (pParentWindow != nullptr) {
            hCenterWindow = pParentWindow->GetHWND();
        }
        if (CalculateCenterWindowPos(hCenterWindow, xPos, yPos)) {
            m_createParam.m_nX = xPos;
            m_createParam.m_nY = yPos;
        }
    }

    //窗口的位置和大小
    short x = 0;
    short y = 0;
    short cx = 0;
    short cy = 0;

    if (m_createParam.m_nX != kCW_USEDEFAULT) {
        x = (short)m_createParam.m_nX;
    }
    if (m_createParam.m_nY != kCW_USEDEFAULT) {
        y = (short)m_createParam.m_nY;
    }

    // 创建对话框资源结构体（对话框初始状态为可见状态）
    DLGTEMPLATE dlgTemplate = {
        WS_VISIBLE | m_createParam.m_dwStyle | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        m_createParam.m_dwExStyle,
        0,
        x, y, cx, cy
    };

    // 将对话框按钮添加到资源中
    constexpr const size_t nDataSize = sizeof(DLGTEMPLATE) + 32;
    HGLOBAL hResource = ::GlobalAlloc(GMEM_MOVEABLE, nDataSize);
    if (hResource == nullptr) {
        return -1;
    }
    LPDLGTEMPLATE lpDialogTemplate = (LPDLGTEMPLATE)::GlobalLock(hResource);
    if (lpDialogTemplate == nullptr) {
        ::GlobalFree(hResource);
        return -1;
    }
    ::memset(lpDialogTemplate, 0, nDataSize);
    *lpDialogTemplate = dlgTemplate;

    // 显示对话框
    HWND hParentWnd = nullptr;
    if (pParentWindow != nullptr) {
        hParentWnd = pParentWindow->GetHWND();
    }
    else {
        hParentWnd = ::GetActiveWindow();
    }
    //标记为模式对话框状态
    m_bDoModal = true;

#ifdef DUILIB_ENABLE_INLINE_HOOK
    //处理IsDialogMessage，支持RichEdit控件输入文字
    {
        FARPROC targetFunc = nullptr;
        HMODULE hModule = ::GetModuleHandle(_T("User32.dll"));
        if (hModule != nullptr) {
#if defined(UNICODE) || defined(_UNICODE)
            targetFunc = ::GetProcAddress(hModule, "IsDialogMessageW");
#else
            targetFunc = ::GetProcAddress(hModule, "IsDialogMessageA");
#endif
        }
        if (targetFunc != nullptr) {
            HookIsDialogMessage::Instance().Install((void*)targetFunc, (void*)IsDialogMessageDuiLib);
        }
        HookIsDialogMessage::Instance().Install((void*)::IsDialogMessage, (void*)IsDialogMessageDuiLib);
    }
#endif //DUILIB_ENABLE_INLINE_HOOK

    //显示模态对话框
    INT_PTR nRet = ::DialogBoxIndirectParam(GetResModuleHandle(), (LPDLGTEMPLATE)lpDialogTemplate, hParentWnd, NativeWindow_Windows::__DialogProc, (LPARAM)this);
    // 清理资源
    ::GlobalUnlock(hResource);
    ::GlobalFree(hResource);
    if (nRet != -1) {
        nRet = m_closeParam;
    }

#ifdef DUILIB_ENABLE_INLINE_HOOK
    HookIsDialogMessage::Instance().Uninstall();
#endif

    return (int32_t)nRet;
}

bool NativeWindow_Windows::CreateChildWnd(NativeWindow_Windows* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight)
{
    ASSERT(m_hWnd == nullptr);
    if (m_hWnd != nullptr) {
        return false;
    }
    ASSERT(pParentWindow != nullptr);
    if (pParentWindow == nullptr) {
        return false;
    }

    //注册窗口类
    HMODULE hModule = GetResModuleHandle();
    //注意：使用不带A/W后缀的Win32接口，字符串按编译模式转换为该接口期望的编码
    //（Unicode编译时接口为W版、字符串为UTF16；非Unicode编译时接口为A版、字符串为本地Ansi编码）
    StringConvert::DWindowText className = StringConvert::ToWindowText(pParentWindow->m_createParam.m_className);
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = pParentWindow->m_createParam.m_dwClassStyle;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.lpfnWndProc = NativeWindow_Windows::__WndProc;
    wc.hInstance = hModule;
    wc.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = className.c_str();
    wc.hIcon = nullptr;
    wc.hIconSm = nullptr;

    ATOM ret = ::RegisterClassEx(&wc);
    bool bRet = (ret != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS);
    ASSERT(bRet);
    if (!bRet) {
        return false;
    }

    //在模块退出时，注销该ATOM
    GlobalManager::Instance().AddAtExitFunction([className, hModule]() {
        ::UnregisterClass(className.c_str(), hModule);
        });

    //保存参数
    m_createParam.m_className = pParentWindow->m_createParam.m_className;
    m_createParam.m_dwClassStyle = pParentWindow->m_createParam.m_dwClassStyle;

    m_createParam.m_nX = nX;
    m_createParam.m_nY = nY;
    m_createParam.m_nWidth = nWidth;
    m_createParam.m_nHeight = nHeight;
    m_createParam.m_dwExStyle = 0;
    m_createParam.m_dwStyle = WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    if (pParentWindow->IsLayeredWindow()) {
        //父窗口是分层窗口时，子窗口也需要带有分层窗口属性，否则绘制流程有问题
        if (::IsWindows8OrGreater()) {
            // Windows 8： 顶级窗口和子窗口支持 WS_EX_LAYERED 样式。
            // 以前的 Windows 版本仅支持顶级窗口 WS_EX_LAYERED。
            m_createParam.m_dwExStyle = WS_EX_LAYERED;
        }
    }
    if (m_bLayeredWindowSetBeforeCreate) {
        //创建窗口前用户显式设置过分层窗口属性时，优先于父窗口的默认推导
        if (m_bIsLayeredWindow && ::IsWindows8OrGreater()) {
            m_createParam.m_dwExStyle |= WS_EX_LAYERED;
        }
        else {
            //Windows 7及更早版本的子窗口不支持分层窗口，这里保持非分层窗口
            m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
        }
    }

    //父窗口句柄
    m_hParentWnd = pParentWindow->GetHWND();
    m_bChildWindow = true;

    //窗口标题
    StringConvert::DWindowText windowTitle = StringConvert::ToWindowText(m_createParam.m_windowTitle);
    HWND hWnd = ::CreateWindowEx(m_createParam.m_dwExStyle,
                                 className.c_str(),
                                 windowTitle.c_str(),
                                 m_createParam.m_dwStyle,
                                 m_createParam.m_nX, m_createParam.m_nY, m_createParam.m_nWidth, m_createParam.m_nHeight,
                                 m_hParentWnd, nullptr, GetResModuleHandle(), this);
    ASSERT(::IsWindow(hWnd));
    ASSERT(hWnd == m_hWnd);
    if (hWnd != m_hWnd) {
        m_hWnd = hWnd;
    }
    ASSERT(m_hWnd != nullptr);
    if (m_hWnd == nullptr) {
        m_hParentWnd = nullptr;
        return false;
    }    
    if (IsLayeredWindow() && IsWindowVisible()) {
        //层窗口，需要手动触发绘制，否则窗口创建后可能不绘制
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }    
    return true;
}

bool NativeWindow_Windows::IsChildWindow() const
{
    return m_bChildWindow;
}

bool NativeWindow_Windows::SetParentWindow(NativeWindow_Windows* pParentWindow)
{
    ASSERT((pParentWindow != nullptr) && pParentWindow->IsWindow());
    if ((pParentWindow == nullptr) || !pParentWindow->IsWindow()) {
        return false;
    }
    if (!IsWindow()) {
        return false;
    }
    ::SetParent(GetHWND(), pParentWindow->GetHWND());
    return true;
}

void NativeWindow_Windows::SyncCreateWindowAttributes(const WindowCreateAttributes& createAttributes)
{
    m_bUseSystemCaption = false;
    if (createAttributes.m_bUseSystemCaptionDefined && createAttributes.m_bUseSystemCaption) {
        //使用系统标题栏
        if (m_createParam.m_dwStyle & WS_POPUP) {
            //弹出式窗口
            m_createParam.m_dwStyle |= (WS_CAPTION | WS_SYSMENU);
        }
        else {
            m_createParam.m_dwStyle |= (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
        }
        m_bUseSystemCaption = true;
    }

    //初始化层窗口属性：
    //优先级从高到低：创建前用户显式设置 > 窗口XML配置 > 不透明度 > 默认值
    //注意：m_createParam.m_dwExStyle 中的 WS_EX_LAYERED 不参与决策，外部传入的值会被忽略
    m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
    bool bLayeredWindow = false;
    if (m_bLayeredWindowSetBeforeCreate) {
        //创建窗口前，用户显式调用过SetLayeredWindow，以其值为准
        bLayeredWindow = m_bIsLayeredWindow;
    }
    else if (createAttributes.m_bIsLayeredWindowDefined) {
        bLayeredWindow = createAttributes.m_bIsLayeredWindow;
    }
    else if (createAttributes.m_bLayeredWindowOpacityDefined && (createAttributes.m_nLayeredWindowOpacity != 255)) {
        //XML未显式设置layered_window，但设置了不透明度时，需要层窗口
        bLayeredWindow = true;
    }
    else if (createAttributes.m_bLayeredWindowAlphaDefined && (createAttributes.m_nLayeredWindowAlpha != 255)) {
        //XML未显式设置layered_window，但设置了透明度时，需要层窗口
        bLayeredWindow = true;
    }

    //使用系统标题栏时，关闭层窗口（创建前API显式设置除外）
    if (!m_bLayeredWindowSetBeforeCreate &&
        createAttributes.m_bUseSystemCaptionDefined && createAttributes.m_bUseSystemCaption) {
        bLayeredWindow = false;
    }

    m_bIsLayeredWindow = bLayeredWindow;
    //"创建前设置"标志在窗口创建成功后由InitNativeWindow清除，创建失败时保留请求值
    if (bLayeredWindow) {
        m_createParam.m_dwExStyle |= WS_EX_LAYERED;
    }
    else {
        m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
    }

    if (createAttributes.m_bInitSizeDefined) {
        if (createAttributes.m_szInitSize.cx > 0) {
            m_createParam.m_nWidth = createAttributes.m_szInitSize.cx;
        }
        if (createAttributes.m_szInitSize.cy > 0) {
            m_createParam.m_nHeight = createAttributes.m_szInitSize.cy;
        }
    }
}

LRESULT NativeWindow_Windows::OnCreateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    bHandled = false;
    //初始化
    InitNativeWindow();

    if (m_pOwner != nullptr) {
        std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();
        m_pOwner->OnNativeCreateWndMsg(false, NativeMsg(uMsg, wParam, lParam), bHandled);
        if (windowFlag.expired()) {
            return 0;
        }
    }

    //更新最大化/最小化按钮的风格
    UpdateMinMaxBoxStyle();

    if (m_createParam.m_bCenterWindow) {
        //在创建完成后设置窗口居中(弹出式窗口设置的初始位置不生效，需要窗口后设置，不影响效果)
        CenterWindow();
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnInitDialogMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    //初始化
    InitNativeWindow();

    if (m_pOwner != nullptr) {
        std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();
        m_pOwner->OnNativeCreateWndMsg(true, NativeMsg(uMsg, wParam, lParam), bHandled);
        if (windowFlag.expired()) {
            return 0;
        }
    }

    //更新最大化/最小化按钮的风格
    UpdateMinMaxBoxStyle();

    if (m_createParam.m_bCenterWindow) {
        //在创建完成后设置窗口居中(弹出式窗口设置的初始位置不生效，需要窗口后设置，不影响效果)
        CenterWindow();
    }

    //标记为已经处理，不再调用窗口默认处理函数
    bHandled = true;
    return TRUE;
}

void NativeWindow_Windows::InitNativeWindow()
{
    HWND hWnd = m_hWnd;
    if (!::IsWindow(hWnd)) {
        return;
    }

    //检查并更新层窗口属性：
    //窗口创建后，以窗口实际样式为准，保证内部状态与系统状态一致
    bool bChanged = false;
    SetLayeredWindowStyle(m_bIsLayeredWindow, bChanged);
    m_bIsLayeredWindow = (::GetWindowLong(m_hWnd, GWL_EXSTYLE) & WS_EX_LAYERED) != 0;
    m_bLayeredWindowSetBeforeCreate = false;

    //初始化窗口相关DC
    ASSERT(m_hDcPaint == nullptr);
    m_hDcPaint = ::GetDC(hWnd);

    //注册接受Touch消息
    RegisterTouchWindowWrapper(hWnd, 0);

    if (!m_createParam.m_windowTitle.empty()) {
        StringConvert::DWindowText windowTitle = StringConvert::ToWindowText(m_createParam.m_windowTitle);
        ::SetWindowText(hWnd, windowTitle.c_str());
    }

    //关联拖放操作
    SetEnableDragDrop(IsEnableDragDrop());

    //记录窗口的DPI缩放比
    uint32_t uDPI = GetDpiForWnd(hWnd);
    if (uDPI != 0) {
        m_nWindowDpiScaleFactor = (uint32_t)::MulDiv((int32_t)uDPI, 100, 96);
    }
    else {
        m_nWindowDpiScaleFactor = 0;
    }
}

void NativeWindow_Windows::ClearNativeWindow()
{
    //窗口销毁后，绘制状态失效
    m_bContentDirty = false;
    //注销平板消息
    HWND hWnd = GetHWND();
    if (hWnd != nullptr) {
        UnregisterTouchWindowWrapper(hWnd);
    }
    //注销快捷键
    std::vector<int32_t> hotKeyIds = m_hotKeyIds;
    for (int32_t id : hotKeyIds) {
        UnregisterHotKey(id);
    }
    if (m_hDcPaint != nullptr) {
        ::ReleaseDC(m_hWnd, m_hDcPaint);
        m_hDcPaint = nullptr;
    }
    if (m_hImc != nullptr) {
        ::ImmAssociateContext(m_hWnd, m_hImc);
        m_hImc = nullptr;
    }
    if (m_pWindowDropTarget != nullptr) {
        m_pWindowDropTarget->UnregisterDragDrop();
        m_pWindowDropTarget->Release();
        m_pWindowDropTarget = nullptr;
    }
    m_hWnd = nullptr;

    //窗口已销毁：重置层窗口状态，避免后续查询到过期的状态
    m_bIsLayeredWindow = false;
    m_bLayeredWindowSetBeforeCreate = false;
}

HWND NativeWindow_Windows::GetHWND() const
{
    return m_hWnd;
}

void* NativeWindow_Windows::GetWindowHandle() const
{
    return m_hWnd;
}

bool NativeWindow_Windows::IsWindow() const
{
    return (m_hWnd != nullptr) && ::IsWindow(m_hWnd);
}

HMODULE NativeWindow_Windows::GetResModuleHandle() const
{
    HMODULE hResModule = (HMODULE)GlobalManager::Instance().GetPlatformData();
    if (hResModule == nullptr) {
        hResModule = ::GetModuleHandle(nullptr);
    }
    return hResModule;
}

HDC NativeWindow_Windows::GetPaintDC() const
{
    return m_hDcPaint;
}

void NativeWindow_Windows::CloseWnd(int32_t nRet)
{
    StopSysMenuTimer();
    m_bCloseing = true;
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
        return;
    }
    ::PostMessage(m_hWnd, WM_CLOSE, (WPARAM)nRet, 0L);
}

void NativeWindow_Windows::Close()
{
    StopSysMenuTimer();
    m_bCloseing = true;
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
        return;
    }
    ::SendMessage(m_hWnd, WM_CLOSE, 0L, 0L);
}

bool NativeWindow_Windows::IsClosingWnd() const
{
    return m_bCloseing;
}

int32_t NativeWindow_Windows::GetCloseParam() const
{
    return m_closeParam;
}

bool NativeWindow_Windows::SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw)
{
    if (bIsLayeredWindow && IsChildWindow() && !::IsWindows8OrGreater()) {
        //Windows 7及更早版本，仅顶级窗口支持WS_EX_LAYERED样式，子窗口设置该样式无效。
        //此时如果仍然更新内部状态，系统窗口样式与内部状态会不一致，导致IsLayeredWindow()的断言失败，
        //并且绘制流程会按分层窗口处理（无法绘制到窗口上），因此这里直接拒绝该请求。
        return false;
    }

    if (!IsWindow()) {
        //窗口尚未创建：记录请求值并同步到窗口创建参数，创建窗口时优先于XML配置使用
        m_bLayeredWindowSetBeforeCreate = true;
        m_bIsLayeredWindow = bIsLayeredWindow;
        if (bIsLayeredWindow) {
            m_createParam.m_dwExStyle |= WS_EX_LAYERED;
        }
        else {
            m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
        }
        return true;
    }

    bool bChanged = false;
    if (!SetLayeredWindowStyle(bIsLayeredWindow, bChanged)) {
        //样式设置失败：不更新内部状态，保持与系统窗口样式一致
        return false;
    }
    m_bIsLayeredWindow = bIsLayeredWindow;
    if (bIsLayeredWindow && bChanged && (m_nLayeredWindowOpacity != 255)) {
        //重新启用分层窗口时，系统已丢弃之前设置的分层窗口属性（不透明度），需要恢复
        ::SetLayeredWindowAttributes(m_hWnd, 0, m_nLayeredWindowOpacity, LWA_ALPHA);
    }
    if (bRedraw && bChanged) {
        // 强制窗口重绘
        m_bContentDirty = true;        
        ::SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
        ::RedrawWindow(m_hWnd, NULL, NULL, RDW_FRAME | RDW_INTERNALPAINT | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
    return true;
}

bool NativeWindow_Windows::SetLayeredWindowStyle(bool bIsLayeredWindow, bool& bChanged)
{
    bChanged = false;
    if (::IsWindow(m_hWnd)) {
        LONG dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
        LONG dwOldExStyle = dwExStyle;
        if (bIsLayeredWindow) {
            dwExStyle |= WS_EX_LAYERED;
        }
        else {
            dwExStyle &= ~WS_EX_LAYERED;
        }
        if (dwOldExStyle != dwExStyle) {
            bChanged = true;
            ::SetWindowLong(m_hWnd, GWL_EXSTYLE, dwExStyle);
            dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
        }
        if (bIsLayeredWindow) {
            return (dwExStyle & WS_EX_LAYERED) ? true : false;
        }
        else {
            return (dwExStyle & WS_EX_LAYERED) ? false : true;
        }
    }
    return false;
}

bool NativeWindow_Windows::IsLayeredWindow() const
{
#if _DEBUG
    if (::IsWindow(m_hWnd)) {
        LONG dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
        bool bIsLayeredWindow = (dwExStyle & WS_EX_LAYERED) ? true : false;
        ASSERT(bIsLayeredWindow == m_bIsLayeredWindow);
    }
#endif // _DEBUG
    return m_bIsLayeredWindow;
}

void NativeWindow_Windows::UpdateMinMaxBoxStyle() const
{
    //更新最大化/最小化按钮的风格
    bool bMinimizeBox = false;
    bool bMaximizeBox = false;
    if (!IsUseSystemCaption() && (m_pOwner != nullptr) && m_pOwner->OnNativeHasMinMaxBox(bMinimizeBox, bMaximizeBox)) {
        UINT oldStyleValue = (UINT)::GetWindowLong(GetHWND(), GWL_STYLE);
        UINT newStyleValue = oldStyleValue;
        if (bMinimizeBox) {
            newStyleValue |= WS_MINIMIZEBOX;
        }
        else {
            newStyleValue &= ~WS_MINIMIZEBOX;
        }
        if (bMaximizeBox) {
            newStyleValue |= WS_MAXIMIZEBOX;
        }
        else {
            newStyleValue &= ~WS_MAXIMIZEBOX;
        }
        if (newStyleValue != oldStyleValue) {
            ::SetWindowLong(GetHWND(), GWL_STYLE, newStyleValue);
        }
    }
}

bool NativeWindow_Windows::SetLayeredWindowAlpha(int32_t nAlpha)
{
    ASSERT(nAlpha >= 0 && nAlpha <= 255);
    if ((nAlpha < 0) || (nAlpha > 255)) {
        return false;
    }
    m_nLayeredWindowAlpha = static_cast<uint8_t>(nAlpha);
    return true;
}

uint8_t NativeWindow_Windows::GetLayeredWindowAlpha() const
{
    return m_nLayeredWindowAlpha;
}

bool NativeWindow_Windows::SetLayeredWindowOpacity(int32_t nAlpha)
{
    ASSERT(nAlpha >= 0 && nAlpha <= 255);
    if ((nAlpha < 0) || (nAlpha > 255)) {
        return false;
    }
    const uint8_t nOpacity = static_cast<uint8_t>(nAlpha);
    bool bRet = false;
    if (nOpacity == 255) {
        //255表示不透明：该值在非分层窗口下也有意义，直接更新缓存
        m_nLayeredWindowOpacity = nOpacity;
        COLORREF crKey = 0;
        BYTE bAlpha = 0;
        DWORD dwFlags = LWA_ALPHA | LWA_COLORKEY;
        bool bAttributes = ::GetLayeredWindowAttributes(m_hWnd, &crKey, &bAlpha, &dwFlags) != FALSE;
        if (bAttributes) {
            bRet = ::SetLayeredWindowAttributes(m_hWnd, 0, nOpacity, LWA_ALPHA) != FALSE;
            ASSERT_UNUSED_VARIABLE(bRet);
        }
    }
    else {
        //设置不透明度要求窗口已经是分层窗口（设置分层窗口的工作由调用方负责）
        ASSERT(IsLayeredWindow());
        bRet = ::SetLayeredWindowAttributes(m_hWnd, 0, nOpacity, LWA_ALPHA) != FALSE;
        ASSERT_UNUSED_VARIABLE(bRet);
        if (bRet) {
            //只有设置成功时才更新缓存，避免查询到未实际生效的值
            m_nLayeredWindowOpacity = nOpacity;
        }
    }
    return bRet;
}

uint8_t NativeWindow_Windows::GetLayeredWindowOpacity() const
{
    return m_nLayeredWindowOpacity;
}

void NativeWindow_Windows::SetUseSystemCaption(bool bUseSystemCaption, bool bTrigerChangedCallback)
{
    ASSERT(!IsChildWindow());
    if (IsChildWindow() || (m_pOwner == nullptr)) {
        return;
    }
    //记录设置前的状态：属性值未变化时，跳过重绘等非必要动作（风格设置与回调仍需执行）
    const bool bOldUseSystemCaption = IsUseSystemCaption();
    m_bUseSystemCaption = bUseSystemCaption;
    const bool bCaptionChanged = (IsUseSystemCaption() != bOldUseSystemCaption);

    //使用系统默认标题栏, 需要增加标题栏风格
    if (IsWindow()) {
        UINT oldStyleValue = (UINT)::GetWindowLong(GetHWND(), GWL_STYLE);
        if (IsUseSystemCaption()) {
            //开启系统标题栏
            UINT newStyleValue = oldStyleValue;
            if (oldStyleValue & WS_POPUP) {
                //弹出式窗口
                newStyleValue |= (WS_CAPTION | WS_SYSMENU);
            }
            else {
                newStyleValue |= (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
            }
            if (newStyleValue != oldStyleValue) {
                ::SetWindowLong(GetHWND(), GWL_STYLE, newStyleValue);
            }
        }
        else {
            //关闭系统标题栏
            UpdateMinMaxBoxStyle();
        }
        
    }
    //记录分层窗口状态：仅用于判断是否需要重绘
    const bool bOldLayeredWindow = IsLayeredWindow();
    if (IsUseSystemCaption() && bOldLayeredWindow) {
        //使用系统标题栏与分层窗口互斥：这里必须关闭层窗口属性，
        //不能受"外部设置过分层窗口属性"标志的限制，否则互斥规则会失效
        SetLayeredWindow(false, false);
    }

    //需要先给客户端回调，修改自绘标题栏的状态    
    if (bTrigerChangedCallback) {
        std::weak_ptr<WeakFlag> ownerFlag = m_pOwner->GetWeakFlag();
        m_pOwner->OnNativeUseSystemCaptionBarChanged();
        if (ownerFlag.expired()) {
            return;
        }
    }

    //强制窗口重绘（标题栏状态或者分层窗口状态变化时需要）
    if ((bCaptionChanged || (bOldLayeredWindow != IsLayeredWindow())) && ::IsWindow(m_hWnd)) {
        m_bContentDirty = true;
        ::SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);

        //重新激活窗口的非客户区绘制
        if (IsWindowForeground()) {
            KeepParentActive();
        }
        //标题栏状态切换会改变客户区大小，且回调中可能修改控件可见性（如隐藏自绘标题栏）；
        //这里需要再次强制重绘：确保后续一次绘制使用新的客户区大小重新布局，避免界面停留在旧布局状态
        m_bContentDirty = true;
        ::RedrawWindow(m_hWnd, NULL, NULL, RDW_FRAME | RDW_INTERNALPAINT | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
}

bool NativeWindow_Windows::IsUseSystemCaption() const
{
    return m_bUseSystemCaption;
}

bool NativeWindow_Windows::ShowWindow(ShowWindowCommands nCmdShow)
{
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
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
    bool bRet = false;
    int nWindowCmdShow = SW_SHOWNORMAL;
    switch(nCmdShow)
    {
    case kSW_HIDE:
        nWindowCmdShow = SW_HIDE;
        break;
    case kSW_SHOW_NORMAL:
        nWindowCmdShow = SW_SHOWNORMAL;
        break;
    case kSW_SHOW_MINIMIZED:
        nWindowCmdShow = SW_SHOWMINIMIZED;
        break;
    case kSW_SHOW_MAXIMIZED:
        //Windows 下 SW_MAXIMIZE 不依赖 WS_MAXIMIZEBOX，且最大化后的窗口状态与实际状态一致，
        //不存在 SDL/X11 下"请求被窗口管理器忽略"的问题，因此不做能力拦截(与 SDL 后端不同)
        nWindowCmdShow = SW_SHOWMAXIMIZED;
        break;
    case kSW_SHOW_NOACTIVATE:
        nWindowCmdShow = SW_SHOWNOACTIVATE;
        break;
    case kSW_SHOW:
        nWindowCmdShow = SW_SHOW;
        break;
    case kSW_MINIMIZE:
        nWindowCmdShow = SW_MINIMIZE;
        break;
    case kSW_SHOW_MIN_NOACTIVE:
        nWindowCmdShow = SW_SHOWMINNOACTIVE;
        break;
    case kSW_SHOW_NA:
        nWindowCmdShow = SW_SHOWNA;
        break;
    case kSW_RESTORE:
        nWindowCmdShow = SW_RESTORE;
        break;
    default:
        ASSERT(false);
        break;
    }
    bRet = ::ShowWindow(m_hWnd, nWindowCmdShow) != FALSE;
    if (IsLayeredWindow() && IsWindowVisible()) {
        //层窗口，需要手动触发绘制，否则窗口创建后可能不绘制
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }
    return bRet;
}

void NativeWindow_Windows::ShowModalFake(NativeWindow_Windows* pParentWindow)
{
    ASSERT(::IsWindow(m_hWnd));
    ASSERT(!IsChildWindow());
    if (IsChildWindow()) {
        return;
    }
    ASSERT((pParentWindow != nullptr) && (pParentWindow->GetHWND() != nullptr));
    if (pParentWindow != nullptr) {
        auto hOwnerWnd = GetWindowOwner();
        ASSERT(::IsWindow(hOwnerWnd));
        ASSERT_UNUSED_VARIABLE(hOwnerWnd == pParentWindow->GetHWND());
        if (pParentWindow != nullptr) {
            pParentWindow->EnableWindow(false);
        }
    }
    ShowWindow(kSW_SHOW_NORMAL);
    m_bFakeModal = true;
}

void NativeWindow_Windows::OnCloseModalFake(NativeWindow_Windows* pParentWindow)
{
    if (IsFakeModal()) {
        if (pParentWindow != nullptr) {
            pParentWindow->EnableWindow(true);
            pParentWindow->SetWindowFocus();
        }
        m_bFakeModal = false;
    }
    if (IsWindowFocused()) {
        SetOwnerWindowFocus();
    }
}

bool NativeWindow_Windows::IsFakeModal() const
{
    return m_bFakeModal;
}

bool NativeWindow_Windows::IsDoModal() const
{
    return m_bDoModal;
}

void NativeWindow_Windows::CenterWindow()
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return;
    }
    ASSERT((::GetWindowLong(m_hWnd, GWL_STYLE) & WS_CHILD) == 0);
    HWND hCenterWindow = ::GetParent(m_hWnd);
    if (hCenterWindow == nullptr) {
        if ((m_hParentWnd != nullptr) && ::IsWindow(m_hParentWnd)) {
            hCenterWindow = m_hParentWnd;
        }
    }
    int32_t xPos = 0;
    int32_t yPos = 0;
    if (CalculateCenterWindowPos(hCenterWindow, xPos, yPos)) {
        ::SetWindowPos(m_hWnd, nullptr, xPos, yPos, -1, -1, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

bool NativeWindow_Windows::CalculateCenterWindowPos(HWND hCenterWindow, int32_t& xPos, int32_t& yPos) const
{
    if (!::IsWindow(hCenterWindow)) {
        hCenterWindow = nullptr;
    }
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
    GetMonitorRect(hCenterWindow != nullptr ? hCenterWindow : GetHWND(), rcMonitor, rcArea);
    if (hCenterWindow == nullptr) {
        rcCenter = rcArea;
    }
    else if (::IsIconic(hCenterWindow)) {
        rcCenter = rcArea;
    }
    else {
        GetWindowRect(hCenterWindow, rcCenter);
    }

    //屏幕编译留出空隙，避免出现贴边操作
    UINT dpi = 96;
    GetDpiForWindowWrapper(hCenterWindow != nullptr ? hCenterWindow : GetHWND(), dpi);
    const int32_t snapThreshold = MulDiv(3, dpi, 96);

    // Find dialog's upper left based on rcCenter
    int32_t xLeft = rcCenter.CenterX() - nWindowWidth / 2;
    int32_t yTop = rcCenter.CenterY() - nWindowHeight / 2;

    // The dialog is outside the screen, move it inside
    if (xLeft < rcArea.left) {
        xLeft = rcArea.left + snapThreshold;
    }
    else if (xLeft + nWindowWidth > rcArea.right) {
        xLeft = rcArea.right - nWindowWidth - snapThreshold;
    }
    if (yTop < rcArea.top) {
        yTop = rcArea.top + snapThreshold;
    }
    else if (yTop + nWindowHeight > rcArea.bottom) {
        yTop = rcArea.bottom - nWindowHeight - snapThreshold;
    }
    xPos = xLeft;
    yPos = yTop;
    return true;
}

void NativeWindow_Windows::SetWindowAlwaysOnTop(bool bOnTop)
{
    ASSERT(IsWindow() && !IsChildWindow());
    if (!IsWindow() || IsChildWindow()) {
        return;
    }
    if (bOnTop) {
        ::SetWindowPos(m_hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    else {
        ::SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

bool NativeWindow_Windows::IsWindowAlwaysOnTop() const
{
    ASSERT(IsWindow());
    if (!IsWindow()) {
        return false;
    }
    LONG dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
    return (dwExStyle & WS_EX_TOPMOST) ? true : false;
}

bool NativeWindow_Windows::SetWindowForeground()
{
    ASSERT(::IsWindow(m_hWnd));
    //使用局部句柄：SetForegroundWindow会同步派发激活消息，回调中窗口可能被销毁，
    //之后不能再访问成员变量m_hWnd
    const HWND hWnd = m_hWnd;
    if (::GetForegroundWindow() != hWnd) {
        ::SetForegroundWindow(hWnd);
    }
    return ::GetForegroundWindow() == hWnd;
}

bool NativeWindow_Windows::IsWindowForeground() const
{
    return ::IsWindow(m_hWnd) && (m_hWnd == ::GetForegroundWindow());
}

bool NativeWindow_Windows::SetWindowFocus()
{
    ASSERT(::IsWindow(m_hWnd));
    //使用局部句柄：SetFocus会同步派发焦点消息，回调中窗口可能被销毁，
    //之后不能再访问成员变量m_hWnd
    const HWND hWnd = m_hWnd;
    if (::GetFocus() != hWnd) {
        ::SetFocus(hWnd);
    }
    return ::GetFocus() == hWnd;
}

bool NativeWindow_Windows::KillWindowFocus()
{
    ASSERT(::IsWindow(m_hWnd));
    //使用局部句柄：SetFocus会同步派发焦点消息，回调中窗口可能被销毁，
    //之后不能再访问成员变量m_hWnd
    const HWND hWnd = m_hWnd;
    if (::GetFocus() == hWnd) {
        ::SetFocus(nullptr);
    }
    return ::GetFocus() != hWnd;
}

bool NativeWindow_Windows::IsWindowFocused() const
{
    return ::IsWindow(m_hWnd) && (m_hWnd == ::GetFocus());
}

bool NativeWindow_Windows::IsWindowActive() const
{
    //GetActiveWindow()只查询当前线程的活动窗口，符合单UI线程的场景
    return ::IsWindow(m_hWnd) && (::GetActiveWindow() == m_hWnd);
}

bool NativeWindow_Windows::SetOwnerWindowFocus()
{
    HWND hwndParent = GetWindowOwner();
    if (hwndParent != nullptr) {
        ::SetFocus(hwndParent);
        return ::GetFocus() == hwndParent;
    }
    return false;
}

void NativeWindow_Windows::CheckSetWindowFocus()
{
    if (::GetFocus() != m_hWnd) {
        ::SetFocus(m_hWnd);
    }
}

bool NativeWindow_Windows::IsWindowNoActivate() const
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    return (::GetWindowLong(m_hWnd, GWL_EXSTYLE) & WS_EX_NOACTIVATE) != 0;
}

LRESULT NativeWindow_Windows::PostMsg(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    ASSERT(::IsWindow(m_hWnd));
    return ::PostMessage(m_hWnd, uMsg, wParam, lParam);
}

void NativeWindow_Windows::PostQuitMsg(int32_t nExitCode)
{
    ::PostQuitMessage(nExitCode);
}

bool NativeWindow_Windows::EnterFullscreen()
{
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    if (IsWindowMinimized() || IsChildWindow()) {
        //最小化或者子窗口，不允许激活全屏
        return false;
    }
    if (m_bFullscreen) {
        return true;
    }
    m_bFullscreen = true;
    m_bFullscreenExiting = false;

    //保存窗口风格
    m_dwLastStyle = ::GetWindowLong(m_hWnd, GWL_STYLE);

    //保存窗口大小位置信息
    m_rcLastWindowPlacement.length = sizeof(WINDOWPLACEMENT);
    ::GetWindowPlacement(m_hWnd, &m_rcLastWindowPlacement);

    UiRect rcMonitor;
    GetMonitorRect(rcMonitor);

    // 去掉标题栏、边框
    DWORD dwFullscreenStyle = (m_dwLastStyle | WS_VISIBLE | WS_POPUP | WS_MAXIMIZE) & ~WS_CAPTION & ~WS_BORDER & ~WS_THICKFRAME & ~WS_DLGFRAME;
    ::SetWindowLongPtr(m_hWnd, GWL_STYLE, dwFullscreenStyle);
    ::SetWindowPos(m_hWnd, nullptr, rcMonitor.left, rcMonitor.top, rcMonitor.Width(), rcMonitor.Height(), SWP_FRAMECHANGED); // 设置位置和大小

    //全屏时，必须禁用系统阴影，否则内容显示不全
    if (IsSystemShadowEnabled()) {
        ModifyDwmStyle(m_hWnd, NativeWindowShadowType::kShadowSystemDisabled);
    }    
    m_pOwner->OnNativeWindowEnterFullscreen();
    return true;
}

bool NativeWindow_Windows::ExitFullscreen()
{
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    if (!m_bFullscreen) {
        return false;
    }
    if (m_bFullscreenExiting) {
        return false;
    }
    m_bFullscreenExiting = true; //避免重复进入退出流程
    
    //恢复窗口风格
    if (m_dwLastStyle != 0) {
        ::SetWindowLong(m_hWnd, GWL_STYLE, m_dwLastStyle);
        m_dwLastStyle = 0;
    }

    //恢复窗口位置/大小信息
    ::SetWindowPlacement(m_hWnd, &m_rcLastWindowPlacement);

    m_bFullscreen = false;
    m_bFullscreenExiting = false;

    if (IsSystemShadowEnabled()) {
        ModifyDwmStyle(m_hWnd, m_systemShadowType);
    }
    //触发位置和大小变化事件
    ::SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOMOVE | SWP_FRAMECHANGED);
    m_pOwner->OnNativeWindowExitFullscreen();
    return true;
}

bool NativeWindow_Windows::IsWindowMaximized() const
{
    return ::IsWindow(m_hWnd) && ::IsZoomed(m_hWnd);
}

bool NativeWindow_Windows::IsWindowMaximizable() const
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    //子窗口(嵌入到父窗口中的窗口)：不具备最大化的能力
    if (IsChildWindow()) {
        return false;
    }
    //窗口风格不含 WS_MAXIMIZEBOX：固定尺寸的窗口(不可调整大小)，系统标题栏的最大化按钮不可用
    //(但 ShowWindow(SW_MAXIMIZE) 仍可正常最大化窗口，因此 Windows 后端不对该请求做能力拦截)
    const LONG_PTR dwStyle = ::GetWindowLongPtr(m_hWnd, GWL_STYLE);
    return (dwStyle & WS_MAXIMIZEBOX) != 0;
}

bool NativeWindow_Windows::IsWindowFullscreenSupported() const
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    //子窗口(嵌入到父窗口中的窗口)：不具备全屏的能力
    if (IsChildWindow()) {
        return false;
    }
    //全屏是修改窗口风格并铺满显示器，不依赖 WS_MAXIMIZEBOX，
    //固定尺寸的窗口、弹出式窗口(如屏幕取色器)都可以正常全屏
    return true;
}

bool NativeWindow_Windows::IsWindowMinimized() const
{
    return ::IsWindow(m_hWnd) && ::IsIconic(m_hWnd);
}

bool NativeWindow_Windows::IsWindowFullscreen() const
{
    return m_bFullscreen;
}

bool NativeWindow_Windows::EnableWindow(bool bEnable)
{
    return ::EnableWindow(m_hWnd, bEnable ? TRUE : false) != FALSE;
}

bool NativeWindow_Windows::IsWindowEnabled() const
{
    return ::IsWindow(m_hWnd) && ::IsWindowEnabled(m_hWnd) != FALSE;
}

bool NativeWindow_Windows::IsWindowVisible() const
{
    return ::IsWindow(m_hWnd) && ::IsWindowVisible(m_hWnd) != FALSE;
}

bool NativeWindow_Windows::SetWindowPos(const NativeWindow_Windows* pInsertAfterWindow,
                                        InsertAfterFlag insertAfterFlag,
                                        int32_t X, int32_t Y, int32_t cx, int32_t cy,
                                        uint32_t uFlags)
{
    ASSERT(::IsWindow(m_hWnd));
    HWND hWndInsertAfter = HWND_TOP;
    if (!(uFlags & kSWP_NOZORDER)) {
        if (pInsertAfterWindow != nullptr) {
            hWndInsertAfter = pInsertAfterWindow->GetHWND();
        }
        else {
            hWndInsertAfter = (HWND)insertAfterFlag;
        }
    }
    bool bOldVisible = ::IsWindowVisible(m_hWnd);
    bool bRet = ::SetWindowPos(m_hWnd, hWndInsertAfter, X, Y, cx, cy, uFlags) != FALSE;
    if ((kSWP_SHOWWINDOW & uFlags) && !bOldVisible && IsLayeredWindow()) {
        //层窗口，需要手动触发绘制，否则窗口创建后可能不绘制
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }
    return bRet;
}

bool NativeWindow_Windows::MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint)
{
    ASSERT(::IsWindow(m_hWnd));
    return ::MoveWindow(m_hWnd, X, Y, nWidth, nHeight, bRepaint ? TRUE : FALSE) != FALSE;
}

bool NativeWindow_Windows::SetWindowIcon(const FilePath& iconFilePath)
{
    if (SetWindowIconByIcoFile(iconFilePath)) {
        return true;
    }
    std::vector<uint8_t> fileData;
    bool bRet = FileUtil::ReadFileData(iconFilePath, fileData);
    ASSERT(bRet);
    if (bRet) {
        bRet = SetWindowIcon(fileData, iconFilePath.ToString());
    }
    return bRet;
}

bool NativeWindow_Windows::SetWindowIconByIcoFile(const FilePath& iconFilePath)
{
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
        return false;
    }

    uint32_t uDpiScaleFactor = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
    uint32_t uDpi = m_pOwner->OnNativeGetDpi().MulDiv(uDpiScaleFactor, 96u, 100u);

    //大图标
    int32_t cxIcon = GetSystemMetricsForDpiWrapper(SM_CXICON, uDpi);
    int32_t cyIcon = GetSystemMetricsForDpiWrapper(SM_CYICON, uDpi);
    //注意：使用不带A/W后缀的Win32接口，路径按编译模式转换为该接口期望的编码
    StringConvert::DWindowText iconFilePathT = StringConvert::ToWindowText(iconFilePath.ToString());
    HICON hIcon = (HICON)::LoadImage(nullptr, iconFilePathT.c_str(), IMAGE_ICON, cxIcon, cyIcon, LR_DEFAULTCOLOR | LR_LOADFROMFILE | LR_SHARED);
    if (StringUtil::IsEqualNoCase(iconFilePath.GetFileExtension(), _T(".ico"))) {
        ASSERT(hIcon != nullptr);
    }    
    if (hIcon != nullptr) {
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_BIG, (LPARAM)hIcon);
    }
    else {
        return false;
    }

    //小图标
    cxIcon = GetSystemMetricsForDpiWrapper(SM_CXSMICON, uDpi);
    cyIcon = GetSystemMetricsForDpiWrapper(SM_CYSMICON, uDpi);
    hIcon = (HICON)::LoadImage(nullptr, iconFilePathT.c_str(), IMAGE_ICON, cxIcon, cyIcon, LR_DEFAULTCOLOR | LR_LOADFROMFILE | LR_SHARED);
    if (StringUtil::IsEqualNoCase(iconFilePath.GetFileExtension(), _T(".ico"))) {
        ASSERT(hIcon != nullptr);
    }
    if (hIcon != nullptr) {
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_SMALL, (LPARAM)hIcon);
    }
    else {
        return false;
    }
    return true;
}

bool NativeWindow_Windows::SetWindowIcon(const std::vector<uint8_t>& iconFileData, const DString& iconFileName)
{
    uint32_t uDpiScaleFactor = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
    HICON hSmallIcon = nullptr;
    HICON hBigIcon = nullptr;
    if (CreateIconsFromData(iconFileData, iconFileName, uDpiScaleFactor, &hSmallIcon, &hBigIcon)) {
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_BIG, (LPARAM)hBigIcon);
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_SMALL, (LPARAM)hSmallIcon);
        return true;
    }
    return false;
}

void NativeWindow_Windows::SetText(const DString& strText)
{
    ASSERT(::IsWindow(m_hWnd));
    //注意：使用不带A/W后缀的Win32接口，字符串按编译模式转换为该接口期望的编码：
    //Unicode编译时接口为W版、字符串为UTF16；非Unicode编译时接口为A版、字符串为本地Ansi编码
    ::SetWindowText(m_hWnd, StringConvert::ToWindowText(strText).c_str());
}

DString NativeWindow_Windows::GetText() const
{
    ASSERT(::IsWindow(m_hWnd));
    DString text;
    int nLen = ::GetWindowTextLength(m_hWnd);
    if (nLen > 0) {
        std::vector<StringConvert::DWindowText::value_type> szText;
        szText.resize((size_t)nLen + 2);
        memset(szText.data(), 0, szText.size() * sizeof(StringConvert::DWindowText::value_type));
        ::GetWindowText(m_hWnd, szText.data(), (int)szText.size() - 1);
        text = StringConvert::FromWindowText(szText.data());
    }
    return text;
}

void NativeWindow_Windows::SetWindowMaximumSize(const UiSize& szMaxWindow)
{
    m_szMaxWindow = szMaxWindow;
    if (m_szMaxWindow.cx < 0) {
        m_szMaxWindow.cx = 0;
    }
    if (m_szMaxWindow.cy < 0) {
        m_szMaxWindow.cy = 0;
    }
}

const UiSize& NativeWindow_Windows::GetWindowMaximumSize() const
{
    return m_szMaxWindow;
}

void NativeWindow_Windows::SetWindowMinimumSize(const UiSize& szMinWindow)
{
    m_szMinWindow = szMinWindow;
    if (m_szMinWindow.cx < 0) {
        m_szMinWindow.cx = 0;
    }
    if (m_szMinWindow.cy < 0) {
        m_szMinWindow.cy = 0;
    }
}

const UiSize& NativeWindow_Windows::GetWindowMinimumSize() const
{
    return m_szMinWindow;
}

void NativeWindow_Windows::SetCapture()
{
    if (::GetCapture() != m_hWnd) {
        ::SetCapture(m_hWnd);
    }
}

void NativeWindow_Windows::ReleaseCapture()
{
    if (::GetCapture() == m_hWnd) {
        ::ReleaseCapture();
    }
}

bool NativeWindow_Windows::IsCaptured() const
{
    return ::GetCapture() == m_hWnd;
}

bool NativeWindow_Windows::SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw)
{
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        return pRender->SetWindowRoundRectRgn(rcWnd, rx, ry, bRedraw);
    }
    return false;
}

bool NativeWindow_Windows::SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw)
{
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        return pRender->SetWindowRectRgn(rcWnd, bRedraw);
    }
    return false;
}

void NativeWindow_Windows::ClearWindowRgn(bool bRedraw)
{
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        pRender->ClearWindowRgn(bRedraw);
    }
}

void NativeWindow_Windows::Invalidate(const UiRect& rcItem)
{
    if (m_hWnd == nullptr) {
        return;
    }
    //界面内容发生了变化，需要重新绘制（而不是只重新提交后备缓冲）
    m_bContentDirty = true;
    RECT rc = { rcItem.left, rcItem.top, rcItem.right, rcItem.bottom };
    ::InvalidateRect(m_hWnd, &rc, FALSE);
    // Invalidating a layered window will not trigger a WM_PAINT message,
    // thus we have to post WM_PAINT by ourselves.
    if (IsLayeredWindow()) {
        ::PostMessage(m_hWnd, WM_PAINT, 0, 0);
    }
}

bool NativeWindow_Windows::UpdateWindow() const
{
    bool bRet = false;
    if ((m_hWnd != nullptr) && ::IsWindow(m_hWnd)) {
        bRet = ::UpdateWindow(m_hWnd) != FALSE;
    }
    return bRet;
}

/** 绘制的辅助类
*/
class NativeWindowRenderPaint:
    public IRenderPaint
{
public:
    NativeWindow_Windows* m_pNativeWindow = nullptr;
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
            NativeMsg nativeMsg = NativeMsg(WM_PAINT, (WPARAM)m_pNativeWindow->GetHWND(), 0);
            m_pOwner->OnNativePaintMsg(rcPaint, nativeMsg, m_bHandled);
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
        RECT rectUpdate = { 0, };
        if (::GetUpdateRect(m_pNativeWindow->GetHWND(), &rectUpdate, FALSE)) {
            rcUpdate.left = rectUpdate.left;
            rcUpdate.top = rectUpdate.top;
            rcUpdate.right = rectUpdate.right;
            rcUpdate.bottom = rectUpdate.bottom;
        }
        else {
            rcUpdate.Clear();
        }
        return !rcUpdate.IsEmpty();
    }

    /** 获取界面需要绘制的区域列表（多个不连续的脏矩形），以实现更精细的局部绘制
    * @param [out] rcUpdateList 返回需要绘制的矩形列表（客户区坐标）
    * @return 返回true表示支持局部绘制，返回false表示不支持局部绘制
    */
    virtual bool GetUpdateRects(std::vector<UiRect>& rcUpdateList) const override
    {
        rcUpdateList.clear();
        HWND hWnd = m_pNativeWindow->GetHWND();
        if ((hWnd == nullptr) || !::IsWindow(hWnd)) {
            return false;
        }
        HRGN hRgn = ::CreateRectRgn(0, 0, 0, 0);
        if (hRgn == nullptr) {
            return false;
        }
        bool bRet = false;
        if (::GetUpdateRgn(hWnd, hRgn, FALSE) != ERROR) {
            //获取区域的矩形列表
            DWORD dwSize = ::GetRegionData(hRgn, 0, nullptr);
            if (dwSize > 0) {
                std::vector<uint8_t> regionData(dwSize);
                LPRGNDATA pRgnData = (LPRGNDATA)regionData.data();
                if (::GetRegionData(hRgn, dwSize, pRgnData) > 0) {
                    const RECT* pRects = (const RECT*)(pRgnData->Buffer);
                    const DWORD nRectCount = pRgnData->rdh.nCount;
                    //脏矩形数量上限，超过上限时退化为单矩形（避免控件绘制时的判断开销过大）
                    const DWORD kMaxUpdateRects = 12;
                    if (nRectCount <= kMaxUpdateRects) {
                        rcUpdateList.reserve(nRectCount);
                        for (DWORD i = 0; i < nRectCount; ++i) {
                            UiRect rcUpdate(pRects[i].left, pRects[i].top, pRects[i].right, pRects[i].bottom);
                            if (!rcUpdate.IsEmpty()) {
                                rcUpdateList.push_back(rcUpdate);
                            }
                        }
                    }
                }
            }
            if (rcUpdateList.empty()) {
                //退化处理：使用更新区域的并集边界
                UiRect rcUpdate;
                if (GetUpdateRect(rcUpdate)) {
                    rcUpdateList.push_back(rcUpdate);
                }
            }
            bRet = !rcUpdateList.empty();
        }
        ::DeleteObject(hRgn);
        return bRet;
    }
};

LRESULT NativeWindow_Windows::OnPaintMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    //回调准备绘制函数
    LRESULT lResult = 0;
    bHandled = false;
    bool bPaint = m_pOwner->OnNativePreparePaint();
    RECT rectUpdate = { 0, };
    if (!::GetUpdateRect(m_hWnd, &rectUpdate, FALSE)) {
        bPaint = false;
    }
    if (bPaint) {
#if DUILIB_PERFORMANCE_STAT_ENABLED
        //性能统计
        static size_t statNameHash = 0;
        if (statNameHash == 0) {
            DString statName = _T("PaintWindow 0, NativeWindow_Windows::OnPaintMsg(Total)");
            statNameHash = std::hash<DString>{}(statName);
            PerformanceUtilHelper::Instance().AddStat(statName);
        }
        PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUILIB_PERFORMANCE_STAT_ENABLED
        if (IsChildWindow()) {
            //子窗口模式，完全由应用层负责绘制
            if (m_pOwner != nullptr) {
                UiRect rcPaint(rectUpdate.left, rectUpdate.top, rectUpdate.right, rectUpdate.bottom);
                NativeMsg nativeMsg = NativeMsg(WM_PAINT, (WPARAM)m_hWnd, 0);
                //应用层负责完成绘制：先清除内容变化标志，绘制过程中若又产生新的变化，标志会被重新置位
                m_bContentDirty = false;
                m_pOwner->OnNativePaintMsg(rcPaint, nativeMsg, bHandled);
                bPaint = true;
            }
        }
        else {
            //正常模式，由内部负责绘制流程管理
            IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
            ASSERT(pRender != nullptr);
            if (pRender != nullptr) {
                NativeWindowRenderPaint renderPaint;
                renderPaint.m_pNativeWindow = this;
                renderPaint.m_pOwner = m_pOwner;
                renderPaint.m_nativeMsg = NativeMsg(uMsg, wParam, lParam);
                renderPaint.m_bHandled = bHandled;
                //记录本次绘制前的内容变化标志，并在绘制前清除：
                //绘制过程中若再次产生内容变化（如控件位置调整），标志会被重新置位，不能在此后的绘制成功时被清除
                const bool bContentDirty = m_bContentDirty;
                m_bContentDirty = false;
                //没有内容变化（如窗口暴露、遮挡恢复）且后备缓冲内容完整有效时，
                //只重新提交后备缓冲，不重新绘制界面
                renderPaint.m_bPresentOnly = CanPresentBackBufferOnly(pRender->IsBackBufferValid(), bContentDirty, false);
                bPaint = pRender->PaintAndSwapBuffers(&renderPaint);
                bHandled = renderPaint.m_bHandled;
                if (!bPaint) {
                    //绘制失败：保留内容变化标志，下次继续绘制
                    m_bContentDirty = m_bContentDirty || bContentDirty;
                }
            }
            else {
                //无法获取渲染对象：结束绘制，避免WM_PAINT消息空转
                bPaint = false;
            }
        }
    }
    if (!bPaint) {
        PAINTSTRUCT ps = { 0, };
        ::BeginPaint(m_hWnd, &ps);
        ::EndPaint(m_hWnd, &ps);
    }
    return lResult;
}

void NativeWindow_Windows::KeepParentActive()
{
    HWND hWndParent = GetHWND();
    if (::IsWindow(hWndParent)) {
        while (::GetParent(hWndParent) != nullptr) {
            hWndParent = ::GetParent(hWndParent);
        }
    }
    if (::IsWindow(hWndParent)) {
        ::SendMessage(hWndParent, WM_NCACTIVATE, TRUE, 0L);
    }
}

void NativeWindow_Windows::GetClientRect(UiRect& rcClient) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetClientRect(m_hWnd, &rc);
    rcClient = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void NativeWindow_Windows::GetWindowRect(UiRect& rcWindow) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetWindowRect(m_hWnd, &rc);
    rcWindow = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void NativeWindow_Windows::GetWindowRect(HWND hWnd, UiRect& rcWindow) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetWindowRect(hWnd, &rc);
    rcWindow = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void NativeWindow_Windows::ScreenToClient(UiPoint& pt) const
{
    POINT ptClient = { pt.x, pt.y };
    ::ScreenToClient(m_hWnd, &ptClient);
    pt = UiPoint(ptClient.x, ptClient.y);
}

void NativeWindow_Windows::ClientToScreen(UiPoint& pt) const
{
    POINT ptClient = { pt.x, pt.y };
    ::ClientToScreen(m_hWnd, &ptClient);
    pt = UiPoint(ptClient.x, ptClient.y);
}

void NativeWindow_Windows::GetCursorPos(UiPoint& pt) const
{
    POINT ptPos;
    ::GetCursorPos(&ptPos);
    pt = { ptPos.x, ptPos.y };
}

bool NativeWindow_Windows::GetMonitorRect(UiRect& rcMonitor) const
{
    UiRect rcWork;
    return GetMonitorRect(m_hWnd, rcMonitor, rcWork);
}

bool NativeWindow_Windows::GetMonitorRect(HWND hWnd, UiRect& rcMonitor, UiRect& rcWork) const
{
    rcMonitor.Clear();
    rcWork.Clear();
    HMONITOR hMonitor = nullptr;
    if (::IsWindow(hWnd)) {
        hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    }
    else {
        hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTOPRIMARY);
    }
    ASSERT(hMonitor != nullptr);
    if (hMonitor == nullptr) {
        return false;
    }
    MONITORINFO oMonitor = { 0, };
    oMonitor.cbSize = sizeof(oMonitor);
    if (::GetMonitorInfo(hMonitor, &oMonitor)) {
        rcWork = UiRect(oMonitor.rcWork.left, oMonitor.rcWork.top,
                        oMonitor.rcWork.right, oMonitor.rcWork.bottom);
        rcMonitor = UiRect(oMonitor.rcMonitor.left, oMonitor.rcMonitor.top,
                           oMonitor.rcMonitor.right, oMonitor.rcMonitor.bottom);
        return true;
    }
    else {
        ASSERT(!"NativeWindow_Windows::GetMonitorWorkRect failed!");
        return false;
    }
}

bool NativeWindow_Windows::GetMonitorWorkRect(UiRect& rcWork) const
{
    UiRect rcMonitor;
    return GetMonitorRect(m_hWnd, rcMonitor, rcWork);
}

bool NativeWindow_Windows::GetPrimaryMonitorWorkRect(UiRect& rcWork)
{
    rcWork.Clear();
    HMONITOR hMonitor = ::MonitorFromPoint({ INT32_MIN, INT32_MIN }, MONITOR_DEFAULTTOPRIMARY);
    ASSERT(hMonitor != nullptr);
    if (hMonitor == nullptr) {
        return false;
    }
    MONITORINFO oMonitor = { 0, };
    oMonitor.cbSize = sizeof(oMonitor);
    if (::GetMonitorInfo(hMonitor, &oMonitor)) {
        rcWork = UiRect(oMonitor.rcWork.left, oMonitor.rcWork.top,
                        oMonitor.rcWork.right, oMonitor.rcWork.bottom);
        return true;
    }
    else {
        ASSERT(!"NativeWindow_Windows::GetPrimaryMonitorWorkRect failed!");
        return false;
    }
}

bool NativeWindow_Windows::GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const
{
    rcWork.Clear();
    HMONITOR hMonitor = ::MonitorFromPoint({ pt.x, pt.y }, MONITOR_DEFAULTTONEAREST);
    ASSERT(hMonitor != nullptr);
    if (hMonitor == nullptr) {
        return false;
    }
    MONITORINFO oMonitor = { 0, };
    oMonitor.cbSize = sizeof(oMonitor);
    if (::GetMonitorInfo(hMonitor, &oMonitor)) {
        rcWork = UiRect(oMonitor.rcWork.left, oMonitor.rcWork.top,
                        oMonitor.rcWork.right, oMonitor.rcWork.bottom);
        return true;
    }
    else {
        ASSERT(!"NativeWindow_Windows::GetMonitorWorkRect failed!");
        return false;
    }
}

const UiPoint& NativeWindow_Windows::GetLastMousePos() const
{
    return m_ptLastMousePos;
}

void NativeWindow_Windows::SetLastMousePos(const UiPoint& pt)
{
    m_ptLastMousePos = pt;
}

bool NativeWindow_Windows::GetModifiers(UINT message, WPARAM wParam, LPARAM lParam, uint32_t& modifierKey) const
{
    //逻辑修改，需要同步给函数：Window::IsKeyDown
    bool bRet = true;
    modifierKey = ModifierKey::kNone;
    switch (message) {
    case WM_SYSCHAR:
    case WM_CHAR:
    case WM_UNICHAR:
        if (0 == (lParam & (1 << 30))) {
            modifierKey |= ModifierKey::kFirstPress;
        }
        if (lParam & (1 << 29)) {
            modifierKey |= ModifierKey::kAlt;
        }
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (0 == (lParam & (1 << 30))) {
            modifierKey |= ModifierKey::kFirstPress;
        }
        if (lParam & (1 << 29)) {
            modifierKey |= ModifierKey::kAlt;
        }
        //Shift / Control 在 WM_KEYDOWN 的 lParam 中没有可靠编码，
        //必须用 GetKeyState 取实时按键状态，否则 Shift+方向、Ctrl+方向等组合键的修饰位永远为 0。
        if (::GetKeyState(VK_SHIFT) & 0x8000) {
            modifierKey |= ModifierKey::kShift;
        }
        if (::GetKeyState(VK_CONTROL) & 0x8000) {
            modifierKey |= ModifierKey::kControl;
        }
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (lParam & (1 << 29)) {
            modifierKey |= ModifierKey::kAlt;
        }
        break;
    case WM_MOUSEWHEEL:
        {
            WORD fwKeys = GET_KEYSTATE_WPARAM(wParam);
            if (fwKeys & MK_CONTROL) {
                modifierKey |= ModifierKey::kControl;
            }
            if (fwKeys & MK_SHIFT) {
                modifierKey |= ModifierKey::kShift;
            }
        }
        break;
    case WM_MOUSEHOVER:
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP:
    case WM_XBUTTONDBLCLK:
        if (wParam & MK_CONTROL) {
            modifierKey |= ModifierKey::kControl;
        }
        if (wParam & MK_SHIFT) {
            modifierKey |= ModifierKey::kShift;
        }
        break;
    case WM_HOTKEY:
        {
            uint16_t nMod = (uint16_t)LOWORD(lParam);
            if (nMod & MOD_ALT) {
                modifierKey |= ModifierKey::kAlt;
            }
            if (nMod & MOD_CONTROL) {
                modifierKey |= ModifierKey::kControl;
            }
            if (nMod & MOD_SHIFT) {
                modifierKey |= ModifierKey::kShift;
            }
            if (nMod & MOD_WIN) {
                modifierKey |= ModifierKey::kWin;
            }
        }
        break;
    default:
        bRet = false;
        break;
    }
    if ((message == WM_SYSCHAR) || (message == WM_SYSKEYDOWN) || (message == WM_SYSKEYUP)) {
        modifierKey |= ModifierKey::kIsSystemKey;
    }
    ASSERT(bRet);
    return bRet;
}

int32_t NativeWindow_Windows::SetWindowHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    ASSERT(IsWindow());
    return (int32_t)::SendMessage(GetHWND(), WM_SETHOTKEY, MAKEWORD(wVirtualKeyCode, wModifiers), 0);
}

bool NativeWindow_Windows::GetWindowHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const
{
    ASSERT(IsWindow());
    DWORD dw = (DWORD)::SendMessage(GetHWND(), HKM_GETHOTKEY, 0, 0L);
    wVirtualKeyCode = LOBYTE(LOWORD(dw));
    wModifiers = HIBYTE(LOWORD(dw));
    return dw != 0;
}

bool NativeWindow_Windows::RegisterHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers, int32_t id)
{
    ASSERT(IsWindow());
    if (wVirtualKeyCode != 0) {
        UINT fsModifiers = 0;
        if (wModifiers & HOTKEYF_ALT)     fsModifiers |= MOD_ALT;
        if (wModifiers & HOTKEYF_CONTROL) fsModifiers |= MOD_CONTROL;
        if (wModifiers & HOTKEYF_SHIFT)   fsModifiers |= MOD_SHIFT;
        if (wModifiers & HOTKEYF_EXT)     fsModifiers |= MOD_WIN;

#ifndef MOD_NOREPEAT
        if (::IsWindows7OrGreater()) {
            fsModifiers |= 0x4000;
        }
#else
        fsModifiers |= MOD_NOREPEAT;
#endif

        LRESULT lResult = ::RegisterHotKey(this->GetHWND(), id, fsModifiers, wVirtualKeyCode);
        ASSERT(lResult != 0);
        if (lResult != 0) {
            auto iter = std::find(m_hotKeyIds.begin(), m_hotKeyIds.end(), id);
            if (iter != m_hotKeyIds.end()) {
                m_hotKeyIds.erase(iter);
            }
            m_hotKeyIds.push_back(id);
            return true;
        }
    }
    return false;
}

bool NativeWindow_Windows::UnregisterHotKey(int32_t id)
{
    ASSERT(IsWindow());
    auto iter = std::find(m_hotKeyIds.begin(), m_hotKeyIds.end(), id);
    if (iter != m_hotKeyIds.end()) {
        m_hotKeyIds.erase(iter);
    }
    return ::UnregisterHotKey(GetHWND(), id);
}

/** 窗口句柄的属性名称
*/
static const TCHAR* sPropName  = _T("DuiLibWindow");     // 属性名称(校验指针)
static const TCHAR* sPropName2 = _T("DuiLibWindow2");    // 属性名称(进程ID)

LRESULT CALLBACK NativeWindow_Windows::__WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    NativeWindow_Windows* pThis = nullptr;
    if (uMsg == WM_NCCREATE) {
        LPCREATESTRUCT lpcs = reinterpret_cast<LPCREATESTRUCT>(lParam);
        pThis = static_cast<NativeWindow_Windows*>(lpcs->lpCreateParams);
        if (pThis != nullptr) {
            pThis->m_hWnd = hWnd;
        }
        ::SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LPARAM>(pThis));
        ::SetProp(hWnd, sPropName, (HANDLE)pThis);
        ::SetProp(hWnd, sPropName2, (HANDLE)(size_t)::GetCurrentProcessId());
    }
    else {
        pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
#ifdef _DEBUG
        //校验是否一致
        ASSERT((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis);
        if (pThis != nullptr) {
            ASSERT(::GetProp(hWnd, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId());
        }        
#endif
        if (uMsg == WM_NCDESTROY && pThis != nullptr) {            
            LRESULT lRes = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
            ::SetWindowLongPtr(pThis->m_hWnd, GWLP_USERDATA, 0L);
            ::SetProp(hWnd, sPropName, nullptr);
            ::SetProp(hWnd, sPropName2, nullptr);
            ASSERT(hWnd == pThis->GetHWND());
            pThis->OnFinalMessage();
            return lRes;
        }
    }

    if (pThis != nullptr) {
        ASSERT(hWnd == pThis->GetHWND());
        return pThis->WindowMessageProc(uMsg, wParam, lParam);
    }
    else {
        return ::DefWindowProc(hWnd, uMsg, wParam, lParam);
    }
}


INT_PTR CALLBACK NativeWindow_Windows::__DialogProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_INITDIALOG) {
        //这是对话框的第一个消息
        NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(lParam);
        ASSERT(pThis != nullptr);
        if (pThis != nullptr) {
            ASSERT(pThis->m_hWnd == nullptr);
            pThis->m_hWnd = hWnd;            
            ::SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LPARAM>(pThis));
            ::SetProp(hWnd, sPropName, (HANDLE)pThis);
            ::SetProp(hWnd, sPropName2, (HANDLE)(size_t)::GetCurrentProcessId());

            ASSERT(pThis->m_pfnOldWndProc == nullptr);

            //替换对话框的窗口处理函数
            pThis->m_pfnOldWndProc = (WNDPROC)::GetWindowLongPtr(hWnd, GWLP_WNDPROC);
            ::SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LPARAM)(WNDPROC)NativeWindow_Windows::__DialogWndProc);

            //派发此消息
            pThis->WindowMessageProc(uMsg, wParam, lParam);
            ::SetFocus(hWnd);
            return TRUE;
        }
    }
    else if (uMsg == WM_COMMAND) {
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
#ifdef _DEBUG
            //校验是否一致
            ASSERT((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis);
            if (pThis != nullptr) {
                ASSERT(::GetProp(hWnd, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId());
            }
#endif
            ASSERT(pThis != nullptr);
            if (pThis != nullptr) {
                if (pThis->m_bCloseByEsc && (LOWORD(wParam) == IDCANCEL)) {
                    pThis->CloseWnd(kWindowCloseCancel);
                }
                else if (pThis->m_bCloseByEnter && (LOWORD(wParam) == IDOK)) {
                    pThis->CloseWnd(kWindowCloseOK);
                }
            }
            return TRUE;
        }
    }    
    return FALSE;
}

LRESULT CALLBACK NativeWindow_Windows::__DialogWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
#ifdef _DEBUG
    //校验是否一致
    ASSERT((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis);
    if (pThis != nullptr) {
        ASSERT(::GetProp(hWnd, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId());
    }
#endif
    ASSERT(pThis != nullptr);
    if (uMsg == WM_NCDESTROY && pThis != nullptr) {
        if (pThis->m_pfnOldWndProc != nullptr) {
            ::SetWindowLongPtr((hWnd), GWLP_WNDPROC, (LPARAM)(WNDPROC)(pThis->m_pfnOldWndProc));
            pThis->m_pfnOldWndProc = nullptr;
        }
        LRESULT lRes = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
        ::SetWindowLongPtr(pThis->m_hWnd, GWLP_USERDATA, 0L);
        ::SetProp(hWnd, sPropName, nullptr);
        ::SetProp(hWnd, sPropName2, nullptr);
        ASSERT(hWnd == pThis->GetHWND());
        pThis->OnFinalMessage();
        return lRes;
    }
    else if (pThis != nullptr) {
        ASSERT(hWnd == pThis->GetHWND());
        return pThis->WindowMessageProc(uMsg, wParam, lParam);
    }
    return ::DefDlgProc(hWnd, uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::WindowMessageProc(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    LRESULT lResult = 0;
    HWND hWnd = m_hWnd;
    INativeWindow* pOwner = m_pOwner;
    if (pOwner == nullptr) {
        lResult = CallDefaultWindowProc(uMsg, wParam, lParam);
        return lResult;
    }
    //接口的生命周期标志
    std::weak_ptr<WeakFlag> ownerFlag = pOwner->GetWeakFlag();

    //消息首先转给过滤器(全部消息)
    bool bHandled = false;
    if (!bHandled && !ownerFlag.expired()) {
        lResult = pOwner->OnNativeWindowMessage(uMsg, wParam, lParam, bHandled);
    }

    if (m_bDoModal && (uMsg == WM_KEYDOWN) && (wParam == VK_ESCAPE)) {
        //模态对话框，按ESC键时，关闭
        CloseWnd(kWindowCloseCancel);
        return 0;
    }

    //第三优先级：内部处理的消息，处理后，不再派发
    if (!bHandled && !ownerFlag.expired()) {
        lResult = ProcessInternalMessage(uMsg, wParam, lParam, bHandled);
    }

    //第四优先级：内部处理函数，优先保证自身功能正常
    if (!bHandled && !ownerFlag.expired()) {
        lResult = ProcessWindowMessage(uMsg, wParam, lParam, bHandled);
    }

    const bool bWindowCloseMsg = (uMsg == WM_CLOSE) || ((uMsg == WM_SYSCOMMAND) && (GET_SC_WPARAM(wParam) == SC_CLOSE));
    bool bWindowClosed = false;
    if (!bHandled && bWindowCloseMsg && !ownerFlag.expired()) {
        //窗口即将关闭（关闭前）
        StopSysMenuTimer();

        //保持关闭窗口的退出参数
        if (uMsg == WM_CLOSE) {
            m_closeParam = (int32_t)wParam;
        }

        bWindowClosed = true;
        pOwner->OnNativePreCloseWindow();
    }
    else if (bHandled && bWindowCloseMsg && !ownerFlag.expired()) {
        //恢复关闭前的状态
        m_bCloseing = false;
        m_closeParam = kWindowCloseNormal;
    }

    //第五优先级：系统默认的窗口函数
    if (!bHandled && !ownerFlag.expired() && ::IsWindow(hWnd)) {
        if (bWindowClosed && m_bDoModal) {
            //模态对话框
            ::EndDialog(hWnd, wParam);
            lResult = 0;
            bHandled = true;
        }
        else {
            lResult = CallDefaultWindowProc(uMsg, wParam, lParam);
        }        
    }

    if (!bHandled && !ownerFlag.expired() && (uMsg == WM_DESTROY)) {
        //窗口已经关闭（关闭后）
        pOwner->OnNativePostCloseWindow();
    }
    return lResult;
}

LRESULT NativeWindow_Windows::CallDefaultWindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (m_pfnOldWndProc != nullptr) {
        return ::CallWindowProc(m_pfnOldWndProc, m_hWnd, uMsg, wParam, lParam);
    }
    return ::DefWindowProc(m_hWnd, uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::ProcessInternalMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    LRESULT lResult = 0;
    bHandled = false;
    bool bInternalMsg = true;
    //窗口对象的生命周期标志：激活/焦点等消息的处理过程中，回调可能销毁窗口
    const bool bHasOwner = (m_pOwner != nullptr);
    const std::weak_ptr<WeakFlag> ownerFlag = bHasOwner ? m_pOwner->GetWeakFlag() : std::weak_ptr<WeakFlag>();
    switch (uMsg)
    {
    case WM_ACTIVATE:           lResult = OnActivateMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_NCACTIVATE:         lResult = OnNcActivateMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_NCCALCSIZE:         lResult = OnNcCalcSizeMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_NCHITTEST:          lResult = OnNcHitTestMsg(uMsg, wParam, lParam, bHandled); break;

    case WM_GETMINMAXINFO:      lResult = OnGetMinMaxInfoMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_ERASEBKGND:         lResult = OnEraseBkGndMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_DISPLAYCHANGE:      lResult = OnDisplayChangedMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_DPICHANGED:         lResult = OnDpiChangedMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_DWMCOMPOSITIONCHANGED: lResult = OnDwmCompositionChangedMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_WINDOWPOSCHANGING:  lResult = OnWindowPosChangingMsg(uMsg, wParam, lParam, bHandled); break;

    case WM_NOTIFY:             lResult = OnNotifyMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_COMMAND:            lResult = OnCommandMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_CTLCOLOREDIT:       lResult = OnCtlColorMsgs(uMsg, wParam, lParam, bHandled); break;
    case WM_CTLCOLORSTATIC:     lResult = OnCtlColorMsgs(uMsg, wParam, lParam, bHandled); break;
    case WM_TOUCH:              lResult = OnTouchMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_POINTERDOWN:
    case WM_POINTERUP:
    case WM_POINTERUPDATE:
    case WM_POINTERLEAVE:
    case WM_POINTERWHEEL:
    case WM_POINTERCAPTURECHANGED:
        lResult = OnPointerMsgs(uMsg, wParam, lParam, bHandled);
        break;

    case WM_CREATE:     lResult = OnCreateMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_INITDIALOG: lResult = OnInitDialogMsg(uMsg, wParam, lParam, bHandled); break;

    case WM_TIMER:
        {
            if (wParam == m_nSysMenuTimerId) {
                //系统菜单延迟显示的定时器触发
                ::KillTimer(m_hWnd, m_nSysMenuTimerId);
                m_nSysMenuTimerId = 0;

                POINT pt;
                ::GetCursorPos(&pt);
                ShowWindowSysMenu(m_hWnd, pt);
                bHandled = true;
            }
        }
        break;
    default:
        bInternalMsg = false;
        break;
    }//end of switch

    if (bInternalMsg && !bHandled) {
        if (bHasOwner && ownerFlag.expired()) {
            //窗口在处理回调时已被销毁，不再调用默认窗口过程，避免访问已释放的对象
            return lResult;
        }
        //调用窗口函数，然后不再继续传递此消息
        bHandled = true;
        lResult = CallDefaultWindowProc(uMsg, wParam, lParam);
    }
    return lResult;
}

INativeWindow* NativeWindow_Windows::WindowBaseFromPoint(const UiPoint& pt, bool bIgnoreChildWindow)
{
    NativeWindow_Windows* pWindow = nullptr;
    HWND hWndPt = ::WindowFromPoint({ pt.x, pt.y });
    std::vector<HWND> hwndList;
    if (::IsWindow(hWndPt)) {
        hwndList.push_back(hWndPt);
        if (bIgnoreChildWindow) {
            //获取父窗口列表
            HWND hParent = ::GetParent(hWndPt);
            while ((hParent != nullptr) && ::IsWindow(hParent)) {
                hwndList.push_back(hParent);
                hParent = ::GetParent(hParent);
            }
        }
    }

    for (HWND hWnd : hwndList) {
        if (hWnd == m_hWnd) {
            pWindow = this;
        }
        else {
            pWindow = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
            if (pWindow != nullptr) {
                if (::GetProp(hWnd, sPropName2) != (HANDLE)(size_t)::GetCurrentProcessId()) {
                    //校验失败：不是duilib的窗口
                    pWindow = nullptr;
                }
                else if ((NativeWindow_Windows*)::GetProp(hWnd, sPropName) != pWindow) {
                    //校验失败：不是duilib的窗口
                    pWindow = nullptr;
                }
                else if (pWindow->m_hWnd != hWnd) {
                    pWindow = nullptr;
                }
            }
        }
        if (pWindow != nullptr) {
            break;
        }
    }
    INativeWindow* pNativeWindow = nullptr;
    if (pWindow != nullptr) {
        pNativeWindow = pWindow->m_pOwner;
    }
    return pNativeWindow;
}

LRESULT NativeWindow_Windows::OnActivateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_ACTIVATE);
    const bool bActive = (LOWORD(wParam) != WA_INACTIVE);
    //继续默认处理（保持系统原有的激活行为）
    bHandled = false;
    if (m_pOwner == nullptr) {
        return 0;
    }
    //窗口对象的生命周期标志：回调中可能销毁窗口，之后不能再访问成员
    const std::weak_ptr<WeakFlag> ownerFlag = m_pOwner->GetWeakFlag();
    if (!bActive) {
        //菜单、下拉框、浮层、Toast等弹出窗口是本窗口所拥有的窗口(Owner链上包含本窗口):
        //它们成为前台窗口时，本窗口只是把前台让给了自己的子窗口，不属于真正的"失去激活"，
        //忽略该通知，避免主窗口标题栏、边框等错误地切换为非激活外观。
        //注意: 同时参考WM_ACTIVATE的lParam与GetForegroundWindow()，二者任一命中即视为子窗口，
        //     以避免激活过程中前台窗口尚未更新时出现误判
        const HWND hActiveFromMsg = reinterpret_cast<HWND>(lParam);
        if (IsOwnedWindow(hActiveFromMsg) || IsOwnedWindow(::GetForegroundWindow())) {
            return 0;
        }
        //真正的失活：通知Owner链上的窗口同步更新激活状态
        NotifyOwnerChainDeactivated();
        if (ownerFlag.expired()) {
            //窗口在失活回调中被销毁，不能再访问m_pOwner
            return 0;
        }
    }
    return m_pOwner->OnNativeActivateMsg(bActive, NativeMsg(uMsg, wParam, lParam), bHandled);
}

LRESULT NativeWindow_Windows::OnNcActivateMsg(UINT uMsg, WPARAM wParam, LPARAM /*lParam*/, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NCACTIVATE);
    if (IsUseSystemCaption()) {
        bHandled = false;
        return 0;
    }

    LRESULT lResult = 0;
    if (IsWindowMinimized()) {
        bHandled = false;
    }
    else {
        //MSDN: wParam 参数为 FALSE 时，应用程序应返回 TRUE 以指示系统应继续执行默认处理
        bHandled = true;
        lResult = (wParam == FALSE) ? TRUE : FALSE;
    }
    return lResult;
}

LRESULT NativeWindow_Windows::OnNcCalcSizeMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM /*lParam*/, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NCCALCSIZE);
    if (IsUseSystemCaption()) {
        bHandled = false;
        return 0;
    }

    //截获，让系统不处理此消息
    bHandled = true;
    return 0;
}

LRESULT NativeWindow_Windows::OnNcHitTestMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NCHITTEST);
    if (IsUseSystemCaption()) {
        //使用系统标题栏时，不需要处理，系统默认即可
        bHandled = false;
        return 0;
    }

    bHandled = true;
    if (IsWindowFullscreen()) {
        //全屏状态下，整个窗口在工作区中
        return HTCLIENT;
    }

    UiPoint pt;
    pt.x = GET_X_LPARAM(lParam);
    pt.y = GET_Y_LPARAM(lParam);
    ScreenToClient(pt);

    UiRect rcClient;
    GetClientRect(rcClient);

    //客户区域，排除掉阴影部分区域
    UiPadding rcCorner;
    m_pOwner->OnNativeGetShadowCorner(rcCorner);
    rcClient.Deflate(rcCorner);

    //阴影区域不属于窗口的可交互区域（边框/标题栏），统一返回HTCLIENT
    if (!rcClient.ContainsPt(pt)) {
        return HTCLIENT;
    }

    if (!IsWindowMaximized()) {
        //非最大化状态
        UiRect rcSizeBox = m_pOwner->OnNativeGetSizeBox();
        if (pt.y < rcClient.top + rcSizeBox.top) {
            if (pt.y >= rcClient.top) {
                if (pt.x < (rcClient.left + rcSizeBox.left) && pt.x >= rcClient.left) {
                    return HTTOPLEFT;//在窗口边框的左上角。
                }
                else if (pt.x > (rcClient.right - rcSizeBox.right) && pt.x <= rcClient.right) {
                    return HTTOPRIGHT;//在窗口边框的右上角
                }
                else {
                    return HTTOP;//在窗口的上水平边框中
                }
            }
            else {
                return HTCLIENT;//在工作区中
            }
        }
        else if (pt.y > rcClient.bottom - rcSizeBox.bottom) {
            if (pt.y <= rcClient.bottom) {
                if (pt.x < (rcClient.left + rcSizeBox.left) && pt.x >= rcClient.left) {
                    return HTBOTTOMLEFT;//在窗口边框的左下角
                }
                else if (pt.x > (rcClient.right - rcSizeBox.right) && pt.x <= rcClient.right) {
                    return HTBOTTOMRIGHT;//在窗口边框的右下角
                }
                else {
                    return HTBOTTOM;//在窗口的下水平边框中
                }
            }
            else {
                return HTCLIENT;//在工作区中
            }
        }

        if (pt.x < rcClient.left + rcSizeBox.left) {
            if (pt.x >= rcClient.left) {
                return HTLEFT;//在窗口的左边框
            }
            else {
                return HTCLIENT;//在工作区中
            }
        }
        if (pt.x > rcClient.right - rcSizeBox.right) {
            if (pt.x <= rcClient.right) {
                return HTRIGHT;//在窗口的右边框中
            }
            else {
                return HTCLIENT;//在工作区中
            }
        }
    }

    UiRect rcCaption;
    m_pOwner->OnNativeGetCaptionRect(rcCaption);
    //标题栏区域的矩形范围
    UiRect rcCaptionRect;
    rcCaptionRect.left = rcClient.left + rcCaption.left;
    rcCaptionRect.right = rcClient.right - rcCaption.right;
    rcCaptionRect.top = rcClient.top + rcCaption.top;
    rcCaptionRect.bottom = rcClient.top + rcCaption.bottom;
    if (rcCaptionRect.ContainsPt(pt)) {
        //在标题栏范围内
        UiRect sysMenuRect;
        m_pOwner->OnNativeGetSysMenuRect(sysMenuRect);
        sysMenuRect.Offset(rcClient.left, rcClient.top);
        sysMenuRect.Intersect(rcCaptionRect);
        if (!sysMenuRect.IsEmpty()) {
            if (sysMenuRect.ContainsPt(pt)) {                
                return HTSYSMENU;//在系统菜单矩形区域内
            }
        }

        //是否支持显示贴靠布局菜单
        bool bPtInMaximizeRestoreButton = false;        
        if (IsEnableSnapLayoutMenu()) {
            bPtInMaximizeRestoreButton = m_pOwner->OnNativeIsPtInMaximizeRestoreButton(pt);
        }
        if (bPtInMaximizeRestoreButton) {
            return HTMAXBUTTON; //在最大化按钮或者还原按钮上，显示贴靠布局菜单
        }
        else if (m_pOwner->OnNativeIsPtInCaptionBarControl(pt)) {
            return HTCLIENT;//在工作区中（放在标题栏上的控件，视为工作区）
        }
        else {
            return HTCAPTION;//在标题栏中
        }
    }
    //其他，在工作区中
    return HTCLIENT;
}

LRESULT NativeWindow_Windows::OnGetMinMaxInfoMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_GETMINMAXINFO);
    bHandled = false;
    LPMINMAXINFO lpMMI = (LPMINMAXINFO)lParam;
    UiRect rcWork;
    UiRect rcMonitor;
    GetMonitorRect(m_hWnd, rcMonitor, rcWork);
    rcWork.Offset(-rcMonitor.left, -rcMonitor.top);

    //最大化时，默认设置为当前屏幕的最大区域
    lpMMI->ptMaxPosition.x = rcWork.left;
    lpMMI->ptMaxPosition.y = rcWork.top;
    lpMMI->ptMaxSize.x = rcWork.Width();
    lpMMI->ptMaxSize.y = rcWork.Height();

    if (GetWindowMaximumSize().cx != 0) {
        lpMMI->ptMaxTrackSize.x = GetWindowMaximumSize().cx;
    }
    if (GetWindowMaximumSize().cy != 0) {
        lpMMI->ptMaxTrackSize.y = GetWindowMaximumSize().cy;
    }

    UiPadding rcShadow;
    m_pOwner->OnNativeGetShadowCorner(rcShadow);
    UiSize minSize = GetWindowMinimumSize();
    minSize.cx = std::max(minSize.cx, rcShadow.left + rcShadow.right + m_pOwner->OnNativeGetDpi().GetScaleInt(16));
    minSize.cy = std::max(minSize.cy, rcShadow.top + rcShadow.bottom + m_pOwner->OnNativeGetDpi().GetScaleInt(16));

    if (minSize.cx > 0) {
        lpMMI->ptMinTrackSize.x = minSize.cx;
    }
    if (minSize.cy > 0) {
        lpMMI->ptMinTrackSize.y = minSize.cy;
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnEraseBkGndMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM /*lParam*/, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_ERASEBKGND);
    bHandled = true;
    return 1;
}

LRESULT NativeWindow_Windows::OnDisplayChangedMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_DISPLAYCHANGE);
    bHandled = false;
    // 解析WM_DISPLAYCHANGE消息参数
    int32_t nColorDepth = (int)wParam;                  // 颜色深度（每像素位数）
    int32_t nScreenWidth = LOWORD(lParam);              // 屏幕水平分辨率（宽度）
    int32_t nScreenHeight = HIWORD(lParam);             // 屏幕垂直分辨率（高度）
    m_pOwner->OnNativeDisplayResolutionChangedMsg(nColorDepth, nScreenWidth, nScreenHeight);
    return 0;
}

LRESULT NativeWindow_Windows::OnDpiChangedMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_DPICHANGED);
    bHandled = false;
    //DPI变化后需要重新绘制界面
    m_bContentDirty = true;
    std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();

    //窗口显示的DPI变化, 触发DPI发生变化的事件
    uint32_t nNewDPI = HIWORD(wParam);
    uint32_t nOldWindowDpiScaleFactor = m_nWindowDpiScaleFactor;
    m_nWindowDpiScaleFactor = DpiManager::MulDiv(nNewDPI, 100u, 96u);
    float fNewDisplayScale = (float)DpiManager::MulDiv(nNewDPI, 100u, 96u) / 100.0f;
    float fNewPixelDensity = 1.0f;

    UiRect rcNewWindow;
    const RECT* prcNewWindow = (RECT*)lParam;
    if (prcNewWindow != nullptr) {
        rcNewWindow.left = prcNewWindow->left;
        rcNewWindow.top = prcNewWindow->top;
        rcNewWindow.right = prcNewWindow->right;
        rcNewWindow.bottom = prcNewWindow->bottom;
    }
    bool bDisplayScaleChanged = false;
    uint32_t nOldDisplayScale = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
    m_pOwner->OnNativeProcessDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
    if (windowFlag.expired()) {
        return 0;
    }
    if (nOldDisplayScale != m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor()) {
        bDisplayScaleChanged = true;
        m_ptLastMousePos = m_pOwner->OnNativeGetDpi().GetScalePoint(m_ptLastMousePos, nOldDisplayScale);
    }
    //更新窗口的位置和大小
    if (!rcNewWindow.IsEmpty()) {
        uint32_t nNewDisplayScale = DpiManager::MulDiv(nNewDPI, 100u, 96u);
        if (!bDisplayScaleChanged && (nNewDisplayScale != 0) && (nOldWindowDpiScaleFactor != 0) && (nNewDisplayScale != nOldWindowDpiScaleFactor)) {
            //如果未响应DPI变化消息，则保持原大小（需要异步完成）
            UiRect rcWindow = rcNewWindow;            
            rcWindow.right = rcWindow.left + DpiManager::MulDiv((uint32_t)rcNewWindow.Width(), nOldWindowDpiScaleFactor, nNewDisplayScale);
            rcWindow.bottom = rcWindow.top + DpiManager::MulDiv((uint32_t)rcNewWindow.Height(), nOldWindowDpiScaleFactor, nNewDisplayScale);
            HWND hWnd = GetHWND();
            GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, [hWnd, rcWindow]() {
                    ::SetWindowPos(hWnd, nullptr,
                                   rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(),
                                   SWP_NOZORDER | SWP_NOACTIVATE);
                    return true;
                });
            bHandled = true;
        }
        else {
            SetWindowPos(nullptr, InsertAfterFlag::kHWND_DEFAULT,
                         rcNewWindow.left, rcNewWindow.top, rcNewWindow.Width(), rcNewWindow.Height(),
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        if (!windowFlag.expired()) {
            float fRealDisplayScale = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor() / 100.0f;
            m_pOwner->OnNativeDisplayScaleChangedMsg(fRealDisplayScale, fNewPixelDensity);
        }
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnDwmCompositionChangedMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM /*lParam*/, bool& /*bHandled*/)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_DWMCOMPOSITIONCHANGED);
    bool bDwmCompositionEnabled = IsDwmCompositionEnabled();
    m_pOwner->OnNativeDwmCompositionChangedMsg(bDwmCompositionEnabled);
    return 0;
}

LRESULT NativeWindow_Windows::OnWindowPosChangingMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_WINDOWPOSCHANGING);
    bHandled = false;
    if (IsWindowMaximized()) {
        //最大化状态
        LPWINDOWPOS lpPos = (LPWINDOWPOS)lParam;
        if (lpPos->flags & SWP_FRAMECHANGED) // 第一次最大化，而不是最大化之后所触发的WINDOWPOSCHANGE
        {
            POINT pt = { 0, 0 };
            HMONITOR hMontorPrimary = ::MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
            HMONITOR hMonitorTo = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY);

            // 先把窗口最大化，再最小化，然后恢复，此时MonitorFromWindow拿到的HMONITOR不准确
            // 判断GetWindowRect的位置如果不正确（最小化时得到的位置信息是-38000），则改用normal状态下的位置，来获取HMONITOR
            UiRect rc;
            GetWindowRect(rc);
            if (rc.left < -10000 && rc.top < -10000 && rc.bottom < -10000 && rc.right < -10000) {
                WINDOWPLACEMENT wp = { sizeof(WINDOWPLACEMENT) };
                ::GetWindowPlacement(m_hWnd, &wp);
                hMonitorTo = ::MonitorFromRect(&wp.rcNormalPosition, MONITOR_DEFAULTTOPRIMARY);
            }
            if (hMonitorTo != hMontorPrimary) {
                // 解决无边框窗口在双屏下面（副屏分辨率大于主屏）时，最大化不正确的问题
                MONITORINFO  miTo;
                ZeroMemory(&miTo, sizeof(miTo));
                miTo.cbSize = sizeof(MONITORINFO);
                ::GetMonitorInfo(hMonitorTo, &miTo);

                lpPos->x = miTo.rcWork.left;
                lpPos->y = miTo.rcWork.top;
                lpPos->cx = miTo.rcWork.right - miTo.rcWork.left;
                lpPos->cy = miTo.rcWork.bottom - miTo.rcWork.top;
            }
        }
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnNotifyMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NOTIFY);
    bHandled = false;
    LPNMHDR lpNMHDR = (LPNMHDR)lParam;
    if (lpNMHDR != nullptr) {
        bHandled = true;
        return ::SendMessage(lpNMHDR->hwndFrom, OCM__BASE + uMsg, wParam, lParam);
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnCommandMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_COMMAND);
    bHandled = false;
    if (lParam == 0) {
        return 0;
    }
    HWND hWndChild = (HWND)lParam;
    bHandled = true;
    return ::SendMessage(hWndChild, OCM__BASE + uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::OnCtlColorMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORSTATIC);
    bHandled = false;
    // Refer To: http://msdn.microsoft.com/en-us/library/bb761691(v=vs.85).aspx
    // Read-only or disabled edit controls do not send the WM_CTLCOLOREDIT message; instead, they send the WM_CTLCOLORSTATIC message.
    if (lParam == 0) {
        return 0;
    }
    HWND hWndChild = (HWND)lParam;
    bHandled = true;
    return ::SendMessage(hWndChild, OCM__BASE + uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::OnTouchMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_TOUCH);
    LRESULT lResult = 0;
    bHandled = false;
    unsigned int nNumInputs = LOWORD(wParam);
    if (nNumInputs < 1) {
        nNumInputs = 1;
    }
    TOUCHINPUT* pInputs = new TOUCHINPUT[nNumInputs];
    // 只关心第一个触摸位置
    if (!GetTouchInputInfoWrapper((HTOUCHINPUT)lParam, nNumInputs, pInputs, sizeof(TOUCHINPUT))) {
        delete[] pInputs;
        return lResult;
    }
    else {
        CloseTouchInputHandleWrapper((HTOUCHINPUT)lParam);
        if (pInputs[0].dwID == 0) {
            delete[] pInputs;
            return lResult;
        }
    }
    //获取触摸点的坐标，并转换为窗口内的客户区坐标
    UiPoint pt = { TOUCH_COORD_TO_PIXEL(pInputs[0].x) , TOUCH_COORD_TO_PIXEL(pInputs[0].y) };
    ScreenToClient(pt);

    DWORD dwFlags = pInputs[0].dwFlags;
    delete[] pInputs;
    pInputs = nullptr;

    if (dwFlags & TOUCHEVENTF_DOWN) {        
        lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, 0, NativeMsg(WM_LBUTTONDOWN, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
    }
    else if (dwFlags & TOUCHEVENTF_MOVE) {
        std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();
        UiPoint lastMousePos = m_ptLastMousePos;
        lResult = m_pOwner->OnNativeMouseMoveMsg(pt, 0, false, NativeMsg(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        int wheelDelta = pt.y - lastMousePos.y;
        if ((wheelDelta != 0) && !windowFlag.expired()) {
            //触发滚轮功能
            lResult = m_pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, 0, NativeMsg(WM_MOUSEWHEEL, MAKEWPARAM(0, wheelDelta), MAKELPARAM(pt.x, pt.y)), bHandled);
        }
    }
    else if (dwFlags & TOUCHEVENTF_UP) {
        lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, 0, NativeMsg(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
    }
    return lResult;
}

LRESULT NativeWindow_Windows::OnPointerMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE( uMsg == WM_POINTERDOWN ||
                            uMsg == WM_POINTERUP ||
                            uMsg == WM_POINTERUPDATE ||
                            uMsg == WM_POINTERLEAVE ||
                            uMsg == WM_POINTERCAPTURECHANGED ||
                            uMsg == WM_POINTERWHEEL);

    LRESULT lResult = 0;
    bHandled = false;
    // 只关心第一个触摸点
    if (!IS_POINTER_PRIMARY_WPARAM(wParam)) {
        bHandled = true;
        return lResult;
    }
    //获取指针位置，并且将屏幕坐标转换为窗口客户区坐标
    UiPoint pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    ScreenToClient(pt);
    switch (uMsg)
    {
    case WM_POINTERDOWN:
        lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, 0, NativeMsg(WM_LBUTTONDOWN, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
        break;
    case WM_POINTERUPDATE:
        lResult = m_pOwner->OnNativeMouseMoveMsg(pt, 0, false, NativeMsg(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
        break;
    case WM_POINTERUP:
        lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, 0, NativeMsg(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
        break;
    case WM_POINTERWHEEL:
    {
        int32_t wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        lResult = m_pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, 0, NativeMsg(WM_MOUSEWHEEL, MAKEWPARAM(0, wheelDelta), MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
    }
    break;
    case WM_POINTERLEAVE:
        lResult = m_pOwner->OnNativeMouseLeaveMsg(NativeMsg(WM_MOUSELEAVE, 0, 0), bHandled);
        break;
    case WM_POINTERCAPTURECHANGED:
        lResult = m_pOwner->OnNativeCaptureChangedMsg(NativeMsg(WM_CAPTURECHANGED, 0, 0), bHandled);
        //如果不设置bHandled，程序会转换为WM_BUTTON类消息
        bHandled = true;
        break;
    default:
        break;
    }
    return 0;
}

void NativeWindow_Windows::CheckWindowSnap(HWND hWnd)
{
    if (IsUseSystemCaption() || IsSystemShadowEnabled()) {
        //使用系统标题栏或者系统阴影时，不需要执行自己实现的snap功能
        return;
    }
    if (::IsZoomed(hWnd) || ::IsIconic(hWnd) || IsChildWindow()) {
        //最大化/最小化/子窗口时，不处理
        return;
    }
    // 获取窗口所在显示器信息
    HMONITOR hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { 0, };
    mi.cbSize = sizeof(MONITORINFO);
    ::GetMonitorInfo(hMonitor, &mi);

    // DPI适配
    UINT dpi = 96;
    GetDpiForWindowWrapper(hWnd, dpi);
    const int32_t snapThreshold = MulDiv(3, dpi, 96);

    // 获取窗口实际坐标
    RECT rcWindow = { 0 };
    ::GetWindowRect(hWnd, &rcWindow);

    // 贴边检测逻辑
    bool bLeftSnap = (std::abs(rcWindow.left - mi.rcWork.left) < snapThreshold);
    bool bRightSnap = (std::abs(rcWindow.right - mi.rcWork.right) < snapThreshold);
    bool bTopSnap = (std::abs(rcWindow.top - mi.rcWork.top) < snapThreshold);
    bool bBottomSnap = (std::abs(rcWindow.bottom - mi.rcWork.bottom) < snapThreshold);

    m_pOwner->OnNativeWindowPosSnapped(bLeftSnap, bRightSnap, bTopSnap, bBottomSnap);
}

LRESULT NativeWindow_Windows::ProcessWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    LRESULT lResult = 0;
    bHandled = false;
    switch (uMsg)
    {
    case WM_WINDOWPOSCHANGED:
    {
        CheckWindowSnap(m_hWnd);
        static bool bDragWindowContentsEnabled = IsDragWindowContentsEnabled(); //只读取一次，避免影响性能
        if (!bDragWindowContentsEnabled) {
            // 如果"拖动窗口时显示内容"这个选项未开启，窗口移动过程中不会发送WM_MOVE消息，
            // 需要重绘整个窗口，从而避免窗口从屏幕外移动到屏幕内时窗口不绘制的问题
            UiRect rc;
            GetClientRect(rc);
            Invalidate(rc);
        }
        lResult = m_pOwner->OnNativeWindowPosChangedMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_SIZE:
    {
        //窗口尺寸变化后需要重新绘制界面
        m_bContentDirty = true;
        WindowSizeType sizeType = static_cast<WindowSizeType>(wParam);
        UiSize newWindowSize;
        newWindowSize.cx = (int)(short)LOWORD(lParam);
        newWindowSize.cy = (int)(short)HIWORD(lParam);
        lResult = m_pOwner->OnNativeSizeMsg(sizeType, newWindowSize, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOVE:
    {
        UiPoint ptTopLeft;
        ptTopLeft.x = (int)(short)LOWORD(lParam);   // horizontal position 
        ptTopLeft.y = (int)(short)HIWORD(lParam);   // vertical position 
        lResult = m_pOwner->OnNativeMoveMsg(ptTopLeft, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_SHOWWINDOW:
    {
        bool bShow = wParam != FALSE;
        lResult = m_pOwner->OnNativeShowWindowMsg(bShow, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_PAINT:
    {
        lResult = OnPaintMsg(uMsg, wParam, lParam, bHandled);
        break;
    }
    case WM_MOUSEACTIVATE:
    {
        //不抢焦点的窗口（浮层、弹出层等，WS_EX_NOACTIVATE）被点击时不激活自身：
        //否则会夺走父窗口的键盘焦点，导致浮层展开期间无法继续在编辑框输入，
        //并可能使父窗口误判"焦点转移到其它窗口"而提前关闭浮层
        if (IsWindowNoActivate()) {
            bHandled = true;
            lResult = MA_NOACTIVATE;
        }
        break;
    }
    case WM_SETFOCUS:
    {
        INativeWindow* pLostFocusWindow = nullptr;
        HWND hWnd = (HWND)wParam;
        if ((hWnd != nullptr) && ::IsWindow(hWnd)) {
            NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
            //校验是否一致
            if (pThis != nullptr) {
                if ((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis) {
                    pLostFocusWindow = pThis->m_pOwner;
                }
            }
        }
        lResult = m_pOwner->OnNativeSetFocusMsg(pLostFocusWindow, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_KILLFOCUS:
    {
        INativeWindow* pSetFocusWindow = nullptr;
        HWND hWnd = (HWND)wParam;
        if ((hWnd != nullptr) && ::IsWindow(hWnd)) {
            NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
            //校验是否一致
            if (pThis != nullptr) {
                if ((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis) {
                    pSetFocusWindow = pThis->m_pOwner;
                }
            }
        }
        lResult = m_pOwner->OnNativeKillFocusMsg(pSetFocusWindow, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_SETCONTEXT:
    {
        lResult = m_pOwner->OnNativeImeSetContextMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_STARTCOMPOSITION:
    {
        lResult = m_pOwner->OnNativeImeStartCompositionMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_COMPOSITION:
    {
        lResult = m_pOwner->OnNativeImeCompositionMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_ENDCOMPOSITION:
    {
        lResult = m_pOwner->OnNativeImeEndCompositionMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_SETCURSOR:
    {
        if (LOWORD(lParam) == HTCLIENT) {
            //只处理设置客户区的光标
            lResult = m_pOwner->OnNativeSetCursorMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    }
    case WM_CONTEXTMENU:
    {
        UiPoint pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if ((pt.x != -1) && (pt.y != -1)) {
            ScreenToClient(pt);
        }
        lResult = m_pOwner->OnNativeContextMenuMsg(pt, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    {
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeKeyDownMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP:
    {
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeKeyUpMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_UNICHAR:
        if (wParam == UNICODE_NOCHAR) {
            //测试是否支持该消息，应返回1
            lResult = 1;
            bHandled = true;
        }
        else {
            VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
            uint32_t modifierKey = 0;
            GetModifiers(uMsg, wParam, lParam, modifierKey);
            lResult = m_pOwner->OnNativeCharMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    case WM_CHAR:
    case WM_SYSCHAR:
    {
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeCharMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_HOTKEY:
    {
        int32_t hotkeyId = (int32_t)wParam;
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>((int32_t)(int16_t)HIWORD(lParam));
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeHotKeyMsg(hotkeyId, vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSEWHEEL:
    {
        int32_t wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        ScreenToClient(pt);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSEMOVE:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMoveMsg(pt, modifierKey, false, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSEHOVER:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseHoverMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSELEAVE:
    {
        lResult = m_pOwner->OnNativeMouseLeaveMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_LBUTTONDOWN:
    {
        m_bNCLButtonDownOnMaxButton = false;
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_LBUTTONUP:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_LBUTTONDBLCLK:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseLButtonDbClickMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_RBUTTONDOWN:
    {
        m_bNCLButtonDownOnMaxButton = false;
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseRButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_RBUTTONUP:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseRButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_RBUTTONDBLCLK:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseRButtonDbClickMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MBUTTONDOWN:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MBUTTONUP:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MBUTTONDBLCLK:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMButtonDbClickMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_CAPTURECHANGED:
    {
        HWND hWnd = m_hWnd;
        lResult = m_pOwner->OnNativeCaptureChangedMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        if (::IsWindow(hWnd) && m_bNCLButtonDownOnMaxButton && !IsUseSystemCaption()) {
            //需要释放捕获鼠标，否则点击最大按钮时无法正常响应
            if (::GetCapture() == m_hWnd) {
                m_bNCLButtonDownOnMaxButton = false;
                ::ReleaseCapture();
            }
        }
        break;
    }
    case WM_CLOSE:
    {
        lResult = m_pOwner->OnNativeWindowCloseMsg((uint32_t)wParam, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_NCMOUSEMOVE:
    {
        if (!IsUseSystemCaption()) {
            UiPoint pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(pt);
            uint32_t modifierKey = 0;
            lResult = m_pOwner->OnNativeMouseMoveMsg(pt, modifierKey, true, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    }
    case WM_NCLBUTTONDOWN:
    {
        if (!IsUseSystemCaption() && (wParam == HTMAXBUTTON)) {
            //如果鼠标点击在最大化按钮上，截获此消息，避免Windows也触发最大化/还原命令
            m_bNCLButtonDownOnMaxButton = true;
            bHandled = true; 
            UiPoint pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(pt);
            uint32_t modifierKey = 0;
            lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        else if (!IsUseSystemCaption() && (wParam == HTSYSMENU) && IsEnableSysMenu()) {
            //鼠标点击在窗口菜单位置，启动定时器，延迟显示系统的窗口菜单
            StopSysMenuTimer();            
            m_nSysMenuTimerId = ::SetTimer(m_hWnd, UI_SYS_MEMU_TIMER_ID, 300, nullptr);
        }
        break;
    }
    case WM_NCLBUTTONUP:
    {
        m_bNCLButtonDownOnMaxButton = false;
        if (!IsUseSystemCaption() && (wParam == HTMAXBUTTON)) {
            //如果鼠标点击在最大化按钮上，截获此消息，避免Windows也触发最大化/还原命令
            bHandled = true;

            UiPoint pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(pt);
            uint32_t modifierKey = 0;
            lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    }
    case WM_NCRBUTTONUP:
    {
        m_bNCLButtonDownOnMaxButton = false;
        bool bEnable = (wParam == HTCAPTION) || (wParam == HTMAXBUTTON) || (wParam == HTSYSMENU);
        if (bEnable && IsEnableSysMenu() && !IsUseSystemCaption()) {
            // 显示系统菜单
            POINT pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            if (ShowWindowSysMenu(m_hWnd, pt)) {
                bHandled = true;
            }
        }
        break;
    }
    default:
        break;
    }//end of switch
    return lResult;
}

void NativeWindow_Windows::StopSysMenuTimer()
{
    if (m_nSysMenuTimerId != 0) {
        ::KillTimer(m_hWnd, m_nSysMenuTimerId);
        m_nSysMenuTimerId = 0;
    }
}

bool NativeWindow_Windows::ShowWindowSysMenu(HWND hWnd, const POINT& pt) const
{
    HMENU hSysMenu = ::GetSystemMenu(hWnd, FALSE);
    if (hSysMenu == nullptr) {
        return false;
    }
    //更新菜单状态
    MENUITEMINFO mii;
    mii.cbSize = sizeof(MENUITEMINFO);
    mii.fMask = MIIM_STATE;
    mii.fType = 0;

    // update the options
    mii.fState = MF_ENABLED;
    SetMenuItemInfo(hSysMenu, SC_RESTORE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_SIZE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_MOVE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_MAXIMIZE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_MINIMIZE, FALSE, &mii);

    mii.fState = MF_GRAYED;

    WINDOWPLACEMENT wp = { 0, };
    ::GetWindowPlacement(hWnd, &wp);

    switch (wp.showCmd)
    {
    case SW_SHOWMAXIMIZED:
        SetMenuItemInfo(hSysMenu, SC_SIZE, FALSE, &mii);
        SetMenuItemInfo(hSysMenu, SC_MOVE, FALSE, &mii);
        SetMenuItemInfo(hSysMenu, SC_MAXIMIZE, FALSE, &mii);
        SetMenuDefaultItem(hSysMenu, SC_CLOSE, FALSE);
        break;
    case SW_SHOWMINIMIZED:
        SetMenuItemInfo(hSysMenu, SC_MINIMIZE, FALSE, &mii);
        SetMenuDefaultItem(hSysMenu, SC_RESTORE, FALSE);
        break;
    case SW_SHOWNORMAL:
        SetMenuItemInfo(hSysMenu, SC_RESTORE, FALSE, &mii);
        SetMenuDefaultItem(hSysMenu, SC_CLOSE, FALSE);
        break;
    default:
        break;
    }

    UiRect rcSizeBox = m_pOwner->OnNativeGetSizeBox();
    if ((rcSizeBox.left <= 0) && (rcSizeBox.top <= 0) && (rcSizeBox.right <= 0) && (rcSizeBox.bottom <= 0)) {
        //禁止调整大小
        SetMenuItemInfo(hSysMenu, SC_SIZE, FALSE, &mii);
    }

    UINT wndStyleValue = (UINT)::GetWindowLong(GetHWND(), GWL_STYLE);
    if (!(wndStyleValue & WS_MINIMIZEBOX)) {
        //禁止最小化
        SetMenuItemInfo(hSysMenu, SC_MINIMIZE, FALSE, &mii);
    }
    if (!(wndStyleValue & WS_MAXIMIZEBOX)) {
        //禁止最大化和还原
        SetMenuItemInfo(hSysMenu, SC_MAXIMIZE, FALSE, &mii);
        SetMenuItemInfo(hSysMenu, SC_RESTORE, FALSE, &mii);
    }

    // 在点击位置显示系统菜单
    int32_t nRet = ::TrackPopupMenu(hSysMenu, TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, pt.x, pt.y, 0, hWnd, nullptr);
    if (nRet != 0) {
        ::PostMessage(hWnd, WM_SYSCOMMAND, nRet, 0);
    }
    return true;
}

void NativeWindow_Windows::OnFinalMessage()
{
    if (m_pOwner) {
        m_pOwner->OnNativeFinalMessage();
    }
}

HWND NativeWindow_Windows::GetWindowOwner() const
{
    return ::GetWindow(m_hWnd, GW_OWNER);
}

bool NativeWindow_Windows::IsOwnedWindow(HWND hWnd) const
{
    if (!::IsWindow(hWnd) || !::IsWindow(m_hWnd)) {
        return false;
    }
    //沿Owner链向上查找，Owner链的最大深度作为保护，避免异常数据导致死循环
    const int32_t kMaxOwnerDepth = 64;
    HWND hOwner = hWnd;
    for (int32_t nDepth = 0; (nDepth < kMaxOwnerDepth) && ::IsWindow(hOwner); ++nDepth) {
        hOwner = ::GetWindow(hOwner, GW_OWNER);
        if (hOwner == nullptr) {
            return false;
        }
        if (hOwner == m_hWnd) {
            return true;
        }
    }
    return false;
}

void NativeWindow_Windows::NotifyOwnerChainDeactivated()
{
    if (m_pOwner == nullptr) {
        return;
    }
    //当前窗口的生命周期标志：通知回调中可能把当前窗口一并销毁
    const std::weak_ptr<WeakFlag> selfFlag = m_pOwner->GetWeakFlag();
    const HWND hForeground = ::GetForegroundWindow();
    HWND hOwner = ::GetWindow(m_hWnd, GW_OWNER);
    //沿Owner链向上查找，Owner链的最大深度作为保护，避免异常数据导致死循环
    const int32_t kMaxOwnerDepth = 64;
    for (int32_t nDepth = 0; (nDepth < kMaxOwnerDepth) && ::IsWindow(hOwner); ++nDepth) {
        NativeWindow_Windows* pOwnerWindow = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hOwner, GWLP_USERDATA));
        if ((pOwnerWindow != nullptr) &&
            (::GetProp(hOwner, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId()) &&
            ((NativeWindow_Windows*)::GetProp(hOwner, sPropName) == pOwnerWindow) &&
            (pOwnerWindow->m_hWnd == hOwner) &&
            (pOwnerWindow->m_pOwner != nullptr)) {
            //前台窗口属于该Owner(是其自身或被其拥有的窗口)时，该Owner保持激活；
            //否则该Owner确实已不在前台，需要同步切换为非激活状态
            if ((hForeground != hOwner) && !pOwnerWindow->IsOwnedWindow(hForeground)) {
                //祖先窗口的生命周期标志：回调中可能销毁该祖先窗口
                const std::weak_ptr<WeakFlag> ownerFlag = pOwnerWindow->m_pOwner->GetWeakFlag();
                bool bHandled = false;
                pOwnerWindow->m_pOwner->OnNativeActivateMsg(false, NativeMsg(WM_ACTIVATE, WA_INACTIVE, 0), bHandled);
                if (selfFlag.expired() || ownerFlag.expired()) {
                    //回调中窗口被销毁，Owner链已不可靠，停止继续访问
                    return;
                }
            }
        }
        hOwner = ::GetWindow(hOwner, GW_OWNER);
    }
}

void NativeWindow_Windows::SetEnableSnapLayoutMenu(bool bEnable)
{
    m_bSnapLayoutMenu = bEnable;
    m_bSnapLayoutMenuFlag = true;    
}

bool NativeWindow_Windows::IsEnableSnapLayoutMenu() const
{
    //仅Windows11才支持
    static bool bIsWindows11OrGreater = UiIsWindows11OrGreater();
    if (bIsWindows11OrGreater) {
        if (m_bSnapLayoutMenuFlag) {
            //外部设置为准
            return m_bSnapLayoutMenu;
        }
        else if (IsLayeredWindow() || IsSystemShadowEnabled()) {
            return true; //Win11下，如果为分层窗口，或者使用系统阴影时默认开启
        }
    }
    return false;
}

void NativeWindow_Windows::SetEnableSysMenu(bool bEnable)
{
    m_bEnableSysMenu = bEnable;
}

bool NativeWindow_Windows::IsEnableSysMenu() const
{
    return m_bEnableSysMenu;
}

void NativeWindow_Windows::SetImeOpenStatus(bool bOpen)
{
    if (!bOpen) {
        //禁用输入法
        EnableIME(m_hWnd, false);
    }
    else {
        //启用输入法
        EnableIME(m_hWnd, true);
    }
}

void NativeWindow_Windows::EnableIME(HWND hwnd, bool bEnable)
{
    ASSERT(::IsWindow(hwnd));
    if (!::IsWindow(hwnd)) {
        return;
    }
    if (!bEnable) {
        //禁用
        if (m_hImc == nullptr) {
            m_hImc = ::ImmAssociateContext(hwnd, nullptr);
            ASSERT(m_hImc != nullptr);
        }
    }
    else {
        //启用
        if (m_hImc != nullptr) {
            HIMC hImc = ::ImmAssociateContext(hwnd, m_hImc);
            m_hImc = nullptr;
            ASSERT_UNUSED_VARIABLE(hImc == nullptr);
        }
        else {
            //检查输入法是否打开，给出断言
            HIMC hImc = ::ImmGetContext(hwnd);
            ASSERT(hImc != nullptr);
            if (hImc != nullptr) {                
                if (!::ImmGetOpenStatus(hImc)) {
                    ::ImmSetOpenStatus(hImc, TRUE);
                }
                ASSERT(::ImmGetOpenStatus(hImc));
                ::ImmReleaseContext(hwnd, hImc);
            }
        }
    }
}

void NativeWindow_Windows::SetTextInputArea(const UiRect* /*rect*/, int32_t /*nCursor*/)
{
}

void NativeWindow_Windows::SetEnableDragDrop(bool bEnable)
{
    m_bEnableDragDrop = bEnable;
    if (bEnable && IsWindow()) {
        if (m_pWindowDropTarget == nullptr) {
            m_pWindowDropTarget = new WindowDropTarget(this);
            m_pWindowDropTarget->AddRef();
            m_pWindowDropTarget->RegisterDragDrop();
        }
    }
    else {
        if (m_pWindowDropTarget != nullptr) {
            m_pWindowDropTarget->UnregisterDragDrop();
            m_pWindowDropTarget->Release();
            m_pWindowDropTarget = nullptr;
        }
    }
}

bool NativeWindow_Windows::IsEnableDragDrop() const
{
    return m_bEnableDragDrop;
}

Control* NativeWindow_Windows::FindControl(const UiPoint& pt) const
{
    return m_pOwner->OnNativeFindControl(pt);
}


bool NativeWindow_Windows::NeedCenterWindowAfterCreated() const
{
    return m_createParam.m_bCenterWindow;
}

HRESULT NativeWindow_Windows::OnDragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled)
{
    if (pDataObj == nullptr) {
        return S_FALSE;
    }
    ControlDropData_Windows data;
    data.m_pDataObj = pDataObj;
    data.m_grfKeyState = grfKeyState;
    UiPoint ptClient;
    ptClient.x = pt.x;
    ptClient.y = pt.y;
    ScreenToClient(ptClient);
    data.m_ptClientX = ptClient.x;
    data.m_ptClientY = ptClient.y;
    data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
    data.m_hResult = S_OK;
    data.m_bHandled = false;

    m_textList.clear();
    m_fileList.clear();
    //COM 引用计数：保存 IDataObject 指针前必须 AddRef，否则外部释放后会 use-after-free
    if (m_pDataObj != nullptr) {
        m_pDataObj->Release();
        m_pDataObj = nullptr;
    }
    pDataObj->AddRef();
    m_pDataObj = pDataObj;

    ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, m_textList, m_fileList);
    data.m_textList = m_textList;
    data.m_fileList = m_fileList;

    m_pOwner->OnNativeDropEnterMsg(kControlDropTypeWindows, &data);
    bHandled = data.m_bHandled;
    if (pdwEffect != nullptr) {
        *pdwEffect = data.m_dwEffect;
    }
    return data.m_hResult;
}

HRESULT NativeWindow_Windows::OnDragOver(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled)
{
    if ((pDataObj == nullptr) || (m_pDataObj != pDataObj)) {
        return S_FALSE;
    }
    ControlDropData_Windows data;
    data.m_pDataObj = pDataObj;
    data.m_grfKeyState = grfKeyState;
    UiPoint ptClient;
    ptClient.x = pt.x;
    ptClient.y = pt.y;
    ScreenToClient(ptClient);
    data.m_ptClientX = ptClient.x;
    data.m_ptClientY = ptClient.y;
    data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
    data.m_hResult = S_OK;
    data.m_bHandled = false;
    data.m_textList = m_textList;
    data.m_fileList = m_fileList;

    m_pOwner->OnNativeDropOverMsg(kControlDropTypeWindows, &data);
    bHandled = data.m_bHandled;
    if (pdwEffect != nullptr) {
        *pdwEffect = data.m_dwEffect;
    }
    return data.m_hResult;
}

HRESULT NativeWindow_Windows::OnDragLeave()
{
    //COM 引用计数：清理保存的 IDataObject 指针前必须 Release
    if (m_pDataObj != nullptr) {
        m_pDataObj->Release();
        m_pDataObj = nullptr;
    }
    m_textList.clear();
    m_fileList.clear();
    m_pOwner->OnNativeDropLeaveMsg();
    return S_OK;
}

HRESULT NativeWindow_Windows::OnDrop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled)
{
    if ((pDataObj == nullptr) || (m_pDataObj != pDataObj)) {
        return S_FALSE;
    }
    ControlDropData_Windows data;
    data.m_pDataObj = pDataObj;
    data.m_grfKeyState = grfKeyState;
    UiPoint ptClient;
    ptClient.x = pt.x;
    ptClient.y = pt.y;
    ScreenToClient(ptClient);
    data.m_ptClientX = ptClient.x;
    data.m_ptClientY = ptClient.y;
    data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
    data.m_hResult = S_OK;
    data.m_bHandled = false;
    data.m_textList = m_textList;
    data.m_fileList = m_fileList;

    m_pOwner->OnNativeDropMsg(kControlDropTypeWindows, &data);
    bHandled = data.m_bHandled;
    if (pdwEffect != nullptr) {
        *pdwEffect = data.m_dwEffect;
    }

    //COM 引用计数：Drop 完成后不再有 DragLeave 消息，需要在此处释放 IDataObject 引用
    if (m_pDataObj != nullptr) {
        m_pDataObj->Release();
        m_pDataObj = nullptr;
    }
    m_textList.clear();
    m_fileList.clear();
    return data.m_hResult;
}

bool NativeWindow_Windows::IsSystemShadowSupportedBySystem()
{
    return IsDwmCompositionEnabled();
}

bool NativeWindow_Windows::IsSystemShadowSupported() const
{
    if (!IsSystemShadowSupportedBySystem()) {
        return false;
    }
    if (!IsWindow()) {
        //窗口尚未创建：无法判断窗口样式，按系统能力判断，创建后由窗口属性应用流程按实际样式重新推导
        return true;
    }
    if (IsChildWindow()) {
        //子窗口无法使用系统阴影
        return false;
    }
    //DWM 只为含有非客户区边框的窗口绘制阴影：
    //包含 WS_THICKFRAME（可调整边框），或者同时包含 WS_BORDER 和 WS_DLGFRAME（即完整的 WS_CAPTION）时才有阴影
    const LONG_PTR nStyle = ::GetWindowLongPtr(m_hWnd, GWL_STYLE);
    return (((nStyle & WS_THICKFRAME) != 0) || ((nStyle & WS_CAPTION) == WS_CAPTION));
}

bool NativeWindow_Windows::IsSystemShadowEnabled() const
{
    return IsSystemShadowSupported() && (GetSystemShadowType() != NativeWindowShadowType::kShadowSystemDisabled);
}

bool NativeWindow_Windows::SetSystemShadowType(NativeWindowShadowType nativeShadowType)
{
    if (m_systemShadowType == nativeShadowType) {
        return true;
    }
    if (IsChildWindow()) {
        return false;
    }
    if ((nativeShadowType == NativeWindowShadowType::kShadowSystemDefault) ||
        (nativeShadowType == NativeWindowShadowType::kShadowSystemDoNotRound)) {
        //这两个值时，窗口不能是分层窗口，否则会变成无阴影的状态
        ASSERT(!IsLayeredWindow());
    }
    if (ModifyDwmStyle(m_hWnd, nativeShadowType)) {
        m_systemShadowType = nativeShadowType;
        //启用系统阴影时，必须清除RGN，否则显示不正确(由调用方负责处理)
        return true;
    }
    return false;
}

NativeWindowShadowType NativeWindow_Windows::GetSystemShadowType() const
{
    return m_systemShadowType;
}

int32_t NativeWindow_Windows::GetSystemShadowFrameBorderSize() const
{
    if (IsChildWindow() || !IsSystemShadowEnabled() || IsUseSystemCaption()) {
        return 0;
    }
    UINT outThickness = 0;
    GetDwmVisibleFrameBorderThickness(m_hWnd, outThickness);
    return (int32_t)outThickness;
}

} // namespace ui

#endif //DUILIB_BUILD_FOR_WIN
