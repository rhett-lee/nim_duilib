#include "Control.h"
#include "duilib/Core/ControlLoading.h"
#include "duilib/Core/Window.h"
#include "duilib/Core/Box.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Core/ColorManager.h"
#include "duilib/Core/StateColorMap.h"
#include "duilib/Core/StateColorMap2.h"
#include "duilib/Image/Image.h"
#include "duilib/Render/IRender.h"
#include "duilib/Render/AutoClip.h"
#include "duilib/Animation/AnimationPlayer.h"
#include "duilib/Animation/AnimationManager.h"
#include "duilib/Utils/StringConvert.h"
#include "duilib/Utils/StringUtil.h"
#include "duilib/Utils/AttributeUtil.h"
#include "duilib/Utils/PerformanceUtil.h"
#include "duilib/Control/Menu.h"

#if defined (DUILIB_BUILD_FOR_WIN) && !defined (DUILIB_BUILD_FOR_SDL)
    #include "ControlDropTargetImpl_Windows.h"
#endif

#ifdef DUILIB_BUILD_FOR_SDL
    #include "ControlDropTargetImpl_SDL.h"
#endif

namespace ui 
{
Control::Control(Window* pWindow) :
    PlaceHolder(pWindow),
    m_uUserDataID((size_t)-1),
    m_bBoxShadowPainted(false),
    m_controlState(kControlStateNormal),
    m_nAlpha(255),
    m_nHoveredAlpha(0),
    m_bMouseFocused(false),
    m_bContextMenuUsed(false),
    m_bNoFocus(false),
    m_bAllowTabstop(false),
    m_cursorType(CursorType::kCursorArrow),
    m_bShowFocusedRect(false),
    m_nPaintOrder(0),
    m_bAnimationMode(false),
    m_bBordersOnTop(true),
    m_bMouseEnter(false)
{
}

Control::~Control()
{
    //从延迟绘制列表中删除
    GlobalManager::Instance().Image().RemoveDelayPaintData(this);

    //清理动画相关资源，避免定时器再产生回调，引发错误
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pAnimationData != nullptr)) {
        if (m_pOtherData->m_pAnimationData->m_animationManager != nullptr) {
            m_pOtherData->m_pAnimationData->m_animationManager->Clear(this);
        }
        m_pOtherData->m_pAnimationData->m_animationManager.reset();
    }

    Window* pWindow = GetWindow();
    if (pWindow) {
        pWindow->ReapObjects(this);
    }

    m_pBkImage.reset();
    m_pOtherData.reset();//包含动画、拖放、临时渲染、Hovered动画播放器等数据的释放
    m_pEventMapData.reset();
    m_pStateData.reset();//包含状态颜色映射、状态图片映射
    m_pColorData.reset();
    m_pBorderData.reset();
}

Control::TOtherData& Control::CheckOtherData()
{
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    return *m_pOtherData;
}

Control::TOtherData* Control::GetOtherData() const
{
    return m_pOtherData.get();
}

Control::TInactiveState* Control::GetInactiveState() const
{
    return (m_pOtherData != nullptr) ? m_pOtherData->m_pInactiveState.get() : nullptr;
}

Control::TInactiveState& Control::CheckInactiveState()
{
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pInactiveState == nullptr) {
        otherData.m_pInactiveState = std::make_unique<TInactiveState>();
    }
    return *otherData.m_pInactiveState;
}

bool Control::HasInactiveState() const
{
    return (m_pOtherData != nullptr) && (m_pOtherData->m_pInactiveState != nullptr);
}

void Control::SetInactiveColor(UiString* pColors, ControlStateType stateType, const DString& strValue)
{
    if (pColors == nullptr) {
        return;
    }
    const size_t nIndex = (size_t)stateType;
    if (nIndex < (size_t)kControlStateCount) {
        ASSERT(strValue.empty() || HasUiColor(strValue));
        pColors[nIndex] = strValue;
        Invalidate();
    }
}

DString Control::GetInactiveColorByArray(const UiString* pColors, ControlStateType stateType) const
{
    if (pColors == nullptr) {
        return DString();
    }
    const size_t nIndex = (size_t)stateType;
    if (nIndex < (size_t)kControlStateCount) {
        if (!pColors[nIndex].empty()) {
            return pColors[nIndex].c_str();
        }
        //该状态未配置时，回退到非激活状态的normal颜色
        if ((stateType != kControlStateNormal) && !pColors[(size_t)kControlStateNormal].empty()) {
            return pColors[(size_t)kControlStateNormal].c_str();
        }
    }
    return DString();
}

bool Control::HasInactiveColorByArray(const UiString* pColors, ControlStateType stateType) const
{
    if (pColors == nullptr) {
        return false;
    }
    const size_t nIndex = (size_t)stateType;
    if (nIndex < (size_t)kControlStateCount) {
        if (!pColors[nIndex].empty()) {
            return true;
        }
        //该状态未配置时，回退到非激活状态的normal颜色
        if ((stateType != kControlStateNormal) && !pColors[(size_t)kControlStateNormal].empty()) {
            return true;
        }
    }
    return false;
}

DString Control::GetInactiveStateColor(ControlStateType stateType) const
{
    const TInactiveState* pInactive = GetInactiveState();
    return (pInactive != nullptr) ? GetInactiveColorByArray(pInactive->m_stateColors, stateType) : DString();
}

bool Control::HasInactiveStateColor(ControlStateType stateType) const
{
    const TInactiveState* pInactive = GetInactiveState();
    return (pInactive != nullptr) && HasInactiveColorByArray(pInactive->m_stateColors, stateType);
}

DString Control::GetInactiveTextColor(ControlStateType stateType) const
{
    const TInactiveState* pInactive = GetInactiveState();
    return (pInactive != nullptr) ? GetInactiveColorByArray(pInactive->m_textColors, stateType) : DString();
}

DString Control::GetInactiveBorderColor(ControlStateType stateType) const
{
    const TInactiveState* pInactive = GetInactiveState();
    return (pInactive != nullptr) ? GetInactiveColorByArray(pInactive->m_borderColors, stateType) : DString();
}

bool Control::ParseInactiveAttribute(const DString& strName, const DString& strValue)
{
    TInactiveState& inactive = CheckInactiveState();

    //背景色
    if (strName == _T("bkcolor")) {
        ASSERT(strValue.empty() || HasUiColor(strValue));
        inactive.m_bkColor = strValue;
        Invalidate();
        return true;
    }

    //状态颜色
    if ((strName == _T("normal_color")) || (strName == _T("normalcolor"))) {
        SetInactiveColor(inactive.m_stateColors, kControlStateNormal, strValue);
        return true;
    }
    if ((strName == _T("hovered_color")) || (strName == _T("hot_color")) || (strName == _T("hotcolor"))) {
        SetInactiveColor(inactive.m_stateColors, kControlStateHovered, strValue);
        return true;
    }
    if ((strName == _T("pressed_color")) || (strName == _T("pushed_color")) || (strName == _T("pushedcolor"))) {
        SetInactiveColor(inactive.m_stateColors, kControlStatePressed, strValue);
        return true;
    }
    if ((strName == _T("disabled_color")) || (strName == _T("disabledcolor"))) {
        SetInactiveColor(inactive.m_stateColors, kControlStateDisabled, strValue);
        return true;
    }

    //文字颜色
    if ((strName == _T("text_color")) || (strName == _T("normal_text_color")) || (strName == _T("normaltextcolor"))) {
        SetInactiveColor(inactive.m_textColors, kControlStateNormal, strValue);
        return true;
    }
    if ((strName == _T("hovered_text_color")) || (strName == _T("hot_text_color")) || (strName == _T("hottextcolor"))) {
        SetInactiveColor(inactive.m_textColors, kControlStateHovered, strValue);
        return true;
    }
    if ((strName == _T("pressed_text_color")) || (strName == _T("pushed_text_color")) || (strName == _T("pushedtextcolor"))) {
        SetInactiveColor(inactive.m_textColors, kControlStatePressed, strValue);
        return true;
    }
    if ((strName == _T("disabled_text_color")) || (strName == _T("disabledtextcolor"))) {
        SetInactiveColor(inactive.m_textColors, kControlStateDisabled, strValue);
        return true;
    }

    //边框颜色
    if ((strName == _T("border_color")) || (strName == _T("bordercolor"))) {
        for (int32_t nState = 0; nState < (int32_t)kControlStateCount; ++nState) {
            SetInactiveColor(inactive.m_borderColors, (ControlStateType)nState, strValue);
        }
        return true;
    }
    if (strName == _T("normal_border_color")) {
        SetInactiveColor(inactive.m_borderColors, kControlStateNormal, strValue);
        return true;
    }
    if ((strName == _T("hovered_border_color")) || (strName == _T("hot_border_color"))) {
        SetInactiveColor(inactive.m_borderColors, kControlStateHovered, strValue);
        return true;
    }
    if ((strName == _T("pressed_border_color")) || (strName == _T("pushed_border_color"))) {
        SetInactiveColor(inactive.m_borderColors, kControlStatePressed, strValue);
        return true;
    }
    if (strName == _T("disabled_border_color")) {
        SetInactiveColor(inactive.m_borderColors, kControlStateDisabled, strValue);
        return true;
    }

    //状态图片
    bool bImageAttr = false;
    ControlStateType imageStateType = kControlStateNormal;
    if ((strName == _T("normal_image")) || (strName == _T("normalimage"))) {
        bImageAttr = true;
        imageStateType = kControlStateNormal;
    }
    else if ((strName == _T("hovered_image")) || (strName == _T("hot_image")) || (strName == _T("hotimage"))) {
        bImageAttr = true;
        imageStateType = kControlStateHovered;
    }
    else if ((strName == _T("pressed_image")) || (strName == _T("pushed_image")) || (strName == _T("pushedimage"))) {
        bImageAttr = true;
        imageStateType = kControlStatePressed;
    }
    else if ((strName == _T("disabled_image")) || (strName == _T("disabledimage"))) {
        bImageAttr = true;
        imageStateType = kControlStateDisabled;
    }
    if (bImageAttr) {
        if (inactive.m_pStateImages == nullptr) {
            inactive.m_pStateImages = std::make_unique<StateImageMap>();
            inactive.m_pStateImages->SetControl(this);
        }
        inactive.m_pStateImages->SetImageString(kStateImageBk, imageStateType, strValue, Dpi());
        RelayoutOrRedraw();
        return true;
    }
    return false;
}

Control::TDragDropData& Control::CheckDragDropData()
{
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pDragDropData == nullptr) {
        otherData.m_pDragDropData = std::make_unique<TDragDropData>();
    }
    return *otherData.m_pDragDropData;
}

Control::TStateData& Control::CheckStateData()
{
    if (m_pStateData == nullptr) {
        m_pStateData = std::make_unique<TStateData>();
    }
    return *m_pStateData;
}

StateColorMap2* Control::GetStateColorMap() const
{
    return (m_pStateData != nullptr) ? m_pStateData->m_pColorMap.get() : nullptr;
}

StateColorMap2& Control::CheckStateColorMap()
{
    TStateData& stateData = CheckStateData();
    if (stateData.m_pColorMap == nullptr) {
        stateData.m_pColorMap = std::make_unique<StateColorMap2>(this);
    }
    return *stateData.m_pColorMap;
}

StateImageMap* Control::GetStateImageMap() const
{
    return (m_pStateData != nullptr) ? m_pStateData->m_pImageMap.get() : nullptr;
}

StateImageMap& Control::CheckStateImageMap()
{
    TStateData& stateData = CheckStateData();
    if (stateData.m_pImageMap == nullptr) {
        stateData.m_pImageMap = std::make_unique<StateImageMap>();
        stateData.m_pImageMap->SetControl(this);
    }
    return *stateData.m_pImageMap;
}

DString Control::GetType() const { return DUI_CTR_CONTROL; }

