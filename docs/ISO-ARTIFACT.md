# UNI OS ISO artifact

The GitHub Actions workflow at `.github/workflows/build.yml` builds an ARM64 UEFI bootable ISO and uploads it as the `UNI-OS-ARM64-ISO` workflow artifact.

## Important current scope

This is an early bootable graphical preview, not a complete phone operating system. The UEFI application initializes the graphics output protocol, draws the first UNI FLOW tile composition, prints a boot message, and then waits. It does not yet boot the freestanding kernel, provide touch or keyboard navigation, connect to Wi-Fi, read battery state, or implement first-run phone setup.

The separate kernel job cross-compiles the current AArch64 kernel ELF and raw binary. Those kernel files are currently uploaded as the `uni-os-arm64-kernel` artifact and are not integrated into the ISO yet.

## Download

After a successful Actions run, open the run summary and download the `UNI-OS-ARM64-ISO` artifact. GitHub packages the ISO in a ZIP archive. The ISO targets ARM64 UEFI virtual machines; it is not an x86_64 ISO.

## Next engineering milestones

1. Integrate the AArch64 kernel with the UEFI boot path.
2. Pass the UEFI framebuffer information into the kernel.
3. Add input handling and an interactive UNI FLOW shell.
4. Implement persistent settings and first-boot setup.
5. Add platform-specific networking and power-management support.
