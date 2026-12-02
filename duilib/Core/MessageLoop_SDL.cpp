#include "MessageLoop_SDL.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/SystemNotification.h"
#include <algorithm>
#include <vector>

#if defined(DUILIB_BUILD_FOR_SDL)

#include "NativeWindow_SDL.h"
#include <SDL3/SDL.h>

namespace ui
{
std::unordered_map<uint32_t, SDLUserMessageCallback> MessageLoop_SDL::s_userMsgCallbacks;

namespace
{
/** 是否创建过SDL托盘图标（Linux/FreeBSD 退出时用于规避 SDL 的 D-Bus 通知清理崩溃）
*/
bool g_bTrayIconCreated = false;
} //namespace

void MessageLoop_SDL::SetTrayIconCreated()
{
    g_bTrayIconCreated = true;
}

bool MessageLoop_SDL::IsTrayIconCreated()
{
    return g_bTrayIconCreated;
}

MessageLoop_SDL::MessageLoop_SDL()
{
}

MessageLoop_SDL::~MessageLoop_SDL()
{
}

bool MessageLoop_SDL::CheckInitSDL(const DString& videoDriverName)
{
    //Linux Wayland下支持DPI自适应
    SDL_SetHint(SDL_HINT_VIDEO_WAYLAND_SCALE_TO_DISPLAY, "true");

    //允许点击激活窗口时同时派发鼠标点击事件
    //SDL默认会丢弃"激活窗口的首次点击"（避免游戏误触），但在桌面窗口中会导致：
    //点击刚获得焦点的弹出窗口（如Combo的下拉列表）时，首次点击被丢弃，控件点击无效
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "true");

    //初始化SDL
    bool bRet = true;
    if (!SDL_WasInit(SDL_INIT_VIDEO)) {
        if (!videoDriverName.empty()) {
            DStringA videoDriverNameA = StringConvert::TToUTF8(videoDriverName);
            if (!videoDriverNameA.empty()) {
                SDL_SetHint(SDL_HINT_VIDEO_DRIVER, videoDriverNameA.c_str());
            }            
        }
        bRet = SDL_Init(SDL_INIT_VIDEO);
        ASSERT_UNUSED_VARIABLE(bRet);

        //处理自定义消息的范围(内部占用32个ID，备用)
        uint32_t nBaseId = SDL_RegisterEvents(32);
        ASSERT_UNUSED_VARIABLE(nBaseId == SDL_EVENT_USER);

        //自定义消息使用情况：
        //1. SDL_EVENT_USER + 0:  MessageLoop_SDL::PostNoneEvent 函数占用
        //2. SDL_EVENT_USER + 1:  duilib\Core\FrameworkThread.cpp WM_USER_DEFINED_MSG 消息占用
        //3. SDL_EVENT_USER + 2:  duilib\Core\TimerManager.cpp WM_USER_DEFINED_TIMER 占用
        //4. SDL_EVENT_USER + 3:  duilib\Core\NativeWindow_SDL.cpp WM_USER_PAINT_MSG 占用
        //5. SDL_EVENT_USER + 4:  duilib\Core\NativeWindow_SDL.cpp WM_USER_HOVER_MSG 占用
    }
    return bRet;
}

DString MessageLoop_SDL::GetCurrentVideoDriverName()
{
    CheckInitSDL();
    DString videoDriverName;
    const char* videoDriver = SDL_GetCurrentVideoDriver();
    if (videoDriver != nullptr) {
        videoDriverName = StringConvert::UTF8ToT(videoDriver);
    }
    return videoDriverName;
}

float MessageLoop_SDL::GetPrimaryDisplayContentScale()
{
    CheckInitSDL();
    SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
    float scale = 1.0f;
    if (displayID != 0) {
        scale = SDL_GetDisplayContentScale(displayID);
    }
    return scale;
}

