# duilib 根工程：依赖准备（Skia / SDL3 / CEF）
#
# 三种模式（DUILIB_DEPS_MODE）：
#   off     —— 不自动准备；配置期检查依赖是否就绪，缺失直接报错
#   prepare —— 只创建 duilib_deps 目标（build.py deps 使用），构建该目标即完成准备
#   auto    —— 创建 duilib_deps 目标，并让 duilib/示例在编译前先完成依赖准备
#
# 真正的准备逻辑在 duilib_deps_run.cmake（脚本模式），保证 CMake 与 build.py
# 走同一条路径。

include("${CMAKE_CURRENT_LIST_DIR}/duilib_i18n.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/duilib_skia_toolchain.cmake")
# Skia 变体目录名的唯一规则（与 duilib_common.cmake、依赖准备共用）
include("${CMAKE_CURRENT_LIST_DIR}/duilib_skia_variants.cmake")
# SDL3 变体前缀目录名与布局判定（与 duilib_common.cmake、依赖准备共用）
include("${CMAKE_CURRENT_LIST_DIR}/duilib_sdl_variants.cmake")
# 函数体内不能依赖 CMAKE_CURRENT_LIST_DIR（那是调用者的目录），先固化本文件所在目录
set(DUILIB_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}")

# 目标配置（多配置生成器在 P2 支持；当前按 Release 处理依赖）
function(_duilib_deps_config out_var)
    if(CMAKE_BUILD_TYPE MATCHES "^(Debug|Release|RelWithDebInfo|MinSizeRel)$")
        set(${out_var} "${CMAKE_BUILD_TYPE}" PARENT_SCOPE)
    else()
        set(${out_var} "Release" PARENT_SCOPE)
    endif()
endfunction()

# 需要检查 Skia 的配置（小写、去重）：多配置生成器按 CMAKE_CONFIGURATION_TYPES 逐个检查，
# 与 duilib_common.cmake 的 _duilib_skia_configs 使用同一口径；单配置只看当前构建类型。
function(_duilib_deps_skia_configs out_var)
    set(_configs "")
    if(CMAKE_CONFIGURATION_TYPES)
        foreach(_config IN LISTS CMAKE_CONFIGURATION_TYPES)
            string(TOLOWER "${_config}" _config_lower)
            if(_config_lower STREQUAL "debug")
                list(APPEND _configs "debug")
            else()
                list(APPEND _configs "release")
            endif()
        endforeach()
        list(REMOVE_DUPLICATES _configs)
    elseif(DEFINED DUILIB_BUILD_TYPE AND NOT DUILIB_BUILD_TYPE STREQUAL "")
        set(_configs "${DUILIB_BUILD_TYPE}")
    else()
        _duilib_deps_config(_config)
        if(_config STREQUAL "Debug")
            set(_configs "debug")
        else()
            set(_configs "release")
        endif()
    endif()
    set(${out_var} "${_configs}" PARENT_SCOPE)
endfunction()

