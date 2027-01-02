#include "perlex_plugin.hpp"
#include "perlex_atlas.hpp"

#include <cmath>
#include <format>

namespace perlex {

std::string_view PerlexPlugin::facing_dir(float yaw) {
    float a = std::fmod(yaw, 360.0f);
    if (a < 0.0f)
        a += 360.0f;
    if (a >= 315.0f || a < 45.0f) return "S";
    if (a < 135.0f) return "W";
    if (a < 225.0f) return "N";
    return "E";
}

std::string PerlexPlugin::replace_tok(std::string s, std::string_view tok, std::string_view rep) {
    size_t p = 0;
    while ((p = s.find(tok, p)) != std::string::npos) {
        s.replace(p, tok.size(), rep);
        p += rep.size();
    }
    return s;
}

Rgba PerlexPlugin::hud_chroma(uint8_t alpha) const {
    float h = std::fmod(static_cast<float>(now_) * 0.2f, 1.0f);
    return hsv_to_rgb({h, 0.85f, 1.0f}, alpha);
}

Rgba PerlexPlugin::resolve_hud_color(std::string_view id, std::string_view col_name, std::string_view chroma_name, Rgba def) const {
    Rgba c = setting_color(id, col_name, def);
    return setting_bool(id, chroma_name, false) ? hud_chroma(c.a) : c;
}

void PerlexPlugin::draw_hud_box(ui::Canvas& g, std::string_view id, float x, float y, float w, float h, bool accent_strip) const {
    if (setting_bool(id, "Show BG", false)) {
        Rgba bgc = resolve_hud_color(id, "BG Color", "BG Chroma", Rgba{14, 14, 18, 175});
        g.rect(x, y, w, h, bgc);
        if (accent_strip)
            g.rect(x, y + 2.0f, 2.0f, std::max(2.0f, h - 4.0f), pal::accent.with_alpha(200));
    }
    if (setting_bool(id, "Border", false)) {
        float bw = setting_float(id, "Border Width", 1.0f);
        Rgba bc = resolve_hud_color(id, "Border Color", "Border Chroma", pal::border_subtle);
        g.border(x, y, w, h, bc, bw);
    }
}

std::string PerlexPlugin::to_roman(int n, bool after_v) {
    if (n <= 0) return "";
    if (!after_v && n > 5) return std::to_string(n);
    static const std::pair<int, const char*> kMap[] = {
        {1000,"M"},{900,"CM"},{500,"D"},{400,"CD"},{100,"C"},{90,"XC"},
        {50,"L"},{40,"XL"},{10,"X"},{9,"IX"},{5,"V"},{4,"IV"},{1,"I"}
    };
    std::string out;
    int rem = std::min(n, 3999);
    for (const auto& [val, sym] : kMap) {
        while (rem >= val) { out += sym; rem -= val; }
    }
    return out;
}

std::string_view PerlexPlugin::effect_display_name(abi::EffectId id) {
    switch (id) {
        case abi::EffectId::Speed: return "Speed";
        case abi::EffectId::Slowness: return "Slowness";
        case abi::EffectId::Haste: return "Haste";
        case abi::EffectId::MiningFatigue: return "Mining Fatigue";
        case abi::EffectId::Strength: return "Strength";
        case abi::EffectId::InstantHealth: return "Instant Health";
        case abi::EffectId::InstantDamage: return "Instant Damage";
        case abi::EffectId::JumpBoost: return "Jump Boost";
        case abi::EffectId::Nausea: return "Nausea";
        case abi::EffectId::Regeneration: return "Regeneration";
        case abi::EffectId::Resistance: return "Resistance";
        case abi::EffectId::FireResistance: return "Fire Resistance";
        case abi::EffectId::WaterBreathing: return "Water Breathing";
        case abi::EffectId::Invisibility: return "Invisibility";
        case abi::EffectId::Blindness: return "Blindness";
        case abi::EffectId::NightVision: return "Night Vision";
        case abi::EffectId::Hunger: return "Hunger";
        case abi::EffectId::Weakness: return "Weakness";
        case abi::EffectId::Poison: return "Poison";
        case abi::EffectId::Wither: return "Wither";
        case abi::EffectId::HealthBoost: return "Health Boost";
        case abi::EffectId::Absorption: return "Absorption";
        case abi::EffectId::Saturation: return "Saturation";
        case abi::EffectId::Levitation: return "Levitation";
        case abi::EffectId::FatalPoison: return "Fatal Poison";
        case abi::EffectId::ConduitPower: return "Conduit Power";
        case abi::EffectId::SlowFalling: return "Slow Falling";
        case abi::EffectId::BadOmen: return "Bad Omen";
        case abi::EffectId::VillageHero: return "Village Hero";
        case abi::EffectId::Darkness: return "Darkness";
        case abi::EffectId::TrialOmen: return "Trial Omen";
        case abi::EffectId::RaidOmen: return "Raid Omen";
        case abi::EffectId::WindCharged: return "Wind Charged";
        case abi::EffectId::Weaving: return "Weaving";
        case abi::EffectId::Oozing: return "Oozing";
        case abi::EffectId::Infested: return "Infested";
        default: return "Effect";
    }
}

void PerlexPlugin::civil_from_days(int64_t z, int& y, unsigned& m, unsigned& d) {
    z += 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + (mp < 10 ? 3 : -9);
    y += (m <= 2);
}

std::string PerlexPlugin::format_batch1_label(std::string_view id) const {
    if (id == "fps") {
        bool ft = setting_bool("fps", "Frametime Mode", false);
        bool dec = setting_bool("fps", "Decimals", false);
        std::string val;
        if (ft) {
            val = std::format("{:.2f}", avg_frametime_ms_);
        } else {
            float disp = fps_;
            if (setting_bool("fps", "Spoof FPS", false))
                disp *= std::clamp(setting_float("fps", "Spoofer", 1.0f), 1.0f, 10.0f);
            val = dec ? std::format("{:.1f}", disp) : std::format("{:.0f}", disp);
        }
        std::string tpl = setting_text("fps", "Format", ft ? "Frametime: {value} ms" : "FPS: {value}");
        if (ft && tpl == "FPS: {value}") tpl = "Frametime: {value} ms";
        tpl = replace_tok(std::move(tpl), "{value}", val);
        return replace_tok(std::move(tpl), "{fps}", val);
    }
    if (id == "cps") {
        std::string tpl = setting_text("cps", "Format", "CPS: {lmb} | {rmb}");
        tpl = replace_tok(std::move(tpl), "{lmb}", std::to_string(lmb_clicks_.size()));
        return replace_tok(std::move(tpl), "{rmb}", std::to_string(rmb_clicks_.size()));
    }
    if (id == "ping") {
        float pval = ping_ms_;
        if (pval >= 0.0f && setting_bool("ping", "Spoof Ping", false))
            pval *= std::clamp(setting_float("ping", "Spoofer", 1.0f), 1.0f, 10.0f);
        std::string val = (pval < 0.0f) ? "--" : std::format("{:.0f}", pval);
        std::string tpl = replace_tok(setting_text("ping", "Format", "Ping: {value}ms"), "{value}", val);
        return replace_tok(std::move(tpl), "{ping}", val);
    }
    if (id == "coords") {
        bool use_dec = setting_bool("coords", "Show Decimals", true) && !setting_bool("coords", "Compact", false);
        int dec = use_dec ? std::clamp(static_cast<int>(setting_float("coords", "Decimals", 2.0f)), 0, 6) : 0;
        auto fmt_num = [dec](double n) { return std::format("{:.{}f}", n, dec); };
        std::string dir_str = setting_bool("coords", "Show Facing", true) ? std::string(facing_dir(yaw_)) : std::string();
        const char* dn = (player_dim_ == abi::Dimension::Nether) ? "Nether" : (player_dim_ == abi::Dimension::End ? "End" : "Overworld");
        std::string s = setting_bool("coords", "Vertical Mode", false)
                            ? std::format("X: {}\nY: {}\nZ: {}", fmt_num(px_), fmt_num(py_), fmt_num(pz_))
                            : setting_text("coords", "Format", "{D} X: {X} Y: {Y} Z: {Z}");
        s = replace_tok(std::move(s), "{X}", fmt_num(px_));
        s = replace_tok(std::move(s), "{Y}", fmt_num(py_));
        s = replace_tok(std::move(s), "{Z}", fmt_num(pz_));
        s = replace_tok(std::move(s), "{x}", fmt_num(px_));
        s = replace_tok(std::move(s), "{y}", fmt_num(py_));
        s = replace_tok(std::move(s), "{z}", fmt_num(pz_));
        s = replace_tok(std::move(s), "{D}", dir_str);
        s = replace_tok(std::move(s), "{DIM}", dn);
        if (setting_bool("coords", "Show Movement Direction", false)) {
            double spd = std::hypot(vx_, vz_);
            if (spd > 0.01) {
                float myaw = static_cast<float>(std::atan2(-vx_, vz_) * 180.0 / 3.141592653589793);
                s += std::format(" [Move:{}]", facing_dir(myaw));
            }
        }
        if (setting_bool("coords", "Show Y Movement Direction", false)) {
            if (vy_ > 0.02) s += " [Up]";
            else if (vy_ < -0.02) s += " [Down]";
        }
        if (setting_bool("coords", "Show Dimension", false))
            s += std::format(" ({})", dn);
        if (setting_bool("coords", "Show Nether", false)) {
            double factor = in_nether_ ? 8.0 : 0.125;
            s += std::format(" ({:.0f}, {:.0f})", px_ * factor, pz_ * factor);
        }
        // Trim leading spaces if {D} was empty
        while (!s.empty() && s.front() == ' ') s.erase(s.begin());
        return s;
    }
    if (id == "speedometer") {
        int dec = std::clamp(static_cast<int>(setting_float("speedometer", "Decimals", 2.0f)), 0, 3);
        std::string val = std::format("{:.{}f}", speed_bps_, dec);
        std::string s = replace_tok(setting_text("speedometer", "Format", "Speed: {value} m/s"), "{value}", val);
        if (setting_bool("speedometer", "Show Peak", false))
            s += std::format(" (pk {:.1f})", peak_speed_bps_);
        return s;
    }
    if (id == "clock") {
        std::string tstr;
        std::string dstr;
        if (setting_bool("clock", "In Game Time Mode", false)) {
            int ticks = (world_time_ticks_ % 24000 + 24000) % 24000;
            int total_min = ((ticks + 6000) % 24000) * 60 / 1000;
            int hh = (total_min / 60) % 24;
            int mm = total_min % 60;
            if (setting_bool("clock", "24 Hour Format", false))
                tstr = std::format("{:02d}:{:02d}", hh, mm);
            else {
                int h12 = (hh % 12 == 0) ? 12 : (hh % 12);
                tstr = std::format("{}:{:02d} {}", h12, mm, hh >= 12 ? "PM" : "AM");
            }
        } else {
            int64_t ms = 0;
            if (auto c = perlin::api::clock()) ms = *c;
            int64_t tz_sec = static_cast<int64_t>(std::llround(setting_float("clock", "Timezone Offset (h)", 0.0f) * 3600.0f));
            int64_t local_sec = (ms / 1000) + static_cast<int64_t>(clock_offset_min_) * 60LL + tz_sec;
            int64_t days = (local_sec >= 0) ? (local_sec / 86400) : ((local_sec - 86399) / 86400);
            int64_t tod = local_sec - days * 86400;
            int hh = static_cast<int>(tod / 3600);
            int mm = static_cast<int>((tod % 3600) / 60);
            if (setting_bool("clock", "24 Hour Format", false))
                tstr = std::format("{:02d}:{:02d}", hh, mm);
            else {
                int h12 = (hh % 12 == 0) ? 12 : (hh % 12);
                tstr = std::format("{}:{:02d} {}", h12, mm, hh >= 12 ? "PM" : "AM");
            }
            if (setting_bool("clock", "Show Date", true)) {
                int yr = 2026;
                unsigned mo = 1, da = 1;
                civil_from_days(days, yr, mo, da);
                int yr_disp = setting_bool("clock", "4 Letter Year", false) ? yr : (yr % 100);
                dstr = setting_bool("clock", "mm/dd/yyyy mode", false)
                    ? std::format("{:02d}/{:02d}/{:02d}", mo, da, yr_disp)
                    : std::format("{:02d}/{:02d}/{:02d}", da, mo, yr_disp);
            }
        }
        std::string combined = dstr.empty() ? tstr
            : (setting_bool("clock", "Show Time Before Date", false) ? (tstr + " " + dstr) : (dstr + " " + tstr));
        std::string tpl = setting_text("clock", "Format", "Time: {value}");
        tpl = replace_tok(std::move(tpl), "{value}", combined);
        return replace_tok(std::move(tpl), "{time}", combined);
    }
    if (id == "stopwatch") {
        int total_ms = static_cast<int>(sw_elapsed_ * 1000.0);
        int mins = total_ms / 60000;
        int secs = (total_ms / 1000) % 60;
        int cs = (total_ms % 1000) / 10;
        std::string val = setting_bool("stopwatch", "Show MS", true)
            ? std::format("{:02d}:{:02d}.{:02d}", mins, secs, cs)
            : std::format("{:02d}:{:02d}", mins, secs);
        return replace_tok(setting_text("stopwatch", "Format", "Stopwatch: {value}"), "{value}", val);
    }
    if (id == "combo") {
        int c = setting_bool("combo", "Count to Negatives", false) ? combo_count_ : std::max(0, combo_count_);
        return replace_tok(setting_text("combo", "Format", "Combo: {value}"), "{value}", std::to_string(c));
    }
    if (id == "reach_display") {
        int dec = std::clamp(static_cast<int>(setting_float("reach_display", "Decimals", 2.0f)), 1, 3);
        std::string val = (last_reach_ <= 0.0f) ? "0.00" : std::format("{:.{}f}", last_reach_, dec);
        return replace_tok(setting_text("reach_display", "Format", "Reach: {value}"), "{value}", val);
    }
    if (id == "server_ip") {
        if (is_enabled("stream_mode") && setting_bool("stream_mode", "Mask IP", true))
            return "IP: [HIDDEN]";
        if (server_addr_.empty())
            return replace_tok(setting_text("server_ip", "Format", "IP: {value}"), "{value}", "none");
        std::string addr = server_addr_;
        if (!setting_bool("server_ip", "Show Port", false)) {
            auto pos = addr.rfind(':');
            if (pos != std::string::npos)
                addr = addr.substr(0, pos);
        }
        return replace_tok(setting_text("server_ip", "Format", "IP: {value}"), "{value}", addr);
    }
    if (id == "biome_display") {
        return std::format("Biome: #{}", biome_id_);
    }
    if (id == "entity_counter") {
        return replace_tok(setting_text("entity_counter", "Text", "Entities: {value}"), "{value}", std::to_string(nearby_ents_.size()));
    }
    if (id == "experience_info") {
        int dm = setting_choice("experience_info", "Display Mode", 2);
        bool dec = setting_bool("experience_info", "Decimal Level", true);
        std::string val;
        if (dm == 0) val = dec ? std::format("{:.2f}", static_cast<float>(xp_level_) + xp_progress_) : std::to_string(xp_level_);
        else if (dm == 1) val = std::format("{:.0f}%", xp_progress_ * 100.0f);
        else val = std::format("Lv{} ({:.0f}%)", xp_level_, xp_progress_ * 100.0f);
        return replace_tok(setting_text("experience_info", "Text", "Level: {value}"), "{value}", val);
    }
    if (id == "pot_counter") {
        int pots = 0;
        for (const auto& it : inv_cache_.slots) {
            if (!it.Empty() && it.name.find("splash_potion") != std::string::npos) pots += it.count;
        }
        return replace_tok(setting_text("pot_counter", "Text", "Pots: {value}"), "{value}", std::to_string(pots));
    }
    if (id == "hit_ping") {
        std::string val = (last_hit_ping_ms_ < 0.0f) ? "--" : std::format("{:.0f}", last_hit_ping_ms_);
        return replace_tok(setting_text("hit_ping", "Text", "Hit Ping: {value}ms"), "{value}", val);
    }
    if (id == "opponent_reach") {
        std::string val = (last_opp_reach_ <= 0.0f) ? "0.00" : std::format("{:.2f}", last_opp_reach_);
        return replace_tok(setting_text("opponent_reach", "Text", "Opp Reach: {value}b"), "{value}", val);
    }
    return {};
}

void PerlexPlugin::update_item_tracker_feed() {
    std::vector<std::pair<std::string, int>> cur;
    auto add_count = [&](const std::string& nm, int cnt) {
        if (nm.empty() || cnt <= 0) return;
        for (auto& [k, v] : cur) {
            if (k == nm) { v += cnt; return; }
        }
        cur.push_back({nm, cnt});
    };
    int start_idx = 0;
    for (int i = start_idx; i < 36; ++i) {
        if (!inv_cache_.slots[i].Empty())
            add_count(inv_cache_.slots[i].name, inv_cache_.slots[i].count);
    }
    if (!has_tracker_snap_) {
        tracker_prev_counts_ = std::move(cur);
        has_tracker_snap_ = true;
        return;
    }
    auto find_cnt = [](const std::vector<std::pair<std::string, int>>& list, const std::string& nm) {
        for (const auto& [k, v] : list)
            if (k == nm) return v;
        return 0;
    };
    for (const auto& [k, v] : cur) {
        int delta = v - find_cnt(tracker_prev_counts_, k);
        if (delta != 0)
            tracker_entries_.push_front({k, delta, now_});
    }
    for (const auto& [k, v] : tracker_prev_counts_) {
        if (find_cnt(cur, k) == 0 && v > 0)
            tracker_entries_.push_front({k, -v, now_});
    }
    tracker_prev_counts_ = std::move(cur);
    while (tracker_entries_.size() > 16)
        tracker_entries_.pop_back();
}

void PerlexPlugin::draw_item_tracker_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed())
        return;
    const auto* m = find_module("item_tracker");
    if (!m || !m->enabled)
        return;
    const float sc = m->hud.scale;
    const double hold = setting_float("item_tracker", "Hold (s)", 4.0f);
    const int max_lines = std::clamp(static_cast<int>(setting_float("item_tracker", "Max Lines", 4.0f)), 1, 8);
    std::vector<TrackerEntry> vis;
    for (const auto& te : tracker_entries_) {
        if (now_ - te.time <= hold) {
            vis.push_back(te);
            if (static_cast<int>(vis.size()) >= max_lines)
                break;
        }
    }
    const float w = m->hud.w * sc;
    const float h = std::max(20.0f, (8.0f + std::max<int>(1, static_cast<int>(vis.size())) * 11.0f)) * sc;
    draw_hud_box(g, "item_tracker", m->hud.x, m->hud.y, w, h, true);
    if (vis.empty()) {
        hud_draw_text(g, "item_tracker", m->hud.x + 8.0f * sc, m->hud.y + 6.0f * sc, "Item Tracker",
                      7.6f * sc, pal::text_muted, true);
        return;
    }
    float yy = m->hud.y + 5.0f * sc;
    for (const auto& te : vis) {
        std::string nm = te.name;
        if (auto p = nm.find(':'); p != std::string::npos)
            nm = nm.substr(p + 1);
        std::string line = std::format("{}{} {}", te.delta > 0 ? "+" : "", te.delta, nm);
        Rgba col = (te.delta > 0) ? pal::status_yes : pal::status_danger;
        hud_draw_text(g, "item_tracker", m->hud.x + 8.0f * sc, yy, line, 7.6f * sc, col, true);
        yy += 11.0f * sc;
    }
}

