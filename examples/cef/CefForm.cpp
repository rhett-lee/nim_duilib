#include "CefForm.h"

#ifdef DUILIB_BUILD_FOR_SDL
    #include <iostream>
#endif

bool IsEnableOffScreenRendering()
{
#ifdef DUILIB_BUILD_FOR_WIN
    //Windows平台：使用真窗口(子窗口)模式
    return false;
#else
    //非Windows平台：不使用真窗口(子窗口)模式，直接使用离屏渲染
    return true;
#endif
}

CefForm::CefForm()
{
    m_pCefControl = nullptr;
    m_pCefControlDev = nullptr;
    m_pDevToolBtn = nullptr;
    m_pUrlBar = nullptr;
    m_pTitleLabel = nullptr;
    m_pBtnBack = nullptr;
    m_pBtnForward = nullptr;
    m_pBtnRefresh = nullptr;
    m_pBtnStop = nullptr;
}

CefForm::~CefForm()
{
}

DString CefForm::GetSkinFolder()
{
    return _T("cef");
}

DString CefForm::GetSkinFile()
{
    return _T("cef.xml");
}

void CefForm::GetCreateWindowAttributes(ui::WindowCreateAttributes& createAttributes)
{
    BaseClass::GetCreateWindowAttributes(createAttributes);

    if (!IsEnableOffScreenRendering()) {
        //真窗口(子窗口)模式：窗口不能是分层窗口，否则CEF创建的子窗口会失败，网页无法显示
        //(Windows下为WS_EX_LAYERED，Linux/X11下为SDL_WINDOW_TRANSPARENT的depth=32窗口)
        createAttributes.m_bIsLayeredWindow = false;
        createAttributes.m_bIsLayeredWindowDefined = true;
    }
}

void CefForm::OnInitWindow()
{
#if defined (DUILIB_BUILD_FOR_LINUX_LIKE)
    if (!IsEnableOffScreenRendering()) {
        //Linux(X11)下真窗口(子窗口)模式不能使用自绘阴影：
        //窗口已按非分层窗口创建，这里把阴影类型设置为"none"，避免阴影区域显示异常
        SetShadowType(ui::ShadowType::kShadowNone);
    }
#endif

    // 监听鼠标单击事件
    GetRoot()->AttachBubbledEvent(ui::kEventClick, UiBind(&CefForm::OnClicked, this, std::placeholders::_1), 0);

    // 从 XML 中查找指定控件
    m_pCefControl = dynamic_cast<ui::CefControl*>(FindControl(_T("cef_control")));
    m_pCefControlDev = dynamic_cast<ui::CefControl*>(FindControl(_T("cef_control_dev")));
    m_pDevToolBtn = dynamic_cast<ui::Button*>(FindControl(_T("btn_dev_tool")));
    m_pUrlBar = dynamic_cast<ui::UrlBar*>(FindControl(_T("url_bar")));
    m_pTitleLabel = dynamic_cast<ui::Label*>(FindControl(_T("title_bar_title")));
    m_pBtnBack = dynamic_cast<ui::Button*>(FindControl(_T("btn_back")));
    m_pBtnForward = dynamic_cast<ui::Button*>(FindControl(_T("btn_forward")));
    m_pBtnRefresh = dynamic_cast<ui::Button*>(FindControl(_T("btn_refresh")));
    m_pBtnStop = dynamic_cast<ui::Button*>(FindControl(_T("btn_stop")));
    ASSERT(m_pDevToolBtn != nullptr);
    //ASSERT(m_pUrlBar != nullptr);

    //地址栏提交网址后执行导航
    if (m_pUrlBar != nullptr) {
        m_pUrlBar->AttachUrlChanged(UiBind(&CefForm::OnNavigate, this, std::placeholders::_1));
    }

    //初始状态：不允许后退、前进；显示刷新按钮，隐藏停止按钮
    if (m_pBtnBack != nullptr) {
        m_pBtnBack->SetEnabled(false);
    }
    if (m_pBtnForward != nullptr) {
        m_pBtnForward->SetEnabled(false);
    }
    if (m_pBtnRefresh != nullptr) {
        m_pBtnRefresh->SetVisible(true);
    }
    if (m_pBtnStop != nullptr) {
        m_pBtnStop->SetVisible(false);
    }

    if (m_pCefControl != nullptr) {
        m_pCefControl->SetCefEventHandler(this);
        if (m_pCefControlDev != nullptr) {
            //m_pCefControl的开发者工具，显示在m_pCefControlDev这个控件中
            m_pCefControl->SetDevToolsView(m_pCefControlDev);
        }

        //URL变化事件
        m_pCefControl->AttachMainUrlChange(UiBind(&CefForm::OnMainUrlChange, this, std::placeholders::_1, std::placeholders::_2));
    }

    if (m_pCefControl != nullptr) {
        m_pCefControl->AttachDevToolAttachedStateChange(UiBind(&CefForm::OnDevToolVisibleStateChanged, this, std::placeholders::_1, std::placeholders::_2));
    }
    if (m_pCefControlDev != nullptr) {
        m_pCefControlDev->SetFadeVisible(false);
    }

    //设置控制主进程单例的回调函数
    ui::CefManager::GetInstance()->SetAlreadyRunningAppRelaunch(UiBind(&CefForm::OnAlreadyRunningAppRelaunch, this, std::placeholders::_1));

    if (!ui::CefManager::GetInstance()->IsEnableOffScreenRendering()) {
        //处理控件多焦点问题（由于cef控件是子窗口模式，duilib内部无法自己完成这个功能）
        AttachWindowKillFocusMsg([this](const ui::EventArgs& args) {
            //当窗口失去焦点的时候，让界面中的控件失去焦点，避免出现网页与界面控件同时处于焦点状态的问题
            KillFocusControl();
            return true;
            });
    }

    //页面全屏
    ui::Button* pFullscreenBtn = dynamic_cast<ui::Button*>(FindControl(_T("btn_view_fullscreen")));
    if (pFullscreenBtn != nullptr) {
        pFullscreenBtn->AttachClick([this](const ui::EventArgs&) {
            if (m_pCefControl != nullptr) {
                this->SetFullscreenControl(m_pCefControl);
            }
            return true;
            });
    }

#ifdef DUILIB_BUILD_FOR_SDL
    //显示SDL的基本信息
    DString driverName = GetVideoDriverName();
    DString renderName = GetWindowRenderName();
    DString logMsg = ui::StringUtil::Printf(_T("[SDL: VideoDriver:\"%s\", RenderName:\"%s\"]"), driverName.c_str(), renderName.c_str());
    std::cout << logMsg << std::endl;
#endif
}

