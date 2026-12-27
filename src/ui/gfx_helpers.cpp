#include "perlex_plugin.hpp"
#include "perlex_atlas.hpp"

#include <cmath>
#include <format>

namespace perlex {

uint32_t PerlexPlugin::col32(Rgba c) const {
    uint8_t a = static_cast<uint8_t>(std::clamp(static_cast<float>(c.a) * ui_alpha_, 0.0f, 255.0f));
    return gfx::rgba8(c.r, c.g, c.b, a);
}

void PerlexPlugin::gfx_clip(float x, float y, float w, float h) {
    const float s = gfx_scale_;
    clip_x0_ = x * s;
    clip_y0_ = y * s;
    clip_x1_ = (x + w) * s;
    clip_y1_ = (y + h) * s;
    has_clip_ = true;
    dl_.batch(atlas_.id(), clip_x0_, clip_y0_, clip_x1_, clip_y1_);
}

void PerlexPlugin::gfx_unclip(float gw, float gh) {
    const float s = gfx_scale_;
    has_clip_ = false;
    clip_x0_ = 0.0f;
    clip_y0_ = 0.0f;
    clip_x1_ = gw * s;
    clip_y1_ = gh * s;
    dl_.batch(atlas_.id(), 0, 0, gw * s, gh * s);
}

void PerlexPlugin::gfx_rect(float x, float y, float w, float h, Rgba c) {
    const float s = gfx_scale_;
    const float u = 0.5f / perlex_atlas::kWidth;
    const float v = 0.5f / perlex_atlas::kHeight;
    dl_.rect(x * s, y * s, (x + w) * s, (y + h) * s, col32(c), u, v, u, v);
}

void PerlexPlugin::gfx_line(float x0, float y0, float x1, float y1, float thick, Rgba c) {
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float len = std::hypot(dx, dy);
    if (len < 0.001f)
        return;
    const float nx = (-dy / len) * (thick * 0.5f);
    const float ny = (dx / len) * (thick * 0.5f);
    const float s = gfx_scale_;
    const float u = 0.5f / perlex_atlas::kWidth;
    const float v = 0.5f / perlex_atlas::kHeight;
    const uint32_t col = col32(c);
    const uint32_t a = dl_.vertex((x0 + nx) * s, (y0 + ny) * s, u, v, col);
    const uint32_t b = dl_.vertex((x1 + nx) * s, (y1 + ny) * s, u, v, col);
    const uint32_t q = dl_.vertex((x1 - nx) * s, (y1 - ny) * s, u, v, col);
    const uint32_t d = dl_.vertex((x0 - nx) * s, (y0 - ny) * s, u, v, col);
    dl_.triangle(a, b, q).triangle(a, q, d);
}

void PerlexPlugin::gfx_rect_border(float x, float y, float w, float h, float thick, Rgba c) {
    gfx_rect(x, y, w, thick, c);
    gfx_rect(x, y + h - thick, w, thick, c);
    gfx_rect(x, y + thick, thick, std::max(0.0f, h - 2.0f * thick), c);
    gfx_rect(x + w - thick, y + thick, thick, std::max(0.0f, h - 2.0f * thick), c);
}

void PerlexPlugin::render_inspector_preview(float px, float py, float pw, float ph, const ModuleDef& m) {
    gfx_rounded_box(px, py, pw, ph, 6.0f, 1.0f, pal::border_subtle, pal::bg_input);

    gfx_clip(px + 3.0f, py + 3.0f, std::max(1.0f, pw - 6.0f), std::max(1.0f, ph - 6.0f));
    const float cx = px + pw * 0.5f;
    const float cy = py + ph * 0.5f;
    const std::string_view id = m.id;
    const int font_idx = module_font_id(id);

    auto draw_pbox = [&](float bx, float by, float bw, float bh, bool accent_strip) {
        if (setting_bool(id, "Show BG", false)) {
            gfx_rect(bx, by, bw, bh, resolve_hud_color(id, "BG Color", "BG Chroma", Rgba{14, 14, 18, 175}));
            if (accent_strip)
                gfx_rect(bx, by + 2.0f, 2.0f, std::max(2.0f, bh - 4.0f), pal::accent.with_alpha(200));
        }
        if (setting_bool(id, "Border", false)) {
            float bw_th = std::max(0.8f, setting_float(id, "Border Width", 1.0f));
            gfx_rect_border(bx, by, bw, bh, bw_th, resolve_hud_color(id, "Border Color", "Border Chroma", pal::border_subtle));
        }
    };

    auto draw_ptext = [&](float tx, float ty, std::string_view txt, float fsz, Rgba col, ui::Align align = ui::Align::Left) {
        if (setting_bool(id, "Shadow", true))
            gfx_text(tx + 0.7f, ty + 0.7f, txt, fsz, Rgba{0, 0, 0, static_cast<uint8_t>(col.a * 0.7f)}, align, font_idx);
        gfx_text(tx, ty, txt, fsz, col, align, font_idx);
    };

    if (id == "crosshair") {
        int style = setting_choice("crosshair", "Style", 0);
        float sz = std::clamp(setting_float("crosshair", "Size", 6.0f), 1.0f, 14.0f);
        float gap = std::clamp(setting_float("crosshair", "Gap", 2.0f), 0.0f, 8.0f);
        float th = std::clamp(setting_float("crosshair", "Thickness", 1.5f), 0.5f, 4.0f);
        bool outline = setting_bool("crosshair", "Outline", true);
        Rgba col = setting_color("crosshair", "Default Color", Rgba{250, 250, 250, 220});
        if (setting_bool("crosshair", "Default RGB", false))
            col = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, col.a);
        auto stroke = [&](float x0, float y0, float x1, float y1) {
            if (outline) gfx_line(x0, y0, x1, y1, th + 1.4f, Rgba{0, 0, 0, col.a});
            gfx_line(x0, y0, x1, y1, th, col);
        };
        if (style == 1) {
            float d = std::max(2.0f, th * 1.6f);
            if (outline) gfx_rect(cx - d * 0.5f - 1.0f, cy - d * 0.5f - 1.0f, d + 2.0f, d + 2.0f, Rgba{0, 0, 0, col.a});
            gfx_rect(cx - d * 0.5f, cy - d * 0.5f, d, d, col);
        } else if (style == 2) {
            float o = (gap + sz) * 0.707f, i = gap * 0.707f;
            stroke(cx - o, cy - o, cx - i, cy - i);
            stroke(cx + i, cy + i, cx + o, cy + o);
            stroke(cx - o, cy + o, cx - i, cy + i);
            stroke(cx + i, cy - i, cx + o, cy - o);
        } else if (style == 3) {
            float r = std::max(2.0f, gap + sz * 0.5f);
            constexpr int N = 14;
            for (int k = 0; k < N; ++k) {
                float a0 = (2.0f * 3.14159265f * k) / N;
                float a1 = (2.0f * 3.14159265f * (k + 1)) / N;
                stroke(cx + r * std::cos(a0), cy + r * std::sin(a0), cx + r * std::cos(a1), cy + r * std::sin(a1));
            }
        } else if (style == 4) {
            stroke(cx - gap - sz, cy, cx - gap, cy);
            stroke(cx + gap, cy, cx + gap + sz, cy);
            stroke(cx, cy + gap, cx, cy + gap + sz);
        } else {
            stroke(cx - gap - sz, cy, cx - gap, cy);
            stroke(cx + gap, cy, cx + gap + sz, cy);
            stroke(cx, cy - gap - sz, cx, cy - gap);
            stroke(cx, cy + gap, cx, cy + gap + sz);
        }
    } else if (id == "keystrokes") {
        const float sc = 0.54f;
        const float ksz = 20.0f * sc;
        const float gap = std::clamp(setting_float("keystrokes", "Key Spacing", 2.0f), 0.0f, 6.0f) * sc;
        const Rgba idle_bg = resolve_hud_color("keystrokes", "BG Color", "BG Chroma", pal::bg_card.with_alpha(185));
        const Rgba pressed_bg = setting_color("keystrokes", "Pressed Color", Rgba{228, 228, 231, 210});
        const Rgba tc_idle = resolve_hud_color("keystrokes", "Text Color", "Text Chroma", pal::text_primary);
        const Rgba tc_press = setting_color("keystrokes", "Pressed Text Color", Rgba{18, 18, 22, 255});
        const Rgba bc = resolve_hud_color("keystrokes", "Border Color", "Border Chroma", pal::border_subtle);
        bool show_m = setting_bool("keystrokes", "Show Mouse", true);
        bool show_sp = setting_bool("keystrokes", "Show Space", true);
        float tot_w = ksz * 3.0f + gap * 2.0f;
        float tot_h = (ksz + gap) * 2.0f + (show_m ? (13.0f * sc + gap) : 0.0f) + (show_sp ? 8.0f * sc : 0.0f);
        float x0 = cx - tot_w * 0.5f;
        float y0 = cy - tot_h * 0.5f;
        auto dkey = [&](float kx, float ky, float kw, float kh, std::string_view lb, bool act) {
            if (setting_bool("keystrokes", "Show BG", true))
                gfx_rect(kx, ky, kw, kh, act ? pressed_bg : idle_bg);
            if (setting_bool("keystrokes", "Border", true))
                gfx_rect_border(kx, ky, kw, kh, 0.7f, act ? pressed_bg.with_alpha(255) : bc);
            gfx_text(kx + kw * 0.5f, ky + (kh - 6.0f) * 0.5f, lb, 6.0f, act ? tc_press : tc_idle, ui::Align::Center, font_idx);
        };
        dkey(x0 + ksz + gap, y0, ksz, ksz, setting_text("keystrokes", "W Key", "W"), std::fmod(now_, 2.0) < 1.0);
        dkey(x0, y0 + ksz + gap, ksz, ksz, setting_text("keystrokes", "A Key", "A"), false);
        dkey(x0 + ksz + gap, y0 + ksz + gap, ksz, ksz, setting_text("keystrokes", "S Key", "S"), false);
        dkey(x0 + (ksz + gap) * 2.0f, y0 + ksz + gap, ksz, ksz, setting_text("keystrokes", "D Key", "D"), false);
        float rcy = y0 + (ksz + gap) * 2.0f;
        if (show_m) {
            float mw = (tot_w - gap) * 0.5f;
            dkey(x0, rcy, mw, 13.0f * sc, setting_text("keystrokes", "LMB Text", "LMB"), std::fmod(now_, 1.2) < 0.45);
            dkey(x0 + mw + gap, rcy, mw, 13.0f * sc, setting_text("keystrokes", "RMB Text", "RMB"), false);
            rcy += 13.0f * sc + gap;
        }
        if (show_sp) {
            float bw_sp = tot_w * std::clamp(setting_float("keystrokes", "Spacebar Width", 1.0f), 0.3f, 1.0f);
            dkey(x0 + (tot_w - bw_sp) * 0.5f, rcy, bw_sp, 8.0f * sc, "---", false);
        }
    } else if (id == "direction") {
        float dw = std::min(pw - 18.0f, setting_float("direction", "Width", 180.0f) * 0.85f);
        float dh = setting_bool("direction", "Show Degrees", true) ? 24.0f : 16.0f;
        float x0 = cx - dw * 0.5f, y0 = cy - dh * 0.5f;
        draw_pbox(x0, y0, dw, dh, false);
        float ppd = std::clamp(setting_float("direction", "Pixels Per Degree", 1.5f), 0.6f, 3.0f) * 0.7f;
        float nyaw = std::fmod(yaw_ + static_cast<float>(now_) * 18.0f, 360.0f);
        if (nyaw > 180.0f) nyaw -= 360.0f;
        struct T { float d; const char* l; bool card; };
        static const T ks[8] = {{0,"S",true},{45,"SW",false},{90,"W",true},{135,"NW",false},{-180,"N",true},{-135,"NE",false},{-90,"E",true},{-45,"SE",false}};
        Rgba cc = setting_color("direction", "Cardinal Text Color", Rgba{250, 250, 250, 255});
        Rgba oc = setting_color("direction", "Ordinal Text Color", Rgba{184, 184, 184, 255});
        for (const auto& t : ks) {
            if ((t.card && !setting_bool("direction", "Show Cardinal Letters", true)) ||
                (!t.card && !setting_bool("direction", "Show Ordinal Letters", true))) continue;
            float d = t.d - nyaw;
            while (d < -180.0f) d += 360.0f;
            while (d > 180.0f) d -= 360.0f;
            float sx = cx + d * ppd;
            if (sx > x0 + 6.0f && sx < x0 + dw - 6.0f)
                gfx_text(sx, y0 + 5.0f, t.l, t.card ? 7.5f : 6.0f, t.card ? cc : oc, ui::Align::Center);
        }
        gfx_line(cx, y0 + 1.0f, cx, y0 + 6.0f, 1.2f, pal::accent);
        if (setting_bool("direction", "Show Degrees", true))
            gfx_text(cx, y0 + 14.0f, std::format("{:.0f}", std::fmod(std::abs(nyaw), 360.0f)), 6.5f,
                     setting_color("direction", "Degrees Text Color", Rgba::white), ui::Align::Center);
    } else if (id == "potion_effects") {
        std::string l1 = setting_bool("potion_effects", "Show Effect Name", true)
            ? (setting_bool("potion_effects", "Use Roman Numerals", true) ? "Speed II 01:24" : "Speed 2 01:24")
            : "01:24";
        float bw = std::max(84.0f, gfx_text_width(l1, 7.5f) + 14.0f);
        draw_pbox(cx - bw * 0.5f, cy - 8.0f, bw, 16.0f, false);
        draw_ptext(cx, cy - 4.0f, l1, 7.5f, resolve_hud_color("potion_effects", "Text Color", "Text Chroma", pal::accent_cyan), ui::Align::Center);
    } else if (id == "item_counter") {
        std::string l1 = setting_bool("item_counter", "Tracker Feed Mode", true) ? "+16 Diamond" : "diamond_sword: 1";
        Rgba c = setting_bool("item_counter", "Tracker Feed Mode", true)
            ? setting_color("item_counter", "Pickup Color", Rgba{84, 255, 84, 255})
            : resolve_hud_color("item_counter", "Text Color", "Text Chroma", pal::text_primary);
        float bw = std::max(84.0f, gfx_text_width(l1, 7.5f) + 14.0f);
        draw_pbox(cx - bw * 0.5f, cy - 8.0f, bw, 16.0f, true);
        draw_ptext(cx, cy - 4.0f, l1, 7.5f, c, ui::Align::Center);
    } else if (id == "cps_graph" || id == "fps_graph") {
        float bw = 110.0f, bh = 22.0f;
        float bx = cx - bw * 0.5f, by = cy - bh * 0.5f;
        draw_pbox(bx, by, bw, bh, false);
        Rgba lc = (id == "cps_graph") ? pal::accent_cyan : pal::status_yes;
        for (int k = 1; k < 10; ++k) {
            float x0 = bx + 6.0f + (k - 1) * 10.5f, x1 = bx + 6.0f + k * 10.5f;
            float y0 = by + bh - 4.0f - (0.3f + 0.5f * std::sin(k * 0.9f)) * 12.0f;
            float y1 = by + bh - 4.0f - (0.3f + 0.5f * std::sin((k + 1) * 0.9f)) * 12.0f;
            gfx_line(x0, y0, x1, y1, 1.2f, lc);
        }
        draw_ptext(bx + 5.0f, by + 2.5f, id == "cps_graph" ? "CPS: 12" : "FPS: 144", 6.5f,
                   resolve_hud_color(id, "Text Color", "Text Chroma", pal::text_primary));
    } else if (id == "target_hud") {
        float bw = 112.0f, bh = 24.0f;
        float bx = cx - bw * 0.5f, by = cy - bh * 0.5f;
        draw_pbox(bx, by, bw, bh, false);
        draw_ptext(bx + 6.0f, by + 3.0f, "Player_01", 7.2f, resolve_hud_color("target_hud", "Text Color", "Text Chroma", pal::text_primary));
        if (setting_bool("target_hud", "Show HP Bar", true))
            gfx_rect(bx + 6.0f, by + bh - 5.0f, (bw - 12.0f) * 0.72f, 2.5f, setting_color("target_hud", "Bar Color", pal::status_yes));
    } else if (id == "armor_status" || id == "inventory_hud") {
        float bw = (id == "inventory_hud") ? 90.0f : 76.0f, bh = 22.0f;
        float bx = cx - bw * 0.5f, by = cy - bh * 0.5f;
        draw_pbox(bx, by, bw, bh, false);
        draw_ptext(cx, cy - 3.5f, id == "inventory_hud" ? "3x9 Inventory Grid" : "Armor Status", 7.0f,
                   resolve_hud_color(id, "Text Color", "Text Chroma", pal::text_primary), ui::Align::Center);
    } else if (id == "break_progress") {
        if (setting_bool("break_progress", "Progress Bar", true)) {
            float bw = 110.0f, bh = 16.0f;
            float bx = cx - bw * 0.5f, by = cy - bh * 0.5f;
            draw_pbox(bx, by, bw, bh, false);
            Rgba bc = resolve_hud_color("break_progress", "Bar Color", "Bar Chroma", Rgba{52, 211, 153, 255});
            float frac = 0.5f + 0.5f * std::sin(static_cast<float>(now_) * 2.0f);
            gfx_rect(bx + 3.0f, by + 3.0f, (bw - 6.0f) * frac, bh - 6.0f, bc);
        } else {
            std::string t = replace_tok(setting_text("break_progress", "Text", "{value}%"), "{value}", "64");
            float bw = std::max(56.0f, gfx_text_width(t, 8.0f) + 14.0f);
            draw_pbox(cx - bw * 0.5f, cy - 9.0f, bw, 18.0f, true);
            draw_ptext(cx, cy - 4.0f, t, 8.0f, resolve_hud_color("break_progress", "Text Color", "Text Chroma", pal::text_primary), ui::Align::Center);
        }
    } else if (id == "mouse_strokes") {
        float bw = 40.0f, bh = 40.0f;
        float bx = cx - bw * 0.5f, by = cy - bh * 0.5f;
        draw_pbox(bx, by, bw, bh, false);
        float ox = std::sin(static_cast<float>(now_) * 2.5f) * 11.0f;
        float oy = std::cos(static_cast<float>(now_) * 3.1f) * 9.0f;
        gfx_line(cx, cy, cx + ox, cy + oy, 1.2f, setting_color("mouse_strokes", "Trail Color", Rgba{56, 189, 248, 220}));
        gfx_rect(cx + ox - 2.0f, cy + oy - 2.0f, 4.0f, 4.0f, setting_color("mouse_strokes", "Cursor Color", Rgba::white));
    } else if (id == "subtitles") {
        float bw = 120.0f, bh = 22.0f;
        draw_pbox(cx - bw * 0.5f, cy - bh * 0.5f, bw, bh, false);
        draw_ptext(cx, cy - 4.0f, "> Footsteps", 7.2f, resolve_hud_color("subtitles", "Text Color", "Text Chroma", pal::text_primary), ui::Align::Center);
    } else {
        // Text HUD modules: FPS, CPS, Ping, Coords, Clock, Stopwatch, Reach, Combo, Arrow, Speedometer, Server IP, Biome, Jump Reset, Toggle Sprint/Sneak, WAILA, Entity, XP, Height Limit, Saturation, Totem, Pot, Pitch, Session Stats, Pack Display, TNT Timer, Hit Ping, Opp Reach
        std::string txt;
        if (id == "jump_reset") {
            txt = "Jump Reset: Perfect!";
        } else if (id == "arrow_counter") {
            txt = setting_bool("arrow_counter", "Show Label", true)
                ? replace_tok(setting_text("arrow_counter", "Format", "Arrows: {value}"), "{value}", "64")
                : "64";
        } else if (id == "waila") {
            std::string bn = setting_bool("waila", "Advanced Mode", false) ? "minecraft:grass_block" : "Grass Block";
            txt = replace_tok(setting_text("waila", "Text", "{value}"), "{value}", bn);
        } else if (id == "totem_counter") {
            txt = replace_tok(setting_text("totem_counter", "Text", "Totems: {value}"), "{value}", "3");
        } else if (id == "saturation_hud") {
            txt = std::format("Food: 20 | Sat: 14.4");
        } else if (id == "height_limit") {
            txt = std::format("Limit: {}m ({:.0f}Y)", static_cast<int>(setting_float("height_limit", "Ceiling Y", 320.0f)), 12.0f);
        } else if (id == "pitch_display") {
            txt = replace_tok(setting_text("pitch_display", "Text", "Pitch: {value}"), "{value}", "-14.2");
        } else if (id == "session_stats") {
            txt = "04:12 | 428m | 32 Jumps";
        } else if (id == "pack_display") {
            txt = cached_packs_.empty() ? "Default Resource Pack" : cached_packs_.front().name;
        } else if (id == "tnt_timer") {
            txt = replace_tok(setting_text("tnt_timer", "Format", "{time}s"), "{time}", "2.45");
        } else if (id == "toggle_sprint") {
            std::string st = setting_text("toggle_sprint", "Sprint Text", "Sprinting");
            std::string ss = setting_text("toggle_sprint", "Toggle On", "Toggled");
            txt = replace_tok(replace_tok(setting_text("toggle_sprint", "Format", "{state} ({status})"), "{state}", st), "{status}", ss);
        } else if (id == "toggle_sneak") {
            std::string st = setting_text("toggle_sneak", "Sneak Text", "Sneaking");
            std::string ss = setting_text("toggle_sneak", "Toggle On", "Toggled");
            txt = replace_tok(replace_tok(setting_text("toggle_sneak", "Format", "{state} ({status})"), "{state}", st), "{status}", ss);
        } else if (id == "ping") {
            float pval = (ping_ms_ >= 0.0f) ? ping_ms_ : 32.0f;
            if (setting_bool("ping", "Spoof Ping", false))
                pval *= std::clamp(setting_float("ping", "Spoofer", 1.0f), 1.0f, 10.0f);
            txt = replace_tok(setting_text("ping", "Format", "Ping: {value}ms"), "{value}", std::format("{:.0f}", pval));
        } else if (id == "server_ip") {
            std::string a = server_addr_.empty() ? "play.hive.gg:19132" : server_addr_;
            if (!setting_bool("server_ip", "Show Port", false)) {
                auto p = a.rfind(':');
                if (p != std::string::npos) a = a.substr(0, p);
            }
            txt = replace_tok(setting_text("server_ip", "Format", "IP: {value}"), "{value}", a);
        } else {
            txt = format_batch1_label(id);
        }
        if (txt.find('\n') != std::string::npos)
            txt = replace_tok(std::move(txt), "\n", " ");
        float fsz = 8.0f;
        float pad_x = std::clamp(setting_float(id, "Padding", 6.0f), 2.0f, 12.0f);
        float bw = std::min(pw - 14.0f, std::max(54.0f, gfx_text_width(txt, fsz) + pad_x * 2.0f + 4.0f));
        float bh = 18.0f;
        float bx = cx - bw * 0.5f, by = cy - bh * 0.5f;
        draw_pbox(bx, by, bw, bh, true);
        Rgba tc = resolve_hud_color(id, "Text Color", "Text Chroma", pal::text_primary);
        if (id == "stopwatch") {
            tc = sw_running_ ? setting_color("stopwatch", "Running Color", pal::status_yes)
                             : (sw_elapsed_ > 0.0 ? setting_color("stopwatch", "Paused Color", pal::status_warn)
                                                  : setting_color("stopwatch", "Default Color", tc));
        } else if (id == "ping" && setting_bool("ping", "Color By Ping", true)) {
            float pval = (ping_ms_ >= 0.0f) ? ping_ms_ : 32.0f;
            tc = (pval < 80.0f) ? pal::status_yes : (pval < 160.0f ? pal::status_warn : pal::status_danger);
        } else if (id == "saturation_hud") {
            tc = setting_color("saturation_hud", "Saturation Color", Rgba{251, 191, 36, 255});
        }
        draw_ptext(cx, by + (bh - fsz) * 0.5f, gfx_truncate(txt, bw - 8.0f, fsz), fsz, tc, ui::Align::Center);
    }
}

