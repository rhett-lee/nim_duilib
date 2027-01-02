#ifndef UI_CORE_CONTROL_H_
#define UI_CORE_CONTROL_H_

#include "duilib/Core/PlaceHolder.h"
#include "duilib/Core/BoxShadow.h"
#include "duilib/Core/Keyboard.h"
#include "duilib/Core/EventArgs.h"
#include "duilib/Animation/EasingFunctions.h"

namespace ui 
{
    class Control;
    class ControlLoading;
    class Image;
    class ImageInfo;
    class IMatrix;
    class StateColorMap;
    class StateColorMap2;
    class StateImageMap;
    class AnimationManager;
    class AnimationPlayer;
    class IRender;
    class IBitmap;
    class IPath;
    class IFont;
    class AutoClip;
    class ControlDropTarget_Windows;
    class ControlDropTarget_SDL;
    class ControlDropTargetImpl_Windows;
    class ControlDropTargetImpl_SDL;
    class Menu;

    typedef Control* (* FINDCONTROLPROC)(Control*, void*);

/** 上下文菜单项被激活的回调函数原型(便捷绑定接口 Control::AttachPopupMenu 使用)
* @param [in] itemName 菜单项的名称(即菜单XML中的name属性，相当于命令ID)
* @param [in] nItemIndex 菜单项的索引序号(从0开始的序号)
*/
typedef std::function<void (const DString& itemName, size_t nItemIndex)> ContextMenuActionEvent;

/** 上下文菜单创建后的回调函数原型(便捷绑定接口 Control::AttachPopupMenu 使用)
*  在菜单加载完成、弹出之后调用，用于动态增删菜单项、设置菜单项的勾选/禁用状态等
* @param [in] pMenu 菜单接口(仅在回调期间有效，不可长期保存)
* @param [in] pSender 触发菜单的控件(即调用 Control::AttachPopupMenu 的控件)
*/
typedef std::function<void (Menu* pMenu, Control* pSender)> ContextMenuCreatingEvent;

/** 控件基类(相当于Widget)
*/
class DUILIB_API Control: public PlaceHolder
{
    typedef PlaceHolder BaseClass;
public:
    explicit Control(Window* pWindow);
    Control(const Control& r) = delete;
    Control& operator=(const Control& r) = delete;
    virtual ~Control() override;

    /** 获取控件类型
    */
    virtual DString GetType() const override;

    /// 图形相关
    /** 获取背景颜色
     * @return 返回背景颜色的字符串，该值在 global.xml 中定义
     */
    DString GetBkColor() const;

    /** 设置背景颜色
     * @param [in] strColor 要设置的背景颜色值，该值必须在 global.xml 中存在
     */
    void SetBkColor(const DString& strColor);

    /** 设置背景颜色
     * @param [in] color 要设置的背景颜色值
     */
    void SetBkColor(const UiColor& color);

    /** 设置第二背景色（实现渐变背景色）
     * @param [in] strColor 要设置的背景颜色值，该值必须在 global.xml 中存在
     */
    void SetBkColor2(const DString& strColor);

    /** 设置第二背景色（实现渐变背景色）
     * @param [in] color 要设置的背景颜色值
     */
    void SetBkColor2(const UiColor& color);

    /** 获取第二背景色（实现渐变背景色）
     */
    DString GetBkColor2() const;

    /** 设置第二背景色的方向
     * @param [in] direction 第二背景色的方向："1": 左->右，"2": 上->下，"3": 左上->右下，"4": 右上->左下
     */
    void SetBkColor2Direction(const DString& direction);

    /** 获取第二背景色的方向
    * @return 返回第二背景色的方向："1": 左->右，"2": 上->下，"3": 左上->右下，"4": 右上->左下
     */
    DString GetBkColor2Direction() const;

    /** 窗口是否处于激活状态（前台活动窗口）
    * @return 返回true表示窗口处于激活状态；未关联窗口时返回true
    */
    bool IsWindowActive() const;

    /** 是否配置了非激活状态的外观数据
    */
    bool HasInactiveState() const;

    /** 获取非激活状态下配置的状态颜色
    * @return 返回已配置的非激活颜色（该状态未配置时回退到非激活normal颜色）；都未配置时返回空字符串
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    DString GetInactiveStateColor(ControlStateType stateType) const;

    /** 是否配置了指定状态的非激活状态颜色（性能敏感场景使用，不构造字符串）
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    bool HasInactiveStateColor(ControlStateType stateType) const;

    /** 获取非激活状态下配置的文字颜色
    * @return 返回已配置的非激活颜色（该状态未配置时回退到非激活normal颜色）；都未配置时返回空字符串
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    DString GetInactiveTextColor(ControlStateType stateType) const;

    /** 获取非激活状态下配置的边框颜色
    * @return 返回已配置的非激活颜色（该状态未配置时回退到非激活normal颜色）；都未配置时返回空字符串
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    DString GetInactiveBorderColor(ControlStateType stateType) const;

    /** 获取前景颜色(前景色一般设置半透明的颜色)
     * @return 返回前景颜色的字符串，该值在 global.xml 中定义
     */
    DString GetForeColor() const;

    /** 设置前景颜色(前景色一般设置半透明的颜色)
     * @param [in] strColor 要设置的前景颜色值，该值必须在 global.xml 中存在
     */
    void SetForeColor(const DString& strColor);

    /** 设置前景颜色(前景色一般设置半透明的颜色)
     * @param [in] color 要设置的前景颜色值
     */
    void SetForeColor(const UiColor& color);

    /** 获取某个状态下的控件颜色
     * @param [in] stateType 要获取何种状态下的颜色值，参考 ControlStateType 枚举
     * @return 指定状态下设定的颜色字符串，对应 global.xml 中指定色值
     */
    DString GetStateColor(ControlStateType stateType) const;

    /** 获取某个状态下的控件颜色矩形外边距
     * @param [in] stateType 要获取何种状态下的颜色值，参考 ControlStateType 枚举
     * @return 指定状态下设定的颜色矩形外边距(已经做过DPI缩放)
     */
    UiMargin GetStateColorMargin(ControlStateType stateType) const;

    /** 获取某个状态下的控件颜色矩形圆角大小
     * @param [in] stateType 要获取何种状态下的颜色值，参考 ControlStateType 枚举
     * @return 指定状态下设定的颜色矩形圆角大小(已经做过DPI缩放)
     */
    UiSize GetStateColorRound(ControlStateType stateType) const;

    /** 设置某个状态下的控件颜色
     * @param [in] stateType 要设置何种状态下的颜色值，参考 ControlStateType 枚举
     * @param [in] strColor 要设置的颜色值，该值必须在 global.xml 中存在
     */
    void SetStateColor(ControlStateType stateType, const DString& strColor);

    /** 设置某个状态下的颜色矩形外边距
     * @param [in] stateType 要设置何种状态下的颜色值，参考 ControlStateType 枚举
     * @param [in] colorMargin 要设置的颜色矩形外边距，如果不设置，则颜色矩形与控件矩形重合
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetStateColorMargin(ControlStateType stateType, UiMargin colorMargin, bool bNeedDpiScale);

    /** 设置某个状态下的颜色矩形圆角大小
     * @param [in] stateType 要设置何种状态下的颜色值，参考 ControlStateType 枚举
     * @param [in] colorRound 要设置的颜色矩形圆角大小，如果不设置，则颜色矩形跟随控件矩形的形状
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetStateColorRound(ControlStateType stateType, UiSize colorRound, bool bNeedDpiScale);

    /** 设置状态颜色区域的最小宽度（解决DPI缩放后的运算精度损失导致线条宽度失真问题）
    * @param [in] fMinWidth 设置状态颜色区域的最小宽度，未经DPI缩放
    */
    void SetStateColorMinWidth(float fMinWidth);

    /** 设置状态颜色区域的最小高度（解决DPI缩放后的运算精度损失导致线条宽度失真问题）
    * @param [in] fMinHeight 设置状态颜色区域的最小高度，未经DPI缩放
    */
    void SetStateColorMinHeight(float fMinHeight);

    /** 获取状态颜色区域的最小宽度或者最小高度（未经DPI缩放）
    */
    float GetStateColorMinWidth() const;
    float GetStateColorMinHeight() const;

    /**
     * @brief 获取背景图片位置
     * @return 背景图片位置  
     */
    DString GetBkImage() const;

    /**
     * @brief 获取 UTF8 格式的背景图片位置
     * @return 背景图片位置
     */
    std::string GetUTF8BkImage() const;

    /**
     * @brief 设置背景图片
     * @param[in] strImage 要设置的图片路径
     */
    void SetBkImage(const DString& strImage);

    /**
     * @brief 设置背景图片（UTF8 格式字符串）
     * @param[in] strImage 要设置的图片路径
     */
    void SetUTF8BkImage(const std::string& strImage);

public:
    /**
     * @brief 获取指定状态下的图片位置
     * @param[in] stateType 要获取何种状态下的图片，参考 ControlStateType 枚举
     * @return 指定状态下的图片位置
     */
    DString GetStateImage(ControlStateType stateType) const;

    /**
     * @brief 设置某个状态下的图片
     * @param[in] stateType 要设置何种状态下的图片，参考 ControlStateType 枚举
     * @param[in] strImage 要设置的图片路径
     */
    void SetStateImage(ControlStateType stateType, const DString& strImage);

    /**
     * @brief 获取指定状态下的前景图片
     * @param[in] stateType 要获取何种状态下的图片，参考 `ControlStateType` 枚举
     * @return 指定状态下前景图片位置
     */
    DString GetForeStateImage(ControlStateType stateType) const;

    /**
     * @brief 设置某个状态下前景图片
     * @param[in] stateType 要设置何种状态下的图片，参考 `ControlStateType` 枚举
     * @param[in] strImage 要设置的前景图片路径
     */
    void SetForeStateImage(ControlStateType stateType, const DString& strImage);

    /**@brief 获取控件状态
     * @return 控件的状态，请参考 `ControlStateType` 枚举
     */
    ControlStateType GetState() const;

    /**@brief 设置控件状态
     * @param[in] controlState 要设置的控件状态，请参考 `ControlStateType` 枚举
     */
    void SetState(ControlStateType controlState);

    /** 当前是否为Hovered状态(这个状态下，业务逻辑较多)
    */
    bool IsHoveredState() const;