# 构造传给脚本模式的 -D 参数列表
function(_duilib_deps_script_args out_var)
    _duilib_deps_config(_duilib_deps_cfg)
    # 多配置生成器（Visual Studio）无法在配置期区分目标配置：SDL3 按变体前缀
    # 分别安装 Debug/Release（<root>/<variant>），两份互不覆盖。
    if(CMAKE_CONFIGURATION_TYPES)
        set(_duilib_deps_multi ON)
    else()
        set(_duilib_deps_multi OFF)
    endif()
    set(_args
        "-DDUILIB_LANG=${DUILIB_I18N_LANG}"
        "-DDUILIB_DEPS_MODE=${DUILIB_DEPS_MODE}"
        "-DDUILIB_DEPS_ROOT=${DUILIB_DEPS_ROOT}"
        "-DDUILIB_DEPS_FORCE=${DUILIB_DEPS_FORCE}"
        "-DDUILIB_DEPS_PLATFORM=${DUILIB_DEPS_PLATFORM}"
        "-DDUILIB_ARCH=${DUILIB_TARGET_ARCH_RESOLVED}"
        "-DDUILIB_CONFIG=${_duilib_deps_cfg}"
        "-DDUILIB_MULTI_CONFIG=${_duilib_deps_multi}"
        "-DDUILIB_BUILD_TYPE=${DUILIB_BUILD_TYPE}"
        "-DDUILIB_COMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
        "-DDUILIB_COMPILER_NAME=${DUILIB_COMPILER_NAME}"
        "-DDUILIB_COMPILER_GCC=${DUILIB_COMPILER_GCC}"
        "-DDUILIB_MINGW=${MINGW}"
        "-DDUILIB_MSYS2_ENV=${DUILIB_MSYS2_ENV}"
        "-DDUILIB_MINGW_NAME=${DUILIB_MINGW_NAME}"
        "-DDUILIB_MD=${DUILIB_MD}"
        "-DDUILIB_DLL=${DUILIB_DLL}"
        "-DDUILIB_CRT_ID=${DUILIB_CRT_ID}"
        "-DDUILIB_ENABLE_SDL=${DUILIB_ENABLE_SDL}"
        "-DDUILIB_ENABLE_CEF=${DUILIB_ENABLE_CEF}"
        "-DDUILIB_CEF_VERSION=${DUILIB_CEF_VERSION}"
        "-DDUILIB_CEF_REQUIRED=${DUILIB_CEF_REQUIRED}"
        "-DDUILIB_VERSIONS_FILE=${DUILIB_VERSIONS_FILE}"
        "-DDUILIB_SKIA_REPO=${DUILIB_SKIA_REPO}"
        "-DDUILIB_SDL_REPO=${DUILIB_SDL_REPO}"
        "-DDUILIB_SKIA_REF=${DUILIB_SKIA_REF}"
        "-DDUILIB_SKIA_REF_TYPE=${DUILIB_SKIA_REF_TYPE}"
        "-DDUILIB_SKIA_REF_VALUE=${DUILIB_SKIA_REF_VALUE}"
        "-DDUILIB_SKIA_PATCH_ZIP=${DUILIB_SKIA_PATCH_ZIP}"
        "-DDUILIB_SKIA_PATCH_DIR=${DUILIB_SKIA_PATCH_DIR}"
        "-DDUILIB_SKIA_REQUIRE_PATCH=${DUILIB_SKIA_REQUIRE_PATCH}"
        "-DDUILIB_SKIA_Root=${DUILIB_SKIA_ROOT}"
        "-DDUILIB_SKIA_ROOT=${DUILIB_SKIA_ROOT}"
        "-DDUILIB_SDL_REF=${DUILIB_SDL_REF}"
        "-DDUILIB_SDL_REF_TYPE=${DUILIB_SDL_REF_TYPE}"
        "-DDUILIB_SDL_REF_VALUE=${DUILIB_SDL_REF_VALUE}"
        "-DDUILIB_SDL_SRC=${DUILIB_SDL_SRC}"
        "-DDUILIB_SDL_ROOT=${DUILIB_SDL_ROOT}"
        "-DDUILIB_SDL_BUILD_ROOT=${DUILIB_SDL_BUILD_ROOT}"
        "-DDUILIB_CEF_ROOT=${DUILIB_CEF_ROOT}"
        "-DDUILIB_CEF_CACHE=${DUILIB_CEF_CACHE}"
        "-DDUILIB_CEF_URL_BASE=${DUILIB_CEF_URL_BASE}"
        "-DDUILIB_CEF_ARCHIVE=${DUILIB_CEF_ARCHIVE}"
        "-DDUILIB_CEF_109=${DUILIB_CEF_VERSION}" # compatibility marker
        "-DDUILIB_OFFLINE=${DUILIB_OFFLINE}"
        "-DDUILIB_DEPS_AUTO_CLONE=${DUILIB_DEPS_AUTO_CLONE}"
        "-DDUILIB_DEPS_JOBS=${DUILIB_DEPS_JOBS}"
        "-DDUILIB_DOWNLOAD_RETRIES=${DUILIB_DOWNLOAD_RETRIES}"
        "-DDUILIB_DOWNLOAD_RETRY_DELAY=${DUILIB_DOWNLOAD_RETRY_DELAY}"
        "-DDUILIB_DOWNLOAD_CONNECT_TIMEOUT=${DUILIB_DOWNLOAD_CONNECT_TIMEOUT}"
        "-DDUILIB_DEPS_LOCK_TIMEOUT=${DUILIB_DEPS_LOCK_TIMEOUT}"
        "-DDUILIB_LLVM_ROOT=${DUILIB_LLVM_ROOT}"
        "-DDUILIB_GN_EXECUTABLE=${DUILIB_GN_EXECUTABLE}"
        "-DDUILIB_NINJA_EXECUTABLE=${DUILIB_NINJA_EXECUTABLE}"
        "-DDUILIB_ROOT=${DUILIB_ROOT}"
        "-DDUILIB_GENERATOR=${CMAKE_GENERATOR}"
        "-DDUILIB_GENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
        "-DDUILIB_C_COMPILER=${CMAKE_C_COMPILER}"
        "-DDUILIB_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
        "-DDUILIB_CMAKE_COMMAND=${CMAKE_COMMAND}"
    )
    set(${out_var} "${_args}" PARENT_SCOPE)
