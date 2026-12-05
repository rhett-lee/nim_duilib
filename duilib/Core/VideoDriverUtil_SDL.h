#ifndef UI_CORE_VIDEO_DRIVER_UTIL_SDL_H_
#define UI_CORE_VIDEO_DRIVER_UTIL_SDL_H_

#include "duilib/duilib_defs.h"

#ifdef DUILIB_BUILD_FOR_SDL

namespace ui {

/** 视频驱动工具类
* 说明：
*   1. 视频驱动属于进程级属性，与具体窗口无关，因此统一放在本工具类中判断，
*      避免各处重复调用SDL接口、重复比较字符串；
*   2. Windows、macOS、Linux、FreeBSD的SDL构建均可使用本类，非Linux平台的
*      IsWayland()/IsX11()会返回false，调用点无需再写平台条件编译；
*   3. 桌面会话类型的判断（环境变量）与视频驱动判断是两件事：
*      在XWayland环境下，视频驱动是"x11"，但桌面会话仍然是Wayland。
*/
class DUILIB_API VideoDriverUtil
{
public:
    /** 视频驱动类型
    */
    enum class Type
    {
        kUnknown,   //未知（SDL未初始化或无法获取）
        kWindows,   //Windows驱动
        kX11,       //X11驱动
        kWayland,   //Wayland驱动
        kMacOS,     //macOS驱动
        kOther      //其他驱动
    };

    /** 获取当前SDL视频驱动的类型
    *   注意：SDL初始化前调用返回kUnknown。
    */
    static Type GetType();

    /** 获取当前SDL视频驱动的名称（如"wayland"、"x11"、"cocoa"、"windows"），用于日志输出
    */
    static DString GetName();

    /** 当前是否使用Wayland视频驱动
    */
    static bool IsWayland();

    /** 当前是否使用X11视频驱动
    */
    static bool IsX11();

    /** 当前桌面会话是否为Wayland会话（通过环境变量检测，兼容XWayland场景）
    *   非Linux/FreeBSD平台返回false
    */
    static bool IsWaylandSession();

    /** 当前桌面会话是否为X11会话（通过环境变量检测）
    * @param [in] bCheckDisplayEnv true表示会话类型不是X11时，再用DISPLAY环境变量兜底判断
    *                              （用于兼容部分系统不设置XDG_SESSION_TYPE的情况）
    *                              false表示仅以XDG_SESSION_TYPE为准
    *   非Linux/FreeBSD平台返回false
    */
    static bool IsX11Session(bool bCheckDisplayEnv = false);
};

} //namespace ui

#endif //DUILIB_BUILD_FOR_SDL

#endif //UI_CORE_VIDEO_DRIVER_UTIL_SDL_H_
