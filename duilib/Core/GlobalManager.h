#ifndef UI_CORE_GLOBALMANAGER_H_
#define UI_CORE_GLOBALMANAGER_H_

#include "duilib/Core/WindowBuilder.h"
#include "duilib/Core/ColorManager.h"
#include "duilib/Core/FontManager.h"
#include "duilib/Core/ImageManager.h"
#include "duilib/Core/ZipManager.h"
#include "duilib/Core/LangManager.h"
#include "duilib/Core/DpiManager.h"
#include "duilib/Core/TimerManager.h"
#include "duilib/Core/ThreadManager.h"
#include "duilib/Core/ResourceParam.h"
#include "duilib/Core/CursorManager.h"
#include "duilib/Core/IconManager.h"
#include "duilib/Core/WindowManager.h"
#include "duilib/Core/ThemeManager.h"
#include "duilib/Render/IRender.h"
#include "duilib/Image/ImageDecoderFactory.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <thread>

namespace ui 
{
/** 渲染引擎工厂接口
*/
class IRenderFactory;

/** 图片解码线程数量的最小值
*/
constexpr int32_t kMinImageDecodeThreadCount = 2;

/** 图片解码线程数量的最大值
*/
constexpr int32_t kMaxImageDecodeThreadCount = 4;

/** 全局属性管理工具类
*   用于管理一些全局属性的工具类，包含全局样式（global.xml）和语言设置等
*/
class DUILIB_API GlobalManager
{
private:
    GlobalManager();
    ~GlobalManager();
    GlobalManager(const GlobalManager&) = delete;
    GlobalManager& operator = (const GlobalManager&) = delete;

public:
    /** 获取单例对象
    */
    static GlobalManager& Instance();

    /** 获取资源目录的根路径（绝对路径）
    * @param [in] bMacOsAppBundle 对于macOS系统，是否支持AppBundle
    * @return 返回如下的绝对路径：
    *         macOS系统，AppBundle模式，返回绝对路径：<App>.app/Contents/Resources/duilib/resources/
    *         其他环境，返回：<程序所在目录的绝对路径>/resources/
    *         该函数仅用于在调用Startup函数前确定资源目录，其他情况下，请使用无参数的GlobalManager::Instance().GetResourceRootPath()函数
    */
    static FilePath GetResourceRootPath(bool bMacOsAppBundle = true);

    /** 获取资源压缩包的路径（绝对路径）
    * @param [in] bMacOsAppBundle 对于macOS系统，是否支持AppBundle
    * @return 返回如下的绝对路径：
    *         macOS系统，AppBundle模式，返回绝对路径：<App>.app/Contents/Resources/duilib/resources.zip
    *         其他环境，返回：<程序所在目录的绝对路径>/resources.zip
    */
    static FilePath GetResourceZipPath(bool bMacOsAppBundle = true);

    /** 根据语言文件的资源ID获取对应的实际文字（支持多国语言版）
    *   该函数是对GlobalManager::Instance().Lang().GetStringByID(const DString& textId)的二次封装，方便使用
    */
    static DString GetTextById(const DString& textId);

public:
    /** 初始化全局设置函数
     * @param [in] resParam 资源相关的参数，根据资源类型不同，有以下可选项
     *                      1. 本地文件的形式，所有资源都已本地文件的形式存在
     *                         使用 LocalFilesResParam 类型作为参数
     *                      2. 资源文件打包为zip压缩包，然后以本地文件的形式存在
     *                         使用 ZipFileResParam 类型作为参数
     *                      3. 资源文件打包为zip压缩包，然后放在exe/dll的资源文件中
     *                         使用 ResZipFileResParam 类型作为参数
     * @param [in] dpiInitParam DPI感知模式和DPI值的设置参数
     * @param [in] callback 创建自定义控件时的全局回调函数
     */
    bool Startup(const ResourceParam& resParam,
                 DpiInitParam dpiInitParam = DpiInitParam(),
                 const CreateControlCallback& callback = nullptr);

