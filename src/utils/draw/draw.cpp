#include <cstring>

#include "draw.hpp"
#include "utils/console/console.hpp"
#include "utils/font/font.hpp"
#include "utils/game/game.hpp"
#include "utils/natives/natives.hpp"

#define SPRITE_DRAW_RVA 0x03C34710

draw& draw::get()
{
    static draw instance;
    return instance;
}

bool draw::init()
{
    m_status_shown = false;

    uintptr_t address = game::get().rva_to_address(SPRITE_DRAW_RVA);
    if (!address)
        return false;

    static const uint8_t prologue[] = { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00 };

    if (memcmp(reinterpret_cast<const void*>(address), prologue, sizeof(prologue)) != 0)
    {
        console::get().log(log_level::error, "sprite draw backend prologue mismatch at 0x%llX", address);
        return false;
    }

    m_sprite_draw = reinterpret_cast<sprite_draw>(address);
    console::get().field("sprite draw", "0x%llX", address);

    return true;
}

void draw::shutdown()
{
    m_sprite_draw = nullptr;
    m_status_shown = false;
}

void draw::refresh_aspect()
{
    if (!natives::get().m_callable)
        return;

    float aspect = natives::get().call<float>(native_id::get_aspect_ratio, false);
    if (aspect > 0.5f && aspect < 4.0f)
        m_aspect = aspect;
}

bool draw::rect(float x, float y, float width, float height, color fill)
{
    if (!m_sprite_draw || !natives::get().m_callable)
        return false;

    float uv_top_left[2] = { 0.0f, 0.0f };
    float uv_bottom_right[2] = { 1.0f, 1.0f };

    m_sprite_draw(nullptr, x + width * 0.5f, y + height * 0.5f, width, height, 0.0f, fill.r, fill.g, fill.b, fill.a, 0, uv_top_left, uv_bottom_right);

    return true;
}

float draw::arrow(float x, float y, float height, color fill, bool up)
{
    constexpr int32_t rows = 12;

    float width = height * 1.3f / m_aspect;
    float row_height = height / rows;

    // a stack of thin rects, each one narrower than the last, so no glyph or rotation is needed
    for (int32_t index = 0; index < rows; ++index)
    {
        float scale = up ? static_cast<float>(index + 1) / rows : static_cast<float>(rows - index) / rows;
        float row_width = width * scale;

        rect(x - row_width * 0.5f, y + row_height * index, row_width, row_height, fill);
    }

    return width;
}

float draw::text_width(const char* value, float height)
{
    font& typeface = font::get();
    if (!value || typeface.m_line_height <= 0)
        return 0.0f;

    float pixel_to_screen = height / static_cast<float>(typeface.m_line_height) / m_aspect;
    float width = 0.0f;

    for (const char* cursor = value; *cursor; ++cursor)
    {
        const glyph* entry = typeface.find(*cursor);
        if (!entry)
            continue;

        width += static_cast<float>(entry->m_advance) * pixel_to_screen;
    }

    return width;
}

float draw::text(const char* value, float x, float y, float height, color tint, text_align align)
{
    font& typeface = font::get();
    if (!m_sprite_draw || !natives::get().m_callable || !value || typeface.m_line_height <= 0)
        return 0.0f;

    if (!typeface.ensure_texture())
        return 0.0f;

    float total = text_width(value, height);

    if (align == text_align::center)
        x -= total * 0.5f;
    else if (align == text_align::right)
        x -= total;

    // vertical scale maps atlas pixels to screen height, the horizontal one also undoes the aspect ratio
    float pixel_to_screen_y = height / static_cast<float>(typeface.m_line_height);
    float pixel_to_screen_x = pixel_to_screen_y / m_aspect;

    float pen = x;

    for (const char* cursor = value; *cursor; ++cursor)
    {
        const glyph* entry = typeface.find(*cursor);
        if (!entry)
            continue;

        float cell_width = static_cast<float>(entry->m_width) * pixel_to_screen_x;

        if (*cursor != ' ')
        {
            float uv_top_left[2] = { entry->m_u0, entry->m_v0 };
            float uv_bottom_right[2] = { entry->m_u1, entry->m_v1 };

            m_sprite_draw(typeface.m_texture, pen + cell_width * 0.5f, y + height * 0.5f, cell_width, height, 0.0f, tint.r, tint.g, tint.b, tint.a, 0, uv_top_left, uv_bottom_right);
        }

        pen += static_cast<float>(entry->m_advance) * pixel_to_screen_x;
    }

    return total;
}

bool draw::status_text(const char* value)
{
    if (!value)
        return false;

    m_status.set(value);

    if (!natives::get().call_void(native_id::busyspinner_set_text, &m_status))
        return false;

    m_status_shown = true;

    return true;
}

void draw::clear_status_text()
{
    if (!m_status_shown)
        return;

    natives::get().call_void(native_id::busyspinner_off);
    m_status_shown = false;
}