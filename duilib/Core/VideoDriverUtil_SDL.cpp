#include "VideoDriverUtil_SDL.h"

#ifdef DUILIB_BUILD_FOR_SDL

#include <SDL3/SDL.h>
#include "duilib/Utils/StringConvert.h"

#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
    #include <cstdlib> //getenv
    #include <cstring> //strcmp
#endif

namespace ui {

namespace {

/** 把SDL视频驱动名称转换为驱动类型
*/
VideoDriverUtil::Type GetVideoDriverType(const char* pszDriverName)
{
    if ((pszDriverName == nullptr) || (*pszDriverName == '\0')) {
        return VideoDriverUtil::Type::kUnknown;
    }
    if (SDL_strcmp(pszDriverName, "windows") == 0) {
        return VideoDriverUtil::Type::kWindows;
    }
    if (SDL_strcmp(pszDriverName, "x11") == 0) {
        return VideoDriverUtil::Type::kX11;
    }
    if (SDL_strcmp(pszDriverName, "wayland") == 0) {
        return VideoDriverUtil::Type::kWayland;
    }
    if (SDL_strcmp(pszDriverName, "cocoa") == 0) {
        return VideoDriverUtil::Type::kMacOS;
    }
    return VideoDriverUtil::Type::kOther;
}

} //namespace

VideoDriverUtil::Type VideoDriverUtil::GetType()
{
    //注意：不缓存查询结果。查询本身只是几次字符串比较，开销很小；
    //而测试程序可能在同一进程内多次初始化/退出SDL并切换视频驱动，
    //缓存会导致后续判断使用过期的驱动类型。
    return GetVideoDriverType(SDL_GetCurrentVideoDriver());
}

DString VideoDriverUtil::GetName()
{
    const char* pszDriverName = SDL_GetCurrentVideoDriver();
    if (pszDriverName == nullptr) {
        return DString();
    }
    return StringConvert::UTF8ToT(std::string(pszDriverName));
}

bool VideoDriverUtil::IsWayland()
{
    return GetType() == Type::kWayland;
}

bool VideoDriverUtil::IsX11()
{
    return GetType() == Type::kX11;
}

bool VideoDriverUtil::IsWaylandSession()
{
#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
    //Wayland环境下通常会设置以下环境变量
    const char* pszWaylandDisplay = getenv("WAYLAND_DISPLAY");
    const char* pszSessionType = getenv("XDG_SESSION_TYPE");
    return ((pszWaylandDisplay != nullptr) && (*pszWaylandDisplay != '\0')) ||
           ((pszSessionType != nullptr) && (strcmp(pszSessionType, "wayland") == 0));
#else
    return false;
#endif
}

bool VideoDriverUtil::IsX11Session(bool bCheckDisplayEnv)
{
#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
    const char* pszSessionType = getenv("XDG_SESSION_TYPE");
    if ((pszSessionType != nullptr) &&
        ((strcmp(pszSessionType, "x11") == 0) || (strcmp(pszSessionType, "X11") == 0))) {
        return true;
    }
    if (bCheckDisplayEnv) {
        //部分系统不设置XDG_SESSION_TYPE，此时用DISPLAY环境变量兜底判断
        const char* pszDisplay = getenv("DISPLAY");
        return (pszDisplay != nullptr) && (*pszDisplay != '\0');
    }
    return false;
#else
    (void)bCheckDisplayEnv;
    return false;
#endif
}

} //namespace ui

#endif //DUILIB_BUILD_FOR_SDL
