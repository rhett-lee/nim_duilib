# nim-duilib 的 vcpkg port
#
# Skia 是 nim_duilib 的私有依赖：上游直接编译 Skia 源码树中的少量 tools/*.cpp，
# 并链接预编译的静态库。本 port 因此自己下载 Skia 源码、叠加仓库自带的补丁归档、
# 用归档内自带的 gn/ninja 编译，产物并入本包；下游只看到 nim_duilib::duilib。
#
# 补丁归档（build/skia_patch/*.src.zip）随 nim_duilib 源码一并发运，内含：
#   - 适配 Windows 的 gn 配置文件（gn/BUILDCONFIG.gn、gn/toolchain/BUILD.gn 等）
#   - vendors 的 expat 源码（skia_use_system_expat=false 时自编译）
#   - bin/gn.exe、bin/ninja.exe（避免依赖 CIPD 下载）
#
# 支持的平台：
#   Windows（x64 已实测安装 + 消费端运行；x86 同；arm64 只做出包与消费端编译）：
#     补丁归档自带的 bin/gn.exe、bin/ninja.exe 可直接用。
#   Linux（x64 为默认 triplet）：补丁归档没有 Unix 宿主工具，gn 必须用本机安装的，
#     ninja 由 vcpkg 提供；Skia 只生成 release 变体（<llvm|gcc>.<arch>.release）。
#     SDL3 在非 Windows 上是上游的强制依赖（cmake/duilib_root_options.cmake 强制
#     开启），因此非 Windows 统一依赖 vcpkg 的 sdl3 port；Linux 只启用 x11 + wayland
#     两个特性——duilib 不使用 SDL 的音频/手柄接口，关掉默认特性可以避开
#     alsa/pulseaudio/pipewire/dbus/udev 这一整条重依赖（91 个包降到十几个）。
#   macOS：静态链路与 Linux 相同（libduilib.a + Skia 的 .a），只有 gn 参数不同——
#     字体后端用 Skia 原生的 CoreText，不设 fontconfig/freetype。x11/wayland 特性带
#     platform 限定，macOS 上只用 SDL3 的核心（Cocoa 后端）。x64-osx 已实测（Intel +
#     虚拟机，安装 + 消费端运行）；arm64-osx 为交叉编译通过，真机运行待补充。
#
# SDL3 在 Windows 是可选特性 `sdl3`（默认关闭）：开启后依赖 vcpkg 的 sdl3 port，
# 并把 <installed>/<triplet> 作为上游要求的“单前缀”传入（DUILIB_SDL_ROOT）。

cmake_minimum_required(VERSION 3.25)

# 上游安装规则是单配置的：未指定 VCPKG_BUILD_TYPE 时只构建/安装 Release。
# Debug 需在 overlay triplet 里设置 DUILIB_VCPKG_DEBUG_ONLY=ON 并装到独立安装根。
# 不在 triplet 里直接写 VCPKG_BUILD_TYPE=debug：那样 sdl3 等依赖也会进入单配置
# Debug 构建，而 vcpkg 的 sdl3 配方会删除 debug/include，导致下游拿不到 SDL3 头文件。
# 不设置 VCPKG_BUILD_TYPE 时依赖按标准多配置构建（头文件在 include，Debug 库在
# debug/lib），本 port 再仅构建 Debug 并合并出可用的 SDL3 前缀。
if(DUILIB_VCPKG_DEBUG_ONLY)
    set(VCPKG_BUILD_TYPE debug)
elseif(NOT DEFINED VCPKG_BUILD_TYPE)
    set(VCPKG_BUILD_TYPE release)
endif()
if(VCPKG_BUILD_TYPE STREQUAL "debug" AND NOT DUILIB_VCPKG_DEBUG_ONLY
   AND "sdl3" IN_LIST FEATURES)
    message(FATAL_ERROR
        "Debug + sdl3 不能用 triplet 的 VCPKG_BUILD_TYPE=debug："
        "vcpkg 的 sdl3 单配置 Debug 包会删除 debug/include。"
        "请把 overlay triplet 改为 set(DUILIB_VCPKG_DEBUG_ONLY ON)。")
endif()

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO rhett-lee/nim_duilib
    REF "v${VERSION}"
    SHA512 59ea7384b929f51c107444f563e2563418ea502f1f392ce3eccad908021166e8f2ce8263764990c6773690ae1c790925f3ea358e2f7648dfb5c03f1568463dc6
    HEAD_REF develop
)

