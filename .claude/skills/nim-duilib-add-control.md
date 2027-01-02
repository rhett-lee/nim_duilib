---
name: nim-duilib-add-control
description: 向 nim_duilib 界面添加控件（XML + C++ 事件绑定）
trigger: 当用户要求添加按钮、输入框、列表、复选框等控件时触发
---

# 添加控件

> 本文是**在 XML 里使用已有控件**。若要从零给框架新增一个控件类（含注册、示例、双语文档、编译测试），
> 请看 `new-control.md`。

## 1. 确认控件需求

- 控件类型（按钮、输入框、列表等）
- 放置位置（哪个XML文件、哪个容器内）
- 是否需要 C++ 事件处理

## 2. 控件 XML 速查

**按钮 Button:**

```xml
<Button name="btn_submit" text="提交" width="80" height="32"
        class="btn_global_icon_primary" tooltip_text="点击提交"/>
```

**文本标签 Label:**

```xml
<Label name="lbl_info" text="信息文本" font="system_regular_14"
       normal_text_color="default_font_color" text_align="left,vcenter"/>
```

**输入框 RichEdit (单行):**

```xml
<RichEdit name="edit_input" width="200" height="30"
          single_line="true" prompt_text="请输入..."
          font="system_regular_14" text_padding="4,2,4,2"
          border_size="1" border_color="gray" border_round="4,4"
          hot_border_color="blue" focus_border_color="blue"/>
```

**输入框 RichEdit (多行):**

```xml
<RichEdit name="edit_content" width="stretch" height="200"
          multi_line="true" word_wrap="true" vscrollbar="true"
          want_return="true" prompt_text="请输入内容..."
          border_size="1" border_color="gray"/>
```

**密码输入框:**

```xml
<RichEdit name="edit_pwd" width="200" height="30"
          single_line="true" password="true" prompt_text="请输入密码"
          border_size="1" border_color="gray" border_round="4,4"/>
```

**复选框 CheckBox:**

```xml
<CheckBox name="chk_agree" text="我同意协议" class="checkbox_outline"/>
```

**单选按钮 RadioButton（与 Option 等价，新代码推荐）:**

```xml
<RadioButton name="opt_male" text="男" group="gender" class="radio_default" selected="true"/>
<RadioButton name="opt_female" text="女" group="gender" class="radio_default"/>
```

`<Option>` 是历史名，与 `<RadioButton>` 属同一实现（`RadioButtonTemplate<T>` 派生自 `OptionTemplate<T>`），行为完全一致；两者共用同一张组表，同名 `group` 下互相排斥。
容器形态 `<RadioButtonBox>` / `<RadioButtonHBox>` / `<RadioButtonVBox>` 分别继承 Box / HBox / VBox，与 `<OptionBox>` / `<OptionHBox>` / `<OptionVBox>` 一一对应，均可直接使用。

**下拉框 Combo:**

```xml
<Combo name="combo_type" class="combo" width="150" height="30"/>
```

**进度条 Progress:**

```xml
<Progress name="prog_download" width="stretch" height="16"
          min="0" max="100" value="0"
          bkcolor="lightgray" progress_color="blue" border_round="8,8"/>
```

**滑块 Slider:**

```xml
<Slider name="slider_volume" width="200" height="20"
        min="0" max="100" value="50" step="1"/>
```

**列表 VListBox:**

```xml
<VListBox name="list_items" width="stretch" height="stretch"
          vscrollbar="true" class="list"/>
```

**树形控件 TreeView:**

```xml
<TreeView name="tree_files" width="stretch" height="stretch"
          vscrollbar="true" class="tree_view"/>
```

**分隔线 Line:**

```xml
<Line line_color="gray" line_width="1" height="1"/>           <!-- 水平线 -->
<Line vertical="true" line_color="gray" line_width="1" width="1"/>  <!-- 垂直线 -->
```

**日期选择 DateTime:**

```xml
<!-- 默认显示今天：current_time="true" 会在加载时初始化为当前本地时间 -->
<DateTime name="dt_start" width="160" height="30"
          format="%Y-%m-%d" edit_format="date_calendar" current_time="true"/>
```

**超级链接 HyperLink:**

```xml
<HyperLink text="访问官网" url="https://example.com"
           normal_text_color="blue" cursor_type="hand"/>
```

**IP地址 IPAddress:**

```xml
<IPAddress name="ip_server" width="200" height="30" ip="192.168.1.1"/>
```

**TabCtrl + TabBox 页签:**

```xml
<VBox>
    <TabCtrl name="tab_ctrl" height="32">
        <TabCtrlItem text="页签1" selected="true"/>
        <TabCtrlItem text="页签2"/>
    </TabCtrl>
    <TabBox name="tab_box">
        <VBox><!-- 页签1内容 --></VBox>
        <VBox visible="false"><!-- 页签2内容 --></VBox>
    </TabBox>
</VBox>
```

**可折叠面板 PanelVBox（另有 Panel / PanelHBox 两种布局）:**