void Control::SetAttribute(const DString& strName, const DString& strValue2)
{
    ASSERT(GetWindow() != nullptr);//由于需要做DPI感知功能，所以必须先设置关联窗口

    DString strValue = GetExpandVarStrings(strValue2);

    //非激活状态属性(前缀"wndinactive_")：与其他属性的语义隔离，只有配置时才创建数据
    constexpr size_t nInactivePrefixLen = 12;//"wndinactive_"的长度
    if ((strName.size() > nInactivePrefixLen) &&
        (strName.compare(0, nInactivePrefixLen, _T("wndinactive_")) == 0)) {
        if (ParseInactiveAttribute(strName.substr(nInactivePrefixLen), strValue)) {
            return;
        }
    }

    if (strName == _T("class")) {
        SetClass(strValue);
    }
    else if (strName == _T("enable_vars")) {
        //属性值中是否支持变量展开
        SetEnableVars(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("halign")) {
        if (strValue == _T("left")) {
            SetHorAlignType(HorAlignType::kAlignLeft);
        }
        else if (strValue == _T("center")) {
            SetHorAlignType(HorAlignType::kAlignCenter);
        }
        else if (strValue == _T("right")) {
            SetHorAlignType(HorAlignType::kAlignRight);
        }
        else {
            ASSERT(0);
        }
    }
    else if (strName == _T("valign")) {
        if (strValue == _T("top")) {
            SetVerAlignType(VerAlignType::kAlignTop);
        }
        else if (strValue == _T("center")) {
            SetVerAlignType(VerAlignType::kAlignCenter);
        }
        else if (strValue == _T("bottom")) {
            SetVerAlignType(VerAlignType::kAlignBottom);
        }
        else {
            ASSERT(0);
        }
    }
    else if (strName == _T("align")) {
        //水平方向对齐方式
        if (strValue.find(_T("left")) != DString::npos) {
            SetHorAlignType(HorAlignType::kAlignLeft);
        }
        else if (strValue.find(_T("hcenter")) != DString::npos) {
            SetHorAlignType(HorAlignType::kAlignCenter);
        }
        else if (strValue.find(_T("right")) != DString::npos) {
            SetHorAlignType(HorAlignType::kAlignRight);
        }
        //垂直方向对齐方式
        if (strValue.find(_T("top")) != DString::npos) {
            SetVerAlignType(VerAlignType::kAlignTop);
        }
        else if (strValue.find(_T("vcenter")) != DString::npos) {
            SetVerAlignType(VerAlignType::kAlignCenter);
        }
        else if (strValue.find(_T("bottom")) != DString::npos) {
            SetVerAlignType(VerAlignType::kAlignBottom);
        }
    }
    else if (strName == _T("margin")) {
        UiMargin rcMargin;
        AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
        SetMargin(rcMargin, true);
    }
    else if (strName == _T("padding")) {
        UiPadding rcPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcPadding);
        SetPadding(rcPadding, true);
    }
    else if (strName == _T("control_padding")) {
        SetEnableControlPadding(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("bkcolor")) {
        //背景色
        SetBkColor(strValue);
    }
    else if (strName == _T("bkcolor2")) {
        //第二背景色（实现渐变背景色）
        SetBkColor2(strValue);
    }
    else if (strName == _T("bkcolor2_direction")) {
        //第二背景色的方向："1": 左->右，"2": 上->下，"3": 左上->右下，"4": 右上->左下
        SetBkColor2Direction(strValue);
    }
    else if (strName == _T("fore_color")) {
        //前景色
        SetForeColor(strValue);
    }
    else if ((strName == _T("border_size")) || (strName == _T("bordersize"))) {
        //边线宽度
        DString nValue = strValue;
        if (nValue.find(_T(',')) == DString::npos) {
            int32_t nBorderSize = StringUtil::StringToInt32(strValue);
            if (nBorderSize < 0) {
                nBorderSize = 0;
            }
            UiRectF rcBorder((float)nBorderSize, (float)nBorderSize, (float)nBorderSize, (float)nBorderSize);
            SetBorderSize(rcBorder, true);
        }
        else {
            UiMargin rcMargin;
            AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
            UiRectF rcBorder((float)rcMargin.left, (float)rcMargin.top, (float)rcMargin.right, (float)rcMargin.bottom);
            SetBorderSize(rcBorder, true);
        }
    }
    else if (strName == _T("border_dash_style")) {
        //边线的线形（四个边的边线的线形只能一致，不支持分开设置）
        IPen::DashStyle dashStyle = IPen::kDashStyleSolid;
        if (strValue == _T("solid")) {
            dashStyle = IPen::kDashStyleSolid;
        }
        else if (strValue == _T("dash")) {
            dashStyle = IPen::kDashStyleDash;
        }
        else if (strValue == _T("dot")) {
            dashStyle = IPen::kDashStyleDot;
        }
        else if (strValue == _T("dash_dot")) {
            dashStyle = IPen::kDashStyleDashDot;
        }
        else if (strValue == _T("dash_dot_dot")) {
            dashStyle = IPen::kDashStyleDashDotDot;
        }
        SetBorderDashStyle((int8_t)dashStyle);
    }
    else if (strName == _T("borders_on_top")) {
        //边框是否在顶层（即先绘制子控件，后绘制边框，避免边框被子控件覆盖）
        SetBordersOnTop(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("border_round")) || (strName == _T("borderround"))) {
        //圆角大小
        UiSize cxyRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), cxyRound);
        SetBorderRound(cxyRound);
    }
    else if ((strName == _T("box_shadow")) || (strName == _T("boxshadow"))) {
        SetBoxShadow(strValue);
    }
    else if (strName == _T("width")) {
        if (strValue == _T("stretch")) {
            //宽度为拉伸：由父容器负责分配宽度
            SetFixedWidth(UiFixedInt::MakeStretch(), true, true);
        }
        else if (strValue == _T("auto")) {
            //宽度为自动：根据控件的文本、图片等自动计算宽度
            SetFixedWidth(UiFixedInt::MakeAuto(), true, true);
        }
        else if (!strValue.empty()) {
            if (strValue.back() == _T('%')) {
                //宽度为拉伸：由父容器负责按百分比分配宽度，比如 width="30%"，代表该控件的宽度期望值为父控件宽度的30%
                int32_t iValue = StringUtil::StringToInt32(strValue);
                if ((iValue <= 0) || (iValue > 100)) {
                    iValue = 100;
                }
                SetFixedWidth(UiFixedInt::MakeStretch(iValue), true, false);
            }
            else {
                //宽度为固定值
                ASSERT(StringUtil::StringToInt32(strValue) >= 0);
                SetFixedWidth(UiFixedInt(StringUtil::StringToInt32(strValue)), true, true);
            }
        }
        else {
            SetFixedWidth(UiFixedInt(0), true, true);
        }
    }
    else if (strName == _T("height")) {
        if (strValue == _T("stretch")) {
            //高度为拉伸：由父容器负责分配高度
            SetFixedHeight(UiFixedInt::MakeStretch(), true, true);
        }
        else if (strValue == _T("auto")) {
            //高度为自动：根据控件的文本、图片等自动计算高度
            SetFixedHeight(UiFixedInt::MakeAuto(), true, true);
        }
        else if (!strValue.empty()) {
            if (strValue.back() == _T('%')) {
                //高度为拉伸：由父容器负责按百分比分配高度，比如 height="30%"，代表该控件的高度期望值为父控件高度的30%
                int32_t iValue = StringUtil::StringToInt32(strValue);
                if ((iValue <= 0) || (iValue > 100)) {
                    iValue = 100;
                }
                SetFixedHeight(UiFixedInt::MakeStretch(iValue), true, false);
            }
            else {
                //高度为固定值
                ASSERT(StringUtil::StringToInt32(strValue) >= 0);
                SetFixedHeight(UiFixedInt(StringUtil::StringToInt32(strValue)), true, true);
            }
        }
        else {
            SetFixedHeight(UiFixedInt(0), true, true);
        }
    }
    else if (strName == _T("state")) {
        if (strValue == _T("normal")) {
            SetState(kControlStateNormal);
        }
        else if (strValue == _T("hot")) {
            SetState(kControlStateHovered);
        }
        else if (strValue == _T("pushed")) {
            SetState(kControlStatePressed);
        }
        else if (strValue == _T("disabled")) {
            SetState(kControlStateDisabled);
        }
        else {
            ASSERT(0);
        }
    }
    else if ((strName == _T("cursor_type")) || (strName == _T("cursortype"))) {
        if (strValue == _T("arrow")) {
            SetCursorType(CursorType::kCursorArrow);
        }
        else if (strValue == _T("ibeam")) {
            SetCursorType(CursorType::kCursorIBeam);
        }
        else if (strValue == _T("hand")) {
            SetCursorType(CursorType::kCursorHand);
        }
        else if (strValue == _T("wait")) {
            SetCursorType(CursorType::kCursorWait);
        }
        else if (strValue == _T("cross")) {
            SetCursorType(CursorType::kCursorCross);
        }
        else if (strValue == _T("size_we")) {
            SetCursorType(CursorType::kCursorSizeWE);
        }
        else if (strValue == _T("size_ns")) {
            SetCursorType(CursorType::kCursorSizeNS);
        }
        else if (strValue == _T("size_nwse")) {
            SetCursorType(CursorType::kCursorSizeNWSE);
        }
        else if (strValue == _T("size_nesw")) {
            SetCursorType(CursorType::kCursorSizeNESW);
        }
        else if (strValue == _T("size_all")) {
            SetCursorType(CursorType::kCursorSizeAll);
        }
        else if (strValue == _T("no")) {
            SetCursorType(CursorType::kCursorNo);
        }
        else if (strValue == _T("progress")) {
            SetCursorType(CursorType::kCursorProgress);
        }
        else {
            ASSERT(0);
        }
    }
    else if ((strName == _T("render_offset")) || (strName == _T("renderoffset"))) {
        UiPoint renderOffset;
        AttributeUtil::ParsePointValue(strValue.c_str(), renderOffset);
        SetRenderOffset(renderOffset, true);
    }
    else if ((strName == _T("normal_color")) || (strName == _T("normalcolor"))) {
        SetStateColor(kControlStateNormal, strValue);
    }
    else if ((strName == _T("hovered_color")) || (strName == _T("hot_color")) || (strName == _T("hotcolor"))) {
        SetStateColor(kControlStateHovered, strValue);
    }
    else if ((strName == _T("pressed_color")) || (strName == _T("pushed_color")) || (strName == _T("pushedcolor"))) {
        SetStateColor(kControlStatePressed, strValue);
    }
    else if ((strName == _T("disabled_color")) || (strName == _T("disabledcolor"))) {
        SetStateColor(kControlStateDisabled, strValue);
    }
    else if (strName == _T("normal_color_margin")) {
        UiMargin rcMargin;
        AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
        SetStateColorMargin(kControlStateNormal, rcMargin, true);
    }
    else if ((strName == _T("hovered_color_margin")) || (strName == _T("hot_color_margin"))) {
        UiMargin rcMargin;
        AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
        SetStateColorMargin(kControlStateHovered, rcMargin, true);
    }
    else if ((strName == _T("pressed_color_margin")) || (strName == _T("pushed_color_margin"))) {
        UiMargin rcMargin;
        AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
        SetStateColorMargin(kControlStatePressed, rcMargin, true);
    }
    else if (strName == _T("disabled_color_margin")) {
        UiMargin rcMargin;
        AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
        SetStateColorMargin(kControlStateDisabled, rcMargin, true);
    }
    else if (strName == _T("state_color_min_width")) {
        //状态颜色区域的最小宽度（解决DPI缩放后的运算精度损失导致线条宽度失真问题）
        SetStateColorMinWidth(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == _T("state_color_min_height")) {
        //状态颜色区域的最小高度（解决DPI缩放后的运算精度损失导致线条高度失真问题）
        SetStateColorMinHeight(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == _T("normal_color_round")) {
        UiSize szRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szRound);
        SetStateColorRound(kControlStateNormal, szRound, true);
    }
    else if ((strName == _T("hovered_color_round")) || (strName == _T("hot_color_round"))) {
        UiSize szRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szRound);
        SetStateColorRound(kControlStateHovered, szRound, true);
    }
    else if ((strName == _T("pressed_color_round")) || (strName == _T("pushed_color_round"))) {
        UiSize szRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szRound);
        SetStateColorRound(kControlStatePressed, szRound, true);
    }
    else if (strName == _T("disabled_color_round")) {
        UiSize szRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szRound);
        SetStateColorRound(kControlStateDisabled, szRound, true);
    }
    else if ((strName == _T("border_color")) || (strName == _T("bordercolor"))) {
        SetBorderColor(strValue);
    }
    else if (strName == _T("normal_border_color")) {
        SetBorderColor(kControlStateNormal, strValue);
    }
    else if ((strName == _T("hovered_border_color")) || (strName == _T("hot_border_color"))) {
        SetBorderColor(kControlStateHovered, strValue);
    }
    else if ((strName == _T("pressed_border_color")) || (strName == _T("pushed_border_color"))) {
        SetBorderColor(kControlStatePressed, strValue);
    }
    else if (strName == _T("disabled_border_color")) {
        SetBorderColor(kControlStateDisabled, strValue);
    }
    else if ((strName == _T("focused_border_color")) || (strName == _T("focus_border_color"))) {
        SetFocusedBorderColor(strValue);
    }
    else if ((strName == _T("left_border_size")) || (strName == _T("leftbordersize"))) {
        SetLeftBorderSize((float)StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("top_border_size")) || (strName == _T("topbordersize"))) {
        SetTopBorderSize((float)StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("right_border_size")) || (strName == _T("rightbordersize"))) {
        SetRightBorderSize((float)StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("bottom_border_size")) || (strName == _T("bottombordersize"))) {
        SetBottomBorderSize((float)StringUtil::StringToInt32(strValue), true);
    }
    else if (strName == _T("bkimage")) {
        SetBkImage(strValue);
    }
    else if ((strName == _T("min_width")) || (strName == _T("minwidth"))) {
        SetMinWidth(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("max_width")) || (strName == _T("maxwidth"))) {
        SetMaxWidth(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("min_height")) || (strName == _T("minheight"))) {
        SetMinHeight(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("max_height")) || (strName == _T("maxheight"))) {
        SetMaxHeight(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("name")) || (strName == _T("control_name"))) {
        //control_name 是 name 的别名：Class 中的 name 表示类名，控件名用 control_name 指定
        SetName(strValue);
    }
    else if ((strName == _T("tooltip_text")) || (strName == _T("tooltiptext"))) {
        SetToolTipText(strValue);
    }
    else if ((strName == _T("tooltip_text_id")) || (strName == _T("tooltip_textid")) || (strName == _T("tooltiptextid"))) {
        SetToolTipTextId(strValue);
    }
    else if (strName == _T("tooltip_width")) {
        SetToolTipWidth(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == _T("data_id")) || (strName == _T("dataid"))) {
        SetDataID(strValue);
    }
    else if ((strName == _T("user_data_id")) || (strName == _T("user_dataid"))) {
        SetUserDataID(StringUtil::StringToInt32(strValue));
    }
    else if (strName == _T("enabled")) {
        SetEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("mouse_enabled")) || (strName == _T("mouse"))) {
        SetMouseEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("keyboard_enabled")) || (strName == _T("keyboard"))) {
        SetKeyboardEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("visible")) {
        SetVisible(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("clip")) {
        //是否按控件矩形裁剪绘制内容（默认true）；值为false时允许内容绘制到矩形外
        SetClip(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("fade_visible")) || (strName == _T("fadevisible"))) {
        SetFadeVisible(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("float")) {
        SetFloat(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("keep_float_pos")) {
        SetKeepFloatPos(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("cache")) {
        //忽略该选项：对应功能已经删除
    }
    else if ((strName == _T("no_focus")) || (strName == _T("nofocus"))) {
        SetNoFocus();
    }
    else if (strName == _T("alpha")) {
        SetAlpha(ui::TruncateToUInt8(StringUtil::StringToInt32(strValue)));
    }
    else if ((strName == _T("normal_image")) || (strName == _T("normalimage"))) {
        SetStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == _T("hovered_image")) || (strName == _T("hot_image")) || (strName == _T("hotimage"))) {
        SetStateImage(kControlStateHovered, strValue);
    }
    else if ((strName == _T("pressed_image")) || (strName == _T("pushed_image")) || (strName == _T("pushedimage"))) {
        SetStateImage(kControlStatePressed, strValue);
    }
    else if ((strName == _T("disabled_image")) || (strName == _T("disabledimage"))) {
        SetStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == _T("fore_normal_image")) || (strName == _T("forenormalimage"))) {
        SetForeStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == _T("fore_hovered_image")) || (strName == _T("fore_hot_image")) || (strName == _T("forehotimage"))) {
        SetForeStateImage(kControlStateHovered, strValue);
    }
    else if ((strName == _T("fore_pressed_image")) || (strName == _T("fore_pushed_image")) || (strName == _T("forepushedimage"))) {
        SetForeStateImage(kControlStatePressed, strValue);
    }
    else if ((strName == _T("fore_disabled_image")) || (strName == _T("foredisabledimage"))) {
        SetForeStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == _T("fade_alpha")) || (strName == _T("fadealpha"))) {
        bool bFadeVisible = strValue != _T("false");
        uint8_t nEndAlpha = GetAlpha();
        if (bFadeVisible) {
            if (strValue != _T("true")) {
                nEndAlpha = ui::TruncateToUInt8(StringUtil::StringToInt32(strValue));
            }
        }
        GetAnimationManager().SetFadeAlpha(bFadeVisible, nEndAlpha);
    }
    else if ((strName == _T("fade_hovered")) || (strName == _T("fade_hot")) || (strName == _T("fadehot"))) {
        SetFadeHovered(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("fade_hovered_frame_interval_ms")) || (strName == _T("fade_hot_frame_interval_ms"))) {
        SetFadeHoveredFrameIntervalMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == _T("fade_hovered_total_ms")) || (strName == _T("fade_hot_total_ms"))) {
        SetFadeHoveredTotalMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == _T("fade_hovered_easing_function")) || (strName == _T("fade_hot_easing_function"))) {
        SetFadeHoveredEasingFunctionType(EasingFunctions::GetEasingFunctionType(strValue));
    }
    else if ((strName == _T("fade_width")) || (strName == _T("fadewidth"))) {
        GetAnimationManager().SetFadeWidth(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("fade_height")) || (strName == _T("fadeheight"))) {
        GetAnimationManager().SetFadeHeight(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("fade_size")) {
        GetAnimationManager().SetFadeSize(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("fade_in_out_x_from_left")) || (strName == _T("fadeinoutxfromleft"))) {
        GetAnimationManager().SetFadeInOutX(StringUtil::IsValueTrue(strValue), false);
    }
    else if ((strName == _T("fade_in_out_x_from_right")) || (strName == _T("fadeinoutxfromright"))) {
        GetAnimationManager().SetFadeInOutX(StringUtil::IsValueTrue(strValue), true);
    }
    else if ((strName == _T("fade_in_out_y_from_top")) || (strName == _T("fadeinoutyfromtop"))) {
        GetAnimationManager().SetFadeInOutY(StringUtil::IsValueTrue(strValue), false);
    }
    else if ((strName == _T("fade_in_out_y_from_bottom")) || (strName == _T("fadeinoutyfrombottom"))) {
        GetAnimationManager().SetFadeInOutY(StringUtil::IsValueTrue(strValue), true);
    }
    else if (strName == _T("fade_frame_interval_ms")) {
        GetAnimationManager().SetFrameIntervalMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if (strName == _T("fade_total_ms")) {
        GetAnimationManager().SetTotalMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if (strName == _T("fade_easing_function")) {        
        GetAnimationManager().SetEasingFunctionType(EasingFunctions::GetEasingFunctionType(strValue));
    }
    else if ((strName == _T("tab_stop")) || (strName == _T("tabstop"))) {
        SetTabStop(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("loading")) {
        SetLoadingAttribute(strValue);
    }
    else if ((strName == _T("show_focused_rect")) || (strName == _T("show_focus_rect"))) {
        SetShowFocusedRect(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == _T("focused_rect_color")) || (strName == _T("focus_rect_color"))) {
        SetFocusedRectColor(strValue);
    }
    else if (strName == _T("paint_order")) {
        uint8_t nPaintOrder = TruncateToUInt8(StringUtil::StringToInt32(strValue));
        SetPaintOrder(nPaintOrder);
    }
    else if ((strName == _T("start_image_animation")) || (strName == _T("start_gif_play"))) {
        ParseStartImageAnimation(strValue);
    }
    else if ((strName == _T("stop_image_animation")) || (strName == _T("stop_gif_play"))) {
        ParseStopImageAnimation(strValue);
    }
    else if (strName == _T("set_image_animation_frame")) {
        ParseSetImageAnimationFrame(strValue);
    }
    else if (strName == _T("enable_drag_drop")) {
        //是否允许拖放操作
        SetEnableDragDrop(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("enable_drop_file")) {
        //是否允许拖放文件操作
        SetEnableDropFile(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == _T("drop_file_types")) {
        //拖放文件的扩展名列表
        SetDropFileTypes(strValue);
    }
    else if (strName == _T("row_span")) {
        //设置单元格合并属性（占几行），仅在GridLayout布局中生效
        SetRowSpan(StringUtil::StringToInt32(strValue));
    }
    else if (strName == _T("col_span")) {
        //设置单元格合并属性（占几列），仅在GridLayout布局中生效
        SetColumnSpan(StringUtil::StringToInt32(strValue));
    }
    else {
        ASSERT(!"Control::SetAttribute failed: unknown attribute name!");
    }
}

void Control::ParseStartImageAnimation(const DString& value)
{
    std::vector<DString> paramList;
    auto params = StringUtil::Split(value, _T(","));
    for (DString& v : params) {
        StringUtil::Trim(v);
        paramList.push_back(v);
    }
    DString imageName;
    AnimationImagePos nStartFrame = AnimationImagePos::kFrameCurrent;
    int32_t nPlayCount = 0;
    if (paramList.size() > 0) {
        imageName = paramList[0];
    }
    if (paramList.size() > 1) {
        int32_t nFrame = StringUtil::StringToInt32(paramList[1]);
        if (nFrame == 0) {
            nStartFrame = AnimationImagePos::kFrameFirst;
        }
        else if (nFrame == 2) {
            nStartFrame = AnimationImagePos::kFrameLast;
        }
        else {
            ASSERT(nFrame == 1);
        }
    }
    if (paramList.size() > 2) {
        nPlayCount = StringUtil::StringToInt32(paramList[2]);
    }
    StartImageAnimation(imageName, nStartFrame, nPlayCount);
}

void Control::ParseStopImageAnimation(const DString& value)
{
    std::vector<DString> paramList;
    auto params = StringUtil::Split(value, _T(","));
    for (DString& v : params) {
        StringUtil::Trim(v);
        paramList.push_back(v);
    }
    DString imageName;
    AnimationImagePos nStartFrame = AnimationImagePos::kFrameCurrent;
    bool bTriggerEvent = true;
    if (paramList.size() > 0) {
        imageName = paramList[0];
    }
    if (paramList.size() > 1) {
        int32_t nFrame = StringUtil::StringToInt32(paramList[1]);
        if (nFrame == 0) {
            nStartFrame = AnimationImagePos::kFrameFirst;
        }
        else if (nFrame == 2) {
            nStartFrame = AnimationImagePos::kFrameLast;
        }
        else {
            ASSERT(nFrame == 1);
        }
    }
    if (paramList.size() > 2) {
        bTriggerEvent = (paramList[2] == _T("true")) || (paramList[2] == _T("1"));
    }
    StopImageAnimation(imageName, nStartFrame, bTriggerEvent);
}

void Control::ParseSetImageAnimationFrame(const DString& value)
{
    std::vector<DString> paramList;
    auto params = StringUtil::Split(value, _T(","));
    for (DString& v : params) {
        StringUtil::Trim(v);
        paramList.push_back(v);
    }
    DString imageName;
    int32_t nFrameIndex = -1;
    if (paramList.size() > 0) {
        imageName = paramList[0];
    }
    if (paramList.size() > 1) {
        nFrameIndex = StringUtil::StringToInt32(paramList[1]);        
    }
    SetImageAnimationFrame(imageName, nFrameIndex);
}

void Control::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiMargin rcMargin = GetMargin();
    rcMargin = Dpi().GetScaleMargin(rcMargin, nOldDpiScale);
    SetMargin(rcMargin, false);

    UiPadding rcPadding = GetPadding();
    rcPadding = Dpi().GetScalePadding(rcPadding, nOldDpiScale);
    SetPadding(rcPadding, false);

    UiRectF rcBorder = GetBorderSize();
    rcBorder.left = Dpi().GetScaleFloat(rcBorder.left, nOldDpiScale);
    rcBorder.top = Dpi().GetScaleFloat(rcBorder.top, nOldDpiScale);
    rcBorder.right = Dpi().GetScaleFloat(rcBorder.right, nOldDpiScale);
    rcBorder.bottom = Dpi().GetScaleFloat(rcBorder.bottom, nOldDpiScale);
    SetBorderSize(rcBorder, false);

    UiPoint renderOffset = GetRenderOffset();
    renderOffset = Dpi().GetScalePoint(renderOffset, nOldDpiScale);
    SetRenderOffset(renderOffset, false);

    int32_t nMinWidth = GetMinWidth();
    if (nMinWidth >= 0) {
        nMinWidth = Dpi().GetScaleInt(nMinWidth, nOldDpiScale);
        SetMinWidth(nMinWidth, false);
    }

    int32_t nMaxWidth = GetMaxWidth();
    if ((nMaxWidth >= 0) && (nMaxWidth != INT32_MAX)) {
        nMaxWidth = Dpi().GetScaleInt(nMaxWidth, nOldDpiScale);
        SetMaxWidth(nMaxWidth, false);
    }

    int32_t nMinHeight = GetMinHeight();
    if (nMinHeight >= 0) {
        nMinHeight = Dpi().GetScaleInt(nMinHeight, nOldDpiScale);
        SetMinHeight(nMinHeight, false);
    }

    int32_t nMaxHeight = GetMaxHeight();
    if ((nMaxHeight >= 0) && (nMaxHeight != INT32_MAX)) {
        nMaxHeight = Dpi().GetScaleInt(nMaxHeight, nOldDpiScale);
        SetMaxHeight(nMaxHeight, false);
    }

    int32_t nToolTipWidth = GetToolTipWidth();
    if (nToolTipWidth > 0) {
        nToolTipWidth = Dpi().GetScaleInt(nToolTipWidth, nOldDpiScale);
        SetToolTipWidth(nToolTipWidth, false);
    }

    UiMargin rcBkImageMargin = GetBkImageMargin();
    SetBkImageMargin(rcBkImageMargin, false);//这个值不需要做DPI缩放，直接转存为当前DPI的值

    UiFixedInt fixedWidth = GetFixedWidth();
    if (fixedWidth.IsInt32()) {
        int32_t nFixedWidth = Dpi().GetScaleInt(fixedWidth.GetInt32(), nOldDpiScale);
        SetFixedWidth(UiFixedInt(nFixedWidth), true, false);
    }
    UiFixedInt fixedHeight = GetFixedHeight();
    if (fixedHeight.IsInt32()) {
        int32_t nFixedHeight = Dpi().GetScaleInt(fixedHeight.GetInt32(), nOldDpiScale);
        SetFixedHeight(UiFixedInt(nFixedHeight), true, false);
    }

    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        for (int32_t nStateType = 0; nStateType < kControlStateCount; ++nStateType) {
            ControlStateType stateType = (ControlStateType)nStateType;

            UiMargin colorMargin = pColorMap->GetStateColorMargin(stateType);
            UiMargin newColorMargin = Dpi().GetScaleMargin(colorMargin, nOldDpiScale);
            if (!newColorMargin.Equals(colorMargin)) {
                pColorMap->SetStateColorMargin(stateType, newColorMargin);
            }

            UiSize colorRound = pColorMap->GetStateColorRound(stateType);
            UiSize newColorRound = Dpi().GetScaleSize(colorRound, nOldDpiScale);
            if (!newColorRound.Equals(colorRound)) {
                pColorMap->SetStateColorRound(stateType, newColorRound);
            }
        }
    }

    //对于auto类型的控件，需要重新评估大小
    SetReEstimateSize(true);
}

void Control::OnLanguageChanged(bool bRedraw)
{
    if ((GetFixedWidth().IsAuto()) || (GetFixedHeight().IsAuto())) {
        //如果当前控件的宽高有的是AUTO的，需要父控件Box进行布局重排（一般在可能引起布局变化时调用），布局重排后会进行重绘
        ArrangeAncestor();
    }
    if (bRedraw) {
        Invalidate();
    }
}

void Control::OnThemeChanged(bool bRedraw)
{
    if (bRedraw) {
        Invalidate();
    }
}

void Control::SetClass(const DString& strClass)
{
    if (strClass.empty()) {
        return;
    }
    std::vector<DString> splitList = StringUtil::Split(strClass, _T(" "));
    for (auto it = splitList.begin(); it != splitList.end(); it++) {
        if (it->empty()) {
            //容错：跳过拆分产生的空类名（如连续空格），避免用空字符串查询类属性
            continue;
        }
        DString classAttributes = GlobalManager::Instance().GetClassAttributes(*it);
        Window* pWindow = GetWindow();
        if (classAttributes.empty() && (pWindow != nullptr)) {
            classAttributes = pWindow->GetClassAttributes(*it);
        }

        if (classAttributes.empty()) {
            //尝试别名（注意：这里必须用当前正在处理的类名 *it，不能用整个 strClass）
            DString aliasValue = GlobalManager::Instance().GetAliasValue(*it);
            if (!aliasValue.empty()) {
                classAttributes = GlobalManager::Instance().GetClassAttributes(aliasValue);
            }
        }

        ASSERT(!classAttributes.empty());
        if (!classAttributes.empty()) {
            ApplyAttributeList(classAttributes);
        }
    }
}

void Control::ApplyAttributeList(const DString& strList)
{
    //属性列表，先解析，然后再应用
    std::vector<std::pair<DString, DString>> attributeList;
    AttributeUtil::ParseAttributeList(strList, attributeList);
    for (const auto& attribute : attributeList) {
        SetAttribute(attribute.first, attribute.second);
    }
}

bool Control::OnApplyAttributeList(const DString& strReceiver, const DString& strList, const EventArgs& /*eventArgs*/)
{
    bool isFindSubControl = false;
    DString receiverName = strReceiver;
    if (receiverName.size() >= 2) {
        //注意：substr(0, 2) 提取到局部变量，避免重复创建临时 DString 对象（4 次 → 1 次）
        const DString prefix = receiverName.substr(0, 2);
        if ((prefix == _T(".\\")) || (prefix == _T("./"))) {
            receiverName = receiverName.substr(2);
            isFindSubControl = true;
        }
    }
    Control* pReceiverControl = nullptr;
    if (isFindSubControl) {
        Box* pBox = dynamic_cast<Box*>(this);
        if (pBox != nullptr) {
            pReceiverControl = pBox->FindSubControl(receiverName);
        }
    }
    else if (!receiverName.empty() && (GetWindow() != nullptr)) {
        pReceiverControl = GetWindow()->FindControl(receiverName);
    }
    else {
        pReceiverControl = this;
    }

    DString strValueList = strList;
    //这个是手工写入的属性，以花括号{}代替双引号，编写的时候就不需要转义字符了；
    StringUtil::ReplaceAll(_T("{"), _T("\""), strValueList);
    StringUtil::ReplaceAll(_T("}"), _T("\""), strValueList);

    if (pReceiverControl != nullptr) {        
        pReceiverControl->ApplyAttributeList(strValueList);
        return true;
    }
    else {
        if (strReceiver == _T("#window#")) {
            //一个特殊的Receiver，代表关联窗口
            if (GetWindow() != nullptr) {
                GetWindow()->ApplyAttributeList(strValueList);
                return true;
            }
        }
        ASSERT(!"Control::OnApplyAttributeList error：Receiver Control not found!");
        return false;
    }
}

void Control::SetFadeHovered(bool bFadeHovered)
{
    if (bFadeHovered) {
        std::unique_ptr<AnimationPlayer>& pHoveredPlayer = CheckOtherData().m_pHoveredAnimationPlayer;
        if (pHoveredPlayer != nullptr) {
            //已经存在动画播放器时，直接复用（其动画类型、起止值、回调、时间参数均与新建的一致），
            //避免重复分配AnimationPlayer(224字节)和两个回调闭包，降低内存占用与分配开销
            if (pHoveredPlayer->GetAnimationType() == AnimationType::kAnimationHovered) {
                return;
            }
            //数据异常（类型不一致）时，丢弃旧的播放器并重新创建，保证后续动画逻辑正确
            ASSERT(!"Control::SetFadeHovered: invalid animation type!");
            pHoveredPlayer.reset();
        }
        AnimationPlayer* pAnimationPlayer = new AnimationPlayer;
        pAnimationPlayer->SetAnimationType(AnimationType::kAnimationHovered);
        pAnimationPlayer->SetStartValue(0);
        pAnimationPlayer->SetEndValue(255);
        ControlPtr pControl(this);

        AnimationPlayCallback playCallback = [pControl](int32_t nNewValue) {
                if (pControl != nullptr) {
                    if (nNewValue < 0) {
                        nNewValue = 0;
                    }
                    if (nNewValue > 255) {
                        nNewValue = 255;
                    }
                    pControl->SetHoveredAlpha(TruncateToUInt8(nNewValue));
                }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);

        //完成动画以后，需要重绘一次
        AnimationCompleteCallback completeCallback = [pControl]() {
                if (pControl != nullptr) {
                    pControl->Invalidate();
                }
            };
        pAnimationPlayer->SetCompleteCallback(completeCallback);
        pHoveredPlayer.reset(pAnimationPlayer);
    }
    else {
        TOtherData* pOtherData = GetOtherData();
        if (pOtherData != nullptr) {
            pOtherData->m_pHoveredAnimationPlayer.reset();
        }
    }
}

AnimationPlayer* Control::GetHoveredAnimationPlayer() const
{
    if (!GlobalManager::Instance().IsAnimationEnabled()) {
        return nullptr;
    }
    TOtherData* pOtherData = GetOtherData();
    return (pOtherData != nullptr) ? pOtherData->m_pHoveredAnimationPlayer.get() : nullptr;
}

void Control::SetFadeHoveredFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds)
{
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pHoveredAnimationPlayer == nullptr) {
        SetFadeHovered(true);
    }
    ASSERT(otherData.m_pHoveredAnimationPlayer != nullptr);
    if (otherData.m_pHoveredAnimationPlayer != nullptr) {
        otherData.m_pHoveredAnimationPlayer->SetFrameIntervalMillSeconds(frameIntervalMillSeconds);
    }
}

int32_t Control::GetFadeHoveredFrameIntervalMillSeconds() const
{
    TOtherData* pOtherData = GetOtherData();
    if ((pOtherData != nullptr) && (pOtherData->m_pHoveredAnimationPlayer != nullptr)) {
        return pOtherData->m_pHoveredAnimationPlayer->GetFrameIntervalMillSeconds();
    }
    return -1;
}

void Control::SetFadeHoveredTotalMillSeconds(int32_t totalMillSeconds)
{
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pHoveredAnimationPlayer == nullptr) {
        SetFadeHovered(true);
    }
    ASSERT(otherData.m_pHoveredAnimationPlayer != nullptr);
    if (otherData.m_pHoveredAnimationPlayer != nullptr) {
        otherData.m_pHoveredAnimationPlayer->SetTotalMillSeconds(totalMillSeconds);
    }
}

int32_t Control::GetFadeHoveredTotalMillSeconds() const
{
    TOtherData* pOtherData = GetOtherData();
    if ((pOtherData != nullptr) && (pOtherData->m_pHoveredAnimationPlayer != nullptr)) {
        return pOtherData->m_pHoveredAnimationPlayer->GetTotalMillSeconds();
    }
    return -1;
}

void Control::SetFadeHoveredEasingFunctionType(EasingFunctionType easingFunctionType)
{
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pHoveredAnimationPlayer == nullptr) {
        SetFadeHovered(true);
    }
    ASSERT(otherData.m_pHoveredAnimationPlayer != nullptr);
    if (otherData.m_pHoveredAnimationPlayer != nullptr) {
        otherData.m_pHoveredAnimationPlayer->SetEasingFunctionType(easingFunctionType);
    }
}

EasingFunctionType Control::GetFadeHoveredEasingFunctionType() const
{
    TOtherData* pOtherData = GetOtherData();
    if ((pOtherData != nullptr) && (pOtherData->m_pHoveredAnimationPlayer != nullptr)) {
        return pOtherData->m_pHoveredAnimationPlayer->GetEasingFunctionType();
    }
    return EasingFunctionType::EaseInOutCubic;
}

bool Control::HasAnimationPlayer(AnimationType animationType) const
{
    if (!GlobalManager::Instance().IsAnimationEnabled()) {
        return false;
    }
    TOtherData* pOtherData = GetOtherData();
    if (animationType == AnimationType::kAnimationHovered) {
        return (pOtherData != nullptr) && (pOtherData->m_pHoveredAnimationPlayer != nullptr);
    }
    else if ((pOtherData != nullptr) && (pOtherData->m_pAnimationData != nullptr) &&
             (pOtherData->m_pAnimationData->m_animationManager != nullptr)) {
        return pOtherData->m_pAnimationData->m_animationManager->HasAnimationPlayer(animationType);
    }
    return false;
}

bool Control::IsAnimationPlayerPlaying(AnimationType animationType) const
{
    if (!GlobalManager::Instance().IsAnimationEnabled()) {
        return false;
    }
    TOtherData* pOtherData = GetOtherData();
    if (animationType == AnimationType::kAnimationHovered) {
        return (pOtherData != nullptr) && (pOtherData->m_pHoveredAnimationPlayer != nullptr) &&
               pOtherData->m_pHoveredAnimationPlayer->IsPlaying();
    }
    else if ((pOtherData != nullptr) && (pOtherData->m_pAnimationData != nullptr) &&
             (pOtherData->m_pAnimationData->m_animationManager != nullptr)) {
        AnimationPlayer* pAnimationPlayer = pOtherData->m_pAnimationData->m_animationManager->GetAnimationPlayer(animationType);
        if (pAnimationPlayer != nullptr) {
            return pAnimationPlayer->IsPlaying();
        }
    }
    return false;
}

AnimationManager& Control::GetAnimationManager()
{
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pAnimationData == nullptr) {
        otherData.m_pAnimationData = std::make_unique<TAnimationData>();
    }
    if (otherData.m_pAnimationData->m_animationManager == nullptr) {
        otherData.m_pAnimationData->m_animationManager = std::make_unique<AnimationManager>(this);
    }
    return *otherData.m_pAnimationData->m_animationManager;
}

DString Control::GetBkColor() const
{
    return (m_pColorData != nullptr) ? m_pColorData->m_strBkColor.c_str() : DString();
}

void Control::SetBkColor(const DString& strColor)
{
    ASSERT(strColor.empty() || HasUiColor(strColor));
    if (m_pColorData == nullptr) {
        m_pColorData = std::make_unique<TColorData>();
    }
    if (m_pColorData->m_strBkColor == strColor) {
        return;
    }
    m_pColorData->m_strBkColor = strColor;
    Invalidate();
}

bool Control::IsWindowActive() const
{
    Window* pWindow = GetWindow();
    return (pWindow != nullptr) ? pWindow->IsWindowActive() : true;
}

void Control::SetBkColor(const UiColor& color)
{
    if (color.IsEmpty()) {
        SetBkColor(_T(""));
    }
    else {
        SetBkColor(GetColorString(color));
    }
}

void Control::SetBkColor2(const DString& strColor)
{
    ASSERT(strColor.empty() || HasUiColor(strColor));
    if (m_pColorData == nullptr) {
        m_pColorData = std::make_unique<TColorData>();
    }
    if (m_pColorData->m_strBkColor2 == strColor) {
        return;
    }
    m_pColorData->m_strBkColor2 = strColor;
    Invalidate();
}

void Control::SetBkColor2(const UiColor& color)
{
    if (color.IsEmpty()) {
        SetBkColor2(_T(""));
    }
    else {
        SetBkColor2(GetColorString(color));
    }
}

DString Control::GetBkColor2() const
{
    return (m_pColorData != nullptr) ? m_pColorData->m_strBkColor2.c_str() : DString();
}

void Control::SetBkColor2Direction(const DString& direction)
{
    int8_t nDirection = GetColor2Direction(direction);
    if (m_pColorData == nullptr) {
        m_pColorData = std::make_unique<TColorData>();
    }
    if (m_pColorData->m_nBkColor2Direction != nDirection) {
        m_pColorData->m_nBkColor2Direction = nDirection;
        Invalidate();
    }
}

DString Control::GetBkColor2Direction() const
{
    DString strBkColor2Direction = _T("1");
    if (m_pColorData != nullptr) {
        if (m_pColorData->m_nBkColor2Direction == 2) {
            strBkColor2Direction = _T("2");
        }
        else if (m_pColorData->m_nBkColor2Direction == 3) {
            strBkColor2Direction = _T("3");
        }
        else if (m_pColorData->m_nBkColor2Direction == 4) {
            strBkColor2Direction = _T("4");
        }
    }
    return strBkColor2Direction;
}

int8_t Control::GetColor2Direction(const UiString& bkColor2Direction) const
{
    int8_t nColor2Direction = 1;
    //渐变背景色
    if (bkColor2Direction == _T("2")) {
        nColor2Direction = 2;
    }
    else if (bkColor2Direction == _T("3")) {
        nColor2Direction = 3;
    }
    else if (bkColor2Direction == _T("4")) {
        nColor2Direction = 4;
    }
    return nColor2Direction;
}

DString Control::GetForeColor() const
{
    return (m_pColorData != nullptr) ? m_pColorData->m_strForeColor.c_str() : DString();
}

void Control::SetForeColor(const DString& strColor)
{
    ASSERT(strColor.empty() || HasUiColor(strColor));
    if (m_pColorData == nullptr) {
        m_pColorData = std::make_unique<TColorData>();
    }
    if (m_pColorData->m_strForeColor == strColor) {
        return;
    }
    m_pColorData->m_strForeColor = strColor;
    Invalidate();
}

void Control::SetForeColor(const UiColor& color)
{
    if (color.IsEmpty()) {
        SetForeColor(_T(""));
    }
    else {
        SetForeColor(GetColorString(color));
    }
}

DString Control::GetStateColor(ControlStateType stateType) const
{
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        return pColorMap->GetStateColor(stateType);
    }
    return DString();
}

