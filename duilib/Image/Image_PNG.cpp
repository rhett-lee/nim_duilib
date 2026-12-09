#include "Image_PNG.h"
#include "duilib/Image/APngDecoder.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Render/IRender.h"
#include "duilib/Utils/FileUtil.h"

#include <vector>
#include <cmath>
#include <fstream>
#include <atomic>
#include <climits>
#include <algorithm>

namespace ui
{
namespace
{
    //PNG附属块的单块内存分配上限，与libpng默认值(8MB)保持一致，避免放宽其默认保护
    constexpr uint64_t kPngChunkMallocMax = 8ull << 20;

    /** 从PNG文件头部数据中解析IHDR的宽高，并检查是否超过限制
    *   该检查发生在交给libpng之前，确保尺寸超限时也能输出统一的拒绝日志
    * @return 返回true表示未超限（数据不足时也返回true，交给libpng继续判断）
    */
    bool CheckPngHeaderLimit(const uint8_t* pData, size_t nSize,
                             const ImageLoadLimits& loadLimits,
                             const FilePath& imageFilePath)
    {
        //PNG签名8字节 + IHDR长度4字节 + IHDR类型4字节 + 宽4字节 + 高4字节
        if ((pData == nullptr) || (nSize < 24)) {
            return true;
        }
        if (memcmp(pData + 12, "IHDR", 4) != 0) {
            return true;
        }
        const uint32_t nWidth = ((uint32_t)pData[16] << 24) | ((uint32_t)pData[17] << 16) |
                                ((uint32_t)pData[18] << 8) | (uint32_t)pData[19];
        const uint32_t nHeight = ((uint32_t)pData[20] << 24) | ((uint32_t)pData[21] << 16) |
                                 ((uint32_t)pData[22] << 8) | (uint32_t)pData[23];
        return CheckImageSizeLimit(loadLimits, nWidth, nHeight, 1, imageFilePath, _T("PNG/APNG"));
    }
}
//PNG/APNG的解码功能封装
namespace ReadPngHeader
{
    struct FrameDuration {
        uint32_t sequence;      // 帧序号
        uint16_t delay_num;     // 延迟分子
        uint16_t delay_den;     // 延迟分母
        uint32_t duration_ms;   // 转换后的毫秒数
    };

    struct PngImageInfo {
        uint32_t width;         //图片宽度
        uint32_t height;        //图片高度
        bool is_apng;           //true表示为APNG图片，false表示为普通PNG图片
        uint32_t frame_count;   //图片总帧数
        int32_t  loop_count;    //播放循环次数
        std::vector<FrameDuration> frames; //每帧的播放延迟时间
    };

    // 自定义块回调函数
    // 注意：返回值类型为 int，用于指示是否保留块
    static int read_chunk_callback(png_structp png_ptr, png_unknown_chunkp chunk)
    {
        // libpng 1.6 中通过返回值控制是否保留块
        int keep = 0;

        if ((chunk->size == 26) && (memcmp(chunk->name, "fcTL", 4) == 0)) {
            PngImageInfo* imageInfo = (PngImageInfo*)png_get_user_chunk_ptr(png_ptr);
            FrameDuration fd;
            // 解析 fcTL 块数据（APNG 帧控制块）
            fd.sequence = png_get_uint_32(chunk->data);                  // 0-3字节：帧序号
            fd.delay_num = png_get_uint_16(chunk->data + 20);             // 20-21字节：延迟分子
            fd.delay_den = png_get_uint_16(chunk->data + 22);             // 22-23字节：延迟分母

            // 计算毫秒数（四舍五入）
            if (fd.delay_den == 0) {
                fd.duration_ms = fd.delay_num * 10;  // 默认为100分母（1000/100=10）
            }
            else {
                fd.duration_ms = static_cast<unsigned int>(
                    std::round(static_cast<double>(fd.delay_num) * 1000 / fd.delay_den)
                    );
            }
            if (fd.duration_ms == 0) {
                fd.duration_ms = 100; //默认值
            }
            if (imageInfo != nullptr) {
                imageInfo->frames.push_back(fd);
                keep = 1; // 保留该块
            }
        }
        return keep; // 返回1表示保留块，0表示不保留
    }

    // 从内存数据解析（重载版本）
    struct PngBuffer {
        const uint8_t* data;
        size_t size;
        size_t offset;
    };

