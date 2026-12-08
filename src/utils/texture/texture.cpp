#include <cstring>
#include <vector>

#include "texture.hpp"
#include "utils/console/console.hpp"
#include "utils/game/game.hpp"

#define DESC_INIT_RVA 0x0501F4A0
#define LAYOUT_CREATE_RVA 0x00979BC0
#define OBJECT_RELEASE_RVA 0x00164010
#define MEMORY_ALLOC_RVA 0x01962D10
#define TEXTURE_CREATE_RVA 0x0034BEB0
#define MEMORY_BUDGET_RVA 0x09C3E060
#define MEMORY_IN_USE_RVA 0x098D26D8
#define BUDGET_MARGIN 0x100000ull
#define BUDGET_FLOOR 0x40000000ull
#define BUDGET_CEILING 0x1000000000ull

#define DXGI_FORMAT_B8G8R8A8_UNORM 87

texture& texture::get()
{
    static texture instance;
    return instance;
}

bool texture::resolve(uint32_t rva, const uint8_t* prologue, size_t length, const char* name, void** out)
{
    uintptr_t address = game::get().rva_to_address(rva);
    if (!address)
        return false;

    if (memcmp(reinterpret_cast<const void*>(address), prologue, length) != 0)
    {
        console::get().log(log_level::error, "%s prologue mismatch at 0x%llX", name, address);
        return false;
    }

    *out = reinterpret_cast<void*>(address);
    console::get().field(name, "0x%llX", address);

    return true;
}

bool texture::init()
{
    static const uint8_t desc_init_prologue[] = { 0x56, 0x53, 0x44, 0x0F, 0xB7, 0x5C, 0x24, 0x50 };
    static const uint8_t layout_create_prologue[] = { 0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCF, 0xB9, 0x48, 0x00 };
    static const uint8_t object_release_prologue[] = { 0x48, 0x85, 0xC9, 0x74, 0x0E, 0x48, 0x8B, 0x01, 0xBA, 0x01, 0x00, 0x00 };
    static const uint8_t push_all_prologue[] = { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53 };

    bool ok = true;

    ok &= resolve(DESC_INIT_RVA, desc_init_prologue, sizeof(desc_init_prologue), "texture desc", reinterpret_cast<void**>(&m_desc_init));
    ok &= resolve(LAYOUT_CREATE_RVA, layout_create_prologue, sizeof(layout_create_prologue), "texture layout", reinterpret_cast<void**>(&m_layout_create));
    ok &= resolve(OBJECT_RELEASE_RVA, object_release_prologue, sizeof(object_release_prologue), "object release", reinterpret_cast<void**>(&m_object_release));
    ok &= resolve(MEMORY_ALLOC_RVA, push_all_prologue, sizeof(push_all_prologue), "gpu memory alloc", reinterpret_cast<void**>(&m_memory_alloc));
    ok &= resolve(TEXTURE_CREATE_RVA, push_all_prologue, sizeof(push_all_prologue), "texture create", reinterpret_cast<void**>(&m_texture_create));

    m_budget = reinterpret_cast<uint64_t*>(game::get().rva_to_address(MEMORY_BUDGET_RVA));
    m_in_use = reinterpret_cast<uint64_t*>(game::get().rva_to_address(MEMORY_IN_USE_RVA));

    return ok;
}

void texture::shutdown()
{
    m_desc_init = nullptr;
    m_layout_create = nullptr;
    m_object_release = nullptr;
    m_memory_alloc = nullptr;
    m_texture_create = nullptr;
}

