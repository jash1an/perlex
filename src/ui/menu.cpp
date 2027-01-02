#include "perlex_plugin.hpp"

#include <cmath>
#include <cstdlib>
#include <format>

namespace perlex {

int PerlexPlugin::count_enabled() const {
    int n = 0;
    for (const auto& m : modules_)
        if (m.enabled)
            ++n;
    return n;
}

int PerlexPlugin::count_hud_enabled() const {
    int n = 0;
    for (const auto& m : modules_)
        if (m.hud.is_hud && m.enabled)
            ++n;
    return n;
}

int PerlexPlugin::count_favorites() const {
    int n = 0;
    for (const auto& m : modules_)
        if (m.favorite)
            ++n;
    return n;
}

std::vector<int> PerlexPlugin::filtered_modules() const {
    std::vector<int> out;
    for (int i = 0; i < static_cast<int>(modules_.size()); ++i) {
        const auto& m = modules_[i];
        if (filter_cat_ != Category::All && m.category != filter_cat_)
            continue;
        if (enabled_only_ && !m.enabled)
            continue;
        if (!search_.empty() && !contains_ci(m.name, search_) && !contains_ci(m.desc, search_))
            continue;
        out.push_back(i);
    }
    return out;
}

Rect PerlexPlugin::modal_rect(int gw, int gh) const {
    const float gwf = static_cast<float>(gw);
    const float ghf = static_cast<float>(gh);
#ifdef PERLEX_TOUCH
    const bool compact = true;
#else
    const bool compact = (gwf < 520.0f || ghf < 320.0f);
#endif
    const float pad_x = compact ? 12.0f : 48.0f;
    const float pad_y = compact ? 12.0f : 40.0f;
    float w = std::min(gwf - pad_x, 760.0f);
    float h = std::min(ghf - pad_y, 480.0f);
    w = std::max(w, std::min(gwf - 8.0f, 320.0f));
    h = std::max(h, std::min(ghf - 8.0f, 240.0f));
    return {(gwf - w) * 0.5f, (ghf - h) * 0.5f, w, h};
}

void PerlexPlugin::render_themed_box(float x, float y, float w, float h, float r, float thick, Rgba border, Rgba fill, bool active) {
    float rad = std::min(r, theme_cfg_.style.radius);
    float bw = std::max(0.5f, thick * theme_cfg_.style.border_width);
    if (theme_cfg_.style.glow || theme_cfg_.style.border_style == BorderStyle::Neon) {
        Rgba glow = active ? theme_cfg_.palette.border_fade_end : border;
        gfx_rounded_box(x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, rad + 1.5f, 1.5f, glow.with_alpha(55), Rgba(0, 0, 0, 0));
    }
    Rgba bcol = active ? theme_cfg_.palette.border_active : border;
    if (theme_cfg_.style.border_style == BorderStyle::Dashed) {
        gfx_rounded_rect(x, y, w, h, rad, fill);
        for (float px = x + 3.0f; px + 4.0f < x + w; px += 8.0f) {
            gfx_rect(px, y, 4.0f, bw, bcol);
            gfx_rect(px, y + h - bw, 4.0f, bw, bcol);
        }
        for (float py = y + 3.0f; py + 4.0f < y + h; py += 8.0f) {
            gfx_rect(x, py, bw, 4.0f, bcol);
            gfx_rect(x + w - bw, py, bw, 4.0f, bcol);
        }
        return;
    }
    gfx_rounded_box(x, y, w, h, rad, bw, bcol, fill);
    if (theme_cfg_.style.border_style == BorderStyle::Double && w > 8.0f && h > 8.0f) {
        gfx_rounded_box(x + 2.5f, y + 2.5f, w - 5.0f, h - 5.0f, std::max(0.0f, rad - 2.0f), 0.75f,
                        bcol.with_alpha(140), Rgba(0, 0, 0, 0));
    }
}

void PerlexPlugin::render_background_fx(float gw, float gh) {
    if (theme_cfg_.background.mode == BackgroundFxMode::Image && custom_bg_tex_ && *custom_bg_tex_) {
        const float s = gfx_scale_;
        dl_.batch(custom_bg_tex_->id(), 0, 0, gw * s, gh * s);
        dl_.rect(0, 0, gw * s, gh * s, col32(Rgba(255, 255, 255, 200)), 0.0f, 0.0f, 1.0f, 1.0f);
        dl_.batch(atlas_.id(), 0, 0, gw * s, gh * s);
    } else if (theme_cfg_.background.mode == BackgroundFxMode::Gradient || theme_cfg_.background.mode == BackgroundFxMode::Animated) {
        Rgba top = theme_cfg_.background.grad_top;
        Rgba bot = theme_cfg_.background.grad_bottom;
        if (theme_cfg_.background.mode == BackgroundFxMode::Animated || theme_cfg_.background.animated) {
            float ph = 0.5f + 0.5f * std::sin(static_cast<float>(now_) * 0.6f);
            bot = lerp_rgba(theme_cfg_.background.grad_bottom, theme_cfg_.palette.border_active.with_alpha(180), ph);
        }
        gfx_grad_quad(0, 0, gw, gh, top, top, bot, bot);
    } else {
        gfx_rect(0, 0, gw, gh, pal::overlay_dim);
    }

    if (theme_cfg_.background.scanlines || theme_cfg_.background.mode == BackgroundFxMode::Scanlines) {
        for (float sy = 0; sy < gh; sy += 4.0f)
            gfx_rect(0, sy, gw, 1.0f, Rgba(0, 0, 0, 32));
    }
    if (theme_cfg_.background.vignette || theme_cfg_.background.mode == BackgroundFxMode::Vignette) {
        gfx_grad_quad(0, 0, gw, 42.0f, Rgba(0, 0, 0, 110), Rgba(0, 0, 0, 110), Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 0));
        gfx_grad_quad(0, gh - 42.0f, gw, 42.0f, Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 110), Rgba(0, 0, 0, 110));
    }
    if (theme_cfg_.background.particles || theme_cfg_.background.mode == BackgroundFxMode::Particles) {
        for (int i = 0; i < 18; ++i) {
            float px = std::fmod(static_cast<float>(i * 97 + now_ * (10.0 + (i % 5) * 4.0)), gw);
            float py = std::fmod(static_cast<float>(i * 53 + now_ * (6.0 + (i % 3) * 3.0)), gh);
            gfx_rounded_rect(px, py, 2.5f, 2.5f, 1.2f, theme_cfg_.palette.accent.with_alpha(55));
        }
    }
}

static Rect place_popup_around(const Rect& wr, float pw, float ph, float min_x, float min_y, float max_x, float max_y) {
    const float gap = 6.0f;
    const Rect cands[4] = {
        {wr.x + wr.w + gap, wr.y,              pw, ph},
        {wr.x - pw - gap,   wr.y,              pw, ph},
        {wr.x,              wr.y + wr.h + gap, pw, ph},
        {wr.x,              wr.y - ph - gap,   pw, ph},
    };
    auto overlap_area = [&](const Rect& a, const Rect& b) -> float {
        float ox = std::max(0.0f, std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x));
        float oy = std::max(0.0f, std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y));
        return ox * oy;
    };
    for (const auto& c : cands) {
        if (c.x >= min_x && c.x + c.w <= max_x && c.y >= min_y && c.y + c.h <= max_y &&
            overlap_area(c, wr) <= 0.1f) {
            return c;
        }
    }
    Rect best{std::clamp(cands[0].x, min_x, std::max(min_x, max_x - pw)),
              std::clamp(cands[0].y, min_y, std::max(min_y, max_y - ph)), pw, ph};
    float best_ov = overlap_area(best, wr);
    for (int i = 1; i < 4; ++i) {
        Rect clamped{std::clamp(cands[i].x, min_x, std::max(min_x, max_x - pw)),
                     std::clamp(cands[i].y, min_y, std::max(min_y, max_y - ph)), pw, ph};
        float ov = overlap_area(clamped, wr);
        if (ov < best_ov) {
            best_ov = ov;
            best = clamped;
        }
    }
    return best;
}

void PerlexPlugin::render_context_menu_gfx(float gw, float gh) {
    if (!ctx_menu_open_ || ctx_menu_mod_ < 0 || ctx_menu_mod_ >= static_cast<int>(modules_.size()))
        return;
    const int mf = active_menu_font_id();
    const auto& cm = theme_cfg_.context_menu;
    const auto& tm = modules_[ctx_menu_mod_];
    const float w = std::clamp(cm.width, 96.0f, 180.0f);
    const float ih = std::clamp(cm.item_height, 14.0f, 26.0f);
    const float sep_h = cm.separators ? 5.0f : 0.0f;
    const float pad = 4.0f;
    const float total_h = pad * 2.0f + ih * 5.0f + sep_h * 2.0f;
    float x = std::clamp(ctx_menu_x_, 6.0f, gw - w - 6.0f);
    float y = std::clamp(ctx_menu_y_, 34.0f, gh - total_h - 6.0f);
    if (tm.hud.is_hud && tm.enabled) {
        Rect wr{tm.hud.x, tm.hud.y, tm.hud.w * tm.hud.scale, tm.hud.h * tm.hud.scale};
        Rect placed = place_popup_around(wr, w, total_h, 6.0f, 34.0f, gw - 6.0f, gh - 6.0f);
        x = placed.x;
        y = placed.y;
    } else if (tm.hud.is_hud) {
        const float rail_w = 28.0f;
        const float rail_x = theme_cfg_.behavior.rail_right ? (gw - rail_w - 6.0f) : 6.0f;
        x = theme_cfg_.behavior.rail_right ? (rail_x - w - 6.0f) : (rail_x + rail_w + 6.0f);
        x = std::clamp(x, 6.0f, gw - w - 6.0f);
        y = std::clamp(ctx_menu_y_, 36.0f, gh - total_h - 6.0f);
    }
    const float rad = std::clamp(cm.radius, 0.0f, 12.0f);

    if (cm.shadow) {
        gfx_rounded_rect(x + 2.0f, y + 3.0f, w, total_h, rad, Rgba(0, 0, 0, 95));
    }
    if (cm.border_style == ContextBorderStyle::SoftFill) {
        gfx_rounded_rect(x, y, w, total_h, rad, pal::bg_sidebar);
    } else {
        float cr = (cm.border_style == ContextBorderStyle::Hairline) ? std::min(rad, 3.0f) : rad;
        gfx_rounded_box(x, y, w, total_h, cr, 1.0f, theme_cfg_.palette.border_active, pal::bg_obsidian);
    }

    struct CtxEntry { const char* label; const char* icon; int action; bool sep_after; bool danger; };
    static constexpr CtxEntry kEntries[5] = {
        {"Settings",       "gear",  0, true,  false},
        {"Reset Position", "coords",1, false, false},
        {"Reset Scale",    "scale", 2, false, false},
        {"Bring to Front", "arrow", 3, true,  false},
        {"Disable",        "close", 4, false, true},
    };
    float cy = y + pad;
    for (int i = 0; i < 5; ++i) {
        Rect ir{x + pad, cy, w - pad * 2.0f, ih};
        bool hov = ir.contains(last_mx_, last_my_);
        hit_regions_.push_back({HitKind::SculptCtxItem, kEntries[i].action, 0, ir});
        if (hov) {
            Rgba hfill = cm.accent_on_hover ? theme_cfg_.palette.toggle_on : pal::bg_card_hover;
            gfx_rounded_rect(ir.x, ir.y, ir.w, ir.h, std::min(rad, 4.0f), hfill);
        }
        Rgba fg = kEntries[i].danger ? (hov ? pal::status_danger : pal::text_muted)
                                     : (hov && cm.accent_on_hover ? pal::accent : pal::text_primary);
        float text_x = ir.x + 6.0f;
        if (cm.icon_align == 0) {
            gfx_icon(ir.x + 5.0f, ir.y + (ih - 8.0f) * 0.5f, 8.0f, 8.0f, kEntries[i].icon, fg);
            text_x = ir.x + 17.0f;
        } else if (cm.icon_align == 1) {
            gfx_icon(ir.x + ir.w - 13.0f, ir.y + (ih - 8.0f) * 0.5f, 8.0f, 8.0f, kEntries[i].icon, fg);
        }
        gfx_text(text_x, ir.y + (ih - 7.5f) * 0.5f, kEntries[i].label, 7.5f, fg, ui::Align::Left, mf);
        cy += ih;
        if (cm.separators && kEntries[i].sep_after) {
            gfx_rect(x + 6.0f, cy + 2.0f, w - 12.0f, 1.0f, pal::border_subtle);
            cy += sep_h;
        }
    }
}

