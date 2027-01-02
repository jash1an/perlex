#include "core/theme.hpp"
#include "core/types.hpp"

#include <cctype>
#include <cstdlib>
#include <format>

namespace perlex {

namespace {

std::string rgba_hex(Rgba c) {
    return std::format("#{:02X}{:02X}{:02X}{:02X}", c.r, c.g, c.b, c.a);
}

bool parse_hex_rgba(std::string_view s, Rgba& out) {
    if (!s.empty() && s.front() == '#')
        s.remove_prefix(1);
    if (s.size() != 6 && s.size() != 8)
        return false;
    auto hex_byte = [&](size_t off) -> uint8_t {
        unsigned int v = 0;
        for (size_t i = 0; i < 2; ++i) {
            char c = s[off + i];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<unsigned int>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned int>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned int>(c - 'A' + 10);
        }
        return static_cast<uint8_t>(v);
    };
    out.r = hex_byte(0);
    out.g = hex_byte(2);
    out.b = hex_byte(4);
    out.a = (s.size() == 8) ? hex_byte(6) : 255;
    return true;
}

std::string json_escape(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        if (c >= 0x20) out.push_back(c);
    }
    return out;
}

std::optional<std::string> extract_json_str(std::string_view j, std::string_view key) {
    std::string needle = std::format("\"{}\"", key);
    size_t k = j.find(needle);
    if (k == std::string_view::npos) return std::nullopt;
    size_t col = j.find(':', k + needle.size());
    if (col == std::string_view::npos) return std::nullopt;
    size_t q0 = j.find('"', col + 1);
    if (q0 == std::string_view::npos) return std::nullopt;
    std::string val;
    for (size_t i = q0 + 1; i < j.size(); ++i) {
        if (j[i] == '\\' && i + 1 < j.size()) {
            val.push_back(j[++i]);
        } else if (j[i] == '"') {
            return val;
        } else {
            val.push_back(j[i]);
        }
    }
    return std::nullopt;
}

std::optional<float> extract_json_num(std::string_view j, std::string_view key) {
    std::string needle = std::format("\"{}\"", key);
    size_t k = j.find(needle);
    if (k == std::string_view::npos) return std::nullopt;
    size_t col = j.find(':', k + needle.size());
    if (col == std::string_view::npos) return std::nullopt;
    size_t p = col + 1;
    while (p < j.size() && (j[p] == ' ' || j[p] == '\t' || j[p] == '\n')) ++p;
    if (p >= j.size()) return std::nullopt;
    std::string tmp(j.substr(p, 24));
    char* endp = nullptr;
    float v = std::strtof(tmp.c_str(), &endp);
    if (endp == tmp.c_str()) return std::nullopt;
    return v;
}

std::optional<bool> extract_json_bool(std::string_view j, std::string_view key) {
    std::string needle = std::format("\"{}\"", key);
    size_t k = j.find(needle);
    if (k == std::string_view::npos) return std::nullopt;
    size_t col = j.find(':', k + needle.size());
    if (col == std::string_view::npos) return std::nullopt;
    size_t p = col + 1;
    while (p < j.size() && (j[p] == ' ' || j[p] == '\t' || j[p] == '\n')) ++p;
    if (j.substr(p, 4) == "true") return true;
    if (j.substr(p, 5) == "false") return false;
    return std::nullopt;
}

} // namespace

ThemeConfig make_default_theme() {
    ThemeConfig t{};
    t.name = "Perlex Mono";
    return t;
}

