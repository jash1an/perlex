# Perlex Clean — Specification (`SPEC.md`)

Clean-room specification for **Perlex** (`id: perlex`) targeting **Perlin API rev15** (`wasm32-wasip1`).

## 1. Visual Design System

### Color Palette
| Token | Hex | RGBA | Usage |
|---|---|---|---|
| `bg_obsidian` | `#0F1117` | `(15, 17, 23, 240)` | Main modal shell background |
| `bg_sidebar` | `#13161E` | `(19, 22, 30, 250)` | Left navigation rail |
| `bg_card` | `#171B24` | `(23, 27, 36, 255)` | Module cards, stat tiles, setting rows |
| `bg_card_hover` | `#1F2432` | `(31, 36, 50, 255)` | Hovered cards and interactive rows |
| `bg_input` | `#10131A` | `(16, 19, 26, 255)` | Search bar, dropdowns, slider tracks |
| `border_subtle` | `#262C3D` | `(38, 44, 61, 255)` | Card/panel hairline borders |
| `accent_primary` | `#5B8CFF` | `(91, 140, 255, 255)` | Active tab indicator, enabled toggles, slider fills |
| `accent_glow` | `#7AA2FF` | `(122, 162, 255, 255)` | Hover highlights, active HUD selection border |
| `accent_cyan` | `#38BDF8` | `(56, 189, 248, 255)` | Secondary badges and telemetry accents |
| `text_primary` | `#F1F5F9` | `(241, 245, 249, 255)` | Headings, module titles, primary values |
| `text_muted` | `#94A3B8` | `(148, 163, 184, 255)` | Descriptions, labels, inactive nav items |
| `status_yes` | `#34D399` | `(52, 211, 153, 255)` | Enabled pill / supported status |
| `status_warn` | `#FBBF24` | `(251, 191, 36, 255)` | Partial / needs-op indicator |
| `status_danger` | `#F87171` | `(248, 113, 113, 255)` | Close button hover, unsupported indicator |

### Typography & Spacing
- Screen shell: centered floating window (`min(guiWidth - 48, 760)` × `min(guiHeight - 40, 480)`).
- Sidebar width: `148px` on left with `perlex_logo_512.png` header (`24×24`), version badge (`v1.0 • rev15`), and navigation items.
- Corner rhythm: crisp 1px borders (`border_subtle`), `8px` outer padding, `10px` card gaps, `6px` internal padding.
- Icon usage: PNG assets copied into `assets/icons/` (47 icons) and `assets/logos/` (`perlex_logo_512.png`, `perlin_icon_512.png`). Rendered via `ui::Canvas::image(x, y, w, h, path, tint)`.

## 2. Pages

### Page 1: Home (`Page::Home`)
- **Hero banner**: `perlin_icon_512.png` / `perlex_logo_512.png`, Perlex title, active module count, API revision badge (`rev15`).
- **Quick-stat tiles (4)**: Enabled Modules, HUD Elements Active, Favorites Count, Current FPS.
- **Quick Actions**: Open HUD Editor, Enable All Favorites, Reset Layout, Close Menu.
- **Pinned Favorites Grid**: Quick-toggle cards for starred modules with icon, category chip, and toggle pill.

### Page 2: Modules (`Page::Modules`)
- **Top bar**: Search input (substring match on name/description), Category filter pills (`All`, `HUD`, `Combat`, `Movement`, `Visual`, `Utility`, `World`, `Chat`, `Misc`), and `Enabled Only` toggle.
- **Module Grid**: 2- or 3-column responsive grid of cards (`bg_card` / `bg_card_hover`). Each card shows:
  - Module icon (`assets/icons/<icon>.png`)
  - Name & short description
  - Category badge + Favorite star (`star_on.png` / `star_off.png`)
  - Settings button (`gear.png`) to open inline inspector drawer
  - Toggle pill (`ON` / `OFF`)
- **Settings Inspector Drawer**: Right-side panel when a module is selected, supporting:
  - `Bool` toggle switches
  - `Float` / `Int` draggable sliders with live numeric readout
  - `Choice` cycler buttons
  - `Color` preset swatch selector
  - `Scale` / `Opacity` HUD options when applicable

### Page 3: HUD Editor (`Page::HudEditor`)
- **Full-canvas overlay mode**: Renders all enabled HUD modules at their `(x, y, scale)` positions on top of a subtle alignment grid.
- **Drag & drop**: Left-click and drag any HUD widget box to reposition it. Optional snap-to-grid (4px / 8px) and center guide lines.
- **Selected widget toolbar**: Bottom floating pill with widget name, X/Y coordinates, `Scale -/+`, `Reset Pos`, `Hide`, and `Done`.
- **Persistence**: Saves enabled state, settings, and HUD widget positions via `storage` ops (when granted) or in-memory state fallback.

## 3. 83-Module Inventory

