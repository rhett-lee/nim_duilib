#ifndef UI_CONTROL_MENU_H_
#define UI_CONTROL_MENU_H_

#include "duilib/Utils/WinImplBase.h"
#include "duilib/Box/ListBox.h"
#include "duilib/Core/ControlPtrT.h"

namespace ui {

//菜单对齐方式
enum MenuAlignment
{
    eMenuAlignment_Left         = 1 << 1,
    eMenuAlignment_Top          = 1 << 2,
    eMenuAlignment_Right        = 1 << 3,
    eMenuAlignment_Bottom       = 1 << 4,
    eMenuAlignment_Intelligent  = 1 << 5    //智能的防止被遮蔽
};

//菜单关闭类型
enum class MenuCloseType
{
    eMenuCloseThis,  //适用于关闭当前级别的菜单窗口，如鼠标移入时
    eMenuCloseAll     //关闭所有菜单窗口，如失去焦点时
};

//菜单弹出位置的类型
enum class MenuPopupPosType
{   //鼠标点击的point属于菜单的哪个位置        1.-----.2       1左上 2右上              
    //                                     |     |
    //这里假定用户是喜欢智能的                3.-----.4       3左下 4右下
    RIGHT_BOTTOM    = eMenuAlignment_Right | eMenuAlignment_Bottom | eMenuAlignment_Intelligent,
    RIGHT_TOP       = eMenuAlignment_Right | eMenuAlignment_Top    | eMenuAlignment_Intelligent,
    LEFT_BOTTOM     = eMenuAlignment_Left  | eMenuAlignment_Bottom | eMenuAlignment_Intelligent,
    LEFT_TOP        = eMenuAlignment_Left  | eMenuAlignment_Top    | eMenuAlignment_Intelligent,
    //这里是normal，非智能的
    RIGHT_BOTTOM_N  = eMenuAlignment_Right | eMenuAlignment_Bottom,
    RIGHT_TOP_N     = eMenuAlignment_Right | eMenuAlignment_Top,
    LEFT_BOTTOM_N   = eMenuAlignment_Left  | eMenuAlignment_Bottom,
    LEFT_TOP_N      = eMenuAlignment_Left  | eMenuAlignment_Top
};

#include "observer_impl_base.hpp"
struct ContextMenuParam
{
    MenuCloseType wParam;
    /** 菜单相关的窗口（eMenuCloseThis 时用于查找上级菜单）
    *   使用 ControlPtrT 做生命周期保护：窗口销毁后会自动失效（get() 返回 nullptr），
    *   避免广播过程中窗口被销毁而出现悬空指针
    */
    ControlPtrT<WindowBase> pWindow;
};

typedef class ObserverImpl<bool, ContextMenuParam> ContextMenuObserver;
typedef class ReceiverImpl<bool, ContextMenuParam> ContextMenuReceiver;

/////////////////////////////////////////////////////////////////////////////////////
//


/** 选择菜单项的回调函数原型: 在菜单消失后，用于获取用户点击了哪个菜单项(鼠标点击或者键盘回车激活)
* @param [in] menuName 菜单名称(即XML 中的 name 属性，这代表菜单项的ID)
* @param [in] nMenuLevel 菜单层级（0表示一级菜单，1表示二级菜单，...）
* @param [in] itemName 菜单项的名称，相当于命令ID(即XML 中的 name 属性，这代表菜单项的ID)
* @param [in] nItemIndex 菜单项的索引序号（从0开始的序号）
*/
typedef std::function<void (const DString& menuName, int32_t nMenuLevel,
                            const DString& itemName, size_t nItemIndex)> MenuItemActivatedEvent;

class MenuItem;
class MenuBar;
class AnimationPlayer;
class DpiManager;

/** 菜单类，功能要点如下：
*  1. 从XML资源文件加载菜单内容，并按指定位置弹出显示
*  2. 支持多级子菜单，子菜单使用独立的XML模板
*  3. 支持智能对齐，避免菜单被屏幕边缘遮挡
*  4. 菜单项被激活（鼠标点击或者键盘回车）后，通过回调函数通知调用方
*/
class DUILIB_API Menu : public WindowImplBase, public ContextMenuReceiver
{
    typedef WindowImplBase BaseClass;
public:
    /** 构造函数，初始化菜单的父窗口句柄
    * @param [in] pParentWindow 菜单的父窗口
    * @param [in] pRelatedControl 菜单的关联控件，菜单弹出时，设置关联控件的状态为Pushed
    * @param [in] pMenuBar 关联的菜单栏控件接口
    */
    explicit Menu(Window* pParentWindow,
                  Control* pRelatedControl = nullptr,
                  MenuBar* pMenuBar = nullptr);