void PerlexPlugin::render_sculpt_gfx(float gw, float gh) {
    render_background_fx(gw, gh);
    const int mf = active_menu_font_id();

    // 1. Compact Floating Top Bar (leaves top-left/top-right HUD & hotbar clear)
    const float bar_w = std::min(gw - 32.0f, 380.0f);
    const float bar_h = 18.0f;
    const float bx = (gw - bar_w) * 0.5f;
    const float by = 5.0f;
    Rgba bar_bg = pal::bg_obsidian;
    bar_bg.a = static_cast<uint8_t>(std::min<int>(bar_bg.a, 180));
    render_themed_box(bx, by, bar_w, bar_h, theme_cfg_.style.radius, 1.0f, pal::border_subtle, bar_bg, false);

    gfx_icon(bx + 5.0f, by + 3.5f, 11.0f, 11.0f, "perlex_logo_512", pal::text_primary);
    gfx_text(bx + 19.0f, by + 5.0f, "PERLEX", 7.8f, pal::text_primary, ui::Align::Left, mf);
    gfx_text(bx + 54.0f, by + 5.5f, std::format("{}/{}", count_enabled(), modules_.size()), 7.0f, pal::text_muted, ui::Align::Left, mf);

    Rect close_r{bx + bar_w - 17.0f, by + 2.0f, 14.0f, 14.0f};
    Rect help_r{close_r.x - 16.0f, by + 2.0f, 14.0f, 14.0f};
    Rect snap_r{help_r.x - 32.0f, by + 2.0f, 30.0f, 14.0f};
    Rect sculpt_r{snap_r.x - 40.0f, by + 2.0f, 38.0f, 14.0f};
    Rect cards_r{sculpt_r.x - 34.0f, by + 2.0f, 32.0f, 14.0f};
    const float sx = bx + 84.0f;
    const float sw = std::max(44.0f, cards_r.x - sx - 5.0f);
    Rect search_r{sx, by + 2.0f, sw, 14.0f};

    hit_regions_.push_back({HitKind::SearchBox, 0, 0, search_r});
    hit_regions_.push_back({HitKind::NavPage, static_cast<int>(Page::Cards), 0, cards_r});
    hit_regions_.push_back({HitKind::NavPage, static_cast<int>(Page::Sculpt), 0, sculpt_r});
    hit_regions_.push_back({HitKind::HudSnap, 0, 0, snap_r});
    hit_regions_.push_back({HitKind::SculptHelpToggle, 0, 0, help_r});
    hit_regions_.push_back({HitKind::CloseMenu, 0, 0, close_r});

    gfx_rounded_box(search_r.x, search_r.y, search_r.w, search_r.h, 3.5f, 1.0f,
                    search_focused_ ? pal::accent : pal::border_subtle, pal::bg_input);
    gfx_icon(search_r.x + 4.0f, search_r.y + 3.5f, 8.0f, 8.0f, "search", pal::text_muted);
    gfx_text(search_r.x + 14.0f, search_r.y + 3.5f, search_.empty() ? "Search HUD..." : search_, 8.0f,
             search_.empty() ? pal::text_faint : pal::text_primary, ui::Align::Left, mf);

    auto draw_pill = [&](const Rect& r, std::string_view lbl, bool act) {
        render_themed_box(r.x, r.y, r.w, r.h, 3.5f, 1.0f,
                          act ? pal::accent : pal::border_subtle,
                          act ? theme_cfg_.palette.toggle_on : (r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_card), act);
        gfx_text(r.x + r.w * 0.5f, r.y + 3.5f, lbl, 7.5f, act ? pal::text_primary : pal::text_muted, ui::Align::Center, mf);
    };
    draw_pill(cards_r, "Menu", false);
    draw_pill(sculpt_r, "Edit HUD", true);
    draw_pill(snap_r, snap_enabled_ ? "Snap" : "Free", snap_enabled_);
    draw_pill(help_r, "?", sculpt_help_open_);
    gfx_rounded_box(close_r.x, close_r.y, close_r.w, close_r.h, 3.5f, 1.0f, pal::border_subtle,
                    close_r.contains(last_mx_, last_my_) ? pal::status_danger : pal::bg_card);
    gfx_icon(close_r.x + 3.5f, close_r.y + 3.5f, 8.0f, 8.0f, "close", pal::text_primary);

    // 2. Redesigned Edge Rail (HUD-capable modules ONLY; Left or Right toggle; smooth momentum+bounce scroll)
    const bool right_side = theme_cfg_.behavior.rail_right;
    const float rail_w = 28.0f;
    const float rail_x = right_side ? (gw - rail_w - 6.0f) : 6.0f;
    const float rail_y = 36.0f;
    const float rail_h = gh - 44.0f;
    render_themed_box(rail_x, rail_y, rail_w, rail_h, theme_cfg_.style.radius, 1.0f,
                      pal::border_subtle, pal::bg_sidebar, false);

    Rect side_r{rail_x + 3.0f, rail_y + 3.0f, 22.0f, 13.0f};
    hit_regions_.push_back({HitKind::SculptRailToggleSide, 0, 0, side_r});
    gfx_rounded_box(side_r.x, side_r.y, side_r.w, side_r.h, 2.5f, 1.0f, pal::border_subtle,
                    side_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_card);
    gfx_text(side_r.x + side_r.w * 0.5f, side_r.y + 2.5f, right_side ? "<<" : ">>", 7.0f, pal::text_muted, ui::Align::Center, mf);

    int rail_count = 0;
    for (const auto& m : modules_) {
        if (!m.hud.is_hud) continue;
        if (!search_.empty() && !contains_ci(m.name, search_) && !contains_ci(m.desc, search_)) continue;
        ++rail_count;
    }
    const float rail_view_h = std::max(10.0f, rail_h - 23.0f);
    const float rail_content_h = static_cast<float>(rail_count) * 23.0f;
    rail_max_scroll_ = std::max(0.0f, rail_content_h - rail_view_h);
    const float vis_rail_scroll = std::clamp(rail_scroll_, -16.0f, rail_max_scroll_ + 16.0f);

    gfx_clip(rail_x + 1.0f, rail_y + 19.0f, rail_w - 2.0f, rail_h - 21.0f);
    float iy = rail_y + 21.0f - vis_rail_scroll;
    int hover_mod = -1;
    float tip_y = 0.0f;
    for (int i = 0; i < static_cast<int>(modules_.size()); ++i) {
        const auto& m = modules_[i];
        if (!m.hud.is_hud)
            continue;
        if (!search_.empty() && !contains_ci(m.name, search_) && !contains_ci(m.desc, search_))
            continue;
        if (iy + 22.0f >= rail_y + 18.0f && iy <= rail_y + rail_h) {
            Rect ir{rail_x + 3.0f, iy, 22.0f, 20.0f};
            bool hov = ir.contains(last_mx_, last_my_);
            Rect vis_ir{ir.x, std::max(ir.y, rail_y + 19.0f), ir.w, std::min(ir.y + ir.h, rail_y + rail_h - 2.0f) - std::max(ir.y, rail_y + 19.0f)};
            if (vis_ir.h > 2.0f)
                hit_regions_.push_back({HitKind::SculptRailIcon, i, 0, vis_ir});

            Rgba bg_c = m.enabled ? theme_cfg_.palette.toggle_on.with_alpha(130) : (hov ? pal::bg_card_hover : pal::bg_card);
            Rgba bd_c = hov ? pal::accent : (m.enabled ? theme_cfg_.palette.border_active : pal::border_subtle);
            gfx_rounded_box(ir.x, ir.y, ir.w, ir.h, 3.5f, 1.0f, bd_c, bg_c);

            if (m.enabled) {
                gfx_rect(right_side ? (ir.x + ir.w - 2.0f) : ir.x, ir.y + 3.0f, 2.0f, ir.h - 6.0f, pal::accent);
            }
            Rgba cat_dot = (m.category == Category::HUD) ? pal::accent : ((m.category == Category::Combat) ? pal::status_danger : pal::text_muted);
            gfx_rounded_rect(ir.x + ir.w - 5.0f, ir.y + 2.5f, 2.5f, 2.5f, 1.2f, cat_dot.with_alpha(170));

            gfx_icon(ir.x + 5.5f, ir.y + 4.5f, 11.0f, 11.0f, m.icon, m.enabled ? pal::accent : pal::text_primary);
            if (hov) {
                hover_mod = i;
                tip_y = std::clamp(ir.y + 2.0f, rail_y + 20.0f, rail_y + rail_h - 16.0f);
            }
        }
        iy += 23.0f;
    }
    gfx_unclip(gw, gh);
    if (rail_max_scroll_ > 1.0f) {
        float sb_x = right_side ? (rail_x + 1.0f) : (rail_x + rail_w - 2.5f);
        float track_y = rail_y + 20.0f;
        float track_h = std::max(10.0f, rail_h - 24.0f);
        float th = std::max(16.0f, track_h * (track_h / std::max(track_h, rail_content_h)));
        float frac = std::clamp(vis_rail_scroll / rail_max_scroll_, 0.0f, 1.0f);
        gfx_rounded_rect(sb_x, track_y + (track_h - th) * frac, 1.5f, th, 0.75f, pal::accent.with_alpha(180));
    }
    if (hover_mod >= 0) {
        const auto& hm = modules_[hover_mod];
        std::string tip = std::format("{} {}", hm.name, hm.enabled ? "[ON]" : "(drag)");
        float tw = gfx_text_width(tip, 7.2f, mf) + 10.0f;
        float tx = right_side ? (rail_x - tw - 4.0f) : (rail_x + rail_w + 4.0f);
        render_themed_box(tx, tip_y, tw, 14.0f, 3.0f, 1.0f, pal::border_subtle, pal::bg_obsidian, false);
        gfx_text(tx + 5.0f, tip_y + 3.0f, tip, 7.2f, hm.enabled ? pal::accent : pal::text_primary, ui::Align::Left, mf);
    }

    // 3. Live HUD Widgets sorted by z_order (thin brackets; drag to move, scroll or 4-corner handles to scale)
    std::vector<int> hud_order;
    for (int i = 0; i < static_cast<int>(modules_.size()); ++i) {
        if (modules_[i].hud.is_hud && modules_[i].enabled)
            hud_order.push_back(i);
    }
    std::sort(hud_order.begin(), hud_order.end(), [&](int a, int b) {
        return modules_[a].hud.z_order < modules_[b].hud.z_order;
    });
    for (int i : hud_order) {
        const auto& m = modules_[i];
        const float sc = m.hud.scale;
        const int fid = module_font_id(m.id);
        const float pad = setting_float(m.id, "Padding", 6.0f) * sc;
        const bool shadow = setting_bool(m.id, "Shadow", true);

        // Compute exact live HUD display string & dimensions matching hud_render.cpp
        std::string lbl;
        if (m.id == "arrow_counter") {
            int total = 0;
            if (has_inv_) {
                for (const auto& it : inv_cache_.slots)
                    if (!it.Empty() && it.name.find("arrow") != std::string::npos) total += it.count;
                if (!inv_cache_.offhand.Empty() && inv_cache_.offhand.name.find("arrow") != std::string::npos)
                    total += inv_cache_.offhand.count;
            }
            lbl = replace_tok(setting_text("arrow_counter", "Format", "Arrows: {value}"), "{value}", std::to_string(total > 0 ? total : 64));
        } else if (m.id == "waila") {
            lbl = replace_tok(setting_text("waila", "Text", "{value}"), "{value}",
                              setting_bool("waila", "Advanced Mode", false) ? "minecraft:grass_block" : "Grass Block");
        } else if (m.id == "totem_counter") {
            lbl = replace_tok(setting_text("totem_counter", "Text", "Totems: {value}"), "{value}", "3");
        } else if (m.id == "saturation_hud") {
            lbl = std::format("Food: {:.0f} | Sat: {:.1f}", hunger_, saturation_);
        } else if (m.id == "height_limit") {
            float ceil_y = setting_float("height_limit", "Ceiling Y", 320.0f);
            lbl = std::format("Ceiling: {:.0f}m", std::max(0.0, static_cast<double>(ceil_y) - py_));
        } else if (m.id == "pitch_display") {
            std::string val = setting_bool("pitch_display", "Show Yaw", false)
                ? std::format("{:.1f} / {:.1f}", pitch_, yaw_) : std::format("{:.1f}", pitch_);
            lbl = replace_tok(setting_text("pitch_display", "Text", "Pitch: {value}"), "{value}", val);
        } else if (m.id == "session_stats") {
            lbl = "Time: 04:12\nDist: 428.0m";
        } else if (m.id == "pack_display") {
            lbl = cached_packs_.empty() ? "Default Resource Pack" : cached_packs_.front().name;
        } else if (m.id == "subtitles") {
            lbl = "> Footsteps";
        } else if (m.id == "jump_reset") {
            lbl = "Jump Reset: --";
        } else if (m.id == "item_counter") {
            lbl = setting_bool("item_counter", "Tracker Feed Mode", true) ? "+16 Diamond" : "diamond_sword: 1";
        } else if (m.id == "item_tracker") {
            lbl = "Item Tracker";
        } else if (m.id == "armor_status") {
            lbl = "Armor: --";
        } else if (m.id == "potion_effects") {
            lbl = setting_bool("potion_effects", "Show Effect Name", true) ? "Speed II 01:24" : "01:24";
        } else if (m.id == "target_hud") {
            lbl = "Player_01\n20.0/20 HP";
        } else if (m.id == "cps_graph" || m.id == "fps_graph") {
            lbl = (m.id == "cps_graph") ? "CPS: 12" : std::format("FPS: {:.0f}", fps_);
        } else if (m.id == "inventory_hud") {
            lbl = "Inventory HUD";
        } else if (m.id == "keystrokes") {
            lbl = "W A S D";
        } else if (m.id == "direction") {
            lbl = "N  |  NE  |  E";
        } else if (m.id == "break_progress") {
            lbl = replace_tok(setting_text("break_progress", "Text", "{value}%"), "{value}", "64");
        } else {
            lbl = format_batch1_label(m.id);
        }
        if (lbl.empty()) lbl = std::string(m.name);

        const float px_sz = 9.0f * sc;
        int lines = 1 + static_cast<int>(std::count(lbl.begin(), lbl.end(), '\n'));
        float max_tw = 0.0f;
        {
            size_t p = 0;
            while (p <= lbl.size()) {
                size_t nl = lbl.find('\n', p);
                if (nl == std::string::npos) nl = lbl.size();
                max_tw = std::max(max_tw, gfx_text_width(std::string_view(lbl.data() + p, nl - p), px_sz, fid));
                if (nl == lbl.size()) break;
                p = nl + 1;
            }
        }
        float base_w = (m.id == "direction") ? setting_float("direction", "Width", 140.0f) : m.hud.w;
        float w = (m.id == "keystrokes" || m.id == "inventory_hud" || m.id == "mouse_strokes" || m.id == "target_hud")
                  ? (m.hud.w * sc)
                  : std::max(base_w * sc, max_tw + pad * 2.0f + 3.0f * sc);
        float h = (m.id == "keystrokes" || m.id == "inventory_hud" || m.id == "mouse_strokes" || m.id == "target_hud")
                  ? (m.hud.h * sc)
                  : std::max(m.hud.h * sc, static_cast<float>(lines) * 11.0f * sc + pad);
        if (m.id == "keystrokes") {
            const float ksc = sc * setting_float("keystrokes", "Key Size", 1.0f);
            const float ksz = 24.0f * ksc;
            const float kgap = setting_float("keystrokes", "Key Spacing", 2.0f) * ksc;
            w = ksz * 3.0f + kgap * 2.0f;
            h = (ksz + kgap) * 2.0f;
            if (setting_bool("keystrokes", "Show Mouse", true)) {
                const bool show_cps = setting_bool("keystrokes", "Show CPS", true);
                h += (show_cps ? 24.0f : 18.0f) * ksc + kgap;
            }
            if (setting_bool("keystrokes", "Show Space", true)) {
                h += 14.0f * ksc;
            }
        }
        Rect wr{m.hud.x, m.hud.y, w, h};
        bool sel = (insp_open_ && selected_module_ == i) || (ctx_menu_open_ && ctx_menu_mod_ == i) || (selected_hud_ == i);
        bool hov = wr.contains(last_mx_, last_my_);

        if (theme_cfg_.behavior.resize_corners) {
#ifdef PERLEX_TOUCH
            const float hr_sz = 14.0f;
            const float hr_off = 7.0f;
            const float vis_sz = 6.5f;
#else
            const float hr_sz = 10.0f;
            const float hr_off = 5.0f;
            const float vis_sz = 5.0f;
#endif
            const Rect corners[4] = {
                {wr.x - hr_off,          wr.y - hr_off,          hr_sz, hr_sz},
                {wr.x + wr.w - hr_off,   wr.y - hr_off,          hr_sz, hr_sz},
                {wr.x + wr.w - hr_off,   wr.y + wr.h - hr_off,   hr_sz, hr_sz},
                {wr.x - hr_off,          wr.y + wr.h - hr_off,   hr_sz, hr_sz},
            };
            const float vis_off = (hr_sz - vis_sz) * 0.5f;
            for (int c = 0; c < 4; ++c) {
                hit_regions_.push_back({HitKind::SculptCornerResize, i, c, corners[c]});
                if (sel || hov || corners[c].contains(last_mx_, last_my_)) {
                    bool chov = corners[c].contains(last_mx_, last_my_);
                    gfx_rounded_box(corners[c].x + vis_off, corners[c].y + vis_off, vis_sz, vis_sz, 1.0f, 1.0f,
                                    pal::accent, chov ? pal::accent : pal::bg_obsidian);
                }
            }
        }
        hit_regions_.push_back({HitKind::SculptWidget, i, 0, wr});

        // Draw widget's actual configured BG, accent strip, and border so it matches in-game
        if (setting_bool(m.id, "Show BG", false)) {
            gfx_rect(wr.x, wr.y, wr.w, wr.h, resolve_hud_color(m.id, "BG Color", "BG Chroma", Rgba{14, 14, 18, 175}));
            if (m.id != "direction" && m.id != "keystrokes" && m.id != "inventory_hud" && m.id != "armor_status" &&
                m.id != "potion_effects" && m.id != "target_hud" && m.id != "cps_graph" && m.id != "fps_graph")
                gfx_rect(wr.x, wr.y + 2.0f, 2.0f, std::max(2.0f, wr.h - 4.0f), pal::accent.with_alpha(200));
        }
        if (setting_bool(m.id, "Border", false)) {
            float bbw = setting_float(m.id, "Border Width", 1.0f);
            gfx_rect_border(wr.x, wr.y, wr.w, wr.h, bbw, resolve_hud_color(m.id, "Border Color", "Border Chroma", pal::border_subtle));
        }

        // Clean full-rectangle outline in Edit HUD
        Rgba br_col = sel ? theme_cfg_.palette.accent : (hov ? theme_cfg_.palette.border_fade_end : theme_cfg_.palette.border_active);
        gfx_rect_border(wr.x, wr.y, wr.w, wr.h, 1.0f, br_col);

        if (m.id == "keystrokes") {
            const float ksc = sc * setting_float("keystrokes", "Key Size", 1.0f);
            const float ksz = 24.0f * ksc;
            const float gap = setting_float("keystrokes", "Key Spacing", 2.0f) * ksc;
            const bool show_bg = setting_bool("keystrokes", "Show BG", true);
            const bool show_bd = setting_bool("keystrokes", "Border", true);
            const float bw = setting_float("keystrokes", "Border Width", 1.0f);
            const Rgba idle_bg = resolve_hud_color("keystrokes", "BG Color", "BG Chroma", pal::bg_card.with_alpha(185));
            const Rgba bc = resolve_hud_color("keystrokes", "Border Color", "Border Chroma", pal::border_subtle);
            const Rgba tc_idle = resolve_hud_color("keystrokes", "Text Color", "Text Chroma", pal::text_primary);
            auto draw_k = [&](float kx, float ky, float kw, float kh, std::string_view label, std::string_view sub_lbl) {
                if (show_bg) gfx_rect(kx, ky, kw, kh, idle_bg);
                if (show_bd) gfx_rect_border(kx, ky, kw, kh, bw, bc);
                if (sub_lbl.empty()) {
                    gfx_text(kx + kw * 0.5f, ky + (kh - 7.0f * ksc) * 0.5f, label, 7.6f * ksc, tc_idle, ui::Align::Center, fid);
                } else {
                    gfx_text(kx + kw * 0.5f, ky + kh * 0.14f, label, 6.8f * ksc, tc_idle, ui::Align::Center, fid);
                    gfx_text(kx + kw * 0.5f, ky + kh * 0.60f, sub_lbl, 5.2f * ksc, tc_idle.with_alpha(210), ui::Align::Center, fid);
                }
            };
            draw_k(wr.x + ksz + gap, wr.y, ksz, ksz, setting_text("keystrokes", "W Key", "W"), {});
            draw_k(wr.x, wr.y + ksz + gap, ksz, ksz, setting_text("keystrokes", "A Key", "A"), {});
            draw_k(wr.x + ksz + gap, wr.y + ksz + gap, ksz, ksz, setting_text("keystrokes", "S Key", "S"), {});
            draw_k(wr.x + (ksz + gap) * 2.0f, wr.y + ksz + gap, ksz, ksz, setting_text("keystrokes", "D Key", "D"), {});
            float cy = wr.y + (ksz + gap) * 2.0f;
            float total_w = ksz * 3.0f + gap * 2.0f;
            if (setting_bool("keystrokes", "Show Mouse", true)) {
                float mw = (total_w - gap) * 0.5f;
                bool show_cps = setting_bool("keystrokes", "Show CPS", true);
                std::string lcps = show_cps ? replace_tok(setting_text("keystrokes", "LMB CPS Text", "{value} CPS"), "{value}", std::to_string(lmb_clicks_.size())) : std::string();
                std::string rcps = show_cps ? replace_tok(setting_text("keystrokes", "RMB CPS Text", "{value} CPS"), "{value}", std::to_string(rmb_clicks_.size())) : std::string();
                float mh = (show_cps ? 24.0f : 18.0f) * ksc;
                draw_k(wr.x, cy, mw, mh, setting_text("keystrokes", "LMB Text", "LMB"), lcps);
                draw_k(wr.x + mw + gap, cy, mw, mh, setting_text("keystrokes", "RMB Text", "RMB"), rcps);
                cy += mh + gap;
            }
            if (setting_bool("keystrokes", "Show Space", true)) {
                float sw_frac = std::clamp(setting_float("keystrokes", "Spacebar Width", 1.0f), 0.3f, 1.0f);
                float bw_sp = total_w * sw_frac;
                draw_k(wr.x + (total_w - bw_sp) * 0.5f, cy, bw_sp, 14.0f * ksc, "---", {});
            }
            continue;
        }

        // Text color, shadow, padding, multiline & font matching hud_render.cpp
        Rgba tcol = resolve_hud_color(m.id, "Text Color", "Text Chroma", pal::text_primary);
        if (m.id == "ping" && setting_bool("ping", "Color By Ping", true) && ping_ms_ >= 0.0f) {
            tcol = (ping_ms_ < 80.0f) ? pal::status_yes : (ping_ms_ < 160.0f ? pal::status_warn : pal::status_danger);
        } else if (m.id == "stopwatch") {
            if (sw_running_) tcol = setting_color("stopwatch", "Running Color", pal::status_yes);
            else if (sw_elapsed_ > 0.0) tcol = setting_color("stopwatch", "Paused Color", pal::status_warn);
            else tcol = setting_color("stopwatch", "Default Color", tcol);
        } else if (m.id == "saturation_hud") {
            tcol = setting_color("saturation_hud", "Saturation Color", Rgba{251, 191, 36, 255});
        }
        size_t p = 0;
        float ly = wr.y + (wr.h - static_cast<float>(lines) * 10.0f * sc) * 0.5f;
        while (p <= lbl.size()) {
            size_t nl = lbl.find('\n', p);
            if (nl == std::string::npos) nl = lbl.size();
            std::string_view sv(lbl.data() + p, nl - p);
            float tx = wr.x + pad + 2.0f * sc;
            if (shadow)
                gfx_text(tx + 0.8f, ly + 0.8f, sv, px_sz, Rgba{0, 0, 0, static_cast<uint8_t>(tcol.a * 0.72f)}, ui::Align::Left, fid);
            gfx_text(tx, ly, sv, px_sz, tcol, ui::Align::Left, fid);
            ly += 10.0f * sc;
            if (nl == lbl.size()) break;
            p = nl + 1;
        }
    }

    // Floating ghost preview while dragging a rail option onto the canvas
    if (dragging_rail_mod_ >= 0 && dragging_rail_mod_ < static_cast<int>(modules_.size()) && mouse_down_) {
        bool on_canvas = right_side ? (last_mx_ < gw - 34.0f) : (last_mx_ > 34.0f);
        if (on_canvas || drag_moved_) {
            const auto& rm = modules_[dragging_rail_mod_];
            float gw_b = std::max(56.0f, gfx_text_width(rm.name, 8.0f, mf) + 28.0f);
            float gh_b = 20.0f;
            float gx = last_mx_ - gw_b * 0.5f;
            float gy = last_my_ - gh_b * 0.5f;
            render_themed_box(gx, gy, gw_b, gh_b, 4.0f, 1.0f, pal::accent, pal::bg_obsidian.with_alpha(210), true);
            gfx_icon(gx + 6.0f, gy + 4.5f, 11.0f, 11.0f, rm.icon, pal::accent);
            gfx_text(gx + 21.0f, gy + 6.0f, rm.name, 8.0f, pal::text_primary, ui::Align::Left, mf);
        }
    }

    // 4. Inline Settings Strip anchored beside/above/below selected widget corner (never covering it)
    if (insp_open_ && selected_module_ >= 0 && selected_module_ < static_cast<int>(modules_.size())) {
        auto& m = modules_[selected_module_];
        const float sw = 210.0f;
        const float sh = std::min(gh - 52.0f, 210.0f);
        float sx_p = (gw - sw) * 0.5f;
        float sy_p = 46.0f;
        if (m.hud.is_hud && m.enabled) {
            Rect wr{m.hud.x, m.hud.y, m.hud.w * m.hud.scale, m.hud.h * m.hud.scale};
            Rect placed = place_popup_around(wr, sw, sh, 6.0f, 34.0f, gw - 6.0f, gh - 6.0f);
            sx_p = placed.x;
            sy_p = placed.y;
        } else if (m.hud.is_hud) {
            sx_p = right_side ? (rail_x - sw - 8.0f) : (rail_x + rail_w + 8.0f);
            sx_p = std::clamp(sx_p, 6.0f, gw - sw - 6.0f);
            sy_p = std::clamp((gh - sh) * 0.5f, 36.0f, gh - sh - 6.0f);
        }
        insp_bounds_ = {sx_p, sy_p, sw, sh};
        panel_bounds_ = insp_bounds_;
        render_themed_box(sx_p, sy_p, sw, sh, theme_cfg_.style.radius + 1.0f, 1.0f,
                          theme_cfg_.palette.border_active, pal::bg_obsidian, true);

        gfx_icon(sx_p + 8.0f, sy_p + 7.0f, 11.0f, 11.0f, m.icon, pal::accent);
        gfx_text(sx_p + 23.0f, sy_p + 8.0f, gfx_truncate(m.name, sw - 84.0f, 8.5f, mf), 8.5f, pal::text_primary, ui::Align::Left, mf);

#ifdef PERLEX_TOUCH
        Rect tog_r{sx_p + sw - 70.0f, sy_p + 5.0f, 26.0f, 14.0f};
        Rect rst_m{sx_p + sw - 40.0f, sy_p + 5.0f, 16.0f, 14.0f};
        Rect cls_m{sx_p + sw - 21.0f, sy_p + 5.0f, 16.0f, 14.0f};
#else
        Rect tog_r{sx_p + sw - 58.0f, sy_p + 6.0f, 24.0f, 12.0f};
        Rect rst_m{sx_p + sw - 31.0f, sy_p + 6.0f, 12.0f, 12.0f};
        Rect cls_m{sx_p + sw - 17.0f, sy_p + 6.0f, 12.0f, 12.0f};
#endif
        hit_regions_.push_back({HitKind::ModuleToggle, selected_module_, 0, tog_r});
        hit_regions_.push_back({HitKind::SettingsReset, selected_module_, 0, rst_m});
        hit_regions_.push_back({HitKind::SculptCloseInline, 0, 0, cls_m});

        gfx_rounded_box(tog_r.x, tog_r.y, tog_r.w, tog_r.h, tog_r.h * 0.5f, 1.0f, pal::border_subtle,
                        m.enabled ? theme_cfg_.palette.toggle_on : theme_cfg_.palette.toggle_off);
        const float k_sz = tog_r.h - 4.0f;
        gfx_rounded_rect(m.enabled ? (tog_r.x + tog_r.w - k_sz - 2.0f) : (tog_r.x + 2.0f), tog_r.y + 2.0f, k_sz, k_sz, k_sz * 0.5f,
                         m.enabled ? theme_cfg_.palette.toggle_on_dot : pal::text_muted);
        gfx_rounded_box(rst_m.x, rst_m.y, rst_m.w, rst_m.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_card);
        gfx_text(rst_m.x + rst_m.w * 0.5f, rst_m.y + (rst_m.h - 7.0f) * 0.5f - 0.5f, "R", 7.0f, pal::text_muted, ui::Align::Center, mf);
        gfx_rounded_box(cls_m.x, cls_m.y, cls_m.w, cls_m.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_card);
        gfx_icon(cls_m.x + (cls_m.w - 8.0f) * 0.5f, cls_m.y + (cls_m.h - 8.0f) * 0.5f, 8.0f, 8.0f, "close", pal::text_muted);

        float cy = sy_p + 24.0f;
        const float max_cy = sy_p + sh - 6.0f;
        gfx_clip(sx_p + 2.0f, cy, sw - 4.0f, max_cy - cy);
        cy -= insp_scroll_;
        float content_start = cy;
        if (m.hud.is_hud) {
            if (cy + 16.0f >= sy_p + 22.0f && cy <= max_cy) {
                gfx_text(sx_p + 8.0f, cy + 3.0f, "Scale", 7.5f, pal::text_muted, ui::Align::Left, mf);
                Rect dec_r{sx_p + sw - 74.0f, cy + 1.0f, 18.0f, 13.0f};
                Rect inc_r{sx_p + sw - 26.0f, cy + 1.0f, 18.0f, 13.0f};
                hit_regions_.push_back({HitKind::HudScaleStep, selected_module_, -1, dec_r});
                hit_regions_.push_back({HitKind::HudScaleStep, selected_module_, 1, inc_r});
                gfx_rounded_box(dec_r.x, dec_r.y, dec_r.w, dec_r.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_card);
                gfx_text(dec_r.x + dec_r.w * 0.5f, dec_r.y + 2.0f, "-", 8.0f, pal::text_primary, ui::Align::Center, mf);
                gfx_text(sx_p + sw - 41.0f, cy + 3.0f, std::format("{:.1f}x", m.hud.scale), 7.0f, pal::text_primary, ui::Align::Center, mf);
                gfx_rounded_box(inc_r.x, inc_r.y, inc_r.w, inc_r.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_card);
                gfx_text(inc_r.x + inc_r.w * 0.5f, inc_r.y + 2.0f, "+", 8.0f, pal::text_primary, ui::Align::Center, mf);
            }
            cy += 17.0f;
        }
        for (int si = 0; si < static_cast<int>(m.settings.size()); ++si) {
            auto& s = m.settings[si];
            if (cy + 16.0f >= sy_p + 22.0f && cy <= max_cy) {
                if (focus_setting_idx_ == si) {
                    gfx_rounded_rect(sx_p + 4.0f, cy - 1.0f, sw - 8.0f, 16.0f, 3.0f, pal::accent.with_alpha(32));
                    gfx_rect(sx_p + 4.0f, cy + 1.0f, 2.0f, 12.0f, pal::accent);
                }
                gfx_text(sx_p + 8.0f, cy + 3.0f, gfx_truncate(s.name, sw - 88.0f, 7.5f, mf), 7.5f, pal::text_muted, ui::Align::Left, mf);
                if (s.kind == SettingKind::Bool) {
                    Rect sr{sx_p + sw - 34.0f, cy + 1.0f, 24.0f, 12.0f};
                    hit_regions_.push_back({HitKind::SettingBool, selected_module_, si, sr});
                    gfx_rounded_box(sr.x, sr.y, sr.w, sr.h, 6.0f, 1.0f, pal::border_subtle,
                                    s.bval ? theme_cfg_.palette.toggle_on : theme_cfg_.palette.toggle_off);
                    gfx_rounded_rect(s.bval ? (sr.x + 13.0f) : (sr.x + 2.0f), sr.y + 2.0f, 8.0f, 8.0f, 4.0f,
                                     s.bval ? theme_cfg_.palette.toggle_on_dot : pal::text_muted);
                } else if (s.kind == SettingKind::Float) {
                    Rect sl_r{sx_p + sw - 76.0f, cy + 4.0f, 44.0f, 6.0f};
                    hit_regions_.push_back({HitKind::SettingSlider, selected_module_, si, {sl_r.x, cy, sl_r.w, 14.0f}});
                    float frac = std::clamp((s.fval - s.fmin) / std::max(0.001f, s.fmax - s.fmin), 0.0f, 1.0f);
                    render_slider_knob(sl_r.x, sl_r.y, sl_r.w, sl_r.h, frac, pal::bg_input, pal::accent, pal::text_primary);
                    gfx_text(sx_p + sw - 8.0f, cy + 3.0f, std::format("{:.1f}", s.fval), 7.0f, pal::text_primary, ui::Align::Right, mf);
                } else if (s.kind == SettingKind::Choice && !s.choices.empty()) {
                    Rect cr{sx_p + sw - 76.0f, cy, 68.0f, 14.0f};
                    hit_regions_.push_back({HitKind::SettingChoice, selected_module_, si, cr});
                    gfx_rounded_box(cr.x, cr.y, cr.w, cr.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_card);
                    gfx_text(cr.x + cr.w * 0.5f, cr.y + 3.0f, gfx_truncate(s.choices[s.choice_idx % s.choices.size()], cr.w - 8.0f, 7.0f, mf),
                             7.0f, pal::text_primary, ui::Align::Center, mf);
                } else if (s.kind == SettingKind::Color) {
                    Rect cr{sx_p + sw - 28.0f, cy + 1.0f, 20.0f, 12.0f};
                    hit_regions_.push_back({HitKind::SettingColor, selected_module_, si, cr});
                    gfx_rounded_box(cr.x, cr.y, cr.w, cr.h, 3.0f, 1.0f, pal::border_subtle, s.color_val);
                } else if (s.kind == SettingKind::Text && modules_[selected_module_].id == "skin_stealer" && s.name == "Steal Key") {
                    Rect kb_r{sx_p + sw - 64.0f, cy, 56.0f, 14.0f};
                    hit_regions_.push_back({HitKind::SkinStealKeyCapture, selected_module_, si, kb_r});
                    gfx_rounded_box(kb_r.x, kb_r.y, kb_r.w, kb_r.h, 3.0f, 1.0f,
                                    capturing_steal_key_ ? pal::accent : pal::border_subtle, pal::bg_input);
                    std::string kdisp = capturing_steal_key_ ? "Press..." : (s.sval.empty() ? "NONE" : s.sval);
                    gfx_text(kb_r.x + kb_r.w * 0.5f, kb_r.y + 3.0f, kdisp, 7.0f,
                             capturing_steal_key_ ? pal::accent : pal::text_primary, ui::Align::Center, mf);
                } else if (s.kind == SettingKind::Text) {
                    Rect tx_r{sx_p + sw - 118.0f, cy, 110.0f, 14.0f};
                    bool active_tx = (editing_setting_mod_ == selected_module_ && editing_setting_idx_ == si);
                    hit_regions_.push_back({HitKind::SettingText, selected_module_, si, tx_r});
                    gfx_rounded_box(tx_r.x, tx_r.y, tx_r.w, tx_r.h, 3.0f, 1.0f,
                                    active_tx ? pal::accent : pal::border_subtle, pal::bg_input);
                    std::string disp = s.sval.empty() ? "..." : s.sval;
                    gfx_text(tx_r.x + 4.0f, tx_r.y + 3.0f, gfx_truncate(disp, tx_r.w - 8.0f, 7.0f, mf),
                             7.0f, s.sval.empty() ? pal::text_faint : pal::text_primary, ui::Align::Left, mf);
                    if (active_tx && std::fmod(now_, 1.0) < 0.52) {
                        size_t cur = std::min(text_cursor_, s.sval.size());
                        float cx_pos = tx_r.x + 4.0f + gfx_text_width(std::string_view(s.sval).substr(0, cur), 7.0f, mf);
                        float max_cx = tx_r.x + tx_r.w - 4.0f;
                        gfx_rect(std::min(cx_pos, max_cx), tx_r.y + 2.5f, 1.0f, tx_r.h - 5.0f, pal::accent);
                    }
                }
            }
            cy += 17.0f;
        }
        insp_max_scroll_ = std::max(0.0f, (cy - content_start) - (max_cy - (sy_p + 24.0f)));
        gfx_unclip(gw, gh);
    }

    // 5. Help Tooltip (?)
    if (sculpt_help_open_) {
        const float hw = 224.0f, hh = 76.0f;
        const float hx = right_side ? (rail_x - hw - 10.0f) : (gw - hw - 12.0f), hy = 36.0f;
        render_themed_box(hx, hy, hw, hh, 5.0f, 1.0f, pal::border_subtle, pal::bg_obsidian, false);
        gfx_text(hx + 8.0f, hy + 7.0f, "Edit HUD", 8.0f, pal::accent, ui::Align::Left, mf);
        gfx_text(hx + 8.0f, hy + 19.0f, "- Drag widgets to move, scroll or drag corners to scale", 6.8f, pal::text_muted, ui::Align::Left, mf);
        gfx_text(hx + 8.0f, hy + 30.0f, "- Click widget for inline settings", 6.8f, pal::text_muted, ui::Align::Left, mf);
        gfx_text(hx + 8.0f, hy + 41.0f, "- Right-click widget or rail icon for compact menu", 6.8f, pal::text_muted, ui::Align::Left, mf);
        gfx_text(hx + 8.0f, hy + 52.0f, "- Drag from rail to spawn / toggle off via menu", 6.8f, pal::text_muted, ui::Align::Left, mf);
    }

    // 6. Compact Context Menu on Right-Click Widget / Rail Icon
    if (ctx_menu_open_)
        render_context_menu_gfx(gw, gh);
}