    //从内存数据读取数据的回调函数
    static void png_read_mem_callback(png_structp png, png_bytep data, png_size_t length) {
        PngBuffer* buf = static_cast<PngBuffer*>(png_get_io_ptr(png));
        if (buf->offset + length > buf->size) {
            png_error(png, "Read error");
            return;
        }
        memcpy(data, buf->data + buf->offset, length);
        buf->offset += length;
    }

    //从内存数据加载图片信息
    bool load_apng_image_info(const std::vector<uint8_t>& fileData, PngImageInfo& pngImageInfo,
                              const ImageLoadLimits& loadLimits)
    {
        pngImageInfo.width = 0;
        pngImageInfo.height = 0;
        pngImageInfo.is_apng = false;
        pngImageInfo.frame_count = 0;
        pngImageInfo.loop_count = 0;
        pngImageInfo.frames.clear();
        if (fileData.size() < 8) {
            return false;  // 至少需要8字节签名
        }

        // 检查PNG签名
        if (png_sig_cmp(reinterpret_cast<const png_byte*>(fileData.data()), 0, 8) != 0) {
            return false;
        }

        png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr,
                                                 APngDecoder::PngErrorCallback, APngDecoder::PngWarningCallback);
        if (!png) {
            return false;
        }

        png_infop info = png_create_info_struct(png);
        if (!info) {
            png_destroy_read_struct(&png, nullptr, nullptr);
            return false;
        }
#pragma warning (push)
#pragma warning (disable: 4611)
        if (setjmp(png_jmpbuf(png))) {
            png_destroy_read_struct(&png, &info, nullptr);
            return false;
        }
#pragma warning (pop)

        // 设置内存读取回调和用户数据
        PngBuffer buf = { fileData.data(), fileData.size(), 0 };
        png_set_read_fn(png, &buf, png_read_mem_callback);

        //限制单边尺寸和超大附属块的内存分配（防止图片解压炸弹）
        png_set_user_limits(png, (png_uint_32)loadLimits.m_nMaxWidth, (png_uint_32)loadLimits.m_nMaxHeight);
        png_set_chunk_malloc_max(png, (png_alloc_size_t)std::min<uint64_t>(loadLimits.m_nMaxFileSize, kPngChunkMallocMax));

        // 注册用户块回调
        png_set_read_user_chunk_fn(png, &pngImageInfo, read_chunk_callback);
        const png_byte chunk_name[] = "fcTL";
        png_set_keep_unknown_chunks(png, PNG_HANDLE_CHUNK_ALWAYS, chunk_name, 1);

        png_read_info(png, info);
        png_read_update_info(png, info);

        pngImageInfo.width = info->width;
        pngImageInfo.height = info->height;

        if (!png_get_valid(png, info, PNG_INFO_acTL)) {
            //单帧图片
            pngImageInfo.frame_count = 1;
            pngImageInfo.loop_count = 0;
            pngImageInfo.is_apng = false;
        }
        else {            
            pngImageInfo.is_apng = true;
        }
        png_read_end(png, info);
        if (pngImageInfo.is_apng) {
            pngImageInfo.frame_count = (uint32_t)pngImageInfo.frames.size();
            pngImageInfo.loop_count = png_get_num_plays(png, info);
        }
        png_destroy_read_struct(&png, &info, nullptr);

        ASSERT((pngImageInfo.width > 0) && (pngImageInfo.height > 0));
        if ((pngImageInfo.width == 0) || (pngImageInfo.height == 0)) {
            return false;
        }
        ASSERT(pngImageInfo.frame_count > 0);
        if (pngImageInfo.frame_count == 0) {
            return false;
        }
        if (pngImageInfo.frame_count > 1) {
            //多帧图片
            ASSERT(pngImageInfo.frame_count == pngImageInfo.frames.size());
            if (pngImageInfo.frame_count != pngImageInfo.frames.size()) {
                return false;
            }
            if (pngImageInfo.loop_count <= 0) {
                pngImageInfo.loop_count = -1;
            }
        }
        return true;
    }

    // 从文件读取数据的回调函数
    static void png_read_file_callback(png_structp png, png_bytep data, png_size_t length) {
        std::ifstream* fp = static_cast<std::ifstream*>(png_get_io_ptr(png));
        fp->read(reinterpret_cast<char*>(data), length);
        if (!fp->good()) {
            png_error(png, "Read error");
        }
    }

