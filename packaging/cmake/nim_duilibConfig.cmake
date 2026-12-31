# nim_duilib SDK 的 CMake 包配置（发布包内使用）
#
# 用法：
#   find_package(nim_duilib CONFIG REQUIRED)
#   target_link_libraries(my_app PRIVATE nim_duilib::duilib)
#
# 支持两种落位（同一份文件，包根自动探测）：
#   <root>/lib/cmake/nim_duilib/   pack.py 产出的发布 SDK
#   <root>/share/nim_duilib/       cmake --install 的安装树 / vcpkg 安装目录
#
# 安装树若带有 nim_duilibTargets.cmake（install(EXPORT) 产物），本文件会引入它
# 并只追加链接需求；发布 SDK 没有该文件，退化为 INTERFACE IMPORTED 目标。
#
# 可选开关（在 find_package 之前设置）：
#   NIM_DUILIB_SET_MSVC_RUNTIME=OFF        不按 SDK 元数据设置 MSVC 运行库
#   NIM_DUILIB_ALLOW_ARCH_MISMATCH=ON      架构不匹配时只警告
#   NIM_DUILIB_ALLOW_CONFIG_MISMATCH=ON    配置不匹配时只警告
#
# 运行期复制（可选）：
#   include(${nim_duilib_DIR}/nim_duilibHelpers.cmake)   # 本文件已自动 include
#   nim_duilib_copy_runtime(my_app [RESOURCES] [FRAMEWORKS] [DESTINATION <dir>])
#   FRAMEWORKS 仅 macOS：要求目标为 MACOSX_BUNDLE，把 lib/libSDL3*.dylib 复制到
#   <target>.app/Contents/Frameworks，并把 rpath 设为
#   @executable_path/../Frameworks（BUILD_WITH_INSTALL_RPATH，bundle 内的库优先）。

cmake_minimum_required(VERSION 3.25)

if(TARGET nim_duilib::duilib)
    set(nim_duilib_FOUND TRUE)
    return()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/nim_duilibPackageInfo.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/nim_duilibHelpers.cmake")

# 包根目录：候选 + 存在性探测，不能按固定层数推导
#   <root>/share/nim_duilib/     -> ../..   （安装树 / vcpkg）
#   <root>/lib/cmake/nim_duilib/ -> ../../..（发布 SDK）
# vcpkg_cmake_config_fixup 会把固定层数改写为 ../../，探测法对两种落位与搬迁都成立。
set(nim_duilib_ROOT "")
foreach(_nim_root_candidate IN ITEMS
        "${CMAKE_CURRENT_LIST_DIR}/../.."
        "${CMAKE_CURRENT_LIST_DIR}/../../..")
    if(EXISTS "${_nim_root_candidate}/include/duilib/duilib.h")
        get_filename_component(nim_duilib_ROOT "${_nim_root_candidate}" ABSOLUTE)
        break()
    endif()
endforeach()
unset(_nim_root_candidate)

set(nim_duilib_INCLUDE_DIR "${nim_duilib_ROOT}/include")
set(nim_duilib_LIB_DIR "${nim_duilib_ROOT}/lib")
set(nim_duilib_BIN_DIR "${nim_duilib_ROOT}/bin")
# 单配置 Debug 包（vcpkg 的 VCPKG_BUILD_TYPE=debug）：include/share/bin 在包根，
# 静态库/导入库留在 debug/lib。不能只看根 lib 是否存在：开启 sdl3 时依赖会把
# SDL3 的 Release 库装进根 lib，此时仍应选 debug/lib；以根 lib 是否包含 duilib
# 本体库为准切换一次。
set(_nim_debug_lib_dir "${nim_duilib_ROOT}/debug/lib")
if(EXISTS "${_nim_debug_lib_dir}"
   AND NOT EXISTS "${nim_duilib_LIB_DIR}/duilib.lib"
   AND NOT EXISTS "${nim_duilib_LIB_DIR}/libduilib.a"
   AND NOT EXISTS "${nim_duilib_LIB_DIR}/libduilib.dll.a"
   AND (EXISTS "${_nim_debug_lib_dir}/duilib.lib"
        OR EXISTS "${_nim_debug_lib_dir}/libduilib.a"
        OR EXISTS "${_nim_debug_lib_dir}/libduilib.dll.a"))
    set(nim_duilib_LIB_DIR "${_nim_debug_lib_dir}")
