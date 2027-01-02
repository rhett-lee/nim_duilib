# duilib：可搬运安装前缀的安装规则（cmake --install）
#
# 由根 CMakeLists.txt 在所有目标创建之后 include；仅在 DUILIB_INSTALL=ON 时生效
# （默认 OFF，既有构建流程与 pack.py 的发布流程完全不受影响）。
#
# 安装内容（对应 docs/misc/Install-Export-Assessment.md 的 S1）：
#   - 主目标 duilib 与 4 个第三方静态库
#   - 预编译 Skia（out/<variant> 下全部 .lib/.a）与 SDL3（库 + 头 + 运行期 DLL）
#   - WebView2 头、loader 库与运行期 DLL（仅 Windows）
#   - 裁剪后的对外头文件（裁剪规则与 build/pack.py 对齐）
#   - bin/resources
#   - CMake 接入文件四件套（Config / Helpers / PackageInfo / ConfigVersion）
#
# 明确不做（评估报告 D-1~D-5）：
#   - 多配置生成器：Skia/SDL3 路径是生成器表达式，install 没有稳定路径；
#   - CEF：安装规则尚未实现，而 Windows 上 CEF 默认开启，必须显式关闭；
#   - libjpeg-turbo：CMake 构建本就不链接它；
#   - 文档、许可证、msvc 接入文件、MANIFEST/SHA256SUMS/VERSION：由 pack.py 的
#     Release SDK 承担，安装树只是其子集。

include("${CMAKE_CURRENT_LIST_DIR}/duilib_i18n.cmake")

if(NOT DUILIB_INSTALL)
    return()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/duilib_skia_variants.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/duilib_sdl_variants.cmake")

# ---------------------------------------------------------------------------
# 范围检查（D-1 / D-2）
# ---------------------------------------------------------------------------
if(CMAKE_CONFIGURATION_TYPES)
    duilib_error("cmake.install_multi_config" "cmake.install_multi_config_hint")
endif()

if(DUILIB_ENABLE_CEF)
    duilib_error("cmake.install_cef_unsupported" "cmake.install_cef_unsupported_hint")
endif()

# ---------------------------------------------------------------------------
# 目录约定
#
# 不使用 GNUInstallDirs：固定 include/lib/bin 与 SDK 包、vcpkg 的布局一致，
# 避免 lib64、多架构前缀带来的路径差异。
# ---------------------------------------------------------------------------
set(_duilib_install_incdir "include")
set(_duilib_install_libdir "lib")
set(_duilib_install_bindir "bin")
# CMake 接入文件落在 share/nim_duilib：这是 CMake 与 vcpkg_cmake_config_fixup 的
# 标准落位（该 fixup 会把 lib/cmake 迁到这里）。发布 SDK 仍用
# lib/cmake/nim_duilib，配置脚本按“候选 + 存在性探测”同时兼容两者。
set(_duilib_install_cmakedir "share/nim_duilib")

set(_duilib_src_dir "${CMAKE_SOURCE_DIR}/duilib")
set(_duilib_pkg_dir "${CMAKE_BINARY_DIR}/duilib_install")
file(MAKE_DIRECTORY "${_duilib_pkg_dir}")

# ---------------------------------------------------------------------------
# 版本号：唯一来源 duilib/duilib_version.h（与 pack.py read_version 一致）
# ---------------------------------------------------------------------------
set(_duilib_version_header "${_duilib_src_dir}/duilib_version.h")
if(NOT EXISTS "${_duilib_version_header}")
    duilib_tf(_duilib_install_what "cmake.install_version_invalid"
              "path=${_duilib_version_header}")
    duilib_t("cmake.install_version_invalid_hint" _duilib_install_hint)
    duilib_error_values("${_duilib_install_what}" "${_duilib_install_hint}")
endif()
file(STRINGS "${_duilib_version_header}" _duilib_version_lines
     REGEX "^#define[ \t]+DUILIB_VER_(MAJOR|MINOR|PATCH|BUILD)[ \t]+[0-9]+")
