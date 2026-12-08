
# nim_duilib LLM 快速参考

> 本文档专为 LLM/AI 代理优化，提供 nim_duilib 的核心 API 速查。

## 一、XML 布局结构

### 窗口模板
```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window size="800,600" min_size="240,100"
        caption="0,0,0,36" use_system_caption="false"
        snap_layout_menu="true" sys_menu="true" sys_menu_rect="0,0,36,36"
        shadow_type="default"
        size_box="4,4,4,4"
        icon="../public/caption/logo.ico">
  <VBox bkcolor="bk_wnd_darkcolor">
    <!-- 标题栏：引用公共类 window_title_bar（类内已含 name/宽高/背景色/非激活外观） -->
    <HBox class="window_title_bar">
      <Control />
      <Button class="btn_window_min" margin="0,2,0,2"/>
      <Box height="${SIZE_WND_BTN_HEIGHT}" width="${SIZE_WND_BTN_WIDTH}" margin="0,2,0,2">
        <Button class="btn_window_max" margin="0"/>
        <Button class="btn_window_restore" visible="false" margin="0"/>
      </Box>
      <Button class="btn_window_close" margin="0"/>
    </HBox>
    <!-- 内容区域 -->
    <Box>
      <!-- 放置你的内容 -->
    </Box>
  </VBox>
</Window>
```

### Window 属性速查
| 属性 | 类型 | 说明 |
|------|------|------|
| size | size | 窗口初始大小，支持百分比 "75%,75%" |
| min_size / max_size | size | 最小/最大尺寸 |
| caption | rect | 标题栏可拖动区域 "0,0,0,36" |
| size_box | rect | 可拖动调整大小的边距 "4,4,4,4" |
| shadow_type | string | 阴影类型: default/big/big_round/small/small_round/menu/menu_round/none/none_round/custom/system_default/system_not_round/system_round/system_small_round |
| shadow_attached | bool | 是否附加阴影，默认 true；一般只在关闭阴影时设为 false，无需显式设为 true |
| layered_window | bool | 是否为层窗口；一般无需设置，内部按需推导，仅浮层/下拉列表等特殊场景才显式开启 |
| alpha | int | 透明度 0-255 |
| round_corner | size | 窗口圆角 "4,4"，该值未经 DPI 缩放（逻辑像素）。使用自绘阴影时无需设置；`none_round` 类型会自动设置 |
| icon | string | 窗口图标路径(ico) |
| use_system_caption | bool | 使用系统标题栏 |
| text / textid | string | 窗口标题/多语言ID |

## 二、容器类型速查

| XML节点 | 布局方式 | 说明 |
|---------|---------|------|
| Box | 浮动(Layout) | 自由定位，子控件绝对或相对布局 |
| VBox | 垂直(VLayout) | 子控件从上到下依次排列 |
| HBox | 水平(HLayout) | 子控件从左到右依次排列 |
| VFlowBox | 垂直流式 | 垂直排列，自动换列 |
| HFlowBox | 水平流式 | 水平排列，自动换行 |
| Panel | 浮动(Layout) | 带标题栏的面板容器（`PanelTemplate<Box>`），可折叠/手风琴 |
| PanelHBox | 水平(HLayout) | 带标题栏的水平面板（`PanelTemplate<HBox>`） |
| PanelVBox | 垂直(VLayout) | 带标题栏的垂直面板（`PanelTemplate<VBox>`） |
| VTileBox | 垂直瓦片 | 网格式垂直排列，columns属性 |
| HTileBox | 水平瓦片 | 网格式水平排列，rows属性 |
| GridBox | 网格(GridLayout) | 网格布局，支持单元格合并 |
| TabBox | 浮动 | 多页签切换，仅显示当前页 |
| ScrollBox | 浮动+滚动条 | 可滚动的Box |
| VScrollBox | 垂直+滚动条 | 可滚动的VBox |
| HScrollBox | 水平+滚动条 | 可滚动的HBox |
| VListBox | 垂直列表 | 可选择的垂直列表 |
| HListBox | 水平列表 | 可选择的水平列表 |
| VirtualVListBox | 虚拟垂直列表 | 大数据量虚拟列表(垂直) |
| VirtualHListBox | 虚拟水平列表 | 大数据量虚拟列表(水平) |

### 容器属性
| 属性 | 类型 | 说明 |
|------|------|------|
| child_margin | int | 子控件间距(XY相同) |
| child_margin_x | int | 子控件水平间距 |
| child_margin_y | int | 子控件垂直间距 |
| child_halign | string | 子控件水平对齐: left/center/right |
| child_valign | string | 子控件垂直对齐: top/center/bottom |
| mouse_child | bool | 子控件是否响应鼠标 |
| padding | rect | 内边距 "L,T,R,B" |

### Panel 面板容器属性（Panel / PanelHBox / PanelVBox）

三种节点是同一模板 `PanelTemplate` 的实例（基类分别为 Box/HBox/VBox），在普通容器之外
增加标题栏与折叠/展开能力。头文件 `duilib/Box/Panel.h`，完整示例见 `examples/panel`。

| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| title | | string | 标题文字 |
| title_id | | string | 标题文字的多语言资源 ID（别名 titleid）；按当前语言解析标题，切换语言自动刷新，找不到 ID 保留原标题；用法同 Label 的 text_id |
| title_height | 28 | int | 标题栏高度（像素，DPI 自适应） |
| title_bk_color | | string | 标题栏背景语义色名，不设置则不绘制 |
| title_text_color | text_default | string | 标题文字语义色名 |
| title_text_align | left | string | 标题水平对齐：left/hcenter/right |
| title_font | system_bold_14 | string | 标题字体 ID |
| collapsible | false | bool | 是否可点击标题栏折叠/展开 |
| collapsed | false | bool | 初始折叠状态（不播动画、不触发事件） |
| collapse_trigger | title | string | 折叠热区：title（整个标题栏）/ arrow（仅箭头） |
| collapse_anim | 0 | int | 折叠动画毫秒数，0 立即切换（建议 150~300） |
| arrow_align | right | string | 箭头位置：right/left |
| group | | string | 手风琴分组名；同窗口同组同时只展开一个（可全折叠） |
| title_slot | | string | 标题栏槽位子控件 name（子控件建议 float="true"），折叠后仍可点击 |
| arrow_expanded_normal_image | | string | 展开态（▼）箭头普通图 |
| arrow_expanded_hovered_image | | string | 展开态箭头悬停图（别名 arrow_expanded_hot_image） |
| arrow_expanded_pushed_image | | string | 展开态箭头按下图（别名 arrow_expanded_pressed_image） |
| arrow_expanded_disabled_image | | string | 展开态箭头禁用图 |
| arrow_collapsed_normal_image | | string | 折叠态（▶）箭头普通图 |
| arrow_collapsed_hovered_image | | string | 折叠态箭头悬停图（别名 arrow_collapsed_hot_image） |
| arrow_collapsed_pushed_image | | string | 折叠态箭头按下图（别名 arrow_collapsed_pressed_image） |
| arrow_collapsed_disabled_image | | string | 折叠态箭头禁用图 |

要点：

- `padding` 仍是内容区内边距，标题栏空间由控件在顶部自动额外预留。
- 未配箭头图时用矢量三角（折叠▶/展开▼），悬停标题栏时箭头变 `color_accent`；某状态缺图回退普通图。
- 折叠只屏蔽内容区的测量/绘制/命中测试，不改子控件 `visible`，fixed/auto/stretch 高度均可折叠。
- 多语言：`title_id` 标题在切换语言时自动刷新（C++ 接口 `SetTitleId()`/`GetTitleId()`）；
  若用 `SetTitle()` 设置了带参数的动态文案，需自行在窗口 `OnLanguageChanged()` 中重设。
- C++：`SetTitle()`/`GetTitle()`、`SetTitleId()`/`GetTitleId()`、
  `SetCollapsed(bool bCollapsed, bool bFireEvent=true, bool bPlayAnim=true)`、`IsCollapsed()`、
  `SetCollapsible()`、`SetCollapseAnimMillSeconds()`、`SetGroup()`/`GetGroup()`、
  `SetArrowAlign()`/`GetArrowAlign()`、`SetTitleTextHAlign()`、`SetArrowStateImage()`、`SetTitleSlotName()`。
- 事件：完成后触发 `kEventCollapse` / `kEventExpand`；动作前触发
  `kEventPanelCollapsing` / `kEventPanelExpanding`，回调返回 false 可取消
  （XML 初始 `collapsed` 与手风琴内部联动不触发取消事件）。

## 三、控件类型速查

