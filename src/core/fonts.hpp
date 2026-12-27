#pragma once

#include <perlin/perlin.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace perlex {

using namespace perlin;

struct BakedGlyph {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float w = 0, h = 0;
    float xoff = 0, yoff = 0;
    float adv = 8.0f;
};

struct CustomFontAtlas {
    std::string name;
    std::string source_path;
    gfx::Texture tex;
    int tex_w = 512;
    int tex_h = 256;
    float pixel_height = 20.0f;
    float ascent = 16.0f;
    std::array<BakedGlyph, 95> glyphs{};
};

bool bake_ttf_font(std::string_view display_name, std::string_view source_path,
                   const std::vector<uint8_t>& ttf_bytes, CustomFontAtlas& out);

} // namespace perlex