    /** 释放全局资源
     */
    void Shutdown();

public:
    /** 设置平台相关数据，Windows平台使用，当使用动态链接库时，设置为DLL所在模块句柄（HMODULE）
    */
    void SetPlatformData(void* pPlatformData);

    /** 获取平台相关数据，Windows平台使用，当使用动态链接库时，返回DLL所在模块句柄（HMODULE），如果为静态链接库，则返回nullptr
    */
    void* GetPlatformData() const;

    /** 获取当前资源目录的根路径，其取值在程序启动时完成初始化
     *  如果是使用本地文件系统做资源目录，则为绝对路径，示例：
     *      macOS系统，AppBundle模式，返回绝对路径：<App>.app/Contents/Resources/duilib/resources/
     *      其他环境，返回：<程序所在目录的绝对路径>/resources/
     *  如果是使用zip压缩包提供资源，则为相对路径，示例：_T("resources\\")
     */
    FilePath GetCurrentResourceRootPath() const;

    /** 设置字体文件所在目录，可以是相对路径或者是绝对路径
     *  如果是使用本地文件系统做资源目录，则为绝对路径
     *  如果是使用zip压缩包提供资源，则为相对路径
     */
    void SetFontFilePath(const FilePath& strPath);

    /** 获取字体文件所在目录
    * @return 返回字体文件所在目录，详细说明同上
    */
    const FilePath& GetFontFilePath() const;

public:
    /** 设置语言文件所在目录，可以是相对路径或者是绝对路径（多语言版时，所有的语言文件都放在这个目录中）
     *  如果是使用本地文件系统做资源目录，则为绝对路径
     *  如果是使用zip压缩包提供资源，则为相对路径
     */
    void SetLanguagePath(const FilePath& strPath);

    /** 获取语言文件所在目录
    * @return 返回语言文件所在目录，详细说明同上
    */
    const FilePath& GetLanguagePath() const;

    /** 获取语言文件名，不含路径
    */
    const DString& GetLanguageFileName() const;

    /** 重新加载语言资源（通过此接口实现多语言动态切换功能）
     * @param [in] languagePath 语言文件所在路径
                   如果是绝对路径，则在此绝对路径的目录中查找语言文件；
                   如果为空，表示使用Startup时初始化的语言文件路径；
                   如果为相对路径，则对应于压缩包中的相对路径
     * @param [in] languageFileName 当前使用语言文件的文件名（不含路径）
     * @param [in] bInvalidate 是否刷新界面显示：true表示更新完语言文件后自动广播语言变化并刷新所有窗口，
     *                          false表示不刷新界面显示（仅更新字符串表，适合启动阶段或批量切换后自行统一刷新）
     */
    bool ReloadLanguage(const FilePath& languagePath = FilePath(),
                        const DString& languageFileName = _T("zh_CN.txt"),
                        bool bInvalidate = true);

    /** 获取语言文件列表和显示名称（以支持多语言切换）
    * @param [in] languageNameID 用于读取显示名称的字符串ID，如果为空则不读取显示名称
    * @param [out] languageList 返回语言文件和显示名称的列表
    */
    bool GetLanguageList(std::vector<std::pair<DString, DString>>& languageList,
                         const DString& languageNameID = DUILIB_LANGUAGE_DISPLAY_NAME) const;

public:
    /** 添加一个全局 Class 属性
     * @param[in] strClassName 全局 Class 名称
     * @param[in] strControlAttrList 属性列表，需要做 XML 转义
     */
    void AddClass(const DString& strClassName, const DString& strControlAttrList);

    /** 获取一个全局 class 属性的值
     * @param[in] strClassName 全局 class 名称
     * @return 返回字符串形式的 class 属性值
     */
    DString GetClassAttributes(const DString& strClassName) const;