    /** 获取用于估算控件大小（宽和高）图片接口
     */
    virtual Image* GetEstimateImage();

    /// 边框相关
    /** 获取指定状态下的边框颜色
     * @param [in] stateType 控件状态
     * @return 边框的颜色字符串，对应 global.xml 中的具体颜色值
     */
    virtual DString GetBorderColor(ControlStateType stateType) const;

    /** 设置边框颜色，应用于所有状态
     * @param [in] strBorderColor 设置边框的颜色字符串值，该值必须在 global.xml 中存在
     */
    void SetBorderColor(const DString& strBorderColor);

    /** 设置指定状态下的边框颜色
     * @param [in] stateType 控件状态
     * @param [in] strBorderColor 设置边框的颜色字符串值，该值必须在 global.xml 中存在
     */
    void SetBorderColor(ControlStateType stateType, const DString& strBorderColor);

    /** 设置焦点状态下的边框颜色
    */
    void SetFocusedBorderColor(const DString& strBorderColor);

    /** 获取焦点状态下的边框颜色
    */
    DString GetFocusedBorderColor() const;

    /** 设置边框的大小(left、top、right、bottom分别对应左边框大小，上边框大小，右边框大小、下边框大小)
     * @param [in] rc 一个 `UiRectF` 结构的边框大小集合
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetBorderSize(UiRectF rc, bool bNeedDpiScale);

    /** 获取边框大小
    */
    UiRectF GetBorderSize() const;

    /** 获取左侧边框大小
     * @return 左侧边框的大小  
     */
    float GetLeftBorderSize() const;

    /** 设置左侧边框大小
     * @param [in] fSize 要设置的左侧边框大小
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetLeftBorderSize(float fSize, bool bNeedDpiScale);

    /** 获取顶部边框大小
     */
    float GetTopBorderSize() const;

    /** 设置顶部边框大小
     * @param [in] fSize 要设置的上方边框大小
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetTopBorderSize(float fSize, bool bNeedDpiScale);

    /** 获取右侧边框大小
     * @return 右侧的边框大小
     */
    float GetRightBorderSize() const;

    /** 设置右侧边框大小
     * @param [in] fSize 要设置的右侧边框大小
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetRightBorderSize(float fSize, bool bNeedDpiScale);

    /** 获取下方边框大小
     * @return 下方边框大小
     */
    float GetBottomBorderSize() const;

    /** 设置下方边框大小
     * @param [in] fSize 要设置的下方边框大小
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetBottomBorderSize(float fSize, bool bNeedDpiScale);

    /** 设置控件四周边框的线条类型（四个边的边线的线形只能一致，不支持分开设置）
    * @param [in] borderDashStyle 线条类型, 取值范围参见 IPen::DashStyle枚举定义
    */
    void SetBorderDashStyle(int8_t borderDashStyle); 

    /** 控件四周边框的线条类型, 取值范围参见 IPen::DashStyle枚举定义
    */
    int8_t GetBorderDashStyle() const;

    /** 设置边框是否在顶层
    * @param [in] bBordersOnTop true 表示边框在顶层，即先绘制子控件，后绘制边框，可以避免边框被子控件覆盖
    */
    void SetBordersOnTop(bool bBordersOnTop);

    /** 获取边框是否在顶层, 默认值为true
    */
    bool IsBordersOnTop() const;

    /** 获取圆角大小
     * @param [out] fRoundWidth 圆角宽度，DPI缩放之后的结果
     * @param [out] fRoundHeight 圆角高度，DPI缩放之后的结果
     * @return 如果未设置圆角，返回false，如果设置了圆角，返回true
     */
    bool GetBorderRound(float& fRoundWidth, float& fRoundHeight) const;

    /** 是否设置了圆角大小
     */
    bool HasBorderRound() const;

    /** 设置边框大小（未经DPI缩放的原始值）
     * @param [in] borderRound 一个 UiSize 结构表示圆角大小
     */
    void SetBorderRound(UiSize borderRound);

    /** 设置边框阴影
     * @param[in] strShadow 要设置的阴影属性
     */
    void SetBoxShadow(const DString& strShadow);

    /// 鼠标相关
    /**
     * @brief 获取鼠标指针类型
     */
    virtual CursorType GetCursorType() const;

    /**@brief 设置当前鼠标指针类型
     * @param[in] cursorType 要设置的鼠标类型，参考 CursorType 枚举
     * @note 只设置控件的光标类型属性，鼠标移动到控件上时由OnSetCursor应用；
     *       如果需要立即修改系统光标，请使用SetCursor()
     */
    void SetCursorType(CursorType cursorType);

    /**
     * @brief 获取控件在鼠标悬浮状态下的提示文本
     * @return 返回当前鼠标悬浮状态提示的文本
     */
    virtual DString GetToolTipText() const;

    /**
     * @brief 获取控件在鼠标悬浮状态下的提示文本（UTF8 格式）
     * @return 返回当前鼠标悬浮状态提示的文本
     */
    virtual std::string GetUTF8ToolTipText() const;

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本
     * @param[in] strText 要设置的文本
     */
    virtual void SetToolTipText(const DString& strText);

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本（UTF8 格式）
     * @param[in] strText 要设置的文本
     */
    virtual void SetUTF8ToolTipText(const std::string& strText);

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本在语言文件中对应的文字
     * @param[in] strTextId 在语言文件中对应的提示文字 ID
     */
    virtual void SetToolTipTextId(const DString& strTextId);

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本在语言文件中对应的文字（UTF8 格式）
     * @param[in] strTextId 在语言文件中对应的提示文字 ID
     */
    virtual void SetUTF8ToolTipTextId(const std::string& strTextId);

    /** 设置鼠标悬浮到控件上提示的文本单行最大宽度
     * @param [in] nWidth 要设置的宽度值（小于0按0处理；0表示不限制宽度）
     * @param [in] bNeedDpiScale 是否支持DPI缩放（XML属性按逻辑像素解析并自动缩放）
     */
    virtual void SetToolTipWidth(int32_t nWidth, bool bNeedDpiScale);

    /**
     * @brief 获取鼠标悬浮到控件上提示的文本单行最大宽度
     * @return 当前提示文本最大宽度（物理像素；0表示不限制宽度）
     */
    virtual int32_t GetToolTipWidth(void) const;

    /// 菜单
    /**
     * @brief 控件是否响应上下文菜单消息
     * @return 返回结果表示了是否响应上下文菜单消息，true 响应上下文菜单消息，false 不响应上下文菜单消息
     */
    virtual bool IsContextMenuUsed() const { return m_bContextMenuUsed; };

    /**
     * @brief 设置控件响应上下文菜单消息
     * @param[in] bMenuUsed 是否响应上下文菜单消息，true 为是，false 为否
     */
    virtual void SetContextMenuUsed(bool bMenuUsed);

    /// 用户数据，辅助函数，供用户使用

    /** 获取用户绑定到控件的数据字符串
     * @return 返回具体数据字符串
     */
    DString GetDataID() const;

    /** 获取用户绑定到控件的数据字符串（UTF8 格式）
     * @return 返回具体数据字符串
     */
    std::string GetUTF8DataID() const;

    /** 绑定一个字符串数据到控件
     * @param[in] strText 要绑定的字符串数据
     */
    void SetDataID(const DString& strText);

    /** 绑定一个字符串数据到控件（UTF8 格式）
     * @param[in] strText 要绑定的字符串数据
     */
    void SetUTF8DataID(const std::string& strText);

    /** 绑定一个整型值数据到控件
     * @param[in] dataID 要绑定的整型数据
     */
    void SetUserDataID(size_t dataID);

    /** 获取控件绑定的整型值数据
    */
    size_t GetUserDataID() const;

    /// 一些重要的属性
    /** 以淡入淡出等动画形式设置控件是否可见, 调用的结果与SetVisible相同，只是过程包含了动画效果。
        调用SetFadeVisible以后，不需要再调用SetVisible函数修改可见属性。
        该函数内部会调用SetVisible这个函数。
     * @param[in] bVisible 为 true 时控件可见，为 false 时控件被隐藏
     */
    virtual void SetFadeVisible(bool bVisible);

    /** 检查控件是否具有焦点
     * @return 返回控件是否具有检点，为 true 时是当前具有焦点，为 false 时控件没有焦点
     */
    virtual bool IsFocused() const;

    /** 让控件获取焦点
     */
    virtual void SetFocus();

    /** 返回控件的标识，用于判断是否可以响应 TAB 切换事件
     * @return 返回控件的标识类型
     */
    virtual uint32_t GetControlFlags() const;

    /** 让控件设置永远获取不到焦点
     */
    void SetNoFocus(); // 控件永远不要焦点，与KillFocus不一样（同时禁止该控件参与TAB键切换）

    /** 该控件是否不获取焦点
    */
    bool IsNoFocus() const { return m_bNoFocus; }

    /** 设置是否显示焦点状态（获得键盘焦点时绘制焦点框，默认由DoPaintFocusRect绘制强调色圆角描边，
     *  与Windows原生的焦点指示器风格一致；派生类可重写DoPaintFocusRect自定义焦点框的绘制样式）
    */
    void SetShowFocusedRect(bool bShowFocusedRect);

    /** 是否显示焦点状态
    */
    bool IsShowFocusedRect() const;

    /** 设置焦点框的颜色（焦点框线条的颜色）
    */
    void SetFocusedRectColor(const DString& focusRectColor);

    /** 获取焦点框的颜色（焦点框线条的颜色）
    */
    DString GetFocusedRectColor() const;

    /** 判断鼠标是否位于控件上（与键盘焦点无关，键盘焦点请使用IsFocused()）
     * @return 返回鼠标是否位于控件上，true 鼠标位于控件上，false 鼠标不在控件上
     */
    virtual bool IsMouseFocused() const { return m_bMouseFocused;}

    /**
     * @brief 设置是否将鼠标焦点到控件上
     * @param[in] bMouseFocused 为 true 时设置鼠标焦点到控件上，为 false 时让控件失去鼠标焦点
     */
    virtual void SetMouseFocused(bool bMouseFocused) { m_bMouseFocused = bMouseFocused; }

    /**
     * @brief 判断控件当前是否是可激活状态
     * @return 返回控件状态，true 控件当前是可激活状态，可见并可用，false 控件当前非可激活状态，可能不可见或被禁用
     */
    virtual bool IsActivatable() const;