void MessageLoop_SDL::DispatchDropEvents()
{
    SDL_Event sdlEvent;
    memset(&sdlEvent, 0, sizeof(sdlEvent));
    std::vector<SDL_WindowID> dropWindowIds;
    //只取出拖放事件进行派发，其他事件保留在消息队列中，由消息循环按原有流程处理
    while (SDL_PeepEvents(&sdlEvent, 1, SDL_GETEVENT, SDL_EVENT_DROP_FIRST, SDL_EVENT_DROP_LAST) > 0) {
        DispatchSDLEvent(sdlEvent);
        SDL_WindowID windowID = NativeWindow_SDL::GetWindowIdFromEvent(sdlEvent);
        if ((windowID != 0) && (std::find(dropWindowIds.begin(), dropWindowIds.end(), windowID) == dropWindowIds.end())) {
            dropWindowIds.push_back(windowID);
        }
    }

    //拖放过程中应用层的消息循环被阻塞，队列中的绘制消息无法被处理，
    //这里同步绘制窗口，使拖放位置的变化（如RichEdit的光标位置）能够立即显示
    for (SDL_WindowID windowID : dropWindowIds) {
        NativeWindow_SDL* pNativeWindow = NativeWindow_SDL::GetWindowFromID(windowID);
        if (pNativeWindow != nullptr) {
            pNativeWindow->PaintWindow(false);
        }
    }
}

int32_t MessageLoop_SDL::Run(MessageLoopIdleCallback idleCallback)
{
    //初始化SDL
    if (!MessageLoop_SDL::CheckInitSDL()) {
        return -1;
    }

    bool bKeepGoing = true;
    SDL_Event sdlEvent;
    memset(&sdlEvent, 0, sizeof(sdlEvent));

    if (idleCallback == nullptr) {
        //普通消息循环，不支持Idle函数
        while (bKeepGoing) {
            while (bKeepGoing && SDL_WaitEvent(&sdlEvent)) {
                ProcessSDLEvent(sdlEvent, bKeepGoing);
            }
        }
    }
    else {
        //需要支持Idle函数
        while (bKeepGoing) {
            while (bKeepGoing && SDL_PollEvent(&sdlEvent)) {
                ProcessSDLEvent(sdlEvent, bKeepGoing);
            }
            if (bKeepGoing) {
                idleCallback();

                //等待队列中放入消息，避免一直循环导致CPU占有率很高
                if (SDL_WaitEvent(&sdlEvent)) {
                    ProcessSDLEvent(sdlEvent, bKeepGoing);
                }
            }
        }
    }

    //进程退出前移除所有系统通知：通知未移除时，SDL_Quit 清理 D-Bus 通知过滤器可能导致崩溃
    SystemNotification::RemoveAll();

#if defined(SDL_PLATFORM_LINUX) || defined(SDL_PLATFORM_FREEBSD)
    //已知问题：当前使用的SDL版本在销毁最后一个托盘图标时会关闭D-Bus会话连接，
    //随后 SDL_Quit 清理通知过滤器时会在无效连接上执行 remove_filter，触发libdbus断言并崩溃。
    //此时进程即将退出，跳过 SDL_Quit，相关资源由操作系统回收。
    if (!IsTrayIconCreated()) {
        SDL_Quit();
    }
#else
    //退出SDL
    SDL_Quit();
#endif
    return 0;
}

void MessageLoop_SDL::ProcessSDLEvent(const SDL_Event& sdlEvent, bool& bKeepGoing)
{
    switch (sdlEvent.type) {
    case SDL_EVENT_QUIT:  /* triggers on last window close and other things. End the program. */
        bKeepGoing = false;
        break;
    default:
        //将事件派发到窗口
        DispatchSDLEvent(sdlEvent);
        break;
    }
}

