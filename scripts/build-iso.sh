#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

sudo apt-get update
sudo apt-get install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu \
  gcc binutils make grub-common grub-efi-arm64-bin gnu-efi \
  xorriso mtools dosfstools

# Build the freestanding kernel before creating boot media.
make clean
make CROSS=aarch64-linux-gnu-
test -s build/uni-os.elf
aarch64-linux-gnu-readelf -h build/uni-os.elf | grep -q 'AArch64'

mkdir -p build/efi build/iso/EFI/BOOT build/iso/EFI/UNI
EFI_INC=/usr/include/efi
EFI_ARCH=/usr/include/efi/aarch64
CRT="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'crt0-efi-aarch64.o' -print -quit)"
LDS="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'elf_aarch64_efi.lds' -print -quit)"
EFI_LIB="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'libefi.a' -print -quit)"
GNUEFI_LIB="$(find /usr/lib /usr/lib64 /usr/lib/aarch64-linux-gnu -name 'libgnuefi.a' -print -quit)"
test -n "$CRT" && test -n "$LDS" && test -n "$EFI_LIB" && test -n "$GNUEFI_LIB"

gcc -I"$EFI_INC" -I"$EFI_ARCH" -fpic -fshort-wchar \
  -fno-stack-protector -fno-builtin -DEFI_FUNCTION_WRAPPER \
  -Wall -Wextra -Werror \
  -c boot/uefi/uni_efi.c -o build/efi/uni_efi.o

ld -nostdlib -znocombreloc -T "$LDS" -shared -Bsymbolic \
  "$CRT" build/efi/uni_efi.o -L"$(dirname "$EFI_LIB")" \
  "$EFI_LIB" "$GNUEFI_LIB" -o build/efi/uni_efi.so

objcopy \
  -j .text -j .sdata -j .data -j .dynamic -j .dynsym -j .rel -j .rela -j .reloc \
  --target=efi-app-aarch64 build/efi/uni_efi.so build/iso/EFI/BOOT/BOOTAA64.EFI

# Put the kernel beside the loader on the EFI System Partition.
cp build/iso/EFI/BOOT/BOOTAA64.EFI build/iso/EFI/UNI/UNI.EFI
cp build/uni-os.elf build/iso/EFI/UNI/uni-os.elf

dd if=/dev/zero of=build/iso/efi.img bs=1M count=64 status=none
mkfs.vfat build/iso/efi.img
mmd -i build/iso/efi.img ::/EFI
mmd -i build/iso/efi.img ::/EFI/BOOT
mmd -i build/iso/efi.img ::/EFI/UNI
mcopy -i build/iso/efi.img build/iso/EFI/BOOT/BOOTAA64.EFI ::/EFI/BOOT/BOOTAA64.EFI
mcopy -i build/iso/efi.img build/iso/EFI/UNI/UNI.EFI ::/EFI/UNI/UNI.EFI
mcopy -i build/iso/efi.img build/iso/EFI/UNI/uni-os.elf ::/EFI/UNI/uni-os.elf

xorriso -as mkisofs -R -J -V UNI_OS_ARM64 \
  -e efi.img -no-emul-boot -o build/uni-os-arm64.iso build/iso
file build/uni-os-arm64.iso
