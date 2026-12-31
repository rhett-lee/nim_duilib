# 最低版本 3.25，与根工程及构建入口保持一致（见 build/docs/environment.md 与 build/docs/build-reference.md）。
cmake_minimum_required(VERSION 3.25)

# 构建消息（中英文唯一维护点）：cmake/i18n/messages.json；本文件既被根工程
# add_subdirectory() 引入，也支持单独配置，因此在这里独立 include 一次。
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/duilib_i18n.cmake")

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  duilib_t("cmake.in_tree_build" _duilib_in_tree_what)
  duilib_tf(_duilib_in_tree_hint "cmake.in_tree_build_hint" "source=${CMAKE_SOURCE_DIR}")
  message(FATAL_ERROR "${_duilib_in_tree_what}\n  Hint: ${_duilib_in_tree_hint}")
endif()

# duilib
# MSVC runtime library flags are selected by an abstraction.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
if(DUILIB_MD)
    # MD/MDd
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
else()
    # MT/MTd
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
# duilib end

project(duilib CXX C)

if(MSVC)
    # 源文件为UTF8编码
    add_compile_options("/utf-8")
    
    # Ninja 已按 -j 并行编译每个源文件，再对每个 cl.exe 加 /MP 会按核心数
    # 再开一层线程导致严重过订阅；只在非 Ninja 生成器（MSBuild 等）下启用 /MP。
    if(NOT CMAKE_GENERATOR MATCHES "Ninja")
        # 获取系统逻辑核心数
        cmake_host_system_information(RESULT CPU_CORES QUERY NUMBER_OF_LOGICAL_CORES)
        # 设置C/C++编译选项（开启多线程编译）
        add_compile_options($<$<COMPILE_LANGUAGE:C>:/MP${CPU_CORES}>)
        add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/MP${CPU_CORES}>)
    endif()
endif()

set(CMAKE_CXX_STANDARD 20) # C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON) # C++20

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")  # Windows
    add_definitions(-DUNICODE -D_UNICODE)
endif()

#Skia的编译选项
add_definitions(-DSK_GANESH -DSK_GL -DSK_RELEASE)

#设置libcef目录路径
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")  # macOS
    set(CEF_LIB_DIR "libcef_macos")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")  # Linux
    set(CEF_LIB_DIR "libcef_linux")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")  # Windows
    if(DUILIB_CEF_VERSION STREQUAL "109")
        set(CEF_LIB_DIR "libcef_win_109")
    else()
        set(CEF_LIB_DIR "libcef_win")
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")  # FreeBSD
    duilib_warn("cmake.cef_freebsd_unsupported")
    set(CEF_LIB_DIR "")  # Empty or set to a dummy value
else()
    duilib_tf(_duilib_platform_what "cmake.platform_unsupported"
              "platform=${CMAKE_SYSTEM_NAME}")
    duilib_t("cmake.platform_unsupported_hint" _duilib_platform_hint)
    message(FATAL_ERROR "${_duilib_platform_what}\n  Hint: ${_duilib_platform_hint}")
endif()

# CEF功能开关：默认开启（与加入本开关前的行为一致）
# FreeBSD平台不支持CEF，默认关闭；若外部强制打开，则在此关闭并给出提示
if(CEF_LIB_DIR)
    option(DUILIB_ENABLE_CEF "Enable CEF" ON)
else()
    option(DUILIB_ENABLE_CEF "Enable CEF" OFF)
endif()
if(DUILIB_ENABLE_CEF AND NOT CEF_LIB_DIR)
    duilib_tf(_duilib_cef_forced_line "cmake.cef_force_disabled"
              "platform=${CMAKE_SYSTEM_NAME}")
    message(STATUS "${_duilib_cef_forced_line}")
    set(DUILIB_ENABLE_CEF OFF)
endif()

