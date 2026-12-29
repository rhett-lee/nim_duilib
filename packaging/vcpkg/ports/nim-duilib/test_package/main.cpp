#include "duilib/duilib.h"
#include "duilib/duilib_version.h"
#include "duilib/Core/GlobalManager.h"

#include <cstdio>
#include <filesystem>
#include <string>

#ifdef _WIN32
    #include <windows.h>
#elif defined(__APPLE__)
    #include <mach-o/dyld.h>
#endif

namespace {

// 资源随可执行文件一起安装，按 exe 所在目录查找，避免受当前工作目录影响。
std::filesystem::path ExecutableDir()
{
#ifdef _WIN32
    wchar_t buffer[MAX_PATH] = {};
    const DWORD length = ::GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if ((length > 0) && (length < MAX_PATH)) {
        return std::filesystem::path(buffer).parent_path();
    }
#elif defined(__APPLE__)
    // macOS 没有 /proc/self/exe：先用 _NSGetExecutablePath 取路径（首次调用只取长度），
    // 再规范化，避免 @rpath 或相对路径导致父目录判断错误。
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string buffer(size, '\0');
    if ((size > 0) && (_NSGetExecutablePath(buffer.data(), &size) == 0)) {
        std::error_code error;
        std::filesystem::path exe(buffer.c_str());
        exe = std::filesystem::weakly_canonical(exe, error);
        if (!error) {
            return exe.parent_path();
        }
    }
#else
    std::error_code error;
    const std::filesystem::path exe = std::filesystem::read_symlink("/proc/self/exe", error);
    if (!error) {
        return exe.parent_path();
    }
#endif
    return std::filesystem::current_path();
}

} // namespace

// vcpkg 的 port 自测：确认包可被 find_package 找到、头文件与库可链接、
// 版本宏正确，且随包资源能被 nim_duilib_copy_runtime(... RESOURCES) 复制。
int main()
{
    std::printf("duilib version: %d.%d.%d.%d\n",
                DUILIB_VER_MAJOR, DUILIB_VER_MINOR, DUILIB_VER_PATCH, DUILIB_VER_BUILD);

    ui::GlobalManager& manager = ui::GlobalManager::Instance();
    std::printf("GlobalManager address: %p\n", static_cast<const void*>(&manager));

    const std::filesystem::path theme = ExecutableDir() / "resources" / "themes" / "default" / "global.xml";
    if (!std::filesystem::exists(theme)) {
        std::printf("resources missing: %s\n", theme.string().c_str());
        return 1;
    }
    std::printf("resources ok: %s\n", theme.string().c_str());
    return 0;
}
