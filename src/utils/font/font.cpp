#include <Windows.h>

#include <cstring>

#include "font.hpp"
#include "utils/console/console.hpp"
#include "utils/texture/texture.hpp"

#define ATLAS_WIDTH 512
#define ATLAS_HEIGHT 512
#define TEXTURE_RETRY_FRAMES 120
#define FONT_PIXEL_HEIGHT 46
#define GLYPH_PADDING 2

font& font::get()
{
    static font instance;
    return instance;
}

bool font::init()
{
    HDC screen = GetDC(nullptr);
    if (!screen)
        return false;

    HDC memory = CreateCompatibleDC(screen);
    ReleaseDC(nullptr, screen);

    if (!memory)
        return false;

    BITMAPINFO info {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = ATLAS_WIDTH;
    info.bmiHeader.biHeight = -ATLAS_HEIGHT;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bitmap || !bits)
    {
        DeleteDC(memory);
        return false;
    }

    // bahnschrift ships with windows 10 and 11; segoe ui is the fallback when gdi substitutes another face
    HFONT typeface = CreateFontW(-FONT_PIXEL_HEIGHT, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Bahnschrift");
    if (!typeface)
    {
        DeleteObject(bitmap);
        DeleteDC(memory);
        return false;
    }

    HGDIOBJ old_bitmap = SelectObject(memory, bitmap);
    HGDIOBJ old_font = SelectObject(memory, typeface);

    wchar_t face[64] {};
    GetTextFaceW(memory, 64, face);

    if (wcsncmp(face, L"Bahnschrift", 11) != 0)
    {
        SelectObject(memory, old_font);
        DeleteObject(typeface);

        typeface = CreateFontW(-FONT_PIXEL_HEIGHT, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        if (!typeface)
        {
            SelectObject(memory, old_bitmap);
            DeleteObject(bitmap);
            DeleteDC(memory);
            return false;
        }

        SelectObject(memory, typeface);
        GetTextFaceW(memory, 64, face);
    }

    console::get().field("font face", "%ls", face);

    memset(bits, 0, ATLAS_WIDTH * ATLAS_HEIGHT * 4);
    SetBkMode(memory, TRANSPARENT);
    SetTextColor(memory, RGB(255, 255, 255));

    TEXTMETRICW metric {};
    GetTextMetricsW(memory, &metric);
    m_line_height = metric.tmHeight;

    int32_t pen_x = GLYPH_PADDING;
    int32_t pen_y = GLYPH_PADDING;
    bool fits = true;

    for (char character = first_glyph; character <= last_glyph; ++character)
    {
        wchar_t text[2] = { static_cast<wchar_t>(character), 0 };

        SIZE extent {};
        GetTextExtentPoint32W(memory, text, 1, &extent);

        ABC abc {};
        int32_t advance = extent.cx;
        int32_t overhang_left = 0;

        if (GetCharABCWidthsW(memory, character, character, &abc))
        {
            advance = abc.abcA + static_cast<int32_t>(abc.abcB) + abc.abcC;
            overhang_left = abc.abcA < 0 ? -abc.abcA : 0;
        }

        int32_t cell_width = extent.cx + overhang_left + GLYPH_PADDING;

        if (pen_x + cell_width + GLYPH_PADDING > ATLAS_WIDTH)
        {
            pen_x = GLYPH_PADDING;
            pen_y += m_line_height + GLYPH_PADDING;
        }

        if (pen_y + m_line_height + GLYPH_PADDING > ATLAS_HEIGHT)
        {
            fits = false;
            break;
        }

        TextOutW(memory, pen_x + overhang_left, pen_y, text, 1);

        glyph& entry = m_glyphs[character - first_glyph];
        entry.m_u0 = static_cast<float>(pen_x) / ATLAS_WIDTH;
        entry.m_v0 = static_cast<float>(pen_y) / ATLAS_HEIGHT;
        entry.m_u1 = static_cast<float>(pen_x + cell_width) / ATLAS_WIDTH;
        entry.m_v1 = static_cast<float>(pen_y + m_line_height) / ATLAS_HEIGHT;
        entry.m_width = cell_width;
        entry.m_advance = advance;

        pen_x += cell_width + GLYPH_PADDING;
    }

    GdiFlush();

    // gdi leaves the coverage in the color channels; move it into alpha and keep the color white
    m_pixels = new uint8_t[ATLAS_WIDTH * ATLAS_HEIGHT * 4];

    const uint8_t* source = static_cast<const uint8_t*>(bits);
    for (int32_t index = 0; index < ATLAS_WIDTH * ATLAS_HEIGHT; ++index)
    {
        uint8_t coverage = source[index * 4 + 1];

        m_pixels[index * 4 + 0] = 255;
        m_pixels[index * 4 + 1] = 255;
        m_pixels[index * 4 + 2] = 255;
        m_pixels[index * 4 + 3] = coverage;
    }

    m_atlas_width = ATLAS_WIDTH;
    m_atlas_height = ATLAS_HEIGHT;

    SelectObject(memory, old_font);
    SelectObject(memory, old_bitmap);
    DeleteObject(typeface);
    DeleteObject(bitmap);
    DeleteDC(memory);

    if (!fits)
    {
        console::get().log(log_level::error, "font atlas overflow, lower FONT_PIXEL_HEIGHT");
        return false;
    }

    console::get().log(log_level::ok, "font atlas rasterized");
    console::get().field("line height", "%d px", m_line_height);

    return true;
}

void font::shutdown()
{
    delete[] m_pixels;
    m_pixels = nullptr;

    // the engine owns the texture memory; it stays alive until the game exits
    m_texture = nullptr;
}

bool font::ensure_texture()
{
    if (m_texture)
        return true;

    if (!m_pixels)
        return false;

    // the engine's texture pool can be full for a while, so a failed upload is retried every few seconds
    if (m_texture_failed)
    {
        if (++m_retry_frames < TEXTURE_RETRY_FRAMES)
            return false;

        m_retry_frames = 0;
    }

    m_texture = texture::get().create(ATLAS_WIDTH, ATLAS_HEIGHT, m_pixels, ATLAS_WIDTH * 4, !m_texture_failed);
    if (!m_texture)
    {
        m_texture_failed = true;
        return false;
    }

    m_texture_failed = false;
    return true;
}

const glyph* font::find(char character) const
{
    if (character < first_glyph || character > last_glyph)
        return nullptr;

    return &m_glyphs[character - first_glyph];
}