    //从文件加载图片信息
    bool load_apng_image_info(const std::string& filePath, PngImageInfo& pngImageInfo,
                              const ImageLoadLimits& loadLimits)
    {
        // 初始化输出结构
        pngImageInfo.width = 0;
        pngImageInfo.height = 0;
        pngImageInfo.is_apng = false;
        pngImageInfo.frame_count = 0;
        pngImageInfo.loop_count = 0;
        pngImageInfo.frames.clear();

        // 打开文件
        std::ifstream fp(filePath, std::ios::binary);
        if (!fp) {
            return false;
        }

        // 检查 PNG 签名（8字节）
        png_byte sig[8] = {0};
        fp.read(reinterpret_cast<char*>(sig), 8);
        if (!fp || png_sig_cmp(sig, 0, 8) != 0) {
            return false;
        }

        // 创建 png_struct 和 png_info
        png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr,
                                                 APngDecoder::PngErrorCallback, APngDecoder::PngWarningCallback);
        if (!png) {
            return false;
        }

        png_infop info = png_create_info_struct(png);
        if (!info) {
            png_destroy_read_struct(&png, nullptr, nullptr);
            return false;
        }

        // 设置错误处理（libpng 用 setjmp/longjmp）
#pragma warning(push)
#pragma warning(disable: 4611)
        if (setjmp(png_jmpbuf(png))) {
            png_destroy_read_struct(&png, &info, nullptr);
            return false;
        }
#pragma warning(pop)

        // 设置文件读取回调
        png_set_read_fn(png, &fp, png_read_file_callback);

        //限制单边尺寸和超大附属块的内存分配（防止图片解压炸弹）
        png_set_user_limits(png, (png_uint_32)loadLimits.m_nMaxWidth, (png_uint_32)loadLimits.m_nMaxHeight);
        png_set_chunk_malloc_max(png, (png_alloc_size_t)std::min<uint64_t>(loadLimits.m_nMaxFileSize, kPngChunkMallocMax));

        // 告诉 libpng 我们已经读取了 8 字节签名
        png_set_sig_bytes(png, 8);

        // 注册用户块回调
        png_set_read_user_chunk_fn(png, &pngImageInfo, read_chunk_callback);
        const png_byte chunk_name[] = "fcTL";
        png_set_keep_unknown_chunks(png, PNG_HANDLE_CHUNK_ALWAYS, chunk_name, 1);

        png_read_info(png, info);
        png_read_update_info(png, info);

        pngImageInfo.width = info->width;
        pngImageInfo.height = info->height;

        if (!png_get_valid(png, info, PNG_INFO_acTL)) {
            //单帧图片
            pngImageInfo.frame_count = 1;
            pngImageInfo.loop_count = 0;
            pngImageInfo.is_apng = false;
        }
        else {
            pngImageInfo.is_apng = true;
        }
        png_read_end(png, info);
        if (pngImageInfo.is_apng) {
            pngImageInfo.frame_count = (uint32_t)pngImageInfo.frames.size();
            pngImageInfo.loop_count = png_get_num_plays(png, info);
        }
        png_destroy_read_struct(&png, &info, nullptr);

        ASSERT((pngImageInfo.width > 0) && (pngImageInfo.height > 0));
        if ((pngImageInfo.width == 0) || (pngImageInfo.height == 0)) {
            return false;
        }
        ASSERT(pngImageInfo.frame_count > 0);
        if (pngImageInfo.frame_count == 0) {
            return false;
        }
        if (pngImageInfo.frame_count > 1) {
            //多帧图片
            ASSERT(pngImageInfo.frame_count == pngImageInfo.frames.size());
            if (pngImageInfo.frame_count != pngImageInfo.frames.size()) {
                return false;
            }
            if (pngImageInfo.loop_count <= 0) {
                pngImageInfo.loop_count = -1;
            }
        }
        return true;
    }
}

struct Image_PNG::TImpl
{
public:
    //文件数据
    std::vector<uint8_t> m_fileData;

    //文件路径
    FilePath m_imageFilePath;

    //图片宽度(按照m_fImageSizeScale缩放过的值)
    uint32_t m_nWidth = 0;

    //图片高度(按照m_fImageSizeScale缩放过的值)
    uint32_t m_nHeight = 0;

