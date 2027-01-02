#include "RichEdit_Windows.h"
#include "RichEditHost_Windows.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Core/Window.h"
#include "duilib/Core/WindowMessage.h"
#include "duilib/Core/ControlDropTarget.h"
#include "duilib/Core/ScrollBar.h"
#include "duilib/Utils/StringUtil.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/AttributeUtil.h"
#include "duilib/Utils/BitmapHelper_Windows.h"
#include "duilib/Utils/PerformanceUtil.h"
#include "duilib/Render/IRender.h"
#include "duilib/Render/AutoClip.h"
#include "duilib/Animation/AnimationManager.h"
#include "duilib/Animation/AnimationPlayer.h"
#include "duilib/Control/Menu.h"
#include "duilib/Box/VBox.h"
#include "duilib/Control/Button.h"

#if defined (DUILIB_BUILD_FOR_WIN) && !defined (DUILIB_BUILD_FOR_SDL)

#include "duilib/Core/ControlDropTargetImpl_Windows.h"
#include "duilib/Core/ControlDropTargetUtils.h"

namespace ui {

/** 拖放操作接口的实现（仅是拖入操作）
*/
class RichEditDropTarget : public ControlDropTarget_Windows
{
public:
    RichEditDropTarget(RichEdit* pRichEdit, ITextServices* pTextServices):
        m_pRichEdit(pRichEdit),
        m_pTextServices(pTextServices),
        m_nStartChar(0),
        m_nEndChar(0)
    {
    }

    //IDropTarget::DragEnter
    virtual int32_t DragEnter(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override
    {
        HRESULT hr = S_FALSE;
        if (m_pTextServices == nullptr) {
            return hr;
        }
        m_dropTextList.clear();
        m_dropFileList.clear();

        //记录选择项和滚动条位置（在取消操作时恢复原状态）
        if (m_pRichEdit != nullptr) {
            m_pRichEdit->GetSel(m_nStartChar, m_nEndChar);
            m_scrollPos = m_pRichEdit->GetScrollPos();
        }

        ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, m_dropTextList, m_dropFileList);
        if ((m_pRichEdit != nullptr) && !m_dropFileList.empty()){
            if (!m_pRichEdit->IsEnableDropFile()) {
                //不支持文件拖放操作
                return hr;
            }
            //支持文件拖放操作，直接返回
            return S_OK;
        }

        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            DWORD dwEffect = DROPEFFECT_NONE;
            if (pdwEffect != nullptr) {
                dwEffect = *pdwEffect;
            }
            hr = pDropTarget->DragEnter((IDataObject*)pDataObj, grfKeyState, POINTL{ pt.x, pt.y }, &dwEffect);
            if (pdwEffect != nullptr) {
                *pdwEffect = dwEffect;
            }
            pDropTarget->Release();
        }
        return hr;
    }

    //IDropTarget::DragOver
    virtual int32_t DragOver(uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override
    {
        HRESULT hr = S_FALSE;
        if (m_pTextServices == nullptr) {
            return hr;
        }

        if ((m_pRichEdit != nullptr) && !m_dropFileList.empty()) {
            if (!m_pRichEdit->IsEnableDropFile()) {
                //不支持文件拖放操作
                return hr;
            }
            //支持文件拖放操作，判断是否满足过滤条件
            DString fileTypes = m_pRichEdit->GetDropFileTypes();
            if (!ControlDropTargetUtils::IsFilteredFileTypes(fileTypes, m_dropFileList)) {
                //文件类型不满足过滤条件
                return hr;
            }
            //支持文件拖放操作，直接返回
            return S_OK;
        }
        if ((m_pRichEdit != nullptr) && !m_dropTextList.empty()) {
            //拖入文本操作：进行有效性判断
            if (!m_pRichEdit->IsMultiLine()) {
                if (m_dropTextList.size() > 1) {
                    //拖入为多行文本，无效
                    return hr;
                }
            }
            if (m_pRichEdit->IsNumberOnly()) {
                //数字模式
                if (m_dropTextList.size() > 1) {
                    //拖入为多行文本，无效
                    return hr;
                }

                DString dropText = m_dropTextList.front();
                if (!dropText.empty()) {
                    size_t count = dropText.size();
                    for (size_t index = 0; index < count; ++index) {
                        if (dropText[index] == L'\0') {
                            break;
                        }
                        if ((dropText[index] > L'9') || (dropText[index] < L'0')) {
                            //有不是数字的字符，禁止拖入
                            return hr;
                        }
                    }
                }
            }
            DString limitChars = m_pRichEdit->GetLimitChars();
            if (!limitChars.empty()) {
                //有设置限制字符
                for (const DString& dropText: m_dropTextList) {
                    size_t count = dropText.size();
                    for (size_t index = 0; index < count; ++index) {
                        if (dropText[index] == L'\0') {
                            break;
                        }
                        bool bMatch = false;
                        for (const DString::value_type ch : limitChars) {
                            if (ch == dropText[index]) {
                                bMatch = true;
                                break;
                            }
                        }
                        if (!bMatch) {
                            //有不是有效的字符，禁止拖入
                            return hr;
                        }
                    }
                }
            }
        }

        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            //转接给文字服务
            DWORD dwEffect = DROPEFFECT_NONE;
            if (pdwEffect != nullptr) {
                dwEffect = *pdwEffect;
            }
            hr = pDropTarget->DragOver(grfKeyState, POINTL{ pt.x, pt.y }, &dwEffect);
            if (pdwEffect != nullptr) {
                *pdwEffect = dwEffect;
            }
            pDropTarget->Release();
            pDropTarget = nullptr;

            if ((hr == S_OK) && (dwEffect != DROPEFFECT_NONE)) {
                //在成功时，设置当前RichEdit控件的光标到鼠标所在位置，方便查看拖放目标位置
                if (m_pRichEdit != nullptr) {
                    UiPoint clientPt = pt;
                    m_pRichEdit->ScreenToClient(clientPt);
                    if (!m_pRichEdit->IsFocused()) {
                        //必须设置为焦点控件，否则CharFromPos会失败
                        m_pRichEdit->SetFocus();
                    }                    
                    int32_t pos = m_pRichEdit->CharFromPos(clientPt);
                    if (pos >= 0) {
                        UiPoint charPt = m_pRichEdit->PosFromChar(pos);
                        m_pRichEdit->SetCaretPos(charPt.x, charPt.y);
                        m_pRichEdit->ShowCaret(true);
                    }
                }
            }
        }
        return hr;
    }

    //IDropTarget::DragLeave
    virtual int32_t DragLeave(void) override
    {
        m_dropTextList.clear();
        m_dropFileList.clear();

        HRESULT hr = S_FALSE;
        if (m_pTextServices == nullptr) {
            return hr;
        }
        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            hr = pDropTarget->DragLeave();
            pDropTarget->Release();
        }

        //拖动离开时，恢复原来的状态
        if (m_pRichEdit != nullptr) {
            m_pRichEdit->SetSel(m_nStartChar, m_nEndChar);
            m_pRichEdit->SetScrollPos(m_scrollPos);
        }
        return hr;
    }

    //IDropTarget::Drop
    virtual int32_t Drop(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override
    {
        m_dropTextList.clear();
        m_dropFileList.clear();

        HRESULT hr = S_FALSE;

        std::vector<DString> dropTextList;
        std::vector<DString> dropFileList;
        ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, dropTextList, dropFileList);
        if (m_pRichEdit != nullptr) {
            if (!dropFileList.empty()) {
                //拖入文件操作
                if (!m_pRichEdit->IsEnableDropFile()) {
                    //不支持文件拖放操作
                    return hr;
                }
                //支持文件拖放操作，判断是否满足过滤条件
                DString fileTypes = m_pRichEdit->GetDropFileTypes();
                if (!ControlDropTargetUtils::IsFilteredFileTypes(fileTypes, dropFileList)) {
                    //文件类型不满足过滤条件
                    return hr;
                }

                //移除不支持的文件
                ControlDropTargetUtils::RemoveUnsupportedFiles(dropFileList, fileTypes);
                if (dropFileList.empty()) {
                    return hr;
                }

                ControlDropData_Windows data;
                data.m_pDataObj = pDataObj;
                data.m_grfKeyState = grfKeyState;
                UiPoint ptClient(pt);
                m_pRichEdit->ScreenToClient(ptClient);
                data.m_ptClientX = ptClient.x;
                data.m_ptClientY = ptClient.y;
                data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
                data.m_hResult = S_OK;
                data.m_bHandled = false;

                data.m_fileList = dropFileList;

                EventArgs msg;
                msg.SetSender(m_pRichEdit);
                msg.eventType = EventType::kEventDropData;
                msg.vkCode = VirtualKeyCode::kVK_None;
                msg.wParam = kControlDropTypeWindows;
                msg.lParam = (LPARAM)&data;
                msg.ptMouse = pt;
                m_pRichEdit->ScreenToClient(msg.ptMouse);
                msg.modifierKey = 0;
                msg.eventData = 0;

                m_pRichEdit->SendEventMsg(msg);
                if (pdwEffect != nullptr) {
                    *pdwEffect = data.m_dwEffect;
                }
                return data.m_hResult;
            }
        }

        if (m_pTextServices == nullptr) {
            return hr;
        }
        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            DWORD dwEffect = DROPEFFECT_NONE;
            if (pdwEffect != nullptr) {
                dwEffect = *pdwEffect;
            }
            hr = pDropTarget->Drop((IDataObject*)pDataObj, grfKeyState, POINTL{ pt.x, pt.y }, &dwEffect);
            if (pdwEffect != nullptr) {
                *pdwEffect = dwEffect;
            }
            pDropTarget->Release();
        }
        return hr;
    }

private:
    /** RichEdit接口
    */
    RichEdit* m_pRichEdit;

    /** 文字服务接口
    */
    ITextServices* m_pTextServices;

    /** 文本数据
    */
    std::vector<DString> m_dropTextList;

    /** 文件路径数据
    */
    std::vector<DString> m_dropFileList;

    /** 原来的选择状态
    */
    int32_t m_nStartChar;
    int32_t m_nEndChar;
    UiSize64 m_scrollPos;
};

RichEdit::RichEdit(Window* pWindow) :
    ScrollBox(pWindow, new Layout),
    m_pRichHost(nullptr), 
    m_bWantTab(false),
    m_bWantReturn(false),
    m_bWantCtrlReturn(false),
    m_bAllowPrompt(false),
    m_bSelAllEver(false),         
    m_bNoSelOnKillFocus(true), 
    m_bSelAllOnFocus(false),
    m_bHideSelection(false),
    m_bContextMenuShown(false),
    m_bNoCaretReadonly(false),
    m_bIsCaretVisible(false),
    m_bIsComposition(false),
    m_bFocusFromTab(false),
    m_iCaretPosX(0),
    m_iCaretPosY(0),
    m_iCaretWidth(0),
    m_iCaretHeight(0),
    m_sFontId(),
    m_sTextColor(),
    m_sDisabledTextColor(),
    m_sPromptColor(),
    m_sPromptText(),
    m_drawCaretFlag(),
    m_pFocusedImage(nullptr),
    m_bUseControlCursor(false),
    m_bEnableWheelZoom(false),
    m_bEnableDefaultContextMenu(false),
#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
    m_pControlDropTarget(nullptr),
#endif
    m_bDisableTextChangeEvent(false),
    m_maxNumber(INT64_MAX),
    m_minNumber(INT64_MIN),
    m_pSpinBox(nullptr),
    m_nSpinStep(1),
    m_pClearButton(nullptr),
    m_bClearButtonEnabled(true),
    m_pShowPasswordButton(nullptr),
    m_nFocusBottomBorderSize(0),
    m_fRowSpacingMul(1.0f),
    m_bReplaceNewline(false)
{
    //创建RichEditHost接口
    m_pRichHost = new RichEditHost(this);
    ASSERT(m_pRichHost->GetTextServices() != nullptr);
    m_richCtrl.SetTextServices(m_pRichHost->GetTextServices());

    //初始化是否隐藏选择文本
    m_bHideSelection = m_pRichHost->IsHideSelection();

    //交互控件的键盘焦点反馈：默认显示焦点框（仅在键盘操作后绘制，鼠标操作时不显示）
    SetShowFocusedRect(true);

    //交互控件默认纳入TAB键焦点循环
    SetTabStop(true);
}

RichEdit::~RichEdit()
{
#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
    if (m_pControlDropTarget != nullptr) {
        delete m_pControlDropTarget;
        m_pControlDropTarget = nullptr;
    }
#endif
    if( m_pRichHost != nullptr) {
        m_richCtrl.SetTextServices(nullptr);
        m_pRichHost->ShutdownTextServices();
        m_pRichHost->Release();
        m_pRichHost = nullptr;
    }
    if (m_pFocusedImage != nullptr) {
        delete m_pFocusedImage;
        m_pFocusedImage = nullptr;
    }
    m_pLimitChars.reset();
}

