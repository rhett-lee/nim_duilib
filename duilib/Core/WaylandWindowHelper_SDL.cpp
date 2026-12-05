#include "WaylandWindowHelper_SDL.h"

#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)

#include <SDL3/SDL.h>
#include "duilib/Core/UiRect.h"
#include "VideoDriverUtil_SDL.h"

#if defined (DUILIB_HAS_WAYLAND_CLIENT)
    #include <wayland-client.h>
    #include <cstring>
#endif

namespace ui {

bool WaylandWindowHelper::IsPopupWindow(SDL_Window* pWindow)
{
    if ((pWindow == nullptr) || !VideoDriverUtil::IsWayland()) {
        return false;
    }
    const SDL_WindowFlags windowFlags = SDL_GetWindowFlags(pWindow);
    return ((windowFlags & SDL_WINDOW_POPUP_MENU) != 0) || ((windowFlags & SDL_WINDOW_TOOLTIP) != 0);
}

bool WaylandWindowHelper::GetWindowPositionInScreen(SDL_Window* pWindow, int32_t& nXPos, int32_t& nYPos)
{
    nXPos = 0;
    nYPos = 0;
    if (pWindow == nullptr) {
        return false;
    }
    if (IsPopupWindow(pWindow)) {
        SDL_Window* pCurWindow = pWindow;
        bool bGotPosition = false;
        while (pCurWindow != nullptr) {
            int32_t nX = 0;
            int32_t nY = 0;
            if (!SDL_GetWindowPosition(pCurWindow, &nX, &nY)) {
                break;
            }
            nXPos += nX;
            nYPos += nY;
            bGotPosition = true;
            if (!IsPopupWindow(pCurWindow)) {
                //到达顶层窗口：其位置已经是屏幕坐标，无需继续累加
                break;
            }
            //Wayland弹出窗口：其位置是相对父窗口的偏移量，需要继续累加父窗口的位置
            pCurWindow = SDL_GetWindowParent(pCurWindow);
        }
        return bGotPosition;
    }
    return SDL_GetWindowPosition(pWindow, &nXPos, &nYPos);
}

void WaylandWindowHelper::GetPopupParentPosition(SDL_Window* pWindow, int32_t& nParentX, int32_t& nParentY)
{
    nParentX = 0;
    nParentY = 0;
    if (pWindow == nullptr) {
        return;
    }
    SDL_Window* pParentWindow = SDL_GetWindowParent(pWindow);
    if (pParentWindow != nullptr) {
        GetWindowPositionInScreen(pParentWindow, nParentX, nParentY);
    }
}

#if defined (DUILIB_HAS_WAYLAND_CLIENT)
namespace {

/** Wayland的wl_compositor对象绑定状态
*   同一个wl_display只需要绑定一次，进程内所有窗口共用;
*   SDL没有对外暴露它自己的wl_compositor，因此这里通过wl_registry自行绑定。
*/
struct WaylandCompositorState
{
    wl_display* display = nullptr;
    wl_registry* registry = nullptr;
    wl_compositor* compositor = nullptr;
};

WaylandCompositorState s_waylandCompositor;

void WaylandRegistryGlobal(void* data, wl_registry* registry, uint32_t name, const char* interface, uint32_t version)
{
    WaylandCompositorState* pState = (WaylandCompositorState*)data;
    if ((pState == nullptr) || (pState->compositor != nullptr) || (interface == nullptr)) {
        return;
    }
    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        //绑定到服务端提供的版本(不超过3)，wl_compositor v1起即支持create_region
        uint32_t bindVersion = version < 3 ? version : 3;
        pState->compositor = (wl_compositor*)wl_registry_bind(registry, name, &wl_compositor_interface, bindVersion);
    }
}

void WaylandRegistryGlobalRemove(void* /*data*/, wl_registry* /*registry*/, uint32_t /*name*/)
{
}

/** 获取wl_compositor对象
*   首次调用时注册registry，全局对象在SDL分发事件时异步到达，此时可能返回nullptr(需要后续重试)
*/
wl_compositor* WaylandGetCompositor(wl_display* display)
{
    if (display == nullptr) {
        return nullptr;
    }
    if (s_waylandCompositor.display != display) {
        //窗口所在的wl_display发生了变化，需要重新绑定
        s_waylandCompositor = WaylandCompositorState();
        s_waylandCompositor.display = display;
    }
    if (s_waylandCompositor.registry == nullptr) {
        s_waylandCompositor.registry = wl_display_get_registry(display);
        if (s_waylandCompositor.registry != nullptr) {
            static const wl_registry_listener registryListener = { WaylandRegistryGlobal, WaylandRegistryGlobalRemove };
            wl_registry_add_listener(s_waylandCompositor.registry, &registryListener, &s_waylandCompositor);
        }
    }
    return s_waylandCompositor.compositor;
}

/** 获取窗口的wl_display对象
*/
wl_display* GetWaylandDisplay(SDL_Window* pWindow)
{
    SDL_PropertiesID propID = SDL_GetWindowProperties(pWindow);
    return (wl_display*)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
}

/** 获取窗口的wl_surface对象
*/
wl_surface* GetWaylandSurface(SDL_Window* pWindow)
{
    SDL_PropertiesID propID = SDL_GetWindowProperties(pWindow);
    return (wl_surface*)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
}

} //namespace

bool WaylandInputRegion::SetInputRegion(SDL_Window* pWindow, bool bClickThrough, const UiRect& rcInput)
{
    if (pWindow == nullptr) {
        return false;
    }
    wl_display* display = GetWaylandDisplay(pWindow);
    wl_surface* surface = GetWaylandSurface(pWindow);
    if ((display == nullptr) || (surface == nullptr)) {
        //窗口的wl_surface对象尚未就绪，需要后续重试
        return false;
    }
    if (!bClickThrough || rcInput.IsEmpty()) {
        //传入空指针表示整个窗口都接收鼠标事件，恢复到默认状态
        wl_surface_set_input_region(surface, nullptr);
        return true;
    }
    wl_compositor* compositor = WaylandGetCompositor(display);
    if (compositor == nullptr) {
        //wl_compositor对象尚未就绪(全局对象异步到达)，需要后续重试
        return false;
    }
    wl_region* region = wl_compositor_create_region(compositor);
    if (region == nullptr) {
        return false;
    }
    //注意：输入区域在wl_surface下一次提交(commit)时生效，这里不主动提交surface：
    //该surface由SDL管理，SDL在显示一帧时会提交surface，如果在此处提交，
    //会与SDL的帧提交流程交叉，导致窗口显示和输入异常
    wl_region_add(region, rcInput.left, rcInput.top, rcInput.Width(), rcInput.Height());
    wl_surface_set_input_region(surface, region);
    wl_region_destroy(region);
    return true;
}

#endif //DUILIB_HAS_WAYLAND_CLIENT

} //namespace ui

#endif //DUILIB_BUILD_FOR_LINUX || DUILIB_BUILD_FOR_FREEBSD