    /** 激活控件，如点击、选中、展开等操作
     * @param [in] pMsg 激活时对应的消息，可能为nullptr
     */
    virtual void Activate(const EventArgs* pMsg);

    /** 根据坐标查找指定控件
     * @param [in] Proc 查找的匹配函数
     * @param [in] pProcData 查找函数的自定义数据
     * @param [in] ptMouse 鼠标所在的坐标, 仅当含有UIFIND_HITTEST时有效
     * @param [in] uFlags 查找标志，比如：UIFIND_ENABLED 等
     * @param [in] scrollPos 滚动条的滚动位置
     * @return 返回控件的指针
     */
    virtual Control* FindControl(FINDCONTROLPROC Proc, void* pProcData, uint32_t uFlags,
                                 const UiPoint& ptMouse = UiPoint(),
                                 const UiPoint& scrollPos = UiPoint());

    /** 根据名字查找控件, 查找范围：当前控件/容器，如果本身是容器，则在容器自身和子控件内查找
    * @param [in] name 控件的名称（区分大小写）
    */
    Control* FindControl(const DString& name);

    /// 位置相关
    /** 获取控件位置（子类可改变行为）
    * @return 返回控件的矩形区域，包含内边距，不包含外边距
     */
    virtual UiRect GetPos() const override;

    /** 设置控件位置（子类可改变行为）
     * @param [in] rc 要设置的矩形区域信息，包含内边距，不包含外边距
     */
    virtual void SetPos(UiRect rc) override;

    /** 获取本控件包含box-shadow的绘制扩展区域
    * @return 返回rc + box-shadow 扩展后的总区域，如果无box-shadow则返回rc
    */
    virtual UiRect GetBoxShadowExpandedRect(const UiRect& rc) const override;

    /** 计算控件大小(宽和高)
        如果设置了图片并设置 width 或 height 任意一项为 auto，将根据图片大小和文本大小来计算最终大小
     *  @param [in] szAvailable 可用大小，不包含内边距，不包含外边距
     *  @return 控件的估算大小，包含内边距(Box)，不包含外边距
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable);

    /** 计算文本区域大小（宽和高）
     *  @param [in] szAvailable 可用大小，不包含内边距，不包含外边距
     *  @return 控件的文本估算大小，包含内边距(Box)，不包含外边距
     */
    virtual UiSize EstimateText(UiSize szAvailable);

    /** 计算图片区域大小（宽和高）
     *  @param [in] szAvailable 可用大小，不包含内边距，不包含外边距
     *  @param [in] estImageType 估算图片的类型
     *  @return 控件的图片估算大小，包含内边距(Box)，不包含外边距
     */
    virtual UiSize EstimateImage(UiSize szAvailable, EstimateImageType estImageType);

    /**
     * @brief 检查指定坐标是否在滚动条当前滚动位置的范围内
     * @param[in] point 具体坐标
     * @return 返回是否在范围内，true 在滚动条当前滚动位置范围内，false 不在滚动条当前滚动位置范围内
     */
    virtual bool IsPointInWithScrollOffset(const UiPoint& point) const;

    /** 控件的消息处理入口，将消息转换为自定义格式的消息
     * @param [in] eventType 消息类型
     * @param [in] wParam 产生事件时的参数1
     * @param [in] lParam 产生事件时的参数2
     */
    void SendEvent(EventType eventType, WPARAM wParam = 0, LPARAM lParam = 0);

    /** 控件的消息处理入口，将消息转换为自定义格式的消息
     * @param [in] eventType 消息类型
     * @param [in] wParam 产生事件时的参数1
     * @param [in] lParam 产生事件时的参数2
     * @param [in] pEventData 产生事件时的指针参数
     */
    void SendEvent(EventType eventType, WPARAM wParam, LPARAM lParam, void* pEventData);

    /** 控件的消息处理入口，将消息转换为自定义格式的消息
     * @param [in] eventType 消息类型
     * @param [in] msg 消息内容，可不必设置eventType
     */
    void SendEvent(EventType eventType, EventArgs msg);

    /** 将消息派发到消息处理函数
     * @param [in] msg 消息内容
     */
    virtual void SendEventMsg(const EventArgs& msg);

    /**
     * @brief 判断控件是否有 HOT 状态
     * @return 返回 true 有 HOT 状态， 否则为 false
     */
    virtual bool HasHoveredState();

    // 属性设置
    /**
     * @brief 设置控件指定属性
     * @param[in] strName 要设置的属性名称（如 width）
     * @param[in] strValue 要设置的属性值（如 100）
     */
    virtual void SetAttribute(const DString& strName, const DString& strValue);

    /**
     * @brief 设置控件的 class 全局属性
     * @param[in] strClass 要设置的 class 名称，该名称必须在 global.xml 中存在
     */
    void SetClass(const DString& strClass);

    /**
     * @brief 应用一套属性列表
     * @param[in] strList 属性列表的字符串表示，如 `width="100" height="30"`
     */
    void ApplyAttributeList(const DString& strList);

    /**
     * @brief 处理XML中<Event或<BubbledEvent标签的响应事件：解析接收者并应用属性列表
     * @param[in] strReceiver 接收属性的控件名称（空字符串表示当前控件；"#window#"表示关联窗口；
     *                        "./name"或".\\name"表示在当前控件的子控件中查找；其他值表示在窗口内按名称查找）
     * @param[in] strList 要应用的属性列表，编写时使用花括号{}替代双引号（如 {width="100"}）
     * @param[in] eventArgs 触发事件时的参数（当前实现未使用）
     * @return 成功应用属性返回true；找不到接收者时返回false（Debug下断言）
     * @note 该函数由WindowBuilder解析XML事件时绑定为回调，业务代码一般不需要直接调用
     */
    bool OnApplyAttributeList(const DString& strReceiver, const DString& strList, const EventArgs& eventArgs);

    /// 绘制操作
    /** 绘制图片
     * @param [in] pRender 绘制上下文
     * @param [in] pImage 图片对象的接口
     * @param [in] strModify 图片的附加属性
     * @param [in] nFade 控件的透明度，如果启用动画效果该值在绘制时是不断变化的
     * @param [in] pMatrix 绘制图片时使用的变换矩阵
     * @param [in] pDestRect 外部传入的图片绘制的目标区域，如果为nullptr，则内部使用GetRect()返回的区域
     * @param [out] pPaintedRect 返回图片绘制的最终目标矩形区域
     * @return 成功返回 true，失败返回 false
     */
    bool PaintImage(IRender* pRender,
                    Image* pImage,
                    const DString& strModify = _T(""),
                    int32_t nFade = DUI_NOSET_VALUE,
                    IMatrix* pMatrix = nullptr,
                    const UiRect* pDestRect = nullptr,
                    UiRect* pPaintedRect = nullptr) const;

    /** 绘制控件自身及子控件
     * @param[in] pRender 渲染接口
     * @param[in] rcPaint 指定绘制区域
     */
    virtual void AlphaPaint(IRender* pRender, const UiRect& rcPaint);
    
    /** 绘制控件自身
    * @param[in] pRender 渲染接口
    * @param[in] rcPaint 指定绘制区域
    */
    virtual void Paint(IRender* pRender, const UiRect& rcPaint);

    /** 绘制控件的子控件
    * @param[in] pRender 渲染接口
    * @param[in] rcPaint 指定绘制区域
    */
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) { (void)pRender; (void)rcPaint; };

    /** 创建控件的快照图片（将控件绘制到离屏画布，不依赖窗口刷新）
    * @param [in] bIncludeChild 是否包含子控件（容器类控件有效）
    * @return 返回快照位图，由调用方管理；控件为空或创建失败时返回nullptr
    */
    std::shared_ptr<IBitmap> CreateSnapshot(bool bIncludeChild = true);

    /** 设置控件透明度
     * @param [in] nAlpha 0 ~ 255 的透明度值，255 为不透明
     */
    void SetAlpha(uint8_t nAlpha);

    /** 获取控件透明度
     * @return 返回控件的透明度
     */
    uint8_t GetAlpha() const { return m_nAlpha; }

    /** 检查控件是否有透明属性
     * @return 返回控件是否透明，true 控件当前有透明属性，false 控件没有透明属性
     */
    bool IsAlpha() const { return m_nAlpha != 255; }

    /** 设置鼠标悬浮状态下的淡入淡出进度
     * @param [in] nHoveredAlpha 0 ~ 255，0 表示完全处于正常状态，255 表示完全处于悬浮状态；
     *                           该值由悬浮动画在状态切换时自动设置，业务代码一般不需要调用
     */
    void SetHoveredAlpha(uint8_t nHoveredAlpha);

    /** 获取鼠标悬浮状态下的淡入淡出进度
     * @return 返回 0 ~ 255 的悬浮进度值，0 表示完全正常状态，255 表示完全悬浮状态
     */
    uint8_t GetHoveredAlpha() const { return m_nHoveredAlpha; }

    /**
     * @brief 设置是否接受TAB键切换焦点
     * @param[in] enable true 表示允许通过TAB键切换到此控件
     * @note 默认值为false（避免Label等非交互控件成为不可见的焦点停靠点）；
     *       Button/Slider/RichEdit等交互控件已在构造函数中默认开启，
     *       自定义的可聚焦控件需要自行调用本接口开启。
     */
    void SetTabStop(bool enable);

    /**
     * @brief 检查是否接受TAB键切换焦点
     * @return 返回控件是否接受TAB键切换焦点
     */
    bool IsAllowTabStop() const { return m_bAllowTabstop; }

    /** 获取控件绘制偏移量(其值已完成DPI缩放)
     * @return 返回当前控件的绘制偏移量
     */
    UiPoint GetRenderOffset() const;

    /** 设置控件绘制偏移量
     * @param [in] renderOffset 控件偏移数据
     * @param [in] bNeedDpiScale 是否支持DPI缩放
     */
    void SetRenderOffset(UiPoint renderOffset, bool bNeedDpiScale);

    /** 设置控件偏移的 X 坐标
     * @param [in] renderOffsetX X 坐标值(其值已完成DPI缩放)
     */
    void SetRenderOffsetX(int32_t renderOffsetX);