void PerlexPlugin::gfx_grad_quad(float x, float y, float w, float h, Rgba tl, Rgba tr, Rgba br, Rgba bl) {
    const float s = gfx_scale_;
    const float u = 0.5f / perlex_atlas::kWidth;
    const float v = 0.5f / perlex_atlas::kHeight;
    const uint32_t a = dl_.vertex(x * s, y * s, u, v, col32(tl));
    const uint32_t b = dl_.vertex((x + w) * s, y * s, u, v, col32(tr));
    const uint32_t c = dl_.vertex((x + w) * s, (y + h) * s, u, v, col32(br));
    const uint32_t d = dl_.vertex(x * s, (y + h) * s, u, v, col32(bl));
    dl_.triangle(a, b, c).triangle(a, c, d);
}

void PerlexPlugin::gfx_rounded_rect(float x, float y, float w, float h, float r, Rgba c) {
    r = std::min(r, std::min(w, h) * 0.5f);
    if (r <= 0.5f) {
        gfx_rect(x, y, w, h, c);
        return;
    }
    const float s = gfx_scale_;
    const uint32_t col = col32(c);
    const float u0 = 4.0f / perlex_atlas::kWidth;
    const float v0 = 0.0f / perlex_atlas::kHeight;
    const float u1 = 68.0f / perlex_atlas::kWidth;
    const float v1 = 64.0f / perlex_atlas::kHeight;
    // 4 corners (quarter-disc at (4,0..68,64) is top-left)
    dl_.rect(x * s, y * s, (x + r) * s, (y + r) * s, col, u0, v0, u1, v1);
    dl_.rect((x + w - r) * s, y * s, (x + w) * s, (y + r) * s, col, u1, v0, u0, v1);
    dl_.rect(x * s, (y + h - r) * s, (x + r) * s, (y + h) * s, col, u0, v1, u1, v0);
    dl_.rect((x + w - r) * s, (y + h - r) * s, (x + w) * s, (y + h) * s, col, u1, v1, u0, v0);
    // 3 inner rectangles
    gfx_rect(x + r, y, w - 2.0f * r, r, c);
    gfx_rect(x, y + r, w, h - 2.0f * r, c);
    gfx_rect(x + r, y + h - r, w - 2.0f * r, r, c);
}

