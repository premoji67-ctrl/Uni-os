#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

# Cross-build the ARM64 EFI application on GitHub's x86-64 runner.
sudo dpkg --add-architecture arm64
sudo apt-get update
sudo apt-get install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu make \
  grub-common grub-efi-arm64-bin:arm64 gnu-efi:arm64 xorriso mtools dosfstools

mkdir -p build/efi build/iso/EFI/BOOT build/iso/EFI/UNI
EFI_INC=/usr/include/efi
EFI_ARCH=/usr/include/efi/aarch64
CRT="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'crt0-efi-aarch64.o' -print -quit)"
LDS="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'elf_aarch64_efi.lds' -print -quit)"
EFI_LIB="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'libefi.a' -print -quit)"
GNUEFI_LIB="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'libgnuefi.a' -print -quit)"
GRUB_ARM64_DIR="$(find /usr/lib/grub -maxdepth 2 -type d -name 'arm64-efi' -print -quit)"
test -n "$CRT" && test -n "$LDS" && test -n "$EFI_LIB" && test -n "$GNUEFI_LIB" && test -n "$GRUB_ARM64_DIR"

aarch64-linux-gnu-gcc -I"$EFI_INC" -I"$EFI_ARCH" -fpic -fshort-wchar \
  -fno-stack-protector -fno-builtin -DEFI_FUNCTION_WRAPPER \
  -c boot/uefi/uni_efi.c -o build/efi/uni_efi.o

aarch64-linux-gnu-ld -nostdlib -znocombreloc -T "$LDS" -shared -Bsymbolic \
  "$CRT" build/efi/uni_efi.o -L"$(dirname "$EFI_LIB")" \
  "$EFI_LIB" "$GNUEFI_LIB" -o build/efi/uni_efi.so

aarch64-linux-gnu-objcopy \
  -j .text -j .sdata -j .data -j .dynamic -j .dynsym -j .rel -j .rela -j .reloc \
  --target=efi-app-aarch64 build/efi/uni_efi.so build/iso/EFI/UNI/UNI.EFI

grub-mkstandalone -O arm64-efi -d "$GRUB_ARM64_DIR" \
  -o build/iso/EFI/BOOT/BOOTAA64.EFI \
  "boot/grub/grub.cfg=$ROOT/boot/grub/grub.cfg"

# Create a FAT EFI System Partition and wrap it in an El Torito bootable ISO.
dd if=/dev/zero of=build/iso/efi.img bs=1M count=32 status=none
mkfs.vfat build/iso/efi.img
mmd -i build/iso/efi.img ::/EFI
mmd -i build/iso/efi.img ::/EFI/BOOT
mmd -i build/iso/efi.img ::/EFI/UNI
mcopy -i build/iso/efi.img build/iso/EFI/BOOT/BOOTAA64.EFI ::/EFI/BOOT/BOOTAA64.EFI
mcopy -i build/iso/efi.img build/iso/EFI/UNI/UNI.EFI ::/EFI/UNI/UNI.EFI

xorriso -as mkisofs -R -J -V UNI_OS_ARM64 \
  -e efi.img -no-emul-boot -o build/uni-os-arm64.iso build/iso
file build/uni-os-arm64.iso