    /** 从全局属性中删除所有 class 属性
     * @return 返回绘制区域对象
     */
    void RemoveAllClasss();

public:
    /** 停止一个内部线程(内部默认启动kThreadWorker和若干个图片解码线程(数量可配置)，
    *   图片解码线程的标识号范围为kThreadImage1~kThreadImage4，如果不需要可停止掉)
    */
    bool StopInnerThread(int32_t nThreadIdentifier);

    /** 启动一个内部线程（kThreadWorker/kThreadNetwork/kThreadImage1/kThreadImage2/kThreadImage3/kThreadImage4）
    */
    bool StartInnerThread(int32_t nThreadIdentifier);

    /** 设置图片解码线程的数量（取值范围：2~4，超出范围时按边界值处理）
    *   说明：图片解码是CPU密集型任务，线程数超过CPU核数不会提升吞吐量，反而会增大内存峰值，
    *         因此默认按CPU核数自动计算（核数/2-1，限制在2~4之间）
    * @param [in] nThreadCount 图片解码线程的数量
    * @note 在Startup()之前调用时，启动阶段按该数量创建线程；
    *       在Startup()之后调用时，会立即启动/停止线程使数量与配置一致（需要在UI线程中调用）
    */
    void SetImageDecodeThreadCount(int32_t nThreadCount);

    /** 获取图片解码线程的数量
    */
    int32_t GetImageDecodeThreadCount() const;

    /** 获取下一个用于图片解码的线程标识号（轮询策略，用于均衡分配解码任务）
    * @return 返回线程标识号；如果当前没有可用的图片解码线程，则返回kThreadNone
    */
    int32_t GetNextImageDecodeThread();

    /** 设置图片加载限制（防止图片解压炸弹：压缩文件很小、解码后像素内存极大）
    *   各图片解码器在分配解码内存前，会按该限制检查图片尺寸、帧数和文件大小，超限则拒绝加载
    * @param [in] loadLimits 图片加载限制
    * @note 该配置在解码图片时读取，可在运行期随时修改；修改后仅对之后加载的图片生效
    */
    void SetImageLoadLimits(const ImageLoadLimits& loadLimits);

    /** 获取图片加载限制
    */
    const ImageLoadLimits& GetImageLoadLimits() const;

public:
    /** 获取绘制接口类对象
    */
    IRenderFactory* GetRenderFactory();

public:
    /** 设置全局的窗口渲染后端默认配置
    *   该配置仅作为窗口未显式设置对应属性时的默认值：
    *   窗口XML（包括Class继承）中显式配置的 render_backend_type/vsync/msaa 优先使用窗口自身的值，
    *   只有窗口未配置的字段才使用全局配置；三个字段分别独立判断。
    * @note 该配置只对之后创建的窗口生效，不会修改已存在窗口的渲染后端；
    *       如需切换已存在窗口的渲染后端，请调用 Window::SetRenderBackendType()。
    * @param [in] backendType 渲染后端类型
    *       （kNativeGL_BackendType仅在Windows平台且非SDL构建模式下支持，其他情况会回退为CPU绘制；
    *        Windows ARM64即使为Windows平台也不支持GL）
    * @param [in] nMsaaSampleCount MSAA的采样数（仅GPU/GL渲染有效；0表示使用默认值，非法值按0处理）
    * @param [in] bDisableVsync 是否禁用垂直同步（仅GPU/GL渲染有效）
    * @param [in] bEnable true表示启用全局默认配置，false表示关闭全局默认配置
    */
    void SetGlobalRenderBackendType(RenderBackendType backendType,
                                    int32_t nMsaaSampleCount = 0,
                                    bool bDisableVsync = kDefaultDisableVsync,
                                    bool bEnable = true);

    /** 关闭全局的窗口渲染后端默认配置
    * @note 关闭后，新建的窗口完全使用窗口自身的配置（未设置的字段使用内置默认值）；
    *       已经创建的窗口保持当前的渲染方式不变
    */
    void ClearGlobalRenderBackendType();

