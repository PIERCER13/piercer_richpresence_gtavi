<div align="center">

# Piercer Rich Presence (GTA VI)

**Zero-dependency Discord Rich Presence plugin & standalone simulator for Grand Theft Auto VI (PC story mode).**

`C++17` · `Windows x64` · `ViceHook SDK` · `Discord IPC` · `VODKA` · `VIctory` · `Darner` · `larp` · `LarpCity`

[Ler em Português](README.pt-BR.md) · [Changelog](CHANGELOG.md) · [License](LICENSE.md)

</div>

---

## Overview

`piercer_richpresence_gtavi` ships **two operating modes** from one C++17 codebase:

1. **In-game plugin (`piercer_richpresence_gtavi.asi`)** — attaches through the ViceHook compatibility layer, samples player state once per second (with per-frame combat latching so single-frame shots/melee are never dropped), reads the live criminal profile directly from the game, and publishes updates over Discord's local IPC named pipe.
2. **Standalone simulator (`build/simulator.exe`)** — runs without the game installed, transitioning smoothly across the 1,144 Leonida zones, wanted levels, speeds, combat states, and leads.

Both modes share the same configuration engine (`src/presence.h`), non-blocking IPC transport (`src/discord_ipc.h`), and 3-second automatic `.ini` hot-reloader.

---

## Architecture

```mermaid
flowchart LR
    Game["GTA VI Runtime\n(VODKA / VIctory / Darner / larp)"] --> Hook["ViceHook Bridge\n(src/plugin.cpp)"]
    Sim["Standalone Simulator\n(tools/simulator.cpp)"] --> Core
    Hook --> Core["Pure Logic Core\n(src/presence.h + src/zones.h)"]
    Config["piercer_richpresence_gtavi.ini\n(UTF-8, auto hot-reload)"] --> Core
    Core --> IPC["Non-Blocking IPC Client\n(src/discord_ipc.h)"]
    IPC --> Pipe["\\\\.\\pipe\\discord-ipc-0..9"]
    Pipe --> Discord["Discord Desktop Client"]
```

### Design choices

- **Zero external runtime dependencies:** statically linked (`-static-libgcc -static-libstdc++`); the compiled `.asi` imports only `KERNEL32.dll`, `msvcrt.dll`, and `ViceHook.dll`.
- **Non-blocking single-thread IPC:** uses `PeekNamedPipe` before every read — never spawns worker threads and never stalls the game's script fiber.
- **Rate-limit compliant:** throttles `SET_ACTIVITY` payloads to `update_interval` (default `5s`, clamped `5–60s`) to stay well within Discord's 5 updates / 20s limit, skipping duplicate JSON payloads.
- **Hot-reload without restarts:** polls file `ftLastWriteTime` every `3s` and re-parses UTF-8 config safely (stripping BOM, quotes, and whitespace).
- **Resilient reconnects:** clears stale error state on `READY`, responds to IPC `PING` (`op=3`) with `PONG` (`op=4`), and retries every `15s` in-game (`5s` in simulator).

---

## Game Natives & Data Sources

| Purpose | Native / Source | Sampling |
|---|---|---|
| Loading screen guard | `DLC::GET_IS_LOADING_SCREEN_ACTIVE` | Per frame |
| Player ped handle | `PLAYER::PLAYER_PED_ID` | Per frame |
| Combat edge latch | `PED::IS_PED_SHOOTING`, `PED::IS_PED_IN_MELEE_COMBAT` | Per frame (OR-latched) |
| Active lead hash | `PLAYER::VI_GET_PLAYER_CHARACTER_HASH` | 1 Hz |
| Wanted level | `PLAYER::GET_PLAYER_WANTED_LEVEL` | 1 Hz |
| World coordinates | `ENTITY::GET_ENTITY_COORDS` | 1 Hz (nearest of 1,144 zones) |
| Speed (`m/s` → `km/h`) | `ENTITY::GET_ENTITY_SPEED` | 1 Hz (clamped `0–200 m/s`) |
| Life / water state | `ENTITY::IS_ENTITY_DEAD`, `ENTITY::IS_ENTITY_IN_WATER` | 1 Hz |
| Criminal profile tier | `PLAYER::_0x6FD083FFCF8D1155` | 1 Hz (fallback to stat scope hash if `6`) |

