@echo off
setlocal

set "IMAGE=cymra-linux-build"
set "PRESET=%~1"

if "%PRESET%"=="" set "PRESET=linux-debug"

set "SCRIPT_DIR=%~dp0"

echo Building Cymra for Linux: %PRESET%

docker run --rm ^
    -v "%SCRIPT_DIR%:/workspace" ^
    -w /workspace ^
    %IMAGE% ^
    bash -c "cmake --preset %PRESET% && cmake --build --preset %PRESET% && ctest --test-dir builds/linux/%PRESET:linux-=%% --output-on-failure"

if errorlevel 1 (
    echo Linux build failed!
    exit /b 1
)

echo Linux build completed.
endlocal