### HUD (26)
1. **FPS** (`fps.png`) — Displays frames per second. Settings: `bg`, `scale`, `decimals`, `label`.
2. **CPS** (`keystrokes.png`) — Left/right clicks per second. Settings: `show_right`, `bg`, `scale`.
3. **Keystrokes** (`keyboard.png`) — On-screen WASD/Space/LMB/RMB overlay. Settings: `show_mouse`, `show_space`, `show_cps`, `scale`.
4. **Coordinates** (`coords.png`) — Player XYZ position and facing. Settings: `show_facing`, `show_nether`, `compact`, `scale`.
5. **Direction** (`compass.png`) — Horizontal compass strip (N/E/S/W). Settings: `width`, `show_degrees`, `scale`.
6. **Ping** (`ping.png`) — Network latency in ms. Settings: `bg`, `scale`, `color_by_ping`.
7. **Clock** (`time.png`) — Real-world or in-game clock. Settings: `use_24h`, `game_time`, `scale`.
8. **Reach Display** (`reach.png`) — Last melee hit distance in blocks. Settings: `decimals`, `hold_ms`, `scale`.
9. **Combo Counter** (`sword.png`) — Consecutive hit counter. Settings: `reset_ms`, `bg`, `scale`.
10. **Armor Status** (`shield.png`) — Equipped armor icons and durability. Settings: `show_percent`, `vertical`, `scale`.
11. **Potion Effects** (`potion.png`) — Active status effects and timers. Settings: `compact`, `show_level`, `scale`.
12. **Inventory HUD** (`grid.png`) — Compact grid preview of inventory slots. Settings: `show_hotbar`, `opacity`, `scale`.
13. **Item Counter** (`block.png`) — Count of selected item type in inventory. Settings: `item_id`, `scale`.
14. **Health Bar** (`heart.png`) — Custom numeric/bar health display. Settings: `show_absorption`, `style`, `scale`.
15. **Hunger Bar** (`hunger.png`) — Custom food & saturation display. Settings: `show_saturation`, `scale`.
16. **Speedometer** (`speed.png`) — Current horizontal speed in b/s. Settings: `decimals`, `show_peak`, `scale`.
17. **Server IP** (`info.png`) — Current server address/name badge. Settings: `hide_port`, `scale`.
18. **Biome Display** (`cloud.png`) — Current biome name at player position. Settings: `bg`, `scale`.
19. **Memory Usage** (`chip.png`) — Client/WASM memory readout. Settings: `show_percent`, `scale`.
20. **Player Count** (`list.png`) — Online player count badge. Settings: `bg`, `scale`.
21. **Target HUD** (`skull.png`) — Compact card for targeted entity. Settings: `show_distance`, `show_hp_bar`, `scale`.
22. **Bossbar Customizer** (`info.png`) — Reposition/scale/hide boss bar. Settings: `hide_bar`, `scale`, `opacity`.
23. **Scoreboard Customizer** (`list.png`) — Custom sidebar scoreboard styling. Settings: `hide_numbers`, `bg_opacity`, `scale`.
24. **Crosshair** (`crosshair.png`) — Custom HUD crosshair overlay. Settings: `style`, `size`, `thickness`, `gap`.
25. **CPS Graph** (`fps.png`) — Rolling mini sparkline of CPS. Settings: `window_sec`, `height`, `scale`.
26. **FPS Graph** (`fps.png`) — Rolling mini sparkline of FPS. Settings: `window_sec`, `height`, `scale`.

### Combat (9)
27. **Hitbox** (`block.png`) — Renders entity bounding boxes. Settings: `line_width`, `show_eye_line`, `color`.
28. **Hit Color** (`sword.png`) — Custom entity hurt flash tint. Settings: `color`, `alpha`.
29. **No Hurt Cam** (`camera.png`) — Disables camera shake on damage. Settings: `strength`.
30. **Damage Indicator** (`heart.png`) — Floating damage text on hit. Settings: `duration_ms`, `scale`.
31. **Crit Particles** (`star_on.png`) — Enhances or toggles crit hit particles. Settings: `multiplier`, `enabled`.
32. **Swing Animation** (`sword.png`) — Custom first-person swing style/speed. Settings: `speed`, `style`.
33. **Low Fire** (`shield.png`) — Lowers first-person fire overlay. Settings: `offset_y`.
34. **Clear Water** (`eye.png`) — Reduces underwater fog/tint. Settings: `opacity`.
35. **Auto GG** (`chat.png`) — Sends GG message on match end detection. Settings: `message`, `delay_ms`.

### Movement (8)
36. **Toggle Sprint** (`sprint.png`) — Latches sprint state on key press. Settings: `show_hud`, `keep_in_air`.
37. **Toggle Sneak** (`lock.png`) — Latches sneak state on key press. Settings: `show_hud`.
38. **Auto Walk** (`arrow.png`) — Holds forward movement automatically. Settings: `stop_on_gui`.
39. **Freelook** (`camera.png`) — Free camera orbit without turning player. Settings: `fov_lock`, `invert_pitch`.
40. **Zoom** (`fov.png`) — Smooth FOV zoom on hold key. Settings: `target_fov`, `smooth_speed`.
41. **FOV Changer** (`fov.png`) — Overrides base camera FOV. Settings: `fov`, `dynamic_fov`.
42. **View Bobbing Control** (`physics.png`) — Scales or disables hand/camera bob. Settings: `amount`.
43. **Sensitivity Preset** (`cursor.png`) — Quick switch between mouse sensitivity presets. Settings: `preset_a`, `preset_b`.