void PerlexPlugin::draw_item_counter_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("item_counter");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const float pad = setting_float("item_counter", "Padding", 6.0f) * sc;
    const bool shadow = setting_bool("item_counter", "Shadow", true);

    if (!setting_bool("item_counter", "Tracker Feed Mode", true)) {
        int total = 0;
        std::string held_nm = "--";
        if (has_inv_) {
            int sel = std::clamp(inv_cache_.selected, 0, 8);
            const auto& held = inv_cache_.slots[sel];
            if (!held.Empty()) {
                held_nm = held.name;
                int start_idx = 0;
                for (int i = start_idx; i < 36; ++i)
                    if (inv_cache_.slots[i].name == held.name) total += inv_cache_.slots[i].count;
            }
        }
        std::string txt = std::format("{}: {}", held_nm, total);
        float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
        float h = m->hud.h * sc;
        draw_hud_box(g, "item_counter", m->hud.x, m->hud.y, w, h, true);
        hud_draw_text(g, "item_counter", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                      9.0f * sc, resolve_hud_color("item_counter", "Text Color", "Text Chroma", pal::text_primary), shadow);
        return;
    }

    float life = setting_float("item_counter", "Entry Lifetime", 2.5f);
    bool fade = setting_bool("item_counter", "Fade Out", true);
    bool limit = setting_bool("item_counter", "Limit Entries", true);
    int max_e = std::clamp(static_cast<int>(setting_float("item_counter", "Maximum Entries", 6.0f)), 1, 12);
    while (!tracker_entries_.empty() && now_ - tracker_entries_.back().time > life)
        tracker_entries_.pop_back();

    Rgba pcol = setting_color("item_counter", "Pickup Color", Rgba{84, 255, 84, 255});
    Rgba dcol = setting_color("item_counter", "Drop Color", Rgba{255, 84, 84, 255});
    int shown = 0;
    float y = m->hud.y;
    for (const auto& e : tracker_entries_) {
        if (limit && shown >= max_e) break;
        float age = static_cast<float>(now_ - e.time);
        float alpha = (fade && age > life * 0.65f) ? std::clamp(1.0f - (age - life * 0.65f) / (life * 0.35f), 0.0f, 1.0f) : 1.0f;
        Rgba c = (e.delta > 0 ? pcol : dcol);
        c.a = static_cast<uint8_t>(static_cast<float>(c.a) * alpha);
        std::string nm = e.name;
        if (nm.starts_with("minecraft:")) nm = nm.substr(10);
        std::string line = (e.delta > 0) ? std::format("+{} {}", e.delta, nm) : std::format("{} {}", e.delta, nm);
        float rw = std::max(m->hud.w * sc, ui::text_width(line, 0.78f * sc) + pad * 2.0f);
        draw_hud_box(g, "item_counter", m->hud.x, y, rw, 15.0f * sc, false);
        hud_draw_text(g, "item_counter", m->hud.x + pad, y + 3.5f * sc, line, 8.2f * sc, c, shadow);
        y += 16.0f * sc;
        ++shown;
    }
    if (shown == 0 && (menu_open_ && page_ == Page::Sculpt)) {
        draw_hud_box(g, "item_counter", m->hud.x, m->hud.y, 92.0f * sc, 18.0f * sc, true);
        hud_draw_text(g, "item_counter", m->hud.x + pad, m->hud.y + 5.0f * sc, "+16 Item", 8.2f * sc, pcol, shadow);
    }
}

void PerlexPlugin::draw_speedometer_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("speedometer");
    if (!m || !m->enabled) return;
    std::string text = format_batch1_label("speedometer");
    float sc = m->hud.scale;
    float pad = setting_float("speedometer", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(text, 0.85f * sc) + pad * 2.0f + 3.0f * sc);
    bool show_graph = setting_bool("speedometer", "Show Graph", false);
    float gh_extra = show_graph ? (setting_float("speedometer", "Graph Height", 34.0f) * sc) : 0.0f;
    float h = m->hud.h * sc + gh_extra;
    draw_hud_box(g, "speedometer", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "speedometer", m->hud.x + pad + 2.0f * sc, m->hud.y + (m->hud.h * sc - 9.0f * sc) * 0.5f, text,
                  9.0f * sc, resolve_hud_color("speedometer", "Text Color", "Text Chroma", pal::text_primary),
                  setting_bool("speedometer", "Shadow", true));
    if (show_graph && spd_hist_.size() >= 2) {
        float max_v = setting_bool("speedometer", "Graph Auto Scale", true)
            ? 5.0f : setting_float("speedometer", "Graph Speed Ceiling", 12.0f);
        if (setting_bool("speedometer", "Graph Auto Scale", true))
            for (float v : spd_hist_) max_v = std::max(max_v, v);
        Rgba gc = resolve_hud_color("speedometer", "Graph Color", "Graph Chroma", pal::accent_cyan);
        float gy0 = m->hud.y + m->hud.h * sc;
        float gh = gh_extra - 4.0f * sc;
        float dx = (w - 8.0f) / static_cast<float>(std::max<size_t>(1, spd_hist_.size() - 1));
        for (size_t i = 1; i < spd_hist_.size(); ++i) {
            float x0 = m->hud.x + 4.0f + static_cast<float>(i - 1) * dx;
            float x1 = m->hud.x + 4.0f + static_cast<float>(i) * dx;
            float y0 = gy0 + gh - std::clamp(spd_hist_[i - 1] / max_v, 0.0f, 1.0f) * gh;
            float y1 = gy0 + gh - std::clamp(spd_hist_[i] / max_v, 0.0f, 1.0f) * gh;
            g.line(x0, y0, x1, y1, gc, 1.4f * sc);
        }
    }
}

