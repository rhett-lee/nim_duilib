#ifndef UI_CORE_SHADOW_H_
#define UI_CORE_SHADOW_H_

#include "duilib/Core/UiSize.h"
#include "duilib/Core/UiRect.h"
#include "duilib/Core/Box.h"
#include "duilib/Core/ControlPtrT.h"

namespace ui 
{

class Box;
class Control;
class Window;
class DpiManager;

/** 阴影类型
*/
enum class ShadowType
{
    kShadowDefault       = 0,    //默认阴影（未设置时，默认使用此值）
    kShadowBig           = 1,    //大阴影，直角（适合普通窗口）
    kShadowBigRound      = 2,    //大阴影，圆角（适合普通窗口）
    kShadowSmall         = 3,    //小阴影，直角（适合普通窗口）
    kShadowSmallRound    = 4,    //小阴影，圆角（适合普通窗口）
    kShadowMenu          = 5,    //小阴影，直角（适合弹出式窗口，比如菜单等）
    kShadowMenuRound     = 6,    //小阴影，圆角（适合弹出式窗口，比如菜单等）
    kShadowNone          = 7,    //无阴影，有边框，直角
    kShadowNoneRound     = 8,    //无阴影，有边框，圆角
    kShadowCustom        = 9,    //用户自定义阴影（设置时会清除默认的阴影属性，后续需要调用SetShadowImage,SetShadowCorner,SetShadowBorderRound设置阴影属性）

    kShadowSystemDefault    = 10,   //使用操作系统的默认阴影
    kShadowSystemDoNotRound = 11,   //使用操作系统的阴影，非圆角阴影
    kShadowSystemRound      = 12,   //使用操作系统的阴影，圆角阴影
    kShadowSystemSmallRound = 13,   //使用操作系统的阴影，小圆角阴影
};

/** 窗口阴影属性
*/
class DUILIB_API Shadow
{
public:
    /** 获取阴影类型对应的标识字符串（与页面中选项名称的后缀一致）
    */
    static DString GetShadowTypeName(ShadowType nShadowType);

    /** 根据字符串获取对应的阴影类型
    */
    static bool GetShadowType(const DString& typeString, ShadowType& nShadowType);

    /** 获取默认的阴影类型
    * @param [in] pWindow 关联的窗口，用于判断是否支持系统阴影，可以为nullptr
    * @return 返回默认的阴影类型（返回除了ShadowType::kShadowDefault外的阴影类型）
    */
    static ShadowType GetDefaultShadowType(const Window* pWindow);

    /** 获取默认的阴影类型（不依赖窗口对象，可用于解析阶段的推导）
    *   规则：系统支持系统阴影时使用系统阴影，否则使用自绘默认阴影（圆角）。
    * @param [in] bSystemShadowSupported 窗口是否支持系统阴影
    * @return 返回默认的阴影类型（返回除了ShadowType::kShadowDefault外的阴影类型）
    */
    static ShadowType GetDefaultShadowType(bool bSystemShadowSupported);

    /** 根据窗口属性获取支持的阴影类型
    */
    static ShadowType GetSupportedShadowType(const Window* pWindow, ShadowType nShadowType);

    /** 根据"是否支持系统阴影"获取支持的阴影类型（不依赖窗口对象，可用于解析阶段的推导）
    * @param [in] nShadowType 阴影类型（不能是ShadowType::kShadowDefault）
    * @param [in] bSystemShadowSupported 窗口是否支持系统阴影
    */
    static ShadowType GetSupportedShadowType(ShadowType nShadowType, bool bSystemShadowSupported);

    /** 是否为系统阴影类型
    */
    static bool IsSystemShadowType(ShadowType nShadowType);

    /** 该阴影类型是否需要分层窗口属性（支持透明度的窗口）
    */
    static bool IsShadowTypeNeedLayeredWindow(ShadowType nShadowType);

    /** 该阴影类型是否需要设置窗口的RGN（避免窗口的圆角影响阴影效果）
    */
    static bool IsShadowTypeNeedWindowRGN(ShadowType nShadowType);

