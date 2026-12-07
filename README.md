# UNI OS

**An experimental ARM64 operating-system project with UNI FLOW.**

UNI OS is being developed incrementally as a real freestanding AArch64 kernel and native graphical environment. It is not an Android launcher or a web-only mockup.

## Project status

This repository starts with the kernel foundation and project architecture. Hardware graphics, input, storage, networking, and the full UNI FLOW compositor are staged as subsequent milestones.

### UNI FLOW design

- Interconnected modular blocks
- Interactive block-landscape home concept
- Rounded capsules, circles, squares, and rectangles
- Fluid transitions, introduced incrementally
- Custom SVG iconography for the graphical shell

## Source layout

- `kernel/` — freestanding AArch64 kernel entry and UART output
- `arch/aarch64/` — architecture startup code and linker script
- `assets/icons/` — original SVG icon set
- `docs/` — architecture notes and development milestones
- `.github/workflows/` — automated cross-compilation

## Build

The CI workflow uses the GNU AArch64 cross compiler and produces an ELF kernel and raw binary. The current milestone targets QEMU's `virt` machine and uses the PL011 UART for early boot diagnostics.

A successful kernel build is **not** yet a bootable ISO or a complete UTM virtual-machine image.

## Requirements

- `aarch64-linux-gnu-gcc`
- GNU Make
- QEMU AArch64 (for emulation)

Run:

```sh
make
```

## Roadmap

1. AArch64 boot and serial diagnostics
2. Framebuffer and basic graphics primitives
3. Input abstraction and event loop
4. UNI FLOW compositor and interactive modular home
5. Theme engine and persistent settings
6. Storage and networking foundations
7. Native system applications

## Safety and scope

This project is experimental. It does not currently support booting on a physical phone or replacing an existing operating system.