void PerlexPlugin::draw_direction_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("direction");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const float w = setting_float("direction", "Width", 180.0f) * sc;
    const float ppd = setting_float("direction", "Pixels Per Degree", 1.5f) * sc;
    const bool wrap_fade = setting_bool("direction", "Wrap Fade", true);
    const bool show_scales = setting_bool("direction", "Show Scales", true);
    const bool more_scales = setting_bool("direction", "More Scales", true);
    const bool show_card = setting_bool("direction", "Show Cardinal Letters", true);
    const bool show_ord = setting_bool("direction", "Show Ordinal Letters", true);
    const bool show_wp = setting_bool("direction", "Show Waypoints", true);
    const bool show_deg = setting_bool("direction", "Show Degrees", true);
    const int deg_dec = std::clamp(static_cast<int>(setting_float("direction", "Degrees Decimals", 1.0f)), 0, 2);

    const float h = (show_deg ? 30.0f : 20.0f) * sc;
    const float x0 = m->hud.x;
    const float y0 = m->hud.y;
    const float cx = x0 + w * 0.5f;
    draw_hud_box(g, "direction", x0, y0, w, h, false);

    // Normalize yaw to [-180, 180]
    float nyaw = std::fmod(yaw_, 360.0f);
    if (nyaw <= -180.0f) nyaw += 360.0f;
    if (nyaw > 180.0f) nyaw -= 360.0f;

    Rgba c_card_sc = setting_color("direction", "Cardinal Scale Color", Rgba{250, 250, 250, 255});
    Rgba c_ord_sc = setting_color("direction", "Ordinal Scale Color", Rgba{184, 184, 184, 255});
    Rgba c_card_tx = setting_color("direction", "Cardinal Text Color", Rgba{250, 250, 250, 255});
    Rgba c_ord_tx = setting_color("direction", "Ordinal Text Color", Rgba{184, 184, 184, 255});
    Rgba c_deg_tx = setting_color("direction", "Degrees Text Color", Rgba::white);

    struct Tick { float deg; const char* lbl; bool card; };
    static const Tick kDirs[8] = {
        {0.0f, "S", true}, {45.0f, "SW", false}, {90.0f, "W", true}, {135.0f, "NW", false},
        {-180.0f, "N", true}, {-135.0f, "NE", false}, {-90.0f, "E", true}, {-45.0f, "SE", false}
    };
    auto delta_yaw = [&](float t) {
        float d = t - nyaw;
        while (d < -180.0f) d += 360.0f;
        while (d > 180.0f) d -= 360.0f;
        return d;
    };
    auto fade_alpha = [&](float sx, Rgba c) -> Rgba {
        if (!wrap_fade) return c;
        float dist = std::abs(sx - cx) / std::max(1.0f, w * 0.5f);
        float f = std::clamp(1.0f - std::max(0.0f, dist - 0.55f) / 0.45f, 0.0f, 1.0f);
        c.a = static_cast<uint8_t>(static_cast<float>(c.a) * f);
        return c;
    };

    if (show_scales) {
        int step = more_scales ? 15 : 45;
        for (int d = -180; d < 180; d += step) {
            float sx = cx + delta_yaw(static_cast<float>(d)) * ppd;
            if (sx < x0 + 3.0f || sx > x0 + w - 3.0f) continue;
            bool is_card = (d % 90 == 0);
            bool is_ord = (d % 45 == 0);
            float th = is_card ? 7.0f * sc : (is_ord ? 5.0f * sc : 3.0f * sc);
            Rgba col = fade_alpha(sx, is_card ? c_card_sc : c_ord_sc);
            g.line(sx, y0 + 2.0f * sc, sx, y0 + 2.0f * sc + th, col, is_card ? 1.5f : 1.0f);
        }
    }
    for (const auto& tk : kDirs) {
        if ((tk.card && !show_card) || (!tk.card && !show_ord)) continue;
        float sx = cx + delta_yaw(tk.deg) * ppd;
        if (sx < x0 + 6.0f || sx > x0 + w - 6.0f) continue;
        Rgba col = fade_alpha(sx, tk.card ? c_card_tx : c_ord_tx);
        hud_draw_text(g, "direction", sx, y0 + 9.0f * sc, tk.lbl,
                      (tk.card ? 9.0f : 7.2f) * sc, col, setting_bool("direction", "Shadow", true), ui::Align::Center);
    }
    if (show_wp && is_enabled("waypoints")) {
        for (const auto& wp : waypoints_) {
            float wyaw = static_cast<float>(std::atan2(-(wp.x - px_), wp.z - pz_) * 180.0 / 3.141592653589793);
            float sx = cx + delta_yaw(wyaw) * ppd;
            if (sx >= x0 + 4.0f && sx <= x0 + w - 4.0f)
                g.rect(sx - 1.5f * sc, y0 + 1.0f * sc, 3.0f * sc, 4.0f * sc, fade_alpha(sx, wp.color));
        }
    }
    // Center indicator tick
    g.line(cx, y0, cx, y0 + 10.0f * sc, pal::accent, 1.5f);
    if (show_deg) {
        float deg360 = std::fmod(yaw_, 360.0f);
        if (deg360 < 0.0f) deg360 += 360.0f;
        hud_draw_text(g, "direction", cx, y0 + 19.0f * sc, std::format("{:.{}f}", deg360, deg_dec),
                      7.6f * sc, c_deg_tx, setting_bool("direction", "Shadow", true), ui::Align::Center);
    }
}

void PerlexPlugin::draw_batch1_text(ui::Canvas& g, std::string_view id) {
    if (!in_game_hud_allowed())
        return;
    const auto* m = find_module(id);
    if (!m || !m->enabled)
        return;
    std::string text = format_batch1_label(id);
    float sc = m->hud.scale;
    float pad = setting_float(id, "Padding", 6.0f) * sc;
    float base_w = (id == "direction") ? setting_float("direction", "Width", 140.0f) : m->hud.w;
    const int font_id = module_font_id(id);
    float tw = (font_id == 3 ? ui::text_width(text, 0.85f * sc) : gfx_text_width(text, 9.0f * sc, font_id)) + pad * 2.0f + 3.0f * sc;
    float w = std::max(base_w * sc, tw);
    int lines = 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
    float h = std::max(m->hud.h * sc, static_cast<float>(lines) * 11.0f * sc + pad);
    draw_hud_box(g, id, m->hud.x, m->hud.y, w, h, true);
    Rgba col = resolve_hud_color(id, "Text Color", "Text Chroma", pal::text_primary);
    if (id == "ping" && setting_bool("ping", "Color By Ping", true) && ping_ms_ >= 0.0f) {
        col = (ping_ms_ < 80.0f) ? pal::status_yes : (ping_ms_ < 160.0f ? pal::status_warn : pal::status_danger);
    } else if (id == "stopwatch") {
        if (sw_running_) col = setting_color("stopwatch", "Running Color", pal::status_yes);
        else if (sw_elapsed_ > 0.0) col = setting_color("stopwatch", "Paused Color", pal::status_warn);
        else col = setting_color("stopwatch", "Default Color", col);
    }
    bool shadow = setting_bool(id, "Shadow", true);
    size_t p = 0;
    float ly = m->hud.y + (h - static_cast<float>(lines) * 10.0f * sc) * 0.5f;
    while (p <= text.size()) {
        size_t nl = text.find('\n', p);
        if (nl == std::string::npos) nl = text.size();
        hud_draw_text(g, id, m->hud.x + pad + 2.0f * sc, ly, std::string_view(text.data() + p, nl - p),
                      9.0f * sc, col, shadow);
        ly += 10.0f * sc;
        if (nl == text.size()) break;
        p = nl + 1;
    }
}

void PerlexPlugin::hud_draw_text(ui::Canvas& g, std::string_view id, float x, float y, std::string_view text,
                                 float px_size, Rgba color, bool shadow, ui::Align align) {
    if (g.width() > 0 && g.height() > 0) {
        hud_canvas_w_ = static_cast<float>(g.width());
        hud_canvas_h_ = static_cast<float>(g.height());
    }
    int fid = module_font_id(id);
    if (fid == 3) {
        g.text(x, y, text, {.color = color, .scale = px_size / 10.5f, .shadow = shadow, .align = align});
        return;
    }
    for (auto& existing : hud_text_queue_) {
        if (existing.mod_id == id && existing.align == align &&
            std::abs(existing.x - x) < 2.0f && std::abs(existing.y - y) < 1.5f) {
            existing.x = x;
            existing.y = y;
            existing.px_sz = px_size;
            existing.col = color;
            existing.shadow = shadow;
            existing.font_id = fid;
            existing.align = align;
            existing.text.assign(text);
            return;
        }
    }
    hud_text_queue_.push_back(HudTextRun{std::string(id), x, y, px_size, color, shadow, fid, align, std::string(text)});
}

void PerlexPlugin::render_hud_gfx_text_layer() {
    if (!in_game_hud_allowed() || !atlas_) {
        hud_text_queue_.clear();
        pack_icon_queue_.clear();
        if (hud_text_submitted_) {
            (void)gfx::clear("hud:perlex_text");
            hud_text_submitted_ = false;
            last_hud_hash_ = 0;
        }
        return;
    }
    auto disp = gfx::display();
    if (!disp || !disp->inGame) {
        hud_text_queue_.clear();
        pack_icon_queue_.clear();
        if (hud_text_submitted_) {
            (void)gfx::clear("hud:perlex_text");
            hud_text_submitted_ = false;
            last_hud_hash_ = 0;
        }
        return;
    }
    if (hud_text_queue_.empty() && pack_icon_queue_.empty()) {
        bool any_non_mc = false;
        for (const auto& m : modules_) {
            if (m.enabled && m.hud.is_hud && module_font_id(m.id) != 3) {
                any_non_mc = true;
                break;
            }
        }
        if (!any_non_mc && hud_text_submitted_) {
            (void)gfx::clear("hud:perlex_text");
            hud_text_submitted_ = false;
            last_hud_hash_ = 0;
        }
        return;
    }
    const float sw = static_cast<float>(disp->width);
    const float sh = static_cast<float>(disp->height);
    const float s = std::max(0.5f, (hud_canvas_w_ > 1.0f) ? (sw / hud_canvas_w_)
                                                          : static_cast<float>(std::max(1, gui_scale_)));
    gfx_scale_ = s;

    // Skip rebuilding & submitting vertices when the HUD text layer is identical to the last frame
    uint64_t h = 14695981039346656037ull;
    auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ull; };
    mix(static_cast<uint64_t>(disp->width));
    mix(static_cast<uint64_t>(disp->height));
    mix(hud_text_queue_.size());
    mix(pack_icon_queue_.size());
    for (const auto& pi : pack_icon_queue_) {
        mix(pi.tex_id);
        mix(static_cast<uint64_t>(std::lround(pi.x * 10.0f)));
        mix(static_cast<uint64_t>(std::lround(pi.y * 10.0f)));
        mix(static_cast<uint64_t>(std::lround(pi.size * 10.0f)));
    }
    for (const auto& run : hud_text_queue_) {
        mix(static_cast<uint64_t>(std::lround(run.x * 10.0f)));
        mix(static_cast<uint64_t>(std::lround(run.y * 10.0f)));
        mix(static_cast<uint64_t>(std::lround(run.px_sz * 10.0f)));
        mix(gfx::rgba8(run.col.r, run.col.g, run.col.b, run.col.a));
        mix(static_cast<uint64_t>(run.font_id) |
            (static_cast<uint64_t>(run.shadow) << 16) |
            (static_cast<uint64_t>(run.align) << 17));
        for (unsigned char ch : run.text) mix(ch);
        mix(0xFFu); // delimiter so adjacent run strings cannot collide
    }
    if (hud_text_submitted_ && h == last_hud_hash_) {
        hud_text_queue_.clear();
        pack_icon_queue_.clear();
        return;
    }
    last_hud_hash_ = h;
    hud_text_submitted_ = true;

    hud_dl_.clear();
    uint32_t cur_tex = atlas_.id();
    hud_dl_.batch(cur_tex, 0.0f, 0.0f, sw, sh);

    auto draw_hud_run = [&](const HudTextRun& run) {
        float start_x = run.x;
        float tw = gfx_text_width(run.text, run.px_sz, run.font_id);
        if (run.align == ui::Align::Center)
            start_x -= tw * 0.5f;
        else if (run.align == ui::Align::Right)
            start_x -= tw;

        if (run.font_id >= 100) {
            size_t bidx = static_cast<size_t>(run.font_id - 100);
            if (bidx < baked_fonts_.size() && baked_fonts_[bidx].pixel_height > 0.0f) {
                const auto& bf = baked_fonts_[bidx];
                if (cur_tex != bf.tex.id()) {
                    cur_tex = bf.tex.id();
                    hud_dl_.batch(cur_tex, 0.0f, 0.0f, sw, sh);
                }
                const float sc = run.px_sz / bf.pixel_height;
                auto emit_bf = [&](float ox, float oy, Rgba c) {
                    float bx = std::round(ox * s) / s;
                    float by_snap = std::round(oy * s) / s;
                    const uint32_t c32 = gfx::rgba8(c.r, c.g, c.b, c.a);
                    for (unsigned char ch : run.text) {
                        if (ch < 32 || ch > 126) ch = '?';
                        const auto& gl = bf.glyphs[ch - 32];
                        if (ch != ' ' && gl.w > 0.0f && gl.h > 0.0f) {
                            float gx0 = std::round((bx + gl.xoff * sc) * s);
                            float gy0 = std::round((by_snap + gl.yoff * sc) * s);
                            hud_dl_.rect(gx0, gy0, gx0 + gl.w * sc * s, gy0 + gl.h * sc * s,
                                         c32, gl.x0, gl.y0, gl.x1, gl.y1);
                        }
                        bx += gl.adv * sc;
                    }
                };
                const float sh_off = 1.0f / s;
                if (run.shadow)
                    emit_bf(start_x + sh_off, run.y + sh_off, Rgba{0, 0, 0, static_cast<uint8_t>(run.col.a * 0.55f)});
                emit_bf(start_x, run.y, run.col);
                return;
            }
        }

        if (cur_tex != atlas_.id()) {
            cur_tex = atlas_.id();
            hud_dl_.batch(cur_tex, 0.0f, 0.0f, sw, sh);
        }
        const float sc = run.px_sz / 18.0f;
        const int fid = (run.font_id >= 100) ? 0 : run.font_id;
        auto emit_str = [&](float ox, float oy, Rgba c) {
            float cx = std::round(ox * s) / s;
            float oy_snap = std::round(oy * s) / s;
            const uint32_t c32 = gfx::rgba8(c.r, c.g, c.b, c.a);
            for (unsigned char ch : run.text) {
                if (ch < 32 || ch > 126) ch = '?';
                const auto& gl = perlex_atlas::kGlyphs[ch - 32];
                float adv = gl.adv;
                if (fid == 1) adv = 11.2f;
                else if (fid == 2) adv = 10.4f;
                if (ch != ' ') {
                    float gh = gl.h * ((fid == 2) ? 1.04f : 1.0f);
                    float off_x = (fid == 1 || fid == 2) ? std::max(0.0f, (adv - gl.w) * 0.4f) : gl.xoff;
                    float x0 = std::round((cx + off_x * sc) * s);
                    float y0 = std::round(oy_snap * s);
                    hud_dl_.rect(x0, y0, x0 + (gl.w * sc) * s, y0 + (gh * sc) * s, c32,
                                 static_cast<float>(gl.x) / perlex_atlas::kWidth,
                                 static_cast<float>(gl.y) / perlex_atlas::kHeight,
                                 static_cast<float>(gl.x + gl.w) / perlex_atlas::kWidth,
                                 static_cast<float>(gl.y + gl.h) / perlex_atlas::kHeight);
                }
                cx += adv * sc;
            }
        };
        const float sh_off = 1.0f / s;
        if (run.shadow)
            emit_str(start_x + sh_off, run.y + sh_off, Rgba{0, 0, 0, static_cast<uint8_t>(run.col.a * 0.55f)});
        emit_str(start_x, run.y, run.col);
    };

    for (const auto& run : hud_text_queue_)
        draw_hud_run(run);
    hud_text_queue_.clear();
    for (const auto& pi : pack_icon_queue_) {
        if (pi.tex_id == 0) continue;
        hud_dl_.batch(pi.tex_id, 0.0f, 0.0f, sw, sh);
        hud_dl_.rect(pi.x * s, pi.y * s, (pi.x + pi.size) * s, (pi.y + pi.size) * s,
                     0xFFFFFFFFu, 0.0f, 0.0f, 1.0f, 1.0f);
    }
    pack_icon_queue_.clear();
    (void)gfx::submit("hud:perlex_text", 90, hud_dl_);
}

