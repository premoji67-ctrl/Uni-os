#include <efi.h>
#include <efilib.h>

static void fill(EFI_GRAPHICS_OUTPUT_PROTOCOL *gop, UINTN x, UINTN y,
                 UINTN w, UINTN h, UINT32 color)
{
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *m = gop->Mode->Info;
    if (x >= m->HorizontalResolution || y >= m->VerticalResolution) return;
    if (w > m->HorizontalResolution - x) w = m->HorizontalResolution - x;
    if (h > m->VerticalResolution - y) h = m->VerticalResolution - y;
    volatile UINT32 *fb = (volatile UINT32 *)(UINTN)gop->Mode->FrameBufferBase;
    UINTN stride = m->PixelsPerScanLine;
    for (UINTN py = y; py < y + h; ++py)
        for (UINTN px = x; px < x + w; ++px)
            fb[py * stride + px] = color;
}

static UINT32 pixel_color(EFI_GRAPHICS_OUTPUT_PROTOCOL *gop, UINT32 color)
{
    if (gop->Mode->Info->PixelFormat == PixelRedGreenBlueReserved8BitPerColor)
        return (color & 0x0000FF00U) |
               ((color & 0x000000FFU) << 16) |
               ((color & 0x00FF0000U) >> 16);
    return color;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *system)
{
    (void)image;
    InitializeLib(image, system);

    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = NULL;
    EFI_STATUS status = uefi_call_wrapper(
        BS->LocateProtocol, 3, &gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&gop);
    if (EFI_ERROR(status) || !gop || !gop->Mode || !gop->Mode->Info)
        return EFI_UNSUPPORTED;

    UINTN width = gop->Mode->Info->HorizontalResolution;
    UINTN height = gop->Mode->Info->VerticalResolution;
    UINTN stride = gop->Mode->Info->PixelsPerScanLine;
    volatile UINT32 *fb = (volatile UINT32 *)(UINTN)gop->Mode->FrameBufferBase;
    if (gop->Mode->Info->PixelFormat == PixelBltOnly ||
        gop->Mode->Info->PixelFormat == PixelBitMask)
        return EFI_UNSUPPORTED;

    UINT32 bg = pixel_color(gop, 0x00160C09);
    UINT32 panel = pixel_color(gop, 0x002F1D16);
    UINT32 blue = pixel_color(gop, 0x00FF7723);
    UINT32 cyan = pixel_color(gop, 0x00DCD02B);
    UINT32 violet = pixel_color(gop, 0x00F65C89);
    UINT32 orange = pixel_color(gop, 0x004B9BFF);

    for (UINTN y = 0; y < height; ++y)
        for (UINTN x = 0; x < stride; ++x)
            fb[y * stride + x] = bg;

    UINTN margin = width / 16;
    UINTN top = height / 10;
    UINTN gap = width / 32;
    UINTN usable = width - 2 * margin - gap;
    UINTN leftw = usable * 3 / 5;
    UINTN rightw = usable - leftw;

    fill(gop, margin, top, leftw, height / 3, blue);
    fill(gop, margin + leftw + gap, top, rightw, height / 6, violet);
    fill(gop, margin, top + height / 3 + gap, leftw / 2, height / 5, cyan);
    fill(gop, margin + leftw / 2 + gap, top + height / 3 + gap,
         leftw / 2 - gap, height / 5, panel);
    fill(gop, margin + leftw + gap, top + height / 6 + 2 * gap,
         rightw, height / 3, panel);
    fill(gop, margin, height - height / 8, width - 2 * margin, height / 18, panel);

    /* Small accent tiles make the first UNI FLOW composition recognizable. */
    fill(gop, margin + leftw / 10, top + height / 12, leftw / 8, leftw / 8, pixel_color(gop, 0x00FFF4EE));
    fill(gop, margin + leftw + gap + rightw / 5, top + height / 20,
         rightw / 4, rightw / 4, orange);

    Print(L"\r\nUNI OS | UNI FLOW preview\r\n");
    Print(L"UEFI graphics initialized. First bootable visual prototype.\r\n");
    Print(L"Power off or reset the virtual machine to exit.\r\n");

    for (;;) __asm__ __volatile__("wfe");
    return EFI_SUCCESS;
}