endfunction()

function(duilib_add_dependency_targets)
    _duilib_deps_script_args(_duilib_deps_args)
    add_custom_target(duilib_deps
        COMMAND "${CMAKE_COMMAND}" ${_duilib_deps_args}
                -P "${DUILIB_CMAKE_DIR}/duilib_deps_run.cmake"
        USES_TERMINAL
        COMMENT "Preparing duilib dependencies (Skia/SDL3/CEF)")
endfunction()

# 计划目标：只打印 Skia/SDL3 实际会执行的命令行（build.py deps --dry-run 使用），
# 不写文件、不联网、不编译；参数与 duilib_deps 完全相同，保证打印的就是实际命令。
# 与 DUILIB_DEPS_MODE 无关地总是创建：off 模式下的构建目录也能列出命令，
# 脚本在计划模式下会按 prepare 流程展开（不看 DUILIB_DEPS_MODE）。
function(duilib_add_dependency_plan_target)
    _duilib_deps_script_args(_duilib_deps_args)
    add_custom_target(duilib_deps_plan
        COMMAND "${CMAKE_COMMAND}" ${_duilib_deps_args} -DDUILIB_DEPS_PLAN=ON
                -P "${DUILIB_CMAKE_DIR}/duilib_deps_run.cmake"
        USES_TERMINAL
        COMMENT "Printing duilib dependency build commands (plan only, no changes)")
endfunction()

