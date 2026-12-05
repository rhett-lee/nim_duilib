#include "SystemUtil.h"

#ifdef DUILIB_BUILD_FOR_SDL

#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/MessageBoxWnd.h"
#include "duilib/Core/Window.h"
#include "duilib/Core/Control.h"

#include <SDL3/SDL.h>

namespace ui
{
bool SystemUtil::OpenUrl(const DString& url)
{
    if (url.empty()) {
        return false;
    }
    return SDL_OpenURL(StringConvert::TToUTF8(url).c_str());
}

bool SystemUtil::ShowMessageBox(const Window* pWindow, const DString& content, const DString& title)
{
#if defined (DUILIB_BUILD_FOR_LINUX) || defined (DUILIB_BUILD_FOR_FREEBSD)
    if ((pWindow != nullptr) && (pWindow->NativeWnd() != nullptr) && pWindow->NativeWnd()->IsVideoDriverWayland()) {
        //Wayland下，SDL使用zenity外部进程实现消息框，存在以下问题：
        //1. 该窗口是独立的客户端窗口，无法设置父窗口，会被主窗口遮挡，位置异常；
        //2. 等待zenity进程退出期间会阻塞UI线程，导致主窗口无法响应鼠标事件。
        //因此改用duilib自带的消息框：通过SDL_SetWindowParent/SDL_SetWindowModal设置父窗口和模态属性，
        //使消息框显示在父窗口之上，并且由duilib的模态消息循环驱动，不阻塞UI线程。
        int32_t nResult = MessageBoxWnd::Show(const_cast<Window*>(pWindow), content, title,
                                              MessageBoxWnd::kButtonsOK, MessageBoxWnd::kIconInfo);
        return nResult > 0;
    }
#endif
    SDL_Window* sdlWindow = (SDL_Window*)((pWindow != nullptr) ? pWindow->NativeWnd()->GetWindowHandle() : nullptr);
    SDL_MessageBoxFlags flags = SDL_MESSAGEBOX_INFORMATION;
    return SDL_ShowSimpleMessageBox(flags, StringConvert::TToUTF8(title).c_str(), StringConvert::TToUTF8(content).c_str(), sdlWindow);
}

} //namespace ui

#endif //DUILIB_BUILD_FOR_SDL
