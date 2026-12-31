# Export Guide: Signed `dharani.apk`, `dharani.aab`, and `dharani.exe`

**Project:** *DHARANI: Monsoon & Steel* (Godot 4.8-stable)  
**Outputs:** `build_exports/dharani.apk`, `build_exports/dharani.aab`, `build_exports/dharani.exe`, `build_exports/dharani.x86_64`

> **Environment Note (Important):**  
> This remote Linux VM **does not** have the **Godot 4.8 binary**, **Godot 4.8 Export Templates**, **Android SDK/NDK**, or release signing keystores preinstalled. It is used for design docs, JSON data, validators, GDScript/C++ source, and build orchestration scripts. To produce real, signed `dharani.apk`, `dharani.aab`, and `dharani.exe` binaries, use **Option A (Local PC)** or **Option B (GitHub Actions)** below.

---

## Prerequisites (Shared)

Before running either option, confirm you have:
1. Repository cloned locally (or pushed to GitHub) with the **six canonical realms** (*Magadha League*, *Sahyadri Hill Confederacy*, *Kaveri Maritime Union*, *Mewar Sun Clans*, *Vijayanagara Guilds*, *Kamarupa River Wardens*) and clean validator status.
2. **Release Android Keystore** (`dharani-release.jks`) generated once and backed up offline:
   ```bash
   keytool -genkey -v -keystore dharani-release.jks \
     -alias dharani_key -keyalg RSA -keysize 2048 -validity 10000
   ```
   > **Security:** Never commit `.jks` files or passwords to Git.
3. Godot export presets configured inside `GodotProject/export_presets.cfg` matching the exact preset names expected by `Tools/export_all.sh`:
   - `"Windows Desktop"`
   - `"Linux Desktop"`
   - `"Android APK"`
   - `"Android AAB"`

---

## Option A — Local PC Export (Godot 4.8 + `Tools/export_all.sh` / `.bat`)

### 1. Install Toolchain (One-Time)
- **Godot 4.8-stable (Standard)** + **Export Templates** (`Editor → Manage Export Templates → Download and Install`).
- **OpenJDK 17** (required for Android Gradle builds).
- **Android SDK & NDK** (via Android Studio SDK Manager):
  - Android SDK Platform (target API required by Google Play, e.g., API 35)
  - Build-Tools (matching Gradle version)
  - NDK (Godot 4.8 recommended r26+/r27+)
  - Command-line Tools
- Configure paths in Godot: **Editor → Editor Settings → Export → Android**:
  - Set `Java SDK Path`, `Android SDK Path`, and `Release Keystore` / `User` / `Password` (or pass via environment variables).

### 2. Run One-Command Export (macOS / Linux / Git Bash on Windows)
From the repository root:
```bash
# Optionally point to your Godot 4.8 binary if it is not on PATH
export GODOT_BIN="/path/to/godot4.8"

# Run validators + optional C++20 ctest + export all 4 targets
bash Tools/export_all.sh
```
This script automatically:
1. Runs `Tools/schema_validator.py`, `Tools/balance_simulator.py`, and `Tools/asset_budget_checker.py --strict`.
2. Runs `ctest --test-dir build_cpp` if `build_cpp/` exists.
3. Exports headless release binaries to `build_exports/`:
   - `build_exports/dharani.exe` (Windows Desktop)
   - `build_exports/dharani.x86_64` (Linux Desktop)
   - `build_exports/dharani.apk` (Android APK — direct device sideload / thermal soak)
   - `build_exports/dharani.aab` (Android App Bundle — Google Play upload)

### 3. Windows CMD / PowerShell Equivalent (`Tools/export_all.bat` or direct commands)
If running natively in Windows Command Prompt without Git Bash, use `Tools/export_all.bat` (if present in your checkout) or run the four Godot commands directly:
```bat
set GODOT_BIN=C:\Tools\Godot_v4.8-stable_win64_console.exe
mkdir build_exports 2>nul

python Tools\schema_validator.py
python Tools\balance_simulator.py
python Tools\asset_budget_checker.py --input ArtSource\greybox_asset_manifest.json --strict

"%GODOT_BIN%" --headless --path GodotProject --export-release "Windows Desktop" ..\build_exports\dharani.exe
"%GODOT_BIN%" --headless --path GodotProject --export-release "Linux Desktop"   ..\build_exports\dharani.x86_64
"%GODOT_BIN%" --headless --path GodotProject --export-release "Android APK"     ..\build_exports\dharani.apk
"%GODOT_BIN%" --headless --path GodotProject --export-release "Android AAB"     ..\build_exports\dharani.aab
```

