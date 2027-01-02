#include "perlex_plugin.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <format>

namespace perlex {

bool PerlexPlugin::in_game_hud_allowed() const {
    if (menu_open_ || current_screen_ != abi::Screen::None)
        return false;
    auto disp = gfx::display();
    return disp && disp->inGame;
}

const ModuleDef* PerlexPlugin::find_module(std::string_view id) const {
    if (auto it = module_index_.find(id); it != module_index_.end())
        return &modules_[it->second];
    return nullptr;
}

ModuleDef* PerlexPlugin::find_module_mut(std::string_view id) {
    if (auto it = module_index_.find(id); it != module_index_.end())
        return &modules_[it->second];
    return nullptr;
}

bool PerlexPlugin::is_enabled(std::string_view id) const {
    const auto* m = find_module(id);
    return m && m->enabled;
}

bool PerlexPlugin::setting_bool(std::string_view id, std::string_view sname, bool fallback) const {
    const auto* m = find_module(id);
    if (!m)
        return fallback;
    for (const auto& s : m->settings)
        if (s.name == sname && s.kind == SettingKind::Bool)
            return s.bval;
    return fallback;
}

float PerlexPlugin::setting_float(std::string_view id, std::string_view sname, float fallback) const {
    const auto* m = find_module(id);
    if (!m)
        return fallback;
    for (const auto& s : m->settings)
        if (s.name == sname && s.kind == SettingKind::Float)
            return s.fval;
    return fallback;
}

int PerlexPlugin::setting_choice(std::string_view id, std::string_view sname, int fallback) const {
    const auto* m = find_module(id);
    if (!m)
        return fallback;
    for (const auto& s : m->settings)
        if (s.name == sname && s.kind == SettingKind::Choice)
            return s.choice_idx;
    return fallback;
}

Rgba PerlexPlugin::setting_color(std::string_view id, std::string_view sname, Rgba fallback) const {
    const auto* m = find_module(id);
    if (!m)
        return fallback;
    for (const auto& s : m->settings)
        if (s.name == sname && s.kind == SettingKind::Color)
            return s.color_val;
    return fallback;
}

std::string PerlexPlugin::setting_text(std::string_view id, std::string_view sname, std::string fallback) const {
    const auto* m = find_module(id);
    if (!m)
        return fallback;
    for (const auto& s : m->settings)
        if (s.name == sname && s.kind == SettingKind::Text)
            return s.sval;
    return fallback;
}

uint32_t PerlexPlugin::pack_argb(const Rgba& c) {
    return (static_cast<uint32_t>(c.a) << 24) |
           (static_cast<uint32_t>(c.r) << 16) |
           (static_cast<uint32_t>(c.g) << 8) |
           static_cast<uint32_t>(c.b);
}

uint32_t PerlexPlugin::pack_abgr(const Rgba& c) {
    return (static_cast<uint32_t>(c.a) << 24) |
           (static_cast<uint32_t>(c.b) << 16) |
           (static_cast<uint32_t>(c.g) << 8) |
           static_cast<uint32_t>(c.r);
}

static void push_mesh_quad(std::vector<abi::MeshVertex>& out,
                           double x0, double y0, double z0, uint32_t c0,
                           double x1, double y1, double z1, uint32_t c1,
                           double x2, double y2, double z2, uint32_t c2,
                           double x3, double y3, double z3, uint32_t c3) {
    out.push_back({x0, y0, z0, 0.0f, 0.0f, c0});
    out.push_back({x1, y1, z1, 1.0f, 0.0f, c1});
    out.push_back({x2, y2, z2, 1.0f, 1.0f, c2});
    out.push_back({x0, y0, z0, 0.0f, 0.0f, c0});
    out.push_back({x2, y2, z2, 1.0f, 1.0f, c2});
    out.push_back({x3, y3, z3, 0.0f, 1.0f, c3});
    // Reverse winding so double-sided visibility holds regardless of cull state
    out.push_back({x0, y0, z0, 0.0f, 0.0f, c0});
    out.push_back({x2, y2, z2, 1.0f, 1.0f, c2});
    out.push_back({x1, y1, z1, 1.0f, 0.0f, c1});
    out.push_back({x0, y0, z0, 0.0f, 0.0f, c0});
    out.push_back({x3, y3, z3, 0.0f, 1.0f, c3});
    out.push_back({x2, y2, z2, 1.0f, 1.0f, c2});
}

Rgba PerlexPlugin::sample_gradient_color(Rgba base, Rgba gcol, float phase, float freq, bool rev) const {
    float t = phase * freq + (rev ? -static_cast<float>(now_) : static_cast<float>(now_));
    float mix = 0.5f + 0.5f * std::sin(t * 2.5f);
    return lerp_rgba(base, gcol, mix);
}

std::pair<double, double> PerlexPlugin::entity_box_size(const abi::Entity& ent) {
    if (ent.isPlayer)
        return {0.6 * std::max(0.1f, ent.scale), 1.8 * std::max(0.1f, ent.scale)};
    if (ent.isItem)
        return {0.25, 0.25};
    if (ent.type.find("arrow") != std::string::npos)
        return {0.5, 0.5};
    if (ent.type.find("spider") != std::string::npos)
        return {1.4 * std::max(0.1f, ent.scale), 0.9 * std::max(0.1f, ent.scale)};
    return {0.7 * std::max(0.1f, ent.scale), 1.8 * std::max(0.1f, ent.scale)};
}

void PerlexPlugin::apply_post_effects() {
    const bool blur_on = menu_open_ && page_ == Page::Cards && !menu_closing_;
    const bool sat_on = is_enabled("color_saturation");
    const bool want = blur_on || sat_on;
    if (!want) {
        if (post_effect_active_) {
            (void)perlin::api::post_effect(abi::PostEffectData{});
            post_effect_active_ = false;
        }
        return;
    }
    if (post_effect_active_ && (now_ - last_post_effect_time_ < 0.08 && now_ >= last_post_effect_time_))
        return;
    last_post_effect_time_ = now_;
    abi::PostEffectData pe{};
    pe.enabled = true;
    pe.ticks = 4;
    if (blur_on)
        pe.blur = 6.0f * ui_alpha_;
    if (sat_on) {
        pe.saturation = setting_float("color_saturation", "Saturation", 1.25f);
        pe.contrast = setting_float("color_saturation", "Contrast", 1.0f);
        pe.brightness = setting_float("color_saturation", "Brightness", 0.0f);
    }
    (void)perlin::api::post_effect(pe);
    post_effect_active_ = true;
}

void PerlexPlugin::apply_render_ops() {
    // 0. Custom Crosshair -> suppress vanilla crosshair when active
    {
        static bool crosshair_suppressed = false;
        const bool ch_on = is_enabled("crosshair") &&
                           (current_persp_ == abi::Perspective::FirstPerson ||
                            setting_bool("crosshair", "Render in Third Person", false));
        if (ch_on != crosshair_suppressed) {
            crosshair_suppressed = ch_on;
            (void)perlin::api::hud_element_set({abi::HudElement::Crosshair, !ch_on, 0.0f, 0.0f});
        }
    }
    // 1. Fullbright -> existing ClientFullbrightSet (0x8400, rev7)
    {
        static bool last_fullbright = false;
        const bool on = is_enabled("fullbright");
        if (on != last_fullbright) {
            last_fullbright = on;
            (void)perlin::api::client_fullbright_set(on);
        }
    }
    // 1b. Glint Colorizer -> GlintOverride (0x10BB, rev24)
    {
        static bool was_glint = false;
        if (is_enabled("glint_colorizer")) {
            was_glint = true;
            Rgba gc = setting_color("glint_colorizer", "Color", Rgba{168, 85, 247, 255});
            if (setting_bool("glint_colorizer", "Chroma", false))
                gc = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, gc.a);
            abi::GlintOverrideData gd{};
            gd.enabled = true;
            gd.color = pack_argb(gc);
            gd.opacity = std::clamp(setting_float("glint_colorizer", "Opacity", 0.85f), 0.0f, 1.0f);
            gd.speed = std::clamp(setting_float("glint_colorizer", "Speed", 1.0f), 0.0f, 10.0f);
            gd.scale = std::clamp(setting_float("glint_colorizer", "Scale", 1.0f), 0.1f, 10.0f);
            gd.applyItems = setting_bool("glint_colorizer", "Apply Items", true);
            gd.applyArmor = setting_bool("glint_colorizer", "Apply Armor", true);
            gd.texture = setting_text("glint_colorizer", "Custom Texture", "");
            gd.ticks = 4;
            (void)perlin::api::glint_override(gd);
        } else if (was_glint) {
            was_glint = false;
            (void)perlin::api::glint_override(abi::GlintOverrideData{});
        }
    }
    // 2. Freelook -> CameraDetach (0x1600, rev2) + View Mode (Hold/Toggle via bind)
    {
        static bool was_freelook = false;
        static int last_fl_mode = -1;
        const bool mod_on = is_enabled("freelook");
        if (!mod_on)
            freelook_active_ = false;
        const bool on = mod_on && freelook_active_;
        const int vmode = setting_choice("freelook", "Freelook View Mode", 1);
        if (on) {
            if (!was_freelook) {
                saved_fl_persp_ = current_persp_;
                if (auto pr = perlin::api::perspective_get())
                    saved_fl_persp_ = *pr;
            }
            if (!was_freelook || last_fl_mode != vmode) {
                abi::Perspective p = abi::Perspective::ThirdPersonBack;
                if (vmode == 0) p = abi::Perspective::FirstPerson;
                else if (vmode == 2) p = abi::Perspective::ThirdPersonFront;
                (void)perlin::api::perspective_set(p);
                last_fl_mode = vmode;
            }
            abi::CameraDetachState d;
            d.mode = abi::CameraMode::Freelook;
            d.mouseLook = true;
            d.collide = true;
            d.showSelf = (vmode != 0);
            d.distance = (vmode == 0) ? 0.0f : 4.0f;
            d.ticks = 2;
            (void)perlin::api::camera_detach(d);
            was_freelook = true;
        } else if (was_freelook) {
            abi::CameraDetachState d;
            d.mode = abi::CameraMode::Attached;
            d.ticks = 0;
            (void)perlin::api::camera_detach(d);
            (void)perlin::api::perspective_set(saved_fl_persp_);
            current_persp_ = saved_fl_persp_;
            was_freelook = false;
            last_fl_mode = -1;
        }
    }
    // 2b. SnapLook -> perspective_set(ThirdPersonFront) while active
    {
        static bool was_snap = false;
        const bool on = is_enabled("snaplook") && !is_enabled("freelook");
        if (on) {
            if (!was_snap) {
                saved_snap_persp_ = current_persp_;
                if (auto pr = perlin::api::perspective_get())
                    saved_snap_persp_ = *pr;
                (void)perlin::api::perspective_set(abi::Perspective::ThirdPersonFront);
                was_snap = true;
            }
        } else if (was_snap) {
            (void)perlin::api::perspective_set(saved_snap_persp_);
            was_snap = false;
        }
    }
    // 2c. Nick -> NameTagSet on local player ONLY (never override all minecraft:player entities)
    {
        static uint64_t last_nick_actor = 0;
        const bool on = is_enabled("nick");
        uint64_t self_rid = 0;
        if (on) {
            if (auto p = game::player())
                self_rid = p->runtimeId;
        }
        if (on && self_rid != 0) {
            abi::NameTagStyle st{};
            st.actor = self_rid;
            st.self = true;
            std::string nick = setting_text("nick", "Nickname", "PerlexPlayer");
            if (!nick.empty())
                st.text = setting_bool("nick", "Bold", false) ? ("\xC2\xA7l" + nick) : nick;
            st.ticks = 4;
            (void)perlin::api::name_tag_set(st);
            last_nick_actor = self_rid;
        } else if (last_nick_actor != 0) {
            abi::NameTagStyle st{};
            st.actor = last_nick_actor;
            st.ticks = 0;
            (void)perlin::api::name_tag_set(st);
            last_nick_actor = 0;
        }
    }
    // 2d. Nametags -> NameTagSet (0x9BC9, rev26) + avoid clashing with Perlin's thirdPersonNametag
    {
        static bool was_nt = false;
        if (is_enabled("nametags")) {
            abi::NameTagStyle st{};
            st.actor = 0;
            st.self = setting_bool("nametags", "Show Own in 3rd Person", true);
            st.hidden = setting_bool("nametags", "Hide All Nametags", false);
            st.scale = std::clamp(setting_float("nametags", "Scale", 1.0f), 0.5f, 3.0f);
            st.dy = std::clamp(setting_float("nametags", "Height Offset", 0.0f), -0.5f, 1.5f);
            st.customBackground = setting_bool("nametags", "Custom Background", false);
            if (st.customBackground)
                st.background = pack_argb(setting_color("nametags", "Background Color", Rgba{0, 0, 0, 128}));
            st.ticks = 4;
            (void)perlin::api::name_tag_set(st);
            if (st.self && !nt_third_person_saved_) {
                if (auto opt = perlin::api::option_get("thirdPersonNametag"))
                    saved_third_person_nametag_ = opt->value;
                nt_third_person_saved_ = true;
                (void)perlin::api::option_set("thirdPersonNametag", "false");
            } else if (!st.self && nt_third_person_saved_) {
                if (!saved_third_person_nametag_.empty())
                    (void)perlin::api::option_set("thirdPersonNametag", saved_third_person_nametag_);
                nt_third_person_saved_ = false;
            }
            was_nt = true;
        } else if (was_nt) {
            abi::NameTagStyle st{};
            st.actor = 0;
            st.ticks = 0;
            (void)perlin::api::name_tag_set(st);
            if (nt_third_person_saved_) {
                if (!saved_third_person_nametag_.empty())
                    (void)perlin::api::option_set("thirdPersonNametag", saved_third_person_nametag_);
                nt_third_person_saved_ = false;
            }
            was_nt = false;
        }
    }
    // 2e. Skin Stealer -> auto-apply when Target Player changes and restore on disable
    {
        static bool was_ss = false;
        static std::string last_ss_target;
        const bool on = is_enabled("skin_stealer");
        if (on) {
            std::string target = setting_text("skin_stealer", "Target Player", "");
            if (!target.empty() && (!was_ss || target != last_ss_target)) {
                last_ss_target = target;
                steal_skin(target);
            }
            was_ss = true;
        } else if (was_ss) {
            was_ss = false;
            last_ss_target.clear();
            if (skin_stolen_ && setting_bool("skin_stealer", "Clear on Disable", true))
                clear_stolen_skin();
        }
    }
    // 3. Hurt Color -> HurtColorOverride (0x10B7, rev13)
    {
        static bool was_hurt = false;
        const bool on = is_enabled("hurt_color");
        if (on) {
            const Rgba col = setting_color("hurt_color", "Color", Rgba{255, 40, 40, 90});
            const bool sep = setting_bool("hurt_color", "Separate Armor Color", false);
            const Rgba acol = setting_color("hurt_color", "Armor Color", col);
            abi::HurtColorData d;
            d.enabled = true;
            d.color = pack_argb(col);
            d.skin = setting_bool("hurt_color", "Tint Skin", true);
            d.armor = setting_bool("hurt_color", "Tint Armor", true);
            d.armorColor = sep ? pack_argb(acol) : 0u;
            d.ticks = 2;
            (void)perlin::api::hurt_color_override(d);
            was_hurt = true;
        } else if (was_hurt) {
            abi::HurtColorData d;
            d.enabled = false;
            d.ticks = 0;
            (void)perlin::api::hurt_color_override(d);
            was_hurt = false;
        }
    }
    // 3b. Instant Hurt Animation -> clear temporary actor tint after Flash Duration (ms)
    if (instant_hurt_ent_ != 0 && (!is_enabled("instant_hurt_animation") || now_ >= instant_hurt_until_)) {
        (void)perlin::api::actor_tint_set(instant_hurt_ent_, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f);
        instant_hurt_ent_ = 0;
        instant_hurt_until_ = 0.0;
    }
    // 4. Item Physics -> ItemPhysicsOverride (rev14+)
    {
        static bool was_ip = false;
        const bool on = is_enabled("item_physics");
        if (on) {
            abi::ItemPhysicsData ip{};
            ip.enabled = true;
            ip.spinSpeed = setting_float("item_physics", "Spin Strength", 8.0f);
            ip.motionInfluence = setting_float("item_physics", "Motion Influence", 1.0f);
            ip.airDrag = setting_float("item_physics", "Air Drag", 3.0f);
            ip.wobble = setting_float("item_physics", "Wobble", 0.35f);
            ip.yOffset = setting_float("item_physics", "Item Y Offset", 0.0f);
            ip.ticks = 2;
            (void)perlin::api::item_physics_override(ip);
            was_ip = true;
        } else if (was_ip) {
            abi::ItemPhysicsData ip{};
            ip.enabled = false;
            ip.ticks = 0;
            (void)perlin::api::item_physics_override(ip);
            was_ip = false;
        }
    }
    // 5. Block Outline -> BlockOutline (hide vanilla) + 3D WorldMesh (outline strips + overlay)
    {
        struct BoxBounds {
            double x0 = 0.0, y0 = 0.0, z0 = 0.0;
            double x1 = 1.0, y1 = 1.0, z1 = 1.0;
        };
        auto match_block_box = [](std::string_view full_id) -> BoxBounds {
            const auto colon = full_id.find(':');
            const std::string_view id = (colon != std::string_view::npos) ? full_id.substr(colon + 1) : full_id;
            auto has = [&](std::string_view sub) { return id.find(sub) != std::string_view::npos; };
            if (id.empty()) return {};
            if (has("trapdoor")) return {0.0, 0.0, 0.0, 1.0, 0.1875, 1.0};
            if (has("double_slab") || has("double_wooden_slab") || has("double_stone_slab")) return {};
            if (has("slab")) return {0.0, 0.0, 0.0, 1.0, 0.5, 1.0};
            if (has("carpet")) return {0.0, 0.0, 0.0, 1.0, 0.0625, 1.0};
            if (has("snow_layer") || id == "snow") return {0.0, 0.0, 0.0, 1.0, 0.125, 1.0};
            if (has("pressure_plate")) return {0.0625, 0.0, 0.0625, 0.9375, 0.0625, 0.9375};
            if (has("button")) return {0.3125, 0.0, 0.375, 0.6875, 0.125, 0.625};
            if (has("repeater") || has("comparator")) return {0.0, 0.0, 0.0, 1.0, 0.125, 1.0};
            if (has("daylight_detector")) return {0.0, 0.0, 0.0, 1.0, 0.375, 1.0};
            if (has("enchanting_table") || has("enchantment_table")) return {0.0, 0.0, 0.0, 1.0, 0.75, 1.0};
            if (has("end_portal_frame")) return {0.0, 0.0, 0.0, 1.0, 0.8125, 1.0};
            if (has("campfire")) return {0.0, 0.0, 0.0, 1.0, 0.4375, 1.0};
            if (has("stonecutter")) return {0.0, 0.0, 0.0, 1.0, 0.5625, 1.0};
            if (id == "bed" || has("_bed")) return {0.0, 0.0, 0.0, 1.0, 0.5625, 1.0};
            if (has("chest")) return {0.0625, 0.0, 0.0625, 0.9375, 0.875, 0.9375};
            if (id == "cake" || has("_cake")) return {0.0625, 0.0, 0.0625, 0.9375, 0.5, 0.9375};
            if (has("fence_gate")) return {0.0, 0.0, 0.375, 1.0, 1.0, 0.625};
            if (has("fence")) return {0.375, 0.0, 0.375, 0.625, 1.0, 0.625};
            if (has("wall") && !has("wall_sign") && !has("wall_torch") && !has("wall_banner") && !has("wall_hanging"))
                return {0.25, 0.0, 0.25, 0.75, 1.0, 0.75};
            if (has("glass_pane") || has("iron_bars")) return {0.4375, 0.0, 0.4375, 0.5625, 1.0, 0.5625};
            if (has("lantern")) return {0.3125, 0.0, 0.3125, 0.6875, 0.5625, 0.6875};
            if (has("torch")) return {0.4375, 0.0, 0.4375, 0.5625, 0.625, 0.5625};
            if (has("flower_pot")) return {0.3125, 0.0, 0.3125, 0.6875, 0.375, 0.6875};
            if (has("rail")) return {0.0, 0.0, 0.0, 1.0, 0.125, 1.0};
            if (has("waterlily") || has("lily_pad")) return {0.0625, 0.0, 0.0625, 0.9375, 0.09375, 0.9375};
            if (has("anvil")) return {0.125, 0.0, 0.0, 0.875, 1.0, 1.0};
            if (has("flower") || has("poppy") || has("dandelion") || has("tulip") ||
                has("orchid") || has("allium") || has("cornflower") || has("daisy") ||
                has("sapling") || has("mushroom") || has("deadbush"))
                return {0.25, 0.0, 0.25, 0.75, 0.625, 0.75};
            return {};
        };

        static bool was_bo_active = false;
        static bool has_outline_mesh = false;
        static bool has_overlay_mesh = false;
        const bool on = is_enabled("block_outline");
        const bool render_allowed = on && has_aim_block_ && current_screen_ == abi::Screen::None;
        const BoxBounds shape = (render_allowed && setting_bool("block_outline", "Match Block Shape", true))
                                    ? match_block_box(aim_block_name_)
                                    : BoxBounds{};
        if (on) {
            abi::BlockOutlineData d;
            d.hidden = true;
            d.color = 0;
            d.ticks = 2;
            (void)perlin::api::block_outline(d);
            was_bo_active = true;
        } else if (was_bo_active) {
            abi::BlockOutlineData d;
            d.hidden = false;
            d.color = 0x66000000u;
            d.ticks = 0;
            (void)perlin::api::block_outline(d);
            was_bo_active = false;
        }

        if (render_allowed && setting_bool("block_outline", "Outline", true)) {
            const bool grad = setting_bool("block_outline", "Gradient Mode", false);
            const float gfreq = setting_float("block_outline", "Gradient Frequency", 1.0f);
            const float gspd = setting_float("block_outline", "Gradient Speed", 1.0f);
            const bool grev = setting_bool("block_outline", "Gradient Right to Left", false);
            const float gp = static_cast<float>(now_) * gspd * (grev ? -2.0f : 2.0f);
            const Rgba gcol = setting_color("block_outline", "Gradient Color", Rgba{56, 189, 248, 255});
            Rgba ocol = setting_color("block_outline", "Outline Color", Rgba::white);
            if (setting_bool("block_outline", "Outline RGB", false))
                ocol = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, ocol.a);

            const double bx = static_cast<double>(aim_bx_);
            const double by = static_cast<double>(aim_by_);
            const double bz = static_cast<double>(aim_bz_);
            const double w = static_cast<double>(std::clamp(setting_float("block_outline", "Outline Width", 0.015f), 0.002f, 0.2f));
            constexpr double eps = 0.0015;
            const double x0 = shape.x0 - eps, y0 = shape.y0 - eps, z0 = shape.z0 - eps;
            const double x1 = shape.x1 + eps, y1 = shape.y1 + eps, z1 = shape.z1 + eps;
            const double wx = std::min(w, (x1 - x0) * 0.45);
            const double wy = std::min(w, (y1 - y0) * 0.45);
            const double wz = std::min(w, (z1 - z0) * 0.45);

            std::vector<abi::MeshVertex> verts;
            verts.reserve(12 * 12);
            auto edge_color = [&](double norm_pos) -> uint32_t {
                if (!grad) return pack_argb(ocol);
                float m = 0.5f + 0.5f * std::sin(gp + static_cast<float>(norm_pos) * gfreq * 3.14159f);
                return pack_argb(lerp_rgba(ocol, gcol, m));
            };
            auto add_face_strips = [&](double y_off, bool is_x_face, bool is_z_face, double fixed) {
                uint32_t c0 = edge_color(0.0), c1 = edge_color(1.0);
                if (is_x_face) {
                    push_mesh_quad(verts, bx + fixed, by + y0, bz + z0, c0, bx + fixed, by + y0 + wy, bz + z0, c0,
                                   bx + fixed, by + y0 + wy, bz + z1, c1, bx + fixed, by + y0, bz + z1, c1);
                    push_mesh_quad(verts, bx + fixed, by + y1 - wy, bz + z0, c0, bx + fixed, by + y1, bz + z0, c0,
                                   bx + fixed, by + y1, bz + z1, c1, bx + fixed, by + y1 - wy, bz + z1, c1);
                    push_mesh_quad(verts, bx + fixed, by + y0 + wy, bz + z0, c0, bx + fixed, by + y1 - wy, bz + z0, c0,
                                   bx + fixed, by + y1 - wy, bz + z0 + wz, c0, bx + fixed, by + y0 + wy, bz + z0 + wz, c0);
                    push_mesh_quad(verts, bx + fixed, by + y0 + wy, bz + z1 - wz, c1, bx + fixed, by + y1 - wy, bz + z1 - wz, c1,
                                   bx + fixed, by + y1 - wy, bz + z1, c1, bx + fixed, by + y0 + wy, bz + z1, c1);
                } else if (is_z_face) {
                    push_mesh_quad(verts, bx + x0, by + y0, bz + fixed, c0, bx + x1, by + y0, bz + fixed, c1,
                                   bx + x1, by + y0 + wy, bz + fixed, c1, bx + x0, by + y0 + wy, bz + fixed, c0);
                    push_mesh_quad(verts, bx + x0, by + y1 - wy, bz + fixed, c0, bx + x1, by + y1 - wy, bz + fixed, c1,
                                   bx + x1, by + y1, bz + fixed, c1, bx + x0, by + y1, bz + fixed, c0);
                    push_mesh_quad(verts, bx + x0, by + y0 + wy, bz + fixed, c0, bx + x0 + wx, by + y0 + wy, bz + fixed, c0,
                                   bx + x0 + wx, by + y1 - wy, bz + fixed, c0, bx + x0, by + y1 - wy, bz + fixed, c0);
                    push_mesh_quad(verts, bx + x1 - wx, by + y0 + wy, bz + fixed, c1, bx + x1, by + y0 + wy, bz + fixed, c1,
                                   bx + x1, by + y1 - wy, bz + fixed, c1, bx + x1 - wx, by + y1 - wy, bz + fixed, c1);
                } else {
                    push_mesh_quad(verts, bx + x0, by + y_off, bz + z0, c0, bx + x1, by + y_off, bz + z0, c1,
                                   bx + x1, by + y_off, bz + z0 + wz, c1, bx + x0, by + y_off, bz + z0 + wz, c0);
                    push_mesh_quad(verts, bx + x0, by + y_off, bz + z1 - wz, c0, bx + x1, by + y_off, bz + z1 - wz, c1,
                                   bx + x1, by + y_off, bz + z1, c1, bx + x0, by + y_off, bz + z1, c0);
                    push_mesh_quad(verts, bx + x0, by + y_off, bz + z0 + wz, c0, bx + x0 + wx, by + y_off, bz + z0 + wz, c0,
                                   bx + x0 + wx, by + y_off, bz + z1 - wz, c0, bx + x0, by + y_off, bz + z1 - wz, c0);
                    push_mesh_quad(verts, bx + x1 - wx, by + y_off, bz + z0 + wz, c1, bx + x1, by + y_off, bz + z0 + wz, c1,
                                   bx + x1, by + y_off, bz + z1 - wz, c1, bx + x1 - wx, by + y_off, bz + z1 - wz, c1);
                }
            };
            add_face_strips(0, false, true, z0);
            add_face_strips(0, false, true, z1);
            add_face_strips(0, true, false, x0);
            add_face_strips(0, true, false, x1);
            add_face_strips(y1, false, false, 0);
            add_face_strips(y0, false, false, 0);

            const bool through = setting_bool("block_outline", "Outline Through Blocks", false);
            abi::WorldMeshData wm{};
            wm.id = "perlex_outline";
            wm.stage = through ? abi::RenderStage::Overlay : abi::RenderStage::AfterEntities;
            wm.depthTest = !through;
            wm.ticks = 2;
            wm.triangles = std::move(verts);
            (void)perlin::api::world_mesh(wm);
            has_outline_mesh = true;
        } else if (has_outline_mesh) {
            (void)perlin::api::world_mesh_clear("perlex_outline");
            has_outline_mesh = false;
        }

