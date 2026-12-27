<div align="center">
  <img src="assets/logos/perlex_logo_512.png" alt="Perlex Logo" width="112" />
  <h1>Perlex</h1>
  <p><strong>A minimal, fast, themeable client mod for Perlin.</strong></p>

  <p>
    <a href="https://github.com/jash1an/perlex/releases/latest">
      <img src="https://img.shields.io/badge/version-v0.2.0-7AA7C7?style=flat-square" alt="Version v0.2.0" />
    </a>
    <a href="LICENSE">
      <img src="https://img.shields.io/badge/license-MIT-4A4F57?style=flat-square" alt="MIT License" />
    </a>
    <a href="https://discord.gg/47EKsvCDuH">
      <img src="https://img.shields.io/badge/Discord-Join%20Server-5865F2?style=flat-square&logo=discord&logoColor=white" alt="Discord" />
    </a>
  </p>
</div>

---

**Perlex** is an open-source, clean-room HUD and utility client mod built specifically for **Perlin**, running completely sandboxed in WebAssembly via [`perlin-api`](https://github.com/theperlinproject/perlin-api) (rev15). No game patching, no memory hacks—just drop `perlex.perlinmod` into your `mods/` folder and press **`P`**.

## Highlights

- **Two-Mode UI (`Menu` & `Edit HUD`)** — Browse and search modules in a clean card grid, or switch to **Edit HUD** to drag, resize (scroll or corners), snap, and tweak live widgets right over your game.
- **Data-Driven Theme & Font Engine** — Ships with the understated *Perlex Mono* theme (monochrome + soft sky-blue accents), live presets, color pickers, compact context-menu customization, and custom menu/module fonts (`Import Font`).
- **Lightweight & Fast** — Compiled with `-O3 -fno-exceptions -fno-rtti`, deduplicated HUD text rendering with hash-skip updates, and minimal per-frame IPC.
- **Built-in Update Checker** — Automatically checks GitHub Releases on startup and notifies you when a new version is out.
- **PvP & QoL Modules** — FPS, CPS, Keystrokes, Coordinates, Ping, Clock, Potion/Arrow/Inventory HUDs, Custom Crosshair (with live preview), Auto Sprint, Hurt Color, Discord RPC, and more.

## Install

1. Download `perlex.perlinmod` from the [latest release](https://github.com/jash1an/perlex/releases/latest).
2. Place it in your Perlin mods folder:
   - **Linux:** `~/.local/share/Perlin/mods/`
3. Launch Perlin, enable **Perlex** in the Mods menu, and press **`P`** in-game to open it.

> **Discord RPC note:** Rich Presence buttons (`GitHub` / `Discord`) and yielding Perlin's built-in presence require:
> - [`theperlinproject/perlin-api#11`](https://github.com/theperlinproject/perlin-api/pull/11)
> - [`theperlinproject/perlin#427`](https://github.com/theperlinproject/perlin/pull/427)

## Build from Source

Requires `wasi-sdk`, CMake 3.28+, Python 3, and a checkout of `perlin-api` (default `~/perlin-api`).

```bash
export WASI_SDK_PATH=/path/to/wasi-sdk
export CMAKE_POLICY_VERSION_MINIMUM=3.5

cmake -S . -B build/wasm32 -DPERLIN_API_DIR="$HOME/perlin-api"
cmake --build build/wasm32 --target package_mod -j$(nproc)
```

The packaged mod will be written to `build/wasm32/perlex.perlinmod`.

## Community & Contributing

- **Discord:** [discord.gg/47EKsvCDuH](https://discord.gg/47EKsvCDuH)
- **Issues & PRs:** Welcome! Feel free to open an issue for bugs, module ideas, or themes.

## License

Released under the [MIT License](LICENSE).
