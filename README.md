<div align="center">

# Piercer Rich Presence (GTA VI)

**Discord Rich Presence for GTA VI on PC — works in-game via ViceHook or standalone with a built-in simulator.**

`C++17` · `x64` · `VODKA` · `VIctory` · `Darner` · `larp` · `LarpCity`

[Português](README.pt-BR.md) · [License](LICENSE.md)

</div>

---

Made this because setting up Rich Presence shouldn't take 10 steps or creating your own Discord app. Drop it in, open Discord, done.

You get **both** in one repo:
- **In-game plugin (`piercer_richpresence_gtavi.asi`)** — pulls live character, zone (1,144 Leonida spots), wanted stars, speed, combat/water status and criminal profile straight from the game.
- **Simulator (`build/simulator.exe`)** — don't have the game open (or installed)? Run it standalone and it cycles smoothly through zones, leads, stars, speeds and profiles on its own.

Zero extra DLLs. Links only against `KERNEL32.dll`, `msvcrt.dll` and `ViceHook.dll`.

## Quick start

Just run **`start.bat`**:

- `[1]` Install to **VODKA**, **VIctory**, **Darner**, **larp** or **LarpCity** (auto-detects what you have)
- `[2]` Run simulator (console, neighbor routing + simulated clock)
- `[3]` Run simulator in **System Tray** (`--tray`, runs quietly near the clock with Pause / Next / Open `.ini` / Exit)
- `[4]` Visual config editor with **live Discord card preview**
- `[5]` Apply a preset (`Clean` / `Roleplay` / `Full`)
- `[6]` Toggle Windows auto-start (launches simulator in Tray)
- `[7]` Test card on Discord for 20s
- `[8]` Check for updates on GitHub Releases
- `[9]` Uninstall from runners
- `[B]` Rebuild everything + run unit tests

Or do it by hand: copy `build/piercer_richpresence_gtavi.asi` into your runner's `mods\` folder. If there's no `.ini` next to it yet, one gets created automatically on launch.

## Simulator flags

You can pass flags straight to `build/simulator.exe` if you want to lock something down:

```bat
build\simulator.exe piercer_richpresence_gtavi.ini --character lucia --wanted 3 --interval 20
build\simulator.exe --once
```

| Flag | What it does |
|---|---|
| `--tray` / `--silent` | Run hidden in the Windows System Tray (right-click menu: Pause, Next scene, Open `.ini`, Exit) |
| `--character jason\|lucia` | Lock the lead |
| `--wanted 0..5` | Lock wanted stars |
| `--profile 0..5` | Lock criminal profile tier |
| `--interval <sec>` | Fixed switch interval (5–600s) |
| `--once` | Send one update and exit |

## Config (`piercer_richpresence_gtavi.ini`)

Save as UTF-8 next to the `.asi` (or next to `simulator.exe`). It reloads automatically within 3 seconds — no restart needed.

Templates live in `config/` (`en` and `pt-BR`).

**Placeholders:** `{character}`, `{zone}`, `{wanted}`, `{stars}`, `{level}`, `{profile}`, `{speed}`, `{status}`, `{time}`.

Empty/disabled fields clean up dangling separators (`·`, `|`, `—`, `-`) automatically, and long lines trim cleanly on UTF-8 boundaries.

| Section | Notes |
|---|---|
| `[general]` | `language = auto` (`en`, `pt-BR`, `es`, `fr`, `de`, `it`, `pl`, `ru`) — auto-detects Windows language and applies defaults; explicit `[text]` keys still override |
| `[discord]` | Leave `client_id` empty to use the built-in default (`1585810306649694210`), or put your own |
| `[text]` | Card lines, `details_url`/`state_url` (click links), character names, loading text, wanted format, `{status}` strings |
| `[criminal_profile]` | Tier names (`0..5`), native read toggle (`read = 1`), game value map |
| `[images]` | Large logo, hover text (`Grand Theft Auto VI`), `logo_url`/`small_url` (click links to Discord), profile icons (`0..5`) |
| `[buttons]` | Defaults to `Discord` (`https://discord.gg/framezerodevelopment`) and `Site` (`https://framezero.store`). Leave label empty to hide |
| `[show]` | Toggle `zone`, `wanted`, `profile`, `elapsed` |
| `[options]` | `update_interval` (5–60s), `clear_on_loading`, `notify_on_connect` |
| `[simulator]` | `interval_min`, `interval_max`, `random_order` |

> Note: Discord never shows clickable Rich Presence buttons on your own profile — only people viewing your profile see and can click them.

## Under the hood

- Non-blocking single-thread IPC over `\\.\pipe\discord-ipc-0..9` (`PeekNamedPipe` before reads, `PING`/`PONG` handled, auto-retry every 15s in-game / 5s in simulator).
- Rate-limited to `update_interval` (default `5s`, matches Discord's 5 updates / 20s window) and skips identical payloads.
- Combat (`IS_PED_SHOOTING`, `IS_PED_IN_MELEE_COMBAT`) is OR-latched every frame so quick shots aren't missed between 1 Hz ticks.
- Criminal profile reads native `0x6FD083FFCF8D1155` (tries the lead's stat scope hash if it returns `6`, and falls back to the built-in estimate if unmapped).

## Build

MinGW-w64 (what `scripts\build.bat` uses):
```bat
scripts\build.bat
```

CMake (Visual Studio / Ninja):
```bat
cmake -S . -B C:\b\prp -A x64
cmake --build C:\b\prp --config Release
C:\b\prp\Release\presence_test.exe
```

GitHub Actions builds and runs `presence_test.exe` on every push (`.github/workflows/build.yml`).

## Layout

```text
config/     en & pt-BR .ini templates
scripts/    build.bat, install.bat, uninstall.bat, test_discord.bat
SDK/        ViceHook SDK
src/        plugin.cpp, presence.h, discord_ipc.h, zones.h
tests/      presence_test.cpp
tools/      rpc_test.cpp, simulator.cpp
start.bat   1-click menu
```

## Quick fixes

- **Nothing shows on Discord:** turn on *User Settings → Activity Privacy → Share your detected activities with others*, and make sure Discord and the game run at the same privilege level.
- **Can't find `ViceHook.log`:** newer VODKA/VISE builds log to `vise.log` (search for `piercer_richpresence_gtavi`).
- **Stuck on `(estimated)`:** normal if playing another model or if the game returns `6` for the profile native.
- **Slow images:** external URLs take a moment to proxy on Discord's side; see [docs/ART_ASSETS.md](docs/ART_ASSETS.md) to host them directly in your Discord Developer Portal.

## Links

Discord: **[discord.gg/framezerodevelopment](https://discord.gg/framezerodevelopment)** · Store: [framezero.store](https://framezero.store/) · [GitHub](https://github.com/PIERCER13) · [YouTube](https://www.youtube.com/@framezerodevelopment) · [Instagram](https://www.instagram.com/framezerodevelopment) · [TikTok](https://www.tiktok.com/@framezerodevelopment)

## License

GPL v3 or later — see [LICENSE.md](LICENSE.md) and [LICENSE](LICENSE).
