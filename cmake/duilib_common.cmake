# 构建消息（中英文）按需引入：独立工程只 include 本文件时也能解析 cmake.* 文案。
include("${CMAKE_CURRENT_LIST_DIR}/duilib_i18n.cmake")

# 操作系统：Windows,Linux,MacOS
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(DUILIB_OS_WINDOWS 1)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(DUILIB_OS_LINUX 1)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(DUILIB_OS_MACOS 1)
elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    set(DUILIB_OS_FREEBSD 1)
    duilib_msg("cmake.freebsd")
else()
    duilib_warn("cmake.os_unknown" "${CMAKE_SYSTEM_NAME}")
endif()

# 定义开关变量（修改后，需要清除camke生成目录才能生效，如果未清除则会从缓存中读取旧值）
option(DUILIB_LOG "Print duilib debug log" OFF)

# MingGW-w64编译时，使用静态链接（仅在 MINGW 开发环境下生效）
option(DUILIB_MINGW_STATIC "MINGW Static Link" ON)

# Skia的lib子目录名：默认值在下方按平台/工具链自动推导，不写缓存；可用 -DDUILIB_SKIA_LIB_SUBPATH 覆盖

# 判断 MinGW 工具链是否来自 MSYS2（决定 Skia/SDL3 的变体目录前缀）：
# 只有一份实现（duilib_detect_msys2，与 duilib_root_options.cmake 共用），
# 判定细节见 cmake/duilib_skia_toolchain.cmake。
include("${CMAKE_CURRENT_LIST_DIR}/duilib_skia_toolchain.cmake")

# MINGW 开发环境
set(DUILIB_MSYS2_ENV "")
if(MINGW)
    set(DUILIB_MINGW 1)
    # Skia 目录前缀：MSYS2 无前缀（gcc./llvm.），独立 MinGW-w64 为 mingw64-
    duilib_detect_msys2(_duilib_msys2_env)
    set(DUILIB_MSYS2_ENV "${_duilib_msys2_env}")
    if(_duilib_msys2_env)
        set(DUILIB_MINGW_NAME "")
    else()
        set(DUILIB_MINGW_NAME "mingw64-")
    endif()
    unset(_duilib_msys2_env)
endif()

# SDL功能：Windows平台默认不开启，其他平台默认开启
if(DUILIB_OS_WINDOWS)
    option(DUILIB_ENABLE_SDL "Enable SDL" OFF)
else()
    option(DUILIB_ENABLE_SDL "Enable SDL" ON)
endif()

# CEF功能：默认不开启，只有特定的项目开启
option(DUILIB_ENABLE_CEF "Enable CEF" OFF)

# CEF 109版本是否开启，默认不开启（CEF109版本兼容Win7系统，其他CEF版本只能运行在Win10及高版本操作系统）
option(DUILIB_CEF_109 "Enable CEF 109" OFF)

# WebView2控件的二进制（仅Windows平台有效，其他平台忽略该定义）
option(DUILIB_WEBVIEW2_EXE "Is Windows WebView2 exe" OFF)

#编译器类型: msvc,gcc,llvm
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(DUILIB_COMPILER_MSVC 1)
    set(DUILIB_COMPILER_NAME "msvc")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(DUILIB_COMPILER_GCC 1)
    set(DUILIB_COMPILER_NAME "${DUILIB_MINGW_NAME}gcc")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(DUILIB_COMPILER_LLVM 1)
    set(DUILIB_COMPILER_NAME "${DUILIB_MINGW_NAME}llvm")
else()
    set(DUILIB_COMPILER_NAME "unknown")
    duilib_warn("cmake.compiler_unknown" "${CMAKE_CXX_COMPILER_ID}")
endif() 

