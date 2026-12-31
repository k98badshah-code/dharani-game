# Phase Gate Checklists (Phases 00 – 11)

**Project:** *DHARANI: Monsoon & Steel* (Godot 4.8 PC + Android)  
**Scoring:** Every item must be marked **`PASS`** or **`REVISE`**. Any **`REVISE`** on a required item blocks phase promotion until resolved or explicitly waived by the Human Lead.

---

## Phase 00 — Vision, Naming & Charter Lock
- **AI Responsibilities:** Draft `GDD_Master.md`, `Story_BrokenMudra_3Acts.md`, `Historical_Accuracy_Register.md`, `registry.json`, and this checklist. Run prohibited-term scan.
- **Human Responsibilities:** Approve core concept, coalition naming list, Sacred Site Protection Rule, and campaign scope.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Master GDD covers *Drishti ↔ Danda*, 4 resources + *Jala*, 4 epochs, 6 realms, Dharma–Danda, 4 victories, Squad Visual Scaling, and 6-tier hardware summary.
  - [ ] `PASS` / `REVISE` — Three-act story outline (*Ash & River*, *Sails of the Monsoon*, *Stone & Storm*) includes the **Kalinga Pivot** branching choice.
  - [ ] `PASS` / `REVISE` — Zero prohibited AoE or *Sangramapatha* Yuga terms in `Docs/`.
  - [ ] `PASS` / `REVISE` — Human Lead sign-off recorded.

## Phase 01 — Technical Foundation & Repo Standards
- **AI Responsibilities:** Set up Godot 4.8 project skeleton, folder conventions, CI/lint scripts (including prohibited-term check), and `Data/` JSON schemas.
- **Human Responsibilities:** Confirm target Android SDK/NDK versions, signing keystore vault process, and repo branching policy.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Godot 4.8 project boots cleanly in headless mode with zero errors.
  - [ ] `PASS` / `REVISE` — Export templates configured for PC (Win/Linux) and Android.
  - [ ] `PASS` / `REVISE` — Automated check validates JSON schemas and prohibited terminology.
  - [ ] `PASS` / `REVISE` — Input map supports PC mouse/keyboard + Android touch abstraction.

## Phase 02 — Greybox Core Loop (*Drishti ↔ Danda*)
- **AI Responsibilities:** Build playable greybox arena with camera swap, basic squad movement/combat, *Shramika* gathering, and *Danda* hero melee/parry.
- **Human Responsibilities:** Playtest feel of camera transition and combat responsiveness; flag clunky controls early.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Smooth *Drishti ↔ Danda* transition completes in `<= 0.6 s` (snap fallback on L1).
  - [ ] `PASS` / `REVISE` — All 4 core resources (*Anna*, *Kashta*, *Mudra*, *Loha*) collect and spend cleanly.
  - [ ] `PASS` / `REVISE` — *Sankalpa* meter charges in *Danda* and triggers at least one *Drishti* edict.
  - [ ] `PASS` / `REVISE` — Touch HUD prototype usable on Android phone viewport.

## Phase 03 — Vertical Slice: Single Biome & *Jala* Proof
- **AI Responsibilities:** Deliver one playable river-valley slice with dynamic *Jala* (`Grishma → Varsha → Sharad → Hemanta`), one protected sacred site courtyard, and Squad Visual Scaling across L1/L3/L5 presets.
- **Human Responsibilities:** Review visual readability, sacred site boundary clarity, and overall fun factor.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — *Jala* water changes visibly update terrain navmesh and crop/road modifiers.
  - [ ] `PASS` / `REVISE` — Direct siege targeting on sacred site interior is blocked by code and UI.
  - [ ] `PASS` / `REVISE` — Squad Visual Scaling preserves identical hitbox/DPS across L1 (6–8) and L5 (24).
  - [ ] `PASS` / `REVISE` — Slice runs stable 30 fps on L1 target profile and 60 fps on L5.

## Phase 04 — Systems Depth, Epochs & Cross-Play Prototype
- **AI Responsibilities:** Implement all 4 Epochs (`Vasti`, `Shreni`, `Durga`, `Digvijaya`), Dharma–Danda ledger, 4 victory paths, and initial PC ↔ Android LAN/relay sync.
- **Human Responsibilities:** Review pacing of Epoch transitions and validate Dharma vs. Danda balance philosophy.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — All 4 Epochs unlock cleanly with correct UI naming.
  - [ ] `PASS` / `REVISE` — Dharma–Danda ledger updates morale, trade, and levy modifiers reliably.
  - [ ] `PASS` / `REVISE` — All 4 victory conditions trigger proper match-end states.
  - [ ] `PASS` / `REVISE` — Two-client PC ↔ Android skirmish completes without desync.

