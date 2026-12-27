# nim-duilib 的 vcpkg port（草稿，尚未提交到 vcpkg 主仓库）
#
# 状态与已知差距见 docs/misc/Package-Manager-Recipes.md。
# 本 port 只负责“编译 + 按 SDK 布局安装”，依赖（Skia）必须由调用方预置：
# nim_duilib 会直接编译 Skia 源码树中的 tools/window/*.cpp 与
# tools/ganesh/gl/win/*，并从 <skia>/out/<变体>/ 链接静态库，
# 因此无法使用 vcpkg 已安装形态的 skia port。
#
# 使用前必须设置两个环境变量（示例见 docs/misc/Package-Manager-Recipes.md）：
#   NIM_DUILIB_SKIA_ROOT     Skia 源码树根目录（含 include/core/SkSurface.h）
#   NIM_DUILIB_SKIA_VARIANT  Skia 变体目录名，即 <skia>/out/ 下的子目录名
#                            （如 llvm.x64.release，可用 build.py deps 生成）

cmake_minimum_required(VERSION 3.24)

# 本地验证通道：设置 NIM_DUILIB_SOURCE_DIR 时直接用该目录作为源码树，
# 跳过下载与校验（用于在没有网络/未填 SHA512 时验证构建与安装逻辑）。
# 提交到 vcpkg 主仓库前必须删除本分支。
if(DEFINED ENV{NIM_DUILIB_SOURCE_DIR} AND NOT "$ENV{NIM_DUILIB_SOURCE_DIR}" STREQUAL "")
    set(SOURCE_PATH "$ENV{NIM_DUILIB_SOURCE_DIR}")
    message(STATUS "nim-duilib: 使用本地源码 ${SOURCE_PATH}（跳过 vcpkg_from_github）")
    if(NOT EXISTS "${SOURCE_PATH}/build/pack.py")
        message(FATAL_ERROR "NIM_DUILIB_SOURCE_DIR 不是有效的 nim_duilib 源码树：${SOURCE_PATH}")
    endif()
else()
    vcpkg_from_github(
        OUT_SOURCE_PATH SOURCE_PATH
        REPO rhett-lee/nim_duilib
        REF "v${VERSION}"
        SHA512 1260e44e0a9859f5736803aefcf7db56fe4dce0246d578e46c96e9d9080614b2e7640071ccc1582267053a28cc5f970f6eff8c8a6cebfa892f5d2301dd45a8b7
        HEAD_REF develop
    )
endif()

# ---------------------------------------------------------------------------
# 依赖：Skia 预置检查
# ---------------------------------------------------------------------------
set(_skia_root "$ENV{NIM_DUILIB_SKIA_ROOT}")
set(_skia_variant "$ENV{NIM_DUILIB_SKIA_VARIANT}")