### 4. Verify Signed Outputs Locally
```bash
# Verify Android APK signature
apksigner verify --print-certs build_exports/dharani.apk

# Verify AAB signature
jarsigner -verify -verbose -certs build_exports/dharani.aab

# Record SHA-256 checksums for release gate
sha256sum build_exports/dharani.*
```

---

## Option B — GitHub Actions CI Export (`.github/workflows/build_release.yml`)

Use this option if you prefer clean, reproducible cloud builds without installing the Android NDK locally.

### 1. Encode Keystore & Add Repository Secrets
Base64-encode your keystore locally:
```bash
base64 -w 0 dharani-release.jks > keystore.b64.txt
```
In GitHub (**Settings → Secrets and variables → Actions**), add:
- `ANDROID_KEYSTORE_BASE64` — contents of `keystore.b64.txt`
- `ANDROID_KEYSTORE_ALIAS` — e.g., `dharani_key`
- `ANDROID_KEYSTORE_PASSWORD` — keystore password
- `ANDROID_KEY_PASSWORD` — key password (if different)

*(Delete `keystore.b64.txt` after saving the secret.)*

### 2. Trigger the Release Workflow
Add or ensure `.github/workflows/build_release.yml` is present in your repository, then push a release tag (or trigger manually via **Actions → Run workflow**):
```bash
git tag v1.0.0-rc1
git push origin v1.0.0-rc1
```

### 3. Expected Workflow Steps (`.github/workflows/build_release.yml`)
1. Checkout repository & install Python 3.
2. Run pre-export checks: `schema_validator.py`, `balance_simulator.py`, `asset_budget_checker.py --strict`.
3. Install **Godot 4.8-stable + Export Templates**, **OpenJDK 17**, and **Android SDK/NDK**.
4. Decode `ANDROID_KEYSTORE_BASE64` into a temporary runner path (never logged or cached).
5. Run `bash Tools/export_all.sh` (or per-target matrix jobs).
6. Upload signed artifacts: `dharani.exe`, `dharani.x86_64`, `dharani.apk`, `dharani.aab`, plus `SHA256SUMS.txt`.
7. Remove the temporary decoded keystore in an `if: always()` cleanup step.

### 4. Download & Smoke-Test Artifacts
1. Open the finished workflow run under GitHub **Actions**.
2. Download the artifact bundle (`dharani-release-artifacts`).
3. Sideload `dharani.apk` onto your **Helio G85 (L1)** and **Snapdragon 695 (L2)** test phones:
   ```bash
   adb install -r dharani.apk
   ```
4. Launch `dharani.exe` on a clean Windows PC and verify resources (`Anna`/`Kashta`/`Loha`/`Mudra`/`Jala`), Epochs (`Vasti`/`Shreni`/`Durga`/`Digvijaya`), and *Drishti ↔ Danda* camera transition (`<= 0.6 s`).
5. Upload `dharani.aab` to **Google Play Console** (Internal Testing track) and `dharani.exe` + `dharani.x86_64` to **Steamworks** depots.

---

## Quick Troubleshooting

| Symptom | Likely Cause | Fix |
| :--- | :--- | :--- |
| `Godot 4.8 binary not found` | Missing `GODOT_BIN` or not on `PATH` | Set `export GODOT_BIN=/full/path/to/godot` |
| `Invalid export preset name` | Preset name mismatch in `export_presets.cfg` | Ensure presets are named exactly `"Windows Desktop"`, `"Linux Desktop"`, `"Android APK"`, `"Android AAB"` |
| `Keystore was tampered with / incorrect password` | Wrong CI secret or base64 newline issue | Re-encode with `base64 -w 0` and update GitHub Secret |
| `NDK / Gradle build failed` | Mismatched SDK/NDK or Java version | Use OpenJDK 17 and Godot 4.8's recommended Android NDK |
| `asset_budget_checker.py` exits non-zero | Asset exceeds L1–L6 poly/texture tier cap | Optimize mesh LODs/textures in `ArtSource/` before re-exporting |