    //图片总帧数
    int32_t m_nFrameCount = 0;

    //播放循环次数
    int32_t m_nLoops = -1;

    //是否加载所有帧
    bool m_bLoadAllFrames = true;

    //图片数据出错时，是否允许断言
    bool m_bAssertEnabled = true;

    //是否存在图片数据解码错误
    bool m_bDecodeError = false;

    //缩放比例
    float m_fImageSizeScale = IMAGE_SIZE_SCALE_NONE;

    //各个图片帧的数据
    std::vector<AnimationFramePtr> m_frames;

    //每一帧的播放延迟时间，毫秒
    std::vector<int32_t> m_framesDelayMs;

    //解码单帧时使用的临时像素缓冲（复用，避免每帧解码都重新分配内存）
    std::vector<uint8_t> m_framePixelBuffer;

public:
    //图片数据解码器
    std::unique_ptr<APngDecoder> m_pImageDecoder;

    //是否支持异步线程解码图片数据
    bool m_bAsyncDecode = false;

    //是否正在解码图片数据
    std::atomic<bool> m_bAsyncDecoding = false;

    //各个图片帧的数据(延迟解码的数据)
    std::vector<AnimationFramePtr> m_delayFrames;

public:
    //从已经加载成功的文件初始化图片信息
    bool InitImageData(std::vector<uint8_t>& fileData,
                       const ReadPngHeader::PngImageInfo& pngImageInfo,
                       bool bLoadAllFrames,
                       bool bAsyncDecode,
                       float fImageSizeScale,
                       const UiSize& rcMaxDestRectSize)
    {
        m_fImageSizeScale = fImageSizeScale;
        m_bLoadAllFrames = bLoadAllFrames;
        m_bAsyncDecode = bAsyncDecode;

        //只加载关键信息，不解码图片数据(记录总帧数和宽高)
        m_nWidth = pngImageInfo.width;
        m_nHeight = pngImageInfo.height;
        float fScale = fImageSizeScale;
        if (ImageUtil::GetBestImageScale(rcMaxDestRectSize, m_nWidth, m_nHeight, fImageSizeScale, fScale)) {
            m_nWidth = ImageUtil::GetScaledImageSize(m_nWidth, fScale);
            m_nHeight = ImageUtil::GetScaledImageSize(m_nHeight, fScale);
            m_fImageSizeScale = fScale;
        }
        else {
            m_nWidth = ImageUtil::GetScaledImageSize(m_nWidth, fImageSizeScale);
            m_nHeight = ImageUtil::GetScaledImageSize(m_nHeight, fImageSizeScale);
        }
        m_nFrameCount = pngImageInfo.frame_count;
        m_nLoops = pngImageInfo.loop_count;
        if (m_nLoops <= 0) {
            m_nLoops = -1;
        }
        if (m_bAssertEnabled) {
            ASSERT(m_nWidth > 0);
            ASSERT(m_nHeight > 0);
            ASSERT(m_nFrameCount > 0);
        }

        bool bLoaded = true;
        if ((m_nFrameCount <= 0) || (m_nWidth == 0) || (m_nHeight == 0)) {
            bLoaded = false;
        }
        else if (bLoadAllFrames) {
            //支持加载多帧
            m_framesDelayMs.clear();
            if (pngImageInfo.frame_count > 1) {
                for (const ReadPngHeader::FrameDuration& frameDuration : pngImageInfo.frames) {
                    AnimationFrame animFrame;
                    animFrame.SetDelayMs(frameDuration.duration_ms);
                    m_framesDelayMs.push_back(animFrame.GetDelayMs());
                }
            }
        }
        else {
            //按单帧加载
            m_nFrameCount = 1;
        }
        if (!bLoaded) {
            m_fileData.swap(fileData);
        }
        return bLoaded;
    }

    //清理资源
    void ClearImageData()
    {
        m_pImageDecoder.reset();
        if (!m_framePixelBuffer.empty()) {
            std::vector<uint8_t> framePixelBuffer;
            m_framePixelBuffer.swap(framePixelBuffer);
        }
        if (!m_fileData.empty()) {
            std::vector<uint8_t> fileData;
            m_fileData.swap(fileData);
        }
    }

    //解码是否完成
    bool IsDecodeFinished() const
    {
        if (((int32_t)m_frames.size() == m_nFrameCount) || m_bDecodeError) {
            return true;
        }
        return false;
    }
};