void PerlexPlugin::gfx_rounded_box(float x, float y, float w, float h, float r, float thick, Rgba border, Rgba fill) {
    r = std::min(r, std::min(w, h) * 0.5f);
    if (thick <= 0.0f) {
        gfx_rounded_rect(x, y, w, h, r, fill);
        return;
    }
    const float ir = std::max(0.0f, r - thick);
    if (fill.a > 0) {
        gfx_rounded_rect(x + thick, y + thick, std::max(0.0f, w - 2.0f * thick), std::max(0.0f, h - 2.0f * thick), ir, fill);
    }
    if (border.a == 0)
        return;
    if (r <= 0.5f) {
        gfx_rect(x, y, w, thick, border);
        gfx_rect(x, y + h - thick, w, thick, border);
        gfx_rect(x, y + thick, thick, std::max(0.0f, h - 2.0f * thick), border);
        gfx_rect(x + w - thick, y + thick, thick, std::max(0.0f, h - 2.0f * thick), border);
        return;
    }
    // Straight edge strips between rounded corners
    gfx_rect(x + r, y, std::max(0.0f, w - 2.0f * r), thick, border);
    gfx_rect(x + r, y + h - thick, std::max(0.0f, w - 2.0f * r), thick, border);
    gfx_rect(x, y + r, thick, std::max(0.0f, h - 2.0f * r), border);
    gfx_rect(x + w - thick, y + r, thick, std::max(0.0f, h - 2.0f * r), border);

    // Smooth 8-segment rounded corner arcs (no overlap with translucent fill)
    const float s = gfx_scale_;
    const uint32_t col = col32(border);
    const float u = 0.5f / perlex_atlas::kWidth;
    const float v = 0.5f / perlex_atlas::kHeight;
    constexpr int kSegs = 8;
    constexpr float kHalfPi = 1.57079632679f;
    const float cx_arr[4] = {x + r, x + w - r, x + w - r, x + r};
    const float cy_arr[4] = {y + r, y + r, y + h - r, y + h - r};
    const float a0_arr[4] = {kHalfPi * 2.0f, kHalfPi * 3.0f, 0.0f, kHalfPi};
    for (int corner = 0; corner < 4; ++corner) {
        const float cx = cx_arr[corner];
        const float cy = cy_arr[corner];
        const float a0 = a0_arr[corner];
        for (int i = 0; i < kSegs; ++i) {
            const float t0 = a0 + (static_cast<float>(i) / kSegs) * kHalfPi;
            const float t1 = a0 + (static_cast<float>(i + 1) / kSegs) * kHalfPi;
            const float c0 = std::cos(t0), s0 = std::sin(t0);
            const float c1 = std::cos(t1), s1 = std::sin(t1);
            const uint32_t o0 = dl_.vertex((cx + r * c0) * s, (cy + r * s0) * s, u, v, col);
            const uint32_t o1 = dl_.vertex((cx + r * c1) * s, (cy + r * s1) * s, u, v, col);
            const uint32_t i0 = dl_.vertex((cx + ir * c0) * s, (cy + ir * s0) * s, u, v, col);
            const uint32_t i1 = dl_.vertex((cx + ir * c1) * s, (cy + ir * s1) * s, u, v, col);
            dl_.triangle(o0, o1, i1).triangle(o0, i1, i0);
        }
    }
}