UiMargin Control::GetStateColorMargin(ControlStateType stateType) const
{
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        return pColorMap->GetStateColorMargin(stateType);
    }
    return UiMargin();
}

UiSize Control::GetStateColorRound(ControlStateType stateType) const
{
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        return pColorMap->GetStateColorRound(stateType);
    }
    return UiSize();
}

void Control::SetStateColor(ControlStateType stateType, const DString& strColor)
{
    ASSERT(strColor.empty() || HasUiColor(strColor));
    StateColorMap2* pColorMap = GetStateColorMap();
    if ((pColorMap != nullptr) && (pColorMap->GetStateColor(stateType) == strColor)) {
        return;
    }
    CheckStateColorMap().SetStateColor(stateType, strColor);
    if (stateType == kControlStateHovered) {
        SetFadeHovered(true);
    }
    Invalidate();
}

void Control::SetStateColorMargin(ControlStateType stateType, UiMargin colorMargin, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        Dpi().ScaleMargin(colorMargin);
    }
    StateColorMap2* pColorMap = GetStateColorMap();
    if ((pColorMap != nullptr) && pColorMap->GetStateColorMargin(stateType).Equals(colorMargin)) {
        return;
    }
    CheckStateColorMap().SetStateColorMargin(stateType, colorMargin);
    if (stateType == kControlStateHovered) {
        SetFadeHovered(true);
    }
    Invalidate();
}

void Control::SetStateColorRound(ControlStateType stateType, UiSize colorRound, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        Dpi().ScaleSize(colorRound);
    }
    StateColorMap2* pColorMap = GetStateColorMap();
    if ((pColorMap != nullptr) && pColorMap->GetStateColorRound(stateType).Equals(colorRound)) {
        return;
    }
    CheckStateColorMap().SetStateColorRound(stateType, colorRound);
    if (stateType == kControlStateHovered) {
        SetFadeHovered(true);
    }
    Invalidate();
}

void Control::SetStateColorMinWidth(float fMinWidth)
{
    CheckStateColorMap().SetStateColorMinWidth(fMinWidth);
    Invalidate();
}

void Control::SetStateColorMinHeight(float fMinHeight)
{
    CheckStateColorMap().SetStateColorMinHeight(fMinHeight);
    Invalidate();
}

float Control::GetStateColorMinWidth() const
{
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        return pColorMap->GetStateColorMinWidth();
    }
    return 0.0f;
}

float Control::GetStateColorMinHeight() const
{
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        return pColorMap->GetStateColorMinHeight();
    }
    return 0.0f;
}

DString Control::GetBkImage() const
{
    if (m_pBkImage != nullptr) {
        return m_pBkImage->GetImageString();
    }
    return DString();
}

std::string Control::GetUTF8BkImage() const
{
    std::string strOut = StringConvert::TToUTF8(GetBkImage());
    return strOut;
}

void Control::SetBkImage(const DString& strImage)
{
    if (!strImage.empty()) {
        if (m_pBkImage == nullptr) {
            m_pBkImage = std::make_unique<Image>();
            m_pBkImage->SetControl(this);
        }
    }
    bool bChanged = false;
    if (m_pBkImage != nullptr) {
        if (m_pBkImage->GetImageString() != strImage) {
            bChanged = true;
            if (!strImage.empty()) {
                m_pBkImage->SetImageString(strImage, Dpi());
            }
            else {
                m_pBkImage.reset();
            }
        }
    }
    if (bChanged) {
        RelayoutOrRedraw();
    }
}

void Control::SetUTF8BkImage(const std::string& strImage)
{
    DString strOut = StringConvert::UTF8ToT(strImage);
    SetBkImage(strOut);
}

bool Control::SetLoadingAttribute(const DString& loadingAttribute)
{
    bool bRet = false;
    if (!loadingAttribute.empty()) {
        if (m_pOtherData == nullptr) {
            m_pOtherData = std::make_unique<TOtherData>();
        }
        if (m_pOtherData->m_pLoading == nullptr) {
            m_pOtherData->m_pLoading = std::make_unique<ControlLoading>(this);
        }
        else {
            if (m_pOtherData->m_pLoading->IsLoading()) {
                m_pOtherData->m_pLoading->StopLoading();
            }
        }
        bRet = m_pOtherData->m_pLoading->SetLoadingAttribute(loadingAttribute);
        if (!bRet) {
            m_pOtherData->m_pLoading.reset();
        }
    }
    else {
        bRet = true;
        if (m_pOtherData != nullptr) {
            m_pOtherData->m_pLoading.reset();
        }       
    }
    return bRet;
}

bool Control::StartLoading(int32_t nIntervalMs, int32_t nMaxCount)
{
    bool bRet = false;
    ASSERT((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr));
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr)) {
        bRet = m_pOtherData->m_pLoading->StartLoading(nIntervalMs, nMaxCount);
    }
    if (bRet) {
        SetEnabled(false);
        ASSERT(GetLoadingUiRootBox() != nullptr);
    }
    return bRet;
}

void Control::StopLoading()
{
    bool bLoading = IsLoading();
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr)) {
        m_pOtherData->m_pLoading->StopLoading();
    }
    if (bLoading) {
        //仅恢复因开始loading而被禁用的控件状态
        SetEnabled(true);
    }
}

bool Control::IsLoading() const
{
    bool bRet = false;
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr)) {
        bRet = m_pOtherData->m_pLoading->IsLoading();
    }
    return bRet;
}

Box* Control::GetLoadingUiRootBox() const
{
    Box* pLoadingUiRootBox = nullptr;
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr)) {
        pLoadingUiRootBox = m_pOtherData->m_pLoading->GetLoadingUiRootBox();
    }
    return pLoadingUiRootBox;
}

bool Control::HasStateImages(void) const
{
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        return pImageMap->HasStateImages();
    }
    return false;
}

bool Control::HasStateImage(StateImageType stateImageType) const
{
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        return pImageMap->HasStateImage(stateImageType);
    }
    return false;
}

DString Control::GetStateImage(StateImageType imageType, ControlStateType stateType) const
{
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        return pImageMap->GetImageString(imageType, stateType);
    }
    return DString();
}

void Control::SetStateImage(StateImageType imageType, ControlStateType stateType, const DString& strImage)
{
    CheckStateImageMap().SetImageString(imageType, stateType, strImage, Dpi());
}

bool Control::PaintStateImage(IRender* pRender, StateImageType stateImageType, 
                              ControlStateType stateType, 
                              const DString& sImageModify,
                              UiRect* pDestRect)
{
    //非激活状态图片优先，未配置时回退到激活状态的图片
    if (!IsWindowActive()) {
        const TInactiveState* pInactiveState = GetInactiveState();
        if ((pInactiveState != nullptr) && (pInactiveState->m_pStateImages != nullptr)) {
            StateImageMap* pInactiveImageMap = pInactiveState->m_pStateImages.get();
            if (pInactiveImageMap->PaintStateImage(pRender, stateImageType, stateType, sImageModify, pDestRect)) {
                return true;
            }
            if ((stateType != kControlStateNormal) &&
                pInactiveImageMap->PaintStateImage(pRender, stateImageType, kControlStateNormal, sImageModify, pDestRect)) {
                return true;
            }
        }
    }

    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        return pImageMap->PaintStateImage(pRender, stateImageType, stateType, sImageModify, pDestRect);
    }
    return false;
}

UiSize Control::GetStateImageSize(StateImageType imageType, ControlStateType stateType)
{
    Image* pImage = nullptr;
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        pImage = pImageMap->GetStateImage(imageType, stateType);
    }
    UiSize imageSize;
    if (pImage != nullptr) {
        LoadImageInfo(*pImage);
        std::shared_ptr<ImageInfo> imageInfo = pImage->GetImageInfo();
        if (imageInfo != nullptr) {
            imageSize.cx = imageInfo->GetWidth();
            imageSize.cy = imageInfo->GetHeight();
        }
    }
    return imageSize;
}

Image* Control::GetStateImageData(StateImageType imageType, ControlStateType stateType) const
{
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        return pImageMap->GetStateImage(imageType, stateType);
    }
    return nullptr;
}

void Control::ClearStateImages()
{
    if (m_pStateData != nullptr) {
        m_pStateData->m_pImageMap.reset();
    }
    RelayoutOrRedraw();
}

DString Control::GetStateImage(ControlStateType stateType) const
{
    return GetStateImage(kStateImageBk, stateType);
}

void Control::SetStateImage(ControlStateType stateType, const DString& strImage)
{
    if (stateType == kControlStateHovered) {
        SetFadeHovered(true);
    }
    SetStateImage(kStateImageBk, stateType, strImage);
    RelayoutOrRedraw();
}

DString Control::GetForeStateImage(ControlStateType stateType) const
{
    return GetStateImage(kStateImageFore, stateType);
}

void Control::SetForeStateImage(ControlStateType stateType, const DString& strImage)
{
    if (stateType == kControlStateHovered) {
        SetFadeHovered(true);
    }
    SetStateImage(kStateImageFore, stateType, strImage);
    Invalidate();
}

bool Control::AdjustStateImagesMarginLeft(int32_t leftOffset, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        Dpi().ScaleInt(leftOffset);
    }
    if (leftOffset == 0) {
        return false;
    }
    std::vector<Image*> allImages;
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        pImageMap->GetAllImages(allImages);
    }
    bool bSetOk = false;
    UiMargin rcMargin;
    for (Image* pImage : allImages) {
        if (pImage == nullptr) {
            continue;
        }
        rcMargin = pImage->GetImageMargin(Dpi());
        rcMargin.left += leftOffset;
        if (rcMargin.left < 0) {
            rcMargin.left = 0;
        }
        if (!pImage->GetImageMargin(Dpi()).Equals(rcMargin)) {
            pImage->SetImageMargin(rcMargin, false, Dpi());
            bSetOk = true;
        }
    }
    if (bSetOk) {
        Invalidate();
    }
    return bSetOk;
}

UiMargin Control::GetBkImageMargin() const
{
    UiMargin rcMargin;
    if (m_pBkImage != nullptr) {
        rcMargin = m_pBkImage->GetImageMargin(Dpi());
    }
    return rcMargin;
}

bool Control::SetBkImageMargin(UiMargin rcMargin, bool bNeedDpiScale)
{
    bool bSetOk = false;
    if (m_pBkImage != nullptr) {
        if (bNeedDpiScale) {
            Dpi().ScaleMargin(rcMargin);
        }
        if (!m_pBkImage->GetImageMargin(Dpi()).Equals(rcMargin)) {
            m_pBkImage->SetImageMargin(rcMargin, false, Dpi());
            bSetOk = true;
            Invalidate();
        }        
    }
    return bSetOk;
}

bool Control::IsBkImagePaintEnabled() const
{
    if (m_pBkImage != nullptr) {
        return m_pBkImage->IsImagePaintEnabled();
    }
    return true;
}

void Control::SetBkImagePaintEnabled(bool bEnable)
{
    if (m_pBkImage != nullptr) {
        bool isChange = m_pBkImage->IsImagePaintEnabled() != bEnable;        
        if (isChange) {
            m_pBkImage->SetImagePaintEnabled(bEnable);
            Invalidate();
        }
    }
}

DString Control::GetBkImagePath() const
{
    if (m_pBkImage != nullptr) {
        return m_pBkImage->GetImagePath();
    }
    return DString();
}

UiSize Control::GetBkImageSize() const
{
    UiSize imageSize;
    if (m_pBkImage != nullptr) {
        LoadImageInfo(*m_pBkImage);
        std::shared_ptr<ImageInfo> imageInfo = m_pBkImage->GetImageInfo();
        if (imageInfo != nullptr) {
            imageSize.cx = imageInfo->GetWidth();
            imageSize.cy = imageInfo->GetHeight();
        }
    }
    return imageSize;
}

ControlStateType Control::GetState() const
{
    return static_cast<ControlStateType>(m_controlState);
}

void Control::SetState(ControlStateType controlState)
{
    if ((controlState < kControlStateNormal) || (controlState >= kControlStateCount)) {
        //容错：状态值越界时直接忽略，避免后续按状态值索引时越界访问
        ASSERT(!"Control::SetState: invalid controlState!");
        return;
    }
    const uint8_t nOldHoveredAlpha = m_nHoveredAlpha;
    if (controlState == kControlStateNormal) {
        m_nHoveredAlpha = 0;
    }
    else if (controlState == kControlStateHovered) {
        m_nHoveredAlpha = 255;
    }
    if (GetState() == controlState) {
        //状态未变化时，只有HoveredAlpha发生变化才需要重绘（PrivateSetState内部会重绘）
        if (nOldHoveredAlpha != m_nHoveredAlpha) {
            Invalidate();
        }
        return;
    }
    PrivateSetState(controlState);
}

void Control::PrivateSetState(ControlStateType controlState)
{
    if (GetState() != controlState) {
        ControlStateType oldState = GetState();
        m_controlState = TruncateToInt8(controlState);
        SendEvent(kEventStateChanged, controlState, oldState);
        Invalidate();
    }
}

bool Control::IsHoveredState() const
{
    return (GetState() == kControlStateHovered) ? true : false;
}

DString Control::GetBorderColor(ControlStateType stateType) const
{
    DString borderColor;
    if ((m_pBorderData != nullptr) && (m_pBorderData->m_pBorderColorMap != nullptr)) {
        borderColor = m_pBorderData->m_pBorderColorMap->GetStateColor(stateType);
    }
    return borderColor;
}

void Control::SetBorderColor(const DString& strBorderColor)
{
    SetBorderColor(kControlStateNormal, strBorderColor);
    SetBorderColor(kControlStateHovered, strBorderColor);
    SetBorderColor(kControlStatePressed, strBorderColor);
    SetBorderColor(kControlStateDisabled, strBorderColor);
}

void Control::SetBorderColor(ControlStateType stateType, const DString& strBorderColor)
{
    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_pBorderColorMap == nullptr) {
        m_pBorderData->m_pBorderColorMap = std::make_unique<StateColorMap>(this);
    }
    if (GetBorderColor(stateType) != strBorderColor) {
        m_pBorderData->m_pBorderColorMap->SetStateColor(stateType, strBorderColor);
        Invalidate();
    }
}

void Control::SetFocusedBorderColor(const DString& strBorderColor)
{
    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_focusedBorderColor != strBorderColor) {
        m_pBorderData->m_focusedBorderColor = strBorderColor;
        Invalidate();
    }
}

DString Control::GetFocusedBorderColor() const
{
    if (m_pBorderData != nullptr) {
        return m_pBorderData->m_focusedBorderColor.c_str();
    }
    return DString();
}

void Control::SetBorderSize(UiRectF rc, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        rc.left = Dpi().GetScaleFloat(rc.left);
        rc.top = Dpi().GetScaleFloat(rc.top);
        rc.right = Dpi().GetScaleFloat(rc.right);
        rc.bottom = Dpi().GetScaleFloat(rc.bottom);
    }
    rc.left = std::max(rc.left, 0.0f);
    rc.top = std::max(rc.top, 0.0f);
    rc.right = std::max(rc.right, 0.0f);
    rc.bottom = std::max(rc.bottom, 0.0f);

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_rcBorderSize != rc) {
        m_pBorderData->m_rcBorderSize = rc;
        Invalidate();
    }    
}

UiRectF Control::GetBorderSize() const
{
    return (m_pBorderData != nullptr) ? m_pBorderData->m_rcBorderSize : UiRectF();
}

float Control::GetLeftBorderSize() const
{
    return (m_pBorderData != nullptr) ? m_pBorderData->m_rcBorderSize.left : 0.0f;
}

void Control::SetLeftBorderSize(float fSize, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        fSize = Dpi().GetScaleFloat(fSize);
    }

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_rcBorderSize.left != fSize) {
        m_pBorderData->m_rcBorderSize.left = fSize;
        Invalidate();
    }    
}

float Control::GetTopBorderSize() const
{
    return (m_pBorderData != nullptr) ? m_pBorderData->m_rcBorderSize.top : 0.0f;
}

void Control::SetTopBorderSize(float fSize, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        fSize = Dpi().GetScaleFloat(fSize);
    }

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_rcBorderSize.top != fSize) {
        m_pBorderData->m_rcBorderSize.top = fSize;
        Invalidate();
    }
}

float Control::GetRightBorderSize() const
{
    return (m_pBorderData != nullptr) ? m_pBorderData->m_rcBorderSize.right : 0.0f;
}

void Control::SetRightBorderSize(float fSize, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        fSize = Dpi().GetScaleFloat(fSize);
    }

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_rcBorderSize.right != fSize) {
        m_pBorderData->m_rcBorderSize.right = fSize;
        Invalidate();
    }    
}

float Control::GetBottomBorderSize() const
{
    return  (m_pBorderData != nullptr) ? m_pBorderData->m_rcBorderSize.bottom : 0.0f;
}

void Control::SetBottomBorderSize(float fSize, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        fSize = Dpi().GetScaleFloat(fSize);
    }

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_rcBorderSize.bottom != fSize) {
        m_pBorderData->m_rcBorderSize.bottom = fSize;
        Invalidate();
    }    
}

void Control::SetBorderDashStyle(int8_t borderDashStyle)
{
    IPen::DashStyle dashStyle = IPen::kDashStyleSolid;
    if (borderDashStyle == IPen::kDashStyleDash) {
        dashStyle = IPen::kDashStyleDash;
    }
    else if (borderDashStyle == IPen::kDashStyleDot) {
        dashStyle = IPen::kDashStyleDot;
    }
    else if (borderDashStyle == IPen::kDashStyleDashDot) {
        dashStyle = IPen::kDashStyleDashDot;
    }
    else if (borderDashStyle == IPen::kDashStyleDashDotDot) {
        dashStyle = IPen::kDashStyleDashDotDot;
    }

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    if (m_pBorderData->m_borderDashStyle != dashStyle) {
        m_pBorderData->m_borderDashStyle = (int8_t)dashStyle;
        Invalidate();
    }
}

int8_t Control::GetBorderDashStyle() const
{
    if (m_pBorderData != nullptr) {
        return m_pBorderData->m_borderDashStyle;
    }
    return 0;
}

void Control::SetBordersOnTop(bool bBordersOnTop)
{
    if (m_bBordersOnTop != bBordersOnTop) {
        m_bBordersOnTop = bBordersOnTop;
        Invalidate();
    }
}

bool Control::IsBordersOnTop() const
{
    return m_bBordersOnTop;
}

bool Control::GetBorderRound(float& fRoundWidth, float& fRoundHeight) const
{
    fRoundWidth = 0.0f;
    fRoundHeight = 0.0f;
    if (HasBorderRound() && (m_pBorderData != nullptr)) {
        fRoundWidth = Dpi().GetScaleFloat(m_pBorderData->m_borderRound.cx);
        fRoundHeight = Dpi().GetScaleFloat(m_pBorderData->m_borderRound.cy);
        return true;
    }
    return false;
}

bool Control::HasBorderRound() const
{
    return (m_pBorderData != nullptr) && (m_pBorderData->m_borderRound.cx > 0) && (m_pBorderData->m_borderRound.cy > 0);
}

void Control::SetBorderRound(UiSize borderRound)
{
    int32_t cx = borderRound.cx;
    int32_t cy = borderRound.cy;
    ASSERT(cx >= 0);
    ASSERT(cy >= 0);
    if ((cx < 0) || (cy < 0)) {
        return;
    }
    //两个参数要么同时等于0，要么同时大于0，否则参数无效
    ASSERT(((cx > 0) && (cy > 0)) || ((cx == 0) && (cy == 0)));
    if (cx == 0) {
        if (cy != 0) {
            return;
        }
    }
    else {
        if (cy == 0) {
            return;
        }
    }

    if (m_pBorderData == nullptr) {
        m_pBorderData = std::make_unique<TBorderData>();
    }
    UiSize16& borderRoundData = m_pBorderData->m_borderRound;
    if ((borderRoundData.cx != borderRound.cx) || (borderRoundData.cy != borderRound.cy)) {
        borderRoundData.cx = ui::TruncateToInt16(borderRound.cx);
        borderRoundData.cy = ui::TruncateToInt16(borderRound.cy);
        Invalidate();
    }
}

void Control::SetBoxShadow(const DString& strShadow)
{
    if (strShadow.empty()) {
        return;
    }
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    if (m_pOtherData->m_pBoxShadow == nullptr) {
        m_pOtherData->m_pBoxShadow = std::make_unique<BoxShadow>(this);
    }
    m_pOtherData->m_pBoxShadow->SetBoxShadowString(strShadow);
}

CursorType Control::GetCursorType() const
{
    return m_cursorType;
}

void Control::SetCursorType(CursorType cursorType)
{
    m_cursorType = cursorType;
}

DString Control::GetToolTipText() const
{
    DString strText;
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pTooltip != nullptr)) {
        strText = m_pOtherData->m_pTooltip->m_sToolTipText.c_str();
        if (strText.empty() && !m_pOtherData->m_pTooltip->m_sToolTipTextId.empty()) {
            strText = GlobalManager::Instance().Lang().GetStringByID(m_pOtherData->m_pTooltip->m_sToolTipTextId.c_str());
        }
    }
    return strText;
}

std::string Control::GetUTF8ToolTipText() const
{
    std::string strOut = StringConvert::TToUTF8(GetToolTipText());
    return strOut;
}

void Control::SetToolTipText(const DString& strText)
{
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    if (m_pOtherData->m_pTooltip == nullptr) {
        m_pOtherData->m_pTooltip = std::make_unique<TTooltipData>(Dpi().GetScaleInt(TTooltipData::kDefaultWidth));
    }
    if (strText != m_pOtherData->m_pTooltip->m_sToolTipText) {
        DString strTemp(strText);
        StringUtil::ReplaceAll(_T("<n>"), _T("\r\n"), strTemp);
        m_pOtherData->m_pTooltip->m_sToolTipText = strTemp;
        Invalidate();

        if (GetWindow() != nullptr) {
            Control* pHover = GetWindow()->GetHoverControl();
            if (pHover == this) {
                //更新ToolTip的显示
                GetWindow()->UpdateToolTip();
            }
        }
    }    
}

void Control::SetUTF8ToolTipText(const std::string& strText)
{
    DString strOut = StringConvert::UTF8ToT(strText);
    SetToolTipText(strOut);
}

void Control::SetToolTipTextId(const DString& strTextId)
{
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    if (m_pOtherData->m_pTooltip == nullptr) {
        m_pOtherData->m_pTooltip = std::make_unique<TTooltipData>(Dpi().GetScaleInt(TTooltipData::kDefaultWidth));
    }

    if (m_pOtherData->m_pTooltip->m_sToolTipTextId != strTextId) {
        m_pOtherData->m_pTooltip->m_sToolTipTextId = strTextId;
        Invalidate();

        if (GetWindow() != nullptr) {
            Control* pHover = GetWindow()->GetHoverControl();
            if (pHover == this) {
                //更新ToolTip的显示
                GetWindow()->UpdateToolTip();
            }
        }
    }
}

void Control::SetUTF8ToolTipTextId(const std::string& strTextId)
{
    DString strOut = StringConvert::UTF8ToT(strTextId);
    SetToolTipTextId(strOut);
}

void Control::SetToolTipWidth(int32_t nWidth, bool bNeedDpiScale)
{
    if (nWidth < 0) {
        nWidth = 0;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(nWidth);
    }
    if ((nWidth == 0) && ((m_pOtherData == nullptr) || (m_pOtherData->m_pTooltip == nullptr))) {
        //没有ToolTip数据且宽度为默认值(0)时，不需要创建数据块
        return;
    }
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pTooltip != nullptr) &&
        (m_pOtherData->m_pTooltip->m_nTooltipWidth == nWidth)) {
        //值未变化，无需处理
        return;
    }
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    if (m_pOtherData->m_pTooltip == nullptr) {
        m_pOtherData->m_pTooltip = std::make_unique<TTooltipData>(nWidth);
    }
    m_pOtherData->m_pTooltip->m_nTooltipWidth = nWidth;
}

int32_t Control::GetToolTipWidth(void) const
{
    int32_t nTooltipWidth = 0;
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pTooltip != nullptr)) {
        nTooltipWidth = m_pOtherData->m_pTooltip->m_nTooltipWidth;
    }
    return nTooltipWidth;
}

void Control::SetContextMenuUsed(bool bMenuUsed)
{
    m_bContextMenuUsed = bMenuUsed;
}

constexpr EventCallbackID kPopupMenuEventCallbackID = 0xFFFFFFFF;

bool Control::AttachPopupMenu(const DString& menuXml,
                              const ContextMenuActionEvent& actionCallback,
                              const ContextMenuCreatingEvent& creatingCallback)
{
    if (menuXml.empty()) {
        return false;
    }
    //如果已经注册，则注销，以最后一次注册为准(覆盖)
    if (HasEventByID(kPopupMenuEventCallbackID)) {
        DetachPopupMenu();
    }

    //保存菜单绑定配置(重复调用时，直接覆盖之前的配置)
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    if (m_pOtherData->m_pContextMenuData == nullptr) {
        m_pOtherData->m_pContextMenuData = std::make_unique<TContextMenuData>();
    }
    TContextMenuData& contextMenuData = *m_pOtherData->m_pContextMenuData;
    contextMenuData.m_menuXml = menuXml;
    contextMenuData.m_actionCallback = actionCallback;
    contextMenuData.m_creatingCallback = creatingCallback;

    //注册上下文菜单事件的处理函数(幂等：已注册过则不重复注册，避免叠加)
    if (!HasEventByID(kPopupMenuEventCallbackID)) {
        AttachEvent(kEventContextMenu, [this](const EventArgs& args) {
            return OnContextMenuEvent(args);
            }, kPopupMenuEventCallbackID);
    }
    return true;
}

void Control::DetachPopupMenu()
{
    //释放菜单绑定配置
    if (m_pOtherData != nullptr) {
        m_pOtherData->m_pContextMenuData.reset();
    }
    //注销本接口注册的上下文菜单事件处理函数(不影响通过AttachContextMenu注册的其他回调)
    DetachEventByID(kEventContextMenu, kPopupMenuEventCallbackID);

    //如果已经没有任何上下文菜单事件回调，则清除标记，避免右键继续派发事件到本控件
    if (!HasEvent(kEventContextMenu) && !HasEvent(kEventAll)) {
        SetContextMenuUsed(false);
    }
}