# 配置期检查 Skia 库目录（off 模式）：按每个目标配置解析候选目录，全部缺失时统一报错。
# 候选目录名的规则在 duilib_skia_variants.cmake，与 duilib_common.cmake、依赖准备共用。
function(_duilib_check_skia)
    set(_duilib_skia_error "")
    _duilib_deps_skia_configs(_duilib_deps_skia_configs)
    foreach(_duilib_skia_cfg IN LISTS _duilib_deps_skia_configs)
        if(DUILIB_OS_WINDOWS)
            set(_duilib_skia_platform "windows")
            set(_duilib_skia_arch "${DUILIB_TARGET_ARCH_RESOLVED}")
        else()
            set(_duilib_skia_platform "other")
            set(_duilib_skia_arch "${DUILIB_SYSTEM_PROCESSOR}")
        endif()
        duilib_skia_variant_candidates("${_duilib_skia_cfg}" "${_duilib_skia_platform}"
                                       "${_duilib_skia_arch}" "${MINGW}" _duilib_skia_candidates)
        set(_duilib_skia_resolved "")
        set(_duilib_skia_notes "")
        foreach(_candidate IN LISTS _duilib_skia_candidates)
            set(_candidate_path "${DUILIB_SKIA_ROOT}/out/${_candidate}")
            if(NOT EXISTS "${_candidate_path}")
                continue()
            endif()
            # MinGW 的目录名可能与 MSVC 产物重名（如 llvm.<arch>.debug 存放的是 .lib），
            # 只有包含 .a 静态库的目录才可用于 MinGW，否则继续尝试后续候选。
            if(MINGW)
                file(GLOB _candidate_a_files "${_candidate_path}/*.a")
                if(NOT _candidate_a_files)
                    duilib_tf(_duilib_skia_note "deps.skia_msvc_lib_note"
                              "candidate=${_candidate}")
                    string(APPEND _duilib_skia_notes "    ${_duilib_skia_note}\n")
                    continue()
                endif()
            endif()
            set(_duilib_skia_resolved "${_candidate}")
            break()
        endforeach()
        if(_duilib_skia_resolved STREQUAL "")
            string(REPLACE ";" "\n    " _duilib_skia_candidates_text
                          "${_duilib_skia_candidates}")
            string(APPEND _duilib_skia_error
                "  ${_duilib_skia_cfg}:\n    ${_duilib_skia_candidates_text}\n"
                "${_duilib_skia_notes}")
        endif()
    endforeach()
    if(NOT _duilib_skia_error STREQUAL "")
        duilib_tf(_duilib_skia_what "cmake.skia_dir_missing" "root=${DUILIB_SKIA_ROOT}")
        duilib_t("deps.tried" _duilib_skia_tried)
        duilib_t("deps.off_missing_hint" _duilib_skia_hint)
        message(FATAL_ERROR
            "${_duilib_skia_what}\n"
            "${_duilib_skia_tried}\n${_duilib_skia_error}"
            "  Hint: ${_duilib_skia_hint}")
    endif()
endfunction()

# 配置期检查 SDL3 安装前缀（off 模式）：逐个目标配置解析变体前缀
# （<root>/<variant>），变体目录缺失时回退 <root>（兼容显式传入的单前缀）。
function(_duilib_check_sdl)
    set(_duilib_sdl_platform "other")
    if(DUILIB_OS_WINDOWS)
        set(_duilib_sdl_platform "windows")
        set(_duilib_sdl_arch "${DUILIB_TARGET_ARCH_RESOLVED}")
    else()
        set(_duilib_sdl_arch "${DUILIB_SYSTEM_PROCESSOR}")
        # macOS 的安装产物是 .dylib：必须传 "macos"，否则按 .so 校验误判为缺失
        if(DUILIB_OS_MACOS)
            set(_duilib_sdl_platform "macos")
        endif()
    endif()
    _duilib_deps_skia_configs(_duilib_sdl_configs)
    set(_duilib_sdl_error "")
    foreach(_duilib_sdl_cfg IN LISTS _duilib_sdl_configs)
        if(_duilib_sdl_cfg STREQUAL "debug")
            set(_duilib_sdl_cfg_cap "Debug")
        else()
            set(_duilib_sdl_cfg_cap "Release")
        endif()
        duilib_sdl_prefix_candidates("${_duilib_sdl_cfg_cap}" "${_duilib_sdl_platform}"
                                     "${_duilib_sdl_arch}" "${MINGW}"
                                     "${DUILIB_SDL_ROOT}" _duilib_sdl_candidates)
        set(_duilib_sdl_resolved "")
        foreach(_duilib_sdl_candidate IN LISTS _duilib_sdl_candidates)
            duilib_sdl_prefix_ready("${_duilib_sdl_candidate}" "${_duilib_sdl_platform}"
                                    "${MINGW}" _duilib_sdl_candidate_ok)
            if(_duilib_sdl_candidate_ok)
                set(_duilib_sdl_resolved "${_duilib_sdl_candidate}")
                break()
            endif()
        endforeach()
        if(_duilib_sdl_resolved STREQUAL "")
            string(REPLACE ";" "\n    " _duilib_sdl_candidates_text
                   "${_duilib_sdl_candidates}")
            string(APPEND _duilib_sdl_error
                "  ${_duilib_sdl_cfg}:\n    ${_duilib_sdl_candidates_text}\n")
        endif()
    endforeach()
    if(NOT _duilib_sdl_error STREQUAL "")
        duilib_tf(_duilib_sdl_what "cmake.sdl_prefix_missing" "root=${DUILIB_SDL_ROOT}")
        duilib_t("deps.tried" _duilib_sdl_tried)
        duilib_t("cmake.sdl_prefix_missing_hint" _duilib_sdl_hint)
        message(FATAL_ERROR
            "${_duilib_sdl_what}\n"
            "${_duilib_sdl_tried}\n${_duilib_sdl_error}"
            "  Hint: ${_duilib_sdl_hint}")
    endif()