float PerlexPlugin::gfx_text_width(std::string_view text, float px_size, int font_idx) const {
    if (font_idx >= 100) {
        size_t bidx = static_cast<size_t>(font_idx - 100);
        if (bidx < baked_fonts_.size() && baked_fonts_[bidx].pixel_height > 0.0f) {
            const auto& bf = baked_fonts_[bidx];
            const float sc = px_size / bf.pixel_height;
            float w = 0.0f;
            for (unsigned char ch : text) {
                if (ch < 32 || ch > 126) ch = '?';
                w += bf.glyphs[ch - 32].adv * sc;
            }
            return w;
        }
        font_idx = 0;
    }
    const float sc = px_size / 18.0f;
    float w = 0.0f;
    for (unsigned char ch : text) {
        if (ch < 32 || ch > 126) ch = '?';
        float adv = perlex_atlas::kGlyphs[ch - 32].adv;
        if (font_idx == 1) adv = 11.2f;
        else if (font_idx == 2) adv = 10.4f;
        else if (font_idx == 3) adv = (ch == ' ') ? 6.0f : std::max(adv, 11.6f);
        w += adv * sc;
    }
    return w;
}

std::string PerlexPlugin::gfx_truncate(std::string_view text, float max_w, float px_size, int font_idx) const {
    if (gfx_text_width(text, px_size, font_idx) <= max_w)
        return std::string(text);
    float ell_w = gfx_text_width("...", px_size, font_idx);
    float avail = std::max(0.0f, max_w - ell_w);
    size_t len = text.size();
    while (len > 0 && gfx_text_width(text.substr(0, len), px_size, font_idx) > avail)
        --len;
    return std::string(text.substr(0, len)) + "...";
}

