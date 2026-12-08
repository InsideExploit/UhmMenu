#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// script strings are objects, not raw char pointers: a 40-byte header with the
// length at +8, the element size at +16 and flags at +20 (bit 2 set means the
// characters live behind a pointer at +40), followed by the inline characters
struct script_string
{
    uint64_t m_type = 0;
    uint32_t m_length = 0;
    uint32_t m_capacity = 0;
    uint32_t m_element_size = 1;
    uint32_t m_flags = 0;
    uint64_t m_reserved[2] {};
    char m_text[256] {};

    void set(const char* value)
    {
        memset(m_text, 0, sizeof(m_text));

        if (!value)
        {
            m_length = 0;
            return;
        }

        strncpy_s(m_text, value, sizeof(m_text) - 1);
        m_length = static_cast<uint32_t>(strlen(m_text));
        m_capacity = sizeof(m_text);
    }
};

static_assert(offsetof(script_string, m_flags) == 20, "flags must sit at +20");
static_assert(offsetof(script_string, m_text) == 40, "characters must start at +40");