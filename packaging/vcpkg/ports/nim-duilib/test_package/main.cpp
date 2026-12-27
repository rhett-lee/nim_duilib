#include "duilib/duilib.h"
#include "duilib/duilib_version.h"
#include "duilib/Core/GlobalManager.h"

#include <cstdio>
#include <filesystem>

// vcpkg 的 port 自测：确认包可被 find_package 找到、头文件与库可链接、
// 版本宏正确，且随包资源能被 nim_duilib_copy_runtime(... RESOURCES) 复制。
int main()
{
    std::printf("duilib version: %d.%d.%d.%d\n",
                DUILIB_VER_MAJOR, DUILIB_VER_MINOR, DUILIB_VER_PATCH, DUILIB_VER_BUILD);

    ui::GlobalManager& manager = ui::GlobalManager::Instance();
    std::printf("GlobalManager address: %p\n", static_cast<const void*>(&manager));

    const std::filesystem::path theme = "resources/themes/default/global.xml";
    if (!std::filesystem::exists(theme)) {
        std::printf("resources missing: %s\n", theme.string().c_str());
        return 1;
    }
    std::printf("resources ok: %s\n", theme.string().c_str());
    return 0;
}