        if (render_allowed && setting_bool("block_outline", "Overlay", false)) {
            Rgba ov = setting_color("block_outline", "Overlay Color", Rgba{255, 255, 255, 150});
            if (setting_bool("block_outline", "Overlay RGB", false))
                ov = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, ov.a);
            else if (setting_bool("block_outline", "Gradient Mode", false)) {
                Rgba gcol = setting_color("block_outline", "Gradient Color", Rgba{56, 189, 248, 255});
                float gspd = setting_float("block_outline", "Gradient Speed", 1.0f);
                ov = sample_gradient_color(ov, gcol.with_alpha(ov.a), 0.0f, 1.0f, false);
                (void)gspd;
            }
            const uint32_t oc = pack_argb(ov);
            const double bx = static_cast<double>(aim_bx_);
            const double by = static_cast<double>(aim_by_);
            const double bz = static_cast<double>(aim_bz_);
            constexpr double oeps = 0.002;
            const double ox0 = shape.x0 - oeps, oy0 = shape.y0 - oeps, oz0 = shape.z0 - oeps;
            const double ox1 = shape.x1 + oeps, oy1 = shape.y1 + oeps, oz1 = shape.z1 + oeps;
            const bool full = setting_bool("block_outline", "Full Overlay", false);
            std::vector<abi::MeshVertex> overts;
            auto add_face = [&](abi::Face f) {
                if (f == abi::Face::Down)
                    push_mesh_quad(overts, bx + ox0, by + oy0, bz + oz0, oc, bx + ox1, by + oy0, bz + oz0, oc, bx + ox1, by + oy0, bz + oz1, oc, bx + ox0, by + oy0, bz + oz1, oc);
                else if (f == abi::Face::Up)
                    push_mesh_quad(overts, bx + ox0, by + oy1, bz + oz0, oc, bx + ox1, by + oy1, bz + oz0, oc, bx + ox1, by + oy1, bz + oz1, oc, bx + ox0, by + oy1, bz + oz1, oc);
                else if (f == abi::Face::North)
                    push_mesh_quad(overts, bx + ox0, by + oy0, bz + oz0, oc, bx + ox1, by + oy0, bz + oz0, oc, bx + ox1, by + oy1, bz + oz0, oc, bx + ox0, by + oy1, bz + oz0, oc);
                else if (f == abi::Face::South)
                    push_mesh_quad(overts, bx + ox0, by + oy0, bz + oz1, oc, bx + ox1, by + oy0, bz + oz1, oc, bx + ox1, by + oy1, bz + oz1, oc, bx + ox0, by + oy1, bz + oz1, oc);
                else if (f == abi::Face::West)
                    push_mesh_quad(overts, bx + ox0, by + oy0, bz + oz0, oc, bx + ox0, by + oy0, bz + oz1, oc, bx + ox0, by + oy1, bz + oz1, oc, bx + ox0, by + oy1, bz + oz0, oc);
                else if (f == abi::Face::East)
                    push_mesh_quad(overts, bx + ox1, by + oy0, bz + oz0, oc, bx + ox1, by + oy0, bz + oz1, oc, bx + ox1, by + oy1, bz + oz1, oc, bx + ox1, by + oy1, bz + oz0, oc);
            };
            if (full) {
                for (int fi = 0; fi < 6; ++fi)
                    add_face(static_cast<abi::Face>(fi));
            } else {
                add_face(aim_face_);
            }
            abi::WorldMeshData wm{};
            wm.id = "perlex_overlay";
            wm.stage = abi::RenderStage::AfterEntities;
            wm.depthTest = true;
            wm.ticks = 2;
            wm.triangles = std::move(overts);
            (void)perlin::api::world_mesh(wm);
            has_overlay_mesh = true;
        } else if (has_overlay_mesh) {
            (void)perlin::api::world_mesh_clear("perlex_overlay");
            has_overlay_mesh = false;
        }
    }
    // 5b. 3D Waypoint Beams -> WorldMesh
    {
        static bool has_wp_mesh = false;
        const bool wp_on = is_enabled("waypoints") && !waypoints_.empty() && current_screen_ == abi::Screen::None;
        if (wp_on) {
            float max_d = setting_float("waypoints", "Distance", 1000.0f);
            int sides = std::clamp(static_cast<int>(setting_float("waypoints", "Sides of Beam", 16.0f)), 3, 32);
            double r_in = std::clamp(static_cast<double>(setting_float("waypoints", "Inner Beam Radius", 0.25f)), 0.05, 0.8);
            double r_out = std::clamp(static_cast<double>(setting_float("waypoints", "Outer Beam Radius", 0.33f)), 0.1, 1.2);
            bool thru = setting_bool("waypoints", "Show Through Walls", true);
            std::vector<abi::MeshVertex> wv;
            for (const auto& wp : waypoints_) {
                double d = std::sqrt((wp.x - px_) * (wp.x - px_) + (wp.y - py_) * (wp.y - py_) + (wp.z - pz_) * (wp.z - pz_));
                if (d > max_d) continue;
                uint32_t cin = pack_argb(wp.color.with_alpha(175));
                uint32_t cout = pack_argb(Rgba{255, 255, 255, 75});
                const double y0 = wp.y - 8.0, y1 = wp.y + 96.0;
                for (int s = 0; s < sides; ++s) {
                    double a0 = (2.0 * 3.14159265 * s) / sides;
                    double a1 = (2.0 * 3.14159265 * (s + 1)) / sides;
                    double ca0 = std::cos(a0), sa0 = std::sin(a0);
                    double ca1 = std::cos(a1), sa1 = std::sin(a1);
                    push_mesh_quad(wv, wp.x + r_in * ca0, y0, wp.z + r_in * sa0, cin,
                                   wp.x + r_in * ca1, y0, wp.z + r_in * sa1, cin,
                                   wp.x + r_in * ca1, y1, wp.z + r_in * sa1, cin,
                                   wp.x + r_in * ca0, y1, wp.z + r_in * sa0, cin);
                    push_mesh_quad(wv, wp.x + r_out * ca0, y0, wp.z + r_out * sa0, cout,
                                   wp.x + r_out * ca1, y0, wp.z + r_out * sa1, cout,
                                   wp.x + r_out * ca1, y1, wp.z + r_out * sa1, cout,
                                   wp.x + r_out * ca0, y1, wp.z + r_out * sa0, cout);
                }
            }
            if (!wv.empty()) {
                abi::WorldMeshData wm{};
                wm.id = "perlex_waypoints";
                wm.stage = thru ? abi::RenderStage::Overlay : abi::RenderStage::AfterEntities;
                wm.depthTest = !thru;
                wm.ticks = 2;
                wm.triangles = std::move(wv);
                (void)perlin::api::world_mesh(wm);
                has_wp_mesh = true;
            } else if (has_wp_mesh) {
                (void)perlin::api::world_mesh_clear("perlex_waypoints");
                has_wp_mesh = false;
            }
        } else if (has_wp_mesh) {
            (void)perlin::api::world_mesh_clear("perlex_waypoints");
            has_wp_mesh = false;
        }
    }
    // 5c. Shared 3D WorldLines (Hitbox 3D + Chunk Borders + Spawn Sphere)
    {
        static bool had_world_lines = false;
        std::vector<abi::WorldLine> lines;
        auto add_box_lines = [&](double x0, double y0, double z0, double x1, double y1, double z1, uint32_t c, float lw) {
            lines.push_back({x0, y0, z0, x1, y0, z0, c, lw});
            lines.push_back({x1, y0, z0, x1, y0, z1, c, lw});
            lines.push_back({x1, y0, z1, x0, y0, z1, c, lw});
            lines.push_back({x0, y0, z1, x0, y0, z0, c, lw});
            lines.push_back({x0, y1, z0, x1, y1, z0, c, lw});
            lines.push_back({x1, y1, z0, x1, y1, z1, c, lw});
            lines.push_back({x1, y1, z1, x0, y1, z1, c, lw});
            lines.push_back({x0, y1, z1, x0, y1, z0, c, lw});
            lines.push_back({x0, y0, z0, x0, y1, z0, c, lw});
            lines.push_back({x1, y0, z0, x1, y1, z0, c, lw});
            lines.push_back({x1, y0, z1, x1, y1, z1, c, lw});
            lines.push_back({x0, y0, z1, x0, y1, z1, c, lw});
        };
        if (is_enabled("hitbox") && !setting_bool("hitbox", "2D Mode", false) && current_screen_ == abi::Screen::None) {
            float lw = setting_float("hitbox", "Thickness", 1.5f);
            uint8_t op = static_cast<uint8_t>(std::clamp(setting_float("hitbox", "Opacity", 1.0f), 0.05f, 1.0f) * 255.0f);
            bool eye_line = setting_bool("hitbox", "Eye Line", true);
            bool look_dir = setting_bool("hitbox", "Look Direction", true);
            float look_len = setting_float("hitbox", "Look Line Length", 2.0f);
            bool show_self = setting_bool("hitbox", "Show Self", false);
            bool all_ents = setting_bool("hitbox", "All Entities", true);
            bool hl_aim = setting_bool("hitbox", "Highlight Aimed Entity", false);
            bool grad = setting_bool("hitbox", "Gradient Mode", false);
            Rgba gcol = setting_color("hitbox", "Gradient Color", Rgba{168, 85, 247, 255});
            float gspd = setting_float("hitbox", "Gradient Speed", 1.0f);

            auto resolve_hb_col = [&](std::string_view cn, std::string_view rn, Rgba def) -> Rgba {
                Rgba c = setting_color("hitbox", cn, def);
                if (setting_bool("hitbox", rn, false))
                    c = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, op);
                else
                    c.a = std::min(c.a, op);
                if (grad)
                    c = lerp_rgba(c, gcol.with_alpha(c.a), 0.5f + 0.5f * std::sin(static_cast<float>(now_) * gspd * 2.5f));
                return c;
            };
            uint32_t hcol = pack_abgr(resolve_hb_col("Hitbox Color", "Hitbox RGB", Rgba::white));
            uint32_t acol = pack_abgr(resolve_hb_col("Aimed Entity Color", "Aimed Entity RGB", Rgba{255, 40, 40, 255}));
            uint32_t ecol = pack_abgr(resolve_hb_col("Eye Line Color", "Eye Line RGB", Rgba{255, 40, 40, 255}));
            uint32_t lcol = pack_abgr(resolve_hb_col("Look Direction Color", "Look Direction RGB", Rgba{56, 189, 248, 255}));

            for (const auto& ent : nearby_ents_) {
                if (ent.isSelf && !show_self) continue;
                if (!all_ents && !ent.isPlayer) continue;
                auto [bw, bh] = entity_box_size(ent);
                double hw = bw * 0.5;
                bool is_aimed = (hl_aim && aim_entity_id_ != 0 && ent.runtimeId == aim_entity_id_);
                add_box_lines(ent.x - hw, ent.y, ent.z - hw, ent.x + hw, ent.y + bh, ent.z + hw, is_aimed ? acol : hcol, lw);
                if (eye_line) {
                    double ey = ent.y + bh * 0.85;
                    lines.push_back({ent.x - hw, ey, ent.z - hw, ent.x + hw, ey, ent.z - hw, ecol, lw});
                    lines.push_back({ent.x + hw, ey, ent.z - hw, ent.x + hw, ey, ent.z + hw, ecol, lw});
                    lines.push_back({ent.x + hw, ey, ent.z + hw, ent.x - hw, ey, ent.z + hw, ecol, lw});
                    lines.push_back({ent.x - hw, ey, ent.z + hw, ent.x - hw, ey, ent.z - hw, ecol, lw});
                }
                if (look_dir) {
                    double ey = ent.y + bh * 0.85;
                    double yaw_r = static_cast<double>(ent.headYaw) * 3.141592653589793 / 180.0;
                    double pit_r = static_cast<double>(ent.pitch) * 3.141592653589793 / 180.0;
                    double fx = -std::sin(yaw_r) * std::cos(pit_r);
                    double fy = -std::sin(pit_r);
                    double fz = std::cos(yaw_r) * std::cos(pit_r);
                    lines.push_back({ent.x, ey, ent.z, ent.x + fx * look_len, ey + fy * look_len, ent.z + fz * look_len, lcol, lw});
                }
            }
        }
        if (is_enabled("chunk_borders") && current_screen_ == abi::Screen::None) {
            double cx = std::floor(px_ / 16.0) * 16.0;
            double cz = std::floor(pz_ / 16.0) * 16.0;
            int hstep = std::clamp(static_cast<int>(setting_float("chunk_borders", "Horizontal Line Spacing", 2.0f)), 1, 16);
            double vstep = std::clamp(static_cast<double>(setting_float("chunk_borders", "Vertical Line Spacing", 2.0f)), 1.0, 16.0);
            float lw = setting_float("chunk_borders", "Line Thickness", 1.5f);
            auto resolve_cb = [&](std::string_view cn, std::string_view rn, Rgba def) -> uint32_t {
                Rgba c = setting_color("chunk_borders", cn, def);
                if (setting_bool("chunk_borders", rn, false))
                    c = hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f, 1.0f), 0.85f, 1.0f}, c.a);
                return pack_abgr(c);
            };
            uint32_t c_corner = resolve_cb("Corner Line Color", "Corner RGB", Rgba{59, 130, 246, 255});
            uint32_t c_main = resolve_cb("Main Line Color", "Main RGB", Rgba{250, 204, 21, 255});
            uint32_t c_adj = resolve_cb("Adjacent Line Color", "Adjacent RGB", Rgba{239, 68, 68, 255});
            double y_min = std::floor(py_ / 16.0) * 16.0 - 16.0;
            double y_max = std::floor(py_ / 16.0) * 16.0 + 32.0;
            // Adjacent chunk outer corners
            for (int ox = -16; ox <= 32; ox += 16) {
                for (int oz = -16; oz <= 32; oz += 16) {
                    bool inner = (ox == 0 || ox == 16) && (oz == 0 || oz == 16);
                    if (!inner)
                        lines.push_back({cx + ox, y_min, cz + oz, cx + ox, y_max, cz + oz, c_adj, lw});
                }
            }
            // Perimeter & grid vertical lines
            for (int i = 0; i <= 16; i += hstep) {
                bool is_corner0 = (i == 0 || i == 16);
                lines.push_back({cx + i, y_min, cz, cx + i, y_max, cz, is_corner0 ? c_corner : c_main, lw});
                lines.push_back({cx + i, y_min, cz + 16.0, cx + i, y_max, cz + 16.0, is_corner0 ? c_corner : c_main, lw});
                if (!is_corner0) {
                    lines.push_back({cx, y_min, cz + i, cx, y_max, cz + i, c_main, lw});
                    lines.push_back({cx + 16.0, y_min, cz + i, cx + 16.0, y_max, cz + i, c_main, lw});
                }
            }
            // Horizontal rings every vstep blocks (or subchunk 16 blocks if disabled)
            double ring_step = setting_bool("chunk_borders", "Show Subchunks", true) ? vstep : 16.0;
            for (double y = y_min; y <= y_max + 0.01; y += ring_step) {
                uint32_t col = (static_cast<int>(std::lround(y)) % 16 == 0) ? c_corner : c_main;
                lines.push_back({cx, y, cz, cx + 16.0, y, cz, col, lw});
                lines.push_back({cx + 16.0, y, cz, cx + 16.0, y, cz + 16.0, col, lw});
                lines.push_back({cx + 16.0, y, cz + 16.0, cx, y, cz + 16.0, col, lw});
                lines.push_back({cx, y, cz + 16.0, cx, y, cz, col, lw});
            }
        }
        if (is_enabled("spawn_sphere") && current_screen_ == abi::Screen::None) {
            float r = setting_float("spawn_sphere", "Radius", 24.0f);
            uint32_t sc = pack_abgr(pal::accent_cyan);
            constexpr int N = 24;
            for (int i = 0; i < N; ++i) {
                double a0 = (2.0 * 3.14159265 * i) / N;
                double a1 = (2.0 * 3.14159265 * (i + 1)) / N;
                lines.push_back({px_ + r * std::cos(a0), py_, pz_ + r * std::sin(a0),
                                 px_ + r * std::cos(a1), py_, pz_ + r * std::sin(a1), sc, 1.4f});
            }
        }
        if (is_enabled("movement_trail") && current_screen_ == abi::Screen::None) {
            float life = setting_float("movement_trail", "Lifetime", 2.0f);
            while (!trail_pts_.empty() && now_ - trail_pts_.front().time > life)
                trail_pts_.pop_front();
            Rgba mc = setting_color("movement_trail", "Color", Rgba{56, 189, 248, 255});
            bool chroma = setting_bool("movement_trail", "Chroma", false);
            for (size_t i = 1; i < trail_pts_.size(); ++i) {
                float frac = std::clamp(1.0f - static_cast<float>(now_ - trail_pts_[i].time) / std::max(0.1f, life), 0.05f, 1.0f);
                Rgba lc = chroma ? hsv_to_rgb({std::fmod(static_cast<float>(now_) * 0.25f + i * 0.03f, 1.0f), 0.85f, 1.0f}, mc.a) : mc;
                lc.a = static_cast<uint8_t>(static_cast<float>(lc.a) * frac);
                lines.push_back({trail_pts_[i - 1].x, trail_pts_[i - 1].y, trail_pts_[i - 1].z,
                                 trail_pts_[i].x, trail_pts_[i].y, trail_pts_[i].z, pack_abgr(lc), 2.0f});
            }
        }
        if (!lines.empty()) {
            abi::WorldLines wl{};
            wl.ticks = 2;
            wl.lines = std::move(lines);
            (void)perlin::api::world_lines(wl);
            had_world_lines = true;
        } else if (had_world_lines) {
            abi::WorldLines wl{};
            wl.ticks = 0;
            (void)perlin::api::world_lines(wl);
            had_world_lines = false;
        }
    }
    // 6. SmoothHotbar -> HotbarSelectionOverride
    {
        static bool was_smooth = false;
        const bool on = is_enabled("smooth_hotbar");
        if (on) {
            abi::HotbarSelectionData hs{};
            hs.enabled = true;
            hs.slotPos = smooth_slot_;
            hs.ticks = 2;
            if (perlin::api::hotbar_selection_override(hs))
                smooth_hotbar_native_ = true;
            was_smooth = true;
        } else if (was_smooth) {
            abi::HotbarSelectionData hs{};
            hs.enabled = false;
            hs.ticks = 0;
            (void)perlin::api::hotbar_selection_override(hs);
            was_smooth = false;
            smooth_hotbar_native_ = false;
        }
    }
    // 7. Composited ViewModel (View Bobbing + Swing Animations + View Model + Block Hit)
    {
        static bool was_vm = false;
        const bool vb = is_enabled("view_bobbing");
        const bool sw = is_enabled("swing_animations");
        const bool flw = is_enabled("flow");
        const bool vm_on = is_enabled("view_model");
        const bool any = vb || sw || flw || vm_on;
        if (any) {
            abi::ViewModelData vm{};
            if (vb) {
                vm.fields.set(abi::ViewModelField::Bob);
                vm.bobStrength = setting_float("view_bobbing", "Bob Strength", 0.0f);
            }
            if (sw || flw) {
                vm.fields.set(abi::ViewModelField::SwingSpeed);
                float spd = sw ? setting_float("swing_animations", "Swing Speed", 1.0f) : 1.0f;
                if (flw)
                    spd *= setting_float("flow", "Swing Speed", 1.1f);
                vm.swingSpeed = spd;
            }
            if (vm_on) {
                vm.fields.set(abi::ViewModelField::Scale);
                vm.fields.set(abi::ViewModelField::LeftHanded);
                vm.fields.set(abi::ViewModelField::Item);
                vm.leftHanded = setting_bool("view_model", "Left Hand", false);
                vm.scale = setting_float("view_model", "Scale", 1.0f);
                vm.itemX = setting_float("view_model", "Position X", 0.0f);
                vm.itemY = setting_float("view_model", "Position Y", 0.0f);
                vm.itemZ = setting_float("view_model", "Position Z", 0.0f);
                vm.itemRotX = setting_float("view_model", "Rotation X", 0.0f);
                vm.itemRotY = setting_float("view_model", "Rotation Y", 0.0f);
                vm.itemRotZ = setting_float("view_model", "Rotation Z", 0.0f);
                vm.itemScale = vm.scale;
            }
            vm.ticks = 2;
            (void)perlin::api::view_model(vm);
            was_vm = true;
        } else if (was_vm) {
            abi::ViewModelData vm{};
            vm.fields.set(abi::ViewModelField::Bob);
            vm.fields.set(abi::ViewModelField::SwingSpeed);
            vm.fields.set(abi::ViewModelField::Scale);
            vm.fields.set(abi::ViewModelField::LeftHanded);
            vm.fields.set(abi::ViewModelField::Item);
            vm.ticks = 0;
            (void)perlin::api::view_model(vm);
            was_vm = false;
        }
    }
    // 8. Color Saturation + Fullbright Gamma + Menu Blur -> PostEffect
    apply_post_effects();
}