bool Control::OnContextMenuEvent(const EventArgs& args)
{
    if ((m_pOtherData == nullptr) || (m_pOtherData->m_pContextMenuData == nullptr)) {
        return true;
    }
    TContextMenuData& contextMenuData = *m_pOtherData->m_pContextMenuData;
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return true;
    }

    //计算菜单弹出的屏幕坐标
    UiPoint point = args.ptMouse;
    if ((point.x == -1) && (point.y == -1)) {
        //按Shift+F10键时，由系统产生上下文菜单，此时没有鼠标点击坐标，则以控件的右下角为准
        UiRect rc = GetRect();
        point.x = rc.left;
        point.y = rc.bottom;
    }
    ClientToScreen(point);

    //创建菜单，并关联当前控件(菜单弹出时，使当前控件保持按下状态)
    Menu* pMenu = new Menu(pWindow, this);
    //菜单资源与窗口使用相同的资源路径
    pMenu->SetSkinFolder(pWindow->GetResourcePath().ToString());

    //菜单项被激活后的回调函数(菜单关闭后，通知应用层)
    if (contextMenuData.m_actionCallback != nullptr) {
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        ContextMenuActionEvent actionCallback = contextMenuData.m_actionCallback;
        pMenu->AttachMenuItemActivated([weakFlag, actionCallback](const DString& /*menuName*/, int32_t /*nMenuLevel*/,
                                                                  const DString& itemName, size_t nItemIndex) {
            if (!weakFlag.expired() && (actionCallback != nullptr)) {
                actionCallback(itemName, nItemIndex);
            }
        });
    }

    //弹出菜单
    pMenu->ShowMenu(contextMenuData.m_menuXml.c_str(), point);

    //菜单弹出后的回调函数，用于动态调整菜单内容
    if (contextMenuData.m_creatingCallback != nullptr) {
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        if (!weakFlag.expired()) {
            contextMenuData.m_creatingCallback(pMenu, this);
        }
    }
    return true;
}

DString Control::GetDataID() const
{
    if (m_pOtherData != nullptr) {
        return m_pOtherData->m_sDataID.c_str();
    }
    return DString();
}

std::string Control::GetUTF8DataID() const
{
    std::string strOut = StringConvert::TToUTF8(GetDataID());
    return strOut;
}

void Control::SetDataID(const DString& strText)
{
    if (strText.empty()) {
        if (m_pOtherData != nullptr) {
            m_pOtherData->m_sDataID.clear();
        }
        return;
    }
    if (m_pOtherData == nullptr) {
        m_pOtherData = std::make_unique<TOtherData>();
    }
    m_pOtherData->m_sDataID = strText;
}

void Control::SetUTF8DataID(const std::string& strText)
{
    SetDataID(StringConvert::UTF8ToT(strText));
}

void Control::SetUserDataID(size_t dataID)
{
    m_uUserDataID = dataID;
}

size_t Control::GetUserDataID() const
{
    return m_uUserDataID;
}

void Control::SetFadeVisible(bool bVisible)
{
    //动画形式显示或者隐藏控件
    if (!GlobalManager::Instance().IsAnimationEnabled()) {
        // 动画功能关闭
        SetVisible(bVisible);
    }
    else {
        // 动画功能开启
        if (bVisible) {
            GetAnimationManager().Appear();
        }
        else {
            GetAnimationManager().Disappear();
        }
    }
}

void Control::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    const bool bVisible = IsVisible();
    if (!bVisible) {
        // 确保本控件不再是焦点控件
        EnsureNoFocus();

        // 暂停本控件的动画播放
        PauseImageAnimation();
    }
    if (bChanged) {
        // 让父容器重现布局
        ArrangeAncestor();

        // 最后，触发可见状态变化事件，通知应用层
        WPARAM wParam = bVisible ? 1 : 0;
        SendEvent(kEventVisibleChanged, wParam);
    }
}

void Control::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    if (IsEnabled()) {
        PrivateSetState(kControlStateNormal);
        m_nHoveredAlpha = 0;
    }
    else {
        PrivateSetState(kControlStateDisabled);
    }

    if (!IsEnabled()) {
        //停止动画
        PauseImageAnimation();

        //取消当前控件的焦点状态
        Window* pWindow = GetWindow();
        if ((pWindow != nullptr) && (pWindow->GetFocusControl() == this)) {
            std::weak_ptr<WeakFlag> controlFlag = GetWeakFlag();
            pWindow->SetFocusControl(nullptr);
            if (controlFlag.expired()) {
                return;
            }
        }
    }
    if (bChanged) {
        Invalidate();
    }    
}

bool Control::IsFocused() const
{
    Window* pWindow = GetWindow();
    return ((pWindow != nullptr) && (pWindow->GetFocusControl() == this) );
}

void Control::SetFocus()
{
    if (m_bNoFocus) {
        return;
    }
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        pWindow->SetFocusControl(this);
    }
}

uint32_t Control::GetControlFlags() const
{
    return IsAllowTabStop() ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
}

void Control::SetNoFocus()
{
    m_bNoFocus = true;
    //不获取焦点的控件同时禁止参与TAB键切换，避免TAB焦点停靠到无法获得焦点的控件上
    m_bAllowTabstop = false;
    EnsureNoFocus();
}

void Control::SetShowFocusedRect(bool bShowFocusedRect)
{
    if (m_bShowFocusedRect == bShowFocusedRect) {
        return;
    }
    m_bShowFocusedRect = bShowFocusedRect;
    if (IsFocused()) {
        //属性变化后立即重绘，使焦点框的显示状态马上生效（不需要等下一次其他原因触发的重绘）
        Invalidate();
    }
}

bool Control::IsShowFocusedRect() const
{
    return m_bShowFocusedRect;
}

void Control::SetFocusedRectColor(const DString& focusRectColor)
{
    if (m_pColorData == nullptr) {
        m_pColorData = std::make_unique<TColorData>();
    }
    if (m_pColorData->m_focusedRectColor == focusRectColor) {
        return;
    }
    m_pColorData->m_focusedRectColor = focusRectColor;
    Invalidate();
}

DString Control::GetFocusedRectColor() const
{
    if (m_pColorData != nullptr) {
        return m_pColorData->m_focusedRectColor.c_str();
    }
    return DString();
}

void Control::Activate(const EventArgs* /*pMsg*/)
{
}

bool Control::IsActivatable() const
{
    if (!IsVisible() || !IsEnabled()) {
        return false;
    }
    return true;
}

Control* Control::FindControl(FINDCONTROLPROC Proc, void* pProcData,
                              uint32_t uFlags, const UiPoint& ptMouse,
                              const UiPoint& scrollPos)
{
    if (Proc == nullptr) {
        return nullptr;
    }
    if ((uFlags & UIFIND_VISIBLE) != 0 && !IsVisible()) {
        return nullptr;
    }
    if ((uFlags & UIFIND_ENABLED) != 0 && !IsEnabled()) {
        return nullptr;
    }
    UiPoint pt(ptMouse);
    pt.Offset(scrollPos);
#ifdef _DEBUG
    if (((uFlags & UIFIND_HITTEST) != 0) && ((uFlags & UIFIND_DRAG_DROP) == 0) && (pProcData != nullptr)) {
        if (!IsFloat()) {
            UiPoint ptOrg(*(UiPoint*)pProcData);
            ptOrg.Offset(GetScrollOffsetInScrollBox());
            ASSERT(ptOrg == pt);
        }
    }
#endif // _DEBUG
    if ((uFlags & UIFIND_TOOLTIP) == 0) {
        if ((uFlags & UIFIND_HITTEST) != 0 &&
            (!IsMouseEnabled() || !GetRect().ContainsPt(pt))) {
            return nullptr;
        }
    }
    else {
        if ((uFlags & UIFIND_HITTEST) != 0 && !GetRect().ContainsPt(pt)) {
            return nullptr;
        }
    }
    return Proc(this, pProcData);
}

Control* Control::FindControl(const DString& name)
{
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow != nullptr) {
        return pWindow->FindSubControlByName(this, name);
    }
    return nullptr;
}

UiRect Control::GetPos() const
{
    return BaseClass::GetPos();
}

void Control::SetPos(UiRect rc)
{
    //有很多类似的代码：SetPos(GetPos()), 代表设置位置，并重新绘制
    rc.Validate();
    SetArranged(false);
    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
    bool bPosChanged = (GetRect().Left() != rc.Left()) || (GetRect().Top() != rc.Top());
    bool bSizeChanged = (GetRect().Width() != rc.Width()) || (GetRect().Height() != rc.Height());

    UiRect rcOldRect = GetRect();
    if (rcOldRect.IsEmpty()) {
        rcOldRect = rc;//避免为空
    }
    // 如果存在box-shadow，需要包含它扩展绘制的区域
    rcOldRect = GetBoxShadowExpandedRect(rcOldRect);

    SetRect(rc);
    if (GetWindow() == nullptr) {
        return;
    }
    UiRect rcNewRect = GetRect();
    rcNewRect = GetBoxShadowExpandedRect(rcNewRect);

    UiRect rcInvalidateRect = rcOldRect;
    rcInvalidateRect.Union(rcNewRect);// 旧矩形范围和新矩形范围的合集，均需要标记为脏区域

    bool needInvalidate = true;
    UiRect rcTemp;
    UiRect rcParent;
    UiPoint offset = GetScrollOffsetInScrollBox();
    rcInvalidateRect.Offset(-offset.x, -offset.y);// 转换为窗口内的客户区坐标
    Control* pParent = GetParent();
    while (pParent != nullptr) {
        rcTemp = rcInvalidateRect;
        rcParent = pParent->GetPos();
        rcParent = pParent->GetBoxShadowExpandedRect(rcParent);
        UiPoint offsetParent = pParent->GetScrollOffsetInScrollBox();
        rcParent.Offset(-offsetParent.x, -offsetParent.y);// 转换为窗口内的客户区坐标
        if (!UiRect::Intersect(rcInvalidateRect, rcTemp, rcParent)) {
            needInvalidate = false;
            break;
        }
        pParent = pParent->GetParent();
    }
    if (needInvalidate && (GetWindow() != nullptr)) {
        GetWindow()->Invalidate(rcInvalidateRect);
    }

    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr)) {
        m_pOtherData->m_pLoading->UpdateLoadingPos();
    }
    if (bPosChanged && !weakFlag.expired()) {
        SendEvent(kEventPosChanged);
    }
    if (bSizeChanged && !weakFlag.expired()) {
        SendEvent(kEventSizeChanged);
    }
}

bool Control::PreEstimateSize(UiSize& szAvailable, UiFixedSize& fixedSize, UiEstSize& returnEstSize) const
{
    fixedSize = GetFixedSize();
    if (!fixedSize.cx.IsAuto() && !fixedSize.cy.IsAuto()) {
        //如果宽高都不是auto属性，则直接返回
        returnEstSize = MakeEstSize(fixedSize);
        return false;
    }
    if (fixedSize.cx.IsInt32()) {
        //本控件的宽度为固定值: 设置为实际布局所用的值
        int32_t cx = std::clamp(fixedSize.cx.GetInt32(), GetMinWidth(), GetMaxWidth());
        szAvailable.cx = cx;
    }
    if (fixedSize.cy.IsInt32()) {
        //本控件的高度为固定值: 设置为实际布局所用的值
        int32_t cy = std::clamp(fixedSize.cy.GetInt32(), GetMinHeight(), GetMaxHeight());
        szAvailable.cy = cy;
    }
    szAvailable.Validate();
    if (!IsReEstimateSize(szAvailable)) {
        //使用缓存中的估算结果
        returnEstSize = GetEstimateSize();
        return false;
    }
    return true;
}

UiEstSize Control::EstimateSize(UiSize szAvailable)
{
    UiFixedSize fixedSize;
    UiEstSize returnEstSize;
    if (!PreEstimateSize(szAvailable, fixedSize, returnEstSize)) {
        return returnEstSize;
    }

    //设置估算图片宽高的类型，用于优化性能（有些属性设置后，图片可以延迟加载）
    EstimateImageType estImageType = EstimateImageType::kBoth;
    if (!fixedSize.cx.IsAuto() || !fixedSize.cy.IsAuto()) {
        if (fixedSize.cx.IsAuto()) {
            estImageType = EstimateImageType::kWidthOnly;
        }
        else {
            estImageType = EstimateImageType::kHeightOnly;
        }
    }
    UiSize szControlSize = EstimateControlSize(szAvailable, estImageType);

    //选取图片和文本区域高度和宽度的最大值
    if (fixedSize.cx.IsAuto()) {
        fixedSize.cx.SetInt32(szControlSize.cx);
    }
    if (fixedSize.cy.IsAuto()) {
        fixedSize.cy.SetInt32(szControlSize.cy);
    }
    //保持结果到缓存，避免每次都重新估算
    UiEstSize estSize = MakeEstSize(fixedSize);
    SetEstimateSize(estSize, szAvailable);
    SetReEstimateSize(false);
    return estSize;
}

UiSize Control::EstimateControlSize(UiSize szAvailable, EstimateImageType estImageType)
{
    //估算图片区域大小
    UiSize imageSize = EstimateImage(szAvailable, estImageType);

    //估算文本区域大小, 函数计算时，已经包含了内边距
    UiSize textSize = EstimateText(szAvailable);

    UiSize szControlSize;
    szControlSize.cx = std::max(imageSize.cx, textSize.cx);
    szControlSize.cy = std::max(imageSize.cy, textSize.cy);
    return szControlSize;
}

UiSize Control::EstimateText(UiSize /*szAvailable*/)
{
    return UiSize(0, 0);
}

UiSize Control::EstimateImage(UiSize szAvailable, EstimateImageType estImageType)
{
    UiSize imageSize;
    Image* image = GetEstimateImage();
    uint32_t nImageInfoWidth = 0;
    uint32_t nImageInfoHeight = 0;
    if (image != nullptr) {
        bool bNeedLoadImage = true;//是否需要加载图片
        ImageLoadParam loadParam = image->GetImageLoadParam();        
        loadParam.GetImageFixedSize(nImageInfoWidth, nImageInfoHeight);
        if (estImageType == EstimateImageType::kWidthOnly) {
            if (nImageInfoWidth > 0) {
                bNeedLoadImage = false;
            }
        }
        else if (estImageType == EstimateImageType::kHeightOnly) {
            if (nImageInfoHeight > 0) {
                bNeedLoadImage = false;
            }
        }
        else {
            if ((nImageInfoWidth > 0) && (nImageInfoHeight > 0)) {
                bNeedLoadImage = false;
            }
        }
        //加载图片：需要获取图片的宽和高
        if (bNeedLoadImage) {
            LoadImageInfo(*image);
            std::shared_ptr<ImageInfo> imageInfo = image->GetImageInfo();
            if (imageInfo != nullptr) {
                nImageInfoWidth = imageInfo->GetWidth();
                nImageInfoHeight = imageInfo->GetHeight();
            }
        }
        else {
            if (nImageInfoWidth == 0) {
                nImageInfoWidth = nImageInfoHeight;//冗余设置，实际上不需要宽度
            }
            if (nImageInfoHeight == 0) {
                nImageInfoHeight = nImageInfoWidth;//冗余设置，实际上不需要高度
            }
        }
    }
    //控件自身的内边距
    const UiPadding rcControlPadding = GetControlPadding();

    if ((nImageInfoWidth > 0) && (nImageInfoHeight > 0) && (image != nullptr)) {
        ImageAttribute imageAttribute = image->GetImageAttribute();
        UiRect rcDest;
        bool hasDestAttr = false;
        UiRect rcImageDestRect = imageAttribute.GetImageDestRect(nImageInfoWidth, nImageInfoHeight, Dpi());
        if (ImageAttribute::HasValidImageRect(rcImageDestRect)) {
            //使用配置中指定的目标区域（已按配置做好DPI自适应）：优先作为图片大小的依据
            rcDest = rcImageDestRect;
            if (rcDest.left < 0) {
                rcDest.left = 0;
            }
            if (rcDest.top < 0) {
                rcDest.top = 0;
            }
            hasDestAttr = true;
        }
        UiRect rcSource = imageAttribute.GetImageSourceRect();
        if (imageAttribute.m_bImageDpiScaleEnabled) {
            //该图片支持DPI自适应
            Dpi().ScaleRect(rcSource);
        }        
        if (rcSource.right > (int32_t)nImageInfoWidth) {
            rcSource.right = (int32_t)nImageInfoWidth;
        }
        if (rcSource.bottom > (int32_t)nImageInfoHeight) {
            rcSource.bottom = (int32_t)nImageInfoHeight;
        }

        if (rcDest.Width() > 0) {
            //以0为基点，right为边界
            imageSize.cx = rcDest.right;
        }
        else if (rcSource.Width() > 0) {
            imageSize.cx = rcSource.Width();
        }
        else {
            imageSize.cx = nImageInfoWidth;
        }

        if (rcDest.Height() > 0) {
            //以0为基点，bottom为边界
            imageSize.cy = rcDest.bottom;
        }
        else if (rcSource.Height() > 0) {
            imageSize.cy = rcSource.Height();
        }
        else {
            imageSize.cy = nImageInfoHeight;
        }
        if (!hasDestAttr) {
            //如果没有rcDest属性，则需要增加图片的外边距（图片自身的外边距属性）
            UiMargin rcImageMargin = imageAttribute.GetImageMargin(Dpi());
            imageSize.cx += (rcImageMargin.left + rcImageMargin.right);
            imageSize.cy += (rcImageMargin.top + rcImageMargin.bottom);
        }
        if (imageAttribute.m_bAdaptiveDestRect) {
            //自动适应目标区域（等比例缩放图片）：根据图片大小，调整绘制区域
            const int32_t nImageWidth = rcSource.Width();
            const int32_t nImageHeight = rcSource.Height();
            UiRect rcControlDest = UiRect(0, 0,
                                          szAvailable.cx - rcControlPadding.left - rcControlPadding.right,
                                          szAvailable.cy - rcControlPadding.top - rcControlPadding.bottom);
            rcControlDest.Validate();
            if (rcControlDest.Width() > 0 && rcControlDest.Height() > 0) {
                rcControlDest = ImageAttribute::CalculateAdaptiveRect(nImageWidth, nImageHeight,
                                                                      rcControlDest,
                                                                      imageAttribute.m_hAlign.c_str(),
                                                                      imageAttribute.m_vAlign.c_str());
                imageSize.cx = rcControlDest.Width();
                imageSize.cy = rcControlDest.Height();
            }
        }
    }

    //图片大小，需要附加控件的内边距
    if (imageSize.cx > 0) {
        imageSize.cx += (rcControlPadding.left + rcControlPadding.right);
    }
    if (imageSize.cy > 0) {
        imageSize.cy += (rcControlPadding.top + rcControlPadding.bottom);
    }
    return imageSize;
}

Image* Control::GetEstimateImage()
{
    Image* estimateImage = nullptr;
    if ((m_pBkImage != nullptr) && !m_pBkImage->GetImagePath().empty()) {
        estimateImage = m_pBkImage.get();
    }
    else {
        StateImageMap* pImageMap = GetStateImageMap();
        if (pImageMap != nullptr) {
            estimateImage = pImageMap->GetEstimateImage(kStateImageBk);
            if (estimateImage == nullptr) {
                estimateImage = pImageMap->GetEstimateImage(kStateImageSelectedBk);
            }
        }
    }
    return estimateImage;
}

bool Control::IsPointInWithScrollOffset(const UiPoint& point) const
{
    UiPoint scrollOffset = GetScrollOffsetInScrollBox();
    UiPoint newPoint = point;
    newPoint.Offset(scrollOffset);
    return GetRect().ContainsPt(newPoint);
}

void Control::SendEvent(EventType eventType, WPARAM wParam, LPARAM lParam)
{
    SendEvent(eventType, wParam, lParam, nullptr);
}

void Control::SendEvent(EventType eventType, WPARAM wParam, LPARAM lParam, void* pEventData)
{
    EventArgs msg;
    msg.SetSender(this);
    msg.eventType = eventType;
    msg.vkCode = VirtualKeyCode::kVK_None;
    msg.wParam = wParam;
    msg.lParam = lParam;
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        msg.ptMouse = pWindow->GetLastMousePos();
    }
    msg.modifierKey = 0;
    msg.eventData = 0;
    msg.pEventData = pEventData;

    //派发消息
    SendEventMsg(msg);
}

void Control::SendEvent(EventType eventType, EventArgs msg)
{
    ASSERT((msg.eventType == eventType) || (msg.eventType == EventType::kEventNone));
    msg.eventType = eventType;
    msg.SetSender(this);
    if ((msg.ptMouse.x == 0) && (msg.ptMouse.y == 0)) {
        Window* pWindow = GetWindow();
        if (pWindow != nullptr) {
            msg.ptMouse = pWindow->GetLastMousePos();
        }
    }
    //派发消息
    SendEventMsg(msg);
}

void Control::SendEventMsg(const EventArgs& msg)
{
//#ifdef _DEBUG
//    DString eventType = EventTypeToString(msg.eventType);
//    DString type = GetType();
//    DStringW::value_type buf[256] = {};
//    swprintf_s(buf, _T("Control::SendEventMsg: type=%s, eventType=%s\r\n"), type.c_str(), eventType.c_str());
//    ::OutputDebugStringW(buf);    
//#endif

    bool bRet = true;
    //鼠标的Enter和Leave消息处理走特殊流程，在处理函数自身触发事件
    if (!IsDisabledEvents(msg) && (msg.eventType != kEventMouseEnter) && (msg.eventType != kEventMouseLeave)) {
        bRet = FireAllEvents(msg);
    }
    if(bRet) {
        HandleEvent(msg);
    }
}

bool Control::IsDisabledEvents(const EventArgs& msg) const
{
    if ((msg.eventType > kEventMouseBegin) && (msg.eventType < kEventMouseEnd)) {
        //当前控件禁止接收鼠标消息时，将鼠标相关消息转发给上层处理
        if (!IsEnabled() || !IsMouseEnabled()) {
            return true;
        }
    }
    else if ((msg.eventType > kEventKeyBegin) && (msg.eventType < kEventKeyEnd)) {
        //当前控件禁止接收键盘消息时，将键盘相关消息转发给上层处理
        if (!IsEnabled() || !IsKeyboardEnabled()) {
            return true;
        }
    }
    return false;
}

