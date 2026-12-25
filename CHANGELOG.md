# Changelog

## 1.1.0 — 2026-12-24
- Added System Tray mode (`--tray` / `--silent`) to `simulator.exe` with Pause, Next Scene, Open `.ini`, Open Folder and Exit.
- Added realistic neighbor-zone routing and simulated in-game clock to `simulator.exe`.
- Added live in-game clock support (`{time}`, `show.time`) using `CLOCK::GET_CLOCK_HOURS` / `CLOCK::GET_CLOCK_MINUTES`.
- Added WinForms visual config editor with live Discord card preview (`scripts/config_editor.ps1`).
- Added ready-to-use presets (`config/presets/clean.ini`, `roleplay.ini`, `full.ini`) + `scripts/apply_preset.ps1`.
- Added Windows auto-start toggle (`scripts/autostart.ps1`) and GitHub Releases update checker (`scripts/check_update.ps1`).
- Added Discord Art Assets guide (`docs/ART_ASSETS.md`).
- Added uninstaller (`scripts/uninstall.bat`), CLI flags in `simulator.exe`, and GitHub Actions CI (`.github/workflows/build.yml`).

## 1.0.0 — 2026-12-24
- Initial release of `piercer_richpresence_gtavi`.
- Dual mode: ViceHook `.asi` plugin + standalone Discord simulator.
- Auto `.ini` hot-reload (3s), auto-generation when missing, and non-blocking Discord IPC.
- Built-in default `client_id` and minimal buttons (`Discord` and `Site`).
- Multi-runner installer: VODKA, VIctory, Darner, larp, LarpCity.