Image_PNG::Image_PNG()
{
    m_impl = std::make_unique<TImpl>();
}

Image_PNG::~Image_PNG()
{
    m_impl->ClearImageData();
}

bool Image_PNG::LoadImageFile(std::vector<uint8_t>& fileData,
                              const FilePath& imageFilePath,
                              bool bLoadAllFrames,
                              bool bAsyncDecode,
                              float fImageSizeScale,
                              const UiSize& rcMaxDestRectSize,
                              bool bAssertEnabled,
                              const ImageLoadLimits& loadLimits,
                              bool* bLimitExceeded)
{
    if (bLimitExceeded != nullptr) {
        *bLimitExceeded = false;
    }
    ASSERT(!fileData.empty() || !imageFilePath.IsEmpty());
    if (fileData.empty() && imageFilePath.IsEmpty()) {
        return false;
    }
    m_impl->m_bDecodeError = false;
    m_impl->m_bAssertEnabled = bAssertEnabled;
    m_impl->m_imageFilePath = imageFilePath;
    m_impl->m_fileData.clear();
    m_impl->m_fileData.swap(fileData);

    if (!m_impl->m_fileData.empty()) {
        //在交给libpng之前先检查IHDR尺寸，确保尺寸超限时输出统一的拒绝日志
        if (!CheckPngHeaderLimit(m_impl->m_fileData.data(), m_impl->m_fileData.size(),
                                 loadLimits, imageFilePath)) {
            m_impl->m_fileData.swap(fileData);
            if (bLimitExceeded != nullptr) {
                *bLimitExceeded = true;
            }
            return false;
        }
        //只加载关键信息，不解码图片数据
        ReadPngHeader::PngImageInfo pngImageInfo;
        bool bLoaded = ReadPngHeader::load_apng_image_info(m_impl->m_fileData, pngImageInfo, loadLimits);
        if (!bLoaded) {
            //加载失败时，需要恢复原文件数据
            m_impl->m_fileData.swap(fileData);
            return false;
        }
        //检查图片尺寸和帧数是否超过限制（必须在分配像素内存之前）
        if (!CheckImageSizeLimit(loadLimits, pngImageInfo.width, pngImageInfo.height,
                                 pngImageInfo.frame_count, imageFilePath, _T("PNG/APNG"))) {
            m_impl->m_fileData.swap(fileData);
            if (bLimitExceeded != nullptr) {
                *bLimitExceeded = true;
            }
            return false;
        }
        return m_impl->InitImageData(fileData, pngImageInfo, bLoadAllFrames, bAsyncDecode, fImageSizeScale, rcMaxDestRectSize);
    }
    else {
        //在交给libpng之前先检查IHDR尺寸，确保尺寸超限时输出统一的拒绝日志
        std::vector<uint8_t> headerData;
        FileUtil::ReadFileHeaderData(imageFilePath, 24, headerData);
        if (!CheckPngHeaderLimit(headerData.data(), headerData.size(), loadLimits, imageFilePath)) {
            if (bLimitExceeded != nullptr) {
                *bLimitExceeded = true;
            }
            return false;
        }
        DStringA pngFileName = imageFilePath.NativePathA();
        ASSERT(!pngFileName.empty());
        ReadPngHeader::PngImageInfo pngImageInfo;
        bool bLoaded = ReadPngHeader::load_apng_image_info(pngFileName, pngImageInfo, loadLimits);
        if (!bLoaded) {
            return false;
        }
        //检查图片尺寸和帧数是否超过限制（必须在分配像素内存之前）
        if (!CheckImageSizeLimit(loadLimits, pngImageInfo.width, pngImageInfo.height,
                                 pngImageInfo.frame_count, imageFilePath, _T("PNG/APNG"))) {
            if (bLimitExceeded != nullptr) {
                *bLimitExceeded = true;
            }
            return false;
        }
        m_impl->m_fileData.clear();
        m_impl->m_imageFilePath = imageFilePath;
        std::vector<uint8_t> emptyFileData;
        return m_impl->InitImageData(emptyFileData, pngImageInfo, bLoadAllFrames, bAsyncDecode, fImageSizeScale, rcMaxDestRectSize);
    }
}

