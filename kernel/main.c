#include <stdint.h>

#define PL011_BASE 0x09000000UL
#define UART_DR (*(volatile uint32_t *)(PL011_BASE + 0x00))
#define UART_FR (*(volatile uint32_t *)(PL011_BASE + 0x18))
#define UART_FR_TXFF (1U << 5)

static void uart_putc(char c)
{
    while (UART_FR & UART_FR_TXFF) {
        __asm__ volatile("nop");
    }
    UART_DR = (uint32_t)c;
}

static void uart_write(const char *text)
{
    while (*text) {
        if (*text == '\n') {
            uart_putc('\r');
        }
        uart_putc(*text++);
    }
}

void kernel_main(void)
{
    uart_write("\nUNI OS / ARM64\n");
    uart_write("------------------------------\n");
    uart_write("UNI CORE: early boot reached.\n");
    uart_write("Architecture: AArch64\n");
    uart_write("Platform target: QEMU virt\n");
    uart_write("Display: not initialized yet\n");
    uart_write("UNI FLOW: planned next-stage subsystem\n");
    uart_write("------------------------------\n");
    uart_write("Kernel is alive.\n");
}
