@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion
cd /d "%~dp0.."

echo ==================================================
echo   piercer_richpresence_gtavi - Uninstaller
echo ==================================================
echo.

set REMOVED=0
for %%D in (
    "%USERPROFILE%\Desktop\Launcher VODKA\vodka-win64\mods"
    "%LOCALAPPDATA%\VODKA\mods"
    "%LOCALAPPDATA%\victory\mods"
    "%LOCALAPPDATA%\darner\mods"
    "%LOCALAPPDATA%\larp\mods"
    "%LOCALAPPDATA%\LarpCity\mods"
    "%LARP_MODS_DIR%"
) do (
    if not "%%~D"=="" if exist "%%~D\piercer_richpresence_gtavi.asi" (
        del /f /q "%%~D\piercer_richpresence_gtavi.asi" >nul 2>&1
        if exist "%%~D\piercer_richpresence_gtavi.asi" (
            echo [WARN] Locked ^(close the game first^): %%~D\piercer_richpresence_gtavi.asi
        ) else (
            echo [OK] Removed .asi from: %%~D
            set /a REMOVED+=1
        )
        if exist "%%~D\piercer_richpresence_gtavi.ini" (
            set /p "DELINI=Remove .ini from %%~D too? (Y/N, Enter = N): "
            if /i "!DELINI!"=="Y" del /f /q "%%~D\piercer_richpresence_gtavi.ini" >nul 2>&1
        )
    )
)

if %REMOVED%==0 echo [INFO] Nothing found to remove.
echo.
pause