void PerlexPlugin::draw_hurt_color_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || !is_enabled("hurt_color") || !setting_bool("hurt_color", "Screen Flash", false))
        return;
    double age = now_ - hurt_flash_time_;
    if (age < 0.0 || age > 0.35)
        return;
    float fade = 1.0f - static_cast<float>(age / 0.35);
    Rgba col = setting_color("hurt_color", "Color", Rgba{255, 40, 40, 90});
    col.a = static_cast<uint8_t>(static_cast<float>(col.a) * fade);
    g.rect(0.0f, 0.0f, static_cast<float>(g.width()), static_cast<float>(g.height()), col);
}

void PerlexPlugin::update_snowfall(float dt) {
    if (snowfall_native_ || !is_enabled("env_changer") || !setting_bool("env_changer", "Snowfall", false)) {
        snow_.clear();
        return;
    }
    int target = std::clamp(static_cast<int>(setting_float("env_changer", "Snowfall Intensity", 0.5f) * 160.0f), 10, 250);
    static uint32_t rng = 0x12345678u;
    auto next_f = [&]() -> float {
        rng = rng * 1664525u + 1013904223u;
        return static_cast<float>(rng & 0xFFFFu) / 65535.0f;
    };
    float w = static_cast<float>(std::max(last_w_, 320));
    float h = static_cast<float>(std::max(last_h_, 180));
    while (static_cast<int>(snow_.size()) < target) {
        snow_.push_back({next_f() * w, next_f() * h, 30.0f + next_f() * 65.0f, 1.5f + next_f() * 2.0f});
    }
    if (static_cast<int>(snow_.size()) > target)
        snow_.resize(static_cast<size_t>(target));
    for (auto& f : snow_) {
        f.y += f.speed * dt;
        if (f.y > h) {
            f.y = -4.0f;
            f.x = next_f() * w;
        }
    }
}

