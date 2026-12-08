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

inline uint64_t murmur_rotate(uint64_t value, int shift)
{
    return (value << shift) | (value >> (64 - shift));
}

inline uint64_t murmur_mix(uint64_t value)
{
    value ^= value >> 33;
    value *= 0xFF51AFD7ED558CCDull;
    value ^= value >> 33;
    value *= 0xC4CEB9FE1A85EC53ull;
    value ^= value >> 33;
    return value;
}

inline uint64_t murmur_read(const uint8_t* bytes, size_t count)
{
    uint64_t value = 0;

    for (size_t index = 0; index < count; ++index)
        value |= static_cast<uint64_t>(bytes[index]) << (index * 8);

    return value;
}

// low half of MurmurHash3 x64 128 with seed 0 over the lowercased text, the engine's 64 bit model key
inline uint64_t model_key(const char* text)
{
    constexpr uint64_t c1 = 0x87C37B91114253D5ull;
    constexpr uint64_t c2 = 0x4CF5AD432745937Full;

    if (!text)
        return 0;

    uint8_t lowered[128] = {};
    size_t length = 0;

    for (const char* cursor = text; *cursor && length < sizeof(lowered); ++cursor)
    {
        char character = *cursor;

        if (character >= 'A' && character <= 'Z')
            character += 32;

        lowered[length++] = static_cast<uint8_t>(character);
    }

    uint64_t h1 = 0;
    uint64_t h2 = 0;
    size_t blocks = length / 16;

    for (size_t block = 0; block < blocks; ++block)
    {
        uint64_t k1 = murmur_read(lowered + block * 16, 8);
        uint64_t k2 = murmur_read(lowered + block * 16 + 8, 8);

        k1 *= c1;
        k1 = murmur_rotate(k1, 31);
        k1 *= c2;
        h1 ^= k1;
        h1 = murmur_rotate(h1, 27);
        h1 += h2;
        h1 = h1 * 5 + 0x52DCE729;

        k2 *= c2;
        k2 = murmur_rotate(k2, 33);
        k2 *= c1;
        h2 ^= k2;
        h2 = murmur_rotate(h2, 31);
        h2 += h1;
        h2 = h2 * 5 + 0x38495AB5;
    }

    const uint8_t* tail = lowered + blocks * 16;
    size_t remaining = length & 15;

    if (remaining > 8)
    {
        uint64_t k2 = murmur_read(tail + 8, remaining - 8);
        k2 *= c2;
        k2 = murmur_rotate(k2, 33);
        k2 *= c1;
        h2 ^= k2;
    }

    if (remaining > 0)
    {
        uint64_t k1 = murmur_read(tail, remaining < 8 ? remaining : 8);
        k1 *= c1;
        k1 = murmur_rotate(k1, 31);
        k1 *= c2;
        h1 ^= k1;
    }

    h1 ^= length;
    h2 ^= length;
    h1 += h2;
    h2 += h1;
    h1 = murmur_mix(h1);
    h2 = murmur_mix(h2);
    h1 += h2;

    return h1;
}