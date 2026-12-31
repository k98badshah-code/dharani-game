# DHARANI: Monsoon & Steel — Master Game Design Document

**Version:** 1.0 (Pre-Production Baseline)  
**Engine:** Godot 4.8 (PC Windows/Linux + Android)  
**Genre:** Hybrid Real-Time Strategy (RTS) & Third-Person Action-Command (TPP)  
**Campaign Title:** *The Broken Mudra*  
**Cultural & Naming Standard:** See [Historical_Accuracy_Register.md](file:///home/antigravity/dharani-game/Docs/Historical_Accuracy_Register.md)

---

## 1. High Concept & Pillars

*DHARANI: Monsoon & Steel* is a cross-platform Indian-history strategy-action game where players seamlessly shift between high-altitude **Drishti (RTS)** command and ground-level **Danda (TPP)** hero-captain combat across river valleys, monsoon coasts, and basalt ridges.

1. **Dual-Lens Sovereignty (*Drishti* ↔ *Danda*):** Command formations, logistics, and civic growth from above, or drop immediately into your active Senapati (commander) on the ground to parry charges, breach palisades, rally wavering squads, and activate terrain-anchored tactics.
2. **Living Monsoon & Water (*Jala*):** Seasonal rainfall, floodplains, stepwells, and canal locks reshape pathing, crop yields, fire spread, and river crossings inside every match.
3. **Dharma vs. Danda Legitimacy:** Power is balanced between civic stewardship (*Dharma*) and coercive force (*Danda*). Sacred sites cannot be arbitrarily looted; protecting and restoring them strengthens legitimacy, diplomacy, and morale.
4. **Fair Cross-Play Across 6 Hardware Tiers:** PC and Android players share one deterministic simulation truth with **Squad Visual Scaling** so phones stay smooth without changing unit hitboxes, DPS, or match outcomes.

---

## 2. Core Gameplay Loop: *Drishti* ↔ *Danda*

| Mode | Camera & Control | Core Verbs | Strategic Payoff |
| :--- | :--- | :--- | :--- |
| **Drishti (RTS)** | Elevated tactical camera (pan, zoom, tilt, smart touch groups on Android) | Construct settlements, route *Shramika* laborers, regulate *Jala* sluices, issue squad stances & flanking orders, trigger Epoch transitions | Macro economy, multi-front defense, logistics, diplomatic charters |
| **Danda (TPP)** | Over-the-shoulder hero-captain camera (PC: WASD/Mouse; Android: virtual stick + context buttons) | Light/heavy strikes, directional guard/parry, rally horn, banner plant, direct siege-mechanism operation, mount/dismount (horse, elephant howdah, war-barge deck) | Local morale surge, breach precision, boss/commander duels, capturing *Mudra* charters |

- **Transition Latency Target:** Smooth camera swoop in `<= 0.6 s` (snap fallback on Low Phone tier).
- **AI Hand-off Rule:** When in *Danda* mode, your *Drishti* sub-command (*Mantri* AI) maintains queued build orders and passive defense; when in *Drishti* mode, your Senapati fights conservatively using player-selected stance (Hold, Skirmish, Vanguard).
- **Tactical Focus (*Sankalpa*):** Landing clean parries, protecting *Shramika* convoys, or breaking ambushes in *Danda* builds *Sankalpa*, spent in *Drishti* for time-limited edict pulses (Forced March, Rain-Trench Fortify, Shield-Wall Hold).

---

## 3. Economy: 4 Core Resources + Dynamic *Jala*

| Resource | Sanskrit / Historical Cue | Primary Sources | Primary Uses |
| :--- | :--- | :--- | :--- |
| **Anna** (Grain & Provisions) | Rice, millet, lentils, pulses | Floodplain terraces, granaries, monsoon harvests | Unit recruitment, garrison upkeep, relief edicts |
| **Kashta** (Timber & Stone) | Sal/teak wood, bamboo, laterite, sandstone | Managed groves, quarries, river-raft logging | Civic hubs, stepwells, fortifications, river barges |
| **Mudra** (Bullion & Trade Coin) | Silver karshapanas, gold dinaras, guild credit | Caravans, coastal docks, *Shreni* workshops, tribute | Elite troops, diplomacy, maritime hulls, charter seals |
| **Loha** (Forged Iron & Alloy) | Wootz/bloomery iron, bronze fittings, saltpeter (late epochs) | Hill-ridge mines, bloomery kilns, artisan smelters | Heavy infantry arms, armor, artillery, fort gates |
| **Jala** (Dynamic Water) | Monsoon rainfall, rivers, *baoli* stepwells, tank reservoirs | Seasonal rain cycle, snowmelt feeds, dam/sluice control | Floods irrigation terraces, boosts mill output, extinguishes fire arrows, fills moats; **excess** floods low roads and slows heavy cavalry |

**Jala States (Match Cycle):** *Grishma* (Dry) → *Varsha* (Monsoon Surge) → *Sharad* (Autumn Post-Monsoon Boom) → *Hemanta* (Winter).

---

## 4. Epochs of Progression

Each realm advances through four historical-civic epochs (no Age of Empires terminology or Yuga labels):

| Epoch | Title | Focus & Signature Unlocks |
| :--- | :--- | :--- |
| **1** | **Hearth (*Vasti*)** | Village hearth, granary, basic stepwell, timber watchposts, militia spearmen, scouts, *Shramika* stewards. |
| **2** | **Guild (*Shreni*)** | Merchant halls, bloomery kilns, canal sluices, stone-faced bunds, light cavalry, coastal skiffs, early cross-realm trade routes. |
| **3** | **Citadel (*Durga*)** | Multi-tier bastions, war elephants, composite archers, river war-barges, guild charters, *Senapati* signature *Danda* techniques. |
| **4** | **Sovereign (*Digvijaya*)** | Grand *Sabhā* assembly, royal mint, heavy siege engines / late-era rocket carts (*Baan*), deep-hull ocean fleets, Supreme Charter victories. |

---

## 5. Six Playable Coalitions (Realms)

Inspired regional coalitions (see naming policy in `Historical_Accuracy_Register.md`):

| Coalition | Archetype | Economic / *Jala* Trait | Signature Strength |
| :--- | :--- | :--- | :--- |
| **Magadha League** | Riverine Imperialists | Bonus *Anna* & *Mudra* along navigable rivers; fast floodway repair | Disciplined infantry blocks, armored elephant vanguard, strong *Sabhā* decrees |
| **Sahyadri Hill Confederacy** | Highland Guerrillas | Reduced *Kashta* cost on ridges; ambush stealth in monsoon mist | Fast hill-fort construction, agile light cavalry, terrain-aware skirmishers |
| **Kaveri Maritime Union** | Oceanic Traders | Extra *Mudra* from sea lanes and coastal trade hubs | Twin-deck war ships, dockyard repair speed, coastal cannon/ballista barges |
| **Mewar Sun Clans** | Bastion Defenders | High stone *Durga* durability; water-cistern retention in *Grishma* dry season | Heavy shock lancers, resilient garrison morale near *Hearth* and sacred sites |
| **Vijayanagara Guilds** | Artisan Powerhouse | *Shreni* workshops generate bonus *Loha* and faster Epoch upgrades | Elite bronze-and-steel shock troops, booming multi-market economy, aqueducts |
| **Kamarupa River Wardens** | Delta Amphibians | Immune to light mud slow; bonus *Jala* storage in monsoon marshes | Amphibious river flotillas, bamboo-and-cane shock shields, monsoon ambushers |

---

## 6. Dharma–Danda Alignment System

Every coalition operates on a dynamic bipolar-but-balanced ledger tracked from `-100` (**Iron Danda**) through `0` (**Pragmatic Balance**) to `+100` (**High Dharma**). Neither pole is "evil" or "auto-lose," though extremes carry trade-offs.

- **Actions shifting toward Dharma (+):** Protecting neutral sacred sites, sparing retreating militias, repairing damaged village bunds, funding *Anna* relief during *Grishma*, honoring truce charters.
  - *Benefits:* Higher garrison morale, cheaper diplomatic treaties, faster neutral village alignment, legitimacy multiplier for **Sovereign Mandate** victory.
- **Actions shifting toward Danda (−):** Forced requisitioning from conquered *Shreni* markets, razing fortresses with heavy siege, punitive ambushes, ignoring *Anna* relief to fund war levies.
  - *Benefits:* Faster levy recruitment, higher shock/raid damage, intimidation bonus reducing enemy squad resolve, lower upkeep on mercenary bands.
- **Sacred Site Protection Rule (Hard Invariant):** Temples, viharas, stupas, mosques, stepwell shrines, and other sacred architecture **cannot be looted, desecrated, or targeted for arbitrary plunder**. A faction may contest only the surrounding *courtyard control zone* to place protective wardens. Safeguarding a sacred site grants steady **Dharma legitimacy** and passive morale aura; attempting to fire heavy siege directly into a sacred sanctuary is blocked by UI/gameplay rules and incurs severe command-dissent warnings if exploited via splash pathing.

---

## 7. Four Victory Paths

1. **Conquest (*Vijayashri*):** Capture or neutralize every rival coalition's primary *Durga* Citadel Seat (or force unconditional capitulation).
2. **Sovereign Mandate (*Dharma-Chakra*):** Hold the required **Sacred Site Stewardship** zones and accumulate target *Dharma* legitimacy while completing Epoch 4 (*Digvijaya*) civic charters and defending them through one full monsoon cycle.
3. **Guild Hegemony (*Shreni-Samrajya*):** Control dominant maritime/land trade routes, hold at least three *Mudra* trade charters, and sustain a peak *Mudra* treasury for a contested countdown.
4. **Campaign / Charter Objective (*Katha-Sankalpa*):** Available in custom scenarios and *The Broken Mudra* missions—complete bespoke dual *Drishti*+*Danda* historical objectives (e.g., escort a royal envoy across flooded crossings before monsoon peak).

---

## 8. Cross-Play & Squad Visual Scaling

To ensure fair PC ↔ Android cross-play on the same match server:

- **Single Simulation Truth:** All combat math, HP pools, collision cylinders, projectile arcs, and economy ticks run identically per squad entity regardless of device.
- **Squad Visual Scaling (Presentation Only):** A "Heavy Spear Squad" represents `1` logical squad with identical DPS and hitbox footprint.
  - *Desktop High / Ultra:* Renders `24–32` individual animated soldiers with cloth, dynamic shadows, and varied weapon meshes.
  - *Mid Phone / Low Desktop:* Renders `12–16` soldiers with simplified skeletal rigs.
  - *Low Phone:* Renders `6–8` crisp silhouette soldiers with high-contrast banner/formation markers and baked LOD shading.
- **Input Parity Aids:** Android receives radial formation wheels, smart focus-assist in *Danda* mode, and optional auto-follow camera smoothing without altering stat values.

---

## 9. Six-Tier Hardware Performance Matrix

| Tier | Target Profile | FPS Target | Resolution Scale | Shadows & Lighting | *Jala* Water / Particles | Squad Visual Count |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **L1 — Low Phone** | 3–4 GB RAM, older Mali/Adreno, OpenGL ES/Compatibility | 30 fps | 0.65×–0.75× | Blob/baked shadows, single directional sun | Simplified vertex-color water plane, minimal rain sprites | 6–8 / squad |
| **L2 — Mid Phone** | 6 GB RAM, mid-range Snapdragon/Dimensity, Vulkan Mobile | 30–60 fps | 0.80×–0.90× | Medium shadow cascade (1–2), baked GI probes | Stylized refraction + rain sheet shader | 10–14 / squad |
| **L3 — High Phone** | 8–12 GB RAM, flagship SoC, Vulkan Mobile | 60 fps | 1.0× | 2–3 cascades, soft PCF, subtle rim light | Dynamic shore foam, splash bursts, puddle sheen | 16–20 / squad |
| **L4 — Low Desktop** | Integrated GPU / older GTX laptop, 8 GB RAM | 60 fps @ 1080p | 0.85×–1.0× | 2 cascades, FXAA/TAA low | Full flood-level mesh, moderate rain/debris | 16–20 / squad |
| **L5 — Mid Desktop** | Dedicated mid GPU (RTX 3060 / RX 6600 class), 16 GB RAM | 60–90 fps @ 1080p–1440p | 1.0× | 4 cascades, SSAO, volumetric monsoon haze | Full *Jala* foam, dynamic mud tracks, high particles | 24 / squad |
| **L6 — High Desktop** | High-end GPU (RTX 4070+ / RX 7800+), 32 GB RAM | 90–144 fps @ 1440p–4K | 1.0× | Ultra shadows, SDFGI/SSIL, atmospheric scattering | Full multi-layer monsoon hydrology, dense foliage sway | 28–32 / squad |
