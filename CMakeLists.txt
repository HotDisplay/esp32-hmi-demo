# @file CMakeLists.txt
# @brief 定义 HMI 工程的 ESP-IDF 构建入口。
#
# @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
# @author Lee
# @date 2026-11-28

cmake_minimum_required(VERSION 3.22)

# 从当前 ESP-IDF 环境加载构建系统。切换 IDF 版本时，使用对应版本的开发环境。
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# IDF 在这里读取 sdkconfig、加载组件并创建编译和烧录目标。
# 修改工程名也会改变应用固件名，例如 esp32-hmi-demo.bin。
project(esp32-hmi-demo)

# Both display drivers allocate their framebuffers in PSRAM.
if(NOT CONFIG_SPIRAM)
    message(FATAL_ERROR "HOTLCD display requires PSRAM (CONFIG_SPIRAM=y).")
endif()

# 补丁需要等组件目标创建后再挂接。各补丁的版本和启用条件见下列文件。
include(cmake/component_patches.cmake)
