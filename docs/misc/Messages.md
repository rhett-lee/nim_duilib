# Window消息注解
| 消息          | 参数说明     | 资料     |
| :---          | :---     | :---     |
| WM_SIZE       | wParam（具体值）, lParam（新的宽度和高度）          | https://learn.microsoft.com/zh-cn/windows/win32/winmsg/wm-size|
| WM_MOVE       | lParam（窗口客户端区域左上角的 x 坐标和 y 坐标）    |  https://learn.microsoft.com/zh-cn/windows/win32/winmsg/wm-move   |
| WM_PAINT      | 无参数    |https://learn.microsoft.com/zh-cn/windows/win32/gdi/wm-paint|
| WM_SETFOCUS   | wParam 已失去键盘焦点的窗口的句柄 | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-setfocus|
| WM_KILLFOCUS  | wParam 接收键盘焦点的窗口的句柄 | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-killfocus|
| WM_CHAR       | wParam 键的字符代码，lParam 扫描代码、扩展键标志等  | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-char |
| WM_KEYDOWN    | wParam virtual-key code, lParam 扫描代码、扩展键标志等  | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-keydown|
| WM_KEYUP      | 同WM_KEYDOWN | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-keyup|
| WM_SYSKEYDOWN | 同WM_KEYDOWN | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-syskeydown|
| WM_SYSKEYUP   | 同WM_KEYDOWN | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-syskeyup|
| WM_HOTKEY     | wParam，lParam 三个值  |https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-hotkey|
| WM_IME_STARTCOMPOSITION |  无参数   |  https://learn.microsoft.com/zh-cn/windows/win32/intl/wm-ime-startcomposition   |
| WM_IME_ENDCOMPOSITION   |  无参数   |  https://learn.microsoft.com/zh-cn/windows/win32/intl/wm-ime-endcomposition   |
| WM_SETCURSOR  | wParam 窗口句柄，lParam 触发事件等   | https://learn.microsoft.com/zh-cn/windows/win32/menurc/wm-setcursor    |
| -WM_SYSCOMMAND | wParam 请求的系统命令的类型 | https://learn.microsoft.com/zh-cn/windows/win32/menurc/wm-syscommand    |
| WM_CONTEXTMENU| wParam 窗口句柄，lParam光标坐标x,y | https://learn.microsoft.com/zh-cn/windows/win32/menurc/wm-contextmenu?redirectedfrom=MSDN|
| WM_MOUSELEAVE | 无参数 | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-mouseleave    |
| WM_MOUSEHOVER | wParam 指示各种虚拟键是否已按下，lParam光标坐标x,y  | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-mousehover    |
| WM_MOUSEMOVE  | wParam 指示各种虚拟键是否已按下，lParam光标坐标x,y  | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-mousemove    |
| WM_MOUSEWHEEL | wParam WHEEL_DELTA + 虚拟键是否已按下，lParam光标坐标x,y| https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-mousewheel    |
| WM_LBUTTONDOWN| wParam 指示各种虚拟键是否已按下，lParam光标坐标x,y  |https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-lbuttondown     |
| WM_LBUTTONUP  | wParam 指示各种虚拟键是否已按下，lParam光标坐标x,y  | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-lbuttonup    |
| WM_LBUTTONDBLCLK |  相同   |https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-lbuttondblclk |
| WM_RBUTTONDOWN   |  相同   |https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-rbuttondown     |
| WM_RBUTTONUP     |  相同   |https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-rbuttonup     |
| WM_RBUTTONDBLCLK |  相同   |https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-rbuttondblclk    |
| WM_CAPTURECHANGED|  消息发送到丢失鼠标捕获的窗口，lParam 获取鼠标捕获的窗口的句柄   | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-capturechanged |
| WM_CLOSE    |  wParam 无意义，lParam 无意义  | https://learn.microsoft.com/zh-cn/windows/win32/winmsg/wm-close  |
| WM_TASKBARBUTTONCREATED |  任务栏按钮创建通知，应用程序启动时由系统发送，无参数   | https://learn.microsoft.com/zh-cn/windows/win32/shell/taskbar |
| WM_SHOWWINDOW| wParam 指示是否显示窗口。 如果 wParam 为 TRUE，则显示窗口。 如果 wParam 为 FALSE，则表示窗口处于隐藏状态。| https://learn.microsoft.com/zh-cn/windows/win32/winmsg/wm-showwindow |
| WM_ACTIVATE   | wParam 低字节为激活类型（WA_INACTIVE/WA_ACTIVE/WA_CLICKACTIVE），高字节表示窗口是否最小化；lParam 为被激活/失活窗口的句柄 | https://learn.microsoft.com/zh-cn/windows/win32/inputdev/wm-activate |

## 备注

- `WM_ACTIVATE`（Windows）与 SDL 的窗口焦点事件由 `WindowBase::OnNativeActivateMsg` 统一处理：
  更新 `IsWindowActive()` 缓存、调用受保护虚函数 `OnWindowActiveChanged(bool)`，并发送窗口事件
  `kWindowActivatedMsg` / `kWindowDeactivatedMsg`（无参数）；状态未变化时不重复处理与重绘。
- `WM_IME_COMPOSITION`（对应控件事件 `kEventImeComposition`）的参数在不同平台下语义不同：
    - Windows：`wParam` 为输入法上下文句柄（HIMC），`lParam` 为组合标志（GCS_* 等），与系统消息一致；
    - SDL：`wParam` 为组合文本（UTF-16 字符串）的**临时地址**，`lParam` 为字符数量。该地址**仅在事件派发期间有效**，事件处理函数内不可保存该指针留待后续使用，如需保留组合文本请在处理函数内立即拷贝。

