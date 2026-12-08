#pragma once

#include <cstdint>

class texture
{
public:
    static texture& get();

    bool init();
    void shutdown();

    // builds a 2d bgra8 texture through the engine's own texture factory and returns the
    // engine texture object, ready to be passed to the sprite backend; nullptr on failure
    void* create(uint32_t width, uint32_t height, const uint8_t* bgra, uint32_t pitch, bool verbose = true);

private:
    texture() = default;

    texture(const texture&) = delete;
    texture& operator=(const texture&) = delete;

    bool resolve(uint32_t rva, const uint8_t* prologue, size_t length, const char* name, void** out);

    // asks the engine for texture memory; when its budget is full the budget is raised by that much first
    void* allocate(uint64_t size, bool verbose);

    uint64_t* m_budget = nullptr;
    uint64_t* m_in_use = nullptr;

    using desc_init = bool (*)(void* desc, uint8_t format, uint16_t width, uint16_t height, uint8_t mips, uint8_t unknown_a, uint8_t unknown_b, uint16_t depth, uint8_t dimension);
    using layout_create = void* (*)(void* layout);
    using object_release = void (*)(void* object);
    using memory_alloc = void* (*)(uint64_t size, uint8_t kind);
    using texture_create = void* (*)(void* name, void* desc, int32_t unknown_a, int32_t unknown_b, void* init, uint32_t flags, uint8_t unknown_c, void* extra, int32_t* slot, void* existing);

    desc_init m_desc_init = nullptr;
    layout_create m_layout_create = nullptr;
    object_release m_object_release = nullptr;
    memory_alloc m_memory_alloc = nullptr;
    texture_create m_texture_create = nullptr;
};