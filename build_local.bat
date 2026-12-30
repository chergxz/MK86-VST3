@echo off
chcp 65001 >nul
echo ============================================
echo   MK86 Vocal Chain - Local Windows Build
echo ============================================
echo.
cmake -B build -A x64
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed. Make sure Visual Studio Build Tools and CMake are installed.
    pause
    exit /b 1
)
cmake --build build --config Release --target MK86_VST3 --parallel
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)
echo.
echo [OK] Done! Your VST3 plugin is located at:
echo build\MK86_artefacts\Release\VST3\MK86 Vocal Chain.vst3
echo Copy it to: C:\Program Files\Common Files\VST3\
pause
