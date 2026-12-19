#ifndef UNI_GFX_H
#define UNI_GFX_H

#include <stdint.h>

typedef struct {
    volatile uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    uint32_t stride; /* pixels per row, not bytes */
    uint32_t pixel_format; /* 0 = BGRX, 1 = RGBX */
} uni_framebuffer_t;

typedef struct {
    uint8_t r, g, b, a;
} uni_color_t;

#define UNI_RGB(r, g, b) ((uni_color_t){(r), (g), (b), 255})

void uni_gfx_clear(uni_framebuffer_t *fb, uni_color_t color);
void uni_gfx_rect(uni_framebuffer_t *fb, int32_t x, int32_t y,
                  int32_t w, int32_t h, uni_color_t color);
void uni_gfx_round_rect(uni_framebuffer_t *fb, int32_t x, int32_t y,
                        int32_t w, int32_t h, int32_t radius,
                        uni_color_t color);
void uni_gfx_circle(uni_framebuffer_t *fb, int32_t cx, int32_t cy,
                    int32_t radius, uni_color_t color);
void uni_gfx_line(uni_framebuffer_t *fb, int32_t x0, int32_t y0,
                  int32_t x1, int32_t y1, int32_t thickness,
                  uni_color_t color);

#endif