void CefForm::OnPreCloseWindow()
{
    //关闭窗口时，先关闭该窗口关联的所有Browser对象
    ui::CefManager::GetInstance()->ProcessWindowCloseEvent(this);
}

void CefForm::OnCloseWindow()
{   
    //关闭窗口后，退出主线程的消息循环，关闭程序    
    ui::CefManager::GetInstance()->PostQuitMessage(0L);
}

LRESULT CefForm::OnKeyDownMsg(ui::VirtualKeyCode vkCode, uint32_t modifierKey, const ui::NativeMsg& nativeMsg, bool& bHandled)
{
    if (vkCode == ui::kVK_F11) {
        if (ui::CefManager::GetInstance()->IsEnableF11()) {
            //页面全屏或者退出全屏
            if (IsWindowFullscreen() && (GetFullscreenControl() != nullptr)) {
                bHandled = true;
                ExitControlFullscreen();
            }
            else {
                //当前页面，全屏显示
                if (m_pCefControl != nullptr) {
                    bHandled = true;
                    SetFullscreenControl(m_pCefControl);
                }
            }
        }
    }
    else if (vkCode == ui::kVK_F12) {
        if (ui::CefManager::GetInstance()->IsEnableF12()) {
            //显示或者隐藏开发者工具
            bHandled = true;
            SwitchShowDevTools();
        }
    }
    if (bHandled) {
        return 0;
    }
    return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

void CefForm::SwitchShowDevTools()
{
    if (m_pCefControl != nullptr) {
        if (m_pCefControl->IsAttachedDevTools()) {
            m_pCefControl->DettachDevTools();
            if (m_pCefControlDev != nullptr) {
                m_pCefControlDev->SetFadeVisible(false);
            }
        }
        else {
            m_pCefControl->AttachDevTools();
        }
    }
}

void CefForm::OnAlreadyRunningAppRelaunch(const std::vector<DString>& argumentList)
{
    if (ui::GlobalManager::Instance().IsInUIThread()) {
        //CEF 133版本会调用此接口
        SetWindowForeground();
        if (!argumentList.empty()) {
            //只处理第一个参数
            DString url = argumentList[0];
            if (m_pCefControl != nullptr) {                
                m_pCefControl->LoadURL(url);
                m_pCefControl->SetFocus();
            }
        }
    }
    else {
        //转发到UI线程处理
        ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefForm::OnAlreadyRunningAppRelaunch, this, argumentList));
    }
}

