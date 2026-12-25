@echo off
chcp 65001 >nul
cd /d "%~dp0.."
if not exist "build\rpc_test.exe" call "scripts\build.bat"
if errorlevel 1 exit /b 1

set "INI=piercer_richpresence_gtavi.ini"
if not "%~1"=="" set "INI=%~1"
"build\rpc_test.exe" "%INI%" 20
pause
