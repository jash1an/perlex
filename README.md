# Perlex

A clean-room Perlin client mod built against `perlin-api` (rev15) with a data-driven theme engine, `Menu` & `Edit HUD` modes, live HUD widget customization, and custom `.ttf`/`.otf` font importing.

## Features

- **88 modules** across HUD, Combat, Movement, Visual, Render, Input, Utility, and Server categories.
- **Two modes** with smooth cross-fade transition:
  - **Menu**: module browser, search, dropdowns, sliders, color pickers, and live inspector previews (including Custom Crosshair).
  - **Edit HUD**: drag widgets with snap/clamping, 4-corner or scroll resize, inline settings strip with editable `Format` text boxes, right-click context menu, and a scrollable HUD-only edge rail (Left or Right).
- **Theme Engine**: ships with **Perlex Mono** plus optional presets, HSV/hex/alpha color pickers, opacity/border/radius/UI scale sliders, and live Edit HUD context-menu & rail preview.
- **Custom Fonts**: built-in fonts (`AdwaitaSans`, `AdwaitaMono`, `JetBrainsMono`, `Minecraft`) plus in-WASM `.ttf`/`.otf` rasterization via `stb_truetype`. Drop fonts into `perlex.data/fonts/` and use **Import Font** in Settings.

## Controls

- `P` — open / close Perlex menu
- `Esc` — close open dropdown / popup / inspector / menu
- Right-click a module card in **Menu** or a widget / rail icon in **Edit HUD** — open settings / context menu

## Requirements

- [wasi-sdk](https://github.com/WebAssembly/wasi-sdk)
- `perlin-api` checkout (defaults to `$HOME/perlin-api`, override with `-DPERLIN_API_DIR=/path/to/perlin-api`)
- CMake ≥ 3.28, Ninja, Python 3

## Build & Install

```bash
export WASI_SDK_PATH=/path/to/wasi-sdk
cmake -B build/wasm32 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$WASI_SDK_PATH/share/cmake/wasi-sdk.cmake"
cmake --build build/wasm32 --target package_mod -j$(nproc)

# Install to Perlin
rm -rf ~/.local/share/Perlin/mods/.unpacked/perlex
cp -f build/wasm32/perlex.perlinmod ~/.local/share/Perlin/mods/perlex.perlinmod
```

## Third-Party Notices

- `third_party/stb_truetype.h` — Sean Barrett's public-domain / MIT-licensed TrueType rasterizer.

## License

MIT — see [LICENSE](LICENSE).
