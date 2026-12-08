#pragma once

#include <cstdint>

// jenkins one at a time over the lowercased text, the engine's string hash
inline uint32_t joaat(const char* text)
{
    uint32_t hash = 0;

    if (!text)
        return hash;

    for (const char* cursor = text; *cursor; ++cursor)
    {
        char character = *cursor;

        if (character >= 'A' && character <= 'Z')
            character += 32;

        if (character == '\\')
            character = '/';

        hash += static_cast<uint8_t>(character);
        hash += hash << 10;
        hash ^= hash >> 6;
    }

    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;

    return hash;
}