void RichEdit::SetAttribute(const DString& strName, const DString& strValue2)
{
    DString strValue = GetExpandVarStrings(strValue2);
    if (strName == _T("vscrollbar")) {
        //纵向滚动条
        if (StringUtil::IsValueTrue(strValue)) {
            EnableScrollBar(true, GetHScrollBar() != nullptr);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetVScrollBar(true);
            }
        }
        else {
            EnableScrollBar(false, GetHScrollBar() != nullptr);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetVScrollBar(false);
            }
        }
    }
    else if (strName == _T("hscrollbar")) {
        //横向滚动条
        if (StringUtil::IsValueTrue(strValue)) {
            EnableScrollBar(GetVScrollBar() != nullptr, true);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetHScrollBar(true);
            }
        }
        else {
            EnableScrollBar(GetVScrollBar() != nullptr, false);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetHScrollBar(false);
            }
        }
    }
    else if ((strName == _T("single_line")) || (strName == _T("singleline"))) {
        SetMultiLine(!StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("multi_line")) || (strName == _T("multiline"))) {
        SetMultiLine(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("readonly")) {
        SetReadOnly(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("password")) {
        SetPasswordMode(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("show_password")) {
        SetShowPassword(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("password_char")) {
        if (!strValue.empty()) {
            SetPasswordChar(strValue.front());
        }
    }
    else if (strName == _T("flash_password_char")) {
        SetFlashPasswordChar(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("number_only")) || (strName == _T("number"))) {
        SetNumberOnly(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("max_number")) {
        SetMaxNumber(StringUtil::StringToInt64(strValue));
    }
    else if (strName == _T("min_number")) {
        SetMinNumber(StringUtil::StringToInt64(strValue));
    }
    else if (strName == _T("number_format")) {
        SetNumberFormat64(strValue);
    }
    else if (strName == _T("text_align")) {
        //水平方向对齐方式
        if (strValue.find(_T("left")) != DString::npos) {
            SetTextHAlignType(HorAlignType::kAlignLeft);
        }        
        else if (strValue.find(_T("hcenter")) != DString::npos) {
            SetTextHAlignType(HorAlignType::kAlignCenter);
        }
        else if (strValue.find(_T("right")) != DString::npos) {
            SetTextHAlignType(HorAlignType::kAlignRight);
        }

        //垂直方向对齐方式
        if (strValue.find(_T("top")) != DString::npos) {
            SetTextVAlignType(VerAlignType::kAlignTop);
        }        
        else if (strValue.find(_T("vcenter")) != DString::npos) {
            SetTextVAlignType(VerAlignType::kAlignCenter);
        }
        else if (strValue.find(_T("bottom")) != DString::npos) {
            SetTextVAlignType(VerAlignType::kAlignBottom);
        }
    }
    else if ((strName == _T("text_padding")) || (strName == _T("textpadding"))) {
        UiPadding rcTextPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcTextPadding);
        SetTextPadding(rcTextPadding, true);
    }
    else if ((strName == _T("text_color")) || (strName == _T("normal_text_color")) || (strName == _T("normaltextcolor"))) {
        SetTextColor(strValue);
    }
    else if ((strName == _T("disabled_text_color")) || (strName == _T("disabledtextcolor"))) {
        SetDisabledTextColor(strValue);
    }
    else if ((strName == _T("caret_color")) || (strName == _T("caretcolor"))) {
        //设置光标的颜色
        SetCaretColor(strValue);
    }
    else if ((strName == _T("prompt_mode")) || (strName == _T("promptmode"))) {
        //提示模式
        m_bAllowPrompt = (StringUtil::IsValueTrue(strValue)) ? true : false;
    }
    else if ((strName == _T("prompt_color")) || (strName == _T("promptcolor"))) {
        //提示文字的颜色
        m_sPromptColor = strValue;
    }
    else if ((strName == _T("prompt_text")) || (strName == _T("prompttext"))) {
        //提示文字
        SetPromptText(strValue);
    }
    else if ((strName == _T("prompt_text_id")) || (strName == _T("prompt_textid")) || (strName == _T("prompttextid"))) {
        //提示文字ID
        SetPromptTextId(strValue);
    }
    else if ((strName == _T("focused_image")) || (strName == _T("focusedimage"))) {
        SetFocusedImage(strValue);
    }
    else if (strName == _T("font")) {
        SetFontId(strValue);
    }
    else if (strName == _T("text")) {
        if (IsReplaceNewline()) {
            //将反斜杠+n这两个字符替换成换行符
            StringUtil::ReplaceAll(_T("\\n"), _T("\n"), strValue);
        }
        SetText(strValue);
    }
    else if ((strName == _T("text_id")) || (strName == _T("textid"))) {
        DString strText = GlobalManager::Instance().Lang().GetStringByID(strValue);
        if (IsReplaceNewline()) {
            //将反斜杠+n这两个字符替换成换行符
            StringUtil::ReplaceAll(_T("\\n"), _T("\n"), strText);
        }
        SetText(strText);
    }
    else if ((strName == _T("want_tab")) || (strName == _T("wanttab"))) {
        SetWantTab(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("want_return")) || (strName == _T("want_return_msg")) || (strName == _T("wantreturnmsg"))) {
        SetWantReturn(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("want_ctrl_return")) || (strName == _T("return_msg_want_ctrl")) || (strName == _T("returnmsgwantctrl"))) {
        SetWantCtrlReturn(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("limit_text")) || (strName == _T("max_char")) || (strName == _T("maxchar"))) {
        //限制最多字符数
        SetLimitText(StringUtil::StringToInt32(strValue));
    }
    else if (strName == _T("limit_chars")) {
        //限制允许输入哪些字符
        SetLimitChars(strValue);
    }
    else if (strName == _T("word_wrap")) {
        //是否自动换行
        SetWordWrap(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("no_caret_readonly")) {
        //只读模式，不显示光标
        SetNoCaretReadonly();
    }
    else if (strName == _T("default_context_menu")) {
        //是否使用默认的右键菜单
        SetEnableDefaultContextMenu(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("spin_class")) {
        SetSpinClass(strValue);
    }
    else if (strName == _T("clear_btn_class")) {
        SetClearBtnClass(strValue);
    }
    else if (strName == _T("show_password_btn_class")) {
        SetShowPasswordBtnClass(strValue);
    }
    else if (strName == _T("wheel_zoom")) {
        //设置是否允许Ctrl + 滚轮来调整缩放比例
        SetEnableWheelZoom(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("hide_selection")) {
        //是否隐藏选择内容
        SetHideSelection(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("focused_bottom_border_size")) || (strName == _T("focus_bottom_border_size"))) {
        //焦点状态时，底部边框的大小
        SetFocusedBottomBorderSize(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == _T("focused_bottom_border_color")) || (strName == _T("focus_bottom_border_color"))) {
        //焦点状态时，底部边框的颜色
        SetFocusedBottomBorderColor(strValue);
    }
    else if ((strName == _T("select_all_on_focused")) || (strName == _T("select_all_on_focus"))) {
        //获取焦点的时候，是否全选
        SetSelAllOnFocus(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("row_spacing_mul")) {
        SetRowSpacingMul(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == _T("row_spacing_add")) {
        //不支持该属性，忽略
    }
    else if (strName == _T("enable_drag_out")) {
        //不支持该属性，忽略
    }
    else if (strName == _T("replace_newline")) {
        // 设置是否替换换行符(将字符串"\\n"替换为换行符"\n"
        SetReplaceNewline(StringUtil::IsValueTrue(strValue));
    }

#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
    else if (strName == _T("zoom")) {
        //缩放比例：
        //设置缩放比例：设 wParam：缩放比例的分子，lParam：缩放比例的分母，
        // "wParam,lParam" 表示按缩放比例分子/分母显示的缩放，取值范围：1/64 < (wParam / lParam) < 64。
        // 举例：则："0,0"表示关闭缩放功能，"2,1"表示放大到200%，"1,2"表示缩小到50% 
        UiSize zoomValue;
        AttributeUtil::ParseSizeValue(strValue.c_str(), zoomValue);
        if ((zoomValue.cx >= 0) && (zoomValue.cx <= 64) &&
            (zoomValue.cy >= 0) && (zoomValue.cy <= 64)) {
            m_richCtrl.SetZoom(zoomValue.cx, zoomValue.cy);
        }
    }    
    else if ((strName == _T("auto_vscroll")) || (strName == _T("autovscroll"))) {
        //当用户在最后一行按 ENTER 时，自动将文本向上滚动一页。
        if (m_pRichHost != nullptr) {
            m_pRichHost->SetAutoVScroll(StringUtil::IsValueTrue(strValue));
        }
    }
    else if ((strName == _T("auto_hscroll")) || (strName == _T("autohscroll"))) {
        //当用户在行尾键入一个字符时，自动将文本向右滚动 10 个字符。
        //当用户按 Enter 时，控件会将所有文本滚动回零位置。
        if (m_pRichHost != nullptr) {
            m_pRichHost->SetAutoHScroll(StringUtil::IsValueTrue(strValue));
        }
    }
    else if ((strName == _T("rich_text")) || (strName == _T("rich"))) {
        //是否为富文本属性
        SetRichText(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("auto_detect_url")) {
        //是否自动检测URL，如果是URL则显示为超链接
        SetAutoURLDetect(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("allow_beep")) {
        //是否允许发出Beep声音
        SetAllowBeep(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("save_selection")) {
        //如果 为 TRUE，则当控件处于非活动状态时，应保存所选内容的边界。
        //如果 为 FALSE，则当控件再次处于活动状态时，可以选择边界重置为 start = 0，length = 0。
        SetSaveSelection(StringUtil::IsValueTrue(strValue));
    }    
#else
    else if (strName == _T("zoom")) {
        //缩放比例：
        //设置缩放比例：设 wParam：缩放比例的分子，lParam：缩放比例的分母，
        // "wParam,lParam" 表示按缩放比例分子/分母显示的缩放，取值范围：1/64 < (wParam / lParam) < 64。
        // 举例：则："0,0"表示关闭缩放功能，"2,1"表示放大到200%，"1,2"表示缩小到50% 
        //UiSize zoomValue;
        //AttributeUtil::ParseSizeValue(strValue.c_str(), zoomValue);
        //if ((zoomValue.cx >= 0) && (zoomValue.cx <= 64) &&
        //    (zoomValue.cy >= 0) && (zoomValue.cy <= 64)) {
        //    m_richCtrl.SetZoom(zoomValue.cx, zoomValue.cy);
        //}
    }    
    else if ((strName == _T("auto_vscroll")) || (strName == _T("autovscroll"))) {
        //当用户在最后一行按 ENTER 时，自动将文本向上滚动一页。
        //if (m_pRichHost != nullptr) {
        //    m_pRichHost->SetAutoVScroll(StringUtil::IsValueTrue(strValue));
        //}
    }
    else if ((strName == _T("auto_hscroll")) || (strName == _T("autohscroll"))) {
        //当用户在行尾键入一个字符时，自动将文本向右滚动 10 个字符。
        //当用户按 Enter 时，控件会将所有文本滚动回零位置。
        //if (m_pRichHost != nullptr) {
        //    m_pRichHost->SetAutoHScroll(StringUtil::IsValueTrue(strValue));
        //}
    }
    else if ((strName == _T("rich_text")) || (strName == _T("rich"))) {
        //是否为富文本属性
        //SetRichText(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("auto_detect_url")) {
        //是否自动检测URL，如果是URL则显示为超链接
        //SetAutoURLDetect(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("allow_beep")) {
        //是否允许发出Beep声音
        //SetAllowBeep(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("save_selection")) {
        //如果 为 TRUE，则当控件处于非活动状态时，应保存所选内容的边界。
        //如果 为 FALSE，则当控件再次处于活动状态时，可以选择边界重置为 start = 0，length = 0。
        //SetSaveSelection(StringUtil::IsValueTrue(strValue));
    }
#endif

    //几个SDL版本支持但该版本不支持的属性，需要跳过
    else if (strName == _T("selection_bkcolor")) {
    }
    else if (strName == _T("inactive_selection_bkcolor")) {
    }
    else if (strName == _T("current_row_bkcolor")) {
    }
    else if (strName == _T("inactive_current_row_bkcolor")) {
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void RichEdit::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiPadding rcTextPadding = GetTextPadding();
    rcTextPadding = Dpi().GetScalePadding(rcTextPadding, nOldDpiScale);
    SetTextPadding(rcTextPadding, false);

    //更新字体大小
    CHARFORMAT2W cf;
    memset(&cf, 0, sizeof(CHARFORMAT2W));
    cf.cbSize = sizeof(CHARFORMAT2W);
    m_richCtrl.GetDefaultCharFormat(cf);
    cf.yHeight = Dpi().GetScaleInt((int32_t)cf.yHeight, nOldDpiScale);
    cf.dwMask |= CFM_SIZE;
    m_richCtrl.SetDefaultCharFormat(cf);

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

bool RichEdit::IsWantTab() const
{
    return m_bWantTab;
}

void RichEdit::SetWantTab(bool bWantTab)
{
    m_bWantTab = bWantTab;
}

bool RichEdit::CanPlaceCaptionBar() const
{
    return true;
}

bool RichEdit::IsWantReturn() const
{
    return m_bWantReturn;
}

void RichEdit::SetWantReturn(bool bWantReturn)
{
    m_bWantReturn = bWantReturn;
}

bool RichEdit::IsWantCtrlReturn() const
{
    return m_bWantCtrlReturn;
}

void RichEdit::SetWantCtrlReturn(bool bWantCtrlReturn)
{
    m_bWantCtrlReturn = bWantCtrlReturn;
}

bool RichEdit::IsReadOnly() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsReadOnly();
    }
    return false;
}

void RichEdit::SetReadOnly(bool bReadOnly)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetReadOnly(bReadOnly);
    }
}

bool RichEdit::IsPasswordMode() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsPassword();
    }
    return false;
}

void RichEdit::SetPasswordMode(bool bPasswordMode)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetPassword(bPasswordMode);
    }
}

void RichEdit::SetShowPassword(bool bShow)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetShowPassword(bShow);
    }
}

bool RichEdit::IsShowPassword() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsShowPassword();
    }
    return false;
}

void RichEdit::SetPasswordChar(DStringW::value_type ch)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetPasswordChar(ch);
    }
}

void RichEdit::SetFlashPasswordChar(bool bFlash)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetFlashPasswordChar(bFlash);
    }
}

bool RichEdit::IsFlashPasswordChar() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsFlashPasswordChar();
    }
    return false;
}

bool RichEdit::IsNumberOnly() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsNumberOnly();
    }
    return false;
}

void RichEdit::SetNumberOnly(bool bNumberOnly)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetNumberOnly(bNumberOnly);
    }
}

void RichEdit::SetMaxNumber(int64_t maxNumber)
{
    m_maxNumber = maxNumber;
}

int64_t RichEdit::GetMaxNumber() const
{
    return m_maxNumber;
}

void RichEdit::SetMinNumber(int64_t minNumber)
{
    m_minNumber = minNumber;
}

int64_t RichEdit::GetMinNumber() const
{
    return m_minNumber;
}

void RichEdit::SetNumberFormat64(const DString& numberFormat)
{
    m_numberFormat = numberFormat;
}

DString RichEdit::GetNumberFormat64() const
{
    return m_numberFormat.c_str();
}

bool RichEdit::IsWordWrap() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsWordWrap();
    }
    return false;
}

void RichEdit::SetWordWrap(bool bWordWrap)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetWordWrap(bWordWrap);
    }
}

bool RichEdit::IsMultiLine() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsMultiLine();
    }
    return false;
}

void RichEdit::SetMultiLine(bool bMultiLine)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetMultiLine(bMultiLine);
    }
}

DString RichEdit::GetFontId() const
{
    return m_sFontId.c_str();
}

void RichEdit::SetFontId(const DString& strFontId)
{
    if (m_sFontId != strFontId) {
        m_sFontId = strFontId;
        SetFontIdInternal(strFontId);
    }
}

UiFont RichEdit::GetFontInfo() const
{
    CHARFORMAT2W cf = { {0} };
    cf.cbSize = sizeof(CHARFORMAT2W);
    if (IsRichText()) {
        GetSelectionCharFormat(cf);
    }
    else {
        GetDefaultCharFormat(cf);
    }

    UiFont uiFont;
    if (cf.dwMask & CFM_SIZE) {
        HWND hWnd = GetWindowHWND();
        HDC hDC = ::GetDC(hWnd);
        constexpr const int32_t LY_PER_INCH = 1440;
        uiFont.m_fontSize = ::MulDiv(cf.yHeight, ::GetDeviceCaps(hDC, LOGPIXELSY), LY_PER_INCH);
        if (uiFont.m_fontSize < 0) {
            uiFont.m_fontSize = -uiFont.m_fontSize;
        }
        ::ReleaseDC(hWnd, hDC);
    }
    else {
        //富文本模式下，如果混合选择，那么可能不含字体大小信息
        uiFont.m_fontSize = 0;
    }
    if (cf.dwMask & CFM_BOLD) {
        uiFont.m_bBold = cf.dwEffects & CFE_BOLD ? true : false;
    }
    if (cf.dwMask & CFM_ITALIC) {
        uiFont.m_bItalic = cf.dwEffects & CFE_ITALIC ? true : false;
    }
    if (cf.dwMask & CFM_UNDERLINE) {
        uiFont.m_bUnderline = cf.dwEffects & CFE_UNDERLINE ? true : false;
    }
    if (cf.dwMask & CFM_STRIKEOUT) {
        uiFont.m_bStrikeOut = cf.dwEffects & CFE_STRIKEOUT ? true : false;
    }
    if (cf.dwMask & CFM_FACE) {
        uiFont.m_fontName = StringConvert::WStringToT(cf.szFaceName);
    }
    else {
        //富文本模式下，如果混合选择，那么可能不含字体名称信息
        uiFont.m_fontName.clear();
    }
    return uiFont;
}

bool RichEdit::SetFontInfo(const UiFont& fontInfo)
{
    UiFont oldFontInfo = GetFontInfo();
    if (fontInfo == oldFontInfo) {
        return false;
    }

    CHARFORMAT2W charFormat = { {0} };
    charFormat.cbSize = sizeof(CHARFORMAT2W);
    if (IsRichText()) {
        GetSelectionCharFormat(charFormat);
    }
    else {
        GetDefaultCharFormat(charFormat);
    }
    charFormat.dwMask = 0;
    if (!fontInfo.m_fontName.empty() && (oldFontInfo.m_fontName != fontInfo.m_fontName)) {
        charFormat.dwMask |= CFM_FACE;
        DStringW fontName = StringConvert::TToWString(fontInfo.m_fontName.c_str());
        ui::StringUtil::StringCopy(charFormat.szFaceName, fontName.c_str());
    }
    if ((fontInfo.m_fontSize > 0) && (oldFontInfo.m_fontSize != fontInfo.m_fontSize)) {
        charFormat.dwMask |= CFM_SIZE;
        charFormat.yHeight = ConvertToFontHeight(fontInfo.m_fontSize);
    }
    if (oldFontInfo.m_bBold != fontInfo.m_bBold) {
        charFormat.dwMask |= CFM_BOLD;
        if (fontInfo.m_bBold) {
            charFormat.dwEffects |= CFE_BOLD;
        }
        else {
            charFormat.dwEffects &= ~CFE_BOLD;
        }
    }
    if (oldFontInfo.m_bItalic != fontInfo.m_bItalic) {
        charFormat.dwMask |= CFM_ITALIC;
        if (fontInfo.m_bItalic) {
            charFormat.dwEffects |= CFE_ITALIC;
        }
        else {
            charFormat.dwEffects &= ~CFE_ITALIC;
        }
    }
    if (oldFontInfo.m_bUnderline != fontInfo.m_bUnderline) {
        charFormat.dwMask |= CFM_UNDERLINE;
        if (fontInfo.m_bUnderline) {
            charFormat.dwEffects |= CFE_UNDERLINE;
        }
        else {
            charFormat.dwEffects &= ~CFE_UNDERLINE;
        }
    }
    if (oldFontInfo.m_bStrikeOut != fontInfo.m_bStrikeOut) {
        charFormat.dwMask |= CFM_STRIKEOUT;
        if (fontInfo.m_bStrikeOut) {
            charFormat.dwEffects |= CFE_STRIKEOUT;
        }
        else {
            charFormat.dwEffects &= ~CFE_STRIKEOUT;
        }
    }
    if (IsRichText()) {
        SetSelectionCharFormat(charFormat);
    }
    else {
        //纯文本模式下，SCF_DEFAULT只设置默认格式（影响后续输入的文本），
        //需要同时使用SCF_ALL，使控件内已有的文本也应用新的格式
        SetDefaultCharFormat(charFormat);
        m_richCtrl.SetCharFormat(charFormat, SCF_ALL);
    }
    ASSERT(GetFontInfo() == fontInfo);
    return true;
}

DString RichEdit::GetCurrentFontId() const
{
    return GetFontId();
}

void RichEdit::SetTextColor(const DString& dwTextColor)
{
    m_sTextColor = dwTextColor;
    if (IsEnabled()) {
        UiColor dwTextColor2 = GetUiColor(dwTextColor);
        SetTextColorInternal(dwTextColor2);
    }
}

DString RichEdit::GetTextColor() const
{
    if (!m_sTextColor.empty()) {
        return m_sTextColor.c_str();
    }
    else {
        if (GetWindow() != nullptr) {
            return GetWindow()->GetDefaultTextColor();
        }
        else {
            return GlobalManager::Instance().Color().GetDefaultTextColor();
        }
    }
}

DString RichEdit::GetSelectionTextColor() const
{
    CHARFORMAT2W cf;
    ZeroMemory(&cf, sizeof(CHARFORMAT2W));
    cf.cbSize = sizeof(CHARFORMAT2W);
    m_richCtrl.GetSelectionCharFormat(cf);
    UiColor dwTextColor;
    dwTextColor.SetFromCOLORREF(cf.crTextColor);
    return GetColorString(dwTextColor);
}