void PerlexPlugin::draw_keystrokes(ui::Canvas& g) {
    if (!in_game_hud_allowed())
        return;
    const auto* m = find_module("keystrokes");
    if (!m || !m->enabled)
        return;
    const float sc = m->hud.scale * setting_float("keystrokes", "Key Size", 1.0f);
    const float x0 = m->hud.x;
    const float y0 = m->hud.y;
    const float ksz = 24.0f * sc;
    const float gap = setting_float("keystrokes", "Key Spacing", 2.0f) * sc;
    const bool show_bg = setting_bool("keystrokes", "Show BG", true);
    const bool show_bd = setting_bool("keystrokes", "Border", true);
    const float bw = setting_float("keystrokes", "Border Width", 1.0f);
    const bool shadow = setting_bool("keystrokes", "Shadow", true);
    const bool press_shadow = setting_bool("keystrokes", "Pressed Text Shadow", false);
    const bool press_glow = setting_bool("keystrokes", "Pressed Glow", false);
    const Rgba idle_bg = resolve_hud_color("keystrokes", "BG Color", "BG Chroma", pal::bg_card.with_alpha(185));
    const Rgba pressed_bg = setting_color("keystrokes", "Pressed Color", Rgba{228, 228, 231, 210});
    const Rgba tc_idle = resolve_hud_color("keystrokes", "Text Color", "Text Chroma", pal::text_primary);
    const Rgba tc_press = setting_color("keystrokes", "Pressed Text Color", Rgba{18, 18, 22, 255});
    const Rgba bc = resolve_hud_color("keystrokes", "Border Color", "Border Chroma", pal::border_subtle);

    auto draw_key = [&](float kx, float ky, float kw, float kh, std::string_view label, std::string_view sub_lbl, float anim) {
        if (press_glow && anim > 0.05f) {
            Rgba gl = pressed_bg;
            gl.a = static_cast<uint8_t>(anim * 70.0f);
            g.rect(kx - 1.5f, ky - 1.5f, kw + 3.0f, kh + 3.0f, gl);
        }
        if (show_bg)
            g.rect(kx, ky, kw, kh, lerp_rgba(idle_bg, pressed_bg, anim));
        if (show_bd)
            g.border(kx, ky, kw, kh, lerp_rgba(bc, pressed_bg.with_alpha(255), anim), bw);
        Rgba tcol = lerp_rgba(tc_idle, tc_press, anim);
        bool sh = (anim > 0.5f) ? press_shadow : shadow;
        if (sub_lbl.empty()) {
            hud_draw_text(g, "keystrokes", kx + kw * 0.5f, ky + (kh - 7.0f * sc) * 0.5f, label,
                          7.6f * sc, tcol, sh, ui::Align::Center);
        } else {
            hud_draw_text(g, "keystrokes", kx + kw * 0.5f, ky + kh * 0.14f, label,
                          6.8f * sc, tcol, sh, ui::Align::Center);
            hud_draw_text(g, "keystrokes", kx + kw * 0.5f, ky + kh * 0.60f, sub_lbl,
                          5.2f * sc, tcol.with_alpha(210), sh, ui::Align::Center);
        }
    };

    std::string kw = setting_text("keystrokes", "W Key", "W");
    std::string ka = setting_text("keystrokes", "A Key", "A");
    std::string ks = setting_text("keystrokes", "S Key", "S");
    std::string kd = setting_text("keystrokes", "D Key", "D");
    draw_key(x0 + ksz + gap, y0, ksz, ksz, kw, {}, key_anim_[0]);
    draw_key(x0, y0 + ksz + gap, ksz, ksz, ka, {}, key_anim_[1]);
    draw_key(x0 + ksz + gap, y0 + ksz + gap, ksz, ksz, ks, {}, key_anim_[2]);
    draw_key(x0 + (ksz + gap) * 2.0f, y0 + ksz + gap, ksz, ksz, kd, {}, key_anim_[3]);

    float cy = y0 + (ksz + gap) * 2.0f;
    float total_w = ksz * 3.0f + gap * 2.0f;
    if (setting_bool("keystrokes", "Show Mouse", true)) {
        float mw = (total_w - gap) * 0.5f;
        bool show_cps = setting_bool("keystrokes", "Show CPS", true);
        std::string ltxt = setting_text("keystrokes", "LMB Text", "LMB");
        std::string rtxt = setting_text("keystrokes", "RMB Text", "RMB");
        std::string lcps = show_cps ? replace_tok(setting_text("keystrokes", "LMB CPS Text", "{value} CPS"), "{value}", std::to_string(lmb_clicks_.size())) : std::string();
        std::string rcps = show_cps ? replace_tok(setting_text("keystrokes", "RMB CPS Text", "{value} CPS"), "{value}", std::to_string(rmb_clicks_.size())) : std::string();
        float mh = (show_cps ? 24.0f : 18.0f) * sc;
        draw_key(x0, cy, mw, mh, ltxt, lcps, key_anim_[4]);
        draw_key(x0 + mw + gap, cy, mw, mh, rtxt, rcps, key_anim_[5]);
        cy += mh + gap;
    }
    if (setting_bool("keystrokes", "Show Space", true)) {
        float sw_frac = std::clamp(setting_float("keystrokes", "Spacebar Width", 1.0f), 0.3f, 1.0f);
        float bw_sp = total_w * sw_frac;
        draw_key(x0 + (total_w - bw_sp) * 0.5f, cy, bw_sp, 14.0f * sc, "---", {}, key_anim_[6]);
    }
}

void PerlexPlugin::draw_armor_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("armor_status");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const bool show_empty = setting_bool("armor_status", "Show Empty", false);
    const bool show_pct = setting_bool("armor_status", "Show Percent", true);
    const bool shadow = setting_bool("armor_status", "Shadow", true);
    const Rgba tc = resolve_hud_color("armor_status", "Text Color", "Text Chroma", pal::text_primary);
    float y = m->hud.y;
    int drawn = 0;
    for (int i = 0; i < 4; ++i) {
        const auto& it = inv_cache_.armor[i];
        if (it.Empty() && !show_empty) continue;
        draw_hud_box(g, "armor_status", m->hud.x, y, 76.0f * sc, 16.0f * sc, false);
        if (!it.Empty()) {
            g.item(m->hud.x + 2.0f, y + 1.0f, it.name, 14.0f * sc);
            std::string txt = show_pct
                ? std::format("-{} dmg", it.damage)
                : std::format("{}", it.damage);
            hud_draw_text(g, "armor_status", m->hud.x + 20.0f * sc, y + 4.0f * sc, txt, 7.6f * sc, tc, shadow);
        } else {
            hud_draw_text(g, "armor_status", m->hud.x + 6.0f, y + 4.0f * sc, "Empty", 7.4f * sc, pal::text_muted, false);
        }
        y += 17.0f * sc;
        ++drawn;
    }
    if (drawn == 0 && setting_bool("armor_status", "Show BG", true)) {
        draw_hud_box(g, "armor_status", m->hud.x, m->hud.y, 72.0f * sc, 18.0f * sc, false);
        hud_draw_text(g, "armor_status", m->hud.x + 6.0f, m->hud.y + 5.0f * sc, "Armor: --", 7.6f * sc, pal::text_muted, shadow);
    }
}

void PerlexPlugin::draw_potion_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("potion_effects");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const bool show_text = setting_bool("potion_effects", "Show Text", true);
    if (!show_text) return;
    const bool show_name = setting_bool("potion_effects", "Show Effect Name", true);
    const bool roman = setting_bool("potion_effects", "Use Roman Numerals", true);
    const bool roman_v = setting_bool("potion_effects", "Roman Numerals After V", true);
    const int exp_s = static_cast<int>(setting_float("potion_effects", "Expiring Below (s)", 5.0f));
    const bool bottom_up = setting_bool("potion_effects", "Bottom Up", false);
    const bool row_bg = setting_bool("potion_effects", "Row Background", false);
    const bool shadow = setting_bool("potion_effects", "Shadow", true);
    const Rgba tc = resolve_hud_color("potion_effects", "Text Color", "Text Chroma", pal::accent_cyan);
    const Rgba exp_col = setting_color("potion_effects", "Expiring Color", Rgba{255, 85, 85, 255});
    const Rgba rbg = setting_color("potion_effects", "Row Background Color", Rgba{40, 40, 44, 140});
    if (effects_cache_.empty()) {
        draw_hud_box(g, "potion_effects", m->hud.x, m->hud.y, 96.0f * sc, 18.0f * sc, false);
        hud_draw_text(g, "potion_effects", m->hud.x + 6.0f, m->hud.y + 5.0f * sc, "Effects: None", 7.6f * sc, pal::text_muted, shadow);
        return;
    }
    float step = bottom_up ? -17.0f * sc : 17.0f * sc;
    float y = m->hud.y;
    for (const auto& fx : effects_cache_) {
        int secs = std::max(0, fx.ticks / 20);
        int lvl = fx.amplifier + 1;
        std::string lstr = roman ? to_roman(lvl, roman_v) : std::to_string(lvl);
        std::string time_s = std::format("{:02d}:{:02d}", secs / 60, secs % 60);
        std::string line = show_name
            ? std::format("{} {} {}", effect_display_name(fx.id), lstr, time_s)
            : time_s;
        float rw = std::max(108.0f * sc, ui::text_width(line, 0.74f * sc) + 14.0f);
        if (row_bg) g.rect(m->hud.x, y, rw, 16.0f * sc, rbg);
        draw_hud_box(g, "potion_effects", m->hud.x, y, rw, 16.0f * sc, false);
        Rgba c = (secs <= exp_s) ? exp_col : tc;
        hud_draw_text(g, "potion_effects", m->hud.x + 6.0f, y + 4.0f * sc, line, 7.8f * sc, c, shadow);
        y += step;
    }
}

