#include <efi.h>
#include <efilib.h>
#include <stdint.h>

#define UNI_BOOT_MAGIC 0x554E49424F4F5431ULL
#define MAX_ELF_SIZE (64U * 1024U * 1024U)
#define MAX_KERNEL_SPAN (32ULL * 1024ULL * 1024ULL)
#define PAGE_SIZE 4096ULL
#define MIN_RAM_ADDRESS 0x40000000ULL
#define MAX_RAM_ADDRESS 0x80000000ULL

typedef struct {
    UINT64 magic, framebuffer_base;
    UINT32 width, height, stride, pixel_format;
} UNI_BOOT_INFO;

typedef struct __attribute__((packed)) {
    UINT8 ident[16]; UINT16 type, machine; UINT32 version;
    UINT64 entry, phoff, shoff; UINT32 flags;
    UINT16 ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
} ELF64_EHDR;

typedef struct __attribute__((packed)) {
    UINT32 type, flags; UINT64 offset, vaddr, paddr, filesz, memsz, align;
} ELF64_PHDR;

static BOOLEAN add_overflow(UINT64 a, UINT64 b, UINT64 *out)
{
    *out = a + b;
    return *out < a;
}

static EFI_STATUS read_kernel(EFI_HANDLE image, VOID **buffer, UINTN *size)
{
    EFI_STATUS st;
    EFI_LOADED_IMAGE *loaded = NULL;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs = NULL;
    EFI_FILE_HANDLE root = NULL, file = NULL;
    EFI_FILE_INFO *info = NULL;
    UINTN info_size = 1024, read_size;

    st = uefi_call_wrapper(BS->HandleProtocol, 3, image,
                           &LoadedImageProtocol, (VOID **)&loaded);
    if (EFI_ERROR(st) || !loaded) return EFI_LOAD_ERROR;
    st = uefi_call_wrapper(BS->HandleProtocol, 3, loaded->DeviceHandle,
                           &FileSystemProtocol, (VOID **)&fs);
    if (EFI_ERROR(st) || !fs) return EFI_UNSUPPORTED;
    st = uefi_call_wrapper(fs->OpenVolume, 2, fs, &root);
    if (EFI_ERROR(st) || !root) return st;
    st = uefi_call_wrapper(root->Open, 5, root, &file,
                           L"\\EFI\\UNI\\uni-os.elf", EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(st) || !file) {
        uefi_call_wrapper(root->Close, 1, root);
        return st;
    }
    st = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData,
                           info_size, (VOID **)&info);
    if (EFI_ERROR(st)) goto done;
    st = uefi_call_wrapper(file->GetInfo, 4, file, &gEfiFileInfoGuid,
                           &info_size, info);
    if (EFI_ERROR(st)) goto done;
    if (info->FileSize < sizeof(ELF64_EHDR) || info->FileSize > MAX_ELF_SIZE) {
        st = EFI_BAD_BUFFER_SIZE; goto done;
    }
    *size = (UINTN)info->FileSize;
    st = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData, *size, buffer);
    if (EFI_ERROR(st)) goto done;
    read_size = *size;
    st = uefi_call_wrapper(file->Read, 3, file, &read_size, *buffer);
    if (EFI_ERROR(st) || read_size != *size) {
        if (!EFI_ERROR(st)) st = EFI_DEVICE_ERROR;
        uefi_call_wrapper(BS->FreePool, 1, *buffer);
        *buffer = NULL;
    }
done:
    if (info) uefi_call_wrapper(BS->FreePool, 1, info);
    if (file) uefi_call_wrapper(file->Close, 1, file);
    if (root) uefi_call_wrapper(root->Close, 1, root);
    return st;
}