void MessageLoop_SDL::RunDoModal(NativeWindow_SDL& nativeWindow, bool bCloseByEsc, bool bCloseByEnter)
{
    ASSERT(nativeWindow.IsWindow());
    if (!nativeWindow.IsWindow()) {
        return;
    }
    const SDL_WindowID currentWindowId = SDL_GetWindowID((SDL_Window*)nativeWindow.GetWindowHandle());
    ASSERT(currentWindowId != 0);
    if (currentWindowId == 0) {
        return;
    }

    bool bKeepGoing = true;
    SDL_Event sdlEvent;
    memset(&sdlEvent, 0, sizeof(sdlEvent));
    /* run the program until told to stop. */
    while (bKeepGoing) {

        /* run through all pending events until we run out. */
        while (bKeepGoing && SDL_WaitEvent(&sdlEvent)) {
            switch (sdlEvent.type) {
            case SDL_EVENT_QUIT:  /* triggers on last window close and other things. End the program. */
                bKeepGoing = false;
                //重新放入一个Quit消息，让主消息循环也退出，避免该事件丢失
                nativeWindow.PostQuitMsg(0);
                break;
            default:
                {
                    //将事件派发到窗口
                    DispatchSDLEvent(sdlEvent);

                    SDL_WindowID windowID = NativeWindow_SDL::GetWindowIdFromEvent(sdlEvent);
                    if ((sdlEvent.type == SDL_EVENT_WINDOW_DESTROYED) && (windowID == currentWindowId)) {
                        //窗口已经退出，退出消息循环
                        bKeepGoing = false;
                    }
                    else if ((bCloseByEsc || bCloseByEnter) && (sdlEvent.type == SDL_EVENT_KEY_DOWN) && (windowID == currentWindowId)) {
                        VirtualKeyCode vkCode = Keycode::GetVirtualKeyCode(sdlEvent.key.key);
                        if (bCloseByEsc && (vkCode == VirtualKeyCode::kVK_ESCAPE)) {
                            //模态对话框，按ESC键时，关闭
                            if (!nativeWindow.IsClosingWnd()) {
                                nativeWindow.CloseWnd(kWindowCloseCancel);
                            }
                        }
                        else if (bCloseByEnter && (vkCode == VirtualKeyCode::kVK_RETURN)) {
                            //模态对话框，按Enter键时，关闭
                            nativeWindow.CloseWnd(kWindowCloseOK);
                        }
                    }
                }
                break;
            }
        }
    }
}

void MessageLoop_SDL::RunUserLoop(bool& bTerminate)
{
    ASSERT(!bTerminate);
    if (bTerminate) {
        return;
    }
    bool bKeepGoing = true;
    SDL_Event sdlEvent;
    memset(&sdlEvent, 0, sizeof(sdlEvent));
    /* run the program until told to stop. */
    while (bKeepGoing) {

        /* run through all pending events until we run out. */
        while (bKeepGoing && SDL_WaitEvent(&sdlEvent)) {
            switch (sdlEvent.type) {
            case SDL_EVENT_QUIT:  /* triggers on last window close and other things. End the program. */
                bKeepGoing = false;
                //重新放入一个Quit消息，让主消息循环也退出，避免该事件丢失
                SDL_Event quitEvent;
                quitEvent.type = SDL_EVENT_QUIT;
                quitEvent.common.timestamp = 0;
                SDL_PushEvent(&quitEvent);
                break;
            default:
                {
                    //将事件派发到窗口
                    DispatchSDLEvent(sdlEvent);

                    if (bTerminate) {
                        //已经标记退出，退出该消息循环
                        bKeepGoing = false;
                    }
                }
                break;
            }
        }
    }
}

void MessageLoop_SDL::RemoveDuplicateMsg(uint32_t msgId)
{
    SDL_FlushEvent(msgId);
}