void PerlexPlugin::draw_snowfall_hud(ui::Canvas& g) {
    if (snowfall_native_ || !in_game_hud_allowed() || !is_enabled("env_changer") || !setting_bool("env_changer", "Snowfall", false))
        return;
    for (const auto& f : snow_)
        g.rect(f.x, f.y, f.size, f.size, Rgba(240, 248, 255, 190));
}

void PerlexPlugin::draw_smooth_hotbar_hud(ui::Canvas& g) {
    if (!in_game_hud_allowed() || smooth_hotbar_native_)
        return;
    const auto* m = find_module("smooth_hotbar");
    if (!m || !m->enabled)
        return;
    float gw = static_cast<float>(g.width());
    float gh = static_cast<float>(g.height());
    float bar_w = 182.0f;
    float sx = (gw - bar_w) * 0.5f + smooth_slot_ * 20.0f;
    g.border(sx, gh - 22.0f, 22.0f, 22.0f, pal::accent, 1.5f);
}

void PerlexPlugin::update_discord_rpc() {
    const auto* m = find_module("discord_rpc");
    if (!m || !m->enabled) {
        abi::DiscordPresenceData off{};
        off.enabled = false;
        (void)perlin::api::discord_presence_set(off);
        return;
    }
    abi::DiscordPresenceData d{};
    d.enabled = true;
    d.appId = "1585999940516057098";
    d.largeImage = "perlex_logo_512";
    d.largeText = "Perlex Client";
    d.smallImage = "perlin_icon_512";
    d.smallText = "Perlin";
    d.button1Label = "GitHub";
    d.button1Url = "https://github.com/jash1an/perlex";
    d.button2Label = "Discord";
    d.button2Url = "https://discord.gg/47EKsvCDuH";
    d.ticks = 120;
    std::string addr = server_addr_;
    std::string lower_addr;
    lower_addr.reserve(addr.size());
    for (unsigned char c : addr)
        lower_addr.push_back(static_cast<char>(std::tolower(c)));

    d.details = !addr.empty() ? "Playing Multiplayer" : (net_connected_ ? "Playing Singleplayer" : "Ready to play");

    if (!setting_bool("discord_rpc", "Show Second Line", true)) {
        d.state.clear();
    } else if (setting_choice("discord_rpc", "Second Line Mode", 0) == 1) {
        d.state = setting_text("discord_rpc", "Custom Text", "Playing with Perlex");
    } else if (!addr.empty() && setting_bool("discord_rpc", "Show IP", true)) {
        if (lower_addr.find("hive") != std::string::npos) {
            d.state = "Hive Network";
            d.smallText = "Hive Games";
        } else if (lower_addr.find("cubecraft") != std::string::npos) {
            d.state = "Cubecraft Network";
        } else if (lower_addr.find("zeqa") != std::string::npos) {
            d.state = "Zeqa Network";
        } else {
            d.state = "Playing " + addr;
        }
    } else {
        d.state = net_connected_ ? "In World" : "In Menus";
    }
    (void)perlin::api::discord_presence_set(d);
}