void RichEdit::SetSelectionTextColor(const DString& textColor)
{
    if (!textColor.empty()) {
        UiColor dwTextColor = GetUiColor(textColor);
        CHARFORMAT2W cf;
        ZeroMemory(&cf, sizeof(CHARFORMAT2W));
        cf.cbSize = sizeof(CHARFORMAT2W);
        m_richCtrl.GetSelectionCharFormat(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = dwTextColor.ToCOLORREF((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode());
        cf.dwEffects &= ~CFE_AUTOCOLOR;
        BOOL bRet = m_richCtrl.SetSelectionCharFormat(cf);
        ASSERT_UNUSED_VARIABLE(bRet);
    }
}

void RichEdit::SetDisabledTextColor(const DString& dwTextColor)
{
    m_sDisabledTextColor = dwTextColor;
    if (!IsEnabled()) {
        UiColor dwTextColor2 = GetUiColor(dwTextColor);
        SetTextColorInternal(dwTextColor2);
    }
}

DString RichEdit::GetDisabledTextColor() const
{
    if (!m_sDisabledTextColor.empty()) {
        return m_sDisabledTextColor.c_str();
    }
    else {
        if (GetWindow() != nullptr) {
            return GetWindow()->GetDefaultDisabledTextColor();
        }
        else {
            return GlobalManager::Instance().Color().GetDefaultDisabledTextColor();
        }        
    }
}

int32_t RichEdit::GetLimitText() const
{
    return m_richCtrl.GetLimitText();
}

void RichEdit::SetLimitText(int32_t iChars)
{
    if (iChars < 0) {
        iChars = 0;
    }
    m_richCtrl.SetLimitText(iChars);
}

DString RichEdit::GetLimitChars() const
{
    if (m_pLimitChars != nullptr) {
        return StringConvert::WStringToT(m_pLimitChars.get());
    }
    else {
        return DString();
    }
}

void RichEdit::SetLimitChars(const DString& limitChars)
{
    m_pLimitChars.reset();
    DStringW limitCharsW = StringConvert::TToWString(limitChars);
    if (!limitCharsW.empty()) {
        size_t nLen = limitCharsW.size() + 1;
        m_pLimitChars.reset(new DStringW::value_type[nLen]);
        memset(m_pLimitChars.get(), 0, nLen * sizeof(DStringW::value_type));
        StringUtil::StringCopy(m_pLimitChars.get(), nLen, limitCharsW.c_str());
    }
}

int32_t RichEdit::GetTextLength() const
{
    return m_richCtrl.GetTextLengthEx(GTL_DEFAULT, 1200);
}

DString RichEdit::GetText() const
{
    if ((m_pRichHost != nullptr) && m_pRichHost->IsPassword()) {
        //密码模式: 使用底层接口直接获取文本
        return m_pRichHost->GetPasswordText();
    }

    UINT uCodePage = 1200;
    int32_t nTextLen = m_richCtrl.GetTextLengthEx(GTL_DEFAULT, uCodePage);
    if (nTextLen < 1) {
        return DString();
    }
    nTextLen += 1;
    DStringW::value_type* pText = new DStringW::value_type[nTextLen];
    memset(pText, 0, sizeof(DStringW::value_type) * nTextLen);
    m_richCtrl.GetTextEx(pText, nTextLen, GTL_DEFAULT, uCodePage);
    std::wstring sText(pText);
    delete[] pText;
    pText = nullptr;
#ifdef DUILIB_UNICODE
    return sText;
#else
    return StringConvert::WStringToT(sText);
#endif
}

void RichEdit::SetText(const DStringW& strText)
{
    m_bDisableTextChangeEvent = false;
    SetSel(0, -1);

#ifdef DUILIB_UNICODE
    ReplaceSel(strText, FALSE);
#else
    DString text = StringConvert::WStringToT(strText);
    ReplaceSel(text, FALSE);
#endif
}

void RichEdit::SetText(const DStringA& strText)
{
    m_bDisableTextChangeEvent = false;
    SetSel(0, -1);
#ifdef DUILIB_UNICODE
    DString text = StringConvert::UTF8ToT(strText);
    ReplaceSel(text, FALSE);
#else
    ReplaceSel(strText, FALSE);
#endif
}

void RichEdit::SetTextNoEvent(const DString& strText)
{
    m_bDisableTextChangeEvent = true;
    SetSel(0, -1);
    ReplaceSel(strText, FALSE);
    m_bDisableTextChangeEvent = false;
}

void RichEdit::SetTextId(const DString& strTextId)
{
    DString strText = GlobalManager::Instance().Lang().GetStringByID(strTextId);
    SetText(strText);
}

bool RichEdit::GetModify() const
{ 
    return m_richCtrl.GetModify();
}

void RichEdit::SetModify(bool bModified)
{ 
    m_richCtrl.SetModify(bModified);
}

void RichEdit::GetSel(int32_t& nStartChar, int32_t& nEndChar) const
{
    LONG nStart = 0;
    LONG nEnd = 0;
    m_richCtrl.GetSel(nStart, nEnd);
    nStartChar = nStart;
    nEndChar = nEnd;
}

int32_t RichEdit::SetSel(int32_t nStartChar, int32_t nEndChar)
{
    return m_richCtrl.SetSel(nStartChar, nEndChar);
}

void RichEdit::ReplaceSel(const DString& lpszNewText, bool bCanUndo)
{
#ifdef DUILIB_UNICODE
    m_richCtrl.ReplaceSel(lpszNewText.c_str(), bCanUndo);
#else
    std::wstring newText = StringConvert::TToWString(lpszNewText);
    m_richCtrl.ReplaceSel(newText.c_str(), bCanUndo);
#endif
}

DString RichEdit::GetSelText() const
{
    DString text;
#ifdef DUILIB_UNICODE    
    m_richCtrl.GetSelText(text);
#else
    DStringW textW;
    m_richCtrl.GetSelText(textW);
    text = StringConvert::WStringToUTF8(textW);
#endif
    return text;
}

int32_t RichEdit::SetSelAll()
{
    return m_richCtrl.SetSelAll();
}

void RichEdit::SetSelNone()
{
    m_richCtrl.SetSelNone();
}

DString RichEdit::GetTextRange(int32_t nStartChar, int32_t nEndChar) const
{
    TEXTRANGEW tr = { {0, 0}, nullptr };
    tr.chrg.cpMin = nStartChar;
    tr.chrg.cpMax = nEndChar;
    LPWSTR lpText = nullptr;
    const int32_t nLen = nEndChar - nStartChar + 1;
    if (nLen < 1) {
        return DString();
    }
    lpText = new WCHAR[nLen];
    if (lpText == nullptr) {
        return DString();
    }
    ::ZeroMemory(lpText, nLen * sizeof(WCHAR));
    tr.lpstrText = lpText;
    m_richCtrl.GetTextRange(&tr);
    DStringW sText = (LPCWSTR)lpText;
    delete[] lpText;
#ifdef DUILIB_UNICODE
    return sText;
#else
    return StringConvert::WStringToT(sText);
#endif
}

void RichEdit::HideSelection(bool bHide, bool bChangeStyle)
{
    m_richCtrl.HideSelection(bHide, bChangeStyle);
}

bool RichEdit::CanRedo() const
{
    return m_richCtrl.CanRedo();
}

bool RichEdit::Redo()
{
    return m_richCtrl.Redo();
}

bool RichEdit::CanUndo() const
{
    return m_richCtrl.CanUndo();
}

bool RichEdit::Undo()
{
    return m_richCtrl.Undo();
}

void RichEdit::Clear()
{
    m_richCtrl.Clear();
}

void RichEdit::Copy()
{
    m_richCtrl.Copy();
}

void RichEdit::Cut()
{
    m_richCtrl.Cut();
}

void RichEdit::Paste()
{
    if (IsPasteLimited()) {
        return;
    }
    m_richCtrl.Paste();
}

bool RichEdit::CanPaste() const
{
    if (IsPasteLimited()) {
        return false;
    }
    return m_richCtrl.CanPaste(0);
}

int32_t RichEdit::GetLineCount() const
{
    return m_richCtrl.GetLineCount();
}

DString RichEdit::GetLine(int32_t nIndex, int32_t nMaxLength) const
{
    LPWSTR lpText = nullptr;
    if (nMaxLength < 1) {
        return DString();
    }
    lpText = new WCHAR[nMaxLength + 1];
    if (lpText == nullptr) {
        return DString();
    }
    ::ZeroMemory(lpText, (nMaxLength + 1) * sizeof(WCHAR));
    *(LPWORD)lpText = (WORD)nMaxLength;
    m_richCtrl.GetLine(nIndex, lpText);
    DStringW sText = lpText;
    delete[] lpText;
#ifdef DUILIB_UNICODE
    return sText;
#else
    return StringConvert::WStringToUTF8(sText);
#endif
}

int32_t RichEdit::LineIndex(int32_t nLine) const
{
    return m_richCtrl.LineIndex(nLine);
}

int32_t RichEdit::LineLength(int32_t nLine) const
{
    return m_richCtrl.LineLength(nLine);
}

bool RichEdit::LineScroll(int32_t nLines)
{
    return m_richCtrl.LineScroll(nLines);
}

int32_t RichEdit::LineFromChar(int32_t nIndex) const
{
    return m_richCtrl.LineFromChar((LONG)nIndex);
}

UiPoint RichEdit::PosFromChar(int32_t lChar) const
{ 
    POINT pt = m_richCtrl.PosFromChar(lChar);
    return UiPoint(pt.x, pt.y);
}

int32_t RichEdit::CharFromPos(UiPoint pt) const
{
    POINT ptValue = { pt.x, pt.y };
    return m_richCtrl.CharFromPos(ptValue);
}

void RichEdit::EmptyUndoBuffer()
{
    m_richCtrl.EmptyUndoBuffer();
}

uint32_t RichEdit::SetUndoLimit(uint32_t nLimit)
{
    return m_richCtrl.SetUndoLimit(nLimit);
}

void RichEdit::OnTxNotify(DWORD iNotify, void *pv)
{
    switch(iNotify)
    { 
    case EN_LINK:   
        {
#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
            NMHDR* hdr = (NMHDR*) pv;
            ENLINK* link = (ENLINK*)hdr;

            if((link != nullptr) && (link->msg == WM_LBUTTONUP)) {
                CHARRANGE oldSel = {0, 0};
                GetSel(oldSel);
                SetSel(link->chrg);
                DString url = GetSelText();
                const DString prefix = _T("HYPERLINK ");
                size_t pos = url.find(prefix);
                if (pos == 0) {
                    url = url.substr(prefix.size());
                    if (!url.empty() && url.front() == _T('\"')) {
                        url.erase(url.begin());
                        pos = url.find(_T('\"'));
                        if (pos != DString::npos) {
                            url.resize(pos);
                        }
                    }
                }
                SetSel(oldSel);
                if (!url.empty()) {
                    this->SendEvent(kEventLinkClick, (WPARAM)url.c_str());
                }
            }
#endif
        }
        break;
    case EN_CHANGE:
        //文本内容变化，发送事件
        OnTextChanged();            
        break;
    case EN_SELCHANGE:
        //选择变化
        SendEvent(kEventSelChanged);
        break;
    case EN_DROPFILES:   
    case EN_MSGFILTER:   
    case EN_OLEOPFAILED:    
    case EN_PROTECTED:
    case EN_SAVECLIPBOARD:     
    case EN_STOPNOUNDO:   
    case EN_OBJECTPOSITIONS:   
    case EN_DRAGDROPDONE:   
        {
            if (pv) {   // Fill out NMHDR portion of pv   
                LONG nId =  ::GetWindowLong(GetWindowHWND(), GWL_ID);
                NMHDR  *phdr = (NMHDR *)pv;   
                phdr->hwndFrom = GetWindowHWND();
                phdr->idFrom = nId;   
                phdr->code = iNotify;  

                ::SendMessage(GetWindowHWND(), WM_NOTIFY, (WPARAM)nId, (LPARAM)pv);
            }    
        }
        break;
    default:
        break;
    }
}

HWND RichEdit::GetWindowHWND() const
{
    auto window = GetWindow();
    return window ? window->NativeWnd()->GetHWND() : nullptr;
}

HDC RichEdit::GetDrawDC() const
{
    auto window = GetWindow();
    return window ? window->NativeWnd()->GetPaintDC() : nullptr;
}

UiSize RichEdit::GetNaturalSize(LONG width, LONG height)
{
    if (width < 0) {
        width = 0;
    }
    if (height < 0) {
        height = 0;
    }    
    UiSize sz(0,0);
    LONG lWidth = width;
    LONG lHeight = height;
    SIZEL szExtent = { -1, -1 };

    ITextServices* pTextServices = nullptr;
    if (m_pRichHost) {
        pTextServices = m_pRichHost->GetTextServices();
    }
    if (pTextServices != nullptr) {
        pTextServices->TxGetNaturalSize(DVASPECT_CONTENT,
                                        GetDrawDC(),
                                        nullptr,
                                        nullptr,
                                        TXTNS_FITTOCONTENT,
                                        &szExtent,
                                        &lWidth,
                                        &lHeight);
    }
    sz.cx = (int)lWidth;
    sz.cy = (int)lHeight;
    return sz;
}

void RichEdit::SetTimer(UINT idTimer, UINT uTimeout)
{
    auto timeFlag = m_timerFlagMap.find(idTimer);
    if (timeFlag != m_timerFlagMap.end()) {
        timeFlag->second.Cancel();
    }

    auto callback = [this, idTimer]() {
        m_richCtrl.TxSendMessage(WM_TIMER, idTimer, 0);
    };
    GlobalManager::Instance().Timer().AddTimer(m_timerFlagMap[idTimer].GetWeakFlag(), callback, uTimeout);
}

void RichEdit::KillTimer(UINT idTimer)
{
    auto timeFlag = m_timerFlagMap.find(idTimer);
    if (timeFlag != m_timerFlagMap.end()) {
        timeFlag->second.Cancel();
        m_timerFlagMap.erase(timeFlag);
    }
}

bool RichEdit::ScreenToClient(UiPoint& pt)
{
    bool bRet = false;
    if (m_pRichHost != nullptr) {
        POINT point = {pt.x, pt.y};
        bRet = m_pRichHost->TxScreenToClient(&point);
        pt.x = point.x;
        pt.y = point.y;
    }
    if (!bRet) {
        bRet = BaseClass::ScreenToClient(pt);
    }
    return bRet;
}

bool RichEdit::ClientToScreen(UiPoint& pt)
{
    bool bRet = false;
    if (m_pRichHost != nullptr) {
        POINT point = { pt.x, pt.y };
        bRet = m_pRichHost->TxClientToScreen(&point);
        pt.x = point.x;
        pt.y = point.y;
    }
    if (!bRet) {
        bRet = BaseClass::ClientToScreen(pt);
    }
    return bRet;
}

// 多行非rich格式的richedit有一个滚动条bug，在最后一行是空行时，LineDown和SetScrollPos无法滚动到最后
// 引入iPos就是为了修正这个bug
void RichEdit::SetScrollPos(UiSize64 szPos)
{
#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
    bool bRichText = IsRichText();
#else
    bool bRichText = false;
#endif
    int64_t cx = 0;
    int64_t cy = 0;
    ScrollBar* pVScrollBar = GetVScrollBar();
    ScrollBar* pHScrollBar = GetHScrollBar();
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid() ) {
        int64_t iLastScrollPos = pVScrollBar->GetScrollPos();
        pVScrollBar->SetScrollPos(szPos.cy);
        cy = pVScrollBar->GetScrollPos() - iLastScrollPos;
    }
    if ((pHScrollBar != nullptr) && pHScrollBar->IsValid() ) {
        int64_t iLastScrollPos = pHScrollBar->GetScrollPos();
        pHScrollBar->SetScrollPos(szPos.cx);
        cx = pHScrollBar->GetScrollPos() - iLastScrollPos;
    }
    if( cy != 0 ) {
        int64_t iPos = 0;
        if (!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
            iPos = pVScrollBar->GetScrollPos();
        }
        WPARAM wParam = MAKEWPARAM(SB_THUMBPOSITION, (pVScrollBar != nullptr) ? pVScrollBar->GetScrollPos() : 0);
        m_richCtrl.TxSendMessage(WM_VSCROLL, wParam, 0L);
        if(!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid() ) {
            if (cy > 0 && pVScrollBar->GetScrollPos() <= iPos) {
                pVScrollBar->SetScrollPos(iPos);
            }
        }
    }
    if( cx != 0 ) {
        WPARAM wParam = MAKEWPARAM(SB_THUMBPOSITION, (pHScrollBar != nullptr) ? pHScrollBar->GetScrollPos() : 0);
        m_richCtrl.TxSendMessage(WM_HSCROLL, wParam, 0L);
    }
}

void RichEdit::LineUp(int32_t /*deltaValue*/)
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_LINEUP, 0L);
}

void RichEdit::LineDown(int32_t /*deltaValue*/)
{
#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
    bool bRichText = IsRichText();
#else
    bool bRichText = false;
#endif

    int64_t iPos = 0;
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        iPos = pVScrollBar->GetScrollPos();
    }
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_LINEDOWN, 0L);
    if(!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid() ) {
        if (pVScrollBar->GetScrollPos() <= iPos) {
            pVScrollBar->SetScrollPos(pVScrollBar->GetScrollRange());
        }
    }
}

void RichEdit::PageUp()
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_PAGEUP, 0L);
}

void RichEdit::PageDown()
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_PAGEDOWN, 0L);
}

void RichEdit::HomeUp()
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_TOP, 0L);
}

void RichEdit::EndDown(bool /*arrange*/)
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_BOTTOM, 0L);
}

void RichEdit::LineLeft(int32_t /*deltaValue*/)
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_LINELEFT, 0L);
}

void RichEdit::LineRight(int32_t /*deltaValue*/)
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_LINERIGHT, 0L);
}

void RichEdit::PageLeft()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_PAGELEFT, 0L);
}

void RichEdit::PageRight()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_PAGERIGHT, 0L);
}

void RichEdit::HomeLeft()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_LEFT, 0L);
}

void RichEdit::EndRight()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_RIGHT, 0L);
}

DString RichEdit::GetType() const { return DUI_CTR_RICHEDIT; }

void RichEdit::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    //设置字体和字体颜色
    DString fontId = GetFontId();
    if (fontId.empty()) {
        fontId = GlobalManager::Instance().Font().GetDefaultFontId();
        SetFontIdInternal(fontId);
    }

    if (IsEnabled()) {
        UiColor dwTextColor = GetUiColor(GetTextColor());
        SetTextColorInternal(dwTextColor);
    }
    else {
        UiColor dwTextColor = GetUiColor(GetDisabledTextColor());
        SetTextColorInternal(dwTextColor);
    }

    ASSERT(m_pRichHost != nullptr);
    ScrollBar* pHScrollBar = GetHScrollBar();
    if (pHScrollBar != nullptr) {
        pHScrollBar->SetScrollRange(0);
    }
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (pVScrollBar != nullptr) {
        pVScrollBar->SetScrollRange(0);
    }
}

void RichEdit::OnThemeChanged(bool bRedraw)
{
    BaseClass::OnThemeChanged(bRedraw);
    //更新文本颜色
    if (IsEnabled()) {
        UiColor dwTextColor = GetUiColor(GetTextColor());
        SetTextColorInternal(dwTextColor);
    }
    else {
        UiColor dwTextColor = GetUiColor(GetDisabledTextColor());
        SetTextColorInternal(dwTextColor);
    }
}

void RichEdit::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    if (IsEnabled()) {
        SetState(kControlStateNormal);
        UiColor dwTextColor = GetUiColor(GetTextColor());
        SetTextColorInternal(dwTextColor);
    }
    else {
        SetState(kControlStateDisabled);
        UiColor dwTextColor = GetUiColor(GetDisabledTextColor());
        SetTextColorInternal(dwTextColor);
    }
}

UiEstSize RichEdit::EstimateSize(UiSize /*szAvailable*/)
{
    UiFixedSize fixexSize = GetFixedSize();
    UiSize size(fixexSize.cx.GetInt32(), fixexSize.cy.GetInt32());
    if (fixexSize.cx.IsAuto() || fixexSize.cy.IsAuto()) {
        UiSize szNaturalSize = GetNaturalSize(size.cx, size.cy);
        //返回大小需要包含内边距
        UiPadding rcPadding = GetControlPadding();
        UiPadding rcTextPadding = GetTextPadding();
        if (fixexSize.cy.IsAuto()) {
            size.cy = szNaturalSize.cy + (rcPadding.top + rcPadding.bottom) + (rcTextPadding.top + rcTextPadding.bottom);
            fixexSize.cy.SetInt32(size.cy);
        }
        if (fixexSize.cx.IsAuto()) {
            size.cx = szNaturalSize.cx + (rcPadding.left + rcPadding.right) + (rcTextPadding.left + rcTextPadding.right);
            fixexSize.cx.SetInt32(size.cx);
        }
    }
    return MakeEstSize(fixexSize);
}