static void sync_instruction_cache(UINT64 start, UINT64 size)
{
    UINT64 ctr, dline, iline, p, end = start + size;
    __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
    dline = 4ULL << ((ctr >> 16) & 0xf);
    iline = 4ULL << (ctr & 0xf);
    for (p = start & ~(dline - 1); p < end; p += dline)
        __asm__ volatile("dc cvau, %0" :: "r"(p) : "memory");
    __asm__ volatile("dsb ish" ::: "memory");
    for (p = start & ~(iline - 1); p < end; p += iline)
        __asm__ volatile("ic ivau, %0" :: "r"(p) : "memory");
    __asm__ volatile("dsb ish\nisb" ::: "memory");
}

static EFI_STATUS load_kernel(VOID *data, UINTN size, EFI_PHYSICAL_ADDRESS *entry)
{
    ELF64_EHDR *eh;
    ELF64_PHDR *ph;
    UINT64 low = ~0ULL, high = 0, end, base, limit, span;
    UINTN pages;
    EFI_PHYSICAL_ADDRESS allocated;
    BOOLEAN executable_entry = FALSE;
    UINT16 i;

    if (!data || size < sizeof(ELF64_EHDR)) return EFI_LOAD_ERROR;
    eh = (ELF64_EHDR *)data;
    if (eh->ident[0] != 0x7f || eh->ident[1] != 'E' ||
        eh->ident[2] != 'L' || eh->ident[3] != 'F' ||
        eh->ident[4] != 2 || eh->ident[5] != 1 || eh->ident[6] != 1 ||
        eh->type != 2 || eh->machine != 183 || eh->version != 1 ||
        eh->ehsize != sizeof(ELF64_EHDR) ||
        eh->phentsize != sizeof(ELF64_PHDR) || !eh->phnum || eh->phnum > 64 ||
        eh->phoff > size ||
        (UINT64)eh->phnum * sizeof(ELF64_PHDR) > size - eh->phoff)
        return EFI_LOAD_ERROR;

    ph = (ELF64_PHDR *)((UINT8 *)data + eh->phoff);
    for (i = 0; i < eh->phnum; ++i) {
        if (ph[i].type != 1) continue;
        if (!ph[i].memsz || ph[i].filesz > ph[i].memsz ||
            ph[i].offset > size || ph[i].filesz > size - ph[i].offset ||
            ph[i].paddr != ph[i].vaddr ||
            add_overflow(ph[i].paddr, ph[i].memsz, &end))
            return EFI_LOAD_ERROR;
        if (ph[i].align > 1 &&
            ((ph[i].align & (ph[i].align - 1)) ||
             (ph[i].vaddr - ph[i].offset) % ph[i].align))
            return EFI_LOAD_ERROR;
        if (ph[i].paddr < low) low = ph[i].paddr;
        if (end > high) high = end;
        if ((ph[i].flags & 1) && eh->entry >= ph[i].vaddr && eh->entry < end)
            executable_entry = TRUE;
    }
    if (low == ~0ULL || !executable_entry || low < MIN_RAM_ADDRESS ||
        high > MAX_RAM_ADDRESS || high <= low || high > (~0ULL - PAGE_SIZE + 1))
        return EFI_LOAD_ERROR;

    base = low & ~(PAGE_SIZE - 1);
    limit = (high + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    span = limit - base;
    if (!span || span > MAX_KERNEL_SPAN) return EFI_BAD_BUFFER_SIZE;
    pages = (UINTN)(span / PAGE_SIZE);
    allocated = (EFI_PHYSICAL_ADDRESS)base;
    {
        EFI_STATUS st = uefi_call_wrapper(BS->AllocatePages, 4,
            AllocateAddress, EfiLoaderData, pages, &allocated);
        if (EFI_ERROR(st)) return st;
    }
    SetMem((VOID *)(UINTN)base, (UINTN)span, 0);
    for (i = 0; i < eh->phnum; ++i)
        if (ph[i].type == 1 && ph[i].filesz)
            CopyMem((VOID *)(UINTN)ph[i].paddr,
                    (UINT8 *)data + ph[i].offset, (UINTN)ph[i].filesz);
    sync_instruction_cache(base, span);
    *entry = (EFI_PHYSICAL_ADDRESS)eh->entry;
    return EFI_SUCCESS;
}

static EFI_STATUS leave_firmware(EFI_HANDLE image)
{
    EFI_STATUS st;
    EFI_MEMORY_DESCRIPTOR *map = NULL;
    UINTN capacity = 65536, map_size, key, desc_size = 0, attempt;
    UINT32 desc_version;

    st = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData,
                           capacity, (VOID **)&map);
    if (EFI_ERROR(st)) return st;
    for (attempt = 0; attempt < 4; ++attempt) {
        map_size = capacity;
        st = uefi_call_wrapper(BS->GetMemoryMap, 5, &map_size, map,
                               &key, &desc_size, &desc_version);
        if (st == EFI_BUFFER_TOO_SMALL) {
            uefi_call_wrapper(BS->FreePool, 1, map);
            map = NULL;
            capacity = map_size + 2 * (desc_size ? desc_size : 64);
            st = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData,
                                   capacity, (VOID **)&map);
            if (EFI_ERROR(st)) return st;
            continue;
        }
        if (EFI_ERROR(st)) break;
        st = uefi_call_wrapper(BS->ExitBootServices, 2, image, key);
        if (!EFI_ERROR(st)) return EFI_SUCCESS;
        if (st != EFI_INVALID_PARAMETER) break;
    }
    if (map) uefi_call_wrapper(BS->FreePool, 1, map);
    return EFI_ABORTED;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *system)
{
    EFI_STATUS st;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = NULL;
    VOID *elf = NULL;
    UINTN elf_size = 0;
    EFI_PHYSICAL_ADDRESS entry = 0;
    UNI_BOOT_INFO *boot = NULL;
    typedef void (*kernel_entry_t)(UNI_BOOT_INFO *);

    InitializeLib(image, system);
    Print(L"\r\nUNI OS ARM64 kernel loader\r\n");
    st = read_kernel(image, &elf, &elf_size);
    if (EFI_ERROR(st)) {
        Print(L"BOOT ERROR: cannot read EFI/UNI/uni-os.elf (%r)\r\n", st);
        return st;
    }
    st = load_kernel(elf, elf_size, &entry);
    uefi_call_wrapper(BS->FreePool, 1, elf);
    if (EFI_ERROR(st)) {
        Print(L"BOOT ERROR: invalid kernel ELF or RAM unavailable (%r)\r\n", st);
        return st;
    }
    st = uefi_call_wrapper(BS->LocateProtocol, 3,
        &gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&gop);
    if (EFI_ERROR(st) || !gop || !gop->Mode || !gop->Mode->Info ||
        gop->Mode->Info->PixelFormat == PixelBltOnly ||
        gop->Mode->Info->PixelFormat == PixelBitMask) {
        Print(L"BOOT ERROR: supported GOP framebuffer not found (%r)\r\n", st);
        return EFI_UNSUPPORTED;
    }
    st = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData,
                           sizeof(UNI_BOOT_INFO), (VOID **)&boot);
    if (EFI_ERROR(st)) return st;
    boot->magic = UNI_BOOT_MAGIC;
    boot->framebuffer_base = gop->Mode->FrameBufferBase;
    boot->width = gop->Mode->Info->HorizontalResolution;
    boot->height = gop->Mode->Info->VerticalResolution;
    boot->stride = gop->Mode->Info->PixelsPerScanLine;
    boot->pixel_format =
        gop->Mode->Info->PixelFormat == PixelRedGreenBlueReserved8BitPerColor;
    Print(L"Kernel validated. Exiting UEFI boot services...\r\n");
    st = leave_firmware(image);
    if (EFI_ERROR(st)) return st;
    ((kernel_entry_t)(UINTN)entry)(boot);
    for (;;) __asm__ __volatile__("wfe");
    return EFI_SUCCESS;
}
