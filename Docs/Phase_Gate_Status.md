# Phase Gate Status — *DHARANI: Monsoon & Steel* (Final Audit: Phases 0–11)

**Audit Date:** 2026-12-31 (Final All-Phase Gate Audit — Pass #5)  
**Auditor:** Game Development Manager (Executive Producer + Godot 4.8 Technical Gatekeeper)  
**Scope:** Complete Lifecycle (**Phases 0–11**): Code, Data, Shaders, Tooling, CI/CD, Export Configs & Docs  
**Project Root:** `/home/antigravity/dharani-game/`

---

## 1. Final Executive Phase Status (Phases 0–11)

> **Honest Environment Note:** Godot 4.8 binary, export templates, `godot-cpp` prebuilt libs, and Android SDK/NDK are **not installed on this sandbox VM**. All code/data/spec/CI artifacts are **`PASS`**; binary compilation/export, physical device soak tests, and human sign-offs are honestly marked **`PENDING_EXTERNAL`**.

| Phase | Code / Data / Spec / CI | External Build / Device / Human | Notes |
| :--- | :---: | :---: | :--- |
| **Phase 0 — Vision, Naming & Charter Lock** | **`PASS`** | **`PENDING_EXTERNAL`** | `DEF-001`–`DEF-005`, `DEF-007` closed; awaiting Human Lead sign-off (`DEF-009`). |
| **Phase 1 — Technical Foundation & Simulation** | **`PASS`** | — | 4/4 automated verification suites pass (exit 0); all 4 `.gdshader` files GLES3/Mobile/Forward+ safe. |
| **Phase 2 — Greybox Core Loop (*Drishti ↔ Danda*)** | **`PASS`** | **`PENDING_EXTERNAL`** | `DEF-006` manifest/bridge done; 4 `.obj` meshes **24/24 `--strict`** budget pass; local PC `godot-cpp` link pending. |
| **Phase 3 — Vertical Slice (Single Biome & *Jala*)** | **`PASS`** | **`PENDING_EXTERNAL`** | `DEF-010` resolved; `AiCommander`, Act I Kalinga Pivot, Theme, PC/Android HUDs, UTF-8 CSV (`en/hi/ta/mr`, 37 rows). Headless Godot boot pending binary. |
| **Phase 4 — Systems Depth, Epochs & Cross-Play** | **`PASS`** | **`PENDING_EXTERNAL`** | `lockstep_net.hpp/.cpp` (under `src/sim/`), `panchayat_guild.hpp/.cpp` verified; live 2-client PC↔Android soak pending. |
| **Phase 5 — Six Coalitions & Campaign Production** | **`PASS`** | **`PENDING_EXTERNAL`** | **All 6 canonical faction JSONs** validated (**33/33 checks, 0 errors**); `act2_act3_campaigns.gd` verified. Human tone review pending. |
| **Phase 6 — Art, Audio & 6-Tier Polish** | **`PASS`** | **`PENDING_EXTERNAL`** | Shaders, ArtBible, audio buses, rig/OpenVAT specs, and 6-tier `hardware_probe.gd` ready. Final 3D art bake & cultural sign-off pending. |
| **Phase 7 — AI, Balance & Multiplayer Hardening** | **`PASS`** | **`PENDING_EXTERNAL`** | `balance_simulator.py` **PASS** (1,600 skirmishes, 45.12% / 54.88%); 30-min real-device soak pending. |
| **Phase 8 — Feature Complete & Full QA** | **`PASS`** | **`PENDING_EXTERNAL`** | `telemetry_profiler.gd` + `Phase4_to_11_Production_Runbook.md` ready; Feature Freeze sign-off pending. |
| **Phase 9 — Localization, Sensitivity & Compliance** | **`PASS`** | **`PENDING_EXTERNAL`** | Zero AoE/Yuga drift; UTF-8 CSV (`en/hi/ta/mr`) validated; external cultural/legal advisor sign-off pending. |
| **Phase 10 — 6-Tier Performance & Release Candidate** | **`PASS`** | **`PENDING_EXTERNAL`** | `export_presets.cfg` (`Android APK`, `Android AAB`, `Windows Desktop`, `Linux Desktop`), `Tools/export_all.sh/.bat`, `.github/workflows/build_release.yml`, and `Docs/Export_Guide_APK_And_EXE.md` ready. Signed `.apk`/`.aab`/`.exe` build requires external Godot 4.8 + NDK/templates. |
| **Phase 11 — Launch, Telemetry & Live Patch** | **`PASS`** | **`PENDING_EXTERNAL`** | Runbook & release workflow in place; store publishing, relay monitoring, and staging rollback test pending. |

**Executive Tally (Phases 0–11):**
- **Code / Data / Spec / CI Readiness:** **`12 / 12 PASS`** · `0 REVISE` · `0 ESCALATE`
- **External Binary / Device / Human Gates:** **`10 PENDING_EXTERNAL`** (requires local PC/CI with Godot 4.8 + Android NDK/SDK, physical Android phones, and Human Lead / advisor sign-offs)

---

## 2. Final Automated Verification Suite (All Exit `0`)

| Command | Result | Key Metrics |
| :--- | :---: | :--- |
| `python3 Tools/schema_validator.py` | **`PASS`** | **10 JSON files scanned**, **6/6 factions validated**, 16 unit squads across 8 archetypes, `monsoon_curves.json`; **33 checks, 0 errors**. |
| `python3 Tools/balance_simulator.py` | **`PASS`** | 6/6 counter-triangle checks pass; **1,600 skirmishes**: Magadha **45.12%** \| Sahyadri **54.88%** (within 45.0%–55.0% target band). |
| `python3 Tools/asset_budget_checker.py --input ArtSource/greybox_asset_manifest.json --strict` | **`PASS`** | **24 passed, 0 failed** across 4 starter `.obj` assets × 6 tiers. |
| `ctest --test-dir build_cpp --output-on-failure` | **`PASS`** | **1/1** `dharani_sim_tests` passed in **0.01 s** (100%). |

---

## 3. Verified Phase 4–11 Deliverables

- **All 6 Canonical Faction JSONs (`Data/factions/`):** `magadha_league.json`, `sahyadri_confederacy.json`, `kaveri_maritime.json`, `mewar_sun_clans.json`, `vijayanagara_guild.json`, `kamarupa_wardens.json`.
- **C++ Phase 4 Systems (`GodotProject/gdext/src/sim/`):** `lockstep_net.hpp/.cpp` *(note: located under `src/sim/`)*, `panchayat_guild.hpp/.cpp`.
- **GDScript 2.0 Campaign & Telemetry:** `GodotProject/scripts/act2_act3_campaigns.gd` *(note: `SAMRAJYA_IRON` is an ending enum label, not an epoch)*, `GodotProject/scripts/telemetry_profiler.gd`.
- **Export & CI/CD Pipeline:** `GodotProject/export_presets.cfg` (`Android APK`, `Android AAB`, `Windows Desktop`, `Linux Desktop`), `Tools/export_all.sh` (executable), `Tools/export_all.bat`, `.github/workflows/build_release.yml`.
- **Production & Export Docs:** `Docs/Phase4_to_11_Production_Runbook.md`, `Docs/Export_Guide_APK_And_EXE.md`.

---

## 4. Final Defect Ticket Register

- **`CLOSED` (9):** `DEF-001`, `DEF-002`, `DEF-003`, `DEF-004`, `DEF-005`, `DEF-006` *(manifest/bridge done; PC link in `PENDING_EXTERNAL`)*, `DEF-007`, `DEF-008`, `DEF-010`.
- **`OPEN — PENDING_EXTERNAL` (1):** `DEF-009` (Human Lead Phase 0 sign-off).

---

## 5. GitHub CI/CD Verification Update (2026-12-31, PR #1)

- **Repository:** `https://github.com/k98badshah-code/dharani-game` (Git LFS enabled for `*.blend`, `*.glb`, `*.exr`, `*.wav`, `*.ogg`, `*.png`).
- **Branch / PR:** `fix/cross-platform-validators-and-ci` → **[PR #1](https://github.com/k98badshah-code/dharani-game/pull/1)** (awaiting Human Lead approval before merge to `main`).
- **Fixes Applied:**
  1. `Tools/schema_validator.py` & `Tools/balance_simulator.py`: replaced hardcoded `/home/antigravity/dharani-game/Data` with `Path(__file__).resolve().parent.parent / "Data"`.
  2. `GodotProject/project.godot`: set `run/main_scene="res://scenes/main_greybox.tscn"` under `[application]`.
  3. `GodotProject/shaders/baoli_water.gdshader`: fixed invalid Godot 4.8 render mode `depth_draw_alpha_prepass` → `depth_prepass_alpha`.
  4. `.github/workflows/build_release.yml`: added Android SDK (`platform-tools`, `platforms;android-35`, `build-tools;35.0.0`), Gradle template extraction from `android_source.zip`, optional `ANDROID_KEYSTORE_BASE64` release signing with `--export-debug` fallback, temporary `dharani.gdextension` guard until `gdext/bin/` is compiled, and `dharani.pck` uploads for Windows/Linux.
- **Verified CI Run ([52921998291](https://github.com/k98badshah-code/dharani-game/actions/runs/52921998291)):**
  - `Validators & C++20 Sim Core`: **`PASS`** (10 s) — all 3 Python validators + C++20 `ctest` green on `ubuntu-24.04`.
  - `Export APK, AAB, EXE & Linux`: **`PASS`** (2 m 47 s) — all 4 artifacts uploaded:
    - `dharani-windows-exe` (`38,460,444` bytes; `dharani.exe` + `dharani.pck`)
    - `dharani-linux-x86_64` (`31,178,183` bytes; `dharani.x86_64` + `dharani.pck`)
    - `dharani-android-apk` (`28,799,631` bytes; debug-signed test APK)
    - `dharani-android-aab` (`27,401,552` bytes; debug-signed test AAB)
- **Remaining External Gates:**
  - Human Lead approval to merge PR #1 into `main`.
  - Configure `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_ALIAS`, and `ANDROID_KEYSTORE_PASSWORD` in GitHub Secrets for signed release APK/AAB exports.
  - Build native `godot-cpp` GDExtension binaries (`GodotProject/gdext/bin/`) for Windows/Linux/Android.
  - Local Windows PC `cmake`/`ctest` not yet installed (CI runs C++20 tests cleanly).
