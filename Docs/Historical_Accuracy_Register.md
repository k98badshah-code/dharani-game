# Historical Accuracy & Cultural Sensitivity Register

**Project:** *DHARANI: Monsoon & Steel*  
**Maintainer:** Historical & Narrative Designer  
**Purpose:** Single source of truth governing naming, sacred architecture rules, historical grounding, sensitivity review, and prohibited terminology across all docs, code, UI, and audio scripts.

---

## 1. Inspired Coalition Naming Policy

To honor historical inspiration while giving players balanced, respectful, and original strategic identities—and avoiding caricatures of living communities—all playable factions use **inspired coalition names**:

| Approved Coalition Name | Primary Historical Inspiration | Approved Short Tag | Notes |
| :--- | :--- | :--- | :--- |
| **Magadha League** | Early Gangetic imperial & riverine states (Mauryan/Gupta era cues) | `MAG` | Focus on civic administration, river logistics, elephant vanguards |
| **Sahyadri Hill Confederacy** | Western Ghats hill-fort confederacies (Maratha-inspired terrain tactics) | `SAH` | Focus on ridge defense, monsoon mobility, local stewardship |
| **Kaveri Maritime Union** | Southern peninsular maritime networks (Chola/Pandya era ocean trade) | `KAV` | Focus on monsoon navigation, harbor guilds, deep-hull vessels |
| **Mewar Sun Clans** | Rajputana bastion & arid-plateau defense traditions | `MEW` | Focus on citadel resilience, stepwell water retention, shock lancers |
| **Vijayanagara Guilds** | Deccan artisan, banking, and market confederations | `VIJ` | Focus on metallurgy, *Shreni* trade hubs, urban aqueducts |
| **Kamarupa River Wardens** | Brahmaputra delta & eastern riverine kingdoms | `KAM` | Focus on amphibious vessels, marsh defense, bamboo engineering |

**Naming Rule:** Do not equate any single faction with a modern political party, contemporary community, or religious bloc. Coalitions are framed as **civic-territorial polities** containing diverse guilds, languages, and traditions.

---

## 2. Sacred Site Protection Rule (Hard Design Invariant)

Sacred architecture and sites—including **temples, stupas, viharas, mosques, stepwell shrines, sacred groves, and pilgrimage ghats**—are treated with strict cultural respect across both mechanics and story:

1. **Non-Lootable / Non-Desecratable:** Players **cannot** loot, raid, burn, or target sacred sanctuary interiors for *Mudra*, *Anna*, or score.
2. **Courtyard Stewardship Only:** Map objectives place capture rings on the **outer approach courtyard or watch-gate**, representing placing protective wardens—never occupying inner sanctums with combat units.
3. **Dharma Legitimacy Reward:** Safeguarding a sacred site from enemy raiders, clearing flood debris around pilgrimage steps, or preserving truce corridors grants steady **+Dharma legitimacy** and local morale aura.
4. **Siege Block & Splash Safeguard:** Direct artillery targeting on sanctuary footprints is disabled in UI/targeting code. Splash damage from nearby battles must clamp safely outside the sanctuary boundary.
5. **Story Framing:** Campaign missions never ask the player to destroy a sacred site as an objective.

---

## 3. Era Authenticity Notes

### Act I — Ash & River (c. 305–260 BCE)
- **Architecture & Materials:** Timber-and-mudbrick ramparts, packed-earth embankments, early dressed-stone foundations, carved wooden railings, rock-cut cisterns. Avoid late-medieval crenellated marble domes.
- **Arms & Armor:** Long leaf-bladed spears, composite bamboo bows, wicker/hide-and-iron-boss shields, war-elephants with timber howdahs, early iron swords, bronze standards. Avoid stirrup-heavy medieval plate cavalry and gunpowder.
- **Economy:** Silver/copper punch-marked coins (*Mudra* abstraction), grain storage pits, river ferries, royal edicts carved on stone pillars and copper plates.