| XML节点 | 基类 | 说明 |
|---------|------|------|
| Control | - | 基础控件/占位符 |
| Label | Control | 文本标签 |
| Button | Label | 按钮 |
| CheckBox | Button | 复选框 |
| Option | CheckBox | 单选按钮(group属性分组) |
| RadioButton | Option | 单选按钮，与 Option 同一实现（`duilib/Control/RadioButton.h`，新代码推荐）；容器形态 `RadioButtonBox`/`RadioButtonHBox`/`RadioButtonVBox` 与 `OptionBox`/`OptionHBox`/`OptionVBox` 一一对应 |
| Combo | Box | 下拉组合框 |
| FilterCombo | Combo | 可过滤的下拉框 |
| CheckCombo | Box | 多选下拉框 |
| ComboButton | Box | 带下拉的按钮 |
| RichEdit | ScrollBox | 文本编辑框(单行/多行/密码) |
| RichText | Control | 富文本显示(HTML子集) |
| Progress | Label | 进度条 |
| Slider | Progress | 滑块 |
| RangeSlider | Progress | 双滑块范围选择（low_value/value、min_range、刻度、值气泡） |
| CircleProgress | Progress | 圆形进度条 |
| Popover | Label | 气泡卡片（控件自身即锚点）：trigger=click/hover/focus/manual；placement 12 方位（越界自动翻转）；title(_id) + content(_id) 或 content_xml 富内容；gap/card_width(≥120)/arrow(默认 true)/hover_delay/close_delay/auto_dismiss（manual 时"点击外部关闭"默认不生效，Esc 仍受控）；Show/Hide/Toggle/IsOpen；GetCardWindow/FindCardControl（卡片内按钮需在 AttachOpenChanged 打开回调里绑定）；事件 AttachOpenChanged（kEventPopoverOpenChanged：wParam=1/0、lParam=关闭原因）；锚点皮肤 popover_trigger(链接)/popover_anchor(按钮)/popover_anchor_primary(主色按钮)；尖角箭头 popover_arrow_up/down/left/right（public/popover/*.svg，16×9 / 9×16（含 1 像素压入卡片的重叠区以覆盖该处边线），svg_replace_colors 映射填充 bg_window_card + 描边 border_window），显示箭头时 gap 指"尖角尖端到锚点"的距离，卡片翻转时按 GetActualPlacement 重建使箭头始终指向锚点，箭头在首帧布局完成后（Flyout::AttachLayouted）按卡片实际矩形定位到锚点中心（过窄时夹持、避开圆角）；卡片窗口 shadow_type="custom"，按箭头方位用 public/shadow/shadow_popover_arrow_{up,down,left,right}.svg（无箭头用 shadow_popover.svg；模糊 4/偏移 2/边距 12、14，阴影主体在箭头一侧内缩 8 以与卡片边缘对齐，箭头带内无白带），阴影不拦截鼠标（Flyout 用 WM_NCHITTEST→HTTRANSPARENT 穿透，"浮层内/外"按 GetVisualRect 去阴影判定）；滚动跟随：卡片打开时自动 SetFollowAnchor(true)，锚点滚动/布局位移时约 50ms 内重定位、尖角继续指向锚点中心（方位不翻转、空间不足夹持工作区），锚点被滚出滚动区域（客户区或 ScrollBox 可视区域）时按 kAnchorLost 关闭 |
| Popconfirm | Popover | 确认气泡卡片（继承 Popover）：卡片内容由控件生成"图标 + 标题 + 描述 + 取消/确定"按钮行；description(_id)（content(_id) 为兼容别名）/icon(warning|info|success|error|none)/ok_text(_id)/cancel_text(_id)/show_cancel/ok_type(primary|default|danger)/close_on_ok；Confirm()/Cancel()、AttachConfirm/AttachCancel（kEventPopconfirmConfirm/kEventPopconfirmCancel），先按钮事件再 kEventPopoverOpenChanged(wParam=0, lParam=kConfirm(4)/kCancel(5))，按钮回调里 IsOpen() 仍为 true；皮肤 popconfirm_icon_warning/info/success/error（public/popconfirm/*.svg，16×16，svg_replace_colors 圆形→语义色、字形→color_white）、popconfirm_title/popconfirm_description/popconfirm_btn/popconfirm_btn_cancel/popconfirm_btn_ok_default/popconfirm_btn_ok_primary/popconfirm_btn_ok_danger；不使用 content_xml（富内容可派生重写 BuildCardBodyXml()）；按钮文案默认取 STRID_PUBLIC_STRING_OK/STRID_PUBLIC_STRING_CANCEL |
| Avatar | Control | 头像（圆形/圆角方形，对齐 Ant Design Avatar）：size=small(24)/default|medium(32)/large(40)/数值像素（自动设置正方形固定宽高并随 DPI 缩放）、shape=circle|square、corner、image（等比 cover 填充并按形状裁剪）、icon（等比 contain 居中）+icon_scale、text/text_id、font、text_color、text_scale、color（显式底色）、palette；内容优先级 image>icon>text/text_id>空，底色优先级 color>bkcolor>自动调色板(bg_avatar_1..6 按文本哈希)>bg_avatar；文字字号按短边 text_scale 换算（不受主题 22px 上限），超宽先缩小（下限初始 30%）再省略；GetEstimateImage/ClearImageCache 重写，text_id 随语言切换刷新；皮肤 avatar/avatar_small/avatar_large/avatar_xlarge/avatar_square/avatar_large_square/avatar_user(_large)/avatar_photo/avatar_text（用户图标与示例图片在 public/avatar/），语义色 bg_avatar/bg_avatar_1..6/text_avatar（color_light 与 color_dark）；不要设 width/height=stretch、主题 Class 不要加 bkcolor，不支持 Avatar.Group/srcSet/远程 URL/fallback |
| Stepper | Control | 向导步骤条（水平/垂直、节点序号/对勾、4态派生、连接线着色、Next/Back/GoTo与点击跳转、节点 hover/按下态图标） |
| Rating | Control | 星级评分（value/max/allow_half/read_only/star_size/star_gap；星形内容图：实心/半星/空心 SVG 图片驱动、svg_replace_colors 主题色自适应；悬停/按下态图标叠加；悬停预览 + 点击/拖拽打分） |
| Carousel | Control | 图片轮播（item_image 幻灯片列表、左右导航按钮 + 底部页码指示点，SVG 图片驱动、svg_replace_colors 主题色自适应；loop 无限循环 / auto_play + hover_pause / transition_ms 滑动动画 / 鼠标拖拽翻页） |
| Pagination | HBox | 分页器（page_count/current_page 或 total_count+page_size；动态创建页码按钮、超出 max_visible_count 以 … 收纳保留首尾、当前页选中高亮；可选每页条数选择器 show_page_size 默认关闭、page_size_options 配置候选值；button_class 皮肤类走语义色） |
| Breadcrumb | Control | 面包屑导航（item_text/item_text_id 以 \| 分隔条目、current 缺省跟随末项、点击祖先项切换当前项、disabled_items、separator 默认 ›/spacing/item_padding/item_round/click_to_jump；祖先项链接蓝 + 悬停/按下胶囊背景、当前项加粗 current_font；事件 AttachCurrentChanged 的 pEventData 携带 currentIndex/oldIndex，wParam=3） |
| CascadingSelect | Control | 级联选择器（内嵌多列 / 下拉列表框两种形态；父项变更自动过滤子列并重置深层旧选择；items/items_id 路径数据、path_separator 分层级、相同前缀合并、任意层级、disabled_paths 禁用子树、column_width/row_height/text_padding、列内滚轮滚动 + 比例滚动条；下拉形态额外支持 dropdown/placeholder(_id)/allow_clear/expand_on_hover/popup_width/popup_max_rows/popup_class 与自定义显示 AttachDisplayText；事件 AttachSelectionChanged 的 pEventData 携带 indexes/text/path，wParam=4） |
| TreeGrid | VBox | 树表格（同一控件内"可展开/收起层级行 + 多列表格"；表头固定不滚动、列表体自带纵向滚动条、表头与行复用同一列宽天然对齐；column_title/column_width/column_align/tree_column/indent；multi_select 多选、check_mode+check_cascade 行首复选框父子三态级联；事件 kEventTreeGridCheckChanged） |
| DateTime | HBox | 日期时间选择器（`LabelTemplate<HBox>`） |
| TreeView | ListBox | 树形控件 |
| TreeNode | ListBoxItem | 树节点 |
| ListCtrl | VBox | 列表控件(Report/List/Icon视图) |
| ChatMessageList | ScrollBox | 聊天消息列表（气泡左右分栏、文本选择复制、发送状态、图片/引用/撤回） |
| PropertyGrid | VBox | 属性网格 |
| HyperLink | Label | 超级链接 |
| Line | Control | 画线控件 |
| Split / SplitBox | Control/Box | 分隔条（`SplitTemplate<Control>` / `SplitTemplate<Box>`） |
| ScrollBar | Control | 滚动条 |
| TabCtrl | ListBox | 标签页控件 |
| IPAddress | HBox | IP地址输入 |
| HotKey | HBox | 热键输入 |
| GroupBox/GroupVBox/GroupHBox | Box | 分组容器 |
| Chart | Control | 轻量图表（折线/柱状/饼图，纯自绘） |
| Timeline | Control | 垂直时间轴（节点状态连线、正序/倒序、滚动） |
| AddressBar | HBox | 地址栏（路径分段按钮 + 编辑框、历史记录、拖放导航） |
| ColorControl/ColorPicker* | - | 颜色选择器组件 |
| DirectoryTree | TreeView | 目录树 |

### Control 通用属性(所有控件继承)
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| name | | string | 控件名称(窗口内建议唯一) |
| class | | string | 引用global.xml中的通用样式 |
| width | stretch | int/string | 宽度: 数值/stretch/auto/"50%" |
| height | stretch | int/string | 高度: 数值/stretch/auto/"50%" |
| min_width / min_height | -1 | int | 最小宽度/高度 |
| max_width / max_height | MAX | int/string | 最大宽度/高度 |
| margin | 0,0,0,0 | rect | 外边距 "L,T,R,B" |
| padding | 0,0,0,0 | rect | 内边距 "L,T,R,B" |
| halign | left | string | 水平对齐: left/center/right |
| valign | top | string | 垂直对齐: top/center/bottom |
| visible | true | bool | 是否可见 |
| enabled | true | bool | 是否可用 |
| float | false | bool | 是否绝对定位 |
| bkcolor | | string | 背景色(颜色名/ARGB) |
| bkimage | | string | 背景图片 |
| normal_image / hot_image / pushed_image / disabled_image | | string | 各状态图片 |
| wndinactive_* | | string | 窗口非激活时的替代属性（`wndinactive_bkcolor`、`wndinactive_normal_image`、`wndinactive_*_text_color` 等）；回退：非激活当前状态 → 非激活 normal → 激活态；建议配置在 Class 中 |
| normal_color / hot_color / pushed_color / disabled_color | | string | 各状态颜色 |
| border_size | 0 | int/rect | 边框大小 |
| border_color | | string | 边框颜色 |
| border_round | 0,0 | size | 边框圆角 |
| tooltip_text | | string | 鼠标悬浮提示 |
| alpha | 255 | int | 透明度 0-255 |
| cursor_type | arrow | string | 光标: arrow/hand/ibeam/wait/cross/size_we/size_ns 等 |
| no_focus | false | bool | 是否不可获取焦点 |
| tab_stop | true | bool | 是否允许TAB切换 |
| show_focused_rect | false | bool | 键盘TAB聚焦时是否绘制焦点虚线框（别名 show_focus_rect）；C++ 接口 SetShowFocusedRect()/IsShowFocusedRect()，需要"初始不显示、TAB后才显示"时在 OnKeyDownMsg 中按需开启 |
| fade_visible | true | bool | 可见性变化时是否有动画 |
| box_shadow | | string | 阴影 "color='red' offset='0,0' blurradius='8' spreadradius='8'" |

### Label 属性(继承 Control)
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| text | | string | 显示文本 |
| text_id | | string | 多语言ID |
| text_align | "left,top" | string | 对齐: left/hcenter/right/hjustify + top/vcenter/bottom |
| text_padding | 0,0,0,0 | rect | 文字内边距 |
| font | | string | 字体ID(定义在global.xml) |
| normal_text_color | | string | 普通文字颜色 |
| hot_text_color | | string | 悬浮文字颜色 |
| single_line | true | bool | 单行显示 |
| multi_line | false | bool | 多行显示 |
| end_ellipsis | false | bool | 省略号截断 |
| rich_text | false | bool | 支持HTML子集富文本 |

### CheckBox 额外属性(继承 Button)
| 属性 | 类型 | 说明 |
|------|------|------|
| selected | bool | 是否选中 |
| selected_normal_image / selected_hot_image / ... | string | 选中状态各状态图片 |

### Option 额外属性(继承 CheckBox)
| 属性 | 类型 | 说明 |
|------|------|------|
| group | string | 分组名称，同组内互斥 |

### RadioButton 额外属性(继承 Option)
与 Option 完全相同（`RadioButtonBox`/`RadioButtonHBox`/`RadioButtonVBox` 分别与 `OptionBox`/`OptionHBox`/`OptionVBox` 相同），属性见上节。二者共用同一张组表：同名 group 下 `<RadioButton>` 与 `<Option>` 互相排斥；不要给其中一个单独加特性。

### RichEdit 属性(继承 ScrollBox)
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| text | | string | 文本内容 |
| font | | string | 字体ID |
| text_align | "left,top" | string | 对齐方式 |
| text_padding | | rect | 文字内边距 |
| single_line | true | bool | 单行模式 |
| multi_line | false | bool | 多行模式 |
| password | false | bool | 密码模式 |
| readonly | false | bool | 只读 |
| number_only | false | bool | 仅数字 |
| max_number / min_number | | int | 数字范围 |
| limit_text | | int | 最大字符数 |
| limit_chars | | string | 允许输入的字符集合（如 "abc"），按 UTF-16 码元匹配 |
| prompt_mode | false | bool | 是否显示占位提示文字 |
| prompt_text | | string | 占位提示文字（text 为空时显示） |
| prompt_text_id | | string | 占位提示文字的多语言 ID |
| prompt_color | | string | 提示文字颜色 |
| word_wrap | false | bool | 自动换行 |
| vscrollbar / hscrollbar | false | bool | 滚动条 |
| want_return | false | bool | 接受回车 |
| want_tab | false | bool | 接受Tab |
| caret_color | | string | 光标颜色 |
| normal_text_color | | string | 文字颜色 |

### SpinBox 属性(继承 RichEdit，数字输入框)
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| decimals | 0 | int(0~10) | 小数位数；0 为普通整数模式 |
| step | 1 | double | 步长（必须 > 0，支持小数） |
| value | 0 | double | 初始值（超范围时钳位，并按 decimals 四舍五入） |
| min_number / max_number | 无限制 | double | 数值范围（别名 `min_value` / `max_value`） |
| prefix / suffix | "" | string | 显示前缀 / 后缀（如 `"$ "`、`" kg"`） |
| group_separator | "" | string | 千分位分隔符（别名 `thousand_separator`） |
| spin_class | | string | 步进按钮样式（同 RichEdit） |

C++ 接口：`SetStep/GetStep/GetStepDouble`、`SetValue/GetValue/GetValueDouble`、`SetRange`、`SetMinValue/SetMaxValue`、`SetDecimals`、`SetPrefix/SetSuffix`、`SetGroupSeparator`。数值变化触发 `kEventTextChanged`；失焦格式化，非法输入回退最近有效值。

### SearchBox 属性(继承 HBox，搜索框组合控件)
左图标 + 内部 RichEdit + 清除按钮（`duilib/Control/SearchBox.h`），XML 节点名 `SearchBox`。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| text | | string | 初始文本 |
| prompt_text | | string | 空内容时的占位提示文本 |
| prompt_text_id | | string | 占位提示文本的多语言字符串 ID |
| prompt_color | | string | 占位提示文本颜色（语义色名） |

C++ 接口：`SetSearchText/GetSearchText`、`GetEditControl()`。事件：`kEventTextChanged`、`kEventReturn`（回车搜索）。
清除按钮复用 RichEdit `clear_btn_class` 机制（聚焦有文本时显示，点击清空，失焦隐藏）。
皮肤类：`search_box` / `search_box_icon` / `search_box_edit` / `search_box_clear_btn`。

### TagInput 属性(继承 Box，标签输入框组合控件)
流式标签 + 内部 RichEdit（`duilib/Control/TagInput.h`），XML 节点名 `TagInput`。回车/分隔符成标签、X 按钮或空框 Backspace 删除、自动换行增高。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| prompt_text / prompt_text_id / prompt_color | | string | 空内容占位提示文本 / 多语言 ID / 颜色（语义色名） |
| allow_duplicate | false | bool | 是否允许重复标签 |
| max_count | 0 | int | 最多标签数，0 不限 |
| delimiter | | string | 输入时成标签的分隔符（如 `,`），空表示仅回车 |
| tags | | string | 初始标签，分号 `;` 分隔 |

C++ 接口：`AddTag`（空/重复/超限返回 false）、`RemoveTagAt`、`RemoveAllTags`、`GetTagCount`、`GetTagText`、`SetAllowDuplicate/IsAllowDuplicate`、`SetMaxCount/GetMaxCount`、`GetEditControl()`、`SetFocus`。事件：`kEventTagAdded`、`kEventTagRemoved`（回调中仍可取文本）、`kEventTagClick`（WPARAM 均为标签序号，点关闭按钮不触发 click）、转发 `kEventTextChanged`。
皮肤类：`tag_input` / `tag_input_tag` / `tag_input_tag_text` / `tag_input_tag_close` / `tag_input_edit`，语义色 `bg_tag` / `bg_tag_hover` / `bg_tag_close_hover` / `bg_tag_close_pressed`（关闭按钮悬浮/按下灰圆底，叉变白）。

### AutoComplete 属性(继承 Box，自动完成输入框组合控件)
内部单行 RichEdit + 下方候选浮层（`AutoCompleteFlyout` 复用 Flyout：不抢焦点、宽度跟随编辑框、高度随候选项自适应、超出滚动）（`duilib/Control/AutoComplete.h`），XML 节点名 `AutoComplete`。输入达 min_chars 后实时过滤弹层；上下键/回车/Esc + 鼠标悬停点击；回填不重弹。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| items | | string | 初始候选数据源，分号 `;` 分隔（也可 `SetCandidates`） |
| prompt_text / prompt_text_id / prompt_color | | string | 占位提示文本 / 多语言 ID / 颜色（语义色名） |
| min_chars | 1 | int | 输入多少字符后开始联想 |
| max_visible | 8 | int | 浮层最多可见行数，超出滚动 |
| match_mode | prefix | string | `prefix` 前缀 / `contains` 包含 |
| ignore_case | true | bool | 是否忽略大小写 |

C++ 接口：`SetCandidates/GetCandidates`、`AddCandidate`（去重）、`ClearCandidates`、`SetText/GetText`（程序化 SetText 不弹浮层）、`SetMinChars/GetMinChars`、`SetMaxVisible/GetMaxVisible`、`SetMatchMode/GetMatchMode`（`AutoCompleteMatchMode::kPrefix/kContains`）、`SetIgnoreCase/IsIgnoreCase`、`GetEditControl()`、`SetFocus`。事件：`kEventAutoCompleteSelect`（WPARAM=当前候选列表中的序号，XML 内联事件名 `auto_complete_select`）、转发 `kEventTextChanged`（回填不触发）。
皮肤类：控件 `auto_complete` / `auto_complete_edit`；浮层 `auto_complete_flyout` / `auto_complete_list` / `auto_complete_item`，候选项复用 `bg_list_item_hovered` / `bg_list_item_selected`，卡片 `bg_window_card` / `border_window`。

### Switch 属性(继承 CheckBox，滑块开关)
轨道 + 圆形滑块 + 滑动/淡入淡出动画的开关控件（`duilib/Control/Switch.h`），XML 节点名 `Switch`。轨道与滑块均支持 SVG 图片皮肤（off/on 成对，按进度交叉淡入、滑块平移）；无图时用语义色自绘。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| switch_animation_ms / animation_ms | 160 | int | 动画时长（毫秒），0 表示无动画 |
| track_off_color / trackoncolor | `bg_switch_track_off` | string | 轨道未选中颜色（无轨道图时生效） |
| track_on_color / trackoncolor | `bg_switch_track_on` | string | 轨道选中颜色 |
| thumb_off_color / thumboffcolor | `bg_switch_thumb_off` | string | 滑块未选中颜色（无滑块图时生效） |
| thumb_on_color / thumboncolor | `bg_switch_thumb_on` | string | 滑块选中颜色 |
| track_off_image / trackoffimage | | string | 轨道未选中图片（与 track_on_image 成对） |
| track_on_image / trackonimage | | string | 轨道选中图片（拉伸铺满轨道矩形） |
| thumb_off_image / thumboffimage | | string | 滑块未选中图片（方形，与 thumb_on_image 成对） |
| thumb_on_image / thumbonimage | | string | 滑块选中图片（方形框边长=轨道高，阴影留白画在图内） |
| thumb_padding | 0 | int | 滑块方形框距轨道边缘距离（自动 DPI 缩放） |
| switch_text_on / switchtexton | | string | 轨道内文字（选中态，Ant 的 checkedChildren） |
| switch_text_off / switchtextoff | | string | 轨道内文字（未选中态，Ant 的 unCheckedChildren） |
| switch_text_on_color / switchtextoncolor | `bg_switch_thumb_on` | string | 轨道内文字颜色（选中态） |
| switch_text_off_color / switchtextoffcolor | `text_default` | string | 轨道内文字颜色（未选中态） |
| switch_image_on / switchimageon | | string | 轨道内图标（选中态，图片属性串，可与文字组合） |
| switch_image_off / switchimageoff | | string | 轨道内图标（未选中态，图片属性串，可与文字组合） |
| switch_loading / switchloading | false | bool | 加载中：滑块内 8 点旋转指示器，屏蔽用户点击切换 |
| switch_loading_color / switchloadingcolor | `color_accent` | string | 加载指示器颜色 |
| track_disabled_color / trackdisabledcolor | `bg_switch_track_off` | string | 禁用态轨道颜色（无轨道图时生效） |
| thumb_disabled_color / thumbdisabledcolor | `bg_switch_thumb_on` | string | 禁用态滑块颜色（无滑块图时生效） |

图片属性串不要带 width/height/valign/halign（否则不平移）；颜色用 `svg_replace_colors` 替换适配深浅色。
轨道内文字/图标按动画进度交叉淡入淡出，同时配置时「图标 + 文字」水平居中；禁用时文字用 `text_disabled`。
C++ 接口：`SetAnimationDuration`、`SetTrackOffColor/OnColor/OffImage/OnImage`、`SetThumbOffColor/OnColor/OffImage/OnImage`、`SetThumbPadding`、`SetTextOn/GetTextOn`、`SetTextOff/GetTextOff`、`SetTextOnColor/GetTextOnColor`、`SetTextOffColor/GetTextOffColor`、`SetImageOn/GetImageOn`、`SetImageOff/GetImageOff`、`SetLoading/IsLoading`、`SetLoadingColor/GetLoadingColor`、`SetTrackDisabledColor/GetTrackDisabledColor`、`SetThumbDisabledColor/GetThumbDisabledColor`。事件：`kEventSelect` / `kEventUnSelect`。
四套皮肤类（SVG 在 `public/switch/`）：`switch`（别名 `switch_ios`，iOS 风 51x31 白滑块带投影）、`switch_fluent`（Win11 风 48x24 描边小轨道+14px 滑块）、`switch_material`（Material3 风 52x32，选中带对勾大滑块）、`switch_small`（小号 40x20，字体 `system_regular_12`）。

### Badge 属性(继承 Label，角标)
TabCtrl 标签、按钮上的未读数/小红点控件（`duilib/Control/Badge.h`），XML 节点名 `Badge`。数字角标=圆角胶囊+数字（超上限显示"99+"）；红点角标（dot 模式）=纯小圆点。继承 Label 文本属性。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| count / badge_count | 0 | int64 | 角标数量：>0 显示，<=0 自动隐藏 |
| max_count / maxcount | 99 | int64 | 数量上限，超过显示"上限+"（如"99+"） |
| dot | false | bool | 红点模式：true 为纯小圆点（显隐由 visible 控制） |
| badge_color / badgecolor | `bg_badge` | string | 角标背景颜色（语义色名或颜色值） |

悬浮宿主控件角上用 `float="true"`+`margin` 定位；子控件超出父容器会被裁剪，父容器需留出角标外露宽度。Badge `mouse_enabled="false"` 不挡宿主点击。
皮肤类：`badge`（高 18 白字红底宽自适应）/ `badge_dot`（8x8 红点）。语义色：`bg_badge`（派生自 `color_error`）、`text_badge`（白）。
C++ 接口：`SetCount/GetCount`、`SetMaxCount/GetMaxCount`、`SetDotMode/IsDotMode`、`SetBadgeColor/GetBadgeColor`。
示例：`<Badge class="badge" count="5"/>`、`<Badge class="badge_dot"/>`；按钮角标 `<Box width="66" height="30"><Button .../><Badge class="badge" count="6" float="true" margin="42,0,0,0"/></Box>`。

TabCtrlItem 内置角标（`duilib/Control/TabCtrl.h`，懒创建 Badge 子控件，排在标题后）：属性 `badge_count`（0，>0 显示 <=0 隐藏）、`badge_max_count`（99）、`badge_dot`（false）、`badge_class`（空则不创建）。皮肤类 `tab_ctrl_item_badge`（数字，已挂在 `tab_ctrl_item`）/ `tab_ctrl_item_badge_dot`（8x8 红点，dot 模式须用此类）。C++：`SetBadgeCount/GetBadgeCount`、`SetBadgeMaxCount/GetBadgeMaxCount`、`SetBadgeDot/IsBadgeDot`、`SetBadgeClass/GetBadgeClass`、`GetBadgeControl`。示例：`<TabCtrlItem class="tab_ctrl_item" title="消息" badge_count="5"/>`。

### Flyout 浮层窗口(继承 WindowImplBase)
`duilib/Control/Flyout.h`（duilib.h 已 include）。锚点周围浮出任意 Box 内容；非模态、关闭后框架自动 delete；默认不抢焦点（WS_EX_NOACTIVATE）、点击外部/Esc 自动关闭、12 方位（8 个边角 + BottomCenter/TopCenter/RightCenter/LeftCenter 居中）空间不足自动翻转+工作区夹持、全局单活。
C++：`Flyout(Window*)` → `SetSkinFolder(path)`（默认父窗口 GetResourcePath）→ `bool ShowAt(Control* anchor, xmlFile, Placement=Bottom)`（**xmlFile 只传文件名**；失败内部已 delete this 返回 false）；`Dismiss()`、`SetAutoDismiss`(true)、`SetClickOutsideDismiss`(true，仅控制"点击外部"关闭，Esc 仍由 SetAutoDismiss 控制)、`SetShadowClickThrough`(true，阴影上的鼠标穿透给下层窗口，仅 Windows)、`GetVisualRect/IsPointInVisualArea`（可视区域：屏幕物理像素、已去阴影）、`SetNoFocus`(true)、`SetGap`(6 DIP)、`SetAllowFlip`(true)、`GetAnchor/GetPlacement/IsOpen`、`AttachOpened/AttachClosed`（`std::function<void(CloseReason)>`）、`AttachLayouted(cb)`（布局完成回调：首帧绘制前一次，跟随锚点重新定位后也会触发）、`SetFollowAnchor/IsFollowAnchor`（默认 false；开启后约 50ms 轮询锚点位置，锚点位移时重新定位——保持打开时方位不翻转、空间不足夹持工作区；锚点被滚出客户区或 `ScrollBox` 可视区域时浮层窗口暂时隐藏、打开状态保留，锚点重新可见后按新位置恢复显示；按下锚点所在滚动容器的滚动条视为滚动操作、不按点击外部关闭）、`IsAnchorVisible()`、`UpdateAnchorPosition()`（重新定位并触发 AttachLayouted，返回实际方位是否变化）、静态 `GetActiveFlyout/DismissActive`。
`Placement{Bottom,BottomEnd,Top,TopEnd,Right,RightEnd,Left,LeftEnd,BottomCenter,TopCenter,RightCenter,LeftCenter}`（前 8 个为旧值不变）；`CloseReason{kManual,kClickOutside,kEscape,kAnchorLost}`（父窗口销毁/隐藏/最小化、锚点失效、DPI 变化）。
内容 XML：`<Window size="240,210" caption="0,0,0,0" use_system_caption="false" shadow_type="default" size_box="0,0,0,0">`，固定 DIP 尺寸（内容超出会画进阴影区）。皮肤类 `flyout`（240 宽 bg_window_card/border_window/圆角8/padding12）、`flyout_title`（bold14）、`flyout_description`（regular12 text_muted 多行）。
ShowAt 成功后再 `FindControl` 绑事件；同锚点切换关闭由调用方比较 `GetActiveFlyout()->GetAnchor()`；外部点击检测仅 Windows（50ms 轮询），非 Win 平台 SetNoFocus(false)；锚点在滚动容器内自动扣除累计滚动偏移，开启跟随（`SetFollowAnchor(true)`，Popover 默认开启）后滚动/布局位移时约 50ms 内重新定位、锚点滚出滚动区域时卡片窗口暂时隐藏（`IsOpen()` 仍为 true），锚点重新可见后恢复显示（`trigger="focus"` 的锚点在已持有焦点时再次点击可重新打开已关闭的卡片）；父窗口 OpenColorTheme 私有颜色主题自动继承（Window::GetColorThemeXmlData）；窗口阴影不拦截鼠标（OnInitWindow 装 IUIMessageFilter，WM_NCHITTEST 落在 GetVisualRect 之外返回 HTTRANSPARENT），"浮层内/外"判定一律用 GetVisualRect 而非 GetWindowRect（后者含阴影）。

### Mask 属性(继承 Box，遮罩/蒙版层)
`duilib/Control/Mask.h`，XML 节点 `Mask`。模态遮罩/新手引导蒙层/加载遮罩；半透明蒙层 + 可镂空高亮指定控件 + 镂空区域内点击穿透。跨平台通用。
属性：`mask_color`（`bg_overlay`）、`highlight_control`（空，在整个窗口内按名称查找目标控件）、`highlight_padding`（4，DPI 自适应）、`highlight_corner`（0）、`click_through`（false）。`mouse_enabled` 默认 true 拦截鼠标（模态），false 为仅视觉遮挡。
皮肤类 `mask`（`float="true" width="stretch" height="stretch" mask_color="bg_overlay"`）；作为覆盖层时置于父容器最后一个子节点（或配 `paint_order`）。蒙层内可放任意子控件（模态卡片用 `float="true" halign="center" valign="center"` 居中；加载遮罩放 marquee `Progress`）。
C++：`SetMaskColor/GetMaskColor`、`SetHighlightControl/GetHighlightControl`、`SetHighlightPadding/GetHighlightPadding`、`SetHighlightCorner/GetHighlightCorner`、`SetClickThrough/IsClickThrough`；静态 `Mask::ShowOverWindow(Window*)`、`Remove()`。示例：`<Mask class="mask" highlight_control="btn_guide" highlight_padding="6" highlight_corner="6" click_through="true"/>`。

### ListCtrl 表格增强(继承 VBox，Report 视图)
面向报表场景（对标 Qt QTableView / WPF DataGrid）。列宽拖拽调整、列头拖拽换序（`enable_header_drag_order`）、单元格图标（`SetSubItemImageId`）为既有能力；新增：
属性：`frozen_column_count`（0）冻结列表左侧前 N 列，横向滚动固定不动（表头同步冻结）。
C++：`SetFrozenColumnCount/GetFrozenColumnCount`；`SetSubItemProgress(ById)/GetSubItemProgress(ById)`（进度值 `[0,100]`，`-1` 关闭，可叠加文本）；`SetSubItemRichText(ById)/IsSubItemRichText(ById)`（富文本渲染）；`RefreshSubItem/RefreshSubItemById`（单格刷新，仅 Report 视图）；`SetColumnVisible(ById)/IsColumnVisible(ById)`（列显隐）；`SetSubItemSingleLine(ById)/IsSubItemSingleLine(ById)`（Report 单元格单行/多行自动换行，多行时行高需配合 `SetDataItemHeight` 调够，否则超出被裁剪）。
列布局事件：`AttachColumnWidthChanged/AttachColumnOrderChanged/AttachColumnVisibleChanged/AttachColumnSorted`（对应 `kEventColumnWidthChanged/OrderChanged/VisibleChanged/Sorted`，wParam 为列ID，lParam 为新状态或关联列ID），用于应用持久化列布局。
列级比较模式：`SetColumnSortFlag(ById)/GetColumnSortFlag(ById)`（标志位 `ListCtrlSubItemSortFlag`，按列声明排序比较方式，点击该列表头自动采用；`kSortByProgress` 按进度值、`kSortByTextAsNumber` 文本按数值比较 `"10" > "9"`、`kSortByTextAsDate` 文本按日期时间先后比较 `"2024-3-7" < "2024-10-1"`），替代按单元格 `nProgress` 推断。
批量删除与存储压缩：`DeleteDataItems(const std::vector<size_t>&)`（一次删多行，索引可乱序、越界与重复项被忽略；内部按行身份去重 + 显示顺序表单趟压缩，避免逐行删除 O(K×N) 搬移，返回实际删除行数）；`CompactStorage()`（显式整表维护：行身份重编号 + 存储页全量压缩，回收多次增删遗留的墓碑槽位与空页内存；仅在无填充/绘制时调用，调用后内部已发出的单元格原始指针失效；单行/批量删除时整页全墓碑的存储页会自动回收）。
进度条样式：`ListCtrlSubItem` 的 `progress_color`(默认 `bg_progress`)/`progress_bkcolor`(默认 `bg_progress_track`)；也可用 `ui::ListCtrlSubItemData` 的 `nProgress`/`bRichText` 一次性设置。示例：`<ListCtrl class="list_ctrl" frozen_column_count="1"/>`。
单元格选择模式（C1 / C1b）：XML 属性 `selection_mode`(`row` 默认 / `cell`)；C++：`SetSelectionMode/GetSelectionMode`、`SetCurrentCell/GetCurrentCell`（当前格）、`SetCellSelection(anchorCell,focusCell,bAdditive)/SetSelectedCells(cellList,bClearOthers)/ClearCellSelection/GetCellSelection`（区域）、`GetSelectedCells(std::vector<ListCtrlCellId>&)`（展开为单元格列表）、`IsCellSelected/IsCellCurrent`（查询）。类型 `ui::ListCtrlSelectionMode`(`kRow`/`kCell`)、`ui::ListCtrlCellId`、`ui::ListCtrlCellRange`（定义在 `duilib/Control/ListCtrlDefs.h`）。**C1b 存储：选择状态按行身份（`RowId`）+ 列ID 的逐列位图保存（不放在 `ListCtrlSubItemData2` 内），排序后选中状态不漂移，支持不连续选择。** 默认 `kRow` 既有行选择行为不变，切 `kCell` 清空行选择、切回 `kRow` 清空单元格选择；`kCell` 下方向键/Home/End/PageUp/PageDown 移动当前格、Shift(+Ctrl)+方向键扩展矩形、Ctrl+方向键仅移动当前格、Ctrl+Space 切换当前格（仅多选）、Ctrl+A 全选（仅多选）、Ctrl+单击切换单元格、Shift+单击矩形扩展、按住左键或右键拖动：出现与行选择模式完全一致的浅蓝半透明矩形框选蒙层（复用 `ListBoxHelper`），松手后矩形内的单元格被选中（替换），Ctrl+拖动为追加（只增不减）、拖到视口边缘自动滚动、Home/End=当前行首/末列、Ctrl+Home/End=表格首/末格；鼠标拖动跨行跨列扩展矩形；选中区域半透明填充、当前格画焦点框。`SetSelectAll`/`SetSelectNone` 按模式分派（`row` 行 / `cell` 单元格）；行专用 API（`SetSelectedDataItems`/`GetSelectedDataItems` 等）**保留原有行为**（仍读写底层行选择状态），`SetSelectedCells` 作为单元格等价 API。`kCell` 模式下由**绘制层**屏蔽行选中视觉表现：`ListCtrlReportView::CanPaintSelectedColors` 返回 false，行选中背景不绘制；行 Hover/Pushed 也被拦截消费；行级框选在单元格模式下复用同一套 `ListBoxHelper`（沿用其既有守卫，框选矩形交给 `OnFrameSelection` 的 `kCell` 分支按矩形命中单元格），故无论行选择由哪个入口（含鼠标右键）改动，界面都看不出行被选中（单元格框选需 `multi_select == true`）。事件：`AttachCurrentCellChanged/AttachCellSelectionChanged`（`kEventCurrentCellChanged` wParam=行显示索引/lParam=列ID；`kEventCellSelectionChanged` wParam=选中区域个数、pEventData 指向选中区域列表 `std::vector<ui::ListCtrlCellRange>*`（可能多项），无有效选择时该指针为 nullptr）。

单元格编辑（C3）：列级声明编辑器类型 `ListCtrlEditorType`（`kEditText`=0 文本默认 / `kEditNumber`=1 十进制数值 / `kEditDate`=2 日期 `yyyy-mm-dd`、`yyyy/mm/dd` / `kEditCombo`=3 下拉候选，枚举补全为 `{ kEditText, kEditNumber, kEditDate, kEditCombo }`）。`kEditCombo` 候选取自按列候选列表：`SetColumnCandidates(columnIndex,candidates)` / `SetColumnCandidatesById(columnId,candidates)` / `GetColumnCandidates(columnIndex)` / `GetColumnCandidatesById(columnId)`（空列表清空候选；未配置候选的列不进入编辑）；候选浮层复用 `Flyout`+`VListBox`（主题类 `list_ctrl_combo_flyout`/`list_ctrl_combo_list`/`list_ctrl_combo_item`），鼠标点选或 `Enter` 提交、`↑`/`↓` 移动高亮、`Esc` 或点击外部取消不写回），`ListCtrlColumn::nEditorType`（默认 `kEditText`）保存于列（均定义于 `duilib/Control/ListCtrlDefs.h`）。C++：`SetColumnEditorType(columnIndex,editorType)`/`SetColumnEditorTypeById(columnId,editorType)`/`GetColumnEditorType(columnIndex)`/`GetColumnEditorTypeById(columnId)`（未设置返回 `kEditText`，类型按列ID保存、列序变化不受影响）；`EnterCellEdit(nRowIndex,nColumnId)`（进入指定单元格编辑，等同对当前格按 F2，行不可视时先滚动到可视区）；`EnterCurrentCellEdit()`（对当前格进入编辑，F2 实现入口）；`IsCellEditing()`；`GetEditingCell(ListCtrlCellId&)`（无编辑态返回无效值）。行为：Report 视图生效（`kEditCombo` 在 `kCell` 模式与行选择模式均支持，其余编辑器仅 `kCell` 模式）；触发进入编辑仅 `F2`（立即进入，不走单击链路的 600ms 定时器）与鼠标左键单击（沿用原有链路，未做双击/直接键入）；`Enter` 提交并当前格下移一行（仅 `kCell` 模式；`kRow` 行模式提交候选不移动选中行、不设置当前格、不滚动视图）、`Esc` 取消不写回、失焦提交不移动；提交按类型校验：空串合法（清空单元格）、`kEditNumber` 为十进制数值、`kEditDate` 为 `yyyy-mm-dd`/`yyyy/mm/dd`（复用 `Calendar::ParseDateString`），非法输入丢弃（不写回、不派发 `kEventLeaveEdit`）。`kEditNumber` 编辑期即限制输入字符（数字/正负号/小数点，RichEdit 字符白名单 `SetLimitChars`，键盘与粘贴均生效）；`kEditDate` 使用独立 `DateTime` 控件编辑（编辑格式 `date_calendar`、主题类 `list_ctrl_datetime`、ListCtrl 属性 `list_ctrl_datetime_class`；进入编辑自动弹出月日历，选中日期即提交，`Esc` 关闭日历不写回；复用该控件前需调用 `DateTime::ResetCalendarFlyoutState()` 清除日历浮层的"抑制重开"标志，退出编辑态前调用 `DateTime::CloseCalendarFlyout()` 关闭仍打开的浮层）。复用既有 `kEventEnterEdit`/`kEventLeaveEdit`，未新增事件（列由代码声明）。

### ChatMessageList 属性(继承 ScrollBox，聊天消息列表)
`duilib/Control/ChatMessageList.h`，XML 节点 `ChatMessageList`。消息气泡左右分栏、文本自适应换行、文字/图片头像、时间分隔条；支持文本拖选与复制、发送状态、图片/引用/撤回消息。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| avatar_size | 36 | int | 头像直径（DPI 缩放） |
| bubble_max_width | 480 | int | 气泡最大宽度，超出自动换行（DPI 缩放） |
| bubble_padding_h / bubble_padding_v | 12 / 8 | int | 气泡左右 / 上下内边距（DPI 缩放） |
| bubble_radius / bubble_spacing | 10 / 14 | int | 气泡圆角 / 相邻消息间距（DPI 缩放） |
| show_time / show_new_message_tip | true / true | bool | 时间分隔条 / 未在底部时的"N 条新消息"提示 |
| avatar_font / text_font / time_font | system_bold_14 / system_regular_14 / system_regular_12 | string | 头像 / 正文 / 时间字体 |
| bubble_color_self / bubble_color_other | color_accent / bg_window_card | string | 自己 / 对方气泡底色 |
| text_color_self / text_color_other | color_white / text_default | string | 自己 / 对方文字颜色 |
| avatar_text_color / system_text_color | color_white / text_muted | string | 头像文字 / 系统提示颜色 |
| auto_hide_scrollbar | true | bool | 仅鼠标悬停时显示滚动条 |
| scrollbar_track_color / scrollbar_thumb_color | bg_scrollbar_normal / bg_scrollbar_thumb_normal | string | 滚动条轨道 / 滑块颜色 |
| enable_selection | true | bool | 允许拖选文本（Ctrl+C 复制、Ctrl+A 全选、Esc 清除） |
| selection_bk_color / selection_text_color | bg_list_item_selected / text_selected | string | 选中区域背景 / 文字颜色 |
| show_status | true | bool | 是否显示发送状态（发送中/失败/已送达/已读） |
| status_font / status_text_color / status_failed_color | system_regular_12 / text_muted / color_error | string | 状态文字字体 / 颜色 / 失败颜色 |
| image_folder | 空 | string | 图片消息与图片头像的资源目录（为空时相对窗口 XML 目录） |
| image_max_width / image_max_height | 180 / 180 | int | 图片消息最大显示尺寸（DPI 缩放） |
| quote_text_color / quote_bk_color | text_muted / bg_window_main | string | 引用块文字 / 背景颜色 |
| recalled_text_color / highlight_color | text_muted / color_accent | string | 撤回提示文字 / 定位高亮描边颜色 |

C++：`AddMessage`（含 `ChatMessageSide::kOther/kSelf/kSystem`）、`InsertMessage/UpdateMessage/RemoveMessage/GetMessageById/ClearMessages/GetMessageCount`、`ScrollToBottom/ScrollToMessage/GetChatScrollPos/SetChatScrollPos`、`SetAutoScrollToBottom/IsNearBottom/GetUnreadBelowCount/ClearUnreadBelowCount`、`SetShowTime/SetShowStatus/SetMessageStatus`、`AttachMessageClick/AttachMessageDoubleClick/AttachMessageRightClick`、`HasSelection/GetSelectedText/ClearSelection/SelectAll/CopySelectedText/CopyAllText`、`RecallMessage/IsMessageRecalled`、`SetImageFolder/SetImageMaxSize`。

### StatusBar 属性(继承 HBox，状态栏)
`duilib/Control/StatusBar.h`，XML 节点 `StatusBar`。用于显示光标位置、字数、连接状态、后台进度等状态提示（编辑器/IDE/通信类软件常用）。继承 HBox：子控件即一个个"状态面板"（Label/IconControl/Progress 等），可设固定宽度或 `width="stretch"`；相邻面板之间自动绘制竖直分隔线，右下角可选绘制尺寸手柄。跨平台通用。
属性：`separator_width`（1，像素，0 表示不绘制分隔线）、`separator_color`（`border_window`）、`size_grip`（false，是否绘制右下角尺寸手柄）、`size_grip_resize`（true，手柄是否参与窗口拖拽缩放：true 时若状态栏停靠在窗口客户区右下角，会自动把窗口右下角可拉伸区域 size_box 的 right/bottom 扩大到覆盖手柄，从而能真正拖拽调整窗口大小；false 时仅视觉提示。注意该效果是窗口级的，扩大后窗口底边一带也成为可拉伸区域；且要求窗口本身可缩放——Windows 默认具备，SDL 等平台需在 XML 给 Window 声明非零 size_box）、`size_grip_color`（`border_window`）。
C++：`SetSeparatorWidth/GetSeparatorWidth`、`SetSeparatorColor/GetSeparatorColor`、`SetShowSizeGrip/IsShowSizeGrip`、`SetSizeGripResize/IsSizeGripResize`、`SetSizeGripColor/GetSizeGripColor`；分格索引接口 `GetPanelCount()`（可见面板数）/`GetPanel(index)`（越界返回 nullptr）/`GetPanelIndex(pPanel)`（非面板返回 -1）/`FindPanel(name)`/`SetPanelText(index,text)`（需 Label/RichEdit 类，否则 false）/`GetPanelText(index)`。面板索引从 0 起、按布局顺序、只统计可见面板，增删子控件或改可见性后会重新编号。示例：`<StatusBar width="stretch" height="30" border_size="0,1,0,0" bordercolor="border_window" size_grip="true"><Label text="就绪" width="110"/><Progress width="stretch" progress_color="bg_progress" bkcolor="bg_progress_track"/></StatusBar>`。

### ToolBar 属性(继承 HBox，工具条/工具栏)
`duilib/Control/ToolBar.h`，XML 节点 `ToolBar`。用于承载一排工具按钮与分隔线（编辑器/IDE/办公类软件常用壳层元素）。继承 HBox：子控件水平排列，分隔线直接用 `Line` 控件（`vertical="true"`）。除 XML 静态写法外，提供工具项管理 API：`AddToolButton/AddToolCheckBox/AddToolSeparator/AddTool/InsertTool` 创建，`RemoveTool/RemoveToolAt/RemoveAllTools` 删除（控件随之销毁），`FindTool/GetToolAt/GetToolCount/GetToolIndex/HasTool` 查询，`SetToolChecked/IsToolChecked`、`SetToolEnabled/IsToolEnabled`、`SetToolVisible/IsToolVisible` 控制状态；勾选类使用 CheckBox 的选中态（IsSelected/Selected），不是勾选图标模式。`name` 为空自动生成 `tool_1/tool_2…`，重名添加失败；索引接口不含内部"更多"按钮。XML 静态 `Button/CheckBox` 与 `AddTool*` 创建的工具项都会自动绑定 `AttachToolItemClick`（点击）与 `AttachToolItemCheckedChanged`（勾选变化）回调；溢出浮层激活时先切换勾选态，再走同一套回调，随后仍触发 `AttachOverflowItemActivated`。当可用宽度不足、尾部子控件放不下时，自动隐藏这些子控件，并在右端显示"更多"按钮（默认文本 `>>`）；窗口宽度变化时自动重新计算收纳，宽度足够时自动恢复。跨平台通用。
属性：`overflow`（true，是否启用溢出收纳）、`overflow_button_class`（"更多"按钮样式 Class，引用 global.xml 样式）、`overflow_button_width`（0，像素，0 表示按内容自适应）、`overflow_button_text`（`>>`）、`tool_class`（动态工具按钮默认样式 Class）、`tool_checkbox_class`（动态勾选项默认 Class，空则回退 tool_class）、`tool_separator_class`（动态分隔线默认 Class）。主题内置推荐样式：`toolbar_btn`（64×28 圆角）、`toolbar_checkbox`（选中态高亮）、`toolbar_separator`（9×18 竖线）。
C++：`AttachToolItemClick/ClearToolItemClick`（`std::function<void(const DString&)>`）、`AttachToolItemCheckedChanged/ClearToolItemCheckedChanged`（`std::function<void(const DString&, bool)>`）、`AddToolButton(name,text,class="",bTextId=false)`、`AddToolCheckBox(name,text,bChecked=false,class="",bTextId=false)`、`AddToolSeparator(name="",class="")`、`AddTool/InsertTool`、`RemoveTool/RemoveToolAt/RemoveAllTools`、`FindTool/GetToolAt/GetToolCount/GetToolIndex/HasTool`、`SetToolChecked(name,checked,trigger=false)/IsToolChecked`、`SetToolEnabled/IsToolEnabled`、`SetToolVisible/IsToolVisible`、`SetToolClass/SetToolCheckBoxClass/SetToolSeparatorClass`、`AttachOverflowItemActivated/ClearOverflowItemActivated`、`SetOverflowEnabled/IsOverflowEnabled`、`SetOverflowButtonClass/GetOverflowButtonClass`、`SetOverflowButtonWidth/GetOverflowButtonWidth`、`SetOverflowButtonText/GetOverflowButtonText`、`IsOverflowing`。示例：`<ToolBar name="dynamic_toolbar" tool_class="toolbar_btn" tool_checkbox_class="toolbar_checkbox" tool_separator_class="toolbar_separator" width="stretch" height="30"><Button name="tb_new" text="新建" width="64" height="28"/></ToolBar>`，随后 `pToolBar->AddToolCheckBox(_T("tb_italic"), _T("斜体"), false); pToolBar->SetToolChecked(_T("tb_italic"), true);`。

### Progress 属性(继承 Label)
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| min | 0 | int | 最小值 |
| max | 100 | int | 最大值 |
| value | 0 | int | 当前值 |
| horizontal | true | bool | 水平方向 |
| progress_color | | string | 进度条颜色 |
| progress_image | | string | 进度条图片 |

### RangeSlider 属性(继承 Progress，双滑块范围选择)
`duilib/Control/RangeSlider.h`，XML 节点 `RangeSlider`。一条轨道上放置下限、上限两个滑块，高亮选中区间；上限复用基类 `value`，下限由 `low_value` 维护。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| low_value | 0 | double | 下限值（支持浮点） |
| high_value | max | double | 上限值（与基类 `value` 等价） |
| min_range | 0 | double | 下限与上限之间的最小间距 |
| range_color / range_radius | / 0 | string / int | 高亮区间颜色 / 圆角（0 为直角，DPI 缩放） |
| click_to_jump | true | bool | 点击轨道是否按下即跳值；false 为松开才跳值 |
| thumb_size | 10,10 | size | 两个滑块的统一大小 |
| thumb_normal_image / thumb_hovered_image / thumb_pressed_image / thumb_disabled_image | | string | 下限滑块各状态图片 |
| high_thumb_normal_image / high_thumb_hovered_image / high_thumb_pressed_image / high_thumb_disabled_image | | string | 上限滑块各状态图片（为空时回退下限图片） |
| tooltip_open / tooltip_format / tooltip_format_id | false / / | bool / string | 值气泡常显 / 格式（如 `%.0f`）/ 多语言 ID |
| tooltip_bkcolor / tooltip_text_color | bg_tooltip / text_tooltip | string | 值气泡背景 / 文字颜色 |
| marks / mark_color / mark_label_color | / text_disabled / text_muted | string | 刻度（`值=标签@颜色\|值`）/ 刻度点颜色 / 标签颜色 |
| mark_dot_size / mark_label_gap | 6 / 6 | int | 刻度点直径 / 标签与轨道间距（DPI 缩放） |
| snap_to_marks / included | false / true | bool | 是否吸附刻度 / true 高亮两滑块之间、false 高亮外侧 |

C++：`GetLowValue/SetLowValue/SetLowValueNoEvent`、`GetHighValue/SetHighValue/SetHighValueNoEvent`、`SetRange/SetRangeNoEvent`（自动钳位并触发值变化事件）。值气泡与刻度可能绘制到控件外，控件及容器需 `clip="false"`。

### Combo 属性(继承 Box)
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| combo_type | "drop_down" | string | "drop_down"(可编辑) / "drop_list"(不可编辑) |
| dropbox_size | | string | 下拉列表尺寸 |
| popup_top | false | bool | 向上弹出 |

### DateTime 属性(继承 Label，日期时间选择器)

| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| format | | string | 日期格式，具体可参考 `DateTime.h` 中 `SetStringFormat` 的说明（基于 `std::put_time`） |
| edit_format | "date_calendar" | string | 编辑格式：`date_calendar` / `date_time_calendar` / `time_calendar` / `date_up_down` / `date_time_up_down` / `date_minute_up_down` / `time_up_down` / `minute_up_down` |
| spin_class | | string | Spin 控件的 Class 属性（容器,上按钮,下按钮），仅 `*_up_down` 编辑格式生效 |
| min_date / max_date | | string | 可选日期范围（yyyy-mm-dd，空=不限），仅日历类格式生效 |
| disabled_dates | | string | 业务禁用日期，`,`/`;` 分隔；单日或 `start~end`；键盘焦点会跳过禁用日 |
| first_day_of_week | "monday" | string | 每周第一天：`monday` / `sunday` / 0~6（0=周日） |
| show_seconds | "true" | bool | 时间弹层是否显示秒，仅 `date_time_calendar` / `time_calendar` 生效 |
| current_time | | bool | 初始化为当前本地时间（`"true"` 或 `"1"` 时生效），无需在代码中手动调用 `InitLocalTime()`；与 `text` 同时使用时 `current_time` 优先 |

C++ 接口：`InitLocalTime()`（设为当前时间）、`ClearTime()`、`SetDateTime/GetDateTime(tm)`、`SetDateTimeString/GetDateTimeString()`、`SetStringFormat/GetStringFormat()`、`SetEditFormat/GetEditFormat()`、`SetSpinClass/GetSpinClass()`、`SetDateLimit/GetMinDate/GetMaxDate()`、`SetDisabledDates/GetDisabledDates()`、`SetFirstDayOfWeek/GetFirstDayOfWeek()`、`SetShowSeconds/IsShowSeconds()`。值变化触发 `kEventValueChanged`。

### Chart 属性(继承 Control，轻量图表)
`duilib/Control/Chart.h`，XML 节点 `Chart`。纯自绘、不依赖第三方图表库，支持折线图（line）/柱状图（bar）/饼图（pie），三种形态共用同一份 `data`。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| chart_type | line | string | `line` 折线 / `bar` 柱状 / `pie` 饼图 |
| data | | string | 逗号分隔的数值序列，如 `"12,35,28,40"` |
| data_labels | | string | 类目标签（折线/柱状的 X 轴、饼图图例），逗号分隔 |
| title / x_axis_title / y_axis_title | | string | 图表标题 / X 轴标题 / Y 轴标题 |
| title_id / x_axis_title_id / y_axis_title_id / data_labels_id | | string | 对应多语言 ID（优先于文本属性） |
| series_color | color_accent | string | 系列主色；饼图各扇区按索引生成同色系明暗 |
| axis_color / label_color | border_control_normal / text_default | string | 坐标轴与网格线颜色 / 文本标签颜色 |
| show_value / show_grid / show_axis_values | true / true / true | bool | 显示数值 / 网格线 / Y 轴刻度值 |
| axis_divisions | 4 | int | Y 轴刻度分段数（1~10） |
| legend_visible | 饼图 true，其他 false | bool | 是否显示图例 |
| line_width / line_mode | 2 / straight | int / string | 折线粗细（DPI 缩放）/ `straight` 折线、`curve` 平滑曲线 |
| area_fill / show_data_points / line_glow | false / true / false | bool | 折线下面积填充 / 数据点圆点 / 发光效果 |
| bar_mode / bar_radius / bar_gradient | grouped / 3 / true | string / int / bool | 柱状 `grouped` 分组、`stacked` 堆叠 / 圆角 / 渐变填充 |
| donut / show_percent | false / false | bool | 饼图环形 / 显示百分比（替代数值） |
| animation_enabled / animation_duration | true / 300 | bool / int | 数据更新动画开关 / 时长（毫秒） |

C++：`SetChartType/GetChartType`、`SetData/AddData/ClearData/GetData`、`SetSeriesData/AddSeries/GetSeries/GetSeriesCount`、`SetDataLabels`、`SetShowValue/SetShowGrid/SetShowAxisValues`、`SetAxisDivisions`、`SetLegendVisible`、`SetLineWidth/SetLineMode/SetAreaFill/SetShowDataPoints/SetLineGlow`、`SetBarMode/SetBarRadius/SetBarGradient`、`SetDonut/SetShowPercent`、增量 `AddDataPoint/InsertDataPoint/SetDataPoint/RemoveDataPoint/SetMaxDataPoints`、坐标轴格式化 `SetYAxisLabelFormatter/SetXAxisLabelFormatter`、交互 `SetEnableTooltip/SetEnableSelect/AttachPointClick/AttachPointHover`。

### Timeline 属性(继承 Control，垂直时间轴)
`duilib/Control/Timeline.h`，XML 节点 `Timeline`。左侧节点 + 状态连接线，右侧时间/标题/正文；适用于日志、任务流、审批流。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| item_time / item_title / item_content | | string | 数据绑定字段，`\|` 分隔多条（以最长者为准，不足为空） |
| item_status / item_color | | string | 节点状态（pending / inprogress / completed / failed）/ 自定义节点颜色（status 为 custom 时） |
| item_time_id / item_title_id / item_content_id | | string | 多语言 STRID 列表，语言切换时自动刷新 |
| node_color_pending / node_color_inprogress | text_muted / color_accent | string | 待处理 / 进行中节点颜色 |
| node_color_completed / node_color_failed | color_success / color_error | string | 已完成 / 失败节点颜色 |
| line_color / line_style | border_control_normal / solid | string | 连接线颜色 / `solid` 实线、`dashed` 虚线 |
| scrollbar_track_color / scrollbar_thumb_color | bg_scrollbar_normal / bg_scrollbar_thumb_normal | string | 滚动条轨道 / 滑块颜色 |
| auto_hide_scrollbar | true | bool | 仅鼠标悬停时显示滚动条 |
| reverse / node_size / item_spacing | false / 12 / 24 | bool / int | 倒序显示 / 节点直径 / 条目间距（DPI 缩放） |
| empty_text / empty_text_id | | string | 空数据提示文本 / 多语言 ID |
| loading | false | bool | 是否显示加载中状态 |

C++：`AddItem/InsertItem/RemoveItemAt/ClearItems/SetItems/GetItemCount/GetItemAt/GetItems`、`SetNodeColor/GetNodeColor`、`SetLineColor/SetLineStyle`、`SetScrollbarTrackColor/SetScrollbarThumbColor`、`SetAutoHideScrollbar`、`SetReverse/SetNodeSize/SetItemSpacing`、`SetEmptyText/SetEmptyTextId/SetLoading`、`SetItemDrawCallback`、`AttachItemClick`（`kEventTimelineItemClick`，wParam=条目序号）、`GetScrollPos/SetScrollPos/ScrollToItem`。

### AddressBar 属性(继承 HBox，地址栏)
`duilib/Control/AddressBar.h`，XML 节点 `AddressBar`。显示路径的分段按钮（驱动器/根/子路径/当前项），点击进入编辑框；支持历史记录、拖放导航与右键菜单。
| 属性 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| address_path | | string | 初始路径 |
| path_tooltip | true | bool | 是否显示路径 tooltip |
| return_update_ui / esc_update_ui / kill_focus_update_ui | true / true / true | bool | 回车 / ESC / 失焦时是否自动更新显示控件 |
| rich_edit_class | address_bar_edit | string | 编辑框 Class |
| reset_button_class | address_bar_reset_btn | string | "恢复当前路径"按钮 Class |
| sub_path_hbox_class / sub_path_button_class | address_bar_sub_path_hbox / address_bar_sub_path_btn | string | 子路径容器（HBox）/ 子路径按钮 Class |
| sub_path_root_class / sub_path_drive_class / sub_path_current_class | address_bar_sub_path_root / address_bar_sub_path_drive / address_bar_sub_path_btn_current | string | 根路径 / 驱动器 / 当前项 Class |
| collapse_button_class / path_separator_class | address_bar_sub_path_collapse / address_bar_path_separator | string | 路径折叠按钮 / 路径分隔符 Class |
| right_padding | 16 | int | 右侧内边距 |
| empty_display_text / empty_display_text_id | | string | 路径为空时显示文本 / 多语言 ID |
| history_enabled / max_history | true / 20 | bool / int | 是否启用历史记录 / 最大条数 |
| drop_navigation / default_context_menu | true / false | bool | 是否允许拖放导航 / 是否使用默认右键菜单 |
| history_file | | string | 历史记录文件路径 |

C++：`SetAddressPath/GetAddressPath`、`ShowAddressEdit/EnterAddressEdit/IsEditing`、`GetClickedAddressPath/GetPreviousAddressPath`、`SetEnablePathTooltip`、`SetReturnUpdateUI/SetEscUpdateUI/SetKillFocusUpdateUI`、`SetRichEditClass/SetResetButtonClass`、`SetSubPathHBoxClass/SetSubPathBtnClass/SetSubPathRootClass/SetSubPathDriveClass/SetSubPathCurrentClass`、`SetCollapseBtnClass/SetPathSeparatorClass`、`SetRightPadding`。

## 四、全局资源 (global.xml)

### 字体定义
`<Font>` 命名规则为 `<字体类型>_<样式>_<字号>`，可选样式：regular / bold / underline / italic /
strikeout / fullstyle（四者全开），字号支持 12/14/16/18/20/22。`default="true"` 的字体为默认字体。

```xml
<DefaultFontFamilyNames windows="Microsoft YaHei, SimSun" macos="PingFang SC" linux="Noto Sans CJK SC"/>
<Font id="system_regular_14" name="system" size="14" default="true"/>   <!-- 默认字体 -->
<Font id="system_bold_14" name="system" size="14" bold="true"/>
<FontFile file="fonts/RobotoMono-Regular.ttf" desc="Roboto Mono常规"/>  <!-- 字体文件放在 resources/fonts/ -->
```
旧 ID（`system_12` ~ `system_22`，无样式段）仍保留作兼容别名，新代码请用 `system_<样式>_<字号>`。

### 颜色定义
颜色**不要**在 `themes/default/global.xml` 里写死数值：该文件的 `<ThemeColor>` 已迁移到
`bin/resources/themes/color_light/global.xml`（浅色）与 `color_dark/global.xml`（深色），
由框架在运行时按当前主题加载。`themes/default/global.xml` 中只剩下**旧名→新名的 `<Alias>` 映射**。

```xml
<!-- 自定义颜色：写在 bin/resources/themes/color_light/global.xml 的 <Global> 内 -->
<ThemeColor name="my_brand_color" value="#FF1890FF" type="common"
            category="bg_color" role="neutral" comment_cn="品牌色"/>
```
颜色格式: "#AARRGGBB"(ARGB) 或 "#RRGGBB"(RGB) 或颜色名(Blue/Red/White...)

常用语义色（浅色主题实际取值，取自 `color_light/global.xml`）与兼容别名:

| global.xml 语义色名 | 浅色取值 | 兼容别名（旧名） | 用途 |
|------|------|------|------|
| bg_window_main | #FFF4F4F4 | bk_wnd_darkcolor | 窗口主背景 |
| bg_container | #FFF9F9F9 | bk_wnd_lightcolor | 容器背景 |
| bg_titlebar | #FFEAEAEA | - | 标题栏背景 |
| bg_titlebar_inactive | #FFF0F0F0 | - | 标题栏非激活背景（深色 #FF1F1F1F） |
| text_default_inactive | #FF737373 | - | 非激活文字色（深色 #FF8C8C8C） |
| border_svg_image_inactive | #D95E5E5E | - | SVG 图标非激活替换色（深色 #D9B9B9B9） |
| bg_list_item_hovered | #FFEAEAEA | bk_listitem_hovered | 列表项悬浮 |
| bg_list_item_selected | #FFE2E2E2 | bk_listitem_selected | 列表项选中 |
| bg_menu_item_hovered | #FFEBEBEB | bk_menuitem_hovered | 菜单项悬浮 |
| text_default | #FF1A1A1A | default_font_color | 主文本 |
| text_disabled | #B3343434 | disabled_font_color | 禁用文本 |
| border_split_level1 | #FFE7E7E7 | splitline_level1 | 分割线 |

完整的颜色清单与命名规范见 `docs/ThemeColor.md`。深色主题取值不同，**写业务 XML 时一律用语义色名，不要写死色值**。

### 通用样式(Class)
```xml
<Class name="btn_default" font="system_12" normal_text_color="white"
       normal_image="file='btn_normal.png'"
       hot_image="file='btn_hot.png'"
       pushed_image="file='btn_pushed.png'"/>
```
使用: `<Button class="btn_default" text="Click"/>`
**class属性必须写在所有属性最前面**

## 五、图片属性
```xml
<!-- 简单用法 -->
<Control bkimage="logo.png"/>

<!-- 完整属性 -->
<Control bkimage="file='icon.svg' width='24' height='24' valign='center' halign='center'"/>
```

| 属性 | 类型 | 说明 |
|------|------|------|
| file | string | 图片路径(相对于主题目录) |
| width / height | string | 图片尺寸(像素或百分比) |
| src | rect | 源区域裁剪 "L,T,R,B" |
| dest | rect | 目标绘制区域 |
| corner | rect | 九宫格参数 "L,T,R,B" |
| fade | int | 透明度 0-255 |
| halign / valign | string | 对齐方式 |
| xtiled / ytiled | bool | 平铺绘制 |
| auto_play | bool | 动画自动播放 |
| play_count | int | 动画播放次数(-1无限) |

支持格式: PNG, SVG, JPG, GIF, BMP, APNG, WEBP, ICO, Lottie-JSON, PAG

## 六、XML 事件系统

### XML内联事件
```xml
<Button name="my_btn" text="Click">
  <Event type="click" receiver="target_control_name" apply_attribute="visible='true'"/>
</Button>

<!-- 事件目标类型 -->
<!-- receiver="name"           按名称查找控件 -->
<!-- receiver="./name"         在当前容器内查找 -->
<!-- receiver=""               控件自身 -->
<!-- receiver="#window#"       窗口 -->
```

### 常用事件类型
| type值 | 说明 |
|--------|------|
| click | 点击 |
| rclick | 右键点击 |
| mouse_enter / mouse_leave | 鼠标进入/离开 |
| mouse_button_down / mouse_button_up | 鼠标按下/释放 |
| mouse_double_click | 双击 |
| select / unselect | 选中/取消选中(ListBox/Combo) |
| check / uncheck | 勾选/取消勾选(CheckBox) |
| tab_select | 标签页切换 |
| tab_close / tab_new | TabCtrl 标签关闭请求 / 新建标签按钮（不自动删除或创建标签） |
| text_changed | 文本变化 |
| value_changed | 值变化 |
| expand / collapse | Panel 面板展开/折叠完成 |
| panel_expanding / panel_collapsing | Panel 即将展开/折叠（C++ 回调返回 false 可取消；XML 内联仅用于 apply_attribute） |
| key_down / key_up | 按键 |
| return | 回车 |
| visible_changed | 可见性变化 |
| window_close | 窗口关闭 |
| window_size | 窗口大小变化 |

## 七、C++ 代码模式

### 窗口类模板
```cpp
// MyForm.h
#ifndef MY_FORM_H_
#define MY_FORM_H_
#include "duilib/duilib.h"

// WindowImplBase 声明在 duilib/Utils/WinImplBase.h（文件名不带 Window 前缀）
class MyForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;
public:
    MyForm();
    virtual ~MyForm() override;
    virtual DString GetSkinFolder() override;
    virtual DString GetSkinFile() override;
    virtual void OnInitWindow() override;
};
#endif

// MyForm.cpp
#include "MyForm.h"

MyForm::MyForm() {}
MyForm::~MyForm() {}

DString MyForm::GetSkinFolder() { return _T("my_skin"); }
DString MyForm::GetSkinFile() { return _T("my_form.xml"); }

void MyForm::OnInitWindow()
{
    BaseClass::OnInitWindow();
    // 在这里初始化控件和绑定事件
}
```

### 主线程模板
```cpp
// MainThread.h
#include "duilib/duilib.h"
class MainThread : public ui::FrameworkThread
{
public:
    MainThread();
    virtual ~MainThread() override;
private:
    // 注意：FrameworkThread::OnInit() 返回 bool（FrameworkThread.h:122），不是 void
    virtual bool OnInit() override;
    virtual void OnCleanup() override;
};

// MainThread.cpp
#include "MainThread.h"
#include "MyForm.h"

MainThread::MainThread() : FrameworkThread(_T("MainThread"), ui::kThreadUI) {}
MainThread::~MainThread() {}

bool MainThread::OnInit()
{
    ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
    ui::GlobalManager::Instance().Startup(ui::LocalFilesResParam(resourcePath));

    MyForm* window = new MyForm();
    window->CreateWnd(nullptr, ui::WindowCreateParam(_T("MyApp"), true));
    window->PostQuitMsgWhenClosed(true);
    window->ShowWindow(ui::kSW_SHOW_NORMAL);
    return true;
}

void MainThread::OnCleanup()
{
    ui::GlobalManager::Instance().Shutdown();
}
```

### 入口函数(Windows)
```cpp
#include "MainThread.h"
int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int)
{
    MainThread thread;
    thread.RunMessageLoop();
    return 0;
}
```

### 控件操作
```cpp
// 查找控件
ui::Button* btn = dynamic_cast<ui::Button*>(FindControl(_T("my_button")));
ui::Label* label = dynamic_cast<ui::Label*>(FindControl(_T("my_label")));
ui::RichEdit* edit = dynamic_cast<ui::RichEdit*>(FindControl(_T("my_edit")));
ui::CheckBox* check = dynamic_cast<ui::CheckBox*>(FindControl(_T("my_check")));
ui::Combo* combo = dynamic_cast<ui::Combo*>(FindControl(_T("my_combo")));
ui::ListBox* list = dynamic_cast<ui::ListBox*>(FindControl(_T("my_list")));
ui::Progress* progress = dynamic_cast<ui::Progress*>(FindControl(_T("my_progress")));

// 设置属性
label->SetText(_T("Hello"));
edit->SetText(_T("Input"));
DString text = edit->GetText();
check->SetSelected(true);
bool isChecked = check->IsSelected();
progress->SetValue(50);

// 可见性
btn->SetVisible(true);
btn->SetEnabled(false);
```

### 事件绑定
```cpp
void MyForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    // 按钮点击
    ui::Button* btn = dynamic_cast<ui::Button*>(FindControl(_T("btn_ok")));
    if (btn) {
        btn->AttachClick([this](const ui::EventArgs& args) {
            // 处理逻辑
            return true;
        });
    }

    // 复选框状态变化
    ui::CheckBox* check = dynamic_cast<ui::CheckBox*>(FindControl(_T("my_check")));
    if (check) {
        check->AttachSelect([this](const ui::EventArgs& args) {
            // 选中
            return true;
        });
        check->AttachUnSelect([this](const ui::EventArgs& args) {
            // 取消选中
            return true;
        });
    }

    // 文本变化
    ui::RichEdit* edit = dynamic_cast<ui::RichEdit*>(FindControl(_T("my_edit")));
    if (edit) {
        edit->AttachTextChanged([this](const ui::EventArgs& args) {
            // 文字改变
            return true;
        });
    }

    // 列表选择
    ui::ListBox* list = dynamic_cast<ui::ListBox*>(FindControl(_T("my_list")));
    if (list) {
        list->AttachSelect([this](const ui::EventArgs& args) {
            // ListBox::AttachSelect：wParam 是新选中项索引，lParam 是 Box::InvalidIndex（占位符，不是旧索引）
            const size_t newIndex = static_cast<size_t>(args.wParam); // wParam 实际类型是 WPARAM
            // args.lParam 当前为 Box::InvalidIndex，请勿当旧索引使用
            return true;
        });
    }

    // 通用事件绑定
    btn->AttachEvent(ui::kEventMouseEnter, [](const ui::EventArgs&) {
        return true;
    });
}
```

### Panel 面板折叠/展开
```cpp
// 头文件 duilib/Box/Panel.h；节点 Panel / PanelHBox / PanelVBox 对应三个 C++ 类
ui::PanelVBox* panel = dynamic_cast<ui::PanelVBox*>(FindControl(_T("my_panel")));
if (panel != nullptr) {
    panel->SetCollapseAnimMillSeconds(220);

    // 切换折叠：bFireEvent 是否触发事件，bPlayAnim=false 立即切换不播动画
    panel->SetCollapsed(!panel->IsCollapsed(), true, true);

    // 完成事件（无动画立即触发，有动画在动画结束后触发）
    panel->AttachExpand([](const ui::EventArgs&) { return true; });
    panel->AttachCollapse([](const ui::EventArgs&) { return true; });

    // 即将折叠：返回 false 取消本次操作（展开不受限时同样可监听 AttachExpanding）
    panel->AttachCollapsing([](const ui::EventArgs&) {
        return false; // true 放行，false 取消
    });
}
```
手风琴：多个 Panel 设置相同 `group` 属性后，展开其中一个会自动折叠同窗口同组的其他面板；
初始展开哪个由 XML 的 `collapsed` 决定，允许全部折叠。

### ListBox 动态添加项
```cpp
ui::ListBox* list = dynamic_cast<ui::ListBox*>(FindControl(_T("my_list")));
for (int i = 0; i < 100; i++) {
    ui::ListBoxItem* item = new ui::ListBoxItem(this);
    item->SetText(ui::StringUtil::Printf(_T("Item %d"), i));
    item->SetClass(_T("listitem"));
    item->SetFixedHeight(ui::UiFixedInt(20), true, true);
    list->AddItem(item);
}
```

### TreeView 动态添加节点
```cpp
ui::TreeView* tree = dynamic_cast<ui::TreeView*>(FindControl(_T("my_tree")));
ui::TreeNode* root = tree->GetRootNode();
ui::TreeNode* node = new ui::TreeNode(this);
node->SetClass(_T("tree_node"));
node->SetText(_T("New Node"));
root->AddChildNode(node);
```

### Combo 动态添加选项
```cpp
ui::Combo* combo = dynamic_cast<ui::Combo*>(FindControl(_T("my_combo")));
ui::TreeView* treeView = combo->GetTreeView();
ui::TreeNode* treeNode = treeView->GetRootNode();
for (int i = 0; i < 10; i++) {
    ui::TreeNode* node = new ui::TreeNode(this);
    node->SetClass(_T("tree_node"));
    node->SetText(ui::StringUtil::Printf(_T("Option %d"), i));
    treeNode->AddChildNode(node);
}
combo->SetCurSel(0); // 默认选中第一项
```

### 线程间通信
```cpp
// 投递任务到工作线程
ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadWorker,
    UiBind(&MyForm::DoBackgroundWork, this));

// 投递任务到UI线程
ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI,
    UiBind(&MyForm::UpdateUI, this));

// 定时重复任务
ui::GlobalManager::Instance().Thread().PostRepeatedTask(ui::kThreadWorker,
    ui::UiBind(this, [this]() {
        // 每次执行的逻辑
    }),
    200 // 毫秒间隔
);
```

### 弱回调保护
```cpp
// 使用 UiBind 绑定成员函数(自动弱引用保护)
UiBind(&MyForm::OnButtonClick, this);

// lambda 中使用 ui::UiBind 包装
ui::UiBind(this, [this]() {
    // 控件销毁后不会执行
});
```

### 模态消息框 MessageBoxWnd

框架自带的自绘皮肤模态消息框，头文件 `duilib/Utils/MessageBoxWnd.h`，
皮肤 `bin/resources/themes/default/public/messagebox/messagebox.xml`，
完整演示见 `examples/controls`（MessageBoxForm）。只能通过静态接口 `Show` 使用，
内部以 `DoModal` 模态显示，阻塞父窗口，返回用户点击的按钮。

```cpp
#include "duilib/Utils/MessageBoxWnd.h"

//基本用法（按钮组合 + 图标）
int32_t nResult = ui::MessageBoxWnd::Show(this,
    _T("确定要删除该文件吗？"), _T("删除确认"),
    ui::MessageBoxWnd::kButtonsYesNoCancel,
    ui::MessageBoxWnd::kIconQuestion);
if (nResult == ui::MessageBoxWnd::kResultYes) {
    //执行删除
}

//多语言：第 7 个参数传 true，text/title/按钮文字全部按多语言 ID 解析，切换语言实时生效
int32_t nResult2 = ui::MessageBoxWnd::Show(this,
    _T("STRID_DELETE_CONFIRM_TEXT"), _T("STRID_DELETE_CONFIRM_TITLE"),
    ui::MessageBoxWnd::kButtonsOKCancel,
    ui::MessageBoxWnd::kIconWarning, nullptr, true);

//自定义按钮文字（bTextId=true 时成员也填多语言 ID；某一项留空则用框架默认文字）
ui::MessageBoxWnd::ButtonText buttonText;
buttonText.yes    = _T("STRID_CUSTOM_SAVE");
buttonText.no     = _T("STRID_CUSTOM_DISCARD");
buttonText.cancel = _T("STRID_CUSTOM_CANCEL");
ui::MessageBoxWnd::Show(this, _T("..."), _T("..."),
    ui::MessageBoxWnd::kButtonsYesNoCancel,
    ui::MessageBoxWnd::kIconQuestion, &buttonText, true);
```

`Show(pParentWindow, text, title, buttonFlags, iconType, pButtonText=nullptr, bTextId=false)`：

| 参数 | 说明 |
|------|------|
| pParentWindow | 父窗口，模态期间不可操作，可为 nullptr |
| text / title | 消息内容（支持 `\n` 换行，长文本自动换行，窗口高度自适应）/ 窗口标题 |
| buttonFlags | 按钮组合，见下表 |
| iconType | `kIconNone` / `kIconInfo` / `kIconWarning` / `kIconError` / `kIconQuestion` |
| pButtonText | 自定义按钮文字，nullptr 用默认文字 |
| bTextId | 为 true 时 text/title/按钮文字均按多语言 ID 解析；任务栏原生标题也显示译文而非 ID |

| ButtonFlags 按钮组合 | 含有的按钮 |
|------|------|
| `kButtonsOK` | 确定 |
| `kButtonsOKCancel` | 确定、取消 |
| `kButtonsYesNo` | 是、否 |
| `kButtonsYesNoCancel` | 是、否、取消 |
| `kButtonsRetryCancel` | 重试、取消 |

返回值（与 Win32 `ID*` 一致；创建失败返回 -1）：

| Result | 值 | 触发方式 |
|------|----|------|
| `kResultOK` | 1 | 点击"确定"；或按 Enter 且组合含"确定" |
| `kResultCancel` | 2 | 点击"取消"、按 ESC、点标题栏关闭按钮 |
| `kResultRetry` | 4 | 点击"重试" |
| `kResultYes` | 6 | 点击"是"；Enter 默认按钮映射（组合无"确定"时） |
| `kResultNo` | 7 | 点击"否" |

要点：

- Enter 触发**当前焦点按钮**（默认焦点是组合中的第一个肯定性按钮：确定→是→重试）；
  按 TAB/Shift+TAB 可在功能按钮间循环切换焦点，标题栏关闭按钮不参与 TAB 循环。
- ESC 与标题栏 X 一律返回 `kResultCancel`，即使组合中没有"取消"按钮也不会映射成默认按钮
  （与 Win32 放弃选择的语义一致）。
- 焦点虚线框按需显示：窗口初始弹出时不显示焦点环，用户首次按 TAB 后才显示，
  由 `MessageBoxWnd::OnKeyDownMsg` 调 `SetShowFocusedRect(true)` 开启。
- DoModal 下 Enter 键能派发给焦点按钮，依赖 Windows 平台的
  `NativeWindow_Windows::SetEnterKeyPassthrough(HWND, bool)` 注册机制：
  `OnInitWindow` 注册、`OnPreCloseWindow` 注销。DoModal 的消息循环会先调 `IsDialogMessage`，
  默认把 Enter 转成 `WM_COMMAND IDOK`、吞掉 TAB；框架 hook 对 TAB 全局放行，
  对 Enter 仅放行了注册窗口——自定义模态窗口有同样需求时才注册，不要全局放行，
  以免改变普通模态对话框"回车关闭"的默认行为。
- `WindowBase::DoModal(pParentWindow, createParam, bCloseByEsc=true, bCloseByEnter=false)`
  默认 ESC 关窗、Enter 不关窗；只有传 `bCloseByEnter=true` 时 IDOK 才会关闭窗口。

### 通用模态对话框 Dialog

框架自绘的通用模态对话框，头文件 `duilib/Utils/Dialog.h`（已在 `duilib/duilib.h` 中 include）。
与 `MessageBoxWnd` 的区别：内容区可放任意 XML 片段，底部按钮的数量、文字、默认按钮由调用方自定义。
窗口 XML 由类在运行时按「标题栏 + 内容区 + 按钮区」组装，不依赖独立皮肤文件；默认资源目录 `public`。
演示见 `examples/controls`（MessageBoxForm 的「通用 Dialog」按钮）。

```cpp
#include "duilib/duilib.h"

ui::Dialog dlg;
dlg.SetTitle(_T("STRID_EDIT_TITLE"));      //SetTextIdMode(true) 时按多语言 ID 解析
dlg.SetTextIdMode(true);
dlg.SetSize(460, 300);                      //不含阴影，默认 480 x 360，最小 160 x 120
dlg.SetContentXml(_T("<VBox width=\"stretch\" height=\"stretch\">")
                  _T("<Label text_id=\"STRID_EDIT_TEXT\" multi_line=\"true\" width=\"stretch\" height=\"auto\"/>")
                  _T("<CheckBox name=\"chk_remember\" text=\"记住选择\" margin=\"0,16,0,0\"/>")
                  _T("</VBox>"));
dlg.AddButton(_T("ok"), _T("STRID_MSGBOX_OK"), true);   //默认按钮：蓝色样式 + 初始焦点
dlg.AddButton(_T("cancel"), _T("STRID_MSGBOX_CANCEL"));

//按钮点击回调在窗口销毁前执行，可读取/校验内容区控件；返回 false 阻止关闭
bool bRemember = false;
dlg.AttachButtonClick([&bRemember](ui::Dialog* pDialog, int32_t nIndex) {
    if ((nIndex >= 0) && (pDialog->GetClickedButtonId() == _T("ok"))) {
        ui::CheckBox* pCheckBox = dynamic_cast<ui::CheckBox*>(pDialog->FindControl(_T("chk_remember")));
        bRemember = (pCheckBox != nullptr) && pCheckBox->IsSelected();
    }
    return true;
});

int32_t nIndex = dlg.DoModal(this);         //返回按钮索引
```

| 接口 | 说明 |
|------|------|
| `SetTitle` / `SetTextIdMode` | 标题；多语言模式影响标题与按钮文字，任务栏原生标题也显示译文 |
| `SetSkinFolder` | 资源目录（相对资源根目录），默认 `public`；内容 XML 中的资源路径建议按资源根目录写 |
| `SetSize` | 窗口大小（不含阴影），默认 480 x 360，最小 160 x 120 |
| `SetTitleBarVisible` | 是否显示标题栏（默认 true）；隐藏后只能 ESC 或按钮关闭 |
| `SetContentXml` | 内容区 XML 片段（如 `<VBox>...</VBox>`），为空则内容区留空 |
| `AddButton(id, text, bDefault=false)` | 按添加顺序从左到右排列；`id` 必须非空且唯一，供 `GetClickedButtonId` 返回；id 为空或重复时添加失败并返回 false |
| `AttachInit(callback)` | 窗口创建完成后的回调，可 `FindControl` 填数据；在默认按钮获得焦点之后执行 |
| `AttachButtonClick(callback)` | 按钮点击/Enter 触发时、关闭前执行；回调返回 false 保持对话框打开 |
| `DoModal(parent)` | 返回被点击按钮的索引；ESC/标题栏关闭返回 `kResultCancel`(-1)；创建失败返回 `kResultFailed`(-2) |
| `GetClickedButtonIndex` / `GetClickedButtonId` | 被点击按钮的索引 / 业务标识；取消时分别为 -1 / 空 |

要点：

- 标题、内容 XML、按钮列表必须在 `DoModal` 之前配置：窗口 XML 在创建窗口时组装。
- 默认按钮初始获得焦点，Enter 触发当前焦点按钮；TAB 在按钮与内容区可聚焦控件间循环，标题栏关闭按钮不参与 TAB。
- ESC 与标题栏 X 一律返回 `kResultCancel`，不会映射成默认按钮。
- 未添加任何按钮时自动补一个"确定"按钮，避免对话框无法关闭。
- 内容区不提供滚动，超长内容请自行用 `ScrollBox` 包裹；内容区不做表单校验，校验逻辑放在 `AttachButtonClick` 中。
- 与 `MessageBoxWnd` 相同，Enter 能派发给焦点按钮依赖 `NativeWindow_Windows::SetEnterKeyPassthrough` 的注册/注销（Dialog 内部已处理）；SDL 平台的模态循环不做 Enter 关闭，避免吞掉输入控件的回车。

### 非模态通知框 ToastWnd

框架自带的自绘皮肤非模态通知框（Toast），头文件 `duilib/Utils/ToastWnd.h`
（已在 `duilib/duilib.h` 中 include），皮肤
`bin/resources/themes/default/public/toast/toast.xml`，
完整演示见 `examples/controls`（ToastForm）。非模态、不抢焦点，到时自动消失，
多条垂直堆叠，点击立即关闭，鼠标悬停暂停倒计时、移开按剩余时间继续。
fire-and-forget：只能通过静态 `Show` 使用，窗口对象关闭后由框架自动销毁。

```cpp
#include "duilib/duilib.h"

//基本用法：默认顶部居中、停留 3000ms
ui::ToastWnd::Show(this, _T("保存成功"), ui::ToastWnd::kTypeSuccess);

//错误通知，停留 5 秒
ui::ToastWnd::Show(this, _T("网络连接失败，请稍后重试。"),
                   ui::ToastWnd::kTypeError, 5000);

//右下角通知
ui::ToastWnd::Show(this, _T("文件已下载完成"),
                   ui::ToastWnd::kTypeInfo, 4000, ui::ToastWnd::kPosBottomRight);

//nDurationMs 传 0 = 不自动关闭，只能点击关闭
ui::ToastWnd::Show(this, _T("重要提示，需手动关闭"), ui::ToastWnd::kTypeWarning, 0);

//多语言 ID（切换语言后实时刷新）
ui::ToastWnd::Show(this, _T("STRID_TOAST_DEMO_INFO"),
                   ui::ToastWnd::kTypeInfo, 3000, ui::ToastWnd::kPosTop, true);
```

`Show(pParentWindow, text, type=kTypeInfo, nDurationMs=3000, position=kPosTop, bTextId=false)`：

| 参数 | 说明 |
|------|------|
| pParentWindow | 父窗口，通知显示在其客户区附近，显示期间父窗口仍可操作；nullptr 时按显示器工作区定位 |
| text | 通知内容，支持 `\n` 换行，长文本自动换行，窗口高度自适应 |
| type | `kTypeInfo`（蓝 i）/ `kTypeSuccess`（绿对勾）/ `kTypeWarning`（黄 !）/ `kTypeError`（红 X） |
| nDurationMs | 停留毫秒数，默认 3000；**0 表示不自动关闭** |
| position | `kPosTop`(默认) / `kPosCenter` / `kPosBottom` / `kPosTopRight` / `kPosBottomRight` |
| bTextId | 为 true 时 text 按多语言 ID 解析 |

**带操作按钮（ActionButton）**：除整条点击关闭外，还可传入一组操作按钮，对齐 Win32 通知的
ActionButton 能力。调用 7 参数 `Show` 重载，额外传入 `std::vector<ToastAction>`：

```cpp
//带操作按钮的通知（如"知道了 / 查看详情"），对齐 Win32 通知的 ActionButton
std::vector<ui::ToastAction> actions;
ui::ToastAction gotIt;
gotIt.text = _T("STRID_TOAST_ACTION_GOTIT");   //按钮文本（bTextId=true 时按多语言 ID 解析）
gotIt.bTextId = true;
gotIt.callback = [&]() { /* 点击"知道了"后执行的逻辑 */ };  //回调为空则点击仅关闭通知
actions.push_back(gotIt);