float PerlexPlugin::gfx_wrap_text(float x, float y, std::string_view text, float max_w, float px_size, Rgba c, float line_h) {
    const int mf = active_menu_font_id();
    size_t pos = 0;
    float cy = y;
    while (pos < text.size()) {
        while (pos < text.size() && text[pos] == ' ')
            ++pos;
        if (pos >= text.size())
            break;
        size_t end = pos;
        size_t last_space = std::string_view::npos;
        while (end < text.size()) {
            if (text[end] == ' ')
                last_space = end;
            if (gfx_text_width(text.substr(pos, end - pos + 1), px_size, mf) > max_w)
                break;
            ++end;
        }
        if (end < text.size() && last_space != std::string_view::npos && last_space > pos)
            end = last_space;
        else if (end == pos)
            ++end;
        gfx_text(x, cy, text.substr(pos, end - pos), px_size, c, ui::Align::Left, mf);
        cy += line_h;
        pos = end;
    }
    return cy - y;
}

void PerlexPlugin::gfx_text(float x, float y, std::string_view text, float px_size, Rgba c, ui::Align align, int font_idx) {
    const float s = gfx_scale_;
    float cx = x;
    if (align == ui::Align::Center)
        cx -= gfx_text_width(text, px_size, font_idx) * 0.5f;
    else if (align == ui::Align::Right)
        cx -= gfx_text_width(text, px_size, font_idx);
    const uint32_t col = col32(c);

    if (font_idx >= 100) {
        size_t bidx = static_cast<size_t>(font_idx - 100);
        if (bidx < baked_fonts_.size() && baked_fonts_[bidx].pixel_height > 0.0f) {
            const auto& bf = baked_fonts_[bidx];
            const float sc = px_size / bf.pixel_height;
            float base_x = cx;
            float bx0 = has_clip_ ? clip_x0_ : 0.0f;
            float by0 = has_clip_ ? clip_y0_ : 0.0f;
            float bx1 = has_clip_ ? clip_x1_ : last_gw_ * s;
            float by1 = has_clip_ ? clip_y1_ : last_gh_ * s;
            dl_.batch(bf.tex.id(), bx0, by0, bx1, by1);
            for (unsigned char ch : text) {
                if (ch < 32 || ch > 126) ch = '?';
                const auto& g = bf.glyphs[ch - 32];
                if (ch != ' ' && g.w > 0.0f && g.h > 0.0f) {
                    float gx0 = (base_x + g.xoff * sc) * s;
                    float gy0 = (y + g.yoff * sc) * s;
                    float gx1 = gx0 + g.w * sc * s;
                    float gy1 = gy0 + g.h * sc * s;
                    dl_.rect(gx0, gy0, gx1, gy1, col, g.x0, g.y0, g.x1, g.y1);
                }
                base_x += g.adv * sc;
            }
            dl_.batch(atlas_.id(), bx0, by0, bx1, by1);
            return;
        }
    }

    const float sc = px_size / 18.0f;
    for (unsigned char ch : text) {
        if (ch < 32 || ch > 126) ch = '?';
        const auto& g = perlex_atlas::kGlyphs[ch - 32];
        float adv = g.adv;
        if (font_idx == 1) adv = 11.2f;
        else if (font_idx == 2) adv = 10.4f;
        else if (font_idx == 3) adv = (ch == ' ') ? 6.0f : std::max(adv, 11.6f);
        if (ch != ' ') {
            float gw = g.w * ((font_idx == 3) ? 1.05f : 1.0f);
            float gh = g.h * ((font_idx == 2) ? 1.04f : ((font_idx == 3) ? 0.96f : 1.0f));
            float off_x = (font_idx == 1 || font_idx == 2) ? std::max(0.0f, (adv - g.w) * 0.4f) : g.xoff;
            float x0 = (cx + off_x * sc) * s;
            float y0 = y * s;
            float x1 = x0 + (gw * sc) * s;
            float y1 = y0 + (gh * sc) * s;
            dl_.rect(x0, y0, x1, y1, col,
                     static_cast<float>(g.x) / perlex_atlas::kWidth,
                     static_cast<float>(g.y) / perlex_atlas::kHeight,
                     static_cast<float>(g.x + g.w) / perlex_atlas::kWidth,
                     static_cast<float>(g.y + g.h) / perlex_atlas::kHeight);
        }
        cx += adv * sc;
    }
}