void ThemeConfig::apply_to_palette() const {
    auto shift = [](Rgba c, int d, int a = -1) -> Rgba {
        return {
            static_cast<uint8_t>(std::clamp(static_cast<int>(c.r) + d, 0, 255)),
            static_cast<uint8_t>(std::clamp(static_cast<int>(c.g) + d, 0, 255)),
            static_cast<uint8_t>(std::clamp(static_cast<int>(c.b) + d, 0, 255)),
            static_cast<uint8_t>(a >= 0 ? std::clamp(a, 0, 255) : c.a),
        };
    };
    auto mul_a = [&](Rgba c) -> Rgba {
        c.a = static_cast<uint8_t>(std::clamp(c.a * palette.global_alpha, 0.0f, 255.0f));
        return c;
    };
    pal::bg_obsidian = mul_a(palette.bg);
    pal::bg_sidebar = mul_a(palette.surface);
    pal::bg_card = mul_a(palette.card);
    pal::bg_card_hover = mul_a(shift(palette.card, 10, std::min<int>(255, palette.card.a + 10)));
    pal::bg_lift = mul_a(shift(palette.card, 16, std::min<int>(255, palette.card.a + 15)));
    pal::bg_input = mul_a(shift(palette.bg, -4, std::min<int>(255, palette.bg.a + 25)));
    pal::border_subtle = mul_a(palette.border);
    pal::accent = palette.accent;
    pal::accent_glow = palette.border_fade_end;
    pal::accent_cyan = palette.border_active;
    pal::text_primary = palette.text;
    pal::text_muted = palette.muted;
    pal::text_faint = shift(palette.muted, -24, palette.muted.a);
    pal::status_yes = palette.success;
    pal::status_danger = palette.danger;
    pal::overlay_dim = Rgba{0, 0, 0, static_cast<uint8_t>(std::clamp(palette.dim_alpha * 255.0f, 0.0f, 255.0f))};
}

Rgba ThemeConfig::module_accent(std::string_view id) const {
    for (const auto& ov : palette.module_accents) {
        if (ov.id == id) return ov.accent;
    }
    return palette.accent;
}

WidgetStyleKind ThemeConfig::module_widget_style(std::string_view id) const {
    for (const auto& ov : widgets.overrides) {
        if (ov.id == id) return ov.style;
    }
    return widgets.default_style;
}

