#ifndef UI_CEF_CONTROL_CEF_MANAGER_H_
#define UI_CEF_CONTROL_CEF_MANAGER_H_

#include "duilib/Core/Callback.h"

#ifdef DUILIB_BUILD_FOR_CEF

#pragma warning (push)
#pragma warning (disable:4100)
    #include "include/cef_app.h"
    #include "include/cef_version.h"
#pragma warning (pop)

#include <vector>
#include <atomic>
#include <chrono>

namespace ui
{
/** Browser进程单例控制的回调函数（仅在Windows平台 + CEF 109版本使用，其他情况下不使用）
 * (1) 由于一个Browser进程，需要启动好多个Render子进程，资源开销比较大，所以有必要控制保证只有一个Browser进程)
 * (2) CEF 133版本及以上版本，自身有单例控制功能，只要实现接口就可以了；但CEF 109版本无此功能，允许同时存在多个Browser进程
 * @param [in] argumentList 重新启动的Browser进程的启动参数列表
 */
typedef std::function<void (const std::vector<DString>& argumentList)> OnAlreadyRunningAppRelaunchEvent;

/** 设置CEF的初始化参数的回调，可以在回调函数中修改参数
 * @param [in] settings CEF模块的初始化参数
 */
typedef std::function<void (CefSettings& settings)> OnCefSettingsEvent;

//窗口类的前置声明
class Window;

/** 管理Cef组件的初始化、销毁、消息循环
 * @copyright (c) 2016, NetEase Inc. All rights reserved
 * @author Redrain
 * @date 2016/7/19
 */
class DUILIB_API CefManager : public ui::SupportWeakCallback
{
public:
    CefManager();
    CefManager(const CefManager&) = delete;
    CefManager& operator=(const CefManager&) = delete;
protected:
    virtual ~CefManager();

public:
    /** 单例对象
    */
    static CefManager* GetInstance();

public:
    /** 设置CEF的网页缓存目录(如果不设置，则使用默认规则的缓存目录)
    *   可以是相对路径，如果设置了相对目录，则会在当前程序所在路径创建相应的相对目录
    *   默认规则："${程序目录}/cef_cache/${程序名称}"
    */
    virtual void SetCefCachePath(const DString& cefCachePath);

    /** 获取当前的CEF的网页缓存目录
    */
    virtual DString GetCefCachePath() const;

    /** 设置CEF模块运行库文件（libcef.dll）所在路径（仅限Windows平台，如果不设置，则使用默认规则的目录）
    *   可以是相对路径，如果设置了相对目录，则会在当前程序所在路径匹配相应的相对目录
    *   默认规则：
    *       Windows x64: "libcef_win\\x64"
    *       Windows x86: "libcef_win\\Win32"
    *       Windows x64: "libcef_win_109\\x64" (CEF 109)
    *       Windows x86: "libcef_win_109\\Win32" (CEF 109)
    */
    virtual void SetCefMoudlePath(const DString& cefMoudlePath);

    /** 获取CEF模块运行库文件所在路径
    */
    virtual DString GetCefMoudlePath() const;

    /** 设置默认语言，如果不设置的话，默认为简体中文（"zh-CN"）
    * @param [in] lang 语言字符串，比如"en-US"代表英文
    */
    virtual void SetCefLanguage(const DString& lang);

    /** 获取默认语言
    */
    virtual DString GetCefLanguage() const;

    /** 设置CEF的日志级别
    */
    virtual void SetLogSeverity(cef_log_severity_t log_severity);

    /** 获取CEF的日志级别
    */
    virtual cef_log_severity_t GetLogSeverity() const;

    /** 初始化运行环境, 需要在使用CEF模块功能前调用
    */
    virtual bool InitEnv();