void Control::HandleEvent(const EventArgs& msg)
{
    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
    if (IsDisabledEvents(msg)) {
        //如果是鼠标键盘消息，并且控件是Disabled的，转发给上层控件
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        return;
    }
    if( msg.eventType == kEventSetCursor ) {
        if (OnSetCursor(msg)) {
            return;
        }        
    }
    else if (msg.eventType == kEventSetFocus) {
        if (OnSetFocus(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventKillFocus) {
        if (OnKillFocus(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventWindowSetFocus) {
        if (OnWindowSetFocus(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventWindowKillFocus) {
        if (OnWindowKillFocus(msg)) {
            return;
        }
    }    
    else if (msg.eventType == kEventCaptureChanged) {
        if (OnCaptureChanged(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventImeSetContext) {
        if (OnImeSetContext(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventImeStartComposition) {
        if (OnImeStartComposition(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventImeComposition) {
        if (OnImeComposition(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventImeEndComposition) {
        if (OnImeEndComposition(msg)) {
            return;
        }
    }
    else if( msg.eventType == kEventMouseEnter ) {
        if (GetWindow() != nullptr) {
            //如果当前Hover控件不是相关控件(当前控件自身、当前控件的子孙控件)，则忽略此消息
            if (!IsControlRelated(this, GetWindow()->GetHoverControl())) {
                return;
            }
        }
        if (MouseEnter(msg)) {
            return;
        }
    }
    else if( msg.eventType == kEventMouseLeave ) {
        if (GetWindow() != nullptr) {
            //如果当前Hover控件是相关控件(当前控件自身、当前控件的子孙控件)，则忽略此消息
            if (IsControlRelated(this, GetWindow()->GetHoverControl())) {
                return;
            }
        }
        if (MouseLeave(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseButtonDown) {
        if (ButtonDown(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseButtonUp) {
        if (ButtonUp(msg)) {
            return;
        }        
    }
    else if (msg.eventType == kEventMouseDoubleClick) {
        if (ButtonDoubleClick(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseRButtonDown) {
        if (RButtonDown(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseRButtonUp) {
        if (RButtonUp(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseRDoubleClick) {
        if (RButtonDoubleClick(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseMButtonDown) {
        if (MButtonDown(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseMButtonUp) {
        if (MButtonUp(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseMDoubleClick) {        
        if (MButtonDoubleClick(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseMove) {        
        if (MouseMove(msg)) {
            return;
        }        
    }
    else if (msg.eventType == kEventMouseHover) {        
        if (MouseHover(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseWheel) {        
        if (MouseWheel(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventContextMenu) {        
        if (MouseMenu(msg)) {
            return;
        }        
    }
    else if (msg.eventType == kEventChar) {        
        if (OnChar(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventKeyDown) {        
        if (OnKeyDown(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventKeyUp) {        
        if (OnKeyUp(msg)) {
            return;
        }
    }
    if (!weakFlag.expired() && (GetParent() != nullptr)) {
        //在父控件这里，会触发BubbledEvent事件派发，并且会在父控件处理此消息
        GetParent()->SendEventMsg(msg);
    }
}

bool Control::CheckEventType(const EventArgs& msg, EventType eventType) const
{
    ASSERT(msg.eventType == eventType);
    if (msg.eventType != eventType) {
        return false;
    }
    if (msg.IsSenderExpired()) {
        return false;
    }
    return true;
}

bool Control::HasHoveredState()
{
    bool bState = false;
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        bState = pColorMap->HasHoveredColor();
    }
    StateImageMap* pImageMap = GetStateImageMap();
    if (!bState && (pImageMap != nullptr)) {
        bState = pImageMap->HasHoveredImage();
    }
    if (!bState && (m_pBorderData != nullptr) && (m_pBorderData->m_pBorderColorMap != nullptr)) {
        bState = m_pBorderData->m_pBorderColorMap->HasHoveredColor();
    }
    return bState;
}

bool Control::MouseEnter(const EventArgs& msg)
{
    //MouseEnter的流程：祖先控件[MouseEnter] -> 父控件[MouseEnter] -> 子控件[MouseEnter]
    if (!CheckEventType(msg, kEventMouseEnter)) {
        return true;
    }
    if(IsEnabled()) {
        if (GetState() == kControlStateNormal) {            
            if (HasHoveredState()) {
                //Hovered状态动画
                AnimationPlayer* pHoveredAnimationPlayer = GetHoveredAnimationPlayer();
                if (pHoveredAnimationPlayer != nullptr) {
                    pHoveredAnimationPlayer->Continue();
                }
            }
            PrivateSetState(kControlStateHovered);
        }
        if (!m_bMouseEnter) {
            m_bMouseEnter = true;

            //触发事件，应用层可以收到该消息的回调事件
            EventArgs newMsg = msg;
            newMsg.SetSender(this);
            FireNormalEvents(newMsg);
        }
    }
    else {
        //恢复状态
        m_bMouseEnter = false;
        if (GetState() == kControlStateHovered) {
            PrivateSetState(kControlStateNormal);
        }
    }
    return false; //返回false时，父控件也会收到MouseEnter事件
}

bool Control::MouseLeave(const EventArgs& msg)
{
    //MouseLeave的流程：子控件[MouseLeave] -> 父控件[MouseLeave] -> 祖先控件[MouseLeave]
    if (!CheckEventType(msg, kEventMouseLeave)) {
        return true;
    }
    if(IsEnabled()) {
        if (GetState() == kControlStateHovered) {
            PrivateSetState(kControlStateNormal);
            if (HasHoveredState()) {
                //Hovered状态动画
                AnimationPlayer* pHoveredAnimationPlayer = GetHoveredAnimationPlayer();
                if (pHoveredAnimationPlayer != nullptr) {
                    pHoveredAnimationPlayer->ReverseContinue();
                }
            }
            Invalidate();
        }
        if (m_bMouseEnter) {
            m_bMouseEnter = false;

            //触发事件，应用层可以收到该消息的回调事件
            EventArgs newMsg = msg;
            newMsg.SetSender(this);
            FireNormalEvents(newMsg);
        }
    }
    else {
        //恢复状态
        m_bMouseEnter = false;
        if (GetState() == kControlStateHovered) {
            PrivateSetState(kControlStateNormal);
            Invalidate();
        }
    }
    return false; //返回false时，父控件也会收到MouseLeave事件
}

bool Control::ButtonDown(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseButtonDown)) {
        return true;
    }
    if( IsEnabled() ) {
        PrivateSetState(kControlStatePressed);
        SetMouseFocused(true);
        Invalidate();
    }
    return true;
}

bool Control::ButtonUp(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseButtonUp)) {
        return true;
    }
    if( IsMouseFocused() ) {
        SetMouseFocused(false);
        //停止Hovered状态动画
        AnimationPlayer* pHoveredAnimationPlayer = GetHoveredAnimationPlayer();
        if (pHoveredAnimationPlayer != nullptr) {
            pHoveredAnimationPlayer->Stop();
        }
        Invalidate();
        if( IsPointInWithScrollOffset(msg.ptMouse) ) {
            PrivateSetState(kControlStateHovered);
            m_nHoveredAlpha = 255;
            Activate(&msg);
        }
        else {
            PrivateSetState(kControlStateNormal);
            m_nHoveredAlpha = 0;
        }
    }
    return true;
}

bool Control::ButtonDoubleClick(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseDoubleClick)) {
        return true;
    }
    return true;
}

bool Control::RButtonDown(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseRButtonDown)) {
        return true;
    }
    if (IsEnabled()) {
        SetMouseFocused(true);
    }
    return true;
}

bool Control::RButtonUp(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseRButtonUp)) {
        return true;
    }
    if (IsMouseFocused()) {
        SetMouseFocused(false);
        if (IsPointInWithScrollOffset(msg.ptMouse)) {
            EventArgs msgData;
            msgData.ptMouse = msg.ptMouse;
            msgData.modifierKey = msg.modifierKey;
            SendEvent(kEventRClick, msgData);
        }
    }
    return true;
}

bool Control::RButtonDoubleClick(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseRDoubleClick)) {
        return true;
    }
    return true;
}

bool Control::MButtonDown(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseMButtonDown)) {
        return true;
    }
    if (IsEnabled()) {
        SetMouseFocused(true);
    }
    return true;
}

bool Control::MButtonUp(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseMButtonUp)) {
        return true;
    }
    if (IsMouseFocused()) {
        SetMouseFocused(false);
    }
    return true;
}

bool Control::MButtonDoubleClick(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseMDoubleClick)) {
        return true;
    }
    return true;
}

bool Control::MouseMove(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseMove)) {
        return true;
    }
    return true;
}

bool Control::MouseHover(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseHover)) {
        return true;
    }
    return true;
}

bool Control::MouseWheel(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventMouseWheel)) {
        return true;
    }

    //默认不处理，交由父控件处理
    //int32_t wheelDelta = msg.eventData;
    return false;
}

bool Control::MouseMenu(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventContextMenu)) {
        return true;
    }

    //按Shif + F10由系统产生上下文菜单, 或者点击右键触发菜单：默认不处理，交由父控件处理
    return false;
}

bool Control::OnChar(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventChar)) {
        return true;
    }

    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnKeyDown(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventKeyDown)) {
        return true;
    }

    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnKeyUp(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventKeyUp)) {
        return true;
    }

    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnSetCursor(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventSetCursor)) {
        return true;
    }
    switch (m_cursorType) {
    case CursorType::kCursorHand:
        {
            if (IsEnabled()) {
                SetCursor(CursorType::kCursorHand);
            }
            else {
                SetCursor(CursorType::kCursorArrow);
            }
        }
        break;
    default:
        SetCursor(m_cursorType);
        break;
    }
    return true;
}

void Control::SetCursor(CursorType cursorType)
{
    GlobalManager::Instance().Cursor().SetCursor(cursorType);
}

bool Control::OnSetFocus(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventSetFocus)) {
        return true;
    }
#if defined (DUILIB_BUILD_FOR_WIN)
    //默认情况下，控件获得焦点时，关闭输入法
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        pWindow->NativeWnd()->SetImeOpenStatus(false);
    }
#endif

    //焦点视觉只由焦点框表达，不再借用鼠标悬浮(Hovered)状态，避免悬浮高亮被键盘焦点错误复用
    Invalidate();
    return true;
}

bool Control::OnKillFocus(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventKillFocus)) {
        return true;
    }
    if (GetState() == kControlStatePressed) {
        //失去焦点时，修复控件状态（如果鼠标按下时，窗口失去焦点，鼠标弹起事件这个控件就收不到了）
        SetMouseFocused(false);
        //停止Hovered状态动画
        AnimationPlayer* pHoveredAnimationPlayer = GetHoveredAnimationPlayer();
        if (pHoveredAnimationPlayer != nullptr) {
            pHoveredAnimationPlayer->Stop();
        }
        SetState(kControlStateNormal);
    }
    Invalidate();
    return true;
}

bool Control::OnWindowSetFocus(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventWindowSetFocus)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnWindowKillFocus(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventWindowKillFocus)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnCaptureChanged(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventCaptureChanged)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnImeSetContext(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventImeSetContext)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnImeStartComposition(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventImeStartComposition)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnImeComposition(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventImeComposition)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::OnImeEndComposition(const EventArgs& msg)
{
    if (!CheckEventType(msg, kEventImeEndComposition)) {
        return true;
    }
    //默认不处理，交由父控件处理
    return false;
}

bool Control::PaintImage(IRender* pRender,
                         Image* pImage,
                         const DString& strModify, int32_t nFade, 
                         IMatrix* pMatrix,
                         const UiRect* pDestRect,
                         UiRect* pPaintedRect) const
{
#if DUILIB_PERFORMANCE_STAT_ENABLED
    //性能统计
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        DString statName = _T("PaintWindow, Control::PaintImage");
        statNameHash = std::hash<DString>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUILIB_PERFORMANCE_STAT_ENABLED

    //注解：strModify参数，目前外部传入的主要是："destscale='false' dest='%d,%d,%d,%d'"
    //                   也有一个类传入了：_T(" corner='%d,%d,%d,%d'")。
    if (pImage == nullptr) {
        //这里可能为空，不需要加断言，为空直接返回
        return false;
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return false;
    }

    Image& duiImage = *pImage;
    if (duiImage.HasImageError()) {
        //图片出现解码错误，不绘制
        if (!duiImage.IsDecodeEventFired()) {
            //重用原图时，此事件需要补充
            FireImageEvent(pImage, pImage->GetImagePath(), false, false, true);
        }        
        return false;
    }

    if (duiImage.GetImagePath().empty()) {
        return false;
    }

    if (!duiImage.GetImageAttribute().m_bPaintEnabled) {
        //该图片禁止绘制，返回
        return false;
    }

    LoadImageInfo(duiImage, true);
    std::shared_ptr<ImageInfo> imageInfo = duiImage.GetImageInfo();
    if (duiImage.GetImageAttribute().IsAssertEnabled()) {
        ASSERT(imageInfo != nullptr);
    }
    if (imageInfo == nullptr) {
        //图片加载失败了
        duiImage.SetImageError(true);
        return false;
    }
    ASSERT((imageInfo->GetWidth() > 0) && (imageInfo->GetHeight() > 0));
    if ((imageInfo->GetWidth() <= 0) || (imageInfo->GetHeight() <= 0)) {
        duiImage.SetImageError(true);
        return false;
    }

//#ifdef _DEBUG
//    if (this->GetBkImagePtr() == &duiImage) {
//        DString log = StringUtil::Printf(_T("BkImage: Width=%d, Height=%d, LoadScale=%d, fScale=%.02f"),
//            imageInfo->GetWidth(), imageInfo->GetHeight(),
//            imageInfo->GetLoadDpiScale(), imageInfo->GetImageSizeScale());
//        const_cast<Control*>(this)->SetToolTipText(log);
//    }
//#endif

    ImageAttribute newImageAttribute = duiImage.GetImageAttribute();
    if (!strModify.empty()) {
        newImageAttribute.ModifyAttribute(strModify, Dpi());
    }
    UiRect rcDest = GetRect();
    rcDest.Deflate(GetControlPadding());//去掉内边距
    if (pDestRect != nullptr) {
        //使用外部传入的矩形区域绘制图片
        rcDest = *pDestRect;
    }
    UiRect rcImageDestRect = newImageAttribute.GetImageDestRect(imageInfo->GetWidth(), imageInfo->GetHeight(), Dpi());
    if (ImageAttribute::HasValidImageRect(rcImageDestRect)) {
        //使用配置中指定的目标区域(已按配置做过DPI自适应)
        rcDest = rcImageDestRect;
        rcDest.Offset(GetRect().left, GetRect().top);
    }

    UiRect rcSource = newImageAttribute.GetImageSourceRect();
    UiRect rcSourceCorners = newImageAttribute.GetImageCorner();
    imageInfo->ScaleImageSourceRect(Dpi(), rcSource, rcSourceCorners);
    
    //运用rcMargin、hAlign、vAlign 三个图片属性
    rcDest.Deflate(newImageAttribute.GetImageMargin(Dpi()));
    rcDest.Validate();
    rcSource.Validate();
    const int32_t nImageWidth = rcSource.Width();
    const int32_t nImageHeight = rcSource.Height();

    bool bAdaptiveDestRect = newImageAttribute.m_bAdaptiveDestRect; //自动适应目标区域（等比例缩放后，按指定对齐方式绘制）
    if (!bAdaptiveDestRect && (!newImageAttribute.m_hAlign.empty() || !newImageAttribute.m_vAlign.empty())) {
        if (!newImageAttribute.m_hAlign.empty() && (nImageWidth > rcDest.Width())) {
            bAdaptiveDestRect = true;
        }
        else if (!newImageAttribute.m_vAlign.empty() && (nImageHeight > rcDest.Height())) {
            bAdaptiveDestRect = true;
        }
    }
    if (bAdaptiveDestRect) {
        //自动适应目标区域（等比例缩放图片）：根据图片大小，调整绘制区域
        rcDest = ImageAttribute::CalculateAdaptiveRect(nImageWidth, nImageHeight,
                                                       rcDest,
                                                       newImageAttribute.m_hAlign.c_str(),
                                                       newImageAttribute.m_vAlign.c_str());
    }
    else {
        //应用对齐方式后，图片将不再拉伸，而是按原大小展示
        if (!newImageAttribute.m_hAlign.empty()) {
            if (newImageAttribute.m_hAlign == _T("left")) {
                rcDest.right = rcDest.left + nImageWidth;
            }
            else if (newImageAttribute.m_hAlign == _T("center")) {
                rcDest.left = rcDest.CenterX() - nImageWidth / 2;
                rcDest.right = rcDest.left + nImageWidth;
            }
            else if (newImageAttribute.m_hAlign == _T("right")) {
                rcDest.left = rcDest.right - nImageWidth;
            }
            else {
                rcDest.right = rcDest.left + nImageWidth;
            }

            if (newImageAttribute.m_vAlign.empty()) {
                rcDest.bottom = rcDest.top + nImageHeight;
            }
        }
        if (!newImageAttribute.m_vAlign.empty()) {
            if (newImageAttribute.m_vAlign == _T("top")) {
                rcDest.bottom = rcDest.top + nImageHeight;
            }
            else if (newImageAttribute.m_vAlign == _T("center")) {
                rcDest.top = rcDest.CenterY() - nImageHeight / 2;
                rcDest.bottom = rcDest.top + nImageHeight;
            }
            else if (newImageAttribute.m_vAlign == _T("bottom")) {
                rcDest.top = rcDest.bottom - nImageHeight;
            }
            else {
                rcDest.bottom = rcDest.top + nImageHeight;
            }

            if (newImageAttribute.m_hAlign.empty()) {
                rcDest.right = rcDest.left + nImageWidth;
            }
        }
    }

    //计算得到的rcDest备份，多帧情况下，会对rcDest修改
    const UiRect rcImageDect = rcDest;
    if (pPaintedRect) {
        //返回绘制的目标区域
        *pPaintedRect = rcImageDect;
    }
    if (rcImageDect.IsEmpty()) {
        //图片的绘制目标区域为空（控件不可见或者尺寸为0，例如被裁剪到可见区域之外），不需要绘制
        return false;
    }
    //设置动画图片的区域
    duiImage.SetDrawDestRect(rcImageDect);

    //获取需要绘制的位图图片    
    std::shared_ptr<IBitmap> pBitmap;

    //图片数据是否正在延迟解码中（多线程解码图片数据）
    bool bDataPending = false;

    //是否遇到图片解码错误
    bool bDecodeError = false;

    if (duiImage.IsMultiFrameImage()) {
        //多帧图片
        AnimationFramePtr pAnimationFrame = duiImage.GetCurrentFrame(rcImageDect, rcSource, rcSourceCorners);
        ASSERT(pAnimationFrame != nullptr);
        if (pAnimationFrame == nullptr) {
            return false;
        }
        if (pAnimationFrame->m_pBitmap != nullptr) {
            pBitmap = pAnimationFrame->m_pBitmap;

            //运用部分参数(rcDest需要等比例缩小)
            const int32_t nDestWidth = rcDest.Width();
            const int32_t nDestHeight = rcDest.Height();
            if (pAnimationFrame->m_nOffsetX != 0) {
                float fImageScaleX = static_cast<float>(pAnimationFrame->m_pBitmap->GetWidth()) / imageInfo->GetWidth();
                float fRectScaleX = static_cast<float>(nDestWidth) / imageInfo->GetWidth();
                rcDest.left += ImageUtil::GetScaledImageOffset(pAnimationFrame->m_nOffsetX, fRectScaleX);
                rcDest.right = rcDest.left + (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nDestWidth, fImageScaleX);
            }
            if (pAnimationFrame->m_nOffsetY != 0) {
                float fImageScaleY = static_cast<float>(pAnimationFrame->m_pBitmap->GetHeight()) / imageInfo->GetHeight();
                float fRectScaleY = static_cast<float>(nDestHeight) / imageInfo->GetHeight();
                rcDest.top += ImageUtil::GetScaledImageOffset(pAnimationFrame->m_nOffsetY, fRectScaleY);
                rcDest.bottom = rcDest.top + (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nDestHeight, fImageScaleY);
            }
        }
        else if (pAnimationFrame->m_bDataPending) {
            //数据尚未准备好（异步解码中），登记延迟绘制，解码完成后重绘
            //注意：是否异步解码取决于共享的图片数据，不能用当前图片的m_bAsyncLoad判断
            ASSERT(pAnimationFrame->m_pBitmap == nullptr);
            bDataPending = true;
        }
        else if (pAnimationFrame->m_bDataError) {
            //遇到图片解码错误
            bDecodeError = true;
        }
        else {
            //其他未知情况，流程有错误
            ASSERT(!"pAnimationFrame->m_pBitmap is invalid!");
        }
    }
    else {
        //单帧图片
        bool bImageStretch = true;//绘制图片时会不会被拉伸
        if (newImageAttribute.IsTiledDraw()) {
            //当设置平铺时，无需拉伸图片
            bImageStretch = false;
        }
        else if (newImageAttribute.m_bWindowShadowMode) {
            //阴影模式：不拉伸，避免四个角变形
            bImageStretch = false;
        }        
        pBitmap = duiImage.GetCurrentBitmap(bImageStretch, rcImageDect, rcSource, rcSourceCorners, &bDecodeError);
        if (pBitmap == nullptr) {
            if (!bDecodeError) {
                //位图为空且没有解码错误，说明异步解码尚未完成，登记延迟绘制，解码完成后重绘
                //注意：是否异步解码取决于共享的图片数据，不能用当前图片的m_bAsyncLoad判断
                bDataPending = true;
            }
        }
    }

    bool bPainted = false;
    if (pBitmap != nullptr) {
        bPainted = true;
        //校验rcSource(多帧的情况下，实际图片与总宽高可能不符，需要进一步校验)
        if ((rcSource.left < 0) || (rcSource.left >= (int32_t)pBitmap->GetWidth())) {
            rcSource.left = 0;
        }
        if ((rcSource.top < 0) || (rcSource.top >= (int32_t)pBitmap->GetHeight())) {
            rcSource.top = 0;
        }
        if ((rcSource.right < 0) || (rcSource.right > (int32_t)pBitmap->GetWidth())) {
            rcSource.right = (int32_t)pBitmap->GetWidth();
        }
        if ((rcSource.bottom < 0) || (rcSource.bottom > (int32_t)pBitmap->GetHeight())) {
            rcSource.bottom = (int32_t)pBitmap->GetHeight();
        }

        //图片透明度属性
        uint8_t iFade = (nFade == DUI_NOSET_VALUE) ? newImageAttribute.m_nAlpha : static_cast<uint8_t>(nFade);
        ImageDrawParam drawParam;
        drawParam.uFade = iFade;
        drawParam.rcImageBorder = UiMargin(rcSourceCorners.left, rcSourceCorners.top,
                                           rcSourceCorners.right, rcSourceCorners.bottom);
        drawParam.pMatrix = pMatrix;
        drawParam.rcPaint = m_rcPaint;

        TiledDrawParam tiledDrawParam;
        if (pMatrix == nullptr) {
            if (newImageAttribute.m_pTiledDrawParam != nullptr) {
                tiledDrawParam = newImageAttribute.GetTiledDrawParam(Dpi());
            }
            drawParam.pTiledDrawParam = newImageAttribute.IsTiledDraw() ? &tiledDrawParam : nullptr;
            drawParam.bWindowShadowMode = newImageAttribute.m_bWindowShadowMode;
        }
        else {
            //矩阵绘制: 对不支持的属性，增加断言，避免出错
            ASSERT(rcSourceCorners.IsZero());
            ASSERT(!newImageAttribute.IsTiledDraw());
        }
        pRender->DrawImage(pBitmap.get(), rcDest, rcSource, drawParam);

        //绘制成功后，从延迟绘制列表中删除
        GlobalManager::Instance().Image().RemoveDelayPaintData(pImage);
    }
    else if (bDataPending) {
        //当前为异步加载图片, 添加到延迟绘制列表        
        Control* pControl = const_cast<Control*>(this);
        DString imageKey = imageInfo->GetImageKey();
        GlobalManager::Instance().Image().AddDelayPaintData(pControl, pImage, imageKey);
    }
    else if (bDecodeError) {
        //遇到图片解码错误
        duiImage.SetImageError(true);
    }
    //按需启动动画
    if (!duiImage.HasImageError()) {
        if (duiImage.IsMultiFrameImage()) {
            duiImage.CheckStartImageAnimation();
        }
    }    
    return bPainted;
}

std::unique_ptr<AutoClip> Control::CreateRectClip(IRender* pRender, const UiRect& rc, bool bClip) const
{
    if (!bClip) {
        return nullptr;
    }
    return std::make_unique<AutoClip>(pRender, rc, bClip);
}

std::unique_ptr<AutoClip> Control::CreateRoundClip(IRender* pRender, const UiRect& rc, bool bRoundClip) const
{
    float fRoundWidth = 0;
    float fRoundHeight = 0;
    if (!bRoundClip || !GetBorderRound(fRoundWidth, fRoundHeight)) {
        return nullptr;
    }
    return std::make_unique<AutoClip>(pRender, rc, fRoundWidth, fRoundHeight, bRoundClip);
}

void Control::SetPaintRect(const UiRect& rect)
{
    m_rcPaint = rect;
}

std::unique_ptr<IRender> Control::CreateTempRender() const
{
    std::unique_ptr<IRender> spTempRender;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory != nullptr) {
        ASSERT(GetWindow() != nullptr);
        IRenderDpiPtr spRenderDpi;
        if (GetWindow() != nullptr) {
            spRenderDpi = GetWindow()->GetRenderDpi();
        }
        spTempRender = pRenderFactory->CreateOffscreenRender(0, 0, spRenderDpi);
    }
    return spTempRender;
}

std::shared_ptr<IBitmap> Control::CreateSnapshot(bool bIncludeChild)
{
    const UiRect rcCtrl = GetRect();
    if (rcCtrl.IsEmpty()) {
        return nullptr;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }
    IRenderDpiPtr spRenderDpi;
    if (GetWindow() != nullptr) {
        spRenderDpi = GetWindow()->GetRenderDpi();
    }
    std::unique_ptr<IRender> pRender = pRenderFactory->CreateOffscreenRender(
        (uint32_t)rcCtrl.Width(), (uint32_t)rcCtrl.Height(), spRenderDpi);
    if (pRender == nullptr) {
        return nullptr;
    }
    //快照背景保持透明，仅保留控件自身绘制的内容
    pRender->Clear(UiColor());
    //将控件的坐标映射到快照画布的坐标
    const UiPoint ptOldWindowOrg = pRender->OffsetWindowOrg(UiPoint(rcCtrl.left, rcCtrl.top));
    //控件整体透明度不为255时，使用离屏图层保证绘制结果与屏幕显示一致
    const bool bNeedLayer = IsAlpha();
    if (bNeedLayer) {
        pRender->SaveLayer(UiRect(), GetAlpha());
    }
    Paint(pRender.get(), rcCtrl);
    if (bIncludeChild) {
        PaintChild(pRender.get(), rcCtrl);
    }
    if (IsBordersOnTop()) {
        PaintBorder(pRender.get());
    }
    PaintLoading(pRender.get(), rcCtrl);
    PaintForeColor(pRender.get());
    PaintFocusRect(pRender.get());
    if (bNeedLayer) {
        pRender->RestoreLayer();
    }
    pRender->SetWindowOrg(ptOldWindowOrg);
    return std::shared_ptr<IBitmap>(pRender->MakeImageSnapshot());
}

void Control::AlphaPaint(IRender* pRender, const UiRect& rcPaint)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (GetRect().IsEmpty()) {
        return;
    }    
    if (m_nAlpha == 0) {
        //控件完全透明，不绘制
        return;
    }

    UiRect rcTemp; //本控件范围内的脏区域，本次需要绘制的区域
    if (!pRender->IntersectPaintRect(GetBoxShadowExpandedRect(GetRect()), rcPaint, rcTemp)) {//如果包含box-shadow的区域内为脏区域，就需要进行绘制
        return;
    }
    UiRect::Intersect(m_rcPaint, rcTemp, GetRect()); //设置m_rcPaint的值

    //是否为直角矩形区域设置为剪辑区域
    const bool bRectClip = IsClip();

    //是否为圆角矩形区域设置为剪辑区域
    const bool bRoundClip = IsClip() && ShouldBeRoundRectFill();

    //当前控件是否设置了透明度（透明度值不是255）
    const bool bAlpha = IsAlpha();

    //本控件是否设置了box-shadow（控件阴影效果）
    const bool bPaintBoxShadow = HasBoxShadow();

    //控件绘制的位置偏移（用于控件的动画效果）
    const UiPoint renderOffset = GetRenderOffset();

    if (bAlpha) {
        //是否需要重绘（动画模式下，不需要重绘）
        bool bNeedRepaint = !IsAnimationMode();

        //当设置了透明度时，该控件（若为容器则包含子控件）需要完整绘制
        UiRect rcPaintRect = GetRect();
        SetPaintRect(rcPaintRect);
        TOtherData& otherData = CheckOtherData();
        if (otherData.m_pTempRender == nullptr) {
            otherData.m_pTempRender = CreateTempRender();
        }
        IRender* pTempRender = otherData.m_pTempRender.get();
        ASSERT(pTempRender != nullptr);
        if (pTempRender == nullptr) {
            return;
        }
        if ((pTempRender->GetWidth() != GetRect().Width()) || (pTempRender->GetHeight() != GetRect().Height())) {
            bNeedRepaint = true;
            if (!pTempRender->Resize(GetRect().Width(), GetRect().Height())) {
                //存在错误，绘制失败
                ASSERT(!"pTempRender->Resize failed!");
                return;
            }
        }
        
        if ((pTempRender->GetWidth() > 0) && (pTempRender->GetHeight() > 0) && bNeedRepaint)  {
            // 将控件（如果是容器，则包含子控件），完整绘制到缓存新的render中
            // 绘制前，首先清除原内容
            pTempRender->Clear(UiColor());

            const UiPoint ptOffset(GetRect().left, GetRect().top);
            const UiPoint ptOldOrg = pTempRender->OffsetWindowOrg(ptOffset);

            //设置剪辑区域：使用栈对象，避免每帧绘制时进行堆内存分配
            AutoClip cacheRectClip(pTempRender, GetRect(), bRectClip);
            float fCacheRoundWidth = 0;
            float fCacheRoundHeight = 0;
            const bool bCacheRoundClip = bRoundClip && GetBorderRound(fCacheRoundWidth, fCacheRoundHeight);
            AutoClip cacheRoundClip(pTempRender, GetRect(), fCacheRoundWidth, fCacheRoundHeight, bCacheRoundClip);

            //首先绘制自己
            Paint(pTempRender, rcPaintRect);

            //设置了透明度，将子控件绘制到pTempRender上面，然后整体AlphaBlend到pRender
            PaintChild(pTempRender, rcPaintRect);
            if (IsBordersOnTop()) {
                PaintBorder(pTempRender);  //绘制边框
            }
            PaintLoading(pTempRender, rcPaintRect); //绘制Loading图片，无状态，需要在绘制完子控件后再绘制
            PaintForeColor(pTempRender); //绘制前景色
            PaintFocusRect(pTempRender); //绘制焦点状态(最后绘制，避免被边框或前景色覆盖)

            pTempRender->SetWindowOrg(ptOldOrg);
        }

        //如果配置了box-shadow，先绘制，因为box-shadow会超出rect边界绘制(如果使用剪辑区域，会显示不全)        
        if (bPaintBoxShadow && bNeedRepaint) {
            m_bBoxShadowPainted = false;
            PaintShadow(pRender);
            m_bBoxShadowPainted = true;
        }
        UiPoint ptOldOrg = pRender->OffsetWindowOrg(renderOffset);//控件的位置偏移，显示为动画效果
        AutoClip rectClip(pRender, GetRect(), bRectClip);
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        const bool bRoundClipValid = bRoundClip && GetBorderRound(fRoundWidth, fRoundHeight);
        AutoClip roundClip(pRender, GetRect(), fRoundWidth, fRoundHeight, bRoundClipValid);

        int32_t xOffset = std::max(rcPaintRect.left - GetRect().left, 0);
        int32_t yOffset = std::max(rcPaintRect.top - GetRect().top, 0);
        pRender->AlphaBlend(rcPaintRect.left,
                            rcPaintRect.top,
                            rcPaintRect.Width() - xOffset,
                            rcPaintRect.Height() - yOffset,
                            pTempRender,
                            xOffset,
                            yOffset,
                            rcPaintRect.Width() - xOffset,
                            rcPaintRect.Height() - yOffset,
                            static_cast<uint8_t>(m_nAlpha));
        if (bPaintBoxShadow) {
            //Paint绘制后，立即复位标志，避免影响其他绘制逻辑
            m_bBoxShadowPainted = false;
        }
        pRender->SetWindowOrg(ptOldOrg);//恢复视图原点
        UiRect::Intersect(m_rcPaint, rcPaint, GetRect()); //设置m_rcPaint的值
    }
    else {
        //清除临时的Render(当使用Hovered动画时，会出现使用Alpha的情况，结束后应清除并释放内存)
        TOtherData* pOtherData = GetOtherData();
        if (pOtherData != nullptr) {
            pOtherData->m_pTempRender.reset();
        }

        //本控件未设置透明度，不使用缓存绘制，直接在目标render上绘制本控件（若为容器，则也包含子控件）        
        UiPoint ptOldOrg = pRender->OffsetWindowOrg(renderOffset);//控件的位置偏移，显示为动画效果

        //如果配置了box-shadow，先绘制，因为box-shadow会超出rect边界绘制(如果使用剪辑区域，会显示不全)        
        if (bPaintBoxShadow) {
            m_bBoxShadowPainted = false;
            PaintShadow(pRender);
            m_bBoxShadowPainted = true;
        }

        AutoClip rectClip(pRender, GetRect(), bRectClip);
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        const bool bRoundClipValid = bRoundClip && GetBorderRound(fRoundWidth, fRoundHeight);
        AutoClip roundClip(pRender, GetRect(), fRoundWidth, fRoundHeight, bRoundClipValid);
        Paint(pRender, rcPaint);        //绘制控件自身
        if (bPaintBoxShadow) {
            //Paint绘制后，立即复位标志，避免影响其他绘制逻辑
            m_bBoxShadowPainted = false;
        }
        PaintChild(pRender, rcPaint);   //绘制子控件
        if (IsBordersOnTop()) {
            PaintBorder(pRender);       //绘制边框
        }
        PaintLoading(pRender, rcPaint); //绘制Loading状态，无状态，需要在绘制完子控件后再绘制
        PaintForeColor(pRender);        //绘制前景色
        PaintFocusRect(pRender);        //绘制焦点状态(最后绘制，避免被边框或前景色覆盖)

        pRender->SetWindowOrg(ptOldOrg);//恢复视图原点
    }
}

void Control::Paint(IRender* pRender, const UiRect& rcPaint)
{
    if (GetRect().IsEmpty()) {
        return;
    }
    UiRect rcTemp; //本控件范围内的脏区域，本次需要绘制的区域
    if (!UiRect::Intersect(rcTemp, rcPaint, GetBoxShadowExpandedRect(GetRect()))) {//如果包含box-shadow的区域内为脏区域，就需要进行绘制
        return;
    }
    UiRect::Intersect(m_rcPaint, rcPaint, GetRect()); //设置m_rcPaint的值

    if (!m_bBoxShadowPainted) {
        //绘制box-shadow，可能会超出rect边界绘制(如果使用裁剪，可能会显示不全)
        PaintShadow(pRender);
    }    

    //绘制其他内容
    PaintBkColor(pRender);        //背景颜色(覆盖整个矩形)
    PaintStateColors(pRender);    //控件指定状态的颜色：普通状态、焦点状态、按下状态、禁用状态(覆盖整个矩形)
    PaintBkImage(pRender);        //背景图片，无状态
    PaintStateImages(pRender);    //先绘制背景图片，然后绘制前景图片，每个图片有指定的状态：普通状态、焦点状态、按下状态、禁用状态
    PaintText(pRender);           //绘制文本
    if (!IsBordersOnTop()) {
        PaintBorder(pRender);     //绘制边框
    }    
    //焦点框不在此时绘制：边框需要绘制在焦点框之上，统一在AlphaPaint中于边框之后再绘制焦点框
}

void Control::PaintShadow(IRender* pRender)
{
    if (!HasBoxShadow()) {
        return;
    }
    BoxShadow boxShadow(this);
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pBoxShadow != nullptr)) {
        boxShadow = *m_pOtherData->m_pBoxShadow;
    }

    ASSERT(pRender != nullptr);
    if (pRender != nullptr) {
        UiSize borderRound;
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        if (GetBorderRound(fRoundWidth, fRoundHeight)) {
            borderRound.cx = (int32_t)(fRoundWidth + 0.5f);
            borderRound.cy = (int32_t)(fRoundHeight + 0.5f);
        }
        pRender->DrawBoxShadow(GetRect(),
                               borderRound,
                               boxShadow.m_cpOffset,
                               boxShadow.m_nBlurRadius,
                               boxShadow.m_nSpreadRadius,
                               GetUiColor(boxShadow.m_strColor),
                               m_nAlpha);//控件阴影的透明度跟随控件的透明度
    }    
}

