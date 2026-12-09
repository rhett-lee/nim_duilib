#include "duilib/Utils/TrayIcon.h"

#ifdef DUILIB_BUILD_FOR_SDL

#include "duilib/Core/Window.h"
#include "duilib/Core/Control.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Core/MessageLoop_SDL.h"
#include "duilib/Utils/SystemNotification.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/FileUtil.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_tray.h>

namespace ui
{

/** 托盘图标的SDL实现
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
    struct TraySurfaceData
    {
        /** 当前图标表面
        */
        SDL_Surface* m_pIconSurface = nullptr;

        /** 当前图标表面关联的数据
        */
        std::shared_ptr<IBitmap> m_pBitmap;

        /** 清理资源
        */
        void Clear()
        {
            if (m_pIconSurface != nullptr) {
                SDL_DestroySurface(m_pIconSurface);
                m_pIconSurface = nullptr;
            }
            m_pBitmap.reset();
        }
    };

    /** 从文件加载图标为SDL_Surface
    * @param [in] pWindow 关联的窗口
    * @param [in] iconFilePath 图标文件路径
    */
    TraySurfaceData LoadSDLSurfaceFromFile(const Window* pWindow, const DString& iconFilePath);

    /** 从文件数据加载图标为SDL_Surface
    * @param [in] fileData 文件数据
    * @param [in] iconFilePath 文件路径
    */
    TraySurfaceData LoadSDLSurfaceFromFileData(const std::vector<uint8_t>& fileData, const DString& iconFilePath);

    /** 鼠标点击回调事件(左键，右键，中键点击)
    * @param [in] position 鼠标点击位置（屏幕坐标），可能为nullptr
    */
    static void SDLCALL OnSDLTrayLeftClickCallback(void* userdata, SDL_Tray* tray, const SDL_FPoint* position);
    static void SDLCALL OnSDLTrayRightClickCallback(void* userdata, SDL_Tray* tray, const SDL_FPoint* position);
    static void SDLCALL OnSDLTrayMiddleClickCallback(void* userdata, SDL_Tray* tray, const SDL_FPoint* position);

    /** 鼠标点击回调事件(左键，右键，中键点击)
    * @param [in] position 鼠标点击位置（屏幕坐标），可能为nullptr
    */
    void OnTrayLeftClickCallback(SDL_Tray* tray, const SDL_FPoint* position);
    void OnTrayRightClickCallback(SDL_Tray* tray, const SDL_FPoint* position);
    void OnTrayMiddleClickCallback(SDL_Tray* tray, const SDL_FPoint* position);

    /** 获取当前鼠标位置(屏幕坐标)
    */
    void GetMousePosition(int32_t& x, int32_t& y);

private:
    /** SDL托盘对象指针
    */
    SDL_Tray* m_sdlTray;

    /** 当前图标表面
    */
    TraySurfaceData m_iconSurface;

    /** 提示文本
    */
    DString m_tooltip;

    /** 当前托盘气泡对应的系统通知ID（0表示没有气泡通知）
    */
    uint32_t m_balloonNotificationId;

    /** 是否隐藏
    */
    bool m_bHidden;

    /** 是否已移除（Remove后对象不可再使用）
    */
    bool m_bRemoved;
};

TrayIconImpl::TrayIconImpl() :
    m_sdlTray(nullptr),
    m_balloonNotificationId(0),
    m_bHidden(false),
    m_bRemoved(false)
{
}

TrayIconImpl::~TrayIconImpl()
{
    Remove();
}

bool TrayIconImpl::Initialize(const Window* pWindow, const DString& iconFilePath, const DString& tooltip)
{
    m_tooltip = tooltip;
    m_bHidden = false;
    m_bRemoved = false;

    // 加载图标
    m_iconSurface = LoadSDLSurfaceFromFile(pWindow, iconFilePath);

    // 创建SDL托盘图标
    return Show();
}

