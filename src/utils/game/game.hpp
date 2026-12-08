#pragma once

#include <cstdint>

class game
{
public:
    static game& get();

    bool init();
    void shutdown();

    bool find_image();

    uintptr_t rva_to_address(uint32_t rva);
    bool contains_code(uintptr_t address, size_t size);

    uintptr_t m_base = 0;
    uint32_t m_size = 0;
    uint32_t m_timestamp = 0;

    uintptr_t m_text_start = 0;
    uintptr_t m_text_end = 0;

    uintptr_t m_exception_table = 0;
    uint32_t m_exception_count = 0;

private:
    game() = default;

    game(const game&) = delete;
    game& operator=(const game&) = delete;

    bool read_headers(uintptr_t base);
    bool is_title_image(uintptr_t base);

    bool m_ready = false;
};