endif()
unset(_nim_debug_lib_dir)
set(nim_duilib_VERSION "${NIM_DUILIB_PACKAGE_VERSION}")
set(NIM_DUILIB_VERSION "${NIM_DUILIB_PACKAGE_VERSION}")
set(NIM_DUILIB_MANIFEST "${nim_duilib_ROOT}/MANIFEST.txt")

if(NOT EXISTS "${nim_duilib_INCLUDE_DIR}/duilib/duilib.h")
    message(FATAL_ERROR
        "nim_duilib SDK 不完整：找不到 ${nim_duilib_INCLUDE_DIR}/duilib/duilib.h。\n"
        "已按 <root>/lib/cmake/nim_duilib 与 <root>/share/nim_duilib 两种落位探测"
        "包根，均未命中。\n"
        "请确认 CMAKE_PREFIX_PATH / nim_duilib_DIR 指向发布包或安装树的根目录。")
endif()

# --------------------------------------------------------------------------
# 平台 / 工具链 / 架构 / 配置校验
# --------------------------------------------------------------------------

if(NIM_DUILIB_PACKAGE_SYSTEM STREQUAL "win")
    set(_nim_expected_system "Windows")
elseif(NIM_DUILIB_PACKAGE_SYSTEM STREQUAL "linux")
    set(_nim_expected_system "Linux")
elseif(NIM_DUILIB_PACKAGE_SYSTEM STREQUAL "macos")
    set(_nim_expected_system "Darwin")
elseif(NIM_DUILIB_PACKAGE_SYSTEM STREQUAL "freebsd")
    set(_nim_expected_system "FreeBSD")
else()
    set(_nim_expected_system "${NIM_DUILIB_PACKAGE_SYSTEM}")
endif()
if(NOT CMAKE_SYSTEM_NAME STREQUAL _nim_expected_system)
    message(FATAL_ERROR
        "nim_duilib SDK 平台为 ${NIM_DUILIB_PACKAGE_SYSTEM}，当前工程目标平台为 "
        "${CMAKE_SYSTEM_NAME}，不能混用。")
endif()

if(NIM_DUILIB_PACKAGE_TOOLCHAIN STREQUAL "msvc")
    if(NOT MSVC)
        message(FATAL_ERROR
            "该 nim_duilib SDK 是 MSVC 产物（.lib），当前编译器为 "
            "CMAKE_CXX_COMPILER_ID=${CMAKE_CXX_COMPILER_ID}。请使用 MSVC 构建，"
            "或换用 MinGW 发布包。")
    endif()
elseif(NIM_DUILIB_PACKAGE_TOOLCHAIN STREQUAL "mingw")
    if(NOT MINGW)
        message(FATAL_ERROR
            "该 nim_duilib SDK 是 MinGW 产物（.a/.dll.a），当前编译器不是 MinGW。"
            "请使用 MinGW 构建，或换用 MSVC 发布包。")
    endif()
endif()

if(NIM_DUILIB_PACKAGE_SYSTEM STREQUAL "win")
    if(CMAKE_GENERATOR_PLATFORM)
        string(TOLOWER "${CMAKE_GENERATOR_PLATFORM}" _nim_arch)
        if(_nim_arch STREQUAL "win32")
            set(_nim_arch "x86")
        endif()
    elseif(DEFINED CMAKE_CXX_COMPILER_ARCHITECTURE_ID AND
           CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "ARM64")
        # Ninja 等单配置生成器在 x64 主机上交叉编译 ARM64 时，
        # CMAKE_SYSTEM_PROCESSOR 仍是主机架构，这里用编译器自身的架构标识。
        set(_nim_arch "arm64")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64|ARM64")
        # Ninja 等单配置生成器没有 CMAKE_GENERATOR_PLATFORM，ARM64 主机
        # 仅按指针宽度会被误判为 x64，这里先看目标处理器。
        set(_nim_arch "arm64")
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(_nim_arch "x86")
    else()
        set(_nim_arch "x64")
    endif()
