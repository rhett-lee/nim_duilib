#include "duilib/Utils/TrayIcon.h"

#if defined (DUILIB_BUILD_FOR_WIN) && !defined (DUILIB_BUILD_FOR_SDL)

#include "duilib/Core/Window.h"
#include "duilib/Core/Control.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/FileUtil.h"
#include "duilib/Utils/ApiWrapper_Windows.h"

#include <shellapi.h>
#include <atomic>
#include <string>

namespace ui
{

// 自定义消息ID
#define WM_TRAYICON_MESSAGE (WM_USER + 1024)

namespace
{
/** Shell_NotifyIconGetRect 使用的标识结构（与 NOTIFYICONIDENTIFIER 等价，
*  避免依赖特定版本的Windows SDK）
*/
struct TrayIconIdentifier
{
    DWORD cbSize;
    HWND hWnd;
    UINT uID;
    GUID guidItem;
};

typedef HRESULT(WINAPI* pfnShell_NotifyIconGetRect)(const TrayIconIdentifier* identifier, RECT* iconLocation);
} //namespace

/** 托盘图标的Windows实现
*/
class TrayIconImpl : public TrayIcon
{
public:
    TrayIconImpl();
    virtual ~TrayIconImpl() override;

    /** 初始化托盘图标
    * @param [in] pWindow 关联的窗口指针
    * @param [in] iconFilePath 图标文件路径（支持ico格式）
    * @param [in] tooltip 托盘提示文本
    * @return 初始化成功返回true，失败返回false
    */
    bool Initialize(const Window* pWindow, const DString& iconFilePath, const DString& tooltip);

public:
    virtual bool SetIcon(const Window* pWindow, const DString& iconFilePath) override;
    virtual bool SetTooltip(const DString& tooltip) override;
    virtual bool ShowBalloon(const DString& title, const DString& content, uint32_t timeoutMs = 3000) override;
    virtual bool Hide() override;
    virtual bool Show() override;
    virtual bool IsTrayVisible() const override;

    /** 获取托盘图标在屏幕上的矩形
    */
    virtual bool GetTrayRect(UiRect& rect) const override;
    virtual bool Remove() override;
    virtual void* GetTrayHandle() const override;

private:
    /** 加载图标
    * @param [in] iconFilePath 图标文件路径
    * @param [out] bIconOwned 返回图标是否由调用方创建（需要调用DestroyIcon释放）
    * @return 图标句柄，失败返回nullptr
    */
    HICON LoadIconFromFile(const Window* pWindow, const DString& iconFilePath, bool& bIconOwned);

    /** 从文件数据加载图标
    * @param [in] fileData 文件数据
    * @param [in] iconFilePath 文件路径
    * @param [out] bIconOwned 返回图标是否由调用方创建（需要调用DestroyIcon释放）
    * @return 图标句柄，失败返回nullptr
    */
    HICON LoadIconFromFileData(const std::vector<uint8_t>& fileData, const DString& iconFilePath, bool& bIconOwned);

    /** 销毁当前图标（仅销毁自己创建的图标，共享图标不销毁）
    */
    void DestroyCurrentIcon();

    /** 获取托盘图标在屏幕上的矩形
    * @param [out] rc 返回托盘图标的屏幕矩形
    * @return 成功返回true，失败返回false
    */
    bool GetTrayIconRect(RECT& rc) const;

    /** 更新托盘图标
    * @param [in] dwMessage 消息类型（NIM_ADD, NIM_MODIFY, NIM_DELETE）
    * @return 成功返回true，失败返回false
    */
    bool UpdateTrayIcon(DWORD dwMessage);

    /** 窗口过程函数，用于接收托盘图标消息
    */
    static LRESULT CALLBACK TrayIconWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

private:
    /** 消息窗口句柄
    */
    HWND m_hWnd;

    /** 托盘图标ID
    */
    UINT m_uID;

    /** 图标句柄
    */
    HICON m_hIcon;

    /** 图标句柄是否由本对象创建（需要调用DestroyIcon释放）
    */
    bool m_bIconOwned;

    /** 提示文本
    */
    DString m_tooltip;

    /** 是否隐藏
    */
    bool m_bHidden;

    /** 是否已移除（Remove后对象不可再使用）
    */
    bool m_bRemoved;

    /** 鼠标按钮按下标记
    */
    bool m_bLeftButtonDown;
    bool m_bRightButtonDown;
    bool m_bMiddleButtonDown;

