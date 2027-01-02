#include "perlex_plugin.hpp"
#include "core/modules_registry.hpp"
#include "perlex_atlas.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <format>

namespace perlex {

void PerlexPlugin::registerCommands(Context& ctx) {
    ctx.command<"perlex">("Open the redesigned Perlex menu", [this] { open_menu(); });
    ctx.command<"modmenu">("Open the redesigned Perlex menu", [this] { open_menu(); });
    ctx.command<"perlex_hud">("Open Perlex in Sculpt mode", [this] {
        page_ = Page::Sculpt;
        open_menu();
    });
    ctx.command<"sw">("Toggle or reset Perlex Stopwatch", [this] {
        if ((!sw_running_ || setting_bool("stopwatch", "Allow Resetting While Running", false)) && sw_elapsed_ > 0.0) {
            sw_elapsed_ = 0.0;
            sw_running_ = false;
        } else {
            sw_running_ = !sw_running_;
        }
    });
    ctx.command<"wp">("Add a Perlex waypoint at current position", [this] {
        Rgba c = setting_color("waypoints", "Color", pal::accent_cyan);
        if (setting_bool("waypoints", "Randomize Waypoint Color", true)) {
            float h = std::fmod(static_cast<float>(waypoints_.size() * 0.6180339f + now_ * 0.13f), 1.0f);
            c = hsv_to_rgb({h, 0.8f, 1.0f}, 255);
        }
        waypoints_.push_back({std::format("WP {}", waypoints_.size() + 1), px_, py_, pz_, c});
        push_toast("Waypoint added");
    });
    ctx.command<"ss">("Take a screenshot with Perlex enhancer", [this] { trigger_screenshot(); });
    ctx.command<"qc">("Run Perlex quick command", [this] {
        if (is_enabled("quick_commands")) {
            std::string cmd = setting_text("quick_commands", "Command", "/hub");
            (void)act::say(cmd);
            push_toast(std::format("Quick Command: {}", cmd));
        }
    });
    ctx.command<"profile_save">("Save Perlex config profile to storage", [this] { save_profile(); });
    ctx.command<"profile_load">("Load Perlex config profile from storage", [this] { load_profile(); });
    ctx.command<"clearchat">("Clear local chat history", [this] {
        if (is_enabled("clear_chat")) {
            for (int i = 0; i < 20; ++i)
                (void)perlin::api::local_message(" ");
        }
    });
    ctx.command<"skin">("Steal another player's skin (/skin <name|clear>)", [this](std::string arg) {
        if (arg == "clear" || arg == "reset") {
            clear_stolen_skin();
            return;
        }
        steal_skin(arg);
    });
}

void PerlexPlugin::onEnable(Context& ctx) {
    ctx_ = &ctx;
    auto rgba = perlex_atlas::decode_rgba();
    if (auto tex = gfx::Texture::create(perlex_atlas::kWidth, perlex_atlas::kHeight, rgba, gfx::Filter::Linear)) {
        atlas_ = std::move(*tex);
        perlin::log::info("Perlex: created 512x512 gfx atlas");
    } else {
        perlin::log::error("Perlex: failed to create gfx atlas");
    }
    ctx.bind<"perlex.menu">("Open Perlex Menu", Key::P, [this](bool down) {
        if (!down)
            return;
        if (menu_open_)
            close_menu();
        else
            open_menu();
    });
    ctx.bind<"perlex.steal_skin">("Skin Stealer: Steal", Key::M, [this](bool down) {
        if (!down || menu_open_ || current_screen_ != abi::Screen::None)
            return;
        if (is_enabled("skin_stealer"))
            steal_skin("", aim_entity_id_);
    });

    ctx.hud<"fps">([this](ui::Canvas& g) { draw_batch1_text(g, "fps"); });
    ctx.hud<"cps">([this](ui::Canvas& g) { draw_batch1_text(g, "cps"); });
    ctx.hud<"ping">([this](ui::Canvas& g) { draw_batch1_text(g, "ping"); });
    ctx.hud<"coords">([this](ui::Canvas& g) { draw_batch1_text(g, "coords"); });
    ctx.hud<"speedometer">([this](ui::Canvas& g) { draw_speedometer_hud(g); });
    ctx.hud<"clock">([this](ui::Canvas& g) { draw_batch1_text(g, "clock"); });
    ctx.hud<"stopwatch">([this](ui::Canvas& g) { draw_batch1_text(g, "stopwatch"); });
    ctx.hud<"combo">([this](ui::Canvas& g) { draw_batch1_text(g, "combo"); });
    ctx.hud<"reach_display">([this](ui::Canvas& g) { draw_batch1_text(g, "reach_display"); });
    ctx.hud<"keystrokes">([this](ui::Canvas& g) { draw_keystrokes(g); });

    // Batch 2 HUDs
    ctx.hud<"direction">([this](ui::Canvas& g) { draw_direction_hud(g); });
    ctx.hud<"potion_effects">([this](ui::Canvas& g) { draw_potion_hud(g); });
    ctx.hud<"inventory_hud">([this](ui::Canvas& g) { draw_inventory_hud(g); });
    ctx.hud<"arrow_counter">([this](ui::Canvas& g) { draw_arrow_counter_hud(g); });
    ctx.hud<"jump_reset">([this](ui::Canvas& g) { draw_jump_reset_hud(g); });
    ctx.hud<"server_ip">([this](ui::Canvas& g) { draw_batch1_text(g, "server_ip"); });

    // Batch 3 HUDs & overlays
    ctx.hud<"crosshair">([this](ui::Canvas& g) { draw_crosshair_hud(g); });
    ctx.hud<"hitbox">([this](ui::Canvas& g) { draw_hitbox_hud(g); });
    ctx.hud<"toggle_sprint">([this](ui::Canvas& g) { draw_sprint_sneak_hud(g, "toggle_sprint", sprint_latched_); });
    ctx.hud<"toggle_sneak">([this](ui::Canvas& g) { draw_sprint_sneak_hud(g, "toggle_sneak", sneak_latched_); });
    ctx.hud<"waypoints">([this](ui::Canvas& g) { draw_waypoints_hud(g); });
    ctx.hud<"durability_alert">([this](ui::Canvas& g) { draw_durability_alert_hud(g); });

    // Batch 4 HUDs & overlays
    ctx.hud<"notifications">([this](ui::Canvas& g) { draw_notifications_hud(g); });
    ctx.hud<"env_changer">([this](ui::Canvas& g) { draw_snowfall_hud(g); });
    ctx.hud<"smooth_hotbar">([this](ui::Canvas& g) { draw_smooth_hotbar_hud(g); });
    ctx.hud<"hurt_color">([this](ui::Canvas& g) { draw_hurt_color_hud(g); });
    ctx.hud<"low_health">([this](ui::Canvas& g) { draw_low_health_hud(g); });
    ctx.hud<"cinematic_camera">([this](ui::Canvas& g) { draw_cinematic_bars_hud(g); });
    ctx.hud<"waila">([this](ui::Canvas& g) { draw_waila_hud(g); });
    ctx.hud<"break_progress">([this](ui::Canvas& g) { draw_break_progress_hud(g); });
    ctx.hud<"entity_counter">([this](ui::Canvas& g) { draw_batch1_text(g, "entity_counter"); });
    ctx.hud<"experience_info">([this](ui::Canvas& g) { draw_batch1_text(g, "experience_info"); });
    ctx.hud<"height_limit">([this](ui::Canvas& g) { draw_height_limit_hud(g); });
    ctx.hud<"saturation_hud">([this](ui::Canvas& g) { draw_saturation_hud(g); });
    ctx.hud<"totem_counter">([this](ui::Canvas& g) { draw_totem_counter_hud(g); });
    ctx.hud<"pot_counter">([this](ui::Canvas& g) { draw_batch1_text(g, "pot_counter"); });
    ctx.hud<"session_stats">([this](ui::Canvas& g) { draw_session_stats_hud(g); });
    ctx.hud<"tnt_timer">([this](ui::Canvas& g) { draw_tnt_timer_hud(g); });
    ctx.hud<"pack_display">([this](ui::Canvas& g) { draw_pack_display_hud(g); });
    ctx.hud<"subtitles">([this](ui::Canvas& g) { draw_subtitles_hud(g); });
    ctx.hud<"mouse_strokes">([this](ui::Canvas& g) { draw_mouse_strokes_hud(g); });
    ctx.hud<"hit_ping">([this](ui::Canvas& g) { draw_batch1_text(g, "hit_ping"); });
    ctx.hud<"opponent_reach">([this](ui::Canvas& g) { draw_batch1_text(g, "opponent_reach"); });
    ctx.hud<"item_tracker">([this](ui::Canvas& g) { draw_item_tracker_hud(g); });
    ctx.hud<"item_counter">([this](ui::Canvas& g) { draw_item_counter_hud(g); });
    ctx.hud<"armor_status">([this](ui::Canvas& g) { draw_armor_hud(g); });
    ctx.hud<"biome_display">([this](ui::Canvas& g) { draw_batch1_text(g, "biome_display"); });
    ctx.hud<"pitch_display">([this](ui::Canvas& g) { draw_pitch_display_hud(g); });
    ctx.hud<"target_hud">([this](ui::Canvas& g) { draw_target_hud(g); });
    ctx.hud<"fps_graph">([this](ui::Canvas& g) { draw_sparkline_hud(g, "fps_graph", fps_hist_, 165.0f, pal::status_yes); });
    ctx.hud<"cps_graph">([this](ui::Canvas& g) { draw_sparkline_hud(g, "cps_graph", cps_hist_, 25.0f, pal::accent_cyan); });
    ctx.hud<"health_bar">([this](ui::Canvas& g) { draw_bar_hud(g, "health_bar", health_, max_health_, pal::status_yes); });
    ctx.hud<"hunger_bar">([this](ui::Canvas& g) { draw_bar_hud(g, "hunger_bar", hunger_, 20.0f, Rgba{245, 158, 11, 255}); });
    ctx.hud<"chunk_borders">([this](ui::Canvas& g) { draw_chunk_borders_hud(g); });
    ctx.hud<"entity_culling">([this](ui::Canvas& g) { draw_entity_culling_hud(g); });
    ctx.hud<"spawn_sphere">([this](ui::Canvas& g) { draw_spawn_sphere_hud(g); });
    ctx.hud<"about_diag">([this](ui::Canvas& g) { draw_about_diag_hud(g); });

    (void)hooks::register_pack("assets/pack", true);
    (void)hooks::add_button(abi::ScreenButtonDef{
        .screen = abi::Screen::Pause,
        .id = "perlex.open",
        .label = "Perlex",
        .x = 8,
        .y = 8,
        .width = 76,
        .height = 20,
    });
    load_config();
    for (size_t i = 0; i < modules_.size(); ++i)
        sync_module_keybind(i);
    if (ctx_) {
        const perlin::Key sk = key_from_name(setting_text("skin_stealer", "Steal Key", "M"));
        if (sk != perlin::Key::None) {
            ctx_->bind("perlex.steal_skin", "Skin Stealer: Steal", sk, [this](bool down) {
                if (!down || menu_open_ || current_screen_ != abi::Screen::None)
                    return;
                if (is_enabled("skin_stealer"))
                    steal_skin("", aim_entity_id_);
            });
        }
    }
    scan_custom_assets();
    theme_cfg_.apply_to_palette();
    check_for_updates();
}

void PerlexPlugin::onDisable(Context&) {
    (void)hooks::remove_button("perlex.open");
    (void)gfx::clear("hud:perlex_text");
    (void)perlin::api::hud_element_set({abi::HudElement::Crosshair, true, 0.0f, 0.0f});
    (void)perlin::api::world_mesh_clear("perlex_outline");
    (void)perlin::api::world_mesh_clear("perlex_overlay");
    (void)perlin::api::world_mesh_clear("perlex_waypoints");
    abi::WorldLines wl{};
    wl.ticks = 0;
    (void)perlin::api::world_lines(wl);
    (void)perlin::api::item_physics_override(abi::ItemPhysicsData{});
    (void)perlin::api::post_effect(abi::PostEffectData{});
    if (sens_override_applied_ && !saved_mouse_sens_.empty()) {
        (void)perlin::api::option_set("mouseSensitivity", saved_mouse_sens_);
        sens_override_applied_ = false;
    }
    (void)perlin::api::view_model(abi::ViewModelData{});
    (void)perlin::api::camera_control(abi::CameraControlState{});
    (void)perlin::api::entity_render_override(abi::EntityOverride{});
    (void)perlin::api::glint_override(abi::GlintOverrideData{});
    if (skin_stolen_)
        clear_stolen_skin();
    if (nt_third_person_saved_) {
        if (!saved_third_person_nametag_.empty())
            (void)perlin::api::option_set("thirdPersonNametag", saved_third_person_nametag_);
        nt_third_person_saved_ = false;
    }
    if (gui_scale_applied_ && !saved_gui_scale_.empty()) {
        (void)perlin::api::option_set("guiScale", saved_gui_scale_);
        gui_scale_applied_ = false;
    }
}

void PerlexPlugin::onFrame(const abi::EventFrame& frame) {
    now_ += frame.dt;
    frame_dt_ = std::clamp(static_cast<float>(frame.dt), 0.001f, 0.05f);
    if (pending_open_menu_) {
        pending_open_menu_ = false;
        open_menu();
    }
    if (menu_open_ && escape_consumed_ && !esc_down_) {
        escape_consumed_ = false;
        (void)hooks::open_custom_screen("Perlex");
    }
    if (menu_open_ && !menu_closing_ && mouse_down_ && !drag_moved_ && !touch_long_press_fired_ &&
        touch_press_time_ >= 0.0 && (now_ - touch_press_time_) >= 0.55 &&
        page_ == Page::Cards && !ctx_menu_open_ && dragging_slider_ < 0 &&
        dragging_theme_slider_ < 0 && dragging_hud_ < 0 && dragging_rail_mod_ < 0 &&
        !dragging_rail_scroll_ && !ch_drawing_ && !glint_drawing_) {
        touch_long_press_fired_ = true;
        handle_right_click(drag_start_x_, drag_start_y_);
    }
    ++fps_accum_frames_;
    if (auto clk = perlin::api::clock()) {
        static int64_t last_fps_ms = 0;
        if (last_fps_ms == 0) {
            last_fps_ms = *clk;
            fps_accum_frames_ = 0;
        } else if (*clk - last_fps_ms >= 500) {
            const double elapsed_s = static_cast<double>(*clk - last_fps_ms) / 1000.0;
            if (elapsed_s > 0.05)
                fps_ = static_cast<float>(static_cast<double>(fps_accum_frames_) / elapsed_s);
            fps_accum_frames_ = 0;
            last_fps_ms = *clk;
        }
    } else if (frame.dt > 0.0001f) {
        fps_accum_dt_ += frame.dt;
        if (fps_accum_dt_ >= 0.5) {
            fps_ = static_cast<float>(static_cast<double>(fps_accum_frames_) / fps_accum_dt_);
            fps_accum_frames_ = 0;
            fps_accum_dt_ = 0.0;
        }
    }
    if (frame.dt > 0.0001f) {
        float ms = frame.dt * 1000.0f;
        frametime_ms_ = ms;
        int win = std::clamp(static_cast<int>(setting_float("fps", "Moving Average", 16.0f)), 0, 120);
        if (win <= 0) {
            frametime_samples_.clear();
            avg_frametime_ms_ = ms;
        } else {
            frametime_samples_.push_back(ms);
            while (static_cast<int>(frametime_samples_.size()) > win)
                frametime_samples_.pop_front();
            float sum = 0.0f;
            for (float v : frametime_samples_) sum += v;
            avg_frametime_ms_ = frametime_samples_.empty() ? ms : (sum / static_cast<float>(frametime_samples_.size()));
        }
    }
    if (sw_running_)
        sw_elapsed_ += frame.dt;
    if (pending_gg_time_ > 0.0 && now_ >= pending_gg_time_) {
        pending_gg_time_ = -1.0;
        if (is_enabled("auto_gg"))
            (void)act::say(setting_text("auto_gg", "Text", "GG"));
    }

    while (!lmb_clicks_.empty() && now_ - lmb_clicks_.front() > 1.0)
        lmb_clicks_.pop_front();
    while (!rmb_clicks_.empty() && now_ - rmb_clicks_.front() > 1.0)
        rmb_clicks_.pop_front();

    // Poll real action inputs every frame for AutoSprint, Toggle Sprint/Sneak, Null Movement, Keystrokes, Jump Reset
    const bool en_autosprint = is_enabled("autosprint");
    const bool en_toggle_sprint = is_enabled("toggle_sprint");
    const bool en_toggle_sneak = is_enabled("toggle_sneak");
    const bool en_null_move = is_enabled("null_movement");
    const bool en_keystrokes = is_enabled("keystrokes");
    const bool en_jump_reset = is_enabled("jump_reset");
    const bool en_session_stats = is_enabled("session_stats");
    if (!menu_open_ && current_screen_ == abi::Screen::None &&
        (en_autosprint || en_toggle_sprint || en_toggle_sneak ||
         en_null_move || en_keystrokes || en_jump_reset || en_session_stats)) {
        static const std::string kKeyFwd = "key.forward";
        static const std::string kKeyBack = "key.back";
        static const std::string kKeyLeft = "key.left";
        static const std::string kKeyRight = "key.right";
        static const std::string kKeyJump = "key.jump";
        auto poll_down = [](const std::string& act, bool fallback) {
            auto r = perlin::api::input_down(act);
            return r ? *r : fallback;
        };
        const bool nw = poll_down(kKeyFwd, key_w_);
        const bool ns = poll_down(kKeyBack, key_s_);
        const bool na = poll_down(kKeyLeft, key_a_);
        const bool nd = poll_down(kKeyRight, key_d_);
        // When move_input_set() is active, Perlin's input_down() returns the overridden
        // MoveCommand axes instead of physical key state. Only sync phys_* from input_down()
        // when no move override is active; otherwise onActionPressed owns phys_* and last_*.
        if (!was_move_override_) {
            if (nw && !phys_w_) last_vert_fwd_ = true;
            if (ns && !phys_s_) last_vert_fwd_ = false;
            if (na && !phys_a_) last_horiz_right_ = false;
            if (nd && !phys_d_) last_horiz_right_ = true;
            phys_w_ = nw;
            phys_s_ = ns;
            phys_a_ = na;
            phys_d_ = nd;
        }
        key_w_ = phys_w_;
        key_s_ = phys_s_;
        key_a_ = phys_a_;
        key_d_ = phys_d_;
        bool nj = poll_down(kKeyJump, key_space_);
        if (nj && !key_space_) {
            if (en_session_stats)
                ++session_jumps_;
            if (is_enabled("jump_reset") && (now_ - last_hurt_time_) <= 0.6) {
                float delta_ms = static_cast<float>((now_ - last_hurt_time_) * 1000.0);
                float dly = setting_float("jump_reset", "Delay (ms)", 50.0f);
                float win = setting_float("jump_reset", "Window (ms)", 150.0f);
                jump_reset_time_ = now_;
                jump_reset_delta_ms_ = delta_ms;
                jump_reset_grade_ = (delta_ms < dly) ? 1 : (delta_ms <= dly + win ? 2 : 3);
            }
        }
        key_space_ = nj;
    } else if (menu_open_ || current_screen_ != abi::Screen::None) {
        key_w_ = key_a_ = key_s_ = key_d_ = key_space_ = false;
        phys_w_ = phys_a_ = phys_s_ = phys_d_ = false;
    }

    // Composited InputOverride every frame (AutoSprint, Toggle Sprint/Sneak, Null Movement)
    if (!menu_open_ && current_screen_ == abi::Screen::None) {
        abi::InputOverrideState io{};
        bool send_io = false;
        if (is_enabled("autosprint") && key_w_ && !key_s_) {
            io.sprint = true;
            send_io = true;
        } else if (is_enabled("toggle_sprint") && sprint_latched_ &&
                   (player_on_ground_ || setting_bool("toggle_sprint", "Keep In Air", true))) {
            io.sprint = true;
            send_io = true;
        }
        if (is_enabled("toggle_sneak") && sneak_latched_) {
            io.sneak = true;
            send_io = true;
        }
        const bool null_h = en_null_move && setting_bool("null_movement", "Horizontal Nulling", true) && phys_a_ && phys_d_;
        const bool null_v = en_null_move && setting_bool("null_movement", "Vertical Nulling", false) && phys_w_ && phys_s_;
        if (null_h || null_v) {
            abi::MoveInput mi{};
            if (auto cur = perlin::api::move_input_get())
                mi = cur->input;
            mi.active = true;
            mi.strafe = null_h ? (last_horiz_right_ ? 1.0f : -1.0f)
                               : ((phys_d_ ? 1.0f : 0.0f) - (phys_a_ ? 1.0f : 0.0f));
            mi.forward = null_v ? (last_vert_fwd_ ? 1.0f : -1.0f)
                                : ((phys_w_ ? 1.0f : 0.0f) - (phys_s_ ? 1.0f : 0.0f));
            (void)perlin::api::move_input_set(mi, 6);
            was_move_override_ = true;
        } else if (was_move_override_) {
            abi::MoveInput clear_mi{};
            clear_mi.active = false;
            (void)perlin::api::move_input_set(clear_mi, 0);
            was_move_override_ = false;
        }
        if (send_io) {
            io.ticks = 3;
            (void)perlin::api::input_override(io);
            was_input_override_ = true;
        } else if (was_input_override_) {
            abi::InputOverrideState clear_io{};
            clear_io.ticks = 0;
            (void)perlin::api::input_override(clear_io);
            was_input_override_ = false;
        }
    } else if (was_input_override_ || was_move_override_) {
        if (was_input_override_) {
            abi::InputOverrideState clear_io{};
            clear_io.ticks = 0;
            (void)perlin::api::input_override(clear_io);
            was_input_override_ = false;
        }
        if (was_move_override_) {
            abi::MoveInput clear_mi{};
            clear_mi.active = false;
            (void)perlin::api::move_input_set(clear_mi, 0);
            was_move_override_ = false;
        }
    }

    // Keystrokes highlight animation smoothing
    if (is_enabled("keystrokes")) {
        float kspd = setting_float("keystrokes", "Highlight Speed", 12.0f);
        float kk = 1.0f - std::exp(-kspd * frame_dt_);
        const bool states[7] = {key_w_, key_a_, key_s_, key_d_, lmb_down_, rmb_down_, key_space_};
        for (int i = 0; i < 7; ++i)
            key_anim_[i] += ((states[i] ? 1.0f : 0.0f) - key_anim_[i]) * kk;
    }

    // Every-frame aim polling for zero-lag Crosshair, Block Outline, and Hitbox
    if (is_enabled("block_outline") || is_enabled("crosshair") || is_enabled("hitbox") || is_enabled("skin_stealer")) {
        aim_kind_ = abi::AimKind::None;
        has_aim_block_ = false;
        aim_entity_id_ = 0;
        crosshair_on_entity_ = false;
        if (auto a = game::aim()) {
            aim_kind_ = a->kind;
            if (a->kind == abi::AimKind::Block && a->block.hit) {
                has_aim_block_ = true;
                aim_bx_ = a->block.x;
                aim_by_ = a->block.y;
                aim_bz_ = a->block.z;
                aim_face_ = a->block.face;
                aim_block_name_ = a->block.block;
            } else if (a->kind == abi::AimKind::Entity && a->entity != 0) {
                aim_entity_id_ = a->entity;
                crosshair_on_entity_ = true;
            }
        }
    } else {
        aim_kind_ = abi::AimKind::None;
        has_aim_block_ = false;
        aim_entity_id_ = 0;
        crosshair_on_entity_ = false;
    }

    // Expire combo counter and reach display after their configured timers
    if (is_enabled("combo") && combo_count_ != 0 &&
        (now_ - last_attack_time_) >= setting_float("combo", "Reset (s)", 3.0f)) {
        combo_count_ = 0;
    }
    if (is_enabled("reach_display") && last_reach_ > 0.0f &&
        (now_ - last_reach_time_) >= setting_float("reach_display", "Hold (s)", 2.5f)) {
        last_reach_ = 0.0f;
    }

    // Poll hitbox every frame (smooth tracking), other entity modules at ~30 Hz
    const bool need_ents_fast = is_enabled("hitbox");
    const bool need_ents_slow = is_enabled("entity_counter") || is_enabled("tnt_timer") || is_enabled("opponent_reach") || is_enabled("skin_stealer");
    if ((need_ents_fast || need_ents_slow) &&
        (need_ents_fast || now_ - last_ent_poll_ >= 0.033 || now_ < last_ent_poll_)) {
        last_ent_poll_ = now_;
        game::EntityQuery eq{};
        eq.radius = 64.0;
        if (auto ents = game::entities(eq))
            nearby_ents_ = std::move(*ents);
        if (is_enabled("tnt_timer")) {
            std::vector<std::pair<uint64_t, double>> next_tnt;
            for (const auto& ent : nearby_ents_) {
                if (ent.type.find("tnt") == std::string::npos) continue;
                double found = now_;
                for (const auto& [tid, ts] : tnt_spawn_times_) {
                    if (tid == ent.runtimeId) { found = ts; break; }
                }
                next_tnt.push_back({ent.runtimeId, found});
            }
            tnt_spawn_times_ = std::move(next_tnt);
        }
    }
    // Poll active breaking progress when break_progress enabled
    if (is_enabled("break_progress")) {
        if (auto bp = perlin::api::break_progress()) {
            break_active_ = bp->active;
            break_frac_ = std::clamp(bp->progress, 0.0f, 1.0f);
        } else {
            break_active_ = false;
            break_frac_ = 0.0f;
        }
    }
    // Smooth Elytra Roll update
    if (is_enabled("elytra_roll")) {
        float target_roll = 0.0f;
        if (player_gliding_) {
            float str = setting_float("elytra_roll", "Roll Strength", 1.0f);
            float maxr = setting_float("elytra_roll", "Maximum Roll", 25.0f);
            bool inv = setting_bool("elytra_roll", "Invert Roll", false);
            float dyaw = yaw_ - prev_roll_yaw_;
            while (dyaw > 180.0f) dyaw -= 360.0f;
            while (dyaw < -180.0f) dyaw += 360.0f;
            float raw = std::clamp((dyaw / std::max(0.005f, frame_dt_)) * 0.12f * str, -maxr, maxr);
            target_roll = inv ? -raw : raw;
        }
        prev_roll_yaw_ = yaw_;
        float spd = player_gliding_ ? setting_float("elytra_roll", "Smoothness", 8.0f)
                                    : setting_float("elytra_roll", "Recovery", 6.0f);
        float k = 1.0f - std::exp(-spd * frame_dt_);
        cur_roll_ += (target_roll - cur_roll_) * k;
    } else {
        cur_roll_ = 0.0f;
    }
    // Eye Break 20-minute reminder
    if (is_enabled("eye_break")) {
        if (last_eye_break_ < 0.0) last_eye_break_ = now_;
        if (now_ - last_eye_break_ >= 1200.0) {
            last_eye_break_ = now_;
            push_toast("20-20-20: Look away 20ft for 20s!");
            (void)perlin::api::local_message("[Perlex Eye Break] Look at something 20 feet away for 20 seconds.");
        }
    } else {
        last_eye_break_ = -1.0;
    }

    // Combo & Reach timeouts
    if (combo_count_ > 0) {
        float reset_s = setting_float("combo", "Reset (s)", 3.0f);
        if (now_ - last_attack_time_ > reset_s)
            combo_count_ = 0;
    }
    if (last_reach_ > 0.0f) {
        float hold_s = setting_float("reach_display", "Hold (s)", 2.5f);
        if (now_ - last_reach_time_ > hold_s)
            last_reach_ = 0.0f;
    }

    if (is_enabled("smooth_hotbar")) {
        float spd = setting_float("smooth_hotbar", "Follow Speed", 14.0f);
        float k = 1.0f - std::exp(-spd * frame_dt_);
        smooth_slot_ += (static_cast<float>(hotbar_slot_) - smooth_slot_) * k;
    }
    apply_render_ops();
    if (is_enabled("env_changer") && setting_bool("env_changer", "Snowfall", false)) {
        update_snowfall(frame_dt_);
    }

    // Poll player/world/network telemetry at ~10 Hz when any relevant HUD is enabled
    if (now_ - last_poll_time_ >= 0.1) {
        last_poll_time_ = now_;
        if (auto ss = perlin::api::screen()) {
            current_screen_ = ss->screen;
            gui_scale_ = std::max(1, ss->guiScale);
        }
        if (is_enabled("smooth_hotbar")) {
            if (auto p = game::player())
                hotbar_slot_ = std::clamp(p->selectedSlot, 0, 8);
        }
        if (is_enabled("coords") || is_enabled("speedometer") || is_enabled("direction") ||
            is_enabled("waypoints") || is_enabled("chunk_borders") ||
            is_enabled("auto_perspective") || is_enabled("hurt_color") ||
            is_enabled("jump_reset") || is_enabled("toggle_sprint") || is_enabled("hitbox") ||
            is_enabled("freelook") || is_enabled("snaplook") || is_enabled("crosshair") ||
            is_enabled("experience_info") || is_enabled("height_limit") || is_enabled("low_health") ||
            is_enabled("saturation_hud") || is_enabled("session_stats") ||
            is_enabled("elytra_roll") || is_enabled("movement_trail")) {
            if (auto pr = perlin::api::perspective_get())
                current_persp_ = *pr;
            if (auto p = game::player()) {
                if (session_has_pos_) {
                    double dx = p->x - px_, dy = p->y - py_, dz = p->z - pz_;
                    double step3d = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (step3d < 20.0) {
                        session_dist_ += step3d;
                        session_hdist_ += std::hypot(dx, dz);
                        session_vdist_ += std::abs(dy);
                    }
                } else {
                    session_has_pos_ = true;
                    session_start_time_ = now_;
                }
                px_ = p->x;
                py_ = p->y;
                pz_ = p->z;
                yaw_ = p->yaw;
                pitch_ = p->pitch;
                vx_ = p->vx;
                vy_ = p->vy;
                vz_ = p->vz;
                xp_level_ = p->xpLevel;
                xp_progress_ = p->xpProgress;
                player_gliding_ = p->gliding;
                in_nether_ = (p->dimension == abi::Dimension::Nether);
                player_dim_ = p->dimension;
                player_on_ground_ = p->onGround;
                speed_bps_ = static_cast<float>(std::hypot(p->vx, p->vz) * 20.0);
                if (speed_bps_ > peak_speed_bps_)
                    peak_speed_bps_ = speed_bps_;
                if (is_enabled("session_stats")) {
                    ++session_spd_samples_;
                    session_spd_sum_ += speed_bps_;
                    if (speed_bps_ > session_peak_spd_)
                        session_peak_spd_ = speed_bps_;
                }
                if (is_enabled("movement_trail")) {
                    float spacing = setting_float("movement_trail", "Step Spacing", 0.35f);
                    if (trail_pts_.empty() ||
                        std::sqrt(std::pow(px_ - trail_pts_.back().x, 2) + std::pow(py_ - trail_pts_.back().y, 2) + std::pow(pz_ - trail_pts_.back().z, 2)) >= spacing) {
                        trail_pts_.push_back({px_, py_ + 0.08, pz_, now_});
                        while (trail_pts_.size() > 240) trail_pts_.pop_front();
                    }
                } else {
                    trail_pts_.clear();
                }
                if (is_enabled("speedometer") && setting_bool("speedometer", "Show Graph", false)) {
                    spd_hist_.push_back(speed_bps_);
                    while (spd_hist_.size() > 60) spd_hist_.pop_front();
                }
                if (p->health < last_health_ - 0.05f) {
                    hurt_flash_time_ = now_;
                    last_hurt_time_ = now_;
                }
                last_health_ = p->health;
                health_ = p->health;
                max_health_ = std::max(1.0f, p->maxHealth);
                absorption_ = p->absorption;
                hunger_ = p->hunger;
                saturation_ = p->saturation;

                if (is_enabled("auto_perspective")) {
                    bool triggered = false;
                    int chosen = 1;
                    if (setting_bool("auto_perspective", "Elytra", true) && p->gliding) {
                        triggered = true;
                        chosen = setting_choice("auto_perspective", "Elytra Perspective", 1);
                    } else if (setting_bool("auto_perspective", "Swimming", false) && p->swimming) {
                        triggered = true;
                        chosen = setting_choice("auto_perspective", "Swimming Perspective", 1);
                    } else if (setting_bool("auto_perspective", "Riding", false) && p->riding) {
                        triggered = true;
                        chosen = setting_choice("auto_perspective", "Riding Perspective", 1);
                    }
                    if (triggered) {
                        if (!auto_persp_active_) {
                            saved_auto_persp_ = current_persp_;
                            auto_persp_active_ = true;
                        }
                        abi::Perspective want_p = (chosen == 0) ? abi::Perspective::FirstPerson
                                                 : (chosen == 2 ? abi::Perspective::ThirdPersonFront : abi::Perspective::ThirdPersonBack);
                        (void)perlin::api::perspective_set(want_p);
                    } else if (auto_persp_active_) {
                        (void)perlin::api::perspective_set(saved_auto_persp_);
                        auto_persp_active_ = false;
                    }
                } else if (auto_persp_active_) {
                    (void)perlin::api::perspective_set(saved_auto_persp_);
                    auto_persp_active_ = false;
                }
            }
        }
        if (is_enabled("ping") || is_enabled("server_ip") || is_enabled("discord_rpc")) {
            if (auto cs = perlin::api::connection_stats()) {
                ping_ms_ = cs->pingMs;
                server_addr_ = cs->address;
                net_connected_ = cs->connected;
            }
        }
        if (is_enabled("env_changer")) {
            was_env_changer_ = true;
            if (setting_bool("env_changer", "Custom Time", true)) {
                (void)perlin::api::client_time({true, static_cast<int32_t>(setting_float("env_changer", "Time (ticks)", 6000.0f)), 20});
            } else {
                (void)perlin::api::client_time({false, 0, 0});
            }
            if (setting_bool("env_changer", "Custom Weather", true)) {
                float r = setting_float("env_changer", "Rain Intensity", 0.0f);
                float l = setting_float("env_changer", "Lightning Intensity", 0.0f);
                (void)perlin::api::client_weather({true, r, l, 20});
            } else {
                (void)perlin::api::client_weather({false, 0.0f, 0.0f, 0});
            }
            if (setting_bool("env_changer", "No Fog", false)) {
                (void)perlin::api::fog_set({true, 0u, 9999.0f, 10000.0f, 4});
            }
            if (setting_bool("env_changer", "Snowfall", false)) {
                float intensity = std::clamp(setting_float("env_changer", "Snowfall Intensity", 0.5f), 0.1f, 1.0f);
                const auto res = perlin::api::client_precipitation({true, perlin::abi::PrecipitationKind::Snow, intensity, 20});
                snowfall_native_ = res.has_value() || res.error().status != perlin::abi::Status::UnknownOp;
            } else if (snowfall_native_) {
                (void)perlin::api::client_precipitation({false, perlin::abi::PrecipitationKind::Default, 0.0f, 0});
                snowfall_native_ = false;
            }
        } else if (was_env_changer_) {
            was_env_changer_ = false;
            (void)perlin::api::client_time({false, 0, 0});
            (void)perlin::api::client_weather({false, 0.0f, 0.0f, 0});
            if (snowfall_native_) {
                (void)perlin::api::client_precipitation({false, perlin::abi::PrecipitationKind::Default, 0.0f, 0});
                snowfall_native_ = false;
            }
        }
        if (now_ - last_rpc_time_ >= 1.0) {
            last_rpc_time_ = now_;
            update_discord_rpc();
        }
        if (is_enabled("clock")) {
            if (auto w = game::world()) {
                world_time_ticks_ = w->timeOfDay;
            }
        }
        if (is_enabled("inventory_hud") ||
            is_enabled("arrow_counter") ||
            is_enabled("durability_alert") || is_enabled("bow_sensitivity") ||
            is_enabled("totem_counter") || is_enabled("pot_counter")) {
            if (auto inv = game::inventory()) {
                inv_cache_ = std::move(*inv);
                has_inv_ = true;
                update_item_tracker_feed();
            }
        }
        if (is_enabled("pack_display") && (last_pack_check_ < 0.0 || now_ - last_pack_check_ >= 3.0)) {
            last_pack_check_ = now_;
            if (auto pd = perlin::api::pack_details_get(false)) {
                cached_pack_details_ = std::move(pd->packs);
            } else if (auto rp = perlin::api::resource_packs()) {
                cached_packs_ = std::move(rp->packs);
                cached_pack_details_.clear();
            }
        }
        if (is_enabled("player_notifier")) {
            float iv = setting_float("player_notifier", "Re-check (Seconds)", 5.0f);
            if (now_ - last_pn_check_ >= iv) {
                last_pn_check_ = now_;
                std::string watch = setting_text("player_notifier", "Players", "");
                if (!watch.empty()) {
                    if (auto pl = perlin::api::player_list()) {
                        std::vector<std::string> online;
                        for (const auto& pe : pl->players) online.push_back(pe.name);
                        for (const auto& nm : online) {
                            if (contains_ci(watch, nm) && std::find(notified_players_.begin(), notified_players_.end(), nm) == notified_players_.end()) {
                                notified_players_.push_back(nm);
                                push_toast(std::format("{} joined!", nm));
                            }
                        }
                        std::erase_if(notified_players_, [&](const std::string& nm) {
                            return std::find(online.begin(), online.end(), nm) == online.end();
                        });
                    }
                }
            }
        }
        // Composited mouseSensitivity overrides (Sensitivity Multiplier + Bow Sensitivity + Cinematic Camera)
        {
            float sens_mult = 1.0f;
            bool want_sens = false;
            if (is_enabled("sensitivity_mult")) {
                sens_mult *= setting_float("sensitivity_mult", "Sensitivity Multiplier", 1.0f);
                want_sens = true;
            }
            if (is_enabled("cinematic_camera") && setting_bool("cinematic_camera", "Enable Smoothing", true)) {
                sens_mult *= std::clamp(1.0f - setting_float("cinematic_camera", "Smoothing", 0.4f) * 0.7f, 0.1f, 1.0f);
                want_sens = true;
            }
            if (is_enabled("bow_sensitivity") && has_inv_ && rmb_down_ && !menu_open_) {
                int sel = std::clamp(inv_cache_.selected, 0, 8);
                if (inv_cache_.slots[sel].name.find("bow") != std::string::npos) {
                    float pct = setting_bool("bow_sensitivity", "Lower Sensitivity Uniformly", true)
                        ? setting_float("bow_sensitivity", "Percentage", 30.0f)
                        : 0.5f * (setting_float("bow_sensitivity", "Percentage X", 30.0f) + setting_float("bow_sensitivity", "Percentage Y", 30.0f));
                    sens_mult *= (1.0f - pct / 100.0f);
                    want_sens = true;
                }
            }
            if (want_sens) {
                if (!sens_override_applied_) {
                    if (auto s = perlin::api::option_get("mouseSensitivity"))
                        saved_mouse_sens_ = s->value;
                    sens_override_applied_ = true;
                }
                if (!saved_mouse_sens_.empty()) {
                    float base = std::strtof(saved_mouse_sens_.c_str(), nullptr);
                    float scaled = std::clamp(base * sens_mult, 0.01f, 1.0f);
                    (void)perlin::api::option_set("mouseSensitivity", std::format("{:.4f}", scaled));
                }
            } else if (sens_override_applied_) {
                if (!saved_mouse_sens_.empty())
                    (void)perlin::api::option_set("mouseSensitivity", saved_mouse_sens_);
                sens_override_applied_ = false;
            }
        }
        if (is_enabled("gui_scale_mod")) {
            int want_sc = std::clamp(static_cast<int>(std::lround(setting_float("gui_scale_mod", "UI Scale", 2.0f))), 1, 6);
            if (!gui_scale_applied_) {
                if (auto s = perlin::api::option_get("guiScale"))
                    saved_gui_scale_ = s->value;
                gui_scale_applied_ = true;
                applied_gui_scale_val_ = -1;
            }
            if (applied_gui_scale_val_ != want_sc) {
                applied_gui_scale_val_ = want_sc;
                (void)perlin::api::option_set("guiScale", std::to_string(want_sc));
            }
        } else if (gui_scale_applied_) {
            if (!saved_gui_scale_.empty())
                (void)perlin::api::option_set("guiScale", saved_gui_scale_);
            gui_scale_applied_ = false;
            applied_gui_scale_val_ = -1;
        }
        // Composited CameraControl (FOV Changer + Elytra Roll)
        if (is_enabled("fov_changer") || is_enabled("elytra_roll")) {
            was_cam_ctl_ = true;
            abi::CameraControlState cc{};
            float base_fov = is_enabled("fov_changer") ? setting_float("fov_changer", "FOV Value", 90.0f) : 70.0f;
            if (is_enabled("fov_changer"))
                cc.fovSet = std::clamp(base_fov, 30.0f, 130.0f);
            if (is_enabled("elytra_roll"))
                cc.roll = cur_roll_;
            cc.ticks = 3;
            (void)perlin::api::camera_control(cc);
        } else if (was_cam_ctl_) {
            was_cam_ctl_ = false;
            abi::CameraControlState cc{};
            cc.ticks = 0;
            (void)perlin::api::camera_control(cc);
        }
        if (has_inv_ && (is_enabled("item_tracker") || is_enabled("item_restock_alert"))) {
            update_item_tracker_feed();
            if (is_enabled("item_restock_alert") && (now_ - last_restock_toast_) > 15.0) {
                std::string watch = setting_text("item_restock_alert", "Item", "arrow");
                int thresh = static_cast<int>(setting_float("item_restock_alert", "Threshold", 16.0f));
                int total = 0;
                for (int i = 0; i < 36; ++i) {
                    if (!inv_cache_.slots[i].Empty() && contains_ci(inv_cache_.slots[i].name, watch))
                        total += inv_cache_.slots[i].count;
                }
                if (total > 0 && total <= thresh) {
                    last_restock_toast_ = now_;
                    push_toast(std::format("Restock {}: {} left", watch, total));
                }
            }
        }
        if (is_enabled("potion_effects")) {
            if (auto fx = game::effects()) {
                effects_cache_ = std::move(*fx);
            }
        }
    }
    render_hud_gfx_text_layer();
}

void PerlexPlugin::onInteract(const abi::EventInteract& e) {
    if (e.kind != abi::InteractKind::Attack)
        return;
    if (e.entity == 0)
        return;
    last_attack_time_ = now_;
    ++combo_count_;
    if (is_enabled("instant_hurt_animation")) {
        const float dur_s = std::clamp(setting_float("instant_hurt_animation", "Flash Duration (ms)", 180.0f), 50.0f, 500.0f) * 0.001f;
        Rgba hc{255, 70, 70, 255};
        if (is_enabled("hurt_color"))
            hc = setting_color("hurt_color", "Color", hc);
        (void)perlin::api::actor_tint_set(e.entity, hc.r / 255.0f, hc.g / 255.0f, hc.b / 255.0f, 1.0f, 0.35f);
        instant_hurt_ent_ = e.entity;
        instant_hurt_until_ = now_ + dur_s;
    }
    if (is_enabled("hit_particles")) {
        if (auto ent = game::entity(e.entity)) {
            const int kind = setting_choice("hit_particles", "Particle Type", 1);
            const bool always_sharp = setting_bool("hit_particles", "Always Sharpness", true);
            const uint32_t count = static_cast<uint32_t>(std::clamp(std::lround(setting_float("hit_particles", "Count", 8.0f)), 1L, 30L));
            const float spread = std::clamp(setting_float("hit_particles", "Spread", 0.4f), 0.0f, 2.0f);
            const float scale = std::clamp(setting_float("hit_particles", "Scale", 1.0f), 0.2f, 3.0f);
            const double px = ent->x;
            const double py = ent->y + 1.1;
            const double pz = ent->z;
            auto spawn_one = [&](const char* pname) {
                abi::ParticleBurst b{};
                b.particle = pname;
                b.x = px; b.y = py; b.z = pz;
                b.vx = 0.0f; b.vy = 0.08f; b.vz = 0.0f;
                b.spread = spread;
                b.count = count;
                b.scale = scale;
                b.r = 1.0f; b.g = 1.0f; b.b = 1.0f; b.a = 1.0f;
                if (!perlin::api::particle_burst_spawn(b)) {
                    (void)perlin::api::particle_spawn({pname, px, py, pz, static_cast<int32_t>(count), spread});
                }
            };
            const char* primary = (kind == 0) ? "minecraft:critical_hit_emitter"
                                : (kind == 2) ? "minecraft:heart_particle"
                                              : "minecraft:magic_critical_hit_emitter";
            spawn_one(primary);
            if (always_sharp && kind != 1)
                spawn_one("minecraft:magic_critical_hit_emitter");
        }
    }
    {
        auto p = game::player();
        auto ent = game::entity(e.entity);
        if (p && ent) {
            Vec3 eye = game::eye_position(*p);
            auto [bw, bh] = entity_box_size(*ent);
            double hw = bw * 0.5;
            double cx = std::clamp(eye.x, ent->x - hw, ent->x + hw);
            double cy = std::clamp(eye.y, ent->y, ent->y + bh);
            double cz = std::clamp(eye.z, ent->z - hw, ent->z + hw);
            double dx = cx - eye.x;
            double dy = cy - eye.y;
            double dz = cz - eye.z;
            last_reach_ = static_cast<float>(std::sqrt(dx * dx + dy * dy + dz * dz));
            last_reach_time_ = now_;
            if (is_enabled("damage_indicator")) {
                dmg_popups_.push_back({ent->x, ent->y + 1.4, ent->z, now_, "HIT"});
            }
            if (is_enabled("crystal_optimizer") && setting_bool("crystal_optimizer", "Instant Despawn", true) &&
                contains_ci(ent->type, "ender_crystal")) {
                abi::EntityOverride eo{};
                eo.entity = e.entity;
                eo.hidden = true;
                eo.ticks = 10;
                (void)perlin::api::entity_render_override(eo);
            }
        }
    }
}

void PerlexPlugin::onDamage(const abi::EventDamage&) {
    hurt_flash_time_ = now_;
    last_hurt_time_ = now_;
    if (is_enabled("combo")) {
        if (setting_bool("combo", "Count to Negatives", false))
            --combo_count_;
        else
            combo_count_ = 0;
    }
    if (is_enabled("hit_ping") && (now_ - last_attack_time_) < 1.5) {
        last_hit_ping_ms_ = static_cast<float>((now_ - last_attack_time_) * 1000.0);
    }
    if (is_enabled("opponent_reach")) {
        double best = 99.0;
        const double phw = 0.3;
        const double ph = 1.8;
        for (const auto& ent : nearby_ents_) {
            if (ent.isSelf || ent.isItem) continue;
            auto [bw, bh] = entity_box_size(ent);
            (void)bw;
            double ex = ent.x;
            double ey = ent.y + bh * 0.85;
            double ez = ent.z;
            double cx = std::clamp(ex, px_ - phw, px_ + phw);
            double cy = std::clamp(ey, py_, py_ + ph);
            double cz = std::clamp(ez, pz_ - phw, pz_ + phw);
            double dx = ex - cx, dy = ey - cy, dz = ez - cz;
            double d = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (d < best) best = d;
        }
        if (best < 12.0) last_opp_reach_ = static_cast<float>(best);
    }
}

void PerlexPlugin::onDeath() {
    if (!is_enabled("death_logger"))
        return;
    std::string msg = std::format("[Death Logger] Died at X:{:.0f} Y:{:.0f} Z:{:.0f}", px_, py_, pz_);
    (void)perlin::api::local_message(msg);
    if (setting_bool("death_logger", "Death Waypoints", true)) {
        waypoints_.push_back({std::format("Death #{:.0f},{:.0f}", px_, pz_), px_, py_, pz_, pal::status_danger});
    }
    push_toast("Death coords logged");
}

void PerlexPlugin::onSound(const abi::EventSound& e) {
    if (!is_enabled("subtitles"))
        return;
    if (e.name.empty())
        return;
    subtitle_entries_.push_front({e.name, e.x, e.z, now_});
    while (subtitle_entries_.size() > 16)
        subtitle_entries_.pop_back();
}

void PerlexPlugin::onLook(const abi::EventLook& e) {
    if (is_enabled("mouse_strokes")) {
        float sens = setting_float("mouse_strokes", "Sensitivity", 1.0f);
        ms_cur_x_ = std::clamp(ms_cur_x_ + e.dx * sens * 0.4f, -1.0f, 1.0f);
        ms_cur_y_ = std::clamp(ms_cur_y_ + e.dy * sens * 0.4f, -1.0f, 1.0f);
        ms_trail_.push_back({ms_cur_x_, ms_cur_y_});
        int tlen = std::clamp(static_cast<int>(setting_float("mouse_strokes", "Trail Length", 16.0f)), 2, 32);
        while (static_cast<int>(ms_trail_.size()) > tlen)
            ms_trail_.pop_front();
    }
}

perlin::Flow PerlexPlugin::onChatReceived(const abi::EventChat& e) {
    if (is_enabled("message_logger")) {
        std::string entry = setting_bool("message_logger", "Prepend Timestamp", true)
            ? std::format("[{:.0f}s] {}\n", now_, e.message)
            : (e.message + "\n");
        chat_log_buf_ += entry;
        if (chat_log_buf_.size() > 32768)
            chat_log_buf_.erase(0, chat_log_buf_.size() - 16384);
        std::vector<uint8_t> bytes(chat_log_buf_.begin(), chat_log_buf_.end());
        (void)perlin::api::storage_write("perlex_chat_log.txt", std::move(bytes));
    }
    if (is_enabled("mute_chat"))
        return perlin::Flow::cancel;
    if (is_enabled("chat_compact")) {
        float win = setting_float("chat_compact", "Window (s)", 10.0f);
        if (e.message == last_chat_msg_ && (now_ - last_chat_time_) < win) {
            ++last_chat_repeat_;
            std::string cnt_str = std::format("x{}", last_chat_repeat_);
            if (setting_bool("chat_compact", "Show Brackets", true)) {
                int bs = setting_choice("chat_compact", "Bracket Style", 0);
                if (bs == 1) cnt_str = "[" + cnt_str + "]";
                else if (bs == 2) cnt_str = "{" + cnt_str + "}";
                else cnt_str = "(" + cnt_str + ")";
            }
            std::string formatted = setting_text("chat_compact", "Format", "{msg} {count}");
            formatted = replace_tok(std::move(formatted), "{msg}", e.message);
            formatted = replace_tok(std::move(formatted), "{count}", cnt_str);
            push_toast(std::move(formatted));
        } else {
            last_chat_msg_ = e.message;
            last_chat_time_ = now_;
            last_chat_repeat_ = 1;
        }
    }
    if (is_enabled("auto_gg") &&
        (contains_ci(e.message, "Winner") || contains_ci(e.message, "Victory") ||
         contains_ci(e.message, "Game Over") || contains_ci(e.message, "1st Killer"))) {
        if (now_ - last_gg_time_ > 5.0) {
            last_gg_time_ = now_;
            float d = setting_float("auto_gg", "Delay (s)", 0.5f);
            if (d <= 0.02f)
                (void)act::say(setting_text("auto_gg", "Text", "GG"));
            else
                pending_gg_time_ = now_ + d;
        }
    }
    if (is_enabled("nick")) {
        std::string custom = setting_text("nick", "Nickname", "PerlexPlayer");
        if (!custom.empty()) {
            if (setting_bool("nick", "Bold", false))
                custom = "\xC2\xA7l" + custom;
            if (auto p = game::player(); p && !p->name.empty() && e.message.find(p->name) != std::string::npos) {
                std::string replaced = replace_tok(e.message, p->name, custom);
                (void)perlin::api::local_message(std::move(replaced));
                return perlin::Flow::cancel;
            }
        }
    }
    return perlin::Flow::pass;
}

perlin::Flow PerlexPlugin::onActionPressed(const abi::EventActionPressed& e) {
    if (e.inScreen)
        return perlin::Flow::pass;
    if (e.action == "key.forward") {
        if (e.down && !phys_w_) last_vert_fwd_ = true;
        phys_w_ = e.down;
        key_w_ = e.down;
    } else if (e.action == "key.back") {
        if (e.down && !phys_s_) last_vert_fwd_ = false;
        phys_s_ = e.down;
        key_s_ = e.down;
    } else if (e.action == "key.left") {
        if (e.down && !phys_a_) last_horiz_right_ = false;
        phys_a_ = e.down;
        key_a_ = e.down;
    } else if (e.action == "key.right") {
        if (e.down && !phys_d_) last_horiz_right_ = true;
        phys_d_ = e.down;
        key_d_ = e.down;
    }
    return perlin::Flow::pass;
}

void PerlexPlugin::onKey(const abi::EventKey& e) {
    if (e.id == "key.forward") { key_w_ = e.down; if (e.down) last_vert_fwd_ = true; }
    else if (e.id == "key.left") { key_a_ = e.down; if (e.down) last_horiz_right_ = false; }
    else if (e.id == "key.back") { key_s_ = e.down; if (e.down) last_vert_fwd_ = false; }
    else if (e.id == "key.right") { key_d_ = e.down; if (e.down) last_horiz_right_ = true; }
    else if (e.id == "key.jump") {
        if (e.down && !key_space_ && is_enabled("session_stats"))
            ++session_jumps_;
        key_space_ = e.down;
        if (e.down && is_enabled("jump_reset") && (now_ - last_hurt_time_) <= 0.6) {
            float delta_ms = static_cast<float>((now_ - last_hurt_time_) * 1000.0);
            float dly = setting_float("jump_reset", "Delay (ms)", 50.0f);
            float win = setting_float("jump_reset", "Window (ms)", 150.0f);
            jump_reset_time_ = now_;
            jump_reset_delta_ms_ = delta_ms;
            if (delta_ms < dly)
                jump_reset_grade_ = 1; // Early
            else if (delta_ms <= dly + win)
                jump_reset_grade_ = 2; // Perfect
            else
                jump_reset_grade_ = 3; // Late
        }
    }
    else if (e.id == "key.sprint" && e.down && is_enabled("toggle_sprint")) sprint_latched_ = !sprint_latched_;
    else if (e.id == "key.sneak" && e.down && is_enabled("toggle_sneak")) sneak_latched_ = !sneak_latched_;
    else if (e.down && e.id == "f6" && is_enabled("quick_commands")) {
        std::string cmd = setting_text("quick_commands", "Command", "/hub");
        (void)act::say(cmd);
        push_toast(std::format("Quick Command: {}", cmd));
        return;
    } else if (e.down && e.id == "f7" && is_enabled("auto_text")) {
        float cd = setting_float("auto_text", "Cooldown (s)", 2.0f);
        if (now_ - last_autotext_time_ >= cd) {
            last_autotext_time_ = now_;
            (void)act::say(setting_text("auto_text", "Message", "glhf"));
        }
        return;
    }

    if (e.down && e.id == "f8") {
        sw_running_ = !sw_running_;
        return;
    }
    bool open_key = (e.id == "perlex.menu");
    if (e.down && open_key && (now_ - last_menu_toggle_ > 0.08)) {
        last_menu_toggle_ = now_;
        if (menu_open_)
            close_menu();
        else
            open_menu();
        return;
    }
    if (menu_open_ && e.down && e.id == "escape") {
        if (ctx_menu_open_) {
            ctx_menu_open_ = false;
        } else if (insp_open_) {
            insp_open_ = false;
        } else if (page_ == Page::Sculpt && theme_cfg_.behavior.esc_to_cards) {
            page_ = Page::Cards;
            save_config();
        } else {
            close_menu();
        }
    }
}

std::string PerlexPlugin::key_name_from_raw(int key) {
    if (key >= 'A' && key <= 'Z') return std::string(1, static_cast<char>(key));
    if (key >= 'a' && key <= 'z') return std::string(1, static_cast<char>(key - 32));
    if (key >= '0' && key <= '9') return std::string(1, static_cast<char>(key));
    if (key >= 290 && key <= 301) return std::format("F{}", key - 289);
    if (key >= 0x70 && key <= 0x7B) return std::format("F{}", key - 0x70 + 1);
    switch (key) {
        case 32: return "SPACE";
        case 340: case 344: case 16: return "SHIFT";
        case 341: case 345: case 17: return "CTRL";
        case 342: case 346: case 18: return "ALT";
        case 258: case 9: return "TAB";
        default: return std::format("K{}", key);
    }
}

perlin::Key PerlexPlugin::key_from_name(std::string_view name) {
    if (name.empty() || name == "NONE" || name == "none")
        return perlin::Key::None;
    if (name.size() == 1) {
        char c = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
        if (c >= 'A' && c <= 'Z')
            return static_cast<perlin::Key>(c);
        if (c >= '0' && c <= '9')
            return static_cast<perlin::Key>(c);
    }
    if ((name[0] == 'F' || name[0] == 'f') && name.size() >= 2 && name.size() <= 3) {
        int n = 0;
        for (size_t i = 1; i < name.size(); ++i) {
            if (name[i] < '0' || name[i] > '9') { n = 0; break; }
            n = n * 10 + (name[i] - '0');
        }
        if (n >= 1 && n <= 12)
            return static_cast<perlin::Key>(static_cast<int>(perlin::Key::F1) + (n - 1));
    }
    if (name == "SPACE") return perlin::Key::Space;
    if (name == "TAB") return perlin::Key::Tab;
    return perlin::Key::None;
}

void PerlexPlugin::sync_module_keybind(size_t idx) {
    if (!ctx_ || idx >= modules_.size())
        return;
    const auto& m = modules_[idx];
    const perlin::Key k = key_from_name(m.bind_key);
    if (k == perlin::Key::None)
        return;
    ctx_->bind("perlex.mod." + std::string(m.id), std::string(m.name), k, [this, idx](bool down) {
        if (menu_open_ || current_screen_ != abi::Screen::None || idx >= modules_.size())
            return;
        auto& mod = modules_[idx];
        if (mod.id == "freelook") {
            if (!mod.enabled)
                return;
            if (mod.hold_mode) {
                if (down && !freelook_active_) {
                    if (auto pr = perlin::api::perspective_get())
                        saved_fl_persp_ = *pr;
                    else
                        saved_fl_persp_ = current_persp_;
                }
                freelook_active_ = down;
            } else if (down) {
                if (!freelook_active_) {
                    if (auto pr = perlin::api::perspective_get())
                        saved_fl_persp_ = *pr;
                    else
                        saved_fl_persp_ = current_persp_;
                }
                freelook_active_ = !freelook_active_;
            }
            return;
        }
        if (mod.hold_mode) {
            mod.enabled = down;
        } else if (down) {
            mod.enabled = !mod.enabled;
            save_config();
            push_toast(std::string(mod.name) + (mod.enabled ? " enabled" : " disabled"));
        }
    });
}

void PerlexPlugin::onTextInput(const abi::EventText& e) {
    if (!menu_open_ || menu_closing_ || capturing_module_ >= 0 || capturing_menu_bind_)
        return;
    if (now_ - last_menu_toggle_ < 0.06)
        return;
    if (import_font_input_focused_) {
        for (unsigned char ch : e.text) {
            if (ch >= 32 && ch < 127 && import_font_input_.size() < 96)
                import_font_input_.push_back(static_cast<char>(ch));
        }
        return;
    }
    if (editing_hex_slot_ >= 0 && editing_hex_slot_ < 12) {
        if (editing_slider_mod_ >= 0 && editing_slider_idx_ >= 0) {
        for (unsigned char ch : e.text) {
            if ((ch >= '0' && ch <= '9') || ch == '.' || ch == '-') {
                if (slider_buf_.size() < 12)
                    slider_buf_.push_back(static_cast<char>(ch));
            }
        }
        return;
    }
    for (unsigned char ch : e.text) {
            if (std::isxdigit(ch) && hex_buf_.size() < 8)
                hex_buf_.push_back(static_cast<char>(std::toupper(ch)));
        }
        return;
    }
    if (editing_setting_mod_ >= 0 && editing_setting_idx_ >= 0) {
        auto& s = modules_[editing_setting_mod_].settings[editing_setting_idx_];
        for (unsigned char ch : e.text) {
            if (ch >= 32 && ch < 127 && s.sval.size() < 64) {
                size_t pos = std::min(text_cursor_, s.sval.size());
                s.sval.insert(s.sval.begin() + static_cast<ptrdiff_t>(pos), static_cast<char>(ch));
                text_cursor_ = text_sel_start_ = pos + 1;
            }
        }
        return;
    }
    if (editing_slider_mod_ >= 0 && editing_slider_idx_ >= 0) {
        for (unsigned char ch : e.text) {
            if ((ch >= '0' && ch <= '9') || ch == '.' || ch == '-') {
                if (slider_buf_.size() < 12)
                    slider_buf_.push_back(static_cast<char>(ch));
            }
        }
        return;
    }
    for (unsigned char ch : e.text) {
        if (ch >= 32 && ch < 127 && search_.size() < 32) {
            search_focused_ = true;
            size_t pos = std::min(text_cursor_, search_.size());
            search_.insert(search_.begin() + static_cast<ptrdiff_t>(pos), static_cast<char>(ch));
            text_cursor_ = text_sel_start_ = pos + 1;
            target_scroll_y_ = 0.0f;
        }
    }
}

perlin::Flow PerlexPlugin::onKeyRaw(const abi::EventKeyRaw& e) {
    ctrl_down_ = e.ctrl;
    if (e.key == 256 || e.key == 27)
        esc_down_ = e.down;
    if (!menu_open_) {
        if (e.down && !e.repeat && current_screen_ == abi::Screen::None &&
            key_name_from_raw(e.key) == menu_bind_key_ && (now_ - last_menu_toggle_ > 0.08)) {
            last_menu_toggle_ = now_;
            open_menu();
            return perlin::Flow::cancel;
        }
        if (!e.repeat && e.key != 256 && e.key != 27) {
            if (e.down && current_screen_ == abi::Screen::None) {
                if (is_enabled("toggle_sprint") && (e.key == 341 || e.key == 345 || e.key == 17))
                    sprint_latched_ = !sprint_latched_;
                if (is_enabled("toggle_sneak") && (e.key == 340 || e.key == 344 || e.key == 16))
                    sneak_latched_ = !sneak_latched_;
                if (e.key == 'W' || e.key == 'w') { key_w_ = true; last_vert_fwd_ = true; }
                else if (e.key == 'S' || e.key == 's') { key_s_ = true; last_vert_fwd_ = false; }
                else if (e.key == 'A' || e.key == 'a') { key_a_ = true; last_horiz_right_ = false; }
                else if (e.key == 'D' || e.key == 'd') { key_d_ = true; last_horiz_right_ = true; }
            } else if (!e.down) {
                if (e.key == 'W' || e.key == 'w') key_w_ = false;
                else if (e.key == 'S' || e.key == 's') key_s_ = false;
                else if (e.key == 'A' || e.key == 'a') key_a_ = false;
                else if (e.key == 'D' || e.key == 'd') key_d_ = false;
            }
            std::string kn = key_name_from_raw(e.key);
            if (current_screen_ == abi::Screen::None) {
                auto eq_ci = [](std::string_view a, std::string_view b) {
                    if (a.size() != b.size()) return false;
                    for (size_t i = 0; i < a.size(); ++i)
                        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                            return false;
                    return true;
                };
                if (e.down && is_enabled("skin_stealer")) {
                    std::string sk = setting_text("skin_stealer", "Steal Key", "M");
                    if (!sk.empty() && eq_ci(sk, kn)) {
                        steal_skin("", aim_entity_id_);
                        return perlin::Flow::cancel;
                    }
                }
                bool toggled_any = false;
                for (auto& m : modules_) {
                    if (!m.bind_key.empty() && !eq_ci(m.bind_key, "NONE") && eq_ci(m.bind_key, kn)) {
                        if (m.hold_mode) {
                            if (m.enabled != e.down) {
                                m.enabled = e.down;
                                toggled_any = true;
                            }
                        } else if (e.down) {
                            m.enabled = !m.enabled;
                            toggled_any = true;
                            push_toast(std::string(m.name) + (m.enabled ? " enabled" : " disabled"));
                        }
                    }
                }
                if (toggled_any)
                    save_config();
            }
        }
        return perlin::Flow::pass;
    }
    const bool is_esc = (e.key == 256 || e.key == 27);
    if (!e.down)
        return is_esc ? perlin::Flow::cancel : perlin::Flow::pass;
    if (capturing_menu_bind_) {
        if (!is_esc) {
            menu_bind_key_ = key_name_from_raw(e.key);
            theme_cfg_.behavior.gui_key = menu_bind_key_;
        }
        capturing_menu_bind_ = false;
        save_config();
        return perlin::Flow::cancel;
    }
    if (capturing_steal_key_) {
        const std::string chosen = is_esc ? "NONE" : key_name_from_raw(e.key);
        if (auto* ss = find_module_mut("skin_stealer")) {
            for (auto& s : ss->settings) {
                if (s.name == "Steal Key") {
                    s.sval = chosen;
                    break;
                }
            }
        }
        if (ctx_ && !is_esc) {
            const perlin::Key sk = key_from_name(chosen);
            if (sk != perlin::Key::None) {
                ctx_->bind("perlex.steal_skin", "Skin Stealer: Steal", sk, [this](bool down) {
                    if (!down || menu_open_ || current_screen_ != abi::Screen::None)
                        return;
                    if (is_enabled("skin_stealer"))
                        steal_skin("", aim_entity_id_);
                });
            }
        }
        capturing_steal_key_ = false;
        save_config();
        return perlin::Flow::cancel;
    }
    if (capturing_module_ >= 0 && capturing_module_ < static_cast<int>(modules_.size())) {
        if (is_esc) {
            modules_[capturing_module_].bind_key = "NONE";
        } else {
            modules_[capturing_module_].bind_key = key_name_from_raw(e.key);
            sync_module_keybind(static_cast<size_t>(capturing_module_));
        }
        capturing_module_ = -1;
        save_config();
        return perlin::Flow::cancel;
    }
    if (!is_esc && !e.repeat && !e.ctrl && !ctrl_down_ &&
        editing_hex_slot_ < 0 && editing_setting_mod_ < 0 && editing_slider_mod_ < 0 &&
        !import_font_input_focused_ && (now_ - last_menu_toggle_ > 0.08)) {
        std::string kn = key_name_from_raw(e.key);
        bool non_typing_key = (kn.size() > 1); // F1..F12, SHIFT, CTRL, ALT, TAB, SPACE
        if (kn == menu_bind_key_ && (!search_focused_ || non_typing_key)) {
            last_menu_toggle_ = now_;
            close_menu();
            return perlin::Flow::cancel;
        }
    }
    if (is_esc) { // Escape: unfocus text/slider/dropdown/modal -> close menu immediately
        if (open_choice_mod_ != -1) {
            open_choice_mod_ = -1;
            open_choice_idx_ = -1;
            escape_consumed_ = true;
            return perlin::Flow::cancel;
        }
        if (import_font_open_) {
            if (import_font_input_focused_)
                import_font_input_focused_ = false;
            else
                import_font_open_ = false;
            escape_consumed_ = true;
            return perlin::Flow::cancel;
        }
        if (editing_hex_slot_ >= 0 || editing_setting_mod_ >= 0 || editing_slider_mod_ >= 0) {
            editing_hex_slot_ = -1;
            editing_setting_mod_ = -1;
            editing_setting_idx_ = -1;
            editing_slider_mod_ = -1;
            editing_slider_idx_ = -1;
            return perlin::Flow::cancel;
        }
        if (ctx_menu_open_) {
            ctx_menu_open_ = false;
            escape_consumed_ = true;
            return perlin::Flow::cancel;
        }
        if (insp_open_) {
            insp_open_ = false;
            escape_consumed_ = true;
            return perlin::Flow::cancel;
        }
        if (page_ == Page::Sculpt && theme_cfg_.behavior.esc_to_cards) {
            page_ = Page::Cards;
            save_config();
            escape_consumed_ = true;
            return perlin::Flow::cancel;
        }
        finalize_close_menu();
        return perlin::Flow::pass;
    }
    if (e.key == 259 || e.key == 8) { // Backspace / Ctrl+Backspace
        auto pop_word_or_char = [&](std::string& str) {
            if (str.empty()) return;
            if (e.ctrl || ctrl_down_) {
                while (!str.empty() && str.back() == ' ') str.pop_back();
                while (!str.empty() && str.back() != ' ' && str.back() != '/' &&
                       str.back() != '-' && str.back() != '_')
                    str.pop_back();
            } else {
                str.pop_back();
            }
        };
        if (import_font_input_focused_) {
            pop_word_or_char(import_font_input_);
            return perlin::Flow::pass;
        }
        if (editing_hex_slot_ >= 0) {
            pop_word_or_char(hex_buf_);
            return perlin::Flow::pass;
        }
        if (editing_setting_mod_ >= 0 && editing_setting_idx_ >= 0) {
            auto& str = modules_[editing_setting_mod_].settings[editing_setting_idx_].sval;
            size_t pos = std::min(text_cursor_, str.size());
            if (pos > 0) {
                if (e.ctrl || ctrl_down_) {
                    size_t start = pos;
                    while (start > 0 && str[start - 1] == ' ') --start;
                    while (start > 0 && str[start - 1] != ' ' && str[start - 1] != '/' &&
                           str[start - 1] != '-' && str[start - 1] != '_') --start;
                    str.erase(start, pos - start);
                    text_cursor_ = text_sel_start_ = start;
                } else {
                    str.erase(pos - 1, 1);
                    text_cursor_ = text_sel_start_ = pos - 1;
                }
            }
            return perlin::Flow::cancel;
        }
        if (editing_slider_mod_ >= 0 && editing_slider_idx_ >= 0) {
            pop_word_or_char(slider_buf_);
            return perlin::Flow::pass;
        }
        if (!search_.empty()) {
            pop_word_or_char(search_);
            text_cursor_ = text_sel_start_ = search_.size();
            target_scroll_y_ = 0.0f;
        }
    }
    if (import_font_open_ && import_font_input_focused_ && (e.key == 257 || e.key == 13)) {
        if (import_ttf_font_from_storage(import_font_input_)) {
            std::string chosen = baked_fonts_.back().name;
            theme_cfg_.style.menu_font_name = chosen;
            import_font_open_ = false;
            import_font_input_focused_ = false;
            save_config();
            push_toast(std::format("Imported font: {}", chosen));
        } else {
            push_toast("Failed to load font (check path & TTF/OTF)");
        }
        return perlin::Flow::cancel;
    }
    if ((e.key == 261 || e.key == 46) && editing_setting_mod_ >= 0 && editing_setting_idx_ >= 0) { // Delete
        auto& str = modules_[editing_setting_mod_].settings[editing_setting_idx_].sval;
        size_t pos = std::min(text_cursor_, str.size());
        if (pos < str.size())
            str.erase(pos, 1);
        return perlin::Flow::cancel;
    }
    if ((e.key == 268 || e.key == 36 || e.key == 269 || e.key == 35)) { // Home / End
        if (std::string* active = active_text_buf()) {
            text_cursor_ = text_sel_start_ = (e.key == 268 || e.key == 36) ? 0 : active->size();
            return perlin::Flow::cancel;
        }
    }
    if (editing_setting_mod_ >= 0 && editing_setting_idx_ >= 0 && (e.key == 257 || e.key == 13)) { // Enter commits text
        editing_setting_mod_ = -1;
        editing_setting_idx_ = -1;
        save_config();
        return perlin::Flow::cancel;
    }
    if (editing_slider_mod_ >= 0 && editing_slider_idx_ >= 0 && (e.key == 257 || e.key == 13)) {
        auto& s = modules_[editing_slider_mod_].settings[editing_slider_idx_];
        s.fval = std::clamp(std::strtof(slider_buf_.c_str(), nullptr), s.fmin, s.fmax);
        editing_slider_mod_ = -1;
        editing_slider_idx_ = -1;
        save_config();
    }
    if (e.key == 263 || e.key == 37 || e.key == 262 || e.key == 39) { // Left / Right
        if (std::string* active = active_text_buf()) {
            bool left = (e.key == 263 || e.key == 37);
            text_cursor_ = std::min(text_cursor_, active->size());
            if (left && text_cursor_ > 0) --text_cursor_;
            else if (!left && text_cursor_ < active->size()) ++text_cursor_;
            if (!e.shift) text_sel_start_ = text_cursor_;
            return perlin::Flow::cancel;
        }
    }
    const bool nav_allowed = !import_font_open_ && !search_focused_ && !import_font_input_focused_ &&
                             editing_hex_slot_ < 0 && editing_setting_mod_ < 0 &&
                             editing_slider_mod_ < 0 && !ctx_menu_open_ && open_choice_mod_ == -1;
    if (nav_allowed) {
        const bool is_left  = (e.key == 263 || e.key == 37);
        const bool is_right = (e.key == 262 || e.key == 39);
        const bool is_up    = (e.key == 265 || e.key == 38);
        const bool is_down  = (e.key == 264 || e.key == 40);
        const bool is_ok    = (e.key == 257 || e.key == 335 || e.key == 13 || e.key == 32);
        const bool is_tab   = (e.key == 258 || e.key == 9);
        const bool is_s     = (e.key == 'S' || e.key == 's');
        const bool is_f     = (e.key == 'F' || e.key == 'f');
        const bool is_prev_tab = (e.key == 'Q' || e.key == 'q');
        const bool is_next_tab = (e.key == 'E' || e.key == 'e');
        const bool is_dec   = (e.key == '-');
        const bool is_inc   = (e.key == '=' || e.key == '+');

        // 1. Inspector navigation (Cards inspector & Sculpt inline popup)
        if (insp_open_ && selected_module_ >= 0 && selected_module_ < static_cast<int>(modules_.size())) {
            auto& m = modules_[selected_module_];
            const int n = static_cast<int>(m.settings.size());
            if (is_up || is_down) {
                if (n > 0) {
                    if (focus_setting_idx_ < 0) focus_setting_idx_ = 0;
                    else focus_setting_idx_ = std::clamp(focus_setting_idx_ + (is_down ? 1 : -1), 0, n - 1);
                    const float row_top = static_cast<float>(focus_setting_idx_) * 20.0f;
                    target_insp_scroll_ = std::clamp(std::max(0.0f, row_top - 40.0f), 0.0f, std::max(0.0f, insp_max_scroll_));
                }
                return perlin::Flow::cancel;
            }
            if (focus_setting_idx_ >= 0 && focus_setting_idx_ < n) {
                auto& s = m.settings[focus_setting_idx_];
                if (is_ok) {
                    if (s.kind == SettingKind::Bool) {
                        s.bval = !s.bval;
                        save_config();
                    } else if (s.kind == SettingKind::Choice && !s.choices.empty()) {
                        s.choice_idx = (s.choice_idx + 1) % static_cast<int>(s.choices.size());
                        save_config();
                    }
                    return perlin::Flow::cancel;
                }
                if (is_left || is_right) {
                    if (s.kind == SettingKind::Float) {
                        float step = std::max(0.001f, (s.fmax - s.fmin) * 0.05f);
                        s.fval = std::clamp(s.fval + (is_right ? step : -step), s.fmin, s.fmax);
                        if (s.name == "Scale" && m.hud.is_hud) m.hud.scale = s.fval;
                        save_config();
                    } else if (s.kind == SettingKind::Choice && !s.choices.empty()) {
                        int sz = static_cast<int>(s.choices.size());
                        s.choice_idx = (s.choice_idx + (is_right ? 1 : sz - 1)) % sz;
                        save_config();
                    } else if (s.kind == SettingKind::Bool) {
                        s.bval = is_right;
                        save_config();
                    }
                    return perlin::Flow::cancel;
                }
            }
        }
        // 2. Sculpt HUD widget nudging & scaling
        else if (page_ == Page::Sculpt) {
            int mi = (selected_hud_ >= 0 && selected_hud_ < static_cast<int>(modules_.size())) ? selected_hud_ : selected_module_;
            if (mi >= 0 && mi < static_cast<int>(modules_.size()) && modules_[mi].hud.is_hud) {
                auto& m = modules_[mi];
                const float nudge = (e.ctrl || ctrl_down_) ? 1.0f : 4.0f;
                if (is_left || is_right || is_up || is_down) {
                    m.hud.x = std::clamp(m.hud.x + (is_right ? nudge : (is_left ? -nudge : 0.0f)),
                                         0.0f, std::max(0.0f, last_gw_ - 12.0f));
                    m.hud.y = std::clamp(m.hud.y + (is_down ? nudge : (is_up ? -nudge : 0.0f)),
                                         0.0f, std::max(0.0f, last_gh_ - 12.0f));
                    save_config();
                    return perlin::Flow::cancel;
                }
                if (is_dec || is_inc) {
                    m.hud.scale = std::clamp(m.hud.scale + (is_inc ? 0.05f : -0.05f), 0.5f, 2.5f);
                    for (auto& s : m.settings) {
                        if (s.name == "Scale") s.fval = m.hud.scale;
                    }
                    save_config();
                    return perlin::Flow::cancel;
                }
            }
        }
        // 3. Cards grid focus navigation
        else if (page_ == Page::Cards) {
            if (is_prev_tab || is_next_tab) {
                filter_cat_ = (filter_cat_ == Category::All) ? Category::Theme : Category::All;
                target_scroll_y_ = 0.0f;
                focus_card_idx_ = 0;
                return perlin::Flow::cancel;
            }
            const int count = static_cast<int>(last_grid_order_.size());
            if (count > 0 && (is_left || is_right || is_up || is_down)) {
                const int cols = std::max(1, last_grid_cols_);
                if (focus_card_idx_ < 0 || focus_card_idx_ >= count) {
                    focus_card_idx_ = 0;
                } else if (is_left) {
                    focus_card_idx_ = std::max(0, focus_card_idx_ - 1);
                } else if (is_right) {
                    focus_card_idx_ = std::min(count - 1, focus_card_idx_ + 1);
                } else if (is_up) {
                    focus_card_idx_ = std::max(0, focus_card_idx_ - cols);
                } else if (is_down) {
                    focus_card_idx_ = std::min(count - 1, focus_card_idx_ + cols);
                }
                if (focus_card_idx_ < static_cast<int>(last_card_spans_.size())) {
                    const auto [y0, y1] = last_card_spans_[focus_card_idx_];
                    if (y0 < target_scroll_y_)
                        target_scroll_y_ = std::clamp(y0 - 4.0f, 0.0f, grid_max_scroll_);
                    else if (y1 > target_scroll_y_ + last_list_h_)
                        target_scroll_y_ = std::clamp(y1 - last_list_h_ + 4.0f, 0.0f, grid_max_scroll_);
                }
                return perlin::Flow::cancel;
            }
            if (focus_card_idx_ >= 0 && focus_card_idx_ < count) {
                int mod_idx = last_grid_order_[focus_card_idx_];
                if (mod_idx >= 0 && mod_idx < static_cast<int>(modules_.size())) {
                    if (is_ok) {
                        modules_[mod_idx].enabled = !modules_[mod_idx].enabled;
                        save_config();
                        return perlin::Flow::cancel;
                    }
                    if (is_f) {
                        modules_[mod_idx].favorite = !modules_[mod_idx].favorite;
                        modules_[mod_idx].star_pop = 1.0f;
                        save_config();
                        return perlin::Flow::cancel;
                    }
                    if (is_tab || is_s) {
                        selected_module_ = mod_idx;
                        closing_module_ = mod_idx;
                        insp_open_ = true;
                        focus_setting_idx_ = modules_[mod_idx].settings.empty() ? -1 : 0;
                        target_insp_scroll_ = 0.0f;
                        return perlin::Flow::cancel;
                    }
                }
            }
        }
    }
    if ((e.ctrl || ctrl_down_) && (e.key == 'A' || e.key == 'a' || e.key == 'C' || e.key == 'c' || e.key == 'V' || e.key == 'v')) {
        if (std::string* active = active_text_buf()) {
            if (e.key == 'A' || e.key == 'a') {
                text_sel_start_ = 0;
                text_cursor_ = active->size();
            } else if (e.key == 'C' || e.key == 'c') {
                size_t a = std::min(text_sel_start_, text_cursor_);
                size_t b = std::max(text_sel_start_, text_cursor_);
                std::string clip = (a < b && b <= active->size()) ? active->substr(a, b - a) : *active;
                (void)perlin::api::copy_to_clipboard(std::move(clip));
            } else if (e.key == 'V' || e.key == 'v') {
                if (auto r = perlin::api::clipboard_read(); r && !r->value.empty()) {
                    size_t pos = std::min(text_cursor_, active->size());
                    active->insert(pos, r->value);
                    text_cursor_ = text_sel_start_ = pos + r->value.size();
                }
            }
        }
        return perlin::Flow::cancel;
    }
    if (editing_hex_slot_ >= 0 && (e.key == 257 || e.key == 13)) {
        apply_hex_to_slot(editing_hex_slot_, hex_buf_);
        editing_hex_slot_ = -1;
    }
    return perlin::Flow::pass;
}

void PerlexPlugin::onMouseMove(const abi::EventMouseMove& e) {
    if (!menu_open_)
        return;
    auto disp = gfx::display();
    float sc = (last_gw_ > 1.0f && disp && disp->width > 0)
                   ? (static_cast<float>(disp->width) / last_gw_)
                   : static_cast<float>(std::max(1, gui_scale_));
    float nx = e.x / sc;
    float ny = e.y / sc;
    if (std::hypot(nx - last_mx_, ny - last_my_) > 1.5f) {
        focus_card_idx_ = -1;
        focus_setting_idx_ = -1;
    }
    last_mx_ = nx;
    last_my_ = ny;
    const float dy = last_my_ - drag_start_y_;
    const float dx = last_mx_ - drag_start_x_;
    if (mouse_down_ && ch_drawing_ && ch_grid_rect_.contains(last_mx_, last_my_)) {
        const float cell = ch_grid_rect_.w / static_cast<float>(kCrosshairGrid);
        int gx = std::clamp(static_cast<int>((last_mx_ - ch_grid_rect_.x) / cell), 0, kCrosshairGrid - 1);
        int gy = std::clamp(static_cast<int>((last_my_ - ch_grid_rect_.y) / cell), 0, kCrosshairGrid - 1);
        apply_crosshair_pixel(gx, gy, ch_erase_);
    }
    if (mouse_down_ && glint_drawing_ && glint_grid_rect_.contains(last_mx_, last_my_)) {
        const float cell = glint_grid_rect_.w / static_cast<float>(kGlintGrid);
        int gx = std::clamp(static_cast<int>((last_mx_ - glint_grid_rect_.x) / cell), 0, kGlintGrid - 1);
        int gy = std::clamp(static_cast<int>((last_my_ - glint_grid_rect_.y) / cell), 0, kGlintGrid - 1);
        apply_glint_pixel(gx, gy, glint_erase_);
    }
    if (mouse_down_ && std::hypot(dx, dy) > 3.0f)
        drag_moved_ = true;
    if (mouse_down_ && !menu_closing_ && page_ == Page::Cards && !ctx_menu_open_ &&
        !touch_long_press_fired_ && dragging_slider_ < 0 && dragging_theme_slider_ < 0 &&
        dragging_hud_ < 0 && dragging_rail_mod_ < 0 && !dragging_rail_scroll_ && !ch_drawing_ && !glint_drawing_ &&
        grid_max_scroll_ > 1.0f) {
        if (!touch_scrolling_grid_ && std::fabs(dy) > 8.0f && std::fabs(dy) > std::fabs(dx)) {
            touch_scrolling_grid_ = true;
        }
        if (touch_scrolling_grid_) {
            target_scroll_y_ = std::clamp(touch_scroll_start_val_ - dy, 0.0f, grid_max_scroll_);
        }
    }
}

bool PerlexPlugin::allow_cps_click(bool is_left) {
    const float cap_f = setting_float("cps_limiter", is_left ? "Left Click" : "Right Click", is_left ? 16.0f : 24.0f);
    if (cap_f <= 0.5f)
        return true;
    const bool jitter = setting_bool("cps_limiter", "Jitter", false);
    double& next_ms = is_left ? lmb_next_allowed_ms_ : rmb_next_allowed_ms_;
    double& tokens = is_left ? lmb_tokens_ : rmb_tokens_;
    double& last_refill = is_left ? lmb_refill_s_ : rmb_refill_s_;
    const double rate = static_cast<double>(cap_f);
    if (jitter) {
        const double now_ms = now_ * 1000.0;
        if (now_ms < next_ms)
            return false;
        const double base_ms = 1000.0 / rate;
        static uint32_t cps_rng = 0x9E3779B9u;
        cps_rng = cps_rng * 1664525u + 1013904223u;
        const double unit = static_cast<double>(cps_rng & 0xFFFFu) / 65535.0;
        double spread = 0.0;
        if (base_ms < 70.0) {
            float t = std::clamp(static_cast<float>((70.0 - base_ms) / 37.0), 0.0f, 1.5f);
            spread = base_ms * static_cast<double>(std::pow(t, 0.6f)) * 0.65;
        }
        const double iv = std::max(base_ms * 0.35, base_ms + (unit * 1.5 - 1.0) * spread);
        next_ms = now_ms + iv;
        return true;
    }
    if (tokens > rate) tokens = rate;
    const double elapsed = std::max(0.0, now_ - last_refill);
    if (elapsed > 0.0) {
        const double interval_s = 1.0 / rate;
        const double capped = std::min(elapsed, interval_s * 2.0);
        tokens = std::min(rate, tokens + rate * capped);
        last_refill = now_;
    }
    if (tokens < 1.0)
        return false;
    tokens -= 1.0;
    return true;
}

perlin::Flow PerlexPlugin::onMouseButton(const abi::EventMouseButton& e) {
    if (menu_open_ && capturing_steal_key_ && e.down && e.button == 2) {
        if (auto* ss = find_module_mut("skin_stealer")) {
            for (auto& s : ss->settings) {
                if (s.name == "Steal Key") {
                    s.sval = "MB3";
                    break;
                }
            }
        }
        capturing_steal_key_ = false;
        save_config();
        return perlin::Flow::cancel;
    }
    if (!menu_open_) {
        if (e.down && is_enabled("cps_limiter") && (e.button == 0 || e.button == 1)) {
            if (!allow_cps_click(e.button == 0))
                return perlin::Flow::cancel;
        }
        if (e.button == 0)
            lmb_down_ = e.down;
        else if (e.button == 1)
            rmb_down_ = e.down;
        else if (e.button == 2 && e.down && current_screen_ == abi::Screen::None &&
                 is_enabled("skin_stealer") && aim_entity_id_ != 0) {
            std::string sk = setting_text("skin_stealer", "Steal Key", "M");
            if (contains_ci(sk, "MB3") || contains_ci(sk, "MIDDLE") || contains_ci(sk, "MOUSE3")) {
                steal_skin("", aim_entity_id_);
                return perlin::Flow::cancel;
            }
        }
        if (e.down && e.button == 0)
            lmb_clicks_.push_back(now_);
        else if (e.down && e.button == 1)
            rmb_clicks_.push_back(now_);
        return perlin::Flow::pass;
    }
    if (e.button == 0)
        lmb_down_ = e.down;
    else if (e.button == 1)
        rmb_down_ = e.down;
    if (menu_closing_)
        return perlin::Flow::pass;
    float mx = last_mx_;
    float my = last_my_;
    if (e.x > 0.0f || e.y > 0.0f) {
        auto disp = gfx::display();
        float sc = (last_gw_ > 1.0f && disp && disp->width > 0)
                       ? (static_cast<float>(disp->width) / last_gw_)
                       : static_cast<float>(std::max(1, gui_scale_));
        mx = e.x / sc;
        my = e.y / sc;
    }
    if (e.button == 0) {
        mouse_down_ = e.down;
        if (e.down) {
            drag_moved_ = false;
            drag_start_x_ = mx;
            drag_start_y_ = my;
            touch_press_time_ = now_;
            touch_long_press_fired_ = false;
            touch_scrolling_grid_ = false;
            touch_scroll_start_val_ = target_scroll_y_;
            pending_card_toggle_ = -1;
            handle_click(mx, my);
        } else {
            const bool lp_fired = touch_long_press_fired_;
            const bool was_scrolling = touch_scrolling_grid_;
            const int pending_tog = pending_card_toggle_;
            touch_press_time_ = -1.0;
            touch_long_press_fired_ = false;
            touch_scrolling_grid_ = false;
            pending_card_toggle_ = -1;
            bool moved = drag_moved_ || (std::hypot(mx - drag_start_x_, my - drag_start_y_) > 3.0f);
            if (pending_tog >= 0 && pending_tog < static_cast<int>(modules_.size()) &&
                !moved && !lp_fired && !was_scrolling) {
                modules_[pending_tog].enabled = !modules_[pending_tog].enabled;
                save_config();
            }
            if (dragging_rail_mod_ >= 0 && dragging_rail_mod_ < static_cast<int>(modules_.size())) {
                bool on_canvas = theme_cfg_.behavior.rail_right ? (mx < last_gw_ - 34.0f) : (mx > 34.0f);
                if (on_canvas) {
                    auto& rm = modules_[dragging_rail_mod_];
                    rm.enabled = true;
                    rm.hud.z_order = ++top_z_counter_;
                    rm.hud.x = std::clamp(mx - rm.hud.w * rm.hud.scale * 0.5f, 38.0f, std::max(38.0f, last_gw_ - rm.hud.w * rm.hud.scale - 38.0f));
                    rm.hud.y = std::clamp(my - rm.hud.h * rm.hud.scale * 0.5f, 34.0f, std::max(34.0f, last_gh_ - rm.hud.h * rm.hud.scale - 10.0f));
                    selected_module_ = dragging_rail_mod_;
                    closing_module_ = dragging_rail_mod_;
                    insp_open_ = true;
                    target_insp_scroll_ = 0.0f;
                    save_config();
                } else if (!moved) {
                    auto& rm = modules_[dragging_rail_mod_];
                    rm.enabled = !rm.enabled;
                    if (rm.enabled) rm.hud.z_order = ++top_z_counter_;
                    save_config();
                }
                dragging_rail_mod_ = -1;
            }
            if (dragging_hud_ >= 0 && dragging_hud_ < static_cast<int>(modules_.size())) {
                if (moved) {
                    save_config();
                } else if (page_ == Page::Sculpt) {
                    selected_module_ = dragging_hud_;
                    closing_module_ = dragging_hud_;
                    insp_open_ = true;
                    target_insp_scroll_ = 0.0f;
                }
            }
            if (resize_corner_ >= 0 || dragging_theme_slider_ >= 0 || dragging_slider_ >= 0 || ch_drawing_ || glint_drawing_) {
                save_config();
            }
            ch_drawing_ = false;
            glint_drawing_ = false;
            resize_corner_ = -1;
            dragging_hud_ = -1;
            dragging_rail_scroll_ = false;
            resizing_hud_ = -1;
            dragging_slider_ = -1;
            dragging_theme_slider_ = -1;
            dragging_theme_part_ = 0;
        }
    } else if (e.button == 1 && e.down) {
        handle_right_click(mx, my);
    }
    return perlin::Flow::pass;
}

perlin::Flow PerlexPlugin::onMouseWheel(const abi::EventMouseWheel& e) {
    if (!menu_open_) {
        if (is_enabled("disable_mouse_wheel") && current_screen_ == abi::Screen::None)
            return perlin::Flow::cancel;
        return perlin::Flow::pass;
    }
    if (menu_closing_ || import_font_open_)
        return perlin::Flow::cancel;
    const float dir = (e.dy < 0.0f ? 1.0f : (e.dy > 0.0f ? -1.0f : 0.0f));
    const float mult = std::clamp(std::abs(e.dy), 0.5f, 3.0f);
    if (page_ == Page::Sculpt) {
        if (insp_open_ && insp_bounds_.contains(last_mx_, last_my_)) {
            target_insp_scroll_ = std::clamp(target_insp_scroll_ + dir * mult * 32.0f,
                                             -12.0f, std::max(0.0f, insp_max_scroll_) + 12.0f);
            return perlin::Flow::cancel;
        }
        const float rail_x = theme_cfg_.behavior.rail_right ? (last_gw_ - 36.0f) : 4.0f;
        const Rect rail_hit{rail_x - 2.0f, 32.0f, 36.0f, std::max(20.0f, last_gh_ - 36.0f)};
        if (rail_hit.contains(last_mx_, last_my_)) {
            rail_target_scroll_ = std::clamp(rail_target_scroll_ + dir * mult * 32.0f,
                                             -14.0f, std::max(0.0f, rail_max_scroll_) + 14.0f);
            return perlin::Flow::cancel;
        }
        for (auto it = hit_regions_.rbegin(); it != hit_regions_.rend(); ++it) {
            if (it->kind != HitKind::SculptWidget) continue;
            if (it->rect.contains(last_mx_, last_my_) && it->index >= 0 && it->index < static_cast<int>(modules_.size())) {
                auto& m = modules_[it->index];
                float ds = (e.dy > 0.0f) ? 0.08f : ((e.dy < 0.0f) ? -0.08f : 0.0f);
                m.hud.scale = std::clamp(m.hud.scale + ds, 0.5f, 2.5f);
                for (auto& s : m.settings) {
                    if (s.name == "Scale") s.fval = m.hud.scale;
                }
                save_config();
                return perlin::Flow::cancel;
            }
        }
        return perlin::Flow::cancel;
    }
    float step = 38.0f * dir * mult;
    if (selected_module_ >= 0 && insp_open_ && insp_bounds_.contains(last_mx_, last_my_)) {
        target_insp_scroll_ = std::clamp(target_insp_scroll_ + step, -12.0f, std::max(0.0f, insp_max_scroll_) + 12.0f);
    } else if (page_ == Page::Cards) {
        target_scroll_y_ = std::clamp(target_scroll_y_ + step, -16.0f, std::max(0.0f, grid_max_scroll_) + 16.0f);
    }
    return perlin::Flow::cancel;
}

void PerlexPlugin::onScreenButton(const abi::EventScreenButton& e) {
    if (e.id == "perlex.open")
        pending_open_menu_ = true;
}

void PerlexPlugin::onScreenRender(const abi::EventScreenRender& e) {
    current_screen_ = e.screen;
    last_w_ = e.guiWidth;
    last_h_ = e.guiHeight;
    last_gw_ = static_cast<float>(e.guiWidth);
    last_gh_ = static_cast<float>(e.guiHeight);
    last_mx_ = e.mouseX;
    last_my_ = e.mouseY;
    if (mouse_down_ && (std::abs(e.mouseX - drag_start_x_) > 3.0f || std::abs(e.mouseY - drag_start_y_) > 3.0f))
        drag_moved_ = true;

    if (e.screen != abi::Screen::Custom) {
        if (menu_open_ && (escape_consumed_ || esc_down_)) {
            return;
        }
        if (menu_open_) {
            finalize_close_menu();
        }
        return;
    }
    escape_consumed_ = false;
    if (!menu_open_ || !atlas_)
        return;

    // Frame-rate independent animations
    const float kScroll = 1.0f - std::exp(-16.0f * frame_dt_);
    const float kAnim = 1.0f - std::exp(-18.0f * frame_dt_);
    if (menu_closing_) {
        open_anim_ = std::max(0.0f, open_anim_ - frame_dt_ / 0.12f);
        ui_alpha_ = open_anim_ * open_anim_;
        if (open_anim_ <= 0.01f) {
            finalize_close_menu();
            return;
        }
    } else {
        open_anim_ = std::min(1.0f, open_anim_ + frame_dt_ / 0.15f);
        ui_alpha_ = 1.0f - std::pow(1.0f - open_anim_, 3.0f);
    }
    for (auto& m : modules_) {
        if (m.star_pop > 0.0f)
            m.star_pop = std::max(0.0f, m.star_pop - frame_dt_ * 4.5f);
        float mt = m.enabled ? 1.0f : 0.0f;
        m.toggle_anim += (mt - m.toggle_anim) * kAnim;
        if (std::abs(mt - m.toggle_anim) < 0.005f) m.toggle_anim = mt;
        for (auto& s : m.settings) {
            if (s.kind == SettingKind::Bool) {
                float st = s.bval ? 1.0f : 0.0f;
                s.anim += (st - s.anim) * kAnim;
                if (std::abs(st - s.anim) < 0.005f) s.anim = st;
            }
        }
    }
    const float target_split = insp_open_ ? 1.0f : 0.0f;
    const float target_mode = (page_ == Page::Sculpt) ? 1.0f : 0.0f;
    mode_anim_ += (target_mode - mode_anim_) * kAnim;
    if (std::abs(target_mode - mode_anim_) < 0.005f)
        mode_anim_ = target_mode;
    split_anim_ += (target_split - split_anim_) * kAnim;
    if (std::abs(target_split - split_anim_) < 0.004f)
        split_anim_ = target_split;
    if (!insp_open_ && split_anim_ <= 0.02f) {
        selected_module_ = -1;
        closing_module_ = -1;
    }
    const float kBounce = 1.0f - std::exp(-14.0f * frame_dt_);
    auto spring_target = [&](float& tgt, float max_v) {
        if (tgt < 0.0f) {
            tgt += (0.0f - tgt) * kBounce;
            if (std::abs(tgt) < 0.25f) tgt = 0.0f;
        } else if (tgt > max_v) {
            tgt += (max_v - tgt) * kBounce;
            if (std::abs(tgt - max_v) < 0.25f) tgt = max_v;
        }
    };
    spring_target(target_scroll_y_, std::max(0.0f, grid_max_scroll_));
    spring_target(target_insp_scroll_, std::max(0.0f, insp_max_scroll_));
    spring_target(rail_target_scroll_, std::max(0.0f, rail_max_scroll_));
    scroll_y_ += (target_scroll_y_ - scroll_y_) * kScroll;
    insp_scroll_ += (target_insp_scroll_ - insp_scroll_) * kScroll;
    rail_scroll_ += (rail_target_scroll_ - rail_scroll_) * kScroll;
    insp_scroll_ = std::clamp(insp_scroll_, -12.0f, std::max(0.0f, insp_max_scroll_) + 12.0f);

    if (dragging_hud_ >= 0 && dragging_hud_ < static_cast<int>(modules_.size()) && mouse_down_) {
        auto& h = modules_[dragging_hud_].hud;
        float bw = h.w * h.scale;
        float bh = h.h * h.scale;
        float nx = e.mouseX - drag_off_x_;
        float ny = e.mouseY - drag_off_y_;
        if (snap_enabled_) {
            float gs = 4.0f;
            nx = std::round(nx / gs) * gs;
            ny = std::round(ny / gs) * gs;
        }
        h.x = std::clamp(nx, 0.0f, std::max(0.0f, static_cast<float>(e.guiWidth) - bw));
        h.y = std::clamp(ny, 0.0f, std::max(0.0f, static_cast<float>(e.guiHeight) - bh));
    }

    if (resize_corner_ >= 0 && resize_corner_ < 4 && selected_hud_ >= 0 && selected_hud_ < static_cast<int>(modules_.size()) && mouse_down_) {
        auto& mod = modules_[selected_hud_];
        auto& h = mod.hud;
        float dx = std::abs(e.mouseX - resize_anchor_x_);
        float dy = std::abs(e.mouseY - resize_anchor_y_);
        float ns = std::clamp(std::max(dx / std::max(8.0f, h.w), dy / std::max(8.0f, h.h)), 0.5f, 2.5f);
        float nw = h.w * ns;
        float nh = h.h * ns;
        float nx = (resize_corner_ == 0 || resize_corner_ == 3) ? (resize_anchor_x_ - nw) : resize_anchor_x_;
        float ny = (resize_corner_ == 0 || resize_corner_ == 1) ? (resize_anchor_y_ - nh) : resize_anchor_y_;
        h.x = std::clamp(nx, 0.0f, std::max(0.0f, static_cast<float>(e.guiWidth) - nw));
        h.y = std::clamp(ny, 0.0f, std::max(0.0f, static_cast<float>(e.guiHeight) - nh));
        h.scale = ns;
        for (auto& s : mod.settings) {
            if (s.name == "Scale") s.fval = ns;
        }
    }

    if (resizing_hud_ >= 0 && resizing_hud_ < static_cast<int>(modules_.size()) && mouse_down_) {
        auto& h = modules_[resizing_hud_].hud;
        float new_w = std::max(24.0f, e.mouseX - h.x);
        h.scale = std::clamp(new_w / std::max(16.0f, h.w), 0.5f, 2.5f);
    }

    if (dragging_theme_part_ > 0 && mouse_down_) {
        handle_theme_drag(e.mouseX, e.mouseY);
    }

    if (dragging_theme_slider_ >= 0 && mouse_down_ && active_theme_slider_rect_.w > 1.0f) {
        float t = std::clamp((e.mouseX - active_theme_slider_rect_.x) / active_theme_slider_rect_.w, 0.0f, 1.0f);
        if (dragging_theme_slider_ < 10) {
            if (dragging_theme_slider_ == 0) theme_cfg_.palette.global_alpha = 0.25f + t * 0.75f;
            else if (dragging_theme_slider_ == 1) theme_cfg_.style.border_width = 0.5f + t * 2.5f;
            else if (dragging_theme_slider_ == 2) theme_cfg_.style.radius = t * 12.0f;
            else if (dragging_theme_slider_ == 3) ui_scale_ = 0.70f + t * 0.60f;
        } else {
            int cs = dragging_theme_slider_ - 10;
            if (cs == 0) theme_cfg_.context_menu.radius = t * 12.0f;
            else if (cs == 1) theme_cfg_.context_menu.item_height = 14.0f + t * 12.0f;
            else if (cs == 2) theme_cfg_.context_menu.width = 96.0f + t * 84.0f;
            else if (cs == 3) theme_cfg_.palette.dim_alpha = t * 0.85f;
        }
        theme_cfg_.apply_to_palette();
    }

    if (dragging_rail_mod_ >= 0 && mouse_down_) {
        bool in_rail_col = theme_cfg_.behavior.rail_right ? (e.mouseX >= e.guiWidth - 36.0f) : (e.mouseX <= 36.0f);
        if (in_rail_col && std::abs(e.mouseY - drag_start_y_) > 6.0f && std::abs(e.mouseX - drag_start_x_) < 8.0f) {
            dragging_rail_mod_ = -1;
            dragging_rail_scroll_ = true;
            rail_scroll_start_y_ = drag_start_y_;
            rail_scroll_start_val_ = rail_target_scroll_;
        }
    }

    if (dragging_rail_scroll_ && mouse_down_) {
        float dy = drag_start_y_ - e.mouseY;
        rail_target_scroll_ = std::clamp(rail_scroll_start_val_ + dy, -14.0f, std::max(0.0f, rail_max_scroll_) + 14.0f);
    }

    if (page_ == Page::Cards && !menu_closing_ && (now_ - last_blur_time_ >= 0.05 || now_ < last_blur_time_)) {
        last_blur_time_ = now_;
        apply_post_effects();
    }

    if (dragging_slider_ >= 0 && selected_module_ >= 0 && mouse_down_) {
        auto& s = modules_[selected_module_].settings[dragging_slider_];
        if (s.kind == SettingKind::Float && active_slider_rect_.w > 1.0f) {
            float t = std::clamp((e.mouseX - active_slider_rect_.x) / active_slider_rect_.w, 0.0f, 1.0f);
            s.fval = s.fmin + t * (s.fmax - s.fmin);
            if (s.name == "Scale" && modules_[selected_module_].hud.is_hud)
                modules_[selected_module_].hud.scale = s.fval;
        }
    }

    hit_regions_.clear();
    auto disp = gfx::display();
    gfx_scale_ = (e.guiWidth > 0 && disp && disp->width > 0)
                     ? (static_cast<float>(disp->width) / static_cast<float>(e.guiWidth))
                     : static_cast<float>(std::max(1, gui_scale_));
    dl_.clear();
    dl_.batch(atlas_.id(), 0, 0,
              static_cast<float>(e.guiWidth) * gfx_scale_,
              static_cast<float>(e.guiHeight) * gfx_scale_);
    render_modal_gfx(e.guiWidth, e.guiHeight);
    if (menu_closing_)
        hit_regions_.clear();
    (void)gfx::submit(kMenuLayer, abi::kGfxScreenZ + 20, dl_);
}

std::string* PerlexPlugin::active_text_buf() {
    if (import_font_input_focused_) return &import_font_input_;
    if (editing_hex_slot_ >= 0) return &hex_buf_;
    if (editing_setting_mod_ >= 0 && editing_setting_idx_ >= 0)
        return &modules_[editing_setting_mod_].settings[editing_setting_idx_].sval;
    if (editing_slider_mod_ >= 0 && editing_slider_idx_ >= 0) return &slider_buf_;
    if (search_focused_) return &search_;
    return nullptr;
}

std::string& PerlexPlugin::crosshair_bitmap_mut() {
    static std::string fallback;
    auto* m = find_module_mut("crosshair");
    if (!m) {
        if (fallback.size() != static_cast<size_t>(kCrosshairGrid * kCrosshairGrid))
            fallback.assign(kCrosshairGrid * kCrosshairGrid, '0');
        return fallback;
    }
    for (auto& s : m->settings) {
        if (s.name == "Bitmap") {
            const size_t total = static_cast<size_t>(kCrosshairGrid * kCrosshairGrid);
            if (s.sval.size() != total) {
                s.sval.assign(total, '0');
                const int mid = kCrosshairGrid / 2;
                for (int d = 2; d <= 5; ++d) {
                    s.sval[mid * kCrosshairGrid + (mid - d)] = '1';
                    s.sval[mid * kCrosshairGrid + (mid + d)] = '1';
                    s.sval[(mid - d) * kCrosshairGrid + mid] = '1';
                    s.sval[(mid + d) * kCrosshairGrid + mid] = '1';
                }
            }
            return s.sval;
        }
    }
    if (fallback.size() != static_cast<size_t>(kCrosshairGrid * kCrosshairGrid))
        fallback.assign(kCrosshairGrid * kCrosshairGrid, '0');
    return fallback;
}

void PerlexPlugin::apply_crosshair_pixel(int gx, int gy, bool erase) {
    if (gx < 0 || gy < 0 || gx >= kCrosshairGrid || gy >= kCrosshairGrid)
        return;
    std::string& bmp = crosshair_bitmap_mut();
    const char val = erase ? '0' : '1';
    const int mx = (kCrosshairGrid - 1) - gx;
    const int my = (kCrosshairGrid - 1) - gy;
    bmp[gy * kCrosshairGrid + gx] = val;
    if (ch_sym_x_) bmp[gy * kCrosshairGrid + mx] = val;
    if (ch_sym_y_) bmp[my * kCrosshairGrid + gx] = val;
    if (ch_sym_x_ && ch_sym_y_) bmp[my * kCrosshairGrid + mx] = val;
}

std::string& PerlexPlugin::glint_bitmap_mut() {
    auto* m = find_module_mut("glint_colorizer");
    if (m) {
        for (auto& s : m->settings) {
            if (s.name == "Custom Texture") {
                if (s.sval.size() != static_cast<size_t>(kGlintGrid * kGlintGrid))
                    s.sval.assign(kGlintGrid * kGlintGrid, '0');
                return s.sval;
            }
        }
    }
    if (glint_bitmap_.size() != static_cast<size_t>(kGlintGrid * kGlintGrid))
        glint_bitmap_.assign(kGlintGrid * kGlintGrid, '0');
    return glint_bitmap_;
}

void PerlexPlugin::apply_glint_pixel(int gx, int gy, bool erase) {
    if (gx < 0 || gy < 0 || gx >= kGlintGrid || gy >= kGlintGrid)
        return;
    std::string& bmp = glint_bitmap_mut();
    const char val = erase ? '0' : '1';
    const int mx = (kGlintGrid - 1) - gx;
    const int my = (kGlintGrid - 1) - gy;
    bmp[gy * kGlintGrid + gx] = val;
    if (glint_sym_x_) bmp[gy * kGlintGrid + mx] = val;
    if (glint_sym_y_) bmp[my * kGlintGrid + gx] = val;
    if (glint_sym_x_ && glint_sym_y_) bmp[my * kGlintGrid + mx] = val;
}

Rgba PerlexPlugin::lerp_rgba(Rgba a, Rgba b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        static_cast<uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<uint8_t>(a.b + (b.b - a.b) * t),
        static_cast<uint8_t>(a.a + (b.a - a.a) * t),
    };
}
} // namespace perlex

PERLIN_REGISTER(perlex::PerlexPlugin)
