// ImageLoadLimits（图片解压炸弹防护）的单元测试
//
// 覆盖内容（不创建窗口、不依赖图片资源）：
//  1. 默认限制值；
//  2. 单边尺寸、像素总数、帧数的边界检查（等于上限通过、上限+1拒绝）；
//  3. 32位乘法溢出保护（65536×65536 不能因溢出而放行）；
//  4. 文件大小限制的边界检查；
//  5. ScaleImageSizeToLimit 的等比缩小与像素上限兜底；
//  6. PNG/GIF 解码器接入检查：1×1 图片在默认限制下可加载，在极小限制下被拒绝。

#if defined(_WIN32)
#include <crtdbg.h>
#endif

#include "duilib/Image/ImageLoadLimit.h"
#include "duilib/Image/Image_GIF.h"
#include "duilib/Image/Image_PNG.h"
#include "duilib/Utils/FilePath.h"

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <vector>

namespace
{
int32_t g_failedCount = 0;
int32_t g_checkCount = 0;

void Check(bool condition, const char* expression)
{
    ++g_checkCount;
    if (!condition) {
        ++g_failedCount;
        std::cerr << "[FAIL] " << expression << std::endl;
    }
}

#define CHECK(condition) Check((condition), #condition)

void CheckInt(int64_t actual, int64_t expected, const char* expression)
{
    ++g_checkCount;
    if (actual != expected) {
        ++g_failedCount;
        std::cerr << "[FAIL] " << expression << ": actual=" << actual
                  << ", expected=" << expected << std::endl;
    }
}

#define CHECK_INT(actual, expected) CheckInt((int64_t)(actual), (int64_t)(expected), #actual " == " #expected)

/** 输出当前测试小节的标题，便于定位失败用例 */
void Section(const char* name)
{
    std::cerr << "--- " << name << std::endl;
}

//测试默认限制值
void TestDefaultLimits()
{
    Section("default_limits");
    const ui::ImageLoadLimits limits;
    CHECK_INT(limits.m_nMaxWidth, 16384);
    CHECK_INT(limits.m_nMaxHeight, 16384);
    CHECK_INT(limits.m_nMaxPixels, 32ull << 20);
    CHECK_INT(limits.m_nMaxTotalPixels, 256ull << 20);
    CHECK_INT(limits.m_nMaxFrames, 512);
    CHECK_INT(limits.m_nMaxFileSize, 128ull << 20);
}

//测试单边尺寸与像素总数的边界
void TestSizeLimitBoundary()
{
    Section("size_limit_boundary");
    ui::ImageLoadLimits limits;
    const ui::FilePath imagePath(_T("test.png"));
    const DString formatName(_T("PNG"));

    //等于单边上限：通过
    CHECK(ui::CheckImageSizeLimit(limits, limits.m_nMaxWidth, 1, 1, imagePath, formatName));
    //单边上限+1：拒绝
    CHECK(!ui::CheckImageSizeLimit(limits, limits.m_nMaxWidth + 1, 1, 1, imagePath, formatName));
    CHECK(!ui::CheckImageSizeLimit(limits, 1, limits.m_nMaxHeight + 1, 1, imagePath, formatName));

    //等于像素上限：通过（16384 * 2048 == 32MP）
    CHECK_INT((uint64_t)limits.m_nMaxWidth * 2048, limits.m_nMaxPixels);
    CHECK(ui::CheckImageSizeLimit(limits, limits.m_nMaxWidth, 2048, 1, imagePath, formatName));
    //像素上限+1：拒绝（16384 * 2049）
    CHECK(!ui::CheckImageSizeLimit(limits, limits.m_nMaxWidth, 2049, 1, imagePath, formatName));
}

//测试32位乘法溢出保护：65536 * 65536 == 2^32，uint32_t 下会截断为 0
void TestPixelOverflow()
{
    Section("pixel_overflow");
    ui::ImageLoadLimits limits;
    //放宽单边限制，使检查只能依赖像素总数
    limits.m_nMaxWidth = 100000;
    limits.m_nMaxHeight = 100000;
    limits.m_nMaxPixels = 32ull << 20;
    const ui::FilePath imagePath(_T("overflow.png"));
    const DString formatName(_T("PNG"));

    //若不使用uint64_t计算，65536 * 65536 会因32位溢出而绕过检查
    CHECK(!ui::CheckImageSizeLimit(limits, 65536, 65536, 1, imagePath, formatName));
    CHECK(!ui::CheckImageSizeLimit(limits, 65535, 65535, 1, imagePath, formatName));
    //上限以内的正常尺寸仍然通过
    CHECK(ui::CheckImageSizeLimit(limits, 4096, 4096, 1, imagePath, formatName));
}

//测试帧数边界
void TestFrameLimit()
{
    Section("frame_limit");
    ui::ImageLoadLimits limits;
    const ui::FilePath imagePath(_T("test.gif"));
    const DString formatName(_T("GIF"));

    //等于帧数上限：通过
    CHECK(ui::CheckImageSizeLimit(limits, 1, 1, limits.m_nMaxFrames, imagePath, formatName));
    //帧数上限+1：拒绝
    CHECK(!ui::CheckImageSizeLimit(limits, 1, 1, limits.m_nMaxFrames + 1, imagePath, formatName));
}

//测试“帧数 × 每帧像素”的总量预算
void TestTotalPixelLimit()
{
    Section("total_pixel_limit");
    ui::ImageLoadLimits limits;
    const ui::FilePath imagePath(_T("test.gif"));
    const DString formatName(_T("GIF"));

    //单帧 32MP 且 8 帧：总像素恰好等于 256MP，通过
    CHECK_INT((uint64_t)limits.m_nMaxPixels * 8, limits.m_nMaxTotalPixels);
    CHECK(ui::CheckImageSizeLimit(limits, limits.m_nMaxWidth, 2048, 8, imagePath, formatName));
    //再增加一帧：总像素超限，拒绝
    CHECK(!ui::CheckImageSizeLimit(limits, limits.m_nMaxWidth, 2048, 9, imagePath, formatName));
    //小尺寸多帧仍然通过
    CHECK(ui::CheckImageSizeLimit(limits, 160, 120, limits.m_nMaxFrames, imagePath, formatName));
}

//测试文件大小边界
void TestFileSizeLimit()
{
    Section("file_size_limit");
    ui::ImageLoadLimits limits;
    const ui::FilePath imagePath(_T("test.bmp"));
    const DString formatName(_T("BMP"));

    //等于上限：通过
    CHECK(ui::CheckImageFileSizeLimit(limits, limits.m_nMaxFileSize, imagePath, formatName));
    //上限+1：拒绝
    CHECK(!ui::CheckImageFileSizeLimit(limits, limits.m_nMaxFileSize + 1, imagePath, formatName));
    //空文件也不超过限制
    CHECK(ui::CheckImageFileSizeLimit(limits, 0, imagePath, formatName));
}

//测试尺寸钳制（SVG光栅化场景）
void TestScaleImageSizeToLimit()
{
    Section("scale_image_size_to_limit");
    ui::ImageLoadLimits limits;

    //限制以内：不变
    uint32_t nWidth = 100;
    uint32_t nHeight = 50;
    ui::ScaleImageSizeToLimit(limits, nWidth, nHeight);
    CHECK_INT(nWidth, 100);
    CHECK_INT(nHeight, 50);

    //宽度超过单边上限：按比例缩小（高度不成为限制因素）
    nWidth = limits.m_nMaxWidth * 2;
    nHeight = 1;
    ui::ScaleImageSizeToLimit(limits, nWidth, nHeight);
    CHECK_INT(nWidth, limits.m_nMaxWidth);
    CHECK_INT(nHeight, 1);

    //像素总数超过上限：按比例缩小，且缩小后仍不超过上限
    nWidth = 20000;
    nHeight = 20000;
    ui::ScaleImageSizeToLimit(limits, nWidth, nHeight);
    CHECK((uint64_t)nWidth * (uint64_t)nHeight <= limits.m_nMaxPixels);
    CHECK(nWidth <= limits.m_nMaxWidth);
    CHECK(nHeight <= limits.m_nMaxHeight);
    CHECK(nWidth > 0);
    CHECK(nHeight > 0);

    //极端细长比例：至少保留1像素
    nWidth = 1000000;
    nHeight = 1;
    ui::ScaleImageSizeToLimit(limits, nWidth, nHeight);
    CHECK_INT(nWidth, limits.m_nMaxWidth);
    CHECK_INT(nHeight, 1);

    //宽或高为0：保持不变
    nWidth = 0;
    nHeight = 100;
    ui::ScaleImageSizeToLimit(limits, nWidth, nHeight);
    CHECK_INT(nWidth, 0);
    CHECK_INT(nHeight, 100);
}

//1×1 透明GIF的原始数据
static std::vector<uint8_t> Get1x1GifData()
{
    static const uint8_t gifData[] = {
        0x47, 0x49, 0x46, 0x38, 0x39, 0x61, // GIF89a
        0x01, 0x00, 0x01, 0x00,             // 逻辑屏幕宽1、高1
        0x80, 0x00, 0x00,                   // 全局调色板标志、背景色、像素宽高比
        0x00, 0x00, 0x00,                   // 调色板颜色0：黑色
        0xFF, 0xFF, 0xFF,                   // 调色板颜色1：白色
        0x21, 0xF9, 0x04, 0x01, 0x00, 0x00, 0x00, 0x00, // 图形控制扩展
        0x2C, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, // 图像描述符
        0x02, 0x02, 0x44, 0x01, 0x00,       // 图像数据
        0x3B                                // 结束符
    };
    return std::vector<uint8_t>(gifData, gifData + sizeof(gifData));
}

//测试GIF解码器接入检查
void TestGifDecoderLimit()
{
    Section("gif_decoder_limit");
    const ui::FilePath imagePath(_T("test.gif"));

    //默认限制：1×1 GIF 可以正常加载
    {
        ui::Image_GIF imageGif;
        std::vector<uint8_t> fileData = Get1x1GifData();
        ui::ImageLoadLimits limits;
        CHECK(imageGif.LoadImageFile(fileData, imagePath, true, false, 1.0f, ui::UiSize(), true, limits));
        CHECK_INT(imageGif.GetWidth(), 1);
        CHECK_INT(imageGif.GetHeight(), 1);
        CHECK_INT(imageGif.GetFrameCount(), 1);
    }

    //极小像素上限：1×1 GIF 被拒绝
    {
        ui::Image_GIF imageGif;
        std::vector<uint8_t> fileData = Get1x1GifData();
        ui::ImageLoadLimits limits;
        limits.m_nMaxPixels = 0;
        CHECK(!imageGif.LoadImageFile(fileData, imagePath, true, false, 1.0f, ui::UiSize(), true, limits));
    }

    //极小帧数上限：GIF 被拒绝
    {
        ui::Image_GIF imageGif;
        std::vector<uint8_t> fileData = Get1x1GifData();
        ui::ImageLoadLimits limits;
        limits.m_nMaxFrames = 0;
        CHECK(!imageGif.LoadImageFile(fileData, imagePath, true, false, 1.0f, ui::UiSize(), true, limits));
    }
}

//1×1 透明PNG的原始数据（RGBA）
static std::vector<uint8_t> Get1x1PngData()
{
    static const uint8_t pngData[] = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, // PNG签名
        0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, // IHDR长度与类型
        0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, // 宽1、高1
        0x08, 0x06, 0x00, 0x00, 0x00, 0x1F, 0x15, 0xC4, 0x89, // 位深8、RGBA、CRC
        0x00, 0x00, 0x00, 0x0A, 0x49, 0x44, 0x41, 0x54, // IDAT长度与类型
        0x78, 0x9C, 0x63, 0x00, 0x01, 0x00, 0x00, 0x05, 0x00, 0x01, // 压缩数据
        0x0D, 0x0A, 0x2D, 0xB4,                         // IDAT CRC
        0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, // IEND长度与类型
        0xAE, 0x42, 0x60, 0x82                          // IEND CRC
    };
    return std::vector<uint8_t>(pngData, pngData + sizeof(pngData));
}