void PerlexPlugin::check_for_updates() {
    if (update_checking_)
        return;
    update_checking_ = true;
    update_status_ = "Checking...";
    perlin::net::Request req;
    req.method = "GET";
    req.url = "https://api.github.com/repos/jash1an/perlex/releases/latest";
    req.headers.push_back({"User-Agent", "Perlex/0.2.6"});
    req.headers.push_back({"Accept", "application/vnd.github+json"});
    auto r = perlin::net::send(req, [this](const perlin::net::Response& resp) {
        update_checking_ = false;
        if (resp.status != 200 || resp.body.empty()) {
            update_status_ = "Check failed";
            return;
        }
        std::string body(resp.body.begin(), resp.body.end());
        auto extract = [&](std::string_view key) -> std::string {
            std::string pat = "\"" + std::string(key) + "\"";
            size_t p = body.find(pat);
            if (p == std::string::npos) return {};
            p = body.find(':', p + pat.size());
            if (p == std::string::npos) return {};
            p = body.find('"', p + 1);
            if (p == std::string::npos) return {};
            size_t q = body.find('"', p + 1);
            if (q == std::string::npos) return {};
            return body.substr(p + 1, q - p - 1);
        };
        std::string tag = extract("tag_name");
        if (tag.empty()) {
            update_status_ = "Up to date";
            return;
        }
        std::string url = extract("html_url");
        if (!url.empty())
            update_url_ = url;
        auto parse_ver = [](std::string_view s) {
            if (!s.empty() && (s[0] == 'v' || s[0] == 'V'))
                s.remove_prefix(1);
            int parts[3] = {0, 0, 0};
            int idx = 0;
            for (char c : s) {
                if (c >= '0' && c <= '9') {
                    if (idx < 3) parts[idx] = parts[idx] * 10 + (c - '0');
                } else if (c == '.') {
                    if (++idx >= 3) break;
                } else {
                    break;
                }
            }
            return std::tuple<int, int, int>{parts[0], parts[1], parts[2]};
        };
        const auto cur = parse_ver("0.2.6");
        const auto latest = parse_ver(tag);
        if (latest > cur) {
            update_available_ = true;
            update_version_ = tag;
            update_status_ = "Update " + tag + " available";
            push_toast("Update " + tag + " available!");
        } else {
            update_available_ = false;
            update_status_ = "Up to date (0.2.6)";
        }
    });
    if (!r) {
        update_checking_ = false;
        update_status_ = "Network unavailable";
    }
}