    /** 设置控件偏移的 Y 坐标
     * @param [in] renderOffsetY Y 坐标值(其值已完成DPI缩放)
     */
    void SetRenderOffsetY(int32_t renderOffsetY);

public:
    /// Loading状态管理
    /** 设置loading的属性，根据属性中指定的XML文件创建显示界面，并设置界面属性
    * @param [in] loadingAttribute loading的属性字符串
    */
    bool SetLoadingAttribute(const DString& loadingAttribute);

    /** 开启loading状态
    * @param [in] nIntervalMs 回调的时间间隔（毫秒），最小值为10毫秒
    * @param [in] nMaxCount 设置最大回调次数，超过此值则自动停止，loading总时间为 nMaxCount * nIntervalMs 毫秒；如果为-1表示一值加载，等待手动停止
    */
    bool StartLoading(int32_t nIntervalMs, int32_t nMaxCount);

    /** 关闭loading状态
    */
    void StopLoading();

    /** 当前是否正在加载中
    */
    bool IsLoading() const;

    /** 获取loading界面的根容器接口（在StartLoading成功以后才能够获取到, 在StopLoading结束以后也获取不到）
    */
    Box* GetLoadingUiRootBox() const;

    /** 监听loading开始的通知
     * @param [in] callback 监听事件的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachLoadingStart(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLoadingStart, callback, callbackID); }

    /** 监听loading回调的通知
     * @param[in] callback 监听事件的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachLoading(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLoading, callback, callbackID); }

    /** 监听loading结束的通知
     * @param [in] callback 监听事件的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachLoadingStop(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLoadingStop, callback, callbackID); }

public:
    /// 动画图片
    /** 播放动画
     * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称，如果为空串则表示是背景图片
     * @param [in] nStartFrame 从哪一帧开始播放，可设置第一帧、当前帧和最后一帧。请参考 AnimationImagePos 枚举
     * @param [in] nPlayCount 指定播放次数
                   -1: 表示一直播放
                    0: 表示无有效的播放次数，使用图片的默认值(或者预设值)
                   >0: 具体的播放次数，达到播放次数后，停止播放
     */
    bool StartImageAnimation(const DString& imageName = _T(""),
                             AnimationImagePos nStartFrame = AnimationImagePos::kFrameCurrent,
                             int32_t nPlayCount = 0);

    /** 停止播放动画
     * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称，如果为空串则表示是背景图片
     * @param [in] nStopFrame 播放结束停止在哪一帧，可设置第一帧、当前帧和最后一帧。请参考 AnimationImagePos 枚举
     * @param [in] bTriggerEvent 是否将停止事件通知给订阅者，参考 AttachImageAnimationStop 方法
     */
    bool StopImageAnimation(const DString& imageName = _T(""),
                            AnimationImagePos nStopFrame = AnimationImagePos::kFrameCurrent,
                            bool bTriggerEvent = true);

    /** 设置背景图片动画的当前帧
     * @param [in] nFrameIndex 从0开始的图片帧索引号
     */
    bool SetImageAnimationFrame(int32_t nFrameIndex);//背景图片

    /** 设置指定图片动画的当前帧
     * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
     * @param [in] nFrameIndex 从0开始的图片帧索引号
     */
    bool SetImageAnimationFrame(const DString& imageName, int32_t nFrameIndex);

    /** 获取背景图片动画的当前帧的索引号
    */
    uint32_t GetImageAnimationFrameIndex() const;//背景图片

    /** 获取指定图片动画的当前帧的索引号
    * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
    */
    uint32_t GetImageAnimationFrameIndex(const DString& imageName) const;

    /** 获取背景图片动画的总帧数
    */
    uint32_t GetImageAnimationFrameCount();//背景图片

    /** 获取指定图片动画的总帧数
    * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
    */
    uint32_t GetImageAnimationFrameCount(const DString& imageName);

    /** 背景图片动画是否已经完成加载
    */
    bool IsImageAnimationLoaded() const;//背景图片

    /** 指定图片动画是否已经完成加载
    * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
    */
    bool IsImageAnimationLoaded(const DString& imageName) const;

    /** 请求继续异步解码指定的图片数据
    *   说明：多帧图片采用预解码窗口机制，只保持播放位置前方若干帧的预解码数据；
    *         当播放推进到窗口边缘、需要新的帧数据时，由图片播放模块调用本函数请求继续解码
    * @param [in] pImage 需要继续解码的图片接口
    */
    void RequestAsyncDecodeImage(Image* pImage);

    /** 监听动画播放开始通知(所有图片动画)
     * @param [in] callback 要监听动画停止播放的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachImageAnimationStart(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageAnimationStart, callback, callbackID); }

    /** 监听动画播放图片帧的通知(所有图片动画)
     * @param [in] callback 要监听动画停止播放的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachImageAnimationPlayFrame(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageAnimationPlayFrame, callback, callbackID); }

    /** 监听动画播放停止通知(所有图片动画)
     * @param [in] callback 要监听动画停止播放的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachImageAnimationStop(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageAnimationStop, callback, callbackID); }

public:
    /// 控件动画相关接口

    /** 设置或清除Hovered状态的播放动画（对应动画类型为：kAnimationHovered）
    * @param [in] bFadeHovered true表示设置动画，false表示清除动画
    */
    void SetFadeHovered(bool bFadeHovered);

    /** 设置播放Hovered状态动画的定时器时间间隔（毫秒）（对应动画类型为：kAnimationHovered）
    * @param [in] frameIntervalMillSeconds 播放动画的定时器时间间隔（毫秒）
    */
    void SetFadeHoveredFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds);

    /** 获取Hovered状态动画播放的定时器时间间隔（毫秒）（对应动画类型为：kAnimationHovered）
    */
    int32_t GetFadeHoveredFrameIntervalMillSeconds() const;

    /** 设置Hovered状态动画总的播放时间（毫秒）（对应动画类型为：kAnimationHovered）
    * @param [in] totalMillSeconds 动画总的播放时间（毫秒）
    */
    void SetFadeHoveredTotalMillSeconds(int32_t totalMillSeconds);

    /** 获取Hovered状态动画总的播放时间（毫秒）（对应动画类型为：kAnimationHovered）
    */
    int32_t GetFadeHoveredTotalMillSeconds() const;

    /** 设置Hovered状态动画缓动函数类型（对应动画类型为：kAnimationHovered）
    */
    void SetFadeHoveredEasingFunctionType(EasingFunctionType easingFunctionType);

    /** 获取Hovered状态动画缓动函数类型（对应动画类型为：kAnimationHovered）
    */
    EasingFunctionType GetFadeHoveredEasingFunctionType() const;

    /** 判断是否包含指定类型的动画播放接口
    */
    bool HasAnimationPlayer(AnimationType animationType) const;

    /** 判断指定类型的控件动画是否正在播放中
    */
    bool IsAnimationPlayerPlaying(AnimationType animationType) const;

    /** 获取控件动画管理器接口(控件动画)
     */
    AnimationManager& GetAnimationManager();

public:
    /// 图片资源
    /** 根据图片属性设置, 加载图片信息到缓存中
     * @param [in,out] duiImage 传入时标注图片的路径信息，如果成功则会缓存图片并记录到该参数的成员中
     * @param [out] bPaintImage true表示在绘制时加载图片，false表示其他情况下加载图片
     */
    bool LoadImageInfo(Image& duiImage, bool bPaintImage = false) const;

    /** 获取指定名称的图片资源接口
    */
    Image* FindImageByName(const DString& imageName) const;

    /** 清理图片缓存, 清理后，如果使用则会重新加载
     */
    virtual void ClearImageCache();

public:
    /** 计算鼠标在某个控件上的相对位置（相对于控件左上角）
     * @param [in] ptMouse 当前鼠标的位置，客户区坐标
     * @param [out] ptLayoutPos 返回鼠标在客户区内的相对坐标，相对于当前控件的左上角坐标值
     * @return true表示鼠标在控件范围内，false表示鼠标不在控件范围内
     */
    bool MousePosToLayoutPos(const UiPoint& ptMouse, UiPoint& ptLayoutPos);

    /** 屏幕坐标转换为客户区坐标
    */
    virtual bool ScreenToClient(UiPoint& pt);

    /** 客户区坐标转换为屏幕坐标
    */
    virtual bool ClientToScreen(UiPoint& pt);

    /** DPI发生变化，更新控件大小和布局
    * @param [in] nOldDpiScale 旧的DPI缩放百分比
    * @param [in] nNewDpiScale 新的DPI缩放百分比，与Dpi().GetScale()的值一致
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale);

    /** 语言发生变化，刷新界面文字显示相关的内容
    * @param [in] bRedraw true表示需要内部实现重绘，否则控件内部不需要重绘，由外部调用重绘
    */
    virtual void OnLanguageChanged(bool bRedraw);

    /** 主题发生变化，刷新界面颜色相关的内容
    * @param [in] bRedraw true表示需要内部实现重绘，否则控件内部不需要重绘，由外部调用重绘
    */
    virtual void OnThemeChanged(bool bRedraw);