endfunction()

function(duilib_configure_dependencies)
    if(DUILIB_DEPS_MODE STREQUAL "prepare")
        # 由根 CMakeLists 调用 duilib_add_dependency_targets 后直接返回
        return()
    endif()

    if(DUILIB_DEPS_MODE STREQUAL "auto")
        set(DUILIB_SKIA_AUTOBUILD ON CACHE BOOL "Skip the Skia existence check (deps builds it first)" FORCE)
        # SDL3 同样由 duilib_deps 在编译前安装：配置期只按规则预判变体路径。
        # 与 Skia 的 AUTOBUILD 不同，这里不写缓存（避免切换回 off 模式后残留）；
        # 但必须写到父作用域：函数内的 set() 不会传出去，子目录里的
        # duilib_common.cmake 看不到，首次配置（变体尚未安装）会误报缺少 SDL3。
        set(DUILIB_SDL_AUTOBUILD ON PARENT_SCOPE)
        duilib_msg("deps.auto_ready")
        return()
    endif()

    # off：逐个检查必需依赖
    if(NOT EXISTS "${DUILIB_SKIA_ROOT}")
        duilib_error("deps.skia_source_missing" "deps.skia_source_missing_hint")
    endif()

    _duilib_check_skia()

    if(DUILIB_ENABLE_SDL)
        _duilib_check_sdl()
    endif()

    if(DUILIB_ENABLE_CEF)
        if(DUILIB_OS_WINDOWS)
            if(DUILIB_TARGET_ARCH_RESOLVED STREQUAL "arm64")
                set(_duilib_cef_arch "arm64")
            elseif(DUILIB_TARGET_ARCH_RESOLVED STREQUAL "x86")
                set(_duilib_cef_arch "Win32")
            else()
                set(_duilib_cef_arch "x64")
            endif()
            set(_duilib_cef_suffix "")
            if(DUILIB_CEF_VERSION STREQUAL "109")
                set(_duilib_cef_suffix "_109")
            endif()
            set(_duilib_cef_runtime
                "${DUILIB_ROOT}/bin/libcef_win${_duilib_cef_suffix}/${_duilib_cef_arch}/libcef.dll")
        elseif(DUILIB_OS_LINUX)
            set(_duilib_cef_runtime "${DUILIB_ROOT}/bin/libcef_linux/libcef.so")
        else()
            set(_duilib_cef_runtime "")
        endif()
        if(NOT _duilib_cef_runtime STREQUAL "" AND NOT EXISTS "${_duilib_cef_runtime}")
            duilib_tf(_duilib_cef_what "deps.cef_runtime_missing" "path=${_duilib_cef_runtime}")
            duilib_t("deps.off_missing_hint" _duilib_cef_hint)
            message(FATAL_ERROR "${_duilib_cef_what}\n  Hint: ${_duilib_cef_hint}")
        endif()
    endif()
endfunction()

# 在 all targets 创建后调用：auto 模式下把依赖准备放到编译之前
function(duilib_link_dependency_targets)
    if(NOT TARGET duilib_deps)
        return()
    endif()
    if(TARGET duilib)
        add_dependencies(duilib duilib_deps)
    endif()
    foreach(_duilib_example IN LISTS DUILIB_EXAMPLES)
        if(TARGET ${_duilib_example})
            add_dependencies(${_duilib_example} duilib_deps)
        endif()
    endforeach()
    if(TARGET libcef_dll_wrapper)
        add_dependencies(libcef_dll_wrapper duilib_deps)
    endif()
endfunction()