UiSize RichEdit::EstimateText(UiSize szAvailable)
{
    UiPadding rcPadding = GetControlPadding();
    UiPadding rcTextPadding = GetTextPadding();
    szAvailable.cx -= (rcPadding.left + rcPadding.right);
    szAvailable.cy -= (rcPadding.top + rcPadding.bottom);
    szAvailable.cx -= (rcTextPadding.left + rcTextPadding.right);
    szAvailable.cy -= (rcTextPadding.top + rcTextPadding.bottom);

    szAvailable.Validate();
    LONG iWidth = szAvailable.cx;
    if (iWidth < 0) {
        iWidth = 0;
    }
    LONG iHeight = 0;
    UiSize szNaturalSize = GetNaturalSize(iWidth, iHeight);
    iWidth = szNaturalSize.cx;
    iHeight = szNaturalSize.cy;

    iWidth = std::max((int32_t)iWidth, 0);
    iHeight = std::max((int32_t)iHeight, 0);

    if (iWidth > 0) {
        iWidth += (rcPadding.left + rcPadding.right);
        iWidth += (rcTextPadding.left + rcTextPadding.right);
    }

    if (iHeight > 0) {
        iHeight += (rcPadding.top + rcPadding.bottom);
        iHeight += (rcTextPadding.top + rcTextPadding.bottom);
    }

    szAvailable.cx = std::max((int32_t)iWidth, 0);
    szAvailable.cy = std::max((int32_t)iHeight, 0);
    return szAvailable;
}

void RichEdit::SetPos(UiRect rc)
{
    Control::SetPos(rc);
    rc = GetRectWithoutPadding();
    ScrollBar* pVScrollBar = GetVScrollBar();
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        if (!GetScrollBarFloat()) {
            rc.right -= pVScrollBar->GetFixedWidth().GetInt32();
        }
    }
    ScrollBar* pHScrollBar = GetHScrollBar();
    if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
        if (!GetScrollBarFloat()) {
            rc.bottom -= pHScrollBar->GetFixedHeight().GetInt32();
        }
    }
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        int32_t nHScrollbarHeight = 0; //横向滚动条的高度
        UiRect rcVScrollBarPos(rc.right, rc.top, rc.right + pVScrollBar->GetFixedWidth().GetInt32(), rc.bottom);
        if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
            //纵向滚动条的底部，需要到容器的底部
            nHScrollbarHeight = pHScrollBar->GetFixedHeight().GetInt32();
            rcVScrollBarPos.bottom += nHScrollbarHeight;
        }
        pVScrollBar->SetHScrollbarHeight(nHScrollbarHeight);
        if (GetScrollBarFloat()) {
            rcVScrollBarPos.left = rc.right - pVScrollBar->GetFixedWidth().GetInt32();
            rcVScrollBarPos.right = rc.right;
        }
        pVScrollBar->SetPos(rcVScrollBarPos);
    }
    if (pHScrollBar != nullptr && pHScrollBar->IsValid()) {
        UiRect rcHScrollBarPos(rc.left, rc.bottom, rc.right, rc.bottom + pHScrollBar->GetFixedHeight().GetInt32());
        if (GetScrollBarFloat()) {
            rcHScrollBarPos.top = rc.bottom - pHScrollBar->GetFixedHeight().GetInt32();
            rcHScrollBarPos.bottom = rc.bottom;
        }
        pHScrollBar->SetPos(rcHScrollBarPos);
    }

    //排列子控件
    ArrangeChildren(m_items);

    if (m_pRichHost != nullptr) {
        //调整编辑框的位置, 剪去文本内边距
        UiRect textRect = rc;
        UiPadding rcTextPadding = GetTextPadding();
        textRect.Deflate(rcTextPadding);
        m_pRichHost->SetClientRect(textRect);
    }
}

void RichEdit::ArrangeChildren(const std::vector<Control*>& items) const
{
    //使用默认布局的排布方式
    GetLayout()->ArrangeChildren(items, GetPos());
}

uint32_t RichEdit::GetControlFlags() const
{
    return IsEnabled() && IsAllowTabStop() ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
}

void RichEdit::HandleEvent(const EventArgs& msg)
{
    std::weak_ptr<WeakFlag> richEditFlag = GetWeakFlag();
    if (IsDisabledEvents(msg)) {
        //如果是鼠标键盘消息，并且控件是Disabled的，转发给上层控件
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }
    if (msg.eventType == kEventMouseMove) {
        OnMouseMessage(WM_MOUSEMOVE, msg);
        return;
    }
    if (msg.eventType == kEventMouseWheel) {
        if (IsKeyDown(msg, ModifierKey::kControl) && IsEnableWheelZoom()) {
            //Ctrl + 滚轮：缩放功能
            OnMouseMessage(WM_MOUSEWHEEL, msg);
            int32_t nNum = 0;
            int32_t nDen = 0;
            m_richCtrl.GetZoom(nNum, nDen);
            uint32_t nZoomPercent = 100;
            if ((nNum > 0) && (nDen > 0)) {
                nZoomPercent = nNum * 100 / nDen;
            }
            SendEvent(kEventZoom, (WPARAM)nZoomPercent, 0);
        }
        else {
            ScrollBox::HandleEvent(msg);
        }
        return;
    }

    if (msg.eventType == kEventMouseButtonDown) {
        OnMouseMessage(WM_LBUTTONDOWN, msg);
        CheckSelAllOnFocus();
        return;
    }
    if (msg.eventType == kEventMouseButtonUp) {        
        OnMouseMessage(WM_LBUTTONUP, msg);
        return;
    }
    if (msg.eventType == kEventMouseDoubleClick) {
        if (IsReadOnly()) {
            SetSelAll();
            return;
        }

        OnMouseMessage(WM_LBUTTONDBLCLK, msg);
        return;
    }
    if (msg.eventType == kEventMouseRButtonDown) {
        OnMouseMessage(WM_RBUTTONDOWN, msg);
        CheckSelAllOnFocus();
        return;
    }
    if (msg.eventType == kEventMouseRButtonUp) {
        OnMouseMessage(WM_RBUTTONUP, msg);
        return;
    }
    else if (msg.eventType == kEventKeyDown) {
        OnKeyDown(msg);
        return;
    }
    if (!richEditFlag.expired()) {
        ScrollBox::HandleEvent(msg);
    }
}

bool RichEdit::OnSetCursor(const EventArgs& msg)
{
    if (m_bUseControlCursor) {
        //使用Control设置的光标
        return BaseClass::OnSetCursor(msg);
    }

    if (!IsEnabled()) {
        //未启用状态下，使用默认光标
        return BaseClass::OnSetCursor(msg);
    }

    if (m_pRichHost && m_pRichHost->SetCursor(nullptr, &msg.ptMouse)) {
        return true;
    }
    else {
        SetCursor(IsReadOnly() ? CursorType::kCursorArrow : CursorType::kCursorIBeam);
        return true;
    }
}

bool RichEdit::ShouldPaintFocusRect() const
{
    //编辑框的焦点框仅用于提示由TAB键切换获得的焦点，开始编辑文本后不再显示
    if (!m_bFocusFromTab) {
        return false;
    }
    return BaseClass::ShouldPaintFocusRect();
}

void RichEdit::ClearFocusFromTab()
{
    if (m_bFocusFromTab) {
        m_bFocusFromTab = false;
        Invalidate();
    }
}

bool RichEdit::OnSetFocus(const EventArgs& /*msg*/)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->OnTxInPlaceActivate(nullptr);
        m_richCtrl.TxSendMessage(WM_SETFOCUS, 0, 0);
        ShowCaret(true);
    }

    //获得焦点时，打开输入法
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        bool bEnableIME = IsVisible() && !IsReadOnly() && IsEnabled();
        pWindow->NativeWnd()->SetImeOpenStatus(bEnableIME);
    }

    //记录焦点来源：仅由TAB键切换获得的焦点才显示焦点框
    m_bFocusFromTab = (pWindow != nullptr) && pWindow->IsTabFocusChange();

    if (m_bClearButtonEnabled && (m_pClearButton != nullptr) && !IsReadOnly()) {
        m_pClearButton->SetFadeVisible(true);
    }
    if ((m_pShowPasswordButton != nullptr) && IsPasswordMode() && !IsShowPassword()) {
        m_pShowPasswordButton->SetFadeVisible(true);
    }

    //不调用基类的方法
    //焦点视觉由焦点框表达，不再借用Hovered状态

    //确保获取焦点时，需要显示选择状态，否则选择的文本状态无法正常看到
    if (!IsReadOnly() && IsEnabled()) {
        if (IsHideSelection()) {
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetHideSelection(false);
            }
        }
    }
    Invalidate();
    return true;
}

bool RichEdit::OnKillFocus(const EventArgs& msg)
{
    m_bFocusFromTab = false;

    if (m_pRichHost) {
        m_pRichHost->OnTxInPlaceDeactivate();
        m_richCtrl.TxSendMessage(WM_KILLFOCUS, 0, 0);
        ShowCaret(false);
    }

    m_bSelAllEver = false;
    if (m_bNoSelOnKillFocus && IsReadOnly() && IsEnabled()) {
        SetSelNone();
    }

    if (m_pClearButton != nullptr) {
        m_pClearButton->SetFadeVisible(false);
    }
    if (m_pShowPasswordButton != nullptr) {
        m_pShowPasswordButton->SetFadeVisible(false);
    }

    if (!m_bContextMenuShown) {
        //失去焦点时，同步选择文本状态
        if ((m_pRichHost != nullptr) && (m_bHideSelection != m_pRichHost->IsHideSelection())) {
            m_pRichHost->SetHideSelection(m_bHideSelection);
        }
    }
    return BaseClass::OnKillFocus(msg);
}

void RichEdit::CheckSelAllOnFocus()
{
    if (IsEnabled() && !m_bSelAllEver) {
        m_bSelAllEver = true;
        if (m_bSelAllOnFocus) {
            SetSelAll();
            if (IsMultiLine()) {
                HomeUp();
            }
            else {
                HomeLeft();
            }
        }
    }
}

bool RichEdit::IsInvalidInputChar(DStringW::value_type charValue) const
{
    //Number
    if (IsNumberOnly()) {
        if (charValue < L'0' || charValue > L'9') {
            if (charValue == L'-') {
                if (GetTextLength() > 0) {
                    //不是第一个字符，禁止输入负号
                    return true;
                }
                else if (GetMinNumber() >= 0) {
                    //最小数字是0或者正数，禁止输入符号
                    return true;
                }
            }
            else {
                return true;
            }
        }
    }

    //限制允许输入的字符
    if (m_pLimitChars != nullptr) {
        if (!IsInLimitChars(charValue)) {
            //字符不在列表里面，禁止输入
            return true;
        }
    }
    return false;
}

bool RichEdit::OnChar(const EventArgs& msg)
{
    ASSERT((msg.eventData == WM_CHAR) || (msg.eventData == WM_SYSCHAR) || (msg.eventData == WM_UNICHAR));
    if ((msg.eventData != WM_CHAR) && (msg.eventData != WM_SYSCHAR) && (msg.eventData != WM_UNICHAR)) {
        return true;
    }
    //开始输入文本后，不再显示焦点框
    ClearFocusFromTab();
    if (msg.eventData == WM_SYSCHAR) {
        m_richCtrl.TxSendMessage(WM_SYSCHAR, msg.wParam, msg.lParam);
        return true;
    }
    //TAB
    if (::GetKeyState(VK_TAB) < 0 && !m_bWantTab) {
        SendEvent(kEventTab);
        return true;
    }

    // 过滤：所有其他 0~31 控制符 + DEL
    if (msg.wParam <= 0x1F || msg.wParam == 0x7F) {
        return true;
    }
    
#ifdef DUILIB_UNICODE
    if (IsInvalidInputChar((DStringW::value_type)msg.wParam)) {
        return true;
    }
    WPARAM wParam = msg.wParam;
    WPARAM lParam = msg.lParam;
    if (msg.eventData == WM_UNICHAR) {
        m_richCtrl.TxSendMessage(WM_UNICHAR, wParam, lParam);
    }
    else {
        m_richCtrl.TxSendMessage(WM_CHAR, wParam, lParam);
    }    
#else
    //MBCS模式: 只支持1字节和2字节的文字输入，不支持4字节的文字输入
    if ((::GetTickCount() - m_dwLastCharTime) > 5000) {
        m_pendingChars.clear();
    }
    bool bHandled = false;
    if (m_pendingChars.empty()) {
        if (IsDBCSLeadByte((BYTE)msg.wParam)) {
            m_pendingChars.push_back((BYTE)msg.wParam);
            bHandled = true;
        }
    }
    else {
        if (m_pendingChars.size() == 1) {
            BYTE chMBCS[8] = {m_pendingChars.front(), (BYTE)msg.wParam, 0, };
            DStringW::value_type chWideChar[4] = {0, };
            ::MultiByteToWideChar(CP_ACP, 0, (const char*)chMBCS, 2, chWideChar, 4);
            if (chWideChar[0] != 0) {
                WPARAM wParam = chWideChar[0];
                if (!IsInvalidInputChar((DStringW::value_type)wParam)) {
                    m_richCtrl.TxSendMessage(WM_CHAR, wParam, msg.lParam);
                }
                bHandled = true;
            }
            m_pendingChars.clear();
        }
        else {
            ASSERT(false);
            m_pendingChars.clear();
        }
    }
    m_dwLastCharTime = ::GetTickCount();
    if (!bHandled && !IsInvalidInputChar((DStringW::value_type)msg.wParam)) {
        m_richCtrl.TxSendMessage(WM_CHAR, msg.wParam, msg.lParam);
    }    
#endif    
    return true;
}

bool RichEdit::IsInLimitChars(DStringW::value_type charValue) const
{
    //返回false时：禁止输入
    if (m_pLimitChars == nullptr) {
        return true;
    }
    const DStringW::value_type* ch = m_pLimitChars.get();
    if ((ch == nullptr) || (*ch == L'\0')) {
        return true;
    }
    bool bInLimitChars = false;
    while (*ch != L'\0') {
        if (*ch == charValue) {
            bInLimitChars = true;
            break;
        }
        ++ch;
    }
    return bInLimitChars;
}

bool RichEdit::IsPasteLimited() const
{
    if (m_pLimitChars != nullptr) {
        //有设置限制字符
        DStringW strClipText;
        GetClipboardText(strClipText);
        if (!strClipText.empty()) {
            size_t count = strClipText.size();
            for (size_t index = 0; index < count; ++index) {
                if (strClipText[index] == L'\0') {
                    break;
                }
                if (!IsInLimitChars(strClipText[index])) {
                    //有字符不在列表里面，禁止粘贴
                    return true;
                }
            }
        }
    }
    else if (IsNumberOnly()) {
        //数字模式
        DStringW strClipText;
        GetClipboardText(strClipText);
        if (!strClipText.empty()) {
            size_t count = strClipText.size();
            for (size_t index = 0; index < count; ++index) {
                if (strClipText[index] == L'\0') {
                    break;
                }
                if (strClipText[index] == L'-') {
                    if ((index == 0) && (strClipText.size() > 1)) {
                        //允许第一个字符是负号
                        continue;
                    }
                }
                if ((strClipText[index] > L'9') || (strClipText[index] < L'0')) {
                    //有不是数字的字符，禁止粘贴
                    return true;
                }
            }
        }
    }
    return false;
}

bool RichEdit::OnKeyDown(const EventArgs& msg)
{
    //开始编辑文本后，不再显示焦点框
    ClearFocusFromTab();

    if (msg.vkCode == kVK_RETURN && ::GetKeyState(VK_SHIFT) >= 0) {
        bool bCtrlDown = (::GetKeyState(VK_CONTROL) < 0);
        if (bCtrlDown && !m_bWantCtrlReturn) {
            //按了Ctrl + 回车键
            SendEvent(kEventReturn);
            return true;
        }
        else if (!m_bWantReturn) {
            //按了回车键
            SendEvent(kEventReturn);
            return true;
        }
    }
    else if ((msg.vkCode == 'V') && (::GetKeyState(VK_CONTROL) < 0)) {
        if (IsPasteLimited()) {
            return true;
        }
    }

    WPARAM wParam = msg.wParam;
    LPARAM lParam = msg.lParam;
    m_richCtrl.TxSendMessage(WM_KEYDOWN, wParam, lParam);
    if (msg.vkCode == kVK_ESCAPE) {
        //按了ESC键
        SendEvent(kEventEsc);
    }
    return true;
}

bool RichEdit::OnImeStartComposition(const EventArgs& /*msg*/)
{
    //输入法开始输入文本后，不再显示焦点框
    ClearFocusFromTab();

    HWND hWnd = GetWindowHWND();
    if (hWnd == nullptr) {
        return true;
    }

    HIMC hImc = ::ImmGetContext(hWnd);
    if (hImc == nullptr) {
        return true;
    }

    COMPOSITIONFORM    cfs = { 0, };
    UiPoint ptScrollOffset = GetScrollOffsetInScrollBox();
    POINT pt;
    pt.x = m_iCaretPosX - ptScrollOffset.x;
    pt.y = m_iCaretPosY - ptScrollOffset.y;

    //pt.y += (m_iCaretHeight + lf.lfHeight) / 4;
    cfs.dwStyle = CFS_POINT;
    if (pt.x < 1) {
        pt.x = 1;
    }
    if (pt.y < 1) {
        pt.y = 1;
    }
    cfs.ptCurrentPos = pt;
    ::ImmSetCompositionWindow(hImc, &cfs);
    ::ImmReleaseContext(hWnd, hImc);
    m_bIsComposition = true;
    return true;
}

bool RichEdit::OnImeEndComposition(const EventArgs& /*msg*/)
{
    m_bIsComposition = false;
    return true;
}

void RichEdit::OnMouseMessage(uint32_t uMsg, const EventArgs& msg)
{
    UiPoint pt = msg.ptMouse;
    pt.Offset(GetScrollOffsetInScrollBox());
    WPARAM wParam = msg.wParam;
    m_richCtrl.TxSendMessage(uMsg, wParam, MAKELPARAM(pt.x, pt.y));
}