AnimationFramePtr Image_PNG::DecodeImageFrame()
{
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        m_impl->m_bDecodeError = true;
        return nullptr;
    }

    float fImageSizeScale = m_impl->m_fImageSizeScale;
    if (m_impl->m_pImageDecoder == nullptr) {
        m_impl->m_pImageDecoder = std::make_unique<APngDecoder>();
        bool bLoaded = false;
        if (!m_impl->m_fileData.empty()) {
            bLoaded = m_impl->m_pImageDecoder->LoadFromMemory(m_impl->m_fileData.data(), m_impl->m_fileData.size(), m_impl->m_bLoadAllFrames);
        }
        else if (!m_impl->m_imageFilePath.IsEmpty()) {
            bLoaded = m_impl->m_pImageDecoder->LoadFromFile(m_impl->m_imageFilePath.NativePathA(), m_impl->m_bLoadAllFrames);
        }
        if (!bLoaded) {
            m_impl->m_pImageDecoder.reset();
        }
    }
    if (m_impl->m_pImageDecoder == nullptr) {
        //清除数据，标记错误
        m_impl->m_bDecodeError = true;
        m_impl->ClearImageData();        
        return nullptr;
    }
    AnimationFramePtr pFrameData;
    APngDecoder& pngDecoder = *(m_impl->m_pImageDecoder);
    if (m_impl->m_bAssertEnabled) {
        ASSERT(m_impl->m_nWidth == ImageUtil::GetScaledImageSize((uint32_t)pngDecoder.GetWidth(), fImageSizeScale));
        ASSERT(m_impl->m_nHeight == ImageUtil::GetScaledImageSize((uint32_t)pngDecoder.GetHeight(), fImageSizeScale));
    }
    if ((m_impl->m_nWidth != ImageUtil::GetScaledImageSize((uint32_t)pngDecoder.GetWidth(), fImageSizeScale)) ||
        (m_impl->m_nHeight != ImageUtil::GetScaledImageSize((uint32_t)pngDecoder.GetHeight(), fImageSizeScale))) {
        //清除数据，标记错误
        m_impl->m_bDecodeError = true;
        m_impl->ClearImageData();
        return nullptr;
    }

    if (pngDecoder.DecodeNextFrame()) {
        int32_t nCurFrame = 0;
        int32_t nTotalFrames = 0;
        pngDecoder.GetProgress(&nCurFrame, &nTotalFrames);
        int32_t nFrameIndex = nCurFrame - 1;
        if (m_impl->m_bAssertEnabled) {
            ASSERT(nTotalFrames == m_impl->m_nFrameCount);
        }
        if (nTotalFrames != m_impl->m_nFrameCount) {
            //数据错误，清除数据，标记错误
            m_impl->m_bDecodeError = true;
            m_impl->ClearImageData();
            return nullptr;
        }
        if (m_impl->m_bAssertEnabled) {
            ASSERT(nFrameIndex >= 0 && nFrameIndex < m_impl->m_nFrameCount);
        }
        if ((nFrameIndex < 0) || (nFrameIndex >= m_impl->m_nFrameCount)) {
            //数据错误，清除数据，标记错误
            m_impl->m_bDecodeError = true;
            m_impl->ClearImageData();
            return nullptr;
        }

        pFrameData = std::make_shared<IAnimationImage::AnimationFrame>();
        pFrameData->m_nFrameIndex = nFrameIndex;
        pFrameData->SetDelayMs(pngDecoder.GetFrameDelay(nFrameIndex));
        pFrameData->m_nOffsetX = 0;
        pFrameData->m_nOffsetY = 0;
        pFrameData->m_bDataPending = false;
        pFrameData->m_pBitmap.reset(pRenderFactory->CreateBitmap());
        ASSERT(pFrameData->m_pBitmap != nullptr);
        if (pFrameData->m_pBitmap != nullptr) {
            //使用 size_t 避免溢出
            size_t nBitmapSize = (size_t)pngDecoder.GetWidth() * (size_t)pngDecoder.GetHeight() * 4;
            std::vector<uint8_t>& bitmapData = m_impl->m_framePixelBuffer;
            if (bitmapData.size() != nBitmapSize) {
                bitmapData.resize(nBitmapSize);
            }
            if (pngDecoder.GetFrameDataPremultiplied(nFrameIndex, bitmapData.data())) {
                bool bRet = pFrameData->m_pBitmap->Init(pngDecoder.GetWidth(), pngDecoder.GetHeight(), bitmapData.data(), fImageSizeScale);
                if (!bRet) {
                    ASSERT(!"Init bitmap data failed!");
                    pFrameData.reset();
                }
            }
            else {
                ASSERT(!"GetFrameDataPremultiplied failed!");
                pFrameData.reset();
            }                
        }
    }
    return pFrameData;
}

