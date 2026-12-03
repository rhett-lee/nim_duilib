#include "ColorPicker.h"
#include "duilib/Box/TabBox.h"
#include "duilib/Control/ColorPickerRegular.h"
#include "duilib/Control/ColorPickerStandard.h"
#include "duilib/Control/ColorPickerStandardGray.h"
#include "duilib/Control/ColorPickerCustom.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Core/WindowCreateParam.h"
#include "duilib/Utils/ScreenCapture.h"
#include "duilib/Utils/Clipboard.h"
#include "duilib/Utils/ToastWnd.h"
#include "duilib/Control/RichEdit.h"

namespace ui
{
/** 颜色预览的控件
*/
class ColorPreviewLabel: public Label
{
    typedef Label BaseClass;
public:
    explicit ColorPreviewLabel(Window* pWindow): Label(pWindow)
    {
    }
    virtual ~ColorPreviewLabel() override = default;

    /** 绘制背景色，增加黑灰格子背景，用于透明颜色的预览
    */
    virtual void PaintBkColor(IRender* pRender) override
    {
        if (pRender == nullptr) {
            return;
        }
        //绘制透明棋盘的格子
        UiRect rc = GetRect();
        const int32_t nGridSize = Dpi().GetScaleInt(8);
        int32_t nRows = rc.Width() / nGridSize + 1;
        int32_t nCols = rc.Height() / nGridSize + 1;
        for (int32_t i = 0; i < nRows; ++i) {
            for (int32_t j = 0; j < nCols; ++j) {
                UiRect rect;
                rect.left = rc.left + i * nGridSize;
                rect.top = rc.top + j * nGridSize;
                rect.right = rect.left + nGridSize;
                rect.bottom = rect.top + nGridSize;
                if (j % 2) {
                    pRender->FillRect(UiRectF::MakeFromRect(rect), (i % 2) == 1 ? UiColor(UiColors::DarkGray) : UiColor(UiColors::White));
                }
                else {
                    pRender->FillRect(UiRectF::MakeFromRect(rect), (i % 2) == 0 ? UiColor(UiColors::DarkGray) : UiColor(UiColors::White));
                }
            }
        }

        //绘制实际显示的颜色
        BaseClass::PaintBkColor(pRender);
    }
};

ColorPicker::ColorPicker():
    m_pNewColor(nullptr),
    m_pOldColor(nullptr),
    m_pRegularPicker(nullptr),
    m_pStandardPicker(nullptr),
    m_pStandardGrayPicker(nullptr),
    m_pCustomPicker(nullptr),
    m_bInitColorValid(false),
    m_bAdjustWindowPos(false)
{
}

ColorPicker::~ColorPicker()
{
}

DString ColorPicker::GetSkinFolder()
{
    return _T("public");
}

DString ColorPicker::GetSkinFile()
{
    return _T("color/color_picker.xml");
}

LRESULT ColorPicker::OnWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled)
{
    UiColor selectedColor;
    if (wParam == kWindowCloseOK) {
        //只有点击"确认"按钮的时候，才保存所选择的颜色
        if (m_pNewColor != nullptr) {
            DString bkColor = m_pNewColor->GetBkColor();
            if (!bkColor.empty()) {
                selectedColor = m_pNewColor->GetUiColor(bkColor);
            }
        }
    }    
    m_selectedColor = selectedColor;
    return BaseClass::OnWindowCloseMsg(wParam, nativeMsg, bHandled);
}

LRESULT ColorPicker::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    //对话框的通用键盘操作：Esc 取消、Enter 确认
    if (vkCode == kVK_ESCAPE) {
        CloseWnd(kWindowCloseCancel);
        bHandled = true;
        return 0;
    }
    if (vkCode == kVK_RETURN) {
        CloseWnd(kWindowCloseOK);
        bHandled = true;
        return 0;
    }
    return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

void ColorPicker::AttachSelectColor(const EventCallback& callback)
{
    m_colorCallback = callback;
}

void ColorPicker::AttachWindowClose(const EventCallback& callback)
{
    BaseClass::AttachWindowCloseMsg(callback);
}

Control* ColorPicker::CreateControl(const DString& strClass)
{
    if (strClass == _T("ColorPreviewLabel")) {
        return new ColorPreviewLabel(this);
    }
    return nullptr;
}