public:
    /** 监听控件所有事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachAllEvents(const EventCallback& callback, EventCallbackID callbackID = 0)    { AttachEvent(kEventAll, callback, callbackID); }

    /** 监听鼠标进入事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachMouseEnter(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseEnter, callback, callbackID); }

    /** 监听鼠标离开事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachMouseLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseLeave, callback, callbackID); }

    /** 监听鼠标悬浮事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachMouseHover(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseHover, callback, callbackID); }

    /** 监听鼠标移动事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachMouseMove(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseMove, callback, callbackID); }

    /** 监听鼠标按下事件(左键)
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachButtonDown(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseButtonDown, callback, callbackID); }

    /** 监听鼠标弹起事件(左键)
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachButtonUp(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseButtonUp, callback, callbackID); }

    /** 监听鼠标按下事件(右键)
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachRButtonDown(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseRButtonDown, callback, callbackID); }

    /** 监听鼠标弹起事件(右键)
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachRButtonUp(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseRButtonUp, callback, callbackID); }

    /** 监听获得焦点事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachSetFocus(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSetFocus, callback, callbackID); }

    /** 监听失去焦点事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachKillFocus(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventKillFocus, callback, callbackID); }

    /** 监听窗口失去焦点事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachWindowKillFocus(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowKillFocus, callback, callbackID); }

    /** 监听右键菜单事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     * @note 绑定该事件后，控件会自动响应上下文菜单消息(等同于调用 SetContextMenuUsed(true))
     */
    void AttachContextMenu(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventContextMenu, callback, callbackID); }

    /** 便捷绑定右键上下文菜单：右键点击此控件时，自动弹出 menuXml 指定的菜单；
    *   菜单项被激活(鼠标点击或者键盘回车)后，通过 actionCallback 回调。
    *   一行代码即可完成绑定，无需手动创建 Menu 对象、无需进行坐标换算。
    *   说明：菜单XML资源文件名相对于窗口的资源路径(Window::GetResourcePath())，
    *         例如 "menu/settings_menu.xml"，与窗口自身的XML资源使用相同的查找规则。
    *         重复调用本函数时，会直接覆盖之前的绑定配置(菜单及回调均以最后一次为准)；
    *         如需解除绑定，调用 DetachPopupMenu()。
    * @param [in] menuXml 菜单XML资源文件名
    * @param [in] actionCallback 菜单项被激活后的回调函数；可以为空(为空时不回调)
    * @param [in] creatingCallback 菜单弹出后的回调函数，用于动态调整菜单内容；可以为空
    * @return 绑定成功返回true，否则返回false(menuXml为空)
    */
    bool AttachPopupMenu(const DString& menuXml,
                         const ContextMenuActionEvent& actionCallback = nullptr,
                         const ContextMenuCreatingEvent& creatingCallback = nullptr);

    /** 解除由 AttachPopupMenu 绑定的右键上下文菜单(与 AttachPopupMenu 配对使用)
    *   调用后，本控件不再响应右键上下文菜单；未绑定过时调用无副作用。
    *   注意：如果通过 AttachContextMenu 单独注册过 kEventContextMenu 事件回调，则不受本函数影响。
    */
    void DetachPopupMenu();

    /** 监听控件位置改变事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachPosChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventPosChanged, callback, callbackID); }

    /** 监听控件大小改变事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachSizeChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSizeChanged, callback, callbackID); }

    /** 监听双击事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachDoubleClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseDoubleClick, callback, callbackID); }

    /** 绑定鼠标点击处理函数
    * @param [in] callback 要绑定的回调函数
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventClick, callback, callbackID); }

    /** 绑定鼠标右键点击处理函数
    * @param [in] callback 要绑定的回调函数
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachRClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventRClick, callback, callbackID); }

    /** 监听控件显示或隐藏事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachVisibleChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventVisibleChanged, callback, callbackID); }

    /** 监听控件状态变化事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachStateChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventStateChanged, callback, callbackID); }

    /** 监听控件拖放进入事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachDropEnter(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropEnter, callback, callbackID); }

    /** 监听控件拖放移动事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachDropOver(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropOver, callback, callbackID); }

    /** 监听控件拖放离开事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachDropLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropLeave, callback, callbackID); }

    /** 监听控件拖放数据事件
    * @param[in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachDropData(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropData, callback, callbackID); }

    /** 监听控件图片加载完成事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachImageLoad(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageLoad, callback, callbackID); }

    /** 监听控件图片解码完成事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachImageDecode(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageDecode, callback, callbackID); }

    /** 监听控件销毁事件
    * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
    */
    void AttachDestroy(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDestroy, callback, callbackID); }
    bool HasDestroyEventCallback() const;

public:
    /** 判断颜色定义是否有效
    * @param [in] colorName 颜色的名称，有效的颜色名称可以是以下定义（按获取优先级顺序）：
    *           (1) 优先级1：以'#'字符开头，直接指定颜色值，举例：#FFFFFFFF       
    *           (2) 优先级2：在配置XML中的<Window>节点中定义子节点，举例：<ThemeColor name="wnd_darkcolor" value="#FF00BB96"/>
    *           (3) 优先级3：在global.xml中的<Global>节点中定义子节点，举例：<ThemeColor name="white" value="#FFFFFFFF"/>                    
    *           (4) 优先级4：参见ui::UiColors::UiColorConsts函数中的定义
    */
    bool HasUiColor(const DString& colorName) const;

    /** 获取某个颜色对应的值
    * @param [in] colorName 颜色的名称，有效的颜色名称可以是以下定义（按获取优先级顺序）：
    *           (1) 优先级1：以'#'字符开头，直接指定颜色值，举例：#FFFFFFFF
    *           (2) 优先级2：在配置XML中的<Window>节点中定义子节点，举例：<ThemeColor name="wnd_darkcolor" value="#FF00BB96"/>
    *           (3) 优先级3：在global.xml中的<Global>节点中定义子节点，举例：<ThemeColor name="white" value="#FFFFFFFF"/>                    
    *           (4) 优先级4：直接指定预定义的颜色别名，参见ui::UiColors::UiColorConsts函数中的定义
    * @return ARGB颜色值
    */
    UiColor GetUiColor(const DString& colorName) const;

    /** 获取颜色值对应的字符串, 返回该颜色对应的字符串
    * @param [in] color 颜色值
    * @return 返回颜色值对应的字符串，比如"#FF123456"
    */
    DString GetColorString(const UiColor& color) const;

    /** 判断控件类型是否为可选择的
     * @return 默认返回false
     */
    virtual bool IsSelectableType() const;

    /** 判断是否接受 TAB 按键消息
     * @return 返回 true 表示接受，false 表示不接受， 默认返回false
     */
    virtual bool IsWantTab() const;

    /** 该控件是否可以放置在标题栏上（以用于处理NC消息响应）
     * @return 返回 true 表示可以，false 表示不可以， 默认返回false
     */
    virtual bool CanPlaceCaptionBar() const;

    /** 当前控件以及级联父容器是否可见（从当前控件到最顶层父控件，只要有一个Visible为false，则返回false）
    * @return true 表示当前控件以及所有父控件，均是可见状态
    *         false 表示当前控件或者所有父控件中，有非可见状态的控件
     */
    bool CheckVisibleAncestor(void) const;

    /** 这个消息中，指定的按键是否按下
    * @param [in] msg 当前处理的消息
    * @param [in] modifierKey 需要判断的键盘状态
    */
    bool IsKeyDown(const EventArgs& msg, ModifierKey modifierKey) const;

    /** 是否为使用原生子窗口显示内容的控件（例如CEF的子窗口模式控件、WebView2控件）
    *   这类控件的内容由独立的原生子窗口显示，键盘焦点可能已转移到子窗口，
    *   因此设置这些控件的焦点时，不能强制把窗口设为焦点窗口（会与子窗口争抢输入焦点）
    */
    virtual bool IsNativeChildWindow() const { return false; }

    /** 是否为CEF的离屏渲染控件
    */
    virtual bool IsCefOSR() const { return false; }

    /** 是否为CEF的离屏渲染控件，并自己处理输入法消息的模式
    */
    virtual bool IsCefOsrImeMode() const { return false; }

    /** 设置是否允许拖放功能
    */
    virtual void SetEnableDragDrop(bool bEnable);

    /** 判断是否已经允许拖放功能（拖入文本和拖入文件）
    */
    virtual bool IsEnableDragDrop() const;

    /** 获取拖放接口（Windows）
    * @return 返回拖放目标接口，如果返回nullptr表示不支持拖放操作
    */
    virtual ControlDropTarget_Windows* GetControlDropTarget();

    /** 获取拖放接口（SDL）
    * @return 返回拖放目标接口，如果返回nullptr表示不支持拖放操作
    */
    virtual ControlDropTarget_SDL* GetControlDropTarget_SDL();

    /** 设置是否允许拖放文件
    */
    void SetEnableDropFile(bool bEnable);

    /** 判断是否已经允许拖放文件
    */
    bool IsEnableDropFile() const;

    /** 设置文件拖放的文件后缀名列表
    * @param [in] fileTypes 文件后缀名列表，比如:".txt;.csv"，表示仅支持txt和csv文件；如果为空，表示支持所有文件
    */
    void SetDropFileTypes(const DString& fileTypes);

    /** 获取文件拖放的过滤器
    */
    DString GetDropFileTypes() const;

