#pragma once

#include <cstdint>

struct glyph
{
    float m_u0 = 0.0f;
    float m_v0 = 0.0f;
    float m_u1 = 0.0f;
    float m_v1 = 0.0f;
    int32_t m_width = 0;
    int32_t m_advance = 0;
};

class font
{
public:
    static font& get();

    bool init();
    void shutdown();

    // creates the engine texture for the atlas on first use; must run on the script thread
    bool ensure_texture();

    const glyph* find(char character) const;

    void* m_texture = nullptr;
    int32_t m_retry_frames = 0;
    int32_t m_line_height = 0;
    int32_t m_atlas_width = 0;
    int32_t m_atlas_height = 0;

private:
    font() = default;

    font(const font&) = delete;
    font& operator=(const font&) = delete;

    static constexpr char first_glyph = 32;
    static constexpr char last_glyph = 126;

    glyph m_glyphs[last_glyph - first_glyph + 1] {};
    uint8_t* m_pixels = nullptr;
    bool m_texture_failed = false;
};