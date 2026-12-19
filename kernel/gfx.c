#include "gfx.h"

#include <stddef.h>

static uint32_t pack(const uni_framebuffer_t *fb, uni_color_t c)
{
    if (fb->pixel_format == 1U)
        return ((uint32_t)c.b << 16) | ((uint32_t)c.g << 8) | (uint32_t)c.r;
    return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | (uint32_t)c.b;
}

static int valid(const uni_framebuffer_t *fb)
{
    return fb && fb->pixels && fb->width && fb->height &&
           fb->stride >= fb->width;
}

void uni_gfx_clear(uni_framebuffer_t *fb, uni_color_t color)
{
    if (!valid(fb)) return;
    const uint32_t pixel = pack(fb, color);
    for (uint32_t y = 0; y < fb->height; ++y)
        for (uint32_t x = 0; x < fb->width; ++x)
            fb->pixels[(size_t)y * fb->stride + x] = pixel;
}

void uni_gfx_rect(uni_framebuffer_t *fb, int32_t x, int32_t y,
                  int32_t w, int32_t h, uni_color_t color)
{
    if (!valid(fb) || w <= 0 || h <= 0) return;
    int32_t x0 = x < 0 ? 0 : x;
    int32_t y0 = y < 0 ? 0 : y;
    int64_t right = (int64_t)x + w;
    int64_t bottom = (int64_t)y + h;
    int32_t x1 = right > fb->width ? (int32_t)fb->width : (int32_t)right;
    int32_t y1 = bottom > fb->height ? (int32_t)fb->height : (int32_t)bottom;
    if (x0 >= x1 || y0 >= y1) return;
    const uint32_t pixel = pack(fb, color);
    for (int32_t py = y0; py < y1; ++py)
        for (int32_t px = x0; px < x1; ++px)
            fb->pixels[(size_t)py * fb->stride + (uint32_t)px] = pixel;
}

void uni_gfx_round_rect(uni_framebuffer_t *fb, int32_t x, int32_t y,
                        int32_t w, int32_t h, int32_t radius,
                        uni_color_t color)
{
    if (!valid(fb) || w <= 0 || h <= 0) return;
    if (radius < 0) radius = 0;
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;

    int64_t right = (int64_t)x + w;
    int64_t bottom = (int64_t)y + h;
    int32_t x0 = x < 0 ? 0 : x;
    int32_t y0 = y < 0 ? 0 : y;
    int32_t x1 = right > fb->width ? (int32_t)fb->width : (int32_t)right;
    int32_t y1 = bottom > fb->height ? (int32_t)fb->height : (int32_t)bottom;
    int64_t rr = (int64_t)radius * radius;
    const uint32_t pixel = pack(fb, color);

    for (int32_t py = y0; py < y1; ++py) {
        for (int32_t px = x0; px < x1; ++px) {
            int32_t qx = px;
            int32_t qy = py;
            int32_t left_center = x + radius;
            int32_t right_center = x + w - radius - 1;
            int32_t top_center = y + radius;
            int32_t bottom_center = y + h - radius - 1;
            if (qx < left_center) qx = left_center;
            if (qx > right_center) qx = right_center;
            if (qy < top_center) qy = top_center;
            if (qy > bottom_center) qy = bottom_center;
            int64_t dx = (int64_t)px - qx;
            int64_t dy = (int64_t)py - qy;
            if (dx * dx + dy * dy <= rr)
                fb->pixels[(size_t)py * fb->stride + (uint32_t)px] = pixel;
        }
    }
}

void uni_gfx_circle(uni_framebuffer_t *fb, int32_t cx, int32_t cy,
                    int32_t radius, uni_color_t color)
{
    if (!valid(fb) || radius < 0) return;
    int64_t rr = (int64_t)radius * radius;
    int32_t y0 = cy - radius < 0 ? 0 : cy - radius;
    int32_t x0 = cx - radius < 0 ? 0 : cx - radius;
    int64_t yend = (int64_t)cy + radius + 1;
    int64_t xend = (int64_t)cx + radius + 1;
    int32_t y1 = yend > fb->height ? (int32_t)fb->height : (int32_t)yend;
    int32_t x1 = xend > fb->width ? (int32_t)fb->width : (int32_t)xend;
    const uint32_t pixel = pack(fb, color);
    for (int32_t y = y0; y < y1; ++y) {
        int64_t dy = (int64_t)y - cy;
        for (int32_t x = x0; x < x1; ++x) {
            int64_t dx = (int64_t)x - cx;
            if (dx * dx + dy * dy <= rr)
                fb->pixels[(size_t)y * fb->stride + (uint32_t)x] = pixel;
        }
    }
}

void uni_gfx_line(uni_framebuffer_t *fb, int32_t x0, int32_t y0,
                  int32_t x1, int32_t y1, int32_t thickness,
                  uni_color_t color)
{
    if (!valid(fb)) return;
    if (thickness < 1) thickness = 1;
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int32_t sx = x0 < x1 ? 1 : -1;
    int32_t dy_abs = y1 > y0 ? y1 - y0 : y0 - y1;
    int32_t dy = -dy_abs;
    int32_t sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    int32_t radius = thickness / 2;
    for (;;) {
        uni_gfx_circle(fb, x0, y0, radius, color);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
