#pragma once

#include <perlin/perlin.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace perlex {

using namespace perlin;

inline constexpr std::string_view kMenuLayer = "screen:perlex";

// Live theme palette (driven by ThemeConfig in core/theme.hpp; defaults to Perlex Mono)
namespace pal {
    inline Rgba bg_obsidian   {17, 18, 20, 199};
    inline Rgba bg_sidebar    {24, 26, 29, 235};
    inline Rgba bg_card       {29, 31, 35, 240};
    inline Rgba bg_card_hover {39, 41, 45, 250};
    inline Rgba bg_lift       {45, 47, 51, 255};
    inline Rgba bg_input      {13, 14, 16, 224};
    inline Rgba border_subtle {43, 46, 51, 255};
    inline Rgba accent        {122, 167, 199, 255};
    inline Rgba accent_glow   {122, 167, 199, 255};
    inline Rgba accent_cyan   {74, 79, 87, 255};
    inline Rgba text_primary  {221, 225, 230, 255};
    inline Rgba text_muted    {122, 128, 137, 255};
    inline Rgba text_faint    {98, 104, 113, 255};
    inline Rgba status_yes    {74, 222, 128, 255};
    inline Rgba status_warn   {251, 191, 36, 255};
    inline Rgba status_danger {248, 113, 113, 255};
    inline Rgba overlay_dim   {0, 0, 0, 51};
} // namespace pal

struct HsvColor { float h = 0, s = 0, v = 1; };
inline HsvColor rgb_to_hsv(Rgba c) {
    float r = c.r / 255.0f, g = c.g / 255.0f, b = c.b / 255.0f;
    float hi = std::max({r, g, b}), lo = std::min({r, g, b}), d = hi - lo;
    HsvColor o{0.0f, hi > 0.0f ? d / hi : 0.0f, hi};
    if (d > 0.0f) {
        o.h = (hi == r) ? (g - b) / d : ((hi == g) ? 2.0f + (b - r) / d : 4.0f + (r - g) / d);
        o.h = (o.h < 0.0f) ? (o.h + 6.0f) / 6.0f : o.h / 6.0f;
    }
    return o;
}
inline Rgba hsv_to_rgb(HsvColor c, uint8_t a) {
    float at = std::fmod(std::max(0.0f, c.h), 1.0f) * 6.0f;
    float f = at - std::floor(at);
    float p = c.v * (1.0f - c.s), q = c.v * (1.0f - c.s * f), t = c.v * (1.0f - c.s * (1.0f - f));
    float r = 0, g = 0, b = 0;
    switch (static_cast<int>(at) % 6) {
        case 0: r = c.v; g = t; b = p; break;
        case 1: r = q; g = c.v; b = p; break;
        case 2: r = p; g = c.v; b = t; break;
        case 3: r = p; g = q; b = c.v; break;
        case 4: r = t; g = p; b = c.v; break;
        default: r = c.v; g = p; b = q; break;
    }
    return {static_cast<uint8_t>(r * 255.0f + 0.5f), static_cast<uint8_t>(g * 255.0f + 0.5f),
            static_cast<uint8_t>(b * 255.0f + 0.5f), a};
}

enum class Page : uint8_t { Cards = 0, Sculpt = 1 };

enum class Category : uint8_t {
    All = 0,
    HUD,
    Visual,
    Render,
    Input,
    Combat,
    Utility,
    Server,
    Movement,
    World,
    Chat,
    Misc,
    Theme,
    Settings,
};

constexpr std::string_view category_name(Category c) {
    switch (c) {
        case Category::All: return "All";
        case Category::HUD: return "HUD";
        case Category::Visual: return "Visual";
        case Category::Render: return "Render";
        case Category::Input: return "Input";
        case Category::Combat: return "Combat";
        case Category::Utility: return "Utility";
        case Category::Server: return "Server";
        case Category::Movement: return "Movement";
        case Category::World: return "World";
        case Category::Chat: return "Chat";
        case Category::Misc: return "Misc";
        case Category::Theme: return "Theme";
        case Category::Settings: return "Settings";
    }
    return "Utility";
}