void PerlexPlugin::render_modal_gfx(int gw_i, int gh_i) {
    const float gw = static_cast<float>(gw_i > 0 ? gw_i : 640);
    const float gh = static_cast<float>(gh_i > 0 ? gh_i : 360);
    const float saved_alpha = ui_alpha_;
    render_background_fx(gw, gh);
    if (mode_anim_ < 0.99f) {
        ui_alpha_ = saved_alpha * (1.0f - mode_anim_);
        render_modules_gfx(gw, gh);
    }
    if (mode_anim_ > 0.01f) {
        ui_alpha_ = saved_alpha * mode_anim_;
        render_sculpt_gfx(gw, gh);
    }
    ui_alpha_ = saved_alpha;

    if (open_choice_mod_ == -2) {
        auto names = available_font_names();
        if (!names.empty()) {
            const int mf = active_menu_font_id();
            const float ih = 14.0f;
            const float dw = std::max(open_choice_rect_.w, 96.0f);
            const float dh = static_cast<float>(names.size()) * ih + 4.0f;
            const float dx = std::clamp(open_choice_rect_.x, 4.0f, std::max(4.0f, gw - dw - 4.0f));
            float dy = open_choice_rect_.y + open_choice_rect_.h + 2.0f;
            if (dy + dh > gh - 4.0f)
                dy = std::max(4.0f, open_choice_rect_.y - dh - 2.0f);
            gfx_rounded_rect(dx + 1.5f, dy + 2.0f, dw, dh, 3.5f, Rgba(0, 0, 0, 100));
            gfx_rounded_box(dx, dy, dw, dh, 3.5f, 1.0f, theme_cfg_.palette.border_active, pal::bg_obsidian);
            for (int ci = 0; ci < static_cast<int>(names.size()); ++ci) {
                Rect ir{dx + 2.0f, dy + 2.0f + ci * ih, dw - 4.0f, ih};
                bool hov = ir.contains(last_mx_, last_my_);
                bool act = (names[ci] == theme_cfg_.style.menu_font_name);
                hit_regions_.push_back({HitKind::SettingChoiceItem, -2, ci, ir});
                if (act || hov)
                    gfx_rounded_rect(ir.x, ir.y, ir.w, ir.h, 2.5f, act ? theme_cfg_.palette.toggle_on : pal::bg_card_hover);
                gfx_text(ir.x + 5.0f, ir.y + 3.0f, gfx_truncate(names[ci], ir.w - 8.0f, 7.2f, mf),
                         7.2f, act ? pal::accent : pal::text_primary, ui::Align::Left, mf);
            }
        }
    } else if (open_choice_mod_ >= 0 && open_choice_mod_ < static_cast<int>(modules_.size())) {
        const auto& m = modules_[open_choice_mod_];
        if (open_choice_idx_ >= 0 && open_choice_idx_ < static_cast<int>(m.settings.size())) {
            const auto& s = m.settings[open_choice_idx_];
            if (s.kind == SettingKind::Choice && !s.choices.empty()) {
                const int mf = active_menu_font_id();
                const float ih = 14.0f;
                const float dw = std::max(open_choice_rect_.w, 72.0f);
                const float dh = static_cast<float>(s.choices.size()) * ih + 4.0f;
                const float dx = std::clamp(open_choice_rect_.x, 4.0f, std::max(4.0f, gw - dw - 4.0f));
                float dy = open_choice_rect_.y + open_choice_rect_.h + 2.0f;
                if (dy + dh > gh - 4.0f)
                    dy = std::max(4.0f, open_choice_rect_.y - dh - 2.0f);
                gfx_rounded_rect(dx + 1.5f, dy + 2.0f, dw, dh, 3.5f, Rgba(0, 0, 0, 100));
                gfx_rounded_box(dx, dy, dw, dh, 3.5f, 1.0f, theme_cfg_.palette.border_active, pal::bg_obsidian);
                for (int ci = 0; ci < static_cast<int>(s.choices.size()); ++ci) {
                    Rect ir{dx + 2.0f, dy + 2.0f + ci * ih, dw - 4.0f, ih};
                    bool hov = ir.contains(last_mx_, last_my_);
                    bool act = (ci == s.choice_idx);
                    hit_regions_.push_back({HitKind::SettingChoiceItem, open_choice_mod_, ci, ir});
                    if (act || hov)
                        gfx_rounded_rect(ir.x, ir.y, ir.w, ir.h, 2.5f, act ? theme_cfg_.palette.toggle_on : pal::bg_card_hover);
                    gfx_text(ir.x + 5.0f, ir.y + 3.0f, gfx_truncate(s.choices[ci], ir.w - 8.0f, 7.2f, mf),
                             7.2f, act ? pal::accent : pal::text_primary, ui::Align::Left, mf);
                }
            }
        }
    }
    if (import_font_open_) {
        render_import_font_modal(gw, gh);
    }
}