void Control::PaintBkColor(IRender* pRender)
{
    if ((m_pColorData == nullptr) || m_pColorData->m_strBkColor.empty()) {
        return;
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }

    //非激活状态背景色：只有配置了有效的颜色值时才使用，否则回退到激活状态的背景色
    UiColor dwBackColor;
    bool bUseInactiveBkColor = false;
    const TInactiveState* pInactiveState = GetInactiveState();
    if (!IsWindowActive() && (pInactiveState != nullptr) && !pInactiveState->m_bkColor.empty()) {
        UiColor inactiveBkColor = GetUiColor(pInactiveState->m_bkColor.c_str());
        if (inactiveBkColor.GetARGB() != 0) {
            dwBackColor = inactiveBkColor;
            bUseInactiveBkColor = true;
        }
    }
    if (!bUseInactiveBkColor) {
        dwBackColor = GetUiColor(m_pColorData->m_strBkColor.c_str());
    }
    if(dwBackColor.GetARGB() != 0) {
        int32_t nBorderSize = 0;
        if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.left > 0.001f) &&
            IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.right) &&
            IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.top)   &&
            IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.bottom)) {
            //四个边都存在，且大小相同
            nBorderSize = static_cast<int32_t>(m_pBorderData->m_rcBorderSize.left);//不做四舍五入
        }
        nBorderSize /= 2;

        //背景填充矩形范围
        UiRect fillRect = GetRect();
        if (nBorderSize > 0) { 
            //如果存在边线，则填充的时候，不填充边线所在位置，避免出现背景色的锯齿现象
            UiRect borderRect(nBorderSize, nBorderSize, nBorderSize, nBorderSize);
            fillRect.Deflate(borderRect.left, borderRect.top, borderRect.right, borderRect.bottom);
        }
        if (ShouldBeRoundRectFill()) {
            //需要绘制圆角矩形，填充也需要填充圆角矩形
            float fRoundWidth = 0;
            float fRoundHeight = 0;
            GetBorderRound(fRoundWidth, fRoundHeight);
            FillRoundRect(pRender, fillRect, fRoundWidth, fRoundHeight, dwBackColor);
        }
        else {            
            UiColor dwBackColor2;
            if (!bUseInactiveBkColor && (m_pColorData != nullptr) && !m_pColorData->m_strBkColor2.empty()) {
                dwBackColor2 = GetUiColor(m_pColorData->m_strBkColor2.c_str());
            }
            if (!dwBackColor2.IsEmpty()) {
                //渐变背景色
                int8_t nColor2Direction = 1;
                if (m_pColorData != nullptr) {
                    nColor2Direction = m_pColorData->m_nBkColor2Direction;
                }
                pRender->FillRect(UiRectF::MakeFromRect(fillRect), dwBackColor, dwBackColor2, nColor2Direction);
            }
            else {
                pRender->FillRect(UiRectF::MakeFromRect(fillRect), dwBackColor);
            }            
        }
    }
}

void Control::PaintForeColor(IRender* pRender)
{
    if ((m_pColorData == nullptr) || m_pColorData->m_strForeColor.empty()) {
        return;
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }

    UiColor dwForeColor = GetUiColor(m_pColorData->m_strForeColor.c_str());
    if (dwForeColor.GetARGB() != 0) {
        int32_t nBorderSize = 0;
        if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.left > 0.001f) &&
            IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.right) &&
            IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.top) &&
            IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.bottom)) {
            //四个边都存在，且大小相同
            nBorderSize = static_cast<int32_t>(m_pBorderData->m_rcBorderSize.left);//不做四舍五入
        }
        nBorderSize /= 2;

        //背景填充矩形范围
        UiRect fillRect = GetRect();
        if (nBorderSize > 0) {
            //如果存在边线，则填充的时候，不填充边线所在位置，避免出现背景色的锯齿现象
            UiRect borderRect(nBorderSize, nBorderSize, nBorderSize, nBorderSize);
            fillRect.Deflate(borderRect.left, borderRect.top, borderRect.right, borderRect.bottom);
        }
        if (ShouldBeRoundRectFill()) {
            //需要绘制圆角矩形，填充也需要填充圆角矩形
            float fRoundWidth = 0;
            float fRoundHeight = 0;
            GetBorderRound(fRoundWidth, fRoundHeight);
            FillRoundRect(pRender, fillRect, fRoundWidth, fRoundHeight, dwForeColor);
        }
        else {
            pRender->FillRect(UiRectF::MakeFromRect(fillRect), dwForeColor);
        }
    }
}

namespace
{
    /** 将绘制线宽对齐到整数像素：高DPI缩放后的线宽(如1.25px)在抗锯齿下会时隐时现
    * @param [in] fWidth 已经过DPI缩放的线宽
    * @return 对齐后的线宽；小于1像素的正数按1像素处理
    */
    float SnapPaintLineWidth(float fWidth)
    {
        if (fWidth <= 0.0f) {
            return 0.0f;
        }
        const float fSnapped = std::round(fWidth);
        return (fSnapped < 1.0f) ? 1.0f : fSnapped;
    }

    /** 计算焦点框的对比色：用于焦点框主色与控件背景同色时(如Primary按钮)仍能看清焦点框
    * @param [in] focusColor 焦点框主色
    * @return 主色偏暗时返回白色，偏亮时返回黑色
    */
    UiColor MakeFocusContrastColor(const UiColor& focusColor)
    {
        //按感知亮度(Rec.601)判断主色的明暗
        const float fLuminance = 0.299f * focusColor.GetR() + 0.587f * focusColor.GetG() + 0.114f * focusColor.GetB();
        return (fLuminance < 128.0f) ? UiColor(UiColors::White) : UiColor(UiColors::Black);
    }
}

void Control::PaintBorder(IRender* pRender)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    UiColor dwBorderColor;
    DString borderColor;
    if (IsFocused()) {
        borderColor = GetFocusedBorderColor();
    }
    if (borderColor.empty() && !IsWindowActive()) {
        //窗口非激活：优先使用非激活状态的边框颜色；颜色值无效时回退到激活状态
        DString inactiveBorderColor = GetInactiveBorderColor(GetState());
        if (!inactiveBorderColor.empty() && !GetUiColor(inactiveBorderColor).IsEmpty()) {
            borderColor = inactiveBorderColor;
        }
    }
    if (borderColor.empty()) {
        //窗口激活，或者未配置非激活边框色：使用激活状态的边框颜色
        borderColor = GetBorderColor(GetState());
    }
    if (!borderColor.empty()) {
        dwBorderColor = GetUiColor(borderColor);
    }
    if (dwBorderColor.GetARGB() == 0) {
        return;
    }
    bool bPainted = false;
    if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.left > 0.001f) &&
        IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.right) &&
        IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.top)   &&
        IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.bottom)) {
        //四个边都存在，且大小相同，则直接绘制矩形, 支持圆角矩形
        if (ShouldBeRoundRectBorders()) {
            //仅圆角矩形，使用这个函数绘制边线（线宽对齐到整数像素，避免高DPI下线条时隐时现）
            PaintBorders(pRender, GetRect(), SnapPaintLineWidth(m_pBorderData->m_rcBorderSize.left), dwBorderColor, GetBorderDashStyle());
            bPainted = true;
        }
    }

    if(!bPainted) {
        //非圆角矩形，四个边分别按照设置绘制边线（线宽对齐到整数像素，避免高DPI下线条时隐时现）
        const float epsilon = 0.001f;
        if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.left > epsilon)) {
            //左边线
            UiRect rcBorder = GetRect();
            const float fBorderSize = SnapPaintLineWidth(m_pBorderData->m_rcBorderSize.left);
            if (std::fabs(fBorderSize - 1.0f) < epsilon) {
                rcBorder.bottom -= 1;
            }
            const float fWidth = fBorderSize;
            UiPointF pt1((float)rcBorder.left + fWidth / 2, (float)rcBorder.top);
            UiPointF pt2((float)rcBorder.left + fWidth / 2, (float)rcBorder.bottom);
            DrawBorderLine(pRender, pt1, pt2, fBorderSize, dwBorderColor, GetBorderDashStyle());
        }
        if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.top > epsilon)) {
            //上边线
            UiRect rcBorder = GetRect();
            const float fBorderSize = SnapPaintLineWidth(m_pBorderData->m_rcBorderSize.top);
            if (std::fabs(fBorderSize - 1.0f) < epsilon) {
                rcBorder.right -= 1;
            }
            const float fWidth = fBorderSize;
            UiPointF pt1((float)rcBorder.left, (float)rcBorder.top + fWidth / 2);
            UiPointF pt2((float)rcBorder.right, (float)rcBorder.top + fWidth / 2);
            DrawBorderLine(pRender, pt1, pt2, fBorderSize, dwBorderColor, GetBorderDashStyle());
        }
        if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.right > epsilon)) {
            //右边线
            UiRect rcBorder = GetRect();
            const float fBorderSize = SnapPaintLineWidth(m_pBorderData->m_rcBorderSize.right);
            if (std::fabs(fBorderSize - 1.0f) < epsilon) {
                rcBorder.bottom -= 1;
            }
            const float fWidth = fBorderSize;
            UiPointF pt1((float)rcBorder.right - fWidth / 2, (float)rcBorder.top);
            UiPointF pt2((float)rcBorder.right - fWidth / 2, (float)rcBorder.bottom);
            DrawBorderLine(pRender, pt1, pt2, fBorderSize, dwBorderColor, GetBorderDashStyle());
        }
        if ((m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.bottom > epsilon)) {
            //下边线
            UiRect rcBorder = GetRect();
            const float fBorderSize = SnapPaintLineWidth(m_pBorderData->m_rcBorderSize.bottom);
            if (std::fabs(fBorderSize - 1.0f) < epsilon) {
                rcBorder.right -= 1;
            }
            const float fWidth = fBorderSize;
            UiPointF pt1((float)rcBorder.left, (float)rcBorder.bottom - fWidth / 2);
            UiPointF pt2((float)rcBorder.right, (float)rcBorder.bottom - fWidth / 2);
            DrawBorderLine(pRender, pt1, pt2, fBorderSize, dwBorderColor, GetBorderDashStyle());
        }
    }
}

void Control::DrawBorderLine(IRender* pRender, const UiPointF& pt1, const UiPointF& pt2,
                             float fBorderSize, UiColor dwBorderColor, int8_t borderDashStyle)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    IPen::DashStyle dashStyle = (IPen::DashStyle)borderDashStyle;
    if (dashStyle == IPen::DashStyle::kDashStyleSolid) {
        //普通实线
        pRender->DrawLine(pt1, pt2, dwBorderColor, fBorderSize);
    }
    else {
        //其他线形
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        if (pRenderFactory != nullptr) {
            std::unique_ptr<IPen> pPen(pRenderFactory->CreatePen(dwBorderColor, fBorderSize));
            pPen->SetDashStyle(dashStyle);
            pRender->DrawLine(pt1, pt2, pPen.get());
        }
        else {
            pRender->DrawLine(pt1, pt2, dwBorderColor, fBorderSize);
        }
    }
}

void Control::PaintBorders(IRender* pRender, UiRect rcDraw,
                           float fBorderSize, UiColor dwBorderColor, int8_t borderDashStyle) const
{
    if ((pRender == nullptr) || rcDraw.IsEmpty() || (fBorderSize < 0.1) || (dwBorderColor.GetARGB() == 0)) {
        return;
    }
    //线宽对齐到整数像素，避免高DPI下缩放后的非整数线宽在抗锯齿下时隐时现
    fBorderSize = SnapPaintLineWidth(fBorderSize);

    // 绘制边线
    UiRectF rcDrawF((float)rcDraw.left, (float)rcDraw.top, (float)rcDraw.right, (float)rcDraw.bottom);

    const bool bRoundRectBorders = ShouldBeRoundRectBorders();
    const bool bRootBoxRoundCorner = IsRootBox() && IsWindowRoundRect(); //窗口为圆角，并且该控件为根容器
    if (bRoundRectBorders && bRootBoxRoundCorner) {
        // 在圆角窗口中，跟容器也是圆角，需要保持根容器的圆角与窗口的圆角大小一致，避免圆角出现黑边现象
        fBorderSize *= 2;//放大为2倍，以窗口边缘为中心线绘制时，实际显示的线条刚好与设置的相同
    }
    else {
        // 确保边线在矩形范围内
        float fHalfBorderSize = fBorderSize / 2;
        rcDrawF.left += fHalfBorderSize;
        rcDrawF.top += fHalfBorderSize;
        rcDrawF.right -= fHalfBorderSize;
        rcDrawF.bottom -= fHalfBorderSize;
    }

    if (bRoundRectBorders) {
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        GetBorderRound(fRoundWidth, fRoundHeight);        
        DrawRoundRect(pRender, rcDrawF, fRoundWidth, fRoundHeight, dwBorderColor, fBorderSize, borderDashStyle);
    }
    else {
        if (borderDashStyle == IPen::DashStyle::kDashStyleSolid) {
            //普通实线
            pRender->DrawRect(rcDrawF, dwBorderColor, fBorderSize, false);
        }
        else {
            //其他线形
            IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
            if (pRenderFactory != nullptr) {
                std::unique_ptr<IPen> pPen(pRenderFactory->CreatePen(dwBorderColor, fBorderSize));
                pPen->SetDashStyle((IPen::DashStyle)borderDashStyle);
                pRender->DrawRect(rcDrawF, pPen.get(), false);
            }
            else {
                pRender->DrawRect(rcDrawF, dwBorderColor, fBorderSize, false);
            }
        }
    }
}

bool Control::ShouldBeRoundRectFill() const
{
    bool isRoundRect = false;
    if ((m_pBorderData != nullptr) &&
        (IsFloatEqual(m_pBorderData->m_rcBorderSize.left, 0.0f) || (m_pBorderData->m_rcBorderSize.left > 0.001f)) &&
        IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.right)      &&
        IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.top)        &&
        IsFloatEqual(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.bottom)) {
        //四个边大小相同(无论是零还是大于零)，支持圆角矩形
        if (HasBorderRound()) {
            isRoundRect = true;
        }
    }
    else {
        if (HasBorderRound()) {
            isRoundRect = true;
        }
    }
    if (isRoundRect) {
        //窗口最大化时，对于Root Box控件，不绘制圆角边线
        if (IsRootBox() && (GetWindow() != nullptr)) {
            if (GetWindow()->IsWindowMaximized()) {
                isRoundRect = false;
            }
        }
    }    
    return isRoundRect;
}

bool Control::ShouldBeRoundRectBorders() const
{
    bool isRoundRect = ShouldBeRoundRectFill();
    return isRoundRect && (m_pBorderData != nullptr) && (m_pBorderData->m_rcBorderSize.left > 0.001f);
}

void Control::PaintFocusRect(IRender* pRender)
{
    if ((pRender != nullptr) && ShouldPaintFocusRect()) {
        DoPaintFocusRect(pRender);    //绘制焦点状态
    }
}

bool Control::ShouldPaintFocusRect() const
{
    if (!IsShowFocusedRect() || !IsFocused()) {
        return false;
    }
    //窗口不是激活状态时(如弹层菜单已打开)，不绘制焦点框，避免焦点框残留在非活动窗口上
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindowFocused()) {
        return false;
    }
    //与Windows原生行为一致：仅当最近一次输入来自键盘时才显示焦点框，鼠标点击后不显示
    return pWindow->IsKeyboardCueVisible();
}

void Control::DoPaintFocusRect(IRender* pRender)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }

    //默认焦点框样式与Windows 11原生的焦点指示器保持一致：由外侧对比色描边和内侧强调色描边组成，
    //即使焦点框颜色与控件背景相同(如Primary按钮)也能看清
    UiColor focusColor;
    const DString focusRectColor = GetFocusedRectColor();
    if (!focusRectColor.empty()) {
        focusColor = GetUiColor(focusRectColor);
    }
    if (focusColor.IsEmpty()) {
        //默认使用强调色，其次使用焦点框的默认颜色
        focusColor = GetUiColor(_T("color_accent"));
    }
    if (focusColor.IsEmpty()) {
        focusColor = GetUiColor(_T("border_focus_ring"));
    }
    if (focusColor.IsEmpty()) {
        focusColor = UiColor(UiColors::Gray);
    }

    const UiRect rcControl = GetRect();
    if (rcControl.IsEmpty()) {
        return;
    }

    //内缩量：边框宽度 + 1个逻辑像素的间隙，使焦点框完整落在边框内侧，不会与边框的抗锯齿边缘互相干扰
    float fBorderSize = 0.0f;
    if (m_pBorderData != nullptr) {
        fBorderSize = std::max(std::max(m_pBorderData->m_rcBorderSize.left, m_pBorderData->m_rcBorderSize.right),
                               std::max(m_pBorderData->m_rcBorderSize.top, m_pBorderData->m_rcBorderSize.bottom));
    }
    const float fInset = fBorderSize + Dpi().GetScaleFloat(1.0f);

    //圆角：控件设置了圆角时与控件边框保持同心，否则使用焦点环自身的默认圆角
    float fRoundWidth = 0.0f;
    float fRoundHeight = 0.0f;
    const bool bHasBorderRound = GetBorderRound(fRoundWidth, fRoundHeight);
    //焦点环的最小可见圆角：焦点环的内缩量(间隙+两道描边)会消耗控件圆角，
    //若直接按"控件圆角-内缩量"计算，半径会被减到0而显示为直角(如无圆角的按钮、标签项)
    const float fMinRingRound = Dpi().GetScaleFloat(3.0f);

    const float fContrastWidth = SnapPaintLineWidth(Dpi().GetScaleFloat(1.0f));
    const float fPrimaryWidth = SnapPaintLineWidth(Dpi().GetScaleFloat(2.0f));
    //对比色描边：焦点框主色与控件背景同色时(如Primary按钮的强调色背景)，仅靠主色会完全看不见
    const UiColor contrastColor = MakeFocusContrastColor(focusColor);

    //1. 外侧绘制对比色描边
    {
        const float fOffset = fInset + fContrastWidth * 0.5f;
        UiRectF rcFocusRect((float)rcControl.left, (float)rcControl.top, (float)rcControl.right, (float)rcControl.bottom);
        rcFocusRect.Deflate(fOffset, fOffset);
        if (!rcFocusRect.IsEmpty()) {
            const float fRadius = bHasBorderRound ? std::max(fMinRingRound, fRoundWidth - fOffset) : fMinRingRound;
            pRender->DrawRoundRect(rcFocusRect, fRadius, fRadius, contrastColor, fContrastWidth);
        }
    }
    //2. 内侧绘制焦点框主色描边
    {
        const float fOffset = fInset + fContrastWidth + fPrimaryWidth * 0.5f;
        UiRectF rcFocusRect((float)rcControl.left, (float)rcControl.top, (float)rcControl.right, (float)rcControl.bottom);
        rcFocusRect.Deflate(fOffset, fOffset);
        if (!rcFocusRect.IsEmpty()) {
            const float fRadius = bHasBorderRound ? std::max(fMinRingRound, fRoundWidth - fOffset) : fMinRingRound;
            pRender->DrawRoundRect(rcFocusRect, fRadius, fRadius, focusColor, fPrimaryWidth);
        }
    }
}

bool Control::IsRootBox() const
{
    bool isRootBox = false;
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        if ((Control*)pWindow->GetRoot() == this) {
            isRootBox = true;
        }
        else if ((Control*)pWindow->GetXmlRoot() == this) {
            isRootBox = true;
        }
    }
    return isRootBox;
}

bool Control::IsWindowRoundRect() const
{
    bool isWindowRoundRect = false;
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        UiSize roundCorner = pWindow->GetRoundCorner();
        if ((roundCorner.cx > 0) && (roundCorner.cy > 0)) {
            isWindowRoundRect = true;
        }
    }
    return isWindowRoundRect;
}

void Control::DrawRoundRect(IRender* pRender, const UiRect& rc, float rx, float ry,
                            UiColor dwBorderColor, float fBorderSize,
                            int8_t borderDashStyle) const
{
    UiRectF rcF((float)rc.left, (float)rc.top, (float)rc.right, (float)rc.bottom);
    DrawRoundRect(pRender, rcF, rx, ry, dwBorderColor, fBorderSize, borderDashStyle);
}

void Control::DrawRoundRect(IRender* pRender, const UiRectF& rc, float rx, float ry,
                            UiColor dwBorderColor, float fBorderSize,
                            int8_t borderDashStyle) const
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (borderDashStyle == IPen::DashStyle::kDashStyleSolid) {
        //普通实线
        pRender->DrawRoundRect(rc, rx, ry, dwBorderColor, fBorderSize);
    }
    else {
        //其他线形
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        if (pRenderFactory != nullptr) {
            std::unique_ptr<IPen> pen(pRenderFactory->CreatePen(dwBorderColor, fBorderSize));
            pen->SetDashStyle((IPen::DashStyle)borderDashStyle);
            pRender->DrawRoundRect(rc, rx, ry, pen.get());
        }
        else {
            pRender->DrawRoundRect(rc, rx, ry, dwBorderColor, fBorderSize);
        }
    }
}

void Control::FillRoundRect(IRender* pRender, const UiRect& rc, float rx, float ry, UiColor dwColor) const
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    UiColor dwBackColor2;
    if ((m_pColorData != nullptr) && !m_pColorData->m_strBkColor2.empty()) {
        dwBackColor2 = GetUiColor(m_pColorData->m_strBkColor2.c_str());
    }
    if (!dwBackColor2.IsEmpty()) {
        //渐变背景色
        int8_t nColor2Direction = 1;
        if (m_pColorData != nullptr) {
            nColor2Direction = m_pColorData->m_nBkColor2Direction;
        }
        pRender->FillRoundRect(UiRectF::MakeFromRect(rc), rx, ry, dwColor, dwBackColor2, nColor2Direction);
    }
    else {
        pRender->FillRoundRect(UiRectF::MakeFromRect(rc), rx, ry, dwColor);
    }  
}

void Control::PaintBkImage(IRender* pRender)
{
    if (m_pBkImage != nullptr) {
        PaintImage(pRender, m_pBkImage.get());
    }    
}

Image* Control::GetBkImagePtr() const
{
    return m_pBkImage.get();
}

void Control::PaintStateColor(IRender* pRender, ControlStateType stateType) const
{
    StateColorMap2* pColorMap = GetStateColorMap();
    if (pColorMap != nullptr) {
        pColorMap->PaintStateColor(pRender, GetRect(), stateType);
    }
}

void Control::PaintStateColors(IRender* pRender)
{
    PaintStateColor(pRender, GetState());
}

void Control::PaintStateImages(IRender* pRender)
{
    //通过Control::PaintStateImage绘制，以便应用非激活状态图片
    PaintStateImage(pRender, kStateImageBk, GetState());
    PaintStateImage(pRender, kStateImageFore, GetState());
}

void Control::PaintText(IRender* /*pRender*/)
{
    return;
}

