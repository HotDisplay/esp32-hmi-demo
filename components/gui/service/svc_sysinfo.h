/**
 * @file svc_sysinfo.h
 * @brief 提供系统信息页使用的设备资料和运行状态。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *board;
    char panel[32];
    const char *chip;
    const char *output;
    const char *touch;
    const char *idf_ver;
    const char *fw_ver;
    char build_time[18];
    uint16_t width;
    uint16_t height;
    uint8_t cpu_cores;
    uint32_t cpu_mhz;
    uint32_t flash_size;
    size_t internal_heap_size;
    size_t psram_heap_size;
} sysinfo_t;

typedef struct {
    size_t internal_heap_free;
    size_t psram_heap_free;
    uint64_t uptime_s;
} sysinfo_runtime_t;

/** @brief 读取板型、显示配置、固件信息和可用的内存容量。 */
void svc_sysinfo_get(sysinfo_t *out);

/** @brief 读取当前剩余堆和本次启动后的运行秒数。 */
void svc_sysinfo_read_runtime(sysinfo_runtime_t *out);

#ifdef __cplusplus
}
#endif