bool CefForm::OnClicked(const ui::EventArgs& msg)
{
    if (msg.GetSender() == nullptr) {
        return false;
    }
    DString name = msg.GetSender()->GetName();

    if (name == _T("btn_dev_tool")) {
        SwitchShowDevTools();
        return true;
    }
    else if (name == _T("btn_back")) {
        if (m_pCefControl != nullptr) {
            m_pCefControl->GoBack();
        }
        return true;
    }
    else if (name == _T("btn_forward")) {
        if (m_pCefControl != nullptr) {
            m_pCefControl->GoForward();
        }
        return true;
    }
    else if (name == _T("btn_navigate")) {
        //提交地址栏中的输入（触发 kEventUrlChanged 事件后执行导航）
        if (m_pUrlBar != nullptr) {
            m_pUrlBar->Submit();
        }
        return true;
    }
    else if (name == _T("btn_refresh")) {
        if (m_pCefControl != nullptr) {
            m_pCefControl->Refresh();
        }
        return true;
    }
    else if (name == _T("btn_stop")) {
        if (m_pCefControl != nullptr) {
            m_pCefControl->StopLoad();
        }
        return true;
    }
    // 未处理的点击事件继续向上传递
    return false;
}

bool CefForm::OnNavigate(const ui::EventArgs& /*msg*/)
{
    if ((m_pUrlBar == nullptr) || (m_pCefControl == nullptr)) {
        return true;
    }

    //UrlBar 已完成网址归一化（补全协议、本地路径转 file://、搜索模板），直接导航
    DString url = m_pUrlBar->GetUrl();
    if (url.empty()) {
        return true;
    }
    m_pCefControl->LoadURL(url);
    m_pCefControl->SetFocus();
    return true;
}

void CefForm::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void CefForm::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void CefForm::OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefFrame> frame,
                                  CefRefPtr<CefContextMenuParams> params,
                                  CefRefPtr<CefMenuModel> model)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

bool CefForm::OnContextMenuCommand(CefRefPtr<CefBrowser> browser,
                                   CefRefPtr<CefFrame> frame,
                                   CefRefPtr<CefContextMenuParams> params,
                                   int command_id,
                                   cef_event_flags_t event_flags)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return false;
}
    
void CefForm::OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

void CefForm::OnTitleChange(CefRefPtr<CefBrowser> browser, const DString& title)
{
    ui::GlobalManager::Instance().AssertUIThread();
    if (m_pTitleLabel != nullptr) {
        m_pTitleLabel->SetText(title);
    }
}
    
void CefForm::OnUrlChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const DString& url)
{
    ui::GlobalManager::Instance().AssertUIThread();
}
    
void CefForm::OnMainUrlChange(const DString& oldUrl, const DString& newUrl)
{
    ui::GlobalManager::Instance().AssertUIThread();
    if (m_pUrlBar != nullptr) {
        m_pUrlBar->SetUrl(newUrl);
    }
}
    
void CefForm::OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString>& icon_urls)
{
    ui::GlobalManager::Instance().AssertUIThread();
}
        
void CefForm::OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool bFullscreen)
{
    ui::GlobalManager::Instance().AssertUIThread();
}
    
void CefForm::OnStatusMessage(CefRefPtr<CefBrowser> browser, const DString& value)
{
    ui::GlobalManager::Instance().AssertUIThread();
}
    
void CefForm::OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress)
{
    ui::GlobalManager::Instance().AssertUIThread();
}
    
void CefForm::OnMediaAccessChange(CefRefPtr<CefBrowser> browser, bool has_video_access, bool has_audio_access)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