else()
    # macOS 上未指定 CMAKE_OSX_ARCHITECTURES 时，部分环境会把 CMAKE_SYSTEM_PROCESSOR
    # 报成 x86_64，而 AppleClang 实际按原生架构编译（Apple Silicon 上仍是 arm64），
    # 会把正常工程误判成“架构不匹配”。此时以主机架构为准（原生构建），显式指定了
    # CMAKE_OSX_ARCHITECTURES（含交叉编译）则仍用 CMAKE_SYSTEM_PROCESSOR。
    set(_nim_raw_processor "${CMAKE_SYSTEM_PROCESSOR}")
    if(CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND NOT CMAKE_OSX_ARCHITECTURES
       AND CMAKE_HOST_SYSTEM_PROCESSOR)
        set(_nim_raw_processor "${CMAKE_HOST_SYSTEM_PROCESSOR}")
    endif()
    string(TOLOWER "${_nim_raw_processor}" _nim_processor)
    if(_nim_processor MATCHES "aarch64|arm64")
        set(_nim_arch "arm64")
    elseif(_nim_processor MATCHES "i[3-6]86")
        set(_nim_arch "x86")
    else()
        set(_nim_arch "x64")
    endif()
endif()

if(NOT _nim_arch STREQUAL NIM_DUILIB_PACKAGE_ARCH)
    if(NIM_DUILIB_ALLOW_ARCH_MISMATCH)
        message(WARNING
            "nim_duilib SDK 架构为 ${NIM_DUILIB_PACKAGE_ARCH}，当前工程为 ${_nim_arch}；"
            "已按 NIM_DUILIB_ALLOW_ARCH_MISMATCH 放行，链接很可能失败。")
    else()
        message(FATAL_ERROR
            "nim_duilib SDK 架构为 ${NIM_DUILIB_PACKAGE_ARCH}，当前工程为 ${_nim_arch}。"
            "请换用对应架构的发布包，或设置 -DNIM_DUILIB_ALLOW_ARCH_MISMATCH=ON 强行继续。")
    endif()
endif()

if(CMAKE_CONFIGURATION_TYPES)
    message(WARNING
        "当前是多配置生成器，而 nim_duilib 发布包是单配置（${NIM_DUILIB_PACKAGE_CONFIG}）。"
        "构建非 ${NIM_DUILIB_PACKAGE_CONFIG} 配置时会链接到不匹配的运行库；"
        "请为每个配置分别使用对应的发布包。")
elseif(CMAKE_BUILD_TYPE)
    string(TOLOWER "${CMAKE_BUILD_TYPE}" _nim_build_type)
    string(TOLOWER "${NIM_DUILIB_PACKAGE_CONFIG}" _nim_package_config)
    if(NOT _nim_build_type STREQUAL _nim_package_config)
        if(NIM_DUILIB_ALLOW_CONFIG_MISMATCH)
            message(WARNING
                "nim_duilib SDK 配置为 ${NIM_DUILIB_PACKAGE_CONFIG}，工程为 "
                "${CMAKE_BUILD_TYPE}；已按 NIM_DUILIB_ALLOW_CONFIG_MISMATCH 放行。")
        else()
            message(FATAL_ERROR
                "nim_duilib SDK 配置为 ${NIM_DUILIB_PACKAGE_CONFIG}，工程为 "
                "${CMAKE_BUILD_TYPE}。发布包是单配置的，请换用对应配置的包，"
                "或设置 -DNIM_DUILIB_ALLOW_CONFIG_MISMATCH=ON 强行继续。")
        endif()
    endif()
else()
    message(STATUS
        "未设置 CMAKE_BUILD_TYPE；nim_duilib 包为 ${NIM_DUILIB_PACKAGE_CONFIG}，"
        "请自行确认配置一致。")
endif()