    /** 析构函数
    */
    virtual ~Menu() override;

    /** 设置资源加载的文件夹名称，如果没设置，内部默认为 "menu"
    *   XML文件中的资源（图片、XML等），均在这个文件夹中查找
    */
    void SetSkinFolder(const DString& skinFolder);

    /** 设置多级子菜单的XML模板文件及属性
    @param [in] submenuXml 子菜单的XML模板文件名，如果没设置，内部默认为 "submenu.xml"
    @param [in] submenuNodeName 子菜单XML文件中，子菜单项插入位置的节点名称，如果没设置，内部默认为 "submenu"
    */
    void SetSubMenuXml(const DString& submenuXml, const DString& submenuNodeName);

    /** 初始化菜单配置，并且显示菜单
    *   返回后，可以通过FindControl函数来找到菜单项，进行后续操作
    * @param [in] xml 菜单XML资源文件名，内部会与GetSkinFolder()拼接成完整路径
    * @param [in] point 菜单弹出位置, 屏幕坐标
    * @param [in] popupPosType 菜单弹出位置类型
    * @param [in] noFocus 菜单弹出后，不激活窗口，避免抢焦点
    * @param [in] pOwner 父菜单的接口，如果这个值不是nullptr，则这个菜单是多级菜单模式
    */
    void ShowMenu(const DString& xml, 
                  const UiPoint& point,
                  MenuPopupPosType popupPosType = MenuPopupPosType::LEFT_TOP, 
                  bool noFocus = false,
                  MenuItem* pOwner = nullptr);

    /** 关闭菜单
    */
    void CloseMenu();

    /** 注册菜单项激活的回调函数, 在菜单消失后，用于获取用户点击了哪个菜单项(鼠标点击或者键盘回车激活)
    * @param [in] callback 回调函数
    */
    void AttachMenuItemActivated(MenuItemActivatedEvent callback);

    /** 清空所有回调函数
    */
    void ClearMenuItemActivated();

public:
    /** 添加子菜单项
    * @param [in] pMenuItem 子菜单项
    * @return true 表示添加成功
    */
    bool AddMenuItem(MenuItem* pMenuItem);

    /** 在指定位置添加子菜单项
    * @param [in] pMenuItem 子菜单项
    * @param [in] iIndex 插入位置的索引号
    * @return true 表示添加成功
    */
    bool AddMenuItemAt(MenuItem* pMenuItem, size_t iIndex);

    /** 删除菜单项
    * @param [in] pMenuItem 要删除的菜单项
    * @return true 表示删除成功
    */
    bool RemoveMenuItem(MenuItem* pMenuItem);

    /** 删除指定位置的菜单项
    * @param [in] iIndex 菜单项的索引号
    * @return true 表示删除成功
    */
    bool RemoveMenuItemAt(size_t iIndex);

    /** 获取菜单项个数
    * @return 返回菜单项的个数
    */
    size_t GetMenuItemCount() const;

    /** 获取指定位置的菜单项
    * @param [in] iIndex 菜单项的索引号
    * @return 返回菜单项指针，不存在时返回 nullptr
    */
    MenuItem* GetMenuItemAt(size_t iIndex) const;

    /** 按名称获取菜单项
    * @param [in] name 菜单项名称（XML 中的 name 属性）
    * @return 返回菜单项指针，不存在时返回 nullptr
    */
    MenuItem* GetMenuItemByName(const DString& name) const;

