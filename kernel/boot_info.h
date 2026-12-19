#ifndef UNI_BOOT_INFO_H
#define UNI_BOOT_INFO_H

#include <stdint.h>

#define UNI_BOOT_MAGIC 0x554E49424F4F5431ULL

typedef struct {
    uint64_t magic;
    uint64_t framebuffer_base;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    uint32_t pixel_format; /* 0 = BGRX, 1 = RGBX */
} uni_boot_info_t;

#endif