void PerlexPlugin::draw_inventory_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("inventory_hud");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const bool show_bg = setting_bool("inventory_hud", "Show BG", true);
    const bool show_hotbar = setting_bool("inventory_hud", "Show Hotbar", true);
    const float op = setting_float("inventory_hud", "Opacity", 0.75f);
    const int rows = show_hotbar ? 4 : 3;
    const float cell = 16.0f * sc;
    const float w = 9.0f * cell + 4.0f;
    const float h = static_cast<float>(rows) * cell + 4.0f;
    if (show_bg) {
        Rgba bgc = resolve_hud_color("inventory_hud", "BG Color", "BG Chroma", pal::bg_card);
        bgc.a = static_cast<uint8_t>(std::clamp(op, 0.0f, 1.0f) * 255.0f);
        g.rect(m->hud.x, m->hud.y, w, h, bgc);
    }
    if (setting_bool("inventory_hud", "Border", true)) {
        g.border(m->hud.x, m->hud.y, w, h,
                 resolve_hud_color("inventory_hud", "Border Color", "Border Chroma", pal::border_subtle),
                 setting_float("inventory_hud", "Border Width", 1.0f));
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < 9; ++c) {
            int idx = (r < 3) ? (9 + r * 9 + c) : c;
            const auto& it = inv_cache_.slots[idx];
            if (!it.Empty()) {
                float ix = m->hud.x + 2.0f + static_cast<float>(c) * cell;
                float iy = m->hud.y + 2.0f + static_cast<float>(r) * cell;
                g.item(ix, iy, it.name, cell);
                if (it.count > 1) {
                    hud_draw_text(g, "inventory_hud", ix + cell - 2.0f, iy + cell - 7.0f * sc, std::format("{}", it.count),
                                  5.8f * sc, pal::text_primary, true, ui::Align::Right);
                }
            }
        }
    }
}

void PerlexPlugin::draw_arrow_counter_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("arrow_counter");
    if (!m || !m->enabled) return;
    if (setting_bool("arrow_counter", "Only When Holding Bow", false)) {
        int sel = std::clamp(inv_cache_.selected, 0, 8);
        const auto& held = inv_cache_.slots[sel];
        if (held.name.find("bow") == std::string::npos)
            return;
    }
    int total = 0;
    for (const auto& it : inv_cache_.slots) {
        if (!it.Empty() && it.name.find("arrow") != std::string::npos)
            total += it.count;
    }
    if (!inv_cache_.offhand.Empty() && inv_cache_.offhand.name.find("arrow") != std::string::npos)
        total += inv_cache_.offhand.count;
    std::string txt = replace_tok(setting_text("arrow_counter", "Format", "Arrows: {value}"), "{value}", std::to_string(total));
    float sc = m->hud.scale;
    float pad = setting_float("arrow_counter", "Padding", 6.0f) * sc;
    int fid = module_font_id("arrow_counter");
    float tw = (fid == 3 ? ui::text_width(txt, 0.85f * sc) : gfx_text_width(txt, 9.0f * sc, fid));
    float w = std::max(m->hud.w * sc, tw + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "arrow_counter", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "arrow_counter", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 9.0f * sc) * 0.5f, txt,
                  9.0f * sc, resolve_hud_color("arrow_counter", "Text Color", "Text Chroma", pal::text_primary),
                  setting_bool("arrow_counter", "Shadow", true));
}

void PerlexPlugin::draw_jump_reset_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("jump_reset");
    if (!m || !m->enabled) return;
    float fb = setting_float("jump_reset", "Feedback (s)", 1.2f);
    bool fresh = (jump_reset_grade_ != 0) && (now_ - jump_reset_time_ <= fb);
    std::string txt = "Jump Reset: --";
    Rgba col = resolve_hud_color("jump_reset", "Text Color", "Text Chroma", pal::text_primary);
    if (fresh) {
        if (jump_reset_grade_ == 2) {
            txt = std::format("Perfect ({:.0f}ms)", jump_reset_delta_ms_);
            col = pal::status_yes;
        } else if (jump_reset_grade_ == 1) {
            txt = std::format("Early ({:.0f}ms)", jump_reset_delta_ms_);
            col = pal::status_warn;
        } else {
            txt = std::format("Late ({:.0f}ms)", jump_reset_delta_ms_);
            col = pal::status_danger;
        }
    }
    float sc = m->hud.scale;
    float pad = setting_float("jump_reset", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.8f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "jump_reset", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "jump_reset", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  8.4f * sc, col, setting_bool("jump_reset", "Shadow", true));
}

void PerlexPlugin::draw_bar_hud(ui::Canvas& g, std::string_view id, float val, float max_val, Rgba fill) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module(id);
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const float w = m->hud.w * sc;
    const float h = m->hud.h * sc;
    draw_hud_box(g, id, m->hud.x, m->hud.y, w, h, false);
    int st = (id == "health_bar") ? setting_choice("health_bar", "Style", 2) : 2;
    if (st != 1) {
        float frac = std::clamp(val / std::max(1.0f, max_val), 0.0f, 1.0f);
        g.rect(m->hud.x + 2.0f, m->hud.y + h - 4.0f * sc, (w - 4.0f) * frac, 2.5f * sc, fill);
    }
    if (st != 0) {
        hud_draw_text(g, id, m->hud.x + 5.0f, m->hud.y + 3.0f * sc, format_batch1_label(id),
                      7.6f * sc, resolve_hud_color(id, "Text Color", "Text Chroma", pal::text_primary),
                      setting_bool(id, "Shadow", true));
    }
}

void PerlexPlugin::draw_target_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || target_name_.empty()) return;
    const auto* m = find_module("target_hud");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const float w = m->hud.w * sc;
    const float h = m->hud.h * sc;
    draw_hud_box(g, "target_hud", m->hud.x, m->hud.y, w, h, false);
    Rgba tc = resolve_hud_color("target_hud", "Text Color", "Text Chroma", pal::text_primary);
    bool shadow = setting_bool("target_hud", "Shadow", true);
    hud_draw_text(g, "target_hud", m->hud.x + 6.0f, m->hud.y + 5.0f * sc, target_name_, 8.4f * sc, tc, shadow);
    std::string sub = setting_bool("target_hud", "Show Distance", true)
        ? std::format("{:.1f}/{:.0f} HP | {:.1f}m", target_hp_, target_max_hp_, target_dist_)
        : std::format("{:.1f}/{:.0f} HP", target_hp_, target_max_hp_);
    hud_draw_text(g, "target_hud", m->hud.x + 6.0f, m->hud.y + 17.0f * sc, sub, 7.2f * sc, pal::text_muted, false);
    if (setting_bool("target_hud", "Show HP Bar", true)) {
        float frac = std::clamp(target_hp_ / std::max(1.0f, target_max_hp_), 0.0f, 1.0f);
        g.rect(m->hud.x + 6.0f, m->hud.y + h - 5.0f * sc, (w - 12.0f) * frac, 2.5f * sc,
               setting_color("target_hud", "Bar Color", pal::status_yes));
    }
}

void PerlexPlugin::draw_sparkline_hud(ui::Canvas& g, std::string_view id, const std::deque<float>& hist, float ceiling, Rgba col) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module(id);
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const float w = m->hud.w * sc;
    const float h = m->hud.h * sc;
    draw_hud_box(g, id, m->hud.x, m->hud.y, w, h, false);
    float max_v = ceiling;
    if (setting_bool(id, "Peak Line", true)) {
        for (float v : hist) max_v = std::max(max_v, v);
    }
    if (hist.size() >= 2) {
        float dx = (w - 8.0f) / static_cast<float>(std::max<size_t>(1, hist.size() - 1));
        for (size_t i = 1; i < hist.size(); ++i) {
            float x0 = m->hud.x + 4.0f + static_cast<float>(i - 1) * dx;
            float x1 = m->hud.x + 4.0f + static_cast<float>(i) * dx;
            float y0 = m->hud.y + h - 4.0f - (std::clamp(hist[i - 1] / max_v, 0.0f, 1.0f) * (h - 14.0f));
            float y1 = m->hud.y + h - 4.0f - (std::clamp(hist[i] / max_v, 0.0f, 1.0f) * (h - 14.0f));
            g.line(x0, y0, x1, y1, col, 1.5f);
        }
    }
    float cur = hist.empty() ? 0.0f : hist.back();
    hud_draw_text(g, id, m->hud.x + 5.0f, m->hud.y + 3.0f, std::format("{}: {:.0f}", id == "cps_graph" ? "CPS" : "FPS", cur),
                  7.2f * sc, resolve_hud_color(id, "Text Color", "Text Chroma", pal::text_primary), setting_bool(id, "Shadow", true));
}

void PerlexPlugin::draw_low_health_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("low_health")) return;
    float thresh = setting_float("low_health", "Health", 6.0f);
    if (health_ > thresh) return;
    float max_op = setting_float("low_health", "Maximum Overlay Opacity", 0.55f);
    float pulse = 0.65f + 0.35f * std::sin(static_cast<float>(now_) * 4.5f);
    Rgba col = setting_color("low_health", "Color", Rgba{220, 20, 20, 255});
    col.a = static_cast<uint8_t>(std::clamp(max_op * pulse, 0.0f, 1.0f) * 255.0f);
    float t = 18.0f;
    float w = static_cast<float>(g.width()), h = static_cast<float>(g.height());
    g.rect(0, 0, w, t, col);
    g.rect(0, h - t, w, t, col);
    g.rect(0, t, t, std::max(0.0f, h - 2.0f * t), col);
    g.rect(w - t, t, t, std::max(0.0f, h - 2.0f * t), col);
}

void PerlexPlugin::draw_cinematic_bars_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("cinematic_camera")) return;
    if (!setting_bool("cinematic_camera", "Cinematic Bars", true)) return;
    float bh = setting_float("cinematic_camera", "Cinematic Bar Height", 28.0f);
    Rgba col = setting_color("cinematic_camera", "Cinematic Bar Color", Rgba{0, 0, 0, 255});
    float w = static_cast<float>(g.width()), h = static_cast<float>(g.height());
    g.rect(0.0f, 0.0f, w, bh, col);
    g.rect(0.0f, h - bh, w, bh, col);
}

void PerlexPlugin::draw_waila_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("waila");
    if (!m || !m->enabled) return;
    std::string bname = (has_aim_block_ && !aim_block_name_.empty()) ? aim_block_name_ : "";
    if (bname.empty()) {
        if (!setting_bool("waila", "Show Air", false) && !(menu_open_ && page_ == Page::Sculpt))
            return;
        bname = "minecraft:air";
    }
    if (!setting_bool("waila", "Advanced Mode", false) && bname.starts_with("minecraft:")) {
        bname = bname.substr(10);
        for (char& ch : bname) if (ch == '_') ch = ' ';
    }
    std::string txt = replace_tok(setting_text("waila", "Text", "{value}"), "{value}", bname);
    float sc = m->hud.scale, pad = setting_float("waila", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "waila", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "waila", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  9.0f * sc, resolve_hud_color("waila", "Text Color", "Text Chroma", pal::text_primary),
                  setting_bool("waila", "Shadow", true));
}

void PerlexPlugin::draw_break_progress_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("break_progress");
    if (!m || !m->enabled) return;
    if (setting_bool("break_progress", "Only Show While Breaking", false) && !break_active_ &&
        !(menu_open_ && page_ == Page::Sculpt))
        return;
    float sc = m->hud.scale;
    float w = m->hud.w * sc, h = m->hud.h * sc;
    if (setting_bool("break_progress", "Progress Bar", true)) {
        draw_hud_box(g, "break_progress", m->hud.x, m->hud.y, w, h, false);
        Rgba bc = resolve_hud_color("break_progress", "Bar Color", "Bar Chroma", Rgba{52, 211, 153, 255});
        float frac = std::clamp(break_frac_, 0.0f, 1.0f);
        if (setting_choice("break_progress", "Orientation", 0) == 1)
            g.rect(m->hud.x + 2.0f, m->hud.y + 2.0f + (h - 4.0f) * (1.0f - frac), w - 4.0f, (h - 4.0f) * frac, bc);
        else
            g.rect(m->hud.x + 2.0f, m->hud.y + 2.0f, (w - 4.0f) * frac, h - 4.0f, bc);
    } else {
        std::string txt = replace_tok(setting_text("break_progress", "Text", "{value}%"), "{value}", std::format("{:.0f}", break_frac_ * 100.0f));
        float pad = setting_float("break_progress", "Padding", 6.0f) * sc;
        float tw = std::max(w, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
        draw_hud_box(g, "break_progress", m->hud.x, m->hud.y, tw, h, true);
        hud_draw_text(g, "break_progress", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                      9.0f * sc, resolve_hud_color("break_progress", "Text Color", "Text Chroma", pal::text_primary),
                      setting_bool("break_progress", "Shadow", true));
    }
}

