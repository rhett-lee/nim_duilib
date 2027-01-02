cmake_minimum_required(VERSION 3.25)
project(nim_duilib_test_package CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nim_duilib CONFIG REQUIRED)

add_executable(test_package main.cpp)
target_link_libraries(test_package PRIVATE nim_duilib::duilib)

# 校验随包资源能被复制到可执行文件旁（resources/themes/default/global.xml）
nim_duilib_copy_runtime(test_package RESOURCES)