    /** 初始化cef组件（整个进程只调用一次，必须在创建任何CefControl之前调用）
    * @param [in] bEnableOffScreenRendering 是否开启离屏渲染。该参数决定全局的渲染模式，初始化后不能再修改：
    *             - false：真窗口模式（控件类为CefControlNative）。CEF 直接创建原生子窗口绘制网页，
    *                      性能较好，适合普通单页嵌入；但不支持分层窗口（Windows 下不支持 WS_EX_LAYERED，
    *                      Linux/X11 下不支持带自绘阴影的 depth=32 透明窗口），窗口不能使用自绘阴影/圆角/透明，
    *                      并且原生子窗口始终位于 duilib 控件之上，无法被其他控件遮挡；
    *             - true：离屏渲染模式（控件类为CefControlOffScreen）。CEF 将网页渲染为位图后再交给 duilib 绘制，
    *                      支持分层窗口、圆角/阴影/透明、裁剪和复杂的 z-order，适合多标签浏览器等场景，
    *                      但渲染与输入事件转发由 duilib 接管，性能略低于真窗口模式。
    *             注意：Linux + SDL 环境下，如果 SDL 使用 Wayland 视频驱动，真窗口模式无法嵌入（CEF 只支持
    *                  嵌入 X11 窗口），此时即使传入 false 也会自动切换为离屏渲染；实际生效的模式可通过
    *                  IsEnableOffScreenRendering() 获取。
    * @param [in] appName 产品名称标识符（必选参数，不可为空，用于生成CEF的缓存路径和控制进程唯一性）
    * @param [in] argc 程序启动时的参数个数(仅Linux环境使用，其他平台可传入0)
    * @param [in] argv 程序启动时的参数列表(仅Linux环境使用，其他平台可传入nullptr)
    * @param [in] callback CEF模块设置参数的回调函数，用于应用层修改初始化参数
    * @param [in] nExitCode 当函数返回false时，进程的退出码
    * @return bool true 继续运行，false 应该结束程序
    */
    virtual bool Initialize(bool bEnableOffScreenRendering,
                            const DString& appName,
                            int argc,
                            char** argv,
                            OnCefSettingsEvent callback,
                            int32_t& nExitCode);

    /** 清理cef组件
    */
    virtual void UnInitialize();

    /** 当前CEF是否运行在多线程消息循环状态(Windows/Linux平台支持，但MacOS不支持)
    */
    virtual bool IsMultiThreadedMessageLoop() const;

    /** 是否已经初始化
    */
    bool IsCefInited() const;

    /** 启动定时器，调用CEF消息处理函数：CefDoMessageLoopWork（仅限在IsMultiThreadedMessageLoop()为false时启用）
    *   如果未启用CEF的消息循环，则需要启动一个定时器保底（如果不做保底，运行不正常。OnScheduleMessagePumpWork函数的逻辑与期待不一致）
    */
    void ScheduleCefDoMessageLoopWork();

    /** 设置调用CEF消息处理函数定时器的时间间隔（毫秒）
    */
    void SetCefDoMessageLoopWorkDelayMs(int32_t nCefDoMessageLoopWorkDelayMs);

    /** 获取调用CEF消息处理函数定时器的时间间隔（毫秒）
    */
    int32_t GetCefDoMessageLoopWorkDelayMs() const;

public:
    /** 绑定一个回调函数用于监听Browser进程启动事件（仅在Windows + CEF109使用，其他情况不需要设置）
    * @param [in] callback 一个回调函数，参考 OnAlreadyRunningAppRelaunchEvent 声明
    */
    virtual void SetAlreadyRunningAppRelaunch(const OnAlreadyRunningAppRelaunchEvent& callback);

    /** 获取监听Browser进程启动事件的回调函数
    */
    virtual OnAlreadyRunningAppRelaunchEvent GetAlreadyRunningAppRelaunch() const;

public:
    /** 是否开启离屏渲染(初始化后，不允许修改)
    * @return bool true 开启，false 不开启
    */
    bool IsEnableOffScreenRendering() const;

    /** 记录浏览器对象的数量（增加1）
    */
    void AddBrowserCount();

    /** 记录浏览器对象的数量（减少1）
    */
    void SubBrowserCount();

    /** 获取浏览器对象的数量
    */
    int32_t GetBrowserCount();