TrayIconImpl::TraySurfaceData TrayIconImpl::LoadSDLSurfaceFromFile(const Window* pWindow, const DString& iconFilePath)
{
    if (iconFilePath.empty()) {
        return TraySurfaceData();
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
        return TraySurfaceData();
    }

    std::vector<uint8_t> fileData;
    if (GlobalManager::Instance().Zip().IsUseZip() &&
        GlobalManager::Instance().Zip().IsZipResExist(iconFullPath)) {
        //使用压缩包        
        GlobalManager::Instance().Zip().GetZipData(iconFullPath, fileData);
    }
    else {
        //使用本地文件
        ASSERT(iconFullPath.IsExistsFile());
        if (iconFullPath.IsExistsFile()) {
            FileUtil::ReadFileData(iconFullPath, fileData);
        }
    }
    return LoadSDLSurfaceFromFileData(fileData, iconFullPath.ToString());
}

TrayIconImpl::TraySurfaceData TrayIconImpl::LoadSDLSurfaceFromFileData(const std::vector<uint8_t>& fileData, const DString& iconFilePath)
{
    ASSERT(!fileData.empty());
    if (fileData.empty()) {
        return TraySurfaceData();
    }

    ImageDecoderFactory& imageDecoders = GlobalManager::Instance().ImageDecoders();
    float fImageSizeScale = GlobalManager::Instance().Dpi().GetDisplayScale();
    ImageDecodeParam decodeParam;
    decodeParam.m_imageFilePath = iconFilePath;
    decodeParam.m_fImageSizeScale = fImageSizeScale;
    decodeParam.m_pFileData = std::make_shared<std::vector<uint8_t>>(fileData);
    decodeParam.m_loadLimits = GlobalManager::Instance().GetImageLoadLimits(); //图片加载限制（防止图片解压炸弹）
    decodeParam.m_rcMaxDestRectSize.cx = (int32_t)std::round(32 * fImageSizeScale);
    decodeParam.m_rcMaxDestRectSize.cy = decodeParam.m_rcMaxDestRectSize.cx;
    std::shared_ptr<IBitmap> pBitmap = imageDecoders.DecodeImageData(decodeParam);
    if (pBitmap == nullptr) {
        return TraySurfaceData();
    }
    uint32_t nWidth = pBitmap->GetWidth();
    uint32_t nHeight = pBitmap->GetHeight();
    if ((nWidth < 1) || (nHeight < 1)) {
        return TraySurfaceData();
    }

    const void* pPixelBits = pBitmap->GetPixelBits();
    ASSERT(pPixelBits != nullptr);
    if (pPixelBits == nullptr) {
        return TraySurfaceData();
    }

#ifdef DUILIB_BUILD_FOR_WIN
    SDL_PixelFormat format = SDL_PIXELFORMAT_BGRA32;
#else
    SDL_PixelFormat format = SDL_PIXELFORMAT_RGBA32;
#endif
    SDL_Surface* iconSurface = SDL_CreateSurfaceFrom(pBitmap->GetWidth(), pBitmap->GetHeight(), format, (void*)pPixelBits, pBitmap->GetWidth() * sizeof(uint32_t));
    ASSERT(iconSurface != nullptr);
    TraySurfaceData surfaceData;
    surfaceData.m_pIconSurface = iconSurface;
    surfaceData.m_pBitmap = pBitmap;
    return surfaceData;
}

bool TrayIconImpl::SetIcon(const Window* pWindow, const DString& iconFilePath)
{
    if (m_bRemoved || (m_sdlTray == nullptr)) {
        return false;
    }

    // 释放旧图标
    m_iconSurface.Clear();

    // 加载新图标
    m_iconSurface = LoadSDLSurfaceFromFile(pWindow, iconFilePath);

    // 设置托盘图标
    SDL_SetTrayIcon(m_sdlTray, m_iconSurface.m_pIconSurface);
    return true;
}

bool TrayIconImpl::SetTooltip(const DString& tooltip)
{
    if (m_bRemoved || (m_sdlTray == nullptr)) {
        return false;
    }

    m_tooltip = tooltip;
    std::string tooltipUTF8 = StringConvert::TToUTF8(tooltip);
    SDL_SetTrayTooltip(m_sdlTray, tooltipUTF8.c_str());
    return true;
}