void* texture::allocate(uint64_t size, bool verbose)
{
    void* buffer = m_memory_alloc(size, 3);
    if (buffer)
        return buffer;

    // the streamer keeps the pool at its budget (3.9 gb in series s mode), so the only way
    // to get a block is to lift the budget by what the atlas needs; the values are checked first
    if (m_budget && m_in_use)
    {
        uint64_t budget = *m_budget;
        uint64_t in_use = *m_in_use;

        if (budget >= BUDGET_FLOOR && budget <= BUDGET_CEILING && in_use <= budget)
        {
            uint64_t rounded = (size + 0xFFFF) & ~0xFFFFull;
            *m_budget = budget + rounded + BUDGET_MARGIN;

            buffer = m_memory_alloc(size, 3);
            if (buffer)
                return buffer;
        }
    }

    if (verbose)
        console::get().log(log_level::warn, "texture memory alloc failed (%llu bytes), retrying in the background", size);

    return nullptr;
}

void* texture::create(uint32_t width, uint32_t height, const uint8_t* bgra, uint32_t pitch, bool verbose)
{
    if (!m_desc_init || !m_layout_create || !m_object_release || !m_memory_alloc || !m_texture_create || !bgra)
        return nullptr;

    if (!width || !height || width > 0xFFFF || height > 0xFFFF)
        return nullptr;

    // same recipe the engine uses for images it decodes at runtime: describe the texture,
    // ask the layout computer for the tiled size and row pitch, tile the linear rows into
    // engine memory and hand that buffer to the factory with a shader view requested (8)
    alignas(16) uint8_t desc[16] {};
    m_desc_init(desc, DXGI_FORMAT_B8G8R8A8_UNORM, static_cast<uint16_t>(width), static_cast<uint16_t>(height), 1, 0, 255, 1, 1);

    alignas(16) uint8_t layout[48] {};
    memcpy(layout, desc, 14);
    layout[14] = 1;
    *reinterpret_cast<uint32_t*>(layout + 24) = 8;

    void* computer = m_layout_create(layout);
    if (!computer)
    {
        console::get().log(log_level::error, "texture layout computer failed");
        return nullptr;
    }

    void** vtable = *reinterpret_cast<void***>(computer);

    using layout_size = uint64_t (*)(void* computer);
    using layout_copy = bool (*)(void* computer, void* destination, const void* source);

    uint64_t size = reinterpret_cast<layout_size>(vtable[6])(computer);
    uint32_t required_pitch = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(computer) + 32);

    if (!size || !required_pitch)
    {
        m_object_release(computer);
        console::get().log(log_level::error, "texture layout returned no size");
        return nullptr;
    }

    std::vector<uint8_t> linear(static_cast<size_t>(required_pitch) * height);
    size_t row_bytes = static_cast<size_t>(width) * 4;
    if (row_bytes > required_pitch)
        row_bytes = required_pitch;

    for (uint32_t y = 0; y < height; ++y)
        memcpy(linear.data() + static_cast<size_t>(y) * required_pitch, bgra + static_cast<size_t>(y) * pitch, row_bytes);

    // the engine keeps the texture memory itself, so this buffer is never freed
    void* buffer = allocate(size, verbose);
    if (!buffer)
    {
        m_object_release(computer);
        return nullptr;
    }

    bool copied = reinterpret_cast<layout_copy>(vtable[4])(computer, buffer, linear.data());
    m_object_release(computer);

    if (!copied)
    {
        console::get().log(log_level::error, "texture tiling copy failed");
        return nullptr;
    }

    alignas(16) uint8_t init[48] {};
    *reinterpret_cast<void**>(init + 16) = buffer;
    *reinterpret_cast<uint64_t*>(init + 24) = size;

    alignas(16) uint8_t extra[16] {};

    void* result = m_texture_create(nullptr, desc, 1, 2, init, 8, 0, extra, nullptr, nullptr);
    if (!result)
    {
        console::get().log(log_level::error, "texture factory returned null");
        return nullptr;
    }

    console::get().log(log_level::ok, "texture created %ux%u", width, height);
    console::get().field("texture", "0x%llX", reinterpret_cast<uintptr_t>(result));
    console::get().field("tiled size", "%llu", size);

    return result;
}