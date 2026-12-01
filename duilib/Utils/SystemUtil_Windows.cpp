#include "SystemUtil.h"

#if defined (DUILIB_BUILD_FOR_WIN) && !defined (DUILIB_BUILD_FOR_SDL)

#include "duilib/Utils/StringConvert.h"
#include "duilib/Core/Window.h"
#include "duilib/Core/Control.h"

#include <shellapi.h>

namespace ui
{

bool SystemUtil::OpenUrl(const DString& url)
{
    if (url.empty()) {
        return false;
    }
    return ::ShellExecuteW(nullptr, L"open", StringConvert::TToWString(url).c_str(), nullptr, nullptr, SW_SHOWDEFAULT) > (HINSTANCE)32;
}

bool SystemUtil::ShowMessageBox(const Window* pWindow, const DString& content, const DString& title)
{
    HWND hWnd = (pWindow != nullptr) ? pWindow->NativeWnd()->GetHWND() : nullptr;
    ::MessageBox(hWnd, StringConvert::ToWindowText(content).c_str(), StringConvert::ToWindowText(title).c_str(), MB_OK);
    return true;
}

} //namespace ui

#endif //DUILIB_BUILD_FOR_WIN
