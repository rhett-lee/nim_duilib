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
# 架构与配置映射
# ---------------------------------------------------------------------------
if(VCPKG_TARGET_ARCHITECTURE STREQUAL "x64")
    set(_duilib_arch "x64")
elseif(VCPKG_TARGET_ARCHITECTURE STREQUAL "x86")
    set(_duilib_arch "x86")
elseif(VCPKG_TARGET_ARCHITECTURE STREQUAL "arm64")
    set(_duilib_arch "arm64")
else()
    message(FATAL_ERROR "不支持的架构：${VCPKG_TARGET_ARCHITECTURE}")
endif()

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

# 上游的 DLL 模式由 MSVC 属性表的 duilib_dll.flag 驱动，CMake 侧不产出
# 可用的共享库；triplet 要求动态库时直接给出可操作的提示。
# 上游用 DUILIB_DLL 切换 DLL 模式（隐式 /MD），用 DUILIB_MD 单独控制运行库，
# 两者都必须与 triplet 的库类型 / VCPKG_CRT_LINKAGE 对齐。
if(VCPKG_LIBRARY_LINKAGE STREQUAL "dynamic")
    if(NOT VCPKG_TARGET_IS_WINDOWS)
        message(FATAL_ERROR "nim-duilib 的动态库模式仅支持 Windows MSVC。")
    endif()
    set(_duilib_dll ON)
    set(_duilib_md ON)
else()
    set(_duilib_dll OFF)
    if(VCPKG_CRT_LINKAGE STREQUAL "dynamic")
        set(_duilib_md ON)
    else()
        set(_duilib_md OFF)
    endif()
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
        -DDUILIB_DLL=${_duilib_dll}
        # duilib 自身是静态库工程，DLL 模式由 DUILIB_DLL 单独控制，
        # 这里显式关闭 BUILD_SHARED_LIBS 以免 triplet 影响其它目标。
        -DBUILD_SHARED_LIBS=OFF
    OPTIONS_RELEASE -DCMAKE_BUILD_TYPE=Release
    OPTIONS_DEBUG -DCMAKE_BUILD_TYPE=Debug
    # duilib 的 CMake 只在内部读取该变量，未声明为 cache 选项，
    # 声明为 MAYBE_UNUSED 以避免 vcpkg 的“未使用变量”警告。
    MAYBE_UNUSED_VARIABLES DUILIB_SKIA_LIB_SUBPATH
)
vcpkg_cmake_build()

# ---------------------------------------------------------------------------
# 安装：复用仓库自身的 SDK 打包脚本，保证与 GitHub Release 资产同构
# （pack.py 负责头文件清单、库清单、CMake/VS 接入文件与元数据）
# ---------------------------------------------------------------------------
vcpkg_find_acquire_program(PYTHON3)

set(_sdk_out "${CURRENT_BUILDTREES_DIR}/sdk-${TARGET_TRIPLET}")
file(REMOVE_RECURSE "${_sdk_out}")

# --lib-dir 是“duilib 库目录”，即直接包含 duilib.lib / libduilib.a 的
# lib/<arch>/<Config>，不是仓库根的 lib/（后者只是各架构/配置的父目录）。
set(_duilib_lib_dir "${SOURCE_PATH}/lib/${_duilib_arch}/${_duilib_config}")

# MSVC 运行库必须与 triplet 的 CRT 链接方式一致，否则下游会出现 LNK2038：
# x64-windows（/MD）需要 .md 的 Skia 变体，x64-windows-static（/MT）用默认变体。
if(VCPKG_CRT_LINKAGE STREQUAL "dynamic")
    set(_duilib_msvc_runtime "md")
else()
    set(_duilib_msvc_runtime "mt")
endif()

vcpkg_execute_required_process(
    COMMAND "${PYTHON3}" "${SOURCE_PATH}/build/pack.py"
            --config "${_duilib_config}"
            --arch "${_duilib_arch}"
            --lib-dir "${_duilib_lib_dir}"
            --skia-lib-dir "${_skia_root}/out/${_skia_variant}"
            --msvc-runtime "${_duilib_msvc_runtime}"
            --out-dir "${_sdk_out}"
    WORKING_DIRECTORY "${SOURCE_PATH}"
    LOGNAME "pack-${TARGET_TRIPLET}"
)

file(GLOB _sdk_zips "${_sdk_out}/*.zip")
list(LENGTH _sdk_zips _sdk_zip_count)
if(NOT _sdk_zip_count EQUAL 1)
    message(FATAL_ERROR "SDK 打包脚本没有产出唯一的 zip：${_sdk_out}")
endif()
list(GET _sdk_zips 0 _sdk_zip)

set(_sdk_unpack "${CURRENT_BUILDTREES_DIR}/sdk-unpack-${TARGET_TRIPLET}")
file(REMOVE_RECURSE "${_sdk_unpack}")
file(ARCHIVE_EXTRACT INPUT "${_sdk_zip}" DESTINATION "${_sdk_unpack}")
file(GLOB _sdk_roots LIST_DIRECTORIES true "${_sdk_unpack}/*")
list(GET _sdk_roots 0 _sdk_root)

set(_install_prefix "${CURRENT_PACKAGES_DIR}")
if(_duilib_config STREQUAL "Debug")
    set(_install_prefix "${CURRENT_PACKAGES_DIR}/debug")
endif()

# include/lib/bin 是 SDK 的完整消费面：lib/cmake/nim_duilib 里的
# nim_duilibConfig.cmake 以“包根目录”为基准推导 include/lib/bin，
# 因此这里必须保持相对布局不变。
foreach(_subdir IN ITEMS include lib bin)
    if(EXISTS "${_sdk_root}/${_subdir}")
        file(INSTALL "${_sdk_root}/${_subdir}/" DESTINATION "${_install_prefix}/${_subdir}")
    endif()
endforeach()

# 静态库包也需要 bin/（运行期资源与 WebView2Loader.dll），且本 port 按
# VCPKG_BUILD_TYPE 单配置安装；两者都是有意设计，显式声明策略。
set(VCPKG_POLICY_DLLS_IN_STATIC_LIBRARY enabled)
set(VCPKG_POLICY_MISMATCHED_NUMBER_OF_BINARIES enabled)

# CMake 包配置保留在 lib/cmake/nim_duilib：
# nim_duilibConfig.cmake 以 ${CMAKE_CURRENT_LIST_DIR}/../../.. 推导包根，
# 且 CMake 只会按 <prefix>/lib/cmake/<包名> 查找（包名是下划线 nim_duilib，
# 而 port 名是连字符 nim-duilib），移动到 share/${PORT} 会导致找不到包。
# 上游补标准 install()/export 之前，用策略跳过这两项位置检查。
set(VCPKG_POLICY_SKIP_MISPLACED_CMAKE_FILES_CHECK enabled)
set(VCPKG_POLICY_SKIP_LIB_CMAKE_MERGE_CHECK enabled)

# 下游使用说明
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage"
     DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