    /** 窗口关闭时，处理该窗口下的所有Browser控件，在窗口关闭前退出
    */
    void ProcessWindowCloseEvent(Window* pWindow);

    /** 在Cef浏览器对象销毁后发送QUIT消息，退出主进程的消息循环
    */
    void PostQuitMessage(int32_t nExitCode);

public:
    /** 添加CEF模块额外的启动参数(功能参见CEF的头文件：CefCommandLine::AppendSwitchWithValue函数)
    *   该函数需要在CefManager::Initialize函数前调用
    * @param [in] name 参数的名称
    * @param [in] value 参数的取值
    */
    void AppendSwitchWithValue(const DString& name, const DString& value);

    /** 获取CEF模块额外的启动参数
    */
    const std::vector<std::pair<DString, DString>>& GetSwitchWithValues() const;

public:
    /** CEF的进程类型
    *   BrowserProcess：Browser进程（主进程）
    *   RendererProcess：Render子进程
    *   ZygoteProcess：Zygote进程（Linux平台使用）
    *   OtherProcess：其他进程
    */
    enum ProcessType
    {
        BrowserProcess,
        RendererProcess,
        ZygoteProcess,
        OtherProcess,
    };

    /** 解析命令行中的CEF进程类型
    */
    static ProcessType GetProcessType(CefRefPtr<CefCommandLine> commandLine);

public:
    /** 设置是否允许F12快捷键(开发者工具)
    */
    void SetEnableF12(bool bEnableF12);

    /** 是否允许F12快捷键(开发者工具)
    */
    bool IsEnableF12() const;

    /** 设置是否允许F11快捷键(全屏/退出全屏)
    */
    void SetEnableF11(bool bEnableF11);

    /** 是否允许F11快捷键(页面全屏/退出页面全屏)
    */
    bool IsEnableF11() const;

protected:
    /** 生成CEF配置数据
    */
    virtual void GetCefSetting(CefSettings& settings);

private:
    /** CEF的网页缓存目录(如果不设置，则使用默认规则的缓存目录)
    *   默认规则："${程序目录}/cef_cache/${程序名称}"
    */
    DString m_cefCachePath;

    /** 设置CEF模块运行库文件（libcef.dll）所在路径（仅限Windows平台，如果不设置，则使用默认规则的目录）
    */
    DString m_cefMoudlePath;

    /** 应用程序名称
    */
    DString m_appName;

    /** CEF的默认语言
    */
    DString m_lang;

    /** CEF配置的回调函数
    */
    OnCefSettingsEvent m_cefSettingCallback;

    /** CEF模块的额外启动参数
    */
    std::vector<std::pair<DString, DString>> m_cefSwitchWithValues;

    /** CEF的日志级别
    */
    cef_log_severity_t m_logSeverity;

    /** 浏览器控件的计数器
    */
    std::atomic<int32_t> m_browserCount;

    /** 设置调用CEF消息处理函数定时器的时间间隔（毫秒）
    */
    int32_t m_nCefDoMessageLoopWorkDelayMs;

    /** 退出时的编码
    */
    int32_t m_nExitCode;

    /** 是否设置了CEF的网页缓存目录
    */
    bool m_bHasCefCachePath;

    /** 是否启用离屏渲染(初始化后，不允许修改)
    */
    bool m_bEnableOffScreenRendering;

    /** 是否已经初始化
    */
    bool m_bCefInit;

    /** CEF消息队列是否为空
    */
    bool m_bCefMessageLoopEmpty;

    /** 是否允许F12快捷键(开发者工具)
    */
    bool m_bEnableF12;

    /** 是否允许F11快捷键(页面全屏 / 退出页面全屏)
    */
    bool m_bEnableF11;

#ifdef DUILIB_BUILD_FOR_MACOS
    /** 开始退出的时间戳
    */
    std::chrono::steady_clock::time_point m_exitTime;

    /** 是否正在退出
    */
    bool m_bExiting;
#endif
};

} //namespace ui

#endif //DUILIB_BUILD_FOR_CEF
#endif //UI_CEF_CONTROL_CEF_MANAGER_H_
