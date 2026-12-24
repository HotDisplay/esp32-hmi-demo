# @file component_patches.cmake
# @brief 为指定版本的 Espressif 组件生成打过补丁的编译用源码。
#
# @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
# @author Lee
# @date 2026-12-10

# @param component IDF 注册的组件名，如 espressif__esp_hosted。
# @param version  补丁适用的组件版本。升级依赖时同时核对 idf_component.yml 和补丁。
# @param source   源文件相对于组件目录的路径。
# @param patch    cmake/patches/ 下的补丁文件名。
# 第五个参数可指定实际编译该源码的库，例如 LVGL 组件单独创建的 lvgl_port_lib。
function(patch_component_source component version source patch)
    idf_component_get_property(installed_version "${component}" COMPONENT_VERSION)
    if(NOT installed_version STREQUAL version)
        message(FATAL_ERROR "${patch} requires ${component} ${version}, found ${installed_version}")
    endif()

    idf_component_get_property(component_dir "${component}" COMPONENT_DIR)
    idf_component_get_property(library "${component}" COMPONENT_LIB)
    if(ARGC EQUAL 5)
        set(library "${ARGV4}")
    endif()

    find_package(Git REQUIRED)
    set(original "${component_dir}/${source}")
    set(patch_file "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/${patch}")
    get_filename_component(filename "${source}" NAME)
    get_filename_component(source_dir "${original}" DIRECTORY)
    set(output_dir "${CMAKE_BINARY_DIR}/component_patches/${component}")
    set(work_dir "${output_dir}/work")
    set(patched "${output_dir}/${filename}")
    file(MAKE_DIRECTORY "${work_dir}")

    # 先复制到 work 目录，应用成功后再移到编译路径。组件包留在原目录。
    # GIT_CEILING_DIRECTORIES 让 Git 从 work 解析路径，补丁头部只写源文件名，
    # 如 a/sdio_drv.c。DEPENDS 使原文件或补丁变化时重新生成副本。
    add_custom_command(
        OUTPUT "${patched}"
        COMMAND "${CMAKE_COMMAND}" -E copy "${original}" "${work_dir}/${filename}"
        COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${output_dir}"
            "${GIT_EXECUTABLE}" apply --whitespace=nowarn "${patch_file}"
        COMMAND "${CMAKE_COMMAND}" -E rename "${work_dir}/${filename}" "${patched}"
        WORKING_DIRECTORY "${work_dir}"
        DEPENDS "${original}" "${patch_file}"
        COMMENT "Applying ${patch}"
        VERBATIM
    )

    # 让组件编译前先生成副本。原文件以 HEADER_FILE_ONLY 保留在目标中，
    # 实际编译使用副本，并沿用原目录搜索该源码的相对头文件。
    add_custom_target("${component}_patched_source" DEPENDS "${patched}")
    add_dependencies("${library}" "${component}_patched_source")
    set_source_files_properties("${original}" TARGET_DIRECTORY "${library}"
        PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources("${library}" PRIVATE "${patched}")
    target_include_directories("${library}" PRIVATE "${source_dir}")
endfunction()

# P4 的 IDF 6.0 DPI 回调名为 on_refresh_done。RGB 直连 DMA 诊断还需要双 VSYNC 等待。
# 升级 SDK 时，先核对回调接口和帧缓冲切换时序，再调整此处的适用版本。
if(IDF_TARGET STREQUAL "esp32p4" AND "$ENV{IDF_VERSION}" VERSION_EQUAL "6.0.0")
    patch_component_source(espressif__esp_lvgl_port 2.9.0
        src/lvgl9/esp_lvgl_port_disp.c esp_lvgl_port_idf60.patch lvgl_port_lib)
elseif(CONFIG_DISPLAY_INTERFACE_RGB AND CONFIG_DISPLAY_RGB_BOUNCE_LINES STREQUAL "0")
    message(FATAL_ERROR "RGB Direct DMA requires ESP32-P4 with ESP-IDF 6.0.0.")
endif()

# DEMO-A02 通过 I/O 扩展器 P00 复位 C6。当前补丁适用于 SDIO 且关闭主机省电的配置。
# 脉冲时序在 components/wifi/board_esp32p4_demo_a02_wifi.c 中调整。
if(IDF_TARGET STREQUAL "esp32p4" AND CONFIG_BSP_BOARD_ESP32P4_DEMO_A02 AND
   CONFIG_ESP_WIFI_REMOTE_ENABLED AND CONFIG_ESP_WIFI_REMOTE_LIBRARY_HOSTED)
    if(NOT CONFIG_ESP_HOSTED_SDIO_HOST_INTERFACE OR CONFIG_ESP_HOSTED_HOST_POWER_SAVE_ENABLED)
        message(FATAL_ERROR "DEMO-A02 C6 reset requires Hosted SDIO with host power save disabled.")
    endif()
    patch_component_source(espressif__esp_hosted 2.12.3
        host/drivers/transport/sdio/sdio_drv.c esp_hosted_c6_reset.patch)
endif()

# 通过 menuconfig 的 Touch Selection 选择 ST7123 后，使用分开的 I²C 写、读和触点数校验。
if(CONFIG_BSP_TOUCH_ST7123)
    patch_component_source(espressif__esp_lcd_touch_st7123 1.0.2
        esp_lcd_touch_st7123.c esp_lcd_touch_st7123_read.patch)
endif()