void ColorPicker::OnInitWindow()
{
    m_pNewColor = dynamic_cast<Label*>(FindControl(_T("color_picker_new_color")));
    m_pOldColor = dynamic_cast<Label*>(FindControl(_T("color_picker_old_color")));

    ASSERT(m_pNewColor != nullptr);
    ASSERT(m_pOldColor != nullptr);

    m_pRegularPicker = dynamic_cast<ColorPickerRegular*>(FindControl(_T("color_picker_regular")));
    m_pStandardPicker = dynamic_cast<ColorPickerStandard*>(FindControl(_T("color_picker_standard")));
    m_pStandardGrayPicker = dynamic_cast<ColorPickerStandardGray*>(FindControl(_T("color_picker_standard_gray")));
    m_pCustomPicker = dynamic_cast<ColorPickerCustom*>(FindControl(_T("color_picker_custom")));

    // 使用 ControlPtrT 包装 this 指针，避免窗口析构后回调悬空
    ControlPtrT<ColorPicker> pThis(this);
    if (m_pRegularPicker != nullptr) {
        m_pRegularPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
            }
            return true;
            });
    }
    if (m_pStandardPicker != nullptr) {
        m_pStandardPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
                if (pThis->m_pStandardGrayPicker != nullptr) {
                    pThis->m_pStandardGrayPicker->SelectColor(UiColor());
                }
            }
            return true;
            });
    }
    if (m_pStandardGrayPicker != nullptr) {
        m_pStandardGrayPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
                if (pThis->m_pStandardPicker != nullptr) {
                    pThis->m_pStandardPicker->SelectColor(UiColor());
                }
            }
            return true;
            });
    }
    if (m_pCustomPicker != nullptr) {
        m_pCustomPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
            }
            return true;
            });
    }

    TabBox* pTabBox = dynamic_cast<TabBox*>(FindControl(_T("color_picker_tab")));
    if (pTabBox != nullptr) {
        pTabBox->AttachTabSelect([pThis](const ui::EventArgs& args) {
            if (pThis == nullptr) {
                return true;
            }
            UiColor selectedColor;
            if (pThis->m_pNewColor != nullptr) {
                DString bkColor = pThis->m_pNewColor->GetBkColor();
                if (!bkColor.empty()) {
                    selectedColor = pThis->m_pNewColor->GetUiColor(bkColor);
                }                
            }
            if (args.wParam == 0) {
                //常用颜色
                if (pThis->m_pRegularPicker != nullptr) {
                    pThis->m_pRegularPicker->SelectColor(selectedColor);
                }                
            }
            else if (args.wParam == 1) {
                //标准颜色
                if (pThis->m_pStandardPicker != nullptr) {
                    pThis->m_pStandardPicker->SelectColor(selectedColor);
                }
                if (pThis->m_pStandardGrayPicker != nullptr) {
                    pThis->m_pStandardGrayPicker->SelectColor(selectedColor);
                }
            }
            else if (args.wParam == 2) {
                //自定义颜色
                if (pThis->m_pCustomPicker != nullptr) {
                    pThis->m_pCustomPicker->SelectColor(selectedColor);
                }
            }
            return true;
            });
    }

    //确定按钮
    Button* pButton = dynamic_cast<Button*>(FindControl(_T("color_picker_ok")));
    if (pButton != nullptr) {
        pButton->AttachClick([pThis](const ui::EventArgs& /*args*/) {
            if (pThis != nullptr) {
                pThis->CloseWnd(kWindowCloseOK);
            }
            return true;
            });
    }
    //取消按钮
    pButton = dynamic_cast<Button*>(FindControl(_T("color_picker_cancel")));
    if (pButton != nullptr) {
        pButton->AttachClick([pThis](const ui::EventArgs& /*args*/) {
            if (pThis != nullptr) {
                pThis->CloseWnd(kWindowCloseCancel);
            }
            return true;
            });
    }

    //选择：屏幕取色
    pButton = dynamic_cast<Button*>(FindControl(_T("color_picker_choose")));
    if (pButton != nullptr) {
        pButton->AttachClick([pThis](const ui::EventArgs& /*args*/) {
            if (pThis != nullptr) {
                pThis->OnPickColorFromScreen();
            }
            return true;
            });
    }

    //复制颜色值按钮：新颜色预览区（color_picker_copy2），复制"新颜色"预览文本
    ui::Button* pCopyBtn = dynamic_cast<Button*>(FindControl(_T("color_picker_copy2")));
    if (pCopyBtn != nullptr) {
        ControlPtrT<Label> pNewColorLabel = m_pNewColor;
        pCopyBtn->AttachClick([pThis, pNewColorLabel](const ui::EventArgs&) {
            if ((pThis != nullptr) && (pNewColorLabel != nullptr)) {
                pThis->CopyColorToClipboard(pNewColorLabel->GetText());
            }
            return true;
            });
    }

    //复制颜色值按钮：ARGB 输入框行（color_picker_copy），复制当前编辑框中的颜色文本。
    //此前该按钮未绑定任何逻辑（死按钮），这里补齐复制功能并给出反馈。
    pCopyBtn = dynamic_cast<Button*>(FindControl(_T("color_picker_copy")));
    if (pCopyBtn != nullptr) {
        ControlPtrT<RichEdit> pNewColorEdit(dynamic_cast<RichEdit*>(FindControl(_T("color_picker_new_color_edit"))));
        pCopyBtn->AttachClick([pThis, pNewColorEdit](const ui::EventArgs&) {
            if (pThis != nullptr) {
                DString colorValue;
                if (pNewColorEdit != nullptr) {
                    colorValue = pNewColorEdit->GetText();
                }
                pThis->CopyColorToClipboard(colorValue);
            }
            return true;
            });
    }

    //应用窗口创建前通过 SetSelectedColor 设置的颜色(此时控件才创建完成，之前设置的值只是暂存)
    if (m_bInitColorValid) {
        ApplyColor(m_initColor);
    }

    //仅在显式开启"不遮挡父窗口"开关时，才调整窗口位置并贴在父窗口旁边显示；
    //否则沿用原有逻辑（按创建参数决定是否居中），不对窗口定位做任何改动。
    //注意：窗口创建流程中，框架还会在 OnInitWindow 返回后按居中参数再设置一次位置，
    //      所以这里立即调整一次(调用方未启用居中时就是最终位置)，再投递一次作为兜底。
    if (m_bAdjustWindowPos) {
        AdjustWindowPos();
        GlobalManager::Instance().Thread().PostTask(kThreadUI, [pThis]() {
            if (pThis != nullptr) {
                pThis->AdjustWindowPos();
            }
        });
    }
}

