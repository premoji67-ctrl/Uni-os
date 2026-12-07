#include "uni_flow.h"

void uni_flow_draw_home(uni_framebuffer_t *fb)
{
    if (!fb || !fb->pixels || fb->width < 320 || fb->height < 240) return;

    const uni_color_t bg = UNI_RGB(9, 12, 22);
    const uni_color_t panel = UNI_RGB(22, 29, 47);
    const uni_color_t blue = UNI_RGB(35, 119, 255);
    const uni_color_t cyan = UNI_RGB(43, 208, 220);
    const uni_color_t violet = UNI_RGB(137, 92, 246);
    const uni_color_t orange = UNI_RGB(255, 155, 75);
    const uni_color_t white = UNI_RGB(238, 244, 255);
    const uni_color_t muted = UNI_RGB(133, 151, 180);

    uni_gfx_clear(fb, bg);

    /* Top identity capsule and status tile. */
    uni_gfx_round_rect(fb, 20, 18, 154, 38, 19, panel);
    uni_gfx_circle(fb, 40, 37, 8, blue);
    uni_gfx_circle(fb, 52, 37, 5, cyan);
    uni_gfx_round_rect(fb, 184, 18, 116, 38, 19, panel);
    uni_gfx_circle(fb, 202, 37, 4, cyan);
    uni_gfx_round_rect(fb, 214, 33, 68, 7, 4, muted);

    /* Modular, intentionally asymmetric block landscape. */
    uni_gfx_round_rect(fb, 20, 76, 166, 104, 24, blue);
    uni_gfx_circle(fb, 55, 111, 15, white);
    uni_gfx_round_rect(fb, 80, 98, 84, 10, 5, white);
    uni_gfx_round_rect(fb, 80, 117, 58, 7, 4, UNI_RGB(190, 216, 255));

    uni_gfx_round_rect(fb, 198, 76, 102, 48, 24, violet);
    uni_gfx_circle(fb, 224, 100, 11, white);
    uni_gfx_round_rect(fb, 243, 96, 42, 7, 4, white);

    uni_gfx_circle(fb, 48, 218, 25, cyan);
    uni_gfx_round_rect(fb, 82, 194, 104, 48, 24, panel);
    uni_gfx_circle(fb, 106, 218, 9, orange);
    uni_gfx_round_rect(fb, 124, 212, 48, 7, 4, white);

    uni_gfx_round_rect(fb, 198, 140, 102, 102, 28, panel);
    uni_gfx_circle(fb, 249, 178, 20, orange);
    uni_gfx_round_rect(fb, 220, 207, 58, 7, 4, muted);

    /* Bottom navigation dock. */
    uni_gfx_round_rect(fb, 20, (int32_t)fb->height - 58,
                       (int32_t)fb->width - 40, 40, 20, panel);
    uni_gfx_circle(fb, 48, (int32_t)fb->height - 38, 7, blue);
    uni_gfx_circle(fb, 78, (int32_t)fb->height - 38, 7, cyan);
    uni_gfx_circle(fb, 108, (int32_t)fb->height - 38, 7, violet);
    uni_gfx_round_rect(fb, (int32_t)fb->width - 78,
                       (int32_t)fb->height - 43, 42, 10, 5, muted);
}
