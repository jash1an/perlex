#pragma once

#include <perlin/perlin.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace perlex {

using namespace perlin;

enum class BorderStyle : uint8_t {
    Hairline = 0,
    Double = 1,
    Neon = 2,
    Dashed = 3,
};

enum class LayoutMode : uint8_t {
    Sculpt = 0,
    Cards = 1,
};

enum class ContextBorderStyle : uint8_t {
    Hairline = 0,
    Rounded = 1,
    SoftFill = 2,
};

enum class BackgroundFxMode : uint8_t {
    Solid = 0,
    Gradient = 1,
    Image = 2,
    Particles = 3,
    Grid = 4,
    Scanlines = 5,
    Vignette = 6,
    Animated = 7,
};

enum class WidgetStyleKind : uint8_t {
    Hairline = 0,
    Pill = 1,
    Bare = 2,
    Icon = 3,
    Bar = 4,
    Graph = 5,
    Ring = 6,
};

struct ModuleWidgetOverride {
    std::string id;
    WidgetStyleKind style = WidgetStyleKind::Hairline;
    float scale = 1.0f;
    float offset_x = 0.0f;
    float offset_y = 0.0f;
};

struct ModuleAccentOverride {
    std::string id;
    Rgba accent{122, 167, 199, 255};
};

struct ThemePalette {
    Rgba bg{133, 145, 167, 38};             // #8591A726
    Rgba surface{127, 136, 147, 62};        // #7F88933E
    Rgba card{29, 31, 35, 91};              // #1D1F235B
    Rgba border{43, 46, 51, 255};           // #2B2E33
    Rgba border_active{74, 79, 87, 255};    // #4A4F57
    Rgba border_fade_end{122, 167, 199, 255}; // #7AA7C7
    Rgba accent{107, 182, 166, 255};        // #6BB6A6
    Rgba text{255, 255, 255, 255};          // #FFFFFF
    Rgba muted{122, 128, 137, 255};         // #7A8089
    Rgba success{74, 222, 128, 255};        // #4ADE80
    Rgba danger{248, 113, 113, 255};        // #F87171
    Rgba toggle_on{40, 52, 61, 255};        // #28343D
    Rgba toggle_on_dot{122, 167, 199, 255}; // #7AA7C7
    Rgba toggle_off{34, 36, 40, 255};       // #222428
    Rgba grid{255, 255, 255, 0};            // #FFFFFF00
    Rgba corner_tick{122, 167, 199, 89};    // #7AA7C7 @ ~35%
    float global_alpha = 0.58f;
    float dim_alpha = 0.20f;
    std::vector<ModuleAccentOverride> module_accents;
};

struct ThemeStyle {
    float radius = 4.0f;
    float border_width = 1.0f;
    BorderStyle border_style = BorderStyle::Hairline;
    bool shadow = false;
    bool glow = false;
    float spacing = 6.0f;
    float density = 1.0f;
    float scale = 1.0f;
    int font = 0;
    std::string menu_font_name = "AdwaitaSans";
    bool uppercase = false;
    bool mono = false;
};

struct ContextMenuStyle {
    float radius = 4.0f; // 0..12
    ContextBorderStyle border_style = ContextBorderStyle::Hairline;
    bool shadow = true;
    float item_height = 17.0f; // 14..26
    bool accent_on_hover = true;
    bool separators = true;
    float width = 118.0f; // 96..180
    int icon_align = 0; // 0: Left, 1: Right, 2: None
};

struct ThemeBackgroundFx {
    BackgroundFxMode mode = BackgroundFxMode::Grid;
    bool grid = true;
    bool vignette = false;
    bool scanlines = false;
    bool particles = false;
    bool animated = false;
    Rgba grad_top{17, 18, 20, 210};
    Rgba grad_bottom{24, 28, 34, 220};
};

struct ThemeWidgets {
    WidgetStyleKind default_style = WidgetStyleKind::Hairline;
    float scale = 1.0f;
    float offset_x = 0.0f;
    float offset_y = 0.0f;
    std::vector<ModuleWidgetOverride> overrides;
};

struct ThemeBehavior {
    std::string gui_key = "P";
    float gui_scale = 1.0f;
    float anim_speed = 14.0f;
    bool sounds = false;
    bool compact = false;
    bool click_through = false;
    bool esc_to_cards = false;
    bool rail_right = false;
    bool resize_corners = true;
    int notif_style = 0;        // 0 = Elastic Pill, 1 = Slide Right, 2 = Fade Pop
    float notif_duration = 3.0f;
    bool notif_show_bar = true;
    bool notif_show_pip = true;
};

struct ThemeAssets {
    std::string icon_pack = "default";
    std::string background_image;
    std::string logo_image;
    std::string custom_font;
    std::vector<std::string> imported_fonts;
};

struct ThemeConfig {
    std::string name = "Perlex Mono";
    ThemePalette palette{};
    ThemeStyle style{};
    ContextMenuStyle context_menu{};
    LayoutMode layout = LayoutMode::Cards;
    ThemeBackgroundFx background{};
    ThemeWidgets widgets{};
    ThemeBehavior behavior{};
    ThemeAssets assets{};

    void apply_to_palette() const;
    Rgba module_accent(std::string_view id) const;
    WidgetStyleKind module_widget_style(std::string_view id) const;
    std::string to_json() const;
    bool from_json(std::string_view json);
};

struct ThemePresetEntry {
    std::string_view name;
    ThemeConfig config;
};

const std::vector<ThemePresetEntry>& theme_presets();
ThemeConfig make_default_theme();
bool apply_theme_preset(ThemeConfig& out, int idx);

constexpr std::string_view layout_mode_name(LayoutMode m) {
    return (m == LayoutMode::Sculpt) ? "sculpt" : "cards";
}

constexpr std::string_view context_border_name(ContextBorderStyle b) {
    switch (b) {
        case ContextBorderStyle::Hairline: return "hairline";
        case ContextBorderStyle::Rounded: return "rounded";
        case ContextBorderStyle::SoftFill: return "soft-fill";
    }
    return "hairline";
}

constexpr std::string_view border_style_name(BorderStyle b) {
    switch (b) {
        case BorderStyle::Hairline: return "hairline";
        case BorderStyle::Double: return "double";
        case BorderStyle::Neon: return "neon";
        case BorderStyle::Dashed: return "dashed";
    }
    return "hairline";
}

constexpr std::string_view bg_fx_name(BackgroundFxMode f) {
    switch (f) {
        case BackgroundFxMode::Solid: return "solid";
        case BackgroundFxMode::Gradient: return "gradient";
        case BackgroundFxMode::Image: return "image";
        case BackgroundFxMode::Particles: return "particles";
        case BackgroundFxMode::Grid: return "grid";
        case BackgroundFxMode::Scanlines: return "scanlines";
        case BackgroundFxMode::Vignette: return "vignette";
        case BackgroundFxMode::Animated: return "animated";
    }
    return "grid";
}

constexpr std::string_view widget_style_name(WidgetStyleKind w) {
    switch (w) {
        case WidgetStyleKind::Hairline: return "hairline";
        case WidgetStyleKind::Pill: return "pill";
        case WidgetStyleKind::Bare: return "bare";
        case WidgetStyleKind::Icon: return "icon";
        case WidgetStyleKind::Bar: return "bar";
        case WidgetStyleKind::Graph: return "graph";
        case WidgetStyleKind::Ring: return "ring";
    }
    return "hairline";
}

} // namespace perlex
