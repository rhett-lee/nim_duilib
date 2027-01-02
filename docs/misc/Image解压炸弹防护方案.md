# 图片解压炸弹防护方案

> 状态：已实施（2026-12-09）
> 适用版本：nim_duilib（SDL3 + Skia 渲染架构）
> 更新日期：2026-12-09

## 1. 背景

图片解压炸弹（decompression bomb）指**压缩文件很小、解码后像素内存极大**的图片。例如一张 20KB 的 PNG 可以声明 50000×50000 的尺寸，解码为 RGBA 需要约 10GB 内存，足以让进程直接崩溃。

当前仓库对图片尺寸只有"宽高必须大于 0、且不超过 `INT32_MAX`"的检查，**没有像素总数、单边尺寸、动画帧数、文件大小的上限**，因此恶意或异常图片可以耗尽内存。

## 2. 风险排序（解码库与放大能力）

| 格式 | 解码实现 | 风险 | 说明 |
| :--- | :--- | :--- | :--- |
| PNG / APNG | 内置 libpng（`duilib/Image/Image_PNG.cpp`） | 高 | libpng 默认允许百万级宽高；APNG 还有帧数问题 |
| GIF | giflib，`DGifSlurp` 一次解全部帧（`duilib/Image/FrameSequence_gif.cpp`） | 高 | 65535×65535 是合法 GIF；帧数可上万 |
| WEBP | libwebp decode / demux（`duilib/Image/Image_WEBP.cpp`） | 高 | 单帧最大 16383²，动画多帧叠加 |
| JPEG | TurboJPEG（`duilib/Image/Image_JPEG.cpp`） | 中高 | 65535×65535 合法；渐进式 JPEG 的 CPU 消耗也高 |
| BMP / 其他 | stb_image / cximage（`duilib/Image/ImageDecoderUtil.cpp`） | 中 | 同步路径直接 `stbi_load`，stb 内部上限为 2²⁴ |
| SVG | Skia SVG / nanosvg（`duilib/Image/ImageDecoder_SVG.cpp`） | 中 | 矢量格式，风险在"请求光栅化尺寸"过大 |
| ICO | cximage（`duilib/Image/ImageDecoder_ICO.cpp`） | 低 | 单帧尺寸由 1 字节表示（≤256），但目录项数量可异常 |

## 3. 现状：已有防线与缺口

已有防线：

- `ImageManager::LoadImageData` 对本地大文件（>128KB）只读取 4KB 文件头，不整文件读入；
- 通用解码器的异步路径先用 `stbi_info` 解析宽高（`ImageDecoder_Common::LoadImageDataAsync`），并检查了 `INT32_MAX`；
- CEF / WebView2 的 `width * height * 4` 已改为 `size_t` 运算，避免 32 位溢出。

缺口：

1. 没有任何像素总数 / 单边尺寸上限，解析出宽高后直接进入解码；
2. 同步路径（`m_bAsyncDecode == false`）没有 `stbi_info` 预检查；
3. PNG / JPEG / GIF / WEBP / ICO / SVG 各自独立解码，**没有统一的准入检查点**；
4. GIF 使用 `DGifSlurp` 一次性解码全部帧，帧数没有上限；
5. SVG 的光栅化目标尺寸来自控件尺寸 / DPI，没有钳制。

## 4. 推荐方案：统一策略 + 各格式前置校验

### 4.1 统一的限制结构

新增 `ImageLoadLimits`（建议放在 `duilib/Image/`，由 `GlobalManager` 持有）：

```cpp
struct ImageLoadLimits {
    uint32_t m_nMaxWidth      = 16384;          // 单边上限
    uint32_t m_nMaxHeight     = 16384;
    uint64_t m_nMaxPixels     = 32ull << 20;    // 单帧 32MP ≈ RGBA 128MB
    uint64_t m_nMaxTotalPixels = 256ull << 20;  // 所有帧合计 256MP ≈ RGBA 1GB
    uint32_t m_nMaxFrames     = 512;            // 动画帧数上限
    uint64_t m_nMaxFileSize   = 128ull << 20;   // 128MB（本地文件）
};
```

配套一个纯函数检查器（便于单元测试）：

```cpp
// 采用 uint64_t 计算，避免 width * height 在 32 位下溢出
bool CheckImageSizeLimit(const ImageLoadLimits& limits,
                         uint32_t nWidth, uint32_t nHeight, uint32_t nFrameCount,
                         const FilePath& imagePath,
                         const DString& formatName);
```

检查失败时的行为：**输出日志 + 返回 nullptr**，不要 `ASSERT`——恶意文件不应导致 Debug 版崩溃。

### 4.2 各格式的校验时机

所有检查都必须发生在**分配像素内存之前**：

