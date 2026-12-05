#include "ScreenCapture_Wayland.h"
#include "duilib/Core/GlobalManager.h"

#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
//Linux/FreeBSD OS

#include "duilib/Core/VideoDriverUtil_SDL.h"

namespace ui
{
bool ScreenCapture_Wayland::IsWaylandEnvironment()
{
    return VideoDriverUtil::IsWaylandSession();
}

std::shared_ptr<IBitmap> ScreenCapture_Wayland::CaptureBitmap(const ui::Window* pWindow)
{
    if (pWindow == nullptr) {
        return nullptr;
    }

    // 获取原生窗口指针
    const NativeWindow* pNativeWnd = pWindow->NativeWnd();
    if (pNativeWnd == nullptr) {
        return nullptr;
    }
    
    // 提前检测Wayland环境，直接返回失败
    if (!IsWaylandEnvironment()) {
        return nullptr;
    }
    
    return nullptr;
}

} // namespace ui

#endif //defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
