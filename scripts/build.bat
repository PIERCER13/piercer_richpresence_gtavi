@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0.."

if not exist "build" mkdir "build"

echo [1/4] Building presence_test.exe...
g++ -std=c++17 -O2 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -D_CRT_SECURE_NO_WARNINGS -I"src" -static -o "build\presence_test.exe" "tests\presence_test.cpp"
if errorlevel 1 goto fail

echo [2/4] Building rpc_test.exe...
g++ -std=c++17 -O2 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -D_CRT_SECURE_NO_WARNINGS -I"src" -static -o "build\rpc_test.exe" "tools\rpc_test.cpp"
if errorlevel 1 goto fail

echo [3/4] Building simulator.exe...
g++ -std=c++17 -O2 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -D_CRT_SECURE_NO_WARNINGS -I"src" -static -o "build\simulator.exe" "tools\simulator.cpp"
if errorlevel 1 goto fail

echo [4/4] Building piercer_richpresence_gtavi.asi...
g++ -std=c++17 -O2 -shared -DNOMINMAX -DWIN32_LEAN_AND_MEAN -D_CRT_SECURE_NO_WARNINGS -I"SDK\inc" -I"src" -static-libgcc -static-libstdc++ -Wl,-Bstatic -lstdc++ -lpthread -Wl,-Bdynamic -o "build\piercer_richpresence_gtavi.asi" "src\plugin.cpp" "SDK\lib\ViceHook.lib"
if errorlevel 1 goto fail

echo.
echo [OK] Build complete. Running unit tests...
"build\presence_test.exe"
if errorlevel 1 goto fail
echo.
echo Output: %CD%\build\
exit /b 0

:fail
echo.
echo [ERROR] Build or tests failed.
exit /b 1
