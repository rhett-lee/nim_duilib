# JPEG XL（JXL）图片格式支持方案

> 本文档为调研与方案设计文档，未涉及代码修改。
> 调研时间：2026-12-10

## 结论

nim_duilib 的图片框架本身是插件式的，增加 JXL 不需要改动上层控件，只需要新增“解码器 + 图片对象”两层实现并注册到工厂。真正的成本在依赖：Windows 没有可靠的系统级 JXL 解码（WIC 需要用户在商店安装扩展，Linux 也没有统一编解码器），Skia 也不带 JXL，因此必须引入 **libjxl**。

推荐方案：**内嵌 libjxl 源码、仅构建解码器、静态链接**，通过 `DUILIB_IMAGE_SUPPORT_JXL` 编译开关控制，默认关闭，按需开启。

---

## 一、现有架构的可扩展点

图片加载链路是：扩展名/文件签名 → `ImageDecoderFactory` → `IImageDecoder` → `IImage`（位图/动画/SVG）→ `IBitmap`。

| 位置 | 作用 |
|---|---|
| `duilib/Image/ImageDecoder.h`（`IImageDecoder`） | `CanDecode(path)`、`CanDecode(data,len)`、`LoadImageData()` 接口 |
| `duilib/Image/ImageDecoderFactory.cpp` | 先按后缀匹配，再按文件签名兜底；`m_bAsyncDecode` 控制是否走工作线程解码 |
| `duilib/Core/GlobalManager.cpp` | 所有解码器集中注册的位置 |
| `duilib/Image/ImageDecoder_WEBP.cpp` + `Image_WEBP.cpp` | 最接近 JXL 的参考实现：单帧/多帧、异步解码、降采样、图片炸弹防护 |
| `duilib/duilib_config.h` | 格式开关的宏定义位置（JPEG/PAG 已有先例） |

所以新增 JXL 的代码结构与 WEBP 基本一致。

---

## 二、JPEG XL 调研结果

| 调研项 | 结论 |
|---|---|
| 系统支持 | Windows WIC 默认不带 JXL，需要“JPEG XL Image Extension”；Linux 需装 libjxl；跨平台不可依赖系统编解码器 |
| 推荐库 | libjxl，当前稳定版 **0.13.0**（2026-11）；0.11.x 有已修复 CVE，不建议使用旧版 |
| 许可证 | BSD-3-Clause，可静态链接、可商用 |
| 依赖 | 解码必需 Highway（SIMD 调度）；Brotli 仅在 JPEG 重建/box 解压时使用；色彩管理可用内置 skcms，无需 lcms2 |
| 解码输出 | 固定 RGBA 顺序、`JXL_TYPE_UINT8` 输出；支持灰度/RGB/Alpha/动画/方向元数据/广色域 |
| 关键限制 | 没有解码阶段降采样 API；动画帧数不在文件头中，必须遍历解码才能得到 |

### 解码 API 事件流

```text
JxlDecoderCreate
JxlDecoderSubscribeEvents(BASIC_INFO | COLOR_ENCODING | FRAME | NEED_IMAGE_OUT_BUFFER | FULL_IMAGE)
JxlDecoderSetInput(文件数据)
循环 JxlDecoderProcessInput：
  JXL_DEC_BASIC_INFO           -> 取 xsize/ysize/alpha_bits/alpha_premultiplied/have_animation
  JXL_DEC_COLOR_ENCODING       -> JxlDecoderSetPreferredColorProfile(sRGB) 保证颜色正确
  JXL_DEC_FRAME                -> JxlDecoderGetFrameHeader 取 duration
  JXL_DEC_NEED_IMAGE_OUT_BUFFER -> JxlDecoderSetImageOutBuffer(RGBA8888, xsize*ysize*4)
  JXL_DEC_FULL_IMAGE           -> 一帧像素可用了
```

### 与现框架对接时必须处理的差异

1. **通道顺序**：libjxl 只输出 RGBA，而 `Bitmap_Skia` 使用 `kN32_SkColorType`（Windows 为 BGRA）。Windows 下解码后需就地交换 R/B（WEBP 用 `MODE_bgrA` 规避了这个问题）。
2. **Alpha 预乘**：`IBitmap::Init` 默认按 `AlphaType::kPremul` 处理。libjxl 默认“原样输出”，若 `alpha_premultiplied == JXL_FALSE`，需要在同一个像素循环里自行预乘，否则半透明区域颜色会错。
3. **色彩管理**：不设置输出 profile 时，广色域图会按原色彩空间输出。需启用 CMS（内置 skcms 即可）并在 `COLOR_ENCODING` 事件后请求 sRGB 输出。
4. **方向**：默认会自动应用 EXIF Orientation，无需额外处理。
5. **降采样**：JPEG/WebP 能在解码时直接缩小，JXL 当前解码 API 没有对应接口，只能全尺寸解码后交给 Skia 缩放。这是内存和耗时上的劣势，需要在文档中说明。
6. **动画帧数**：`JxlBasicInfo` 只有 `have_animation`，没有帧数。动画 JXL 必须在加载阶段完整遍历一遍帧才能得到 `GetFrameCount()`，无法像 WEBP 那样只读 demux 头。
7. **动画时长**：`JxlFrameHeader.duration` 单位是 tick，由动画头的 tps 决定；解码 API 未暴露 tps。`cjxl` 生成的文件通常为 1000 tps（可当毫秒用），第三方编码器需自行归一化。
8. **HDR**：请求 `UINT8` 输出会得到 SDR 结果；真正的 HDR/浮点显示需要 `UINT16/FLOAT` + 色调映射，建议一期不做。

