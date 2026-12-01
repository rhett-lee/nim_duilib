#include "ImageDecoder_Icon.h"
#include "duilib/Core/GlobalManager.h"
#include "duilib/Image/Image_Bitmap.h"

namespace ui
{
ImageDecoder_Icon::ImageDecoder_Icon()
{
}

ImageDecoder_Icon::~ImageDecoder_Icon()
{
}

DString ImageDecoder_Icon::GetFormatName() const
{
    return _T("ICON");
}

bool ImageDecoder_Icon::CanDecode(const DString& imageFilePath) const
{
    IconManager& iconManager = GlobalManager::Instance().Icon();
    if (iconManager.IsIconString(imageFilePath)) {
        uint32_t nIconID = iconManager.GetIconID(imageFilePath);
        if (!iconManager.IsImageString(nIconID)) {
            return true;
        }
    }
    return false;
}

bool ImageDecoder_Icon::CanDecode(const uint8_t* /*data*/, size_t /*dataLen*/) const
{
    return false;
}

std::unique_ptr<IImage> ImageDecoder_Icon::LoadImageData(const ImageDecodeParam& decodeParam)
{
    std::unique_ptr<IImage> pImage;
    IconManager& iconManager = GlobalManager::Instance().Icon();
    //图片文件路径：使用ToString()保持与DString一致的编码（非Unicode时为UTF-8），
    //避免NativePathA()返回的本地Ansi编码字符串与内部字符串编码不一致
    const DString imageFilePath = decodeParam.m_imageFilePath.ToString();
    if (iconManager.IsIconString(imageFilePath)) {
        uint32_t nIconID = iconManager.GetIconID(imageFilePath);
        if (!iconManager.IsImageString(nIconID)) {
            IconBitmapData bitmapData;
            if (iconManager.GetIconBitmapData(nIconID, bitmapData) && !bitmapData.m_bitmapData.empty() &&
                (bitmapData.m_nBitmapWidth > 0) && (bitmapData.m_nBitmapHeight > 0)) {
                float fImageSizeScale = decodeParam.m_fImageSizeScale;
                pImage = Image_Bitmap::MakeImage(bitmapData.m_nBitmapWidth, bitmapData.m_nBitmapHeight, bitmapData.m_bitmapData.data(), fImageSizeScale);
            }
        }
    }
    return pImage;
}

} //namespace ui