## Phase 05 — Six Coalitions & Campaign Act Production
- **AI Responsibilities:** Author unique coalition traits, units, and all 9 campaign missions across Acts I–III (including Kalinga Pivot branching carryover).
- **Human Responsibilities:** Play through key Act climaxes (1.3, 2.3, 3.3); approve emotional tone and historical framing.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — All 6 coalitions playable with distinct silhouettes and bonuses.
  - [ ] `PASS` / `REVISE` — Acts I, II, and III completable start-to-finish with branching flags saved.
  - [ ] `PASS` / `REVISE` — Act I Kalinga Pivot choice visibly affects Act III Mission 3.2.
  - [ ] `PASS` / `REVISE` — Historical & sensitivity audit passes on every mission brief.

## Phase 06 — Art, Audio & 6-Tier Visual Polish
- **AI Responsibilities:** Replace greybox assets with era-accurate 3D LOD chains, lighting/weather passes, monsoon audio layers, and polished faction UI.
- **Human Responsibilities:** Art-direction approval on iconic silhouettes, lighting mood, and musical themes; cultural review sign-off.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — All era assets (BCE / 11th c. / 17th c.) pass authenticity check.
  - [ ] `PASS` / `REVISE` — Dynamic monsoon audio transitions smoothly between *Grishma*, *Varsha*, *Sharad*, and *Hemanta*.
  - [ ] `PASS` / `REVISE` — Safe-area cutouts, subtitles, and colorblind-friendly faction markers verified.
  - [ ] `PASS` / `REVISE` — Texture/audio budgets fit within Android APK/AAB size limits.

## Phase 07 — AI, Balance & Multiplayer Hardening
- **AI Responsibilities:** Tune *Mantri* assistant AI, enemy skirmish personalities, unit counters, and run automated balance simulations + 30-min cross-play soak tests.
- **Human Responsibilities:** Review win-rate matrix across all 6 coalitions and confirm competitive fairness between PC and Android.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Coalition skirmish win rates sit within target band (44%–56%) in AI sim runs.
  - [ ] `PASS` / `REVISE` — Zero simulation desync in 30-min mixed PC + Android soak tests.
  - [ ] `PASS` / `REVISE` — Disconnect/reconnect recovers match state cleanly.
  - [ ] `PASS` / `REVISE` — No degenerate single-unit or single-epoch cheese strategies remain open.

## Phase 08 — Feature Complete & Full Campaign QA
- **AI Responsibilities:** Complete full end-to-end regression pass across all 9 missions, skirmish maps, tutorials, save/load, and accessibility toggles.
- **Human Responsibilities:** Sign off on **Feature Freeze**; triage any remaining P2/P3 polish requests.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Feature Freeze approved; no new gameplay systems added after this gate.
  - [ ] `PASS` / `REVISE` — Save/load integrity verified across mid-mission and mid-campaign saves.
  - [ ] `PASS` / `REVISE` — Onboarding tutorial teaches *Drishti ↔ Danda* and *Jala* in under 5 minutes.
  - [ ] `PASS` / `REVISE` — Zero P0 blocker bugs open.

## Phase 09 — Localization, Sensitivity & Compliance Audit
- **AI Responsibilities:** Run final prohibited-term grep, glossary consistency check, external link/credits audit, and string-truncation UI pass.
- **Human Responsibilities:** External cultural/historical advisor final sign-off; legal/rating-board questionnaire confirmation.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Prohibited AoE / *Sangramapatha* Yuga check returns 0 matches.
  - [ ] `PASS` / `REVISE` — External sensitivity/historical advisor notes resolved.
  - [ ] `PASS` / `REVISE` — Age rating disclosures, privacy policy, and open-source attributions complete.
  - [ ] `PASS` / `REVISE` — Zero clipped/overlapping strings at phone & ultrawide resolutions.

## Phase 10 — 6-Tier Performance & Release Candidate
- **AI Responsibilities:** Profile and optimize all 6 tiers (L1–L6), generate signed PC installers and Android AAB/APK release candidates, and verify clean-machine installs.
- **Human Responsibilities:** Physical device smoke test on real Low/Mid/High Android phones and PC rigs; approve RC.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — L1 Low Phone holds >= 30 fps floor without crash or severe thermal throttle.
  - [ ] `PASS` / `REVISE` — L2–L6 tiers meet frame pacing and memory targets from `GDD_Master.md`.
  - [ ] `PASS` / `REVISE` — Zero P0/P1 defects open on Release Candidate build.
  - [ ] `PASS` / `REVISE` — Signed PC & Android artifacts checksum-verified.

## Phase 11 — Launch, Telemetry & Live Patch Readiness
- **AI Responsibilities:** Prepare launch notes, crash-reporting dashboards, hotfix rollback runbook, and Day-1 known-issues tracker.
- **Human Responsibilities:** Push store publish button (Steam/PC + Google Play), monitor community feedback, approve hotfix releases.
- **Gate Checklist:**
  - [ ] `PASS` / `REVISE` — Store listings, screenshots, and trailers reflect Sacred Site & historical standards.
  - [ ] `PASS` / `REVISE` — Cross-play server/relay monitoring alerts active.
  - [ ] `PASS` / `REVISE` — Rollback procedure tested once in staging.
  - [ ] `PASS` / `REVISE` — Post-launch patch cadence and owner contacts documented.
