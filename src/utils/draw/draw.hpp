#pragma once

#include <cstdint>

#include "utils/natives/script_string.hpp"

struct color
{
    int32_t r = 255;
    int32_t g = 255;
    int32_t b = 255;
    int32_t a = 255;
};

enum class text_align
{
    left,
    center,
    right,
};

class draw
{
public:
    static draw& get();

    bool init();
    void shutdown();

    // coordinates are the script screen space, 0..1 on both axes, x and y the top left corner
    bool rect(float x, float y, float width, float height, color fill);

    // solid triangle pointing up or down, x is the center and y the top edge; returns its width
    float arrow(float x, float y, float height, color fill, bool up);

    // height is the text height in screen space; returns the drawn width
    float text(const char* value, float x, float y, float height, color tint, text_align align = text_align::left);
    float text_width(const char* value, float height);

    bool status_text(const char* value);
    void clear_status_text();

    // reads the aspect ratio from the game; call from the script tick when the menu opens
    void refresh_aspect();

    float m_aspect = 16.0f / 9.0f;

private:
    draw() = default;

    draw(const draw&) = delete;
    draw& operator=(const draw&) = delete;

    // the script sprite backend behind DRAW_SPRITE; a null texture draws a solid quad,
    // which is how the engine draws its own screen fades through the same list
    using sprite_draw = char (*)(void* texture, float x, float y, float width, float height, float rotation, int32_t r, int32_t g, int32_t b, int32_t a, uint32_t extra, const float* uv_top_left, const float* uv_bottom_right);

    sprite_draw m_sprite_draw = nullptr;

    script_string m_status;
    bool m_status_shown = false;
};