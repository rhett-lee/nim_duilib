#include "LogUtil.h"
#include "duilib/Utils/StringUtil.h"
#include "duilib/Utils/StringConvert.h"
#include <chrono>

#ifdef DUILIB_BUILD_FOR_SDL
    #include <SDL3/SDL.h>
#endif

namespace ui 
{
/** 程序启动时的时间戳
*/
static std::chrono::steady_clock::time_point s_startTime = std::chrono::steady_clock::now();

DString LogUtil::GetTimeStamp()
{
    //从系统启动以来的时间间隔，时间精确到毫秒
    std::chrono::steady_clock::time_point nowTime = std::chrono::steady_clock::now();
    auto thisTime = std::chrono::duration_cast<std::chrono::milliseconds>(nowTime - s_startTime);
    uint64_t nTimeMs = (uint64_t)thisTime.count();
    uint32_t nHH = (uint32_t)((nTimeMs / 1000) / 60 / 60);
    //分钟、秒需要按60取模，原实现直接输出总分钟数和总秒数，会导致时间显示错误
    uint32_t nMM = (uint32_t)(((nTimeMs / 1000) / 60) % 60);
    uint32_t nSS = (uint32_t)((nTimeMs / 1000) % 60);
    uint32_t nMS = (uint32_t)(nTimeMs % 1000);
    return StringUtil::Printf(_T("%02u:%02u:%02u.%03u "), nHH, nMM, nSS, nMS);
}

void LogUtil::Output(const DString& log, bool bPrintTime)
{
    DString logMsg;
    if (bPrintTime) {
        logMsg = GetTimeStamp() + log;
    }
    else {
        logMsg = log;
    }
#ifdef DUILIB_BUILD_FOR_WIN
    //注意：使用宽字符接口输出，logMsg是DString（非Unicode编译时为UTF-8编码），
    //直接使用OutputDebugString（Ansi版本）会导致非ASCII字符显示为乱码
    ::OutputDebugStringW(StringConvert::TToWString(logMsg).c_str());
#elif defined (DUILIB_BUILD_FOR_SDL)
    SDL_Log("%s", logMsg.c_str());
#endif
}

void LogUtil::OutputLine(const DString& log, bool bPrintTime)
{
#ifdef DUILIB_BUILD_FOR_WIN
    Output(log + _T("\r\n"), bPrintTime);
#else
    Output(log + _T("\n"), bPrintTime);
#endif
}

} // namespace ui 