bool Image_PNG::IsDelayDecodeEnabled() const
{
    if ((m_impl->m_bAsyncDecode && !m_impl->m_bDecodeError) &&
        (!m_impl->m_fileData.empty() || !m_impl->m_imageFilePath.IsEmpty())) {
        //仅多帧时支持多线程解码
        return true;
    }
    return false;
}

bool Image_PNG::IsDelayDecodeFinished() const
{
    if (m_impl->m_bAsyncDecoding) {
        return false;
    }
    if (m_impl->m_bDecodeError) {
        return true;
    }
    size_t totalSize = m_impl->m_frames.size() + m_impl->m_delayFrames.size();
    if (totalSize > (size_t)INT32_MAX) {
        return true;
    }
    return (int32_t)totalSize == m_impl->m_nFrameCount;
}

uint32_t Image_PNG::GetDecodedFrameIndex() const
{
    if (m_impl->m_frames.empty()) {
        //没有已解码的帧
        return (uint32_t)-1;
    }
    else {
        return (uint32_t)m_impl->m_frames.size() - 1;
    }
}

void Image_PNG::SetAsyncDecoding(bool bDecoding)
{
    m_impl->m_bAsyncDecoding = bDecoding;
}

bool Image_PNG::DelayDecode(uint32_t nMinFrameIndex, std::function<bool(void)> IsAborted, bool* bDecodeError)
{
    if (!IsDelayDecodeEnabled()) {
        ASSERT(0);
        return false;
    }
    ASSERT(m_impl->m_nFrameCount > 0);
    if (m_impl->m_nFrameCount <= 0) {
        m_impl->m_bDecodeError = true;
    }
    if (m_impl->m_bDecodeError) {
        if (bDecodeError != nullptr) {
            *bDecodeError = true;
        }
        return false;
    }
    //正常调度时，该状态已由UI线程在提交任务前置位；此处置位用于兼容直接调用DelayDecode的场景
    m_impl->m_bAsyncDecoding = true;
    const size_t nFrameCount = (size_t)m_impl->m_nFrameCount;

    bool bDecodeResult = false;
    while (((IsAborted == nullptr) || !IsAborted()) &&
           (nMinFrameIndex >= (m_impl->m_frames.size() + m_impl->m_delayFrames.size())) &&
           ((m_impl->m_frames.size() + m_impl->m_delayFrames.size()) < nFrameCount)) {
        //每次解码一帧图片
        AnimationFramePtr pNewAnimationFrame = DecodeImageFrame();
        if (pNewAnimationFrame != nullptr) {
            bDecodeResult = true;
            m_impl->m_delayFrames.push_back(pNewAnimationFrame);
        }
        else {
            //解码错误
            bDecodeResult = false;
            m_impl->m_bDecodeError = true;
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
            break;
        }
    }

    m_impl->m_bAsyncDecoding = false;
    if (!bDecodeResult) {
        //需要区分"被外部中止"与"遇到解码错误"：被中止时没有解码出帧是正常情况
        const bool bAborted = (IsAborted != nullptr) && IsAborted();
        ASSERT_UNUSED_VARIABLE(bAborted || m_impl->m_bDecodeError);
    }
    return bDecodeResult;
}

bool Image_PNG::MergeDelayDecodeData()
{
    GlobalManager::Instance().AssertUIThread();
    bool bRet = false;
    if (!m_impl->m_bAsyncDecoding && !m_impl->m_delayFrames.empty()) {
        //合并数据
        for (auto p : m_impl->m_delayFrames) {
            m_impl->m_frames.push_back(p);
        }
        m_impl->m_delayFrames.clear();
        bRet = true;
    }
    if (!m_impl->m_bAsyncDecoding) {
        //如果解码完成或者解码错误，则释放图片资源
        if (m_impl->IsDecodeFinished()) {
            m_impl->ClearImageData();
        }
    }
    return bRet;
}

uint32_t Image_PNG::GetWidth() const
{
    return m_impl->m_nWidth;
}