# ---------------------------------------------------------------------------
# 私有依赖 Skia：下载阶段取源码（SHA512 校验），构建阶段离线编译
# ---------------------------------------------------------------------------
# 版本与 cmake/third_party_versions.json 的 skia.default 保持一致。
set(_duilib_skia_commit "e46ba84356043800523c401eaec9ecfd5cb67539")

vcpkg_from_github(
    OUT_SOURCE_PATH _skia_source
    REPO google/skia
    REF "${_duilib_skia_commit}"
    SHA512 a289d31105ba1b076ad5961406ee5867b2027bb452b3aa273b04c361d4836ba102dbe42d715e45e02e2a66c56e57eff3219847f9e449166490b6ae9dd7d46089
)

# 补丁归档来自 nim_duilib 源码（已由 SOURCE_PATH 的 SHA512 覆盖），这里再按
# 清单里的 sha256 复核一次，避免清单与归档不配套（与上游 deps 流程同一校验）。
set(_skia_patch "${SOURCE_PATH}/build/skia_patch/skia.2026-10-30.src.zip")
if(NOT EXISTS "${_skia_patch}")
    message(FATAL_ERROR "nim_duilib 源码缺少 Skia 补丁归档：${_skia_patch}")
endif()
file(SHA256 "${_skia_patch}" _skia_patch_sha256)
string(TOLOWER "${_skia_patch_sha256}" _skia_patch_sha256)
if(NOT _skia_patch_sha256 STREQUAL
   "a0f08689f5340931a5642140b008a4dfd7f0d4ae3a8539e3383efc551f7945db")
    message(FATAL_ERROR
        "Skia 补丁归档与版本清单不一致：${_skia_patch}\n"
        "  期望 a0f08689f5340931a5642140b008a4dfd7f0d4ae3a8539e3383efc551f7945db\n"
        "  实际 ${_skia_patch_sha256}")
endif()
file(ARCHIVE_EXTRACT INPUT "${_skia_patch}" DESTINATION "${_skia_source}")

# gn 的脚本入口固定调用 python3（不认 python / py -3），改用 vcpkg 提供的解释器。
vcpkg_find_acquire_program(PYTHON3)
vcpkg_replace_string("${_skia_source}/.gn"
    "script_executable = \"python3\""
    "script_executable = \"${PYTHON3}\""
    IGNORE_UNCHANGED)
# 该行本身位于 gn 的字符串常量里，替换进去的路径必须带转义引号（\"），
# 否则 gn 解析时报 Invalid token（与 vcpkg 官方 skia port 的写法一致）。
vcpkg_replace_string("${_skia_source}/gn/toolchain/BUILD.gn"
    "python3 "
    "\\\"${PYTHON3}\\\" "
    IGNORE_UNCHANGED)

# ---------------------------------------------------------------------------
# 变体目录名与运行库
# ---------------------------------------------------------------------------
# 目录名必须落在 cmake/duilib_skia_variants.cmake 的候选规则内，否则配置期的
# 依赖检查会拒绝：
#   Windows：llvm.<arch>.<debug|release>[.md|.mdd]
#   Unix   ：<llvm|gcc>.<arch>.release（Skia 没有 Debug 变体，两配置共用）
# 这里的 llvm 是上游对“MSVC ABI + Windows”变体的既有命名，与 port 内实际使用的
# 编译器（cl.exe）无关，命名沿用上游规则是为了让上游 CMake 无需改动。
if(VCPKG_TARGET_IS_WINDOWS)
    set(_skia_variant_prefix "llvm.${VCPKG_TARGET_ARCHITECTURE}")
    if(VCPKG_CRT_LINKAGE STREQUAL "dynamic")
        set(_skia_release_variant "${_skia_variant_prefix}.release.md")
        set(_skia_debug_variant "${_skia_variant_prefix}.debug.mdd")
        set(_skia_runtime_release "/MD")
        set(_skia_runtime_debug "/MDd")
    else()
        set(_skia_release_variant "${_skia_variant_prefix}.release")
        set(_skia_debug_variant "${_skia_variant_prefix}.debug")
        set(_skia_runtime_release "/MT")
        set(_skia_runtime_debug "/MTd")
    endif()