void PerlexPlugin::render_modules_gfx(float gw, float gh) {
    const int mf = active_menu_font_id();
    const float anim_sc = 0.96f + 0.04f * ui_alpha_;
#ifdef PERLEX_TOUCH
    const float base_w = std::clamp((gw - 12.0f) * ui_scale_, std::min(gw - 8.0f, 300.0f), gw - 12.0f);
    const float base_h = std::clamp((gh - 12.0f) * ui_scale_, std::min(gh - 8.0f, 220.0f), gh - 12.0f);
#else
    const float base_w = std::clamp(std::min(gw - 16.0f, gw * 0.604f) * ui_scale_, 360.0f, gw - 16.0f);
    const float base_h = std::clamp((gh - 16.0f) * ui_scale_, 260.0f, gh - 16.0f);
#endif
    const float total_w = base_w * anim_sc;
    const float total_h = base_h * anim_sc;
    const float left_x = (gw - total_w) * 0.5f;
    const float top_y = (gh - total_h) * 0.5f;
    const float bar_h = 22.0f;

    // 1. Top Command Bar (compact)
    render_themed_box(left_x, top_y, total_w, bar_h, 8.0f, 1.0f, pal::border_subtle, pal::bg_obsidian, false);
    const float logo_sz = 12.0f * ui_scale_;
    gfx_icon(left_x + 7.0f, top_y + (bar_h - logo_sz) * 0.5f, logo_sz, logo_sz, "perlex_logo_512", pal::text_primary);
    gfx_text(left_x + 7.0f + logo_sz + 0.5f, top_y + (bar_h - 8.0f * ui_scale_) * 0.5f, "ERLEX", 8.0f * ui_scale_, pal::text_primary, ui::Align::Left, mf);
    const float badge_x = left_x + 7.0f + logo_sz + gfx_text_width("ERLEX", 8.0f * ui_scale_, mf) + 6.0f;
    gfx_text(badge_x, top_y + (bar_h - 6.8f * ui_scale_) * 0.5f, std::format("{}/{} ON", count_enabled(), modules_.size()), 6.8f * ui_scale_, pal::text_muted, ui::Align::Left, mf);

    // Right-side controls: Clock, Cards | Sculpt mode toggle, Close
    const float ctrl_h = 15.0f * ui_scale_;
    const float ctrl_y = top_y + (bar_h - ctrl_h) * 0.5f;
    Rect close_r{left_x + total_w - 21.0f, ctrl_y, 15.0f, ctrl_h};
    Rect sculpt_r{close_r.x - 42.0f, ctrl_y, 38.0f, ctrl_h};
    Rect cards_r{sculpt_r.x - 40.0f, ctrl_y, 38.0f, ctrl_h};
    Rect plus_r{cards_r.x - 18.0f, ctrl_y, 14.0f, ctrl_h};
    Rect minus_r{plus_r.x - 16.0f, ctrl_y, 14.0f, ctrl_h};
    const float clk_x = minus_r.x - 28.0f;

    // Compact Search pill
    const float search_w = std::clamp(clk_x - (left_x + 92.0f * ui_scale_) - 8.0f, 76.0f, 150.0f);
    const float search_x = clk_x - search_w - 8.0f;
    Rect search_r{search_x, ctrl_y, search_w, ctrl_h};
    if (!search_.empty()) {
        Rect clr_r{search_r.x + search_r.w - ctrl_h, search_r.y, ctrl_h, ctrl_h};
        hit_regions_.push_back({HitKind::SearchClear, 0, 0, clr_r});
    }
    hit_regions_.push_back({HitKind::SearchBox, 0, 0, search_r});
    gfx_rounded_box(search_r.x, search_r.y, search_r.w, search_r.h, 4.0f, 1.0f,
                    search_focused_ ? pal::accent : pal::border_subtle, pal::bg_input);
    gfx_icon(search_r.x + 5.0f, search_r.y + (ctrl_h - 8.5f) * 0.5f, 8.5f, 8.5f, "search", pal::text_muted);
    const float s_max_w = search_r.w - (search_.empty() ? 22.0f : (22.0f + ctrl_h));
    std::string s_disp = search_.empty() ? "Search modules..." : gfx_truncate(search_, s_max_w, 8.5f, mf);
    gfx_text(search_r.x + 17.0f, search_r.y + (ctrl_h - 8.5f) * 0.5f, s_disp, 8.5f,
             search_.empty() ? pal::text_faint : pal::text_primary, ui::Align::Left, mf);
    if (!search_.empty()) {
        Rect clr_r{search_r.x + search_r.w - ctrl_h, search_r.y, ctrl_h, ctrl_h};
        gfx_icon(clr_r.x + (ctrl_h - 7.0f) * 0.5f, clr_r.y + (ctrl_h - 7.0f) * 0.5f, 7.0f, 7.0f, "close", pal::text_muted);
    }
    if (search_focused_ && editing_hex_slot_ < 0 && editing_setting_mod_ < 0 && editing_slider_mod_ < 0 &&
        !import_font_input_focused_ && std::fmod(now_, 1.0) < 0.5) {
        size_t cpos = std::min(text_cursor_, search_.size());
        float cx = search_r.x + 17.0f + gfx_text_width(std::string_view(search_).substr(0, cpos), 8.5f, mf);
        float max_cx = search_r.x + search_r.w - (search_.empty() ? 5.0f : (ctrl_h + 3.0f));
        gfx_rect(std::min(cx, max_cx), search_r.y + 3.0f, 1.0f, ctrl_h - 6.0f, pal::text_primary);
    }

    hit_regions_.push_back({HitKind::NavPage, static_cast<int>(Page::Cards), 0, cards_r});
    hit_regions_.push_back({HitKind::NavPage, static_cast<int>(Page::Sculpt), 0, sculpt_r});
    hit_regions_.push_back({HitKind::CloseMenu, 0, 0, close_r});

    render_themed_box(cards_r.x, cards_r.y, cards_r.w, cards_r.h, 4.0f, 1.0f, pal::accent,
                      theme_cfg_.palette.toggle_on, true);
    gfx_text(cards_r.x + cards_r.w * 0.5f, cards_r.y + 3.0f, "Menu", 8.0f, pal::text_primary, ui::Align::Center, mf);

    render_themed_box(sculpt_r.x, sculpt_r.y, sculpt_r.w, sculpt_r.h, 4.0f, 1.0f, pal::border_subtle,
                      sculpt_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_lift, false);
    gfx_text(sculpt_r.x + sculpt_r.w * 0.5f, sculpt_r.y + 3.0f, "Edit HUD", 8.0f, pal::text_muted, ui::Align::Center, mf);

    gfx_rounded_box(close_r.x, close_r.y, close_r.w, close_r.h, 4.0f, 1.0f, pal::border_subtle,
                    close_r.contains(last_mx_, last_my_) ? pal::status_danger : pal::bg_card);
    gfx_icon(close_r.x + 3.5f, close_r.y + 3.5f, 8.0f, 8.0f, "close", pal::text_primary);

    // 2. Minimal Tab Strip (All / Settings) + Reset
    const float cat_y = top_y + bar_h + 4.0f;
    float px = left_x;
    const struct { Category cat; std::string_view label; } tabs[2] = {
        {Category::All, "All"},
        {Category::Theme, "Settings"},
    };
    for (const auto& t : tabs) {
        float pw = std::max(34.0f, gfx_text_width(t.label, 8.0f, mf) + 14.0f);
        bool active = (filter_cat_ == t.cat || (t.cat == Category::Theme && filter_cat_ == Category::Settings));
        Rect cat_r{px, cat_y, pw, 14.0f};
        hit_regions_.push_back({HitKind::CategoryTab, static_cast<int>(t.cat), 0, cat_r});
        render_themed_box(px, cat_y, pw, 14.0f, 4.0f, 1.0f,
                          active ? pal::accent : pal::border_subtle,
                          active ? theme_cfg_.palette.toggle_on : (cat_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_card), active);
        gfx_text(px + pw * 0.5f, cat_y + 2.5f, t.label, 8.0f,
                 active ? pal::text_primary : pal::text_muted, ui::Align::Center, mf);
        px += pw + 4.0f;
    }
    Rect reset_all_r{left_x + total_w - 36.0f, cat_y, 36.0f, 14.0f};
    hit_regions_.push_back({HitKind::ResetAll, 0, 0, reset_all_r});
    gfx_rounded_box(reset_all_r.x, reset_all_r.y, reset_all_r.w, reset_all_r.h, 4.0f, 1.0f, pal::border_subtle,
                    reset_all_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_card);
    gfx_text(reset_all_r.x + reset_all_r.w * 0.5f, reset_all_r.y + 2.5f, "Reset", 8.0f, pal::text_muted, ui::Align::Center, mf);

    // 3. Split Area: Floating Body Container + Smooth Slide-Out Settings Inspector
    const float footer_h = 0.0f;
    const float body_y = cat_y + 17.0f;
    const float body_h = std::max(140.0f, (top_y + total_h - footer_h) - body_y);
#ifdef PERLEX_TOUCH
    slide_over_insp_ = true;
    const float insp_w = std::min(total_w - 16.0f, 190.0f * ui_scale_);
#else
    slide_over_insp_ = false;
    const float insp_w = 148.0f * ui_scale_;
#endif
    const float grid_w = slide_over_insp_ ? total_w : (total_w - split_anim_ * (insp_w + 6.0f));
    panel_bounds_ = {left_x, top_y, total_w, total_h};

    render_themed_box(left_x, body_y, grid_w, body_h, 11.0f, 1.0f, pal::border_subtle, pal::bg_obsidian, false);

    const float pad = 8.0f;
    const float sb_w = 5.0f;
    const float list_x = left_x + pad;
    const float list_y = body_y + pad;
    const float list_w = grid_w - pad * 2.0f - sb_w - 4.0f;
    const float list_h = body_h - pad * 2.0f;

    if (filter_cat_ == Category::Theme || filter_cat_ == Category::Settings) {
        grid_max_scroll_ = 0.0f;
        render_settings_tab(list_x, list_y, list_w + sb_w + 4.0f, list_h);
        if (theme_subtab_ == 1) {
            // Live Rail Side Preview along the configured screen edge (Left vs Right)
            const float pr_w = 26.0f;
            const float pr_h = std::min(156.0f, gh - 72.0f);
            const bool rr = theme_cfg_.behavior.rail_right;
            const float pr_x = rr ? (gw - pr_w - 8.0f) : 8.0f;
            const float pr_y = (gh - pr_h) * 0.5f;
            if ((rr && pr_x > left_x + total_w + 4.0f) || (!rr && pr_x + pr_w + 4.0f < left_x)) {
                render_themed_box(pr_x, pr_y, pr_w, pr_h, theme_cfg_.style.radius, 1.0f,
                                  pal::accent, pal::bg_sidebar, true);
                gfx_text(pr_x + pr_w * 0.5f, pr_y + 4.0f, rr ? "<<" : ">>", 6.5f, pal::accent, ui::Align::Center, mf);
                static constexpr const char* kPreviewIcons[5] = {"fps", "cps", "ping", "keystrokes", "armor"};
                for (int k = 0; k < 5; ++k) {
                    float iy = pr_y + 18.0f + k * 23.0f;
                    if (iy + 18.0f > pr_y + pr_h - 14.0f) break;
                    bool active_tile = (k < 2);
                    gfx_rounded_box(pr_x + 3.0f, iy, 20.0f, 18.0f, 3.0f, 1.0f,
                                    active_tile ? pal::accent : pal::border_subtle,
                                    active_tile ? theme_cfg_.palette.toggle_on : pal::bg_card);
                    gfx_icon(pr_x + 8.0f, iy + 4.0f, 10.0f, 10.0f, kPreviewIcons[k],
                             active_tile ? pal::accent : pal::text_primary);
                }
                gfx_text(pr_x + pr_w * 0.5f, pr_y + pr_h - 10.0f, rr ? "RIGHT" : "LEFT", 5.8f, pal::text_muted, ui::Align::Center, mf);
            }
        }
    } else {
        auto all_items = filtered_modules();
        std::vector<int> pinned_items, main_items;
        for (int idx : all_items) {
            if (search_.empty() && modules_[idx].favorite)
                pinned_items.push_back(idx);
            else
                main_items.push_back(idx);
        }
#ifdef PERLEX_TOUCH
        const bool narrow_grid = true;
#else
        const bool narrow_grid = (list_w < 340.0f);
#endif
        const int cols = (split_anim_ > 0.45f)
                             ? (list_w < 220.0f ? 1 : 2)
                             : (list_w < 300.0f ? 2 : (list_w < 440.0f ? 3 : 4));
        const float gap = narrow_grid ? 4.0f : 3.5f;
        const float card_w = (list_w - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
        const float card_h = narrow_grid ? 28.0f : 24.5f;
        last_grid_cols_ = cols;
        last_list_h_ = list_h;
        last_grid_order_.clear();
        last_card_spans_.clear();
        auto rows_for = [&](size_t n) -> int { return n == 0 ? 0 : static_cast<int>((n + cols - 1) / cols); };
        const float pinned_hdr_h = pinned_items.empty() ? 0.0f : 14.0f;
        const float pinned_h = pinned_items.empty() ? 0.0f : (pinned_hdr_h + rows_for(pinned_items.size()) * (card_h + gap) + 4.0f);
        const float main_hdr_h = (!pinned_items.empty() && !main_items.empty()) ? 14.0f : 0.0f;
        const float main_h = main_hdr_h + rows_for(main_items.size()) * (card_h + gap);
        const float content_h = pinned_h + main_h;
        grid_max_scroll_ = std::max(0.0f, content_h - list_h);
        const float vis_scroll = std::clamp(scroll_y_, -18.0f, grid_max_scroll_ + 18.0f);

        gfx_clip(left_x + 2.0f, list_y, grid_w - 4.0f, list_h);
        auto draw_card = [&](int idx, int order_idx, float cx, float cy) {
            if (cy + card_h < list_y || cy > list_y + list_h)
                return;
            const auto& m = modules_[idx];
            Rect cr{cx, cy, card_w, card_h};
            bool hover = cr.contains(last_mx_, last_my_);
            bool focused = (focus_card_idx_ == order_idx && !insp_open_);
            bool sel = (idx == (insp_open_ ? selected_module_ : closing_module_));
            bool blocked = (m.compat == Compat::No);

            Rgba border_col = focused ? pal::accent
                              : ((m.enabled && !blocked) ? pal::accent
                              : (sel ? theme_cfg_.palette.border_active
                              : (hover ? pal::text_faint : pal::border_subtle)));
            Rgba fill_col = hover ? pal::bg_card_hover : pal::bg_card;
            render_themed_box(cx, cy, card_w, card_h, 7.0f, focused ? 1.5f : 1.0f, border_col, fill_col, (m.enabled && !blocked) || focused);

            Rgba led_col = blocked ? pal::text_faint : (m.enabled ? pal::accent : pal::bg_lift);
            gfx_rounded_rect(cx + 5.0f, cy + 5.5f, 4.0f, 4.0f, 2.0f, led_col);

            gfx_icon(cx + 12.0f, cy + 3.5f, 9.5f, 9.5f, m.icon, m.enabled ? pal::text_primary : pal::text_muted);

#ifdef PERLEX_TOUCH
            Rect gear_r{cx + card_w - 18.0f, cy + 2.0f, 15.0f, 15.0f};
            gfx_rounded_rect(gear_r.x + 2.0f, gear_r.y + 2.0f, gear_r.w - 4.0f, gear_r.h - 4.0f, 2.5f,
                             sel ? pal::accent.with_alpha(55) : pal::bg_lift);
            Rgba dot_col = blocked ? pal::text_faint : (m.enabled ? pal::accent : pal::text_muted);
            gfx_rounded_rect(gear_r.x + 6.0f, gear_r.y + 6.0f, 3.0f, 3.0f, 1.5f, dot_col);

            Rect star_r{gear_r.x - 16.0f, cy + 2.0f, 15.0f, 15.0f};
            {
                float pop = 1.0f + 0.35f * std::sin(m.star_pop * 3.1415926f);
                float isz = 9.5f * pop;
                float ioff = (15.0f - isz) * 0.5f;
                Rgba scol = m.favorite ? pal::accent : (m.star_pop > 0.0f ? pal::text_primary : pal::text_faint);
                gfx_icon(star_r.x + ioff, star_r.y + ioff, isz, isz,
                         m.favorite ? "star_on" : "star_off", scol);
            }
#else
            Rect gear_r{cx + card_w - 14.0f, cy + 3.0f, 10.0f, 10.0f};
            gfx_rounded_rect(gear_r.x, gear_r.y, gear_r.w, gear_r.h, 2.5f,
                             sel ? pal::accent.with_alpha(55) : pal::bg_lift);
            Rgba dot_col = blocked ? pal::text_faint : (m.enabled ? pal::accent : pal::text_muted);
            gfx_rounded_rect(gear_r.x + 3.5f, gear_r.y + 3.5f, 3.0f, 3.0f, 1.5f, dot_col);

            Rect star_r{gear_r.x - 14.0f, cy + 2.5f, 12.0f, 12.0f};
            if (m.favorite || hover || m.star_pop > 0.0f) {
                float pop = 1.0f + 0.35f * std::sin(m.star_pop * 3.1415926f);
                float isz = 9.5f * pop;
                float ioff = (12.0f - isz) * 0.5f;
                Rgba scol = m.favorite ? pal::accent : (m.star_pop > 0.0f ? pal::text_primary : pal::text_muted);
                gfx_icon(star_r.x + ioff, star_r.y + ioff, isz, isz,
                         m.favorite ? "star_on" : "star_off", scol);
            }
#endif

            std::string label = gfx_truncate(m.name, card_w - 12.0f, module_font_size_, mf);
            gfx_text(cx + 6.0f, cy + 13.5f, label, module_font_size_, m.enabled ? pal::text_primary : pal::text_muted, ui::Align::Left, mf);

            Rect vis_cr{cr.x, std::max(cr.y, list_y), cr.w, std::min(cr.y + cr.h, list_y + list_h) - std::max(cr.y, list_y)};
            if (vis_cr.h > 2.0f && !(slide_over_insp_ && insp_open_)) {
                hit_regions_.push_back({HitKind::ModuleStar, idx, 0, star_r});
                hit_regions_.push_back({HitKind::ModuleSettings, idx, 0, gear_r});
                hit_regions_.push_back({HitKind::ModuleToggle, idx, 0, vis_cr});
            }
        };

        float cur_y = list_y - vis_scroll;
        int order_i = 0;
        if (!pinned_items.empty()) {
            if (cur_y + 12.0f >= list_y && cur_y <= list_y + list_h)
                gfx_text(list_x + 2.0f, cur_y + 1.0f, "PINNED", 8.5f, pal::accent, ui::Align::Left, mf);
            cur_y += pinned_hdr_h;
            for (size_t k = 0; k < pinned_items.size(); ++k) {
                float ry_rel = (cur_y - list_y + vis_scroll) + static_cast<float>(k / cols) * (card_h + gap);
                last_grid_order_.push_back(pinned_items[k]);
                last_card_spans_.push_back({ry_rel, ry_rel + card_h});
                draw_card(pinned_items[k], order_i++,
                          list_x + static_cast<float>(k % cols) * (card_w + gap),
                          cur_y + static_cast<float>(k / cols) * (card_h + gap));
            }
            cur_y += rows_for(pinned_items.size()) * (card_h + gap) + 4.0f;
        }
        if (main_hdr_h > 0.0f) {
            if (cur_y + 12.0f >= list_y && cur_y <= list_y + list_h)
                gfx_text(list_x + 2.0f, cur_y + 1.0f, "MODULES", 8.5f, pal::text_faint, ui::Align::Left, mf);
            cur_y += main_hdr_h;
        }
        for (size_t k = 0; k < main_items.size(); ++k) {
            float ry_rel = (cur_y - list_y + vis_scroll) + static_cast<float>(k / cols) * (card_h + gap);
            last_grid_order_.push_back(main_items[k]);
            last_card_spans_.push_back({ry_rel, ry_rel + card_h});
            draw_card(main_items[k], order_i++,
                      list_x + static_cast<float>(k % cols) * (card_w + gap),
                      cur_y + static_cast<float>(k / cols) * (card_h + gap));
        }
        gfx_unclip(gw, gh);

        if (grid_max_scroll_ > 1.0f) {
            float sb_x = left_x + grid_w - pad - sb_w + 2.0f;
            gfx_rounded_rect(sb_x, list_y, 4.0f, list_h, 2.0f, pal::bg_input);
            float thumb_h = std::max(24.0f, list_h * (list_h / std::max(list_h, content_h)));
            float sb_frac = std::clamp(vis_scroll / grid_max_scroll_, 0.0f, 1.0f);
            float thumb_y = list_y + (list_h - thumb_h) * sb_frac;
            gfx_rounded_rect(sb_x, thumb_y, 4.0f, thumb_h, 2.0f, pal::bg_lift);
        }
    }

    // 4. Right Settings Inspector Panel (slides + clips smoothly with split_anim_)
    const int insp_idx = insp_open_ ? selected_module_ : closing_module_;
    if (insp_idx >= 0 && insp_idx < static_cast<int>(modules_.size()) && split_anim_ > 0.03f) {
        if (slide_over_insp_) {
            gfx_rounded_rect(left_x, body_y, total_w, body_h, 11.0f,
                             Rgba(0, 0, 0, static_cast<uint8_t>(110.0f * split_anim_)));
        }
        float vis_w = insp_w * split_anim_;
        float dx = left_x + total_w - vis_w;
        float dy = body_y;
        insp_bounds_ = {dx, dy, vis_w, body_h};
        auto& m = modules_[insp_idx];
        gfx_clip(dx, dy, vis_w, body_h);
        gfx_rounded_box(dx, dy, insp_w, body_h, 10.0f, 1.0f, pal::border_subtle, pal::bg_obsidian);

        gfx_icon(dx + 10.0f, dy + 9.0f, 14.0f, 14.0f, m.icon, pal::accent);
        gfx_text(dx + 28.0f, dy + 8.0f, gfx_truncate(m.name, insp_w - 86.0f, 10.5f, mf), 10.5f, pal::text_primary, ui::Align::Left, mf);
        std::string_view cat_lbl = category_name(m.category);
        float chip_w = gfx_text_width(cat_lbl, 8.0f, mf) + 8.0f;
        gfx_rounded_rect(dx + 28.0f, dy + 21.0f, chip_w, 11.0f, 3.0f, pal::bg_lift);
        gfx_text(dx + 32.0f, dy + 22.0f, cat_lbl, 8.0f, pal::text_muted, ui::Align::Left, mf);

        Rect itog_r{dx + insp_w - 52.0f, dy + 8.0f, 26.0f, 15.0f};
#ifdef PERLEX_TOUCH
        Rect iclose_r{dx + insp_w - 22.0f, dy + 7.0f, 18.0f, 18.0f};
#else
        Rect iclose_r{dx + insp_w - 19.0f, dy + 9.0f, 14.0f, 14.0f};
#endif
        if (insp_open_) {
            hit_regions_.push_back({HitKind::ModuleToggle, insp_idx, 0, itog_r});
            hit_regions_.push_back({HitKind::SettingsClose, 0, 0, iclose_r});
        }

        gfx_rounded_rect(itog_r.x, itog_r.y, itog_r.w, itog_r.h, 7.0f, lerp_rgba(pal::bg_lift, pal::accent, m.toggle_anim));
        float knob_x = (itog_r.x + 2.0f) + m.toggle_anim * (itog_r.w - 14.0f);
        gfx_rounded_rect(knob_x, itog_r.y + 2.0f, 10.0f, 10.0f, 5.0f,
                         lerp_rgba(pal::text_muted, pal::bg_obsidian, m.toggle_anim));

        gfx_rounded_rect(iclose_r.x, iclose_r.y, iclose_r.w, iclose_r.h, 4.0f, pal::bg_card);
        gfx_icon(iclose_r.x + 2.5f, iclose_r.y + 2.5f, 9.0f, 9.0f, "close", pal::text_muted);

        gfx_rect(dx + 10.0f, dy + 36.0f, insp_w - 20.0f, 1.0f, pal::border_subtle);

        float body_top = dy + 40.0f;
        if (m.hud.is_hud || m.id == "crosshair") {
            float prev_h = (m.id == "keystrokes") ? 60.0f : 44.0f;
            render_inspector_preview(dx + 10.0f, body_top, insp_w - 20.0f, prev_h, m);
            gfx_clip(dx, dy, vis_w, body_h);
            body_top += prev_h + 6.0f;
        }

        float sy = body_top + 2.0f - insp_scroll_;
        const float sy_top = body_top;
        const float sy_bot = dy + body_h - 26.0f;
        gfx_clip(dx + 2.0f, sy_top, std::max(1.0f, vis_w - 4.0f), std::max(1.0f, sy_bot - sy_top));

        float desc_h = gfx_wrap_text(dx + 10.0f, sy, m.desc, insp_w - 20.0f, 8.5f, pal::text_muted, 11.0f);
        sy += std::max(12.0f, desc_h) + 5.0f;

        gfx_text(dx + 10.0f, sy + 2.5f, "BIND", 8.5f, pal::text_faint);
        Rect bind_r{dx + 38.0f, sy, 52.0f, 15.0f};
        Rect mode_r{dx + insp_w - 54.0f, sy, 44.0f, 15.0f};
        if (insp_open_) {
            hit_regions_.push_back({HitKind::BindCapture, insp_idx, 0, bind_r});
            hit_regions_.push_back({HitKind::BindModeToggle, insp_idx, 0, mode_r});
        }
        gfx_rounded_box(bind_r.x, bind_r.y, bind_r.w, bind_r.h, 4.0f, 1.0f,
                        (capturing_module_ == insp_idx) ? pal::accent : pal::border_subtle, pal::bg_input);
        std::string bdisp = (capturing_module_ == insp_idx) ? "Press..." : m.bind_key;
        gfx_text(bind_r.x + bind_r.w * 0.5f, bind_r.y + 2.5f, bdisp, 8.5f,
                 (capturing_module_ == insp_idx) ? pal::accent : pal::text_muted, ui::Align::Center);
        gfx_rounded_box(mode_r.x, mode_r.y, mode_r.w, mode_r.h, 4.0f, 1.0f, pal::border_subtle, pal::bg_lift);
        gfx_text(mode_r.x + mode_r.w * 0.5f, mode_r.y + 2.5f, m.hold_mode ? "HOLD" : "TOGGLE", 8.5f, pal::text_primary, ui::Align::Center);
        sy += 20.0f;

        for (size_t i = 0; i < m.settings.size(); ++i) {
            const auto& s = m.settings[i];
            if (m.id == "crosshair" && s.name == "Bitmap") continue;
            if (focus_setting_idx_ == static_cast<int>(i) && insp_open_) {
                float row_h = (s.kind == SettingKind::Text) ? 28.0f : (s.kind == SettingKind::Float ? 26.0f : 16.0f);
                gfx_rounded_rect(dx + 5.0f, sy - 2.0f, insp_w - 10.0f, row_h, 3.0f, pal::accent.with_alpha(30));
                gfx_rect(dx + 5.0f, sy, 2.0f, row_h - 4.0f, pal::accent);
            }
            if (s.kind == SettingKind::Bool) {
                gfx_text(dx + 10.0f, sy + 2.0f, s.name, 9.5f, pal::text_primary);
                Rect br{dx + insp_w - 34.0f, sy, 24.0f, 13.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SettingBool, insp_idx, static_cast<int>(i), br});
                gfx_rounded_rect(br.x, br.y, br.w, br.h, 6.5f, lerp_rgba(pal::bg_lift, pal::accent, s.anim));
                float skx = (br.x + 2.0f) + s.anim * (br.w - 13.0f);
                gfx_rounded_rect(skx, br.y + 2.0f, 9.0f, 9.0f, 4.5f,
                                 lerp_rgba(pal::text_muted, pal::bg_obsidian, s.anim));
                sy += 19.0f;
            } else if (s.kind == SettingKind::Choice) {
                gfx_text(dx + 10.0f, sy + 2.0f, s.name, 9.5f, pal::text_primary);
                std::string_view cval = (!s.choices.empty() && s.choice_idx >= 0 && s.choice_idx < static_cast<int>(s.choices.size()))
                                            ? s.choices[s.choice_idx] : "---";
                float cw = std::max(38.0f, gfx_text_width(cval, 8.5f) + 12.0f);
                Rect cr_pill{dx + insp_w - 10.0f - cw, sy, cw, 14.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SettingChoice, insp_idx, static_cast<int>(i), cr_pill});
                gfx_rounded_box(cr_pill.x, cr_pill.y, cr_pill.w, cr_pill.h, 4.0f, 1.0f, pal::border_subtle, pal::bg_lift);
                gfx_text(cr_pill.x + cr_pill.w * 0.5f, cr_pill.y + 2.0f, cval, 8.5f, pal::text_primary, ui::Align::Center);
                sy += 20.0f;
            } else if (s.kind == SettingKind::Text && m.id == "skin_stealer" && s.name == "Steal Key") {
                gfx_text(dx + 10.0f, sy + 2.5f, s.name, 9.5f, pal::text_primary);
                Rect kb_r{dx + insp_w - 64.0f, sy, 54.0f, 15.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SkinStealKeyCapture, insp_idx, static_cast<int>(i), kb_r});
                gfx_rounded_box(kb_r.x, kb_r.y, kb_r.w, kb_r.h, 4.0f, 1.0f,
                                capturing_steal_key_ ? pal::accent : pal::border_subtle, pal::bg_input);
                std::string kdisp = capturing_steal_key_ ? "Press..." : (s.sval.empty() ? "NONE" : s.sval);
                gfx_text(kb_r.x + kb_r.w * 0.5f, kb_r.y + 2.5f, kdisp, 8.5f,
                         capturing_steal_key_ ? pal::accent : pal::text_primary, ui::Align::Center);
                sy += 20.0f;
            } else if (s.kind == SettingKind::Text) {
                gfx_text(dx + 10.0f, sy, s.name, 9.5f, pal::text_primary);
                Rect tx_r{dx + 10.0f, sy + 12.0f, insp_w - 20.0f, 15.0f};
                bool active_tx = (editing_setting_mod_ == insp_idx && editing_setting_idx_ == static_cast<int>(i));
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SettingText, insp_idx, static_cast<int>(i), tx_r});
                gfx_rounded_box(tx_r.x, tx_r.y, tx_r.w, tx_r.h, 4.0f, 1.0f,
                                active_tx ? pal::accent : pal::border_subtle, pal::bg_input);
                gfx_text(tx_r.x + 5.0f, tx_r.y + 2.5f, gfx_truncate(s.sval.empty() ? "..." : s.sval, tx_r.w - 10.0f, 8.5f),
                         8.5f, s.sval.empty() ? pal::text_faint : pal::text_primary);
                if (active_tx && std::fmod(now_, 1.0) < 0.52) {
                    size_t cur = std::min(text_cursor_, s.sval.size());
                    float cx_pos = tx_r.x + 5.0f + gfx_text_width(std::string_view(s.sval).substr(0, cur), 8.5f);
                    float max_cx = tx_r.x + tx_r.w - 5.0f;
                    gfx_rect(std::min(cx_pos, max_cx), tx_r.y + 3.0f, 1.0f, tx_r.h - 6.0f, pal::accent);
                }
                sy += 31.0f;
            } else if (s.kind == SettingKind::Color) {
                gfx_text(dx + 10.0f, sy + 2.0f, s.name, 9.5f, pal::text_primary);
                Rect sw_r{dx + insp_w - 28.0f, sy, 18.0f, 12.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SettingColor, insp_idx, static_cast<int>(i), sw_r});
                gfx_rounded_box(sw_r.x, sw_r.y, sw_r.w, sw_r.h, 3.0f, 1.0f, pal::border_subtle, s.color_val);
                sy += 18.0f;
                if (expanded_color_mod_ == insp_idx && expanded_color_idx_ == static_cast<int>(i)) {
                    HsvColor hsv = rgb_to_hsv(s.color_val);
                    Rect sv_r{dx + 10.0f, sy, insp_w - 20.0f, 44.0f};
                    if (insp_open_) hit_regions_.push_back({HitKind::SettingColorSV, insp_idx, static_cast<int>(i), sv_r});
                    Rgba pure_hue = hsv_to_rgb({hsv.h, 1.0f, 1.0f}, 255);
                    gfx_grad_quad(sv_r.x, sv_r.y, sv_r.w, sv_r.h, Rgba::white, pure_hue, pure_hue, Rgba::white);
                    gfx_grad_quad(sv_r.x, sv_r.y, sv_r.w, sv_r.h, Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 255), Rgba(0, 0, 0, 255));
                    gfx_rounded_box(sv_r.x + hsv.s * sv_r.w - 3.0f, sv_r.y + (1.0f - hsv.v) * sv_r.h - 3.0f, 6.0f, 6.0f, 3.0f, 1.0f, Rgba::black, Rgba::white);
                    sy += 48.0f;
                    Rect hue_r{dx + 10.0f, sy, insp_w - 20.0f, 9.0f};
                    if (insp_open_) hit_regions_.push_back({HitKind::SettingColorHue, insp_idx, static_cast<int>(i), hue_r});
                    static const Rgba hs[7] = {{255,0,0,255},{255,255,0,255},{0,255,0,255},{0,255,255,255},{0,0,255,255},{255,0,255,255},{255,0,0,255}};
                    for (int b = 0; b < 6; ++b)
                        gfx_grad_quad(hue_r.x + b * (hue_r.w / 6.0f), hue_r.y, hue_r.w / 6.0f, hue_r.h, hs[b], hs[b+1], hs[b+1], hs[b]);
                    gfx_rounded_box(hue_r.x + hsv.h * hue_r.w - 2.0f, hue_r.y - 1.0f, 4.0f, hue_r.h + 2.0f, 1.5f, 1.0f, Rgba::black, Rgba::white);
                    sy += 13.0f;
                    Rect al_r{dx + 10.0f, sy, insp_w - 20.0f, 9.0f};
                    if (insp_open_) hit_regions_.push_back({HitKind::SettingColorAlpha, insp_idx, static_cast<int>(i), al_r});
                    gfx_rounded_box(al_r.x, al_r.y, al_r.w, al_r.h, 2.0f, 1.0f, pal::border_subtle, pal::bg_input);
                    gfx_grad_quad(al_r.x + 1.0f, al_r.y + 1.0f, al_r.w - 2.0f, al_r.h - 2.0f,
                                  Rgba(s.color_val.r, s.color_val.g, s.color_val.b, 0), s.color_val.with_alpha(255),
                                  s.color_val.with_alpha(255), Rgba(s.color_val.r, s.color_val.g, s.color_val.b, 0));
                    gfx_rounded_box(al_r.x + (s.color_val.a / 255.0f) * (al_r.w - 4.0f), al_r.y - 1.0f, 4.0f, al_r.h + 2.0f, 1.5f, 1.0f, Rgba::black, Rgba::white);
                    sy += 14.0f;
                }
            } else {
                gfx_text(dx + 10.0f, sy, s.name, 9.5f, pal::text_primary, ui::Align::Left, mf);
                Rect val_r{dx + insp_w - 44.0f, sy - 1.0f, 34.0f, 13.0f};
                bool active_sl = (editing_slider_mod_ == insp_idx && editing_slider_idx_ == static_cast<int>(i));
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SliderText, insp_idx, static_cast<int>(i), val_r});
                gfx_rounded_box(val_r.x, val_r.y, val_r.w, val_r.h, 3.0f, 1.0f,
                                active_sl ? pal::accent : pal::border_subtle, pal::bg_input);
                std::string vdisp = active_sl ? (slider_buf_ + "_")
                                          : ((s.fmax - s.fmin) < 0.5f ? std::format("{:.3f}", s.fval)
                                                                      : std::format("{:.2f}", s.fval));
                gfx_text(val_r.x + val_r.w * 0.5f, val_r.y + 1.5f, vdisp, 8.5f, pal::text_primary, ui::Align::Center, mf);

                float track_y = sy + 14.0f;
                float track_w = insp_w - 20.0f;
                Rect tr{dx + 10.0f, track_y - 4.0f, track_w, 12.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({HitKind::SettingSlider, insp_idx, static_cast<int>(i), tr});
                float t = (s.fval - s.fmin) / std::max(0.001f, s.fmax - s.fmin);
                render_slider_knob(dx + 10.0f, track_y - 1.0f, track_w, 6.0f, t, pal::bg_input, pal::accent, pal::text_primary);
                sy += 24.0f;
            }
        }
        if (m.id == "crosshair" && setting_choice("crosshair", "Style", 0) == 5) {
            const float g_sz = std::min(insp_w - 20.0f, 105.0f);
            const float gx0 = dx + (insp_w - g_sz) * 0.5f;
            const float gy0 = sy + 2.0f;
            const float cell = g_sz / static_cast<float>(kCrosshairGrid);
            ch_grid_rect_ = {gx0, gy0, g_sz, g_sz};
            gfx_rounded_box(gx0 - 1.0f, gy0 - 1.0f, g_sz + 2.0f, g_sz + 2.0f, 2.0f, 1.0f, pal::border_subtle, pal::bg_input);
            std::string& bmp = crosshair_bitmap_mut();
            const int mid = kCrosshairGrid / 2;
            for (int gy = 0; gy < kCrosshairGrid; ++gy) {
                for (int gx = 0; gx < kCrosshairGrid; ++gx) {
                    const float px = gx0 + gx * cell;
                    const float py = gy0 + gy * cell;
                    const bool on = (bmp[gy * kCrosshairGrid + gx] == '1');
                    if (on)
                        gfx_rect(px + 0.5f, py + 0.5f, cell - 1.0f, cell - 1.0f, pal::accent);
                    else if (gx == mid || gy == mid)
                        gfx_rect(px + 0.5f, py + 0.5f, cell - 1.0f, cell - 1.0f, pal::bg_lift.with_alpha(90));
                }
            }
            if (insp_open_ && gy0 + g_sz >= sy_top - 10.0f && gy0 <= sy_bot)
                hit_regions_.push_back({HitKind::CrosshairPixel, insp_idx, 0, ch_grid_rect_});
            sy = gy0 + g_sz + 6.0f;
            const float bw = (insp_w - 29.0f) * 0.25f;
            const float bx0 = dx + 10.0f;
            auto draw_ch_btn = [&](int k, float bx, std::string_view lbl, bool act, HitKind hk) {
                Rect r{bx, sy, bw, 13.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({hk, 0, k, r});
                gfx_rounded_box(r.x, r.y, r.w, r.h, 3.0f, 1.0f, act ? pal::accent : pal::border_subtle,
                                act ? theme_cfg_.palette.toggle_on : pal::bg_card);
                gfx_text(r.x + r.w * 0.5f, r.y + 2.5f, lbl, 6.5f, act ? pal::text_primary : pal::text_muted, ui::Align::Center, mf);
            };
            draw_ch_btn(0, bx0, "SymX", ch_sym_x_, HitKind::CrosshairSymX);
            draw_ch_btn(1, bx0 + (bw + 3.0f), "SymY", ch_sym_y_, HitKind::CrosshairSymY);
            draw_ch_btn(2, bx0 + (bw + 3.0f) * 2.0f, "Erase", ch_erase_, HitKind::CrosshairErase);
            draw_ch_btn(3, bx0 + (bw + 3.0f) * 3.0f, "Clear", false, HitKind::CrosshairClear);
            sy += 19.0f;
        }
        if (m.id == "glint_colorizer") {
            const float g_sz = std::min(144.0f, insp_w - 24.0f);
            const float cell = g_sz / static_cast<float>(kGlintGrid);
            const float gx0 = dx + (insp_w - g_sz) * 0.5f;
            const float gy0 = sy + 2.0f;
            glint_grid_rect_ = {gx0, gy0, g_sz, g_sz};
            gfx_text(dx + 10.0f, sy - 8.0f, "Custom Texture (16x16)", 6.5f, pal::text_muted, ui::Align::Left, mf);
            gfx_rounded_box(gx0 - 1.0f, gy0 - 1.0f, g_sz + 2.0f, g_sz + 2.0f, 2.0f, 1.0f, pal::border_subtle, pal::bg_input);
            std::string& bmp = glint_bitmap_mut();
            const Rgba gc = setting_color("glint_colorizer", "Color", Rgba{168, 85, 247, 255});
            for (int gy = 0; gy < kGlintGrid; ++gy) {
                for (int gx = 0; gx < kGlintGrid; ++gx) {
                    const float px = gx0 + gx * cell;
                    const float py = gy0 + gy * cell;
                    if (bmp[gy * kGlintGrid + gx] == '1')
                        gfx_rect(px + 0.5f, py + 0.5f, cell - 1.0f, cell - 1.0f, gc);
                }
            }
            if (insp_open_ && gy0 + g_sz >= sy_top - 10.0f && gy0 <= sy_bot)
                hit_regions_.push_back({HitKind::GlintPixel, insp_idx, 0, glint_grid_rect_});
            sy = gy0 + g_sz + 6.0f;
            const float bw = (insp_w - 29.0f) * 0.25f;
            const float bx0 = dx + 10.0f;
            auto draw_glint_btn = [&](int k, float bx, std::string_view lbl, bool act, HitKind hk) {
                Rect r{bx, sy, bw, 13.0f};
                if (insp_open_ && sy >= sy_top - 10.0f && sy <= sy_bot)
                    hit_regions_.push_back({hk, 0, k, r});
                gfx_rounded_box(r.x, r.y, r.w, r.h, 3.0f, 1.0f, act ? pal::accent : pal::border_subtle,
                                act ? theme_cfg_.palette.toggle_on : pal::bg_card);
                gfx_text(r.x + r.w * 0.5f, r.y + 2.5f, lbl, 6.5f, act ? pal::text_primary : pal::text_muted, ui::Align::Center, mf);
            };
            draw_glint_btn(0, bx0, "SymX", glint_sym_x_, HitKind::GlintSymX);
            draw_glint_btn(1, bx0 + (bw + 3.0f), "SymY", glint_sym_y_, HitKind::GlintSymY);
            draw_glint_btn(2, bx0 + (bw + 3.0f) * 2.0f, "Erase", glint_erase_, HitKind::GlintErase);
            draw_glint_btn(3, bx0 + (bw + 3.0f) * 3.0f, "Clear", false, HitKind::GlintClear);
            sy += 19.0f;
        }
        insp_max_scroll_ = std::max(0.0f, (sy + insp_scroll_) - sy_bot);

        gfx_clip(dx, dy + body_h - 24.0f, vis_w, 24.0f);
        Rect reset_r{dx + 10.0f, dy + body_h - 21.0f, insp_w - 20.0f, 16.0f};
        if (insp_open_)
            hit_regions_.push_back({HitKind::SettingsReset, insp_idx, 0, reset_r});
        gfx_rounded_box(reset_r.x, reset_r.y, reset_r.w, reset_r.h, 4.0f, 1.0f, pal::border_subtle,
                        reset_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_lift);
        gfx_text(reset_r.x + reset_r.w * 0.5f, reset_r.y + 3.0f, "Reset Defaults", 9.0f, pal::text_muted, ui::Align::Center, mf);
        gfx_unclip(gw, gh);
    } else {
        insp_bounds_ = {};
    }

    // 5. Footer Hint Bar (ASCII separator)
}

