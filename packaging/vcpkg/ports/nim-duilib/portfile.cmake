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
# 因此本 port 的平台范围是 Windows（x64 已实测安装 + 消费端运行；x86 同；arm64
# 只做出包与消费端编译，无真机运行）：gn.exe / ninja.exe 是 Windows 宿主可执行文件。
#
# SDL3 是可选特性 `sdl3`（默认关闭）：开启后依赖 vcpkg 的 sdl3 port，并把
# <installed>/<triplet> 作为上游要求的“单前缀”传入（DUILIB_SDL_ROOT）。

cmake_minimum_required(VERSION 3.24)

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO rhett-lee/nim_duilib
    REF "v${VERSION}"
    SHA512 1260e44e0a9859f5736803aefcf7db56fe4dce0246d578e46c96e9d9080614b2e7640071ccc1582267053a28cc5f970f6eff8c8a6cebfa892f5d2301dd45a8b7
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
# 目录名必须落在 cmake/duilib_skia_variants.cmake 的候选规则内
# （llvm.<arch>.<debug|release>[.md|.mdd]），否则配置期的依赖检查会拒绝；
# 这里的 llvm 是上游对“MSVC ABI + Windows”变体的既有命名，与 port 内实际使用的
# 编译器（cl.exe）无关，命名沿用上游规则是为了让上游 CMake 无需改动。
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

# ---------------------------------------------------------------------------
# port 内编译 Skia（每个配置一个变体目录，构建阶段不联网）
# ---------------------------------------------------------------------------
foreach(_skia_config IN ITEMS debug release)
    if(DEFINED VCPKG_BUILD_TYPE AND NOT VCPKG_BUILD_TYPE STREQUAL _skia_config)
        continue()
    endif()
    if(_skia_config STREQUAL "debug")
        set(_skia_variant "${_skia_debug_variant}")
        set(_skia_runtime "${_skia_runtime_debug}")
    else()
        set(_skia_variant "${_skia_release_variant}")
        set(_skia_runtime "${_skia_runtime_release}")
    endif()

    string(JOIN " " _skia_args ${_skia_gn_args}
        "extra_cflags=[\"-DSK_DISABLE_LEGACY_PNG_WRITEBUFFER\",\"${_skia_runtime}\"]")

    vcpkg_execute_required_process(
        COMMAND "${_skia_source}/bin/gn.exe" gen "out/${_skia_variant}" "--args=${_skia_args}"
        WORKING_DIRECTORY "${_skia_source}"
        LOGNAME "skia-gn-${_skia_config}-${TARGET_TRIPLET}"
    )
    vcpkg_execute_required_process(
        COMMAND "${_skia_source}/bin/ninja.exe" -C "out/${_skia_variant}" -j "${VCPKG_CONCURRENCY}"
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
# SDL3 可选特性（默认关闭；Windows 上 duilib 默认不开 SDL）
#
# 上游从“单前缀”取 SDL3：<prefix>/include/SDL3/SDL.h 加 <prefix>/lib 下的
# SDL3-static.lib（DLL 模式为 SDL3.lib + <prefix>/bin/SDL3.dll）。vcpkg 的 sdl3
# port 在 <installed>/<triplet> 下正好是这个布局，直接把它作为 DUILIB_SDL_ROOT
# 传入即可，不需要任何本地旁路。
# ---------------------------------------------------------------------------
set(_duilib_sdl_options "")
if("sdl3" IN_LIST FEATURES)
    list(APPEND _duilib_sdl_options
        -DDUILIB_ENABLE_SDL=ON
        -DDUILIB_SDL_ROOT=${CURRENT_INSTALLED_DIR}
        # SDL3 的库与头由 sdl3 port 安装在同一前缀，duilib 不再复制一份（会冲突）
        -DDUILIB_SDL_INSTALL=OFF
    )
else()
    list(APPEND _duilib_sdl_options -DDUILIB_ENABLE_SDL=OFF)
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

# 单配置 Debug 包（triplet 里 VCPKG_BUILD_TYPE=debug）需要一次布局补齐：
# 1. vcpkg_cmake_install 把全部产物装到 <packages>/debug 下；
# 2. vcpkg_cmake_config_fixup 以 share/<name> 为权威副本，并删除
#    debug/share/<name> 里的 *Config.cmake / *ConfigVersion.cmake / *Targets.cmake；
# 3. 导入目标的 INTERFACE_INCLUDE_DIRECTORIES 是 ${_IMPORT_PREFIX}/include，
#    在 debug-only 布局下并不存在。
# 因此把 include / bin / share 复制一份到包根（lib 仍留在 debug/lib，由 fixup 把
# *_DEBUG 的导入位置改写到 debug/lib）。不做这一步时下游 find_package 直接失败（实测）。
if(VCPKG_BUILD_TYPE STREQUAL "debug")
    foreach(_duilib_dir IN ITEMS include bin share)
        if(EXISTS "${CURRENT_PACKAGES_DIR}/debug/${_duilib_dir}")
            file(COPY "${CURRENT_PACKAGES_DIR}/debug/${_duilib_dir}"
                 DESTINATION "${CURRENT_PACKAGES_DIR}")
        endif()
    endforeach()
endif()

# 包名是下划线 nim_duilib，port 名是连字符 nim-duilib，必须显式指定 PACKAGE_NAME
# 与 CONFIG_PATH；fixup 负责合并 debug/release 副本并改写其中的绝对路径。
vcpkg_cmake_config_fixup(PACKAGE_NAME nim_duilib CONFIG_PATH share/nim_duilib)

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