else()
    # 与 cmake/duilib_skia_toolchain.cmake 的选择顺序一致：有 clang/clang++ 就用
    # （GCC 编译的 Skia 运行性能明显较差），否则回退 gcc/g++。变体名同时决定
    # gn 传入的 cc/cxx，二者必须一致，否则产物目录与编译器的命名会对不上。
    find_program(_skia_clang_hit clang PATHS ENV PATH NO_DEFAULT_PATH)
    find_program(_skia_clangxx_hit clang++ PATHS ENV PATH NO_DEFAULT_PATH)
    if(_skia_clang_hit AND _skia_clangxx_hit)
        set(_skia_variant_name "llvm")
        set(_skia_cc "clang")
        set(_skia_cxx "clang++")
    else()
        set(_skia_variant_name "gcc")
        set(_skia_cc "gcc")
        set(_skia_cxx "g++")
    endif()
    set(_skia_release_variant
        "${_skia_variant_name}.${VCPKG_TARGET_ARCHITECTURE}.release")
    # Unix 的 is_debug 恒为 false，Debug/Release 共用同一份 Skia 静态库
    set(_skia_debug_variant "${_skia_release_variant}")
endif()

# gn 参数与 cmake/duilib_deps_run.cmake 保持一致：只保留 SVG 渲染与内置 expat，
# 其余编解码器全部关闭；is_debug 恒为 false（Debug 变体只切换 CRT）。
set(_skia_gn_args
    "target_cpu=\"${VCPKG_TARGET_ARCHITECTURE}\""
    "is_trivial_abi=false"
    "is_official_build=true"
    "is_debug=false"
    "skia_use_libwebp_encode=false"
    "skia_use_libwebp_decode=false"
    "skia_use_libpng_encode=false"
    "skia_use_libpng_decode=false"
    "skia_use_zlib=false"
    "skia_use_libjpeg_turbo_encode=false"
    "skia_use_libjpeg_turbo_decode=false"
    "skia_enable_fontmgr_win_gdi=false"
    "skia_use_icu=false"
    "skia_use_xps=false"
    "skia_enable_pdf=false"
    "skia_use_wuffs=false"
    "skia_enable_svg=true"
    "skia_use_expat=true"
    "skia_use_system_expat=false"
    "skia_use_partition_alloc=false")

# 平台相关的 gn 参数，与 cmake/duilib_deps_run.cmake 保持一致：
#   Windows：MSVC 工具链，字体后端 DirectWrite
#   Linux  ：gcc_like 工具链 + fontconfig/freetype（Skia 通过 pkg-config 找系统库）
#   macOS  ：gcc_like 工具链，字体后端用 Skia 原生的 CoreText，不设 fontconfig/freetype
if(VCPKG_TARGET_IS_OSX)
    list(APPEND _skia_gn_args
        "cc=\"${_skia_cc}\""
        "cxx=\"${_skia_cxx}\"")
elseif(NOT VCPKG_TARGET_IS_WINDOWS)
    list(APPEND _skia_gn_args
        "cc=\"${_skia_cc}\""
        "cxx=\"${_skia_cxx}\""
        "skia_enable_fontmgr_fontconfig=true"
        "skia_use_freetype=true")
endif()

# ---------------------------------------------------------------------------
# gn / ninja
#
# 补丁归档只带 Windows 宿主可执行文件（bin/gn.exe、bin/ninja.exe）：Unix 上
# gn 需要构建机自行安装（vcpkg 没有稳定的 gn 获取渠道），ninja 由 vcpkg 提供。
# ---------------------------------------------------------------------------
if(VCPKG_TARGET_IS_WINDOWS)
    set(_skia_gn "${_skia_source}/bin/gn.exe")
    set(_skia_ninja "${_skia_source}/bin/ninja.exe")
else()
    vcpkg_find_acquire_program(NINJA)
    set(_skia_ninja "${NINJA}")
    find_program(_skia_gn_hit gn)
    if(NOT _skia_gn_hit)
        message(FATAL_ERROR
            "未找到 gn：Unix 上编译 Skia 必须使用本机安装的 gn"
            "（补丁归档只带 Windows 的 bin/gn.exe）。\n"
            "  请先安装 gn（Debian/Ubuntu: apt install generate-ninja 或 gn；"
            "Arch: pacman -S gn；macOS: brew install gn；"
            "或从 https://gn.googlesource.com/gn 自建），并确保它在 PATH 中。")
    endif()
    set(_skia_gn "${_skia_gn_hit}")