void PerlexPlugin::render_theme_tab(float x, float y, float w, float h) {
    (void)h;
    const int mf = active_menu_font_id();
    const char* subtabs[3] = {"Theme & Colors", "Menu & Edit HUD", "Notifications"};
    float sx = x;
    for (int i = 0; i < 3; ++i) {
        float sw = gfx_text_width(subtabs[i], 7.5f, mf) + 14.0f;
        bool act = (theme_subtab_ == i);
        Rect sr{sx, y, sw, 14.0f};
        hit_regions_.push_back({HitKind::ThemeSubTab, i, 0, sr});
        render_themed_box(sr.x, sr.y, sr.w, sr.h, 3.5f, 1.0f,
                          act ? pal::accent : pal::border_subtle,
                          act ? theme_cfg_.palette.toggle_on : pal::bg_card, act);
        gfx_text(sr.x + sr.w * 0.5f, sr.y + 3.0f, subtabs[i], 7.5f,
                 act ? pal::text_primary : pal::text_muted, ui::Align::Center, mf);
        sx += sw + 4.0f;
    }
    Rect rst_r{x + w - 66.0f, y, 66.0f, 14.0f};
    Rect imp_r{rst_r.x - 44.0f, y, 40.0f, 14.0f};
    Rect exp_r{imp_r.x - 44.0f, y, 40.0f, 14.0f};
    hit_regions_.push_back({HitKind::ThemeReset, 0, 0, rst_r});
    hit_regions_.push_back({HitKind::ThemeImportJson, 0, 0, imp_r});
    hit_regions_.push_back({HitKind::ThemeExportJson, 0, 0, exp_r});
    for (const auto& [r, lbl] : std::array<std::pair<Rect, const char*>, 3>{{{exp_r, "Export"}, {imp_r, "Import"}, {rst_r, "Reset Default"}}}) {
        gfx_rounded_box(r.x, r.y, r.w, r.h, 3.5f, 1.0f, pal::border_subtle,
                        r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_lift);
        gfx_text(r.x + r.w * 0.5f, r.y + 3.0f, lbl, 7.0f, pal::text_primary, ui::Align::Center, mf);
    }

    float cy = y + 18.0f;
    if (theme_subtab_ == 0) {
        const auto& presets = theme_presets();
        float px = x;
        for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
            float bw = gfx_text_width(presets[i].name, 7.0f, mf) + 16.0f;
            if (px + bw > x + w) {
                px = x;
                cy += 16.0f;
            }
            bool act = (theme_cfg_.name == presets[i].name);
            Rect br{px, cy, bw, 14.0f};
            hit_regions_.push_back({HitKind::ThemePreset, i, 0, br});
            gfx_rounded_box(br.x, br.y, br.w, br.h, 3.5f, 1.0f,
                            act ? presets[i].config.palette.accent : pal::border_subtle,
                            br.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_card);
            gfx_rounded_rect(br.x + 4.0f, br.y + 3.5f, 3.0f, 7.0f, 1.5f, presets[i].config.palette.accent);
            gfx_text(br.x + 10.0f, br.y + 3.0f, presets[i].name, 7.0f, pal::text_primary, ui::Align::Left, mf);
            px += bw + 4.0f;
        }
        cy += 18.0f;

        static constexpr const char* kTokNames[10] = {
            "BG", "Surface", "Card", "Border", "Accent", "Text", "Muted", "ActiveBd", "ToggleOn", "Grid"
        };
        const int tok_map[10] = {0, 1, 2, 3, 4, 5, 6, 7, 9, 11};
        const float tok_w = 132.0f;
        float tx = x, ty = cy;
        for (int i = 0; i < 10; ++i) {
            int col = i % 2, row = i / 2;
            int tid = tok_map[i];
            Rect tr{tx + col * 66.0f, ty + row * 16.5f, 63.0f, 14.5f};
            bool act = (theme_token_idx_ == tid);
            hit_regions_.push_back({HitKind::ThemeTokenSelect, tid, 0, tr});
            gfx_rounded_box(tr.x, tr.y, tr.w, tr.h, 3.5f, 1.0f,
                            act ? pal::accent : pal::border_subtle,
                            act ? theme_cfg_.palette.toggle_on : pal::bg_card);
            int prev_idx = theme_token_idx_;
            theme_token_idx_ = tid;
            Rgba* tp = active_theme_token_ptr();
            theme_token_idx_ = prev_idx;
            gfx_rounded_box(tr.x + 3.0f, tr.y + 3.2f, 8.0f, 8.0f, 2.0f, 1.0f, pal::border_subtle, *tp);
            gfx_text(tr.x + 14.0f, tr.y + 3.2f, kTokNames[i], 6.8f, pal::text_primary, ui::Align::Left, mf);
        }

        const float px0 = x + tok_w + 8.0f;
        const float pw = std::max(130.0f, w - tok_w - 8.0f);
        Rgba* tgt = active_theme_token_ptr();
        HsvColor hsv = rgb_to_hsv(*tgt);
        static const Rgba hue_stops[7] = {
            {255, 0, 0, 255}, {255, 255, 0, 255}, {0, 255, 0, 255},
            {0, 255, 255, 255}, {0, 0, 255, 255}, {255, 0, 255, 255}, {255, 0, 0, 255}
        };

        const float sv_h = 40.0f;
        Rect sv_r{px0, cy, pw, sv_h};
        hit_regions_.push_back({HitKind::ThemeSV, theme_token_idx_, 0, sv_r});
        Rgba pure_hue = hsv_to_rgb({hsv.h, 1.0f, 1.0f}, 255);
        gfx_grad_quad(sv_r.x, sv_r.y, sv_r.w, sv_r.h, Rgba::white, pure_hue, pure_hue, Rgba::white);
        gfx_grad_quad(sv_r.x, sv_r.y, sv_r.w, sv_r.h, Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 0), Rgba(0, 0, 0, 255), Rgba(0, 0, 0, 255));
        gfx_rounded_box(sv_r.x + hsv.s * sv_r.w - 3.5f, sv_r.y + (1.0f - hsv.v) * sv_r.h - 3.5f,
                        7.0f, 7.0f, 3.5f, 1.2f, Rgba::black, Rgba::white);

        Rect hue_r{px0, sv_r.y + sv_r.h + 4.0f, pw, 8.0f};
        hit_regions_.push_back({HitKind::ThemeHue, theme_token_idx_, 0, hue_r});
        float seg_w = hue_r.w / 6.0f;
        for (int b = 0; b < 6; ++b) {
            gfx_grad_quad(hue_r.x + b * seg_w, hue_r.y, seg_w, hue_r.h,
                          hue_stops[b], hue_stops[b + 1], hue_stops[b + 1], hue_stops[b]);
        }
        gfx_rounded_box(hue_r.x + hsv.h * hue_r.w - 2.0f, hue_r.y - 1.5f,
                        4.0f, hue_r.h + 3.0f, 2.0f, 1.0f, Rgba::black, Rgba::white);

        Rect alpha_r{px0, hue_r.y + 11.0f, pw, 8.0f};
        hit_regions_.push_back({HitKind::ThemeAlpha, theme_token_idx_, 0, alpha_r});
        gfx_rounded_box(alpha_r.x, alpha_r.y, alpha_r.w, alpha_r.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_input);
        gfx_grad_quad(alpha_r.x + 1.0f, alpha_r.y + 1.0f, alpha_r.w - 2.0f, alpha_r.h - 2.0f,
                      Rgba(tgt->r, tgt->g, tgt->b, 0), Rgba(tgt->r, tgt->g, tgt->b, 255),
                      Rgba(tgt->r, tgt->g, tgt->b, 255), Rgba(tgt->r, tgt->g, tgt->b, 0));
        gfx_rounded_box(alpha_r.x + (tgt->a / 255.0f) * (alpha_r.w - 4.0f), alpha_r.y - 1.5f,
                        4.0f, alpha_r.h + 3.0f, 2.0f, 1.0f, Rgba::black, Rgba::white);

        gfx_text(px0, alpha_r.y + 11.0f, std::format("RGBA {},{},{},{}", tgt->r, tgt->g, tgt->b, tgt->a),
                 7.0f, pal::text_muted, ui::Align::Left, mf);
        Rect hex_r{px0 + pw - 68.0f, alpha_r.y + 9.5f, 68.0f, 13.0f};
        hit_regions_.push_back({HitKind::ThemeHex, theme_token_idx_, 0, hex_r});
        gfx_rounded_box(hex_r.x, hex_r.y, hex_r.w, hex_r.h, 3.5f, 1.0f,
                        (editing_hex_slot_ == theme_token_idx_) ? pal::accent : pal::border_subtle, pal::bg_input);
        std::string htxt = (editing_hex_slot_ == theme_token_idx_)
                               ? ("#" + hex_buf_)
                               : std::format("#{:02X}{:02X}{:02X}{:02X}", tgt->r, tgt->g, tgt->b, tgt->a);
        gfx_text(hex_r.x + 5.0f, hex_r.y + 2.5f, htxt, 7.0f, pal::text_primary, ui::Align::Left, mf);

        float sy = cy + sv_h + 54.0f;
        struct SldDef { const char* lbl; float val, mn, mx; };
        SldDef slds[4] = {
            {"Opacity",       theme_cfg_.palette.global_alpha, 0.25f, 1.0f},
            {"Border Width",  theme_cfg_.style.border_width,   0.5f,  3.0f},
            {"Corner Radius", theme_cfg_.style.radius,         0.0f,  12.0f},
            {"UI Scale",      ui_scale_,                       0.70f, 1.30f},
        };
        const float col_w = (w - 10.0f) * 0.5f;
        for (int i = 0; i < 4; ++i) {
            float sx0 = x + (i % 2) * (col_w + 10.0f);
            float sy0 = sy + (i / 2) * 16.0f;
            gfx_text(sx0, sy0 + 2.0f, slds[i].lbl, 7.0f, pal::text_muted, ui::Align::Left, mf);
            Rect sr{sx0 + 62.0f, sy0 + 3.0f, col_w - 94.0f, 6.5f};
            hit_regions_.push_back({HitKind::ThemeStyleSlider, i, 0, {sr.x, sy0, sr.w, 13.0f}});
            float f = std::clamp((slds[i].val - slds[i].mn) / std::max(0.001f, slds[i].mx - slds[i].mn), 0.0f, 1.0f);
            render_slider_knob(sr.x, sr.y, sr.w, sr.h, f, pal::bg_input, pal::accent, pal::text_primary);
            gfx_text(sx0 + col_w, sy0 + 2.0f, std::format("{:.2f}", slds[i].val), 7.0f, pal::text_primary, ui::Align::Right, mf);
        }
    } else if (theme_subtab_ == 1) {
        // Subtab 1: Sculpt Compact Context Menu, Font & Rail Behavior Customization
        gfx_text(x, cy, "SCULPT COMPACT CONTEXT MENU & RAIL", 7.0f, pal::text_faint, ui::Align::Left, mf);
        cy += 11.0f;
        struct CtxSld { const char* lbl; float val, mn, mx; };
        CtxSld cslds[4] = {
            {"Ctx Radius",  theme_cfg_.context_menu.radius,      0.0f, 12.0f},
            {"Item Height", theme_cfg_.context_menu.item_height, 14.0f, 26.0f},
            {"Menu Width",  theme_cfg_.context_menu.width,       96.0f, 180.0f},
            {"Dim Opacity", theme_cfg_.palette.dim_alpha,        0.0f, 0.85f},
        };
        const float col_w = (w - 10.0f) * 0.5f;
        for (int i = 0; i < 4; ++i) {
            float sx0 = x + (i % 2) * (col_w + 10.0f);
            float sy0 = cy + (i / 2) * 18.0f;
            gfx_text(sx0, sy0 + 2.0f, cslds[i].lbl, 7.2f, pal::text_muted, ui::Align::Left, mf);
            Rect sr{sx0 + 58.0f, sy0 + 3.0f, col_w - 92.0f, 6.5f};
            hit_regions_.push_back({HitKind::CtxSlider, i, 0, {sr.x, sy0, sr.w, 13.0f}});
            float f = std::clamp((cslds[i].val - cslds[i].mn) / std::max(0.001f, cslds[i].mx - cslds[i].mn), 0.0f, 1.0f);
            render_slider_knob(sr.x, sr.y, sr.w, sr.h, f, pal::bg_input, pal::accent, pal::text_primary);
            gfx_text(sx0 + col_w, sy0 + 2.0f, std::format("{:.2f}", cslds[i].val), 7.2f, pal::text_primary, ui::Align::Right, mf);
        }
        cy += 40.0f;

        gfx_text(x, cy, "MENU BORDER", 7.0f, pal::text_faint, ui::Align::Left, mf);
        gfx_text(x + w * 0.52f, cy, "ICON ALIGN", 7.0f, pal::text_faint, ui::Align::Left, mf);
        cy += 10.0f;
        float bx = x;
        for (int i = 0; i < 3; ++i) {
            std::string_view bn = context_border_name(static_cast<ContextBorderStyle>(i));
            float bw = gfx_text_width(bn, 7.0f, mf) + 12.0f;
            bool act = (static_cast<int>(theme_cfg_.context_menu.border_style) == i);
            Rect br{bx, cy, bw, 14.0f};
            hit_regions_.push_back({HitKind::CtxBorderCycle, i, 0, br});
            gfx_rounded_box(br.x, br.y, br.w, br.h, 3.5f, 1.0f, act ? pal::accent : pal::border_subtle,
                            act ? theme_cfg_.palette.toggle_on : pal::bg_card);
            gfx_text(br.x + br.w * 0.5f, br.y + 3.0f, bn, 7.0f, pal::text_primary, ui::Align::Center, mf);
            bx += bw + 4.0f;
        }
        const char* ialign[3] = {"Left", "Right", "None"};
        float ix = x + w * 0.52f;
        for (int i = 0; i < 3; ++i) {
            float iw = gfx_text_width(ialign[i], 7.0f, mf) + 12.0f;
            bool act = (theme_cfg_.context_menu.icon_align == i);
            Rect ir{ix, cy, iw, 14.0f};
            hit_regions_.push_back({HitKind::CtxIconAlign, i, 0, ir});
            gfx_rounded_box(ir.x, ir.y, ir.w, ir.h, 3.5f, 1.0f, act ? pal::accent : pal::border_subtle,
                            act ? theme_cfg_.palette.toggle_on : pal::bg_card);
            gfx_text(ir.x + ir.w * 0.5f, ir.y + 3.0f, ialign[i], 7.0f, pal::text_primary, ui::Align::Center, mf);
            ix += iw + 4.0f;
        }
        cy += 19.0f;

        const struct { const char* lbl; bool on; } ctogs[5] = {
            {"Ctx Shadow", theme_cfg_.context_menu.shadow},
            {"Accent Hover", theme_cfg_.context_menu.accent_on_hover},
            {"Separators", theme_cfg_.context_menu.separators},
            {"Esc -> Menu", theme_cfg_.behavior.esc_to_cards},
            {"Rail Right", theme_cfg_.behavior.rail_right},
        };
        float tx0 = x;
        for (int i = 0; i < 5; ++i) {
            float bw = gfx_text_width(ctogs[i].lbl, 7.0f, mf) + 14.0f;
            if (tx0 + bw > x + w) { tx0 = x; cy += 17.0f; }
            Rect br{tx0, cy, bw, 14.0f};
            hit_regions_.push_back({HitKind::CtxToggle, i, 0, br});
            gfx_rounded_box(br.x, br.y, br.w, br.h, 3.5f, 1.0f,
                            ctogs[i].on ? pal::accent : pal::border_subtle,
                            ctogs[i].on ? theme_cfg_.palette.toggle_on : pal::bg_card);
            gfx_text(br.x + br.w * 0.5f, br.y + 3.0f, ctogs[i].lbl, 7.0f, pal::text_primary, ui::Align::Center, mf);
            tx0 += bw + 4.0f;
        }
        cy += 19.0f;

        // Menu Font picker + Sculpt Resize Mode toggle
        std::string mf_lbl = std::format("Menu Font: {}", theme_cfg_.style.menu_font_name);
        float mf_w = std::min(w * 0.56f, std::max(108.0f, gfx_text_width(mf_lbl, 7.0f, mf) + 16.0f));
        Rect mfr{x, cy, mf_w, 14.0f};
        hit_regions_.push_back({HitKind::MenuFontCycle, 0, 0, mfr});
        gfx_rounded_box(mfr.x, mfr.y, mfr.w, mfr.h, 3.5f, 1.0f, pal::accent.with_alpha(180),
                        mfr.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_card);
        gfx_text(mfr.x + mfr.w * 0.5f, mfr.y + 3.0f, gfx_truncate(mf_lbl, mfr.w - 8.0f, 7.0f, mf), 7.0f, pal::text_primary, ui::Align::Center, mf);

        std::string rm_lbl = theme_cfg_.behavior.resize_corners ? "Resize Mode: Corners" : "Resize Mode: Scroll";
        float rm_w = std::min(w - mf_w - 6.0f, gfx_text_width(rm_lbl, 7.0f, mf) + 16.0f);
        Rect rmr{x + mf_w + 6.0f, cy, rm_w, 14.0f};
        hit_regions_.push_back({HitKind::ResizeModeToggle, 0, 0, rmr});
        gfx_rounded_box(rmr.x, rmr.y, rmr.w, rmr.h, 3.5f, 1.0f,
                        theme_cfg_.behavior.resize_corners ? pal::accent : pal::border_subtle,
                        theme_cfg_.behavior.resize_corners ? theme_cfg_.palette.toggle_on : pal::bg_card);
        gfx_text(rmr.x + rmr.w * 0.5f, rmr.y + 3.0f, rm_lbl, 7.0f, pal::text_primary, ui::Align::Center, mf);
        cy += 18.0f;

        // Live inline Sculpt & Context Menu preview (updates in real time for every setting)
        const float pbox_h = std::max(54.0f, (y + h) - cy - 2.0f);
        if (pbox_h >= 52.0f) {
            Rgba dim_bg = lerp_rgba(pal::bg_input, Rgba{0, 0, 0, 230}, theme_cfg_.palette.dim_alpha);
            gfx_rounded_box(x, cy, w, pbox_h, 5.0f, 1.0f, pal::border_subtle, dim_bg);
            gfx_clip(x + 1.0f, cy + 1.0f, w - 2.0f, pbox_h - 2.0f);

            // Live mini rail on Left or Right
            const bool rr = theme_cfg_.behavior.rail_right;
            const float mr_w = 18.0f;
            const float mr_x = rr ? (x + w - mr_w - 4.0f) : (x + 4.0f);
            const float mr_y = cy + 4.0f;
            const float mr_h = pbox_h - 8.0f;
            gfx_rounded_box(mr_x, mr_y, mr_w, mr_h, std::min(4.0f, theme_cfg_.style.radius), 1.0f, pal::border_subtle, pal::bg_sidebar);
            static constexpr const char* kMiniIcons[3] = {"fps", "cps", "keystrokes"};
            for (int mi = 0; mi < 3; ++mi) {
                float my_i = mr_y + 3.0f + mi * 15.0f;
                if (my_i + 13.0f > mr_y + mr_h) break;
                bool active_i = (mi == 0);
                gfx_rounded_box(mr_x + 2.5f, my_i, 13.0f, 12.0f, 2.5f, 1.0f,
                                active_i ? pal::accent : pal::border_subtle,
                                active_i ? theme_cfg_.palette.toggle_on : pal::bg_card);
                gfx_icon(mr_x + 5.0f, my_i + 2.0f, 8.0f, 8.0f, kMiniIcons[mi], active_i ? pal::accent : pal::text_primary);
            }

            // Live mini HUD widget + live Context Menu beside it
            const float wx = rr ? (x + 10.0f) : (mr_x + mr_w + 10.0f);
            const float wy = cy + 8.0f;
            const float ww = 56.0f, wh = 18.0f;
            Rgba ab = theme_cfg_.palette.accent;
            gfx_rect(wx, wy, 4.0f, 1.0f, ab); gfx_rect(wx, wy, 1.0f, 4.0f, ab);
            gfx_rect(wx + ww - 4.0f, wy, 4.0f, 1.0f, ab); gfx_rect(wx + ww - 1.0f, wy, 1.0f, 4.0f, ab);
            gfx_rect(wx, wy + wh - 1.0f, 4.0f, 1.0f, ab); gfx_rect(wx, wy + wh - 4.0f, 1.0f, 4.0f, ab);
            gfx_rect(wx + ww - 4.0f, wy + wh - 1.0f, 4.0f, 1.0f, ab); gfx_rect(wx + ww - 1.0f, wy + wh - 4.0f, 1.0f, 4.0f, ab);
            if (theme_cfg_.behavior.resize_corners) {
                gfx_rect(wx - 1.5f, wy - 1.5f, 3.0f, 3.0f, ab);
                gfx_rect(wx + ww - 1.5f, wy - 1.5f, 3.0f, 3.0f, ab);
                gfx_rect(wx + ww - 1.5f, wy + wh - 1.5f, 3.0f, 3.0f, ab);
                gfx_rect(wx - 1.5f, wy + wh - 1.5f, 3.0f, 3.0f, ab);
            }
            gfx_text(wx + 5.0f, wy + 5.0f, "FPS: 144", 7.2f, pal::text_primary, ui::Align::Left, module_font_id("fps"));

            // Live Context Menu next to mini widget
            const auto& cm = theme_cfg_.context_menu;
            const float cw = std::min(w - (rr ? 110.0f : 110.0f), cm.width * 0.72f);
            const float cih = std::clamp(cm.item_height * 0.62f, 9.0f, 16.0f);
            const float csep = cm.separators ? 3.0f : 0.0f;
            const float ch = std::min(pbox_h - 8.0f, 6.0f + cih * 3.0f + csep);
            const float cmx = wx + ww + 8.0f;
            const float cmy = cy + 6.0f;
            const float crad = std::clamp(cm.radius, 0.0f, 12.0f);
            if (cm.shadow)
                gfx_rounded_rect(cmx + 2.0f, cmy + 2.5f, cw, ch, crad, Rgba(0, 0, 0, 100));
            if (cm.border_style == ContextBorderStyle::SoftFill)
                gfx_rounded_rect(cmx, cmy, cw, ch, crad, pal::bg_sidebar);
            else {
                float cr_eff = (cm.border_style == ContextBorderStyle::Hairline) ? std::min(crad, 3.0f) : crad;
                gfx_rounded_box(cmx, cmy, cw, ch, cr_eff, 1.0f, theme_cfg_.palette.border_active, pal::bg_obsidian);
            }
            const char* citems[3] = {"Settings", "Reset Pos", "Disable"};
            const char* cicons[3] = {"gear", "coords", "close"};
            float iy_m = cmy + 3.0f;
            for (int k = 0; k < 3; ++k) {
                bool sim_hov = (k == 0);
                if (sim_hov)
                    gfx_rounded_rect(cmx + 3.0f, iy_m, cw - 6.0f, cih, std::min(crad, 3.0f),
                                     cm.accent_on_hover ? theme_cfg_.palette.toggle_on : pal::bg_card_hover);
                Rgba fg = (k == 2) ? pal::text_muted : ((sim_hov && cm.accent_on_hover) ? pal::accent : pal::text_primary);
                float tx_m = cmx + 6.0f;
                if (cm.icon_align == 0) {
                    gfx_icon(cmx + 5.0f, iy_m + (cih - 6.0f) * 0.5f, 6.0f, 6.0f, cicons[k], fg);
                    tx_m = cmx + 14.0f;
                } else if (cm.icon_align == 1) {
                    gfx_icon(cmx + cw - 11.0f, iy_m + (cih - 6.0f) * 0.5f, 6.0f, 6.0f, cicons[k], fg);
                }
                gfx_text(tx_m, iy_m + (cih - 6.2f) * 0.5f, citems[k], 6.2f, fg, ui::Align::Left, mf);
                iy_m += cih;
                if (cm.separators && k == 0) {
                    gfx_rect(cmx + 5.0f, iy_m + 1.0f, cw - 10.0f, 1.0f, pal::border_subtle);
                    iy_m += csep;
                }
            }
            gfx_text(x + w - (rr ? 26.0f : 6.0f), cy + pbox_h - 9.0f,
                     rr ? "LIVE PREVIEW (Rail: Right)" : "LIVE PREVIEW (Rail: Left)",
                     6.0f, pal::text_faint, ui::Align::Right, mf);
            gfx_unclip(last_gw_, last_gh_);
        }
    } else {
        // Subtab 2: Notification Appearance & Animation Styles
        gfx_text(x, cy, "ANIMATION STYLE", 7.0f, pal::text_faint, ui::Align::Left, mf);
        cy += 11.0f;
        const char* nstyles[3] = {"Elastic Pill", "Slide Right", "Fade Pop"};
        float nsx = x;
        for (int i = 0; i < 3; ++i) {
            float nsw = gfx_text_width(nstyles[i], 7.2f, mf) + 18.0f;
            bool act = (theme_cfg_.behavior.notif_style == i);
            Rect nsr{nsx, cy, nsw, 16.0f};
            hit_regions_.push_back({HitKind::NotifStyleSelect, i, 0, nsr});
            render_themed_box(nsr.x, nsr.y, nsr.w, nsr.h, 3.5f, 1.0f,
                              act ? pal::accent : pal::border_subtle,
                              act ? theme_cfg_.palette.toggle_on : pal::bg_card, act);
            gfx_text(nsr.x + nsr.w * 0.5f, nsr.y + 4.0f, nstyles[i], 7.2f, pal::text_primary, ui::Align::Center, mf);
            nsx += nsw + 5.0f;
        }
        cy += 24.0f;

        gfx_text(x, cy, "DURATION & ELEMENTS", 7.0f, pal::text_faint, ui::Align::Left, mf);
        cy += 11.0f;
        gfx_text(x, cy + 3.0f, "Duration", 7.2f, pal::text_muted, ui::Align::Left, mf);
        Rect d_minus{x + 54.0f, cy, 16.0f, 15.0f};
        Rect d_plus{d_minus.x + 52.0f, cy, 16.0f, 15.0f};
        hit_regions_.push_back({HitKind::NotifDurStep, -1, 0, d_minus});
        hit_regions_.push_back({HitKind::NotifDurStep, 1, 0, d_plus});
        gfx_rounded_box(d_minus.x, d_minus.y, d_minus.w, d_minus.h, 3.5f, 1.0f, pal::border_subtle, pal::bg_card);
        gfx_text(d_minus.x + 8.0f, d_minus.y + 3.5f, "-", 7.2f, pal::text_primary, ui::Align::Center, mf);
        gfx_text((d_minus.x + 16.0f + d_plus.x) * 0.5f, cy + 3.5f,
                 std::format("{:.1f}s", theme_cfg_.behavior.notif_duration), 7.2f, pal::text_primary, ui::Align::Center, mf);
        gfx_rounded_box(d_plus.x, d_plus.y, d_plus.w, d_plus.h, 3.5f, 1.0f, pal::border_subtle, pal::bg_card);
        gfx_text(d_plus.x + 8.0f, d_plus.y + 3.5f, "+", 7.2f, pal::text_primary, ui::Align::Center, mf);

        const struct { const char* lbl; bool on; } ntogs[2] = {
            {"Progress Bar", theme_cfg_.behavior.notif_show_bar},
            {"Accent Pip", theme_cfg_.behavior.notif_show_pip},
        };
        float ntx = d_plus.x + d_plus.w + 10.0f;
        for (int i = 0; i < 2; ++i) {
            float ntw = gfx_text_width(ntogs[i].lbl, 7.2f, mf) + 16.0f;
            Rect ntr{ntx, cy, ntw, 15.0f};
            hit_regions_.push_back({HitKind::NotifToggle, i, 0, ntr});
            gfx_rounded_box(ntr.x, ntr.y, ntr.w, ntr.h, 3.5f, 1.0f,
                            ntogs[i].on ? pal::accent : pal::border_subtle,
                            ntogs[i].on ? theme_cfg_.palette.toggle_on : pal::bg_card);
            gfx_text(ntr.x + ntr.w * 0.5f, ntr.y + 3.5f, ntogs[i].lbl, 7.2f, pal::text_primary, ui::Align::Center, mf);
            ntx += ntw + 5.0f;
        }
        cy += 24.0f;

        Rect test_r{x, cy, 108.0f, 16.0f};
        hit_regions_.push_back({HitKind::NotifTest, 0, 0, test_r});
        gfx_rounded_box(test_r.x, test_r.y, test_r.w, test_r.h, 3.5f, 1.0f, pal::accent,
                        test_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : theme_cfg_.palette.toggle_on);
        gfx_text(test_r.x + test_r.w * 0.5f, test_r.y + 4.0f, "Test Notification", 7.2f, pal::text_primary, ui::Align::Center, mf);
        cy += 24.0f;

        // Live inline toast preview
        const float pbox_h = std::max(44.0f, (y + h) - cy - 2.0f);
        if (pbox_h >= 40.0f) {
            gfx_rounded_box(x, cy, w, pbox_h, 5.0f, 1.0f, pal::border_subtle, pal::bg_input);
            const float tw = 152.0f, th = 22.0f;
            const float tx = x + w - tw - 12.0f;
            const float ty = cy + (pbox_h - th) * 0.5f;
            gfx_rect(tx, ty, tw, th, pal::bg_sidebar.with_alpha(235));
            gfx_rect_border(tx, ty, tw, th, 1.0f, pal::accent);
            if (theme_cfg_.behavior.notif_show_pip)
                gfx_rect(tx + 1.0f, ty + 3.0f, 2.0f, th - 6.0f, pal::accent);
            if (theme_cfg_.behavior.notif_show_bar) {
                const float frac = 1.0f - std::fmod(static_cast<float>(now_), theme_cfg_.behavior.notif_duration) /
                                              std::max(0.5f, theme_cfg_.behavior.notif_duration);
                gfx_rect(tx + 2.0f, ty + th - 2.5f, std::max(0.0f, (tw - 4.0f) * frac), 1.5f, pal::accent);
            }
            const float tx_off = theme_cfg_.behavior.notif_show_pip ? 9.0f : 6.0f;
            gfx_text(tx + tx_off, ty + 6.5f, "Skin copied: Steve", 7.5f, pal::text_primary, ui::Align::Left, mf);
            gfx_text(x + 8.0f, cy + pbox_h * 0.5f - 3.5f,
                     std::format("PREVIEW ({})", nstyles[std::clamp(theme_cfg_.behavior.notif_style, 0, 2)]),
                     6.5f, pal::text_faint, ui::Align::Left, mf);
        }
    }
}

