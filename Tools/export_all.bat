@echo off
setlocal enabledelayedexpansion
REM One-command headless export script for DHARANI: Monsoon & Steel (Godot 4.8-stable on Windows)
REM Outputs: build_exports\dharani.exe, dharani.x86_64, dharani.apk, dharani.aab

set "ROOT_DIR=%~dp0.."
set "PROJECT_DIR=%ROOT_DIR%\GodotProject"
set "OUT_DIR=%ROOT_DIR%\build_exports"
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

if "%GODOT_BIN%"=="" (
  where godot4 >nul 2>nul && set "GODOT_BIN=godot4"
)
if "%GODOT_BIN%"=="" (
  where godot >nul 2>nul && set "GODOT_BIN=godot"
)
if "%GODOT_BIN%"=="" (
  echo [ERROR] Godot 4.8 binary not found on PATH. Set GODOT_BIN=C:\path\to\Godot_v4.8-stable_win64.exe
  exit /b 1
)

echo === Running pre-export validators ===
python "%ROOT_DIR%\Tools\schema_validator.py" || exit /b 1
python "%ROOT_DIR%\Tools\balance_simulator.py" || exit /b 1
python "%ROOT_DIR%\Tools\asset_budget_checker.py" --input "%ROOT_DIR%\ArtSource\greybox_asset_manifest.json" --strict || exit /b 1

echo === Exporting Windows Desktop (.exe) ===
"%GODOT_BIN%" --headless --path "%PROJECT_DIR%" --export-release "Windows Desktop" "%OUT_DIR%\dharani.exe" || exit /b 1

echo === Exporting Linux Desktop (.x86_64) ===
"%GODOT_BIN%" --headless --path "%PROJECT_DIR%" --export-release "Linux Desktop" "%OUT_DIR%\dharani.x86_64" || exit /b 1

echo === Exporting Android APK (.apk) ===
"%GODOT_BIN%" --headless --path "%PROJECT_DIR%" --export-release "Android APK" "%OUT_DIR%\dharani.apk" || exit /b 1

echo === Exporting Android App Bundle (.aab) ===
"%GODOT_BIN%" --headless --path "%PROJECT_DIR%" --export-release "Android AAB" "%OUT_DIR%\dharani.aab" || exit /b 1

echo === Done! Exports written to %OUT_DIR% ===
dir "%OUT_DIR%"
