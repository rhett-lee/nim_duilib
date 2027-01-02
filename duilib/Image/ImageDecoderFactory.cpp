#include "ImageDecoderFactory.h"
#include "duilib/Utils/PerformanceUtil.h"
#include "duilib/Utils/FilePathUtil.h"
#include "duilib/Utils/StringUtil.h"

namespace ui 
{
ImageDecoderFactory::ImageDecoderFactory()
{
}

ImageDecoderFactory::~ImageDecoderFactory()
{
}

bool ImageDecoderFactory::AddImageDecoder(const std::shared_ptr<IImageDecoder>& pImageDecoder)
{
    ASSERT(pImageDecoder != nullptr);
    if (pImageDecoder == nullptr) {
        return false;
    }
    auto iter = std::find(m_imageDecoders.begin(), m_imageDecoders.end(), pImageDecoder);
    if (iter == m_imageDecoders.end()) {
        m_imageDecoders.push_back(pImageDecoder);
        return true;
    }
    return false;
}

bool ImageDecoderFactory::RemoveImageDecoder(const std::shared_ptr<IImageDecoder>& pImageDecoder)
{
    ASSERT(pImageDecoder != nullptr);
    if (pImageDecoder == nullptr) {
        return false;
    }
    auto iter = std::find(m_imageDecoders.begin(), m_imageDecoders.end(), pImageDecoder);
    if (iter != m_imageDecoders.end()) {
        m_imageDecoders.erase(iter);
        return true;
    }
    return false;
}

void ImageDecoderFactory::Clear()
{
    m_imageDecoders.clear();
}

std::unique_ptr<IImage> ImageDecoderFactory::LoadImageData(const ImageDecodeParam& decodeParam)
{
    PerformanceUtil statPerformance(_T("ImageDecoderFactory::LoadImageData"));
    const bool bHasFileData = (decodeParam.m_pFileData != nullptr) && !decodeParam.m_pFileData->empty(); //图片文件数据
    //图片文件路径：必须使用ToString()（编码跟随DString，非Unicode时为UTF-8），
    //不能用NativePathA()（非Unicode时为本地Ansi编码），否则含中文等字符的路径会被错误处理
    const DString imageFilePath = decodeParam.m_imageFilePath.ToString();
    ASSERT(!imageFilePath.empty() || bHasFileData);
    if (imageFilePath.empty() && !bHasFileData) {
        return nullptr;
    }

    //检查图片文件的字节数是否超过限制（防止图片解压炸弹；在解码前检查，避免读取超大文件）
    uint64_t nFileSize = bHasFileData ? (uint64_t)decodeParam.m_pFileData->size() : 0;
    if ((nFileSize == 0) && !imageFilePath.empty()) {
        nFileSize = decodeParam.m_imageFilePath.GetFileSize();
    }
    if (nFileSize > 0) {
        DString formatName = FilePathUtil::GetFileExtension(imageFilePath);
        StringUtil::MakeUpperString(formatName);
        if (!CheckImageFileSizeLimit(decodeParam.m_loadLimits, nFileSize,
                                     decodeParam.m_imageFilePath, formatName)) {
            return nullptr;
        }
    }

    //文件头数据，用做图片格式的签名校验
    const std::vector<uint8_t>& signatureData = bHasFileData ? *decodeParam.m_pFileData : decodeParam.m_fileHeaderData; 
    std::vector<std::shared_ptr<IImageDecoder>> untriedDecoders;//未尝试的解码器

    std::unique_ptr<IImage> pImageData;
    for (std::shared_ptr<IImageDecoder> pImageDecoder : m_imageDecoders) {
        ASSERT(pImageDecoder != nullptr);
        if (pImageDecoder == nullptr) {
            continue;
        }
        bool bCanDecode = false;
        if (!imageFilePath.empty()) {
            //文件名不为空, 优先按文件后缀匹配解码器
            if (pImageDecoder->CanDecode(imageFilePath)) {
                if (signatureData.empty()) {
                    bCanDecode = true;
                }
                else if (pImageDecoder->CanDecode(signatureData.data(), signatureData.size())) {                    
                    bCanDecode = true;
                }
            }
        }
        else if (!signatureData.empty()) {
            //文件名为空，按文件数据签名匹配解码器
            if (pImageDecoder->CanDecode(signatureData.data(), signatureData.size())) {
                bCanDecode = true;
            }
        }
        if (bCanDecode) {
            pImageData = pImageDecoder->LoadImageData(decodeParam);
            if (pImageData != nullptr) {
                break;
            }
            else if (bHasFileData && decodeParam.m_pFileData->empty()) {
                //使用文件数据加载图片文件时出错，不再尝试（一般是图片文件数据有问题）
                return nullptr;
            }
        }
        else {
            untriedDecoders.push_back(pImageDecoder);
        }
    }
    if ((pImageData == nullptr) && !signatureData.empty() && !untriedDecoders.empty()) {
        //如果按扩展名无法匹配，则按图片数据流尝试加载(从而使得扩展名与文件格式不一致的情况下，也能正常加载图片)
        for (std::shared_ptr<IImageDecoder> pImageDecoder : untriedDecoders) {
            if (pImageDecoder->CanDecode(signatureData.data(), signatureData.size())) {
                pImageData = pImageDecoder->LoadImageData(decodeParam);
                if (pImageData != nullptr) {
                    break;
                }
                else if (bHasFileData && decodeParam.m_pFileData->empty()) {
                    //使用文件数据加载图片文件时出错，不再尝试（一般是图片文件数据有问题）
                    break;
                }
            }
        }
    }
    return pImageData;
}

std::shared_ptr<IBitmap> ImageDecoderFactory::DecodeImageData(const ImageDecodeParam& decodeParam)
{
    std::shared_ptr<IBitmap> pBitmap;
    ImageDecodeParam newDecodeParam = decodeParam;
    newDecodeParam.m_bLoadAllFrames = false;//只加载单帧图片，不支持多帧
    newDecodeParam.m_bAsyncDecode = false;  //不支持异步线程解码
    std::shared_ptr<IImage> pImage = LoadImageData(newDecodeParam);
    if (!newDecodeParam.m_bLoadLimitExceeded) {
        ASSERT(pImage != nullptr); //图片加载失败时，断言（因超过图片加载限制被拒绝时不断言）
    }
    if (pImage != nullptr) {
        ASSERT((pImage->GetImageType() == ImageType::kImageBitmap) || (pImage->GetImageType() == ImageType::kImageSvg));
        if (pImage->GetImageType() == ImageType::kImageBitmap) {
            std::shared_ptr<IBitmapImage> pBitmapImage = pImage->GetImageBitmap();
            ASSERT(pBitmapImage != nullptr);
            if (pBitmapImage != nullptr) {
                pBitmap = pBitmapImage->GetBitmap(nullptr);
            }
        }
        else if (pImage->GetImageType() == ImageType::kImageSvg) {
            std::shared_ptr<ISvgImage> pSvgImage = pImage->GetImageSvg();
            ASSERT(pSvgImage != nullptr);
            if (pSvgImage != nullptr) {
                UiSize szImageSize(pImage->GetWidth(), pImage->GetHeight());                
                float fRealScaleX = 1.0f;
                float fRealScaleY = 1.0f;
                if ((newDecodeParam.m_rcMaxDestRectSize.cx > 0) && (pImage->GetWidth() > 0)) {
                    fRealScaleX = (float)newDecodeParam.m_rcMaxDestRectSize.cx / (float)pImage->GetWidth();
                }
                if ((newDecodeParam.m_rcMaxDestRectSize.cy > 0) && (pImage->GetHeight() > 0)) {
                    fRealScaleY = (float)newDecodeParam.m_rcMaxDestRectSize.cy / (float)pImage->GetHeight();
                }
                float fRealScale = std::max(fRealScaleX, fRealScaleY);
                if (!ui::IsFloatEqual(fRealScale, 1.0f)) {
                    szImageSize.cx = (int32_t)std::round(szImageSize.cx * fRealScale);
                    szImageSize.cy = (int32_t)std::round(szImageSize.cy * fRealScale);
                }
                pBitmap = pSvgImage->GetBitmap(szImageSize, decodeParam.m_svgReplaceColorCallback);
            }
        }
    }
    return pBitmap;
}

} // namespace ui