bool TrayIconImpl::ShowBalloon(const DString& title, const DString& content, uint32_t timeoutMs)
{
    if (m_bRemoved) {
        return false;
    }
    //先移除上一个尚未消失的气泡通知，避免通知堆积
    if (m_balloonNotificationId != 0) {
        SystemNotification::Remove(m_balloonNotificationId);
        m_balloonNotificationId = 0;
    }

    //通过系统通知实现气泡提示（由 SystemNotification 统一记录通知ID，进程退出时可自动移除）：
    //1. Windows 10+：系统Toast通知；
    //2. macOS 10.14+：UNUserNotificationCenter，要求程序运行在*.app包内，否则SDK返回失败；
    //3. Linux/FreeBSD：org.freedesktop.Notifications（D-Bus），需要系统有通知守护进程。
    //注意：通知的显示时长由系统策略决定，SDL未提供超时参数，timeoutMs 对SDL实现不生效。
    m_balloonNotificationId = SystemNotification::Show(title, content,
                                                       SystemNotificationPriority::kNormal, timeoutMs);
    return m_balloonNotificationId != 0;
}

bool TrayIconImpl::Hide()
{
    if (m_bRemoved) {
        return false;
    }
    //隐藏托盘时同时移除尚未消失的气泡通知
    if (m_balloonNotificationId != 0) {
        SystemNotification::Remove(m_balloonNotificationId);
        m_balloonNotificationId = 0;
    }
    if (m_sdlTray == nullptr) {
        //托盘未创建：没有可隐藏的对象
        m_bHidden = true;
        return true;
    }
    //使用SDL的可见性接口隐藏托盘，避免销毁托盘导致SDL的"销毁最后一个托盘"逻辑触发退出消息
    if (!SDL_SetTrayVisible(m_sdlTray, false)) {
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
    if (m_sdlTray != nullptr) {
        //托盘已创建：直接设置为可见状态
        if (!SDL_SetTrayVisible(m_sdlTray, true)) {
            return false;
        }
    }
    else {
        //创建托盘图标
        std::string tooltipUTF8 = StringConvert::TToUTF8(m_tooltip);

        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_TRAY_CREATE_ICON_POINTER, m_iconSurface.m_pIconSurface);
        SDL_SetStringProperty(props, SDL_PROP_TRAY_CREATE_TOOLTIP_STRING, tooltipUTF8.c_str());
        SDL_SetPointerProperty(props, SDL_PROP_TRAY_CREATE_USERDATA_POINTER, this);
        SDL_SetPointerProperty(props, SDL_PROP_TRAY_CREATE_ACTIVATE_CALLBACK_POINTER, (void*)&TrayIconImpl::OnSDLTrayLeftClickCallback);
        SDL_SetPointerProperty(props, SDL_PROP_TRAY_CREATE_CONTEXT_MENU_CALLBACK_POINTER, (void*)&TrayIconImpl::OnSDLTrayRightClickCallback);
        SDL_SetPointerProperty(props, SDL_PROP_TRAY_CREATE_SECONDARY_ACTIVATE_CALLBACK_POINTER, (void*)&TrayIconImpl::OnSDLTrayMiddleClickCallback);
        m_sdlTray = SDL_CreateTrayWithProperties(props);
        SDL_DestroyProperties(props);
        if (m_sdlTray == nullptr) {
            return false;
        }
        //记录已创建过托盘图标：Linux/FreeBSD 退出时需要据此规避 SDL 的 D-Bus 清理崩溃
        MessageLoop_SDL::SetTrayIconCreated();
    }
    m_bHidden = false;
    return true;
}

bool TrayIconImpl::IsTrayVisible() const
{
    return !m_bRemoved && (m_sdlTray != nullptr) && SDL_GetTrayVisible(m_sdlTray);
}

bool TrayIconImpl::GetTrayRect(UiRect& rect) const
{
    rect.Clear();
    if (m_bRemoved || (m_sdlTray == nullptr)) {
        return false;
    }
    SDL_Rect rc = { 0, 0, 0, 0 };
    if (!SDL_GetTrayIconRect(m_sdlTray, &rc)) {
        return false;
    }
    rect.left = rc.x;
    rect.top = rc.y;
    rect.right = rc.x + rc.w;
    rect.bottom = rc.y + rc.h;
    return true;
}