# vcpkg 构建 port 时会过滤环境变量，因此本地验证时可用端口目录内的
# skia-path.txt（第一行 = Skia 源码树，第二行 = out/ 下的变体名）代替
# 环境变量。提交到 vcpkg 主仓库前必须删除该旁路。
if((NOT _skia_root OR NOT _skia_variant)
   AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/skia-path.txt")
    file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/skia-path.txt" _skia_lines)
    list(LENGTH _skia_lines _skia_line_count)
    if(_skia_line_count GREATER_EQUAL 2)
        list(GET _skia_lines 0 _skia_root)
        list(GET _skia_lines 1 _skia_variant)
    endif()
endif()

if(NOT _skia_root OR NOT EXISTS "${_skia_root}/include/core/SkSurface.h")
    message(FATAL_ERROR
        "nim-duilib 需要预置 Skia 源码树：请设置环境变量 NIM_DUILIB_SKIA_ROOT "
        "指向包含 include/core/SkSurface.h 的目录。")
endif()
# Skia 变体必须与本次构建的配置和 CRT 保持一致，否则下游链接会报 LNK2038。
# 变体命名规则：<prefix>.release / <prefix>.release.md / <prefix>.debug / <prefix>.debug.mdd
set(_skia_prefix "${_skia_variant}")
string(REGEX REPLACE "\\.release\\.md$|\\.debug\\.mdd$|\\.release$|\\.debug$" "" _skia_prefix "${_skia_variant}")
if(_skia_prefix STREQUAL _skia_variant)
    # 非标准变体名，不做猜测，沿用调用方提供的值
    set(_skia_variant_wanted "${_skia_variant}")
elseif(VCPKG_BUILD_TYPE STREQUAL "debug")
    if(VCPKG_CRT_LINKAGE STREQUAL "dynamic")
        set(_skia_variant_wanted "${_skia_prefix}.debug.mdd")
    else()
        set(_skia_variant_wanted "${_skia_prefix}.debug")
    endif()
else()
    if(VCPKG_CRT_LINKAGE STREQUAL "dynamic")
        set(_skia_variant_wanted "${_skia_prefix}.release.md")
    else()
        set(_skia_variant_wanted "${_skia_prefix}.release")
    endif()
endif()
if(NOT _skia_variant_wanted STREQUAL _skia_variant)
    if(IS_DIRECTORY "${_skia_root}/out/${_skia_variant_wanted}")
        set(_skia_variant "${_skia_variant_wanted}")
    else()
        message(WARNING
            "Skia 变体与 triplet 不匹配：期望 ${_skia_variant_wanted}，实际只有 "
            "${_skia_variant}；下游链接可能出现 LNK2038，请先构建对应变体。")
    endif()
endif()

if(NOT _skia_variant OR NOT IS_DIRECTORY "${_skia_root}/out/${_skia_variant}")
    message(FATAL_ERROR
        "nim-duilib 需要预置 Skia 构建产物：请设置 NIM_DUILIB_SKIA_VARIANT 为 "
        "<skia>/out/ 下已构建的变体目录名。")
endif()

# ---------------------------------------------------------------------------
# 配置
# ---------------------------------------------------------------------------
# SDK 包是单配置的：一个 triplet 只构建并安装一种配置。
# 与 vcpkg 的常规做法（Release + Debug 同时提供）不同，Debug 需要在
# 单独 triplet 下以 VCPKG_BUILD_TYPE=debug 安装，见说明文档的“已知差距”。
if(VCPKG_BUILD_TYPE STREQUAL "debug")
    set(_duilib_config "Debug")
else()
    set(_duilib_config "Release")
endif()

# SDK 包是单配置的：未显式指定构建类型时，只构建并安装与 _duilib_config
# 一致的那一种，避免 vcpkg 默认同时构建 Release + Debug 造成重复编译。
if(NOT VCPKG_BUILD_TYPE)
    string(TOLOWER "${_duilib_config}" VCPKG_BUILD_TYPE)
endif()

# ---------------------------------------------------------------------------
# 编译
# ---------------------------------------------------------------------------
set(_duilib_sdl OFF)
if("sdl3" IN_LIST FEATURES)
    set(_duilib_sdl ON)
endif()
# 非 Windows 平台的 SDL 被强制开启（cmake/duilib_root_options.cmake），
# 因此 vcpkg.json 把 sdl3 声明为非 Windows 的必需依赖。
if(NOT VCPKG_TARGET_IS_WINDOWS)
    set(_duilib_sdl ON)
endif()

# 动态库/静态库由 triplet 的 BUILD_SHARED_LIBS 决定：上游 DUILIB_DLL 的默认值
# 跟随它，这里不再人工翻译；只有 Windows MSVC 支持 DLL 模式。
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

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DDUILIB_DEPS_MODE=off
        -DDUILIB_PREFLIGHT=OFF
        -DDUILIB_BUILD_TESTS=OFF
        -DDUILIB_BUILD_EXAMPLES=OFF
        -DDUILIB_ENABLE_CEF=OFF
        -DDUILIB_ENABLE_SDL=${_duilib_sdl}
        -DDUILIB_SKIA_ROOT=${_skia_root}
        -DDUILIB_SKIA_LIB_SUBPATH=${_skia_variant}
        -DDUILIB_MD=${_duilib_md}
        # 上游 install() 规则：主目标 + 第三方静态库 + Skia/SDL3/WebView2 +
        # 裁剪后的头文件 + resources + CMake 接入文件（share/nim_duilib）。
        -DDUILIB_INSTALL=ON
    OPTIONS_RELEASE -DCMAKE_BUILD_TYPE=Release
    OPTIONS_DEBUG -DCMAKE_BUILD_TYPE=Debug
    # duilib 的 CMake 只在内部读取该变量，未声明为 cache 选项，
    # 声明为 MAYBE_UNUSED 以避免 vcpkg 的“未使用变量”警告。
    MAYBE_UNUSED_VARIABLES DUILIB_SKIA_LIB_SUBPATH
)
vcpkg_cmake_build()

# ---------------------------------------------------------------------------
# 安装：走上游的 cmake --install（install(EXPORT) 已提供 nim_duilib::duilib）
#
# 不再需要 Python 打包脚本与 zip 中转：include/lib/bin/share 一次装齐，
# CMake 接入文件落在 share/nim_duilib，因此也不再需要跳过 lib/cmake 位置检查。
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

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
