#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

sudo apt-get update
sudo apt-get install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu make gnu-efi grub-efi-arm64-bin grub-common xorriso mtools

mkdir -p build/efi build/iso/EFI/BOOT build/iso/EFI/UNI build/iso/boot/grub
EFI_INC=/usr/include/efi
EFI_ARCH=/usr/include/efi/aarch64
CRT="$(find /usr/lib /usr/lib64 -name 'crt0-efi-aarch64.o' -print -quit)"
LDS="$(find /usr/lib /usr/lib64 -name 'elf_aarch64_efi.lds' -print -quit)"
EFI_LIB="$(find /usr/lib /usr/lib64 -name 'libefi.a' -print -quit)"
GNUEFI_LIB="$(find /usr/lib /usr/lib64 -name 'libgnuefi.a' -print -quit)"
test -n "$CRT" && test -n "$LDS" && test -n "$EFI_LIB" && test -n "$GNUEFI_LIB"

aarch64-linux-gnu-gcc -I"$EFI_INC" -I"$EFI_ARCH" -fpic -fshort-wchar \
  -fno-stack-protector -fno-builtin -DEFI_FUNCTION_WRAPPER \
  -c boot/uefi/uni_efi.c -o build/efi/uni_efi.o

aarch64-linux-gnu-ld -nostdlib -znocombreloc -T "$LDS" -shared -Bsymbolic \
  "$CRT" build/efi/uni_efi.o -L"$(dirname "$EFI_LIB")" -lefi -lgnuefi \
  -o build/efi/uni_efi.so

aarch64-linux-gnu-objcopy \
  -j .text -j .sdata -j .data -j .dynamic -j .dynsym -j .rel -j .rela -j .reloc \
  --target=efi-app-aarch64 build/efi/uni_efi.so build/iso/EFI/UNI/UNI.EFI

cp boot/grub/grub.cfg build/iso/boot/grub/grub.cfg
grub-mkstandalone -O arm64-efi -o build/iso/EFI/BOOT/BOOTAA64.EFI \
  "boot/grub/grub.cfg=$ROOT/boot/grub/grub.cfg"
grub-mkrescue -o build/uni-os-arm64.iso build/iso
file build/uni-os-arm64.iso