> **Criminal profile mapping (`data.rpf`):** `4 = Professional`, `3 = Hardened`, `2 = Violent`, `1 = Sadistic`, `7 / 0 = Psycho`, `5 = Irredeemable`. Return value `6` indicates no native tier is mapped for the queried key; the plugin retries with the lead's stat scope (`0xB3634B85` for Lucia, `0x25350E5C` for Jason) and falls back to `ProfileEstimate` if unavailable.

---

## Quick Start

### Option A — 1-click menu (recommended)

Run **`start.bat`** from the repository root:

| Option | Action |
|---|---|
| `[1]` | Run `scripts/install.bat` — auto-detects **VODKA**, **VIctory**, **Darner**, **larp**, and **LarpCity** `mods` folders (supports installing to all or a custom path) |
| `[2]` | Launch standalone simulator (`build/simulator.exe`) — no game required |
| `[3]` | Send a 20s Discord preview card (`scripts/test_discord.bat`) |
| `[4]` | Rebuild binaries and execute unit tests (`scripts/build.bat`) |

### Option B — Manual installation

1. Copy `build/piercer_richpresence_gtavi.asi` into your runner's `mods` folder:
   - VODKA: `<vodka-dir>\mods\` or `%LOCALAPPDATA%\VODKA\mods\`
   - VIctory: `%LOCALAPPDATA%\victory\mods\`
   - Darner: `%LOCALAPPDATA%\darner\mods\`
   - larp / LarpCity: `%LOCALAPPDATA%\larp\mods\`, `%LOCALAPPDATA%\LarpCity\mods\`, or `%LARP_MODS_DIR%`
2. Optionally copy `config/piercer_richpresence_gtavi.en.ini` (or `.pt-BR.ini`) next to the `.asi` as `piercer_richpresence_gtavi.ini`. If omitted, a default `.ini` is generated automatically on first launch.
3. Open Discord and start the game.

---

## Configuration Reference

Saved as **UTF-8** beside the `.asi` (or next to `simulator.exe`). Edits apply live within `3s`.

### Placeholders

| Token | Output | Example |
|---|---|---|
| `{character}` | Active lead name | `Lucia` / `Jason` |
| `{zone}` | Nearest area + parent town/county | `Little Cuba, Vice City` |
| `{wanted}` | Formatted wanted string | `Wanted ★★★☆☆` / `Not wanted` |
| `{stars}` | Unicode star gauge | `★★★☆☆` |
| `{level}` | Integer wanted level | `3` |
| `{profile}` | Tier name (or `estimated` template) | `Violent` |
| `{speed}` | Rounded speed in `km/h` | `92` |
| `{status}` | Highest-priority state string | `Wasted`, `In combat`, `Evading police`, `In water`, `92 km/h`, `On the move`, `Exploring` |

Dangling separators (`·`, `|`, `—`, `-`) are stripped automatically whenever a section toggle hides a field. All text fields are safely truncated on **UTF-8 codepoint boundaries** to respect Discord's 128-byte limit.

### Sections

| Section | Keys & defaults |
|---|---|
| `[discord]` | `client_id` — optional; leave empty to use the built-in default Application ID (`1585810306649694210`), or supply your own |
| `[text]` | `details`, `state`, `wanted_some`, `wanted_none`, `max_stars` (`1–10`), `loading`, `jason`, `lucia`, `other`, `offshore`, `profile_hover`, `estimated`, `status_*` |
| `[criminal_profile]` | `tier_0..5`, `read` (`1` native / `0` estimate), `value_0..5` |
| `[images]` | `logo`, `logo_text` (default `discord.gg/framezerodevelopment`), `profile_0..5` |
| `[buttons]` | `label_1` (`Discord`), `url_1` (`https://discord.gg/framezerodevelopment`), `label_2` (`Site`), `url_2` (`https://framezero.store`) — leave a label empty to hide; only `http://` and `https://` URLs are accepted |
| `[show]` | `zone`, `wanted`, `profile`, `elapsed` (`1` / `0`) |
| `[options]` | `update_interval` (`5–60`), `clear_on_loading` (`0` / `1`), `notify_on_connect` (`0` / `1`) |
| `[simulator]` | `interval_min` (`5–600`), `interval_max` (`5–600`), `random_order` (`1` / `0`) |

> **Discord UI note:** clickable Rich Presence buttons are intentionally hidden on your **own** profile card in the Discord client — other users viewing your profile see and can click both buttons.

