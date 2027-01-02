#include "Image_WEBP.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Render/IRender.h"
#include "duilib/Utils/FileUtil.h"

#include "duilib/third_party/libwebp/src/webp/decode.h"
#include "duilib/third_party/libwebp/src/webp/demux.h"
#include <atomic>

namespace ui
{
//解码WebP图片数据, 一次解码一帧
static AnimationFramePtr DecodeImage_WEBP(WebPAnimDecoder* pWebPAnimDecoder,
                                          float fImageSizeScale,
                                          size_t nFrameIndex,
                                          int32_t& nPrevTimestamp)
{
    ASSERT(pWebPAnimDecoder != nullptr);
    if (pWebPAnimDecoder == nullptr) {
        return nullptr;
    }
    ASSERT(fImageSizeScale > 0);
    if (fImageSizeScale <= 0) {
        return nullptr;
    }

    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }

    WebPAnimInfo anim_info;
    if (!WebPAnimDecoderGetInfo(pWebPAnimDecoder, &anim_info)) {
        return nullptr;
    }

    AnimationFramePtr pFrameData;
    //WebPAnimDecoderReset(pWebPAnimDecoder);
    if (WebPAnimDecoderHasMoreFrames(pWebPAnimDecoder)) {
        uint8_t* pImageData = nullptr;
        int timestamp = 0;
        if (WebPAnimDecoderGetNext(pWebPAnimDecoder, &pImageData, &timestamp)) {
            // 根据时间戳控制帧显示时长(毫秒)
            int32_t duration = timestamp - nPrevTimestamp;
            pFrameData = std::make_shared<IAnimationImage::AnimationFrame>();
            pFrameData->m_nFrameIndex = (int32_t)nFrameIndex;
            pFrameData->SetDelayMs(duration);
            pFrameData->m_nOffsetX = 0;//OffsetX和OffsetY均不需要处理
            pFrameData->m_nOffsetY = 0;
            pFrameData->m_bDataPending = false;
            pFrameData->m_pBitmap.reset(pRenderFactory->CreateBitmap());
            ASSERT(pFrameData->m_pBitmap != nullptr);
            if (pFrameData->m_pBitmap == nullptr) {
                pFrameData.reset();
            }
            else if (!pFrameData->m_pBitmap->Init(anim_info.canvas_width, anim_info.canvas_height, pImageData, fImageSizeScale)) {
                pFrameData.reset();
            }
            else {
                nPrevTimestamp = timestamp;
            }
        }
        else {
            //图片数据解码失败
            //ASSERT(0);
        }
    }
    return pFrameData;
}

struct Image_WEBP::TImpl
{
public:
    //文件数据
    std::vector<uint8_t> m_fileData;

    //图片文件路径
    FilePath m_imageFilePath;

    //图片宽度
    uint32_t m_nWidth = 0;

    //图片高度
    uint32_t m_nHeight = 0;

    //原图宽度（解码前的宽度，用于解码阶段直接降采样）
    uint32_t m_nSrcWidth = 0;

    //原图高度（解码前的高度）
    uint32_t m_nSrcHeight = 0;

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

public:
    //是否支持异步线程解码图片数据
    bool m_bAsyncDecode = false;

    //是否正在解码图片数据
    std::atomic<bool> m_bAsyncDecoding = false;

    //前一帧的时间戳，用于计算播放持续时间
    int32_t m_nPrevTimestamp = 0;

    //加载后的句柄
    WebPAnimDecoder* m_pWebPAnimDecoder = nullptr;

    //WebP依赖的数据
    WebPData m_webpData;