void PerlexPlugin::render_settings_tab(float x, float y, float w, float h) {
    const int mf = active_menu_font_id();
    const float fh_box = 44.0f;
    const float theme_h = std::max(136.0f, h - fh_box - 4.0f);
    render_theme_tab(x, y, w, theme_h);

    float fy_box = y + theme_h + 4.0f;
    gfx_rounded_box(x, fy_box, w, fh_box, 5.0f, 1.0f, pal::border_subtle, pal::bg_card);

    // Row 1: Theme | Mode (left), Font size -/+ (right)
    const float r1_y = fy_box + 5.0f;
    std::string r1_info = std::format("Theme: {}  |  Mode: {}", theme_cfg_.name, (page_ == Page::Sculpt) ? "Edit HUD" : "Menu");
    gfx_text(x + 8.0f, r1_y + 2.5f, gfx_truncate(r1_info, std::max(60.0f, w - 90.0f), 7.5f, mf), 7.5f, pal::text_primary, ui::Align::Left, mf);

    Rect mf_plus{x + w - 22.0f, r1_y, 14.0f, 14.0f};
    Rect mf_minus{mf_plus.x - 42.0f, r1_y, 14.0f, 14.0f};
    hit_regions_.push_back({HitKind::ModFontStep, -1, 0, mf_minus});
    hit_regions_.push_back({HitKind::ModFontStep, 1, 0, mf_plus});

    gfx_rounded_box(mf_minus.x, mf_minus.y, mf_minus.w, mf_minus.h, 3.5f, 1.0f, pal::border_subtle, pal::bg_lift);
    gfx_text(mf_minus.x + 7.0f, mf_minus.y + 3.0f, "-", 7.2f, pal::text_primary, ui::Align::Center, mf);
    gfx_text((mf_minus.x + 14.0f + mf_plus.x) * 0.5f, r1_y + 3.0f, std::format("{:.1f}", module_font_size_), 6.8f, pal::text_muted, ui::Align::Center, mf);
    gfx_rounded_box(mf_plus.x, mf_plus.y, mf_plus.w, mf_plus.h, 3.5f, 1.0f, pal::border_subtle, pal::bg_lift);
    gfx_text(mf_plus.x + 7.0f, mf_plus.y + 3.0f, "+", 7.2f, pal::text_primary, ui::Align::Center, mf);

    // Row 2: Custom Font count & status (left), Import Font + Scan Assets buttons (right)
    const float r2_y = fy_box + 24.0f;
    Rect scan_r{x + w - 74.0f, r2_y, 66.0f, 14.0f};
    Rect impf_r{scan_r.x - 70.0f, r2_y, 66.0f, 14.0f};
    hit_regions_.push_back({HitKind::ScanFonts, 0, 0, scan_r});
    hit_regions_.push_back({HitKind::ImportFontOpen, 0, 0, impf_r});

    std::string r2_info = std::format("Fonts: {} baked  |  BG: {}", baked_fonts_.size(), custom_bg_files_.size());
    gfx_text(x + 8.0f, r2_y + 3.0f, gfx_truncate(r2_info, std::max(50.0f, impf_r.x - x - 14.0f), 6.8f, mf), 6.8f, pal::text_muted, ui::Align::Left, mf);

    gfx_rounded_box(impf_r.x, impf_r.y, impf_r.w, impf_r.h, 3.5f, 1.0f, pal::accent.with_alpha(180),
                    impf_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_lift);
    gfx_text(impf_r.x + impf_r.w * 0.5f, impf_r.y + 3.0f, "Import Font", 6.8f, pal::text_primary, ui::Align::Center, mf);

    gfx_rounded_box(scan_r.x, scan_r.y, scan_r.w, scan_r.h, 3.5f, 1.0f, pal::border_subtle,
                    scan_r.contains(last_mx_, last_my_) ? pal::bg_card_hover : pal::bg_lift);
    gfx_text(scan_r.x + scan_r.w * 0.5f, scan_r.y + 3.0f, "Scan Assets", 6.8f, pal::text_primary, ui::Align::Center, mf);
}