以上第 6、7 点决定了动画支持应放在第二阶段。

---

## 三、推荐方案 A：内嵌源码 + 仅解码静态库

### 3.1 依赖与构建

目录布局：

```text
duilib/third_party/libjxl/
├── CMakeLists.txt          # duilib 包装：设置选项 + add_subdirectory(upstream)
├── upstream/               # libjxl 上游源码（保持原样，便于升级）
│   ├── lib/
│   ├── third_party/highway/
│   ├── third_party/brotli/
│   ├── third_party/skcms/
│   └── ...
├── libjxl.vcxproj          # 可选：MSVC 工程方式
└── LICENSE
```

包装 CMake 要点：

```cmake
# 只解码、静态、最小依赖
set(BUILD_SHARED_LIBS OFF)            # 用普通变量，避免污染全局缓存
set(BUILD_TESTING OFF)
set(JPEGXL_ENABLE_TOOLS OFF)
set(JPEGXL_ENABLE_DEVTOOLS OFF)
set(JPEGXL_ENABLE_VIEWERS OFF)
set(JPEGXL_ENABLE_EXAMPLES OFF)
set(JPEGXL_ENABLE_BENCHMARK OFF)
set(JPEGXL_ENABLE_MANPAGES OFF)
set(JPEGXL_ENABLE_DOXYGEN OFF)
set(JPEGXL_ENABLE_PLUGINS OFF)
set(JPEGXL_ENABLE_SJPEG OFF)
set(JPEGXL_ENABLE_OPENEXR OFF)
set(JPEGXL_ENABLE_TRANSCODE_JPEG OFF) # 裁剪 JPEG 重建
set(JPEGXL_ENABLE_BOXES OFF)          # 配合上一项可去掉 Brotli 依赖
set(JPEGXL_ENABLE_SKCMS ON)           # 色彩管理用内置 skcms
set(JPEGXL_WARNINGS_AS_ERRORS OFF)
set(JPEGXL_ENABLE_HWY_AVX3 OFF)       # 关闭 AVX-512 等多目标，降低编译时间和体积
add_subdirectory(upstream libjxl_build)
```

链接目标：

- `jxl_dec`：仅解码器（不安装，但 `add_subdirectory` 方式可直接链接）
- `jxl_threads`：并行 runner
- 使用方定义 `JXL_STATIC_DEFINE`，避免 Windows 下的 dllimport 修饰

接入点：

- 根 `CMakeLists.txt` 增加 `add_subdirectory(duilib/third_party/libjxl)`
- `cmake/duilib_common.cmake` 的 `DUILIB_LIBS` 增加 `duilib-jxl`（或 `jxl_dec jxl_threads`）
- MSVC 运行时库需与主工程一致（沿用 `DUILIB_MD` 的 `/MD` 或 `/MT` 设置，参考 libwebp 的包装方式）
- 关闭第三方告警：项目要求自有代码零告警，JXL 这类第三方代码可定向屏蔽

### 3.2 代码改动清单

| 文件 | 改动 |
|---|---|
| `duilib/Image/ImageDecoder_JXL.h/.cpp` | 新增：格式名 `JXL`，后缀 `JXL`，签名用 `JxlSignatureCheck`（裸码流 `FF 0A` / 容器 12 字节签名） |
| `duilib/Image/Image_JXL.h/.cpp` | 新增：实现 `IBitmapImage` 或 `IAnimationImage`，参考 `Image_WEBP` 的异步/头解析结构 |
| `duilib/duilib_config.h` | 增加 `DUILIB_JXL` → `DUILIB_IMAGE_SUPPORT_JXL` |
| `duilib/Core/GlobalManager.cpp` | `#ifdef DUILIB_IMAGE_SUPPORT_JXL` 注册 `ImageDecoder_JXL` |
| `duilib/CMakeLists.txt`、根 `CMakeLists.txt` | 编译/链接 |
| `duilib/duilib.vcxproj(.filters)` | 加入新文件（参考 JPEG 条目） |
| `msvc/PropertySheets/DuilibSettings.props` | 增加 `DUILIB_JXL` 开关（可选，保持与 `DUILIB_JPEG_TURBO` 一致） |
| `build/pack.py` | SDK 头文件清单加入 `ImageDecoder_JXL.h`、`Image_JXL.h` |
| `licenses/` | 增加 `libjxl.LICENSE.txt`、`highway.LICENSE.txt`、`brotli.LICENSE.txt`、`skcms.LICENSE.txt` |
| `docs/Release.md`、`Release.en.md`、`Summary*.md` | 更新支持的图片格式列表 |