### Visual (16)
44. **Fullbright** (`fullbright.png`) — Boosts gamma/night brightness. Settings: `gamma`.
45. **Time Changer** (`time.png`) — Overrides client-side world time. Settings: `time_ticks`, `lock`.
46. **Weather Changer** (`cloud.png`) — Overrides client rain/thunder state. Settings: `mode`.
47. **Motion Blur** (`eye.png`) — Subtle screen-space motion blur. Settings: `strength`.
48. **Block Overlay** (`block.png`) — Custom targeted block outline/fill. Settings: `mode`, `line_width`, `color`.
49. **Chunk Borders** (`grid.png`) — Shows chunk boundary grid lines. Settings: `show_subchunks`.
50. **Entity Culling Hint** (`eye.png`) — Draws debug indicator for culled entities. Settings: `max_dist`.
51. **Item Physics** (`physics.png`) — Rotates dropped items on ground. Settings: `spin_speed`.
52. **No Fog** (`cloud.png`) — Pushes back or disables distance fog. Settings: `enabled`.
53. **Vignette Control** (`eye.png`) — Adjusts screen edge vignette. Settings: `opacity`.
54. **Paperdoll** (`skull.png`) — Renders mini player model on HUD. Settings: `always_show`, `scale`.
55. **Nametag Scale** (`tag.png`) — Adjusts player nametag rendering scale. Settings: `scale`, `show_self`.
56. **Cape / Cosmetics Preview** (`star_on.png`) — Client-side cosmetic preview toggle. Settings: `style`.
57. **Screenshot Enhancer** (`camera.png`) — Captures screenshot with optional notification. Settings: `notify`.
58. **Color Saturation** (`invert.png`) — Adjusts post-process saturation. Settings: `amount`.
59. **Particle Multiplier** (`star_off.png`) — Scales particle spawn density. Settings: `scale`.

### Utility (12)
60. **Waypoints** (`waypoint.png`) — Named world markers with on-screen beacons. Settings: `show_distance`, `max_dist`.
61. **Quick Commands** (`keyboard.png`) — Keybound chat command macros. Settings: `slot_count`.
62. **Auto Text** (`chat.png`) — Hotkey text snippets. Settings: `cooldown_ms`.
63. **Config Profiles** (`folder.png`) — Save/load named Perlex profiles. Settings: `active_profile`.
64. **Screenshot Sound** (`sound.png`) — Plays chime on screenshot. Settings: `volume`.
65. **Notification Center** (`bell.png`) — Toast notifications for toggles/events. Settings: `duration_ms`, `position`.
66. **Click GUI Keybind** (`mods.png`) — Configures key to open Perlex menu. Settings: `key`.
67. **HUD Editor Snap** (`scale.png`) — Grid snapping rules for HUD Editor. Settings: `grid_size`, `show_guides`.
68. **Stream Mode** (`lock.png`) — Hides server IP and sensitive chat tokens. Settings: `mask_ip`.
69. **Raw Input Toggle** (`cursor.png`) — Controls raw mouse input hint. Settings: `enabled`.
70. **FPS Limiter Hint** (`chip.png`) — Configurable target frame rate preset. Settings: `target_fps`.
71. **Auto Reconnect Prompt** (`ping.png`) — Tracks disconnect state and offers reconnect button. Settings: `delay_sec`.

### World (6)
72. **Light Level Overlay** (`fullbright.png`) — Shows block light numbers near player. Settings: `radius`.
73. **Spawn Sphere Hint** (`coords.png`) — Renders spawn radius guide ring. Settings: `radius`.
74. **Sign Editor Helper** (`edit.png`) — Quick text formatting presets for signs. Settings: `color_code`.
75. **Book Formatter** (`edit.png`) — Helper presets for book pages. Settings: `auto_wrap`.
76. **Container Search** (`search.png`) — Highlights matching items in open containers. Settings: `dim_non_matching`.
77. **Durability Alert** (`shield.png`) — Warns when equipped item durability is low. Settings: `threshold_pct`.

### Chat (4)
78. **Chat Timestamps** (`time.png`) — Prefixes incoming chat with local time. Settings: `use_24h`.
79. **Chat Compact** (`chat.png`) — Deduplicates repeated messages with count badge. Settings: `window_sec`.
80. **Chat Highlight** (`bell.png`) — Highlights mentions of player name/keywords. Settings: `keywords`, `sound`.
81. **Chat Copy** (`edit.png`) — Copies selected chat line to clipboard. Settings: `notify`.

### Misc (2)
82. **Sound Volume Boost** (`sound.png`) — Quick master/category volume presets. Settings: `preset`.
83. **About / Diagnostics** (`info.png`) — Displays Perlex version, API rev15 status, and loaded module stats. Settings: `show_op_counts`.