public:
    /**@name 事件监听相关接口
    * @{
    */

    /** (m_pOnEvent)监听指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** (m_pOnEvent)取消监听指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     */
    void DetachEvent(EventType eventType);

    /** (m_pOnEvent)根据回调函数ID取消监听
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachEventByID(EventCallbackID callbackID);

    /** (m_pOnEvent)根据事件类型和回调函数ID取消监听
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachEventByID(EventType eventType, EventCallbackID callbackID);

    /** (m_pOnEvent)是否含有指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @return 返回true表示含有该事件
     */
    bool HasEvent(EventType eventType) const;

    /** (m_pOnEvent)是否含有指定回调函数ID的事件
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasEventByID(EventCallbackID callbackID) const;

    /** (m_pOnEvent)是否含有指定事件类型和回调函数ID的事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** (m_pOnXmlEvent)通过XML中，配置<Event标签添加的响应事件，最终由Control::OnApplyAttributeList函数响应具体操作
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachXmlEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** (m_pOnXmlEvent)取消监听指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     */
    void DetachXmlEvent(EventType eventType);

    /** (m_pOnXmlEvent)根据回调函数ID取消监听
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlEventByID(EventCallbackID callbackID);

    /** (m_pOnXmlEvent)根据事件类型和回调函数ID取消监听
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlEventByID(EventType eventType, EventCallbackID callbackID);

    /** (m_pOnXmlEvent)是否含有指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @return 返回true表示含有该事件
     */
    bool HasXmlEvent(EventType eventType) const;

    /** (m_pOnXmlEvent)是否含有指定回调函数ID的事件
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlEventByID(EventCallbackID callbackID) const;

    /** (m_pOnXmlEvent)是否含有指定事件类型和回调函数ID的事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** (m_pOnBubbledEvent)绑定事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callback 指定回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachBubbledEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** (m_pOnBubbledEvent)解绑事件处理函数
     * @param [in] eventType 事件类型
     */
    void DetachBubbledEvent(EventType eventType);

    /** (m_pOnBubbledEvent)根据回调函数ID解绑事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachBubbledEventByID(EventCallbackID callbackID);

    /** (m_pOnBubbledEvent)根据事件类型和回调函数ID解绑事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachBubbledEventByID(EventType eventType, EventCallbackID callbackID);

    /** (m_pOnBubbledEvent)是否含有指定类型的事件处理函数
     * @param [in] eventType 事件类型
     * @return 返回true表示含有该事件
     */
    bool HasBubbledEvent(EventType eventType) const;

    /** (m_pOnBubbledEvent)是否含有指定回调函数ID的事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasBubbledEventByID(EventCallbackID callbackID) const;

    /** (m_pOnBubbledEvent)是否含有指定事件类型和回调函数ID的事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasBubbledEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** 绑定 XML 中编写的 Event 和 BubbleEvent 事件的处理函数
     * @param [in] eventType 事件类型
     * @param [in] callback 指定回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachXmlBubbledEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** 解绑XML事件处理函数
     * @param [in] eventType 事件类型
     */
    void DetachXmlBubbledEvent(EventType eventType);

    /** 根据回调函数ID解绑XML事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlBubbledEventByID(EventCallbackID callbackID);

    /** 根据事件类型和回调函数ID解绑XML事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlBubbledEventByID(EventType eventType, EventCallbackID callbackID);

    /** 是否含有指定的事件处理函数
     * @param [in] eventType 事件类型
     * @return 返回true表示含有该事件
     */
    bool HasXmlBubbledEvent(EventType eventType) const;

    /** 是否含有指定回调函数ID的事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlBubbledEventByID(EventCallbackID callbackID) const;

    /** 是否含有指定事件类型和回调函数ID的事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlBubbledEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** 触发所有事件，向所有容器的监听者发送事件（m_pOnEvent, m_pOnXmlEvent, m_pOnBubbledEvent, m_pOnXmlBubbledEvent）
     *   对于m_pOnEvent，m_pOnXmlEvent容器中注册的事件：需要校验GetSender()是否为this, 如果不是this，则不触发事件
     *   对于m_pOnBubbledEvent, m_pOnXmlBubbledEvent容器中注册的事件：不校验GetSender()是否为this, 直接触发事件
     * @param [in] msg 消息内容
     * @return 如果所有监听者回调函数返回true，则该函数返回true；否则返回false
     */
    bool FireAllEvents(const EventArgs& msg);

    /** 触发普通事件，向以下容器的监听者发送事件（m_pOnEvent, m_pOnXmlEventt）
     *  对于m_pOnEvent，m_pOnXmlEvent容器中注册的事件：需要校验GetSender()是否为this, 如果不是this，则不触发事件
     * @param [in] msg 消息内容
     * @return 如果所有监听者回调函数返回true，则该函数返回true；否则返回false
     */
    bool FireNormalEvents(const EventArgs& msg);

    /** 触发Bubbled事件，向以下容器的监听者发送事件（m_pOnBubbledEvent, m_pOnXmlBubbledEvent）
     *   对于m_pOnBubbledEvent, m_pOnXmlBubbledEvent容器中注册的事件：不校验GetSender()是否为this, 直接触发事件
     * @param [in] msg 消息内容
     * @return 如果所有监听者回调函数返回true，则该函数返回true；否则返回false
     */
    bool FireBubbledEvents(const EventArgs& msg);

    /** 判断是否含有某个类型的事件回调函数(包含所有类型的事件，只要Attach过eventType这个类型就返回true)
    */
    bool HasEventCallback(EventType eventType) const;

    /** @} */

protected:

    //处理放弃控件焦点相关逻辑 
    void EnsureNoFocus();

    /** 判断消息是否为应过滤掉的消息, 辅助函数
    *   如果当前控件是 !IsEnabled() || !IsMouseEnabled() || !IsKeyboardEnabled() 状态，
        并且消息是鼠标、键盘消息，返回true，否则返回false
    */
    bool IsDisabledEvents(const EventArgs& msg) const;

    //消息处理的保护成员函数，不允许外部直接调用

    /** 消息处理函数
    * @param [in] msg 消息内容
    */
    virtual void HandleEvent(const EventArgs& msg);

    //鼠标消息（返回true：表示消息已处理；返回false：则表示消息未处理，需转发给父控件）
    virtual bool MouseEnter(const EventArgs& msg);
    virtual bool MouseLeave(const EventArgs& msg);
    virtual bool ButtonDown(const EventArgs& msg);
    virtual bool ButtonUp(const EventArgs& msg);
    virtual bool ButtonDoubleClick(const EventArgs& msg);
    virtual bool RButtonDown(const EventArgs& msg);
    virtual bool RButtonUp(const EventArgs& msg);
    virtual bool RButtonDoubleClick(const EventArgs& msg);
    virtual bool MButtonDown(const EventArgs& msg);
    virtual bool MButtonUp(const EventArgs& msg);
    virtual bool MButtonDoubleClick(const EventArgs& msg);
    virtual bool MouseMove(const EventArgs& msg);
    virtual bool MouseHover(const EventArgs& msg);
    virtual bool MouseWheel(const EventArgs& msg);
    virtual bool MouseMenu(const EventArgs& msg);

    //键盘消息（返回true：表示消息已处理；返回false：则表示消息未处理，需转发给父控件）

    /** 文本字符输入消息
    * @param msg 文本输入的具体参数信息，参数取值详细内容如下
    *            ASSERT(msg.eventType == ui::kEventChar)
    *            1. Windows API实现时：
    *               ASSERT((msg.eventData == WM_CHAR) || (msg.eventData == WM_SYSCHAR) || (msg.eventData == WM_UNICHAR));
    *               wParam和lParam参数值就是操作系统消息对应的wParam和lParam参数值
    *            2. SDL实现时, 获取文本的方法如下(wParam是DStringW::value_type*指针，lParam是字符串的长度)：
    *               DStringW text;
    *               if((msg.eventData == SDL_EVENT_TEXT_INPUT) && (msg.wParam != 0) && (msg.lParam > 0)) {
    *                   text = (DStringW::value_type*)msg.wParam;
    *               }
    */
    virtual bool OnChar(const EventArgs& msg);
    virtual bool OnKeyDown(const EventArgs& msg);
    virtual bool OnKeyUp(const EventArgs& msg);

    //光标与焦点相关消息（返回true：表示消息已处理；返回false：则表示消息未处理，需转发给父控件）
    virtual bool OnSetCursor(const EventArgs& msg);
    virtual bool OnSetFocus(const EventArgs& msg);
    virtual bool OnKillFocus(const EventArgs& msg); //控件失去焦点
    virtual bool OnWindowSetFocus(const EventArgs& msg);//控件所属的窗口获得焦点
    virtual bool OnWindowKillFocus(const EventArgs& msg);//控件所属的窗口失去焦点
    virtual bool OnCaptureChanged(const EventArgs& msg);//控件所属窗口的鼠标捕获丢失
    virtual bool OnImeSetContext(const EventArgs& msg);
    virtual bool OnImeStartComposition(const EventArgs& msg);
    virtual bool OnImeComposition(const EventArgs& msg);
    virtual bool OnImeEndComposition(const EventArgs& msg);

    /// 绘制相关保护成员函数，不允许外部直接调用
    virtual void PaintShadow(IRender* pRender);         //绘制BoxShadow
    virtual void PaintBkColor(IRender* pRender);        //绘制背景色
    virtual void PaintForeColor(IRender* pRender);      //绘制前景色
    virtual void PaintBkImage(IRender* pRender);        //绘制背景图片
    virtual void PaintStateColors(IRender* pRender);    //绘制状态颜色
    virtual void PaintStateImages(IRender* pRender);    //绘制状态图片
    virtual void PaintText(IRender* pRender);           //绘制文本
    virtual void PaintBorder(IRender* pRender);         //绘制边框

    /** 绘制焦点框
     * @note 该函数由 AlphaPaint 在绘制完边框、子控件和前景色之后调用，保证焦点框显示在最上层；
     *       基类默认调用 DoPaintFocusRect()，派生类可重写以实现自定义样式
     */
    virtual void PaintFocusRect(IRender* pRender);

    /** 是否绘制焦点框（默认为：开启焦点框属性、控件有焦点、并且所属窗口处于激活状态）
    * @return true 表示需要绘制焦点框；派生类可以重写，以实现更精细的控制（如只响应键盘操作）
    */
    virtual bool ShouldPaintFocusRect() const;
    virtual void PaintLoading(IRender* pRender, const UiRect& rcPaint);//绘制控件loading状态

protected:
    /** 是否状态图片, 只要含有任意状态图片，即返回true
    */
    bool HasStateImages(void) const;

    /** 是否含有指定类型的图片
    */
    bool HasStateImage(StateImageType stateImageType) const;

    /** 获取指定状态下的图片位置
     */
    DString GetStateImage(StateImageType imageType, ControlStateType stateType) const;

    /** 设置某个状态下的图片
     */
    void SetStateImage(StateImageType imageType, ControlStateType stateType, const DString& strImage);

    /** 绘制指定类型、指定状态的图片
    * @param [in] pRender 绘制接口
    * @param [in] stateImageType 图片类型
    * @param [in] stateType 控件状态，用于选择绘制哪个图片
    * @param [in] sImageModify 图片的附加属性
    * @param [out] pDestRect 返回图片绘制的最终目标矩形区域
    * @return 绘制成功返回true, 否则返回false
    */
    bool PaintStateImage(IRender* pRender, 
                         StateImageType stateImageType, 
                         ControlStateType stateType, 
                         const DString& sImageModify = _T(""),
                         UiRect* pDestRect = nullptr);

    /** 清除所有状态图片属性
    */
    void ClearStateImages();

    /** 设置状态图片的外边距left值(所有状态图片的外边距一起调整)
    * @param [in] leftOffset 要设置的图片外边距偏移量，正数表示增加，负数表示减少
    * @param [in] bNeedDpiScale 兼容 DPI 缩放，默认为 true
    * @return 成功返回true，失败返回false
    */
    bool AdjustStateImagesMarginLeft(int32_t leftOffset, bool bNeedDpiScale);

    /** 获取背景图片的外边距
     */
    UiMargin GetBkImageMargin() const;

    /** 设置背景图片的外边距
     * @param[in] rcMargin 要设置的图片外边距
     * @param[in] bNeedDpiScale 兼容 DPI 缩放
     */
    bool SetBkImageMargin(UiMargin rcMargin, bool bNeedDpiScale);

    /** 判断是否禁用背景图片绘制
    */
    bool IsBkImagePaintEnabled() const;
 
    /** 设置是否禁止背景图片绘制
    */
    void SetBkImagePaintEnabled(bool bEnable);

    /** 获取背景图片路径（不含属性）
    */
    DString GetBkImagePath() const;

    /** 获取背景图片大小(按需加载图片)
    */
    UiSize GetBkImageSize() const;

    /** 背景图片的接口
    */
    Image* GetBkImagePtr() const;

    /** 检查控件估算结果(含是否有缓存结果)，并对估算条件进行预处理
    * @param [in,out] szAvailable 估算输入的可用宽度和高度值，函数内部会对其约束和调整
    * @param [out] fixedSize 本控件的宽度和高度预设值
    * @param [out] returnEstSize 返回估算结果，当本函数返回false时，需要作为EstimateSize的返回值
    * @return 如果返回false，需要终止估算，如果返回true表示需要继续估算
    */
    bool PreEstimateSize(UiSize& szAvailable, UiFixedSize& fixedSize, UiEstSize& returnEstSize) const;