### Act II — Sails of the Monsoon (c. 1012–1028 CE)
- **Architecture & Materials:** Granite-and-laterite harbor quays, carved stone coastal temples (protected), stepped irrigation tanks, brick merchant warehouses.
- **Naval & Warfare:** Sewn-plank and lashed-hull Indian Ocean craft, lateen/square monsoon sails, fire-pots and ballista-style deck engines (no heavy cast-iron broadside cannons in 1025 CE), composite archers, spear-and-shield marines.
- **Economy:** *Shreni* and *Manigramam*-inspired merchant guilds, pearl fisheries, spice/textile transshipment, bilingual port charters.

### Act III — Stone & Storm (c. 1650–1678 CE)
- **Architecture & Materials:** Basalt hill-fort (*Durga*) curtain walls, curved gateway barbs (*gomukha* approaches), stone rain-cisterns (*tanka*), reinforced earthen bastions.
- **Arms & Armor:** Curved talwars, straight patta gauntlets, chainmail-and-plate accents (*zirah*/*chahar-aina*), matchlocks, early brass swivels, iron-cased **Baan** rockets (stylized tactical volleys, historically grounded).
- **Economy:** *Hundi*-style credit notes, fortified mountain grain depots, hill-pass toll stations, pack-bullock supply trains.

---

## 4. Sensitivity Checklist (Gate Requirement)

Every script, mission brief, UI tooltip, audio bark, and art asset must pass:

- [ ] **No caricatured accents or monolithic speech** — Regional flavor uses crisp English with sparing, accurate Sanskrit/Tamil/Marathi/Prakrit/Assamese loanwords explained in context.
- [ ] **No religious villainization** — Conflicts stem from geopolitics, trade tolls, monsoon scarcity, and rival statecraft—not faith vs. faith tropes.
- [ ] **Sacred sites protected in both narrative and code** — Cannot be looted, burned, or targeted by siege.
- [ ] **Balanced gender representation** — **Raghav** and **Devaki** stand as equal strategic/civic pillars; female leaders, guild stewards, and defenders appear naturally across all six coalitions.
- [ ] **Respectful portrayal of the Kalinga Pivot** — War's human cost is shown solemnly without gratuitous gore or triumphalist cruelty; the *Dharma* path honors historical remorse and civic renewal.
- [ ] **No anachronistic caste stereotyping** — Roles are framed as civic trades/professions (*Shramika* laborers, *Shreni* artisans, *Mantri* stewards, *Senapati* commanders).
- [ ] **Glossary parity** — Every in-game Sanskrit/regional term matches one canonical spelling across Docs, JSON data, and UI strings.

---

## 5. Prohibited Terminology List

Do **not** use the following terms in player-facing text, design docs, asset names, or UI labels:

### Prohibited Age of Empires (AoE) Terms
- `Age I`, `Age II`, `Age III`, `Age IV`, `Dark Age`, `Feudal Age`, `Castle Age`, `Imperial Age` → **Use:** `Hearth (Vasti)`, `Guild (Shreni)`, `Citadel (Durga)`, `Sovereign (Digvijaya)`
- `Town Center` → **Use:** `Hearth Hall` / `Vasti Center` / `Sabha Seat`
- `Villager` → **Use:** `Shramika` / `Steward` / `Artisan`
- `Wonder` (as countdown building) → **Use:** `Sovereign Charter` / `Mahasabha Monument`
- `Relic` (as gold-generating church capture) → **Use:** `Mudra` / `Guild Charter` / `Archival Seal`
- `Monk` (as instant-conversion caster) → **Use:** `Envoy` / `Shastri` / `Herald` (diplomacy/morale only, no mind-control conversion)
- `Age Up` → **Use:** `Epoch Ascend` / `Advance Epoch`

### Prohibited *Sangramapatha* Yuga Names
- `Satya Yuga`, `Treta Yuga`, `Dvapara Yuga`, `Kali Yuga` → **Never use** for progression tiers, epochs, match states, or campaign acts. Use the four approved Epochs (`Vasti`, `Shreni`, `Durga`, `Digvijaya`) and four *Jala* seasons (`Grishma`, `Varsha`, `Sharad`, `Hemanta`).

### Automated Lint Check Recommendation
Include a CI/docs grep check in **Phase 01** and **Phase 09** verifying none of the prohibited terms appear in `Data/strings/` or `Docs/`.