endif()

# ---------------------------------------------------------------------------
# port 内编译 Skia（每个配置一个变体目录，构建阶段不联网）
# ---------------------------------------------------------------------------
foreach(_skia_config IN ITEMS debug release)
    if(DEFINED VCPKG_BUILD_TYPE AND NOT VCPKG_BUILD_TYPE STREQUAL _skia_config)
        continue()
    endif()
    # Unix 只有 release 变体（is_debug 恒为 false），两个配置各编一次毫无意义
    if(NOT VCPKG_TARGET_IS_WINDOWS AND _skia_config STREQUAL "debug")
        continue()
    endif()
    if(_skia_config STREQUAL "debug")
        set(_skia_variant "${_skia_debug_variant}")
        set(_skia_runtime "${_skia_runtime_debug}")
    else()
        set(_skia_variant "${_skia_release_variant}")
        set(_skia_runtime "${_skia_runtime_release}")
    endif()

    # extra_cflags 里的运行库开关（/MT、/MD 等）随配置变化，必须在循环内拼装；
    # Linux 没有 CRT 切换，改为补上 freetype 的头文件搜索目录；
    # macOS 用 CoreText，既无 CRT 也无需 freetype 头文件目录。
    if(VCPKG_TARGET_IS_WINDOWS)
        set(_skia_extra_cflags
            "extra_cflags=[\"-DSK_DISABLE_LEGACY_PNG_WRITEBUFFER\",\"${_skia_runtime}\"]")
    elseif(VCPKG_TARGET_IS_OSX)
        set(_skia_extra_cflags
            "extra_cflags=[\"-DSK_DISABLE_LEGACY_PNG_WRITEBUFFER\"]")
    else()
        set(_skia_extra_cflags
            "extra_cflags=[\"-DSK_DISABLE_LEGACY_PNG_WRITEBUFFER\",\"-I/usr/local/include/freetype2\",\"-I/usr/local/include\"]")
    endif()

    string(JOIN " " _skia_args ${_skia_gn_args} "${_skia_extra_cflags}")

    vcpkg_execute_required_process(
        COMMAND "${_skia_gn}" gen "out/${_skia_variant}" "--args=${_skia_args}"
        WORKING_DIRECTORY "${_skia_source}"
        LOGNAME "skia-gn-${_skia_config}-${TARGET_TRIPLET}"
    )
    vcpkg_execute_required_process(
        COMMAND "${_skia_ninja}" -C "out/${_skia_variant}" -j "${VCPKG_CONCURRENCY}"
        WORKING_DIRECTORY "${_skia_source}"
        LOGNAME "skia-build-${_skia_config}-${TARGET_TRIPLET}"
    )
endforeach()

# ---------------------------------------------------------------------------
# 配置 duilib
# ---------------------------------------------------------------------------
# 动态库/静态库由 triplet 的 BUILD_SHARED_LIBS 决定：上游 DUILIB_DLL 的默认值
# 跟随它，这里不再人工翻译。
if(VCPKG_LIBRARY_LINKAGE STREQUAL "dynamic" AND NOT VCPKG_TARGET_IS_WINDOWS)
    message(FATAL_ERROR "nim-duilib 的动态库模式仅支持 Windows MSVC。")
endif()

# 运行库仍由 DUILIB_MD 单独控制，必须与 triplet 的 CRT 一致，否则下游 LNK2038。
if(VCPKG_CRT_LINKAGE STREQUAL "dynamic")
    set(_duilib_md ON)
else()
    set(_duilib_md OFF)
endif()

# duilib 的库输出目录固定为 <源码>/lib/<arch>/<Config>，而 vcpkg 的所有
# triplet 共用同一份源码副本；先清空，避免不同 CRT（/MT 与 /MD）的产物互混
# 造成 LNK4098 / LNK1169。
file(REMOVE_RECURSE "${SOURCE_PATH}/lib")