    /** 获取默认的阴影类型对应的参数
    * @param [in] pWindow 关联的窗口
    * @param [in,out] nShadowType 阴影类型
    * @param [out] szBorderRound 返回圆角大小，未经DPI缩放
    * @param [out] rcShadowCorner 返回阴影素材的九宫格属性，未经DPI缩放
    * @param [out] shadowImage 返回阴影图片的属性，包含阴影图片的九宫格属性
    * @param [in] pShadowObj 关联的阴影对象
    */
    static bool GetShadowParam(const Window* pWindow,
                               ShadowType& nShadowType,
                               UiSize& szBorderRound,
                               UiPadding& rcShadowCorner,
                               DString& shadowImage,
                               Shadow* pShadowObj = nullptr);

public:
    /** 构造函数
     @param [in] pWindow 关联的窗口
     @param [in] bShadowAttached 设置 true 为支持阴影效果，false 为不支持阴影效果
    */
    Shadow(Window* pWindow, bool bShadowAttached);

    /** 设置是否支持阴影效果
     * @param[in] bShadowAttached 设置 true 为支持阴影效果，false 为不支持阴影效果
     */
    void SetShadowAttached(bool bShadowAttached);

    /** 判断是否已经支持阴影效果
     */
    bool IsShadowAttached() const;

    /** 初始化阴影状态：保证 OnShadowAttached 至少执行一次
     *  窗口初次显示前必须调用一次，否则阴影相关流程会出现异常
     * @return 是否执行了阴影初始化（返回true时，调用方需要处理窗口RGN等属性）
     */
    bool InitializeShadow();

    /** 设置阴影类型
    */
    void SetShadowType(ShadowType nShadowType);

    /** 获取阴影类型
    */
    ShadowType GetShadowType() const;

    /** 当前是否正在使用系统级别的窗口阴影
    */
    bool IsSystemShadowEnabled() const;
    bool IsSystemShadowEnabled(ShadowType nShadowType) const;

    /** 设置阴影素材的九宫格描述
    * @param [in] rcShadowCorner 阴影图片的九宫格属性，未经DPI缩放的值
    */
    void SetShadowCorner(const UiPadding& rcShadowCorner);

    /** 获取已经设置的阴影九宫格属性
     *@return 返回通过SetShadowCorner函数设置的九宫格属性，未经DPI缩放的值
     */
    UiPadding GetShadowCorner() const;

    /** 获取当前的阴影九宫格属性（已经做过DPI缩放）
     *@return 如果阴影未Attached或者窗口最大化，返回UiPadding(0, 0, 0, 0)，否则返回设置的九宫格属性（已经做过DPI缩放）
     */
    UiPadding GetCurrentShadowCorner() const;

    /** 设置阴影的圆角大小
    * @param [in] szBorderRound 阴影的圆角大小，未经DPI缩放的值
    */
    void SetShadowBorderRound(UiSize szBorderRound);

    /** 获取阴影的圆角大小
    * @return 返回阴影的圆角大小，未经DPI缩放的值
    */
    UiSize GetShadowBorderRound() const;

    /** 设置阴影图片属性
     */
    void SetShadowImage(const DString& shadowImage);

    /** 获取阴影图片属性
     */
    const DString& GetShadowImage() const;

    /** 设置阴影的边框大小(未经DPI缩放)
    */
    void SetShadowBorderSize(int32_t nShadowBorderSize);

    /** 获取阴影的边框大小(未经DPI缩放)
    */
    int32_t GetShadowBorderSize() const;

    /** 设置阴影的边框颜色
    */
    void SetShadowBorderColor(const DString& shadowBorderColor);

    /** 获取阴影的边框颜色
    */
    const DString& GetShadowBorderColor() const;

public:
    /** 将阴影附加到窗口的顶层容器
     * @param[in] pXmlRoot 窗口的顶层容器，XML配置里面的顶层容器
     */
    Box* AttachShadow(Box* pXmlRoot);

    /** 获取附加阴影后的容器指针
    */
    Box* GetShadowBox() const;

    /** 判断是否有附加的阴影Box
    */
    bool HasShadowBox() const;

    /** 获取XML配置里面的顶层容器（即AttachShadow传入的Box）
    */
    Box* GetAttachedXmlRoot() const;

    /** 将顶层容器与阴影解除绑定, 并释放阴影容器
    */
    Box* DettachShadow();

