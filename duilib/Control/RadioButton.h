#ifndef UI_CONTROL_RADIOBUTTON_H_
#define UI_CONTROL_RADIOBUTTON_H_

#include "duilib/Control/Option.h"
#include "duilib/duilib_defs.h"

namespace ui
{

/** 单选按钮控件（推荐名称，XML 节点名 RadioButton）

    RadioButton 与 Option 是同一实现的两种标签，不存在任何行为差异：
    本类仅重写 GetType()，组互斥、group 属性解析、选中事件全部继承自
    OptionTemplate，因此基类的改动对两者同时生效，无需同步维护两份实现。

    - 新代码推荐使用 RadioButton / <RadioButton>；
    - Option / <Option> 是历史名称，作为 XML 资源兼容名永久保留；
    - 两者共用 Window 的同一张 OptionGroup 表：同名 group 下跨两类仍然互斥。

    容器形态与 Option 一一对应，均注册为 XML 节点：
      RadioButton       / <RadioButton>       继承 Control
      RadioButtonBox    / <RadioButtonBox>    继承 Box
      RadioButtonHBox   / <RadioButtonHBox>   继承 HBox
      RadioButtonVBox   / <RadioButtonVBox>   继承 VBox
*/
template<typename InheritType = Control>
class RadioButtonTemplate : public OptionTemplate<InheritType>
{
    typedef OptionTemplate<InheritType> BaseClass;
public:
    explicit RadioButtonTemplate(Window* pWindow);

    /// 重写父类方法：仅更换控件类型名，其余功能与父类完全一致
    virtual DString GetType() const override;

    //本类不新增成员，所属组的清理由基类析构函数负责
};

template<typename InheritType>
RadioButtonTemplate<InheritType>::RadioButtonTemplate(Window* pWindow) :
    OptionTemplate<InheritType>(pWindow)
{
}

template<typename InheritType>
inline DString RadioButtonTemplate<InheritType>::GetType() const { return DUI_CTR_RADIOBUTTON; }

template<>
inline DString RadioButtonTemplate<Box>::GetType() const { return DUI_CTR_RADIOBUTTONBOX; }

template<>
inline DString RadioButtonTemplate<HBox>::GetType() const { return DUI_CTR_RADIOBUTTONHBOX; }

template<>
inline DString RadioButtonTemplate<VBox>::GetType() const { return DUI_CTR_RADIOBUTTONVBOX; }

/** 单选按钮（XML 节点名 RadioButton）
*/
typedef RadioButtonTemplate<Control> RadioButton;

/** 单选按钮容器（XML 节点名 RadioButtonBox）
*/
typedef RadioButtonTemplate<Box> RadioButtonBox;

/** 水平布局的单选按钮容器（XML 节点名 RadioButtonHBox）
*/
typedef RadioButtonTemplate<HBox> RadioButtonHBox;

/** 垂直布局的单选按钮容器（XML 节点名 RadioButtonVBox）
*/
typedef RadioButtonTemplate<VBox> RadioButtonVBox;

}

#endif // UI_CONTROL_RADIOBUTTON_H_