void PerlexPlugin::render_import_font_modal(float gw, float gh) {
    const int mf = active_menu_font_id();
    gfx_rect(0, 0, gw, gh, Rgba(0, 0, 0, 140));
    const float mw = std::min(gw - 32.0f, 320.0f);
    const float mh = std::min(gh - 32.0f, 214.0f);
    const float mx = (gw - mw) * 0.5f;
    const float my = (gh - mh) * 0.5f;
    render_themed_box(mx, my, mw, mh, 7.0f, 1.0f, pal::accent, pal::bg_obsidian, true);

    gfx_text(mx + 10.0f, my + 8.0f, "Import Font (.ttf / .otf)", 9.0f, pal::text_primary, ui::Align::Left, mf);
    Rect cls_r{mx + mw - 20.0f, my + 6.0f, 14.0f, 14.0f};
    hit_regions_.push_back({HitKind::ImportFontClose, 0, 0, cls_r});
    gfx_rounded_box(cls_r.x, cls_r.y, cls_r.w, cls_r.h, 3.5f, 1.0f, pal::border_subtle,
                    cls_r.contains(last_mx_, last_my_) ? pal::status_danger : pal::bg_card);
    gfx_icon(cls_r.x + 3.0f, cls_r.y + 3.0f, 8.0f, 8.0f, "close", pal::text_primary);

    gfx_text(mx + 10.0f, my + 24.0f, "Place .ttf/.otf in perlex.data/ or perlex.data/fonts/:", 6.8f, pal::text_muted, ui::Align::Left, mf);

    Rect in_r{mx + 10.0f, my + 37.0f, mw - 72.0f, 16.0f};
    Rect go_r{in_r.x + in_r.w + 4.0f, my + 37.0f, 48.0f, 16.0f};
    hit_regions_.push_back({HitKind::ImportFontPathEdit, 0, 0, in_r});
    hit_regions_.push_back({HitKind::ImportFontPick, -1, 0, go_r});
    gfx_rounded_box(in_r.x, in_r.y, in_r.w, in_r.h, 3.5f, 1.0f,
                    import_font_input_focused_ ? pal::accent : pal::border_subtle, pal::bg_input);
    std::string disp = import_font_input_.empty() ? "fonts/example.ttf" : import_font_input_;
    gfx_text(in_r.x + 5.0f, in_r.y + 4.0f, gfx_truncate(disp, in_r.w - 10.0f, 7.2f, mf), 7.2f,
             import_font_input_.empty() ? pal::text_faint : pal::text_primary, ui::Align::Left, mf);
    if (import_font_input_focused_ && std::fmod(now_, 1.0) < 0.52) {
        float cx = in_r.x + 5.0f + gfx_text_width(import_font_input_, 7.2f, mf);
        gfx_rect(std::min(cx, in_r.x + in_r.w - 4.0f), in_r.y + 3.0f, 1.0f, in_r.h - 6.0f, pal::accent);
    }
    gfx_rounded_box(go_r.x, go_r.y, go_r.w, go_r.h, 3.5f, 1.0f, pal::accent, theme_cfg_.palette.toggle_on);
    gfx_text(go_r.x + go_r.w * 0.5f, go_r.y + 4.0f, "Import", 7.2f, pal::text_primary, ui::Align::Center, mf);

    gfx_text(mx + 10.0f, my + 59.0f, std::format("Discovered fonts ({}):", custom_font_files_.size()), 6.8f, pal::text_faint, ui::Align::Left, mf);
    Rect rescan_r{mx + mw - 56.0f, my + 57.0f, 46.0f, 12.0f};
    hit_regions_.push_back({HitKind::ScanFonts, 0, 0, rescan_r});
    gfx_rounded_box(rescan_r.x, rescan_r.y, rescan_r.w, rescan_r.h, 3.0f, 1.0f, pal::border_subtle, pal::bg_card);
    gfx_text(rescan_r.x + rescan_r.w * 0.5f, rescan_r.y + 2.0f, "Rescan", 6.5f, pal::text_muted, ui::Align::Center, mf);

    float ly = my + 74.0f;
    if (custom_font_files_.empty()) {
        gfx_text(mx + 10.0f, ly + 8.0f, "No .ttf/.otf files found yet. Drop one and click Rescan.", 7.0f, pal::text_muted, ui::Align::Left, mf);
    } else {
        for (int i = 0; i < static_cast<int>(custom_font_files_.size()) && ly + 17.0f <= my + mh - 8.0f; ++i) {
            Rect fr{mx + 10.0f, ly, mw - 20.0f, 15.0f};
            hit_regions_.push_back({HitKind::ImportFontPick, i, 0, fr});
            bool hov = fr.contains(last_mx_, last_my_);
            gfx_rounded_box(fr.x, fr.y, fr.w, fr.h, 3.5f, 1.0f, hov ? pal::accent : pal::border_subtle,
                            hov ? pal::bg_card_hover : pal::bg_card);
            gfx_text(fr.x + 6.0f, fr.y + 3.5f, gfx_truncate(custom_font_files_[i], fr.w - 48.0f, 7.2f, mf), 7.2f, pal::text_primary, ui::Align::Left, mf);
            gfx_text(fr.x + fr.w - 6.0f, fr.y + 3.5f, "Load", 7.0f, pal::accent, ui::Align::Right, mf);
            ly += 17.5f;
        }
    }
}

void PerlexPlugin::handle_theme_drag(float mx, float my) {
    Rgba* tgt_ptr = nullptr;
    if (dragging_theme_slot_ == 100 && expanded_color_mod_ >= 0 && expanded_color_idx_ >= 0) {
        tgt_ptr = &modules_[expanded_color_mod_].settings[expanded_color_idx_].color_val;
    } else if (dragging_theme_slot_ >= 0 && dragging_theme_slot_ < 12) {
        theme_token_idx_ = dragging_theme_slot_;
        tgt_ptr = active_theme_token_ptr();
    } else {
        return;
    }
    Rgba& tgt = *tgt_ptr;
    HsvColor hsv = rgb_to_hsv(tgt);
    const Rect& r = active_theme_rect_;
    if (dragging_theme_part_ == 1) {
        hsv.s = std::clamp((mx - r.x) / std::max(1.0f, r.w), 0.0f, 1.0f);
        hsv.v = 1.0f - std::clamp((my - r.y) / std::max(1.0f, r.h), 0.0f, 1.0f);
        tgt = hsv_to_rgb(hsv, tgt.a);
    } else if (dragging_theme_part_ == 2) {
        hsv.h = std::clamp((mx - r.x) / std::max(1.0f, r.w), 0.0f, 0.999f);
        tgt = hsv_to_rgb(hsv, tgt.a);
    } else if (dragging_theme_part_ == 3) {
        tgt.a = static_cast<uint8_t>(std::clamp((mx - r.x) / std::max(1.0f, r.w), 0.0f, 1.0f) * 255.0f);
    }
    if (dragging_theme_slot_ < 12)
        theme_cfg_.apply_to_palette();
}

void PerlexPlugin::apply_hex_to_slot(int slot, const std::string& hex) {
    if (slot < 0 || slot >= 12 || (hex.size() != 6 && hex.size() != 8)) return;
    auto parse2 = [&](size_t off) -> uint8_t {
        unsigned int v = 0;
        for (size_t i = 0; i < 2; ++i) {
            char c = hex[off + i];
            v = (v << 4) | static_cast<unsigned int>(std::isdigit(c) ? (c - '0') : (std::toupper(c) - 'A' + 10));
        }
        return static_cast<uint8_t>(v);
    };
    int prev = theme_token_idx_;
    theme_token_idx_ = slot;
    Rgba* tgt = active_theme_token_ptr();
    theme_token_idx_ = prev;
    tgt->r = parse2(0);
    tgt->g = parse2(2);
    tgt->b = parse2(4);
    if (hex.size() == 8) tgt->a = parse2(6);
    theme_cfg_.apply_to_palette();
    save_config();
}

void PerlexPlugin::handle_right_click(float mx, float my) {
    if (import_font_open_)
        return;
    if (page_ == Page::Sculpt) {
        for (int i = static_cast<int>(modules_.size()) - 1; i >= 0; --i) {
            const auto& m = modules_[i];
            if (!m.hud.is_hud || !m.enabled) continue;
            Rect wr{m.hud.x, m.hud.y, m.hud.w * m.hud.scale, m.hud.h * m.hud.scale};
            if (wr.contains(mx, my)) {
                ctx_menu_open_ = true;
                ctx_menu_mod_ = i;
                ctx_menu_x_ = mx;
                ctx_menu_y_ = my;
                return;
            }
        }
        for (const auto& hr : hit_regions_) {
            if (hr.kind == HitKind::SculptRailIcon && hr.rect.contains(mx, my)) {
                ctx_menu_open_ = true;
                ctx_menu_mod_ = hr.index;
                ctx_menu_x_ = mx;
                ctx_menu_y_ = my;
                return;
            }
        }
        ctx_menu_open_ = false;
        return;
    }
    if (page_ != Page::Cards)
        return;
    for (const auto& hr : hit_regions_) {
        if (hr.kind == HitKind::ModuleToggle && hr.rect.contains(mx, my)) {
            selected_module_ = hr.index;
            closing_module_ = hr.index;
            insp_open_ = true;
            target_insp_scroll_ = 0.0f;
            return;
        }
    }
}

