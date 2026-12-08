#include <Windows.h>
#include <Psapi.h>

#include "game.hpp"

// xbox series build 1.0.2.1 of game_scarlett_master.exe (link timestamp 1794606036)
#define TITLE_TIMESTAMP 0x6AF783D4
#define TITLE_IMAGE_SIZE 0x0B06D000

game& game::get()
{
    static game instance;
    return instance;
}

bool game::init()
{
    if (!find_image())
        return false;

    m_ready = true;

    return true;
}

void game::shutdown()
{
    m_ready = false;
    m_base = 0;
}

bool game::is_title_image(uintptr_t base)
{
    if (!base)
        return false;

    MEMORY_BASIC_INFORMATION info {};
    if (!VirtualQuery(reinterpret_cast<void*>(base), &info, sizeof(info)))
        return false;

    if (info.State != MEM_COMMIT || info.RegionSize < 0x1000)
        return false;

    if (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))
        return false;

    auto dos = reinterpret_cast<PIMAGE_DOS_HEADER>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return false;

    if (dos->e_lfanew <= 0 || dos->e_lfanew > 0x800)
        return false;

    auto nt = reinterpret_cast<PIMAGE_NT_HEADERS64>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return false;

    if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64)
        return false;

    if (nt->FileHeader.TimeDateStamp != TITLE_TIMESTAMP)
        return false;

    return nt->OptionalHeader.SizeOfImage == TITLE_IMAGE_SIZE;
}

bool game::find_image()
{
    HMODULE modules[1024];
    DWORD needed = 0;

    // larp registers the mapped title as a module, so the module list is the cheap path
    if (EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed))
    {
        DWORD count = needed / sizeof(HMODULE);
        if (count > 1024)
            count = 1024;

        for (DWORD i = 0; i < count; i++)
        {
            auto base = reinterpret_cast<uintptr_t>(modules[i]);

            if (is_title_image(base) && read_headers(base))
                return true;
        }
    }

    // fallback for a layer that maps the image without registering it: walk every image mapping
    uintptr_t address = 0x10000;

    while (address < 0x00007FFFFFFF0000)
    {
        MEMORY_BASIC_INFORMATION info {};
        if (!VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)))
            break;

        auto region = reinterpret_cast<uintptr_t>(info.BaseAddress);

        if (info.State == MEM_COMMIT && info.AllocationBase == info.BaseAddress && (info.Type == MEM_IMAGE || info.Type == MEM_MAPPED || info.Type == MEM_PRIVATE))
        {
            if (is_title_image(region) && read_headers(region))
                return true;
        }

        address = region + info.RegionSize;
    }

    return false;
}

bool game::read_headers(uintptr_t base)
{
    auto dos = reinterpret_cast<PIMAGE_DOS_HEADER>(base);
    auto nt = reinterpret_cast<PIMAGE_NT_HEADERS64>(base + dos->e_lfanew);

    m_base = base;
    m_size = nt->OptionalHeader.SizeOfImage;
    m_timestamp = nt->FileHeader.TimeDateStamp;

    m_text_start = 0;
    m_text_end = 0;

    PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(nt);

    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++)
    {
        if (memcmp(section[i].Name, ".text", 6) != 0)
            continue;

        m_text_start = base + section[i].VirtualAddress;
        m_text_end = m_text_start + section[i].Misc.VirtualSize;
        break;
    }

    if (!m_text_start)
        return false;

    IMAGE_DATA_DIRECTORY& exceptions = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (!exceptions.VirtualAddress || !exceptions.Size)
        return false;

    m_exception_table = base + exceptions.VirtualAddress;
    m_exception_count = exceptions.Size / sizeof(RUNTIME_FUNCTION);

    return true;
}

uintptr_t game::rva_to_address(uint32_t rva)
{
    if (!m_base || rva >= m_size)
        return 0;

    return m_base + rva;
}

bool game::contains_code(uintptr_t address, size_t size)
{
    if (!m_text_start)
        return false;

    return address >= m_text_start && address + size <= m_text_end;
}