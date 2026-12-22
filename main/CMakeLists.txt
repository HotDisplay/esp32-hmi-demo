# @file CMakeLists.txt
# @brief 注册 HMI 主组件并生成显示测试图片分区的数据。
#
# @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
# @author Lee
# @date 2026-12-10

# 收集 main/ 中的源文件，并把该目录加入头文件搜索路径。REQUIRES 列出主组件的依赖。
idf_component_register(SRC_DIRS "."
                       INCLUDE_DIRS "."
                       REQUIRES
                       nvs_flash
                       esp_partition
                       esp_netif
                       esp_event
                       esp_lcd
                       bsp
                       display
                       touch
                       gui
                       wifi
                       ethernet
                       sdcard
                       PRIV_REQUIRES panel
                       )

# 跟随 menuconfig 的 Display Selection。RGB 使用 RGB565，MIPI 使用 BGR888。
# 若调整像素格式，同步检查转换脚本和 components/display/display_test_resource.c。
if(CONFIG_DISPLAY_INTERFACE_RGB)
    set(panel_interface RGB)
    set(panel_directory rgb)
    set(image_format rgb565)
else()
    set(panel_interface MIPI)
    set(panel_directory dsi)
    set(image_format bgr888)
endif()

# 根据屏型号的配置符号找到屏参文件，例如 CONFIG_BSP_PANEL_MIPI_H070A23
# 对应 dsi/panel_h070a23.h。转图脚本从其中读取 LCD_H_RES 和 LCD_V_RES。
file(GLOB panel_headers CONFIGURE_DEPENDS
    "${PROJECT_DIR}/components/panel/panels/${panel_directory}/panel_*.h")
foreach(header IN LISTS panel_headers)
    get_filename_component(model "${header}" NAME_WE)
    string(REGEX REPLACE "^panel_" "" model "${model}")
    string(TOUPPER "${model}" model)
    if(CONFIG_BSP_PANEL_${panel_interface}_${model})
        set(panel_header "${header}")
        break()
    endif()
endforeach()
if(NOT panel_header)
    message(FATAL_ERROR "LCD test: could not find the selected panel header")
endif()

# 将测试图放进 main/images/，保留一张受支持的 test.*。
# CONFIGURE_DEPENDS 让 CMake 在增加、删除或重命名图片后重新查找。
file(GLOB test_image CONFIGURE_DEPENDS
    "images/test.png" "images/test.jpg" "images/test.jpeg" "images/test.bmp")
list(LENGTH test_image image_count)
if(image_count GREATER 1)
    message(FATAL_ERROR "Keep only one test.png, test.jpg, test.jpeg or test.bmp in main/images")
endif()

# 使用 IDF 环境的 Python 生成 display_test_image.bin。没有图片时写入空载荷的文件头，
# 让固件跳过之前烧录的图片。DEPENDS 使图片、屏参或转换脚本更新后重新生成产物。
idf_build_get_property(python PYTHON)
set(image_converter "${PROJECT_DIR}/tools/convert_test_image.py")
set(image_binary "${CMAKE_BINARY_DIR}/display_test_image.bin")
add_custom_command(
    OUTPUT "${image_binary}"
    COMMAND "${python}" "${image_converter}" --panel-header "${panel_header}"
        --image "${test_image}" --format "${image_format}" --output "${image_binary}"
    DEPENDS "${image_converter}" "${panel_header}" ${test_image}
    VERBATIM
)

# ALL 将图片加入普通编译。完整 flash 等待图片生成后，按分区名烧录到 partitions.csv 指定的位置。
# 调整分区名时同步修改此处和固件读取端。调整容量时还需核对转换脚本的 4 MiB 上限。
add_custom_target(display_test_image ALL DEPENDS "${image_binary}")
add_dependencies(flash display_test_image)
esptool_py_flash_to_partition(flash lcd_image "${image_binary}")
