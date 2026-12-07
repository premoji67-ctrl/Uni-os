# UNI OS graphics foundation

The first software-rendering layer is now in the kernel tree.

## Included

- A framebuffer descriptor with width, height, and pixel stride
- XRGB-style 32-bit pixel output
- Clear, rectangle, rounded rectangle, circle, and thick-line primitives
- A first UNI FLOW home-scene composition using capsules, circles, and rounded modular tiles

## Current limitation

This renderer is a drawing library, not yet a screen driver. The kernel does not currently obtain a framebuffer from firmware or a virtual GPU, so the scene is not displayed at boot yet. The next platform milestone is a real framebuffer hand-off (preferably UEFI GOP for the virtual ARM64 target), followed by input events and a compositor.

The current CI build compiles and links the kernel and verifies its ELF format. A successful cross-compile does not mean the OS is already bootable or that graphics have been tested in UTM SE.