    /** 获取菜单关联的控件
    * @return 返回关联的控件指针
    */
    Control* GetRelatedControl() const;

    /** 动态添加/删除菜单项后，重新计算菜单的大小与位置
    */
    void RefreshMenuLayout();

private:
    friend MenuItem; //需要访问部分私有成员函数

    //获取全局菜单Observer对象
    static ContextMenuObserver& GetMenuObserver();

    //与父菜单对象解除关联关系
    void DetachOwner();

    /** 解除本菜单的所有下级菜单窗口与菜单项之间的关联关系，并关闭这些下级菜单窗口
    *   需要在窗口原生句柄销毁前调用，确保下级菜单窗口不会晚于本菜单的控件树销毁
    */
    void DetachSubMenuWnds();

private:
    // 重新调整菜单的大小
    bool ResizeMenu();

    // 重新调整子菜单的大小
    bool ResizeSubMenu();

    /** 预取窗口的初始大小（菜单XML一般不需要设置size属性，因此该大小是可选的）
    * @param [out] szWindow 窗口大小（含阴影区域，布局坐标）；XML未定义size时返回(0,0)表示大小未知
    * @param [out] rcShadow 阴影边距（布局坐标），始终有效
    */
    void GetPrefetchWindowSize(UiSize& szWindow, UiPadding& rcShadow);

    /** 计算菜单窗口的显示矩形（布局坐标）
    * @param [in] szMenuWindow 窗口大小（含阴影区域）
    * @param [in] rcShadowCorner 阴影边距
    * @param [in] rcWork 显示器工作区
    * @param [in] ptAnchor 弹出位置的锚点
    * @return 窗口矩形（布局坐标）
    */
    UiRect CalcMenuWindowRect(const UiSize& szMenuWindow, const UiPadding& rcShadowCorner,
                              const UiRect& rcWork, const UiPoint& ptAnchor) const;

    /** 计算子菜单窗口的显示矩形（布局坐标）
    * @param [in] szSubMenuWindow 子菜单窗口大小（含阴影区域）
    * @param [in] rcCorner 阴影边距
    * @param [in] rcWork 显示器工作区
    * @param [in] dpi 用于坐标换算的DPI对象
    * @return 窗口矩形（布局坐标，含阴影区域）
    */
    UiRect CalcSubMenuWindowRect(const UiSize& szSubMenuWindow, const UiPadding& rcCorner,
                                 const UiRect& rcWork, const DpiManager& dpi) const;

    /** 获取布局管理的ListBox接口
    */
    ListBox* GetLayoutListBox() const;

    /** 菜单项激活(鼠标点击或者键盘回车激活)
    * @param [in] menuName 菜单名称(即XML 中的 name 属性，这代表菜单项的ID)
    * @param [in] nMenuLevel 菜单层级（0表示一级菜单，1表示二级菜单，...）
    * @param [in] itemName 菜单项的名称(即XML 中的 name 属性，这代表菜单项的ID)
    * @param [in] nItemIndex 菜单项的索引序号（从0开始的序号）
    */
    void OnMenuItemActivated(const DString& menuName, int32_t nMenuLevel,
                             const DString& itemName, size_t nItemIndex);

private:

    /** 关闭整棵菜单树：关闭所有下级菜单、当前菜单自身以及所有上级菜单
    */
    void CloseMenuTree();

    /** 启动"点击菜单外部关闭菜单"的全局检测（进程内只需启动一次，菜单显示期间有效）
    *   作为失焦关闭的兜底措施：菜单窗口没有获得焦点(noFocus)、焦点变化未被菜单感知，
    *   或者点击被其它窗口/原生子窗口消费时，仍能通过检测鼠标按下位置关闭菜单
    */
    static void StartOutsideClickCheck();

    /** "点击菜单外部关闭菜单"的全局轮询回调（UI线程）
    */
    static void OnOutsideClickCheckTick();

    /// 重写父类方法，提供个性化功能，请参考父类声明
    virtual bool Receive(ContextMenuParam param) override;