void RichEdit::Paint(IRender* pRender, const UiRect& rcPaint)
{
#if DUILIB_PERFORMANCE_STAT_ENABLED
    //性能统计
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        DString statName = _T("PaintWindow, RichEdit::Paint");
        statNameHash = std::hash<DString>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUILIB_PERFORMANCE_STAT_ENABLED

    if (pRender == nullptr) {
        return;
    }

    bool bNeedPaint = true;
    if (pRender->IsClipEmpty()) {
        bNeedPaint = false;
    }
    UiRect rcTemp; //本控件范围内的脏区域，本次需要绘制的区域
    if (!UiRect::Intersect(rcTemp, rcPaint, GetBoxShadowExpandedRect(GetRect()))) {//如果包含box-shadow的区域内为脏区域，就需要进行绘制
        bNeedPaint = false;
    }

    if (bNeedPaint) {
        Control::Paint(pRender, rcPaint);
    }

    ITextServices* pTextServices = nullptr;
    if (m_pRichHost != nullptr) {
        pTextServices = m_pRichHost->GetTextServices();
    }
    if ((pTextServices == nullptr) || (m_pRichHost == nullptr)) {
        return;
    }

    UiRect rc;
    m_pRichHost->GetControlRect(&rc);

    if (bNeedPaint) {
#if !defined (DUILIB_RICH_EDIT_DRAW_OPT) 
        //获取当前渲染对象对应的窗口渲染接口（离屏渲染对象没有该接口，此时采用位图绘制方式）
        IRenderWindow* pRenderWindow = dynamic_cast<IRenderWindow*>(pRender);
        HDC hdc = nullptr;
        if (pRenderWindow != nullptr) {
            hdc = pRenderWindow->GetRenderDC(GetWindow()->NativeWnd()->GetHWND());
        }
#else
        IRenderWindow* pRenderWindow = nullptr;
        HDC hdc = nullptr;
#endif
        if(hdc != nullptr){
            RECT paintRect = { rcPaint.left, rcPaint.top, rcPaint.right, rcPaint.bottom };
            pTextServices->TxDraw(DVASPECT_CONTENT,     // Draw Aspect
                                  /*-1*/0,              // Lindex
                                  nullptr,              // Info for drawing optimazation
                                  nullptr,              // target device information
                                  hdc,                  // Draw device HDC
                                  nullptr,              // Target device HDC
                                  (RECTL*)&rc,          // Bounding client rectangle
                                  nullptr,              // Clipping rectangle for metafiles
                                  &paintRect,           // Update rectangle
                                  nullptr,              // Call back function
                                  0,                    // Call back parameter
                                  0);                   // What view of the object

            if (pRenderWindow != nullptr) {
                pRenderWindow->ReleaseRenderDC(hdc);
            }
            //绘制完成后，做标记，避免重复绘制
            bNeedPaint = false;
        }
    }
    if (bNeedPaint) {
        PaintRichEdit(pRender, rcPaint);
    }
}

RichEdit::TxDrawData::TxDrawData():
    m_hDrawDC(nullptr),
    m_hOldBitmap(nullptr),
    m_hBitmap(nullptr),
    m_pBitmapBits(nullptr)
{

}

RichEdit::TxDrawData::~TxDrawData()
{
    Clear();
}

void RichEdit::TxDrawData::Clear()
{
    if ((m_hDrawDC != nullptr) && (m_hOldBitmap != nullptr)) {
        ::SelectObject(m_hDrawDC, m_hOldBitmap);
    }
    m_hOldBitmap = nullptr;
    if (m_hDrawDC != nullptr) {
        ::DeleteDC(m_hDrawDC);
        m_hDrawDC = nullptr;
    }
    if (m_hBitmap != nullptr) {
        ::DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }
    m_pBitmapBits = nullptr;
    m_szBitmap.Clear();
}

bool RichEdit::TxDrawData::CheckCreateBitmap(HDC hWindowDC, int32_t nWidth, int32_t nHeight)
{
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth <= 0) || (nHeight <= 0)) {
        return false;
    }
    if ((m_szBitmap.cx != nWidth) || (m_szBitmap.cy != nHeight)) {
        if (m_hBitmap != nullptr) {
            ::DeleteObject(m_hBitmap);
            m_hBitmap = nullptr;
        }
        m_pBitmapBits = nullptr;
    }
    if (m_hBitmap == nullptr) {
        m_pBitmapBits = nullptr;
        m_hBitmap = BitmapHelper::CreateGDIBitmap(nWidth, nHeight, true, &m_pBitmapBits);
        if ((m_hBitmap != nullptr) && (m_pBitmapBits != nullptr)) {
            m_szBitmap.cx = nWidth;
            m_szBitmap.cy = nHeight;

            if (m_hDrawDC == nullptr) {
                m_hDrawDC = ::CreateCompatibleDC(hWindowDC);
                ASSERT(m_hDrawDC != nullptr);
                if (m_hDrawDC != nullptr) {
                    m_hOldBitmap = ::SelectObject(m_hDrawDC, m_hBitmap);
                }
            }
            else {
                ::SelectObject(m_hDrawDC, m_hBitmap);
            }
        }
        else {
            if (m_hBitmap != nullptr) {
                ::DeleteObject(m_hBitmap);
                m_hBitmap = nullptr;
            }
            m_pBitmapBits = nullptr;
        }        
    }
    return (m_hBitmap != nullptr) && (m_pBitmapBits != nullptr) && (m_hDrawDC != nullptr);
}

// 极致性能的 uint8_t 专用容器，替代 std::vector<uint8_t>
// 原因：在C++17/VS2017下，std::vector<uint8_t>容器的性能非常差
class RichEdit::FastBytes
{
public:
    // 默认构造函数：空容器，无内存分配
    FastBytes() noexcept
        : m_data(nullptr), m_size(0), m_capacity(0)
    {}

    // 析构函数：释放内存
    ~FastBytes() noexcept
    {
        // 使用 free 比 delete[] 更快，无析构函数开销
        if (m_data != nullptr) {
            std::free(m_data);
        }
    }

    // 禁用拷贝（追求极致速度可禁用；需要拷贝可自行实现）
    FastBytes(const FastBytes&) = delete;
    FastBytes& operator=(const FastBytes&) = delete;

    // reserve：预分配内存，不改变大小，无初始化（最快）
    void reserve(size_t new_capacity) noexcept
    {
        if (new_capacity <= m_capacity) {
            return;
        }

        // 原生 malloc 分配，比 vector 的分配器快得多
        uint8_t* new_data = static_cast<uint8_t*>(std::malloc(new_capacity));
        if (!new_data) {
            return; // 内存分配失败不处理（极致性能）
        }

        // 拷贝已有数据（仅拷贝有效数据，无冗余）
        if (m_data != nullptr) {
            if (m_size > 0) {
                std::memcpy(new_data, m_data, m_size);
            }
            std::free(m_data);
        }
        m_data = new_data;
        m_capacity = new_capacity;
    }

    // push_back：尾部添加元素，无异常，无冗余检查
    inline void push_back(uint8_t value) noexcept
    {
        // 容量不足时自动扩容（1.5倍扩容，比2倍更省内存，速度接近）
        if (m_size >= m_capacity) {
            const size_t new_cap = (m_capacity == 0) ? 16 : m_capacity * 3 / 2;
            reserve(new_cap);
        }
        m_data[m_size++] = value;
    }

    // size：返回当前元素数量（内联，直接读取）
    inline size_t size() const noexcept
    {
        return m_size;
    }

    // size：返回当前容量（内联，直接读取）
    inline size_t capacity() const noexcept
    {
        return m_capacity;
    }

    // 快速直接访问（比 at 更快，无检查，内部使用）
    inline uint8_t operator[](size_t index) const noexcept
    {
        return m_data[index];
    }

    //数量清零
    inline void clear() noexcept
    {
        // 只把大小置 0，内存保留，不释放、不拷贝、不初始化
        // 速度 = 1 个指令，比 vector 快得多
        m_size = 0;
    }

    //数量清零，同时释放资源
    inline void clear_release() noexcept
    {
        m_size = 0;
        m_capacity = 0;
        if (m_data != nullptr) {
            std::free(m_data);
            m_data = nullptr;
        }
    }

    //直接返回内部缓冲区指针（最快访问方式，无任何检查）
    inline uint8_t* data() noexcept
    {
        return m_data;
    }

    //直接返回内部缓冲区指针（const 版本）
    inline const uint8_t* data() const noexcept
    {
        return m_data;
    }

    //直接设置元素数量（用于批量写入后的快速更新，无任何检查）
    //调用方需保证 new_size <= m_capacity
    inline void set_size(size_t new_size) noexcept
    {
        m_size = new_size;
    }

private:
    uint8_t* m_data;    // 原生数据指针（无封装，最快访问）
    size_t   m_size;    // 当前元素个数
    size_t   m_capacity;// 已分配的内存容量
};

void RichEdit::PaintRichEdit(IRender* pRender, const UiRect& rcPaint)
{
    if (pRender == nullptr) {
        return;
    }

    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    ITextServices* pTextServices = nullptr;
    if (m_pRichHost != nullptr) {
        pTextServices = m_pRichHost->GetTextServices();
    }
    if ((pTextServices == nullptr) || (m_pRichHost == nullptr)) {
        return;
    }

    const UiRect rc = m_pRichHost->GetControlRect();
    if (rc.IsEmpty()) {
        return;
    }

    std::vector<UiRect> clipRects;
    RenderClipType clipType = pRender->GetClipInfo(clipRects);
    if (clipType == RenderClipType::kEmpty) {
        //如果裁剪区域为空，不需要绘制
        return;
    }

    //获取与本控件的绘制区域交集
    const UiRect& rcDirty = GetPaintRect();
    ASSERT(!rcDirty.IsEmpty());
    if (rcDirty.IsEmpty()) {
        return;
    }

    UiRect rcUpdate = rc;
    rcUpdate.Intersect(rcDirty);
    if (rcUpdate.IsEmpty()) {
        return;
    }

    if (!clipRects.empty()) {
        //clipRects 是裁剪区域拆分的多个矩形（如圆角矩形会拆分为多行矩形），
        //这里只需与本控件的更新区域求交集，必须按所有矩形的包围盒计算，
        //不能逐一求交集，否则更新区域会被裁剪为空，导致文字无法绘制
        UiRect rcClipBound;
        for (const UiRect& clipRect : clipRects) {
            if (clipRect.IsEmpty()) {
                continue;
            }
            rcClipBound.Union(clipRect);
        }
        if (!rcUpdate.Intersect(rcClipBound)) {
            //脏区域矩形与裁剪区域无交集，无需绘制
            return;
        }
    }

    //创建绘制所需DC和位图
    bool bRet = m_txDrawData.CheckCreateBitmap(GetDrawDC(), rc.Width(), rc.Height());
    ASSERT(bRet);
    if (!bRet) {
        return;
    }

    HDC hDrawDC = m_txDrawData.m_hDrawDC;
    LPVOID pBitmapBits = m_txDrawData.m_pBitmapBits;
    ASSERT((pBitmapBits != nullptr) && (hDrawDC != nullptr));
    if ((pBitmapBits == nullptr) || (hDrawDC == nullptr)) {
        return;
    }

    //更新区域（相对于位图左上角坐标）
    rcUpdate.Offset(-rc.left, -rc.top);

    const int32_t nTop = std::max(rcUpdate.top, 0);
    const int32_t nBottom = std::min(rcUpdate.bottom, rc.Height());
    const int32_t nLeft = std::max(rcUpdate.left, 0);
    const int32_t nRight = std::min(rcUpdate.right, rc.Width());
    const int32_t nWidth = rc.Width();

    //复制渲染引擎源位图数据
    //优化：只回读更新区域，避免光标闪烁等小脏区触发整块 GPU->CPU 回读（大文本下开销明显）
    bRet = true;
    if ((nLeft == 0) && (nTop == 0) && (nRight == nWidth) && (nBottom == rc.Height())) {
        //更新区域覆盖整个控件，直接整块回读
        bRet = pRender->ReadPixels(rc, pBitmapBits, (size_t)nWidth * (size_t)rc.Height() * sizeof(uint32_t));
    }
    else {
        const int32_t nUpdateWidth = nRight - nLeft;
        const int32_t nUpdateHeight = nBottom - nTop;
        if ((nUpdateWidth > 0) && (nUpdateHeight > 0)) {
            const size_t nUpdateBytes = (size_t)nUpdateWidth * (size_t)nUpdateHeight * sizeof(uint32_t);
            if (m_pReadBackPixels == nullptr) {
                m_pReadBackPixels = std::make_unique<FastBytes>();
            }
            FastBytes& readBackPixels = *m_pReadBackPixels;
            if ((size_t)readBackPixels.capacity() > 2 * nUpdateBytes) {
                //当缓存过大时，释放内存，重新分配合适的内存，避免占用过多内存
                readBackPixels.clear_release();
            }
            readBackPixels.reserve(nUpdateBytes);
            if ((size_t)readBackPixels.capacity() < nUpdateBytes) {
                return; //内存分配失败
            }
            UiRect rcRead = rc;
            rcRead.left = rc.left + nLeft;
            rcRead.top = rc.top + nTop;
            rcRead.right = rc.left + nRight;
            rcRead.bottom = rc.top + nBottom;
            bRet = pRender->ReadPixels(rcRead, readBackPixels.data(), nUpdateBytes);
            if (bRet) {
                //把回读的局部数据按行拷贝到位图的对应位置（位图其余区域不会被绘制，也不会被写回）
                const uint8_t* pSrc = readBackPixels.data();
                uint8_t* pDst = (uint8_t*)pBitmapBits + ((size_t)nTop * (size_t)nWidth + (size_t)nLeft) * sizeof(uint32_t);
                const size_t nRowBytes = (size_t)nUpdateWidth * sizeof(uint32_t);
                const size_t nDstRowBytes = (size_t)nWidth * sizeof(uint32_t);
                for (int32_t nRow = 0; nRow < nUpdateHeight; ++nRow) {
                    std::memcpy(pDst, pSrc, nRowBytes);
                    pSrc += nRowBytes;
                    pDst += nDstRowBytes;
                }
            }
        }
    }
    ASSERT(bRet);
    if (!bRet) {
        return;
    }

    //清除Alpha通道（标记为全部透明）
    const uint32_t alphaMask = 0xFF000000u; //Alpha通道掩码
    const uint32_t alphaClear = ~alphaMask; //清除Alpha后的像素掩码

    if (m_pAlphaValues == nullptr) {
        m_pAlphaValues = std::make_unique<FastBytes>();
    }
    FastBytes& alphaValues = *m_pAlphaValues; //记住该区域内原来的Alpha值
    int32_t nEstSize = (nBottom - nTop) * (nRight - nLeft);
    if (nEstSize > 0) {
        if ((int32_t)alphaValues.capacity() > 2 * nEstSize) {
            //当缓存过大时，释放内存，重新分配合适的内存，避免占用过多内存
            alphaValues.clear_release();
        }
        alphaValues.reserve(nEstSize);
    }
    //重置大小，保留已分配的容量（避免残留旧数据影响后续恢复）
    alphaValues.clear();

    bool bHasBkClolor = false; //标记是否设置了背景色
    bool bUseBkColorAlpha = false; //标记第二阶段恢复Alpha时是否使用bkColor的Alpha常量
    uint8_t bkColorAlphaValue = 0; //bkColor的Alpha值（仅在 bUseBkColorAlpha=true 时使用）

    //第一遍：保存原始Alpha值并清零Alpha通道
    //优化：使用 uint32_t 像素操作 + __restrict，让编译器自动向量化（SSE2 一次处理 4 像素，AVX2 处理 8 像素）
    if (nEstSize > 0) {
        uint8_t* __restrict pDst = alphaValues.data();
        uint32_t* __restrict pBits32 = (uint32_t*)pBitmapBits;
        uint32_t alphaOr = 0; //用位或累积任一像素的 Alpha 通道，避免逐像素分支破坏向量化
        for (int32_t i = nTop; i < nBottom; ++i) {
            uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
            uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
            while (pRow < pEnd) {
                const uint32_t pixel = *pRow;
                *pDst++ = (uint8_t)(pixel >> 24); //保存原始Alpha字节
                alphaOr |= pixel; //累积（任何像素Alpha非0都会反映到 alphaOr 的高字节）
                *pRow = pixel & alphaClear; //清零Alpha通道
                ++pRow;
            }
        }
        //循环结束后统一判断是否有非零Alpha（避免循环内分支破坏自动向量化）
        bHasBkClolor = ((alphaOr & alphaMask) != 0);
        //同步 size 维护不变量（实际第二阶段使用 data() + 已知 nEstSize，不依赖 size()）
        alphaValues.set_size((size_t)nEstSize);
    }
    if (!bHasBkClolor && IsAlpha()) {
        //如果控件设置了透明度，并且未设置背景，直接绘制文字会无法正常显示，自动处理背景色问题
        DString bkColor = GetBkColor();
        if (bkColor.empty()) {
            Control* pParent = GetParent();
            while ((pParent != nullptr) && bkColor.empty()) {
                bkColor = pParent->GetBkColor();
                pParent = pParent->GetParent();
            }
        }
        UiColor bkColorValue;
        if (!bkColor.empty()) {
            bkColorValue = GetUiColor(bkColor);
        }
        if (!bkColorValue.IsEmpty()) {
            //使用bkColor的Alpha常量作为恢复值，避免对 alphaValues 做无效的逐像素填充
            bUseBkColorAlpha = true;
            bkColorAlphaValue = bkColorValue.GetA();
            //优化：把 BGR 预拼成单个 uint32_t 字面量（alpha=0），整像素一次写
            //     内层循环只剩 1 次 store + 1 次指针递增，热循环可被完全向量化
            const uint32_t bkColorPixel = ((uint32_t)bkColorValue.GetR() << 16) |
                                          ((uint32_t)bkColorValue.GetG() << 8) |
                                          (uint32_t)bkColorValue.GetB();
            uint32_t* __restrict pBits32 = (uint32_t*)pBitmapBits;
            for (int32_t i = nTop; i < nBottom; ++i) {
                uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
                uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
                while (pRow < pEnd) {
                    *pRow = bkColorPixel;
                    ++pRow;
                }
            }
        }
    }

    //位图的矩形区域
    RECTL rcBitmap = { 0, };
    rcBitmap.left = 0;
    rcBitmap.top = 0;
    rcBitmap.right = rcBitmap.left + rc.Width();
    rcBitmap.bottom = rcBitmap.top + rc.Height();

    //设置裁剪信息，避免绘制非更新区域
    bool bSetClipRect = false;
    if (!clipRects.empty()) {
        size_t nCount = clipRects.size() + 1;
        size_t nSize = sizeof(RGNDATAHEADER) + nCount * sizeof(RECT);
        RGNDATA* rgnData = (RGNDATA*)::malloc(nSize);
        ASSERT(rgnData != nullptr);
        if (rgnData != nullptr) {
            memset(rgnData, 0, nSize);
            rgnData->rdh.dwSize = sizeof(RGNDATAHEADER);
            rgnData->rdh.iType = RDH_RECTANGLES;
            rgnData->rdh.nCount = (DWORD)nCount;
            rgnData->rdh.rcBound.left = 0;
            rgnData->rdh.rcBound.top = 0;
            rgnData->rdh.rcBound.right = rc.Width();
            rgnData->rdh.rcBound.bottom = rc.Height();

            nCount = 0;
            LPRECT pRc = (LPRECT)rgnData->Buffer;
            for (UiRect clipRect : clipRects) {
                clipRect.Offset(-rc.left, -rc.top);
                RECT rcClip = { clipRect.left, clipRect.top, clipRect.right, clipRect.bottom };
                pRc[nCount++] = rcClip;
            }

            RECT rcClip = { rcUpdate.left, rcUpdate.top, rcUpdate.right, rcUpdate.bottom };
            pRc[nCount++] = rcClip;

            HRGN hRgn = ::ExtCreateRegion(nullptr, (DWORD)nSize, rgnData);
            ::free(rgnData);
            if (hRgn != nullptr) {
                bSetClipRect = true;
                ::SelectClipRgn(hDrawDC, hRgn);
                ::DeleteObject(hRgn);
            }
        }
    }
    if (!bSetClipRect) {
        ::IntersectClipRect(hDrawDC, rcUpdate.left, rcUpdate.top, rcUpdate.right, rcUpdate.bottom);
    }
    
    RECT rectUpdate = { rcUpdate.left, rcUpdate.top, rcUpdate.right, rcUpdate.bottom };
    pTextServices->TxDraw(DVASPECT_CONTENT,     // Draw Aspect
                            /*-1*/0,            // Lindex
                            nullptr,            // Info for drawing optimazation
                            nullptr,            // target device information
                            hDrawDC,            // Draw device HDC
                            nullptr,            // Target device HDC
                            &rcBitmap,          // Bounding client rectangle
                            nullptr,            // Clipping rectangle for metafiles
                            &rectUpdate,        // Update rectangle
                            nullptr,            // Call back function
                            0,                  // Call back parameter
                            0);                 // What view of the object

    //恢复Alpha(绘制过程中，会导致绘制区域部分的Alpha通道出现异常)
    //优化：使用 uint32_t 像素操作 + 位运算无分支混合，编译器自动向量化
    //      关键技巧：mask = (pixel & alphaMask) == 0 ? alphaMask : 0 用 CMOV 实现，无分支
    //      仅在 bHasBkClolor 或 bUseBkColorAlpha 为真时才执行（避免无意义的全位图扫描）：
    //        - bHasBkClolor==true：第一遍保存了原始Alpha，需要用 alphaValues 恢复
    //        - bUseBkColorAlpha==true：bkColor路径填充了位图，需要用 bkColorAlpha 恢复
    //        - 两者都==false：位图本来就是全透明的（从渲染器读出来就是 alpha=0），
    //                        TxDraw 后文字部分 alpha>0，背景部分 alpha=0，正好就是想要的最终状态，
    //                        完全跳过第二阶段（省掉一次完整的位图扫描）
    if (bHasBkClolor || bUseBkColorAlpha) {
        uint32_t* __restrict pBits32 = (uint32_t*)pBitmapBits;
        if (bUseBkColorAlpha) {
            //使用bkColor的Alpha常量恢复，无需逐像素读取 alphaValues
            const uint32_t bkAlphaShifted = (uint32_t)bkColorAlphaValue << 24;
            for (int32_t i = nTop; i < nBottom; ++i) {
                uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
                uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
                while (pRow < pEnd) {
                    const uint32_t pixel = *pRow;
                    //无分支：若当前Alpha为0则使用 bkAlphaShifted，否则保持原值
                    const uint32_t mask = ((pixel & alphaMask) == 0) ? alphaMask : 0;
                    *pRow = (pixel & alphaClear) | (bkAlphaShifted & mask);
                    ++pRow;
                }
            }
        }
        else {
            //使用第一遍保存的原始Alpha值恢复
            const uint8_t* __restrict pSrc = alphaValues.data();
            for (int32_t i = nTop; i < nBottom; ++i) {
                uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
                uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
                while (pRow < pEnd) {
                    const uint32_t pixel = *pRow;
                    const uint32_t savedShifted = (uint32_t)(*pSrc) << 24;
                    //无分支：若当前Alpha为0则使用 savedShifted，否则保持原值
                    const uint32_t mask = ((pixel & alphaMask) == 0) ? alphaMask : 0;
                    *pRow = (pixel & alphaClear) | (savedShifted & mask);
                    ++pSrc;
                    ++pRow;
                }
            }
        }
    }

    //将绘制完成的数据，回写到渲染引擎位图
    rcUpdate.Offset(rc.left, rc.top);
    bRet = pRender->WritePixels(pBitmapBits, rc.Width() * rc.Height() * sizeof(uint32_t), rc, rcUpdate);
    ASSERT(bRet);
}

