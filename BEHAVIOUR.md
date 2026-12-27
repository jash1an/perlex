# Perlex Menu Behaviour (`BEHAVIOUR.md`)

Reference behaviour specification derived from `~/perlex/src/menu/menu.cpp` and implemented fresh on `perlin-api` rev15 in `src/perlex.cpp`.

## 1. Opening, Closing & Input Grab
- **Open**: `Right Shift` / `F9` keybind (`hooks::bind` / `ctx.bind`) or `/modmenu` / `/perlex` command calls `hooks::open_custom_screen("Perlex")` and acquires `perlin::input::Grab(true, true)` (mouse + keyboard grab for search typing and click routing).
- **Close**: Clicking Close (`×`), pressing `Escape` (host closes `Screen::Custom` and `onScreenRender` releases grab + clears `"screen:perlex"`), or pressing the toggle keybind again.

## 2. Top Command Bar
- **Left**: Signal Amber accent + `perlex_logo_512` (`textures/perlex/perlex_logo_512`) + `PERLEX` title + `N / 83 ON` live counter.
- **Search**: Interactive `"Search modules..."` input field; clicking focuses it, `EventText` appends characters, `Backspace` (`EventKeyRaw`) deletes, and typing resets grid scroll to `0`.
- **Clock**: Displays `HH:MM` with `-` / `+` buttons adjusting a `±30 min` offset.
- **Actions**: `Home` (collapses to bottom dock), `Edit HUD` (enters HUD Editor), and `×` (closes menu).

## 3. Category Tabs
- Horizontal pill strip: `All`, `HUD`, `Combat`, `Movement`, `Visual`, `Utility`, `World`, `Chat`, `Misc`.
- Clicking a tab sets the active filter and resets scroll to `0`.

## 4. Module Grid & Cards
- **Sections**: `PINNED` header + starred modules at the top (when search is empty), followed by all remaining matching modules.
- **Columns**: **4 columns** when the settings panel is closed; **2 columns** when the settings panel is open.
- **Card Visuals**: Matte Obsidian card (`#181A1D` / `#212428` hover), Signal Amber border when enabled, top-left LED dot, module icon, module name, `star` icon (`star_on`/`star_off`), and `gear` icon.
- **Interactions**:
  - **Left-click card**: toggles module enabled state (for non-`NO` modules).
  - **Left-click star**: toggles favorite (pins/unpins).
  - **Left-click gear** OR **Right-click anywhere on card**: opens the Settings Panel for that module (clicking gear on the already-open module closes the panel).
  - **Mouse wheel**: scrolls the module grid vertically.

## 5. Settings Panel (Right Split)
- Framed inspector panel on the right (`280px` wide) with:
  - Header: left accent rail, module icon, name, category chip, inline `ON`/`OFF` toggle, `Reset` button (restores default settings), and `×` close button.
  - Controls: Bool switches (`ON`/`OFF`) and draggable Float sliders with live readout.
  - **Click outside** the modal/panel closes the settings panel.

## 6. HUD Editor
- Full-screen alignment grid + center guide lines.
- Drag any HUD widget to reposition; `SNAP`/`FREE` toggles grid snapping; `DONE` returns to Modules.
