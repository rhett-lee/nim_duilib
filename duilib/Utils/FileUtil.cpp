#include "FileUtil.h"
#include "duilib/Utils/StringConvert.h"
#include <stdio.h>
#include <cstring>

namespace ui
{

/** 打开文件（Windows平台使用宽字符接口，其他平台使用本地编码接口）
* Windows平台的窄字符文件接口只能处理本地Ansi编码的路径，当路径中包含Ansi代码页无法表示的字符时（比如程序安装在中文目录、
* 且系统代码页不是中文代码页时），使用NativePathA()得到的路径可能为空或者内容已经丢失，导致文件打开失败；
* 而FilePath内部保存的是UTF16编码的路径，直接使用宽字符接口可以正确处理任意路径。
* @param [in] filePath 文件路径
* @param [in] mode 打开模式，比如"rb"、"w+b"
* @return 打开成功时返回文件指针，失败时返回nullptr
*/
static FILE* OpenFileForPath(const FilePath& filePath, const char* mode)
{
    ASSERT(!filePath.IsEmpty());
    if (filePath.IsEmpty()) {
        return nullptr;
    }
    FILE* f = nullptr;
#ifdef DUILIB_BUILD_FOR_WIN
    //Windows平台：使用宽字符接口，避免路径中的非Ansi字符导致打开失败
    const DStringW modeW(mode, mode + strlen(mode));
    ::_wfopen_s(&f, filePath.ToStringW().c_str(), modeW.c_str());
#else
    f = ::fopen(filePath.ToString().c_str(), mode);
#endif
    return f;
}

bool FileUtil::ReadFileData(const FilePath& filePath, std::vector<uint8_t>& fileData)
{
    //先清空输出数据，避免文件为空时返回true但保留调用方上次的旧数据
    fileData.clear();
    bool isReadOk = false;
    FILE* f = OpenFileForPath(filePath, "rb");

    if (f != nullptr) {
        isReadOk = true;
        //使用64位文件长度接口，避免超过2GB的文件在用32位ftell时获取大小失败
#ifdef DUILIB_BUILD_FOR_WIN
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = ::_ftelli64(f);
        ::fseek(f, 0, SEEK_SET);
#else
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = (int64_t)::ftello(f);
        ::fseek(f, 0, SEEK_SET);
#endif
        if (fileSize > 0) {
            fileData.resize((size_t)fileSize);
            size_t readLen = ::fread(fileData.data(), 1, fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(readLen == fileData.size());
            if (readLen != fileData.size()) {
                fileData.clear();
                isReadOk = false;
            }
        }
        ::fclose(f);
    }
    return isReadOk;
}

bool FileUtil::ReadFileHeaderData(const FilePath& filePath, uint32_t nReadSize, std::vector<uint8_t>& fileHeaderData)
{
    ASSERT(nReadSize > 0);
    if (nReadSize == 0) {
        return false;
    }
    //先清空输出数据，避免文件为空时返回true但保留调用方上次的旧数据
    fileHeaderData.clear();
    bool isReadOk = false;
    FILE* f = OpenFileForPath(filePath, "rb");

    if (f != nullptr) {
        isReadOk = true;
        //使用64位文件长度接口，避免超过2GB的文件在用32位ftell时获取大小失败
#ifdef DUILIB_BUILD_FOR_WIN
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = ::_ftelli64(f);
        ::fseek(f, 0, SEEK_SET);
#else
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = (int64_t)::ftello(f);
        ::fseek(f, 0, SEEK_SET);
#endif
        if (fileSize > 0) {
            if ((uint64_t)nReadSize > (uint64_t)fileSize) {
                nReadSize = (uint32_t)fileSize;
            }
            fileHeaderData.resize((size_t)nReadSize);
            size_t readLen = ::fread(fileHeaderData.data(), 1, fileHeaderData.size(), f);
            ASSERT_UNUSED_VARIABLE(readLen == fileHeaderData.size());
            if (readLen != fileHeaderData.size()) {
                fileHeaderData.clear();
                isReadOk = false;
            }
        }
        ::fclose(f);
    }
    return isReadOk;
}

bool FileUtil::ReadFileDataToBuffer(const FilePath& filePath, void* buffer, size_t bufferSize, size_t& nReadSize)
{
    nReadSize = 0;
    ASSERT(buffer != nullptr);
    if ((buffer == nullptr) || (bufferSize == 0)) {
        return false;
    }
    FILE* f = OpenFileForPath(filePath, "rb");
    if (f == nullptr) {
        return false;
    }
    const size_t readLen = ::fread(buffer, 1, bufferSize, f);
    ::fclose(f);
    nReadSize = readLen;
    return readLen == bufferSize;
}

bool FileUtil::WriteFileData(const FilePath& filePath, const std::vector<uint8_t>& fileData)
{
    bool isWriteOk = false;
    FILE* f = OpenFileForPath(filePath, "w+b");

    if (f != nullptr) {
        //空内容时，文件已成功创建(或截断为空)，应视为写入成功
        isWriteOk = fileData.empty();
        if (!fileData.empty()) {
            size_t nWriteLen = ::fwrite(fileData.data(), 1, fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(nWriteLen == fileData.size());
            if (nWriteLen == fileData.size()) {
                isWriteOk = true;
            }
        }
        ::fclose(f);
    }
    return isWriteOk;
}

bool FileUtil::WriteFileData(const FilePath& filePath, const DStringW& fileData)
{
    bool isWriteOk = false;
    FILE* f = OpenFileForPath(filePath, "w+b");

    if (f != nullptr) {
        //空内容时，文件已成功创建(或截断为空)，应视为写入成功
        isWriteOk = fileData.empty();
        if (!fileData.empty()) {
            //按字符类型的实际大小写入，避免非Windows平台(wchar_t为4字节)时数据被截断
            size_t nWriteLen = ::fwrite(fileData.data(), sizeof(DStringW::value_type), fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(nWriteLen == fileData.size());
            if (nWriteLen == fileData.size()) {
                isWriteOk = true;
            }
        }
        ::fclose(f);
    }
    return isWriteOk;
}

bool FileUtil::WriteFileData(const FilePath& filePath, const DStringA& fileData)
{
    bool isWriteOk = false;
    FILE* f = OpenFileForPath(filePath, "w+b");

    if (f != nullptr) {
        //空内容时，文件已成功创建(或截断为空)，应视为写入成功
        isWriteOk = fileData.empty();
        if (!fileData.empty()) {
            size_t nWriteLen = ::fwrite(fileData.data(), 1, fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(nWriteLen == fileData.size());
            if (nWriteLen == fileData.size()) {
                isWriteOk = true;
            }
        }
        ::fclose(f);
    }
    return isWriteOk;
}

}//namespace ui