void ColorPicker::SetAdjustWindowPos(bool bAdjust)
{
    m_bAdjustWindowPos = bAdjust;
}

void ColorPicker::CopyColorToClipboard(const DString& colorValue)
{
    if (colorValue.empty()) {
        return;
    }
    Clipboard::SetClipboardText(colorValue);

    //复制成功反馈：非模态 Toast，不抢父窗口焦点，约 1.5 秒后自动消失；
    //文本由"已复制"多语言文案与颜色值拼接而成，切换语言后下次点击即生效。
    //位置用 kPosTop：ColorPicker 是自绘标题栏窗口，
    //标题栏属于客户区内部（<Window caption="0,0,0,35"> 且标题栏 HBox 高 36px），
    //默认的 kPosTop（客户区.top + 24）会落进标题栏区域，压住“选择颜色”文字与关闭等按钮；
    //kPosCenter 居中显示，既不压标题栏、也不压底部确定/取消按钮，反馈最醒目。
    DString tip = ui::StringUtil::Printf(_T("%s  %s"),
        ui::GlobalManager::Instance().Lang().GetStringByID(_T("STRID_PUBLIC_COLORPICKER_COPIED")).c_str(),
        colorValue.c_str());
    ui::ToastWnd::Show(this, tip, ui::ToastWnd::kTypeSuccess, 1500, ui::ToastWnd::kPosTop);
}

void ColorPicker::AdjustWindowPos()
{
    //目标：不遮挡父窗口，让用户能同时看到父窗口与调色板。
    //窗口区(含阴影)与可见区域(不含阴影)之间有一圈透明边距，做坐标换算时要把这部分扣除，
    //否则"贴边显示"会看起来离得很远，贴上工作区边缘时也会被误判为超出。
    WindowBase* pOwner = GetParentWindow();
    if ((pOwner == nullptr) || !pOwner->IsWindow() || !IsWindow()) {
        return;
    }

    UiRect rcSelf;                          //本窗口的窗口区(含阴影)，逻辑像素
    GetWindowRect(rcSelf);
    const UiRect rcSelfVisible = GetWindowPos(false);
    if (rcSelf.IsEmpty() || rcSelfVisible.IsEmpty()) {
        return;
    }

    UiRect rcOwner;                         //父窗口的窗口区(含阴影)，逻辑像素
    pOwner->GetWindowRect(rcOwner);
    const UiRect rcOwnerVisible = pOwner->GetWindowPos(false);

    UiRect rcWork;                          //父窗口所在显示器的工作区
    if (!pOwner->GetMonitorWorkRect(rcWork)) {
        return;
    }

    const int32_t nShadowLeft   = rcSelfVisible.left - rcSelf.left;
    const int32_t nShadowTop    = rcSelfVisible.top - rcSelf.top;
    const int32_t nWidth        = rcSelf.Width();
    const int32_t nHeight       = rcSelf.Height();
    const int32_t nVisibleWidth = rcSelfVisible.Width();
    const int32_t nVisibleHeight = rcSelfVisible.Height();
    const int32_t nGap          = Dpi().GetScaleWindowSize(8);   //逻辑像素 -> 窗口坐标

    //优先放在父窗口右侧；右侧放不下则放左侧；两侧都不够宽时，
    //若父窗口+本窗口的总宽度不超过工作区，就把父窗口向左挪一点，给本窗口腾出完整的右侧空间，
    //从而做到完全不遮挡父窗口(仅在父窗口居中、两侧都偏窄时才会触发，属于最小幅度位移)。
    int32_t nX = rcOwnerVisible.right + nGap;
    if (nX + nVisibleWidth > rcWork.right) {
        const int32_t nLeftX = rcOwnerVisible.left - nGap - nVisibleWidth;
        if (nLeftX >= rcWork.left) {
            //左侧放得下
            nX = nLeftX;
        }
        else {
            //两侧都放不下，尝试把父窗口向左挪，让本窗口能完整放在右侧
            const int32_t nOverflow = (rcOwnerVisible.right + nGap + nVisibleWidth) - rcWork.right;
            const int32_t nNewOwnerLeft = rcOwnerVisible.left - nOverflow;
            if (nNewOwnerLeft >= rcWork.left) {
                const int32_t nOwnerShadowLeft = rcOwnerVisible.left - rcOwner.left;
                pOwner->MoveWindow(nNewOwnerLeft - nOwnerShadowLeft,
                                  rcOwner.top,
                                  rcOwner.Width(), rcOwner.Height(), true);
                nX = nNewOwnerLeft + rcOwnerVisible.Width() + nGap;
            }
            else {
                //连父窗口左移都不够(屏幕太小)：贴到空间较大的一侧，尽量少遮挡父窗口
                if ((rcWork.right - rcOwnerVisible.right) >= (rcOwnerVisible.left - rcWork.left)) {
                    nX = rcWork.right - nVisibleWidth;
                }
                else {
                    nX = rcWork.left;
                }
            }
        }
    }

    int32_t nY = rcOwnerVisible.top;            //与父窗口顶部对齐
    if (nY + nVisibleHeight > rcWork.bottom) {
        nY = rcWork.bottom - nVisibleHeight;
    }
    if (nY < rcWork.top) {
        nY = rcWork.top;
    }

    MoveWindow(nX - nShadowLeft, nY - nShadowTop, nWidth, nHeight, true);
}