    /// 重写父类方法，提供个性化功能，请参考父类声明：皮肤文件与窗口初始化
    virtual ui::Control* CreateControl(const DString& pstrClass) override;
    virtual DString GetSkinFolder() override;
    virtual DString GetSkinFile() override;
    virtual void PreInitWindow() override;

    /** 当窗口即将被关闭时调用（此时窗口的原生句柄尚未销毁）
    */
    virtual void OnPreCloseWindow() override;
    virtual void OnCloseWindow() override;

    /** 在窗口销毁时会被调用，这是该窗口的最后一个消息（该类默认实现是清理资源，并销毁该窗口对象）
    */
    virtual void OnFinalMessage() override;

    /** 窗口失去焦点(WM_KILLFOCUS)
    * @param [in] pSetFocusWindow 接收键盘焦点的窗口（可以为nullptr）
    * @param [in] nativeMsg 从系统接收到的原始消息内容
    * @param [out] bHandled 消息是否已经处理，返回 true 表明已经成功处理消息，不需要再传递给窗口过程；返回 false 表示将消息继续传递给窗口过程处理
    * @return 返回消息的处理结果，如果应用程序处理此消息，应返回零
    */
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** 鼠标在菜单窗口的自绘阴影区域按下时：视为点击菜单外部，关闭菜单
    */
    virtual bool OnShadowAreaMouseDown(const UiPoint& pt) override;

    /** 判断点击位置是否属于菜单窗口的空白区域（未命中任何控件）：
    *   为避免 DPI/贴边/根节点边距不一致导致阴影判定出现死区，
    *   点击菜单窗口内未命中控件的位置统一视为“点击菜单外部”，用于关闭菜单
    */
    virtual bool IsPtInBlankArea(const UiPoint& pt) const override;


    /** 键盘按下(WM_KEYDOWN 或者 WM_SYSKEYDOWN)
    * @param [in] vkCode 虚拟键盘代码
    * @param [in] modifierKey 按键标志位，有效值：ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg 从系统接收到的原始消息内容
    * @param [out] bHandled 消息是否已经处理，返回 true 表明已经成功处理消息，不需要再传递给窗口过程；返回 false 表示将消息继续传递给窗口过程处理
    * @return 返回消息的处理结果，如果应用程序处理此消息，应返回零
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    //屏蔽的消息
    /// 重写父类方法，提供个性化功能，请参考父类声明
    virtual LRESULT OnContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    //菜单父窗口
    Window* m_pParentWindow;

    //菜单弹出位置
    UiPoint m_menuPoint;

    //菜单弹出位置的类型
    MenuPopupPosType m_popupPosType;

    //资源加载的文件夹名称
    UiString m_skinFolder;

    //子菜单的XML模板文件名
    UiString m_submenuXml;

    //子菜单XML文件中，子菜单项插入位置的节点名称
    UiString m_submenuNodeName;

    //菜单资源的xml文件名
    UiString m_xml;

    //菜单弹出时，是否为无聚焦模式
    bool m_noFocus;

    //菜单的父菜单接口
    MenuItem* m_pOwner;

    //菜单的父菜单接口的有效性标记：用于判断 m_pOwner 是否已经销毁
    std::weak_ptr<WeakFlag> m_pOwnerFlag;

    //菜单的布局接口
    ControlPtrT<ListBox> m_pListBox;

    //关联的控件
    ControlPtrT<Control> m_pRelatedControl;

    //关联的菜单栏控件接口
    ControlPtrT<MenuBar> m_pMenuBar;

private:
    //菜单项激活回调函数
    std::vector<MenuItemActivatedEvent> m_callbackList;

    //激活的菜单项信息
    struct ActiveMenuItem
    {
        DString m_menuName;
        int32_t m_menuLevel = 0;
        DString m_itemName;
        size_t m_itemIndex = Box::InvalidIndex;
    };
    std::unique_ptr<ActiveMenuItem> m_pActiveMenuItem;

    //菜单显示时的淡入动画播放器（受 PopupAnimation 全局开关控制）
    std::unique_ptr<AnimationPlayer> m_pFadeInPlayer;
};

/** 菜单项，功能要点如下：
*  1. 作为菜单中的一项，可包含下级子菜单
*  2. 支持动态添加、删除子菜单项
*  3. 鼠标悬停时展开下级菜单，被激活时触发菜单项激活回调
*/
class DUILIB_API MenuItem : public ListBoxItem
{
    typedef ListBoxItem BaseClass;
public:
    explicit MenuItem(Window* pWindow);