void PerlexPlugin::save_config() {
    std::string out;
    out.reserve(4096);
    out += "config_ver=4\n";
    out += std::format("last_mode={}\n", (page_ == Page::Sculpt) ? "sculpt" : "cards");
    out += std::format("menu_bind_key={}\n", menu_bind_key_);
    out += std::format("ui_scale={:.3f}\n", ui_scale_);
    out += std::format("clock_offset={}\n", clock_offset_min_);
    for (const auto& fp : theme_cfg_.assets.imported_fonts)
        out += std::format("imported_font={}\n", fp);
    for (const auto& m : modules_) {
        out += std::format("mod.{}.state={},{},{},{},{:.1f},{:.1f},{:.3f}\n",
                           m.id, m.enabled ? 1 : 0, m.favorite ? 1 : 0,
                           m.bind_key, m.hold_mode ? 1 : 0,
                           m.hud.x, m.hud.y, m.hud.scale);
        for (const auto& s : m.settings) {
            if (s.kind == SettingKind::Bool)
                out += std::format("set.{}.{}=b:{}\n", m.id, s.name, s.bval ? 1 : 0);
            else if (s.kind == SettingKind::Float)
                out += std::format("set.{}.{}=f:{:.4f}\n", m.id, s.name, s.fval);
            else if (s.kind == SettingKind::Choice)
                out += std::format("set.{}.{}=c:{}\n", m.id, s.name, s.choice_idx);
            else if (s.kind == SettingKind::Text)
                out += std::format("set.{}.{}=t:{}\n", m.id, s.name, s.sval);
            else if (s.kind == SettingKind::Color)
                out += std::format("set.{}.{}=k:{},{},{},{}\n", m.id, s.name,
                                   s.color_val.r, s.color_val.g, s.color_val.b, s.color_val.a);
        }
    }
    std::vector<uint8_t> bytes(out.begin(), out.end());
    (void)perlin::api::storage_write("perlex_config.ini", std::move(bytes));
    std::string tj = theme_cfg_.to_json();
    std::vector<uint8_t> tbytes(tj.begin(), tj.end());
    (void)perlin::api::storage_write("perlex_theme.json", std::move(tbytes));
}

void PerlexPlugin::load_config() {
    if (auto tres = perlin::api::storage_read("perlex_theme.json"); tres && !tres->value.empty()) {
        std::string tj(tres->value.begin(), tres->value.end());
        if (theme_cfg_.from_json(tj) && !theme_cfg_.behavior.gui_key.empty())
            menu_bind_key_ = theme_cfg_.behavior.gui_key;
    }
    auto res = perlin::api::storage_read("perlex_config.ini");
    if (!res || res->value.empty()) {
        theme_cfg_.behavior.gui_key = menu_bind_key_;
        theme_cfg_.apply_to_palette();
        scan_custom_assets();
        return;
    }
    std::vector<std::string> pending_fonts = theme_cfg_.assets.imported_fonts;
    std::string data(res->value.begin(), res->value.end());
    size_t pos = 0;
    int cfg_ver = 1;
    while (pos < data.size()) {
        size_t nl = data.find('\n', pos);
        if (nl == std::string::npos) nl = data.size();
        std::string_view line(data.data() + pos, nl - pos);
        pos = nl + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string_view k = line.substr(0, eq);
        std::string_view v = line.substr(eq + 1);
        if (k == "config_ver") cfg_ver = std::atoi(std::string(v).c_str());
        else if (k == "last_mode") page_ = (v == "sculpt") ? Page::Sculpt : Page::Cards;
        else if (k == "menu_bind_key" && !v.empty()) {
            menu_bind_key_ = std::string(v);
            theme_cfg_.behavior.gui_key = menu_bind_key_;
        } else if (k == "imported_font" && !v.empty()) {
            std::string sv(v);
            if (std::find(pending_fonts.begin(), pending_fonts.end(), sv) == pending_fonts.end())
                pending_fonts.push_back(sv);
        }
        else if (k == "ui_scale") ui_scale_ = std::clamp(std::strtof(std::string(v).c_str(), nullptr), 0.7f, 1.3f);
        else if (k == "clock_offset") clock_offset_min_ = std::atoi(std::string(v).c_str());
        else if (k.starts_with("mod.") && k.ends_with(".state")) {
            std::string_view id = k.substr(4, k.size() - 10);
            if (auto* m = find_module_mut(id)) {
                std::vector<std::string_view> parts;
                size_t p0 = 0;
                while (p0 <= v.size()) {
                    size_t comma = v.find(',', p0);
                    if (comma == std::string_view::npos) comma = v.size();
                    parts.push_back(v.substr(p0, comma - p0));
                    if (comma == v.size()) break;
                    p0 = comma + 1;
                }
                if (parts.size() >= 7) {
                    m->enabled = (parts[0] == "1");
                    m->favorite = (parts[1] == "1");
                    m->bind_key = std::string(parts[2]);
                    m->hold_mode = (parts[3] == "1");
                    m->hud.x = std::strtof(std::string(parts[4]).c_str(), nullptr);
                    m->hud.y = std::strtof(std::string(parts[5]).c_str(), nullptr);
                    m->hud.scale = std::clamp(std::strtof(std::string(parts[6]).c_str(), nullptr), 0.5f, 2.5f);
                }
            }
        } else if (k.starts_with("set.")) {
            std::string_view rest = k.substr(4);
            size_t dot = rest.find('.');
            if (dot == std::string::npos) continue;
            std::string_view id = rest.substr(0, dot);
            std::string_view sname = rest.substr(dot + 1);
            if (auto* m = find_module_mut(id)) {
                for (auto& s : m->settings) {
                    if (s.name != sname) continue;
                    if (v.starts_with("b:") && s.kind == SettingKind::Bool)
                        s.bval = (v.substr(2) == "1");
                    else if (v.starts_with("f:") && s.kind == SettingKind::Float)
                        s.fval = std::clamp(std::strtof(std::string(v.substr(2)).c_str(), nullptr), s.fmin, s.fmax);
                    else if (v.starts_with("c:") && s.kind == SettingKind::Choice && !s.choices.empty())
                        s.choice_idx = std::clamp(std::atoi(std::string(v.substr(2)).c_str()), 0, static_cast<int>(s.choices.size()) - 1);
                    else if (v.starts_with("t:") && s.kind == SettingKind::Text)
                        s.sval = std::string(v.substr(2));
                    else if (v.starts_with("k:") && s.kind == SettingKind::Color) {
                        int r = 255, g = 255, b = 255, a = 255;
                        if (std::sscanf(std::string(v.substr(2)).c_str(), "%d,%d,%d,%d", &r, &g, &b, &a) == 4)
                            s.color_val = Rgba(static_cast<uint8_t>(std::clamp(r, 0, 255)),
                                               static_cast<uint8_t>(std::clamp(g, 0, 255)),
                                               static_cast<uint8_t>(std::clamp(b, 0, 255)),
                                               static_cast<uint8_t>(std::clamp(a, 0, 255)));
                    }
                }
            }
        }
    }
    // Do not auto-assign a default Freelook keybind that hijacks keys while disabled.
    (void)cfg_ver;
    theme_cfg_.behavior.gui_key = menu_bind_key_;
    theme_cfg_.apply_to_palette();
    for (const auto& fp : pending_fonts)
        (void)import_ttf_font_from_storage(fp);
    scan_custom_assets();
    if (!theme_cfg_.assets.background_image.empty())
        (void)load_custom_bg_texture(theme_cfg_.assets.background_image);
}