# Set include directories
get_filename_component(DUILIB_SRC_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../" ABSOLUTE)
if(DUILIB_SKIA_ROOT)
    get_filename_component(SKIA_SRC_ROOT_DIR "${DUILIB_SKIA_ROOT}" ABSOLUTE)
else()
    get_filename_component(SKIA_SRC_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../skia/" ABSOLUTE)
endif()
if(DUILIB_SDL_ROOT)
    get_filename_component(SDL_SRC_ROOT_DIR "${DUILIB_SDL_ROOT}" ABSOLUTE)
else()
    get_filename_component(SDL_SRC_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../SDL3/" ABSOLUTE)
endif()
# Windows 上 SDL3 按配置安装到不同的变体前缀（<root>/<variant>），头文件在各变体
# 中内容相同但目录按配置切换：根工程由 duilib_root_options.cmake 解析出目录
# （多配置生成器下是 $<CONFIG:Debug> 生成器表达式，与链接的变体一一对应）。
if(DEFINED DUILIB_SDL_INCLUDE_DIR AND NOT DUILIB_SDL_INCLUDE_DIR STREQUAL "")
    set(_duilib_sdl_include_dir "${DUILIB_SDL_INCLUDE_DIR}")
else()
    set(_duilib_sdl_include_dir "${SDL_SRC_ROOT_DIR}/include")
endif()

# Always include these directories（收集到列表，等库目标创建后应用到目标上，见 CM-17）
list(APPEND DUILIB_TARGET_INCLUDE_DIRS
    "${DUILIB_SRC_ROOT_DIR}"
    "${SKIA_SRC_ROOT_DIR}"
    "${_duilib_sdl_include_dir}"
)
unset(_duilib_sdl_include_dir)

# Conditionally include CEF directory（仅在开启CEF功能时添加）
if(DUILIB_ENABLE_CEF)
    get_filename_component(CEF_INCLUDE_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/third_party/libcef/${CEF_LIB_DIR}/" ABSOLUTE)
    list(APPEND DUILIB_TARGET_INCLUDE_DIRS "${CEF_INCLUDE_ROOT_DIR}")
    duilib_msg("cmake.cef_include_path" "${CEF_INCLUDE_ROOT_DIR}")
else()
    duilib_msg("cmake.cef_includes_disabled")
endif()

#设置库文件的输出目录（D-2：按平台/配置分目录，规则见 cmake/duilib_lib_output.cmake）
include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_lib_output.cmake")

# DLL 模式：共享库需要自己链接 Skia/SDL/CEF 与第三方静态库，
# 依赖路径/库名由 duilib_common.cmake 统一解析（与示例工程一致）。
if(DUILIB_DLL)
    include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_common.cmake")
endif()

#添加源代码文件
aux_source_directory(${CMAKE_CURRENT_LIST_DIR} DIR_LIB_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Animation ANIMATION_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Box BOX_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Layout LAYOUT_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Control CONTROL_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Core CORE_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Image IMAGE_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Render RENDER_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/RenderSkia RENDER_SKIA_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/Utils UTILS_SRC)

# CEF源文件仅支持Windows、Linux、macOS平台，其他平台不支持
if(DUILIB_ENABLE_CEF)
    aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/CEFControl CEF_CONTROL_SRC)
    aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/CEFControl/internal CEF_CONTROL_INTERNAL_SRC)
    duilib_tf(_duilib_cef_src_line "cmake.cef_sources_enabled"
              "platform=${CMAKE_SYSTEM_NAME}")
    message(STATUS "${_duilib_cef_src_line}")

    # Windows平台专有的CEF源文件
    if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/CEFControl/internal/Windows CEF_CONTROL_INTERNAL_WINDOWS_SRC)
    endif()

    # 非macOS平台，删除macOS专有的CEF源文件(*.mm)，避免出现编译错误
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        list(REMOVE_ITEM CEF_CONTROL_SRC ${CMAKE_CURRENT_LIST_DIR}/CEFControl/CefWindowUtils_MacOS.mm)
        duilib_tf(_duilib_cef_mac_line "cmake.cef_macos_sources_removed"
                  "platform=${CMAKE_SYSTEM_NAME}")
        message(STATUS "${_duilib_cef_mac_line}")
    endif()
else()
    duilib_msg("cmake.cef_sources_disabled")
endif()

# 非macOS平台，删除macOS专有的源文件(*.mm/*.h)，避免出现编译错误
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    list(REMOVE_ITEM CORE_SRC ${CMAKE_CURRENT_LIST_DIR}/Core/SDL_MacOS.mm)
    list(REMOVE_ITEM CORE_SRC ${CMAKE_CURRENT_LIST_DIR}/Core/SDL_MacOS.h)
    list(REMOVE_ITEM CORE_SRC ${CMAKE_CURRENT_LIST_DIR}/Core/ClickThrough_MacOS.mm)
    list(REMOVE_ITEM UTILS_SRC ${CMAKE_CURRENT_LIST_DIR}/Utils/ScreenCapture_MacOS.mm)
    duilib_tf(_duilib_mac_src_line "cmake.macos_sources_removed"
              "platform=${CMAKE_SYSTEM_NAME}")
    message(STATUS "${_duilib_mac_src_line}")
endif()

aux_source_directory(${DUILIB_SRC_ROOT_DIR}/duilib/third_party/apng APNG_SRC)
aux_source_directory(${DUILIB_SRC_ROOT_DIR}/duilib/third_party/stb_image STB_SRC)
aux_source_directory(${DUILIB_SRC_ROOT_DIR}/duilib/third_party/svg SVG_SRC)
aux_source_directory(${DUILIB_SRC_ROOT_DIR}/duilib/third_party/convert_utf UTF_SRC)
aux_source_directory(${DUILIB_SRC_ROOT_DIR}/duilib/third_party/xml XML_SRC)

set(UNZIP_HDRS
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/zlib/contrib/minizip/ioapi.h
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/zlib/contrib/minizip/unzip.h
)

set(UNZIP_SRCS
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/zlib/contrib/minizip/ioapi.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/zlib/contrib/minizip/unzip.c
)

set(GIFLIB_HDRS
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gif_hash.h
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gif_lib.h
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gif_lib_private.h
)

set(GIFLIB_SRCS
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/dgif_lib.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/egif_lib.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gif_err.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gif_font.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gif_hash.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/gifalloc.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/openbsd-reallocarray.c
    ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/giflib/quantize.c
)

set(SKIA_HDRS
    ${SKIA_SRC_ROOT_DIR}/tools/window/DisplayParams.h
    ${SKIA_SRC_ROOT_DIR}/tools/window/RasterWindowContext.h
    ${SKIA_SRC_ROOT_DIR}/tools/window/WindowContext.h
    ${SKIA_SRC_ROOT_DIR}/tools/window/GLWindowContext.h
)

set(SKIA_SRCS
    ${SKIA_SRC_ROOT_DIR}/tools/window/WindowContext.cpp
    ${SKIA_SRC_ROOT_DIR}/tools/window/GLWindowContext.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    # Windows平台，单独依赖的几个Skia源码文件
    set(SKIA_WGL_SRCS
        ${SKIA_SRC_ROOT_DIR}/tools/ganesh/gl/win/SkWGL.h
        ${SKIA_SRC_ROOT_DIR}/tools/ganesh/gl/win/SkWGL_win.cpp
    )
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    # Windows平台，单独依赖的源码文件
    set(UDIS_HDRS 
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/decode.h
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/extern.h
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/itab.h
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/syn.h
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/types.h
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/udint.h
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/udis86.h
    )
    set(UDIS_SRCS 
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/udis86.c
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/syn-att.c
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/syn-intel.c
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/syn.c
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/itab.c
        ${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/decode.c
    )
endif()

# Define the base sources (always included)
set(LIBRARY_SOURCES
    ${DIR_LIB_SRC}
    ${ANIMATION_SRC}
    ${BOX_SRC}
    ${LAYOUT_SRC}    
    ${CONTROL_SRC}
    ${CORE_SRC}
    ${IMAGE_SRC}
    ${RENDER_SRC}
    ${RENDER_SKIA_SRC}
    ${UTILS_SRC}
    ${APNG_SRC}
    ${STB_SRC}
    ${SVG_SRC}
    ${UTF_SRC}
    ${XML_SRC}
    ${UNZIP_HDRS}
    ${UNZIP_SRCS}
    ${GIFLIB_HDRS}
    ${GIFLIB_SRCS}
    ${SKIA_HDRS}
    ${SKIA_SRCS}
)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")  # Windows, WebView2
    aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/WebView2 WEBVIEW2_CONTROL_SRC)
    list(APPEND LIBRARY_SOURCES
        ${WEBVIEW2_CONTROL_SRC}
    )
    # Windows平台专有的Skia源码文件
    list(APPEND LIBRARY_SOURCES
        ${SKIA_WGL_SRCS}
    )
    # Windows平台专有的源码文件
    list(APPEND LIBRARY_SOURCES
        ${UDIS_HDRS}
        ${UDIS_SRCS}
    )
endif()

# CEF源文件仅支持Windows、Linux、macOS平台，其他平台不支持（收集与过滤见上方同名判断）
if(DUILIB_ENABLE_CEF)
    list(APPEND LIBRARY_SOURCES
        ${CEF_CONTROL_SRC}
        ${CEF_CONTROL_INTERNAL_SRC}
    )
    # Windows平台专有的CEF源文件
    if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        list(APPEND LIBRARY_SOURCES
            ${CEF_CONTROL_INTERNAL_WINDOWS_SRC}
        )
    endif()
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    # 字体相关依赖（与示例程序共用同一份定义）
    include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_unix_font_libs.cmake")
    add_library(${PROJECT_NAME} STATIC ${LIBRARY_SOURCES})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${DUILIB_FONT_LIBS})
elseif(DUILIB_DLL)
    # Create the shared library (Windows DLL mode)
    add_library(${PROJECT_NAME} SHARED ${LIBRARY_SOURCES})
else()
    # 静态库：Windows 静态模式与全部 Unix 平台。显式 STATIC，避免全局
    # -DBUILD_SHARED_LIBS=ON 在不支持的平台上产出无人验证过的 .so
    add_library(${PROJECT_NAME} STATIC ${LIBRARY_SOURCES})
endif()

# 命名空间别名：安装后 install(EXPORT) 导出的目标名同样是 nim_duilib::duilib，
# 源码树内与消费端写法保持一致（示例工程也可直接链接该别名）。
add_library(nim_duilib::duilib ALIAS ${PROJECT_NAME})

# Linux / FreeBSD 的 Wayland 客户端库（可选依赖）：
# 用于实现窗口自绘阴影区域的点击穿透；未安装时该功能自动降级为不处理
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_wayland_libs.cmake")
    if(DUILIB_HAS_WAYLAND_CLIENT)
        target_compile_definitions(${PROJECT_NAME} PRIVATE DUILIB_HAS_WAYLAND_CLIENT=1)
        target_include_directories(${PROJECT_NAME} PRIVATE ${DUILIB_WAYLAND_INCLUDE_DIR})
        target_link_libraries(${PROJECT_NAME} PRIVATE ${DUILIB_WAYLAND_LIBS})
    endif()
endif()

# 把include目录应用到库目标上（CM-17：不再使用目录级的全局 include_directories）
# 对外（PUBLIC）只暴露仓库根：公共头一律以 "duilib/..." 形式引用，且不泄漏
# Skia/SDL/CEF 的源码树路径；安装后对外只剩 <prefix>/include（见 S3）。
# 源码根在 PRIVATE 列表里重复出现一次会变成重复的 -I，这里先剔掉。
set(_duilib_private_include_dirs ${DUILIB_TARGET_INCLUDE_DIRS})
list(REMOVE_ITEM _duilib_private_include_dirs "${DUILIB_SRC_ROOT_DIR}")
target_include_directories(${PROJECT_NAME}
    PUBLIC
        "$<BUILD_INTERFACE:${DUILIB_SRC_ROOT_DIR}>"
        "$<INSTALL_INTERFACE:include>"
    PRIVATE
        ${_duilib_private_include_dirs})
unset(_duilib_private_include_dirs)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    if(DUILIB_ENABLE_SDL)
        # Enable SDL support for windows
        target_compile_definitions(${PROJECT_NAME} PRIVATE DUILIB_SDL=1)
    endif()
    # DLL 模式下 SDL3 是共享库，运行期必须有 SDL3.dll 与 exe/duilib.dll 同目录。
    # 复制目标挂在库目标上（而不是示例目标）：整树构建、`--target X`、`--no-examples`
    # 三种路径都会先完成复制（细节见 cmake/duilib_common.cmake 中的函数说明）。
    # 静态模式使用静态 SDL3，不复制 DLL，也不需要在这里额外包含 duilib_common。
    if(DUILIB_DLL)
        if(NOT COMMAND duilib_add_sdl_runtime_copy)
            include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_common.cmake")
        endif()
        duilib_add_sdl_runtime_copy()
    endif()
endif()

if(NOT DUILIB_ENABLE_CEF)
    # 关闭CEF功能时，源码中不再包含CEF的头文件（见 duilib.cpp）
    target_compile_definitions(${PROJECT_NAME} PRIVATE DUILIB_NO_CEF=1)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")  # Windows, WebView2
    target_compile_definitions(${PROJECT_NAME} PRIVATE DUILIB_WEBVIEW2=1)
    # CMake 构建（静态库或 DLL 模式）统一使用动态 loader，运行期需要与可执行文件同级的
    # WebView2Loader.dll；原生 VS 解决方案（静态库或 DLL 模式）通过 WebView2Settings.props
    # 链接静态 loader（WebView2LoaderStatic.lib）。
    target_compile_definitions(${PROJECT_NAME} PRIVATE DUILIB_USE_WEBVIEW2_LOADER_DLL=1)
endif()

# ---------------------------------------------------------------------------
# Windows DLL 模式（DUILIB_DLL=ON）
#
# 共享库需要自己链接所有第三方静态库；下游只链接 duilib 导入库即可。
# 输出命名与 MSBuild 的 DLL 模式保持一致（见 msvc/PropertySheets/
# DuilibSettings.props），这样 pack.py 无需区分构建系统：
#   x64/arm64: bin/duilib.dll / bin/duilib_d.dll，lib/.../duilib.lib
#   x86      : bin/duilib32.dll / bin/duilib32_d.dll，lib/.../duilib.lib
# 导入库在不同配置下都叫 duilib.lib（目录已按配置区分）。
# ---------------------------------------------------------------------------
if(DUILIB_DLL)
    set(_duilib_dll_base "duilib")
    if(DUILIB_SYSTEM_PROCESSOR STREQUAL "x86")
        set(_duilib_dll_base "duilib32")
    endif()

    set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_NAME "$<IF:$<CONFIG:Debug>,${_duilib_dll_base}_d,${_duilib_dll_base}>"
        # 导入库名与 MSBuild 一致：x86 的 DLL 叫 duilib32*.dll，但导入库仍为
        # duilib.lib（下游 props/CMake 只认这个名字）。
        ARCHIVE_OUTPUT_NAME "duilib"
        RUNTIME_OUTPUT_DIRECTORY "${DUILIB_BIN_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${DUILIB_BIN_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${DUILIB_BIN_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${DUILIB_BIN_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${DUILIB_BIN_PATH}"
    )

    # 编译 DLL 时导出符号；使用方看到的是 dllimport
    target_compile_definitions(${PROJECT_NAME} PRIVATE DUILIB_DLL DUILIB_EXPORTS)
    target_compile_definitions(${PROJECT_NAME} INTERFACE DUILIB_DLL)

    # 第三方静态库（zlib/png/cximage/webp）
    foreach(_duilib_lib IN LISTS DUILIB_LIBS)
        if(NOT _duilib_lib STREQUAL "duilib")
            target_link_libraries(${PROJECT_NAME} PRIVATE ${_duilib_lib})
        endif()
    endforeach()

    target_link_libraries(${PROJECT_NAME} PRIVATE ${DUILIB_SKIA_LIBS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${DUILIB_SDL_LIBS})
    if(DUILIB_ENABLE_SDL)
        # SDL3 静态库在 Windows 上直接引用这些系统库（与示例链接列表保持一致）
        target_link_libraries(${PROJECT_NAME} PRIVATE
            Version Winmm Setupapi Hid Mincore Dinput8)
    endif()
    if(DUILIB_ENABLE_CEF)
        target_link_directories(${PROJECT_NAME} PRIVATE "${DUILIB_CEF_LIB_PATH}")
        target_link_libraries(${PROJECT_NAME} PRIVATE ${DUILIB_CEF_LIBS})
        if(NOT DUILIB_MINGW)
            # duilib.dll 内包含 CEF 代码；延迟加载 libcef.dll，使不启用 CEF
            # 的示例无需在 bin/libcef_win/<arch> 存在时也能启动。
            target_link_options(${PROJECT_NAME} PRIVATE
                "/DELAYLOAD:libcef.dll"
                "/DEFAULTLIB:delayimp.lib")
        endif()
    endif()

    target_link_libraries(${PROJECT_NAME} PRIVATE
        Comctl32 Imm32 Opengl32 User32 shlwapi WinInet)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # 由于Skia内部会自动开启AVX/AVX2等编译参数，duilib内部直接引用了部分源码，需要保持编译选项一致
    include(${DUILIB_SRC_ROOT_DIR}/cmake/duilib_compiles.cmake)

    # 编译器的参数（公共定义见 cmake/duilib_compiler_flags.cmake）
    include(${DUILIB_SRC_ROOT_DIR}/cmake/duilib_compiler_flags.cmake)

    #第三方giflib源码中的有符号/无符号比较告警：非本项目代码，定向关闭（GCC与Clang都会告警）
    set_source_files_properties(${GIFLIB_SRCS} PROPERTIES COMPILE_OPTIONS "-Wno-sign-compare")

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        list(APPEND DUILIB_CXX_COMPILER_FLAGS
            -Wno-cast-function-type
          )
          set_source_files_properties("${DUILIB_SRC_ROOT_DIR}/duilib/third_party/libudis86/decode.c" PROPERTIES COMPILE_OPTIONS "-Wno-implicit-fallthrough")

          #Skia的SkTemplates.h使用了clang专属属性（clang::reinitializes），GCC下会产生-Wattributes警告
          set_property(SOURCE "${SKIA_SRC_ROOT_DIR}/tools/window/WindowContext.cpp"
                              "${SKIA_SRC_ROOT_DIR}/tools/window/GLWindowContext.cpp"
                       APPEND PROPERTY COMPILE_OPTIONS "-Wno-attributes")
          if(DUILIB_HAVE_AVX2)
            set_property(SOURCE "${SKIA_SRC_ROOT_DIR}/tools/window/GLWindowContext.cpp" APPEND PROPERTY COMPILE_OPTIONS "-mavx2")
          elseif(DUILIB_HAVE_AVX)
            set_property(SOURCE "${SKIA_SRC_ROOT_DIR}/tools/window/GLWindowContext.cpp" APPEND PROPERTY COMPILE_OPTIONS "-mavx")
          endif()
    endif()

    target_compile_options(${PROJECT_NAME} PRIVATE ${DUILIB_COMPILER_FLAGS})
    target_compile_options(${PROJECT_NAME} PRIVATE $<$<COMPILE_LANGUAGE:CXX>: ${DUILIB_CXX_COMPILER_FLAGS}>)
endif()
