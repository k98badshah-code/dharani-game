@echo off
setlocal enabledelayedexpansion

REM DHARANI: Monsoon & Steel - 6-tier launcher (Windows)
REM Usage: run_tier.bat <phone_low|phone_mid|phone_high|pc_low|pc_mid|pc_high> [extra godot args...]

set "TIER=%~1"
if "%TIER%"=="" set "TIER=pc_mid"

set "SCRIPT_DIR=%~dp0"
set "PROJECT_DIR=%SCRIPT_DIR%..\GodotProject"
if "%GODOT_BIN%"=="" set "GODOT_BIN=godot"

if /I "%TIER%"=="phone_low" (
    set "RENDERER=gl_compatibility"
    set "RES=960x540"
) else if /I "%TIER%"=="phone_mid" (
    set "RENDERER=mobile"
    set "RES=1280x720"
) else if /I "%TIER%"=="phone_high" (
    set "RENDERER=mobile"
    set "RES=1600x900"
) else if /I "%TIER%"=="pc_low" (
    set "RENDERER=gl_compatibility"
    set "RES=1280x720"
) else if /I "%TIER%"=="pc_mid" (
    set "RENDERER=forward_plus"
    set "RES=1920x1080"
) else if /I "%TIER%"=="pc_high" (
    set "RENDERER=forward_plus"
    set "RES=2560x1440"
) else (
    echo Unknown tier: %TIER% 1>&2
    echo Valid tiers: phone_low ^| phone_mid ^| phone_high ^| pc_low ^| pc_mid ^| pc_high 1>&2
    exit /b 1
)

set "DHARANI_QUALITY_TIER=%TIER%"
echo Launching DHARANI tier=%TIER% renderer=%RENDERER% project=%PROJECT_DIR%
"%GODOT_BIN%" --path "%PROJECT_DIR%" --resolution %RES% --rendering-method %RENDERER% %2 %3 %4 %5 -- --tier=%TIER%
