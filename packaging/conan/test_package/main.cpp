#include "duilib/duilib.h"
#include "duilib/duilib_version.h"
#include "duilib/Core/GlobalManager.h"

#include <cstdio>
#include <filesystem>

#ifdef NIM_DUILIB_TEST_HAS_SDL3
    #include <SDL3/SDL.h>
#endif

#ifdef _WIN32
    #include <windows.h>
#endif

namespace {

// 资源随可执行文件一起安装，按 exe 所在目录查找，避免受当前工作目录影响。
// Resources are installed next to the executable, so locate them from the exe path.
std::filesystem::path ExecutableDir()
{
#ifdef _WIN32
    wchar_t buffer[MAX_PATH] = {};
    const DWORD length = ::GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if ((length > 0) && (length < MAX_PATH)) {
        return std::filesystem::path(buffer).parent_path();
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

// Conan 的 recipe 自测：确认包可被 find_package 找到、头文件与库可链接、
// 版本宏正确，且随包资源可用。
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
#ifdef NIM_DUILIB_TEST_HAS_SDL3
    {
        const int sdlVersion = SDL_GetVersion();
        std::printf("SDL3 version: %d.%d.%d\n",
                    SDL_VERSIONNUM_MAJOR(sdlVersion),
                    SDL_VERSIONNUM_MINOR(sdlVersion),
                    SDL_VERSIONNUM_MICRO(sdlVersion));
        if (sdlVersion < SDL_VERSIONNUM(3, 5, 2)) {
            std::printf("SDL3 version too old: 3.5.2 or newer required\n");
            return 1;
        }
    }
#endif
#ifdef _WIN32
    const std::filesystem::path loader = ExecutableDir() / "WebView2Loader.dll";
    if (!std::filesystem::exists(loader)) {
        std::printf("WebView2Loader.dll missing: %s\n", loader.string().c_str());
        return 1;
    }
    std::printf("WebView2Loader.dll ok: %s\n", loader.string().c_str());
#endif
    return 0;
}
