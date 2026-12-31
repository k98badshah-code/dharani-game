# Phases 4–11 Production Runbook

**Project:** *DHARANI: Monsoon & Steel* (Godot 4.8 PC + Android)  
**Canonical Terminology:** Resources `Anna` / `Kashta` / `Loha` / `Mudra` + dynamic `Jala` (`Grishma`, `Varsha`, `Sharad`, `Hemanta`) | Epochs `Vasti`, `Shreni`, `Durga`, `Digvijaya` | Realms: *Magadha League*, *Sahyadri Hill Confederacy*, *Kaveri Maritime Union*, *Mewar Sun Clans*, *Vijayanagara Guilds*, *Kamarupa River Wardens*.  
**Gate Rule:** Every phase exits only when all required items are `PASS` and critical defects = `0`.

---

## Phase 4 — Systems Depth, Epochs & Cross-Play Prototype
- **Core Systems Checklist:**
  - [ ] All 4 Epochs (`Vasti` → `Shreni` → `Durga` → `Digvijaya`) unlock with verified `Anna`/`Kashta`/`Loha`/`Mudra` costs in `Data/`.
  - [ ] Dynamic `Jala` transitions cleanly through `Grishma` → `Varsha` → `Sharad` → `Hemanta` with zero navmesh softlocks.
  - [ ] *Drishti ↔ Danda* camera hand-off meets `<= 0.6 s` target (instant snap fallback on L1 Low Phone).
  - [ ] Dharma–Danda alignment ledger updates morale, diplomacy, and levy modifiers deterministically.
  - [ ] All 4 victory conditions reachable (Conquest, Sovereign Mandate, Guild Hegemony, Campaign Charter).
  - [ ] Sacred site courtyard stewardship & siege-block invariant verified in both RTS and TPP modes.
- **Cross-Play Prototype:**
  - [ ] Two-client PC ↔ Android skirmish completes 10 min without simulation desync.
  - [ ] Squad Visual Scaling keeps identical hitboxes/DPS across L1 (6–8 visual units) and L5/L6 (24–32 visual units).
- **Automated Check:** Run `python3 Tools/schema_validator.py` and `python3 Tools/balance_simulator.py`.

---

## Phase 5 — Rig/VAT Sign-Off & Campaign/Coalition Production
- **Character Rig & VAT (Vertex Animation Texture) Sign-Off:**
  - [ ] Skeletal hero rigs (*Raghav*, *Devaki*, mounts) pass deformation checks for *Danda* melee, parry, rally horn, and mount/dismount.
  - [ ] Crowd/squad VAT bake completed for all 6 coalitions; loop seams clean across idle, march, spear brace, charge, hit, and rout states.
  - [ ] Per-tier bone/vertex budgets pass `Tools/asset_budget_checker.py --strict`.
  - [ ] Readability check in *Drishti* high-angle camera (distinct silhouettes & colorblind-safe heraldry).
- **Six Realms & *The Broken Mudra* Campaign:**
  - [ ] Unique coalition traits live for *Magadha League*, *Sahyadri Hill Confederacy*, *Kaveri Maritime Union*, *Mewar Sun Clans*, *Vijayanagara Guilds*, and *Kamarupa River Wardens*.
  - [ ] Acts I–III (all 9 missions) completable end-to-end; Act I *Kalinga Pivot* choice carries cleanly into Act III Mission 3.2.
  - [ ] *Baan* rocket volleys (Epoch 4 `Digvijaya` / Act III) respect era authenticity rules.

---

## Phase 6 — Biome Dress, Lighting & Audio Mastering
- **Biome Dressing & Shader Pass:**
  - [ ] **Riverine Plains (Act I):** Floodplain terraces, timber-and-mudbrick *Vasti* halls, sluice bunds, bamboo groves.
  - [ ] **Monsoon Coast (Act II):** Granite/laterite quays, tide-reactive shoals, non-lootable coastal stone sanctuary courtyards.
  - [ ] **Sahyadri Highlands (Act III):** Basalt *Durga* walls, curved *gomukha* gates, rain cisterns, mist-drenched ridge trails.
  - [ ] Sacred sanctuary boundaries visibly clear from *Drishti* and *Danda* views.
- **Audio Mastering:**
  - [ ] Dynamic `Jala` ambience stems cross-fade smoothly across `Grishma`, `Varsha`, `Sharad`, and `Hemanta`.
  - [ ] Acoustic percussion & coalition stingers balanced to `-14 LUFS` integrated (PC) / `-16 LUFS` mobile headroom with limiter preventing clipping during 100+ unit clashes.
  - [ ] Respectful sonic treatment around sacred sanctuary courtyards.
  - [ ] Android OGG/Opus compression fits within mobile package memory budget.

---

## Phase 7 — AI, Balance Hardening & Cross-Play Soak
- [ ] *Mantri* (player assistant) AI preserves queued build orders and passive defense while player fights in *Danda* mode.
- [ ] AI vs. AI skirmish matrix shows all 6 coalitions inside `44%–56%` win-rate band.
- [ ] `30-min` mixed PC ↔ Android LAN/relay soak completes with `0` deterministic desyncs and verified replay hash parity.
- [ ] Disconnect/reconnect restores live match state cleanly without losing squad ownership.
- [ ] Zero degenerate single-unit or single-epoch exploit strategies remain open.

---

