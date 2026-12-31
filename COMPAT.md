# Perlex Compatibility Matrix (`COMPAT.md`)

Current compatibility audit of all modules registered in [modules_registry.cpp](src/core/modules_registry.cpp) against **Perlin API rev 26–27** (Perlex `v0.2.51` + PR #7 `skin_stealer`).

## Status Legend
- **WORKING**: Implemented and works using current Perlin API ops/events.
- **UNTESTED**: Implemented, not yet tested in-game.
- **PARTIAL**: Implemented, with a known API or host limitation noted.

## Summary of Known Issues & API Limits
- **Combo / Damage (`combo`, `opponent_reach`)** — `EventDamage` does not expose an `attacker` entity ID in `perlin-api` (currently `UNTESTED`).
- **Skin Stealer (`skin_stealer`)** — Added in PR #7. Uses `Op::SkinImageGet` (`0x9C09`, rev 26) and `Op::SkinOverride` (`0x1041`). Requires Perlin `a62cfedf4` or newer (currently `UNTESTED`).
- **Touch (`perlex-touch`)** — On-screen keyboard popup (`KeyboardShow`) and native multi-touch (`TouchPointsGet`) are defined in API rev 26 but not yet wired in Perlex/Perlin.

---

## HUD (32)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `fps` | FPS | WORKING | |
| `cps` | CPS | WORKING | |
| `keystrokes` | Keystrokes | WORKING | |
| `coords` | Coordinates | WORKING | |
| `direction` | DirectionHUD | WORKING | |
| `ping` | Ping Counter | WORKING | |
| `clock` | Clock | WORKING | |
| `stopwatch` | Stopwatch | WORKING | `F8` toggle, `/sw` reset |
| `combo` | Combo | UNTESTED | `EventDamage` has no `attacker` ID |
| `potion_effects` | PotionHUD | WORKING | |
| `inventory_hud` | Inventory HUD | WORKING | |
| `arrow_counter` | Arrow Counter | WORKING | |
| `speedometer` | Speed Display | WORKING | |
| `server_ip` | IP Display | WORKING | |
| `waila` | WAILA | WORKING | |
| `break_progress` | Break Progress | WORKING | |
| `entity_counter` | Entity Counter | WORKING | |
| `experience_info` | Experience Info | WORKING | |
| `height_limit` | Height Limit Warning | WORKING | |
| `saturation_hud` | Saturation HUD | WORKING | |
| `totem_counter` | Totem Counter | WORKING | |
| `pot_counter` | Pot Counter | WORKING | |
| `session_stats` | Session Stats | WORKING | |
| `pack_display` | Pack Display | WORKING | |
| `subtitles` | Subtitles | WORKING | |
| `mouse_strokes` | Mouse Strokes | WORKING | |
| `tnt_timer` | TNT Timer | WORKING | |
| `durability_alert` | Durability Warning | WORKING | |
| `smooth_hotbar` | Smooth Hotbar | WORKING | |
| `item_tracker` | Item Tracker | WORKING | |
| `item_restock_alert` | Item Restock Alert | WORKING | |

## Combat (7)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `reach_display` | Reach Counter | WORKING | |
| `jump_reset` | Jump Reset Timer | WORKING | |
| `cps_limiter` | CPS Limiter | WORKING | |
| `hit_ping` | Hit Ping | WORKING | |
| `opponent_reach` | Opponent Reach | UNTESTED | Estimated (no `attacker` ID on `EventDamage`) |
| `crystal_optimizer` | Crystal Optimizer | WORKING | |
| `instant_hurt_animation` | Instant Hurt Animation | WORKING | |

## Movement & Input (12)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `bow_sensitivity` | Bow Sensitivity | WORKING | |
| `toggle_sprint` | Toggle Sprint | WORKING | |
| `toggle_sneak` | Toggle Sneak | WORKING | |
| `autosprint` | AutoSprint | WORKING | |
| `null_movement` | Null Movement | WORKING | |
| `freelook` | FreeLook | WORKING | |
| `snaplook` | SnapLook | WORKING | |
| `sensitivity_mult` | Sensitivity Multiplier | WORKING | |
| `disable_mouse_wheel` | Disable Mouse Wheel | WORKING | |
| `quick_commands` | Command Hotkey | WORKING | |
| `auto_text` | Text Hotkey | WORKING | |
| `modern_handling` | Modern Handling | WORKING | |

## Visual (12)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `fullbright` | Fullbright | WORKING | Uses native `client_fullbright_set` (no post-process gamma washout) |
| `low_health` | Low Health | WORKING | |
| `chunk_borders` | Chunk Border | WORKING | |
| `block_outline` | Block Outline | WORKING | `Match Block Shape` verified working (uses block ID heuristics) |
| `crosshair` | Custom Crosshair | WORKING | Freehand `15x15` editor (drag-scroll bug fixed in PR #5) |
| `hitbox` | Hitbox | WORKING | |
| `fov_changer` | FOV Changer | WORKING | `java_dynamic_fov` was removed |
| `view_bobbing` | Minimal View Bobbing | WORKING | |
| `gui_scale_mod` | GUI Scale | WORKING | |
| `cinematic_camera` | Cinematic Camera | WORKING | |
| `elytra_roll` | Elytra Roll | WORKING | |
| `color_saturation` | Color Saturation | WORKING | |

## Render (10)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `env_changer` | Time & Weather | WORKING | Time, Weather, No Fog, and Snowfall verified working |
| `flow` | Flow | WORKING | |
| `hurt_color` | Hurt Color | WORKING | |
| `glint_colorizer` | Glint Colorizer | WORKING | Verified working in-game |
| `skin_stealer` | Skin Stealer | UNTESTED | PR #7 (`/skin <name\|clear>`); needs Perlin `a62cfedf4`+ for `Op::SkinImageGet` |
| `item_physics` | Item Physics | WORKING | |
| `movement_trail` | Movement Trail | WORKING | |
| `swing_animations` | Swing Animations | WORKING | |
| `view_model` | View Model | WORKING | |
| `waypoints` | Waypoints | WORKING | |

## Server (7)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `auto_gg` | Auto GG | WORKING | |
| `death_logger` | Death Logger | WORKING | |
| `player_notifier` | Player Notifier | WORKING | |
| `hive_connection` | Hive Connection | WORKING | |
| `hive_statistics` | Hive Statistics | WORKING | |
| `hive_utils` | Hive Utils | WORKING | |
| `zeqa_utils` | Zeqa Utils | WORKING | |

## Utility (10)

| Module ID | Name | Status | Notes |
|---|---|---|---|
| `auto_perspective` | Auto Perspective | WORKING | |
| `chat_enter_behavior` | Chat Enter Behavior | WORKING | |
| `clear_chat` | Clear Chat History | WORKING | |
| `chat_compact` | Compact Chat | WORKING | |
| `discord_rpc` | Discord RPC | WORKING | |
| `eye_break` | Eye Break | WORKING | |
| `message_logger` | Message Logger | WORKING | |
| `mute_chat` | Mute Chat | WORKING | |
| `nick` | Nick | WORKING | |
| `stream_mode` | Stream Mode | WORKING | |