### 3.3 解码实现要点

单帧图片：

1. 加载阶段只读文件头，`JxlDecoderSizeHintBasicInfo()` 判断是否够用；取宽高、`alpha_bits`、`have_animation`。
2. 若为非动画且开启异步，则只记录文件路径，像素解码交给工作线程（与 WEBP 的 `LoadImageInfoFromFileHeader` 一致）。
3. 工作线程中全量解码到 `xsize*ysize*4` 缓冲；同一循环完成：
   - `alpha_premultiplied == false` 时做预乘；
   - Windows 下交换 R/B。
4. 把结果交给 `pBitmap->Init(w, h, buf, scale)`，缩放由 Skia 完成。

安全检查必须前置：

- 解码前用 `CheckImageSizeLimit()`（`duilib/Image/ImageLoadLimit.h`）校验宽高；
- 动画遍历过程中按 `m_nMaxFrames` 提前中止；
- 文件大小限制已由 `ImageDecoderFactory` 统一处理。

动画图片（第二阶段）：

- 加载阶段读完整文件；
- 用事件循环先遍历所有帧，记录帧数、每帧 `duration`，按总像素限制决定是否全部缓存；
- `GetFrameCount()` 在加载完成时即可返回；
- 帧像素可全部缓存（内存换 CPU），或在第二次遍历中惰性解码（CPU 换内存），需在实现时二选一并记录文档。

---

## 四、备选方案对比

| 方案 | 优点 | 缺点 | 结论 |
|---|---|---|---|
| A. 内嵌源码 + 仅解码静态库 | 与现有 zlib/png/webp 一致；无 DLL；ABI/运行库完全匹配 | 仓库体积和编译时间增加；需处理第三方告警 | **推荐** |
| B. 预编译静态库（类似 libjpeg-turbo） | 构建快；接入简单 | 需维护 x86/x64/arm64 × Debug/Release × /MT//MD 多套；升级和安全修复要重新出库 | 备用 |
| C. 动态库 libjxl.dll + 导入库 | 构建最轻；升级方便 | 需要随包分发 DLL；SDK 交付与版本管理更复杂 | 不优先 |
| D. 依赖 Windows WIC / 系统扩展 | 零依赖 | 需要用户装商店扩展，Linux 不可用，行为不可控 | 否决 |

---

## 五、实施阶段

1. **P0 依赖与构建**：引入 libjxl 源码与包装 CMake，跑通 `jxl_dec` 静态编译（Windows MSVC 与 MinGW、Linux 各验证一次）。
2. **P1 单帧解码**：实现 `ImageDecoder_JXL`、`Image_JXL`，支持静态图、Alpha、色彩管理、异步解码、加载限制；注册解码器。
3. **P2 动画解码**：处理帧数遍历、帧时长、循环次数、内存上限。
4. **P3 工程化**：vcxproj/属性表、SDK 头文件与许可证打包、文档、单元测试与示例资源。

---

## 六、风险与验收

| 风险 | 应对 |
|---|---|
| 编译时间/体积明显增加 | 关闭 AVX-512/RVV/SVE 等多目标；仅链接 `jxl_dec` |
| MSVC `/MT` 与 `/MD` 混用 | 源码内嵌编译，跟随 `DUILIB_MD` 统一设置 |
| MinGW 兼容性 | Highway 对 MinGW 有支持，但需在 CI 中实测；预编译方案可作退路 |
| 动画加载内存峰值 | 强制总像素/帧数上限，超限拒绝加载并输出日志 |
| 安全漏洞 | 固定使用 0.13.x 并记录升级路径；解码前做尺寸校验 |
| 色彩/通道错误 | 用带 Alpha、灰度、广色域、非 1000 tps 动画的样本做像素级对比测试 |

验收建议：在 `tests/` 增加 JXL 解码用例，覆盖裸码流与容器两种签名、静态/动画、预乘/非预乘 Alpha、超大尺寸拒绝、截断文件、中文路径，并与 PNG 参考图做像素比较。

---

## 参考资料

- [libjxl Decoder API](https://libjxl.readthedocs.io/en/stable/api_decoder.html)
- [libjxl 0.13.0 / 新闻](https://jpegxl.com/news/)
- [libjxl CHANGELOG（0.12.0 / 0.11.2）](https://files.esselfe.ca/doc/libjxl/CHANGELOG.md)
- [libjxl third_party CMakeLists（依赖与 skcms/lcms 选项）](https://gitlab.com/wg1/jpeg-xl/-/raw/main/third_party/CMakeLists.txt)
- [libjxl jxl.cmake（jxl_dec 目标与 brotli 依赖条件）](https://gitlab.com/wg1/jpeg-xl/-/raw/main/lib/jxl.cmake)
- [vcpkg libjxl（依赖 brotli/highway/lcms）](https://vcpkg.io/en/package/libjxl.html)