uint32_t Image_PNG::GetHeight() const
{
    return m_impl->m_nHeight;
}

float Image_PNG::GetImageSizeScale() const
{
    return m_impl->m_fImageSizeScale;
}

int32_t Image_PNG::GetFrameCount() const
{
    return m_impl->m_nFrameCount;
}

int32_t Image_PNG::GetLoopCount() const
{
    return m_impl->m_nLoops;
}

bool Image_PNG::IsFrameDataReady(uint32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    if (m_impl->m_bAsyncDecode) {
        if (nFrameIndex < m_impl->m_frames.size()) {
            return true;
        }
        return false;
    }
    else {
        return true;
    }
}

int32_t Image_PNG::GetFrameDelayMs(uint32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    if (nFrameIndex < m_impl->m_framesDelayMs.size()) {
        return m_impl->m_framesDelayMs[nFrameIndex];
    }
    return IMAGE_ANIMATION_DELAY_MS;
}

bool Image_PNG::ReadFrameData(int32_t nFrameIndex, const UiSize& /*szDestRectSize*/, AnimationFrame* pAnimationFrame)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(pAnimationFrame != nullptr);
    if (pAnimationFrame == nullptr) {
        return false;
    }    
    ASSERT((nFrameIndex >= 0) && (nFrameIndex < m_impl->m_nFrameCount));
    if ((nFrameIndex < 0) || (nFrameIndex >= m_impl->m_nFrameCount)) {
        return false;
    }

    pAnimationFrame->m_bDataPending = false;
    pAnimationFrame->m_bDataError = false;
    ASSERT(m_impl->m_nFrameCount > 0);
    if (m_impl->m_nFrameCount <= 0) {
        pAnimationFrame->m_bDataError = true;
        return false;
    }
    if (m_impl->m_bDecodeError) {
        pAnimationFrame->m_bDataError = true;
        return false;
    }

    if (!m_impl->m_bAsyncDecode) {
        //同步解码的情况, 解码所需要的帧
        while ((nFrameIndex >= (int32_t)m_impl->m_frames.size()) &&
               ((int32_t)m_impl->m_frames.size() < m_impl->m_nFrameCount)) {

            AnimationFramePtr pNewAnimationFrame = DecodeImageFrame();
            if (pNewAnimationFrame != nullptr) {
                m_impl->m_frames.push_back(pNewAnimationFrame);
            }
            else {
                m_impl->m_bDecodeError = true;
                pAnimationFrame->m_bDataError = true;
                break;
            }
        }
        if (m_impl->IsDecodeFinished()) {
            //解码完成，释放资源
            m_impl->ClearImageData();
        }
        else if (!m_impl->m_bDecodeError) {
            ASSERT((nFrameIndex < (int32_t)m_impl->m_frames.size()));
            if ((nFrameIndex >= (int32_t)m_impl->m_frames.size())) {
                pAnimationFrame->m_bDataError = true;
                return false;
            }
        }
    }
    else {
        //合并数据
        MergeDelayDecodeData();
    }
    bool bRet = false;
    if (nFrameIndex < (int32_t)m_impl->m_frames.size()) {
        AnimationFramePtr pFrameData = m_impl->m_frames[nFrameIndex];
        if (pFrameData != nullptr) {
            ASSERT(pFrameData->m_nFrameIndex == nFrameIndex);
            *pAnimationFrame = *pFrameData;
            pAnimationFrame->m_bDataPending = false;
            pAnimationFrame->m_bDataError = false;
            ASSERT(pAnimationFrame->m_pBitmap != nullptr);
            bRet = true;
        }
        else {
            m_impl->m_bDecodeError = true;
            pAnimationFrame->m_bDataError = true;
        }
    }
    else if (m_impl->m_bAsyncDecode) {
        if ((int32_t)m_impl->m_frames.size() < m_impl->m_nFrameCount) {
            //尚未完成多帧解码
            pAnimationFrame->m_bDataPending = true;
            pAnimationFrame->m_bDataError = false;
            pAnimationFrame->m_pBitmap.reset();
            bRet = true;
        }
        else {
            m_impl->m_bDecodeError = true;
            pAnimationFrame->m_bDataError = true;
        }
    }
    else {
        m_impl->m_bDecodeError = true;
        pAnimationFrame->m_bDataError = true;
    }
    return bRet;
}

} //namespace ui