# ---------------------------------------------------------------------------
# SDL3（Windows 上是可选特性，非 Windows 上是强制依赖）
#
# 上游从“单前缀”取 SDL3：<prefix>/include/SDL3/SDL.h 加 <prefix>/lib 下的
# SDL3-static.lib / libSDL3.a（共享库为 SDL3.lib / libSDL3.so）。vcpkg 的 sdl3
# port 在 <installed>/<triplet> 下正好是这个布局，直接把它作为 DUILIB_SDL_ROOT
# 传入即可，不需要任何本地旁路。
#
# 非 Windows：cmake/duilib_root_options.cmake 强制 DUILIB_ENABLE_SDL=ON，SDL3 由
# vcpkg.json 里带条件的顶层依赖引入，这里始终按“已开启”配置。
# ---------------------------------------------------------------------------
set(_duilib_sdl_options "")
set(_duilib_sdl_prefix "${CURRENT_INSTALLED_DIR}")
if(VCPKG_TARGET_IS_WINDOWS)
    if("sdl3" IN_LIST FEATURES)
        if(VCPKG_BUILD_TYPE STREQUAL "debug" AND DUILIB_VCPKG_DEBUG_ONLY)
            # 标准多配置安装中头文件在 <root>/include、Debug 库在 <root>/debug/lib；
            # 上游单前缀查找要求两者同目录，这里在 buildtrees 下合并临时前缀。
            if(NOT EXISTS "${CURRENT_INSTALLED_DIR}/include/SDL3/SDL.h")
                message(FATAL_ERROR "sdl3 缺少头文件：${CURRENT_INSTALLED_DIR}/include/SDL3/SDL.h")
            endif()
            if(NOT EXISTS "${CURRENT_INSTALLED_DIR}/debug/lib")
                message(FATAL_ERROR "sdl3 缺少 Debug 库目录：${CURRENT_INSTALLED_DIR}/debug/lib")
            endif()
            set(_duilib_sdl_prefix "${CURRENT_BUILDTREES_DIR}/sdl3-debug-prefix")
            file(REMOVE_RECURSE "${_duilib_sdl_prefix}")
            file(MAKE_DIRECTORY "${_duilib_sdl_prefix}/lib")
            file(COPY "${CURRENT_INSTALLED_DIR}/include"
                 DESTINATION "${_duilib_sdl_prefix}")
            file(COPY "${CURRENT_INSTALLED_DIR}/debug/lib/"
                 DESTINATION "${_duilib_sdl_prefix}/lib")
        endif()
        list(APPEND _duilib_sdl_options
            -DDUILIB_ENABLE_SDL=ON
            -DDUILIB_SDL_ROOT=${_duilib_sdl_prefix}
            # SDL3 的库与头由 sdl3 port 安装在同一前缀，duilib 不再复制一份（会冲突）
            -DDUILIB_SDL_INSTALL=OFF
        )
    else()
        list(APPEND _duilib_sdl_options -DDUILIB_ENABLE_SDL=OFF)
    endif()
else()
    list(APPEND _duilib_sdl_options
        -DDUILIB_ENABLE_SDL=ON
        -DDUILIB_SDL_ROOT=${CURRENT_INSTALLED_DIR}
        -DDUILIB_SDL_INSTALL=OFF)
endif()

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DDUILIB_DEPS_MODE=off
        -DDUILIB_PREFLIGHT=OFF
        -DDUILIB_BUILD_TESTS=OFF
        -DDUILIB_BUILD_EXAMPLES=OFF
        -DDUILIB_ENABLE_CEF=OFF
        ${_duilib_sdl_options}
        -DDUILIB_SKIA_ROOT=${_skia_source}
        -DDUILIB_MD=${_duilib_md}
        # 上游 install() 规则：主目标 + 第三方静态库 + Skia + WebView2 +
        # 裁剪后的头文件 + resources + CMake 接入文件（share/nim_duilib）。
        -DDUILIB_INSTALL=ON
    OPTIONS_RELEASE
        -DCMAKE_BUILD_TYPE=Release
        -DDUILIB_SKIA_LIB_SUBPATH=${_skia_release_variant}
    OPTIONS_DEBUG
        -DCMAKE_BUILD_TYPE=Debug
        -DDUILIB_SKIA_LIB_SUBPATH=${_skia_debug_variant}
    # 这些变量只被 cmake/*.cmake 子模块读取（不在 CMakeLists.txt 里出现），
    # 不声明时 vcpkg 会按“未使用变量”告警。
    MAYBE_UNUSED_VARIABLES
        DUILIB_INSTALL
        DUILIB_SKIA_LIB_SUBPATH
        DUILIB_SDL_ROOT
        DUILIB_SDL_INSTALL
)
vcpkg_cmake_build()

