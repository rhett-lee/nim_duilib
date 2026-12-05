#ifndef UI_CORE_WAYLAND_WINDOW_HELPER_H_
#define UI_CORE_WAYLAND_WINDOW_HELPER_H_

#include "duilib/duilib_defs.h"

#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)

#include <cstdint>

struct SDL_Window;

namespace ui {

class UiRect;

/** Wayland弹出窗口(xdg_popup)辅助功能
*   集中实现Wayland下弹出窗口的识别、屏幕坐标转换和鼠标输入区域设置，
*   使窗口生命周期相关代码不再直接依赖wayland-client接口。
*/
class DUILIB_API WaylandWindowHelper
{
public:
    /** 窗口是否为Wayland下SDL的弹出窗口(xdg_popup)
    */
    static bool IsPopupWindow(SDL_Window* pWindow);

    /** 获取窗口在屏幕坐标系中的位置
    *   Wayland下SDL弹出窗口的位置是相对父窗口的偏移量(SDL_GetWindowPosition返回值的含义)，
    *   多级弹出窗口逐级叠加偏移量，导致各个窗口的坐标不在同一个坐标系中：
    *   多级菜单/浮层计算位置和尺寸时会出现坐标混用，导致位置计算错误。
    *   此处沿父窗口链累加位置，转换成与普通窗口一致的屏幕坐标语义。
    * @return 返回false表示无法获取窗口位置
    */
    static bool GetWindowPositionInScreen(SDL_Window* pWindow, int32_t& nXPos, int32_t& nYPos);

    /** 获取Wayland下SDL弹出窗口的父窗口位置(屏幕坐标)
    *   SDL弹出窗口(xdg_popup)的位置是相对父窗口的偏移量，
    *   需要把窗口坐标减去父窗口位置，才是正确的偏移量。
    */
    static void GetPopupParentPosition(SDL_Window* pWindow, int32_t& nParentX, int32_t& nParentY);
};

#if defined (DUILIB_HAS_WAYLAND_CLIENT)
/** Wayland下窗口的鼠标输入区域设置
*   负责wl_compositor对象的绑定和wl_surface输入区域的更新；
*   同一个wl_display的wl_compositor对象在进程内只绑定一次。
*/
class DUILIB_API WaylandInputRegion
{
public:
    /** 设置窗口的鼠标输入区域
    * @param [in] pWindow 窗口的SDL窗口
    * @param [in] bClickThrough true表示只让rcInput区域接收鼠标事件(矩形之外穿透到下层窗口)；
    *                           false表示整个窗口都接收鼠标事件
    * @param [in] rcInput 接收鼠标事件的区域（surface局部坐标），仅bClickThrough为true时有效
    * @return 设置成功返回true；返回false时需要后续重试(例如wl_compositor对象尚未就绪)
    */
    static bool SetInputRegion(SDL_Window* pWindow, bool bClickThrough, const UiRect& rcInput);
};
#endif //DUILIB_HAS_WAYLAND_CLIENT

} //namespace ui

#endif //DUILIB_BUILD_FOR_LINUX || DUILIB_BUILD_FOR_FREEBSD

#endif //UI_CORE_WAYLAND_WINDOW_HELPER_H_
