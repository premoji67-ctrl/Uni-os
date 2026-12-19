#include <stdint.h>
#include "boot_info.h"
#include "gfx.h"
#include "uni_flow.h"

#define PL011_BASE 0x09000000UL
#define UART_DR (*(volatile uint32_t *)(PL011_BASE + 0x00))
#define UART_FR (*(volatile uint32_t *)(PL011_BASE + 0x18))
#define UART_FR_TXFF (1U << 5)

static void uart_putc(char c)
{
    while (UART_FR & UART_FR_TXFF) __asm__ volatile("nop");
    UART_DR = (uint32_t)c;
}

static void uart_write(const char *text)
{
    while (*text) {
        if (*text == '\n') uart_putc('\r');
        uart_putc(*text++);
    }
}

void kernel_main(const uni_boot_info_t *boot)
{
    uart_write("\nUNI OS / ARM64\n");
    uart_write("------------------------------\n");
    uart_write("UNI CORE: kernel entry reached.\n");
    if (!boot || boot->magic != UNI_BOOT_MAGIC) {
        uart_write("BOOT ERROR: invalid UEFI handoff structure.\n");
        for (;;) __asm__ volatile("wfe");
    }

    uart_write("UEFI handoff: valid.\n");
    if (boot->framebuffer_base && boot->width && boot->height &&
        boot->stride >= boot->width) {
        uni_framebuffer_t fb = {
            .pixels = (volatile uint32_t *)(uintptr_t)boot->framebuffer_base,
            .width = boot->width,
            .height = boot->height,
            .stride = boot->stride,
            .pixel_format = boot->pixel_format
        };
        uni_flow_draw_home(&fb);
        uart_write("UNI FLOW: kernel framebuffer drawing completed.\n");
    } else {
        uart_write("Framebuffer unavailable; serial-only boot.\n");
    }
    uart_write("Kernel is alive. Input and device drivers are future milestones.\n");
    for (;;) __asm__ volatile("wfe");
}
