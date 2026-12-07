CROSS ?= aarch64-linux-gnu-
CC := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy

BUILD := build
KERNEL := $(BUILD)/uni-os.elf
BINARY := $(BUILD)/uni-os.bin

CFLAGS := -std=c11 -O2 -ffreestanding -fno-builtin -fno-stack-protector \
          -fno-pic -mgeneral-regs-only -Wall -Wextra -Werror
ASFLAGS := -ffreestanding -fno-pic -mgeneral-regs-only
LDFLAGS := -nostdlib -static -T arch/aarch64/linker.ld \
           -Wl,--build-id=none -Wl,-Map=$(BUILD)/uni-os.map

SOURCES := kernel/main.c
OBJECTS := $(BUILD)/boot.o $(BUILD)/main.o

.PHONY: all clean
all: $(KERNEL) $(BINARY)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/boot.o: arch/aarch64/boot.S | $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/main.o: kernel/main.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) arch/aarch64/linker.ld
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

$(BINARY): $(KERNEL)
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)
