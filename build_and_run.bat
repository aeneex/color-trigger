@echo off
echo ===================================================
echo  Color Triggerbot - Rebuild ^& Launch Tool
echo ===================================================

echo [1/4] Terminating existing ColorTriggerbot process...
taskkill /F /IM ColorTriggerbot.exe >nul 2>&1

echo [2/4] Removing old executable...
if exist build\ColorTriggerbot.exe (
    del /f /q build\ColorTriggerbot.exe >nul 2>&1
)

echo [3/4] Setting compiler environment ^& building...
set "PATH=C:\Users\ixubux\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;%PATH%"

cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    pause
    exit /b %ERRORLEVEL%
)

cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Compilation failed!
    pause
    exit /b %ERRORLEVEL%
)

echo [4/4] Build successful! Launching ColorTriggerbot.exe...
start "" build\ColorTriggerbot.exe
echo Done!
