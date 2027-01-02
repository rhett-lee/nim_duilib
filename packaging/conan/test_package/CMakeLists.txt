cmake_minimum_required(VERSION 3.25)
project(nim_duilib_conan_test CXX)

find_package(nim_duilib CONFIG REQUIRED)

add_executable(test_package main.cpp)
target_link_libraries(test_package PRIVATE nim_duilib::duilib)
target_compile_features(test_package PRIVATE cxx_std_20)

# sdl3 开启时包里会带 SDL3 头文件与库；检测到就实际调用 SDL API，
# 确认 include 路径、链接依赖与运行期版本都可用。
# Conan 生成的目标把 include 目录包在 $<$<CONFIG:...>> 表达式里，
# check_include_file_cxx 不能直接使用目标属性，改用 CMakeDeps 导出的变量。
include(CheckIncludeFileCXX)
if(nim_duilib_INCLUDE_DIRS)
    set(CMAKE_REQUIRED_INCLUDES ${nim_duilib_INCLUDE_DIRS})
else()
    get_target_property(_nim_include_dirs nim_duilib::duilib INTERFACE_INCLUDE_DIRECTORIES)
    set(CMAKE_REQUIRED_INCLUDES ${_nim_include_dirs})
endif()
check_include_file_cxx("SDL3/SDL.h" NIM_DUILIB_TEST_HAS_SDL3)
if(NIM_DUILIB_TEST_HAS_SDL3)
    target_compile_definitions(test_package PRIVATE NIM_DUILIB_TEST_HAS_SDL3=1)
endif()

# 与文档里的消费端用法一致：find_package 通过 Conan 的 cmake_build_modules
# 自动加载 nim_duilibHelpers.cmake，由 helper 复制资源与运行期 DLL。
nim_duilib_copy_runtime(test_package RESOURCES)