set(DUILIB_INSTALL_VERSION "")
foreach(_duilib_version_part IN ITEMS MAJOR MINOR PATCH BUILD)
    set(_duilib_version_value "")
    foreach(_duilib_version_line IN LISTS _duilib_version_lines)
        if(_duilib_version_line MATCHES "DUILIB_VER_${_duilib_version_part}[ \t]+([0-9]+)")
            set(_duilib_version_value "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    if(_duilib_version_value STREQUAL "")
        duilib_tf(_duilib_install_what "cmake.install_version_invalid"
                  "path=${_duilib_version_header}")
        duilib_t("cmake.install_version_invalid_hint" _duilib_install_hint)
        duilib_error_values("${_duilib_install_what}" "${_duilib_install_hint}")
    endif()
    if(NOT DUILIB_INSTALL_VERSION STREQUAL "")
        string(APPEND DUILIB_INSTALL_VERSION ".")
    endif()
    string(APPEND DUILIB_INSTALL_VERSION "${_duilib_version_value}")
endforeach()

# ---------------------------------------------------------------------------
# 主目标与第三方静态库
# ---------------------------------------------------------------------------
if(NOT TARGET duilib)
    duilib_tf(_duilib_install_what "cmake.install_target_missing" "name=duilib")
    duilib_t("cmake.install_target_missing_hint" _duilib_install_hint)
    duilib_error_values("${_duilib_install_what}" "${_duilib_install_hint}")
endif()

# 导出集只在 Windows 建立：Unix 的静态 duilib 还链着未导出的 duilib-zlib 等目标
# （D-4：Unix 暂不进导出集）。配置脚本在缺少 nim_duilibTargets.cmake 时会退化为
# INTERFACE IMPORTED 目标，因此非 Windows 的安装树照样可用。
set(_duilib_install_export_args "")
if(DUILIB_OS_WINDOWS)
    set(_duilib_install_export_args EXPORT nim_duilibTargets)
endif()

install(TARGETS duilib ${_duilib_install_export_args}
        RUNTIME DESTINATION "${_duilib_install_bindir}"
        ARCHIVE DESTINATION "${_duilib_install_libdir}"
        LIBRARY DESTINATION "${_duilib_install_libdir}")

if(DUILIB_OS_WINDOWS)
    # 导出目标自带 IMPORTED_LOCATION 与 $<INSTALL_INTERFACE:include>，下游可用
    # $<TARGET_FILE:nim_duilib::duilib>；链接表（Skia/SDL3/系统库）仍由配置脚本追加。
    # 第三方静态库不进导出集（静态 duilib 不链接它们）。
    install(EXPORT nim_duilibTargets
            FILE nim_duilibTargets.cmake
            NAMESPACE nim_duilib::
            DESTINATION "${_duilib_install_cmakedir}")
else()
    duilib_msg("cmake.install_export_windows_only")
endif()

# 第三方静态库只安装文件、不进导出集：静态 duilib 不链接它们，链接表由
# nim_duilibConfig.cmake 追加（DUILIB_BUILD_THIRD_PARTY=OFF 时目标不存在）。
foreach(_duilib_tp IN ITEMS duilib-zlib duilib-png duilib-cximage duilib-webp)
    if(TARGET ${_duilib_tp})
        install(TARGETS ${_duilib_tp} ARCHIVE DESTINATION "${_duilib_install_libdir}")
    endif()
endforeach()

# ---------------------------------------------------------------------------
# Skia：整目录静态库（pack.py 同样整目录收集，不做白名单）
#
# 变体选择必须与构建期同源：显式 DUILIB_SKIA_LIB_SUBPATH 优先（portfile 就是这样
# 传入的），否则按 cmake/duilib_skia_variants.cmake 的候选规则取第一个存在的目录。
# 选错变体会把 /MT 与 /MD 的库混用，下游链接时直接 LNK2038。
# ---------------------------------------------------------------------------
set(_duilib_skia_dir "")
if(DEFINED DUILIB_SKIA_LIB_SUBPATH AND NOT "${DUILIB_SKIA_LIB_SUBPATH}" STREQUAL ""
   AND NOT DUILIB_SKIA_LIB_SUBPATH STREQUAL "OFF")
    set(_duilib_skia_dir "${DUILIB_SKIA_ROOT}/out/${DUILIB_SKIA_LIB_SUBPATH}")
else()
    if(DUILIB_OS_WINDOWS)
        set(_duilib_skia_platform "windows")
    else()
        set(_duilib_skia_platform "other")
    endif()
    duilib_skia_variant_candidates("${CMAKE_BUILD_TYPE}" "${_duilib_skia_platform}"
                                   "${DUILIB_TARGET_ARCH_RESOLVED}" "${DUILIB_MINGW}"
                                   _duilib_skia_candidates)
    foreach(_duilib_skia_candidate IN LISTS _duilib_skia_candidates)
        if(EXISTS "${DUILIB_SKIA_ROOT}/out/${_duilib_skia_candidate}")
            set(_duilib_skia_dir "${DUILIB_SKIA_ROOT}/out/${_duilib_skia_candidate}")
            break()
        endif()
    endforeach()
endif()

if(_duilib_skia_dir STREQUAL "" OR NOT IS_DIRECTORY "${_duilib_skia_dir}")
    duilib_tf(_duilib_install_what "cmake.install_skia_missing"
              "path=${DUILIB_SKIA_ROOT}/out")
    duilib_t("cmake.install_skia_missing_hint" _duilib_install_hint)
    duilib_error_values("${_duilib_install_what}" "${_duilib_install_hint}")
endif()

# 安装期再做一次 CRT 一致性校验：Skia 变体目录若带 .duilib-crt 标记（依赖准备阶段写入），
# 必须与当前工具链的 CRT 标识一致，否则装出来的包会混入另一套运行库的静态库。
# 这是 R-2 的最后一层兜底（构建期已有 duilib_common.cmake 的同名校验）。
if(EXISTS "${_duilib_skia_dir}/.duilib-crt")
    file(READ "${_duilib_skia_dir}/.duilib-crt" _duilib_skia_crt)
    string(STRIP "${_duilib_skia_crt}" _duilib_skia_crt)
    duilib_crt_id(_duilib_install_expected_crt)
    if(NOT _duilib_skia_crt STREQUAL _duilib_install_expected_crt)
        duilib_t("deps.crt_mismatch" _duilib_install_crt_what)
        duilib_t("deps.crt_mismatch_hint" _duilib_install_crt_hint)
        message(FATAL_ERROR
            "${_duilib_install_crt_what}:\n"
            "  ${_duilib_skia_dir}\n"
            "  ${_duilib_skia_crt} -> ${_duilib_install_expected_crt}\n"
            "  Hint: ${_duilib_install_crt_hint}")
    endif()
endif()

if(DUILIB_MINGW OR NOT DUILIB_OS_WINDOWS)
    # MinGW 与 Unix（Linux/macOS）的 Skia 产物都是 .a；MSVC 才是 .lib
    set(_duilib_skia_lib_glob "${_duilib_skia_dir}/*.a")
else()
    set(_duilib_skia_lib_glob "${_duilib_skia_dir}/*.lib")
endif()
file(GLOB _duilib_skia_libs "${_duilib_skia_lib_glob}")
if(NOT _duilib_skia_libs)
    duilib_tf(_duilib_install_what "cmake.install_skia_missing" "path=${_duilib_skia_dir}")
    duilib_t("cmake.install_skia_missing_hint" _duilib_install_hint)
    duilib_error_values("${_duilib_install_what}" "${_duilib_install_hint}")
endif()
install(FILES ${_duilib_skia_libs} DESTINATION "${_duilib_install_libdir}")

# ---------------------------------------------------------------------------
# SDL3：库 + 头 + 运行期 DLL
#
# 库名规则复用 duilib_sdl_lib_names()（静态 SDL3-static.lib / DLL 模式 SDL3.lib），
# 库目录复用 duilib_sdl_lib_dir()；不要在这里另写一份规则。
# ---------------------------------------------------------------------------
set(_duilib_install_has_sdl FALSE)
set(_duilib_install_sdl_kind "")
if(DUILIB_ENABLE_SDL)
    set(_duilib_sdl_platform "other")
    if(DUILIB_OS_WINDOWS)
        set(_duilib_sdl_platform "windows")
    elseif(DUILIB_OS_MACOS)
        set(_duilib_sdl_platform "macos")
    endif()

    # 依赖由外部包管理器提供（-DDUILIB_SDL_INSTALL=OFF，例如 vcpkg 的 sdl3 port
    # 已经把同样的库和头装进了自己的前缀）：不复制任何文件，否则与上游 port 的
    # 文件冲突；但仍按“依赖已就绪”写配置，消费端链接项与 DUILIB_SDL=1 保持不变。
    if(NOT DUILIB_SDL_INSTALL)
        set(_duilib_install_has_sdl TRUE)
        if(DUILIB_DLL)
            set(_duilib_install_sdl_kind "shared")
        else()
            set(_duilib_install_sdl_kind "static")
        endif()
    else()
        set(_duilib_sdl_lib "")
        if(NOT "${DUILIB_SDL_PREFIX}" STREQUAL "")
            duilib_sdl_lib_names("${DUILIB_MINGW}" _duilib_sdl_lib_names
                                 "${_duilib_sdl_platform}")
            duilib_sdl_lib_dir("${DUILIB_SDL_PREFIX}" "${_duilib_sdl_platform}"
                               _duilib_sdl_lib_dir)
            foreach(_duilib_sdl_name IN LISTS _duilib_sdl_lib_names)
                if(EXISTS "${_duilib_sdl_lib_dir}/${_duilib_sdl_name}")
                    set(_duilib_sdl_lib "${_duilib_sdl_lib_dir}/${_duilib_sdl_name}")
                    break()
                endif()
            endforeach()
        endif()

        if(_duilib_sdl_lib STREQUAL "" AND NOT DUILIB_OS_WINDOWS)
            # 非 Windows 默认就是共享 SDL3（deps 按 SDL_SHARED=ON 构建）：
            # 与 duilib_sdl_prefix_ready() 的口径一致，静态库缺失时装共享库。
            # 符号链接要单独重建（install(FILES) 会把链接解引用成多份实体）。
            file(GLOB _duilib_sdl_shared_files
                 "${_duilib_sdl_lib_dir}/libSDL3.so*"
                 "${_duilib_sdl_lib_dir}/libSDL3*.dylib")
            set(_duilib_sdl_shared_real "")
            set(_duilib_sdl_shared_links "")
            foreach(_duilib_sdl_shared IN LISTS _duilib_sdl_shared_files)
                if(IS_SYMLINK "${_duilib_sdl_shared}")
                    list(APPEND _duilib_sdl_shared_links "${_duilib_sdl_shared}")
                else()
                    list(APPEND _duilib_sdl_shared_real "${_duilib_sdl_shared}")
                endif()
            endforeach()
            if(NOT _duilib_sdl_shared_real STREQUAL "")
                install(FILES ${_duilib_sdl_shared_real}
                        DESTINATION "${_duilib_install_libdir}")
                foreach(_duilib_sdl_shared IN LISTS _duilib_sdl_shared_links)
                    file(READ_SYMLINK "${_duilib_sdl_shared}" _duilib_sdl_link_target)
                    get_filename_component(_duilib_sdl_link_name
                                           "${_duilib_sdl_shared}" NAME)
                    install(CODE "file(CREATE_LINK \"${_duilib_sdl_link_target}\"
                        \"\${CMAKE_INSTALL_PREFIX}/${_duilib_install_libdir}/${_duilib_sdl_link_name}\"
                        SYMBOLIC)")
                endforeach()
                set(_duilib_install_has_sdl TRUE)
                set(_duilib_install_sdl_kind "shared")
            endif()
        endif()

        if(_duilib_sdl_lib STREQUAL "")
            if(NOT _duilib_install_has_sdl)
                duilib_tf(_duilib_install_line "cmake.install_sdl_lib_missing"
                          "path=${DUILIB_SDL_PREFIX}")
                message(STATUS "${_duilib_install_line}")
            endif()
        else()
            install(FILES "${_duilib_sdl_lib}" DESTINATION "${_duilib_install_libdir}")
            set(_duilib_install_has_sdl TRUE)
            if(DUILIB_DLL)
                set(_duilib_install_sdl_kind "shared")
            else()
                set(_duilib_install_sdl_kind "static")
            endif()
        endif()

        # 头文件：duilib 的公共头不引用 SDL3，但 SDK 一直随包，示例也直接调用
        # SDL API，安装树保持与 SDK 一致。
        if(EXISTS "${DUILIB_SDL_PREFIX}/include/SDL3/SDL.h")
            install(DIRECTORY "${DUILIB_SDL_PREFIX}/include/SDL3"
                    DESTINATION "${_duilib_install_incdir}")
        endif()

        # 运行期 SDL3.dll：仅 DLL 模式，与 duilib.dll 同目录
        if(DUILIB_DLL AND NOT "${DUILIB_SDL_RUNTIME_DLL}" STREQUAL ""
           AND EXISTS "${DUILIB_SDL_RUNTIME_DLL}")
            install(FILES "${DUILIB_SDL_RUNTIME_DLL}"
                    DESTINATION "${_duilib_install_bindir}")
        endif()
    endif()
endif()

# ---------------------------------------------------------------------------
# WebView2（仅 Windows）：头 + loader 库 + 运行期 DLL
#
# 素材就在仓库内（duilib/third_party/Microsoft.Web.WebView2/build/native），
# 与 pack.py collect_webview2_loader 的取法一致。
# ---------------------------------------------------------------------------
set(_duilib_install_has_webview2 FALSE)
if(DUILIB_OS_WINDOWS)
    set(_duilib_wv2_root
        "${_duilib_src_dir}/third_party/Microsoft.Web.WebView2/build/native")
    set(_duilib_wv2_arch "${DUILIB_TARGET_ARCH_RESOLVED}")

    if(EXISTS "${_duilib_wv2_root}/include")
        install(DIRECTORY "${_duilib_wv2_root}/include"
                DESTINATION "${_duilib_install_incdir}/duilib/third_party/Microsoft.Web.WebView2/build/native")
    endif()

    if(DUILIB_MINGW)
        # MinGW 只能链接动态 loader 的导入库
        set(_duilib_wv2_lib_names "WebView2Loader.dll.lib")
    else()
        set(_duilib_wv2_lib_names "WebView2LoaderStatic.lib" "WebView2Loader.dll.lib")
    endif()
    foreach(_duilib_wv2_name IN LISTS _duilib_wv2_lib_names)
        if(EXISTS "${_duilib_wv2_root}/${_duilib_wv2_arch}/${_duilib_wv2_name}")
            install(FILES "${_duilib_wv2_root}/${_duilib_wv2_arch}/${_duilib_wv2_name}"
                    DESTINATION "${_duilib_install_libdir}")
            set(_duilib_install_has_webview2 TRUE)
        else()
            duilib_tf(_duilib_install_line "cmake.install_webview2_missing"
                      "path=${_duilib_wv2_root}/${_duilib_wv2_arch}/${_duilib_wv2_name}")
            message(STATUS "${_duilib_install_line}")
        endif()
    endforeach()

    if(EXISTS "${_duilib_wv2_root}/${_duilib_wv2_arch}/WebView2Loader.dll")
        install(FILES "${_duilib_wv2_root}/${_duilib_wv2_arch}/WebView2Loader.dll"
                DESTINATION "${_duilib_install_bindir}")
    endif()
endif()

# ---------------------------------------------------------------------------
# 对外头文件：裁剪规则与 pack.py collect_headers 同源
#
# 清单来自 cmake/sdk_headers.json（唯一数据源），build/pack.py 读同一份文件，
# 因此发布 SDK 与安装树不会各自漂移。RenderSkia/ 与 third_party/ 整目录不转发
# （WebView2 已在上面单独安装）。
# ---------------------------------------------------------------------------
set(_duilib_sdk_headers_json "${CMAKE_SOURCE_DIR}/cmake/sdk_headers.json")
if(NOT EXISTS "${_duilib_sdk_headers_json}")
    duilib_tf(_duilib_install_what "cmake.install_sdk_headers_missing"
              "path=${_duilib_sdk_headers_json}")
    message(FATAL_ERROR "${_duilib_install_what}")
endif()
file(READ "${_duilib_sdk_headers_json}" _duilib_sdk_headers_raw)

# 读取 JSON 字符串数组：[in] 原始文本、键名；[out] 列表（作用域提升）
function(_duilib_sdk_headers_list out_var raw_json key)
    string(JSON _count ERROR_VARIABLE _json_error LENGTH "${raw_json}" "${key}")
    if(_json_error OR _count EQUAL 0)
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()
    math(EXPR _last "${_count} - 1")
    set(_items "")
    foreach(_index RANGE ${_last})
        string(JSON _item GET "${raw_json}" "${key}" ${_index})
        list(APPEND _items "${_item}")
    endforeach()
    set(${out_var} "${_items}" PARENT_SCOPE)
endfunction()

_duilib_sdk_headers_list(_duilib_internal_headers
    "${_duilib_sdk_headers_raw}" internalHeaderFiles)
_duilib_sdk_headers_list(_duilib_image_decoder_headers
    "${_duilib_sdk_headers_raw}" imageDecoderHeaderFiles)
_duilib_sdk_headers_list(_duilib_json_exclude_dirs
    "${_duilib_sdk_headers_raw}" excludeDirs)
_duilib_sdk_headers_list(_duilib_json_win_no_sdl
    "${_duilib_sdk_headers_raw}" windowsNoSdlHeaderFiles)
_duilib_sdk_headers_list(_duilib_json_non_windows_files
    "${_duilib_sdk_headers_raw}" nonWindowsHeaderFiles)
_duilib_sdk_headers_list(_duilib_json_non_windows_dirs
    "${_duilib_sdk_headers_raw}" nonWindowsHeaderDirs)
_duilib_sdk_headers_list(_duilib_json_no_cef_files
    "${_duilib_sdk_headers_raw}" noCefHeaderFiles)
_duilib_sdk_headers_list(_duilib_json_no_cef_dirs
    "${_duilib_sdk_headers_raw}" noCefHeaderDirs)
_duilib_sdk_headers_list(_duilib_json_header_exts
    "${_duilib_sdk_headers_raw}" headerExtensions)

set(_duilib_excluded_headers
    ${_duilib_internal_headers}
    ${_duilib_image_decoder_headers}
    ${_duilib_json_no_cef_files}
)
set(_duilib_excluded_dirs "")
foreach(_duilib_dir IN LISTS _duilib_json_exclude_dirs _duilib_json_no_cef_dirs)
    list(APPEND _duilib_excluded_dirs "${_duilib_dir}/")
endforeach()

if(DUILIB_OS_WINDOWS)
    if(NOT DUILIB_ENABLE_SDL)
        # ControlDragable.h 在 DUILIB_BUILD_FOR_SDL 下才包含它
        list(APPEND _duilib_excluded_headers ${_duilib_json_win_no_sdl})
    endif()
else()
    foreach(_duilib_dir IN LISTS _duilib_json_non_windows_dirs)
        list(APPEND _duilib_excluded_dirs "${_duilib_dir}/")
    endforeach()
    list(APPEND _duilib_excluded_headers ${_duilib_json_non_windows_files})
endif()

set(_duilib_header_globs "")
foreach(_duilib_ext IN LISTS _duilib_json_header_exts)
    list(APPEND _duilib_header_globs "${_duilib_src_dir}/*.${_duilib_ext}")
endforeach()
file(GLOB_RECURSE _duilib_header_files RELATIVE "${_duilib_src_dir}"
     ${_duilib_header_globs})
set(_duilib_install_header_count 0)
foreach(_duilib_header IN LISTS _duilib_header_files)
    list(FIND _duilib_excluded_headers "${_duilib_header}" _duilib_header_excluded)
    if(NOT _duilib_header_excluded EQUAL -1)
        continue()
    endif()
    set(_duilib_header_skip FALSE)
    foreach(_duilib_excluded_dir IN LISTS _duilib_excluded_dirs)
        if(_duilib_header MATCHES "^${_duilib_excluded_dir}")
            set(_duilib_header_skip TRUE)
            break()
        endif()
    endforeach()
    if(_duilib_header_skip)
        continue()
    endif()

    get_filename_component(_duilib_header_dir "${_duilib_header}" DIRECTORY)
    if(_duilib_header_dir STREQUAL "")
        install(FILES "${_duilib_src_dir}/${_duilib_header}"
                DESTINATION "${_duilib_install_incdir}/duilib")
    else()
        install(FILES "${_duilib_src_dir}/${_duilib_header}"
                DESTINATION "${_duilib_install_incdir}/duilib/${_duilib_header_dir}")
    endif()
    math(EXPR _duilib_install_header_count "${_duilib_install_header_count} + 1")
endforeach()

# ---------------------------------------------------------------------------
# 资源：与 nim_duilib_copy_runtime(... RESOURCES) 的期望布局一致
#
# 与 pack.py 的差异：这里装全量 bin/resources（pack.py 对非示例包会裁剪
# themes/default），差异属已知项（评估报告 R-6）。
# ---------------------------------------------------------------------------
if(EXISTS "${CMAKE_SOURCE_DIR}/bin/resources")
    install(DIRECTORY "${CMAKE_SOURCE_DIR}/bin/resources"
            DESTINATION "${_duilib_install_bindir}"
            PATTERN "resources.zip" EXCLUDE)
endif()

# ---------------------------------------------------------------------------
# CMake 接入文件四件套
#
# PackageInfo 字段名必须与 pack.py _build_package_info_cmake 逐字一致
# （build/sdk_test 会做一致性断言）。运行期 DLL 名用 TARGET_FILE_NAME 生成器
# 表达式取，避免在安装侧再写一份 _d / duilib32 命名规则。
# ---------------------------------------------------------------------------
set(_duilib_pkg_system "")
if(DUILIB_OS_WINDOWS)
    set(_duilib_pkg_system "win")
elseif(DUILIB_OS_LINUX)
    set(_duilib_pkg_system "linux")
elseif(DUILIB_OS_MACOS)
    set(_duilib_pkg_system "macos")
else()
    set(_duilib_pkg_system "freebsd")
endif()

if(DUILIB_MINGW)
    set(_duilib_pkg_toolchain "mingw")
    if(DUILIB_COMPILER_GCC)
        set(_duilib_pkg_mingw_variant "gcc")
    else()
        set(_duilib_pkg_mingw_variant "llvm")
    endif()
else()
    set(_duilib_pkg_toolchain "${DUILIB_COMPILER_NAME}")
    set(_duilib_pkg_mingw_variant "")
endif()

if(DUILIB_COMPILER_MSVC AND DUILIB_MD)
    set(_duilib_pkg_msvc_runtime "MD")
elseif(DUILIB_COMPILER_MSVC)
    set(_duilib_pkg_msvc_runtime "MT")
else()
    set(_duilib_pkg_msvc_runtime "")
endif()

set(_duilib_runtime_dlls "")
if(DUILIB_DLL)
    list(APPEND _duilib_runtime_dlls "$<TARGET_FILE_NAME:duilib>")
endif()
if(DUILIB_DLL AND _duilib_install_has_sdl)
    list(APPEND _duilib_runtime_dlls "SDL3.dll")
endif()
if(_duilib_install_has_webview2
   AND EXISTS "${_duilib_wv2_root}/${_duilib_wv2_arch}/WebView2Loader.dll")
    list(APPEND _duilib_runtime_dlls "WebView2Loader.dll")
endif()

set(_duilib_pkg_flag_is_dll 0)
if(DUILIB_DLL)
    set(_duilib_pkg_flag_is_dll 1)
endif()
set(_duilib_pkg_flag_has_sdl 0)
if(_duilib_install_has_sdl)
    set(_duilib_pkg_flag_has_sdl 1)
endif()
set(_duilib_pkg_flag_has_webview2 0)
if(_duilib_install_has_webview2)
    set(_duilib_pkg_flag_has_webview2 1)
endif()

set(_duilib_pkg_info_text "# 由 cmake/duilib_install.cmake 生成，勿手工修改。\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_VERSION \"${DUILIB_INSTALL_VERSION}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_SYSTEM \"${_duilib_pkg_system}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_ARCH \"${DUILIB_TARGET_ARCH_RESOLVED}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_CONFIG \"${CMAKE_BUILD_TYPE}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_TOOLCHAIN \"${_duilib_pkg_toolchain}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_MINGW_VARIANT \"${_duilib_pkg_mingw_variant}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_IS_DLL ${_duilib_pkg_flag_is_dll})\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_HAS_SDL ${_duilib_pkg_flag_has_sdl})\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_SDL_KIND \"${_duilib_install_sdl_kind}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_HAS_WEBVIEW2 ${_duilib_pkg_flag_has_webview2})\n")
string(APPEND _duilib_pkg_info_text "set(NIM_DUILIB_PACKAGE_HAS_JPEG 0)\n")
string(APPEND _duilib_pkg_info_text "set(NIM_DUILIB_PACKAGE_HAS_CEF 0)\n")
string(APPEND _duilib_pkg_info_text "set(NIM_DUILIB_PACKAGE_CEF_SRC \"\")\n")
string(APPEND _duilib_pkg_info_text "set(NIM_DUILIB_PACKAGE_CEF_WRAPPER \"\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_MSVC_RUNTIME \"${_duilib_pkg_msvc_runtime}\")\n")
string(APPEND _duilib_pkg_info_text
       "set(NIM_DUILIB_PACKAGE_RUNTIME_DLLS \"${_duilib_runtime_dlls}\")\n")

set(_duilib_pkg_info_file "${_duilib_pkg_dir}/nim_duilibPackageInfo.cmake")
# 运行期 DLL 名来自 $<TARGET_FILE_NAME:duilib>，必须交给生成器展开
file(GENERATE OUTPUT "${_duilib_pkg_info_file}" CONTENT "${_duilib_pkg_info_text}")

# 版本文件语义与 pack.py _build_config_version 一致：同主版本、且不高于包版本
string(REPLACE "." ";" _duilib_version_parts "${DUILIB_INSTALL_VERSION}")
list(GET _duilib_version_parts 0 _duilib_version_major)
set(_duilib_pkg_version_text
    "# 由 cmake/duilib_install.cmake 生成，勿手工修改。\n")
string(APPEND _duilib_pkg_version_text
       "set(PACKAGE_VERSION \"${DUILIB_INSTALL_VERSION}\")\n\n")
string(APPEND _duilib_pkg_version_text "if(PACKAGE_FIND_VERSION)\n")
string(APPEND _duilib_pkg_version_text
       "    if(PACKAGE_FIND_VERSION VERSION_GREATER PACKAGE_VERSION)\n")
string(APPEND _duilib_pkg_version_text
       "        set(PACKAGE_VERSION_COMPATIBLE FALSE)\n")
string(APPEND _duilib_pkg_version_text "    else()\n")
string(APPEND _duilib_pkg_version_text
       "        set(PACKAGE_VERSION_COMPATIBLE TRUE)\n")
string(APPEND _duilib_pkg_version_text
       "        if(PACKAGE_FIND_VERSION VERSION_EQUAL PACKAGE_VERSION)\n")
string(APPEND _duilib_pkg_version_text
       "            set(PACKAGE_VERSION_EXACT TRUE)\n")
string(APPEND _duilib_pkg_version_text "        endif()\n")
string(APPEND _duilib_pkg_version_text
       "        if(NOT PACKAGE_FIND_VERSION_MAJOR STREQUAL \"${_duilib_version_major}\")\n")
string(APPEND _duilib_pkg_version_text
       "            set(PACKAGE_VERSION_COMPATIBLE FALSE)\n")
string(APPEND _duilib_pkg_version_text "        endif()\n")
string(APPEND _duilib_pkg_version_text "    endif()\n")
string(APPEND _duilib_pkg_version_text "else()\n")
string(APPEND _duilib_pkg_version_text
       "    set(PACKAGE_VERSION_COMPATIBLE TRUE)\n")
string(APPEND _duilib_pkg_version_text "endif()\n")
set(_duilib_pkg_version_file "${_duilib_pkg_dir}/nim_duilibConfigVersion.cmake")
file(WRITE "${_duilib_pkg_version_file}" "${_duilib_pkg_version_text}")

install(FILES
        "${CMAKE_SOURCE_DIR}/packaging/cmake/nim_duilibConfig.cmake"
        "${CMAKE_SOURCE_DIR}/packaging/cmake/nim_duilibHelpers.cmake"
        "${_duilib_pkg_info_file}"
        "${_duilib_pkg_version_file}"
        DESTINATION "${_duilib_install_cmakedir}")

# ---------------------------------------------------------------------------
# 配置摘要
# ---------------------------------------------------------------------------
duilib_msg("cmake.install_enabled" " ${DUILIB_INSTALL_VERSION} (${_duilib_pkg_system}-${DUILIB_TARGET_ARCH_RESOLVED}, ${CMAKE_BUILD_TYPE}, ${_duilib_pkg_toolchain})")
duilib_tf(_duilib_install_line "cmake.install_header_count"
          "count=${_duilib_install_header_count}")
message(STATUS "${_duilib_install_line}")