bool MessageLoop_SDL::PostUserEvent(uint32_t msgId, WPARAM wParam, LPARAM lParam)
{
    ASSERT((msgId > SDL_EVENT_USER) && (msgId < SDL_EVENT_LAST));
    if ((msgId <= SDL_EVENT_USER) || (msgId >= SDL_EVENT_LAST)) {
        return false;
    }
    SDL_Event sdlEvent;
    sdlEvent.type = msgId;
    sdlEvent.common.timestamp = 0;
    sdlEvent.user.reserved = 0;
    sdlEvent.user.timestamp = 0;
    sdlEvent.user.type = msgId;
    sdlEvent.user.code = msgId;
    sdlEvent.user.data1 = (void*)wParam;
    sdlEvent.user.data2 = (void*)lParam;
    sdlEvent.user.windowID = 0;
    bool nRet = SDL_PushEvent(&sdlEvent);
    ASSERT(nRet);
    return nRet;
}

void MessageLoop_SDL::PostNoneEvent()
{
    SDL_Event sdlEvent;
    sdlEvent.type = SDL_EVENT_USER;
    sdlEvent.common.timestamp = 0;
    sdlEvent.user.reserved = 0;
    sdlEvent.user.timestamp = 0;
    sdlEvent.user.type = SDL_EVENT_USER;
    sdlEvent.user.code = SDL_EVENT_USER;
    sdlEvent.user.data1 = 0;
    sdlEvent.user.data2 = 0;
    sdlEvent.user.windowID = 0;
    bool nRet = SDL_PushEvent(&sdlEvent);
    ASSERT_UNUSED_VARIABLE(nRet);
}

void MessageLoop_SDL::AddUserMessageCallback(uint32_t msgId, const SDLUserMessageCallback& callback)
{
    ASSERT((msgId > SDL_EVENT_USER) && (msgId < SDL_EVENT_LAST));
    if ((msgId <= SDL_EVENT_USER) || (msgId >= SDL_EVENT_LAST)) {
        return;
    }
    ASSERT(callback != nullptr);
    if (callback == nullptr) {
        return;
    }
    s_userMsgCallbacks[msgId] = callback;
}

void MessageLoop_SDL::RemoveUserMessageCallback(uint32_t msgId)
{
    auto iter = s_userMsgCallbacks.find(msgId);
    if (iter != s_userMsgCallbacks.end()) {
        s_userMsgCallbacks.erase(iter);
    }
}

void MessageLoop_SDL::DispatchSDLEvent(const SDL_Event& sdlEvent)
{
    NativeWindow_SDL* pWindow = nullptr;
    SDL_WindowID windowID = NativeWindow_SDL::GetWindowIdFromEvent(sdlEvent);
    if (windowID != 0) {
        pWindow = NativeWindow_SDL::GetWindowFromID(windowID);
    }
    if (pWindow != nullptr) {
        pWindow->OnSDLWindowEvent(sdlEvent);
    }
    else {
        //其他消息，除了注册的自定义消息，不处理
        if ((sdlEvent.type > SDL_EVENT_USER) && (sdlEvent.type < SDL_EVENT_LAST)) {
            //用户自定义消息
            OnUserEvent(sdlEvent);
        }
    }
}

void MessageLoop_SDL::OnUserEvent(const SDL_Event& sdlEvent)
{
    if ((sdlEvent.type <= SDL_EVENT_USER) || (sdlEvent.type >= SDL_EVENT_LAST)) {
        return;
    }
    if (sdlEvent.type != sdlEvent.user.type) {
        return;
    }
    if (sdlEvent.type != (uint32_t)sdlEvent.user.code) {
        return;
    }
    if (sdlEvent.user.windowID != 0) {
        return;
    }
    uint32_t msgId = sdlEvent.user.type;
    WPARAM wParam = (WPARAM)sdlEvent.user.data1;
    LPARAM lParam = (LPARAM)sdlEvent.user.data2;

    auto iter = s_userMsgCallbacks.find(msgId);
    if (iter != s_userMsgCallbacks.end()) {
        SDLUserMessageCallback callback = iter->second;
        ASSERT(callback != nullptr);
        if (callback != nullptr) {
            callback(msgId, wParam, lParam);
        }
    }
}

} // namespace ui

#endif // DUILIB_BUILD_FOR_SDL