bool CefForm::OnDragEnter(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> dragData, CefDragHandler::DragOperationsMask mask)
{
    m_dropFileList.clear();
    if ((dragData != nullptr) && dragData->IsFile()){
        //拖入文件操作
#if CEF_VERSION_MAJOR > 109
        //CEF高于109版本时，支持获取文件的完整路径
        dragData->GetFilePaths(m_dropFileList);
#else
        //CEF 109版本时，只支持获取文件名，不支持获取文件的完整路径
        dragData->GetFileNames(m_dropFileList);
#endif
    }
    return false;
}

void CefForm::OnDraggableRegionsChanged(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const std::vector<CefDraggableRegion>& regions)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

bool CefForm::OnBeforePopup(CefRefPtr<CefBrowser> browser,
                            CefRefPtr<CefFrame> frame,
                            int popup_id,
                            const CefString& target_url,
                            const CefString& target_frame_name,
                            CefLifeSpanHandler::WindowOpenDisposition target_disposition,
                            bool user_gesture,
                            const CefPopupFeatures& popupFeatures,
                            CefWindowInfo& windowInfo,
                            CefRefPtr<CefClient>& client,
                            CefBrowserSettings& settings,
                            CefRefPtr<CefDictionaryValue>& extra_info,
                            bool* no_javascript_access)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if (!user_gesture) {
        //自动弹窗，直接拦截
        return true;
    }
#if CEF_VERSION_MAJOR > 109
    if (target_disposition == CEF_WOD_NEW_POPUP) {
#else
    if (target_disposition == WOD_NEW_POPUP) {
#endif
        //打开新的弹出窗口（这会使browser->IsPopup()返回 true）
        Dpi().ScaleInt(windowInfo.bounds.height);
        Dpi().ScaleInt(windowInfo.bounds.width);
        return false;
    }
    else if ((browser != nullptr) && (browser->GetMainFrame() != nullptr) && !target_url.empty()) {
        //导航到弹出网址
        browser->GetMainFrame()->LoadURL(target_url);
    }
    return true;
}

void CefForm::OnBeforePopupAborted(CefRefPtr<CefBrowser> browser, int popup_id)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

bool CefForm::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
                             CefRefPtr<CefFrame> frame,
                             CefRefPtr<CefRequest> request,
                             bool user_gesture,
                             bool is_redirect)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return false;
}

cef_return_value_t CefForm::OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
                                                 CefRefPtr<CefFrame> frame,
                                                 CefRefPtr<CefRequest> request,
                                                 CefRefPtr<CefCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_IO));
    return RV_CONTINUE;
}

void CefForm::OnResourceRedirect(CefRefPtr<CefBrowser> browser,
                                 CefRefPtr<CefFrame> frame,
                                 CefRefPtr<CefRequest> request,
                                 CefRefPtr<CefResponse> response,
                                 CefString& new_url)
{
    ASSERT(CefCurrentlyOn(TID_IO));
}
    
bool CefForm::OnResourceResponse(CefRefPtr<CefBrowser> browser,
                                 CefRefPtr<CefFrame> frame,
                                 CefRefPtr<CefRequest> request,
                                 CefRefPtr<CefResponse> response)
{
    ASSERT(CefCurrentlyOn(TID_IO));
    return false;
}

void CefForm::OnResourceLoadComplete(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefRequest> request,
                                     CefRefPtr<CefResponse> response,
                                     cef_urlrequest_status_t status,
                                     int64_t received_content_length)
{
    ASSERT(CefCurrentlyOn(TID_IO));
}

void CefForm::OnProtocolExecution(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefFrame> frame,
                                  CefRefPtr<CefRequest> request,
                                  bool& allow_os_execution)
{
    ASSERT(CefCurrentlyOn(TID_IO));
}

void CefForm::OnLoadingStateChange(CefRefPtr<CefBrowser> browser, bool isLoading, bool canGoBack, bool canGoForward)
{
    ui::GlobalManager::Instance().AssertUIThread();

    //更新前进、后退按钮的状态
    if (m_pBtnBack != nullptr) {
        m_pBtnBack->SetEnabled(canGoBack);
    }
    if (m_pBtnForward != nullptr) {
        m_pBtnForward->SetEnabled(canGoForward);
    }

    //加载状态变化时，切换"刷新"和"停止"按钮
    if (m_pBtnRefresh != nullptr) {
        m_pBtnRefresh->SetVisible(!isLoading);
    }
    if (m_pBtnStop != nullptr) {
        m_pBtnStop->SetVisible(isLoading);
    }
}
    
