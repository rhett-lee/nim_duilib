#include "duilib/Utils/TrayIcon.h"

namespace ui
{

TrayIcon::TrayIcon():
    m_messageCallback(nullptr)
{
}

TrayIcon::~TrayIcon()
{
}

bool TrayIcon::IsMessageSupported(TrayIconMessageType msgType)
{
#ifdef DUILIB_BUILD_FOR_SDL
    //SDL实现只支持单击类消息
    return (msgType == TrayIconMessageType::kLeftClick) ||
           (msgType == TrayIconMessageType::kRightClick) ||
           (msgType == TrayIconMessageType::kMiddleClick);
#else
    UNUSED_VARIABLE(msgType);
    return true;
#endif
}

void TrayIcon::SetMessageCallback(TrayIconMessageCallback callback)
{
    m_messageCallback = callback;
}

void TrayIcon::NotifyMessage(TrayIconMessageType msgType, int32_t x, int32_t y)
{
    if (m_messageCallback) {
        m_messageCallback(msgType, x, y);
    }
}

} //namespace ui