bool TrayIconImpl::Remove()
{
    if (m_bRemoved) {
        return true;
    }
    //先移除托盘气泡对应的系统通知，避免托盘销毁后通知残留
    if (m_balloonNotificationId != 0) {
        SystemNotification::Remove(m_balloonNotificationId);
        m_balloonNotificationId = 0;
    }
    if (m_sdlTray != nullptr) {
        SDL_DestroyTray(m_sdlTray);
        m_sdlTray = nullptr;
    }
    m_iconSurface.Clear();
    m_bHidden = true;
    m_bRemoved = true;
    return true;
}

void* TrayIconImpl::GetTrayHandle() const
{
    if (m_bRemoved) {
        return nullptr;
    }
    return (void*)m_sdlTray;
}

void TrayIconImpl::GetMousePosition(int32_t& x, int32_t& y)
{
    float fx = 0.0f;
    float fy = 0.0f;
    SDL_GetGlobalMouseState(&fx, &fy);
    x = static_cast<int32_t>(fx);
    y = static_cast<int32_t>(fy);
}

void SDLCALL TrayIconImpl::OnSDLTrayLeftClickCallback(void* userdata, SDL_Tray* tray, const SDL_FPoint* position)
{
    TrayIconImpl* pThis = (TrayIconImpl*)userdata;
    if (pThis != nullptr) {
        pThis->OnTrayLeftClickCallback(tray, position);
    }
}

void SDLCALL TrayIconImpl::OnSDLTrayRightClickCallback(void* userdata, SDL_Tray* tray, const SDL_FPoint* position)
{
    TrayIconImpl* pThis = (TrayIconImpl*)userdata;
    if (pThis != nullptr) {
        pThis->OnTrayRightClickCallback(tray, position);
    }
}

void SDLCALL TrayIconImpl::OnSDLTrayMiddleClickCallback(void* userdata, SDL_Tray* tray, const SDL_FPoint* position)
{
    TrayIconImpl* pThis = (TrayIconImpl*)userdata;
    if (pThis != nullptr) {
        pThis->OnTrayMiddleClickCallback(tray, position);
    }
}

void TrayIconImpl::OnTrayLeftClickCallback(SDL_Tray* tray, const SDL_FPoint* position)
{
    ASSERT(tray == m_sdlTray);
    if (tray == m_sdlTray) {
        int32_t x = 0;
        int32_t y = 0;
        if (position != nullptr) {
            x = static_cast<int32_t>(position->x);
            y = static_cast<int32_t>(position->y);
        }
        else {
            GetMousePosition(x, y);
        }
        NotifyMessage(TrayIconMessageType::kLeftClick, x, y);
    }
}

void TrayIconImpl::OnTrayRightClickCallback(SDL_Tray* tray, const SDL_FPoint* position)
{
    ASSERT(tray == m_sdlTray);
    if (tray == m_sdlTray) {
        int32_t x = 0;
        int32_t y = 0;
        if (position != nullptr) {
            x = static_cast<int32_t>(position->x);
            y = static_cast<int32_t>(position->y);
        }
        else {
            GetMousePosition(x, y);
        }
        NotifyMessage(TrayIconMessageType::kRightClick, x, y);
    }
}

void TrayIconImpl::OnTrayMiddleClickCallback(SDL_Tray* tray, const SDL_FPoint* position)
{
    ASSERT(tray == m_sdlTray);
    if (tray == m_sdlTray) {
        int32_t x = 0;
        int32_t y = 0;
        if (position != nullptr) {
            x = static_cast<int32_t>(position->x);
            y = static_cast<int32_t>(position->y);
        }
        else {
            GetMousePosition(x, y);
        }
        NotifyMessage(TrayIconMessageType::kMiddleClick, x, y);
    }
}

// TrayIcon 基类的Create函数，SDL平台实现
std::unique_ptr<TrayIcon> TrayIcon::Create(const Window* pWindow, const DString& iconFilePath, const DString& tooltip)
{
    ASSERT(SDL_IsMainThread());
    std::unique_ptr<TrayIconImpl> pTrayIcon = std::make_unique<TrayIconImpl>();
    if (pTrayIcon->Initialize(pWindow, iconFilePath, tooltip)) {
        return pTrayIcon;
    }
    return nullptr;
}

} //namespace ui

#endif // DUILIB_BUILD_FOR_SDL