    /** 是否启用了全局的窗口渲染后端默认配置
    *   （启用后，该配置仅作为窗口未显式设置对应属性时的默认值）
    */
    bool IsGlobalRenderBackendTypeEnabled() const;

    /** 获取全局的渲染后端默认值
    */
    RenderBackendType GetGlobalRenderBackendType() const;

    /** 获取全局的MSAA采样数默认值
    */
    int32_t GetGlobalMsaaSampleCount() const;

    /** 获取全局的垂直同步设置默认值（true表示禁用垂直同步）
    */
    bool IsGlobalDisableVsync() const;

    /** 获取颜色管理器
    */
    ColorManager& Color();

    /** 获取字体管理器
    */
    FontManager& Font();

    /** 获取图片管理器
    */
    ImageManager& Image();

    /** 图片格式解码器
    */
    ImageDecoderFactory& ImageDecoders();

    /** 获取ICON资源管理器
    */
    IconManager& Icon();

    /** 获取Zip管理器
    */
    ZipManager& Zip();

    /** 获取DPI管理器
    */
    DpiManager& Dpi();

    /** 获取定时器管理器
    */
    TimerManager& Timer();

    /** 获取线程管理器
    */
    ThreadManager& Thread();

    /** 多语言支持管理器
    */
    LangManager& Lang();

    /** 光标管理器
    */
    CursorManager& Cursor();

    /** 窗口管理器
    */
    WindowManager& Windows();

    /** 主题管理器
    */
    ThemeManager& Theme();

public:
    /** 根据资源加载方式，返回对应的资源路径
     * @param [in] windowResPath 窗口对应的资源相对目录，比如："controls\\"
     * @param [in] windowXmlPath 窗口对应XML所在的相对目录，比如："controls\\menu\\"
     * @param [in] resPath 资源文件路径，比如："public/button/btn_wnd_gray_min_hovered.png"
     * @param [in] pControl 该资源关联的Control控件接口
     * @param [out] bLocalPath 返回true表示文件为本地路径，返回false表示文件为zip压缩包内路径
     * @param [out] bResPath 返回true表示文件在程序资源路径内，返回false表示文件不在程序资源路径内
     * @return 返回可用的完整的资源路径，如果资源路径不存在，则返回空
               返回有效的路径格式如下：
              （1）如果是使用ZIP压缩包，返回："resources\themes\default\public\button\btn_wnd_gray_min_hovered.png"
              （2）如果未使用ZIP压缩包，返回："<程序所在目录>\resources\themes\default\public\button\btn_wnd_gray_min_hovered.png"
     */
    FilePath GetExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath, const FilePath& resPath);
    FilePath GetExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath,
                                  const FilePath& resPath, const Control* pControl,
                                  bool& bLocalPath, bool& bResPath);

    /** 加载资源失败的回调函数，可以在回调函数中提供新的资源搜索路径，再次尝试查找资源
     * @param [in] pControl 该资源关联的Control控件接口
     * @param [in] resPath 资源文件路径，比如："btn_wnd_gray_min_hovered.png"
     * @param [in,out] windowResPath 窗口对应的资源相对目录，可返回新的路径
     * @param [in,out] windowXmlPath 窗口对应XML所在的相对目录，可返回新的路径     
     * @return true表示已提供新的资源搜索路径，需要再次尝试查找资源，返回false表示不再尝试查找资源
     */
    using ResNotFoundCallback = std::function<bool(const Control* pControl,
                                                   const FilePath& resPath,
                                                   FilePath& windowResPath,
                                                   FilePath& windowXmlPath)>;

    /** 添加一个加载资源失败的回调函数
    * @param [in] callback 回调函数
    * @param [in] callbackId 回调函数的ID，删除回调函数时使用，由调用方确保ID的唯一性
    */
    void AddResNotFoundCallback(ResNotFoundCallback callback, size_t callbackId);

    /** 删除一个加载资源失败的回调函数
    * @param [in] callbackId 待删除回调函数的ID
    */
    void RemoveResNotFoundCallback(size_t callbackId);