# ---------------------------------------------------------------------------
# 安装：走上游的 cmake --install（install(EXPORT) 已提供 nim_duilib::duilib）
# ---------------------------------------------------------------------------
vcpkg_cmake_install()

# ---------------------------------------------------------------------------
# 非 Windows：改用 vcpkg 的 expat，丢弃 Skia 自带的 vendored expat
#
# Skia 以 skia_use_system_expat=false 编译，产物里带着自己那份 libexpat.a；上游安装
# 规则会把 Skia 的 *.a 全部装进包。而 vcpkg 的 expat port（随 wayland 等依赖链进入
# 同一前缀）也安装 lib/libexpat.a，post-build validation 会报
# “lib/libexpat.a ... in conflict with nim-duilib”。两者 API/ABI 兼容，配置脚本里的
# -lexpat 会解析到前缀里的那一份，因此这里删掉 Skia 的副本即可（expat 已在
# vcpkg.json 里声明为非 Windows 的依赖，保证一定存在）。Windows 不走这条路：
# 依赖树里没有 expat port，仍随包分发 Skia 自带的 expat.lib。
if(NOT VCPKG_TARGET_IS_WINDOWS)
    foreach(_duilib_install_root IN ITEMS
            "${CURRENT_PACKAGES_DIR}" "${CURRENT_PACKAGES_DIR}/debug")
        file(REMOVE "${_duilib_install_root}/lib/libexpat.a")
    endforeach()
endif()

# 单配置 Debug 包（triplet 里 VCPKG_BUILD_TYPE=debug）需要一次布局补齐：
# 1. vcpkg_cmake_install 把全部产物装到 <packages>/debug 下；
# 2. vcpkg_cmake_config_fixup 以 share/<name> 为权威副本，并删除
#    debug/share/<name> 里的 *Config.cmake / *ConfigVersion.cmake / *Targets.cmake；
# 3. 导入目标的 INTERFACE_INCLUDE_DIRECTORIES 是 ${_IMPORT_PREFIX}/include，
#    在 debug-only 布局下并不存在。
# 因此把 include / bin / share / lib 复制一份到包根（lib 同时留在 debug/lib，由 fixup
# 把 *_DEBUG 的导入位置改写到 debug/lib）。lib 也要复制：开启 sdl3 时依赖会把
# SDL3 的 Release 库放进包根 lib，Config 的存在性判断会停在根 lib 而不是 debug/lib，
# 从而找不到 duilib 或链到 Release SDL3；复制后包根 lib 也是完整的 Debug 库。
# 不做这一步时下游 find_package 直接失败（实测）。
if(VCPKG_BUILD_TYPE STREQUAL "debug")
    foreach(_duilib_dir IN ITEMS include bin share lib)
        if(EXISTS "${CURRENT_PACKAGES_DIR}/debug/${_duilib_dir}")
            file(COPY "${CURRENT_PACKAGES_DIR}/debug/${_duilib_dir}"
                 DESTINATION "${CURRENT_PACKAGES_DIR}")
        endif()
    endforeach()
endif()

# 包名是下划线 nim_duilib，port 名是连字符 nim-duilib，必须显式指定 PACKAGE_NAME
# 与 CONFIG_PATH；fixup 负责合并 debug/release 副本并改写其中的绝对路径。
vcpkg_cmake_config_fixup(PACKAGE_NAME nim_duilib CONFIG_PATH share/nim_duilib)

# 头文件与 share 由 Debug/Release 共用：删除 debug 树中的重复副本，否则
# post-build validation 会报 debug/include 与 debug/share 不应存在。
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/share")

# 静态库包也需要 bin/（运行期资源与 WebView2Loader.dll），且本 port 按
# VCPKG_BUILD_TYPE 单配置安装；两者都是有意设计，显式声明策略。
set(VCPKG_POLICY_DLLS_IN_STATIC_LIBRARY enabled)
set(VCPKG_POLICY_MISMATCHED_NUMBER_OF_BINARIES enabled)

# 下游使用说明
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage"
     DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")

# 许可证：nim_duilib 本体 + 包内一起分发的 Skia
vcpkg_install_copyright(FILE_LIST
    "${SOURCE_PATH}/LICENSE"
    "${_skia_source}/LICENSE"
)