void ColorPicker::SetColorLabel(Label* pLabel, const UiColor& color)
{
    if (pLabel == nullptr) {
        return;
    }
    pLabel->SetBkColor(color);
    pLabel->SetText(pLabel->GetBkColor());

    // 使用 YIQ 公式选择黑/白文本，得到更好的可读性对比度
    UiColor textColor = GetContrastTextColor(color);
    pLabel->SetStateTextColor(kControlStateNormal, pLabel->GetColorString(textColor));
}

void ColorPicker::ApplyColor(const UiColor& color)
{
    //新颜色与原来的颜色都设置为该颜色(此时两者是相同的)
    SetColorLabel(m_pNewColor.get(), color);
    SetColorLabel(m_pOldColor.get(), color);

    if (m_pCustomPicker != nullptr) {
        m_pCustomPicker->SelectColor(color);
    }
    if (m_pRegularPicker != nullptr) {
        m_pRegularPicker->SelectColor(color);
    }
    if (m_pStandardPicker != nullptr) {
        m_pStandardPicker->SelectColor(color);
    }
    if (m_pStandardGrayPicker != nullptr) {
        m_pStandardGrayPicker->SelectColor(color);
    }
}

void ColorPicker::OnSelectColor(const UiColor& newColor)
{
    UiColor oldColor;
    if (m_pNewColor != nullptr) {
        DString colorString = m_pNewColor->GetBkColor();
        if (!colorString.empty()) {
            oldColor = m_pNewColor->GetUiColor(colorString);
        }
    }
    if (oldColor == newColor) {
        //颜色没有变化(例如初始化时把暂存的颜色同步到各个选色控件过程产生的事件)，不需要重复处理
        return;
    }

    SetColorLabel(m_pNewColor.get(), newColor);
    if (m_colorCallback != nullptr) {
        EventArgs args;
        args.wParam = newColor.GetARGB();
        args.lParam = oldColor.GetARGB();
        m_colorCallback(args);
    }
}

void ColorPicker::SetSelectedColor(const UiColor& color)
{
    //先暂存：该接口允许在窗口创建之前调用，此时控件还不存在
    m_initColor = color;
    m_bInitColorValid = true;

    if ((m_pNewColor == nullptr) && (m_pOldColor == nullptr)) {
        //窗口还未创建完成，等OnInitWindow中再应用
        return;
    }
    ApplyColor(color);
}

UiColor ColorPicker::GetSelectedColor() const
{
    return m_selectedColor;
}

UiColor ColorPicker::GetContrastTextColor(const UiColor& bkColor)
{
    // YIQ 公式：人眼对绿色最敏感，红色次之，蓝色最不敏感
    // Y = 0.299R + 0.587G + 0.114B，范围 0-255
    // Y >= 128 时背景偏亮，选择黑色文本；否则选择白色文本
    const double y = 0.299 * bkColor.GetR() + 0.587 * bkColor.GetG() + 0.114 * bkColor.GetB();
    if (y >= 128.0) {
        return UiColor(0, 0, 0);     // 黑色
    }
    else {
        return UiColor(255, 255, 255); // 白色
    }
}

