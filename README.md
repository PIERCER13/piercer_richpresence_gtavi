<div align="center">

# Piercer Rich Presence (GTA VI)

**Discord Rich Presence for Grand Theft Auto VI story mode on PC with live zone, wanted level, criminal profile, speed, status and automatic config reload.**

VODKA · VIctory · Darner · larp · LarpCity · ViceHook · Windows x64

[Ler em Português](README.pt-BR.md)

</div>

---

## What it does

Shows a live, customizable card on your Discord profile while playing GTA VI story mode through VODKA / ViceHook, with no external runtime dependencies and 1-click installation.

| Area | What you get |
|---|---|
| **Live game data** | Playable character (`Jason` / `Lucia`), nearest of the 1,144 Leonida zones, wanted stars, speed (`km/h`) and dynamic status |
| **Criminal profile** | Reads the game's real criminal profile tier (Professional to Irredeemable) via native `0x6FD083FFCF8D1155`, with automatic estimate fallback |
| **HUD icons & hover** | GTA VI logo (hover shows `discord.gg/framezerodevelopment`) and the criminal profile face as small image |
| **Dual mode (1 system)** | Real in-game mode (`.asi` plugin for VODKA/ViceHook) **and** standalone Simulator mode (`start.bat` → option `2`) for users without the game |
| **Auto hot-reload** | Edit and save `piercer_richpresence_gtavi.ini` — changes apply automatically within 3 seconds, no restart needed |
| **Auto config creation** | Generates a default UTF-8 `.ini` automatically if missing next to the `.asi` |
| **Ready out of the box** | Built-in default Application ID — works immediately without creating a Discord app (still overridable in `.ini`) |
| **Discord buttons** | Default clickable buttons (`Discord` and `Site`), customizable or removable in `[buttons]` |
| **Safe reconnect** | Non-blocking local IPC pipe, clears stale errors on reconnect and retries every 15 seconds |
| **1-click tools** | `start.bat`, `install.bat`, `test_discord.bat` and `build.bat` included |
| **Languages** | Portuguese (BR) default template and English template in `examples/` |

## Requirements