protected:
    /** 绘制指定状态的颜色
    */
    void PaintStateColor(IRender* pRender, ControlStateType stateType) const;

    /** @brief 获取控件的绘制区域
    */
    const UiRect& GetPaintRect() const { return m_rcPaint; }

    /** @brief 设置控件的绘制区域
    */
    void SetPaintRect(const UiRect& rect);

    /** 绘制焦点状态的矩形（派生类可以重写，绘制不同样式的焦点框）
    */
    virtual void DoPaintFocusRect(IRender* pRender);

    /** 暂停该控件内的所有动画播放(背景图片的动画等)
    */
    void PauseImageAnimation();

    /** 计算控件大小(宽和高)
        如果设置了图片并设置 width 或 height 任意一项为 auto，将根据图片大小和文本大小来计算最终大小
     *  @param [in] szAvailable 可用大小，不包含内边距，不包含外边距
     *  @param [in] estImageType 估算图片的类型
     *  @return 控件的估算大小，包含内边距(Box)，不包含外边距
     */
    UiSize EstimateControlSize(UiSize szAvailable, EstimateImageType estImageType);

    /** 画边框线
    */
    void DrawBorderLine(IRender* pRender, const UiPointF& pt1, const UiPointF& pt2,
                        float fBorderSize, UiColor dwBorderColor, int8_t borderDashStyle);

    /** 设置直角的剪辑区域
    */
    std::unique_ptr<AutoClip> CreateRectClip(IRender* pRender, const UiRect& rc, bool bClip) const;

    /** 设置圆角的剪辑区域
    */
    std::unique_ptr<AutoClip> CreateRoundClip(IRender* pRender, const UiRect& rc, bool bRoundClip) const;

private:
    /** 绘制边框：根据条件判断绘制圆角矩形边框还是普通矩形边框
    */
    void PaintBorders(IRender* pRender, UiRect rcDraw, 
                      float fBorderSize, UiColor dwBorderColor,
                      int8_t borderDashStyle) const;

    /** 绘制圆角矩形
    */
    void DrawRoundRect(IRender* pRender, const UiRect& rc, float rx, float ry,
                       UiColor dwBorderColor, float fBorderSize,
                       int8_t borderDashStyle) const;
    void DrawRoundRect(IRender* pRender, const UiRectF& rc, float rx, float ry,
                       UiColor dwBorderColor, float fBorderSize,
                       int8_t borderDashStyle) const;

    /** 填充圆角矩形
    */
    void FillRoundRect(IRender* pRender, const UiRect& rc, float rx, float ry, UiColor dwColor) const;

    /** 当前控件是否为窗口的Root节点
    */
    bool IsRootBox() const;

    /** 当前Window是否为圆角的(用于确定是否采用与Windows一样的圆角绘制方式)
    */
    bool IsWindowRoundRect() const;

    /** 判断是否需要采用圆角矩形绘制边框
    */
    bool ShouldBeRoundRectBorders() const;

public:
    /** 判断是否需要采用圆角矩形填充背景色
    */
    bool ShouldBeRoundRectFill() const;

    /** 获取指定状态下的图片大小(按需加载图片)
    */
    UiSize GetStateImageSize(StateImageType imageType, ControlStateType stateType);

    /** 获取指定类型、指定状态的图片对象指针（外部不需要释放；可能返回nullptr）
    * 用于需要自行指定目标矩形绘制状态图片的场景（如 Panel 的折叠箭头）
    */
    Image* GetStateImageData(StateImageType imageType, ControlStateType stateType) const;

    /** 立即设置系统光标（不改变控件的光标类型属性，鼠标移出后仍按控件的光标类型显示）
    * @param [in] cursorType 光标类型
    */
    void SetCursor(CursorType cursorType);

    /** 设置绘制顺序
    * @param [in] nPaintOrder 0 表示常规绘制，非0表示指定绘制顺序，值越大表示越晚绘制
    */
    void SetPaintOrder(uint8_t nPaintOrder);

    /** 获取绘制顺序
    */
    uint8_t GetPaintOrder() const;

    /** 获取一个字体ID对应的字体数据接口
    * @param[in] strFontId 要设置的字体ID，该字体ID必须在 global.xml 中存在
    * @return 成功返回字体接口，外部调用不需要释放资源；如果失败则返回nullptr
    */
    IFont* GetIFontById(const DString& strFontId) const;

    /** 设置为动画模式(该模式下，可减少不必要的绘制)
    * @param [in] bAnimationMode true表示设置为动画模式，false表示取消动画模式
    */
    void SetAnimationMode(bool bAnimationMode);

    /** 获取当前是否为动画模式
    */
    bool IsAnimationMode() const;

protected:
    /** 设置可见状态事件
    * @param [in] bChanged true表示状态发生变化，false表示状态未发生变化
    */
    virtual void OnSetVisible(bool bChanged) override;

    /** 设置可用状态事件
    * @param [in] bChanged true表示状态发生变化，false表示状态未发生变化
    */
    virtual void OnSetEnabled(bool bChanged) override;

private:
    /** 是否含有BoxShadow
    */
    bool HasBoxShadow() const;

    /** 设置控件状态的值，并触发状态变化事件
     * @param[in] controlState 要设置的控件状态，请参考 `ControlStateType` 枚举
     */
    void PrivateSetState(ControlStateType controlState);

    /** 获取渐变颜色的方向
    */
    int8_t GetColor2Direction(const UiString& bkColor2Direction) const;

    /** 解析并处理动画播放属性
    */
    void ParseStartImageAnimation(const DString& value);

    /** 解析并处理动画停止属性
    */
    void ParseStopImageAnimation(const DString& value);

    /** 解析并处理动画设置当前帧属性
    */
    void ParseSetImageAnimationFrame(const DString& value);

    /** 触发图片加载完成和解码完成事件
    */
    void FireImageEvent(Image* pImagePtr, const DString& imageFilePath, bool bLoadImage, bool bLoadError, bool bDecodeError) const;

    /** 创建一个临时的Render对象
    */
    std::unique_ptr<IRender> CreateTempRender() const;

    /** 校验事件类型是否有效、是否匹配
    * @return 返回true表示校验通过，返回false表示校验未通过
    */
    bool CheckEventType(const EventArgs& msg, EventType eventType) const;

private:
    /** 获取AttachXXX接口的监听事件管理器
    */
    EventMap& GetAttachEventMap();
    bool HasAttachEventMap() const;

    /** 获取通过XML中，配置<Event>标签添加的响应事件管理接口
    */
    EventMap& GetXmlEventMap();
    bool HasXmlEventMap() const;

    /** 获取通过AttachBubbledEvent接口添加的事件管理接口
    */
    EventMap& GetBubbledEventMap();
    bool HasBubbledEventMap() const;

    /** 获取通过XML中，配置<BubbledEvent>标签添加的响应事件管理接口
    */
    EventMap& GetXmlBubbledEventMap();
    bool HasXmlBubbledEventMap() const;

    /** 上下文菜单事件(kEventContextMenu)的处理函数(AttachPopupMenu 内部使用)
    */
    bool OnContextMenuEvent(const EventArgs& args);

private:
    /** 获取Hovered动画的播放接口
    */
    AnimationPlayer* GetHoveredAnimationPlayer() const;

private:
    /** 图片异步解码的实现函数
    */
    struct TAsyncImageDecode;
    static void AsyncDecodeImageData(std::shared_ptr<TAsyncImageDecode> pAsyncDecoder);

    /** 启动图片数据的异步解码（如果满足启动条件）
    * @param [in] duiImage 图片接口
    * @param [in] imageInfo 图片信息
    * @param [in] imagePath 图片文件路径（用于解码完成的事件通知）
    */
    void StartAsyncDecodeImage(Image& duiImage, const std::shared_ptr<ImageInfo>& imageInfo, const DString& imagePath) const;

    /** 多帧图片的预解码窗口是否已关闭（返回false表示不需要继续解码，等播放推进后再继续）
    */
    static bool IsAsyncDecodeWindowOpen(const std::shared_ptr<TAsyncImageDecode>& pAsyncDecoder);

    /** 颜色转换函数的实现
    */
    static UiColor PrivateGetUiColor(const DString& colorName, Window* pWindow);

