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
echo   [2] Run simulator (no game needed)
echo   [3] Test Discord card (20s)
echo   [4] Uninstall from runners
echo   [5] Rebuild all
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
    call "scripts\test_discord.bat"
    goto menu
)
if "%OP%"=="4" (
    call "scripts\uninstall.bat"
    goto menu
)
if "%OP%"=="5" (
    call "scripts\build.bat"
    pause
    goto menu
)
if "%OP%"=="0" exit /b 0
goto menu
