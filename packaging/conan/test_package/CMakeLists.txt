cmake_minimum_required(VERSION 3.25)
project(nim_duilib_conan_test CXX)

find_package(nim_duilib CONFIG REQUIRED)

add_executable(test_package main.cpp)
target_link_libraries(test_package PRIVATE nim_duilib::duilib)
target_compile_features(test_package PRIVATE cxx_std_20)

# 运行期资源随包放在 bin/resources，由 test_package/conanfile.py 把包内路径传进来；
# 构建后复制到可执行文件旁边，让用例不依赖当前工作目录。
if(NIM_DUILIB_RESOURCES_DIR AND EXISTS "${NIM_DUILIB_RESOURCES_DIR}/themes/default/global.xml")
    add_custom_command(TARGET test_package POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${NIM_DUILIB_RESOURCES_DIR}"
                "$<TARGET_FILE_DIR:test_package>/resources")
endif()

if(NIM_DUILIB_WEBVIEW2_LOADER AND EXISTS "${NIM_DUILIB_WEBVIEW2_LOADER}")
    add_custom_command(TARGET test_package POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${NIM_DUILIB_WEBVIEW2_LOADER}"
                "$<TARGET_FILE_DIR:test_package>/WebView2Loader.dll")
endif()
