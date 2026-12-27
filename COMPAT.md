# Perlex Clean — Compatibility Matrix (`COMPAT.md`)

Compatibility audit of all **83 modules** against **Perlin API rev15** (`api perlin version 15`).

## Summary Counts
- **YES**: **50** modules (fully implementable using existing rev15 ops/events)
- **NEEDS_OP**: **25** modules (requires a new host op/hook proposed below)
- **NO**: **8** modules (blocked by client-side renderer/engine internals or out of plugin scope)
- **Total**: **83**

## Compatibility Table

| # | Module | Category | Status | Rev15 Ops / Events Used — or Proposed Op / Reason |
|---|---|---|---|---|
| 1 | FPS | HUD | YES [x] | `EventFrame`, `UiSubmit`, `UiMeasure` |
| 2 | CPS | HUD | YES [x] | `EventMouseButton`, `EventFrame`, `UiSubmit` |
| 3 | Keystrokes | HUD | YES [x] | `EventKey`, `EventMouseButton`, `UiSubmit` |
| 4 | Coordinates | HUD | YES [x] | `PlayerPos` / `game::position`, `EventFrame`, `UiSubmit` |
| 5 | Direction | HUD | YES [x] | `CameraGet` / yaw read, `UiSubmit` |
| 6 | Ping | HUD | YES [x] | `NetPing` / server latency read, `UiSubmit` |
| 7 | Clock | HUD | YES [x] | `WorldTime`, `EventFrame`, `UiSubmit` |
| 8 | Reach Display | HUD | YES [x] | `EventAttack` / `EventInteract`, `EntityPos`, `UiSubmit` |
| 9 | Combo Counter | HUD | YES [x] | `EventAttack`, `EventFrame`, `UiSubmit` |
| 10 | Armor Status | HUD | YES [x] | `InventoryGet`, `UiSubmit` (`Draw::Item`) |
| 11 | Potion Effects | HUD | YES [x] | `PlayerEffects`, `UiSubmit` |
| 12 | Inventory HUD | HUD | YES [x] | `InventoryGet`, `UiSubmit` (`Draw::Item`) |
| 13 | Item Counter | HUD | YES [x] | `InventoryGet`, `UiSubmit` (`Draw::Item`) |
| 14 | Health Bar | HUD | YES [x] | `PlayerHealth`, `UiSubmit` |
| 15 | Hunger Bar | HUD | YES [x] | `PlayerFood`, `UiSubmit` |
| 16 | Speedometer | HUD | YES [x] | `game::position`, `EventFrame`, `UiSubmit` |
| 17 | Server IP | HUD | YES [x] | `NetServerInfo`, `UiSubmit` |
| 18 | Biome Display | HUD | YES [x] | `WorldBiome`, `UiSubmit` |
| 19 | Memory Usage | HUD | NEEDS_OP | Proposed: `ClientMemoryStats() -> { rss_bytes, wasm_bytes, gpu_bytes }` |
| 20 | Player Count | HUD | YES [x] | `PlayerList`, `UiSubmit` |
| 21 | Target HUD | HUD | YES [x] | `Raycast`, `EntityInfo`, `UiSubmit` |
| 22 | Bossbar Customizer | HUD | NEEDS_OP | Proposed: `BossBarSetStyle(id, { hide, scale, x, y, opacity })` |
| 23 | Scoreboard Customizer | HUD | NEEDS_OP | Proposed: `ScoreboardSetStyle({ hide_numbers, bg_opacity, scale })` |
| 24 | Crosshair | HUD | YES [x] | `UiSubmit`, `ScreenRender` |
| 25 | CPS Graph | HUD | YES [x] | `EventMouseButton`, `EventFrame`, `UiSubmit` |
| 26 | FPS Graph | HUD | YES [x] | `EventFrame`, `UiSubmit` |
| 27 | Hitbox | Combat | YES [x] | `EntitiesNearby`, `WorldToScreen`, `UiSubmit` |
| 28 | Hit Color | Combat | NEEDS_OP | Proposed: `EntityHurtTintSet(rgba)` |
| 29 | No Hurt Cam | Combat | NEEDS_OP | Proposed: `CameraShakeSet(hurt_scale: f32)` |
| 30 | Damage Indicator | Combat | YES [x] | `EventAttack`, `WorldToScreen`, `UiSubmit` |
| 31 | Crit Particles | Combat | NEEDS_OP | Proposed: `ParticleScaleSet(kind, multiplier: f32)` |
| 32 | Swing Animation | Combat | NEEDS_OP | Proposed: `ViewModelSwingSet(style, speed: f32)` |
| 33 | Low Fire | Combat | NEEDS_OP | Proposed: `OverlayOffsetSet(kind: "fire", y: f32)` |
| 34 | Clear Water | Combat | NEEDS_OP | Proposed: `WaterFogSet(opacity: f32)` |
| 35 | Auto GG | Combat | YES [x] | `EventChat`, `ChatSend` |
| 36 | Toggle Sprint | Movement | YES [x] | `EventKey`, `InputSetSprint` |
| 37 | Toggle Sneak | Movement | YES [x] | `EventKey`, `InputSetSneak` |
| 38 | Auto Walk | Movement | YES [x] | `EventKey`, `InputSetMove`, `ScreenGet` |
| 39 | Freelook | Movement | NEEDS_OP | Proposed: `CameraFreelookSet(enabled, yaw_offset, pitch_offset)` |
| 40 | Zoom | Movement | YES [x] | `EventKey`, `CameraFovSet` |
| 41 | FOV Changer | Movement | YES [x] | `CameraFovSet` |
| 42 | View Bobbing Control | Movement | NEEDS_OP | Proposed: `ViewBobSet(amount: f32)` |
| 43 | Sensitivity Preset | Movement | NEEDS_OP | Proposed: `InputSensitivitySet(value: f32)` |
| 44 | Fullbright | Visual | NEEDS_OP | Proposed: `GammaOverrideSet(value: f32)` |
| 45 | Time Changer | Visual | YES [x] | `WorldTimeOverride` / client time op |
| 46 | Weather Changer | Visual | NEEDS_OP | Proposed: `WeatherOverrideSet(mode: Clear/Rain/Thunder)` |
| 47 | Motion Blur | Visual | NO | Requires dedicated host post-process pipeline |
| 48 | Block Overlay | Visual | YES [x] | `Raycast`, `WorldToScreen`, `UiSubmit` |
| 49 | Chunk Borders | Visual | YES [x] | `game::position`, `WorldToScreen`, `UiSubmit` |
| 50 | Entity Culling Hint | Visual | YES [x] | `EntitiesNearby`, `WorldToScreen`, `UiSubmit` |
| 51 | Item Physics | Visual | NO | Native item-entity render matrix not exposed to WASM |
| 52 | No Fog | Visual | NEEDS_OP | Proposed: `FogSetEnabled(enabled: bool)` |
| 53 | Vignette Control | Visual | NO | Fixed host vignette shader pass |
| 54 | Paperdoll | Visual | NEEDS_OP | Proposed: `UiDrawEntityModel(entity_id, x, y, scale, yaw, pitch)` |
| 55 | Nametag Scale | Visual | NEEDS_OP | Proposed: `NametagSetStyle(scale: f32, show_self: bool)` |
| 56 | Cape / Cosmetics Preview | Visual | NO | Account/asset cosmetic mesh pipeline not exposed |
| 57 | Screenshot Enhancer | Visual | YES [x] | `TakeScreenshot`, `UiSubmit` |
| 58 | Color Saturation | Visual | NO | Post-process color grading pass not exposed |
| 59 | Particle Multiplier | Visual | NEEDS_OP | Proposed: `ParticleDensitySet(scale: f32)` |
| 60 | Waypoints | Utility | YES [x] | `StorageGet`/`StorageSet`, `WorldToScreen`, `UiSubmit` |
| 61 | Quick Commands | Utility | YES [x] | `EventKey`, `ChatSend` |
| 62 | Auto Text | Utility | YES [x] | `EventKey`, `ChatSend` |
| 63 | Config Profiles | Utility | YES [x] | `StorageGet`, `StorageSet`, `StorageList` |
| 64 | Screenshot Sound | Utility | YES [x] | `AudioPlay` / sound op |
| 65 | Notification Center | Utility | YES [x] | `EventFrame`, `UiSubmit` |
| 66 | Click GUI Keybind | Utility | YES [x] | `EventKey`, `ScreenOpenCustom`, `ScreenCloseCustom` |
| 67 | HUD Editor Snap | Utility | YES [x] | `ScreenRender`, `EventMouseButton`, `UiSubmit` |
| 68 | Stream Mode | Utility | YES [x] | `EventChat`, `UiSubmit` |
| 69 | Raw Input Toggle | Utility | NO | OS window raw-input mode managed outside plugin sandbox |
| 70 | FPS Limiter Hint | Utility | NO | Swapchain pacing/vsync limiter managed by host engine |
| 71 | Auto Reconnect Prompt | Utility | NEEDS_OP | Proposed: `NetReconnect()` |
| 72 | Light Level Overlay | World | NEEDS_OP | Proposed: `WorldLightBatch(origin, radius)` |
| 73 | Spawn Sphere Hint | World | YES [x] | `game::position`, `WorldToScreen`, `UiSubmit` |
| 74 | Sign Editor Helper | World | NEEDS_OP | Proposed: `SignTextSet(pos, lines[4])` |
| 75 | Book Formatter | World | NEEDS_OP | Proposed: `BookPageSet(slot, page, text)` |
| 76 | Container Search | World | NEEDS_OP | Proposed: `ContainerGetSlots(window_id)` |
| 77 | Durability Alert | World | YES [x] | `InventoryGet`, `UiSubmit` |
| 78 | Chat Timestamps | Chat | YES [x] | `EventChat`, `ChatAddLocal` |
| 79 | Chat Compact | Chat | YES [x] | `EventChat`, `ChatAddLocal` |
| 80 | Chat Highlight | Chat | YES [x] | `EventChat`, `AudioPlay`, `UiSubmit` |
| 81 | Chat Copy | Chat | NEEDS_OP | Proposed: `ClipboardSet(text: str)` |
| 82 | Sound Volume Boost | Misc | NO | Global audio mixer gain graph not exposed to plugins |
| 83 | About / Diagnostics | Misc | YES [x] | `UiSubmit`, `ScreenOpenCustom`, plugin metadata |