    /** 添加子菜单项
    * @param [in] pMenuItem 子菜单项
    * @return true 表示添加成功
    */
    bool AddSubMenuItem(MenuItem* pMenuItem);

    /** 在指定位置添加子菜单项
    * @param [in] pMenuItem 子菜单项
    * @param [in] iIndex 插入位置的索引号
    * @return true 表示添加成功
    */
    bool AddSubMenuItemAt(MenuItem* pMenuItem, size_t iIndex);

    /** 删除子菜单项
    * @param [in] pMenuItem 要删除的子菜单项
    * @return true 表示删除成功
    */
    bool RemoveSubMenuItem(MenuItem* pMenuItem);

    /** 删除指定位置的子菜单项
    * @param [in] iIndex 子菜单项的索引号
    * @return true 表示删除成功
    */
    bool RemoveSubMenuItemAt(size_t iIndex);

    /** 删除所有子菜单项
    */
    void RemoveAllSubMenuItem();

    /** 获取子菜单项个数
    * @return 返回子菜单项的个数
    */
    size_t GetSubMenuItemCount() const;

    /** 获取指定位置的子菜单项
    * @param [in] iIndex 子菜单项的索引号
    * @return 返回子菜单项指针，不存在时返回 nullptr
    */
    MenuItem* GetSubMenuItemAt(size_t iIndex) const;

    /** 按名称获取子菜单项
    * @param [in] name 子菜单项名称（XML 中的 name 属性）
    * @return 返回子菜单项指针，不存在时返回 nullptr
    */
    MenuItem* GetSubMenuItemByName(const DString& name) const;

    /** 菜单项激活（被点击或者通过回车激活）
    */
    virtual void Activate(const EventArgs* pMsg) override;

private:
    //获取一个菜单项下所有子菜单项的接口(仅包含菜单子项元素)
    static void GetAllSubMenuItem(const MenuItem* pParentElementUI, 
                                  std::vector<MenuItem*>& submenuItems);

    //获取一个菜单项下所有子菜单控件的接口(包含菜单子项元素和其他控件)
    static void GetAllSubMenuControls(const MenuItem* pParentElementUI,
                                      std::vector<Control*>& submenuControls);

private:
    /// 重写父类方法，提供个性化功能，请参考父类声明
    virtual bool ButtonUp(const ui::EventArgs& msg) override;
    virtual bool MouseEnter(const ui::EventArgs& msg) override;
    virtual void PaintChild(ui::IRender* pRender, const ui::UiRect& rcPaint) override;

    /** 计算控件大小(宽和高)
        如果设置了图片并设置 width 或 height 任意一项为 auto，将根据图片大小和文本大小来计算最终大小
     *  @param [in] szAvailable 可用大小，不包含内边距，不包含外边距
     *  @return 控件的估算大小，包含内边距(Box)，不包含外边距
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;

private:
    friend Menu; //需要访问部分私有成员函数

    /** 是否包含下级菜单项（不会创建子菜单窗口）
    */
    bool HasSubMenuItem() const;

    /** 检查子菜单，如果是下级菜单，则创建下级菜单窗口，并显示
    * @return true 表示有下级菜单并已显示
    */
    bool CheckSubMenuItem();

    /** 创建下级菜单窗口，并显示
    */
    void CreateMenuWnd();

private:
    //下级菜单窗口接口
    Menu* m_pSubWindow;
};

} // namespace ui

#endif // UI_CONTROL_MENU_H_
