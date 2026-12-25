@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion
cd /d "%~dp0.."

echo ==================================================
echo   piercer_richpresence_gtavi - Installer
echo   VODKA / VIctory / Darner / larp / LarpCity
echo ==================================================
echo.

if not exist "build\piercer_richpresence_gtavi.asi" (
    echo [INFO] .asi binary not found in build\. Building first...
    call "scripts\build.bat"
    if errorlevel 1 exit /b 1
)

set COUNT=0
if exist "%USERPROFILE%\Desktop\Launcher VODKA\vodka-win64\mods" call :add "%USERPROFILE%\Desktop\Launcher VODKA\vodka-win64\mods" "VODKA (Desktop)"
if exist "%LOCALAPPDATA%\VODKA\mods" call :add "%LOCALAPPDATA%\VODKA\mods" "VODKA (LocalAppData)"
if exist "%LOCALAPPDATA%\victory\mods" call :add "%LOCALAPPDATA%\victory\mods" "VIctory"
if exist "%LOCALAPPDATA%\darner\mods" call :add "%LOCALAPPDATA%\darner\mods" "Darner"
if exist "%LOCALAPPDATA%\larp\mods" call :add "%LOCALAPPDATA%\larp\mods" "larp"
if exist "%LOCALAPPDATA%\LarpCity\mods" call :add "%LOCALAPPDATA%\LarpCity\mods" "LarpCity"
if defined LARP_MODS_DIR if exist "%LARP_MODS_DIR%" call :add "%LARP_MODS_DIR%" "LARP_MODS_DIR"

if %COUNT%==0 (
    set /p "TARGET=No known runner found. Enter your mods folder path: "
    call :install_to "!TARGET!"
    goto done
)

echo [INFO] Detected runner(s):
for /l %%i in (1,1,%COUNT%) do (
    echo   [%%i] !LABEL_%%i! -^> !PATH_%%i!
)
if %COUNT% gtr 1 echo   [A] Install to ALL detected runners
echo   [C] Enter a custom mods folder path
echo.
set /p "CHOICE=Select target [1]: "
if "!CHOICE!"=="" set "CHOICE=1"

if /i "!CHOICE!"=="C" (
    set /p "TARGET=Enter your mods folder path: "
    call :install_to "!TARGET!"
    goto done
)
if /i "!CHOICE!"=="A" (
    for /l %%i in (1,1,%COUNT%) do call :install_to "!PATH_%%i!"
    goto done
)
set "TARGET=!PATH_%CHOICE%!"
if "!TARGET!"=="" (
    echo [ERROR] Invalid selection.
    exit /b 1
)
call :install_to "!TARGET!"

:done
echo.
set /p "TST=Send a 15s preview card to Discord now? (Y/N, Enter = Y): "
if /i not "!TST!"=="N" (
    if exist "piercer_richpresence_gtavi.ini" (
        "build\rpc_test.exe" "piercer_richpresence_gtavi.ini" 15
    ) else if not "!LAST_INI!"=="" (
        "build\rpc_test.exe" "!LAST_INI!" 15
    )
)
echo.
echo [OK] Done. Open Discord and launch GTA VI.
echo      Support ^& updates: https://discord.gg/framezerodevelopment
set /p "JOIN=Open Framezero Discord in your browser? (Y/N, Enter = N): "
if /i "!JOIN!"=="Y" start "" "https://discord.gg/framezerodevelopment"
pause
exit /b 0

:add
set "NEW_PATH=%~1"
for /l %%i in (1,1,%COUNT%) do (
    if /i "!PATH_%%i!"=="!NEW_PATH!" exit /b 0
)
set /a COUNT+=1
set "PATH_%COUNT%=%~1"
set "LABEL_%COUNT%=%~2"
exit /b 0

:install_to
set "DEST=%~1"
if not exist "!DEST!" (
    echo [ERROR] Folder not found: !DEST!
    exit /b 1
)
copy /y "build\piercer_richpresence_gtavi.asi" "!DEST!\piercer_richpresence_gtavi.asi" >nul
if not exist "!DEST!\piercer_richpresence_gtavi.ini" (
    if exist "piercer_richpresence_gtavi.ini" (
        copy /y "piercer_richpresence_gtavi.ini" "!DEST!\piercer_richpresence_gtavi.ini" >nul
    ) else (
        copy /y "config\piercer_richpresence_gtavi.en.ini" "!DEST!\piercer_richpresence_gtavi.ini" >nul
    )
    echo [OK] Created piercer_richpresence_gtavi.ini in: !DEST!
) else (
    echo [INFO] Existing piercer_richpresence_gtavi.ini preserved in: !DEST!
)
set "LAST_INI=!DEST!\piercer_richpresence_gtavi.ini"
echo [OK] Installed piercer_richpresence_gtavi.asi to: !DEST!
exit /b 0