void PerlexPlugin::render_slider_knob(float x, float y, float w, float h, float frac, Rgba track_col, Rgba fill_col, Rgba knob_col) {
    float f = std::clamp(frac, 0.0f, 1.0f);
    float track_h = std::min(h, 4.0f);
    float track_y = y + (h - track_h) * 0.5f;
    gfx_rounded_rect(x, track_y, w, track_h, track_h * 0.5f, track_col);
    float fill_w = w * f;
    if (fill_w > 1.0f)
        gfx_rounded_rect(x, track_y, fill_w, track_h, track_h * 0.5f, fill_col);
    float knob_d = std::clamp(h + 4.5f, 7.5f, 11.0f);
    float kx = std::clamp(x + w * f - knob_d * 0.5f, x - 1.0f, x + w - knob_d + 1.0f);
    float ky = y + (h - knob_d) * 0.5f;
    gfx_rounded_box(kx, ky, knob_d, knob_d, knob_d * 0.5f, 1.0f, theme_cfg_.palette.border_active, knob_col);
    float dot_d = std::max(2.0f, knob_d * 0.32f);
    gfx_rounded_rect(kx + (knob_d - dot_d) * 0.5f, ky + (knob_d - dot_d) * 0.5f, dot_d, dot_d, dot_d * 0.5f, fill_col);
}