void PerlexPlugin::handle_click(float mx, float my) {
    search_focused_ = false;
    import_font_input_focused_ = false;
    capturing_module_ = -1;
    editing_hex_slot_ = -1;
    editing_setting_mod_ = -1;
    editing_setting_idx_ = -1;
    editing_slider_mod_ = -1;
    editing_slider_idx_ = -1;

    if (import_font_open_) {
        for (auto it = hit_regions_.rbegin(); it != hit_regions_.rend(); ++it) {
            const auto& hr = *it;
            if (!hr.rect.contains(mx, my)) continue;
            if (hr.kind == HitKind::ImportFontClose) {
                import_font_open_ = false;
                return;
            } else if (hr.kind == HitKind::ImportFontPathEdit) {
                import_font_input_focused_ = true;
                return;
            } else if (hr.kind == HitKind::ScanFonts) {
                scan_custom_assets();
                push_toast(std::format("Found {} fonts", custom_font_files_.size()));
                return;
            } else if (hr.kind == HitKind::ImportFontPick) {
                std::string target = (hr.index >= 0 && hr.index < static_cast<int>(custom_font_files_.size()))
                    ? custom_font_files_[hr.index]
                    : import_font_input_;
                if (import_ttf_font_from_storage(target)) {
                    std::string chosen = baked_fonts_.back().name;
                    for (const auto& bf : baked_fonts_) {
                        if (bf.source_path == target || bf.name == target) {
                            chosen = bf.name;
                            break;
                        }
                    }
                    theme_cfg_.style.menu_font_name = chosen;
                    import_font_open_ = false;
                    save_config();
                    push_toast(std::format("Imported font: {}", chosen));
                } else {
                    push_toast("Failed to load font (check path & TTF/OTF)");
                }
                return;
            }
        }
        return;
    }

    if (open_choice_mod_ == -2) {
        auto names = available_font_names();
        for (const auto& hr : hit_regions_) {
            if (hr.kind == HitKind::SettingChoiceItem && hr.rect.contains(mx, my)) {
                if (hr.sub_index >= 0 && hr.sub_index < static_cast<int>(names.size()))
                    theme_cfg_.style.menu_font_name = names[hr.sub_index];
                open_choice_mod_ = -1;
                open_choice_idx_ = -1;
                save_config();
                return;
            }
        }
        open_choice_mod_ = -1;
        open_choice_idx_ = -1;
    } else if (open_choice_mod_ >= 0 && open_choice_idx_ >= 0) {
        for (const auto& hr : hit_regions_) {
            if (hr.kind == HitKind::SettingChoiceItem && hr.rect.contains(mx, my)) {
                auto& s = modules_[open_choice_mod_].settings[open_choice_idx_];
                if (hr.sub_index >= 0 && hr.sub_index < static_cast<int>(s.choices.size()))
                    s.choice_idx = hr.sub_index;
                open_choice_mod_ = -1;
                open_choice_idx_ = -1;
                save_config();
                return;
            }
        }
        open_choice_mod_ = -1;
        open_choice_idx_ = -1;
    }

    if (page_ == Page::Sculpt) {
        if (ctx_menu_open_) {
            for (const auto& hr : hit_regions_) {
                if (hr.kind == HitKind::SculptCtxItem && hr.rect.contains(mx, my)) {
                    int mi = ctx_menu_mod_;
                    ctx_menu_open_ = false;
                    if (mi < 0 || mi >= static_cast<int>(modules_.size())) return;
                    auto& m = modules_[mi];
                    if (hr.index == 0) {
                        selected_module_ = mi;
                        closing_module_ = mi;
                        insp_open_ = true;
                        target_insp_scroll_ = 0.0f;
                    } else if (hr.index == 1) {
                        auto defs = build_modules();
                        if (mi < static_cast<int>(defs.size())) {
                            m.hud.x = defs[mi].hud.x;
                            m.hud.y = defs[mi].hud.y;
                        }
                        save_config();
                    } else if (hr.index == 2) {
                        m.hud.scale = 1.0f;
                        for (auto& s : m.settings) {
                            if (s.name == "Scale") s.fval = 1.0f;
                        }
                        save_config();
                    } else if (hr.index == 3) {
                        m.hud.z_order = ++top_z_counter_;
                        save_config();
                    } else if (hr.index == 4) {
                        m.enabled = false;
                        if (selected_module_ == mi) insp_open_ = false;
                        save_config();
                    }
                    return;
                }
            }
        }
        const float rail_x = theme_cfg_.behavior.rail_right ? (last_gw_ - 34.0f) : 6.0f;
        const Rect rail_rect{rail_x, 36.0f, 28.0f, last_gh_ - 44.0f};
        if (rail_rect.contains(mx, my)) {
            for (const auto& hr : hit_regions_) {
                if ((hr.kind == HitKind::SculptRailToggleSide || hr.kind == HitKind::SculptRailIcon) && hr.rect.contains(mx, my)) {
                    if (hr.kind == HitKind::SculptRailToggleSide) {
                        theme_cfg_.behavior.rail_right = !theme_cfg_.behavior.rail_right;
                        save_config();
                    } else {
                        dragging_rail_mod_ = hr.index;
                        ctx_menu_open_ = false;
                    }
                    return;
                }
            }
            dragging_rail_scroll_ = true;
            rail_scroll_start_y_ = my;
            rail_scroll_start_val_ = rail_target_scroll_;
            ctx_menu_open_ = false;
            return;
        }
        if (insp_open_ && insp_bounds_.contains(mx, my)) {
            for (const auto& hr : hit_regions_) {
                if ((hr.kind == HitKind::ModuleToggle || hr.kind == HitKind::SettingsReset ||
                     hr.kind == HitKind::SculptCloseInline || hr.kind == HitKind::HudScaleStep ||
                     hr.kind == HitKind::SettingBool ||
                     hr.kind == HitKind::SettingSlider || hr.kind == HitKind::SettingChoice ||
                     hr.kind == HitKind::SettingColor || hr.kind == HitKind::SettingText) && hr.rect.contains(mx, my)) {
                    if (hr.kind == HitKind::SculptCloseInline) {
                        insp_open_ = false;
                    } else if (hr.kind == HitKind::HudScaleStep) {
                        auto& m = modules_[hr.index];
                        float ds = (hr.sub_index > 0) ? 0.1f : -0.1f;
                        m.hud.scale = std::clamp(m.hud.scale + ds, 0.5f, 2.5f);
                        for (auto& s : m.settings) {
                            if (s.name == "Scale") s.fval = m.hud.scale;
                        }
                        save_config();
                    } else if (hr.kind == HitKind::ModuleToggle) {
                        modules_[hr.index].enabled = !modules_[hr.index].enabled;
                        save_config();
                    } else if (hr.kind == HitKind::SettingsReset) {
                        auto defs = build_modules();
                        if (hr.index >= 0 && hr.index < static_cast<int>(defs.size()))
                            modules_[hr.index].settings = std::move(defs[hr.index].settings);
                        save_config();
                    } else if (hr.kind == HitKind::SettingBool) {
                        modules_[hr.index].settings[hr.sub_index].bval = !modules_[hr.index].settings[hr.sub_index].bval;
                        save_config();
                    } else if (hr.kind == HitKind::SettingChoice) {
                        if (open_choice_mod_ == hr.index && open_choice_idx_ == hr.sub_index) {
                            open_choice_mod_ = -1;
                            open_choice_idx_ = -1;
                        } else {
                            open_choice_mod_ = hr.index;
                            open_choice_idx_ = hr.sub_index;
                            open_choice_rect_ = hr.rect;
                        }
                    } else if (hr.kind == HitKind::SettingColor) {
                        expanded_color_mod_ = hr.index;
                        expanded_color_idx_ = hr.sub_index;
                    } else if (hr.kind == HitKind::SettingText) {
                        editing_setting_mod_ = hr.index;
                        editing_setting_idx_ = hr.sub_index;
                        text_cursor_ = modules_[hr.index].settings[hr.sub_index].sval.size();
                    } else if (hr.kind == HitKind::SettingSlider) {
                        auto& m = modules_[hr.index];
                        auto& s = m.settings[hr.sub_index];
                        dragging_slider_ = hr.sub_index;
                        active_slider_rect_ = hr.rect;
                        float t = std::clamp((mx - hr.rect.x) / std::max(1.0f, hr.rect.w), 0.0f, 1.0f);
                        s.fval = s.fmin + t * (s.fmax - s.fmin);
                        if (s.name == "Scale" && m.hud.is_hud) m.hud.scale = s.fval;
                    }
                    return;
                }
            }
            return;
        }
    }

    if (page_ == Page::Cards && slide_over_insp_ && insp_open_ && !insp_bounds_.contains(mx, my)) {
        bool in_dropdown = (open_choice_mod_ != -1 && open_choice_rect_.contains(mx, my));
        if (!in_dropdown) {
            insp_open_ = false;
            open_choice_mod_ = -1;
            open_choice_idx_ = -1;
            return;
        }
    }

    for (const auto& hr : hit_regions_) {
        if (!hr.rect.contains(mx, my))
            continue;
        switch (hr.kind) {
            case HitKind::NavPage:
                page_ = static_cast<Page>(hr.index);
                ctx_menu_open_ = false;
                insp_open_ = false;
                save_config();
                return;
            case HitKind::CloseMenu:
                close_menu();
                return;
            case HitKind::SearchBox:
                search_focused_ = true;
                text_cursor_ = search_.size();
                text_sel_start_ = text_cursor_;
                return;
            case HitKind::SearchClear:
                search_.clear();
                text_cursor_ = 0;
                text_sel_start_ = 0;
                target_scroll_y_ = 0.0f;
                search_focused_ = false;
                return;
            case HitKind::ClockStep:
                clock_offset_min_ = std::clamp(clock_offset_min_ + hr.index, -720, 840);
                return;
            case HitKind::ThemePreset: {
                (void)apply_theme_preset(theme_cfg_, hr.index);
                save_config();
                return;
            }
            case HitKind::ThemeReset:
                theme_cfg_ = make_default_theme();
                theme_cfg_.apply_to_palette();
                save_config();
                return;
            case HitKind::ThemeSubTab:
                theme_subtab_ = hr.index;
                return;
            case HitKind::ThemeTokenSelect:
                theme_token_idx_ = hr.index;
                return;
            case HitKind::ThemeLayoutSelect:
                theme_cfg_.layout = static_cast<LayoutMode>(hr.index);
                save_config();
                return;
            case HitKind::ThemeBorderStyle:
                theme_cfg_.style.border_style = static_cast<BorderStyle>(hr.index);
                save_config();
                return;
            case HitKind::ThemeWidgetStyle:
                theme_cfg_.widgets.default_style = static_cast<WidgetStyleKind>(hr.index);
                save_config();
                return;
            case HitKind::ThemeBgFx:
                theme_cfg_.background.mode = static_cast<BackgroundFxMode>(hr.index);
                theme_cfg_.background.grid = (theme_cfg_.background.mode == BackgroundFxMode::Grid);
                save_config();
                return;
            case HitKind::ThemeStyleSlider: {
                dragging_theme_slider_ = hr.index;
                active_theme_slider_rect_ = hr.rect;
                float t = std::clamp((mx - hr.rect.x) / std::max(1.0f, hr.rect.w), 0.0f, 1.0f);
                if (hr.index == 0) theme_cfg_.palette.global_alpha = 0.25f + t * 0.75f;
                else if (hr.index == 1) theme_cfg_.style.border_width = 0.5f + t * 2.5f;
                else if (hr.index == 2) theme_cfg_.style.radius = t * 12.0f;
                else if (hr.index == 3) ui_scale_ = 0.70f + t * 0.60f;
                theme_cfg_.apply_to_palette();
                return;
            }
            case HitKind::CtxSlider: {
                dragging_theme_slider_ = 10 + hr.index;
                active_theme_slider_rect_ = hr.rect;
                float t = std::clamp((mx - hr.rect.x) / std::max(1.0f, hr.rect.w), 0.0f, 1.0f);
                if (hr.index == 0) theme_cfg_.context_menu.radius = t * 12.0f;
                else if (hr.index == 1) theme_cfg_.context_menu.item_height = 14.0f + t * 12.0f;
                else if (hr.index == 2) theme_cfg_.context_menu.width = 96.0f + t * 84.0f;
                else if (hr.index == 3) theme_cfg_.palette.dim_alpha = t * 0.85f;
                theme_cfg_.apply_to_palette();
                return;
            }
            case HitKind::CtxBorderCycle:
                theme_cfg_.context_menu.border_style = static_cast<ContextBorderStyle>(hr.index);
                save_config();
                return;
            case HitKind::CtxIconAlign:
                theme_cfg_.context_menu.icon_align = hr.index;
                save_config();
                return;
            case HitKind::CtxToggle:
                if (hr.index == 0) theme_cfg_.context_menu.shadow = !theme_cfg_.context_menu.shadow;
                else if (hr.index == 1) theme_cfg_.context_menu.accent_on_hover = !theme_cfg_.context_menu.accent_on_hover;
                else if (hr.index == 2) theme_cfg_.context_menu.separators = !theme_cfg_.context_menu.separators;
                else if (hr.index == 3) theme_cfg_.behavior.esc_to_cards = !theme_cfg_.behavior.esc_to_cards;
                else if (hr.index == 4) theme_cfg_.behavior.rail_right = !theme_cfg_.behavior.rail_right;
                save_config();
                return;
            case HitKind::ThemeBehaviorToggle:
                if (hr.index == 0) theme_cfg_.style.shadow = !theme_cfg_.style.shadow;
                else if (hr.index == 1) theme_cfg_.style.glow = !theme_cfg_.style.glow;
                else if (hr.index == 2) theme_cfg_.style.uppercase = !theme_cfg_.style.uppercase;
                else if (hr.index == 3) theme_cfg_.behavior.sounds = !theme_cfg_.behavior.sounds;
                save_config();
                return;
            case HitKind::ThemeExportJson: {
                std::string j = theme_cfg_.to_json();
                std::vector<uint8_t> bytes(j.begin(), j.end());
                (void)perlin::api::storage_write("perlex_theme_export.json", std::move(bytes));
                push_toast("Exported perlex_theme_export.json");
                return;
            }
            case HitKind::ThemeImportJson:
                if (auto res = perlin::api::storage_read("perlex_theme_import.json")) {
                    std::string j(res->value.begin(), res->value.end());
                    if (theme_cfg_.from_json(j)) {
                        theme_cfg_.apply_to_palette();
                        save_config();
                        push_toast("Imported theme JSON");
                    }
                } else {
                    push_toast("Place perlex_theme_import.json in storage");
                }
                return;
            case HitKind::ThemeAssetSelect:
                if (hr.index >= 0 && hr.index < static_cast<int>(custom_bg_files_.size())) {
                    theme_cfg_.assets.background_image = custom_bg_files_[hr.index];
                    if (load_custom_bg_texture(theme_cfg_.assets.background_image)) {
                        theme_cfg_.background.mode = BackgroundFxMode::Image;
                        save_config();
                        push_toast("Loaded custom background");
                    }
                }
                return;
            case HitKind::MenuFontCycle: {
                if (open_choice_mod_ == -2) {
                    open_choice_mod_ = -1;
                    open_choice_idx_ = -1;
                } else {
                    open_choice_mod_ = -2;
                    open_choice_idx_ = 0;
                    open_choice_rect_ = hr.rect;
                }
                return;
            }
            case HitKind::ResizeModeToggle:
                theme_cfg_.behavior.resize_corners = !theme_cfg_.behavior.resize_corners;
                save_config();
                return;
            case HitKind::NotifStyleSelect:
                theme_cfg_.behavior.notif_style = std::clamp(hr.index, 0, 2);
                save_config();
                return;
            case HitKind::NotifToggle:
                if (hr.index == 0) theme_cfg_.behavior.notif_show_bar = !theme_cfg_.behavior.notif_show_bar;
                else if (hr.index == 1) theme_cfg_.behavior.notif_show_pip = !theme_cfg_.behavior.notif_show_pip;
                save_config();
                return;
            case HitKind::NotifDurStep:
                theme_cfg_.behavior.notif_duration = std::clamp(theme_cfg_.behavior.notif_duration + hr.index * 0.5f, 1.5f, 6.0f);
                save_config();
                return;
            case HitKind::NotifTest:
                push_toast("Test notification");
                return;
            case HitKind::ImportFontOpen:
                scan_custom_assets();
                import_font_open_ = true;
                import_font_input_focused_ = false;
                return;
            case HitKind::ImportFontClose:
                import_font_open_ = false;
                return;
            case HitKind::ImportFontPathEdit:
                import_font_input_focused_ = true;
                return;
            case HitKind::ImportFontPick:
                return;
            case HitKind::SculptCornerResize: {
                resize_corner_ = hr.sub_index;
                selected_hud_ = hr.index;
                const auto& h = modules_[hr.index].hud;
                float x0 = h.x, y0 = h.y, x1 = h.x + h.w * h.scale, y1 = h.y + h.h * h.scale;
                // Anchor is the corner diagonal from dragged corner: 0=TL->BR, 1=TR->BL, 2=BR->TL, 3=BL->TR
                resize_anchor_x_ = (resize_corner_ == 0 || resize_corner_ == 3) ? x1 : x0;
                resize_anchor_y_ = (resize_corner_ == 0 || resize_corner_ == 1) ? y1 : y0;
                ctx_menu_open_ = false;
                return;
            }
            case HitKind::SculptWidget:
                selected_hud_ = hr.index;
                dragging_hud_ = hr.index;
                drag_off_x_ = mx - modules_[hr.index].hud.x;
                drag_off_y_ = my - modules_[hr.index].hud.y;
                ctx_menu_open_ = false;
                return;
            case HitKind::SculptRailIcon:
                dragging_rail_mod_ = hr.index;
                ctx_menu_open_ = false;
                return;
            case HitKind::SculptRailToggleSide:
                theme_cfg_.behavior.rail_right = !theme_cfg_.behavior.rail_right;
                save_config();
                return;
            case HitKind::SculptCloseInline:
                insp_open_ = false;
                return;
            case HitKind::SculptHelpToggle:
                sculpt_help_open_ = !sculpt_help_open_;
                return;
            case HitKind::SculptCtxItem: {
                int mi = ctx_menu_mod_;
                ctx_menu_open_ = false;
                if (mi < 0 || mi >= static_cast<int>(modules_.size())) return;
                auto& m = modules_[mi];
                if (hr.index == 0) {
                    selected_module_ = mi;
                    closing_module_ = mi;
                    insp_open_ = true;
                    target_insp_scroll_ = 0.0f;
                } else if (hr.index == 1) {
                    auto defs = build_modules();
                    if (mi < static_cast<int>(defs.size())) {
                        m.hud.x = defs[mi].hud.x;
                        m.hud.y = defs[mi].hud.y;
                    }
                    save_config();
                } else if (hr.index == 2) {
                    m.hud.scale = 1.0f;
                    for (auto& s : m.settings) {
                        if (s.name == "Scale") s.fval = 1.0f;
                    }
                    save_config();
                } else if (hr.index == 3) {
                    m.hud.z_order = ++top_z_counter_;
                    save_config();
                } else if (hr.index == 4) {
                    m.enabled = false;
                    if (selected_module_ == mi) insp_open_ = false;
                    save_config();
                }
                return;
            }
            case HitKind::UiScaleStep:
                ui_scale_ = std::clamp(ui_scale_ + (hr.index > 0 ? 0.08f : -0.08f), 0.70f, 1.30f);
                return;
            case HitKind::ModFontStep:
                module_font_size_ = std::clamp(module_font_size_ + (hr.index > 0 ? 0.5f : -0.5f), 4.5f, 11.0f);
                save_config();
                return;
            case HitKind::MenuBindCapture:
                capturing_menu_bind_ = true;
                return;
            case HitKind::ResetAll:
                for (auto& m : modules_)
                    m.enabled = false;
                save_config();
                return;
            case HitKind::BindCapture:
                capturing_steal_key_ = false;
                capturing_module_ = hr.index;
                return;
            case HitKind::SkinStealKeyCapture:
                capturing_module_ = -1;
                capturing_steal_key_ = true;
                return;
            case HitKind::BindModeToggle:
                modules_[hr.index].hold_mode = !modules_[hr.index].hold_mode;
                save_config();
                return;
            case HitKind::CategoryTab:
                filter_cat_ = static_cast<Category>(hr.index);
                target_scroll_y_ = 0.0f;
                insp_open_ = false;
                open_choice_mod_ = -1;
                open_choice_idx_ = -1;
                return;
            case HitKind::ModuleToggle:
#ifdef PERLEX_TOUCH
                if (page_ == Page::Cards && !(insp_open_ && insp_bounds_.contains(mx, my)) && !ctrl_down_) {
                    pending_card_toggle_ = hr.index;
                    return;
                }
#endif
                if (ctrl_down_) {
                    modules_[hr.index].favorite = !modules_[hr.index].favorite;
                    modules_[hr.index].star_pop = 1.0f;
                } else {
                    modules_[hr.index].enabled = !modules_[hr.index].enabled;
                }
                save_config();
                return;
            case HitKind::ModuleStar:
                modules_[hr.index].favorite = !modules_[hr.index].favorite;
                modules_[hr.index].star_pop = 1.0f;
                save_config();
                return;
            case HitKind::ModuleSettings:
                if (insp_open_ && selected_module_ == hr.index) {
                    insp_open_ = false;
                } else {
                    selected_module_ = hr.index;
                    closing_module_ = hr.index;
                    insp_open_ = true;
                    target_insp_scroll_ = 0.0f;
                }
                return;
            case HitKind::SettingsReset: {
                auto defaults = build_modules();
                if (hr.index >= 0 && hr.index < static_cast<int>(defaults.size())) {
                    modules_[hr.index].settings = std::move(defaults[hr.index].settings);
                    modules_[hr.index].bind_key = defaults[hr.index].bind_key;
                    modules_[hr.index].hold_mode = defaults[hr.index].hold_mode;
                }
                save_config();
                return;
            }
            case HitKind::SettingsClose:
                insp_open_ = false;
                open_choice_mod_ = -1;
                open_choice_idx_ = -1;
                return;
            case HitKind::SettingBool: {
                auto& s = modules_[hr.index].settings[hr.sub_index];
                s.bval = !s.bval;
                save_config();
                return;
            }
            case HitKind::SettingChoiceItem:
                return;
            case HitKind::SettingChoice: {
                if (open_choice_mod_ == hr.index && open_choice_idx_ == hr.sub_index) {
                    open_choice_mod_ = -1;
                    open_choice_idx_ = -1;
                } else {
                    open_choice_mod_ = hr.index;
                    open_choice_idx_ = hr.sub_index;
                    open_choice_rect_ = hr.rect;
                }
                return;
            }
            case HitKind::SettingText:
                editing_setting_mod_ = hr.index;
                editing_setting_idx_ = hr.sub_index;
                return;
            case HitKind::SliderText:
                editing_slider_mod_ = hr.index;
                editing_slider_idx_ = hr.sub_index;
                slider_buf_ = std::format("{:.2f}", modules_[hr.index].settings[hr.sub_index].fval);
                return;
            case HitKind::SettingColor:
                if (expanded_color_mod_ == hr.index && expanded_color_idx_ == hr.sub_index) {
                    expanded_color_mod_ = -1;
                    expanded_color_idx_ = -1;
                } else {
                    expanded_color_mod_ = hr.index;
                    expanded_color_idx_ = hr.sub_index;
                }
                return;
            case HitKind::SettingColorSV:
            case HitKind::SettingColorHue:
            case HitKind::SettingColorAlpha:
                expanded_color_mod_ = hr.index;
                expanded_color_idx_ = hr.sub_index;
                dragging_theme_slot_ = 100;
                dragging_theme_part_ = (hr.kind == HitKind::SettingColorSV) ? 1 : (hr.kind == HitKind::SettingColorHue ? 2 : 3);
                active_theme_rect_ = hr.rect;
                handle_theme_drag(mx, my);
                return;
            case HitKind::SettingSlider: {
                auto& m = modules_[hr.index];
                auto& s = m.settings[hr.sub_index];
                dragging_slider_ = hr.sub_index;
                active_slider_rect_ = hr.rect;
                float t = std::clamp((mx - hr.rect.x) / std::max(1.0f, hr.rect.w), 0.0f, 1.0f);
                s.fval = s.fmin + t * (s.fmax - s.fmin);
                if (s.name == "Scale" && m.hud.is_hud)
                    m.hud.scale = s.fval;
                return;
            }
            case HitKind::ThemeSV:
                dragging_theme_slot_ = hr.index;
                dragging_theme_part_ = 1;
                active_theme_rect_ = hr.rect;
                handle_theme_drag(mx, my);
                return;
            case HitKind::ThemeHue:
                dragging_theme_slot_ = hr.index;
                dragging_theme_part_ = 2;
                active_theme_rect_ = hr.rect;
                handle_theme_drag(mx, my);
                return;
            case HitKind::ThemeAlpha:
                dragging_theme_slot_ = hr.index;
                dragging_theme_part_ = 3;
                active_theme_rect_ = hr.rect;
                handle_theme_drag(mx, my);
                return;
            case HitKind::ThemeHex: {
                int prev = theme_token_idx_;
                theme_token_idx_ = hr.index;
                Rgba* tgt = active_theme_token_ptr();
                theme_token_idx_ = prev;
                editing_hex_slot_ = hr.index;
                hex_buf_ = std::format("{:02X}{:02X}{:02X}{:02X}", tgt->r, tgt->g, tgt->b, tgt->a);
                return;
            }
            case HitKind::ScanFonts:
                scan_custom_assets();
                push_toast(std::format("Assets: {} bg, {} fonts", custom_bg_files_.size(), custom_font_files_.size()));
                return;
            case HitKind::HudResize:
                resizing_hud_ = hr.index;
                selected_hud_ = hr.index;
                return;
            case HitKind::HudScaleStep: {
                auto& m = modules_[hr.index];
                float ds = (hr.sub_index > 0) ? 0.1f : -0.1f;
                m.hud.scale = std::clamp(m.hud.scale + ds, 0.5f, 2.5f);
                for (auto& s : m.settings) {
                    if (s.name == "Scale") s.fval = m.hud.scale;
                }
                save_config();
                return;
            }
            case HitKind::HudSnap:
                snap_enabled_ = !snap_enabled_;
                return;
            case HitKind::HudGrid:
                show_grid_ = !show_grid_;
                return;
            case HitKind::HudDone:
                page_ = Page::Cards;
                save_config();
                return;
            case HitKind::CrosshairPixel: {
                const float cell = ch_grid_rect_.w / static_cast<float>(kCrosshairGrid);
                int gx = std::clamp(static_cast<int>((mx - ch_grid_rect_.x) / cell), 0, kCrosshairGrid - 1);
                int gy = std::clamp(static_cast<int>((my - ch_grid_rect_.y) / cell), 0, kCrosshairGrid - 1);
                ch_drawing_ = true;
                apply_crosshair_pixel(gx, gy, ch_erase_);
                return;
            }
            case HitKind::CrosshairSymX:
                ch_sym_x_ = !ch_sym_x_;
                return;
            case HitKind::CrosshairSymY:
                ch_sym_y_ = !ch_sym_y_;
                return;
            case HitKind::CrosshairErase:
                ch_erase_ = !ch_erase_;
                return;
            case HitKind::CrosshairClear:
                crosshair_bitmap_mut().assign(kCrosshairGrid * kCrosshairGrid, '0');
                save_config();
                return;
            case HitKind::GlintPixel: {
                const float cell = glint_grid_rect_.w / static_cast<float>(kGlintGrid);
                int gx = std::clamp(static_cast<int>((mx - glint_grid_rect_.x) / cell), 0, kGlintGrid - 1);
                int gy = std::clamp(static_cast<int>((my - glint_grid_rect_.y) / cell), 0, kGlintGrid - 1);
                glint_drawing_ = true;
                apply_glint_pixel(gx, gy, glint_erase_);
                return;
            }
            case HitKind::GlintSymX:
                glint_sym_x_ = !glint_sym_x_;
                return;
            case HitKind::GlintSymY:
                glint_sym_y_ = !glint_sym_y_;
                return;
            case HitKind::GlintErase:
                glint_erase_ = !glint_erase_;
                return;
            case HitKind::GlintClear:
                glint_bitmap_mut().assign(kGlintGrid * kGlintGrid, '0');
                save_config();
                return;
        }
    }
    ctx_menu_open_ = false;
    if (insp_open_ && !panel_bounds_.contains(mx, my)) {
        insp_open_ = false;
        return;
    }
}
} // namespace perlex