---

## Building & Testing

### MinGW-w64 (`g++` — zero extra runtime DLLs)

```bat
scripts\build.bat
```

Outputs in `build/`:
- `piercer_richpresence_gtavi.asi` — ViceHook plugin (`x64` shared library)
- `simulator.exe` — standalone presence simulator
- `rpc_test.exe` — single-shot Discord preview CLI (`rpc_test.exe [ini_path] [seconds] [tier]`)
- `presence_test.exe` — unit test suite covering INI parsing, BOM/quote stripping, defaults, native tier mapping, UTF-8 separator cleanup, speed status, button validation, and loading-clear behavior

### CMake (Visual Studio / Ninja)

```bat
cmake -S . -B build-cmake -A x64
cmake --build build-cmake --config Release
build-cmake\Release\presence_test.exe
```

---

## Project Layout

```text
piercer_richpresence_gtavi/
├── build/                              # Compiled binaries (gitignored)
├── config/
│   ├── piercer_richpresence_gtavi.en.ini
│   └── piercer_richpresence_gtavi.pt-BR.ini
├── scripts/
│   ├── build.bat                       # MinGW build + unit test runner
│   ├── install.bat                     # Multi-runner auto-installer
│   └── test_discord.bat                # 20s Discord preview wrapper
├── SDK/                                # ViceHook SDK headers, import lib, licenses
├── src/
│   ├── discord_ipc.h                   # Non-blocking Discord named-pipe IPC client
│   ├── plugin.cpp                      # ViceHook entry point & 1 Hz script loop
│   ├── presence.h                      # Pure config, templating, JSON & estimate logic
│   └── zones.h                         # 1,144 Leonida zone records
├── tests/
│   └── presence_test.cpp               # Standalone unit tests
├── tools/
│   ├── rpc_test.cpp                    # CLI preview utility
│   └── simulator.cpp                   # Smooth standalone presence simulator
├── .gitignore
├── CHANGELOG.md
├── CMakeLists.txt
├── LICENSE                             # GNU GPL v3.0 text
├── LICENSE.md                          # Attribution & third-party notices
├── README.md                           # English documentation
├── README.pt-BR.md                     # Portuguese (BR) documentation
└── start.bat                           # Unified 1-click menu
```

---

## Troubleshooting

| Symptom | Root cause / Fix |
|---|---|
| Card never appears in Discord | Enable **User Settings → Activity Privacy → Share your detected activities with others**. Confirm Discord is not running under a different elevation level than the game. |
| `Discord is not running` | Start the Discord desktop client (browser Discord does not expose `\\.\pipe\discord-ipc-*`). |
| Buttons not visible | Discord hides Rich Presence buttons when viewing your own profile; check from a second account or ask a friend. |
| `ViceHook.log` does not exist | Newer VODKA/VISE builds log under `vise.log` — filter for `piercer_richpresence_gtavi` or `ViceHook`. |
| Duplicate cards / flickering | Verify only one Rich Presence `.asi` is present in your `mods` directory. |
| Profile always shows `(estimated)` | Expected when playing a non-lead model, when `read = 0`, or when native `0x6FD083FFCF8D1155` returns `6` on an unmapped build/state. |
| External images slow to load | Discord proxies external HTTPS assets on first fetch. Upload assets directly under **Rich Presence → Art Assets** in the Discord Developer Portal for instant loading. |

---

## Security & Privacy

- Only the public Discord **Application ID** (`client_id`) is referenced — **never** embed a `Client Secret` or `Bot Token`.
- No network sockets are opened by the plugin itself; all communication stays on the local Windows named pipe `\\.\pipe\discord-ipc-0..9`.
- `.gitignore` excludes `build/` and local `piercer_richpresence_gtavi.ini`.

---

## Support

Discord: **[discord.gg/framezerodevelopment](https://discord.gg/framezerodevelopment)** · Store: [framezero.store](https://framezero.store/) · [GitHub](https://github.com/PIERCER13) · [YouTube](https://www.youtube.com/@framezerodevelopment) · [Instagram](https://www.instagram.com/framezerodevelopment) · [TikTok](https://www.tiktok.com/@framezerodevelopment)

## License

Licensed under the **GNU General Public License v3.0 or later**. See [LICENSE.md](LICENSE.md) and [LICENSE](LICENSE) for full attribution and third-party notices.
