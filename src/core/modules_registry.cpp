#include "core/modules_registry.hpp"

namespace perlex {

std::vector<ModuleDef> build_modules() {
    auto add = [](std::vector<ModuleDef>& out, std::string_view id, std::string_view name,
                  std::string_view desc, std::string_view icon, Category cat, Compat compat,
                  bool enabled, bool fav, bool is_hud, float hx, float hy, float hw, float hh) {
        ModuleDef m{};
        m.id = id;
        m.name = name;
        m.desc = desc;
        m.icon = icon;
        m.category = cat;
        m.compat = compat;
        m.enabled = enabled;
        m.favorite = fav;
        m.hud = {is_hud, hx, hy, hw, hh, 1.0f};
        if (is_hud || id == "toggle_sprint" || id == "toggle_sneak") {
            m.settings.push_back({"Show BG", SettingKind::Bool, false, 0.0f, 0.0f, 1.0f});
            m.settings.push_back({"Scale", SettingKind::Float, false, 1.0f, 0.5f, 2.0f});
        }
        out.push_back(std::move(m));
    };

    std::vector<ModuleDef> v;
    v.reserve(112);

    // HUD
    add(v, "fps", "FPS", "Frames per second readout", "fps.png", Category::HUD, Compat::Yes, true, false, true, 10, 10, 72, 20);
    add(v, "cps", "CPS", "Left/right clicks per second", "keystrokes.png", Category::HUD, Compat::Yes, true, false, true, 10, 36, 76, 20);
    add(v, "keystrokes", "Keystrokes", "WASD & mouse key overlay", "keyboard.png", Category::HUD, Compat::Yes, false, false, true, 10, 66, 86, 54);
    add(v, "coords", "Coordinates", "Player XYZ position & facing", "coords.png", Category::HUD, Compat::Yes, true, false, true, 10, 128, 128, 20);
    add(v, "direction", "DirectionHUD", "Horizontal compass strip", "compass.png", Category::HUD, Compat::Yes, false, false, true, 220, 10, 120, 20);
    add(v, "ping", "Ping Counter", "Server latency in ms", "ping.png", Category::HUD, Compat::Yes, false, false, true, 90, 10, 76, 20);
    add(v, "clock", "Clock", "Real-world or in-game clock", "time.png", Category::HUD, Compat::Yes, false, false, true, 90, 36, 84, 20);
    add(v, "stopwatch", "Stopwatch", "Elapsed timer (F8 toggle, /sw reset)", "time.png", Category::HUD, Compat::Yes, false, false, true, 90, 62, 88, 20);
    add(v, "combo", "Combo", "Consecutive melee hits", "sword.png", Category::HUD, Compat::Yes, false, false, true, 174, 36, 96, 20);
    add(v, "potion_effects", "PotionHUD", "Active status effects", "potion.png", Category::HUD, Compat::Yes, false, false, true, 10, 232, 110, 40);
    add(v, "inventory_hud", "Inventory HUD", "Compact inventory preview", "grid.png", Category::HUD, Compat::Yes, false, false, true, 220, 220, 144, 54);
    add(v, "arrow_counter", "Arrow Counter", "Shows remaining arrows in inventory", "block.png", Category::HUD, Compat::Yes, false, false, true, 10, 260, 88, 20);
    add(v, "speedometer", "Speed Display", "Horizontal speed in b/s", "speed.png", Category::HUD, Compat::Yes, false, false, true, 10, 310, 88, 20);
    add(v, "server_ip", "IP Display", "Current server address badge", "info.png", Category::HUD, Compat::Yes, false, false, true, 106, 310, 110, 20);
    add(v, "waila", "WAILA", "Shows the name of the block you are looking at", "block.png", Category::HUD, Compat::Yes, false, false, true, 240, 10, 110, 20);
    add(v, "break_progress", "Break Progress", "Shows block breaking progress bar or percentage", "block.png", Category::HUD, Compat::Yes, false, false, true, 240, 36, 96, 20);
    add(v, "entity_counter", "Entity Counter", "Counts loaded entities around you", "skull.png", Category::HUD, Compat::Yes, false, false, true, 10, 370, 88, 20);
    add(v, "experience_info", "Experience Info", "Displays XP level and progress", "star_on.png", Category::HUD, Compat::Yes, false, false, true, 106, 370, 88, 20);
    add(v, "height_limit", "Height Limit Warning", "Warns when near the build ceiling", "coords.png", Category::HUD, Compat::Yes, false, false, true, 202, 370, 112, 20);
    add(v, "saturation_hud", "Saturation HUD", "Displays food and saturation levels", "hunger.png", Category::HUD, Compat::Yes, false, false, true, 10, 396, 96, 20);
    add(v, "totem_counter", "Totem Counter", "Counts totems in inventory and offhand", "shield.png", Category::HUD, Compat::Yes, false, false, true, 112, 396, 88, 20);
    add(v, "pot_counter", "Pot Counter", "Counts splash potions in inventory", "potion.png", Category::HUD, Compat::Yes, false, false, true, 206, 396, 84, 20);
    add(v, "session_stats", "Session Stats", "Tracks session time, distance, jumps, and speed", "time.png", Category::HUD, Compat::Yes, false, false, true, 10, 422, 130, 34);
    add(v, "pack_display", "Pack Display", "Lists active resource packs on screen", "folder.png", Category::HUD, Compat::Yes, false, false, true, 146, 422, 128, 28);
    add(v, "subtitles", "Subtitles", "Directional captions for nearby sounds", "sound.png", Category::HUD, Compat::Yes, false, false, true, 280, 422, 120, 34);
    add(v, "mouse_strokes", "Mouse Strokes", "Visualizes mouse look delta with a fading trail", "cursor.png", Category::HUD, Compat::Yes, false, false, true, 100, 66, 64, 64);
    add(v, "tnt_timer", "TNT Timer", "Shows remaining fuse seconds above primed TNT", "time.png", Category::HUD, Compat::Yes, false, false, true, 260, 260, 96, 20);
    add(v, "durability_alert", "Durability Warning", "Warns when held item durability gets low", "shield.png", Category::HUD, Compat::Yes, true, false, false, 0, 0, 0, 0);
    add(v, "smooth_hotbar", "Smooth Hotbar", "Smoothly slides the hotbar selection indicator", "grid.png", Category::HUD, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "item_tracker", "Item Tracker", "Shows items picked up and dropped by you", "block.png", Category::HUD, Compat::Yes, false, false, true, 10, 462, 132, 34);
    add(v, "item_restock_alert", "Item Restock Alert", "Reminds you when a watched item runs low", "bell.png", Category::HUD, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Combat
    add(v, "reach_display", "Reach Counter", "Last melee hit distance", "reach.png", Category::Combat, Compat::Yes, false, false, true, 174, 10, 96, 20);
    add(v, "jump_reset", "Jump Reset Timer", "Shows jump-reset timing indicator", "time.png", Category::Combat, Compat::Yes, false, false, true, 10, 286, 88, 20);
    add(v, "cps_limiter", "CPS Limiter", "Hard-cap LMB/RMB clicks per second", "keystrokes.png", Category::Combat, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "hit_ping", "Hit Ping", "Displays server hit confirmation latency", "ping.png", Category::Combat, Compat::Yes, false, false, true, 174, 62, 92, 20);
    add(v, "opponent_reach", "Opponent Reach", "Estimates distance of incoming melee hits", "reach.png", Category::Combat, Compat::Yes, false, false, true, 174, 88, 104, 20);
    add(v, "crystal_optimizer", "Crystal Optimizer", "Removes attacked end crystals locally for faster PvP", "sword.png", Category::Combat, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "instant_hurt_animation", "Instant Hurt Animation", "Starts hurt flash on hit immediately", "heart.png", Category::Combat, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Movement
    add(v, "bow_sensitivity", "Bow Sensitivity", "Adjust sensitivity while drawing a bow", "crosshair.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "toggle_sprint", "Toggle Sprint", "Latch sprint state on press", "sprint.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "toggle_sneak", "Toggle Sneak", "Latch sneak state on press", "lock.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "autosprint", "AutoSprint", "Automatically sprints while moving forward", "sprint.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "null_movement", "Null Movement", "Prioritizes latest pressed opposing movement key", "keyboard.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "freelook", "FreeLook", "Look around freely without turning your aim", "camera.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "snaplook", "SnapLook", "Quickly look behind you while holding a key", "camera.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "sensitivity_mult", "Sensitivity Multiplier", "Scales mouse sensitivity uniformly", "cursor.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "disable_mouse_wheel", "Disable Mouse Wheel", "Disables mouse wheel hotbar scrolling", "cursor.png", Category::Movement, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "quick_commands", "Command Hotkey", "Runs saved command groups from hotkeys", "keyboard.png", Category::Input, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "auto_text", "Text Hotkey", "Sends saved chat lines from hotkeys", "chat.png", Category::Input, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Visual
    add(v, "fullbright", "Fullbright", "Boost gamma / night brightness", "fullbright.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "low_health", "Low Health", "Shows a red vignette warning at low health", "heart.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "chunk_borders", "Chunk Border", "Show chunk boundary lines", "grid.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "block_outline", "Block Outline", "Custom wireframe outline and overlay on targeted block", "block.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "crosshair", "Custom Crosshair", "Custom HUD crosshair", "crosshair.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "hitbox", "Hitbox", "Entity bounding box outlines", "block.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "nametags", "Nametags", "Customize nametag scale, height, background, self tag & custom name", "tag.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "fov_changer", "FOV Changer", "Override base camera FOV", "fov.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "view_bobbing", "Minimal View Bobbing", "Scale hand/camera bobbing", "physics.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "gui_scale_mod", "GUI Scale", "Custom in-game GUI scale override", "grid.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "cinematic_camera", "Cinematic Camera", "Smooths camera look with optional letterbox bars", "camera.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "elytra_roll", "Elytra Roll", "Banks the camera into turns while gliding", "camera.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "color_saturation", "Color Saturation", "Post-process color saturation, contrast & brightness", "invert.png", Category::Visual, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Render
    add(v, "env_changer", "Time & Weather", "Override time, weather & snowfall", "cloud.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "flow", "Flow", "Smooth first-person swing curves and subtle motion", "sword.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "hurt_color", "Hurt Color", "Customize damage tint color on skin and armor", "heart.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "glint_colorizer", "Glint Colorizer", "Customize enchantment glint color, opacity, speed, scale, and texture", "star_on.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "skin_stealer", "Skin Stealer", "Copy another player's skin onto yourself (/skin <name>)", "eye.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "item_physics", "Item Physics", "Rotate dropped items on ground", "physics.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "movement_trail", "Movement Trail", "Leaves a fading 3D trail behind your path", "waypoint.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "swing_animations", "Swing Animations", "Customizes first-person swing animation speed", "sword.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "view_model", "View Model", "Adjusts position, tilt, scale, and left-hand pose", "eye.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "waypoints", "Waypoints", "Named world beacon markers", "waypoint.png", Category::Render, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Server
    add(v, "auto_gg", "Auto GG", "Send GG on match end", "chat.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "death_logger", "Death Logger", "Logs death coordinates to chat and optional death waypoint", "skull.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "player_notifier", "Player Notifier", "Alerts you when watched players join the server", "bell.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "hive_connection", "Hive Connection", "Queries Hive /connection and shows server region", "info.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "hive_statistics", "Hive Statistics", "Tracks and displays Hive mini-game stats", "list.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "hive_utils", "Hive Utils", "Hive auto-requeue and map vote helpers", "mods.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "zeqa_utils", "Zeqa Utils", "Auto-accepts selected Zeqa duel invitations", "sword.png", Category::Server, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Utility
    add(v, "auto_perspective", "Auto Perspective", "Switch perspective automatically on actions", "camera.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "chat_enter_behavior", "Chat Enter Behavior", "Controls whether chat stays open after sending", "chat.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "clear_chat", "Clear Chat History", "Clears local chat lines with a hotkey or /clearchat", "chat.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "chat_compact", "Compact Chat", "Deduplicate repeated messages", "chat.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "discord_rpc", "Discord RPC", "Displays Perlex Rich Presence status on Discord", "info.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "eye_break", "Eye Break", "Reminds you to rest your eyes every 20 minutes", "time.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "message_logger", "Message Logger", "Saves incoming chat messages to perlex_chat_log.txt", "chat.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "mute_chat", "Mute Chat", "Hides incoming chat messages while enabled", "bell.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "nick", "Nick", "Overrides your local displayed name and nametag", "tag.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);
    add(v, "stream_mode", "Stream Mode", "Hide server IP & sensitive info", "lock.png", Category::Utility, Compat::Yes, false, false, false, 0, 0, 0, 0);

    // Data-driven parity: clear 1-2 sentence descriptions + SPEC.md settings (Bool/Float/Choice)
    struct SpecExtra {
        std::string_view id;
        std::string_view desc;
        std::vector<Setting> extra;
    };
    auto apply_spec = [&](std::vector<SpecExtra> list) {
        for (auto& e : list) {
            for (auto& m : v) {
                if (m.id == e.id) {
                    if (!e.desc.empty())
                        m.desc = e.desc;
                    for (auto& s : e.extra) {
                        bool replaced = false;
                        for (auto& existing : m.settings) {
                            if (existing.name == s.name) {
                                existing = s;
                                replaced = true;
                                break;
                            }
                        }
                        if (!replaced)
                            m.settings.push_back(s);
                    }
                    break;
                }
            }
        }
    };

    auto bool_s = [](std::string_view n, bool v0) -> Setting {
        return {n, SettingKind::Bool, v0, 0.0f, 0.0f, 1.0f, {}, 0, {}};
    };
    auto float_s = [](std::string_view n, float v0, float mn, float mx) -> Setting {
        return {n, SettingKind::Float, false, v0, mn, mx, {}, 0, {}};
    };
    auto choice_s = [](std::string_view n, std::vector<std::string_view> ch, int idx = 0) -> Setting {
        return {n, SettingKind::Choice, false, 0.0f, 0.0f, 1.0f, std::move(ch), idx, {}};
    };
    auto text_s = [](std::string_view n, std::string def) -> Setting {
        return {n, SettingKind::Text, false, 0.0f, 0.0f, 1.0f, {}, 0, std::move(def)};
    };
    auto color_s = [](std::string_view n, Rgba c0) -> Setting {
        Setting s{n, SettingKind::Color, false, 0.0f, 0.0f, 1.0f, {}, 0, {}};
        s.color_val = c0;
        return s;
    };

    for (auto& m : v) {
        m.enabled = false;
        if (m.id == "freelook") {
            m.bind_key = "F";
            m.hold_mode = true;
        } else if (m.id == "snaplook") {
            m.bind_key = "V";
            m.hold_mode = true;
        }
        if ((m.hud.is_hud || m.id == "toggle_sprint" || m.id == "toggle_sneak") && m.id != "crosshair") {
            m.settings.push_back(choice_s("Font", {"AdwaitaSans", "AdwaitaMono", "JetBrainsMono", "Minecraft"}, 0));
            m.settings.push_back(color_s("Text Color", Rgba{244, 244, 245, 255}));
            m.settings.push_back(bool_s("Text Chroma", false));
            m.settings.push_back(color_s("BG Color", Rgba{14, 14, 18, 175}));
            m.settings.push_back(bool_s("BG Chroma", false));
            m.settings.push_back(bool_s("Border", false));
            m.settings.push_back(float_s("Border Width", 1.0f, 0.5f, 4.0f));
            m.settings.push_back(color_s("Border Color", Rgba{46, 46, 52, 220}));
            m.settings.push_back(bool_s("Border Chroma", false));
            m.settings.push_back(bool_s("Shadow", true));
            m.settings.push_back(float_s("Padding", 6.0f, 2.0f, 12.0f));
            if (m.id == "fps") m.settings.push_back(text_s("Format", "FPS: {value}"));
            else if (m.id == "cps") m.settings.push_back(text_s("Format", "CPS: {lmb} | {rmb}"));
            else if (m.id == "ping") m.settings.push_back(text_s("Format", "Ping: {value} ms"));
            else if (m.id == "coords") m.settings.push_back(text_s("Format", "{D} X: {X} Y: {Y} Z: {Z}"));
            else if (m.id == "clock") m.settings.push_back(text_s("Format", "Time: {value}"));
            else if (m.id == "speedometer") m.settings.push_back(text_s("Format", "Speed: {value} m/s"));
            else if (m.id == "reach_display") m.settings.push_back(text_s("Format", "Reach: {value}"));
            else if (m.id == "combo") m.settings.push_back(text_s("Format", "Combo: {value}"));
            else if (m.id == "server_ip") m.settings.push_back(text_s("Format", "IP: {value}"));
            else if (m.id == "stopwatch") m.settings.push_back(text_s("Format", "Stopwatch: {value}"));
            else if (m.id == "arrow_counter") m.settings.push_back(text_s("Format", "Arrows: {value}"));
            else if (m.id == "toggle_sprint") m.settings.push_back(text_s("Format", "{state} ({status})"));
            else if (m.id == "toggle_sneak") m.settings.push_back(text_s("Format", "{state} ({status})"));
        }
    }

    apply_spec({
        {"fps", "Displays your current frames per second or frametime on the HUD.", {bool_s("Frametime Mode", false), float_s("Moving Average", 16.0f, 0.0f, 120.0f), bool_s("Decimals", false), bool_s("Spoof FPS", false), float_s("Spoofer", 1.0f, 1.0f, 10.0f)}},
        {"cps", "Tracks left and right mouse clicks per second over a rolling 1-second window.", {}},
        {"keystrokes", "Shows live WASD, Space, and mouse button presses on your HUD.", {float_s("Key Size", 1.0f, 0.6f, 1.8f), float_s("Key Spacing", 2.0f, 0.0f, 6.0f), float_s("Highlight Speed", 12.0f, 1.0f, 30.0f), bool_s("Pressed Glow", false), bool_s("Pressed Text Shadow", false), bool_s("Show Mouse", true), bool_s("Show Space", true), float_s("Spacebar Width", 1.0f, 0.3f, 1.0f), bool_s("Show CPS", true), text_s("W Key", "W"), text_s("A Key", "A"), text_s("S Key", "S"), text_s("D Key", "D"), text_s("LMB Text", "LMB"), text_s("RMB Text", "RMB"), text_s("LMB CPS Text", "{value} CPS"), text_s("RMB CPS Text", "{value} CPS"), color_s("Pressed Color", Rgba{228, 228, 231, 210}), color_s("Pressed Text Color", Rgba{18, 18, 22, 255})}},
        {"coords", "Displays your XYZ coordinates, facing direction, dimension, and optional Nether conversion.", {bool_s("Show Decimals", true), float_s("Decimals", 2.0f, 0.0f, 6.0f), bool_s("Vertical Mode", false), bool_s("Show Facing", true), bool_s("Show Movement Direction", false), bool_s("Show Y Movement Direction", false), bool_s("Show Dimension", false), bool_s("Show Nether", false), bool_s("Compact", false)}},
        {"direction", "Renders a compass heading strip with cardinal/ordinal ticks and yaw angle.", {float_s("Pixels Per Degree", 1.5f, 0.6f, 3.0f), float_s("Width", 180.0f, 90.0f, 300.0f), bool_s("Wrap Fade", true), bool_s("Show Scales", true), bool_s("More Scales", true), bool_s("Show Cardinal Letters", true), bool_s("Show Ordinal Letters", true), bool_s("Show Waypoints", true), bool_s("Show Degrees", true), float_s("Degrees Decimals", 1.0f, 0.0f, 2.0f), color_s("Cardinal Scale Color", Rgba{250, 250, 250, 255}), color_s("Ordinal Scale Color", Rgba{184, 184, 184, 255}), color_s("Cardinal Text Color", Rgba{250, 250, 250, 255}), color_s("Ordinal Text Color", Rgba{184, 184, 184, 255}), color_s("Degrees Text Color", Rgba::white)}},
        {"ping", "Displays your current round-trip latency to the server in milliseconds.", {bool_s("Color By Ping", true), bool_s("Spoof Ping", false), float_s("Spoofer", 1.0f, 1.0f, 10.0f)}},
        {"clock", "Shows either the in-game world clock or your local 24h/12h time.", {bool_s("24 Hour Format", false), bool_s("In Game Time Mode", false), bool_s("Show Date", true), bool_s("4 Letter Year", false), bool_s("Show Time Before Date", false), bool_s("mm/dd/yyyy mode", false), float_s("Timezone Offset (h)", 0.0f, -12.0f, 14.0f)}},
        {"stopwatch", "Measures elapsed time with millisecond precision. Press F8 or run /sw to toggle or reset.", {bool_s("Show MS", true), bool_s("Allow Resetting While Running", false), color_s("Running Color", Rgba{52, 211, 153, 255}), color_s("Paused Color", Rgba{251, 191, 36, 255}), color_s("Default Color", Rgba{250, 250, 250, 255})}},
        {"reach_display", "Shows the exact distance in blocks of your most recent melee attack.", {float_s("Hold (s)", 2.5f, 0.5f, 8.0f), float_s("Decimals", 2.0f, 1.0f, 3.0f)}},
        {"combo", "Counts consecutive melee hits landed before the idle timer resets.", {float_s("Reset (s)", 3.0f, 1.0f, 10.0f), bool_s("Count to Negatives", false)}},
        {"potion_effects", "Lists active status effects, amplifier levels, and remaining duration timers.", {bool_s("Show Text", true), bool_s("Show Effect Name", true), bool_s("Use Roman Numerals", true), bool_s("Roman Numerals After V", true), float_s("Expiring Below (s)", 5.0f, 0.0f, 60.0f), bool_s("Bottom Up", false), bool_s("Row Background", false), color_s("Expiring Color", Rgba{255, 85, 85, 255}), color_s("Row Background Color", Rgba{40, 40, 44, 140})}},
        {"inventory_hud", "Displays a compact preview grid of your inventory and hotbar slots.", {bool_s("Show Hotbar", true), float_s("Opacity", 0.75f, 0.2f, 1.0f)}},
        {"arrow_counter", "Shows the total number of arrows remaining in your inventory.", {bool_s("Only When Holding Bow", false)}},
        {"jump_reset", "Measures timing between taking damage and pressing jump for knockback reduction.", {float_s("Delay (ms)", 50.0f, 0.0f, 250.0f), float_s("Window (ms)", 150.0f, 25.0f, 300.0f), float_s("Feedback (s)", 1.0f, 0.25f, 3.0f)}},
        {"speedometer", "Calculates your live horizontal movement speed in blocks per second.", {bool_s("Show Peak", false), float_s("Decimals", 2.0f, 0.0f, 3.0f), bool_s("Show Graph", false), float_s("Graph Height", 34.0f, 18.0f, 70.0f), bool_s("Graph Auto Scale", true), float_s("Graph Speed Ceiling", 12.0f, 4.0f, 40.0f), color_s("Graph Color", Rgba{82, 217, 255, 255}), bool_s("Graph Chroma", false)}},
        {"server_ip", "Displays the connected server address on your HUD.", {bool_s("Show Port", false)}},
        {"crosshair", "Draws a customizable crosshair reticle at screen center and hides the vanilla crosshair.", {choice_s("Style", {"Plus", "Dot", "Cross", "Circle", "T-Shape", "Custom"}, 0), float_s("Size", 6.0f, 1.0f, 24.0f), float_s("Gap", 2.0f, 0.0f, 12.0f), float_s("Thickness", 1.5f, 0.5f, 6.0f), bool_s("Outline", true), bool_s("Render in Third Person", false), bool_s("Highlight on Entity", false), bool_s("Aim-State Colors", false), color_s("Default Color", Rgba{250, 250, 250, 220}), bool_s("Default RGB", false), color_s("Enemy Color", Rgba{255, 40, 40, 255}), bool_s("Enemy RGB", false), color_s("Nothing Color", Rgba{250, 250, 250, 220}), bool_s("Nothing RGB", false), color_s("Block Color", Rgba{250, 250, 250, 220}), bool_s("Block RGB", false), color_s("Entity Color", Rgba{255, 40, 40, 255}), bool_s("Entity RGB", false), text_s("Bitmap", "")}},
        {"hitbox", "Renders 3D entity bounding boxes, eye lines, and look vectors.", {bool_s("2D Mode", false), float_s("Thickness", 1.5f, 0.5f, 5.0f), float_s("Opacity", 1.0f, 0.1f, 1.0f), bool_s("Eye Line", true), bool_s("Look Direction", true), float_s("Look Line Length", 2.0f, 0.5f, 6.0f), bool_s("Show Self", false), bool_s("All Entities", true), color_s("Hitbox Color", Rgba::white), bool_s("Hitbox RGB", false), bool_s("Highlight Aimed Entity", false), color_s("Aimed Entity Color", Rgba{255, 40, 40, 255}), bool_s("Aimed Entity RGB", false), color_s("Eye Line Color", Rgba{255, 40, 40, 255}), bool_s("Eye Line RGB", false), color_s("Look Direction Color", Rgba{56, 189, 248, 255}), bool_s("Look Direction RGB", false), bool_s("Gradient Mode", false), color_s("Gradient Color", Rgba{168, 85, 247, 255}), float_s("Gradient Speed", 1.0f, 0.0f, 5.0f)}},
        {"auto_gg", "Automatically sends a configurable GG message in chat when a match ends.", {text_s("Text", "GG"), float_s("Delay (s)", 0.5f, 0.0f, 3.0f)}},
        {"cps_limiter", "Smoothly caps LMB/RMB clicks per second using a token bucket with optional jitter.", {float_s("Left Click", 16.0f, 0.0f, 100.0f), float_s("Right Click", 24.0f, 0.0f, 100.0f), bool_s("Jitter", false)}},
        {"toggle_sprint", "Latches sprint on a single key press instead of holding the sprint key.", {bool_s("Show HUD", true), bool_s("Keep In Air", true), text_s("Sprint Text", "Sprinting"), text_s("Walk Text", "Standing"), text_s("Toggle On", "Toggled"), text_s("Toggle Off", "Vanilla")}},
        {"toggle_sneak", "Latches sneak on a single key press instead of holding the sneak key.", {bool_s("Show HUD", true), text_s("Sneak Text", "Sneaking"), text_s("Toggle On", "Toggled"), text_s("Toggle Off", "Vanilla")}},
        {"freelook", "Look around freely without turning your aim. Defaults to Hold on F.", {choice_s("Freelook View Mode", {"1st Person", "3rd Person Back", "3rd Person Front"}, 1)}},
        {"fov_changer", "Overrides your base camera field of view.", {float_s("FOV Value", 90.0f, 30.0f, 150.0f), bool_s("Dynamic FOV", true)}},
        {"auto_perspective", "Automatically switches camera perspective when gliding, swimming, or riding.", {bool_s("Elytra", true), choice_s("Elytra Perspective", {"1st Person", "3rd Person Back", "3rd Person Front"}, 1), bool_s("Swimming", false), choice_s("Swimming Perspective", {"1st Person", "3rd Person Back", "3rd Person Front"}, 1), bool_s("Riding", false), choice_s("Riding Perspective", {"1st Person", "3rd Person Back", "3rd Person Front"}, 1)}},
        {"view_bobbing", "Scales viewmodel hand and camera bobbing strength.", {float_s("Bob Strength", 0.0f, 0.0f, 2.0f)}},
        {"fullbright", "Brightens dark caves and night scenes via client fullbright and gamma boost.", {float_s("Gamma", 25.0f, 1.0f, 25.0f)}},
        {"hurt_color", "Overrides the damage tint applied to skin and armor layers.", {color_s("Color", Rgba{255, 40, 40, 90}), bool_s("Tint Skin", true), bool_s("Tint Armor", true), bool_s("Separate Armor Color", false), color_s("Armor Color", Rgba{255, 40, 40, 90}), bool_s("Screen Flash", false)}},
        {"glint_colorizer", "Colorizes item and armor enchantment glints with optional custom texture.", {color_s("Color", Rgba{168, 85, 247, 255}), bool_s("Chroma", false), float_s("Opacity", 0.85f, 0.0f, 1.0f), float_s("Speed", 1.0f, 0.0f, 10.0f), float_s("Scale", 1.0f, 0.1f, 10.0f), bool_s("Apply Items", true), bool_s("Apply Armor", true), text_s("Custom Texture", "")}},
        {"skin_stealer", "Copies another player's skin using an adjustable Steal Key, /skin <name|clear>, or Target Player (requires API rev 26+).", {text_s("Target Player", ""), text_s("Steal Key", "M"), bool_s("Apply to Self", true), bool_s("Save PNG", true), bool_s("Copy Path", false), bool_s("Notifications", true), bool_s("Clear on Disable", true)}},
        {"color_saturation", "Adjusts post-process screen saturation, contrast, and brightness.", {float_s("Saturation", 1.25f, 0.0f, 2.5f), float_s("Contrast", 1.0f, 0.5f, 2.0f), float_s("Brightness", 0.0f, -0.5f, 0.5f)}},
        {"env_changer", "Overrides client time, weather, fog, and renders falling snow particles.", {bool_s("Custom Time", true), float_s("Time (ticks)", 6000.0f, 0.0f, 24000.0f), bool_s("Custom Weather", true), float_s("Rain Intensity", 0.0f, 0.0f, 1.0f), float_s("Lightning Intensity", 0.0f, 0.0f, 1.0f), bool_s("No Fog", false), bool_s("Snowfall", false), float_s("Snowfall Intensity", 0.5f, 0.1f, 1.0f)}},
        {"smooth_hotbar", "Smoothly slides the hotbar selection box across slots when switching items.", {float_s("Follow Speed", 18.0f, 1.0f, 40.0f)}},
        {"block_outline", "Customizes targeted block 3D outline, overlay, line width, gradient, and rainbow cycling.", {bool_s("Outline", true), bool_s("Match Block Shape", true), bool_s("Outline Through Blocks", false), float_s("Outline Width", 0.015f, 0.002f, 0.12f), color_s("Outline Color", Rgba::white), bool_s("Outline RGB", false), bool_s("Overlay", false), bool_s("Full Overlay", false), color_s("Overlay Color", Rgba{255, 255, 255, 150}), bool_s("Overlay RGB", false), bool_s("Gradient Mode", false), color_s("Gradient Color", Rgba{56, 189, 248, 255}), float_s("Gradient Frequency", 1.0f, 0.5f, 5.0f), float_s("Gradient Speed", 1.0f, 0.0f, 5.0f), bool_s("Gradient Right to Left", false)}},
        {"nametags", "Customizes nametag scale, height offset, background box, and third-person self tag.", {bool_s("Show Own in 3rd Person", true), bool_s("Hide All Nametags", false), float_s("Scale", 1.0f, 0.5f, 3.0f), float_s("Height Offset", 0.0f, -0.5f, 1.5f), bool_s("Custom Background", false), color_s("Background Color", Rgba{0, 0, 0, 128})}},
        {"item_physics", "Tilts and spins dropped items with configurable angular velocity and air drag.", {float_s("Spin Strength", 8.0f, 0.0f, 15.0f), float_s("Motion Influence", 1.0f, 0.0f, 3.0f), float_s("Air Drag", 3.0f, 0.0f, 12.0f), float_s("Wobble", 0.35f, 0.0f, 1.0f), float_s("Item Y Offset", 0.0f, -0.5f, 0.5f)}},
        {"chunk_borders", "Renders 3D chunk perimeter, intermediate grid, and subchunk boundary lines.", {float_s("Horizontal Line Spacing", 2.0f, 1.0f, 16.0f), float_s("Vertical Line Spacing", 2.0f, 1.0f, 16.0f), float_s("Line Thickness", 1.5f, 0.5f, 5.0f), color_s("Corner Line Color", Rgba{59, 130, 246, 255}), bool_s("Corner RGB", false), color_s("Main Line Color", Rgba{250, 204, 21, 255}), bool_s("Main RGB", false), color_s("Adjacent Line Color", Rgba{239, 68, 68, 255}), bool_s("Adjacent RGB", false), bool_s("Show Subchunks", true), bool_s("Gradient Mode", false), color_s("Gradient Color", Rgba{56, 189, 248, 255}), float_s("Gradient Speed", 1.0f, 0.0f, 5.0f)}},
        {"waypoints", "Marks saved coordinates with 3D beacon beams and projected HUD tags (/wp).", {bool_s("Show Meters", true), float_s("Distance", 1000.0f, 50.0f, 10000.0f), color_s("Color", Rgba{56, 189, 248, 255}), bool_s("Randomize Waypoint Color", true), float_s("Background Opacity", 0.75f, 0.0f, 1.0f), bool_s("Border", true), float_s("Sides of Beam", 16.0f, 3.0f, 32.0f), float_s("Inner Beam Radius", 0.25f, 0.1f, 0.8f), float_s("Outer Beam Radius", 0.33f, 0.2f, 1.0f), bool_s("Show Through Walls", true)}},
        {"quick_commands", "Runs a configurable quick chat command with F6 or /qc.", {text_s("Command", "/hub")}},
        {"auto_text", "Sends a configurable chat macro on F7 with spam cooldown protection.", {text_s("Message", "glhf"), float_s("Cooldown (s)", 2.0f, 0.5f, 10.0f)}},
        {"stream_mode", "Masks your server IP and sensitive details on HUD overlays while streaming.", {bool_s("Mask IP", true)}},
        {"durability_alert", "Warns you on the HUD when held tools or armor drop below the durability threshold.", {float_s("Durability Threshold", 10.0f, 1.0f, 100.0f)}},
        {"chat_compact", "Collapses repeated identical chat messages within the configured time window.", {float_s("Window (s)", 10.0f, 2.0f, 30.0f), text_s("Format", "{msg} {count}"), bool_s("Show Brackets", true), choice_s("Bracket Style", {"( )", "[ ]", "{ }"}, 0)}},
        {"discord_rpc", "Publishes your current Perlex gameplay status (Hive, Realm, Singleplayer, or Idle) to Discord.", {bool_s("Show Second Line", true), choice_s("Second Line Mode", {"Dynamic", "Custom"}, 0), text_s("Custom Text", "Playing with Perlex"), bool_s("Show IP", true)}},
        {"bow_sensitivity", "Reduces mouse sensitivity while drawing a bow.", {bool_s("Lower Sensitivity Uniformly", true), float_s("Percentage", 30.0f, 1.0f, 95.0f), float_s("Percentage X", 30.0f, 1.0f, 95.0f), float_s("Percentage Y", 30.0f, 1.0f, 95.0f)}},
        {"gui_scale_mod", "Custom in-game GUI scale override.", {float_s("UI Scale", 2.0f, 1.0f, 6.0f)}},
        {"waila", "Shows the name of the block you are looking at.", {bool_s("Advanced Mode", false), bool_s("Show Air", false), text_s("Text", "{value}")}},
        {"break_progress", "Shows block breaking progress as a bar or percentage.", {bool_s("Progress Bar", true), text_s("Text", "{value}%"), bool_s("Only Show While Breaking", false), choice_s("Orientation", {"Horizontal", "Vertical"}, 0), color_s("Bar Color", Rgba{52, 211, 153, 255}), bool_s("Bar Chroma", false)}},
        {"entity_counter", "Counts loaded entities around you.", {text_s("Text", "Entities: {value}")}},
        {"experience_info", "Displays current experience level and bar progress.", {text_s("Text", "Level: {value}"), choice_s("Display Mode", {"Level", "Progress %", "Both"}, 2), bool_s("Decimal Level", true)}},
        {"height_limit", "Warns you when approaching the configured world build ceiling.", {float_s("Ceiling Y", 320.0f, 64.0f, 384.0f), float_s("Warning Distance", 16.0f, 1.0f, 64.0f), bool_s("Only Near Limit", false), bool_s("Warning Tint", true)}},
        {"low_health", "Shows a pulsing red edge vignette when your health drops low.", {float_s("Health", 6.0f, 1.0f, 19.0f), float_s("Maximum Overlay Opacity", 0.55f, 0.1f, 1.0f), color_s("Color", Rgba{220, 20, 20, 255})}},
        {"saturation_hud", "Displays your hunger and saturation levels on the HUD.", {bool_s("Show on full hunger", true), color_s("Saturation Color", Rgba{251, 191, 36, 255})}},
        {"totem_counter", "Counts Totems of Undying in your inventory and offhand.", {text_s("Text", "Totems: {value}"), bool_s("Only When Holding Totem", false)}},
        {"pot_counter", "Counts splash potions remaining in your inventory.", {text_s("Text", "Pots: {value}")}},
        {"session_stats", "Tracks elapsed session time, distance traveled, jumps, and speed.", {bool_s("Time", true), bool_s("Distance", true), bool_s("Jumps", true), bool_s("Average Speed", false), bool_s("Peak Speed", false), bool_s("Horizontal Distance", true), bool_s("Vertical Distance", false)}},
        {"tnt_timer", "Projects a live fuse countdown badge above primed TNT.", {text_s("Format", "{time}s"), float_s("Decimal Places", 2.0f, 0.0f, 2.0f), bool_s("Hide When Not Looking", false), float_s("High Threshold (s)", 2.5f, 0.5f, 4.0f), float_s("Mid Threshold (s)", 1.0f, 0.1f, 2.5f)}},
        {"pack_display", "Lists active resource packs with optional version, subpack, server badge, count header, descriptions, and filtering.", {bool_s("Show Descriptions", false), bool_s("Show Version", false), bool_s("Show Subpack", true), bool_s("Show Server Badge", true), bool_s("Show Count Header", false), bool_s("Hide Default Pack", false), bool_s("Hide Server Packs", false), float_s("Max Packs", 6.0f, 1.0f, 12.0f)}},
        {"subtitles", "Displays directional captions for nearby game sounds.", {bool_s("Raw Mode", false), float_s("Sound Lifetime", 3.5f, 1.0f, 10.0f), float_s("Max Sounds", 6.0f, 1.0f, 12.0f), bool_s("Fade Out Effect", true)}},
        {"mouse_strokes", "Visualizes mouse look deltas with a fading cursor trail.", {float_s("Cursor Size", 4.0f, 2.0f, 10.0f), bool_s("Square Cursor", false), float_s("Sensitivity", 1.0f, 0.2f, 3.0f), bool_s("Show Trail", true), float_s("Trail Length", 16.0f, 4.0f, 32.0f), color_s("Cursor Color", Rgba::white), color_s("Trail Color", Rgba{56, 189, 248, 220})}},
        {"hit_ping", "Measures round-trip server confirmation time on your last hit.", {text_s("Text", "Hit Ping: {value}ms")}},
        {"opponent_reach", "Estimates the reach distance of incoming melee hits.", {text_s("Text", "Opp Reach: {value}b"), bool_s("Try to Exclude Team", false)}},
        {"autosprint", "Automatically holds sprint whenever you move forward.", {}},
        {"null_movement", "Prioritizes the most recently pressed opposing movement key.", {bool_s("Horizontal Nulling", true), bool_s("Vertical Nulling", false)}},
        {"snaplook", "Temporarily flips perspective to front view. Defaults to Hold on V.", {choice_s("Mode", {"Hold", "Toggle"}, 0)}},
        {"sensitivity_mult", "Multiplies your mouse sensitivity uniformly.", {float_s("Sensitivity Multiplier", 1.0f, 0.1f, 3.0f)}},
        {"disable_mouse_wheel", "Prevents mouse wheel scrolling from switching hotbar slots.", {}},
        {"cinematic_camera", "Smooths look sensitivity and optionally adds cinematic letterbox bars.", {bool_s("Enable Smoothing", true), float_s("Smoothing", 0.4f, 0.1f, 0.9f), bool_s("Cinematic Bars", true), float_s("Cinematic Bar Height", 28.0f, 8.0f, 80.0f), color_s("Cinematic Bar Color", Rgba{0, 0, 0, 255})}},
        {"elytra_roll", "Smoothly banks camera roll into turns while gliding with an Elytra.", {float_s("Roll Strength", 1.0f, 0.0f, 2.5f), float_s("Maximum Roll", 25.0f, 5.0f, 45.0f), float_s("Smoothness", 8.0f, 1.0f, 20.0f), float_s("Recovery", 6.0f, 1.0f, 20.0f), bool_s("Invert Roll", false)}},
        {"movement_trail", "Leaves a fading 3D line trail along your movement path.", {float_s("Step Spacing", 0.35f, 0.1f, 1.5f), float_s("Lifetime", 2.0f, 0.5f, 8.0f), color_s("Color", Rgba{56, 189, 248, 255}), bool_s("Chroma", false)}},
        {"swing_animations", "Customizes first-person arm/item swing animation speed.", {float_s("Swing Speed", 1.0f, 0.1f, 3.0f)}},
        {"view_model", "Adjusts first-person hand & held item offset, rotation, scale, and left-hand pose.", {bool_s("Left Hand", false), float_s("Scale", 1.0f, 0.2f, 2.0f), float_s("Position X", 0.0f, -1.5f, 1.5f), float_s("Position Y", 0.0f, -1.5f, 1.5f), float_s("Position Z", 0.0f, -1.5f, 1.5f), float_s("Rotation X", 0.0f, -90.0f, 90.0f), float_s("Rotation Y", 0.0f, -90.0f, 90.0f), float_s("Rotation Z", 0.0f, -90.0f, 90.0f)}},
        {"death_logger", "Logs your coordinates in chat when you die and optionally saves a waypoint.", {bool_s("Death Waypoints", true)}},
        {"eye_break", "Reminds you every 20 minutes to look away from the screen and rest your eyes.", {bool_s("Extreme Mode", false)}},
        {"player_notifier", "Watches comma-separated player names and notifies you when they come online.", {text_s("Players", ""), float_s("Re-check (Seconds)", 5.0f, 2.0f, 30.0f)}},
        {"nick", "Overrides your local nametag and replaces your name in incoming chat messages (client-side only).", {text_s("Nickname", "PerlexPlayer"), bool_s("Bold", false)}},
        {"mute_chat", "Suppresses incoming chat messages while enabled.", {}},
        {"message_logger", "Appends incoming chat messages to perlex_chat_log.txt in storage.", {bool_s("Prepend Timestamp", true)}},
        {"clear_chat", "Clears local chat messages via /clearchat.", {}},
        {"flow", "Applies smooth easing and subtle hand motion curves to swings.", {float_s("Curve Strength", 0.7f, 0.0f, 1.5f), float_s("Swing Speed", 1.1f, 0.3f, 2.5f)}},
        {"chat_enter_behavior", "Controls whether chat stays open or closes after sending.", {choice_s("On Send", {"Close Chat", "Keep Open"}, 0)}},
        {"item_restock_alert", "Shows an alert when a watched item drops below threshold.", {text_s("Item", "arrow"), float_s("Threshold", 16.0f, 1.0f, 64.0f)}},
        {"item_tracker", "Displays recent item pickups and drops on your HUD.", {float_s("Hold (s)", 4.0f, 1.0f, 10.0f), float_s("Max Lines", 4.0f, 1.0f, 8.0f)}},
        {"crystal_optimizer", "Removes attacked end crystals locally for faster crystal PvP.", {bool_s("Instant Despawn", true)}},
        {"instant_hurt_animation", "Starts hurt flash tint immediately on melee hit.", {float_s("Flash Duration (ms)", 180.0f, 50.0f, 500.0f)}},
        {"hive_connection", "Sends /connection on Hive and displays server region.", {bool_s("Auto Query On Join", true)}},
        {"hive_statistics", "Tracks Hive mini-game kills, wins, and streaks.", {bool_s("Show HUD Summary", false)}},
        {"hive_utils", "Provides Hive auto-requeue and map vote announcements.", {bool_s("Auto Requeue", false), bool_s("Announce Map Vote", true)}},
        {"zeqa_utils", "Auto-accepts selected Zeqa duel invitations.", {bool_s("Auto Accept Duels", false), text_s("Filter Mode", "NoDebuff")}},
    });

    return v;
}

} // namespace perlex