void RichEdit::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    PaintCaret(pRender, rcPaint);

    ScrollBar* pVScrollBar = GetVScrollBar();
    ScrollBar* pHScrollBar = GetHScrollBar();
    if (m_items.size() > 0) {
        UiRect rc = GetRectWithoutPadding();
        if (!!GetScrollBarFloat()) {
            if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
                rc.right -= pVScrollBar->GetFixedWidth().GetInt32();
            }
            if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
                rc.bottom -= pHScrollBar->GetFixedHeight().GetInt32();
            }
        }
        if (!UiRect::Intersect(rcTemp, rcPaint, rc)) {
            for (auto it = m_items.begin(); it != m_items.end(); ++it) {
                auto pControl = *it;
                if ((pControl == nullptr) || !pControl->IsVisible()) {
                    continue;
                }
                UiRect controlPos = pControl->GetPos();
                if (!UiRect::Intersect(rcTemp, rcPaint, controlPos)) {
                    continue;
                }
                if (pControl->IsFloat()) {
                    if (!UiRect::Intersect(rcTemp, GetRect(), controlPos)) {
                        continue;
                    }
                    pControl->AlphaPaint(pRender, rcPaint);
                }
            }
        }
        else {
            AutoClip childClip(pRender, rcTemp);
            for (auto it = m_items.begin(); it != m_items.end(); ++it) {
                auto pControl = *it;
                if ((pControl == nullptr) || !pControl->IsVisible()) {
                    continue;
                }
                UiRect controlPos = pControl->GetPos();
                if (!UiRect::Intersect(rcTemp, rcPaint, controlPos)) {
                    continue;
                }
                if (pControl->IsFloat()) {
                    if (!UiRect::Intersect(rcTemp, GetRect(), controlPos)) {
                        continue;
                    }
                    pControl->AlphaPaint(pRender, rcPaint);
                }
                else {
                    if (!UiRect::Intersect(rcTemp, rc, controlPos)) {
                        continue;
                    }
                    pControl->AlphaPaint(pRender, rcPaint);
                }
            }
        }
    }

    if ((pVScrollBar != nullptr) && pVScrollBar->IsVisible()) {
        UiRect verBarPos = pVScrollBar->GetPos();
        if (UiRect::Intersect(rcTemp, rcPaint, verBarPos)) {
            pVScrollBar->AlphaPaint(pRender, rcPaint);
        }
    }

    if ((pHScrollBar != nullptr) && pHScrollBar->IsVisible()) {
        UiRect horBarPos = pHScrollBar->GetPos();
        if (UiRect::Intersect(rcTemp, rcPaint, horBarPos)) {
            pHScrollBar->AlphaPaint(pRender, rcPaint);
        }
    }
}

void RichEdit::PaintBorder(IRender* pRender)
{
    BaseClass::PaintBorder(pRender);
    if (!IsFocused() || IsReadOnly() || !IsEnabled()) {
        return;
    }
    //绘制下边线
    DString borderColor = GetFocusedBottomBorderColor();
    int32_t borderSize = GetFocusedBottomBorderSize();
    if ((borderSize > 0) && !borderColor.empty()) {
        UiColor dwBorderColor = GetUiColor(borderColor);
        UiRect rcBorder = GetRect();
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        GetBorderRound(fRoundWidth, fRoundHeight);

        float fBottomBorderWidth = Dpi().GetScaleFloat(borderSize);
        rcBorder.right -= int32_t(fRoundWidth + 0.5f);
        rcBorder.left -= int32_t(fRoundWidth + 0.5f);
        UiPointF pt1((float)rcBorder.left, (float)rcBorder.bottom - fBottomBorderWidth / 2);
        UiPointF pt2((float)rcBorder.right, (float)rcBorder.bottom - fBottomBorderWidth / 2);
        DrawBorderLine(pRender, pt1, pt2, fBottomBorderWidth, dwBorderColor, GetBorderDashStyle());
    }
}

void RichEdit::CreateCaret(int32_t xWidth, int32_t yHeight)
{
    m_iCaretWidth = xWidth;
    m_iCaretHeight = yHeight;
    if (m_iCaretWidth < 0) {
        m_iCaretWidth = 0;
    }
    if (m_iCaretHeight < 0) {
        m_iCaretHeight = 0;
    }
}

void RichEdit::GetCaretSize(int32_t& xWidth, int32_t& yHeight) const
{
    xWidth = m_iCaretWidth;
    yHeight = m_iCaretHeight;
}

void RichEdit::ShowCaret(bool fShow)
{
    if (fShow) {
        m_bIsCaretVisible = true;
        m_drawCaretFlag.Cancel();
        std::function<void()> closure = UiBind(&RichEdit::ChangeCaretVisible, this);
        GlobalManager::Instance().Timer().AddTimer(m_drawCaretFlag.GetWeakFlag(), closure, 500);
    }
    else {
        m_bIsCaretVisible = false;
        m_drawCaretFlag.Cancel();
    }

    Invalidate();
}

void RichEdit::SetCaretColor(const DString& dwColor)
{
    m_sCaretColor = dwColor;
}

DString RichEdit::GetCaretColor() const
{
    return m_sCaretColor.c_str();
}

UiRect RichEdit::GetCaretRect() const
{
    UiRect rc = { m_iCaretPosX, m_iCaretPosY, m_iCaretPosX + m_iCaretWidth, m_iCaretPosY + m_iCaretHeight };
    return rc;
}

void RichEdit::SetCaretPos(int32_t xPos, int32_t yPos)
{
    m_iCaretPosX = xPos;
    m_iCaretPosY = yPos;
    ShowCaret(!m_richCtrl.HasSelText());
}

void RichEdit::GetCaretPos(int32_t& xPos, int32_t& yPos) const
{
    xPos = m_iCaretPosX;
    yPos = m_iCaretPosY;
}

void RichEdit::ChangeCaretVisible()
{
    m_bIsCaretVisible = !m_bIsCaretVisible;
    Invalidate();
}

void RichEdit::PaintCaret(IRender* pRender, const UiRect& /*rcPaint*/)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (IsReadOnly() && m_bNoCaretReadonly) {
        return;
    }

    if (m_bIsCaretVisible && !m_bIsComposition) {
        UiColor dwClrColor;
        if (!m_sCaretColor.empty()) {
            dwClrColor = this->GetUiColor(m_sCaretColor.c_str());
        }
        if (dwClrColor.IsEmpty()) {
            //默认光标颜色
            if ((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode()) {
                //深色主题
                dwClrColor = UiColor(UiColors::White);
            }
            else {
                //浅色主题
                dwClrColor = UiColor(UiColors::Black);
            }
        }
        //插入点坐标为光标矩形的左边界；画笔以线宽中心对齐，因此绘制点取插入点加半个线宽，
        //使光标占据[m_iCaretPosX, m_iCaretPosX + m_iCaretWidth)区间（与RichEdit2实现一致）
        const float fCaretCenterX = (float)m_iCaretPosX + (float)m_iCaretWidth / 2.0f;
        pRender->DrawLine(UiPointF(fCaretCenterX, (float)m_iCaretPosY), UiPointF(fCaretCenterX, (float)(m_iCaretPosY + m_iCaretHeight)), dwClrColor, (float)m_iCaretWidth);
    }
}

void RichEdit::SetPromptMode(bool bPrompt)
{
    if(bPrompt == m_bAllowPrompt)
        return;
    m_bAllowPrompt = bPrompt;
    Invalidate();
}

DString RichEdit::GetPromptText() const
{
    DString strText = m_sPromptText.c_str();
    if (strText.empty() && !m_sPromptTextId.empty()) {
        strText = GlobalManager::Instance().Lang().GetStringByID(m_sPromptTextId.c_str());
    }

    return strText;
}

std::string RichEdit::GetUTF8PromptText() const
{
    std::string strOut = StringConvert::TToUTF8(GetPromptText());
    return strOut;
}

void RichEdit::SetPromptText(const DString& strText)
{
    if (m_sPromptText != strText) {
        m_sPromptText = strText;
        Invalidate();
    }
}

void RichEdit::SetUTF8PromptText(const std::string& strText)
{
    DString strOut = StringConvert::UTF8ToT(strText);
    SetPromptText(strOut);
}

void RichEdit::SetPromptTextId(const DString& strTextId)
{
    if (m_sPromptTextId != strTextId) {
        m_sPromptTextId = strTextId;
        Invalidate();
    }
}

void RichEdit::SetUTF8PromptTextId(const std::string& strTextId)
{
    DString strOut = StringConvert::UTF8ToT(strTextId);
    SetPromptTextId(strOut);
}

void RichEdit::PaintPromptText(IRender* pRender)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (!m_bAllowPrompt) {
        return;
    }
    if (GetTextLength() != 0) {
        return;
    }

    if (m_pRichHost == nullptr) {
        return;
    }

    DString strPrompt = GetPromptText();
    if (strPrompt.empty() || m_sPromptColor.empty()) {
        return;
    }

    UiRect rc;
    m_pRichHost->GetControlRect(&rc);

    //提示文字与正常文本使用相同的对齐方式（GetControlRect已去除文本内边距）
    uint32_t uTextStyle = TEXT_NOCLIP;
    HorAlignType hAlignType = m_pRichHost->GetTextHAlignType();
    if (hAlignType == HorAlignType::kAlignCenter) {
        uTextStyle |= TEXT_HCENTER;
    }
    else if (hAlignType == HorAlignType::kAlignRight) {
        uTextStyle |= TEXT_RIGHT;
    }
    else {
        uTextStyle |= TEXT_LEFT;
    }

    DrawStringParam drawParam;
    drawParam.pFont = GetIFontById(m_sFontId.c_str());
    drawParam.uFormat = uTextStyle;
    drawParam.textRect = rc;
    drawParam.dwTextColor = GetUiColor(m_sPromptColor.c_str());

    pRender->DrawString(strPrompt, drawParam);
}

DString RichEdit::GetFocusedImage()
{
    if (m_pFocusedImage != nullptr) {
        return m_pFocusedImage->GetImageString();
    }
    return DString();
}

void RichEdit::SetFocusedImage( const DString& strImage )
{
    if (m_pFocusedImage == nullptr) {
        m_pFocusedImage = new Image;
    }
    m_pFocusedImage->SetImageString(strImage, Dpi());
    Invalidate();
}

void RichEdit::PaintStateImages(IRender* pRender)
{
    if (IsReadOnly()) {
        return;
    }

    if (IsFocused()) {
        if (m_pFocusedImage != nullptr) {
            PaintImage(pRender, m_pFocusedImage);
        }        
        PaintPromptText(pRender);
    }
    else {
        BaseClass::PaintStateImages(pRender);
        PaintPromptText(pRender);
    }
}

void RichEdit::SetNoSelOnKillFocus(bool bNoSel)
{
    m_bNoSelOnKillFocus = bNoSel;
}

void RichEdit::SetSelAllOnFocus(bool bSelAll)
{
    m_bSelAllOnFocus = bSelAll;
}

void RichEdit::SetNoCaretReadonly()
{
    m_bNoCaretReadonly = true;
}

float RichEdit::GetRowSpacingMul() const
{
    return m_fRowSpacingMul;
}

void RichEdit::SetRowSpacingMul(float fRowSpacingMul)
{
    if (m_fRowSpacingMul != fRowSpacingMul) {
        m_fRowSpacingMul = fRowSpacingMul;
        if (m_fRowSpacingMul <= 0.01f) {
            m_fRowSpacingMul = 1.0f;
        }
        DoSetRowSpacingMul(m_fRowSpacingMul);
    }
}

void RichEdit::DoSetRowSpacingMul(float fRowSpacingMul)
{
    PARAFORMAT2 pf2;
    GetParaFormat(pf2);
    pf2.cbSize = sizeof(PARAFORMAT2);
    pf2.dwMask = PFM_LINESPACING;            // 必须设置此掩码以启用行间距
    pf2.bLineSpacingRule = 5;                // 多倍行距模式
    pf2.dyLineSpacing = (LONG)(fRowSpacingMul * 20); // fRowSpacingMul 倍行距（fRowSpacingMul * 20）
    SetParaFormat(pf2);
}

void RichEdit::ClearImageCache()
{
    BaseClass::ClearImageCache();
    if (m_pFocusedImage != nullptr) {
        m_pFocusedImage->ClearImageCache();
    }    
}

void RichEdit::SetTextPadding(UiPadding padding, bool bNeedDpiScale)
{
    ASSERT((padding.left >= 0) && (padding.top >= 0) && (padding.right >= 0) && (padding.bottom >= 0));
    if ((padding.left < 0) || (padding.top < 0) ||
        (padding.right < 0) || (padding.bottom < 0)) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScalePadding(padding);
    }
    if (!GetTextPadding().Equals(padding)) {
        m_rcTextPadding.left = TruncateToUInt16(padding.left);
        m_rcTextPadding.top = TruncateToUInt16(padding.top);
        m_rcTextPadding.right = TruncateToUInt16(padding.right);
        m_rcTextPadding.bottom = TruncateToUInt16(padding.bottom);
        RelayoutOrRedraw();
    }
}

UiPadding RichEdit::GetTextPadding() const
{
    return UiPadding(m_rcTextPadding.left, m_rcTextPadding.top, m_rcTextPadding.right, m_rcTextPadding.bottom);
}

void RichEdit::SetUseControlCursor(bool bUseControlCursor)
{
    m_bUseControlCursor = bUseControlCursor;
}