| Requirement | Note |
|---|---|
| Grand Theft Auto VI (PC story mode) | Run under VODKA launcher or another ViceHook-compatible layer |
| ViceHook `0.12.0` or newer | Included in standard VODKA setups |
| Discord desktop app | Running at the same privilege level as the game |
| Discord Application ID | Free at [discord.com/developers/applications](https://discord.com/developers/applications) |

No extra DLLs or VC++ redistributable required (`KERNEL32.dll`, `msvcrt.dll` and `ViceHook.dll` only).

## Installation

1. Create an application at [discord.com/developers/applications](https://discord.com/developers/applications) named `Grand Theft Auto VI` and copy its **Application ID**.
2. Run **`install.bat`** (or open **`start.bat`** and pick option `1`):
   - Automatically detects **VODKA**, **VIctory**, **Darner**, **larp** and **LarpCity** `mods` folders (or lets you pick a custom path / install to all at once).
   - Copies `piercer_richpresence_gtavi.asi` and `piercer_richpresence_gtavi.ini`.
   - Optionally sends a 15-second preview card to Discord to verify your ID.
3. Open `piercer_richpresence_gtavi.ini` inside your `mods` folder and set `client_id` under `[discord]` (if not already set).
4. Start Discord and launch GTA VI via VODKA.

## Configuration

All settings live in `piercer_richpresence_gtavi.ini` (UTF-8) right next to `piercer_richpresence_gtavi.asi`. Save the file and the plugin reloads it automatically in-game.

Ready-to-use templates:
- `config/piercer_richpresence_gtavi.en.ini` (English)
- `config/piercer_richpresence_gtavi.pt-BR.ini` (Portuguese BR)

### Placeholders

| Placeholder | Description | Example |
|---|---|---|
| `{character}` | Active lead | `Lucia` / `Jason` |
| `{zone}` | Nearest area in Leonida | `Little Cuba, Vice City` |
| `{wanted}` | Formatted wanted line | `Wanted ★★★☆☆` / `Not wanted` |
| `{stars}` | Star bar | `★★★☆☆` |
| `{level}` | Numeric wanted level | `3` |
| `{profile}` | Criminal profile tier | `Violent` |
| `{speed}` | Current speed in km/h | `92` |
| `{status}` | Dynamic state | `Exploring`, `In combat`, `Evading police`, `In water`, `Wasted`, `92 km/h` |

### Main sections

| Section | Keys |
|---|---|
| `[discord]` | `client_id` (quotes and spaces are stripped automatically) |
| `[text]` | `details`, `state`, `wanted_some`, `wanted_none`, `max_stars`, `loading`, `jason`, `lucia`, `other`, `offshore`, `profile_hover`, `estimated`, `status_*` |
| `[criminal_profile]` | `tier_0..5`, `read` (`1` native / `0` estimate), `value_0..5` |
| `[images]` | `logo`, `logo_text`, `profile_0..5` |
| `[buttons]` | `label_1`, `url_1`, `label_2`, `url_2` (optional, `http://` or `https://`) |
| `[show]` | `zone`, `wanted`, `profile`, `elapsed` (`1` shown / `0` hidden) |
| `[options]` | `update_interval` (5–60s), `clear_on_loading` (`0`/`1`), `notify_on_connect` (`0`/`1`) |
| `[simulator]` | `interval_min` (5–600s), `interval_max` (5–600s), `random_order` (`1`/`0`) |

## Scripts and tools

| File | What it does |
|---|---|
| `start.bat` | **Main 1-click menu**: choose between real game install (`1`), simulated mode without the game (`2`), quick Discord test (`3`) or rebuild (`4`) |
| `install.bat` | Detects VODKA / VIctory / Darner / larp / LarpCity `mods` (or custom path), installs `.asi` + `.ini`, optionally tests Discord |
| `test_discord.bat` | Sends a sample card to Discord for 20 seconds without launching the game |
| `build.bat` | Rebuilds `piercer_richpresence_gtavi.asi`, `presence_test.exe`, `rpc_test.exe` and `simulator.exe` with `g++` and runs unit tests |

## Project structure

```text
piercer_richpresence_gtavi/
├── build/                              # Compiled .asi and test tools (gitignored)
├── config/                             # EN & PT-BR .ini templates
├── scripts/                            # build.bat, install.bat, test_discord.bat
├── SDK/                                # ViceHook SDK
├── src/
│   ├── discord_ipc.h                   # Non-blocking Discord IPC pipe client
│   ├── plugin.cpp                      # ViceHook script loop & auto hot-reload
│   ├── presence.h                      # Config, placeholders, buttons & JSON builder
│   └── zones.h                         # 1,144 Leonida map zones
├── tests/
│   └── presence_test.cpp               # Unit tests (no game or Discord needed)
├── tools/
│   ├── rpc_test.cpp                    # Standalone Discord card tester
│   └── simulator.cpp                   # Standalone simulator (no game required)
├── .gitignore
├── CHANGELOG.md
├── CMakeLists.txt
├── LICENSE
├── LICENSE.md
├── README.md
├── README.pt-BR.md
└── start.bat                           # Single 1-click entry point
```

## Troubleshooting

| Problem | Solution |
|---|---|
| Card does not appear on Discord | Check Discord **User Settings → Activity Privacy → Share your detected activities with others** |
| `Discord is not running` | Open the Discord desktop app. Make sure Discord and the game run at the same privilege level (not one as Administrator and the other not) |
| Invalid `client_id` | Re-copy the **Application ID** from the Discord Developer Portal and paste it into `[discord]` |
| No log file found | On newer VODKA/VISE builds, check `vise.log` (lines containing `piercer_richpresence_gtavi` or `ViceHook`); older setups write `ViceHook.log` |
| Duplicate cards | Ensure only one Rich Presence plugin is active inside your `mods` folder |
| Images missing | Discord may take a few seconds to proxy external URLs, or a Rockstar CDN URL may have changed (edit `[images]`) |

## Support

Discord: **[discord.gg/framezerodevelopment](https://discord.gg/framezerodevelopment)** · Store: [framezero.store](https://framezero.store/) · [GitHub](https://github.com/PIERCER13) · [YouTube](https://www.youtube.com/@framezerodevelopment) · [Instagram](https://www.instagram.com/framezerodevelopment) · [TikTok](https://www.tiktok.com/@framezerodevelopment)

## License

See [LICENSE.md](LICENSE.md) and [LICENSE](LICENSE). Built on top of [`GTA6RichPresence`](https://github.com/Clovis500c/gta6-rich-presence) by Clovis500c (GPL v3+) and the ViceHook SDK (MIT).
