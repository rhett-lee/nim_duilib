cmake_minimum_required(VERSION 3.25)
project(nim_duilib_conan_test CXX)

find_package(nim_duilib CONFIG REQUIRED)

add_executable(test_package main.cpp)
target_link_libraries(test_package PRIVATE nim_duilib::duilib)
target_compile_features(test_package PRIVATE cxx_std_20)

# 与文档里的消费端用法一致：find_package 通过 Conan 的 cmake_build_modules
# 自动加载 nim_duilibHelpers.cmake，由 helper 复制资源与运行期 DLL。
nim_duilib_copy_runtime(test_package RESOURCES)