| 格式 | 落点 | 做法 |
| :--- | :--- | :--- |
| PNG / APNG | `Image_PNG::LoadImageFile` 读取 IHDR 后 | 先解析 IHDR 做显式检查（保证输出统一日志），并设置 `png_set_user_limits(png, maxW, maxH)`；`png_set_chunk_malloc_max()` 取 `min(maxFileSize, 8MB)`；再校验单帧像素、总像素与帧数 |
| JPEG | `tjDecompressHeader3` 之后、`tjDecompress2` 之前 | 用文件头中的宽高执行同一检查 |
| GIF | `DGifOpen` 后先 `DGifGetScreenDesc` | 检查画布尺寸；随后预扫描记录类型统计帧数（不解码像素），超过上限直接拒绝 |
| WEBP | 静态图用 `WebPGetInfo`；动画用 `WebPDemux` 的 `WEBP_FF_CANVAS_WIDTH/HEIGHT`、`WEBP_FF_FRAME_COUNT` | 在 `WebPAnimDecoderNew` 之前检查 |
| ICO | `ImageDecoder_ICO` 解析目录项后 | 限制目录项数量与累计尺寸；内嵌 PNG 走 PNG 检查 |
| SVG | 取到 intrinsic size 后；`GetBitmap(szImageSize)` 光栅化前 | 钳制 intrinsic 尺寸与请求尺寸（单边、像素数），超限时按比例缩小而不是拒绝 |
| BMP / 通用 | `ImageDecoder_Common` 的同步与异步两条路径 | 先 `stbi_info` 预检查再 `stbi_load`；或将检查统一放到 `ImageDecoderUtil::LoadImageFromMemory` 入口 |
| 文件本身 | `ImageManager::LoadImageData` 读取前 | 本地文件 `GetFileSize() > maxFileSize` 直接拒绝；Zip 资源解压后同样校验 |

### 4.3 配置入口

在 `GlobalManager` 增加配置接口（与 `SetImageDecodeThreadCount` 的风格保持一致）：

```cpp
void SetImageLoadLimits(const ImageLoadLimits& limits);
const ImageLoadLimits& GetImageLoadLimits() const;
```

`ImageManager` 组装 `ImageDecodeParam` 时把限制传入，解码器不直接依赖单例，保证多线程解码安全。宿主程序可按业务需要放宽（例如允许 100MP 的扫描件），默认值偏保守。

### 4.4 日志与可观测性

拒绝加载时输出明确日志（路径、格式、实际宽高 / 帧数、命中的限制），例如：

```
[image] 拒绝加载：xxx.png（PNG 50000x50000，超过像素上限 33554432）
```

不要静默返回 nullptr，否则线上很难定位"图片为什么不显示"。

## 5. 测试方案

在 `tests/` 增加纯逻辑用例，不依赖真实图片：

- 构造 PNG IHDR、GIF 逻辑屏幕描述、JPEG SOF0、WEBP VP8X 的最小文件头，验证超限被拒绝；
- 边界值：等于上限通过、上限 +1 拒绝；
- 32 位溢出用例：65535×65535 必须按像素上限拒绝，而不是溢出后放行。

## 6. 实施顺序

1. 新增 `ImageLoadLimits`、检查器与 `GlobalManager` 接口（此步不改变现有行为）；
2. 接入 PNG / JPEG / GIF / WEBP 四个高危解码器；
3. 接入通用解码器（BMP 等）、ICO，并完成 SVG 的尺寸钳制；
4. 补充单元测试与使用说明。

## 7. 注意事项

- **不要只在 `ImageManager` 按文件大小拦截**：压缩比可达 1000:1 以上，20KB 文件同样能撑爆内存；
- 不要只改单一格式：PNG 只是最常见的入口；
- 所有尺寸相乘必须使用 `uint64_t`，避免 32 位截断后绕过检查；
- 解码失败属于"图片不可用"，应保持界面可用（显示占位或空白），不要把错误升级为程序崩溃。

## 8. 默认阈值一览

| 参数 | 默认值 | 说明 |
| :--- | :--- | :--- |
| 单边最大尺寸 | 16384 | 宽、高分别限制 |
| 单帧最大像素数 | 32MP（33554432） | RGBA 约 128MB |
| 所有帧合计像素数 | 256MP（268435456） | 宽 × 高 × 帧数，RGBA 约 1GB |
| 最大动画帧数 | 512 | GIF / APNG / WEBP 动画 |
| 最大文件大小 | 128MB | 本地图片文件；Zip 资源解压后同样校验 |

## 9. 实施结果（2026-12-09）

按第 6 节的实施顺序完成，构建与测试均通过（x64 Debug，静态库模式）。

### 9.1 新增文件

- `duilib/Image/ImageLoadLimit.h` / `.cpp`：`ImageLoadLimits` 结构，以及
  `CheckImageSizeLimit`、`CheckImageFileSizeLimit`、`ScaleImageSizeToLimit` 三个纯函数。