private:
    //回调事件管理
    struct TEventMapData
    {
        //通过AttachXXX接口，添加的监听事件
        EventMap m_attachEvent;

        //通过XML中，配置<Event标签添加的响应事件，最终由Control::OnApplyAttributeList函数响应具体操作
        EventMap* m_pXmlEvent = nullptr;

        //通过AttachBubbledEvent接口添加的事件
        EventMap* m_pBubbledEvent = nullptr;

        //通过XML中，配置<BubbledEvent标签添加的响应事件，最终由Control::OnApplyAttributeList函数响应具体操作
        EventMap* m_pXmlBubbledEvent = nullptr;

        //该数据块通过std::unique_ptr独占持有，禁止拷贝，避免裸指针被浅拷贝后重复释放
        TEventMapData() = default;
        TEventMapData(const TEventMapData&) = delete;
        TEventMapData& operator=(const TEventMapData&) = delete;

        //析构函数中释放资源
        ~TEventMapData()
        {
            if (m_pXmlEvent != nullptr) {
                delete m_pXmlEvent;
                m_pXmlEvent = nullptr;
            }
            if (m_pBubbledEvent != nullptr) {
                delete m_pBubbledEvent;
                m_pBubbledEvent = nullptr;
            }
            if (m_pXmlBubbledEvent != nullptr) {
                delete m_pXmlBubbledEvent;
                m_pXmlBubbledEvent = nullptr;
            }
        }
    };

    //Tooltip数据
    struct TTooltipData
    {
        //ToolTip的默认宽度（逻辑像素，创建数据时按当前DPI换算为实际像素）
        static constexpr int32_t kDefaultWidth = 500;

        explicit TTooltipData(int32_t nTooltipWidth) : m_nTooltipWidth(nTooltipWidth) {}

        //ToolTip的文本内容
        UiString m_sToolTipText;

        //ToolTip的文本ID
        UiString m_sToolTipTextId;

        //ToolTip的宽度
        int32_t m_nTooltipWidth;
    };

    //边框相关数据
    struct TBorderData
    {
        //控件四边的边框大小（可分别设置top/bottom/left/right四个边的值）
        UiRectF m_rcBorderSize;

        //控件四边边框的线条类型
        int8_t m_borderDashStyle = 0;

        //边框颜色, 每个状态可以指定不同的边框颜色
        std::unique_ptr<StateColorMap> m_pBorderColorMap;

        //焦点状态下的边框颜色
        UiString m_focusedBorderColor;

        /** 边框圆角大小(与m_rcBorderSize联合应用)或者阴影的圆角大小(与m_boxShadow联合应用)
            仅当 m_rcBorderSize 四个边框值都有效, 并且都相同时
            其值为原始值，未经DPI缩放
        */
        UiSize16 m_borderRound;
    };

    //背景色/前景色等颜色相关数据
    struct TColorData
    {
        //控件的背景颜色
        UiString m_strBkColor;

        //控件的第二背景色(实现渐变背景色)
        UiString m_strBkColor2;

        //控件的第二背景色方向：："1": 左->右，"2": 上->下，"3": 左上->右下，"4": 右上->左下
        int8_t m_nBkColor2Direction = 1;

        //控件的前景颜色
        UiString m_strForeColor;

        //焦点状态虚线矩形的颜色
        UiString m_focusedRectColor;
    };

    //拖放相关数据
    struct TDragDropData
    {
        //是否开启拖放功能
        bool m_bDragDropEnabled = false;

        //是否开启文件拖放功能
        bool m_bDropFileEnabled = false;
        bool m_bDropFileEnabledDefined = false;

        //文件拖放的过滤器（按文件后缀名，比如:".txt;.csv"，表示仅支持txt和csv文件）
        UiString m_dropFileTypes;

#ifdef DUILIB_BUILD_FOR_WIN
        //拖放实现：Windows
        std::shared_ptr<ControlDropTargetImpl_Windows> m_pDropTargetWindows;
#endif

#ifdef DUILIB_BUILD_FOR_SDL
        //拖放实现：SDL
        std::shared_ptr<ControlDropTargetImpl_SDL> m_pDropTargetSDL;
#endif
    };

    /** 动画相关数据
    */
    struct TAnimationData
    {
        /** 控件动画播放管理器
        */
        std::unique_ptr<AnimationManager> m_animationManager;

        /** 控件播放动画时的渲染偏移(X坐标偏移和Y坐标偏移)
        */
        UiPoint m_renderOffset;
    };

    //上下文菜单便捷绑定的数据
    struct TContextMenuData
    {
        //菜单XML资源文件名(相对于窗口的资源路径)
        UiString m_menuXml;

        //菜单项被激活后的回调函数
        ContextMenuActionEvent m_actionCallback;

        //菜单弹出后的回调函数(用于动态调整菜单内容)
        ContextMenuCreatingEvent m_creatingCallback;
    };

    /** 非激活（窗口失去激活）状态下的外观数据
    * @note 仅在XML中配置了wndinactive_*属性时才创建，未配置的控件不产生内存开销
    */
    struct TInactiveState
    {
        /** 背景色(wndinactive_bkcolor)
        */
        UiString m_bkColor;

        /** 状态颜色(wndinactive_*_color)
        */
        UiString m_stateColors[kControlStateCount];

        /** 文字颜色(wndinactive_*_text_color)
        */
        UiString m_textColors[kControlStateCount];

        /** 边框颜色(wndinactive_*_border_color)
        */
        UiString m_borderColors[kControlStateCount];

        /** 状态图片(wndinactive_*_image)，按需创建
        */
        std::unique_ptr<StateImageMap> m_pStateImages;
    };

    /** 不常用的功能数据
    */
    struct TOtherData
    {
        /** 控件阴影，其圆角大小通过m_borderRound变量控制
        */
        std::unique_ptr<BoxShadow> m_pBoxShadow;

        /** 控件"加载中"逻辑的实现接口
        */
        std::unique_ptr<ControlLoading> m_pLoading;

        /** Tooltip数据
        */
        std::unique_ptr<TTooltipData> m_pTooltip;

        /** 上下文菜单便捷绑定的数据(AttachPopupMenu接口)
        */
        std::unique_ptr<TContextMenuData> m_pContextMenuData;

        /** 绘制渲染引擎接口(控件自身，仅当设置透明度时使用)
        */
        std::unique_ptr<IRender> m_pTempRender;

        /** 控件动画相关数据
        */
        std::unique_ptr<TAnimationData> m_pAnimationData;

        /** 拖放相关数据
        */
        std::unique_ptr<TDragDropData> m_pDragDropData;

        /** Hovered动画的播放接口
        */
        std::unique_ptr<AnimationPlayer> m_pHoveredAnimationPlayer;

        /** 用户绑定到控件的自定义字符串数据（多数控件不会使用，按需分配）
        */
        UiString m_sDataID;

        /** 非激活状态的外观数据（按需创建）
        */
        std::unique_ptr<TInactiveState> m_pInactiveState;
    };

    /** 检查并创建“不常用的功能数据”
    */
    TOtherData& CheckOtherData();

    /** 获取“不常用的功能数据”（未创建时返回nullptr，不会创建）
    */
    TOtherData* GetOtherData() const;

    /** 获取“非激活状态外观数据”（未创建时返回nullptr，不会创建）
    */
    TInactiveState* GetInactiveState() const;

    /** 检查并创建“非激活状态外观数据”
    */
    TInactiveState& CheckInactiveState();

    /** 从非激活状态的颜色数组中取值（含回退到非激活normal状态）
    */
    DString GetInactiveColorByArray(const UiString* pColors, ControlStateType stateType) const;

    /** 非激活状态的颜色数组中是否含有指定状态的颜色（不构造字符串，用于性能敏感的探测场景）
    */
    bool HasInactiveColorByArray(const UiString* pColors, ControlStateType stateType) const;

    /** 设置非激活状态的颜色值
    */
    void SetInactiveColor(UiString* pColors, ControlStateType stateType, const DString& strValue);

    /** 解析非激活状态属性（属性名已经去掉"wndinactive_"前缀）
    * @return 返回true表示属性已被处理，false表示不是非激活状态属性
    */
    bool ParseInactiveAttribute(const DString& strName, const DString& strValue);

    /** 检查并创建拖放相关数据
    */
    TDragDropData& CheckDragDropData();

    /** 状态数据（状态颜色映射、状态图片映射，按需创建）
    */
    struct TStateData
    {
        /** 状态与颜色值MAP，每个状态可以指定不同的颜色
        */
        std::unique_ptr<StateColorMap2> m_pColorMap;

        /** 控件图片类型与状态图片的MAP
        */
        std::unique_ptr<StateImageMap> m_pImageMap;
    };

    /** 检查并创建“状态数据”
    */
    TStateData& CheckStateData();

    /** 获取状态颜色映射（未创建时返回nullptr，不会创建）
    */
    StateColorMap2* GetStateColorMap() const;

    /** 检查并创建状态颜色映射
    */
    StateColorMap2& CheckStateColorMap();

    /** 获取状态图片映射（未创建时返回nullptr，不会创建）
    */
    StateImageMap* GetStateImageMap() const;

    /** 检查并创建状态图片映射
    */
    StateImageMap& CheckStateImageMap();

private:
    /** 背景图片
    */
    std::unique_ptr<Image> m_pBkImage;

    /** 边框数据
    */
    std::unique_ptr<TBorderData> m_pBorderData;

    /** 背景色
    */
    std::unique_ptr<TColorData> m_pColorData;

    /** 状态数据（状态颜色映射、状态图片映射）
    */
    std::unique_ptr<TStateData> m_pStateData;

    /** 回调事件管理器
    */
    std::unique_ptr<TEventMapData> m_pEventMapData;

    /** 其他不常用的数据
    */
    std::unique_ptr<TOtherData> m_pOtherData;

    /** 控件的绘制区域
    */
    UiRect m_rcPaint;

    /** 用户数据ID(整型值)
    */
    size_t m_uUserDataID;

private:
    /** box-shadow是否已经绘制（由于box-shadow绘制会超过GetRect()范围，所以需要特殊处理）
    */
    bool m_bBoxShadowPainted;

    /** 控件状态(ControlStateType)
    */
    int8_t m_controlState;

    //控件的透明度（0 - 255，0为完全透明，255为不透明）
    uint8_t m_nAlpha;

    //控件为Hovered状态时的透明度（0 - 255，0为完全透明，255为不透明）
    uint8_t m_nHoveredAlpha;

    //鼠标焦点是否在控件上
    bool m_bMouseFocused;

    //控件是否响应上下文菜单
    bool m_bContextMenuUsed;

    //控件不需要焦点（如果为true，则控件不会获得焦点）
    bool m_bNoFocus;

    //是否允许TAB切换焦点（默认false，由交互控件在自己的构造函数中开启）
    bool m_bAllowTabstop;

    //控件的光标类型(CursorType)
    CursorType m_cursorType;

    //是否显示焦点状态(一个虚线构成的矩形)
    bool m_bShowFocusedRect;

    //绘制顺序: 0 表示常规绘制，非0表示指定绘制顺序，值越大表示绘制越晚绘制
    uint8_t m_nPaintOrder;

    /** 是否为动画模式(该模式下，可减少不必要的绘制)
    */
    bool m_bAnimationMode;

    //边框是否在顶层（即先绘制子控件，后绘制边框，避免边框被子控件覆盖）
    bool m_bBordersOnTop;

    //是否处于MouseEnter状态（用于触发事件的标志）
    bool m_bMouseEnter;
};

} // namespace ui

#endif // UI_CORE_CONTROL_H_