void RichEdit::GetClipboardText(DStringW& out )
{
    out.clear();
    BOOL ret = ::OpenClipboard(nullptr);
    if(ret) {
        if(::IsClipboardFormatAvailable(CF_UNICODETEXT)) {
            HANDLE h = ::GetClipboardData(CF_UNICODETEXT);
            if(h != INVALID_HANDLE_VALUE) {
                DStringW::value_type* buf = (DStringW::value_type*)::GlobalLock(h);
                if(buf != nullptr)    {
                    DStringW str(buf, GlobalSize(h)/sizeof(DStringW::value_type));
                    out = str;
                    ::GlobalUnlock(h);
                }
            }
        }
        else if(::IsClipboardFormatAvailable(CF_TEXT)) {
            HANDLE h = ::GetClipboardData(CF_TEXT);
            if(h != INVALID_HANDLE_VALUE) {
                char* buf = (char*)::GlobalLock(h);
                if(buf != nullptr)    {
                    std::string str(buf, GlobalSize(h));
                    out = StringConvert::MBCSToUnicode(str);
                    ::GlobalUnlock(h);
                }
            }
        }
        ::CloseClipboard();
    }
}

void RichEdit::AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID)
{ 
    AttachEvent(kEventSelChanged, callback, callbackID);
    uint32_t oldEventMask = m_richCtrl.GetEventMask();
    if (!(oldEventMask & ENM_SELCHANGE)) {
        m_richCtrl.SetEventMask(oldEventMask | ENM_SELCHANGE);
        ASSERT(m_richCtrl.GetEventMask() & ENM_SELCHANGE);
        ASSERT(m_richCtrl.GetEventMask() & ENM_CHANGE);
        ASSERT(m_richCtrl.GetEventMask() & ENM_LINK);
    }    
}

void RichEdit::SetEnableWheelZoom(bool bEnable)
{
    m_bEnableWheelZoom = bEnable;
}

bool RichEdit::IsEnableWheelZoom(void) const
{
    return m_bEnableWheelZoom;
}

void RichEdit::SetEnableDefaultContextMenu(bool bEnable)
{
    if (m_bEnableDefaultContextMenu != bEnable) {
        m_bEnableDefaultContextMenu = bEnable;
        if (bEnable) {
            AttachContextMenu([this](const ui::EventArgs& args) {
                if (args.eventType == ui::kEventContextMenu) {
                    ui::UiPoint pt = args.ptMouse;
                    if ((pt.x != -1) && (pt.y != -1)) {
                        //鼠标右键点击产生的上下文菜单：光标移动到点击位置
                        ShowPopupMenu(pt, true);
                    }
                    else {
                        //按Shift + F10，由系统产生上下文菜单：保持光标位置不变，菜单在光标位置弹出
                        int32_t nSelStart = 0;
                        int32_t nSelEnd = 0;
                        GetSel(nSelStart, nSelEnd);
                        //光标不在可视范围内时，先滚动到可视区域内，保证菜单弹出位置正确
                        ScrollCaret();
                        //系统控件的字符坐标是布局坐标，需要扣减外层滚动容器的偏移，转换为窗口客户区坐标
                        UiPoint caretPt = PosFromChar(nSelEnd);
                        const UiPoint scrollOffset = GetScrollOffsetInScrollBox();
                        caretPt.Offset(-scrollOffset.x, -scrollOffset.y);
                        ShowPopupMenu(caretPt, false);
                    }
                }
                return true;
                });
        }
        else {
            DetachEvent(kEventContextMenu);
        }
    }
}

bool RichEdit::IsEnableDefaultContextMenu() const
{
    return m_bEnableDefaultContextMenu;
}

void RichEdit::ShowPopupMenu(const ui::UiPoint& point, bool bUpdateCaretPos)
{
    RichEdit* pRichEdit = this;
    if ((pRichEdit == nullptr) || !pRichEdit->IsEnabled() || pRichEdit->IsPasswordMode()) {
        return;
    }

    //如果没有选中文本，则将光标切换到当前点击的位置（键盘快捷键产生的菜单不改变光标位置）
    int32_t nStartChar = 0; 
    int32_t nEndChar = 0;
    pRichEdit->GetSel(nStartChar, nEndChar);
    if (bUpdateCaretPos && (nStartChar == nEndChar)) {
        //point是窗口客户区坐标，需要加上外层滚动容器的偏移，转换为系统控件的布局坐标
        UiPoint ptLayout = point;
        const UiPoint scrollOffset = GetScrollOffsetInScrollBox();
        ptLayout.Offset(scrollOffset.x, scrollOffset.y);
        int32_t pos = pRichEdit->m_richCtrl.CharFromPos(POINT{ ptLayout.x, ptLayout.y });
        if (pos >= 0) {
            pRichEdit->SetSel(pos, pos);
            pRichEdit->GetSel(nStartChar, nEndChar);
        }
    }
    
    DString skinFolder = DString(DUILIB_PUBLIC_RES_DIR) + _T("/menu/");
    Menu* menu = new Menu(GetWindow());//需要设置父窗口，否在菜单弹出的时候，程序状态栏编程非激活状态
    menu->SetSkinFolder(skinFolder);
    DString xml(_T("rich_edit_menu.xml"));

    //菜单显示过程中，不隐藏当前选择的文本
    m_bContextMenuShown = true;
    if ((m_pRichHost != nullptr) && m_pRichHost->IsHideSelection()) {
        m_pRichHost->SetHideSelection(false);
    }
    //菜单关闭事件
    std::weak_ptr<WeakFlag> richEditFlag = GetWeakFlag();
    menu->AttachWindowCloseMsg([this, richEditFlag](const ui::EventArgs&) {
        if (!richEditFlag.expired()) {
            m_bContextMenuShown = false;
            //恢复HideSelection属性
            if((m_pRichHost != nullptr) && (m_pRichHost->IsHideSelection() != m_bHideSelection) && !IsFocused()) {
                m_pRichHost->SetHideSelection(m_bHideSelection);
            }
        }
        return true;
        });

    //菜单弹出位置的坐标应为屏幕坐标
    UiPoint pt = point;
    ClientToScreen(pt);
    menu->ShowMenu(xml, pt);

    ui::MenuItem* menu_item = nullptr;
    //更新命令状态，并添加菜单命令响应
    bool hasSelText = nEndChar > nStartChar ? true : false;
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_copy")));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Copy();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_cut")));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Cut();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_paste")));
    if (menu_item != nullptr) {
        if (!pRichEdit->CanPaste()) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Paste();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_del")));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Clear();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_sel_all")));
    if (menu_item != nullptr) {
        if ((nStartChar == 0) && (nEndChar == pRichEdit->GetTextLength())) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->SetSelAll();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_undo")));
    if (menu_item != nullptr) {
        if (!pRichEdit->CanUndo()) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Undo();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(_T("edit_menu_redo")));
    if (menu_item != nullptr) {
        if (!pRichEdit->CanRedo()) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Redo();
            return true;
            });
    }
}

void RichEdit::OnTextChanged()
{
    if (IsNumberOnly() && ((GetMinNumber() != INT64_MIN) || (GetMaxNumber() != INT64_MAX))) {
        //数字模式，检查文本对应的数字是否在范围内
        DString text = GetText();
        if (!text.empty()) {
            int64_t n = StringUtil::StringToInt64(text);
            if (n < GetMinNumber()) {
                //超过最小数字，进行修正
                int64_t newValue = GetMinNumber();
                SetTextNoEvent(StringUtil::Int64ToString(newValue));
                if (!m_bDisableTextChangeEvent) {
                    SendEvent(kEventTextChanged);
                }
                return;
            }
            else if (n > GetMaxNumber()) {
                //超过最大数字，进行修正
                int64_t newValue = GetMaxNumber();
                SetTextNoEvent(StringUtil::Int64ToString(newValue));
                if (!m_bDisableTextChangeEvent) {
                    SendEvent(kEventTextChanged);
                }
                return;
            }
        }
    }
    if (!m_bDisableTextChangeEvent) {
        SendEvent(kEventTextChanged);
    }
}

bool RichEdit::SetSpinClass(const DString& spinClass)
{
    DString spinBoxClass;
    DString spinBtnUpClass;
    DString spinBtnDownClass;
    std::vector<DString> classNames = StringUtil::Split(spinClass, _T(","));
    if (classNames.size() == 3) {
        auto iter = classNames.begin();
        spinBoxClass = *iter++;
        spinBtnUpClass = *iter++;
        spinBtnDownClass = *iter++;
    }
    if (!spinClass.empty()) {
        ASSERT(!spinBoxClass.empty() && !spinBtnUpClass.empty() && !spinBtnDownClass.empty());
    }
    if (!spinBoxClass.empty() && !spinBtnUpClass.empty() && !spinBtnDownClass.empty()) {        
        Button* pUpButton = nullptr;
        Button* pDownButton = nullptr;
        if (m_pSpinBox == nullptr) {
            m_pSpinBox = new VBox(GetWindow());
            AddItem(m_pSpinBox);

            pUpButton = new Button(GetWindow());
            //Spin按钮不参与TAB键切换焦点，也不获取焦点（点击时不打断编辑框输入）
            pUpButton->SetTabStop(false);
            pUpButton->SetNoFocus();
            m_pSpinBox->AddItem(pUpButton);

            pDownButton = new Button(GetWindow());
            pDownButton->SetTabStop(false);
            pDownButton->SetNoFocus();
            m_pSpinBox->AddItem(pDownButton);
        }
        else {
            pUpButton = dynamic_cast<Button*>(m_pSpinBox->GetItemAt(0));
            pDownButton = dynamic_cast<Button*>(m_pSpinBox->GetItemAt(1));            
        }

        ASSERT((pUpButton != nullptr) && (pDownButton != nullptr));
        if ((pUpButton == nullptr) || (pDownButton == nullptr)) {
            RemoveItem(m_pSpinBox);
            m_pSpinBox = nullptr;
            return false;
        }
        m_pSpinBox->SetClass(spinBoxClass);
        pUpButton->SetClass(spinBtnUpClass);
        pDownButton->SetClass(spinBtnDownClass);
        
        //挂载事件处理
        pUpButton->DetachEvent(kEventClick);
        pUpButton->AttachClick([this](const EventArgs& /*args*/){
            AdjustTextNumber(GetSpinStep());
            return true;
            });

        pUpButton->DetachEvent(kEventMouseButtonDown);
        pUpButton->AttachButtonDown([this](const EventArgs& /*args*/) {
            StartAutoAdjustTextNumberTimer(GetSpinStep());
            return true;
            });

        pUpButton->DetachEvent(kEventMouseButtonUp);
        pUpButton->AttachButtonUp([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });

        pUpButton->DetachEvent(kEventMouseLeave);
        pUpButton->AttachMouseLeave([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });

        pDownButton->DetachEvent(kEventClick);
        pDownButton->AttachClick([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            AdjustTextNumber(-GetSpinStep());
            return true;
            });

        pDownButton->DetachEvent(kEventMouseButtonDown);
        pDownButton->AttachButtonDown([this](const EventArgs& /*args*/) {
            StartAutoAdjustTextNumberTimer(-GetSpinStep());
            return true;
            });

        pDownButton->DetachEvent(kEventMouseButtonUp);
        pDownButton->AttachButtonUp([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });

        pDownButton->DetachEvent(kEventMouseLeave);
        pDownButton->AttachMouseLeave([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });
        return true;
    }
    else {
        if (m_pSpinBox != nullptr) {
            RemoveItem(m_pSpinBox);
            m_pSpinBox = nullptr;
        }    
    }
    return false;
}

bool RichEdit::SetEnableSpin(bool bEnable, const DString& spinClass, int64_t nMin, int64_t nMax)
{
    bool bRet = false;
    if (bEnable) {
        ASSERT(!spinClass.empty());
        if (spinClass.empty()) {
            return false;
        }
        bRet = SetSpinClass(spinClass);
        if (bRet) {
            SetNumberOnly(true);
            if ((nMin != 0) || (nMax != 0)) {
                SetMaxNumber(nMax);
                SetMinNumber(nMin);
            }            
        }
    }
    else {
        bool hasSpin = m_pSpinBox != nullptr;
        SetSpinClass(_T(""));
        bRet = true;
        if (hasSpin) {
            SetNumberOnly(false);
            SetMaxNumber(INT64_MAX);
            SetMinNumber(INT64_MIN);
        }        
    }
    return bRet;
}

int64_t RichEdit::GetTextNumber() const
{
    DString text = GetText();
    if (text.empty()) {
        return 0;
    }
    int64_t n = StringUtil::StringToInt64(text);
    return n;
}

void RichEdit::SetTextNumber(int64_t nValue)
{
    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    if (!m_numberFormat.empty()) {
        SetText(StringUtil::Printf(m_numberFormat.c_str(), nValue));
    }
    else {
        SetText(StringUtil::Int64ToString(nValue));
    }
    if ((nSelStartChar == nSelEndChar) && (nSelStartChar >= 0) && (nSelStartChar <= GetTextLength())) {
        SetSel(nSelStartChar, nSelStartChar);
    }
}

void RichEdit::AdjustTextNumber(int32_t nDelta)
{
    ASSERT(IsNumberOnly());
    if (IsNumberOnly()) {
        const int64_t nOldValue = GetTextNumber();
        int64_t nNewValue = nOldValue + nDelta;
        if (((GetMinNumber() != INT64_MIN) || (GetMaxNumber() != INT64_MAX))) {
            if (nNewValue > GetMaxNumber()) {
                //超过最大数字，进行修正
                nNewValue = GetMaxNumber();
            }
            else if (nNewValue < GetMinNumber()) {
                //小于最小数字，进行修正
                nNewValue = GetMinNumber();
            }
        }
        if (nNewValue != nOldValue) {
            SetTextNumber(nNewValue);
        }
    }
}

void RichEdit::StartAutoAdjustTextNumberTimer(int32_t nDelta)
{
    if (nDelta != 0) {
        //启动定时器
        m_flagAdjustTextNumber.Cancel();
        std::function<void()> closure = UiBind(&RichEdit::StartAutoAdjustTextNumber, this, nDelta);
        GlobalManager::Instance().Timer().AddTimer(m_flagAdjustTextNumber.GetWeakFlag(), closure, 1000, 1);
    }
}

void RichEdit::StartAutoAdjustTextNumber(int32_t nDelta)
{
    if (nDelta != 0) {
        //启动定时器
        m_flagAdjustTextNumber.Cancel();
        std::function<void()> closure = UiBind(&RichEdit::AdjustTextNumber, this, nDelta);
        GlobalManager::Instance().Timer().AddTimer(m_flagAdjustTextNumber.GetWeakFlag(), closure, 120);
    }
}

void RichEdit::StopAutoAdjustTextNumber()
{
    m_flagAdjustTextNumber.Cancel();
}

void RichEdit::SetSpinStep(int32_t nStep)
{
    ASSERT(nStep > 0);
    if (nStep > 0) {
        m_nSpinStep = nStep;
    }
}

int32_t RichEdit::GetSpinStep() const
{
    return m_nSpinStep;
}

void RichEdit::SetReplaceNewline(bool bReplaceNewline)
{
    m_bReplaceNewline = bReplaceNewline;
}

bool RichEdit::IsReplaceNewline() const
{
    return m_bReplaceNewline;
}

void RichEdit::SetClearBtnClass(const DString& btnClass)
{
    if (!btnClass.empty()) {
        ASSERT(m_pClearButton == nullptr);
        if (m_pClearButton != nullptr) {
            return;
        }
        Button* pClearButton = new Button(GetWindow());
        pClearButton->SetClass(btnClass);
        pClearButton->SetNoFocus();
        pClearButton->SetVisible(false);
        AddItem(pClearButton);
        m_pClearButton = pClearButton;

        //响应按钮点击事件
        pClearButton->AttachClick([this](const EventArgs& /*args*/) {
            SetText(_T(""));
            return true;
            });
    }
}

void RichEdit::SetClearButtonEnabled(bool bEnabled)
{
    m_bClearButtonEnabled = bEnabled;
    if (m_pClearButton != nullptr) {
        if (!bEnabled) {
            m_pClearButton->SetFadeVisible(false);
        }
        else if (IsFocused() && !IsReadOnly()) {
            m_pClearButton->SetFadeVisible(true);
        }
    }
}

void RichEdit::SetShowPasswordBtnClass(const DString& btnClass)
{
    if (!btnClass.empty()) {
        ASSERT(m_pShowPasswordButton == nullptr);
        if (m_pShowPasswordButton != nullptr) {
            return;
        }
        Button* pButton = new Button(GetWindow());
        pButton->SetClass(btnClass);
        pButton->SetNoFocus();
        pButton->SetVisible(false);
        AddItem(pButton);
        m_pShowPasswordButton = pButton;

        //响应按钮点击事件
        pButton->AttachClick([this](const EventArgs& /*args*/) {
            SetShowPassword(false);
            return true;
            });
        pButton->AttachButtonDown([this](const EventArgs& /*args*/) {
            SetShowPassword(true);
            return true;
            });
        pButton->AttachButtonUp([this](const EventArgs& /*args*/) {
            SetShowPassword(false);
            return true;
            });
        pButton->AttachMouseLeave([this](const EventArgs& /*args*/) {
            SetShowPassword(false);
            return true;
            });
    }
    else {
        if (m_pShowPasswordButton != nullptr) {
            RemoveItem(m_pShowPasswordButton);
            m_pShowPasswordButton = nullptr;
        }
    }
}

void RichEdit::GetCharFormat(const DString& fontId, CHARFORMAT2W& cf) const
{
    ZeroMemory(&cf, sizeof(CHARFORMAT2W));
    cf.cbSize = sizeof(CHARFORMAT2W);
    m_richCtrl.GetDefaultCharFormat(cf);
    IFont* pFont = GlobalManager::Instance().Font().GetIFont(fontId, Dpi());
    if (pFont != nullptr) {
        wcscpy_s(cf.szFaceName, StringConvert::TToWString(pFont->FontName()).c_str());
        cf.dwMask |= CFM_FACE;

        cf.yHeight = ConvertToFontHeight(pFont->FontSize());
        cf.dwMask |= CFM_SIZE;

        LOGFONTW lf = { 0, };
        ::GetObjectW(::GetStockObject(DEFAULT_GUI_FONT), sizeof(LOGFONTW), &lf);

        cf.bCharSet = lf.lfCharSet;
        cf.dwMask |= CFM_CHARSET;

        cf.bPitchAndFamily = lf.lfPitchAndFamily;

        if (pFont->IsUnderline()) {
            cf.dwEffects |= CFE_UNDERLINE;
        }
        else {
            cf.dwEffects &= ~CFE_UNDERLINE;
        }
        cf.dwMask |= CFM_UNDERLINE;

        if (pFont->IsStrikeOut()) {
            cf.dwEffects |= CFE_STRIKEOUT;
        }
        else {
            cf.dwEffects &= ~CFE_STRIKEOUT;
        }
        cf.dwMask |= CFM_STRIKEOUT;

        if (pFont->IsItalic()) {
            cf.dwEffects |= CFE_ITALIC;
        }
        else {
            cf.dwEffects &= ~CFE_ITALIC;
        }
        cf.dwMask |= CFM_ITALIC;

        if (pFont->IsBold()) {
            cf.dwEffects |= CFE_BOLD;
        }
        else {
            cf.dwEffects &= ~CFE_BOLD;
        }
        cf.dwMask |= CFM_BOLD;
    }
}