# CPU类型
# Linux, MacOS: 只支持64位，没必要支持32位
# Windows：需要支持64位和32位，因32位系统仍有部分用户
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" lower_processor)
# 根工程已解析出目标架构时直接采用，避免 Ninja 交叉编译时被宿主处理器误导
if(NOT DUILIB_SYSTEM_PROCESSOR)
    if(lower_processor MATCHES "armv7|arm")
        set(DUILIB_SYSTEM_PROCESSOR "arm32")
    elseif(lower_processor MATCHES "aarch64|arm64")
        set(DUILIB_SYSTEM_PROCESSOR "arm64")
    elseif(lower_processor MATCHES "i[3-6]86")
        set(DUILIB_SYSTEM_PROCESSOR "x86")
    elseif(lower_processor MATCHES "x86_64|amd64")
        set(DUILIB_SYSTEM_PROCESSOR "x64")
    else()
        set(DUILIB_SYSTEM_PROCESSOR "unknown")
        duilib_warn("cmake.processor_unknown" "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
endif()

#64位还是32位
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(DUILIB_BITS_64 1)
endif()

#编译类型：Debug还是Release
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(DUILIB_BUILD_TYPE "debug")
else()
    set(DUILIB_BUILD_TYPE "release")
endif()

#Skia的lib子目录名：默认由自动规则推导（P2 / I-1），不再声明为 CACHE 变量，
# 避免缓存值在切换工具链/架构后静默沿用旧路径。
# 仍可用 -DDUILIB_SKIA_LIB_SUBPATH=... 覆盖（固定路径，不随配置变化）。
# 自动规则：
#   Windows MSVC / clang-cl -> llvm.<arch>.debug|release
#     Debug 必须匹配 debug 变体（Debug 版本无法链接 release Skia），缺失直接报错。
#   Windows MinGW gcc       -> mingw64-gcc.<arch>.release（MSYS2 为 gcc.<arch>.release）
#     MinGW 没有 /MTd 之类的运行库切换，Debug 与 Release 共用 release 变体（与配置无关）；
#     gcc 与 llvm 的 Skia 不能混用：libstdc++ 与 libc++ 会重复定义 std 符号，链接失败
#   Windows MinGW llvm      -> mingw64-llvm.<arch>.release（MSYS2 为 llvm.<arch>.release）
#     同上，Debug/Release 共用 release 变体
#   其他平台                -> <编译器名>.<arch>.release（Skia 只有 release 变体，见 D-3）
# MSYS2 与独立 MinGW-w64 由编译器安装位置判断（见 duilib_detect_msys2），
# 本工具链的前缀优先，另一组前缀作为回退。
# 解析结果必须真实存在，且 MinGW 构建要求目录内存在 *.a 静态库；
# 否则在配置阶段直接报错，避免进入编译后才出现难以定位的链接错误。
if(NOT DUILIB_SKIA_CPU_ARCH)
    if(DUILIB_OS_WINDOWS)
        if(CMAKE_GENERATOR_PLATFORM)
            if(CMAKE_GENERATOR_PLATFORM STREQUAL "Win32")
                set(DUILIB_SKIA_CPU_ARCH "x86")
            else()
                string(TOLOWER "${CMAKE_GENERATOR_PLATFORM}" DUILIB_SKIA_CPU_ARCH)
            endif()
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64|ARM64")
            # Ninja 等生成器没有 generator platform，ARM64 目标仅按指针宽度会被
            # 误判为 x64，这里先看目标处理器。
            set(DUILIB_SKIA_CPU_ARCH "arm64")
        elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
            # MinGW 32 位没有 generator platform，按指针宽度判断
            set(DUILIB_SKIA_CPU_ARCH "x86")
        else()
            set(DUILIB_SKIA_CPU_ARCH "x64")
        endif()
    endif()
endif()

#dulib源码根目录，lib文件目录，bin文件目录
get_filename_component(DUILIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../" ABSOLUTE)
# 库输出目录规则（D-2：<root>/lib/<arch>/<Config> 或 <root>/lib/<Config>）
include("${DUILIB_ROOT}/cmake/duilib_lib_output.cmake")
set(DUILIB_LIB_PATH "${DUILIB_LIB_BASE}/$<CONFIG>")
set(DUILIB_BIN_PATH "${DUILIB_ROOT}/bin")
set(DUILIB_LIBS duilib duilib-cximage duilib-webp duilib-png duilib-zlib)

#CEF模块的源码根目录（CEF模块为可选项）
# CEF/SDL 的库名列表先给出默认空值，开启对应开关后再填充，
# 避免在链接处引用未定义的变量（开关关闭时为空展开）
set(DUILIB_CEF_LIBS "")
set(DUILIB_SDL_LIBS "")
# SDL3 运行库（Windows 的 SDL3.dll）：仅 DLL 模式的共享库需要，
# 由 duilib_add_sdl_runtime_copy() 复制到 bin/；静态模式与其他平台为空。
set(DUILIB_SDL_RUNTIME_DLL "")
if(DUILIB_ENABLE_CEF)
    if(DUILIB_OS_WINDOWS)
        # Windows 平台：运行时目录按架构区分（x86 -> Win32）
        if(DUILIB_TARGET_ARCH STREQUAL "arm64")
            set(_duilib_cef_arch "arm64")
        elseif(DUILIB_BITS_64)
            set(_duilib_cef_arch "x64")
        else()
            set(_duilib_cef_arch "Win32")
        endif()
        if(DUILIB_CEF_VERSION STREQUAL "109")
            #使用CEF 109版本
            set(DUILIB_CEF_SRC_ROOT_DIR "${DUILIB_ROOT}/duilib/third_party/libcef/libcef_win_109")
            set(DUILIB_CEF_LIB_PATH "${DUILIB_CEF_SRC_ROOT_DIR}/lib/${_duilib_cef_arch}")
            set(DUILIB_CEF_WRAPPER_LIB_NAME libcef_dll_wrapper_109)
        else()
            #使用CEF最新版本
            set(DUILIB_CEF_SRC_ROOT_DIR "${DUILIB_ROOT}/duilib/third_party/libcef/libcef_win")
            set(DUILIB_CEF_LIB_PATH "${DUILIB_CEF_SRC_ROOT_DIR}/lib/${_duilib_cef_arch}")
            set(DUILIB_CEF_WRAPPER_LIB_NAME libcef_dll_wrapper)
        endif()
    elseif(DUILIB_OS_LINUX)
        # Linux平台
        set(DUILIB_CEF_SRC_ROOT_DIR "${DUILIB_ROOT}/duilib/third_party/libcef/libcef_linux")
        set(DUILIB_CEF_LIB_PATH "${DUILIB_ROOT}/bin/libcef_linux")
        set(DUILIB_CEF_WRAPPER_LIB_NAME cef_dll_wrapper)
    elseif(DUILIB_OS_MACOS)
        # MacOS平台
        set(DUILIB_CEF_SRC_ROOT_DIR "${DUILIB_ROOT}/duilib/third_party/libcef/libcef_macos")
        set(DUILIB_CEF_LIB_PATH "")
        set(DUILIB_CEF_WRAPPER_LIB_NAME cef_dll_wrapper)
    endif()
    if(DUILIB_OS_WINDOWS)
        set(DUILIB_CEF_LIBS libcef ${DUILIB_CEF_WRAPPER_LIB_NAME})
    elseif(DUILIB_OS_MACOS)
        set(DUILIB_CEF_LIBS ${DUILIB_CEF_WRAPPER_LIB_NAME})
    else()
        # 与上游 156 的 CEF_STANDARD_LIBS（X11 + ${CMAKE_DL_LIBS}）保持一致
        set(DUILIB_CEF_LIBS libcef.so ${DUILIB_CEF_WRAPPER_LIB_NAME} X11 ${CMAKE_DL_LIBS})
    endif()
endif()

#Skia源码根目录，lib文件目录（Skia必选项）
if(DUILIB_SKIA_ROOT)
    get_filename_component(DUILIB_SKIA_SRC_ROOT_DIR "${DUILIB_SKIA_ROOT}" ABSOLUTE)
else()
    get_filename_component(DUILIB_SKIA_SRC_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../skia/" ABSOLUTE)
endif()

# 依赖目录的 CRT 标记比对：没有标记的旧产物允许迁移，有标记则必须一致
# 当前工具链的 CRT 标识统一由 cmake/duilib_crt.cmake 推导（与
# duilib_root_options.cmake 的 DUILIB_CRT_ID 同源）。
function(_duilib_check_deps_crt what dir)
    if("${dir}" STREQUAL "" OR "${dir}" MATCHES "\\$<")
        return()
    endif()
    if(NOT EXISTS "${dir}/.duilib-crt")
        return()
    endif()
    file(READ "${dir}/.duilib-crt" _stamp_crt)
    string(STRIP "${_stamp_crt}" _stamp_crt)
    duilib_crt_id(_expected_crt)
    if(NOT _stamp_crt STREQUAL _expected_crt)
        duilib_t("deps.crt_mismatch" _duilib_crt_what)
        duilib_t("deps.crt_mismatch_hint" _duilib_crt_hint)
        # 细节三行用"已构建 -> 当前"箭头表达，避免再引入一组标签消息键
        message(FATAL_ERROR
            "${_duilib_crt_what} (${what}):\n"
            "  ${dir}\n"
            "  ${_stamp_crt} -> ${_expected_crt}\n"
            "  Hint: ${_duilib_crt_hint}")
    endif()
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/duilib_skia_toolchain.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/duilib_skia_variants.cmake")
# SDL3 变体前缀目录名与布局判定（与依赖准备、off 模式检查共用）
include("${CMAKE_CURRENT_LIST_DIR}/duilib_sdl_variants.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/duilib_crt.cmake")

# 生成指定配置下的 Skia 子目录候选（按优先级排列）
# 规则实现在 duilib_skia_variants.cmake，与 deps 的 off 模式检查和依赖准备共用；
# 这里只负责把本工程作用域的变量名映射成共享函数的参数。
function(_duilib_skia_candidate_subdirs config out_var)
    if(DUILIB_OS_WINDOWS)
        set(_duilib_skia_platform "windows")
        set(_duilib_skia_arch "${DUILIB_SKIA_CPU_ARCH}")
    else()
        set(_duilib_skia_platform "other")
        set(_duilib_skia_arch "${DUILIB_SYSTEM_PROCESSOR}")
    endif()
    duilib_skia_variant_candidates("${config}" "${_duilib_skia_platform}"
                                   "${_duilib_skia_arch}" "${DUILIB_MINGW}" _candidates)
    set(${out_var} "${_candidates}" PARENT_SCOPE)
endfunction()

# MinGW 构建要求 Skia 目录中存在 .a 静态库：
# llvm.<arch>.release 这类目录名与 MSVC 产物相同，若只检查目录存在，
# 会把 MSVC 的 .lib 误判为可用库，直到链接阶段才报错。
function(_duilib_check_mingw_skia_lib dir)
    if(NOT DUILIB_MINGW)
        return()
    endif()
    file(GLOB _duilib_skia_a_files "${dir}/*.a")
    if(NOT _duilib_skia_a_files)
        duilib_t("cmake.mingw_skia_no_static_lib" _duilib_skia_a_what)
        duilib_t("cmake.mingw_skia_no_static_lib_hint" _duilib_skia_a_hint)
        message(FATAL_ERROR "${_duilib_skia_a_what}\n  ${dir}\n  Hint: ${_duilib_skia_a_hint}")
    endif()
endfunction()

# 外部显式指定的子目录名（固定路径，不随配置变化）
set(_duilib_skia_user_subpath "")
if(DEFINED DUILIB_SKIA_LIB_SUBPATH AND
   NOT DUILIB_SKIA_LIB_SUBPATH STREQUAL "" AND
   NOT DUILIB_SKIA_LIB_SUBPATH STREQUAL "OFF")
    set(_duilib_skia_user_subpath "${DUILIB_SKIA_LIB_SUBPATH}")
endif()

# 需要校验的配置（小写，去重）：多配置生成器逐个配置校验，单配置只看 CMAKE_BUILD_TYPE
set(_duilib_skia_configs "")
if(CMAKE_CONFIGURATION_TYPES)
    foreach(_duilib_cfg IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOLOWER "${_duilib_cfg}" _duilib_cfg_lower)
        if(_duilib_cfg_lower STREQUAL "debug")
            list(APPEND _duilib_skia_configs "debug")
        else()
            list(APPEND _duilib_skia_configs "release")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _duilib_skia_configs)
else()
    set(_duilib_skia_configs "${DUILIB_BUILD_TYPE}")
endif()

set(DUILIB_SKIA_LIB_SUBPATH "")
set(DUILIB_SKIA_LIB_PATH "")
if(DUILIB_SKIA_AUTOBUILD AND NOT _duilib_skia_user_subpath)
    # 依赖自动准备模式：Skia 由 duilib_deps 在编译前构建，这里不校验存在性，
    # 只按下述规则确定生成目录名（与 duilib_deps_run.cmake 的选择保持一致）。
    if(CMAKE_CONFIGURATION_TYPES)
        _duilib_skia_candidate_subdirs("debug" _duilib_skia_debug_candidates)
        _duilib_skia_candidate_subdirs("release" _duilib_skia_release_candidates)
        list(GET _duilib_skia_debug_candidates 0 _duilib_skia_debug_sub)
        list(GET _duilib_skia_release_candidates 0 _duilib_skia_release_sub)
        if(_duilib_skia_debug_sub STREQUAL _duilib_skia_release_sub)
            set(DUILIB_SKIA_LIB_SUBPATH "${_duilib_skia_release_sub}")
        else()
            set(DUILIB_SKIA_LIB_SUBPATH
                "$<IF:$<CONFIG:Debug>,${_duilib_skia_debug_sub},${_duilib_skia_release_sub}>")
        endif()
        set(DUILIB_SKIA_LIB_PATH "${DUILIB_SKIA_SRC_ROOT_DIR}/out/${DUILIB_SKIA_LIB_SUBPATH}")
    else()
        set(_duilib_skia_auto_config "${DUILIB_BUILD_TYPE}")
        if(NOT _duilib_skia_auto_config MATCHES "^(debug|release)$")
            set(_duilib_skia_auto_config "release")
        endif()
        _duilib_skia_candidate_subdirs("${_duilib_skia_auto_config}" _duilib_skia_auto_candidates)
        list(GET _duilib_skia_auto_candidates 0 DUILIB_SKIA_LIB_SUBPATH)
        set(DUILIB_SKIA_LIB_PATH "${DUILIB_SKIA_SRC_ROOT_DIR}/out/${DUILIB_SKIA_LIB_SUBPATH}")
    endif()
elseif(_duilib_skia_user_subpath)
    set(DUILIB_SKIA_LIB_SUBPATH "${_duilib_skia_user_subpath}")
    set(DUILIB_SKIA_LIB_PATH "${DUILIB_SKIA_SRC_ROOT_DIR}/out/${_duilib_skia_user_subpath}")
    if(DUILIB_SKIA_LIB_PATH MATCHES "\\$<")
        # 含生成器表达式时无法在配置阶段确定最终路径，交由生成器展开
        duilib_msg("cmake.skia_subpath_generated" "${DUILIB_SKIA_LIB_SUBPATH}")
    elseif(NOT EXISTS "${DUILIB_SKIA_LIB_PATH}")
        duilib_t("cmake.skia_subpath_missing" _duilib_skia_sub_what)
        duilib_t("cmake.skia_subpath_missing_hint" _duilib_skia_sub_hint)
        message(FATAL_ERROR "${_duilib_skia_sub_what} ${DUILIB_SKIA_LIB_PATH}\n"
                            "  Hint: ${_duilib_skia_sub_hint}")
    else()
        _duilib_check_mingw_skia_lib("${DUILIB_SKIA_LIB_PATH}")
    endif()
else()
    # 按配置解析候选目录，取第一个真实存在的候选
    set(_duilib_skia_debug_sub "")
    set(_duilib_skia_release_sub "")
    set(_duilib_skia_error "")
    foreach(_cfg IN LISTS _duilib_skia_configs)
        _duilib_skia_candidate_subdirs("${_cfg}" _candidates)
        set(_resolved "")
        foreach(_candidate IN LISTS _candidates)
            set(_candidate_path "${DUILIB_SKIA_SRC_ROOT_DIR}/out/${_candidate}")
            if(EXISTS "${_candidate_path}")
                # MinGW 的目录名可能与 MSVC 产物重名（如 llvm.x64.debug 存放的是 .lib），
                # 只有包含 .a 静态库的目录才能用于 MinGW，否则继续尝试后续候选
                # （例如 MSYS2 CLANG64 回退到 mingw64-llvm.<arch>.release）
                set(_candidate_ok ON)
                if(DUILIB_MINGW)
                    file(GLOB _candidate_a_files "${_candidate_path}/*.a")
                    if(NOT _candidate_a_files)
                        set(_candidate_ok OFF)
                    endif()
                endif()
                if(_candidate_ok)
                    set(_resolved "${_candidate}")
                    break()
                endif()
            endif()
        endforeach()
        if(_resolved STREQUAL "")
            string(REPLACE ";" "\n    " _candidates_text "${_candidates}")
            string(APPEND _duilib_skia_error
                "  ${_cfg} 配置：未找到可用的 Skia 库目录，已尝试：\n    ${_candidates_text}\n")
        elseif(_cfg STREQUAL "debug")
            set(_duilib_skia_debug_sub "${_resolved}")
        else()
            set(_duilib_skia_release_sub "${_resolved}")
        endif()
    endforeach()

    if(NOT _duilib_skia_error STREQUAL "")
        duilib_tf(_duilib_skia_missing_what "cmake.skia_dir_missing"
                  "root=${DUILIB_SKIA_SRC_ROOT_DIR}")
        duilib_t("cmake.skia_dir_missing_hint" _duilib_skia_missing_hint)
        message(FATAL_ERROR "${_duilib_skia_missing_what}:\n"
                            "${_duilib_skia_error}"
                            "  Hint: ${_duilib_skia_missing_hint}")
    endif()

    # MinGW 构建逐个配置校验目录内的 .a 静态库（多配置下两种配置可能指向不同目录）
    if(DUILIB_MINGW)
        if(NOT _duilib_skia_debug_sub STREQUAL "")
            _duilib_check_mingw_skia_lib("${DUILIB_SKIA_SRC_ROOT_DIR}/out/${_duilib_skia_debug_sub}")
        endif()
        if(NOT _duilib_skia_release_sub STREQUAL "")
            _duilib_check_mingw_skia_lib("${DUILIB_SKIA_SRC_ROOT_DIR}/out/${_duilib_skia_release_sub}")
        endif()
    endif()

    if(CMAKE_CONFIGURATION_TYPES)
        # 多配置生成器：不同配置可能解析到不同目录，用生成器表达式按 $<CONFIG> 选择
        if(NOT _duilib_skia_debug_sub STREQUAL "" AND
           NOT _duilib_skia_release_sub STREQUAL "" AND
           NOT _duilib_skia_debug_sub STREQUAL _duilib_skia_release_sub)
            set(DUILIB_SKIA_LIB_SUBPATH
                "$<IF:$<CONFIG:Debug>,${_duilib_skia_debug_sub},${_duilib_skia_release_sub}>")
        elseif(NOT _duilib_skia_debug_sub STREQUAL "")
            set(DUILIB_SKIA_LIB_SUBPATH "${_duilib_skia_debug_sub}")
        else()
            set(DUILIB_SKIA_LIB_SUBPATH "${_duilib_skia_release_sub}")
        endif()
    else()
        if(DUILIB_BUILD_TYPE STREQUAL "debug")
            set(DUILIB_SKIA_LIB_SUBPATH "${_duilib_skia_debug_sub}")
        else()
            set(DUILIB_SKIA_LIB_SUBPATH "${_duilib_skia_release_sub}")
        endif()
    endif()
    set(DUILIB_SKIA_LIB_PATH "${DUILIB_SKIA_SRC_ROOT_DIR}/out/${DUILIB_SKIA_LIB_SUBPATH}")
endif()
unset(_duilib_skia_user_subpath)
unset(_duilib_skia_configs)
unset(_duilib_cfg_lower)
unset(_duilib_skia_debug_sub)
unset(_duilib_skia_release_sub)
unset(_duilib_skia_error)
unset(_candidates)
unset(_candidates_text)
unset(_resolved)
unset(_cfg)
# 把库名解析成绝对路径（用于各平台的静态库）。
# Ninja 只会把“链接命令行里出现的文件路径”记为链接依赖；若只写库名（配合
# link_directories），库文件更新后 Ninja 不知道，示例程序不会重新链接，仍留着
# 旧版本静态库生成的二进制。Skia 由 deps 重新编译后必须能触发重新链接。
# 绝对路径只用于静态库（.a/.lib 会被完整吞进链接产物，不写进 install_name/rpath）；
# 共享库（SDL3 .dylib/.so）仍保留库名由 -l 解析，避免把构建机绝对路径写进
# dylib 的 install_name/rpath，影响打包后的可迁移性。
function(_duilib_resolve_static_libs out_var lib_dir)
    set(_result "")
    foreach(_lib IN LISTS ARGN)
        set(_found "")
        foreach(_candidate
                "${lib_dir}/${_lib}.lib"
                "${lib_dir}/${_lib}d.lib"
                "${lib_dir}/lib${_lib}.a"
                "${lib_dir}/lib${_lib}.dll.a"
                "${lib_dir}/${_lib}.a"
                "${lib_dir}/${_lib}.dll.a")
            if(EXISTS "${_candidate}")
                set(_found "${_candidate}")
                break()
            endif()
        endforeach()
        if(_found)
            list(APPEND _result "${_found}")
        else()
            list(APPEND _result "${_lib}")
        endif()
    endforeach()
    set(${out_var} "${_result}" PARENT_SCOPE)
endfunction()

set(DUILIB_SKIA_LIBS svg skshaper skottie sksg jsonreader skia)
_duilib_check_deps_crt("Skia" "${DUILIB_SKIA_LIB_PATH}")
if(NOT DUILIB_SKIA_LIB_PATH MATCHES "\\$<")
    # 多配置生成器下库目录可能含生成器表达式，此时保持库名，交给链接器解析。
    # 其余情况（含 Unix 单配置）把 Skia 静态库解析为绝对路径，让 Ninja 把库文件
    # 记为链接依赖：deps 重新编译 Skia 后，示例程序才会重新链接。
    _duilib_resolve_static_libs(_duilib_skia_abs_libs
                                "${DUILIB_SKIA_LIB_PATH}" ${DUILIB_SKIA_LIBS})
    set(DUILIB_SKIA_LIBS "${_duilib_skia_abs_libs}")
endif()

# 把某个 SDL3 安装前缀转换为链接项：
# Windows 写库文件绝对路径（Ninja 才会把库文件记为链接依赖，SDL3 重新编译后
# 会重新链接）：静态模式为 SDL3-static.lib，DLL 模式为导入库 SDL3.lib；
# Unix 仍使用库名，避免把构建机路径写进 dylib 的 install_name。
function(_duilib_sdl_link_items prefix platform mingw out_var)
    if("${platform}" STREQUAL "windows")
        duilib_sdl_lib_dir("${prefix}" "${platform}" _lib_dir)
        duilib_sdl_lib_names("${mingw}" _lib_names)
        set(_found "")
        foreach(_lib_name IN LISTS _lib_names)
            if(EXISTS "${_lib_dir}/${_lib_name}")
                set(_found "${_lib_dir}/${_lib_name}")
                break()
            endif()
        endforeach()
        if(_found STREQUAL "")
            # 尚未准备（auto/prepare 模式）：按规范名给出 deps 随后会创建的路径
            list(GET _lib_names 0 _canonical)
            set(_found "${_lib_dir}/${_canonical}")
        endif()
        set(${out_var} "${_found}" PARENT_SCOPE)
    else()
        set(${out_var} SDL3 PARENT_SCOPE)
    endif()
endfunction()

# 把 SDL3 运行库（Windows 的 SDL3.dll）复制到可执行文件所在目录（bin/）。
#
# 仅 DLL 模式需要：duilib.dll 与示例程序都从同一份 SDL3.dll 导入符号，整个进程
# 因此只有一份 SDL 状态，应用层才能直接绘制界面库创建的子窗口。静态模式下
# SDL3 编译进各自模块，不需要也不应该复制 DLL。
# 定义成独立的 ALL 目标而不是各目标的 POST_BUILD：多个示例并行构建时，若各自
# 复制同一个 SDL3.dll，会出现同文件并发写入的偶发失败。
# 必须在 duilib 库目标所在目录（duilib/CMakeLists.txt）调用：函数内部会让该目标
# 依赖复制目标，见下方说明。
function(duilib_add_sdl_runtime_copy)
    if(NOT DUILIB_ENABLE_SDL OR NOT DUILIB_OS_WINDOWS OR NOT DUILIB_DLL)
        return()
    endif()
    if("${DUILIB_SDL_RUNTIME_DLL}" STREQUAL "")
        return()
    endif()
    get_property(_defined GLOBAL PROPERTY DUILIB_SDL_RUNTIME_COPY_DEFINED)
    if(_defined)
        return()
    endif()
    set_property(GLOBAL PROPERTY DUILIB_SDL_RUNTIME_COPY_DEFINED TRUE)

    add_custom_target(duilib_sdl_runtime ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "${DUILIB_BIN_PATH}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${DUILIB_SDL_RUNTIME_DLL}" "${DUILIB_BIN_PATH}/SDL3.dll"
        COMMENT "Copying SDL3.dll to ${DUILIB_BIN_PATH}"
        VERBATIM)
    # 首次构建时 SDL3.dll 还没安装出来：等依赖准备完成后再复制
    if(TARGET duilib_deps)
        add_dependencies(duilib_sdl_runtime duilib_deps)
    endif()
    # ALL 目标只在整树构建时执行：`build.py build --target X`、`--no-examples` 等
    # 只构建依赖闭环，不会带上 ALL 目标，示例会因缺 SDL3.dll 而启动失败。
    # 让 duilib 目标显式依赖它：凡链接 duilib 的目标都会先完成复制。
    # 本函数由 duilib/CMakeLists.txt 调用，PROJECT_NAME 即 duilib 库目标。
    if(TARGET ${PROJECT_NAME})
        add_dependencies(${PROJECT_NAME} duilib_sdl_runtime)
    endif()
endfunction()

#SDL库根目录，lib文件目录（Windows系统可选，其他平台必选）
#
# Windows 上 SDL3 按“架构 × 配置 × MSVC 运行库”安装到各自的前缀
# （<root>/<variant>，规则见 cmake/duilib_sdl_variants.cmake）：静态模式下
# SDL3 不设置 DEBUG_POSTFIX，Debug/Release 的静态库同名；MT/MTd/MD/MDd 的
# RuntimeLibrary 又互斥，混链会在链接期报 LNK2038。DLL 模式改用共享 SDL3
# （导入库 + bin/SDL3.dll），目录仍按配置区分。这里按配置解析各自的变体前缀；
# 变体目录不存在时回退到 <root>（兼容显式传入的单前缀）并给出告警。
if(DUILIB_ENABLE_SDL)
    set(_duilib_sdl_platform "other")
    if(DUILIB_OS_WINDOWS)
        set(_duilib_sdl_platform "windows")
    elseif(DUILIB_OS_MACOS)
        # macOS 的安装产物是 .dylib：必须传 "macos"，否则按 .so 校验误判为缺失
        set(_duilib_sdl_platform "macos")
    endif()
    if(DUILIB_SDL_ROOT)
        get_filename_component(_duilib_sdl_root "${DUILIB_SDL_ROOT}" ABSOLUTE)
    else()
        get_filename_component(_duilib_sdl_root "${CMAKE_CURRENT_LIST_DIR}/../../SDL3/" ABSOLUTE)
    endif()
    if(DUILIB_OS_WINDOWS)
        set(_duilib_sdl_arch "${DUILIB_SKIA_CPU_ARCH}")
    else()
        set(_duilib_sdl_arch "${DUILIB_SYSTEM_PROCESSOR}")
    endif()

    # 需要解析的配置（与 Skia 相同的口径）：多配置生成器逐个配置，单配置只看当前
    set(_duilib_sdl_configs "")
    if(CMAKE_CONFIGURATION_TYPES)
        foreach(_duilib_cfg IN LISTS CMAKE_CONFIGURATION_TYPES)
            string(TOLOWER "${_duilib_cfg}" _duilib_cfg_lower)
            if(_duilib_cfg_lower STREQUAL "debug")
                list(APPEND _duilib_sdl_configs "debug")
            else()
                list(APPEND _duilib_sdl_configs "release")
            endif()
        endforeach()
        list(REMOVE_DUPLICATES _duilib_sdl_configs)
    else()
        set(_duilib_sdl_configs "${DUILIB_BUILD_TYPE}")
    endif()

    set(_duilib_sdl_debug_prefix "")
    set(_duilib_sdl_release_prefix "")
    set(_duilib_sdl_missing "")
    foreach(_duilib_sdl_cfg IN LISTS _duilib_sdl_configs)
        if(_duilib_sdl_cfg STREQUAL "debug")
            set(_duilib_sdl_cfg_cap "Debug")
        else()
            set(_duilib_sdl_cfg_cap "Release")
        endif()
        duilib_sdl_prefix_candidates("${_duilib_sdl_cfg_cap}" "${_duilib_sdl_platform}"
                                     "${_duilib_sdl_arch}" "${DUILIB_MINGW}"
                                     "${_duilib_sdl_root}" _duilib_sdl_candidates)
        set(_duilib_sdl_resolved "")
        foreach(_duilib_sdl_candidate IN LISTS _duilib_sdl_candidates)
            duilib_sdl_prefix_ready("${_duilib_sdl_candidate}" "${_duilib_sdl_platform}"
                                    "${DUILIB_MINGW}" _duilib_sdl_candidate_ok)
            if(_duilib_sdl_candidate_ok)
                set(_duilib_sdl_resolved "${_duilib_sdl_candidate}")
                break()
            endif()
        endforeach()
        if(_duilib_sdl_resolved STREQUAL "")
            if(DUILIB_SDL_AUTOBUILD)
                # 依赖自动准备模式：deps 在编译前安装，这里只按规则预判路径
                list(GET _duilib_sdl_candidates 0 _duilib_sdl_resolved)
            else()
                string(REPLACE ";" "\n    " _duilib_sdl_candidates_text
                       "${_duilib_sdl_candidates}")
                string(APPEND _duilib_sdl_missing
                    "  ${_duilib_sdl_cfg}:\n    ${_duilib_sdl_candidates_text}\n")
                continue()
            endif()
        elseif(DUILIB_OS_WINDOWS AND _duilib_sdl_resolved STREQUAL _duilib_sdl_root)
            # 只有单前缀可用：MSVC 的 Debug 目标可能链接 Release 版 SDL3（LNK2038）；
            # MinGW 的 Debug/Release 本来就共用一份静态库，不存在 CRT 冲突。
            duilib_sdl_variant_name("${_duilib_sdl_cfg_cap}" "windows"
                                    "${_duilib_sdl_arch}" "${DUILIB_MINGW}" _variant)
            duilib_tf(_duilib_sdl_fallback "cmake.sdl_variant_fallback"
                      "variant=${_variant}"
                      "root=${_duilib_sdl_root}"
                      "config=${_duilib_sdl_cfg}")
            duilib_t("cmake.sdl_variant_fallback_hint" _duilib_sdl_fallback_hint)
            message(STATUS "${_duilib_sdl_fallback}\n  Hint: ${_duilib_sdl_fallback_hint}")
        endif()
        if(_duilib_sdl_cfg STREQUAL "debug")
            set(_duilib_sdl_debug_prefix "${_duilib_sdl_resolved}")
        else()
            set(_duilib_sdl_release_prefix "${_duilib_sdl_resolved}")
        endif()
    endforeach()

    if(NOT _duilib_sdl_missing STREQUAL "")
        duilib_tf(_duilib_sdl_missing_what "cmake.sdl_prefix_missing" "root=${_duilib_sdl_root}")
        duilib_t("cmake.sdl_prefix_missing_hint" _duilib_sdl_missing_hint)
        message(FATAL_ERROR "${_duilib_sdl_missing_what}:\n"
                            "${_duilib_sdl_missing}"
                            "  Hint: ${_duilib_sdl_missing_hint}")
    endif()

    # CRT 标记比对：没有标记的旧产物允许迁移，有标记则必须与当前工具链一致。
    # DLL 模式下 SDL3 是共享库，与消费者的 /MT、/MD 无关，不参与比对；
    # 静态模式下 SDL3 会编进 duilib 与示例，必须与当前 CRT 一致。
    if(NOT (DUILIB_OS_WINDOWS AND DUILIB_DLL))
        foreach(_duilib_sdl_prefix IN ITEMS "${_duilib_sdl_debug_prefix}"
                                            "${_duilib_sdl_release_prefix}")
            if(NOT _duilib_sdl_prefix STREQUAL "" AND EXISTS "${_duilib_sdl_prefix}")
                _duilib_check_deps_crt("SDL3" "${_duilib_sdl_prefix}")
            endif()
        endforeach()
    endif()

    # 头文件在各变体中内容相同，但目录必须与各自链接的库变体一致：多配置生成器下
    # Debug/Release 使用各自的变体前缀（否则 IDE 会把 Debug 的 include 写进所有配置）。
    if(NOT _duilib_sdl_debug_prefix STREQUAL "" AND
       NOT _duilib_sdl_release_prefix STREQUAL "" AND
       NOT _duilib_sdl_debug_prefix STREQUAL _duilib_sdl_release_prefix)
        duilib_sdl_include_dir("${_duilib_sdl_debug_prefix}"
                               "${_duilib_sdl_release_prefix}"
                               DUILIB_SDL_INCLUDE_DIR)
        # 供 duilib_example.cmake 拼出示例自己的 SDL include（内容与配置无关）
        set(DUILIB_SDL_SRC_ROOT_DIR "${_duilib_sdl_release_prefix}")
    else()
        # 单配置或单前缀回退：优先使用 root_options 解析出的目录（根工程构建），
        # 独立构建示例时按已解析的前缀推导。
        if(NOT DEFINED DUILIB_SDL_INCLUDE_DIR OR DUILIB_SDL_INCLUDE_DIR STREQUAL "")
            duilib_sdl_include_dir("${_duilib_sdl_debug_prefix}"
                                   "${_duilib_sdl_release_prefix}"
                                   DUILIB_SDL_INCLUDE_DIR)
        endif()
        # 多配置生成器下 include 目录可能含 $<CONFIG:...> 表达式，无法在配置期
        # 拆出目录名；此时直接取已解析的前缀，避免 get_filename_component 得到
        # 被表达式截断的无效路径（该变量只作为示例的兜底值）。
        if(DUILIB_SDL_INCLUDE_DIR MATCHES "\\$<")
            if(NOT _duilib_sdl_release_prefix STREQUAL "")
                set(DUILIB_SDL_SRC_ROOT_DIR "${_duilib_sdl_release_prefix}")
            elseif(NOT _duilib_sdl_debug_prefix STREQUAL "")
                set(DUILIB_SDL_SRC_ROOT_DIR "${_duilib_sdl_debug_prefix}")
            endif()
        else()
            get_filename_component(DUILIB_SDL_SRC_ROOT_DIR
                                   "${DUILIB_SDL_INCLUDE_DIR}" DIRECTORY)
        endif()
    endif()

    if(NOT _duilib_sdl_debug_prefix STREQUAL "" AND
       NOT _duilib_sdl_release_prefix STREQUAL "" AND
       NOT _duilib_sdl_debug_prefix STREQUAL _duilib_sdl_release_prefix)
        # 多配置生成器：Debug/Release 指向不同变体，用生成器表达式按配置选择
        _duilib_sdl_link_items("${_duilib_sdl_debug_prefix}" "${_duilib_sdl_platform}"
                               "${DUILIB_MINGW}" _duilib_sdl_debug_lib)
        _duilib_sdl_link_items("${_duilib_sdl_release_prefix}" "${_duilib_sdl_platform}"
                               "${DUILIB_MINGW}" _duilib_sdl_release_lib)
        set(DUILIB_SDL_LIBS
            "$<$<CONFIG:Debug>:${_duilib_sdl_debug_lib}>$<$<NOT:$<CONFIG:Debug>>:${_duilib_sdl_release_lib}>")
        duilib_sdl_lib_dir("${_duilib_sdl_debug_prefix}" "${_duilib_sdl_platform}"
                           _duilib_sdl_debug_lib_dir)
        duilib_sdl_lib_dir("${_duilib_sdl_release_prefix}" "${_duilib_sdl_platform}"
                           _duilib_sdl_release_lib_dir)
        set(DUILIB_SDL_LIB_PATH
            "$<IF:$<CONFIG:Debug>,${_duilib_sdl_debug_lib_dir},${_duilib_sdl_release_lib_dir}>")
    elseif(NOT _duilib_sdl_debug_prefix STREQUAL "")
        _duilib_sdl_link_items("${_duilib_sdl_debug_prefix}" "${_duilib_sdl_platform}"
                               "${DUILIB_MINGW}" DUILIB_SDL_LIBS)
        duilib_sdl_lib_dir("${_duilib_sdl_debug_prefix}" "${_duilib_sdl_platform}"
                           DUILIB_SDL_LIB_PATH)
    else()
        _duilib_sdl_link_items("${_duilib_sdl_release_prefix}" "${_duilib_sdl_platform}"
                               "${DUILIB_MINGW}" DUILIB_SDL_LIBS)
        duilib_sdl_lib_dir("${_duilib_sdl_release_prefix}" "${_duilib_sdl_platform}"
                           DUILIB_SDL_LIB_PATH)
    endif()

    # 运行库路径（仅 Windows 的 DLL 模式）：多配置生成器下 Debug/Release 使用
    # 各自变体的 SDL3.dll，用生成器表达式按配置选择。
    if(DUILIB_OS_WINDOWS AND DUILIB_DLL)
        set(_duilib_sdl_debug_runtime "")
        set(_duilib_sdl_release_runtime "")
        if(NOT _duilib_sdl_debug_prefix STREQUAL "")
            duilib_sdl_runtime_dll("${_duilib_sdl_debug_prefix}"
                                   "${_duilib_sdl_platform}" _duilib_sdl_debug_runtime)
        endif()
        if(NOT _duilib_sdl_release_prefix STREQUAL "")
            duilib_sdl_runtime_dll("${_duilib_sdl_release_prefix}"
                                   "${_duilib_sdl_platform}" _duilib_sdl_release_runtime)
        endif()
        if(NOT _duilib_sdl_debug_runtime STREQUAL ""
           AND NOT _duilib_sdl_release_runtime STREQUAL ""
           AND NOT _duilib_sdl_debug_runtime STREQUAL _duilib_sdl_release_runtime)
            set(DUILIB_SDL_RUNTIME_DLL
                "$<$<CONFIG:Debug>:${_duilib_sdl_debug_runtime}>$<$<NOT:$<CONFIG:Debug>>:${_duilib_sdl_release_runtime}>")
        elseif(NOT _duilib_sdl_debug_runtime STREQUAL "")
            set(DUILIB_SDL_RUNTIME_DLL "${_duilib_sdl_debug_runtime}")
        elseif(NOT _duilib_sdl_release_runtime STREQUAL "")
            set(DUILIB_SDL_RUNTIME_DLL "${_duilib_sdl_release_runtime}")
        endif()
        unset(_duilib_sdl_debug_runtime)
        unset(_duilib_sdl_release_runtime)
    endif()
    unset(_duilib_sdl_candidates)
    unset(_duilib_sdl_candidates_text)
    unset(_duilib_sdl_candidate)
    unset(_duilib_sdl_candidate_ok)
    unset(_duilib_sdl_configs)
    unset(_duilib_sdl_cfg)
    unset(_duilib_sdl_cfg_cap)
    unset(_duilib_sdl_cfg_lower)
    unset(_duilib_sdl_resolved)
    unset(_duilib_sdl_platform)
    unset(_duilib_sdl_arch)
    unset(_duilib_sdl_prefix)
    if(NOT DUILIB_OS_WINDOWS)
        unset(_duilib_sdl_debug_prefix)
        unset(_duilib_sdl_release_prefix)
    endif()
    unset(_duilib_sdl_debug_lib)
    unset(_duilib_sdl_release_lib)
    unset(_duilib_sdl_debug_lib_dir)
    unset(_duilib_sdl_release_lib_dir)
    unset(_variant)
endif()

# 记录目标的构建配置：写 bin/.build-config/<目标>（见 duilib_write_build_stamp.cmake）。
# pack.py 据此判断 bin/ 中是否混有其他配置的同名产物。
function(duilib_add_build_config_stamp target)
    if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
        return()
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
                "-DSTAMP_FILE=${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/.build-config/${target}"
                "-DSTAMP_CONFIG=$<CONFIG>"
                -P "${CMAKE_CURRENT_LIST_DIR}/duilib_write_build_stamp.cmake"
        COMMENT "Recording build configuration for ${target}"
        VERBATIM)
endfunction()

#输出日志：打印变量数据（实现在 duilib_log_variables.cmake 中）
include("${CMAKE_CURRENT_LIST_DIR}/duilib_log_variables.cmake")