```xml
<PanelVBox width="stretch" height="auto" min_height="120"
           title="分组标题" title_height="30"
           title_bk_color="bg_overlay" title_text_color="text_selected"
           title_font="system_bold_14"
           bkcolor="bg_container" border_size="1"
           border_color="border_control_normal" border_round="4,4"
           collapsible="true" collapsed="false" collapse_anim="220"
           padding="10,10,10,10">
    <!-- 标题栏之外的内容区；折叠时自动隐藏，不影响子控件 visible 状态 -->
    <Label text="内容..." text_color="text_muted"/>
</PanelVBox>
```

手风琴分组给同组面板加相同 `group="settings"`；标题栏右侧放常驻按钮用
`title_slot="控件name"`（该子控件设 `float="true"`）。完整属性表见 `api-reference.md` 第二节。

**侧边栏导航 NavigationView:**

```xml
<NavigationView name="nav" width="stretch" height="stretch"
                pane_title="工作台" pane_width="220" compact_pane_width="48"
                toggle_icon="file='nav/hamburger.svg' width='16' height='16' svg_replace_colors='#333333|border_svg_image'"
                settings_item="true" settings_page="page_settings"
                settings_text_id="STRID_NAV_SETTINGS"
                settings_icon="file='nav/settings.svg' width='16' height='16' svg_replace_colors='#333333|border_svg_image'">
    <!-- item：可选中导航项；header：分组标题；separator：分隔线 -->
    <NavigationViewItem item_type="header" text_id="STRID_NAV_GROUP_COMMON"/>
    <NavigationViewItem text_id="STRID_NAV_HOME" page="page_home"
                        icon="file='nav/home.svg' width='16' height='16' svg_replace_colors='#333333|border_svg_image'"/>
    <NavigationViewItem item_type="separator"/>
    <!-- 内容区：推荐显式提供一个 TabBox，导航项 page 与页面 name 一一对应 -->
    <TabBox name="nav_content">
        <VBox name="page_home"/>
        <VBox name="page_settings"/>
    </TabBox>
</NavigationView>
```

事件（`AttachNavSelectionChanged` / `AttachNavItemClick` / `AttachNavPaneToggling` /
`AttachNavPaneToggled`）见 `event-handler.md`；完整属性与子节点路由规则见 `api-reference.md` 第二节。

## 3. C++ 事件绑定代码

在窗口的 `OnInitWindow()` 中添加:

```cpp
// 按钮点击
if (auto* btn = dynamic_cast<ui::Button*>(FindControl(_T("btn_submit")))) {
    btn->AttachClick([this](const ui::EventArgs&) {
        // 处理点击
        return true;
    });
}

// 复选框
if (auto* chk = dynamic_cast<ui::CheckBox*>(FindControl(_T("chk_agree")))) {
    chk->AttachSelect([this](const ui::EventArgs&) { /* 选中 */ return true; });
    chk->AttachUnSelect([this](const ui::EventArgs&) { /* 取消 */ return true; });
}

// 输入框文本变化
if (auto* edit = dynamic_cast<ui::RichEdit*>(FindControl(_T("edit_input")))) {
    edit->AttachTextChanged([this](const ui::EventArgs&) {
        // 文本变化
        return true;
    });
}

// 下拉框选择变化
if (auto* combo = dynamic_cast<ui::Combo*>(FindControl(_T("combo_type")))) {
    combo->AttachSelect([this](const ui::EventArgs& args) {
        const size_t selIndex = static_cast<size_t>(args.wParam); // wParam 类型是 WPARAM
        return true;
    });
}

// 列表选择
if (auto* list = dynamic_cast<ui::ListBox*>(FindControl(_T("list_items")))) {
    list->AttachSelect([this](const ui::EventArgs& args) {
        const size_t newSel = static_cast<size_t>(args.wParam);
        return true;
    });
}
```

## 4. 动态添加数据

```cpp
// Combo 添加选项
if (auto* combo = dynamic_cast<ui::Combo*>(FindControl(_T("combo_type")))) {
    auto* treeView = combo->GetTreeView();
    auto* root = treeView->GetRootNode();
    for (int i = 0; i < 5; i++) {
        auto* node = new ui::TreeNode(this);
        node->SetClass(_T("tree_node"));
        node->SetText(ui::StringUtil::Printf(_T("选项 %d"), i));
        root->AddChildNode(node);
    }
    combo->SetCurSel(0);
}

// ListBox 添加项
if (auto* list = dynamic_cast<ui::ListBox*>(FindControl(_T("list_items")))) {
    for (int i = 0; i < 20; i++) {
        auto* item = new ui::ListBoxItem(this);
        item->SetClass(_T("list_item"));  // 真名 list_item；listitem 是 <Alias> 旧名
        item->SetText(ui::StringUtil::Printf(_T("列表项 %d"), i));
        item->SetFixedHeight(ui::UiFixedInt(28), true, true);
        list->AddItem(item);
    }
}
```

## 5. 注意

- `class` 属性必须写在所有属性最前面
- `FindControl` 返回的是 `Control*`，务必 `dynamic_cast` 到具体类型并判空
- 引用不存在的 Class 时控件会没有任何样式且**不报错**，写之前先在
  `bin/resources/themes/default/global.xml` 里核对 `<Class name=...>` 是否存在
- 完整的控件属性表见 `api-reference.md` 第三节
