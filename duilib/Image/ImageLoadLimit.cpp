#include "ImageLoadLimit.h"
#include "duilib/Utils/LogUtil.h"
#include "duilib/Utils/StringUtil.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ui
{
namespace
{
/** 获取用于日志显示的图片路径
*/
DString GetLogImagePath(const FilePath& imageFilePath)
{
    DString imagePath = imageFilePath.ToString();
    if (imagePath.empty()) {
        imagePath = _T("<memory>");
    }
    return imagePath;
}

} //namespace

bool CheckImageSizeLimit(const ImageLoadLimits& limits,
                         uint32_t nWidth,
                         uint32_t nHeight,
                         uint32_t nFrameCount,
                         const FilePath& imageFilePath,
                         const DString& formatName)
{
    //使用uint64_t计算，避免32位下 width * height 溢出后绕过检查
    const uint64_t nPixels = (uint64_t)nWidth * (uint64_t)nHeight;
    const uint64_t nFrames = (nFrameCount > 0) ? (uint64_t)nFrameCount : 1;
    const bool bWidthExceeded = (nWidth > 0) && (nWidth > limits.m_nMaxWidth);
    const bool bHeightExceeded = (nHeight > 0) && (nHeight > limits.m_nMaxHeight);
    const bool bPixelsExceeded = (nPixels > limits.m_nMaxPixels);
    //用除法比较，避免 nPixels * nFrames 溢出
    const bool bTotalPixelsExceeded = (nPixels > limits.m_nMaxTotalPixels / nFrames);
    const bool bFramesExceeded = (nFrameCount > limits.m_nMaxFrames);
    if (!bWidthExceeded && !bHeightExceeded && !bPixelsExceeded &&
        !bTotalPixelsExceeded && !bFramesExceeded) {
        return true;
    }

    //日志中的总像素数做饱和处理，避免溢出
    const uint64_t nTotalPixels = (nPixels > (UINT64_MAX / nFrames)) ? UINT64_MAX : (nPixels * nFrames);
    DString log = _T("[image] 拒绝加载：") + GetLogImagePath(imageFilePath);
    log += StringUtil::Printf(_T("（格式：%s，尺寸：%ux%u，帧数：%u，总像素：%llu，超过图片加载限制）"),
                              formatName.c_str(), nWidth, nHeight, nFrameCount,
                              (unsigned long long)nTotalPixels);
    LogUtil::OutputLine(log);
    return false;
}

bool CheckImageFileSizeLimit(const ImageLoadLimits& limits,
                             uint64_t nFileSize,
                             const FilePath& imageFilePath,
                             const DString& formatName)
{
    if (nFileSize <= limits.m_nMaxFileSize) {
        return true;
    }
    const uint32_t nFileSizeMb = (uint32_t)(nFileSize >> 20);
    const uint32_t nMaxFileSizeMb = (uint32_t)(limits.m_nMaxFileSize >> 20);
    DString log = _T("[image] 拒绝加载：") + GetLogImagePath(imageFilePath);
    log += StringUtil::Printf(_T("（格式：%s，文件大小：%uMB，超过上限：%uMB）"),
                              formatName.c_str(), nFileSizeMb, nMaxFileSizeMb);
    LogUtil::OutputLine(log);
    return false;
}

void ScaleImageSizeToLimit(const ImageLoadLimits& limits,
                           uint32_t& nWidth,
                           uint32_t& nHeight)
{
    if ((nWidth == 0) || (nHeight == 0)) {
        return;
    }
    const uint64_t nPixels = (uint64_t)nWidth * (uint64_t)nHeight;
    double fScale = 1.0;
    if (nWidth > limits.m_nMaxWidth) {
        fScale = std::min(fScale, (double)limits.m_nMaxWidth / (double)nWidth);
    }
    if (nHeight > limits.m_nMaxHeight) {
        fScale = std::min(fScale, (double)limits.m_nMaxHeight / (double)nHeight);
    }
    if (nPixels > limits.m_nMaxPixels) {
        fScale = std::min(fScale, std::sqrt((double)limits.m_nMaxPixels / (double)nPixels));
    }
    if (fScale >= 1.0) {
        return;
    }

    uint32_t nNewWidth = (uint32_t)std::floor((double)nWidth * fScale);
    uint32_t nNewHeight = (uint32_t)std::floor((double)nHeight * fScale);
    nNewWidth = std::max<uint32_t>(nNewWidth, 1);
    nNewHeight = std::max<uint32_t>(nNewHeight, 1);

    //浮点取整后可能仍略微超过像素上限，逐像素缩小较大的一边
    while (((uint64_t)nNewWidth * (uint64_t)nNewHeight) > limits.m_nMaxPixels) {
        if (nNewWidth >= nNewHeight) {
            if (nNewWidth <= 1) {
                break;
            }
            --nNewWidth;
        }
        else {
            if (nNewHeight <= 1) {
                break;
            }
            --nNewHeight;
        }
    }
    nWidth = nNewWidth;
    nHeight = nNewHeight;
}

} //namespace ui