void PerlexPlugin::gfx_icon(float x, float y, float w, float h, std::string_view name, Rgba tint) {
    if (name.ends_with(".png"))
        name.remove_suffix(4);
    for (const auto& ic : perlex_atlas::kIcons) {
        if (ic.name == name) {
            const float s = gfx_scale_;
            dl_.rect(x * s, y * s, (x + w) * s, (y + h) * s, col32(tint),
                     static_cast<float>(ic.x) / perlex_atlas::kWidth,
                     static_cast<float>(ic.y) / perlex_atlas::kHeight,
                     static_cast<float>(ic.x + ic.w) / perlex_atlas::kWidth,
                     static_cast<float>(ic.y + ic.h) / perlex_atlas::kHeight);
            return;
        }
    }
}
void PerlexPlugin::open_menu() {
    auto disp = gfx::display();
    if (!disp || !disp->inGame)
        return;
    if (auto ss = perlin::api::screen()) {
        gui_scale_ = std::max(1, ss->guiScale);
    }
    auto res = hooks::open_custom_screen("Perlex");
    if (!res) {
        perlin::log::error("Perlex: open_custom_screen failed");
        return;
    }
    grab_.emplace(true, true);
    search_focused_ = false;
    menu_closing_ = false;
    open_anim_ = 0.0f;
    ui_alpha_ = 0.0f;
    split_anim_ = insp_open_ ? 1.0f : 0.0f;
    menu_open_ = true;
}

