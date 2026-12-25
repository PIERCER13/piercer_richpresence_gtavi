@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion
cd /d "%~dp0"

:menu
cls
echo ======================================================
echo   piercer_richpresence_gtavi  ^|  discord.gg/framezerodevelopment
echo ======================================================
echo.
echo   [1] Install to VODKA / VIctory / Darner / larp
echo   [2] Run simulator (console)
echo   [3] Run simulator in System Tray (background)
echo   [4] Visual config editor + live preview
echo   [5] Apply preset (Clean / Roleplay / Full)
echo   [6] Toggle Windows auto-start (Tray)
echo   [7] Test Discord card (20s)
echo   [8] Check for updates (GitHub)
echo   [9] Uninstall from runners
echo   [B] Rebuild all
echo   [D] Join Framezero Discord ^(support ^& updates^)
echo   [0] Exit
echo.
set /p "OP=Pick an option: "

if "%OP%"=="1" (
    call "scripts\install.bat"
    goto menu
)
if "%OP%"=="2" (
    if not exist "build\simulator.exe" call "scripts\build.bat"
    if errorlevel 1 ( pause & goto menu )
    cls
    "build\simulator.exe" "piercer_richpresence_gtavi.ini"
    pause
    goto menu
)
if "%OP%"=="3" (
    if not exist "build\simulator.exe" call "scripts\build.bat"
    if errorlevel 1 ( pause & goto menu )
    start "" "build\simulator.exe" "piercer_richpresence_gtavi.ini" --tray
    echo [OK] Simulator started in the System Tray ^(look near the clock^).
    timeout /t 2 >nul
    goto menu
)
if "%OP%"=="4" (
    powershell -NoProfile -ExecutionPolicy Bypass -File "scripts\config_editor.ps1"
    goto menu
)
if "%OP%"=="5" (
    echo.
    echo   [1] Clean     ^(minimal official look^)
    echo   [2] Roleplay  ^(character + zone + clock + status^)
    echo   [3] Full      ^(everything enabled^)
    set /p "PR=Select preset: "
    if "!PR!"=="1" powershell -NoProfile -ExecutionPolicy Bypass -File "scripts\apply_preset.ps1" -Preset clean
    if "!PR!"=="2" powershell -NoProfile -ExecutionPolicy Bypass -File "scripts\apply_preset.ps1" -Preset roleplay
    if "!PR!"=="3" powershell -NoProfile -ExecutionPolicy Bypass -File "scripts\apply_preset.ps1" -Preset full
    pause
    goto menu
)
if "%OP%"=="6" (
    powershell -NoProfile -ExecutionPolicy Bypass -File "scripts\autostart.ps1" -Action toggle
    pause
    goto menu
)
if "%OP%"=="7" (
    call "scripts\test_discord.bat"
    goto menu
)
if "%OP%"=="8" (
    powershell -NoProfile -ExecutionPolicy Bypass -File "scripts\check_update.ps1"
    pause
    goto menu
)
if "%OP%"=="9" (
    call "scripts\uninstall.bat"
    goto menu
)
if /i "%OP%"=="B" (
    call "scripts\build.bat"
    pause
    goto menu
)
if /i "%OP%"=="D" (
    start "" "https://discord.gg/framezerodevelopment"
    goto menu
)
if "%OP%"=="0" exit /b 0
goto menu