/** 屏幕取色预览控件
*/
class ScreenColorPreview : public Label
{
    typedef Label BaseClass;
public:
    explicit ScreenColorPreview(Window* pWindow):
        Label(pWindow)
    {
    }
    /** 绘制背景图片的入口函数
    * @param[in] pRender 指定绘制区域
    */
    virtual void PaintBkImage(IRender* pRender) override
    {
        BaseClass::PaintBkImage(pRender);
        if (pRender == nullptr) {
            return;
        }
        if (m_spBitmap == nullptr) {
            return;
        }
        if (m_spBitmap->GetWidth() < 1) {
            return;
        }
        UiRect rc = GetRect();
        UiRect rcPaint = GetPaintRect();
        IBitmap* pBitmap = m_spBitmap.get();
        if (pBitmap == nullptr) {
            return;
        }
        UiRect rcDest = rc;
        rcDest.bottom = rcDest.top + rcDest.Width() * pBitmap->GetHeight() / pBitmap->GetWidth(); //保持与原图的宽高比

        UiRect rcSource;
        rcSource.left = 0;
        rcSource.top = 0;
        rcSource.right = rcSource.left + pBitmap->GetWidth();
        rcSource.bottom = rcSource.top + pBitmap->GetHeight();

        uint8_t uFade = 255;
        IMatrix* pMatrix = nullptr;
        if (pBitmap != nullptr) {        
            ImageDrawParam drawParam;
            drawParam.uFade = uFade;
            drawParam.pMatrix = pMatrix;
            drawParam.rcPaint = rcPaint;
            pRender->DrawImage(pBitmap, rcDest, rcSource, drawParam);
            if (GetTopBorderSize() > 0) {
                pRender->DrawRect(UiRectF::MakeFromRect(rcDest), GetUiColor(GetBorderColor(kControlStateNormal)), GetTopBorderSize());
            }
        }

        //画预览中心点的圆圈
        UiPoint centerPt = rcDest.Center();
        float fRadius = Dpi().GetScaleFloat(6);
        UiColor penColor = UiColor(UiColors::Brown);
        float fWidth = Dpi().GetScaleFloat(2);
        pRender->DrawCircle(UiPointF::MakeFromPoint(centerPt), fRadius, penColor, fWidth);
    }

    /** 获取预览位图抓取的大小（宽度和高度）
    */
    void GetPreviewBitmapSize(int32_t& nPreviewWidth, int32_t& nPreviewHeight) const
    {
        nPreviewWidth = GetWidth() / 16;
        if ((nPreviewWidth % 2) != 0) {
            nPreviewWidth += 1;
        }
        nPreviewHeight = nPreviewWidth / 2;//宽高比为2：1
        if ((nPreviewHeight % 2) != 0) {
            nPreviewHeight += 1;
        }
    }

    /** 设置预览位图
    */
    void SetPreviewBitmap(const std::shared_ptr<IBitmap>& spBitmap)
    {
        m_spBitmap = spBitmap;
        Invalidate();
    }

private:
    /** 屏幕取色预览位图
    */
    std::shared_ptr<IBitmap> m_spBitmap;
};

/** 屏幕取色控件
*/
class ScreenColorPicker : public Control
{
    typedef Control BaseClass;
public:
    explicit ScreenColorPicker(Window* pWindow):
        Control(pWindow),
        m_cursorId(0),
        m_pColorPreview(nullptr)
    {
    }

    virtual ~ScreenColorPicker() override
    {
        m_pColorPreview = nullptr;
        m_selColor = UiColor();
    }

    /** 设置控件指定属性
     */
    virtual void SetAttribute(const DString& strName, const DString& strValue2) override
    {
        DString strValue = GetExpandVarStrings(strValue2);
        if (strName == _T("cursor_file")) {
            m_cursorFile = strValue;
        }
        else {
            BaseClass::SetAttribute(strName, strValue);
        }
    }

    /** 设置屏幕位图
    */
    void SetBitmap(const std::shared_ptr<IBitmap>& spBitmap)
    {
        m_spBitmap = spBitmap;
    }

    /** 设置预览控件的接口
    */
    void SetColorPreview(ScreenColorPreview* pColorPreview)
    {
        m_pColorPreview = pColorPreview;
    }

    /** 获取选择的颜色值
    */
    UiColor GetSelColor() const 
    {
        return m_selColor;
    }

private:
    /** 绘制背景图片的入口函数
    * @param[in] pRender 指定绘制区域
    */
    virtual void PaintBkImage(IRender* pRender) override
    {
        BaseClass::PaintBkImage(pRender);
        if (pRender == nullptr) {
            return;
        }
        if (m_spBitmap == nullptr) {
            return;
        }
        UiRect rc = GetRect();
        UiRect rcPaint = GetPaintRect();
        IBitmap* pBitmap = m_spBitmap.get();
        UiRect rcDest = rc;
        UiRect rcSource;
        rcSource.left = 0;
        rcSource.top = 0;
        rcSource.right = rcSource.left + rc.Width();
        rcSource.bottom = rcSource.top + rc.Height();
        uint8_t uFade = 255;
        IMatrix* pMatrix = nullptr;

        if (pBitmap != nullptr) {
            ImageDrawParam drawParam;
            drawParam.uFade = uFade;
            drawParam.pMatrix = pMatrix;
            drawParam.rcPaint = rcPaint;
            pRender->DrawImage(pBitmap, rcDest, rcSource, drawParam);
        }
    }

