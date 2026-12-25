# Changelog

## 1.0.0 — 2026-12-24
- Initial release of `piercer_richpresence_gtavi`.
- Dual mode in a single package: in-game ViceHook `.asi` plugin and standalone Discord simulator (`tools/simulator.cpp`).
- Automatic `.ini` hot-reload every 3 seconds and auto-generation when missing.
- Dynamic placeholders: `{character}`, `{zone}`, `{wanted}`, `{stars}`, `{level}`, `{profile}`, `{speed}`, `{status}`.
- Optional clickable Discord buttons (`[buttons]`).
- Default image hover text set to `discord.gg/framezerodevelopment`.
- Non-blocking Discord IPC client with clean reconnect and error state reset.
- Standardized English codebase and 1-click scripts (`start.bat`, `install.bat`, `test_discord.bat`, `build.bat`).
- Multi-runner auto-detection in `install.bat`: VODKA, VIctory, Darner, larp, LarpCity and custom paths.
- Bilingual documentation (`README.md` and `README.pt-BR.md`).