    /** 下一个可用的托盘图标ID（多线程安全）
    */
    static std::atomic<UINT> m_nextID;

    /** TaskbarCreated消息ID（Explorer重启后需要重新添加托盘图标）
    */
    static UINT m_taskbarCreatedMsg;
};

std::atomic<UINT> TrayIconImpl::m_nextID = 1;
UINT TrayIconImpl::m_taskbarCreatedMsg = 0;

TrayIconImpl::TrayIconImpl() :
    m_hWnd(nullptr),
    m_uID(0),
    m_hIcon(nullptr),
    m_bIconOwned(false),
    m_bHidden(false),
    m_bRemoved(false),
    m_bLeftButtonDown(false),
    m_bRightButtonDown(false),
    m_bMiddleButtonDown(false)
{
}

TrayIconImpl::~TrayIconImpl()
{
    Remove();
    if (m_hWnd != nullptr) {
        ::DestroyWindow(m_hWnd);
        m_hWnd = nullptr;
    }
}

//窗口类的名称（包含模块句柄，避免与同进程其他模块的窗口类冲突）
static const DString& GetTrayMessageWindowClass(HINSTANCE hInstance)
{
    static const DString s_trayWindowClassName = [hInstance]() {
        DString className = _T("DuiLibTrayIconWnd_");
        className += std::to_wstring(reinterpret_cast<uintptr_t>(hInstance));
        return className;
        }();
    return s_trayWindowClassName;
}

bool TrayIconImpl::Initialize(const Window* pWindow, const DString& iconFilePath, const DString& tooltip)
{
    // 创建一个隐藏的消息窗口用于接收托盘消息
    HINSTANCE hInstance = (HINSTANCE)GlobalManager::Instance().GetPlatformData();
    if (hInstance == nullptr) {
        hInstance = ::GetModuleHandle(nullptr);
    }
    const DString& windowClassName = GetTrayMessageWindowClass(hInstance);
    
    // 注册窗口类
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = TrayIconWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = windowClassName.c_str();
    ATOM ret = ::RegisterClassEx(&wc);
    ASSERT_UNUSED_VARIABLE(ret != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS);

    //在模块退出时，注销该ATOM
    static bool bAddAtExitFunction = false;
    if (!bAddAtExitFunction) {
        bAddAtExitFunction = true;
        GlobalManager::Instance().AddAtExitFunction([hInstance, windowClassName]() {
            ::UnregisterClass(windowClassName.c_str(), hInstance);
            });
    }

    //注册TaskbarCreated消息：Explorer重启后需要重新添加托盘图标
    if (m_taskbarCreatedMsg == 0) {
        m_taskbarCreatedMsg = ::RegisterWindowMessage(_T("TaskbarCreated"));
    }

    //注意：不能使用HWND_MESSAGE创建消息窗口，消息窗口收不到TaskbarCreated广播消息；
    //这里创建一个不可见的顶层窗口（无WS_VISIBLE，尺寸为0），用于接收托盘消息
    m_hWnd = ::CreateWindowEx(0, windowClassName.c_str(), _T(""), WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr);
    if (m_hWnd == nullptr) {
        return false;
    }

    // 将this指针设置到窗口属性中
    ::SetProp(m_hWnd, _T("TrayIconImpl"), this);

    m_uID = m_nextID.fetch_add(1);
    m_tooltip = tooltip;
    m_bHidden = false;
    m_bRemoved = false;

    // 加载图标
    m_hIcon = LoadIconFromFile(pWindow, iconFilePath, m_bIconOwned);
    if (m_hIcon == nullptr) {
        // 使用默认图标（共享图标，不需要销毁）
        m_hIcon = ::LoadIcon(nullptr, IDI_APPLICATION);
        m_bIconOwned = false;
    }

    // 添加托盘图标
    return UpdateTrayIcon(NIM_ADD);
}

HICON TrayIconImpl::LoadIconFromFile(const Window* pWindow, const DString& iconFilePath, bool& bIconOwned)
{
    bIconOwned = false;
    if (iconFilePath.empty()) {
        return nullptr;
    }

    FilePath windowResPath;
    FilePath windowXmlPath;
    if (pWindow != nullptr) {
        windowResPath = pWindow->GetResourcePath();
        windowXmlPath = pWindow->GetXmlPath();
    }
    FilePath iconFullPath = GlobalManager::Instance().GetExistsResFullPath(windowResPath, windowXmlPath, FilePath(iconFilePath));
    ASSERT(!iconFullPath.IsEmpty());
    if (iconFullPath.IsEmpty()) {
        return nullptr;
    }

    std::vector<uint8_t> fileData;
    if (GlobalManager::Instance().Zip().IsUseZip() &&
        GlobalManager::Instance().Zip().IsZipResExist(iconFullPath)) {
        //使用压缩包        
        GlobalManager::Instance().Zip().GetZipData(iconFullPath, fileData);
        return LoadIconFromFileData(fileData, iconFullPath.ToString(), bIconOwned);
    }
    else {
        //使用本地文件
        ASSERT(iconFullPath.IsExistsFile());
        if (!iconFullPath.IsExistsFile()) {
            return nullptr;
        }
        //注意：使用不带A/W后缀的Win32接口，路径按编译模式转换为该接口期望的编码；
        //加载失败时再读取文件数据，从内存加载图标作为兜底
        //注意：带LR_SHARED加载的是共享图标，不能调用DestroyIcon销毁
        StringConvert::DWindowText iconFilePathT = StringConvert::ToWindowText(iconFullPath.ToString());
        HICON hIcon = static_cast<HICON>(::LoadImage(nullptr, iconFilePathT.c_str(),
                                                     IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE | LR_SHARED));
        if (hIcon != nullptr) {
            bIconOwned = false;
            return hIcon;
        }
        FileUtil::ReadFileData(iconFullPath, fileData);
        return LoadIconFromFileData(fileData, iconFullPath.ToString(), bIconOwned);
    }
}

HICON TrayIconImpl::LoadIconFromFileData(const std::vector<uint8_t>& fileData, const DString& iconFilePath, bool& bIconOwned)
{
    bIconOwned = false;
    uint32_t uDpiScaleFactor = ui::GlobalManager::Instance().Dpi().GetDisplayScaleFactor();
    HICON hSmallIcon = nullptr;
    CreateIconsFromData(fileData, iconFilePath, uDpiScaleFactor, nullptr, &hSmallIcon);
    if (hSmallIcon != nullptr) {
        //该图标由CreateIconsFromData创建，需要调用DestroyIcon释放
        bIconOwned = true;
    }
    return hSmallIcon;
}

void TrayIconImpl::DestroyCurrentIcon()
{
    if ((m_hIcon != nullptr) && m_bIconOwned) {
        ::DestroyIcon(m_hIcon);
    }
    m_hIcon = nullptr;
    m_bIconOwned = false;
}

bool TrayIconImpl::UpdateTrayIcon(DWORD dwMessage)
{
    if (m_hWnd == nullptr) {
        return false;
    }

    NOTIFYICONDATA nid = { 0 };
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = m_hWnd;
    nid.uID = m_uID;
    nid.uFlags = NIF_MESSAGE;
    nid.uCallbackMessage = WM_TRAYICON_MESSAGE;

    if (dwMessage == NIM_ADD || dwMessage == NIM_MODIFY) {
        if (m_hIcon != nullptr) {
            nid.uFlags |= NIF_ICON;
            nid.hIcon = m_hIcon;
        }
        if (!m_tooltip.empty()) {
            nid.uFlags |= NIF_TIP;
            StringUtil::StringCopy(nid.szTip, _countof(nid.szTip), StringConvert::ToWindowText(m_tooltip).c_str());
        }
    }

    BOOL result = ::Shell_NotifyIcon(dwMessage, &nid);
    if (!result && dwMessage == NIM_ADD) {
        // 如果添加失败，尝试先删除再添加
        ::Shell_NotifyIcon(NIM_DELETE, &nid);
        result = ::Shell_NotifyIcon(NIM_ADD, &nid);
    }
    if (result && (dwMessage == NIM_ADD)) {
        //固定使用经典回调语义（NOTIFYICON_VERSION = 3）：
        //继续使用WM_LBUTTONUP/WM_RBUTTONUP、双击和WM_MOUSEMOVE等消息
        nid.uVersion = NOTIFYICON_VERSION;
        ::Shell_NotifyIcon(NIM_SETVERSION, &nid);
    }
    return result == TRUE;
}

bool TrayIconImpl::GetTrayIconRect(RECT& rc) const
{
    rc = { 0 };
    if (m_hWnd == nullptr) {
        return false;
    }
    HMODULE hShell32 = ::GetModuleHandle(_T("shell32.dll"));
    if (hShell32 == nullptr) {
        return false;
    }
    pfnShell_NotifyIconGetRect pfnGetRect = reinterpret_cast<pfnShell_NotifyIconGetRect>(
        ::GetProcAddress(hShell32, "Shell_NotifyIconGetRect"));
    if (pfnGetRect == nullptr) {
        return false;
    }
    TrayIconIdentifier identifier = { 0 };
    identifier.cbSize = sizeof(identifier);
    identifier.hWnd = m_hWnd;
    identifier.uID = m_uID;
    RECT rect = { 0 };
    if (FAILED(pfnGetRect(&identifier, &rect))) {
        return false;
    }
    rc = rect;
    return true;
}

bool TrayIconImpl::SetIcon(const Window* pWindow, const DString& iconFilePath)
{
    if (m_bRemoved) {
        return false;
    }
    DestroyCurrentIcon();

    m_hIcon = LoadIconFromFile(pWindow, iconFilePath, m_bIconOwned);
    if (m_hIcon == nullptr) {
        // 使用默认图标（共享图标，不需要销毁）
        m_hIcon = ::LoadIcon(nullptr, IDI_APPLICATION);
        m_bIconOwned = false;
    }
    if (m_bHidden) {
        //托盘已隐藏：仅更新缓存的图标，重新显示后生效
        return true;
    }
    return UpdateTrayIcon(NIM_MODIFY);
}

bool TrayIconImpl::SetTooltip(const DString& tooltip)
{
    if (m_bRemoved) {
        return false;
    }
    m_tooltip = tooltip;
    if (m_bHidden) {
        //托盘已隐藏：仅更新缓存的提示文本，重新显示后生效
        return true;
    }
    return UpdateTrayIcon(NIM_MODIFY);
}

bool TrayIconImpl::ShowBalloon(const DString& title, const DString& content, uint32_t timeoutMs)
{
    if (m_bRemoved || (m_hWnd == nullptr) || m_bHidden) {
        return false;
    }

    NOTIFYICONDATA nid = { 0 };
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = m_hWnd;
    nid.uID = m_uID;
    nid.uFlags = NIF_INFO;
    nid.uTimeout = timeoutMs;
    nid.dwInfoFlags = NIIF_INFO;

    if (!title.empty()) {
        StringUtil::StringCopy(nid.szInfoTitle, _countof(nid.szInfoTitle), StringConvert::ToWindowText(title).c_str());
    }
    if (!content.empty()) {
        StringUtil::StringCopy(nid.szInfo, _countof(nid.szInfo), StringConvert::ToWindowText(content).c_str());
    }

    return ::Shell_NotifyIcon(NIM_MODIFY, &nid) == TRUE;
}

bool TrayIconImpl::Hide()
{
    if (m_bRemoved) {
        return false;
    }
    if (m_bHidden) {
        return true;
    }
    if (!UpdateTrayIcon(NIM_DELETE)) {
        return false;
    }
    m_bHidden = true;
    return true;
}

bool TrayIconImpl::Show()
{
    if (m_bRemoved) {
        return false;
    }
    if (!m_bHidden) {
        return true;
    }
    if (!UpdateTrayIcon(NIM_ADD)) {
        return false;
    }
    m_bHidden = false;
    return true;
}

bool TrayIconImpl::IsTrayVisible() const
{
    return !m_bRemoved && (m_hWnd != nullptr) && !m_bHidden;
}

bool TrayIconImpl::GetTrayRect(UiRect& rect) const
{
    rect.Clear();
    if (m_bRemoved || m_bHidden) {
        return false;
    }
    RECT rc = { 0 };
    if (!GetTrayIconRect(rc)) {
        return false;
    }
    rect.left = rc.left;
    rect.top = rc.top;
    rect.right = rc.right;
    rect.bottom = rc.bottom;
    return true;
}

bool TrayIconImpl::Remove()
{
    if (m_bRemoved) {
        return true;
    }
    DestroyCurrentIcon();
    bool result = UpdateTrayIcon(NIM_DELETE);
    m_bHidden = true;
    m_bRemoved = true;
    return result;
}

void* TrayIconImpl::GetTrayHandle() const
{
    if (m_bRemoved) {
        return nullptr;
    }
    return (void*)m_hWnd;
}

LRESULT CALLBACK TrayIconImpl::TrayIconWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    TrayIconImpl* pTrayIcon = reinterpret_cast<TrayIconImpl*>(::GetProp(hWnd, _T("TrayIconImpl")));
    if (pTrayIcon == nullptr) {
        return ::DefWindowProc(hWnd, uMsg, wParam, lParam);
    }