    //各个图片帧的数据(延迟解码的数据)
    std::vector<AnimationFramePtr> m_delayFrames;

public:
    //清理资源
    void ClearImageData()
    {
        if (m_pWebPAnimDecoder != nullptr) {
            WebPAnimDecoderDelete(m_pWebPAnimDecoder);
            m_pWebPAnimDecoder = nullptr;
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

Image_WEBP::Image_WEBP()
{
    m_impl = std::make_unique<TImpl>();
}

Image_WEBP::~Image_WEBP()
{
    m_impl->ClearImageData();
}

AnimationFramePtr Image_WEBP::DecodeStaticImage()
{
    ASSERT(m_impl->m_nFrameCount == 1);
    if ((m_impl->m_nFrameCount != 1) || m_impl->m_fileData.empty()) {
        return nullptr;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }

    WebPDecoderConfig config;
    if (!WebPInitDecoderConfig(&config)) {
        return nullptr;
    }
#ifdef DUILIB_BUILD_FOR_WIN
    //数据格式：Window平台BGRA(预乘)，其他平台RGBA(预乘)
    config.output.colorspace = MODE_bgrA;
#else
    config.output.colorspace = MODE_rgbA;
#endif
    //开启多线程解码
    config.options.use_threads = 1;

    //解码结果的目标尺寸缩放比例：解码阶段已经降采样时，此处不再缩放
    float fBitmapSizeScale = m_impl->m_fImageSizeScale;
    if ((fBitmapSizeScale > 0) && (fBitmapSizeScale < 1.0f) &&
        ((m_impl->m_nWidth < m_impl->m_nSrcWidth) || (m_impl->m_nHeight < m_impl->m_nSrcHeight))) {
        //静态图片：在解码阶段直接降采样，避免先解码出原始尺寸的完整数据后再缩放
        config.options.use_scaling = 1;
        config.options.scaled_width = static_cast<int>(m_impl->m_nWidth);
        config.options.scaled_height = static_cast<int>(m_impl->m_nHeight);
        fBitmapSizeScale = IMAGE_SIZE_SCALE_NONE;
    }

    AnimationFramePtr pFrameData;
    if (WebPDecode(m_impl->m_fileData.data(), m_impl->m_fileData.size(), &config) == VP8_STATUS_OK) {
        pFrameData = std::make_shared<IAnimationImage::AnimationFrame>();
        pFrameData->m_nFrameIndex = 0;
        pFrameData->SetDelayMs(0);
        pFrameData->m_nOffsetX = 0;
        pFrameData->m_nOffsetY = 0;
        pFrameData->m_bDataPending = false;
        pFrameData->m_pBitmap.reset(pRenderFactory->CreateBitmap());
        ASSERT(pFrameData->m_pBitmap != nullptr);
        if ((pFrameData->m_pBitmap == nullptr) ||
            !pFrameData->m_pBitmap->Init(config.output.width, config.output.height,
                                         config.output.u.RGBA.rgba, fBitmapSizeScale)) {
            pFrameData.reset();
        }
    }
    WebPFreeDecBuffer(&config.output);
    return pFrameData;
}

bool Image_WEBP::LoadImageFile(std::vector<uint8_t>& fileData,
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
    const bool bNeedRestoreData = !fileData.empty();
    if (fileData.empty()) {
        if (bAsyncDecode) {
            //异步解码：加载阶段只读取文件头部的数据，完整的文件数据延迟到解码线程读取
            bool bHeaderLimitExceeded = false;
            if (LoadImageInfoFromFileHeader(imageFilePath, fImageSizeScale, rcMaxDestRectSize,
                                            bAssertEnabled, loadLimits, bHeaderLimitExceeded)) {
                return true;
            }
            if (bHeaderLimitExceeded) {
                if (bLimitExceeded != nullptr) {
                    *bLimitExceeded = true;
                }
                return false;
            }
        }
        //没有支持文件路径的接口, 需要读取到内存
        FileUtil::ReadFileData(imageFilePath, fileData);
        if (bAssertEnabled) {
            ASSERT(!fileData.empty());
        }
        if (fileData.empty()) {
            return false;
        }
    }

    m_impl->m_bDecodeError = false;
    m_impl->m_bAssertEnabled = bAssertEnabled;
    m_impl->m_imageFilePath = imageFilePath;
    m_impl->m_fImageSizeScale = fImageSizeScale;
    m_impl->m_bLoadAllFrames = bLoadAllFrames;
    m_impl->m_bAsyncDecode = bAsyncDecode;

    m_impl->m_fileData.clear();
    m_impl->m_fileData.swap(fileData);

    m_impl->m_webpData.bytes = m_impl->m_fileData.data();
    m_impl->m_webpData.size = m_impl->m_fileData.size();

    //检查画布尺寸和帧数是否超过限制（必须在WebPAnimDecoderNew分配画布内存之前）
    {
        WebPDemuxer* pDemux = WebPDemux(&m_impl->m_webpData);
        if (pDemux != nullptr) {
            const uint32_t nCanvasWidth = (uint32_t)WebPDemuxGetI(pDemux, WEBP_FF_CANVAS_WIDTH);
            const uint32_t nCanvasHeight = (uint32_t)WebPDemuxGetI(pDemux, WEBP_FF_CANVAS_HEIGHT);
            uint32_t nFrameCount = (uint32_t)WebPDemuxGetI(pDemux, WEBP_FF_FRAME_COUNT);
            WebPDemuxDelete(pDemux);
            if (nFrameCount == 0) {
                nFrameCount = 1;
            }
            if (!CheckImageSizeLimit(loadLimits, nCanvasWidth, nCanvasHeight, nFrameCount,
                                     imageFilePath, _T("WEBP"))) {
                if (bNeedRestoreData) {
                    m_impl->m_fileData.swap(fileData);
                }
                m_impl->m_webpData = { 0, 0 };
                m_impl->m_bDecodeError = true;
                if (bLimitExceeded != nullptr) {
                    *bLimitExceeded = true;
                }
                return false;
            }
        }
    }

    WebPAnimDecoderOptions dec_options;
    WebPAnimDecoderOptionsInit(&dec_options);
#ifdef DUILIB_BUILD_FOR_WIN
    //数据格式：Window平台BGRA(预乘)，其他平台RGBA(预乘)
    dec_options.color_mode = MODE_bgrA;
#else
    dec_options.color_mode = MODE_rgbA;
#endif

    //开启多线程解码
    dec_options.use_threads = 1;

    WebPAnimDecoder* dec = WebPAnimDecoderNew(&m_impl->m_webpData, &dec_options);
    if (dec == nullptr) {
        //加载失败时，需要恢复原文件数据
        if (bNeedRestoreData) {
            m_impl->m_fileData.swap(fileData);
        }
        m_impl->m_webpData = { 0, 0 };
        return false;
    }
    WebPAnimInfo anim_info;
    int nRet = WebPAnimDecoderGetInfo(dec, &anim_info);
    if (nRet == 0) {
        //加载失败时，需要恢复原文件数据
        WebPAnimDecoderDelete(dec);
        if (bNeedRestoreData) {
            m_impl->m_fileData.swap(fileData);
        }
        m_impl->m_webpData = { 0, 0 };
        return false;
    }

    m_impl->m_nWidth = anim_info.canvas_width;
    m_impl->m_nHeight = anim_info.canvas_height;
    m_impl->m_nSrcWidth = anim_info.canvas_width;
    m_impl->m_nSrcHeight = anim_info.canvas_height;
    m_impl->m_nFrameCount = (int32_t)anim_info.frame_count;

    float fScale = fImageSizeScale;
    if (ImageUtil::GetBestImageScale(rcMaxDestRectSize, m_impl->m_nWidth, m_impl->m_nHeight, fImageSizeScale, fScale)) {
        m_impl->m_nWidth = ImageUtil::GetScaledImageSize(m_impl->m_nWidth, fScale);
        m_impl->m_nHeight = ImageUtil::GetScaledImageSize(m_impl->m_nHeight, fScale);
        m_impl->m_fImageSizeScale = fScale;
    }
    else {
        m_impl->m_nWidth = ImageUtil::GetScaledImageSize(m_impl->m_nWidth, fImageSizeScale);
        m_impl->m_nHeight = ImageUtil::GetScaledImageSize(m_impl->m_nHeight, fImageSizeScale);
    }
    if (m_impl->m_bAssertEnabled) {
        ASSERT(m_impl->m_nWidth > 0);
        ASSERT(m_impl->m_nHeight > 0);
        ASSERT(m_impl->m_nFrameCount > 0);
    }

    if ((m_impl->m_nFrameCount <= 0) || ((int32_t)m_impl->m_nWidth <= 0) || ((int32_t)m_impl->m_nHeight <= 0)) {        
        //加载失败时，需要恢复原文件数据
        WebPAnimDecoderDelete(dec);
        if (bNeedRestoreData) {
            m_impl->m_fileData.swap(fileData);
        }
        m_impl->m_webpData = { 0, 0 };
        return false;
    }

    m_impl->m_nLoops = (int32_t)anim_info.loop_count;
    if (m_impl->m_nLoops <= 0) {
        m_impl->m_nLoops = -1;
    }
    m_impl->m_pWebPAnimDecoder = dec;
    m_impl->m_bDecodeError = false;
    return true;
}

bool Image_WEBP::LoadImageInfoFromFileHeader(const FilePath& imageFilePath,
                                             float fImageSizeScale,
                                             const UiSize& rcMaxDestRectSize,
                                             bool bAssertEnabled,
                                             const ImageLoadLimits& loadLimits,
                                             bool& bLimitExceeded)
{
    bLimitExceeded = false;
    //只读取文件头部的数据，用于解析图片的宽高
    std::vector<uint8_t> headerData;
    FileUtil::ReadFileHeaderData(imageFilePath, 4 * 1024, headerData);
    if (headerData.empty()) {
        return false;
    }
    WebPData webpData;
    webpData.bytes = headerData.data();
    webpData.size = headerData.size();
    WebPDemuxState demuxState = WEBP_DEMUX_PARSING_HEADER;
    WebPDemuxer* pDemux = WebPDemuxPartial(&webpData, &demuxState);
    if (pDemux == nullptr) {
        return false;
    }
    bool bRet = false;
    if (demuxState > WEBP_DEMUX_PARSING_HEADER) {
        const uint32_t nFormatFlags = (uint32_t)WebPDemuxGetI(pDemux, WEBP_FF_FORMAT_FLAGS);
        const uint32_t nCanvasWidth = (uint32_t)WebPDemuxGetI(pDemux, WEBP_FF_CANVAS_WIDTH);
        const uint32_t nCanvasHeight = (uint32_t)WebPDemuxGetI(pDemux, WEBP_FF_CANVAS_HEIGHT);
        //动画图片的帧数需要解析完整的文件数据才能得到，因此只对静态图片做延迟加载
        if (((nFormatFlags & ANIMATION_FLAG) == 0) && (nCanvasWidth > 0) && (nCanvasHeight > 0)) {
            //检查画布尺寸是否超过限制（必须在分配像素内存之前）
            if (!CheckImageSizeLimit(loadLimits, nCanvasWidth, nCanvasHeight, 1,
                                     imageFilePath, _T("WEBP"))) {
                bLimitExceeded = true;
                WebPDemuxDelete(pDemux);
                return false;
            }
            m_impl->ClearImageData();
            m_impl->m_bDecodeError = false;
            m_impl->m_bAssertEnabled = bAssertEnabled;
            m_impl->m_imageFilePath = imageFilePath;
            m_impl->m_fImageSizeScale = fImageSizeScale;
            m_impl->m_bAsyncDecode = true;
            m_impl->m_nFrameCount = 1;
            m_impl->m_nLoops = -1;
            m_impl->m_nWidth = nCanvasWidth;
            m_impl->m_nHeight = nCanvasHeight;
            m_impl->m_nSrcWidth = nCanvasWidth;
            m_impl->m_nSrcHeight = nCanvasHeight;
            float fScale = fImageSizeScale;
            if (ImageUtil::GetBestImageScale(rcMaxDestRectSize, m_impl->m_nWidth, m_impl->m_nHeight, fImageSizeScale, fScale)) {
                m_impl->m_nWidth = ImageUtil::GetScaledImageSize(m_impl->m_nWidth, fScale);
                m_impl->m_nHeight = ImageUtil::GetScaledImageSize(m_impl->m_nHeight, fScale);
                m_impl->m_fImageSizeScale = fScale;
            }
            else {
                m_impl->m_nWidth = ImageUtil::GetScaledImageSize(m_impl->m_nWidth, fImageSizeScale);
                m_impl->m_nHeight = ImageUtil::GetScaledImageSize(m_impl->m_nHeight, fImageSizeScale);
            }
            if (m_impl->m_bAssertEnabled) {
                ASSERT(m_impl->m_nWidth > 0);
                ASSERT(m_impl->m_nHeight > 0);
            }
            bRet = (m_impl->m_nWidth > 0) && (m_impl->m_nHeight > 0);
        }
    }
    WebPDemuxDelete(pDemux);
    return bRet;
}

bool Image_WEBP::PrepareDecodeData()
{
    if ((m_impl->m_pWebPAnimDecoder != nullptr) && !m_impl->m_fileData.empty()) {
        return true;
    }
    if (m_impl->m_fileData.empty()) {
        if (m_impl->m_imageFilePath.IsEmpty()) {
            return false;
        }
        //加载阶段只记录了文件路径（大文件），此处读取完整的文件数据
        std::vector<uint8_t> fileData;
        FileUtil::ReadFileData(m_impl->m_imageFilePath, fileData);
        if (m_impl->m_bAssertEnabled) {
            ASSERT(!fileData.empty());
        }
        if (fileData.empty()) {
            return false;
        }
        m_impl->m_fileData.swap(fileData);
    }
    if (m_impl->m_nFrameCount == 1) {
        //静态图片：使用完整的文件数据直接解码（解码阶段可降采样），不需要创建动画解码器
        return true;
    }
    if (m_impl->m_pWebPAnimDecoder == nullptr) {
        m_impl->m_webpData.bytes = m_impl->m_fileData.data();
        m_impl->m_webpData.size = m_impl->m_fileData.size();

        WebPAnimDecoderOptions dec_options;
        WebPAnimDecoderOptionsInit(&dec_options);
#ifdef DUILIB_BUILD_FOR_WIN
        //数据格式：Window平台BGRA(预乘)，其他平台RGBA(预乘)
        dec_options.color_mode = MODE_bgrA;
#else
        dec_options.color_mode = MODE_rgbA;
#endif
        //开启多线程解码
        dec_options.use_threads = 1;

        WebPAnimDecoder* dec = WebPAnimDecoderNew(&m_impl->m_webpData, &dec_options);
        if (dec == nullptr) {
            m_impl->m_webpData = { 0, 0 };
            return false;
        }
        WebPAnimInfo anim_info;
        if (WebPAnimDecoderGetInfo(dec, &anim_info) == 0) {
            WebPAnimDecoderDelete(dec);
            m_impl->m_webpData = { 0, 0 };
            return false;
        }
        m_impl->m_pWebPAnimDecoder = dec;
        if (m_impl->m_nFrameCount <= 0) {
            m_impl->m_nFrameCount = (int32_t)anim_info.frame_count;
        }
        m_impl->m_nLoops = (int32_t)anim_info.loop_count;
        if (m_impl->m_nLoops <= 0) {
            m_impl->m_nLoops = -1;
        }
    }
    return true;
}

bool Image_WEBP::IsDelayDecodeEnabled() const
{
    if (m_impl->m_bAsyncDecode &&
        (!m_impl->m_fileData.empty() || !m_impl->m_imageFilePath.IsEmpty()) &&
        (m_impl->m_nFrameCount > 0) &&
        !m_impl->m_bDecodeError) {
        return true;
    }
    return false;
}

bool Image_WEBP::IsDelayDecodeFinished() const
{
    if (m_impl->m_bAsyncDecoding) {
        return false;
    }
    if (m_impl->m_bDecodeError) {
        return true;
    }
    return (int32_t)(m_impl->m_frames.size() + m_impl->m_delayFrames.size()) == m_impl->m_nFrameCount;
}

uint32_t Image_WEBP::GetDecodedFrameIndex() const
{
    if (m_impl->m_frames.empty()) {
        //没有已解码的帧
        return (uint32_t)-1;
    }
    else {
        return (uint32_t)m_impl->m_frames.size() - 1;
    }
}

void Image_WEBP::SetAsyncDecoding(bool bDecoding)
{
    m_impl->m_bAsyncDecoding = bDecoding;
}

bool Image_WEBP::DelayDecode(uint32_t nMinFrameIndex, std::function<bool(void)> IsAborted, bool* bDecodeError)
{
    if (!IsDelayDecodeEnabled()) {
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
    if (!PrepareDecodeData()) {
        m_impl->m_bDecodeError = true;
        if (bDecodeError != nullptr) {
            *bDecodeError = true;
        }
        m_impl->m_bAsyncDecoding = false;
        return false;
    }
    const size_t nFrameCount = (size_t)m_impl->m_nFrameCount;

    bool bRet = true;
    float fImageSizeScale = m_impl->m_fImageSizeScale;    
    while (((IsAborted == nullptr) || !IsAborted()) &&
           (nMinFrameIndex >= (m_impl->m_frames.size() + m_impl->m_delayFrames.size())) &&
           ((m_impl->m_frames.size() + m_impl->m_delayFrames.size()) < nFrameCount)) {
        //每次解码一帧图片
        const size_t nFrameIndex = m_impl->m_delayFrames.size() + m_impl->m_frames.size();
        AnimationFramePtr pNewAnimationFrame;
        if (m_impl->m_nFrameCount == 1) {
            //静态图片：解码阶段直接降采样
            pNewAnimationFrame = DecodeStaticImage();
        }
        else {
            pNewAnimationFrame = DecodeImage_WEBP(m_impl->m_pWebPAnimDecoder,
                                                  fImageSizeScale,
                                                  nFrameIndex,
                                                  m_impl->m_nPrevTimestamp);
        }
        if (pNewAnimationFrame != nullptr) {
            m_impl->m_delayFrames.push_back(pNewAnimationFrame);
        }
        else {
            bRet = false;
            m_impl->m_bDecodeError = true;
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
            break;
        }
    }

    m_impl->m_bAsyncDecoding = false;
    return bRet;
}

bool Image_WEBP::MergeDelayDecodeData()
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
        //如果解码完成，则释放图片资源
        if (m_impl->IsDecodeFinished()) {
            m_impl->ClearImageData();
        }
    }
    return bRet;
}

uint32_t Image_WEBP::GetWidth() const
{
    return m_impl->m_nWidth;
}

uint32_t Image_WEBP::GetHeight() const
{
    return m_impl->m_nHeight;
}

float Image_WEBP::GetImageSizeScale() const
{
    return m_impl->m_fImageSizeScale;
}

int32_t Image_WEBP::GetFrameCount() const
{
    return m_impl->m_nFrameCount;
}

int32_t Image_WEBP::GetLoopCount() const
{
    return m_impl->m_nLoops;
}

bool Image_WEBP::IsFrameDataReady(uint32_t nFrameIndex)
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

int32_t Image_WEBP::GetFrameDelayMs(uint32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    int32_t nDelayMs = 1000;
    if (nFrameIndex < m_impl->m_frames.size()) {
        AnimationFramePtr pFrame = m_impl->m_frames[nFrameIndex];
        if (pFrame != nullptr) {
            nDelayMs = pFrame->GetDelayMs();
        }
    }
    else if (!m_impl->m_frames.empty()) {
        AnimationFramePtr pFrame = m_impl->m_frames.back();
        if (pFrame != nullptr) {
            nDelayMs = pFrame->GetDelayMs();
        }
    }
    return nDelayMs;
}

bool Image_WEBP::ReadFrameData(int32_t nFrameIndex, const UiSize& /*szDestRectSize*/, AnimationFrame* pAnimationFrame)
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
            ASSERT(m_impl->m_delayFrames.empty());
            uint32_t nInitFrameIndex = (uint32_t)m_impl->m_frames.size();
            float fImageSizeScale = m_impl->m_fImageSizeScale;
            AnimationFramePtr pNewAnimationFrame;
            if (m_impl->m_nFrameCount == 1) {
                //静态图片：解码阶段直接降采样
                pNewAnimationFrame = DecodeStaticImage();
            }
            else {
                pNewAnimationFrame = DecodeImage_WEBP(m_impl->m_pWebPAnimDecoder,
                                                      fImageSizeScale,
                                                      nInitFrameIndex,
                                                      m_impl->m_nPrevTimestamp);
            }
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
            //如果解码完成，则释放图片资源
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