void RichEdit::SetFontIdInternal(const DString& fontId)
{
    CHARFORMAT2W cf;
    GetCharFormat(fontId, cf);
    BOOL bRet = m_richCtrl.SetDefaultCharFormat(cf);
    ASSERT_UNUSED_VARIABLE(bRet);
}

void RichEdit::SetTextColorInternal(const UiColor& textColor)
{
    if (!textColor.IsEmpty()) {
        CHARFORMAT2W cf;
        ZeroMemory(&cf, sizeof(CHARFORMAT2W));
        cf.cbSize = sizeof(CHARFORMAT2W);
        m_richCtrl.GetDefaultCharFormat(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = textColor.ToCOLORREF((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode());
        cf.dwEffects &= ~CFE_AUTOCOLOR;
        BOOL bRet = m_richCtrl.SetDefaultCharFormat(cf);
        ASSERT_UNUSED_VARIABLE(bRet);
    }
}

void RichEdit::SetTextHAlignType(HorAlignType alignType)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetTextHAlignType(alignType);
    }
    PARAFORMAT pf;
    ZeroMemory(&pf, sizeof(PARAFORMAT));
    pf.cbSize = sizeof(PARAFORMAT);
    m_richCtrl.GetParaFormat(pf);
    pf.dwMask |= PFM_ALIGNMENT;
    if (alignType == HorAlignType::kAlignCenter) {
        pf.wAlignment = PFA_CENTER;
    }        
    else if (alignType == HorAlignType::kAlignRight) {
        pf.wAlignment = PFA_RIGHT;
    }
    else {
        pf.wAlignment = PFA_LEFT;
    }
    BOOL bRet = m_richCtrl.SetParaFormat(pf);
    ASSERT_UNUSED_VARIABLE(bRet);
}

void RichEdit::SetTextVAlignType(VerAlignType alignType)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetTextVAlignType(alignType);
    }
}

int32_t RichEdit::ConvertToFontHeight(int32_t fontSize) const
{
    bool bGetDC = false;
    HDC hDC = GetDrawDC();
    if (hDC == nullptr) {
        hDC = ::GetDC(nullptr);
        bGetDC = true;
    }
    LONG yPixPerInch = ::GetDeviceCaps(hDC, LOGPIXELSY);
    if (bGetDC && (hDC != nullptr)) {
        ::ReleaseDC(nullptr, hDC);
        hDC = nullptr;
    }
    if (yPixPerInch == 0) {
        yPixPerInch = 96;
    }
    constexpr const int32_t LY_PER_INCH = 1440;
    int32_t lfHeight = fontSize * LY_PER_INCH / yPixPerInch;
    return lfHeight;
}

bool RichEdit::FindRichText(const FindTextParam& findParam, TextCharRange& chrgText) const
{
    DWORD dwFlags = findParam.bMatchCase ? FR_MATCHCASE : 0;
    dwFlags |= findParam.bMatchWholeWord ? FR_WHOLEWORD : 0;
    dwFlags |= findParam.bFindDown ? FR_DOWN : 0;
    FINDTEXTEXW ft;
    ZeroMemory(&ft, sizeof(ft));
    ft.chrg.cpMin = findParam.chrg.cpMin;
    ft.chrg.cpMax = findParam.chrg.cpMax;
    DStringW findText = StringConvert::TToWString(findParam.findText);
    ft.lpstrText = findText.c_str();
    LONG nIndex = FindRichText(dwFlags, ft);
    if (nIndex != -1) {
        //查找到了内容，选择所查到的内容
        chrgText.cpMin = ft.chrgText.cpMin;
        chrgText.cpMax = ft.chrgText.cpMax;
        return true;
    }
    return false;
}

void RichEdit::SetHideSelection(bool fHideSelection)
{
    m_bHideSelection = fHideSelection;//记录状态
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetHideSelection(fHideSelection);
    }
}

bool RichEdit::IsHideSelection() const
{
    bool bRet = false;
    if (m_pRichHost != nullptr) {
        bRet = m_pRichHost->IsHideSelection();
    }
    return bRet;
}

void RichEdit::SetFocusedBottomBorderSize(int32_t nBottomBorderSize)
{
    ASSERT(nBottomBorderSize > 0);
    if (nBottomBorderSize < 0) {
        nBottomBorderSize = 0;
    }
    m_nFocusBottomBorderSize = ui::TruncateToUInt8(nBottomBorderSize);
}

int32_t RichEdit::GetFocusedBottomBorderSize() const
{
    return (int32_t)(uint32_t)m_nFocusBottomBorderSize;
}

void RichEdit::SetFocusedBottomBorderColor(const DString& bottomBorderColor)
{
    m_sFocusBottomBorderColor = bottomBorderColor;
}

DString RichEdit::GetFocusedBottomBorderColor() const
{
    return m_sFocusBottomBorderColor.c_str();
}

void RichEdit::SetEnableDragDrop(bool bEnable)
{
    BaseClass::SetEnableDragDrop(bEnable);
    ASSERT(m_pRichHost != nullptr);
    if (m_pRichHost == nullptr) {
        return;
    }
    if (bEnable) {
        m_pControlDropTarget = new RichEditDropTarget(this, m_pRichHost->GetTextServices());
    }
    else {
        if (m_pControlDropTarget != nullptr) {
            delete m_pControlDropTarget;
            m_pControlDropTarget = nullptr;
        }
    }
}

bool RichEdit::IsEnableDragDrop() const
{
    return m_pControlDropTarget != nullptr;
}

ControlDropTarget_Windows* RichEdit::GetControlDropTarget()
{
    if (IsReadOnly() || IsPasswordMode() || !IsEnabled()) {
        //只读模式、密码模式、不可用模式，关闭拖放功能
        return nullptr;
    }
    return m_pControlDropTarget;
}

ControlDropTarget_SDL* RichEdit::GetControlDropTarget_SDL()
{
    return nullptr;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef DUILIB_RICHEDIT_SUPPORT_RICHTEXT
void RichEdit::SetSaveSelection(bool fSaveSelection)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetSaveSelection(fSaveSelection);
    }
}

void RichEdit::AddColorText(const DString& str, const DString& color)
{
    if (!IsRichText() || str.empty() || color.empty()) {
        ASSERT(FALSE);
        return;
    }
    UiColor dwColor = GetUiColor(color);

    CHARFORMAT2W cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(CHARFORMAT2W);
    cf.dwMask = CFM_COLOR;
    cf.dwEffects = 0;
    cf.crTextColor = dwColor.ToCOLORREF((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode());

    ReplaceSel(str, FALSE);
    int len = GetTextLength();
    SetSel(len - (int)str.size(), len);
    SetSelectionCharFormat(cf);

    SetSelNone();
    GetDefaultCharFormat(cf);
    SetSelectionCharFormat(cf);
}

void RichEdit::AddLinkColorTextEx(const DString& str, const DString& color, const DString& linkInfo, const DString& strFontId)
{
    if (!IsRichText() || str.empty() || color.empty()) {
        ASSERT(FALSE);
        return;
    }

    //注意：EM_SETTEXTEX的文本缓冲区固定按UTF16解析，且其中可能包含非ASCII字符（链接文本），
    //因此RTF文本必须用宽字符构建后传递；不能构建Ansi字符串再强制转换为LPCTSTR，
    //否则非Unicode编译时会出现乱码（Unicode编译时更是把char缓冲区当作UTF16使用，属于未定义行为）
    DStringW link = StringConvert::TToWString(linkInfo);
    DStringW text = StringConvert::TToWString(str);

    CHARFORMAT2W cf;
    GetCharFormat(strFontId, cf);
    DStringW font_face = cf.szFaceName;
    UiColor dwTextColor = GetUiColor(color);
    static const wchar_t* font_format = L"{\\fonttbl{\\f0\\fnil\\fcharset%d %s;}}";
    static const wchar_t* color_format = L"{\\colortbl ;\\red%d\\green%d\\blue%d;}";
    static const wchar_t* link_format = L"{\\rtf1%s%s\\f0\\fs%d{\\field{\\*\\fldinst{HYPERLINK \"%s\"}}{\\fldrslt{\\cf1 %s}}}}";
    wchar_t sfont[255] = { 0 };
    _snwprintf_s(sfont, _countof(sfont), _TRUNCATE, font_format, cf.bCharSet, font_face.c_str());
    wchar_t scolor[255] = { 0 };
    _snwprintf_s(scolor, _countof(scolor), _TRUNCATE, color_format, dwTextColor.GetR(), dwTextColor.GetG(), dwTextColor.GetB());
    wchar_t slinke[1024] = { 0 };
    _snwprintf_s(slinke, _countof(slinke), _TRUNCATE, link_format, sfont, scolor, ((int)(cf.yHeight * 1.5)) / 2 * 2, link.c_str(), text.c_str());

    SETTEXTEX st = { 0 };
    st.codepage = 1200; //CP_UNICODE：文本缓冲区是UTF16编码的Unicode字符串
    st.flags = ST_SELECTION | ST_KEEPUNDO;
    m_richCtrl.TxSendMessage(EM_SETTEXTEX, (WPARAM)&st, (LPARAM)slinke);
    return;
}

bool RichEdit::IsRichText() const
{
    TEXTMODE newTextMode = m_richCtrl.GetTextMode();
    return (newTextMode & TM_RICHTEXT) ? true : false;
}

void RichEdit::SetRichText(bool bRichText)
{
    if (IsRichText() == bRichText) {
        return;
    }
    uint32_t textMode = m_richCtrl.GetTextMode();
    if (bRichText) {
        textMode &= ~TM_PLAINTEXT;
        textMode |= TM_RICHTEXT;
    }
    else {
        textMode &= ~TM_RICHTEXT;
        textMode |= TM_PLAINTEXT;
    }

    //切换文本模式的时候，RichEdit的文本内容必须为空
    DString text = GetText();
    if (!text.empty()) {
        SetTextNoEvent(_T(""));
        m_richCtrl.EmptyUndoBuffer();
    }
    m_richCtrl.SetTextMode((TEXTMODE)textMode);

    if (!text.empty()) {
        SetTextNoEvent(text);
        SetSel(0, 0);
    }
#ifdef _DEBUG
    TEXTMODE newTextMode2 = m_richCtrl.GetTextMode();
    ASSERT((uint32_t)textMode & (uint32_t)newTextMode2);
#endif

    if (IsRichText() && std::fabs(GetRowSpacingMul() - 1.0f) > 0.0001f) {
        //初始化行间距
        DoSetRowSpacingMul(GetRowSpacingMul());
    }
}

bool RichEdit::GetAllowBeep() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsAllowBeep();
    }
    return false;
}

void RichEdit::SetAllowBeep(bool bAllowBeep)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetAllowBeep(bAllowBeep);
    }
}

int32_t RichEdit::SetSel(CHARRANGE& cr)
{
    return m_richCtrl.SetSel(cr);
}
void RichEdit::GetSel(CHARRANGE& cr) const
{
    m_richCtrl.GetSel(cr);
}

bool RichEdit::GetZoom(int& nNum, int& nDen) const
{
    return m_richCtrl.GetZoom(nNum, nDen);
}

bool RichEdit::SetZoom(int nNum, int nDen)
{
    return m_richCtrl.SetZoom(nNum, nDen);
}

bool RichEdit::SetZoomOff()
{
    return m_richCtrl.SetZoomOff();
}

void RichEdit::SetZoomPercent(uint32_t nZoomPercent)
{
    bool bZoomIn = nZoomPercent > GetZoomPercent();
    //缩放百分比的最大值
    const uint32_t MAX_ZOOM_PERCENT = 800;
    if (nZoomPercent > MAX_ZOOM_PERCENT) {
        nZoomPercent = MAX_ZOOM_PERCENT;
    }
    if ((nZoomPercent == 0) || (nZoomPercent == 100)) {
        m_richCtrl.SetZoomOff();
    }
    else {
        for (int32_t nNum = 1; nNum < 64; ++nNum) {
            for (int32_t nDen = 1; nDen < 64; ++nDen) {
                if ((nNum * 100 / nDen) == (int32_t)nZoomPercent) {
                    m_richCtrl.SetZoom(nNum, nDen);
                    return;
                }
            }
        }
        //无法精准匹配的时候，估算一个值
        int32_t nDen = 63;
        int32_t nNum = (int32_t)(bZoomIn ? ui::CEILF(nZoomPercent * nDen / 100.0f) : (nZoomPercent * nDen / 100.0f));
        while (nNum > 63) {
            --nDen;            
            if (nDen < 1) {
                nDen = 1;
                nNum = (int32_t)(bZoomIn ? ui::CEILF(nZoomPercent * nDen / 100.0f) : (nZoomPercent * nDen / 100.0f));
                break;
            }
            else {
                nNum = (int32_t)(bZoomIn ? ui::CEILF(nZoomPercent * nDen / 100.0f) : (nZoomPercent * nDen / 100.0f));
            }
        }
        m_richCtrl.SetZoom(nNum, nDen);
    }
}

uint32_t RichEdit::GetZoomPercent() const
{
    uint32_t nZoomPercent = 100;
    int32_t nNum = 0;
    int32_t nDen = 0;
    GetZoom(nNum, nDen);
    if ((nNum > 0) && (nDen > 0)) {
        nZoomPercent = nNum * 100 / nDen;
    }
    return nZoomPercent;
}

WORD RichEdit::GetSelectionType() const
{
    return m_richCtrl.GetSelectionType();
}

int32_t RichEdit::FindRichText(DWORD dwFlags, FINDTEXTW& ft) const
{
    return (int32_t)m_richCtrl.FindTextW(dwFlags, ft);
}

int32_t RichEdit::FindRichText(DWORD dwFlags, FINDTEXTEXW& ft) const
{
    return (int32_t)m_richCtrl.FindTextW(dwFlags, ft);
}

bool RichEdit::GetAutoURLDetect() const
{
    return m_richCtrl.GetAutoURLDetect();
}

bool RichEdit::SetAutoURLDetect(bool bAutoDetect)
{
    if (bAutoDetect) {
        ASSERT(m_richCtrl.GetEventMask() & ENM_LINK);
    }
    return m_richCtrl.SetAutoURLDetect(bAutoDetect ? TRUE : FALSE);
}

DWORD RichEdit::GetEventMask() const
{
    return m_richCtrl.GetEventMask();
}

DWORD RichEdit::SetEventMask(DWORD dwEventMask)
{
    return m_richCtrl.SetEventMask(dwEventMask);
}

void RichEdit::ScrollCaret()
{
    m_richCtrl.ScrollCaret();
}

int32_t RichEdit::InsertText(int32_t nInsertAfterChar, const DString& text, bool bCanUndo)
{
#ifdef DUILIB_UNICODE
    return m_richCtrl.InsertText(nInsertAfterChar, text.c_str(), bCanUndo);
#else
    return m_richCtrl.InsertText(nInsertAfterChar, StringConvert::TToWString(text).c_str(), bCanUndo);
#endif
}

int32_t RichEdit::AppendText(const DString& text, bool bCanUndo, bool bScrollBottom)
{
    int32_t nRet = -1;
#ifdef DUILIB_UNICODE
    nRet = m_richCtrl.AppendText(text.c_str(), bCanUndo);
#else
    nRet = m_richCtrl.AppendText(StringConvert::TToWString(text).c_str(), bCanUndo);
#endif
    if (bScrollBottom) {
        int64_t nScrollRangeY = GetScrollRange().cy;
        if (nScrollRangeY > 0) {
            SetScrollPosY(nScrollRangeY);
        }
    }
    return nRet;
}

DWORD RichEdit::GetDefaultCharFormat(CHARFORMAT2W& cf) const
{
    return m_richCtrl.GetDefaultCharFormat(cf);
}

bool RichEdit::SetDefaultCharFormat(CHARFORMAT2W& cf)
{
    if (m_richCtrl.SetDefaultCharFormat(cf)) {
        if (cf.dwMask & CFM_COLOR) {
            //同步文本颜色
            UiColor textColor;
            textColor.SetFromCOLORREF(cf.crTextColor);
            m_sTextColor = ui::StringUtil::Printf(_T("#%02X%02X%02X%02X"), textColor.GetA(), textColor.GetR(), textColor.GetG(), textColor.GetB());
        }
        return true;
    }
    return false;
}

DWORD RichEdit::GetSelectionCharFormat(CHARFORMAT2W& cf) const
{
    return m_richCtrl.GetSelectionCharFormat(cf);
}

bool RichEdit::SetSelectionCharFormat(CHARFORMAT2W& cf)
{
    return m_richCtrl.SetSelectionCharFormat(cf);
}

bool RichEdit::SetWordCharFormat(CHARFORMAT2W& cf)
{
    return m_richCtrl.SetWordCharFormat(cf);
}

DWORD RichEdit::GetParaFormat(PARAFORMAT2& pf) const
{
    return m_richCtrl.GetParaFormat(pf);
}

bool RichEdit::SetParaFormat(PARAFORMAT2& pf)
{
    if (m_richCtrl.SetParaFormat(pf)) {
        return true;
    }
    return false;
}

long RichEdit::StreamIn(UINT nFormat, EDITSTREAM& es)
{
    return m_richCtrl.StreamIn(nFormat, es);
}

long RichEdit::StreamOut(UINT nFormat, EDITSTREAM& es)
{
    return m_richCtrl.StreamOut(nFormat, es);
}

BOOL RichEdit::CanPaste(UINT nFormat/* = 0*/)
{
    if (nFormat == 0) {
        if (IsPasteLimited()) {
            return false;
        }
    }
    return m_richCtrl.CanPaste(nFormat);
}

void RichEdit::PasteSpecial(UINT uClipFormat, DWORD dwAspect/* = 0*/, HMETAFILE hMF/* = 0*/)
{
    if (IsPasteLimited()) {
        return;
    }
    return m_richCtrl.PasteSpecial(uClipFormat, dwAspect, hMF);
}

#endif //DUILIB_RICHEDIT_SUPPORT_RICHTEXT

} // namespace ui

#endif //DUILIB_BUILD_FOR_WIN