    /** 设置光标形状
    */
    virtual bool OnSetCursor(const EventArgs& /*msg*/) override
    {
        if (m_cursorId != 0) {
            GlobalManager::Instance().Cursor().SetCursorByID(m_cursorId);
        }
        else if (!m_cursorFile.empty()) {
            if (GlobalManager::Instance().Cursor().SetImageCursor(GetWindow(), FilePath(m_cursorFile.c_str()))) {
                m_cursorId = GlobalManager::Instance().Cursor().GetCursorID();
            }
        }
        
        return true;
    }

    /** 鼠标左键按下，选择颜色
    */
    virtual bool ButtonDown(const EventArgs& msg) override
    {
        bool bRet = BaseClass::ButtonDown(msg);
        if (msg.IsSenderExpired()) {
            return false;
        }

        //更新选择颜色
        m_selColor = GetMousePosColor(msg.ptMouse);

        Window* pWindow = GetWindow();
        if (pWindow != nullptr) {
            pWindow->CloseWnd();
        }
        return bRet;
    }

    /** 鼠标移动, 更新光标所在位置的颜色到预览控件
    */
    virtual bool MouseMove(const EventArgs& msg) override
    {
        if (m_pColorPreview == nullptr) {
            return true;
        }
        const int32_t offset = Dpi().GetScaleInt(36);
        const UiRect rcPickker = GetRect();
        const UiRect rcPreview = m_pColorPreview->GetRect();
        UiRect rcPreviewNew;
        if ((msg.ptMouse.x + offset + rcPreview.Width()) > rcPickker.right) {
            //在左边显示
            rcPreviewNew.left = msg.ptMouse.x - offset - rcPreview.Width();
        }
        else {
            //在右边显示
            rcPreviewNew.left = msg.ptMouse.x + offset;                
        }
        rcPreviewNew.right = rcPreviewNew.left + rcPreview.Width();

        if ((msg.ptMouse.y + offset + rcPreview.Height()) > rcPickker.bottom) {
            //在上边显示
            rcPreviewNew.top = msg.ptMouse.y - offset - rcPreview.Height();
        }
        else {
            //在下边显示
            rcPreviewNew.top = msg.ptMouse.y + offset;
        }
        rcPreviewNew.bottom = rcPreviewNew.top + rcPreview.Height();
        m_pColorPreview->SetPos(rcPreviewNew);

        //更新预览位图
        std::shared_ptr<IBitmap> spBitmap = GetMousePosBitmap(msg.ptMouse);
        m_pColorPreview->SetPreviewBitmap(spBitmap);

        //更新预览颜色
        UiColor selColor = GetMousePosColor(msg.ptMouse);
        if (!selColor.IsEmpty()) {
            //设置背景颜色
            m_pColorPreview->SetBkColor(selColor);

            //设置文本
            DString text = m_pColorPreview->GetColorString(selColor);
            m_pColorPreview->SetText(text);
            m_pColorPreview->SetAttribute(_T("text_align"), _T("hcenter,vcenter"));
            m_pColorPreview->SetTextPadding(UiPadding(0, m_pColorPreview->GetHeight() / 2, 0, 0), false);
            //设置文本颜色
            UiColor textColor = UiColor(255 - selColor.GetR(), 255 - selColor.GetG(), 255 - selColor.GetB());
            m_pColorPreview->SetStateTextColor(kControlStateNormal, m_pColorPreview->GetColorString(textColor));
        }
        return true;
    }

    /** 获取鼠标所在位置的颜色值
    */
    UiColor GetMousePosColor(const UiPoint& pt) const
    {
        UiColor selColor;
        const UiRect rcPickker = GetRect();
        if (m_spBitmap != nullptr) {
            const uint32_t* pPixelBits = (const uint32_t*)m_spBitmap->GetPixelBits();
            if (pPixelBits != nullptr) {
                const int32_t nWidth = (int32_t)m_spBitmap->GetWidth();
                const int32_t nHeight = (int32_t)m_spBitmap->GetHeight();
                int32_t nColumn = pt.x - rcPickker.left;
                int32_t nRow = pt.y - rcPickker.top;
                if (nColumn >= nWidth) {
                    nColumn = nWidth - 1;
                }
                if (nColumn < 0) {
                    nColumn = 0;
                }
                if (nRow >= nHeight) {
                    nRow = nHeight - 1;
                }
                if (nRow < 0) {
                    nRow = 0;
                }
                int32_t colorXY = nRow * nWidth + nColumn;
                ASSERT(colorXY < nWidth * nHeight);
                uint32_t colorValue = pPixelBits[colorXY];
                selColor = UiColor(colorValue);
#ifdef DUILIB_BUILD_FOR_WIN
                //SDL_PIXELFORMAT_BGRA32
                selColor = UiColor(selColor.GetR(), selColor.GetG(), selColor.GetB());
#else
                //SDL_PIXELFORMAT_RGBA32
                selColor = UiColor(selColor.GetB(), selColor.GetG(), selColor.GetR());
#endif
            }
        }
        return selColor;
    }