void PerlexPlugin::draw_height_limit_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("height_limit");
    if (!m || !m->enabled) return;
    float ceil_y = setting_float("height_limit", "Ceiling Y", 320.0f);
    float warn_d = setting_float("height_limit", "Warning Distance", 16.0f);
    double rem = static_cast<double>(ceil_y) - py_;
    bool near_limit = (rem <= warn_d);
    if (setting_bool("height_limit", "Only Near Limit", false) && !near_limit &&
        !(menu_open_ && page_ == Page::Sculpt))
        return;
    std::string txt = near_limit ? std::format("Limit: {:.0f}m!", std::max(0.0, rem)) : std::format("Ceiling: {:.0f}m", std::max(0.0, rem));
    float sc = m->hud.scale, pad = setting_float("height_limit", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "height_limit", m->hud.x, m->hud.y, w, h, true);
    Rgba tc = (near_limit && setting_bool("height_limit", "Warning Tint", true))
        ? pal::status_danger : resolve_hud_color("height_limit", "Text Color", "Text Chroma", pal::text_primary);
    hud_draw_text(g, "height_limit", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  9.0f * sc, tc, setting_bool("height_limit", "Shadow", true));
}

void PerlexPlugin::draw_saturation_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("saturation_hud");
    if (!m || !m->enabled) return;
    if (!setting_bool("saturation_hud", "Show on full hunger", true) && hunger_ >= 20.0f &&
        !(menu_open_ && page_ == Page::Sculpt))
        return;
    std::string txt = std::format("Food: {:.0f} | Sat: {:.1f}", hunger_, saturation_);
    float sc = m->hud.scale, pad = setting_float("saturation_hud", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "saturation_hud", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "saturation_hud", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  9.0f * sc, setting_color("saturation_hud", "Saturation Color", Rgba{251, 191, 36, 255}),
                  setting_bool("saturation_hud", "Shadow", true));
}

void PerlexPlugin::draw_totem_counter_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("totem_counter");
    if (!m || !m->enabled) return;
    int sel = std::clamp(inv_cache_.selected, 0, 8);
    if (setting_bool("totem_counter", "Only When Holding Totem", false) &&
        inv_cache_.slots[sel].name.find("totem") == std::string::npos &&
        inv_cache_.offhand.name.find("totem") == std::string::npos &&
        !(menu_open_ && page_ == Page::Sculpt))
        return;
    int total = 0;
    for (const auto& it : inv_cache_.slots)
        if (!it.Empty() && it.name.find("totem") != std::string::npos) total += it.count;
    if (!inv_cache_.offhand.Empty() && inv_cache_.offhand.name.find("totem") != std::string::npos)
        total += inv_cache_.offhand.count;
    std::string txt = replace_tok(setting_text("totem_counter", "Text", "Totems: {value}"), "{value}", std::to_string(total));
    float sc = m->hud.scale, pad = setting_float("totem_counter", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "totem_counter", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "totem_counter", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  9.0f * sc, resolve_hud_color("totem_counter", "Text Color", "Text Chroma", pal::text_primary),
                  setting_bool("totem_counter", "Shadow", true));
}

void PerlexPlugin::draw_pitch_display_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("pitch_display");
    if (!m || !m->enabled) return;
    if (setting_bool("pitch_display", "Only When Elytra Equipped", false) &&
        inv_cache_.armor[1].name.find("elytra") == std::string::npos &&
        !(menu_open_ && page_ == Page::Sculpt))
        return;
    std::string val = setting_bool("pitch_display", "Show Yaw", false)
        ? std::format("{:.1f} / {:.1f}", pitch_, yaw_)
        : std::format("{:.1f}", pitch_);
    std::string txt = replace_tok(setting_text("pitch_display", "Text", "Pitch: {value}"), "{value}", val);
    float sc = m->hud.scale, pad = setting_float("pitch_display", "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.85f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, "pitch_display", m->hud.x, m->hud.y, w, h, true);
    hud_draw_text(g, "pitch_display", m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  9.0f * sc, resolve_hud_color("pitch_display", "Text Color", "Text Chroma", pal::text_primary),
                  setting_bool("pitch_display", "Shadow", true));
}

void PerlexPlugin::draw_session_stats_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("session_stats");
    if (!m || !m->enabled) return;
    std::vector<std::string> lines;
    int sec = std::max(0, static_cast<int>(now_ - session_start_time_));
    if (setting_bool("session_stats", "Time", true))
        lines.push_back(std::format("Time: {:02d}:{:02d}", sec / 60, sec % 60));
    if (setting_bool("session_stats", "Distance", true))
        lines.push_back(std::format("Dist: {:.1f}m", session_dist_));
    if (setting_bool("session_stats", "Horizontal Distance", true))
        lines.push_back(std::format("H-Dist: {:.1f}m", session_hdist_));
    if (setting_bool("session_stats", "Vertical Distance", false))
        lines.push_back(std::format("V-Dist: {:.1f}m", session_vdist_));
    if (setting_bool("session_stats", "Jumps", true))
        lines.push_back(std::format("Jumps: {}", session_jumps_));
    if (setting_bool("session_stats", "Average Speed", false) && session_spd_samples_ > 0)
        lines.push_back(std::format("Avg: {:.2f} m/s", session_spd_sum_ / static_cast<double>(session_spd_samples_)));
    if (setting_bool("session_stats", "Peak Speed", false))
        lines.push_back(std::format("Peak: {:.2f} m/s", session_peak_spd_));
    if (lines.empty()) return;
    float sc = m->hud.scale, pad = setting_float("session_stats", "Padding", 6.0f) * sc;
    float max_w = m->hud.w * sc;
    for (const auto& l : lines) max_w = std::max(max_w, ui::text_width(l, 0.78f * sc) + pad * 2.0f);
    float h = static_cast<float>(lines.size()) * 11.0f * sc + pad;
    draw_hud_box(g, "session_stats", m->hud.x, m->hud.y, max_w, h, true);
    Rgba tc = resolve_hud_color("session_stats", "Text Color", "Text Chroma", pal::text_primary);
    bool sh = setting_bool("session_stats", "Shadow", true);
    for (size_t i = 0; i < lines.size(); ++i)
        hud_draw_text(g, "session_stats", m->hud.x + pad + 2.0f * sc, m->hud.y + pad * 0.5f + static_cast<float>(i) * 11.0f * sc,
                      lines[i], 8.2f * sc, tc, sh);
}

void PerlexPlugin::draw_tnt_timer_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("tnt_timer")) return;
    int dec = std::clamp(static_cast<int>(setting_float("tnt_timer", "Decimal Places", 2.0f)), 0, 2);
    float hi_t = setting_float("tnt_timer", "High Threshold (s)", 2.5f);
    float mid_t = setting_float("tnt_timer", "Mid Threshold (s)", 1.0f);
    for (const auto& ent : nearby_ents_) {
        if (ent.type.find("tnt") == std::string::npos) continue;
        double spawned = now_;
        for (const auto& [tid, ts] : tnt_spawn_times_) {
            if (tid == ent.runtimeId) { spawned = ts; break; }
        }
        float rem = std::max(0.0f, 4.0f - static_cast<float>(now_ - spawned));
        if (auto sp = perlin::api::world_to_screen({ent.x, ent.y + 1.15, ent.z})) {
            if (!sp->visible) continue;
            std::string tval = std::format("{:.{}f}", rem, dec);
            std::string txt = replace_tok(setting_text("tnt_timer", "Format", "{time}s"), "{time}", tval);
            Rgba col = (rem >= hi_t) ? pal::status_yes : (rem >= mid_t ? pal::status_warn : pal::status_danger);
            g.rect(sp->x - 20.0f, sp->y - 8.0f, 40.0f, 15.0f, pal::bg_card.with_alpha(190));
            hud_draw_text(g, "tnt_timer", sp->x, sp->y - 4.0f, txt, 8.2f, col, true, ui::Align::Center);
        }
    }
}

void PerlexPlugin::draw_pack_display_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("pack_display");
    if (!m || !m->enabled) return;
    const float sc = m->hud.scale;
    const float pad = setting_float("pack_display", "Padding", 6.0f) * sc;
    const bool show_icons = setting_bool("pack_display", "Show Icons", true);
    const bool show_desc = setting_bool("pack_display", "Show Descriptions", false);
    const bool show_sub = setting_bool("pack_display", "Show Subpack", true);
    const int max_packs = std::clamp(static_cast<int>(std::lround(setting_float("pack_display", "Max Packs", 6.0f))), 1, 12);

    // Strip Minecraft formatting codes (§l, §b, etc.) so bitmap fonts don't render "??"
    auto strip_mc_codes = [](std::string_view in) {
        std::string out;
        out.reserve(in.size());
        for (size_t i = 0; i < in.size(); ++i) {
            if (static_cast<unsigned char>(in[i]) == 0xC2 && i + 2 < in.size() &&
                static_cast<unsigned char>(in[i + 1]) == 0xA7) {
                i += 2; // skip UTF-8 '§' + code char
                continue;
            }
            if (in[i] == '\xA7' && i + 1 < in.size()) {
                ++i;
                continue;
            }
            out.push_back(in[i]);
        }
        return out;
    };

    auto get_pack_icon_tex = [&](const std::string& pid) -> uint32_t {
        if (!show_icons || pid.empty()) return 0;
        if (auto it = pack_icon_tex_.find(pid); it != pack_icon_tex_.end())
            return it->second.id();
        for (const auto& tried : pack_icon_tried_)
            if (tried == pid) return 0;
        pack_icon_tried_.push_back(pid);
        auto res = perlin::api::pack_icon_get(pid);
        if (res && res->width > 0 && res->height > 0 &&
            res->rgba.size() == static_cast<size_t>(res->width) * res->height * 4) {
            if (auto tex = gfx::Texture::create(res->width, res->height, res->rgba, gfx::Filter::Linear)) {
                uint32_t tid = tex->id();
                pack_icon_tex_.emplace(pid, std::move(*tex));
                return tid;
            }
        }
        return 0;
    };

    struct PackRow {
        std::string line;
        std::string desc;
        uint32_t icon_tid = 0;
    };
    std::vector<PackRow> items;
    int total_shown = 0;
    if (!cached_pack_details_.empty()) {
        for (const auto& p : cached_pack_details_) {
            if (p.name.empty() || p.server) continue;
            if (total_shown >= max_packs) break;
            std::string line = strip_mc_codes(p.name);
            if (show_sub && !p.subpack.empty())
                line += " [" + strip_mc_codes(p.subpack) + "]";
            uint32_t tid = p.icon ? get_pack_icon_tex(p.id) : 0;
            std::string desc = (show_desc && !p.description.empty()) ? strip_mc_codes(p.description) : "";
            items.push_back({std::move(line), std::move(desc), tid});
            ++total_shown;
        }
    } else {
        for (const auto& p : cached_packs_) {
            if (p.name.empty()) continue;
            if (total_shown >= max_packs) break;
            items.push_back({strip_mc_codes(p.name), "", 0});
            ++total_shown;
        }
    }
    if (items.empty())
        return;

    bool any_icon = false;
    for (const auto& it : items)
        if (it.icon_tid != 0) { any_icon = true; break; }

    const float row_h = 11.0f * sc;
    const float icon_sz = any_icon ? (show_desc ? 18.0f * sc : 11.0f * sc) : 0.0f;
    const float icon_gap = any_icon ? 4.0f * sc : 0.0f;
    const int fid = module_font_id("pack_display");
    float max_w = m->hud.w * sc;
    float total_h = pad;
    for (const auto& it : items) {
        float rw = (fid == 3 ? ui::text_width(it.line, 0.76f * sc) : gfx_text_width(it.line, 7.6f * sc, fid));
        if (!it.desc.empty()) {
            float dw = (fid == 3 ? ui::text_width(it.desc, 0.70f * sc) : gfx_text_width(it.desc, 7.0f * sc, fid));
            rw = std::max(rw, dw);
        }
        max_w = std::max(max_w, rw + pad * 2.0f + icon_sz + icon_gap + 4.0f * sc);
        total_h += (!it.desc.empty()) ? std::max(row_h * 2.0f, icon_sz + 2.0f * sc) : std::max(row_h, icon_sz + 2.0f * sc);
    }

    draw_hud_box(g, "pack_display", m->hud.x, m->hud.y, max_w, total_h,
                 setting_bool("pack_display", "Accent Line", true));
    Rgba tc = resolve_hud_color("pack_display", "Text Color", "Text Chroma", pal::text_primary);
    bool sh = setting_bool("pack_display", "Shadow", true);
    float ry = m->hud.y + pad * 0.5f;
    for (const auto& it : items) {
        float block_h = (!it.desc.empty()) ? std::max(row_h * 2.0f, icon_sz + 2.0f * sc) : std::max(row_h, icon_sz + 2.0f * sc);
        float tx = m->hud.x + pad + 2.0f * sc + icon_sz + icon_gap;
        if (it.icon_tid != 0) {
            float iy = ry + (block_h - icon_sz) * 0.5f;
            pack_icon_queue_.push_back({it.icon_tid, m->hud.x + pad + 2.0f * sc, iy, icon_sz});
        }
        float ty = (!it.desc.empty()) ? (ry + 1.0f * sc) : (ry + (block_h - 8.0f * sc) * 0.5f);
        hud_draw_text(g, "pack_display", tx, ty, it.line, 8.0f * sc, tc, sh);
        if (!it.desc.empty())
            hud_draw_text(g, "pack_display", tx, ty + row_h, it.desc, 7.0f * sc, pal::text_muted, sh);
        ry += block_h;
    }
}