ui::ToastAction detail;
detail.text = _T("STRID_TOAST_ACTION_DETAIL");
detail.bTextId = true;
detail.callback = [&]() { /* 点击"查看详情"后执行的逻辑 */ };
actions.push_back(detail);

ui::ToastWnd::Show(this, _T("STRID_TOAST_DEMO_ACTION_TEXT"),
                   ui::ToastWnd::kTypeSuccess, actions, 6000, ui::ToastWnd::kPosTop, true);
```

`ToastAction` 结构：

| 字段 | 说明 |
|------|------|
| text | 按钮文本（bTextId=true 时按多语言 ID 解析） |
| callback | 点击回调（`StdClosure`，可为空）；执行后通知自动关闭 |
| bTextId | 为 true 时 text 按多语言 ID 解析 |

操作按钮行为要点：

- 操作按钮位于通知底部，默认隐藏；仅当传入非空 `actions` 时动态创建并显示，无操作按钮时布局与行为完全不变。
- 按钮 `mouse_enabled=true`，点击只触发自身回调（执行后关闭通知），**不会**冒泡到根容器的"整条点击关闭"；点击通知其它非交互区域仍整条关闭。
- 按钮样式与日历"今天/清除"按钮同款（圆角边框 + 悬停/按下背景填充），颜色跟随按钮状态。

要点：

- 堆叠规则：同一父窗口、同一 position 的通知垂直堆叠（间距 12 DIP，新的在后面），
  某条关闭后其余平滑上移补齐；同屏上限 5 条（`kMaxToastCount`），超出后最早的先退场。
- 倒计时用 `ThreadManager::PostDelayedTask` + `steady_clock` 时间戳实现，
  悬停暂停只暂停剩余时间，多次移入移出不会重置总时长。
- 动画用 `AnimationPlayer`（`AnimationType::kAnimationNone` 回调驱动）：
  入场 200ms 淡入+上移 12DIP（EaseOutCubic），退场 180ms 淡出（EaseInCubic），
  分层窗口透明度用 `SetLayeredWindowAlpha`。
- 窗口样式 `kWS_POPUP|kWS_EX_TOPMOST|kWS_EX_NOACTIVATE`，分层窗口由内部自动推导
  （`kWS_EX_LAYERED` 已删除，直接删除该标记位），无父窗口时再加 `kWS_EX_TOOLWINDOW`（不进任务栏/Alt+Tab）。
- **四个实现坑（自写类似交互窗口时务必注意）**：
  ① 普通容器不派发 `kEventClick`，整条可点要用 `AttachButtonUp`（kEventMouseButtonUp）；
  ② 有阴影的窗口 `GetRoot()` 返回的 ShadowBox 已被 `SetMouseEnabled(false)`，
     鼠标事件必须绑在 `GetXmlRoot()`（XML 可见根容器）上；尺寸测量仍用 `GetRoot()`
     （EstimateSize 含阴影、GetPadding() 是阴影边距）；
  ③ 鼠标直接移出窗口边界时控件级 kEventMouseLeave 不派发，需重写窗口级
     `OnMouseLeaveMsg(const NativeMsg&, bool&)` 恢复倒计时；
  ④ 高度自适应窗口中的多行文本不要用 `width="stretch"`——EstimateSize 时 stretch
     子项按容器可用宽（未扣除固定宽兄弟）换行，英文按词换行会少算行数导致末行
     被裁；Label 宽度写与实际布局相等的固定值（toast.xml 为 296）。

## 八、布局属性速查

### 瓦片布局 (HTileBox/VTileBox)
| 属性 | 类型 | 说明 |
|------|------|------|
| item_size | size | 子项大小 "100,40" |
| rows (HTileBox) | int/"auto" | 行数 |
| columns (VTileBox) | int/"auto" | 列数 |
| scale_down | bool | 超出时缩小 |

### 网格布局 (GridBox)
| 属性 | 类型 | 说明 |
|------|------|------|
| rows | int | 网格行数(0自动) |
| columns | int | 网格列数(0自动) |
| grid_width | int | 单元格宽度(0自动) |
| grid_height | int | 单元格高度(0自动) |
子控件使用 `row_span`/`col_span` 属性合并单元格。

### ScrollBox 额外属性
| 属性 | 类型 | 说明 |
|------|------|------|
| vscrollbar | bool | 垂直滚动条 |
| hscrollbar | bool | 水平滚动条 |
| vscrollbar_class | string | 垂直滚动条样式 |
| hscrollbar_class | string | 水平滚动条样式 |

## 九、文件路径约定
- 主题资源根目录: `bin/resources/themes/default/`
- 全局配置: `bin/resources/themes/default/global.xml`
- 窗口XML: `bin/resources/themes/default/<skin_folder>/<skin_file>.xml`
- 公共图片: `bin/resources/themes/default/public/`
- 字体文件: `bin/resources/fonts/`
- 语言文件: `bin/resources/lang/`（`zh_CN.txt` / `en_US.txt`，示例中另有 `zh_CN-public.txt`、`zh_CN-examples.txt` 等）
  **注意**：语言文件在 **`bin/resources/lang/`**，**不在** `themes/default/lang/`
- 主题色定义: `bin/resources/themes/color_light/global.xml`（浅色）/ `bin/resources/themes/color_dark/global.xml`（深色）
- 示例源码: `examples/<example_name>/`