    /** 获取鼠标所在位置周围的位图
    */
    std::shared_ptr<IBitmap> GetMousePosBitmap(const UiPoint& pt) const
    {
        std::shared_ptr<IBitmap> spBitmap;
        if (m_pColorPreview == nullptr) {
            return spBitmap;
        }
        int32_t nPreviewWidth = 0;
        int32_t nPreviewHeight = 0;
        m_pColorPreview->GetPreviewBitmapSize(nPreviewWidth, nPreviewHeight);
        if ((nPreviewWidth <= 0) || (nPreviewHeight <= 0)) {
            return spBitmap;
        }

        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory != nullptr) {
            spBitmap.reset(pRenderFactory->CreateBitmap());
        }
        if (spBitmap == nullptr) {
            return spBitmap;
        }
        if (!spBitmap->Init(nPreviewWidth, nPreviewHeight, nullptr)) {
            return nullptr;
        }
        uint32_t* pDestPixelBits = (uint32_t*)spBitmap->LockPixelBits();
        if (pDestPixelBits == nullptr) {
            return nullptr;
        }

        int32_t destColorIndex = 0;
        const UiRect rcPickker = GetRect();
        if (m_spBitmap != nullptr) {
            const uint32_t* pPixelBits = (const uint32_t*)m_spBitmap->GetPixelBits();
            if (pPixelBits != nullptr) {
                const int32_t nWidth = (int32_t)m_spBitmap->GetWidth();
                const int32_t nHeight = (int32_t)m_spBitmap->GetHeight();
                for (int32_t y = pt.y - nPreviewHeight / 2; y < (pt.y + nPreviewHeight / 2); ++y) {
                    for (int32_t x = pt.x - nPreviewWidth / 2; x < (pt.x + nPreviewWidth / 2); ++x ) {                    
                        int32_t nColumn = x - rcPickker.left;
                        int32_t nRow = y - rcPickker.top;
                        if (nColumn >= nWidth) {
                            nColumn = nWidth - 1;
                        }
                        if (nColumn < 0) {
                            nColumn = 0;
                        }
                        if (nRow >= nHeight) {
                            nRow = nHeight - 1;
                        }
                        if (nRow < 0) {
                            nRow = 0;
                        }
                        int32_t colorXY = nRow * nWidth + nColumn;
                        ASSERT(colorXY < nWidth * nHeight);
                        ASSERT(destColorIndex < (int32_t)spBitmap->GetWidth() * (int32_t)spBitmap->GetHeight());
                        pDestPixelBits[destColorIndex++] = pPixelBits[colorXY];
                    }
                }
            }
            ASSERT(destColorIndex == (int32_t)(spBitmap->GetWidth() * spBitmap->GetHeight()));
        }
        spBitmap->UnLockPixelBits();
        return spBitmap;
    }

private:
    /** 光标ID
    */
    CursorID m_cursorId;

    /** 光标的文件名
    */
    UiString m_cursorFile;

    /** 屏幕位图
    */
    std::shared_ptr<IBitmap> m_spBitmap;

    /** 预览控件的接口
    */
    ScreenColorPreview* m_pColorPreview;

    /** 选择的颜色
    */
    UiColor m_selColor;
};

/** 从屏幕取色的窗口（全屏）
*/
class ScreenColorPickerWnd : public WindowImplBase
{
    typedef WindowImplBase BaseClass;
public:
    ScreenColorPickerWnd(): m_pScreenColorPicker(nullptr)
    {
    }

    /** 以下三个接口是必须要覆写的接口，父类会调用这三个接口来构建窗口
     * GetSkinFolder        接口设置你要绘制的窗口皮肤资源路径
     * GetSkinFile            接口设置你要绘制的窗口的 xml 描述文件
     */
    virtual DString GetSkinFolder() override { return DUILIB_PUBLIC_RES_DIR;}
    virtual DString GetSkinFile() override { return _T("color/screen_color_picker.xml"); }

    /** 当要创建的控件不是标准的控件名称时会调用该函数
    * @param [in] strClass 控件名称
    * @return 返回一个自定义控件指针，一般情况下根据 strClass 参数创建自定义的控件
    */
    virtual Control* CreateControl(const DString& strClass) override
    {
        if (strClass == _T("ScreenColorPicker")) {
            if (m_pScreenColorPicker == nullptr) {
                m_pScreenColorPicker = new ScreenColorPicker(this);
                if (m_spBitmap != nullptr) {
                    m_pScreenColorPicker->SetBitmap(m_spBitmap);
                    m_spBitmap.reset();
                }
            }
            return m_pScreenColorPicker;
        }
        else if (strClass == _T("ScreenColorPreview")) {
            ScreenColorPreview* pScreenColorPreview = new ScreenColorPreview(this);
            if (m_pScreenColorPicker != nullptr) {
                m_pScreenColorPicker->SetColorPreview(pScreenColorPreview);
            }
            return pScreenColorPreview;
        }
        return nullptr;
    }