void PerlexPlugin::draw_subtitles_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("subtitles");
    if (!m || !m->enabled) return;
    float life = setting_float("subtitles", "Sound Lifetime", 3.5f);
    while (!subtitle_entries_.empty() && now_ - subtitle_entries_.back().time > life)
        subtitle_entries_.pop_back();
    if (subtitle_entries_.empty()) return;
    int max_s = std::clamp(static_cast<int>(setting_float("subtitles", "Max Sounds", 6.0f)), 1, 12);
    bool raw = setting_bool("subtitles", "Raw Mode", false);
    bool fade = setting_bool("subtitles", "Fade Out Effect", true);
    float sc = m->hud.scale, pad = setting_float("subtitles", "Padding", 6.0f) * sc;
    Rgba tc = resolve_hud_color("subtitles", "Text Color", "Text Chroma", pal::text_primary);
    bool sh = setting_bool("subtitles", "Shadow", true);
    int cnt = std::min(max_s, static_cast<int>(subtitle_entries_.size()));
    float max_w = m->hud.w * sc;
    std::vector<std::string> lines;
    for (int i = 0; i < cnt; ++i) {
        std::string nm = subtitle_entries_[i].name;
        if (!raw) {
            for (char& ch : nm) if (ch == '.' || ch == '_') ch = ' ';
        }
        lines.push_back(nm);
        max_w = std::max(max_w, ui::text_width(nm, 0.75f * sc) + pad * 2.0f);
    }
    draw_hud_box(g, "subtitles", m->hud.x, m->hud.y, max_w, static_cast<float>(cnt) * 11.0f * sc + pad, false);
    for (int i = 0; i < cnt; ++i) {
        float age = static_cast<float>(now_ - subtitle_entries_[i].time);
        float al = fade ? std::clamp(1.0f - std::max(0.0f, age - life * 0.6f) / std::max(0.1f, life * 0.4f), 0.1f, 1.0f) : 1.0f;
        Rgba c = tc.with_alpha(static_cast<uint8_t>(static_cast<float>(tc.a) * al));
        hud_draw_text(g, "subtitles", m->hud.x + pad, m->hud.y + pad * 0.5f + static_cast<float>(i) * 11.0f * sc,
                      lines[i], 7.9f * sc, c, sh);
    }
}

void PerlexPlugin::draw_mouse_strokes_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module("mouse_strokes");
    if (!m || !m->enabled) return;
    float sc = m->hud.scale;
    float w = m->hud.w * sc, h = m->hud.h * sc;
    float cx = m->hud.x + w * 0.5f, cy = m->hud.y + h * 0.5f;
    draw_hud_box(g, "mouse_strokes", m->hud.x, m->hud.y, w, h, false);
    if (setting_bool("mouse_strokes", "Show Trail", true) && ms_trail_.size() >= 2) {
        Rgba tc = setting_color("mouse_strokes", "Trail Color", Rgba{56, 189, 248, 220});
        for (size_t i = 1; i < ms_trail_.size(); ++i) {
            g.line(cx + ms_trail_[i - 1].first * (w * 0.4f), cy + ms_trail_[i - 1].second * (h * 0.4f),
                   cx + ms_trail_[i].first * (w * 0.4f), cy + ms_trail_[i].second * (h * 0.4f), tc, 1.2f);
        }
    }
    float csz = setting_float("mouse_strokes", "Cursor Size", 4.0f) * sc;
    Rgba cc = setting_color("mouse_strokes", "Cursor Color", Rgba::white);
    g.rect(cx + ms_cur_x_ * (w * 0.4f) - csz * 0.5f, cy + ms_cur_y_ * (h * 0.4f) - csz * 0.5f, csz, csz, cc);
}

void PerlexPlugin::draw_crosshair_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("crosshair")) return;
    if (current_persp_ != abi::Perspective::FirstPerson && !setting_bool("crosshair", "Render in Third Person", false))
        return;
    float cx = g.width() * 0.5f;
    float cy = g.height() * 0.5f;
    int style = setting_choice("crosshair", "Style", 0);
    float sz = setting_float("crosshair", "Size", 6.0f);
    float gap = setting_float("crosshair", "Gap", 2.0f);
    float th = setting_float("crosshair", "Thickness", 1.5f);
    bool outline = setting_bool("crosshair", "Outline", true);

    auto pick_c = [&](std::string_view cn, std::string_view rn, Rgba def) -> Rgba {
        Rgba c = setting_color("crosshair", cn, def);
        if (setting_bool("crosshair", rn, false))
            c = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, c.a);
        return c;
    };

    Rgba col = pick_c("Default Color", "Default RGB", Rgba{250, 250, 250, 220});
    if (setting_bool("crosshair", "Aim-State Colors", false)) {
        if (aim_kind_ == abi::AimKind::Entity)
            col = pick_c("Entity Color", "Entity RGB", Rgba{255, 40, 40, 255});
        else if (aim_kind_ == abi::AimKind::Block)
            col = pick_c("Block Color", "Block RGB", Rgba{250, 250, 250, 220});
        else
            col = pick_c("Nothing Color", "Nothing RGB", Rgba{250, 250, 250, 220});
    }
    if (setting_bool("crosshair", "Highlight on Entity", false) && crosshair_on_entity_)
        col = pick_c("Enemy Color", "Enemy RGB", Rgba{255, 40, 40, 255});

    auto stroke = [&](float x0, float y0, float x1, float y1) {
        if (outline) g.line(x0, y0, x1, y1, Rgba{0, 0, 0, col.a}, th + 1.5f);
        g.line(x0, y0, x1, y1, col, th);
    };

    if (style == 1) { // Dot
        float d = std::max(2.0f, th * 1.6f);
        if (outline) g.rect(cx - d * 0.5f - 1.0f, cy - d * 0.5f - 1.0f, d + 2.0f, d + 2.0f, Rgba{0, 0, 0, col.a});
        g.rect(cx - d * 0.5f, cy - d * 0.5f, d, d, col);
    } else if (style == 2) { // Cross (X)
        float o = (gap + sz) * 0.707f;
        float i = gap * 0.707f;
        stroke(cx - o, cy - o, cx - i, cy - i);
        stroke(cx + i, cy + i, cx + o, cy + o);
        stroke(cx - o, cy + o, cx - i, cy + i);
        stroke(cx + i, cy - i, cx + o, cy - o);
    } else if (style == 3) { // Circle
        float r = std::max(2.0f, gap + sz * 0.5f);
        constexpr int N = 16;
        for (int k = 0; k < N; ++k) {
            float a0 = (2.0f * 3.14159265f * k) / N;
            float a1 = (2.0f * 3.14159265f * (k + 1)) / N;
            stroke(cx + r * std::cos(a0), cy + r * std::sin(a0), cx + r * std::cos(a1), cy + r * std::sin(a1));
        }
    } else if (style == 4) { // T-Shape
        stroke(cx - gap - sz, cy, cx - gap, cy);
        stroke(cx + gap, cy, cx + gap + sz, cy);
        stroke(cx, cy + gap, cx, cy + gap + sz);
    } else if (style == 5) { // Custom freehand 15x15 bitmap
        std::string bmp = setting_text("crosshair", "Bitmap", "");
        if (bmp.size() == static_cast<size_t>(kCrosshairGrid * kCrosshairGrid)) {
            const float px = std::max(1.0f, th * 0.8f);
            const float half = static_cast<float>(kCrosshairGrid) * 0.5f * px;
            if (outline) {
                for (int gy = 0; gy < kCrosshairGrid; ++gy) {
                    for (int gx = 0; gx < kCrosshairGrid; ++gx) {
                        if (bmp[gy * kCrosshairGrid + gx] == '1') {
                            g.rect(cx - half + gx * px - 0.75f, cy - half + gy * px - 0.75f,
                                   px + 1.5f, px + 1.5f, Rgba{0, 0, 0, col.a});
                        }
                    }
                }
            }
            for (int gy = 0; gy < kCrosshairGrid; ++gy) {
                for (int gx = 0; gx < kCrosshairGrid; ++gx) {
                    if (bmp[gy * kCrosshairGrid + gx] == '1') {
                        g.rect(cx - half + gx * px, cy - half + gy * px, px, px, col);
                    }
                }
            }
        }
    } else { // Plus
        stroke(cx - gap - sz, cy, cx - gap, cy);
        stroke(cx + gap, cy, cx + gap + sz, cy);
        stroke(cx, cy - gap - sz, cx, cy - gap);
        stroke(cx, cy + gap, cx, cy + gap + sz);
    }
}

void PerlexPlugin::draw_hitbox_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("hitbox") || !setting_bool("hitbox", "2D Mode", false))
        return;
    float lw = setting_float("hitbox", "Thickness", 1.5f);
    bool eye_line = setting_bool("hitbox", "Eye Line", true);
    bool show_self = setting_bool("hitbox", "Show Self", false);
    bool all_ents = setting_bool("hitbox", "All Entities", true);
    bool hl_aim = setting_bool("hitbox", "Highlight Aimed Entity", false);
    uint8_t op = static_cast<uint8_t>(std::clamp(setting_float("hitbox", "Opacity", 1.0f), 0.05f, 1.0f) * 255.0f);
    Rgba hcol = setting_color("hitbox", "Hitbox Color", Rgba::white);
    hcol.a = std::min(hcol.a, op);
    Rgba acol = setting_color("hitbox", "Aimed Entity Color", Rgba{255, 40, 40, 255});
    acol.a = std::min(acol.a, op);
    Rgba ecol = setting_color("hitbox", "Eye Line Color", Rgba{255, 40, 40, 255});
    ecol.a = std::min(ecol.a, op);
    for (const auto& ent : nearby_ents_) {
        if (ent.isSelf && !show_self) continue;
        if (!all_ents && !ent.isPlayer) continue;
        auto [bw, bh] = entity_box_size(ent);
        auto bot = perlin::api::world_to_screen({ent.x, ent.y, ent.z});
        auto top = perlin::api::world_to_screen({ent.x, ent.y + bh, ent.z});
        if (!bot || !top || !bot->visible || !top->visible) continue;
        float h = std::max(8.0f, bot->y - top->y);
        float w = h * static_cast<float>(bw / std::max(0.2, bh));
        Rgba c = (hl_aim && aim_entity_id_ != 0 && ent.runtimeId == aim_entity_id_) ? acol : hcol;
        g.border(bot->x - w * 0.5f, top->y, w, h, c, lw);
        if (eye_line) {
            float ey = top->y + h * 0.15f;
            g.line(bot->x - w * 0.5f, ey, bot->x + w * 0.5f, ey, ecol, lw);
        }
    }
}

void PerlexPlugin::draw_sprint_sneak_hud(ui::Canvas& g, std::string_view id, bool latched) {
    if (!in_game_hud_allowed()) return;
    const auto* m = find_module(id);
    if (!m || !m->enabled || !setting_bool(id, "Show HUD", true)) return;
    std::string state_s;
    std::string status_s;
    if (id == "toggle_sprint") {
        state_s = latched ? setting_text("toggle_sprint", "Sprint Text", "Sprinting")
                          : setting_text("toggle_sprint", "Walk Text", "Standing");
        status_s = latched ? setting_text("toggle_sprint", "Toggle On", "Toggled")
                           : setting_text("toggle_sprint", "Toggle Off", "Vanilla");
    } else {
        state_s = latched ? setting_text("toggle_sneak", "Sneak Text", "Sneaking") : "Standing";
        status_s = latched ? setting_text("toggle_sneak", "Toggle On", "Toggled")
                           : setting_text("toggle_sneak", "Toggle Off", "Vanilla");
    }
    std::string txt = setting_text(id, "Format", "{state} ({status})");
    txt = replace_tok(std::move(txt), "{state}", state_s);
    txt = replace_tok(std::move(txt), "{status}", status_s);
    txt = replace_tok(std::move(txt), "{toggleStatus}", state_s);
    if (txt.empty()) return;
    float sc = m->hud.scale;
    float pad = setting_float(id, "Padding", 6.0f) * sc;
    float w = std::max(m->hud.w * sc, ui::text_width(txt, 0.74f * sc) + pad * 2.0f);
    float h = m->hud.h * sc;
    draw_hud_box(g, id, m->hud.x, m->hud.y, w, h, true);
    Rgba tc = resolve_hud_color(id, "Text Color", "Text Chroma", latched ? pal::status_yes : pal::text_muted);
    hud_draw_text(g, id, m->hud.x + pad + 2.0f * sc, m->hud.y + (h - 8.0f * sc) * 0.5f, txt,
                  7.8f * sc, tc, setting_bool(id, "Shadow", true));
}