Rgba* PerlexPlugin::active_theme_token_ptr() {
    switch (theme_token_idx_) {
        case 0: return &theme_cfg_.palette.bg;
        case 1: return &theme_cfg_.palette.surface;
        case 2: return &theme_cfg_.palette.card;
        case 3: return &theme_cfg_.palette.border;
        case 4: return &theme_cfg_.palette.accent;
        case 5: return &theme_cfg_.palette.text;
        case 6: return &theme_cfg_.palette.muted;
        case 7: return &theme_cfg_.palette.border_active;
        case 8: return &theme_cfg_.palette.border_fade_end;
        case 9: return &theme_cfg_.palette.toggle_on;
        case 10: return &theme_cfg_.palette.toggle_on_dot;
        case 11: return &theme_cfg_.palette.grid;
        default: return &theme_cfg_.palette.accent;
    }
}

void PerlexPlugin::scan_custom_assets() {
    custom_bg_files_.clear();
    custom_font_files_.clear();
    auto add_font_path = [&](const std::string& p) {
        if (std::find(custom_font_files_.begin(), custom_font_files_.end(), p) == custom_font_files_.end())
            custom_font_files_.push_back(p);
    };
    if (auto lst = perlin::api::storage_list("")) {
        for (const auto& nm : lst->names) {
            if (contains_ci(nm, ".rgba") || contains_ci(nm, ".png"))
                custom_bg_files_.push_back(nm);
            else if (contains_ci(nm, ".ttf") || contains_ci(nm, ".otf"))
                add_font_path(nm);
        }
    }
    if (auto flst = perlin::api::storage_list("fonts")) {
        for (const auto& nm : flst->names) {
            if (contains_ci(nm, ".ttf") || contains_ci(nm, ".otf")) {
                std::string p = nm.starts_with("fonts/") ? nm : ("fonts/" + nm);
                add_font_path(p);
            }
        }
    }
    if (auto rlist = perlin::api::resource_layer_list()) {
        for (size_t i = 0; i < rlist->layers.size(); ++i) {
            uint32_t idx = static_cast<uint32_t>(i);
            if (auto rf = perlin::api::resource_layer_files(rlist->generation, idx, "textures/perlex", ".png")) {
                for (const auto& f : rf->files)
                    custom_bg_files_.push_back(f);
            }
            for (const char* prefix : {"font", "fonts"}) {
                for (const char* ext : {".ttf", ".otf"}) {
                    if (auto ff = perlin::api::resource_layer_files(rlist->generation, idx, prefix, ext)) {
                        for (const auto& f : ff->files)
                            add_font_path(f);
                    }
                }
            }
        }
    }
}

static std::string font_display_name_from_path(std::string_view path) {
    auto slash = path.find_last_of('/');
    std::string_view base = (slash == std::string_view::npos) ? path : path.substr(slash + 1);
    auto dot = base.find_last_of('.');
    if (dot != std::string_view::npos && dot > 0)
        base = base.substr(0, dot);
    return std::string(base);
}

bool PerlexPlugin::import_ttf_font_from_storage(std::string_view path) {
    if (path.empty())
        return false;
    std::string spath(path);
    std::vector<uint8_t> bytes;
    if (auto res = perlin::api::storage_read(spath); res && !res->value.empty()) {
        bytes = res->value;
    } else if (!spath.starts_with("fonts/")) {
        if (auto res2 = perlin::api::storage_read("fonts/" + spath); res2 && !res2->value.empty()) {
            spath = "fonts/" + spath;
            bytes = res2->value;
        }
    }
    if (bytes.empty()) {
        if (auto rlist = perlin::api::resource_layer_list()) {
            for (size_t i = 0; i < rlist->layers.size(); ++i) {
                if (auto rr = perlin::api::resource_layer_read(rlist->generation, static_cast<uint32_t>(i), spath); rr && !rr->data.empty()) {
                    bytes = rr->data;
                    break;
                }
            }
        }
    }
    if (bytes.empty())
        return false;
    std::string dname = font_display_name_from_path(spath);
    CustomFontAtlas atlas;
    if (!bake_ttf_font(dname, spath, bytes, atlas))
        return false;
    bool replaced = false;
    for (auto& existing : baked_fonts_) {
        if (existing.name == dname || existing.source_path == spath) {
            existing = std::move(atlas);
            replaced = true;
            break;
        }
    }
    if (!replaced)
        baked_fonts_.push_back(std::move(atlas));
    if (std::find(custom_font_files_.begin(), custom_font_files_.end(), spath) == custom_font_files_.end())
        custom_font_files_.push_back(spath);
    if (std::find(theme_cfg_.assets.imported_fonts.begin(), theme_cfg_.assets.imported_fonts.end(), spath) ==
        theme_cfg_.assets.imported_fonts.end()) {
        theme_cfg_.assets.imported_fonts.push_back(spath);
    }
    // Also expose in every module's "Font" setting choices so it can be picked cleanly
    for (auto& m : modules_) {
        for (auto& s : m.settings) {
            if (s.kind == SettingKind::Choice && s.name == "Font") {
                if (std::find(s.choices.begin(), s.choices.end(), dname) == s.choices.end())
                    s.choices.push_back(dname);
            }
        }
    }
    return true;
}

int PerlexPlugin::resolve_font_id(std::string_view font_name) const {
    if (font_name == "AdwaitaMono") return 1;
    if (font_name == "JetBrainsMono") return 2;
    if (font_name == "Minecraft") return 3;
    if (font_name == "AdwaitaSans" || font_name == "AdwaitaSans (Default)" || font_name.empty()) return 0;
    for (size_t i = 0; i < baked_fonts_.size(); ++i) {
        if (baked_fonts_[i].name == font_name || baked_fonts_[i].source_path == font_name)
            return 100 + static_cast<int>(i);
    }
    return 0;
}

int PerlexPlugin::active_menu_font_id() const {
    return resolve_font_id(theme_cfg_.style.menu_font_name);
}

int PerlexPlugin::module_font_id(std::string_view mod_id) const {
    if (const auto* m = find_module(mod_id)) {
        for (const auto& s : m->settings) {
            if (s.kind == SettingKind::Choice && s.name == "Font" && !s.choices.empty()) {
                int idx = std::clamp(s.choice_idx, 0, static_cast<int>(s.choices.size()) - 1);
                return resolve_font_id(s.choices[idx]);
            }
        }
    }
    return 0;
}

std::vector<std::string> PerlexPlugin::available_font_names() const {
    std::vector<std::string> out{"AdwaitaSans", "AdwaitaMono", "JetBrainsMono", "Minecraft"};
    for (const auto& bf : baked_fonts_) {
        if (std::find(out.begin(), out.end(), bf.name) == out.end())
            out.push_back(bf.name);
    }
    return out;
}

bool PerlexPlugin::load_custom_bg_texture(std::string_view path) {
    if (path.empty()) {
        custom_bg_tex_.reset();
        loaded_bg_path_.clear();
        return false;
    }
    auto res = perlin::api::storage_read(std::string(path));
    if (!res || res->value.size() < 12)
        return false;
    const auto& d = res->value;
    // Supports raw RGBA8 with 8-byte header [uint32 width, uint32 height]
    uint32_t w = static_cast<uint32_t>(d[0]) | (static_cast<uint32_t>(d[1]) << 8) |
                 (static_cast<uint32_t>(d[2]) << 16) | (static_cast<uint32_t>(d[3]) << 24);
    uint32_t h = static_cast<uint32_t>(d[4]) | (static_cast<uint32_t>(d[5]) << 8) |
                 (static_cast<uint32_t>(d[6]) << 16) | (static_cast<uint32_t>(d[7]) << 24);
    if (w > 0 && h > 0 && w <= 2048 && h <= 2048 && d.size() == 8 + static_cast<size_t>(w) * h * 4) {
        std::vector<uint8_t> rgba(d.begin() + 8, d.end());
        if (auto tex = gfx::Texture::create(static_cast<int>(w), static_cast<int>(h), rgba, gfx::Filter::Linear)) {
            custom_bg_tex_ = std::move(*tex);
            loaded_bg_path_ = std::string(path);
            return true;
        }
    }
    return false;
}

namespace {
uint32_t png_crc32(const uint8_t* data, size_t len) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        c ^= data[i];
        for (int k = 0; k < 8; ++k)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
    }
    return c ^ 0xFFFFFFFFu;
}

void png_be32(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(v & 0xFF));
}

void png_chunk(std::vector<uint8_t>& out, const char type[4], const uint8_t* data, size_t len) {
    png_be32(out, static_cast<uint32_t>(len));
    const size_t crc_start = out.size();
    out.insert(out.end(), type, type + 4);
    if (len > 0)
        out.insert(out.end(), data, data + len);
    png_be32(out, png_crc32(out.data() + crc_start, out.size() - crc_start));
}