//测试PNG解码器接入检查
void TestPngDecoderLimit()
{
    Section("png_decoder_limit");
    const ui::FilePath imagePath(_T("test.png"));

    //默认限制：1×1 PNG 可以正常加载
    {
        ui::Image_PNG imagePng;
        std::vector<uint8_t> fileData = Get1x1PngData();
        ui::ImageLoadLimits limits;
        CHECK(imagePng.LoadImageFile(fileData, imagePath, false, false, 1.0f, ui::UiSize(), true, limits));
        CHECK_INT(imagePng.GetWidth(), 1);
        CHECK_INT(imagePng.GetHeight(), 1);
        CHECK_INT(imagePng.GetFrameCount(), 1);
    }

    //极小像素上限：1×1 PNG 被拒绝
    {
        ui::Image_PNG imagePng;
        std::vector<uint8_t> fileData = Get1x1PngData();
        ui::ImageLoadLimits limits;
        limits.m_nMaxPixels = 0;
        CHECK(!imagePng.LoadImageFile(fileData, imagePath, false, false, 1.0f, ui::UiSize(), true, limits));
    }
}

} // namespace

int main(int /*argc*/, char* /*argv*/[])
{
    //关闭输出缓冲，便于程序异常时也能看到已产生的输出
    ::setvbuf(stdout, nullptr, _IONBF, 0);
#if defined(_WIN32) && defined(_DEBUG)
    //把断言输出重定向到标准错误，避免在无界面环境下弹出断言对话框导致进程挂起
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif

    TestDefaultLimits();
    TestSizeLimitBoundary();
    TestPixelOverflow();
    TestFrameLimit();
    TestTotalPixelLimit();
    TestFileSizeLimit();
    TestScaleImageSizeToLimit();
    TestGifDecoderLimit();
    TestPngDecoderLimit();

    std::cout << "image_load_limit: " << g_checkCount << " checks, "
              << g_failedCount << " failed" << std::endl;
    if (g_failedCount != 0) {
        std::cerr << "image_load_limit: FAILED" << std::endl;
        return 1;
    }
    std::cout << "image_load_limit: PASSED" << std::endl;
    return 0;
}