void PerlexPlugin::draw_waypoints_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("waypoints")) return;
    bool show_dist = setting_bool("waypoints", "Show Meters", true);
    float max_d = setting_float("waypoints", "Distance", 1000.0f);
    float bg_op = setting_float("waypoints", "Background Opacity", 0.75f);
    bool show_bd = setting_bool("waypoints", "Border", true);
    for (const auto& wp : waypoints_) {
        double d = std::sqrt((wp.x - px_) * (wp.x - px_) + (wp.y - py_) * (wp.y - py_) + (wp.z - pz_) * (wp.z - pz_));
        if (d > max_d) continue;
        if (auto sp = perlin::api::world_to_screen({wp.x, wp.y + 1.5, wp.z})) {
            if (!sp->visible) continue;
            std::string label = show_dist ? std::format("{} ({:.0f}m)", wp.name, d) : wp.name;
            float bw = std::max(56.0f, ui::text_width(label, 0.68f) + 12.0f);
            Rgba bg = wp.color.with_alpha(static_cast<uint8_t>(std::clamp(bg_op, 0.0f, 1.0f) * 160.0f));
            g.rect(sp->x - bw * 0.5f, sp->y - 8.0f, bw, 16.0f, bg);
            if (show_bd) g.border(sp->x - bw * 0.5f, sp->y - 8.0f, bw, 16.0f, wp.color, 1.0f);
            hud_draw_text(g, "waypoints", sp->x, sp->y - 4.0f, label, 7.2f, pal::text_primary, true, ui::Align::Center);
        }
    }
}

void PerlexPlugin::draw_durability_alert_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("durability_alert") || !has_inv_) return;
    int warn_thresh = static_cast<int>(setting_float("durability_alert", "Durability Threshold", 10.0f));
    bool low = false;
    auto check_item = [&](const abi::Item& it) {
        if (it.Empty() || it.damage <= 0) return false;
        auto info = perlin::api::item_info(it.name);
        if (info && info->maxDurability > 0) {
            int remaining = std::max(0, info->maxDurability - it.damage);
            return remaining <= warn_thresh;
        }
        return it.damage >= warn_thresh * 10;
    };
    for (const auto& a : inv_cache_.armor) {
        if (check_item(a)) low = true;
    }
    int sel = std::clamp(inv_cache_.selected, 0, 8);
    if (check_item(inv_cache_.slots[sel]))
        low = true;
    if (!low) return;
    float x = g.width() * 0.5f - 64.0f;
    float y = 24.0f;
    g.rect(x, y, 128.0f, 20.0f, pal::status_danger.with_alpha(200));
    hud_draw_text(g, "durability_alert", x + 64.0f, y + 6.0f, "LOW DURABILITY!", 8.2f, pal::text_primary, true, ui::Align::Center);
}

void PerlexPlugin::push_toast(std::string msg) {
    toasts_.push_back({std::move(msg), now_});
    if (toasts_.size() > 5)
        toasts_.pop_front();
}

void PerlexPlugin::trigger_screenshot() {
    (void)perlin::api::take_screenshot();
    push_toast("Screenshot captured");
}

std::string PerlexPlugin::active_profile_file() const {
    return "perlex_profile_default.txt";
}

void PerlexPlugin::save_profile() {
    std::string buf;
    for (const auto& m : modules_) {
        if (m.enabled) {
            buf += std::string(m.id);
            buf += '\n';
        }
    }
    std::vector<uint8_t> bytes(buf.begin(), buf.end());
    if (perlin::api::storage_write(active_profile_file(), std::move(bytes)))
        push_toast("Profile saved");
}

void PerlexPlugin::load_profile() {
    if (auto res = perlin::api::storage_read(active_profile_file())) {
        std::string s(res->value.begin(), res->value.end());
        for (auto& m : modules_)
            m.enabled = (s.find(std::string(m.id) + "\n") != std::string::npos);
        save_config();
        push_toast("Profile loaded");
    }
}

void PerlexPlugin::draw_chunk_borders_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("chunk_borders")) return;
    double cx = std::floor(px_ / 16.0) * 16.0;
    double cz = std::floor(pz_ / 16.0) * 16.0;
    float lw = setting_float("chunk_borders", "Line Thickness", 1.2f);
    Rgba lcol = setting_color("chunk_borders", "Line Color", pal::status_warn);
    const double corners[4][2] = {{cx, cz}, {cx + 16.0, cz}, {cx + 16.0, cz + 16.0}, {cx, cz + 16.0}};
    for (int i = 0; i < 4; ++i) {
        auto b = perlin::api::world_to_screen({corners[i][0], py_ - 4.0, corners[i][1]});
        auto t = perlin::api::world_to_screen({corners[i][0], py_ + 8.0, corners[i][1]});
        if (b && t && b->visible && t->visible)
            g.line(b->x, b->y, t->x, t->y, lcol, lw);
    }
    if (setting_bool("chunk_borders", "Show Subchunks", false)) {
        Rgba scol = setting_color("chunk_borders", "Subchunk Color", pal::accent_cyan);
        double sy = std::floor(py_ / 16.0) * 16.0;
        for (int i = 0; i < 4; ++i) {
            int j = (i + 1) % 4;
            auto p0 = perlin::api::world_to_screen({corners[i][0], sy, corners[i][1]});
            auto p1 = perlin::api::world_to_screen({corners[j][0], sy, corners[j][1]});
            if (p0 && p1 && p0->visible && p1->visible)
                g.line(p0->x, p0->y, p1->x, p1->y, scol, std::max(0.8f, lw * 0.8f));
        }
    }
}

void PerlexPlugin::draw_entity_culling_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("entity_culling")) return;
    float max_d = setting_float("entity_culling", "Max Dist", 16.0f);
    int culled = 0;
    for (const auto& ent : nearby_ents_) {
        double d = std::sqrt((ent.x - px_) * (ent.x - px_) + (ent.y - py_) * (ent.y - py_) + (ent.z - pz_) * (ent.z - pz_));
        if (d > max_d)
            ++culled;
    }
    g.rect(10.0f, 390.0f, 108.0f, 18.0f, pal::bg_card.with_alpha(180));
    g.text(16.0f, 395.0f, std::format("Culled >{:.0f}m: {}", max_d, culled),
           {.color = pal::text_muted, .scale = 0.72f, .shadow = true});
}

void PerlexPlugin::draw_spawn_sphere_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("spawn_sphere")) return;
    float r = setting_float("spawn_sphere", "Radius", 24.0f);
    constexpr int N = 12;
    for (int i = 0; i < N; ++i) {
        double a0 = (2.0 * 3.14159265 * i) / N;
        double a1 = (2.0 * 3.14159265 * (i + 1)) / N;
        auto p0 = perlin::api::world_to_screen({px_ + r * std::cos(a0), py_, pz_ + r * std::sin(a0)});
        auto p1 = perlin::api::world_to_screen({px_ + r * std::cos(a1), py_, pz_ + r * std::sin(a1)});
        if (p0 && p1 && p0->visible && p1->visible)
            g.line(p0->x, p0->y, p1->x, p1->y, pal::accent_cyan, 1.2f);
    }
}

void PerlexPlugin::draw_notifications_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || toasts_.empty()) return;
    const float dur = std::clamp(theme_cfg_.behavior.notif_duration, 1.5f, 6.0f);
    const int style = std::clamp(theme_cfg_.behavior.notif_style, 0, 2);
    const bool show_bar = theme_cfg_.behavior.notif_show_bar;
    const bool show_pip = theme_cfg_.behavior.notif_show_pip;
    constexpr float enter_t = 0.36f;
    constexpr float exit_t = 0.28f;
    while (!toasts_.empty() && now_ - toasts_.front().time > dur)
        toasts_.pop_front();

    auto ease_out_back = [](float t, float overshoot) {
        const float u = t - 1.0f;
        return 1.0f + (overshoot + 1.0f) * u * u * u + overshoot * u * u;
    };
    auto ease_in_back = [](float t, float overshoot) {
        return (overshoot + 1.0f) * t * t * t - overshoot * t * t;
    };

    float stack_y = static_cast<float>(g.height()) - 34.0f;
    for (auto it = toasts_.rbegin(); it != toasts_.rend(); ++it) {
        const float age = static_cast<float>(now_ - it->time);
        const float rem = std::max(0.0f, dur - age);

        float alpha_p = 1.0f;
        float width_p = 1.0f;
        float lift_y = 0.0f;
        float slide_x = 0.0f;
        float stack_p = 1.0f;

        if (age < enter_t) {
            const float t = std::clamp(age / enter_t, 0.0f, 1.0f);
            if (style == 0) {
                // Elastic Pill: spring pop upward + pill-to-bar unfold with overshoot
                const float spring = 1.0f - std::exp(-7.5f * t) * std::cos(t * 9.8f);
                lift_y = (1.0f - spring) * 26.0f;
                width_p = std::max(0.16f, ease_out_back(t, 1.35f));
                alpha_p = std::clamp(t / 0.38f, 0.0f, 1.0f);
                stack_p = std::clamp(spring, 0.0f, 1.15f);
            } else if (style == 1) {
                // Slide Right: crisp horizontal slide from right edge with soft overshoot
                const float s = ease_out_back(t, 1.1f);
                slide_x = (1.0f - s) * 165.0f;
                alpha_p = std::clamp(t / 0.30f, 0.0f, 1.0f);
                stack_p = std::clamp(s, 0.0f, 1.1f);
            } else {
                // Fade Pop: gentle lift + quick fade in
                const float s = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
                lift_y = (1.0f - s) * 12.0f;
                alpha_p = s;
                stack_p = s;
            }
        } else if (rem < exit_t) {
            const float t = std::clamp(1.0f - (rem / exit_t), 0.0f, 1.0f);
            if (style == 0) {
                const float tuck = ease_in_back(t, 1.8f);
                lift_y = tuck * 20.0f;
                width_p = std::max(0.10f, 1.0f - tuck * 0.88f);
                alpha_p = std::clamp(1.0f - t * t, 0.0f, 1.0f);
                stack_p = std::clamp(1.0f - t * t, 0.0f, 1.0f);
            } else if (style == 1) {
                const float s = ease_in_back(t, 1.2f);
                slide_x = s * 175.0f;
                alpha_p = std::clamp(1.0f - t * t, 0.0f, 1.0f);
                stack_p = std::clamp(1.0f - t * t, 0.0f, 1.0f);
            } else {
                lift_y = t * t * 10.0f;
                alpha_p = std::clamp(1.0f - t * t, 0.0f, 1.0f);
                stack_p = std::clamp(1.0f - t * t, 0.0f, 1.0f);
            }
        }

        const uint8_t bg_a = static_cast<uint8_t>(std::clamp(alpha_p * 235.0f, 0.0f, 235.0f));
        const uint8_t bd_a = static_cast<uint8_t>(std::clamp(alpha_p * 255.0f, 0.0f, 255.0f));
        const uint8_t tx_a = static_cast<uint8_t>(std::clamp(alpha_p * 255.0f, 0.0f, 255.0f));

        const float full_w = std::max(132.0f, ui::text_width(it->msg, 0.75f) + 22.0f);
        const float w = full_w * width_p;
        const float h = 22.0f;
        const float anchor_cx = static_cast<float>(g.width()) - full_w * 0.5f - 12.0f;
        const float x = anchor_cx - w * 0.5f + slide_x;
        const float y = stack_y + lift_y;

        g.rect(x, y, w, h, pal::bg_sidebar.with_alpha(bg_a));
        g.border(x, y, w, h, pal::accent.with_alpha(bd_a), 1.0f);

        if (show_pip)
            g.rect(x + 1.0f, y + 3.0f, 2.0f, h - 6.0f, pal::accent.with_alpha(bd_a));

        if (show_bar) {
            const float frac = std::clamp(rem / dur, 0.0f, 1.0f);
            const float bar_w = std::max(0.0f, (w - 4.0f) * frac);
            g.rect(x + 2.0f, y + h - 2.5f, bar_w, 1.5f, pal::accent.with_alpha(bd_a));
        }

        if (width_p > 0.55f) {
            const float text_vis = std::clamp((width_p - 0.55f) / 0.35f, 0.0f, 1.0f);
            const uint8_t ta = static_cast<uint8_t>(tx_a * text_vis);
            const float tx_off = show_pip ? 9.0f : 6.0f;
            g.text(x + tx_off, y + 6.5f, it->msg, {.color = pal::text_primary.with_alpha(ta), .scale = 0.75f, .shadow = true});
        }

        stack_y -= 27.0f * (0.25f + 0.75f * stack_p);
    }
}

void PerlexPlugin::draw_about_diag_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("about_diag")) return;
    float x = static_cast<float>(g.width()) - 178.0f;
    float y = 8.0f;
    g.rect(x, y, 170.0f, 18.0f, pal::bg_card.with_alpha(180));
    g.text(x + 6.0f, y + 5.0f, std::format("Perlex v0.1 | rev15 ({}/{})", count_enabled(), modules_.size()),
           {.color = pal::accent_cyan, .scale = 0.68f, .shadow = true});
}
} // namespace perlex