## Phase 8 — Localization QA, Feature Freeze & Full Regression
- **Feature Freeze Gate:** No new gameplay systems added after Phase 8 sign-off.
- **Localization QA:**
  - [ ] Canonical spelling parity across UI, campaign briefs, and `Data/strings/` (`Anna`, `Kashta`, `Loha`, `Mudra`, `Jala`, `Vasti`, `Shreni`, `Durga`, `Digvijaya`, `Baan`).
  - [ ] Zero prohibited AoE or *Sangramapatha* Yuga terms (automated grep = `0` hits).
  - [ ] Text overflow/truncation pass on `16:9` phone, notched Android safe areas, `16:10` deck/laptop, and `21:9` ultrawide.
  - [ ] Subtitles, UI scale slider, and colorblind-friendly faction markers verified.
- **Regression Sweep:** Full playthrough of all 9 campaign missions, skirmish maps, onboarding tutorial (`< 5 min`), and mid-mission save/load integrity.

---

## Phase 9 — 6-Tier Profiling, Thermal Soak & External Historical Review
- **6-Tier Performance Profiling:**
  - [ ] **L1 Low Phone:** `>= 30 fps` floor, `0.65×–0.75×` scale, blob shadows, 6–8 visual units/squad.
  - [ ] **L2 Mid Phone:** `30–60 fps`, `0.80×–0.90×` scale, 10–14 visual units/squad.
  - [ ] **L3 High Phone:** `60 fps`, `1.0×` scale, 16–20 visual units/squad.
  - [ ] **L4 Low Desktop:** `60 fps @ 1080p`, 16–20 visual units/squad.
  - [ ] **L5 Mid Desktop:** `60–90 fps @ 1080p–1440p`, 24 visual units/squad.
  - [ ] **L6 High Desktop:** `90–144 fps @ 1440p–4K`, 28–32 visual units/squad.
- **45-Minute Android Thermal Soak (Mandatory Real Devices):**
  - [ ] **Budget Device (MediaTek Helio G85, 4 GB RAM, L1 preset):** `45 min` continuous skirmish + *Drishti ↔ Danda* swaps. Verify no OOM kill, no severe FPS collapse below `24 fps` sustained after throttle, peak skin temp comfortable.
  - [ ] **Mid Device (Snapdragon 695, 6 GB RAM, L2 preset):** `45 min` continuous monsoon cycle match. Verify steady frame pacing, battery drain within expected band, zero Vulkan driver crashes.
- **Firebase Test Lab Matrix:**
  - [ ] Run automated Robo + smoke game-loop test across representative low/mid/high Android API levels (`API 28–35`), verifying zero fatal exceptions, ANRs, or notch-overlap bugs.
- **External Historical & Cultural Review:**
  - [ ] Independent historical/cultural advisor reviews `Docs/Historical_Accuracy_Register.md`, campaign scripts (especially Act I *Kalinga Pivot*), sacred site scenes, and faction portraits.
  - [ ] All advisor notes resolved or logged with Human Lead sign-off.

---

## Phase 10 — Release Candidate, Steamworks & Google Play Billing
- **Release Candidate Build:**
  - [ ] Export signed `dharani.apk`, `dharani.aab`, `dharani.exe`, and `dharani.x86_64` per [Export_Guide_APK_And_EXE.md](file:///home/antigravity/dharani-game/Docs/Export_Guide_APK_And_EXE.md).
  - [ ] SHA-256 checksums recorded and clean-machine installs verified on Windows & Android.
  - [ ] Zero P0/P1 defects open.
- **Steamworks (PC) Checklist:**
  - [ ] Store capsule art, screenshots, and trailer (all depicting canonical era styling & respectful sacred sites).
  - [ ] Steam depots configured (`Windows`, `Linux`), cloud save sync tested, achievements mapped to campaign & victory milestones.
  - [ ] Content survey, age rating, and open-source/Godot attribution file bundled.
- **Google Play & Play Billing (Android) Checklist:**
  - [ ] Signed `.aab` uploaded to Internal Testing → Closed Beta → Production tracks with Play App Signing enabled.
  - [ ] Play Billing library integration tested with sandbox license testers (cosmetic banners/charter packs only — **zero pay-to-win stats**).
  - [ ] Data safety form, privacy policy URL, IARC rating questionnaire, and target API compliance completed.

---

## Phase 11 — Launch, Monitoring & Live Ops Backlog
- **Launch Day Readiness:**
  - [ ] Cross-play relay/matchmaking health alerts & crash-reporting dashboards active (PC + Android).
  - [ ] Staging rollback runbook tested once; Day-1 known-issues post drafted.
  - [ ] Release tag pushed and hotfix branch reserved.
- **Initial Live Ops Backlog (Prioritized Post-Launch):**
  1. **Hotfix Slot (Week 1–2):** Device-specific shader/Vulkan glitches, thermal tuning tweaks, balance outliers from live win-rate telemetry.
  2. **Community Skirmish Pack (Month 1):** 2 new monsoon maps (delta archipelago + arid stepwell valley) + spectator replay sharing.
  3. **Campaign Challenge Modes (Month 2):** *Dharma*-only and *Iron Danda* modifiers + leaderboard time trials for *The Broken Mudra*.
  4. **Coalition Cosmetics & Banners (Ongoing):** Historically grounded heraldry, shield motifs, and commander armor variants (strictly non-gameplay affecting).
  5. **Accessibility & Localization Expansion:** Additional Indian regional UI/subtitle packs (Hindi, Tamil, Marathi, Assamese, Kannada) following external advisor review.