- `tests/test_image_load_limit.cpp`：纯逻辑单元测试，已在 `tests/CMakeLists.txt`
  注册为 `test_image_load_limit`（CTest 名称 `image_load_limit`）。

### 9.2 配置与统一入口

- `GlobalManager` 新增 `SetImageLoadLimits` / `GetImageLoadLimits`，内部成员
  `m_imageLoadLimits`；默认值即第 8 节的阈值。
- `ImageDecodeParam` 新增 `m_loadLimits`，由 `ImageManager::LoadImageData` 在组装参数时
  从 `GlobalManager` 读取，解码器不直接依赖单例，保证多线程解码安全；其余直接构造
  `ImageDecodeParam` 的调用点（光标、托盘图标、BitmapControl、RichText、窗口图标、WebView2、
  ApiWrapper）也已同步赋值，确保全局配置对所有图片加载路径生效。
- `ImageDecodeParam` 新增 `m_bLoadLimitExceeded`，解码器因超限拒绝时置位；
  `ImageManager` 与 `ImageDecoderFactory::DecodeImageData` 据此跳过“加载失败”断言，
  避免恶意图片在 Debug 版触发断言。
- `CheckImageSizeLimit` 同时校验单帧像素与“单帧像素 × 帧数”的总量（用除法比较避免溢出），
  防止“每帧未超限但帧数过多”导致的总内存耗尽。
- `ImageDecoderFactory::LoadImageData` 在尝试任何解码器之前统一检查文件大小：
  内存数据按 `m_pFileData->size()`，文件路径按 `FilePath::GetFileSize()`
  （Zip 资源解压后的数据同样适用）。

### 9.3 各格式接入点

| 格式 | 实施位置 | 说明 |
| :--- | :--- | :--- |
| PNG / APNG | `Image_PNG.cpp` 的 `load_apng_image_info`（内存/文件两个重载）与 `LoadImageFile` | 交给 libpng 前先解析 IHDR 显式检查并输出统一日志；解析前调用 `png_set_user_limits` 与 `png_set_chunk_malloc_max`（单块上限取 `min(maxFileSize, 8MB)`）；解析出 IHDR 后再统一校验像素总数、总像素与帧数 |
| JPEG | `Image_JPEG::LoadImageFile` | 异步路径在 `GetImageSizeFromHeader` 后、同步路径在 `tjDecompressHeader3` 后检查宽高 |
| GIF | `Image_GIF::LoadImageFile` | `DGifOpen` 后先检查画布尺寸；再用独立句柄预扫描帧数（`DGifGetImageHeader` + `DGifGetCode/CodeNext` 跳过像素），在 `DGifSlurp` 前拒绝超限文件 |
| WEBP | `Image_WEBP::LoadImageFile` 与 `LoadImageInfoFromFileHeader` | 在 `WebPAnimDecoderNew` 分配画布内存之前，用 `WebPDemux` 读取画布宽高与帧数并检查；异步文件头路径超限时直接拒绝，不再回退读取完整文件 |
| ICO | `ImageDecoder_ICO.cpp` | 异步解码在解析目录项后检查；同步路径先读入文件数据并用目录信息预检查（文件路径分支不再先解码全部帧），加载后再复查目录项数量与尺寸 |
| SVG | `ImageDecoder_SVG.cpp` | `LoadSvgImage` 后钳制 intrinsic 尺寸，`SvgImageImpl::GetBitmap` 在光栅化前钳制请求尺寸，超限时按比例缩小而不是拒绝 |
| BMP / 通用 | `ImageDecoder_Common.cpp` | 同步与异步两条路径均先用 `stbi_info` 预检查，加载后再复查一次 |

### 9.4 与方案的差异

- PNG 在交给 libpng 之前先解析 IHDR 显式检查尺寸，因此尺寸超限同样会输出统一拒绝日志；
  `png_set_user_limits` 仅作为 libpng 内部的第二道防线。`png_set_chunk_malloc_max` 取
  `min(maxFileSize, 8MB)`，不放宽 libpng 默认的附属块保护。
- ICO 的单项尺寸天然不超过 256，因此实际风险主要是目录项数量；目录项数量按
  `m_nMaxFrames` 统一限制。同步路径的文件路径分支改为先读入文件数据、解析目录信息并预检查，
  再解码像素（与 `LoadIcoFromFile` 相比只读取一次文件）。
- 除方案中的四类阈值外，新增“所有帧合计像素数”上限（默认 256MP），用于封堵
  “单帧未超限、帧数未超限，但总量极大”的多帧图片。
- SVG 按方案采用“钳制”而不是“拒绝”，宿主配置的布局尺寸极大时显示会被缩小到限制内。

### 9.5 验证

- `cmake --build out/x64/Debug --config Debug --target duilib` 通过；
- `ctest --test-dir out/x64/Debug`：43 项测试全部通过（含新增的 `image_load_limit`）。 |
