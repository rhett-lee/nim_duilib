#ifndef UI_IMAGE_IMAGE_LOAD_LIMIT_H_
#define UI_IMAGE_IMAGE_LOAD_LIMIT_H_

#include "duilib/Core/UiTypes.h"
#include "duilib/Utils/FilePath.h"

namespace ui
{
/** 图片加载限制：防止图片解压炸弹（压缩文件很小、解码后像素内存极大）
*/
struct DUILIB_API ImageLoadLimits
{
    /** 单边最大宽度（像素）
    */
    uint32_t m_nMaxWidth = 16384;

    /** 单边最大高度（像素）
    */
    uint32_t m_nMaxHeight = 16384;

    /** 最大像素总数（单帧的宽 * 高），默认 32MP，RGBA 约 128MB
    */
    uint64_t m_nMaxPixels = 32ull << 20;

    /** 所有帧的像素总数上限（宽 * 高 * 帧数），默认 256MP，RGBA 约 1GB
    *   用于防止“单帧未超限但帧数过多”导致的总内存耗尽
    */
    uint64_t m_nMaxTotalPixels = 256ull << 20;

    /** 动画图片的最大帧数
    */
    uint32_t m_nMaxFrames = 512;

    /** 本地图片文件的最大字节数，默认 128MB
    */
    uint64_t m_nMaxFileSize = 128ull << 20;
};

/** 检查图片尺寸与帧数是否超过限制
* @param [in] limits 图片加载限制
* @param [in] nWidth 图片宽度（像素）
* @param [in] nHeight 图片高度（像素）
* @param [in] nFrameCount 图片帧数（单帧图片传 1）
* @param [in] imageFilePath 图片路径（仅用于日志）
* @param [in] formatName 图片格式名称（仅用于日志）
* @return 返回true表示未超过限制；返回false表示超过限制（会输出日志）
*/
DUILIB_API bool CheckImageSizeLimit(const ImageLoadLimits& limits,
                                    uint32_t nWidth,
                                    uint32_t nHeight,
                                    uint32_t nFrameCount,
                                    const FilePath& imageFilePath,
                                    const DString& formatName);

/** 检查图片文件的字节数是否超过限制
* @param [in] limits 图片加载限制
* @param [in] nFileSize 图片文件的字节数
* @param [in] imageFilePath 图片路径（仅用于日志）
* @param [in] formatName 图片格式名称（仅用于日志）
* @return 返回true表示未超过限制；返回false表示超过限制（会输出日志）
*/
DUILIB_API bool CheckImageFileSizeLimit(const ImageLoadLimits& limits,
                                        uint64_t nFileSize,
                                        const FilePath& imageFilePath,
                                        const DString& formatName);

/** 按限制等比缩小图片尺寸（用于SVG光栅化等无法拒绝、只能缩小的场景）
* @param [in] limits 图片加载限制
* @param [in,out] nWidth 图片宽度（像素）
* @param [in,out] nHeight 图片高度（像素）
*/
DUILIB_API void ScaleImageSizeToLimit(const ImageLoadLimits& limits,
                                      uint32_t& nWidth,
                                      uint32_t& nHeight);

} //namespace ui

#endif //UI_IMAGE_IMAGE_LOAD_LIMIT_H_