    /** 设置窗口最大化还是还原状态
     * @param[in] bWindowMaximized 设置为 true 表示最大化，false 为还原初始状态
     */
    void MaximizedOrRestored(bool bWindowMaximized);

    /** 清理图片缓存
     */
    void ClearImageCache();

    /** DPI发生变化，更新控件大小和布局
    * @param [in] dpi DPI管理器
    * @param [in] nOldDpiScale 旧的DPI缩放百分比
    * @param [in] nNewDpiScale 新的DPI缩放百分比，与Dpi().GetScale()的值一致
    */
    void ChangeDpiScale(const DpiManager& dpi, uint32_t nOldDpiScale, uint32_t nNewDpiScale);

    /** 设置窗口贴边属性
    */
    void SetWindowPosSnap(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap);

    /** 设置阴影是否支持窗口贴边操作
    */
    void SetEnableShadowSnap(bool bEnable);

    /** 获取阴影是否支持窗口贴边操作
    */
    bool IsEnableShadowSnap() const;

    /** 检查是否点击在阴影上，如果点击在阴影上，处理相关业务逻辑（鼠标穿透等功能）
    * @param [in] eventType 事件类型
    * @param [in] pt 鼠标所在位置
    */
    void CheckMouseClickOnShadow(EventType eventType, const UiPoint& pt);

    /** 设置是否支持阴影的点击穿透功能
    */
    void SetEnableClickThroughWindow(bool bEnable);

    /** 获取是否支持阴影的点击穿透功能
    */
    bool IsEnableClickThroughWindow() const;

    /** 更新阴影区域的鼠标输入区域
    *   仅Wayland平台生效：把阴影区域从窗口的输入区域中排除，由窗口管理器把点击投递给下层窗口；
    *   其它平台为空实现
    */
    void UpdateShadowInputRegion();

private:
    /** 将阴影附加到窗口
     * @param [in] pShadowBox 新的根容器接口，阴影容器
     * @param [in] pXmlRoot 原来的根容器接口，XML根容器
     * @param [in] bShadowAttached true表示窗口绑定了阴影，需要显示阴影；false表示窗口未绑定阴影，不需要显示阴影
     * @param [in] bWindowMaximized true表示窗口为最大化状态，false表示窗口未处于最大化状态
     */
    void DoAttachShadow(Box* pShadowBox, Box* pXmlRoot, bool bShadowAttached, bool bWindowMaximized) const;

    /** 附加阴影事件
    * @param [in] 输入的阴影类型
    */
    void OnShadowAttached(ShadowType nShadowType);

    /** 更新阴影属性
    */
    void UpdateShadow();

    /** 更新窗口的贴边属性
    */
    void UpdateWindowPosSnap();

private:
    //是否支持阴影效果
    bool m_bShadowAttached;

    //当前是否为最大化状态
    bool m_bWindowMaximized;

    /** 设置是否支持阴影的点击穿透功能
    */
    bool m_bEnableClickThroughWindow;

    /** 阴影是否支持窗口贴边操作
    */
    bool m_bEnableShadowSnap;

    /** 窗口贴边属性(左侧，上侧，右侧，下侧)
    */
    bool m_bLeftSnap;
    bool m_bTopSnap;
    bool m_bRightSnap;
    bool m_bBottomSnap;

    //阴影图片属性
    DString m_shadowImage;

    //阴影九宫格属性(未经DPI缩放)
    UiPadding m_rcShadowCorner;

    //阴影的圆角大小(未经DPI缩放)
    UiSize m_szBorderRound;

    /** 阴影的边框大小(未经DPI缩放)
    */
    int32_t m_nShadowBorderSize;

    /** 阴影的边框颜色
    */
    DString m_shadowBorderColor;

    //阴影容器接口
    BoxPtr m_pShadowBox;

    //阴影容器接口
    BoxPtr m_pXmlRootBox;

    //关联的窗口
    Window* m_pWindow;

    //阴影类型
    ShadowType m_nShadowType;

    //阴影状态是否已经初始化（OnShadowAttached是否已经执行过）
    bool m_bShadowInited;
};

}

#endif // UI_CORE_SHADOW_H_