    //Explorer重启后，需要重新添加托盘图标
    if ((m_taskbarCreatedMsg != 0) && (uMsg == m_taskbarCreatedMsg)) {
        if (!pTrayIcon->m_bHidden) {
            pTrayIcon->UpdateTrayIcon(NIM_ADD);
        }
        return 0;
    }

    if (uMsg == WM_TRAYICON_MESSAGE) {
        UINT uMouseMsg = LOWORD(lParam);
        POINT pt = { 0 };
        ::GetCursorPos(&pt);

        if (uMouseMsg != WM_MOUSEMOVE) {
            //鼠标点击时，光标通常位于托盘图标上；
            //如果不在图标范围内（通常是键盘激活），改用托盘图标位置，避免菜单弹在鼠标当前位置
            RECT rc = { 0 };
            if (pTrayIcon->GetTrayIconRect(rc) &&
                ((pt.x < rc.left) || (pt.x >= rc.right) || (pt.y < rc.top) || (pt.y >= rc.bottom))) {
                pt.x = rc.left;
                pt.y = rc.bottom;
            }
        }

        switch (uMouseMsg) {
        case WM_LBUTTONDOWN:
            // 左键按下，标记状态
            pTrayIcon->m_bLeftButtonDown = true;
            break;
        case WM_LBUTTONUP:
            // 左键弹起，检测是否有按下标记
            if (pTrayIcon->m_bLeftButtonDown) {
                pTrayIcon->m_bLeftButtonDown = false;
                pTrayIcon->NotifyMessage(TrayIconMessageType::kLeftClick, pt.x, pt.y);
            }
            break;
        case WM_LBUTTONDBLCLK:
            // 双击事件（双击时不会收到第二个DOWN消息，直接收到DBLCLK）
            pTrayIcon->m_bLeftButtonDown = false;
            pTrayIcon->NotifyMessage(TrayIconMessageType::kLeftDoubleClick, pt.x, pt.y);
            break;
        case WM_RBUTTONDOWN:
            // 右键按下，标记状态
            pTrayIcon->m_bRightButtonDown = true;
            break;
        case WM_RBUTTONUP:
            // 右键弹起，检测是否有按下标记
            if (pTrayIcon->m_bRightButtonDown) {
                pTrayIcon->m_bRightButtonDown = false;
                pTrayIcon->NotifyMessage(TrayIconMessageType::kRightClick, pt.x, pt.y);
            }
            break;
        case WM_RBUTTONDBLCLK:
            pTrayIcon->m_bRightButtonDown = false;
            pTrayIcon->NotifyMessage(TrayIconMessageType::kRightDoubleClick, pt.x, pt.y);
            break;
        case WM_MBUTTONDOWN:
            // 中键按下，标记状态
            pTrayIcon->m_bMiddleButtonDown = true;
            break;
        case WM_MBUTTONUP:
            // 中键弹起，检测是否有按下标记
            if (pTrayIcon->m_bMiddleButtonDown) {
                pTrayIcon->m_bMiddleButtonDown = false;
                pTrayIcon->NotifyMessage(TrayIconMessageType::kMiddleClick, pt.x, pt.y);
            }
            break;
        case NIN_BALLOONUSERCLICK:
            pTrayIcon->NotifyMessage(TrayIconMessageType::kShowBalloon, pt.x, pt.y);
            break;
        case WM_MOUSEMOVE:
            pTrayIcon->NotifyMessage(TrayIconMessageType::kMouseMove, pt.x, pt.y);
            break;
        default:
            // 其他消息，不处理
            break;
        }
        return 0;
    }

    return ::DefWindowProc(hWnd, uMsg, wParam, lParam);
}

// TrayIcon 基类的Create函数，Windows平台实现
std::unique_ptr<TrayIcon> TrayIcon::Create(const Window* pWindow, const DString& iconFilePath, const DString& tooltip)
{
    std::unique_ptr<TrayIconImpl> pTrayIcon = std::make_unique<TrayIconImpl>();
    if (pTrayIcon->Initialize(pWindow, iconFilePath, tooltip)) {
        return pTrayIcon;
    }
    return nullptr;
}

} //namespace ui

#endif //DUILIB_BUILD_FOR_WIN