void Control::PaintLoading(IRender* pRender, const UiRect& rcPaint)
{
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pLoading != nullptr)) {
        m_pOtherData->m_pLoading->PaintLoading(pRender, rcPaint);
    }
}

void Control::SetAlpha(uint8_t nAlpha)
{
    if (m_nAlpha != nAlpha) {
        m_nAlpha = nAlpha;
        Invalidate();
    }
}

void Control::SetHoveredAlpha(uint8_t nHoveredAlpha)
{
    if (m_nHoveredAlpha != nHoveredAlpha) {
        m_nHoveredAlpha = nHoveredAlpha;
        Invalidate();
    }
}

void Control::SetTabStop(bool enable)
{
    m_bAllowTabstop = enable;
}

UiPoint Control::GetRenderOffset() const
{
    TOtherData* pOtherData = GetOtherData();
    if ((pOtherData != nullptr) && (pOtherData->m_pAnimationData != nullptr)) {
        return pOtherData->m_pAnimationData->m_renderOffset;
    }
    return UiPoint();
}

void Control::SetRenderOffset(UiPoint renderOffset, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        Dpi().ScalePoint(renderOffset);
    }
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pAnimationData == nullptr) {
        otherData.m_pAnimationData = std::make_unique<TAnimationData>();
    }
    if (otherData.m_pAnimationData->m_renderOffset != renderOffset) {
        otherData.m_pAnimationData->m_renderOffset = renderOffset;
        Invalidate();
    }    
}

void Control::SetRenderOffsetX(int32_t renderOffsetX)
{
    int32_t x = renderOffsetX;
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pAnimationData == nullptr) {
        otherData.m_pAnimationData = std::make_unique<TAnimationData>();
    }
    if (otherData.m_pAnimationData->m_renderOffset.x != x) {
        int32_t nOldOffsetX = otherData.m_pAnimationData->m_renderOffset.x;
        otherData.m_pAnimationData->m_renderOffset.x = x;
        Invalidate();

        //父控件也需要重绘(被覆盖的部分)
        if ((nOldOffsetX != 0) && (GetParent() != nullptr)) {
            UiRect rcInvalid = GetRect();
            rcInvalid.Offset(-nOldOffsetX, 0);
            GetParent()->InvalidateRect(rcInvalid);
        }
    }
}

void Control::SetRenderOffsetY(int32_t renderOffsetY)
{
    int32_t y = renderOffsetY;
    TOtherData& otherData = CheckOtherData();
    if (otherData.m_pAnimationData == nullptr) {
        otherData.m_pAnimationData = std::make_unique<TAnimationData>();
    }
    if (otherData.m_pAnimationData->m_renderOffset.y != y) {
        int32_t nOldOffsetY = otherData.m_pAnimationData->m_renderOffset.y;
        otherData.m_pAnimationData->m_renderOffset.y = y;
        Invalidate();

        //父控件也需要重绘(被覆盖的部分)
        if ((nOldOffsetY != 0) && (GetParent() != nullptr)) {
            UiRect rcInvalid = GetRect();
            rcInvalid.Offset(0, -nOldOffsetY);
            GetParent()->InvalidateRect(rcInvalid);
        }
    }
}

void Control::PauseImageAnimation()
{
    //停止该控件内的所有动画
    if (m_pBkImage != nullptr) {
        m_pBkImage->PauseImageAnimation();
    }
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        pImageMap->PauseImageAnimation();
    }
    //非激活状态的动画图片同样需要暂停
    TInactiveState* pInactiveState = GetInactiveState();
    if ((pInactiveState != nullptr) && (pInactiveState->m_pStateImages != nullptr)) {
        pInactiveState->m_pStateImages->PauseImageAnimation();
    }
}

Image* Control::FindImageByName(const DString& imageName) const
{
    Image* pImage = nullptr;
    if (imageName.empty()) {
        //为空则使用背景图片
        pImage = m_pBkImage.get();
    }
    else if ((m_pBkImage != nullptr) && (m_pBkImage->GetImageAttribute().m_sImageName == imageName)) {
        //背景图片
        pImage = m_pBkImage.get();
    }
    else {
        StateImageMap* pImageMap = GetStateImageMap();
        if (pImageMap != nullptr) {
            //状态图片（激活状态）
            pImage = pImageMap->FindImageByName(imageName);
        }
        if (pImage == nullptr) {
            //状态图片（非激活状态）：与 PauseImageAnimation 保持一致，
            //保证 StartImageAnimation/StopImageAnimation 等动画接口也能作用于 wndinactive_* 图片
            TInactiveState* pInactiveState = GetInactiveState();
            if ((pInactiveState != nullptr) && (pInactiveState->m_pStateImages != nullptr)) {
                pImage = pInactiveState->m_pStateImages->FindImageByName(imageName);
            }
        }
    }
    return pImage;
}

bool Control::StartImageAnimation(const DString& imageName,
                                  AnimationImagePos nStartFrame,
                                  int32_t nPlayCount)
{
    GlobalManager::Instance().AssertUIThread();
    Image* pImage = FindImageByName(imageName);
    if (pImage == nullptr) {
        return false;
    }
    if (!LoadImageInfo(*pImage)) {
        return false;
    }
    return pImage->StartImageAnimation(nStartFrame, nPlayCount);
}

bool Control::StopImageAnimation(const DString& imageName,
                                 AnimationImagePos nStopFrame,
                                 bool bTriggerEvent)
{
    GlobalManager::Instance().AssertUIThread();
    Image* pImage = FindImageByName(imageName);
    if (pImage == nullptr) {
        return false;
    }
    if (pImage != nullptr) {
        pImage->StopImageAnimation(nStopFrame, bTriggerEvent);
        return true;
    }
    return false;
}

bool Control::SetImageAnimationFrame(int32_t nFrameIndex)
{
    return SetImageAnimationFrame(DString(), nFrameIndex);
}

bool Control::SetImageAnimationFrame(const DString& imageName, int32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(nFrameIndex >= 0);
    if (nFrameIndex < 0) {
        return false;
    }
    Image* pImage = FindImageByName(imageName);
    if (pImage == nullptr) {
        return false;
    }
    if (pImage != nullptr) {
        pImage->SetCurrentFrameIndex((uint32_t)nFrameIndex);
        //重绘
        Invalidate();
        return true;
    }
    return false;
}

uint32_t Control::GetImageAnimationFrameIndex() const
{
    return GetImageAnimationFrameIndex(DString());
}

uint32_t Control::GetImageAnimationFrameIndex(const DString& imageName) const
{
    GlobalManager::Instance().AssertUIThread();
    Image* pImage = FindImageByName(imageName);
    if (pImage == nullptr) {
        return 0;
    }
    return pImage->GetCurrentFrameIndex();
}

uint32_t Control::GetImageAnimationFrameCount()
{
    return GetImageAnimationFrameCount(DString());
}

uint32_t Control::GetImageAnimationFrameCount(const DString& imageName)
{
    GlobalManager::Instance().AssertUIThread();
    Image* pImage = FindImageByName(imageName);
    if (pImage == nullptr) {
        return 0;
    }
    if (!LoadImageInfo(*pImage)) {
        return 0;
    }
    return pImage->GetFrameCount();
}

bool  Control::IsImageAnimationLoaded() const
{
    return IsImageAnimationLoaded(DString());
}

bool  Control::IsImageAnimationLoaded(const DString& imageName) const
{
    GlobalManager::Instance().AssertUIThread();
    Image* pImage = FindImageByName(imageName);
    if (pImage == nullptr) {
        return false;
    }
    return pImage->GetImageInfo() != nullptr;
}

/** 多帧图片异步解码的预解码窗口：在播放位置前方保留的已解码帧数
*/
constexpr uint32_t kAsyncDecodeLookahead = 3;

/** 异步解码时单次任务最多解码的帧数：一次解码多帧，减少跨线程调度与UI线程唤醒次数
*   实际解码帧数还会受到预解码窗口(kAsyncDecodeLookahead)的限制
*/
constexpr uint32_t kAsyncDecodeBatchSize = 3;

/** 多线程解码的数据结构(异步，在子线程解码)
*/
struct Control::TAsyncImageDecode
{
    ControlPtr m_pControl;                //关联的控件接口
    ControlPtrT<Image> m_pImage;          //关联的图片接口
    DString m_imagePath;                  //加载图片的路径

    std::shared_ptr<IImage> m_pImageData; //图片数据接口    
    DString m_imageKey;                   //图片数据的KEY，用于更新UI显示
    size_t m_nTaskId = 0;                 //在子线程中的任务ID

    bool m_bDecodeExecuted = false;       //释放执行过图片解码操作
    bool m_bDecodeResult = false;         //异步解码是否成功
    bool m_bDecodeError = false;          //异步解码是否遇到错误
};

/** 多线程解码的实现函数(参数使用TAsyncImageDecode智能指针，避免影响std::shared_ptr<IImage>的引用计数)
*/
void Control::AsyncDecodeImageData(std::shared_ptr<TAsyncImageDecode> pAsyncDecoder)
{
    //需要确保在UI线程中执行
    GlobalManager::Instance().AssertUIThread();
    if ((pAsyncDecoder == nullptr) || (pAsyncDecoder->m_pImageData == nullptr)) {
        return;
    }
    std::shared_ptr<IImage>& pImageData = pAsyncDecoder->m_pImageData;
    if (!pImageData->IsAsyncDecodeEnabled() || pImageData->IsAsyncDecodeFinished()) {
        //不需要在线程中解码或者已经解码完成
        return;
    }

    if (pAsyncDecoder->m_nTaskId == 0) {
        if (pImageData->GetAsyncDecodeTaskId() != 0) {
            //不能并行执行任务，已经有线程在解码了
            return;
        }
    }

    //放在子线程中解码：从图片解码线程中轮询选择，均衡各线程的解码负载
    GlobalManager& globalManager = GlobalManager::Instance();
    ThreadManager& threadManager = globalManager.Thread();
    int32_t nThreadIdentifier = globalManager.GetNextImageDecodeThread();
    if ((nThreadIdentifier == ui::kThreadNone) && threadManager.HasThread(ui::kThreadWorker)) {
        //没有可用的图片解码线程时，回退到工作线程
        nThreadIdentifier = ui::kThreadWorker;
    }
    if (nThreadIdentifier == ui::kThreadNone) {
        //没有可用的工作线程时，回退到UI线程（与原有兜底行为一致）
        nThreadIdentifier = ui::kThreadUI;
    }
    //异步解码完成的通知函数，在主线程中执行
    auto AsyncDecodeImageFinishNotify = [pAsyncDecoder]() {
            //需要确保在UI线程中执行
            GlobalManager::Instance().AssertUIThread();
            if (pAsyncDecoder == nullptr) {
                return;
            }
            //此时工作线程的解码操作已经结束，清除"正在异步解码"状态：
            //既保证UI线程后续可以安全读取/合并解码结果，也避免提前返回时该状态无法被清除
            pAsyncDecoder->m_pImageData->SetAsyncDecoding(false);
            if (!pAsyncDecoder->m_bDecodeExecuted) {
                //未执行图片解码操作，不需要再处理
                return;
            }
            int32_t nUseCount = pAsyncDecoder->m_pImageData.use_count(); //资源引用计数
            if (nUseCount == 1) {
                //资源已经释放，不需要再处理
                return;
            }

            //判断发起解码的图片是否已经被切换：图片切换后不再推进播放、不再发送解码事件，
            //并停止继续解码，实现"切换视图/更换图片时取消图片加载"的效果
            bool bImageChanged = true;
            if (pAsyncDecoder->m_pImage != nullptr) {
                std::shared_ptr<ImageInfo> pImageInfo = pAsyncDecoder->m_pImage->GetImageInfo();
                bImageChanged = (pImageInfo == nullptr) ||
                                (pImageInfo->GetImageData() != pAsyncDecoder->m_pImageData);
            }

            //合并数据
            pAsyncDecoder->m_pImageData->MergeAsyncDecodeData();

            //通知相关的控件，重绘界面
            GlobalManager::Instance().Image().DelayPaintImage(pAsyncDecoder->m_imageKey);

            //有新帧解码完成时通知播放模块：若当前正因缺帧而等待，则立即推进播放，
            //避免再多等一个定时器周期
            if (!bImageChanged && (pAsyncDecoder->m_pImage != nullptr)) {
                pAsyncDecoder->m_pImage->OnImageFrameDataReady();
            }

            bool bDecodeFinished = pAsyncDecoder->m_pImageData->IsAsyncDecodeFinished();
            bool bDecodeEnabled = pAsyncDecoder->m_pImageData->IsAsyncDecodeEnabled();

            if (!bDecodeFinished && bDecodeEnabled &&
                pAsyncDecoder->m_bDecodeResult &&
                !pAsyncDecoder->m_bDecodeError) {
                //多帧图片只保持播放位置前方的预解码窗口，避免把长动画的所有帧都解码后常驻内存
                const bool bWindowOpen = !bImageChanged &&
                                         ((pAsyncDecoder->m_pImageData->GetImageType() != ImageType::kImageAnimation) ||
                                          IsAsyncDecodeWindowOpen(pAsyncDecoder));
                if (bWindowOpen) {
                    //如果未完成，则继续解码下一帧
                    pAsyncDecoder->m_bDecodeExecuted = false;
                    AsyncDecodeImageData(pAsyncDecoder);
                }
                else {
                    //预解码窗口已关闭（或图片已经切换）：暂停解码，等播放推进到窗口边缘时，
                    //由图片播放模块请求继续解码
                    pAsyncDecoder->m_pImageData->SetAsyncDecodeTaskId(0);
                }
                return;
            }
            //清除任务ID(仅在完成时清除)
            pAsyncDecoder->m_pImageData->SetAsyncDecodeTaskId(0);

            if (!bImageChanged && (pAsyncDecoder->m_pControl != nullptr) && (pAsyncDecoder->m_pImage != nullptr)) {
                bool bDecodeError = true; //默认为解码错误
                if (!pAsyncDecoder->m_bDecodeError && bDecodeFinished) {
                    //解码完成
                    bDecodeError = false;
                }
                if (pAsyncDecoder->m_bDecodeError) {
                    pAsyncDecoder->m_pImage->SetImageError(true);
                }
                pAsyncDecoder->m_pControl->FireImageEvent(pAsyncDecoder->m_pImage.get(), pAsyncDecoder->m_imagePath, false, false, bDecodeError);
            }
        };

    //确认本次需要解码到的帧索引号：一次解码多帧(最多kAsyncDecodeBatchSize帧)，
    //减少跨线程调度次数与UI线程的唤醒次数
    uint32_t nTargetFrameIndex = 0;
    if (pImageData->GetImageType() == ImageType::kImageAnimation) {
        //多帧
        std::shared_ptr<IAnimationImage> pAnimationImage = pImageData->GetImageAnimation();
        if (pAnimationImage != nullptr) {
            const int32_t nFrameCount = pAnimationImage->GetFrameCount();
            if (nFrameCount > 1) {
                //已经解码完成的帧数
                const uint32_t nDecodedCount = pAnimationImage->GetDecodedFrameIndex() + 1;
                //本次计划解码到的帧数(不含)：按批量大小推进
                uint32_t nDecodeEnd = nDecodedCount + kAsyncDecodeBatchSize;
                //受预解码窗口限制：不能超过"播放位置 + 预解码窗口"
                uint32_t nCurPlayIndex = 0;
                if (pAsyncDecoder->m_pImage != nullptr) {
                    nCurPlayIndex = pAsyncDecoder->m_pImage->GetCurrentFrameIndex();
                }
                if (nCurPlayIndex >= (uint32_t)nFrameCount) {
                    nCurPlayIndex = 0;
                }
                const uint32_t nWindowEnd = nCurPlayIndex + kAsyncDecodeLookahead;
                if (nDecodeEnd > nWindowEnd) {
                    nDecodeEnd = nWindowEnd;
                }
                if (nDecodeEnd > (uint32_t)nFrameCount) {
                    nDecodeEnd = nFrameCount;
                }
                if (nDecodeEnd <= nDecodedCount) {
                    //预解码窗口已满：暂停解码，等播放推进到窗口边缘时，由图片播放模块请求继续解码
                    pImageData->SetAsyncDecodeTaskId(0);
                    return;
                }
                nTargetFrameIndex = nDecodeEnd - 1;
            }
        }
    }
    else {
        //单帧
        nTargetFrameIndex = 0;
    }

    //异步解码的函数，在子线程中执行
    auto AsyncDecodeImageFunction = [pAsyncDecoder, nTargetFrameIndex, AsyncDecodeImageFinishNotify]() {
            int32_t nUseCount = pAsyncDecoder->m_pImageData.use_count(); //资源引用计数(当计数为1时，表示资源已经释放，不需要再解码)
            if ((nUseCount > 1) &&
                !pAsyncDecoder->m_pImageData->IsAsyncDecodeFinished() &&
                pAsyncDecoder->m_pImageData->IsAsyncDecodeEnabled()) {

                //取消操作判断函数
                auto IsAborted = [pAsyncDecoder]() {
                        if (pAsyncDecoder->m_pImageData.use_count() == 1) {
                            //已经释放：待完善细节
                            return true;
                        }
                        return false;
                    };
                //对图片数据进行异步解码
                pAsyncDecoder->m_bDecodeExecuted = true;
                pAsyncDecoder->m_bDecodeResult = pAsyncDecoder->m_pImageData->AsyncDecode(nTargetFrameIndex, IsAborted, &pAsyncDecoder->m_bDecodeError);
            }

            // 通知UI（无论是否执行过图片解码操作，均需要通知UI，
            // 主要目的是让pAsyncDecoder->m_pImageData这个智能指针对象在UI线程中释放，避免在子线程释放导致资源冲突，引发程序崩溃）
            size_t nTaskId = GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, AsyncDecodeImageFinishNotify);
            ASSERT_UNUSED_VARIABLE(nTaskId > 0);
        };

    //在提交解码任务之前，先在UI线程置位"正在异步解码"状态，
    //确保UI线程在任务执行期间不会读取/合并工作线程正在写入的解码中间数据
    pAsyncDecoder->m_pImageData->SetAsyncDecoding(true);

    //放入子线程中，开始解码
    size_t nTaskId = threadManager.PostTask(nThreadIdentifier, AsyncDecodeImageFunction);
    if (nTaskId == 0) {
        //任务提交失败，恢复状态，避免图片数据一直处于"正在解码"状态
        pAsyncDecoder->m_pImageData->SetAsyncDecoding(false);
        pAsyncDecoder->m_nTaskId = 0;
        return;
    }
    pAsyncDecoder->m_nTaskId = nTaskId;
    pAsyncDecoder->m_pImageData->SetAsyncDecodeTaskId(nTaskId);
}

bool Control::IsAsyncDecodeWindowOpen(const std::shared_ptr<TAsyncImageDecode>& pAsyncDecoder)
{
    if ((pAsyncDecoder == nullptr) || (pAsyncDecoder->m_pImageData == nullptr)) {
        return false;
    }
    std::shared_ptr<IAnimationImage> pAnimationImage = pAsyncDecoder->m_pImageData->GetImageAnimation();
    if (pAnimationImage == nullptr) {
        return true;
    }
    const uint32_t nFrameCount = pAnimationImage->GetFrameCount();
    if (nFrameCount == 0) {
        return false;
    }
    //已经解码的帧数
    const uint32_t nDecodedCount = pAnimationImage->GetDecodedFrameIndex() + 1;
    if (nDecodedCount >= nFrameCount) {
        return false;
    }
    //当前的播放位置
    uint32_t nCurFrameIndex = 0;
    if (pAsyncDecoder->m_pImage != nullptr) {
        nCurFrameIndex = pAsyncDecoder->m_pImage->GetCurrentFrameIndex();
    }
    if (nCurFrameIndex >= nFrameCount) {
        nCurFrameIndex = 0;
    }
    //播放位置之后已经解码的帧数，达到窗口大小时暂停解码
    const uint32_t nDecodedAhead = (nDecodedCount > nCurFrameIndex) ? (nDecodedCount - nCurFrameIndex) : 0;
    return nDecodedAhead < kAsyncDecodeLookahead;
}

void Control::StartAsyncDecodeImage(Image& duiImage, const std::shared_ptr<ImageInfo>& imageInfo, const DString& imagePath) const
{
    GlobalManager::Instance().AssertUIThread();
    if (imageInfo == nullptr) {
        return;
    }
    std::shared_ptr<IImage> pImageData = imageInfo->GetImageData();
    if (pImageData == nullptr) {
        return;
    }
    if (pImageData->GetAsyncDecodeTaskId() != 0) {
        //同一份图片数据被多个控件共享时(缓存命中)，可能已经存在解码任务：
        //此时不能重复提交，否则多个工作线程会并发解码同一份数据，产生数据竞争
        return;
    }
    std::shared_ptr<TAsyncImageDecode> pAsyncDecoder = std::make_shared<TAsyncImageDecode>();
    pAsyncDecoder->m_nTaskId = 0;
    pAsyncDecoder->m_pImageData = std::move(pImageData);
    pAsyncDecoder->m_imageKey = imageInfo->GetImageKey();
    pAsyncDecoder->m_pControl = const_cast<Control*>(this);
    pAsyncDecoder->m_pImage = &duiImage;
    pAsyncDecoder->m_imagePath = imagePath;
    AsyncDecodeImageData(pAsyncDecoder);
}

void Control::RequestAsyncDecodeImage(Image* pImage)
{
    GlobalManager::Instance().AssertUIThread();
    if (pImage == nullptr) {
        return;
    }
    const std::shared_ptr<ImageInfo>& imageInfo = pImage->GetImageInfo();
    if (imageInfo == nullptr) {
        return;
    }
    std::shared_ptr<IImage> pImageData = imageInfo->GetImageData();
    if (pImageData == nullptr) {
        return;
    }
    if (!pImageData->IsAsyncDecodeEnabled() || pImageData->IsAsyncDecodeFinished()) {
        //不支持异步解码，或者已经解码完成
        return;
    }
    if (pImageData->GetAsyncDecodeTaskId() != 0) {
        //已经有解码任务在队列中/执行中，无需重复提交
        return;
    }
    //异步解码尚未完成：启动（或继续）异步解码任务
    StartAsyncDecodeImage(*pImage, imageInfo, pImage->GetImagePath());
}

bool Control::LoadImageInfo(Image& duiImage, bool bPaintImage) const
{
    GlobalManager::Instance().AssertUIThread();
    //DPI缩放百分比
    const uint32_t nLoadDpiScale = Dpi().GetDisplayScaleFactor();
    if (duiImage.GetImageInfo() != nullptr) {
        //如果图片缓存存在，并且DPI缩放百分比没变化，则不再加载（当图片变化的时候，会清空这个缓存）
        if (duiImage.GetImageInfo()->GetLoadDpiScale() == nLoadDpiScale) {
            return true;
        }        
    }
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow == nullptr) {
        return false;
    }

    if (duiImage.HasImageError()) {
        //如果图片加载失败，则不重新加载该图片
        return false;
    }

    DString sImagePath = duiImage.GetImagePath();
    if (duiImage.GetImageAttribute().IsAssertEnabled()) {
        ASSERT(!sImagePath.empty());
    }
    if (sImagePath.empty()) {
        //图片资源路径为空，标记加载失败
        duiImage.SetImageError(true);
        FireImageEvent(&duiImage, sImagePath, true, true, false);
        return false;
    }
    ImageLoadPath imageLoadPath; //图片加载路径信息
    imageLoadPath.m_pathType = ImageLoadPathType::kUnknownPath;    
    IconManager& iconManager = GlobalManager::Instance().Icon();
    if (iconManager.IsIconString(sImagePath)) {
        uint32_t nIconID = iconManager.GetIconID(sImagePath);
        if (iconManager.IsImageString(nIconID)) {
            //资源图片路径（一次性更新，更新后iconManager.IsIconString就是false了）
            DString iconImageString = iconManager.GetImageString(nIconID);
            ASSERT(!iconImageString.empty());
            DString oldImageString = duiImage.GetImageString();
            duiImage.SetImageString(iconImageString, pWindow->Dpi());
            duiImage.UpdateImageAttribute(oldImageString, pWindow->Dpi());
            sImagePath = duiImage.GetImagePath();//更新图片路径为资源指定的路径
            ASSERT(!sImagePath.empty());
            if (sImagePath.empty()) {
                //图片资源路径为空，标记加载失败
                duiImage.SetImageError(true);
                FireImageEvent(&duiImage, sImagePath, true, true, false);
                return false;
            }
        }
        else {
            //ICON图标数据，虚拟路径
            imageLoadPath.m_pathType = ImageLoadPathType::kVirtualPath;
        }
    }
    if (imageLoadPath.m_pathType == ImageLoadPathType::kVirtualPath) {
        //ICON图标数据，虚拟路径
        imageLoadPath.m_imageFullPath = sImagePath;
    }
    else {
        //非图标数据：获取图片资源的完整路径（磁盘绝对路径或者zip压缩包内的相对路径）
        FilePath resPath(sImagePath);
        bool bLocalPath = true;
        bool bResPath = true;
        const FilePath windowResPath = pWindow->GetResourcePath();
        const FilePath windowXmlPath = pWindow->GetXmlPath();
        FilePath imageFullPath = GlobalManager::Instance().GetExistsResFullPath(windowResPath, windowXmlPath, resPath, this, bLocalPath, bResPath);
        if (!imageFullPath.IsEmpty()) {
            //注意：这里必须直接赋值FilePath，不能经过NativePathA()中转：
            //非Unicode编译时NativePathA()返回的是本地Ansi编码的字符串，而FilePath的内部数据是UTF16，
            //把Ansi字符串当作UTF-8字符串转换会导致含中文等字符的路径转换失败（得到空路径），
            //从而出现"程序路径含中文时图片等资源加载失败"的问题
            imageLoadPath.m_imageFullPath = imageFullPath;
            if (bLocalPath) {
                if (bResPath) {
                    imageLoadPath.m_pathType = ImageLoadPathType::kLocalResPath;
                }
                else {
                    imageLoadPath.m_pathType = ImageLoadPathType::kLocalPath;
                }
            }
            else {
                imageLoadPath.m_pathType = ImageLoadPathType::kZipResPath;
            }
        }
    }
    if (duiImage.GetImageAttribute().IsAssertEnabled()) {
        ASSERT(!imageLoadPath.m_imageFullPath.IsEmpty());
    }
    if (imageLoadPath.m_imageFullPath.IsEmpty()) {
        //图片资源文件不存在, 标记加载失败
        duiImage.SetImageError(true);
        FireImageEvent(&duiImage, imageLoadPath.m_imageFullPath.ToString(), true, true, false);
        return false;
    }

    ImageLoadParam imageLoadParam = duiImage.GetImageLoadParam();
    imageLoadParam.SetLoadDpiScale(nLoadDpiScale);  //设置加载的DPI百分比
    imageLoadParam.SetImageLoadPath(imageLoadPath); //设置图片资源的路径
    std::shared_ptr<ImageInfo> imageInfo = duiImage.GetImageInfo();
    if ((imageInfo == nullptr) ||
        (imageInfo->GetLoadKey() != imageLoadParam.GetLoadKey(nLoadDpiScale))) {
        //第1种情况：如果图片没有加载则执行加载图片；
        //第2种情况：如果图片发生变化，则重新加载该图片        

        //是否开启图片加载优化(以最小的比例加载图片，占有内存最少，绘制速度最快)，开启条件总结为：
        //1. 仅当绘制时加载图片可以开启该项优化，因为此时加载的图片，改变加载比例时只影响图片的显示效果，并不影响控件和图片的布局
        //2. 如果图片指定了不支持DPI自适应（dpi_scale="false"），那么关闭该项优化
        //3. 如果绘制属性指定为平铺（xtiled="true" 或者 ytiled="true"），那么关闭该项优化
        //4. 如果绘制属性指定为阴影（window_shadow_mode="true"），那么关闭该项优化
        //5. 如果绘制属性指定为自适应（adaptive_dest_rect="true"），那么关闭该项优化
        //6. 如果绘制属性指定为九宫格绘制（corner="left,top,right,bottom"），那么关闭该项优化
        bool bEnableImageLoadSizeOpt = bPaintImage;
        if (duiImage.GetImageAttribute().IsTiledDraw() ||
            duiImage.GetImageAttribute().m_bWindowShadowMode ||
           !duiImage.GetImageAttribute().m_bImageDpiScaleEnabled ||
            duiImage.GetImageAttribute().m_bAdaptiveDestRect ||
            duiImage.GetImageAttribute().HasImageCorner()) {
            bEnableImageLoadSizeOpt = false;
        }
        
        uint32_t nImageSetWidth = 0;
        uint32_t nImageSetHeight = 0;
        if (imageLoadParam.GetImageFixedSize(nImageSetWidth, nImageSetHeight)) {
            //如果图片指定了宽度或者高度(举例:width="100" 或 height="100"这种)，可以在加载时，计算最适合的缩放比，以提高效率，但不会有影响
            imageLoadParam.SetMaxDestRectSize(UiSize((int32_t)nImageSetWidth, (int32_t)nImageSetHeight));
        }
        else if (bEnableImageLoadSizeOpt) {
            //绘制阶段加载的图片，不需要图片宽高来确定目标区域，可做加载优化（对于大图，可以加载一个小图，保证绘制质量的情况下，提高绘制速度，并减少内存占用）
            imageLoadParam.SetMaxDestRectSize(UiSize(GetRect().Width(), GetRect().Height()));
        }

        std::weak_ptr<WeakFlag> windowFlag = pWindow->GetWeakFlag();
        SvgReplaceColorCallbackFunction svgReplaceColorCallback = [windowFlag, pWindow](const DString& strColor) {
            UiColor color;
            if (!windowFlag.expired()) {
                color = Control::PrivateGetUiColor(strColor, pWindow);
            }
            else {
                color = Control::PrivateGetUiColor(strColor, nullptr);
            }
            return color;
            };

        bool bImageDataFromCache = false;
        imageInfo = GlobalManager::Instance().Image().GetImage(imageLoadParam, svgReplaceColorCallback, bImageDataFromCache);
        duiImage.SetImageInfo(imageInfo);
        if (imageInfo != nullptr) {
            //检查并启动多线程解码，在子线程中解码图片数据
            if (!bImageDataFromCache) {
                //重新加载的图片
                StartAsyncDecodeImage(duiImage, imageInfo, imageLoadPath.m_imageFullPath.ToString());
            }
            else {
                //从缓存中获取的图片：如果尚未完成解码，则继续解码
                std::shared_ptr<IImage> pImageData = imageInfo->GetImageData();
                if ((pImageData != nullptr) &&
                    pImageData->IsAsyncDecodeEnabled() &&
                    !pImageData->IsAsyncDecodeFinished()) {
                    StartAsyncDecodeImage(duiImage, imageInfo, imageLoadPath.m_imageFullPath.ToString());
                }
            }
        }
    }
    if (imageInfo == nullptr) {
        //标记加载失败
        duiImage.SetImageError(true);
    }

    //图片加载结果的回调事件（异步）
    bool bLoadError = (imageInfo == nullptr);
    FireImageEvent(&duiImage, imageLoadPath.m_imageFullPath.ToString(), true, bLoadError, false);
    return imageInfo ? true : false;
}