std::string ThemeConfig::to_json() const {
    return std::format(
        "{{\n"
        "  \"name\": \"{}\",\n"
        "  \"palette\": {{\n"
        "    \"bg\": \"{}\", \"surface\": \"{}\", \"card\": \"{}\", \"border\": \"{}\",\n"
        "    \"borderActive\": \"{}\", \"borderFadeEnd\": \"{}\", \"accent\": \"{}\",\n"
        "    \"text\": \"{}\", \"muted\": \"{}\", \"success\": \"{}\", \"danger\": \"{}\",\n"
        "    \"toggleOn\": \"{}\", \"toggleOnDot\": \"{}\", \"toggleOff\": \"{}\",\n"
        "    \"grid\": \"{}\", \"cornerTick\": \"{}\", \"globalAlpha\": {:.2f}, \"dimAlpha\": {:.2f}\n"
        "  }},\n"
        "  \"style\": {{\n"
        "    \"radius\": {:.1f}, \"borderWidth\": {:.1f}, \"borderStyle\": \"{}\",\n"
        "    \"shadow\": {}, \"glow\": {}, \"spacing\": {:.1f}, \"density\": {:.2f},\n"
        "    \"scale\": {:.2f}, \"font\": {}, \"menuFont\": \"{}\", \"uppercase\": {}, \"mono\": {}\n"
        "  }},\n"
        "  \"contextMenu\": {{\n"
        "    \"ctxRadius\": {:.1f}, \"ctxBorder\": \"{}\", \"ctxShadow\": {},\n"
        "    \"ctxItemHeight\": {:.1f}, \"ctxAccentHover\": {}, \"ctxSeparators\": {},\n"
        "    \"ctxWidth\": {:.1f}, \"ctxIconAlign\": {}\n"
        "  }},\n"
        "  \"layout\": \"{}\",\n"
        "  \"background\": {{ \"mode\": \"{}\", \"grid\": {}, \"vignette\": {}, \"scanlines\": {}, \"particles\": {}, \"animated\": {} }},\n"
        "  \"widgets\": {{ \"style\": \"{}\", \"scale\": {:.2f} }},\n"
        "  \"behavior\": {{ \"guiKey\": \"{}\", \"animSpeed\": {:.1f}, \"sounds\": {}, \"compact\": {}, \"clickThrough\": {}, \"escToCards\": {}, \"railRight\": {}, \"resizeCorners\": {}, \"notifStyle\": {}, \"notifDuration\": {:.2f}, \"notifShowBar\": {}, \"notifShowPip\": {} }},\n"
        "  \"assets\": {{ \"iconPack\": \"{}\", \"backgroundImage\": \"{}\", \"logoImage\": \"{}\", \"customFont\": \"{}\" }}\n"
        "}}\n",
        json_escape(name),
        rgba_hex(palette.bg), rgba_hex(palette.surface), rgba_hex(palette.card), rgba_hex(palette.border),
        rgba_hex(palette.border_active), rgba_hex(palette.border_fade_end), rgba_hex(palette.accent),
        rgba_hex(palette.text), rgba_hex(palette.muted), rgba_hex(palette.success), rgba_hex(palette.danger),
        rgba_hex(palette.toggle_on), rgba_hex(palette.toggle_on_dot), rgba_hex(palette.toggle_off),
        rgba_hex(palette.grid), rgba_hex(palette.corner_tick), palette.global_alpha, palette.dim_alpha,
        style.radius, style.border_width, border_style_name(style.border_style),
        style.shadow ? "true" : "false", style.glow ? "true" : "false", style.spacing, style.density,
        style.scale, style.font, json_escape(style.menu_font_name), style.uppercase ? "true" : "false", style.mono ? "true" : "false",
        context_menu.radius, context_border_name(context_menu.border_style),
        context_menu.shadow ? "true" : "false", context_menu.item_height,
        context_menu.accent_on_hover ? "true" : "false", context_menu.separators ? "true" : "false",
        context_menu.width, context_menu.icon_align,
        layout_mode_name(layout),
        bg_fx_name(background.mode), background.grid ? "true" : "false", background.vignette ? "true" : "false",
        background.scanlines ? "true" : "false", background.particles ? "true" : "false", background.animated ? "true" : "false",
        widget_style_name(widgets.default_style), widgets.scale,
        json_escape(behavior.gui_key), behavior.anim_speed, behavior.sounds ? "true" : "false",
        behavior.compact ? "true" : "false", behavior.click_through ? "true" : "false",
        behavior.esc_to_cards ? "true" : "false", behavior.rail_right ? "true" : "false",
        behavior.resize_corners ? "true" : "false",
        behavior.notif_style, behavior.notif_duration,
        behavior.notif_show_bar ? "true" : "false", behavior.notif_show_pip ? "true" : "false",
        json_escape(assets.icon_pack), json_escape(assets.background_image),
        json_escape(assets.logo_image), json_escape(assets.custom_font));
}

