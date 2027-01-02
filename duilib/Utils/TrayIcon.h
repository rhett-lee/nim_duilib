#ifndef UI_UTILS_TRAY_ICON_H_
#define UI_UTILS_TRAY_ICON_H_

#include "duilib/duilib_defs.h"
#include "duilib/Core/UiTypes.h"
#include <functional>
#include <memory>

namespace ui
{

class Window;

/** 托盘图标消息类型
*/
enum class TrayIconMessageType
{
    kLeftClick,        // 左键单击
    kLeftDoubleClick,  // 左键双击      (使用SDL实现时无此消息)
    kRightClick,       // 右键单击
    kRightDoubleClick, // 右键双击      (使用SDL实现时无此消息)
    kMiddleClick,      // 中键单击
    kMouseMove,        // 鼠标移动      (使用SDL实现时无此消息)
    kShowBalloon,      // 气泡提示被点击 (使用SDL实现时无此消息)
};

/** 托盘图标消息回调函数
 * @param [in] msgType 消息类型
 * @param [in] x 鼠标X坐标（屏幕坐标）
 * @param [in] y 鼠标Y坐标（屏幕坐标）
 * 说明：回调是同步调用的，禁止在回调中销毁 TrayIcon 对象。
 */
typedef std::function<void(TrayIconMessageType msgType, int32_t x, int32_t y)> TrayIconMessageCallback;

/** 托盘图标功能（Windows 平台基于 Shell_NotifyIcon，SDL 平台基于 SDL_Tray）
*   通过 Create 创建实例，支持设置图标、提示文本、气泡提示、显示/隐藏与移除；
*   鼠标消息通过 SetMessageCallback 设置的回调函数通知调用方。
*   线程模型：所有接口与消息回调都在创建托盘的线程中调用；
*             SDL实现要求该线程为SDL主线程，Windows实现要求该线程有消息循环。
*             消息回调是同步调用的，禁止在回调中销毁 TrayIcon 对象。
*/
class DUILIB_API TrayIcon
{
protected:
    TrayIcon();
    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

public:
    virtual ~TrayIcon();

    /** 创建托盘图标实例
    * @param [in] pWindow 关联的窗口指针，可为 nullptr（用于查找相对路径的图片资源）
    * @param [in] iconFilePath 图标文件路径（支持*.ico格式，其他格式也支持，但推荐ICO格式）
    * @param [in] tooltip 托盘提示文本，默认为空
    * @return 托盘图标实例指针，创建失败返回nullptr
    * 说明：SDL实现要求在主线程调用；Windows实现要求在创建窗口的UI线程调用。
    */
    static std::unique_ptr<TrayIcon> Create(const Window* pWindow, const DString& iconFilePath, const DString& tooltip = _T(""));

    /** 判断是否支持指定的托盘消息类型
    * @param [in] msgType 消息类型
    * @return 支持返回true，不支持返回false
    * 说明：Windows原生实现支持全部消息；使用SDL实现时，只支持单击类消息。
    */
    static bool IsMessageSupported(TrayIconMessageType msgType);

public:
    /** 设置托盘图标
    * @param [in] pWindow 关联的窗口指针(用于查找图片资源)，可为 nullptr
    * @param [in] iconFilePath 图标文件路径（支持*.ico格式，其他格式也支持，但推荐ICO格式）
    * @return 设置成功返回true，失败返回false
    * 说明：托盘隐藏期间调用时，新图标会被缓存，重新显示后生效。
    */
    virtual bool SetIcon(const Window* pWindow, const DString& iconFilePath) = 0;

    /** 设置托盘提示文本
    * @param [in] tooltip 提示文本
    * @return 设置成功返回true，失败返回false
    * 说明：托盘隐藏期间调用时，新提示文本会被缓存，重新显示后生效。
    */
    virtual bool SetTooltip(const DString& tooltip) = 0;

    /** 显示气泡提示
    * @param [in] title 气泡标题（不能为空）
    * @param [in] content 气泡内容
    * @param [in] timeoutMs 显示超时时间（毫秒），默认3000ms；
    *                       使用SDL实现时不生效（显示时长由系统通知策略决定）
    * @return 显示成功返回true，失败返回false
    * 平台差异：
    *   Windows原生实现：使用Shell_NotifyIcon气泡；托盘隐藏或已移除时返回false；
    *                     用户点击气泡时通过 kShowBalloon 消息通知。
    *   使用SDL实现：通过系统通知API实现；托盘隐藏时仍可显示，不提供点击回调；
    *                 macOS要求程序运行在*.app包内，否则失败；Linux/FreeBSD需要系统存在通知守护进程（D-Bus）。
    *                 托盘图标被移除或销毁时，会自动移除尚未消失的气泡通知。
    */
    virtual bool ShowBalloon(const DString& title, const DString& content, uint32_t timeoutMs = 3000) = 0;

    /** 隐藏托盘图标
    * @return 隐藏成功返回true，失败返回false
    */
    virtual bool Hide() = 0;

    /** 显示托盘图标（如果之前隐藏）
    * @return 显示成功返回true，失败返回false
    */
    virtual bool Show() = 0;

    /** 托盘图标是否处于显示状态
    * @return 显示返回true，否则返回false
    */
    virtual bool IsTrayVisible() const = 0;

    /** 获取托盘图标在屏幕上的矩形区域
    * @param [out] rect 返回托盘图标的屏幕坐标矩形
    * @return 成功返回true，失败返回false
    * 说明：SDL实现要求托盘处于显示状态；Windows实现要求托盘未隐藏且图标已添加。
    */
    virtual bool GetTrayRect(UiRect& rect) const = 0;

    /** 删除托盘图标
    * @return 删除成功返回true，失败返回false
    * 说明：调用成功后，该对象的托盘功能即失效，后续 SetIcon/SetTooltip/Hide/Show/ShowBalloon
    *       均返回false；重复调用 Remove 返回true。析构函数会自动调用本函数。
    */
    virtual bool Remove() = 0;

    /** 获取内部实现的托盘句柄
    * @return SDL实现时，返回的是 SDL_Tray*；Windows SDK实现时，返回的是托盘窗口句柄 HWND
    */
    virtual void* GetTrayHandle() const = 0;

    /** 设置消息回调函数
    * @param [in] callback 回调函数
    * 说明：回调是同步调用的，禁止在回调中销毁 TrayIcon 对象。
    */
    void SetMessageCallback(TrayIconMessageCallback callback);

protected:
    /** 触发消息回调（未设置回调时不做任何处理）
    * @param [in] msgType 消息类型
    * @param [in] x 鼠标X坐标（屏幕坐标）
    * @param [in] y 鼠标Y坐标（屏幕坐标）
    */
    void NotifyMessage(TrayIconMessageType msgType, int32_t x, int32_t y);

private:
    /** 消息回调函数
    */
    TrayIconMessageCallback m_messageCallback;
};

} //namespace ui

#endif // UI_UTILS_TRAY_ICON_H_