void Control::FireImageEvent(Image* pImagePtr, const DString& imageFilePath, bool bLoadImage, bool bLoadError, bool bDecodeError) const
{
    if (pImagePtr == nullptr) {
        return;
    }
    if (!bLoadImage) {
        //标记解码完成事件已经通知
        pImagePtr->SetDecodeEventFired(true);
    }
    ControlPtr pControl(const_cast<Control*>(this));        //图片关联控件
    ControlPtrT<Image> pImage(pImagePtr);                   //图片资源接口

    ImageDecodeResult decodeResult;
    decodeResult.m_pControl = pControl.get();               //图片关联控件
    decodeResult.m_pImage = pImage.get();                   //图片资源接口
    decodeResult.m_imageFilePath = imageFilePath;           //图片路径
    decodeResult.m_imageName = pImage->GetImageName();      //图片名称，唯一ID
    decodeResult.m_bBkImage = (GetBkImagePtr() == pImagePtr);   //该图片是否为背景图片
    decodeResult.m_bLoadError = bLoadError;                     //该图片是否存在加载错误
    decodeResult.m_bDecodeError = bDecodeError;                 //该图片是否存在数据解码错误

    auto LoadImageCallback = [pControl, pImage, bLoadImage, decodeResult]() {
            if ((pControl != nullptr) && (pImage != nullptr)) {
                if (bLoadImage) {
                    pControl->SendEvent(kEventImageLoad, (WPARAM)&decodeResult);
                }
                else {
                    pControl->SendEvent(kEventImageDecode, (WPARAM)&decodeResult);
                }
            }
        };
    GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, LoadImageCallback);
}

void Control::ClearImageCache()
{
    StateImageMap* pImageMap = GetStateImageMap();
    if (pImageMap != nullptr) {
        pImageMap->ClearImageCache();
    }
    //非激活状态的图片同样需要清理缓存：切换颜色主题后，SVG的换色结果会变化
    TInactiveState* pInactiveState = GetInactiveState();
    if ((pInactiveState != nullptr) && (pInactiveState->m_pStateImages != nullptr)) {
        pInactiveState->m_pStateImages->ClearImageCache();
    }
    if (m_pBkImage != nullptr) {
        m_pBkImage->ClearImageCache();
    }
}

void Control::AttachEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID)
{
    EventMap& attachEventMap = GetAttachEventMap();
    attachEventMap[eventType].AddEventCallback(callback, callbackID);
    if ((eventType == kEventContextMenu) || (eventType == kEventAll)) {
        SetContextMenuUsed(true);
    }
}

void Control::DetachEvent(EventType eventType)
{
    if (!HasAttachEventMap()) {
        return;
    }
    EventMap& attachEventMap = GetAttachEventMap();
    auto event = attachEventMap.find(eventType);
    if (event != attachEventMap.end()) {
        attachEventMap.erase(event);
    }
    if ((eventType == kEventContextMenu) || (eventType == kEventAll)) {
        if ((attachEventMap.find(kEventAll) == attachEventMap.end()) &&
            (attachEventMap.find(kEventContextMenu) == attachEventMap.end())) {
            SetContextMenuUsed(false);
        }
    }
}

void Control::DetachEventByID(EventCallbackID callbackID)
{
    if (!HasAttachEventMap()) {
        return;
    }
    EventMap& attachEventMap = GetAttachEventMap();
    EventUtils::RemoveEventCallbackByID(attachEventMap, callbackID);
}

void Control::DetachEventByID(EventType eventType, EventCallbackID callbackID)
{
    if (!HasAttachEventMap()) {
        return;
    }
    EventMap& attachEventMap = GetAttachEventMap();
    EventUtils::RemoveEventCallbackByID(attachEventMap, eventType, callbackID);
}

bool Control::HasEvent(EventType eventType) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    const EventMap& eventMap = m_pEventMapData->m_attachEvent;
    return eventMap.find(eventType) != eventMap.end();
}

bool Control::HasEventByID(EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    const EventMap& eventMap = m_pEventMapData->m_attachEvent;
    return EventUtils::HasEventCallbackByID(eventMap, callbackID);
}

bool Control::HasEventByID(EventType eventType, EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    const EventMap& eventMap = m_pEventMapData->m_attachEvent;
    return EventUtils::HasEventCallbackByID(eventMap, eventType, callbackID);
}

void Control::AttachXmlEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID)
{
    EventMap& xmlEventMap = GetXmlEventMap();
    xmlEventMap[eventType].AddEventCallback(callback, callbackID);
}

void Control::DetachXmlEvent(EventType eventType)
{
    if (!HasXmlEventMap()) {
        return;
    }
    EventMap& xmlEventMap = GetXmlEventMap();
    auto event = xmlEventMap.find(eventType);
    if (event != xmlEventMap.end()) {
        xmlEventMap.erase(event);
    }
}

void Control::DetachXmlEventByID(EventCallbackID callbackID)
{
    if (!HasXmlEventMap()) {
        return;
    }
    EventMap& xmlEventMap = GetXmlEventMap();
    EventUtils::RemoveEventCallbackByID(xmlEventMap, callbackID);
}

void Control::DetachXmlEventByID(EventType eventType, EventCallbackID callbackID)
{
    if (!HasXmlEventMap()) {
        return;
    }
    EventMap& xmlEventMap = GetXmlEventMap();
    EventUtils::RemoveEventCallbackByID(xmlEventMap, eventType, callbackID);
}

bool Control::HasXmlEvent(EventType eventType) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pXmlEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pXmlEvent;
    return eventMap.find(eventType) != eventMap.end();
}

bool Control::HasXmlEventByID(EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pXmlEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pXmlEvent;
    return EventUtils::HasEventCallbackByID(eventMap, callbackID);
}

bool Control::HasXmlEventByID(EventType eventType, EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pXmlEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pXmlEvent;
    return EventUtils::HasEventCallbackByID(eventMap, eventType, callbackID);
}

void Control::AttachBubbledEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID)
{
    EventMap& bubbledEventMap = GetBubbledEventMap();
    bubbledEventMap[eventType].AddEventCallback(callback, callbackID);
}

void Control::DetachBubbledEvent(EventType eventType)
{
    if (!HasBubbledEventMap()) {
        return;
    }
    EventMap& bubbledEventMap = GetBubbledEventMap();
    auto event = bubbledEventMap.find(eventType);
    if (event != bubbledEventMap.end()) {
        bubbledEventMap.erase(eventType);
    }
}

void Control::DetachBubbledEventByID(EventCallbackID callbackID)
{
    if (!HasBubbledEventMap()) {
        return;
    }
    EventMap& bubbledEventMap = GetBubbledEventMap();
    EventUtils::RemoveEventCallbackByID(bubbledEventMap, callbackID);
}

void Control::DetachBubbledEventByID(EventType eventType, EventCallbackID callbackID)
{
    if (!HasBubbledEventMap()) {
        return;
    }
    EventMap& bubbledEventMap = GetBubbledEventMap();
    EventUtils::RemoveEventCallbackByID(bubbledEventMap, eventType, callbackID);
}

bool Control::HasBubbledEvent(EventType eventType) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pBubbledEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pBubbledEvent;
    return eventMap.find(eventType) != eventMap.end();
}

bool Control::HasBubbledEventByID(EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pBubbledEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pBubbledEvent;
    return EventUtils::HasEventCallbackByID(eventMap, callbackID);
}

bool Control::HasBubbledEventByID(EventType eventType, EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pBubbledEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pBubbledEvent;
    return EventUtils::HasEventCallbackByID(eventMap, eventType, callbackID);
}

void Control::AttachXmlBubbledEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID)
{
    EventMap& xmlBubbledEventMap = GetXmlBubbledEventMap();
    xmlBubbledEventMap[eventType].AddEventCallback(callback, callbackID);
}

void Control::DetachXmlBubbledEvent(EventType eventType)
{
    if (!HasXmlBubbledEventMap()) {
        return;
    }
    EventMap& xmlBubbledEventMap = GetXmlBubbledEventMap();
    auto event = xmlBubbledEventMap.find(eventType);
    if (event != xmlBubbledEventMap.end())    {
        xmlBubbledEventMap.erase(eventType);
    }
}

void Control::DetachXmlBubbledEventByID(EventCallbackID callbackID)
{
    if (!HasXmlBubbledEventMap()) {
        return;
    }
    EventMap& xmlBubbledEventMap = GetXmlBubbledEventMap();
    EventUtils::RemoveEventCallbackByID(xmlBubbledEventMap, callbackID);
}

void Control::DetachXmlBubbledEventByID(EventType eventType, EventCallbackID callbackID)
{
    if (!HasXmlBubbledEventMap()) {
        return;
    }
    EventMap& xmlBubbledEventMap = GetXmlBubbledEventMap();
    EventUtils::RemoveEventCallbackByID(xmlBubbledEventMap, eventType, callbackID);
}

bool Control::HasXmlBubbledEvent(EventType eventType) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pXmlBubbledEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pXmlBubbledEvent;
    return eventMap.find(eventType) != eventMap.end();
}

bool Control::HasXmlBubbledEventByID(EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pXmlBubbledEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pXmlBubbledEvent;
    return EventUtils::HasEventCallbackByID(eventMap, callbackID);
}

bool Control::HasXmlBubbledEventByID(EventType eventType, EventCallbackID callbackID) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (m_pEventMapData->m_pXmlBubbledEvent == nullptr) {
        return false;
    }
    const EventMap& eventMap = *m_pEventMapData->m_pXmlBubbledEvent;
    return EventUtils::HasEventCallbackByID(eventMap, eventType, callbackID);
}

bool Control::FireAllEvents(const EventArgs& msg)
{
    if (msg.IsSenderExpired()) {
        return false;
    }
    bool bRet = FireNormalEvents(msg);
    if (bRet) {
        bRet = FireBubbledEvents(msg);
    }
    return bRet;
}

bool Control::FireNormalEvents(const EventArgs & msg)
{
    if (msg.IsSenderExpired()) {
        return false;
    }
    //备注：EventMap 和 XmlEventMap里面的回调函数，需要校验消息的发送者是否为控件自身
    if (msg.GetSender() != this) {
        return true;
    }
    std::weak_ptr<WeakFlag> weakflag = GetWeakFlag();
    bool bRet = true;//当值为false时，就不再调用回调函数和处理函数
    if (bRet && HasAttachEventMap() && !GetAttachEventMap().empty()) {
        const EventMap& attachEventMap = GetAttachEventMap();
        auto callback = attachEventMap.find(msg.eventType);
        if (callback != attachEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }

        callback = attachEventMap.find(kEventAll);
        if (callback != attachEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }
    }

    if (bRet && HasXmlEventMap() && !GetXmlEventMap().empty()) {
        const EventMap& xmlEventMap = GetXmlEventMap();
        auto callback = xmlEventMap.find(msg.eventType);
        if (callback != xmlEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }

        callback = xmlEventMap.find(kEventAll);
        if (callback != xmlEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }
    }
    return bRet && !weakflag.expired();
}

bool Control::FireBubbledEvents(const EventArgs& msg)
{
    if (msg.IsSenderExpired()) {
        return false;
    }
    //备注：BubbledEventMap 和 XmlBubbledEventMap里面的回调函数，不需要校验消息的发送者是否为控件自身
    std::weak_ptr<WeakFlag> weakflag = GetWeakFlag();
    bool bRet = true;//当值为false时，就不再调用回调函数和处理函数    
    if (bRet && HasBubbledEventMap() && !GetBubbledEventMap().empty()) {
        const EventMap& bubbledEventMap = GetBubbledEventMap();
        auto callback = bubbledEventMap.find(msg.eventType);
        if (callback != bubbledEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }

        callback = bubbledEventMap.find(kEventAll);
        if (callback != bubbledEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }
    }

    if (bRet && HasXmlBubbledEventMap() && !GetXmlBubbledEventMap().empty()) {
        const EventMap& xmlBubbledEventMap = GetXmlBubbledEventMap();
        auto callback = xmlBubbledEventMap.find(msg.eventType);
        if (callback != xmlBubbledEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }

        callback = xmlBubbledEventMap.find(kEventAll);
        if (callback != xmlBubbledEventMap.end()) {
            bRet = callback->second(msg);
        }
        if (weakflag.expired() || msg.IsSenderExpired()) {
            return false;
        }
    }
    return bRet && !weakflag.expired();
}

bool Control::HasEventCallback(EventType eventType) const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    if (!m_pEventMapData->m_attachEvent.empty()) {
        const EventMap& eventMap = m_pEventMapData->m_attachEvent;
        if (eventMap.find(eventType) != eventMap.end()) {
            return true;
        }
    }
    if (m_pEventMapData->m_pXmlEvent != nullptr){
        const EventMap& eventMap = *m_pEventMapData->m_pXmlEvent;
        if (!eventMap.empty() && eventMap.find(eventType) != eventMap.end()) {
            return true;
        }
    }
    if (m_pEventMapData->m_pBubbledEvent != nullptr) {
        const EventMap& eventMap = *m_pEventMapData->m_pBubbledEvent;
        if (!eventMap.empty() && eventMap.find(eventType) != eventMap.end()) {
            return true;
        }
    }
    if (m_pEventMapData->m_pXmlBubbledEvent != nullptr) {
        const EventMap& eventMap = *m_pEventMapData->m_pXmlBubbledEvent;
        if (!eventMap.empty() && eventMap.find(eventType) != eventMap.end()) {
            return true;
        }
    }
    return false;
}

bool Control::HasUiColor(const DString& colorName) const
{
    if (colorName.empty()) {
        return false;
    }
    return !GetUiColor(colorName).IsEmpty();
}

UiColor Control::GetUiColor(const DString& colorName) const
{
    return Control::PrivateGetUiColor(colorName, GetWindow());
}

UiColor Control::PrivateGetUiColor(const DString& colorName2, Window* pWindow)
{
    if (colorName2.empty()) {
        return UiColor();
    }

    //别名优先，由于需要保留历史兼容性问题(比如原代码中使用了"red"这种颜色值，需要被覆盖掉)
    DString colorName = GlobalManager::Instance().GetAliasValue(colorName2);
    if (colorName.empty()) {
        colorName = colorName2;
    }
    UiColor color;
    if (colorName.empty()) {
        return color;
    }
    if (colorName.at(0) == _T('#')) {
        //优先级1：以'#'字符开头，直接指定颜色值，举例：#FFFFFFFF
        color = GlobalManager::Instance().Color().ConvertToUiColor(colorName);
    }
    if (color.IsEmpty()) {
        if (pWindow != nullptr) {
            //优先级2：获取在配置XML中的<Window>节点中定义子节点<ThemeColor>指定的颜色
            color = pWindow->GetThemeColor(colorName);
        }
    }
    if (color.IsEmpty()) {
        //优先级3：获取在global.xml中的<Global>节点中定义子节点<ThemeColor>指定的颜色
        color = GlobalManager::Instance().Color().GetColor(colorName);
    }
    if (color.IsEmpty()) {
        //优先级4：直接指定预定义的颜色别名
        color = StandardColorMap::Instance().GetColor(colorName);
    }
    ASSERT(!color.IsEmpty());
    return color;
}

DString Control::GetColorString(const UiColor& color) const
{
    return StandardColorMap::ColorToHex(color);
}

bool Control::HasBoxShadow() const
{
    if ((m_pOtherData != nullptr) && (m_pOtherData->m_pBoxShadow != nullptr)) {
        return m_pOtherData->m_pBoxShadow->HasShadow();
    }
    return false;
}

UiRect Control::GetBoxShadowExpandedRect(const UiRect& rc) const
{
    if ((m_pOtherData != nullptr) &&
        (m_pOtherData->m_pBoxShadow != nullptr) &&
         m_pOtherData->m_pBoxShadow->HasShadow()) {
        return m_pOtherData->m_pBoxShadow->GetExpandedRect(rc);
    }
    return rc;
}

bool Control::IsSelectableType() const
{
    return false;
}

bool Control::IsWantTab() const
{
    return false;
}

bool Control::CanPlaceCaptionBar() const
{
    return false;
}

bool Control::CheckVisibleAncestor(void) const
{
    bool isVisible = IsVisible();
    if (isVisible) {
        Control* parent = GetParent();
        while (parent != nullptr)
        {
            if (!parent->IsVisible()) {
                isVisible = false;
                break;
            }
            parent = parent->GetParent();
        }
    }
    return isVisible;
}

bool Control::IsKeyDown(const EventArgs& msg, ModifierKey modifierKey) const
{
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow != nullptr) {
        return pWindow->IsKeyDown(msg, modifierKey);
    }
    return false;
}

void Control::EnsureNoFocus()
{
    Window* pWindow = GetWindow();
    if ((pWindow != nullptr) && pWindow->GetFocusControl() != nullptr) {
        if (pWindow->GetFocusControl() == this) {
            pWindow->SetFocusControl(nullptr);
        }
    }
}

bool Control::MousePosToLayoutPos(const UiPoint& ptMouse, UiPoint& ptLayoutPos)
{
    ptLayoutPos.x = 0;
    ptLayoutPos.y = 0;
    UiPoint pt(ptMouse);
    pt.Offset(GetScrollOffsetInScrollBox()); //将鼠标的客户区坐标转换为控件坐标
    UiRect rcRect = GetRect();
    if (rcRect.ContainsPt(pt)) {
        //表示鼠标在控件范围内
        ptLayoutPos.x = pt.x - rcRect.left;
        ptLayoutPos.y = pt.y - rcRect.top;
        return true;
    }
    return false;
}

bool Control::ScreenToClient(UiPoint& pt)
{
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return false;
    }
    pWindow->ScreenToClient(pt);
    return true;
}

bool Control::ClientToScreen(UiPoint& pt)
{
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return false;
    }
    pWindow->ClientToScreen(pt);
    return true;
}

void Control::SetPaintOrder(uint8_t nPaintOrder)
{
    m_nPaintOrder = nPaintOrder;
}

uint8_t Control::GetPaintOrder() const
{
    return m_nPaintOrder;
}

IFont* Control::GetIFontById(const DString& strFontId) const
{
    return GlobalManager::Instance().Font().GetIFont(strFontId, this->Dpi());
}

void Control::SetAnimationMode(bool bAnimationMode)
{
    m_bAnimationMode = bAnimationMode;
}

bool Control::IsAnimationMode() const
{
    return m_bAnimationMode;
}

bool Control::HasDestroyEventCallback() const
{
    if (m_pEventMapData == nullptr) {
        return false;
    }
    const EventMap& eventMap = m_pEventMapData->m_attachEvent;
    return eventMap.find(kEventDestroy) != eventMap.end();
}

EventMap& Control::GetAttachEventMap()
{
    if (m_pEventMapData == nullptr) {
        m_pEventMapData = std::make_unique<TEventMapData>();
    }
    return m_pEventMapData->m_attachEvent;
}

bool Control::HasAttachEventMap() const
{
    return m_pEventMapData != nullptr;
}

EventMap& Control::GetXmlEventMap()
{
    if (m_pEventMapData == nullptr) {
        m_pEventMapData = std::make_unique<TEventMapData>();
    }
    if (m_pEventMapData->m_pXmlEvent == nullptr) {
        m_pEventMapData->m_pXmlEvent = new EventMap;
    }
    return *m_pEventMapData->m_pXmlEvent;
}

bool Control::HasXmlEventMap() const
{
    return (m_pEventMapData != nullptr) && (m_pEventMapData->m_pXmlEvent != nullptr);
}

EventMap& Control::GetBubbledEventMap()
{
    if (m_pEventMapData == nullptr) {
        m_pEventMapData = std::make_unique<TEventMapData>();
    }
    if (m_pEventMapData->m_pBubbledEvent == nullptr) {
        m_pEventMapData->m_pBubbledEvent = new EventMap;
    }
    return *m_pEventMapData->m_pBubbledEvent;
}

bool Control::HasBubbledEventMap() const
{
    return (m_pEventMapData != nullptr) && (m_pEventMapData->m_pBubbledEvent != nullptr);
}

EventMap& Control::GetXmlBubbledEventMap()
{
    if (m_pEventMapData == nullptr) {
        m_pEventMapData = std::make_unique<TEventMapData>();
    }
    if (m_pEventMapData->m_pXmlBubbledEvent == nullptr) {
        m_pEventMapData->m_pXmlBubbledEvent = new EventMap;
    }
    return *m_pEventMapData->m_pXmlBubbledEvent;
}

bool Control::HasXmlBubbledEventMap() const
{
    return (m_pEventMapData != nullptr) && (m_pEventMapData->m_pXmlBubbledEvent != nullptr);
}

void Control::SetEnableDragDrop(bool bEnable)
{
    CheckDragDropData().m_bDragDropEnabled = bEnable;
}

bool Control::IsEnableDragDrop() const
{
    TOtherData* pOtherData = GetOtherData();
    return (pOtherData != nullptr) && (pOtherData->m_pDragDropData != nullptr) &&
           pOtherData->m_pDragDropData->m_bDragDropEnabled;
}

void Control::SetEnableDropFile(bool bEnable)
{
    TDragDropData& dragDropData = CheckDragDropData();
    dragDropData.m_bDropFileEnabled = bEnable;
    dragDropData.m_bDropFileEnabledDefined = true;
}

bool Control::IsEnableDropFile() const
{
    TOtherData* pOtherData = GetOtherData();
    if ((pOtherData != nullptr) && (pOtherData->m_pDragDropData != nullptr)) {
        if (pOtherData->m_pDragDropData->m_bDropFileEnabledDefined) {
            return pOtherData->m_pDragDropData->m_bDropFileEnabled;
        }
        else {
            return pOtherData->m_pDragDropData->m_bDragDropEnabled;
        }
    }
    return false;
}

void Control::SetDropFileTypes(const DString& fileTypes)
{
    CheckDragDropData().m_dropFileTypes = fileTypes;
}

DString Control::GetDropFileTypes() const
{
    DString fileTypes;
    TOtherData* pOtherData = GetOtherData();
    if ((pOtherData != nullptr) && (pOtherData->m_pDragDropData != nullptr)) {
        fileTypes = pOtherData->m_pDragDropData->m_dropFileTypes.c_str();
    }
    return fileTypes;
}

ControlDropTarget_Windows* Control::GetControlDropTarget()
{
#if defined (DUILIB_BUILD_FOR_WIN) && !defined (DUILIB_BUILD_FOR_SDL)
    if (IsEnableDragDrop() && IsEnabled()) {
        TDragDropData& dragDropData = CheckDragDropData();
        dragDropData.m_pDropTargetWindows = std::make_shared<ControlDropTargetImpl_Windows>(this);
        return dragDropData.m_pDropTargetWindows.get();
    }
#endif
    return nullptr;
}

ControlDropTarget_SDL* Control::GetControlDropTarget_SDL()
{
#ifdef DUILIB_BUILD_FOR_SDL
    if (IsEnableDragDrop() && IsEnabled()) {
        TDragDropData& dragDropData = CheckDragDropData();
        dragDropData.m_pDropTargetSDL = std::make_shared<ControlDropTargetImpl_SDL>(this);
        return dragDropData.m_pDropTargetSDL.get();
    }
#endif
    return nullptr;
}

} // namespace ui