# MSVC 运行库：默认对齐 SDK，避免 /MT 与 /MD 混用导致 LNK2038。
if(MSVC AND NIM_DUILIB_PACKAGE_MSVC_RUNTIME)
    if(NOT DEFINED NIM_DUILIB_SET_MSVC_RUNTIME)
        set(NIM_DUILIB_SET_MSVC_RUNTIME ON)
    endif()
    if(NIM_DUILIB_SET_MSVC_RUNTIME)
        if(NIM_DUILIB_PACKAGE_MSVC_RUNTIME STREQUAL "MD")
            if(NIM_DUILIB_PACKAGE_CONFIG STREQUAL "Debug")
                set(_nim_msvc_runtime "MultiThreadedDebugDLL")
            else()
                set(_nim_msvc_runtime "MultiThreadedDLL")
            endif()
        else()
            if(NIM_DUILIB_PACKAGE_CONFIG STREQUAL "Debug")
                set(_nim_msvc_runtime "MultiThreadedDebug")
            else()
                set(_nim_msvc_runtime "MultiThreaded")
            endif()
        endif()

        if(CMAKE_MSVC_RUNTIME_LIBRARY)
            string(FIND "${CMAKE_MSVC_RUNTIME_LIBRARY}" "DLL" _nim_existing_dll_pos)
            if(NOT _nim_existing_dll_pos EQUAL -1)
                set(_nim_existing_md TRUE)
            else()
                set(_nim_existing_md FALSE)
            endif()
            if(NIM_DUILIB_PACKAGE_MSVC_RUNTIME STREQUAL "MD")
                set(_nim_package_md TRUE)
            else()
                set(_nim_package_md FALSE)
            endif()
            if(NOT _nim_existing_md STREQUAL _nim_package_md)
                message(FATAL_ERROR
                    "CMAKE_MSVC_RUNTIME_LIBRARY=${CMAKE_MSVC_RUNTIME_LIBRARY} 与 "
                    "nim_duilib SDK 的运行库（${NIM_DUILIB_PACKAGE_MSVC_RUNTIME}）不一致，"
                    "会触发 LNK2038。请移除该设置，或设置 "
                    "-DNIM_DUILIB_SET_MSVC_RUNTIME=OFF 自行保证一致。")
            endif()
            message(STATUS
                "nim_duilib: 沿用已设置的 CMAKE_MSVC_RUNTIME_LIBRARY="
                "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        else()
            set(CMAKE_MSVC_RUNTIME_LIBRARY "${_nim_msvc_runtime}")
            message(STATUS
                "nim_duilib: 设置 CMAKE_MSVC_RUNTIME_LIBRARY=${_nim_msvc_runtime}"
                "（与 SDK 的 ${NIM_DUILIB_PACKAGE_MSVC_RUNTIME} 对齐）")
        endif()
    endif()
endif()

# --------------------------------------------------------------------------
# include / 宏定义
# --------------------------------------------------------------------------

set(_nim_includes "${nim_duilib_INCLUDE_DIR}")
if(NIM_DUILIB_PACKAGE_HAS_CEF AND NIM_DUILIB_PACKAGE_CEF_SRC)
    set(_nim_cef_include
        "${nim_duilib_INCLUDE_DIR}/duilib/third_party/libcef/${NIM_DUILIB_PACKAGE_CEF_SRC}")
    if(EXISTS "${_nim_cef_include}/include/cef_version.h")
        list(APPEND _nim_includes "${_nim_cef_include}")
    else()
        message(WARNING
            "SDK 声明包含 CEF，但找不到 ${_nim_cef_include}/include/cef_version.h。")
    endif()
endif()

set(_nim_defines
    "DUILIB_SDL=${NIM_DUILIB_PACKAGE_HAS_SDL}"
    "DUILIB_CEF=${NIM_DUILIB_PACKAGE_HAS_CEF}"
    "DUILIB_WEBVIEW2=${NIM_DUILIB_PACKAGE_HAS_WEBVIEW2}"
    "DUILIB_JPEG_TURBO=${NIM_DUILIB_PACKAGE_HAS_JPEG}"
    "DUILIB_LIB_PAG=0")
if(NIM_DUILIB_PACKAGE_IS_DLL)
    list(APPEND _nim_defines "DUILIB_DLL")
endif()
if(WIN32)
    list(APPEND _nim_defines "UNICODE" "_UNICODE")
endif()

# --------------------------------------------------------------------------
# 链接库（全部使用绝对路径，规避 -l 搜索与顺序差异）
# --------------------------------------------------------------------------

function(_nim_duilib_lib_path OUT_VAR BASE_NAME)
    set(_candidates "")
    if(NIM_DUILIB_PACKAGE_TOOLCHAIN STREQUAL "msvc")
        list(APPEND _candidates "${nim_duilib_LIB_DIR}/${BASE_NAME}.lib")
    else()
        if(NIM_DUILIB_PACKAGE_IS_DLL)
            list(APPEND _candidates "${nim_duilib_LIB_DIR}/lib${BASE_NAME}.dll.a")
        endif()
        list(APPEND _candidates "${nim_duilib_LIB_DIR}/lib${BASE_NAME}.a")
        # CEF 的 wrapper 目标名本身带 lib 前缀（libcef_dll_wrapper.a），
        # 归一化后仍按原名查找。
        list(APPEND _candidates "${nim_duilib_LIB_DIR}/${BASE_NAME}.a")
    endif()
    foreach(_candidate IN LISTS _candidates)
        if(EXISTS "${_candidate}")
            set(${OUT_VAR} "${_candidate}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set(${OUT_VAR} "" PARENT_SCOPE)
endfunction()

macro(_nim_duilib_add_lib BASE_NAME)
    _nim_duilib_lib_path(_nim_lib_tmp "${BASE_NAME}")
    if(_nim_lib_tmp)
        list(APPEND _nim_link "${_nim_lib_tmp}")
    endif()
endmacro()

macro(_nim_duilib_require_lib BASE_NAME)
    _nim_duilib_lib_path(_nim_lib_tmp "${BASE_NAME}")
    if(NOT _nim_lib_tmp)
        message(FATAL_ERROR
            "nim_duilib SDK 缺少库 ${BASE_NAME}（lib 目录：${nim_duilib_LIB_DIR}）。")
    endif()
    list(APPEND _nim_link "${_nim_lib_tmp}")
endmacro()

set(_nim_link "")

if(NIM_DUILIB_PACKAGE_IS_DLL)
    # DLL 模式：只链导入库，其余依赖已在 duilib.dll 内。
    _nim_duilib_require_lib("duilib")
else()
    _nim_duilib_require_lib("duilib")
    _nim_duilib_require_lib("duilib-cximage")
    _nim_duilib_require_lib("duilib-webp")
    _nim_duilib_require_lib("duilib-png")
    _nim_duilib_require_lib("duilib-zlib")

    if(NIM_DUILIB_PACKAGE_HAS_SDL)
        set(_nim_sdl_lib "")
        if(NIM_DUILIB_PACKAGE_TOOLCHAIN STREQUAL "msvc")
            if(NIM_DUILIB_PACKAGE_SDL_KIND STREQUAL "shared")
                set(_nim_sdl_lib "${nim_duilib_LIB_DIR}/SDL3.lib")
            else()
                set(_nim_sdl_lib "${nim_duilib_LIB_DIR}/SDL3-static.lib")
            endif()
        elseif(NIM_DUILIB_PACKAGE_TOOLCHAIN STREQUAL "mingw")
            if(NIM_DUILIB_PACKAGE_SDL_KIND STREQUAL "shared")
                set(_nim_sdl_lib "${nim_duilib_LIB_DIR}/libSDL3.dll.a")
            else()
                set(_nim_sdl_lib "${nim_duilib_LIB_DIR}/libSDL3.a")
            endif()
        else()
            file(GLOB _nim_sdl_candidates
                "${nim_duilib_LIB_DIR}/libSDL3.so*"
                "${nim_duilib_LIB_DIR}/libSDL3*.dylib")
            list(SORT _nim_sdl_candidates)
            # 库文件所在前缀里若还有 SDL3 的 CMake 包（vcpkg 的 sdl3 port 与本包共用
            # 同一个前缀），说明这份 libSDL3.a 是外部 port 的产物，而不是 pack.py 打出的
            # 独立 SDK：必须用它的 CMake 目标，否则静态库的传递依赖（fribidi 等）会丢失，
            # 下游链接时报 undefined reference to `fribidi_*`（实测）。
            if(EXISTS "${nim_duilib_LIB_DIR}/../share/sdl3/SDL3Config.cmake")
                find_package(SDL3 CONFIG QUIET)
            endif()
            if(TARGET SDL3::SDL3-static)
                set(_nim_sdl_lib "SDL3::SDL3-static")
            elseif(TARGET SDL3::SDL3)
                set(_nim_sdl_lib "SDL3::SDL3")
            elseif(_nim_sdl_candidates)
                list(GET _nim_sdl_candidates 0 _nim_sdl_lib)
            elseif(EXISTS "${nim_duilib_LIB_DIR}/libSDL3.a")
                set(_nim_sdl_lib "${nim_duilib_LIB_DIR}/libSDL3.a")
            endif()
        endif()
        if(NOT EXISTS "${_nim_sdl_lib}")
            # 包内没有 SDL3：安装时用了 -DDUILIB_SDL_INSTALL=OFF（例如 vcpkg 的
            # sdl3 port 已把 SDL3 装进自己的前缀，本包不再复制一份）。此时改用
            # 上游 SDL3 的 CMake 目标——它自带 SDL3 自身的系统库传递依赖，
            # 比直接链接一个裸静态库更可靠。
            find_package(SDL3 CONFIG QUIET)
            if(TARGET SDL3::SDL3-static)
                set(_nim_sdl_lib "SDL3::SDL3-static")
            elseif(TARGET SDL3::SDL3)
                set(_nim_sdl_lib "SDL3::SDL3")
            endif()
        endif()
        if(NOT EXISTS "${_nim_sdl_lib}" AND NOT TARGET "${_nim_sdl_lib}")
            message(FATAL_ERROR
                "SDK 声明包含 SDL3（${NIM_DUILIB_PACKAGE_SDL_KIND}），但找不到对应的库："
                "${nim_duilib_LIB_DIR}；也未找到 SDL3 的 CMake 包（find_package(SDL3)）。")
        endif()
        list(APPEND _nim_link "${_nim_sdl_lib}")

        if(APPLE)
            # 记录动态库文件名（含 libSDL3.dylib 符号链接），供
            # nim_duilib_copy_runtime(... FRAMEWORKS) 复制到 App Bundle。
            set(_nim_sdl_dylibs "")
            foreach(_nim_sdl_candidate IN LISTS _nim_sdl_candidates)
                if(_nim_sdl_candidate MATCHES "\\.dylib$")
                    get_filename_component(_nim_sdl_name "${_nim_sdl_candidate}" NAME)
                    list(APPEND _nim_sdl_dylibs "${_nim_sdl_name}")
                endif()
            endforeach()
            set_property(GLOBAL PROPERTY NIM_DUILIB_SDL_DYLIBS "${_nim_sdl_dylibs}")
        endif()
    endif()

    _nim_duilib_add_lib("svg")
    _nim_duilib_add_lib("skshaper")
    _nim_duilib_add_lib("skottie")
    _nim_duilib_add_lib("sksg")
    _nim_duilib_add_lib("jsonreader")
    _nim_duilib_add_lib("bentleyottmann")
    _nim_duilib_add_lib("expat")
    _nim_duilib_add_lib("skcms")
    _nim_duilib_add_lib("skresources")
    # libskia 必须放在其他 Skia 库之后：GNU ld 对静态库只做单遍扫描，
    # 放在前面会导致 skottie/skresources/jsonreader 引用的 Skia 符号无法解析
    _nim_duilib_require_lib("skia")

    if(NIM_DUILIB_PACKAGE_HAS_JPEG)
        _nim_duilib_add_lib("turbojpeg-static")
    endif()
    if(NIM_DUILIB_PACKAGE_HAS_WEBVIEW2)
        # 原生 VS 解决方案构建的 duilib（静态库或 DLL 模式）使用静态 loader；
        # CMake 构建的 duilib（静态库或 DLL 模式）使用动态 loader（运行期由
        # nim_duilib_copy_runtime 复制 bin/WebView2Loader.dll）。
        _nim_duilib_add_lib("WebView2LoaderStatic")
    endif()
    if(NIM_DUILIB_PACKAGE_HAS_CEF)
        if(WIN32)
            _nim_duilib_add_lib("libcef")
        elseif(APPLE)
            # macOS 的 CEF 运行时不随 SDK 包收集，由下游按发布文档把
            # Chromium Embedded Framework.framework 放入 .app；这里不提供库。
        else()
            # Linux 的 libcef.so 同时是链接库与运行库，随包放在
            # bin/libcef_linux/，直接用绝对路径链接，避免重复打包。
            set(_nim_cef_so "${nim_duilib_BIN_DIR}/libcef_linux/libcef.so")
            if(EXISTS "${_nim_cef_so}")
                list(APPEND _nim_link "${_nim_cef_so}")
            else()
                message(FATAL_ERROR
                    "SDK 声明包含 CEF，但找不到 ${_nim_cef_so}。")
            endif()
        endif()
        if(NIM_DUILIB_PACKAGE_CEF_WRAPPER)
            _nim_duilib_add_lib("${NIM_DUILIB_PACKAGE_CEF_WRAPPER}")
        endif()
    endif()
endif()

# DLL 模式且 SDL3 为共享库：下游/示例直接调用 SDL API（如 ChildWindow 的
# SDL_CreateRenderer）时需要导入库；链接后与 duilib.dll 共用同一个 SDL3.dll。
# 静态 SDL 的旧包不补链，否则 exe 里会出现第二份 SDL 状态（渲染器拿不到窗口）。
if(NIM_DUILIB_PACKAGE_IS_DLL AND NIM_DUILIB_PACKAGE_HAS_SDL
        AND NIM_DUILIB_PACKAGE_SDL_KIND STREQUAL "shared" AND WIN32)
    if(NIM_DUILIB_PACKAGE_TOOLCHAIN STREQUAL "mingw")
        set(_nim_sdl_import "${nim_duilib_LIB_DIR}/libSDL3.dll.a")
    else()
        set(_nim_sdl_import "${nim_duilib_LIB_DIR}/SDL3.lib")
    endif()
    if(NOT EXISTS "${_nim_sdl_import}")
        message(FATAL_ERROR
            "SDK 的 SDL3 为共享库（DLL 模式），但缺少导入库：${_nim_sdl_import}")
    endif()
    list(APPEND _nim_link "${_nim_sdl_import}")
endif()

set(_nim_compile_options "")
if(MSVC)
    # 与 VS 属性表一致：头文件含 UTF-8 中文注释，显式指定源码编码
    list(APPEND _nim_compile_options "/utf-8")
endif()

set(_nim_link_options "")
if(MSVC AND NIM_DUILIB_PACKAGE_CONFIG STREQUAL "Debug" AND NOT NIM_DUILIB_PACKAGE_IS_DLL)
    # 与 VS 属性表一致：静态 Debug 下屏蔽 release CRT，避免预编译的
    # turbojpeg-static.lib（/MT）触发 LNK4098；DLL 模式已用动态 turbojpeg，
    # 导入库不携带 CRT 指令，不再屏蔽。
    list(APPEND _nim_link_options "/NODEFAULTLIB:libcmt.lib")
endif()
if(WIN32)
    list(APPEND _nim_link
        Comctl32 Imm32 Opengl32 User32 shlwapi)
    if(NIM_DUILIB_PACKAGE_HAS_SDL)
        # SDL3 静态库在 Windows 上还引用 hid/mincore/dinput8 中的符号
        list(APPEND _nim_link Version Winmm Setupapi Hid Mincore Dinput8)
    endif()
    if(NIM_DUILIB_PACKAGE_HAS_WEBVIEW2)
        list(APPEND _nim_link WinInet)
    endif()
    if(MSVC AND NIM_DUILIB_PACKAGE_HAS_CEF AND NOT NIM_DUILIB_PACKAGE_IS_DLL)
        list(APPEND _nim_link_options "/DELAYLOAD:libcef.dll")
    endif()
elseif(APPLE)
    find_library(_nim_accelerate Accelerate REQUIRED)
    find_library(_nim_corefoundation CoreFoundation REQUIRED)
    find_library(_nim_coretext CoreText REQUIRED)
    find_library(_nim_coregraphics CoreGraphics REQUIRED)
    list(APPEND _nim_link
        "${_nim_accelerate}" "${_nim_corefoundation}"
        "${_nim_coretext}" "${_nim_coregraphics}" pthread dl
        "-framework AppKit" "-framework Foundation"
        "-framework Metal" "-framework Cocoa")
else()
    find_package(X11 REQUIRED)
    find_package(Freetype REQUIRED)
    find_package(Fontconfig REQUIRED)
    list(APPEND _nim_link
        X11::X11 Freetype::Freetype Fontconfig::Fontconfig pthread dl)

    # Wayland 客户端库（可选依赖）：
    # 构建 libduilib.a 时若检测到 wayland-client，会把窗口自绘阴影点击穿透的
    # 实现（wl_surface/wl_region）编入库中，静态链接时产生对 wl_* 符号的未解析
    # 引用；构建机没装 Wayland 开发包时则不会产生这些符号。
    # 这里按目标机的实际安装情况补链：未安装时不引入该依赖，安装了则链接，
    # 避免下游消费静态包时出现 "undefined reference to `wl_compositor_interface'"。
    find_library(_nim_wayland_client NAMES wayland-client)
    if(_nim_wayland_client)
        list(APPEND _nim_link "${_nim_wayland_client}")
    endif()
endif()

# --------------------------------------------------------------------------
# imported target
#
# 导出目标优先：安装树 / vcpkg 由 install(EXPORT) 生成 nim_duilibTargets.cmake，
# 自带 IMPORTED_LOCATION 与 include 目录。发布 SDK 没有该文件，退化为
# INTERFACE IMPORTED 目标，只承载编译与链接需求。
# --------------------------------------------------------------------------

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/nim_duilibTargets.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/nim_duilibTargets.cmake")
endif()

if(NOT TARGET nim_duilib::duilib)
    add_library(nim_duilib::duilib INTERFACE IMPORTED GLOBAL)
    set_property(TARGET nim_duilib::duilib PROPERTY
                 INTERFACE_INCLUDE_DIRECTORIES "${_nim_includes}")
endif()

# 其余属性一律追加：导出目标可能已带 C++ 标准与 include 目录，用户也可能在
# find_package 之前往同名目标追加过需求，整体覆盖会丢掉它们。
if(_nim_defines)
    set_property(TARGET nim_duilib::duilib APPEND PROPERTY
                 INTERFACE_COMPILE_DEFINITIONS "${_nim_defines}")
endif()
if(_nim_compile_options)
    set_property(TARGET nim_duilib::duilib APPEND PROPERTY
                 INTERFACE_COMPILE_OPTIONS "${_nim_compile_options}")
endif()
if(_nim_link)
    set_property(TARGET nim_duilib::duilib APPEND PROPERTY
                 INTERFACE_LINK_LIBRARIES "${_nim_link}")
endif()
if(_nim_link_options)
    set_property(TARGET nim_duilib::duilib APPEND PROPERTY
                 INTERFACE_LINK_OPTIONS "${_nim_link_options}")
endif()
set_property(TARGET nim_duilib::duilib APPEND PROPERTY
             INTERFACE_COMPILE_FEATURES "cxx_std_20")

# 供 nim_duilibHelpers.cmake 使用
set_property(GLOBAL PROPERTY NIM_DUILIB_ROOT "${nim_duilib_ROOT}")
# 只登记包里真实位于 bin/ 根目录的运行期 DLL。旧包元数据可能把
# bin/libcef_win[_109]/<arch>/ 下的 CEF 运行时文件名摊平列出，按存在性过滤后
# nim_duilib_copy_runtime 不会去复制不存在的 bin/<name>。
set(_nim_runtime_dlls "")
set(_nim_missing_runtime_dlls "")
foreach(_nim_dll IN LISTS NIM_DUILIB_PACKAGE_RUNTIME_DLLS)
    if(EXISTS "${nim_duilib_ROOT}/bin/${_nim_dll}")
        list(APPEND _nim_runtime_dlls "${_nim_dll}")
    else()
        list(APPEND _nim_missing_runtime_dlls "${_nim_dll}")
    endif()
endforeach()
if(_nim_missing_runtime_dlls)
    string(REPLACE ";" ", " _nim_missing_text "${_nim_missing_runtime_dlls}")
    message(STATUS
        "nim_duilib: 以下运行期 DLL 不在 bin/ 根目录，已跳过（CEF 运行时请整体复制"
        " bin/libcef_win[_109]/<arch>/）：${_nim_missing_text}")
endif()
set_property(GLOBAL PROPERTY NIM_DUILIB_RUNTIME_DLLS "${_nim_runtime_dlls}")

# 常用查询变量
set(NIM_DUILIB_HAS_SDL "${NIM_DUILIB_PACKAGE_HAS_SDL}")
set(NIM_DUILIB_HAS_WEBVIEW2 "${NIM_DUILIB_PACKAGE_HAS_WEBVIEW2}")
set(NIM_DUILIB_HAS_JPEG "${NIM_DUILIB_PACKAGE_HAS_JPEG}")
set(NIM_DUILIB_HAS_CEF "${NIM_DUILIB_PACKAGE_HAS_CEF}")
set(NIM_DUILIB_IS_DLL "${NIM_DUILIB_PACKAGE_IS_DLL}")
set(nim_duilib_FOUND TRUE)

message(STATUS
    "nim_duilib ${NIM_DUILIB_PACKAGE_VERSION} (${NIM_DUILIB_PACKAGE_SYSTEM}-"
    "${NIM_DUILIB_PACKAGE_ARCH}, ${NIM_DUILIB_PACKAGE_CONFIG}, "
    "${NIM_DUILIB_PACKAGE_TOOLCHAIN})")