void PerlexPlugin::close_menu() {
    if (!menu_open_ || menu_closing_)
        return;
    menu_closing_ = true;
    insp_open_ = false;
    dragging_hud_ = -1;
    dragging_rail_mod_ = -1;
    dragging_rail_scroll_ = false;
    dragging_slider_ = -1;
    dragging_theme_slider_ = -1;
    resize_corner_ = -1;
    hit_regions_.clear();
    grab_.reset();
}

void PerlexPlugin::finalize_close_menu() {
    menu_open_ = false;
    menu_closing_ = false;
    ctx_menu_open_ = false;
    dragging_hud_ = -1;
    dragging_rail_mod_ = -1;
    dragging_rail_scroll_ = false;
    resizing_hud_ = -1;
    resize_corner_ = -1;
    dragging_slider_ = -1;
    dragging_theme_slider_ = -1;
    dragging_theme_part_ = 0;
    capturing_module_ = -1;
    capturing_menu_bind_ = false;
    editing_hex_slot_ = -1;
    editing_setting_mod_ = -1;
    editing_setting_idx_ = -1;
    ui_alpha_ = 1.0f;
    grab_.reset();
    save_config();
    apply_post_effects();
    (void)gfx::clear(kMenuLayer);
    (void)perlin::api::screen_close_custom();
}
} // namespace perlex