    /** 退出全屏状态
    */
    virtual void OnWindowExitFullscreen() override
    {
        BaseClass::OnWindowExitFullscreen();
        CloseWnd();
    }

    /** 抓取屏幕位图
    */
    bool ScreenCapture(const Window* pWindow)
    {
        m_spBitmap = ScreenCapture::CaptureBitmap(pWindow);
        return m_spBitmap != nullptr;
    }

    /** 获取选择的颜色值
    */
    UiColor GetSelColor() const
    {
        UiColor selColor;
        if (m_pScreenColorPicker != nullptr) {
            selColor = m_pScreenColorPicker->GetSelColor();
        }
        return selColor;
    }
private:
    /** 位图显示控件
    */
    ScreenColorPicker* m_pScreenColorPicker;

    /** 屏幕位图
    */
    std::shared_ptr<IBitmap> m_spBitmap;
};

void ColorPicker::OnPickColorFromScreen()
{
    bool bHideWindow = true;
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(FindControl(_T("color_picker_choose_hide")));
    if (pCheckBox != nullptr) {
        bHideWindow = pCheckBox->IsSelected();
    }
#ifdef DUILIB_BUILD_FOR_SDL
    bHideWindow = false;
#else
    //SDL的实现，如果窗口隐藏，则所有子窗口都会被隐藏，所以不能隐藏本窗口
    if (bHideWindow) {
        //隐藏本窗口
        ShowWindow(kSW_HIDE);

        //父窗口不隐藏
        Window* pParentWnd = GetParentWindow();
        if (pParentWnd != nullptr) {
            pParentWnd->ShowWindow(kSW_SHOW_NORMAL);
            pParentWnd->SetWindowForeground();
            pParentWnd->UpdateWindow();
        }
        UpdateWindow();
    }
#endif

    //抓取屏幕位图
    ScreenColorPickerWnd* pScreenColorPicker = new ScreenColorPickerWnd;    
    if (!pScreenColorPicker->ScreenCapture(this)) {
        delete pScreenColorPicker;
        return;
    }
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
    createWndParam.m_dwExStyle = kWS_EX_TRANSPARENT;
    createWndParam.m_bCenterWindow = true;
    pScreenColorPicker->CreateWnd(nullptr, createWndParam);
    pScreenColorPicker->ShowWindow(ui::kSW_SHOW_NORMAL);
    if (!pScreenColorPicker->EnterFullscreen()) {
        //窗口无法进入全屏(如 X11 下不可调整大小的弹出窗口)：关闭取色窗口，
        //避免残留一个不覆盖屏幕的空浮层，导致取色功能不可用
        if (pScreenColorPicker->IsWindow()) {
            //窗口已创建：异步关闭，窗口关闭后由框架自动销毁
            pScreenColorPicker->CloseWnd();
        }
        else {
            //窗口创建失败
            delete pScreenColorPicker;
        }
        if (bHideWindow) {
            //恢复主窗口的显示
            this->ShowWindow(ui::kSW_SHOW_NORMAL);
            InvalidateAll();
            UpdateWindow();

            //父窗口重绘
            Window* pParentWnd = GetParentWindow();
            if (pParentWnd != nullptr) {
                pParentWnd->InvalidateAll();
                pParentWnd->UpdateWindow();
            }
        }
        return;
    }
    pScreenColorPicker->AttachWindowCloseMsg([this, pScreenColorPicker, bHideWindow](const ui::EventArgs& /*args*/) {
        //更新选择的颜色值
        UiColor selectedColor = pScreenColorPicker->GetSelColor();
        if (!selectedColor.IsEmpty()) {
            //更新选择的颜色
            this->OnSelectColor(selectedColor);
            //更新常用颜色
            if (m_pRegularPicker != nullptr) {
                m_pRegularPicker->SelectColor(selectedColor);
            }
            //更新标准颜色
            if (m_pStandardPicker != nullptr) {
                m_pStandardPicker->SelectColor(selectedColor);
            }
            if (m_pStandardGrayPicker != nullptr) {
                m_pStandardGrayPicker->SelectColor(selectedColor);
            }
            //更新自定义颜色
            if (m_pCustomPicker != nullptr) {
                m_pCustomPicker->SelectColor(selectedColor);
            }
        }
        if (bHideWindow) {
            //显示主窗口
            this->ShowWindow(ui::kSW_SHOW_NORMAL);
            InvalidateAll();
            UpdateWindow();
            
            //父窗口重绘
            Window* pParentWnd = GetParentWindow();
            if (pParentWnd != nullptr) {
                pParentWnd->InvalidateAll();
                pParentWnd->UpdateWindow();
            }
        }
        return true;
        });
}

} // namespace ui