bool ThemeConfig::from_json(std::string_view j) {
    if (j.find('{') == std::string_view::npos) return false;
    if (auto s = extract_json_str(j, "name")) name = *s;
    auto rd_col = [&](std::string_view k, Rgba& dst) {
        if (auto s = extract_json_str(j, k)) parse_hex_rgba(*s, dst);
    };
    rd_col("bg", palette.bg);
    rd_col("surface", palette.surface);
    rd_col("card", palette.card);
    rd_col("border", palette.border);
    rd_col("borderActive", palette.border_active);
    rd_col("borderFadeEnd", palette.border_fade_end);
    rd_col("accent", palette.accent);
    rd_col("text", palette.text);
    rd_col("muted", palette.muted);
    rd_col("success", palette.success);
    rd_col("danger", palette.danger);
    rd_col("toggleOn", palette.toggle_on);
    rd_col("toggleOnDot", palette.toggle_on_dot);
    rd_col("toggleOff", palette.toggle_off);
    rd_col("grid", palette.grid);
    rd_col("cornerTick", palette.corner_tick);
    if (auto v = extract_json_num(j, "globalAlpha")) palette.global_alpha = std::clamp(*v, 0.2f, 1.0f);
    if (auto v = extract_json_num(j, "dimAlpha")) palette.dim_alpha = std::clamp(*v, 0.0f, 0.85f);
    if (auto v = extract_json_num(j, "radius")) style.radius = std::clamp(*v, 0.0f, 14.0f);
    if (auto v = extract_json_num(j, "borderWidth")) style.border_width = std::clamp(*v, 0.5f, 3.0f);
    if (auto v = extract_json_num(j, "spacing")) style.spacing = std::clamp(*v, 2.0f, 16.0f);
    if (auto v = extract_json_num(j, "density")) style.density = std::clamp(*v, 0.7f, 1.4f);
    if (auto v = extract_json_num(j, "scale")) style.scale = std::clamp(*v, 0.7f, 1.4f);
    if (auto v = extract_json_num(j, "font")) style.font = std::clamp(static_cast<int>(*v), 0, 3);
    if (auto s = extract_json_str(j, "menuFont")) style.menu_font_name = *s;
    if (auto b = extract_json_bool(j, "shadow")) style.shadow = *b;
    if (auto b = extract_json_bool(j, "glow")) style.glow = *b;
    if (auto b = extract_json_bool(j, "uppercase")) style.uppercase = *b;
    if (auto b = extract_json_bool(j, "mono")) style.mono = *b;
    if (auto s = extract_json_str(j, "borderStyle")) {
        if (*s == "double") style.border_style = BorderStyle::Double;
        else if (*s == "neon") style.border_style = BorderStyle::Neon;
        else if (*s == "dashed") style.border_style = BorderStyle::Dashed;
        else style.border_style = BorderStyle::Hairline;
    }
    if (auto v = extract_json_num(j, "ctxRadius")) context_menu.radius = std::clamp(*v, 0.0f, 12.0f);
    if (auto s = extract_json_str(j, "ctxBorder")) {
        if (*s == "rounded") context_menu.border_style = ContextBorderStyle::Rounded;
        else if (*s == "soft-fill") context_menu.border_style = ContextBorderStyle::SoftFill;
        else context_menu.border_style = ContextBorderStyle::Hairline;
    }
    if (auto b = extract_json_bool(j, "ctxShadow")) context_menu.shadow = *b;
    if (auto v = extract_json_num(j, "ctxItemHeight")) context_menu.item_height = std::clamp(*v, 14.0f, 26.0f);
    if (auto b = extract_json_bool(j, "ctxAccentHover")) context_menu.accent_on_hover = *b;
    if (auto b = extract_json_bool(j, "ctxSeparators")) context_menu.separators = *b;
    if (auto v = extract_json_num(j, "ctxWidth")) context_menu.width = std::clamp(*v, 96.0f, 180.0f);
    if (auto v = extract_json_num(j, "ctxIconAlign")) context_menu.icon_align = std::clamp(static_cast<int>(*v), 0, 2);
    if (auto s = extract_json_str(j, "layout")) {
        layout = (*s == "sculpt") ? LayoutMode::Sculpt : LayoutMode::Cards;
    }
    if (auto s = extract_json_str(j, "mode")) {
        if (*s == "solid") background.mode = BackgroundFxMode::Solid;
        else if (*s == "gradient") background.mode = BackgroundFxMode::Gradient;
        else if (*s == "image") background.mode = BackgroundFxMode::Image;
        else if (*s == "particles") background.mode = BackgroundFxMode::Particles;
        else if (*s == "scanlines") background.mode = BackgroundFxMode::Scanlines;
        else if (*s == "vignette") background.mode = BackgroundFxMode::Vignette;
        else if (*s == "animated") background.mode = BackgroundFxMode::Animated;
        else background.mode = BackgroundFxMode::Grid;
    }
    if (auto b = extract_json_bool(j, "grid")) background.grid = *b;
    if (auto b = extract_json_bool(j, "vignette")) background.vignette = *b;
    if (auto b = extract_json_bool(j, "scanlines")) background.scanlines = *b;
    if (auto b = extract_json_bool(j, "particles")) background.particles = *b;
    if (auto b = extract_json_bool(j, "animated")) background.animated = *b;
    if (auto s = extract_json_str(j, "style")) {
        if (*s == "pill") widgets.default_style = WidgetStyleKind::Pill;
        else if (*s == "bare") widgets.default_style = WidgetStyleKind::Bare;
        else if (*s == "icon") widgets.default_style = WidgetStyleKind::Icon;
        else if (*s == "bar") widgets.default_style = WidgetStyleKind::Bar;
        else if (*s == "graph") widgets.default_style = WidgetStyleKind::Graph;
        else if (*s == "ring") widgets.default_style = WidgetStyleKind::Ring;
        else widgets.default_style = WidgetStyleKind::Hairline;
    }
    if (auto s = extract_json_str(j, "guiKey")) behavior.gui_key = *s;
    if (auto v = extract_json_num(j, "animSpeed")) behavior.anim_speed = std::clamp(*v, 4.0f, 30.0f);
    if (auto b = extract_json_bool(j, "sounds")) behavior.sounds = *b;
    if (auto b = extract_json_bool(j, "compact")) behavior.compact = *b;
    if (auto b = extract_json_bool(j, "clickThrough")) behavior.click_through = *b;
    if (auto b = extract_json_bool(j, "escToCards")) behavior.esc_to_cards = *b;
    if (auto b = extract_json_bool(j, "railRight")) behavior.rail_right = *b;
    if (auto b = extract_json_bool(j, "resizeCorners")) behavior.resize_corners = *b;
    if (auto v = extract_json_num(j, "notifStyle")) behavior.notif_style = std::clamp(static_cast<int>(*v), 0, 2);
    if (auto v = extract_json_num(j, "notifDuration")) behavior.notif_duration = std::clamp(*v, 1.5f, 6.0f);
    if (auto b = extract_json_bool(j, "notifShowBar")) behavior.notif_show_bar = *b;
    if (auto b = extract_json_bool(j, "notifShowPip")) behavior.notif_show_pip = *b;
    if (auto s = extract_json_str(j, "iconPack")) assets.icon_pack = *s;
    if (auto s = extract_json_str(j, "backgroundImage")) assets.background_image = *s;
    if (auto s = extract_json_str(j, "logoImage")) assets.logo_image = *s;
    if (auto s = extract_json_str(j, "customFont")) assets.custom_font = *s;
    return true;
}