void CefForm::OnLoadStart(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, cef_transition_type_t transition_type)
{
    ui::GlobalManager::Instance().AssertUIThread();
}
    
void CefForm::OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode)
{
    // 注册方法提供前端调用
    if (m_pCefControl != nullptr) {
        //显示MessageBox
        m_pCefControl->RegisterCppFunc(_T("ShowMessageBox"), ToWeakCallback([this](const std::string& params, ui::ReportResultFunction callback) {
            //C++ 接收到 JavaScript 发来的消息
            DString value = ui::StringConvert::UTF8ToT(params);
            ui::SystemUtil::ShowMessageBox(this, value.c_str(), _T("C++ receives the message sent by JavaScript."));
            callback(false, R"({ "message": "Success." })");
            }));

        //接收网页端的文件拖入操作
        m_pCefControl->RegisterCppFunc(_T("OnDropFilesToBrowser"), ToWeakCallback([this](const std::string& params, ui::ReportResultFunction callback) {
            DString jsonDropFileList = ui::StringConvert::UTF8ToT(params);            
            callback(false, R"({ "message": "Success." })");
            OnDropFiles(jsonDropFileList);
            }));
    }
}

void CefForm::OnDropFiles(const DString& jsonDropFileList)
{
    //C++ 接收到 JavaScript 发来的消息
    ui::SystemUtil::ShowMessageBox(this, jsonDropFileList.c_str(), _T("CefForm::OnDropFiles: C++ receives the message sent by JavaScript."));
    //业务处理
    //1. 解析json，从jsonDropFileList中解析出文件名和文件大小（网页端无法获取到文件的本地路径）
    //2. 比较两个文件列表（m_dropFileList, jsonDropFileList）中的文件是否一致（文件个数，文件名，文件大小）
    //3. 按m_dropFileList列表中的文件路径，处理业务
}
    
void CefForm::OnLoadError(CefRefPtr<CefBrowser> browser,
                          CefRefPtr<CefFrame> frame,
                          cef_errorcode_t errorCode,
                          const DString& errorText,
                          const DString& failedUrl)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void CefForm::OnDevToolAttachedStateChange(bool bVisible)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

bool CefForm::OnCanDownload(CefRefPtr<CefBrowser> browser,
                            const CefString& url,
                            const CefString& request_method)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return true;
}

bool CefForm::OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefDownloadItem> download_item,
                               const CefString& suggested_name,
                               CefRefPtr<CefBeforeDownloadCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return true;
}

void CefForm::OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                                CefRefPtr<CefDownloadItem> download_item,
                                CefRefPtr<CefDownloadItemCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

bool CefForm::OnFileDialog(CefRefPtr<CefBrowser> browser,
                           cef_file_dialog_mode_t mode,
                           const CefString& title,
                           const CefString& default_file_path,
                           const std::vector<CefString>& accept_filters,
                           const std::vector<CefString>& accept_extensions,
                           const std::vector<CefString>& accept_descriptions,
                           CefRefPtr<CefFileDialogCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return false;
}

void CefForm::OnDocumentAvailableInMainFrame(CefRefPtr<CefBrowser> browser)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void CefForm::OnDownloadFavIconFinished(CefRefPtr<CefBrowser> browser,
                                        const CefString& image_url,
                                        int http_status_code,
                                        CefRefPtr<CefImage> image)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void CefForm::OnDevToolVisibleStateChanged(bool bVisible, bool bPopup)
{
    ui::GlobalManager::Instance().AssertUIThread();
    if (bPopup || !bVisible) {
        if (m_pCefControlDev != nullptr) {
            m_pCefControlDev->SetFadeVisible(false);
        }
    }
    else if (bVisible && !bPopup) {
        if (m_pCefControlDev != nullptr) {
            m_pCefControlDev->SetFadeVisible(true);
        }
    }
}