enum class Compat : uint8_t { Yes = 0, NeedsOp = 1, No = 2 };

enum class SettingKind : uint8_t { Bool, Float, Choice, Text, Color };

struct Setting {
    std::string_view name;
    SettingKind kind = SettingKind::Bool;
    bool bval = false;
    float fval = 1.0f;
    float fmin = 0.0f;
    float fmax = 2.0f;
    std::vector<std::string_view> choices{};
    int choice_idx = 0;
    std::string sval{};
    float anim = 0.0f;
    Rgba color_val{255, 255, 255, 255};
};

struct HudWidget {
    bool is_hud = false;
    float x = 10.0f;
    float y = 10.0f;
    float w = 88.0f;
    float h = 20.0f;
    float scale = 1.0f;
    int z_order = 0;
};

struct ModuleDef {
    std::string_view id;
    std::string_view name;
    std::string_view desc;
    std::string_view icon;
    Category category = Category::HUD;
    Compat compat = Compat::Yes;
    bool enabled = false;
    bool favorite = false;
    bool hold_mode = false;
    std::string bind_key = "NONE";
    float star_pop = 0.0f;
    float toggle_anim = 0.0f;
    HudWidget hud{};
    std::vector<Setting> settings;
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    bool contains(float px, float py) const {
        return px >= x && py >= y && px <= x + w && py <= y + h;
    }
};

inline bool contains_ci(std::string_view haystack, std::string_view needle) {
    if (needle.empty())
        return true;
    auto to_lower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
    for (size_t i = 0; i + needle.size() <= haystack.size(); ++i) {
        bool match = true;
        for (size_t j = 0; j < needle.size(); ++j) {
            if (to_lower(static_cast<unsigned char>(haystack[i + j])) !=
                to_lower(static_cast<unsigned char>(needle[j]))) {
                match = false;
                break;
            }
        }
        if (match)
            return true;
    }
    return false;
}



enum class HitKind : uint8_t {
    NavPage, CloseMenu, SearchBox, SearchClear, ClockStep, UiScaleStep, ResetAll, BindModeToggle,
    BindCapture, CategoryTab, ModuleToggle, ModuleStar, ModuleSettings, SettingsReset,
    SettingsClose, SettingBool, SettingChoice, SettingChoiceItem, SettingSlider, SliderText, SettingText,
    SettingColor, SettingColorSV, SettingColorHue, SettingColorAlpha,
    ThemeSV, ThemeHue, ThemeAlpha, ThemeHex, ThemePreset, ThemeSubTab, ThemeTokenSelect,
    ThemeStyleSlider, ThemeLayoutSelect, ThemeBorderStyle, ThemeBgFx, ThemeWidgetStyle,
    ThemeBehaviorToggle, ThemeExportJson, ThemeImportJson, ThemeAssetSelect, ThemeReset,
    CtxSlider, CtxBorderCycle, CtxToggle, CtxIconAlign,
    MenuFontCycle, ImportFontOpen, ImportFontPick, ImportFontPathEdit, ImportFontClose, ResizeModeToggle,
    SculptWidget, SculptCornerResize, SculptRailIcon, SculptRailToggleSide, SculptCtxItem, SculptCloseInline, SculptHelpToggle,
    ScanFonts, ModFontStep, MenuBindCapture, HudResize, HudScaleStep, HudSnap, HudGrid, HudDone,
    UpdateNow, UpdateLater,
    CrosshairPixel, CrosshairSymX, CrosshairSymY, CrosshairErase, CrosshairClear,
    GlintPixel, GlintSymX, GlintSymY, GlintErase, GlintClear,
    SkinStealKeyCapture,
    NotifStyleSelect, NotifToggle, NotifDurStep, NotifTest
};
struct HitRegion {
    HitKind kind;
    int index = 0;
    int sub_index = 0;
    Rect rect{};
};

} // namespace perlex