std::vector<uint8_t> downsample_rgba_to_64(int& w, int& h, const std::vector<uint8_t>& src) {
    if (w == 64 && (h == 64 || h == 32))
        return src;
    const int dw = 64;
    const int dh = (w >= h * 2) ? 32 : 64;
    std::vector<uint8_t> dst(static_cast<size_t>(dw) * dh * 4, 0);
    for (int y = 0; y < dh; ++y) {
        const int sy = std::min(h - 1, (y * h) / dh);
        for (int x = 0; x < dw; ++x) {
            const int sx = std::min(w - 1, (x * w) / dw);
            const size_t si = (static_cast<size_t>(sy) * w + sx) * 4;
            const size_t di = (static_cast<size_t>(y) * dw + x) * 4;
            dst[di + 0] = src[si + 0];
            dst[di + 1] = src[si + 1];
            dst[di + 2] = src[si + 2];
            dst[di + 3] = src[si + 3];
        }
    }
    w = dw;
    h = dh;
    return dst;
}

std::vector<uint8_t> encode_png_rgba(int w, int h, const std::vector<uint8_t>& rgba) {
    if (w <= 0 || h <= 0 || rgba.size() < static_cast<size_t>(w) * static_cast<size_t>(h) * 4)
        return {};
    const size_t stride = static_cast<size_t>(w) * 4;
    std::vector<uint8_t> raw;
    raw.reserve(static_cast<size_t>(h) * (1 + stride));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0); // filter: None
        const auto* row = rgba.data() + static_cast<size_t>(y) * stride;
        raw.insert(raw.end(), row, row + stride);
    }

    // Wrap raw scanlines in uncompressed zlib stored deflate blocks
    std::vector<uint8_t> zlib;
    zlib.reserve(raw.size() + (raw.size() / 65535 + 1) * 5 + 6);
    zlib.push_back(0x78);
    zlib.push_back(0x01);
    size_t pos = 0;
    while (pos < raw.size()) {
        const size_t n = std::min<size_t>(65535, raw.size() - pos);
        const bool last = (pos + n == raw.size());
        zlib.push_back(last ? 0x01 : 0x00);
        zlib.push_back(static_cast<uint8_t>(n & 0xFF));
        zlib.push_back(static_cast<uint8_t>((n >> 8) & 0xFF));
        const uint16_t nlen = static_cast<uint16_t>(~n);
        zlib.push_back(static_cast<uint8_t>(nlen & 0xFF));
        zlib.push_back(static_cast<uint8_t>((nlen >> 8) & 0xFF));
        zlib.insert(zlib.end(), raw.begin() + static_cast<ptrdiff_t>(pos),
                    raw.begin() + static_cast<ptrdiff_t>(pos + n));
        pos += n;
    }
    uint32_t s1 = 1, s2 = 0;
    for (uint8_t b : raw) {
        s1 = (s1 + b) % 65521u;
        s2 = (s2 + s1) % 65521u;
    }
    png_be32(zlib, (s2 << 16) | s1);

    std::vector<uint8_t> out;
    out.reserve(zlib.size() + 64);
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    out.insert(out.end(), sig, sig + 8);
    std::vector<uint8_t> ihdr;
    png_be32(ihdr, static_cast<uint32_t>(w));
    png_be32(ihdr, static_cast<uint32_t>(h));
    ihdr.push_back(8); // bit depth
    ihdr.push_back(6); // RGBA
    ihdr.push_back(0); // compression
    ihdr.push_back(0); // filter
    ihdr.push_back(0); // interlace
    png_chunk(out, "IHDR", ihdr.data(), ihdr.size());
    png_chunk(out, "IDAT", zlib.data(), zlib.size());
    png_chunk(out, "IEND", nullptr, 0);
    return out;
}
} // namespace

void PerlexPlugin::clear_stolen_skin() {
    abi::SkinOverrideData d{};
    d.player = "";
    d.slim = false;
    (void)perlin::api::skin_override(d);
    skin_stolen_ = false;
    stolen_skin_name_.clear();
    push_toast("Skin restored");
}

void PerlexPlugin::steal_skin(std::string_view target_name, uint64_t entity_id_override) {
    const bool notify = setting_bool("skin_stealer", "Notifications", true);
    auto ss_toast = [&](std::string msg) {
        if (notify) push_toast(std::move(msg));
    };

    std::string needle = std::string(target_name);
    std::string direct_uuid;
    std::string direct_label;
    if (needle.empty()) {
        // Always refresh nearby entities on demand so Steal Key never relies on a stale/empty cache.
        game::EntityQuery eq{};
        eq.radius = 32.0;
        if (auto ents = game::entities(eq))
            nearby_ents_ = std::move(*ents);

        if (entity_id_override != 0) {
            for (const auto& ent : nearby_ents_) {
                if (ent.runtimeId == entity_id_override) {
                    direct_uuid = ent.uuid;
                    direct_label = !ent.name.empty() ? ent.name : ent.nameTag;
                    needle = direct_label;
                    break;
                }
            }
        }
        // Fallback: if game::aim() missed (e.g. beyond reach), pick closest player in crosshair cone.
        if (direct_uuid.empty() && needle.empty()) {
            if (auto lp = game::player()) {
                const double yaw_r = static_cast<double>(lp->yaw) * 0.017453292519943295;
                const double pitch_r = static_cast<double>(lp->pitch) * 0.017453292519943295;
                const double cp = std::cos(pitch_r);
                const double fx = -std::sin(yaw_r) * cp;
                const double fy = -std::sin(pitch_r);
                const double fz = std::cos(yaw_r) * cp;
                double best_score = 0.94; // ~20 deg cone
                for (const auto& ent : nearby_ents_) {
                    if (ent.runtimeId == lp->runtimeId || ent.uuid.empty())
                        continue;
                    if (ent.type != "minecraft:player" && ent.type != "player")
                        continue;
                    const double dx = ent.x - lp->x;
                    const double dy = (ent.y + 1.0) - (lp->y + 1.62);
                    const double dz = ent.z - lp->z;
                    const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (dist < 0.25 || dist > 20.0) continue;
                    const double dot = (dx * fx + dy * fy + dz * fz) / dist;
                    if (dot > best_score) {
                        best_score = dot;
                        direct_uuid = ent.uuid;
                        direct_label = !ent.name.empty() ? ent.name : ent.nameTag;
                        needle = direct_label;
                    }
                }
            }
        }
    }
    if (needle.empty() && direct_uuid.empty())
        needle = setting_text("skin_stealer", "Target Player", "");

    auto players_res = game::players();
    if (!players_res && direct_uuid.empty()) {
        ss_toast("Skin Stealer: could not read player list");
        return;
    }

    std::string target_uuid = direct_uuid;
    std::string display_name = direct_label;
    if (players_res) {
        const abi::PlayerEntry* match = nullptr;
        auto eq_ci = [](std::string_view a, std::string_view b) {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i)
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                    return false;
            return true;
        };
        if (!direct_uuid.empty()) {
            for (const auto& p : *players_res) {
                if (p.uuid == direct_uuid) {
                    match = &p;
                    break;
                }
            }
        }
        if (!match && !needle.empty()) {
            for (const auto& p : *players_res) {
                if (eq_ci(p.name, needle)) {
                    match = &p;
                    break;
                }
            }
            if (!match) {
                for (const auto& p : *players_res) {
                    if (contains_ci(p.name, needle)) {
                        match = &p;
                        break;
                    }
                }
            }
        }
        if (match) {
            target_uuid = match->uuid;
            display_name = match->name;
        }
    }
    if (target_uuid.empty()) {
        ss_toast(needle.empty() ? "Look at a player + press Steal Key, or use /skin <player>"
                                : ("Skin Stealer: player not found: " + needle));
        return;
    }
    if (display_name.empty())
        display_name = needle.empty() ? "player" : needle;

    auto img = perlin::api::skin_image_get(target_uuid, "skin");
    if (!img) {
        if (img.error().status == abi::Status::UnknownOp)
            ss_toast("Skin Stealer needs Perlin API rev 26+");
        else
            ss_toast(std::format("Skin Stealer: fetch failed (err {})", static_cast<int>(img.error().status)));
        return;
    }
    if (img->width <= 0 || img->height <= 0 || img->rgba.empty()) {
        ss_toast("Skin Stealer: no skin image available");
        return;
    }

    int sw = img->width;
    int sh = img->height;
    auto rgba64 = downsample_rgba_to_64(sw, sh, img->rgba);
    auto png = encode_png_rgba(sw, sh, rgba64);
    if (png.empty()) {
        ss_toast("Skin Stealer: PNG encode failed");
        return;
    }

    bool slim = false;
    uint64_t det_actor = entity_id_override;
    if (det_actor == 0) {
        for (const auto& ent : nearby_ents_) {
            if ((!target_uuid.empty() && ent.uuid == target_uuid) ||
                ent.name == display_name || ent.nameTag == display_name) {
                det_actor = ent.runtimeId;
                break;
            }
        }
    }
    if (det_actor != 0) {
        if (auto det = perlin::api::skin_details_get(det_actor); det && det->found)
            slim = det->slim;
    }

    const bool do_apply = setting_bool("skin_stealer", "Apply to Self", true);
    const bool do_save = setting_bool("skin_stealer", "Save PNG", true);
    const bool do_copy = setting_bool("skin_stealer", "Copy Path", false);

    std::string actions;
    if (do_save) {
        std::string safe;
        safe.reserve(display_name.size());
        for (char c : display_name) {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')
                safe.push_back(c);
        }
        if (safe.empty()) safe = "player";
        const std::string rel_path = "skins/" + safe + ".png";
        (void)perlin::api::storage_write(rel_path, png);
        if (do_copy)
            (void)perlin::api::copy_to_clipboard(rel_path);
        actions += actions.empty() ? "saved" : ", saved";
    } else if (do_copy) {
        (void)perlin::api::copy_to_clipboard(display_name);
    }

    if (do_apply) {
        abi::SkinOverrideData ov{};
        ov.player = "";
        ov.slim = slim;
        ov.png = std::move(png);
        auto r = perlin::api::skin_override(ov);
        if (!r) {
            ss_toast(std::format("Skin Stealer: apply failed (err {})", static_cast<int>(r.error().status)));
            return;
        }
        skin_stolen_ = true;
        stolen_skin_name_ = display_name;
        actions = actions.empty() ? "applied" : ("applied, " + actions);
    }

    ss_toast("Stole skin from " + display_name + (actions.empty() ? "" : (" (" + actions + ")")));
}
} // namespace perlex