const std::vector<ThemePresetEntry>& theme_presets() {
    static const std::vector<ThemePresetEntry> kList = [] {
        std::vector<ThemePresetEntry> v;

        // 1. Perlex Mono (Default)
        v.push_back({"Perlex Mono", make_default_theme()});

        // 2. Quiet Dusk Violet
        {
            ThemeConfig t = make_default_theme();
            t.name = "Quiet Dusk Violet";
            t.palette.bg = {18, 16, 23, 199};
            t.palette.surface = {25, 22, 33, 235};
            t.palette.card = {33, 29, 43, 240};
            t.palette.border = {51, 45, 66, 255};
            t.palette.border_active = {91, 75, 120, 255};
            t.palette.border_fade_end = {142, 123, 179, 255};
            t.palette.accent = {142, 123, 179, 255};
            t.palette.text = {223, 216, 232, 255};
            t.palette.muted = {123, 114, 140, 255};
            t.palette.toggle_on = {58, 49, 78, 255};
            t.palette.toggle_on_dot = {165, 148, 199, 255};
            t.palette.toggle_off = {38, 33, 51, 255};
            t.palette.corner_tick = {165, 148, 199, 89};
            v.push_back({"Quiet Dusk Violet", t});
        }
        // 3. Signal Amber
        {
            ThemeConfig t = make_default_theme();
            t.name = "Signal Amber";
            t.palette.bg = {17, 18, 20, 245};
            t.palette.surface = {22, 24, 27, 248};
            t.palette.card = {24, 26, 29, 245};
            t.palette.border = {46, 50, 56, 255};
            t.palette.border_active = {217, 136, 6, 255};
            t.palette.border_fade_end = {245, 158, 11, 255};
            t.palette.accent = {245, 158, 11, 255};
            t.palette.text = {242, 240, 235, 255};
            t.palette.muted = {168, 166, 160, 255};
            t.palette.toggle_on = {74, 52, 16, 255};
            t.palette.toggle_on_dot = {245, 158, 11, 255};
            t.palette.corner_tick = {245, 158, 11, 100};
            v.push_back({"Signal Amber", t});
        }
        // 4. Ice Blue
        {
            ThemeConfig t = make_default_theme();
            t.name = "Ice Blue";
            t.palette.bg = {12, 17, 24, 235};
            t.palette.surface = {16, 23, 33, 242};
            t.palette.card = {20, 28, 38, 245};
            t.palette.border = {38, 54, 74, 255};
            t.palette.border_active = {37, 148, 200, 255};
            t.palette.border_fade_end = {56, 189, 248, 255};
            t.palette.accent = {56, 189, 248, 255};
            t.palette.text = {236, 244, 250, 255};
            t.palette.muted = {138, 162, 184, 255};
            t.palette.toggle_on = {20, 56, 78, 255};
            t.palette.toggle_on_dot = {56, 189, 248, 255};
            t.palette.corner_tick = {56, 189, 248, 95};
            v.push_back({"Ice Blue", t});
        }
        // 5. Mint
        {
            ThemeConfig t = make_default_theme();
            t.name = "Mint";
            t.palette.bg = {13, 20, 18, 235};
            t.palette.surface = {16, 25, 22, 242};
            t.palette.card = {20, 30, 27, 245};
            t.palette.border = {36, 56, 48, 255};
            t.palette.border_active = {16, 145, 102, 255};
            t.palette.border_fade_end = {52, 211, 153, 255};
            t.palette.accent = {16, 185, 129, 255};
            t.palette.text = {235, 245, 240, 255};
            t.palette.muted = {132, 160, 148, 255};
            t.palette.toggle_on = {18, 58, 44, 255};
            t.palette.toggle_on_dot = {52, 211, 153, 255};
            t.palette.corner_tick = {52, 211, 153, 95};
            v.push_back({"Mint", t});
        }
        // 6. Crimson
        {
            ThemeConfig t = make_default_theme();
            t.name = "Crimson";
            t.palette.bg = {20, 14, 15, 235};
            t.palette.surface = {26, 18, 19, 242};
            t.palette.card = {30, 21, 23, 245};
            t.palette.border = {62, 38, 42, 255};
            t.palette.border_active = {185, 45, 45, 255};
            t.palette.border_fade_end = {239, 68, 68, 255};
            t.palette.accent = {239, 68, 68, 255};
            t.palette.text = {245, 238, 238, 255};
            t.palette.muted = {168, 134, 138, 255};
            t.palette.toggle_on = {74, 28, 30, 255};
            t.palette.toggle_on_dot = {239, 68, 68, 255};
            t.palette.corner_tick = {239, 68, 68, 95};
            v.push_back({"Crimson", t});
        }
        // 7. Monochrome
        {
            ThemeConfig t = make_default_theme();
            t.name = "Monochrome";
            t.palette.bg = {14, 14, 16, 235};
            t.palette.surface = {20, 20, 23, 242};
            t.palette.card = {24, 24, 27, 245};
            t.palette.border = {48, 48, 54, 255};
            t.palette.border_active = {160, 160, 170, 255};
            t.palette.border_fade_end = {228, 228, 231, 255};
            t.palette.accent = {228, 228, 231, 255};
            t.palette.text = {244, 244, 245, 255};
            t.palette.muted = {152, 152, 160, 255};
            t.palette.toggle_on = {64, 64, 72, 255};
            t.palette.toggle_on_dot = {244, 244, 245, 255};
            t.palette.corner_tick = {228, 228, 231, 80};
            v.push_back({"Monochrome", t});
        }

        return v;
    }();
    return kList;
}

bool apply_theme_preset(ThemeConfig& out, int idx) {
    const auto& list = theme_presets();
    if (idx < 0 || idx >= static_cast<int>(list.size()))
        return false;
    auto prev_layout = out.layout;
    out = list[idx].config;
    out.layout = prev_layout;
    out.apply_to_palette();
    return true;
}

} // namespace perlex
