#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

#include "core/fonts.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace perlex {

bool bake_ttf_font(std::string_view display_name, std::string_view source_path,
                   const std::vector<uint8_t>& ttf_bytes, CustomFontAtlas& out) {
    if (ttf_bytes.size() < 64)
        return false;
    int num_fonts = stbtt_GetNumberOfFonts(ttf_bytes.data());
    if (num_fonts <= 0)
        return false;
    stbtt_fontinfo info{};
    int offset = stbtt_GetFontOffsetForIndex(ttf_bytes.data(), 0);
    if (offset < 0 || !stbtt_InitFont(&info, ttf_bytes.data(), offset))
        return false;

    constexpr int kW = 512;
    constexpr int kH = 256;
    constexpr float kPx = 20.0f;
    const float scale = stbtt_ScaleForPixelHeight(&info, kPx);
    int asc = 0, desc = 0, lgap = 0;
    stbtt_GetFontVMetrics(&info, &asc, &desc, &lgap);

    std::vector<uint8_t> rgba(static_cast<size_t>(kW) * kH * 4, 0);
    // White 2x2 solid texel at (0,0) just in case
    for (int py = 0; py < 2; ++py) {
        for (int px = 0; px < 2; ++px) {
            size_t idx = (static_cast<size_t>(py) * kW + px) * 4;
            rgba[idx + 0] = 255; rgba[idx + 1] = 255; rgba[idx + 2] = 255; rgba[idx + 3] = 255;
        }
    }

    int pen_x = 4;
    int pen_y = 4;
    int row_h = 0;

    std::array<BakedGlyph, 95> glyphs{};
    for (int ch = 32; ch <= 126; ++ch) {
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&info, ch, &adv, &lsb);
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        stbtt_GetCodepointBitmapBox(&info, ch, scale, scale, &x0, &y0, &x1, &y1);
        int gw = std::max(0, x1 - x0);
        int gh = std::max(0, y1 - y0);

        if (pen_x + gw + 2 >= kW) {
            pen_x = 2;
            pen_y += row_h + 2;
            row_h = 0;
        }
        if (pen_y + gh + 2 >= kH)
            break;

        if (gw > 0 && gh > 0) {
            std::vector<uint8_t> alpha(static_cast<size_t>(gw) * gh, 0);
            stbtt_MakeCodepointBitmap(&info, alpha.data(), gw, gh, gw, scale, scale, ch);
            for (int r = 0; r < gh; ++r) {
                for (int c = 0; c < gw; ++c) {
                    size_t dst = (static_cast<size_t>(pen_y + r) * kW + (pen_x + c)) * 4;
                    rgba[dst + 0] = 255;
                    rgba[dst + 1] = 255;
                    rgba[dst + 2] = 255;
                    rgba[dst + 3] = alpha[static_cast<size_t>(r) * gw + c];
                }
            }
        }

        auto& bg = glyphs[static_cast<size_t>(ch - 32)];
        bg.x0 = static_cast<float>(pen_x) / kW;
        bg.y0 = static_cast<float>(pen_y) / kH;
        bg.x1 = static_cast<float>(pen_x + gw) / kW;
        bg.y1 = static_cast<float>(pen_y + gh) / kH;
        bg.w = static_cast<float>(gw);
        bg.h = static_cast<float>(gh);
        bg.xoff = static_cast<float>(x0);
        bg.yoff = static_cast<float>(y0) + static_cast<float>(asc) * scale;
        bg.adv = static_cast<float>(adv) * scale;

        pen_x += gw + 2;
        row_h = std::max(row_h, gh);
    }

    auto tex = gfx::Texture::create(kW, kH, rgba, gfx::Filter::Linear);
    if (!tex)
        return false;
    out.name = std::string(display_name);
    out.source_path = std::string(source_path);
    out.tex = std::move(*tex);
    out.tex_w = kW;
    out.tex_h = kH;
    out.pixel_height = kPx;
    out.ascent = static_cast<float>(asc) * scale;
    out.glyphs = glyphs;
    return true;
}

} // namespace perlex