public:
    /** CreateBox/CreateBoxWithCache 和 FillBox/FillBoxWithCache 函数的使用说明
     *  假设传入的XML文件的基本结构如下：
     *  <Window>
     *      <VBox bkcolor="white">
     *          <HBox height="30" margin="0,10,0,0">
     *              <Label text="Test"/>
     *          </HBox>
     *      </VBox>
     *  </Window>
     *  1. XML文件的根节点可以是Global、Window或者其他名称：
     *           如果是Global：可以包含与"global.xml"相似的公共资源定义（比如Class等），这些资源是全局有效
     *           如果是Window：可以包含与Window相似的窗口内公共资源定义（比如Class等），这些资源是窗口内有效，Window标签的属性不解析
     *           如果是其他名称，则无特殊逻辑
     *  2. CreateBoxWithCache和FillBoxWithCache：解析后XML文件解析结果会被缓存，适合XML文件被重复调用的场景，可以提高性能（节省XML解析的时间）
     *  3. XML文件的第二级节点（上述XML文件中的Window节点下的节点）：需要是容器，不能是Control
     *  3. CreateBox/CreateBoxWithCache: 解析XML，创建并返回相应的二级容器节点（即XML中Window下的VBox节点）：
     *                                   上述XML文件中，是会创建VBox节点，函数返回的是VBox指针，包含了XML中VBox的属性
     *  4. FillBox/FillBoxWithCache：解析XML文件，解析并创建三级节点，将三级节点（HBox）及子节点填充到函数参数传入的pUserDefinedBox容器中，
     *                               同时将解析二级节点（VBox）节点的属性并设置到pUserDefinedBox容器中
     *                               该函数不会创建二级节点的容器（即上述XML中的VBox节点），函数认为pUserDefinedBox传入这个节点就是对应的VBox节点，由外部创建
     */

    /** 根据 XML 创建一个 Box（创建二级节点对应的容器，返回的是二级节点对应的容器）
     * @param [in] pWindow 关联的窗口, 不允许为nullptr, 因DPI自适应需要对控件的大小等进行DPI缩放
     * @param [in] strXmlPath XML 文件路径
     * @param [in] callback 自定义控件的回调处理函数
     * @return 指定布局模块的对象指针
     */
    Box* CreateBox(Window* pWindow, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** 根据 XML 创建一个 Box（创建二级节点对应的容器，返回的是二级节点对应的容器），XML文件解析结果保存在缓存中，下次调用时不重新解析XML，以改善性能
     * @param [in] pWindow 关联的窗口, 不允许为nullptr, 因DPI自适应需要对控件的大小等进行DPI缩放
     * @param [in] strXmlPath XML 文件路径
     * @param [in] callback 自定义控件的回调处理函数
     * @return 指定布局模块的对象指针
     */
    Box* CreateBoxWithCache(Window* pWindow, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** 根据 XML 解析结果，将三级节点的内容追加到pUserDefinedBox里面，但不会创建二级节点对应的容器，函数认为三级节点对应的容器就是pUserDefinedBox，由外部创建
     *  (注意事项：该函数会跳过XML文件的根节点和一级子节点，直接将三级节点的内容解析后追加到pUserDefinedBox里面，作为其子节点)
     * @param [in] pUserDefinedBox 要填充的 box 指针，不允许为nullptr，并且该控件必须关联窗口
     * @param [in] strXmlPath XML 文件路径
     * @param [in] callback 自定义控件的回调处理函数
     */
    bool FillBox(Box* pUserDefinedBox, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** 根据 XML 解析结果，将三级节点的内容追加到pUserDefinedBox里面，但不会创建二级节点对应的容器，函数认为三级节点对应的容器就是pUserDefinedBox，由外部创建
     *  (注意事项：该函数会跳过XML文件的根节点和一级子节点，直接将三级节点的内容解析后追加到pUserDefinedBox里面，作为其子节点)
     *  XML文件解析结果保存在缓存中，下次调用时不重新解析XML，以改善性能
     * @param [in] pUserDefinedBox 要填充的 box 指针，不允许为nullptr，并且该控件必须关联窗口
     * @param [in] strXmlPath XML 文件路径
     * @param [in] callback 自定义控件的回调处理函数
     */
    bool FillBoxWithCache(Box* pUserDefinedBox, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** 自定义控件创建后的全局回调函数
     * @param [in] strControlName 自定义控件名称
     * @return 返回一个自定义控件的对象指针
     */
    Control* CreateControl(const DString& strControlName);

    /** 添加控件创建函数，用于用户自定义控件的创建
    */
    void AddCreateControlCallback(const CreateControlCallback& pfnCreateControlCallback);

    /** 根据 XML的路径 创建一个 Box（创建二级节点对应的容器，返回的是二级节点对应的容器），用于生成XML效果的预览
     * @param [in] pWindow 关联的窗口, 不允许为nullptr, 因DPI自适应需要对控件的大小等进行DPI缩放
     * @param [in] xmlFilePath XML 文件路径
     * @param [in] xmlPreviewAttributes 解析XML文件时，新增加的窗口共享属性和全局属性
     * @return 指定布局模块的对象指针
     */
    Box* CreateBoxForXmlPreview(Window* pWindow, const FilePath& xmlFilePath, XmlPreviewAttributes& xmlPreviewAttributes);

    /** 根据 XML的数据 创建一个 Box（创建二级节点对应的容器，返回的是二级节点对应的容器），用于生成XML效果的预览
     * @param [in] pWindow 关联的窗口, 不允许为nullptr, 因DPI自适应需要对控件的大小等进行DPI缩放
     * @param [in] xmlFileData XML文件数据，如果为空则使用xmlFilePath
     * @param [in] xmlPreviewAttributes 解析XML文件时，新增加的窗口共享属性和全局属性
     * @param [in] xmlFilePath 当xmlFileData不为空时为可选参数，提供XML文件路径，当XML数据中含有Include标签时会按XML路径查找被包含的XML文件
     * @return 指定布局模块的对象指针
     */
    Box* CreateBoxForXmlPreview(Window* pWindow,
                                const std::vector<unsigned char>& xmlFileData,
                                XmlPreviewAttributes& xmlPreviewAttributes,
                                const FilePath& xmlFilePath = FilePath());

    /** 获取最近一次调用 CreateBoxForXmlPreview 失败时的错误信息
     *  错误信息中包含XML文件路径、行号、列号和失败原因，解析成功时为空字符串
     */
    const DString& GetLastXmlPreviewError() const;

public:
    /** 判断当前是否在UI线程
    */
    bool IsInUIThread() const;

    /** 如果该函数不是在UI线程中调用的，进行断言报错
    */
    void AssertUIThread() const;

    /** 添加一个退出时执行的函数
    */
    void AddAtExitFunction(std::function<void()> atExitFunction);

public:
    /** 设置是否开启控件动画（比如淡入淡出等动画）
    * @param [in] bEnable true表示开启控件动画，false表示不开启控件动画
    */
    void SetAnimationEnabled(bool bEnable);

    /** 获取是否开启控件动画（比如淡入淡出等动画）
    */
    bool IsAnimationEnabled() const;

public:
    /** 添加别名：<Alias name="bk_menuitem_hovered" value="bg_menu_item_hovered"/>
    *   为了兼容旧版本程序，避免改名后导致旧版本程序无法运行
    * @param [in] name 名字
    * @param [in] value 别名的实际取值
    */
    void AddAlias(const DString& name, const DString& value);

    /** 删除别名
    * @param [in] name 名字
    */
    void RemoveAlias(const DString& name);

    /** 判断一个名字是否有别名
    * @param [in] name 名字
    */
    bool HasAliasValue(const DString& name) const;

    /** 获取别名对应的值
    * @param [in] name 名字
    */
    DString GetAliasValue(const DString& name) const;

    /** 清除所有别名
    */
    void ClearAlias();

public:
    /** 添加变量: <Var name="SIZE_SCROLLBAR_WIDTH" value="12"/>
    * @param [in] name 变量名称
    * @param [in] value 变量对应的取值
    */
    void AddVar(const DString& name, const DString& value);

    /** 删除变量
    * @param [in] name 变量名称
    */
    void RemoveVar(const DString& name);

    /** 获取变量定义的值
    * @param [in] name 变量名称
    * @return 返回变量的取值，如果不包含变量则返回空
    */
    DString GetVarValue(const DString& name) const;

    /** 清除所有变量定义
    */
    void ClearVars();

    /** 函数功能：如果varValue中有Var定义的变量，替换为对应的值
     *   用法举例：假设在globle.xml中增加一行变量定义：<Var name="SIZE_ICON_SMALL" value="16"/>
     *   属性字符串中可以这样使用这个变量：width='${SIZE_ICON_SMALL}'
     *   使用该函数展开后，变量的取值变成了：width='16'
     * @param [in,out] varValue 需要展开变量的字符串
     * @return 返回varValue
     */
    DString& ExpandVarStrings(DString& varValue) const;

    /** 函数功能：如果varValue中有Var定义的变量，替换为对应的值（功能同上）
    */
    DString GetExpandVarStrings(const DString& varValue) const;

public:
    /** 清除主题相关的缓存（切换主题后，立即生效）
    */
    void ClearThemeCache();

private:
    /** 加载全局资源
    * @param [in] resParam 资源相关的参数，根据资源类型不同，有以下可选项
    *                      1. 本地文件的形式，所有资源都已本地文件的形式存在
    *                         使用 LocalFilesResParam 类型作为参数
    *                      2. 资源文件打包为zip压缩包，然后以本地文件的形式存在
    *                         使用 ZipFileResParam 类型作为参数
    *                      3. 资源文件打包为zip压缩包，然后放在exe/dll的资源文件中
    *                         使用 ResZipFileResParam 类型作为参数
    */
    bool LoadGlobalResource(const ResourceParam& resParam);

    /** 加载一个语言文件
    * @param [in] languagePath 语言文件所在目录
    * @param [in] languageFileName 语言文件名（不含路径）
    */
    bool LoadLanguageFile(const FilePath& languagePath, const DString& languageFileName);

    /** 根据系统语言，获取默认的语言文件名
    */
    DString GetDefaultLanguageFileName() const;

    /** 获取系统语言字符串
    * @return 返回系统语言字符串，示例：如"zh_CN"、"en_US"等
    */
    DString GetSystemLanguage() const;

    /** 从缓存中删除所有图片
     */
    void RemoveAllImages();

private:
    /** 资源加载失败的回调函数相关数据
    */
    struct ResNotFoundCallbackData
    {
        ResNotFoundCallback m_callback;
        size_t m_callbackId;
    };
    std::vector<ResNotFoundCallbackData> m_resNotFoundCallbacks;

    /** 渲染引擎管理接口
    */
    std::unique_ptr<IRenderFactory> m_renderFactory;

    /** 平台相关数据（可选参数，如不填写则使用默认值：nullptr）
    *   Windows平台：是资源所在模块句柄（HMODULE），如果为nullptr，则使用所在exe的句柄（可选参数）
    */
    void* m_platformData;

    /** 资源根目录（使用本地文件时为绝对路径，使用zip时为相对路）
    */
    FilePath m_resourceRootPath;

    /** 全局字体文件路径（绝对路径）
    */
    FilePath m_fontFilePath;

    /** 全局语言文件路径（绝对路径）
    */
    FilePath m_languagePath;

    /** 全局语言文件名（不含路径）
    */
    DString m_languageFileName;
    
    /** 窗口构建管理接口，KEY是XML文件路径，VALUE是窗口构建管理接口（已经解析后的XML，可避免重复解析）
    */
    std::unordered_map<FilePath, std::unique_ptr<WindowBuilder>> m_builderMap;

    /** 控件创建函数，用于用户自定义控件的创建
    */
    std::vector<CreateControlCallback> m_pfnCreateControlCallbackList;

    /** 最近一次XML预览解析失败的错误信息（为空字符串表示最近一次解析成功）
    */
    DString m_lastXmlPreviewError;

    /** 每个Class的名称(KEY)和属性列表(VALUE)（比如global.xml中定义的Class）
    */
    std::unordered_map<DString, DString> m_globalClass;

    /** 主线程ID
    */
    std::thread::id m_dwUiThreadId;

    /** 颜色管理器
    */
    std::unique_ptr<ColorManager> m_pColorManager;

    /** 字体管理器
    */
    FontManager m_fontManager;

    /** 图片管理器
    */
    ImageManager m_imageManager;

    /** 图片格式解码器
    */
    ImageDecoderFactory m_imageDecoderFactory;

    /** ZIP压缩包管理器
    */
    ZipManager m_zipManager;

    /** DPI管理器
    */
    DpiManager m_dpiManager;

    /** 定时器管理器
    */
    TimerManager m_timerManager;

    /** 线程管理器
    */
    ThreadManager m_threadManager;

    /** 多语言管理器
    */
    LangManager m_langManager;

    /** ICON资源管理器
    */
    IconManager m_iconManager;

    /** 光标管理器
    */
    CursorManager m_cursorManager;

    /** 窗口管理器
    */
    WindowManager m_windowManager;

    /** 主题管理器
    */
    ThemeManager m_themeManager;

    /** 退出时要执行的函数
    */
    std::vector<std::function<void()>> m_atExitFunctions;

    /** 库内部使用的线程池
    */
    std::vector <std::shared_ptr<FrameworkThread>> m_threadList;

    /** 图片解码线程的数量（取值范围：kMinImageDecodeThreadCount ~ kMaxImageDecodeThreadCount）
    */
    int32_t m_nImageDecodeThreadCount = kMinImageDecodeThreadCount;

    /** 图片解码线程的轮询索引（用于均衡分配解码任务）
    */
    uint32_t m_nImageDecodeThreadIndex = 0;

    /** 图片加载限制（防止图片解压炸弹）
    */
    ImageLoadLimits m_imageLoadLimits;

    /** 别名管理
    */
    std::unordered_map<DString, DString> m_aliasMap;

    /** 变量管理（用于解析配置文件，比如global.xml等）
    */
    std::unordered_map<DString, DString> m_defineMap;

    /** 是否启用全局的窗口渲染后端默认配置
    */
    bool m_bGlobalRenderBackendEnabled;

    /** 全局的渲染后端默认值（窗口未显式设置render_backend_type时生效）
    */
    RenderBackendType m_globalRenderBackendType;

    /** 全局的MSAA采样数默认值（仅GPU/GL渲染有效；窗口未设置msaa时生效）
    */
    int32_t m_globalMsaaSampleCount;

    /** 全局是否禁用垂直同步的默认值（仅GPU/GL渲染有效；窗口未设置vsync时生效）
    */
    bool m_bGlobalDisableVsync;

    /** 是否开启控件动画（比如淡入淡出等动画）
    */
    bool m_bAnimationEnabled;

    /** 是否已经初始化
    */
    bool m_bStartup;
};

} // namespace ui

#endif // UI_CORE_GLOBALMANAGER_H_
