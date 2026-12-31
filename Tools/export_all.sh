#!/usr/bin/env bash
set -euo pipefail

# One-command headless export script for DHARANI: Monsoon & Steel (Godot 4.8-stable)
# Outputs: build/dharani.apk, build/dharani.aab, build/dharani.exe, build/dharani.x86_64

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
PROJECT_DIR="${ROOT_DIR}/GodotProject"
OUT_DIR="${ROOT_DIR}/build_exports"
mkdir -p "${OUT_DIR}"

GODOT_BIN="${GODOT_BIN:-$(command -v godot4 || command -v godot || true)}"
if [[ -z "${GODOT_BIN}" ]]; then
  echo "[ERROR] Godot 4.8 binary not found on PATH (set GODOT_BIN=/path/to/godot)." >&2
  echo "        Download Godot 4.8-stable Standard + Export Templates from https://godotengine.org/download/" >&2
  exit 1
fi

echo "==> Running pre-export validators..."
python3 "${ROOT_DIR}/Tools/schema_validator.py"
python3 "${ROOT_DIR}/Tools/balance_simulator.py"
python3 "${ROOT_DIR}/Tools/asset_budget_checker.py" --input "${ROOT_DIR}/ArtSource/greybox_asset_manifest.json" --strict

if [[ -d "${ROOT_DIR}/build_cpp" ]]; then
  echo "==> Running C++20 deterministic sim tests..."
  ctest --test-dir "${ROOT_DIR}/build_cpp" --output-on-failure
fi

echo "==> Exporting Windows Desktop (.exe)..."
"${GODOT_BIN}" --headless --path "${PROJECT_DIR}" --export-release "Windows Desktop" "${OUT_DIR}/dharani.exe"

echo "==> Exporting Linux Desktop (.x86_64)..."
"${GODOT_BIN}" --headless --path "${PROJECT_DIR}" --export-release "Linux Desktop" "${OUT_DIR}/dharani.x86_64"

echo "==> Exporting Android APK (.apk)..."
"${GODOT_BIN}" --headless --path "${PROJECT_DIR}" --export-release "Android APK" "${OUT_DIR}/dharani.apk"

echo "==> Exporting Android App Bundle (.aab)..."
"${GODOT_BIN}" --headless --path "${PROJECT_DIR}" --export-release "Android AAB" "${OUT_DIR}/dharani.aab"

echo "==> Done! Exports saved in ${OUT_DIR}:"
ls -lh "${OUT_DIR}"
