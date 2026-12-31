# DHARANI: Monsoon & Steel — Art Bible
## "Painted Sandstone & Bronze"

**Version:** 1.0  
**Target Engine:** Godot 4.8 (Compatibility GLES3 / Mobile Vulkan / Forward+ Vulkan & D3D12)  
**Target Camera:** 40 m RTS zoom baseline (`FOV 38°`, pitch `50°`, range `18 m – 68 m`)

---

## 1. Visual Direction: "Painted Sandstone & Bronze"

*DHARANI: Monsoon & Steel* pairs grounded South Asian historical architecture and metallurgy with the luminous warmth of painted miniature gouache. Every surface is built from clear, readable material blocks rather than high-frequency photographic noise so armies remain crisp across monsoon downpours, dry-season haze, and crowded sieges.

### Core Pillars
1. **Monumental Warmth vs. Monsoon Cool:** Architecture and terrain lean on sun-baked sandstone, red laterite, Vijayanagara granite, and Sahyadri basalt. Rain shifts the scene into slate-indigo skies, cool blue-white specular rims, and saturated wet stone.
2. **Painted Materiality:** Micro-noise is intentionally suppressed. Broad brush-like color gradients, cavity ambient occlusion baked into vertex colors, and hand-authored roughness breakup replace noisy 4K tiling detail.
3. **Metal as Punctuation:** Burnished temple bronze, aged brass, hammered iron, and Damascus steel provide high-value specular accents that separate elite units, banners, and war elephants from muted ground planes.
4. **Legibility Over Realism:** Readability at 40 m RTS zoom overrides 1:1 anatomical proportions.

### Value & Saturation Hierarchy
| Layer | Saturation (HSV) | Luminance Band | Role |
|---|---|---|---|
| **Terrain & Basalt Cliffs** | 15% – 38% | 0.22 – 0.52 | Quiet backdrop; zero visual competition with formations |
| **Modular Architecture (Baoli / Durga)** | 30% – 52% | 0.35 – 0.72 | Warm mid-ground framing; strong bevels catch rim light |
| **Foliage & Eri Water** | 28% – 48% | 0.20 – 0.48 | Cool organic contrast against sandstone plazas |
| **Units, Shields & Faction Trim** | 58% – 82% | 0.40 – 0.88 | Instant figure-ground pop; sharp team masks |
| **VFX, Hit-Flash & Projectiles** | 75% – 95% | 0.70 – 1.00 | Momentary tactical readability |

---

## 2. Silhouette Rules at 40 m RTS Zoom

At a 40 m camera distance (`1080p` desktop or `1440×720` mobile scaled viewport), `1.0 m` spans roughly `18–26 px` vertically. Every playable asset must pass the **Black-Fill Silhouette Test** at 40 m before texturing begins.

### Proportions & Feature Widths
- **Heroic Scale:** Infantry use a `1:5.8` head-to-body ratio with slightly broader shoulders (`1.18×`) and larger headgear/turbans (`1.22×`).
- **Minimum Solid Feature Width:** `0.12 m` world-space minimum for spear shafts, banner poles, bow limbs, and parapet crenellations so silhouettes do not shimmer or break under bilinear filtering or mobile resolution scaling.
- **Weapon Exaggeration:** Blades, halberds, and spearheads are scaled `1.35×` in width and `1.15×` in length with clear bright edge bevels.
- **Negative Space Gaps:** Keep unmistakable gaps between shield, torso, and weapon arm on infantry rigs, and between howdah towers and tusks on war elephants.

### Unit Class Silhouette Signatures
| Class | Primary Silhouette Cue | Top-Down Footprint Cue |
|---|---|---|
| **Levy / Swordsman** | Round buckler (`0.65 m` Ø) + wide curved talwar | Compact circular dot |
| **Spearman / Pikeman** | Tall upright pike (`3.4 m`) tilted `18°` forward | Linear bristle rank |
| **Archer / Matchlock** | Prominent curved bow / brass-banded barrel extending forward | Wide shoulder arc |
| **Cavalry / Camel Rider** | Elongated quadruped neck + fluttering triangular pennant | Oval elongated wedge |
| **War Elephant** | Massive boxy howdah turret + flared ears + gilded tusks | Large square/octagonal anchor |
| **Siege / Cannon** | Thick spoked wheels + wide flared bronze barrel | Heavy rectangular frame |
| **Commander / Hero** | Twin swallowtail standards + radiant bronze crest + taller plume | Bright halo + high crest |

---

## 3. Colorblind-Safe Faction Palette (6 Realms)

Colors are derived from the **Okabe-Ito** perceptual separation principles combined with historical South Asian mineral pigments. No two realms rely on a red-vs-green distinction alone. **Every realm also carries a unique geometric heraldic emblem** rendered on shields, banners, and minimap icons for full deuteranopia, protanopia, and tritanopia accessibility.

| # | Realm | Primary Pigment (sRGB) | Hex | Trim Metal | Accent / Cloth | Geometric Emblem | VAT Hue Slot (`INSTANCE_CUSTOM.a`) |
|---|---|---|---|---|---|---|---|
| 1 | **Magadha League** | Saffron Ochre | `#E69F00` | Burnished Bronze `#9A6B2F` | Deep Cream `#F5EAD0` | **Sunburst / Lotus Disk** | `0.00` |
| 2 | **Sahyadri Hill Confederacy** | Vermilion Terracotta | `#D55E00` | Hammered Iron `#555A60` | Raw Charcoal `#2B2725` | **Swallowtail Banner** | `0.20` |
| 3 | **Kaveri Maritime Union** | Cerulean Sea-Blue | `#0072B2` | Aged Brass `#B59449` | Seafoam Ivory `#DCEEF5` | **Wave Chevron / Tiger** | `0.40` |
| 4 | **Mewar Sun Clans** | Royal Rose-Magenta | `#CC79A7` | Gilded Gold `#D4AF37` | Warm Parchment `#F7EFE6` | **Eight-Point Star / Katar** | `0.60` |
| 5 | **Vijayanagara Guilds** | Indigo Sky-Slate | `#56B4E9` | Damascus Steel `#3A4450` | Pure Alabaster `#EEF4F8` | **Twin Arch / Guild Seal** | `0.80` |
| 6 | **Kamarupa River Wardens** | Jade Verdigris | `#009E73` | Silver-Tin `#B8C4C2` | Slate Teal `#264942` | **Shield Diamond / River Dragon** | `1.00` |

### Accessibility Rules
- **Pattern Redundancy:** Team UI frames, capture rings, and minimap pings always pair color with the faction's geometric glyph.
- **Luminance Contrast:** Against muted sandstone (`L ~ 0.45`) and dark basalt (`L ~ 0.25`), faction banners must maintain at least `3.0:1` local contrast through trim borders.
- **Hit-Flash Override:** Taking damage briefly pulses albedo/emission toward warm white (`#FFF2D6`), never pure saturated red, so colorblind readability stays intact.

---

## 4. 6-Tier Poly, Bone & Texture Budget Table

All assets are authored at **LOD0** and decimated cleanly to **LOD1** (~50% tris) and **LOD2** (~22% tris). Line infantry crowds use **MultiMeshInstance3D + OpenVAT** so bone skinning cost on the CPU drops to zero for background ranks.

### A. Triangle Budgets (Max LOD0 Triangles per Asset)

| Asset Category | Phone LOW | Phone MID | Phone HIGH | Desktop LOW | Desktop MID | Desktop HIGH |
|---|---:|---:|---:|---:|---:|---:|
| **Hero / Commander** | 1,800 | 3,500 | 6,000 | 4,500 | 8,500 | 14,000 |
| **Line Infantry** *(VAT / Skinned)* | 450 | 850 | 1,400 | 1,000 | 1,800 | 3,000 |
| **Cavalry / War Elephant** | 1,400 | 2,800 | 4,800 | 3,500 | 6,500 | 11,000 |
| **Siege Engine / Cannon** | 1,000 | 2,000 | 3,500 | 2,500 | 5,000 | 8,500 |
| **Modular Building (Baoli / Durga)** | 1,200 | 2,600 | 5,000 | 3,500 | 7,500 | 13,000 |
| **Prop / Foliage Cluster** | 250 | 550 | 1,100 | 750 | 1,600 | 3,200 |

### B. Rig Bone Budgets (Max Deforming Bones)

> **Note:** VAT-baked crowd meshes bypass runtime GPU skinning (`0` runtime bones), but their **source** authoring rig must still stay under these caps to keep OpenVAT texture widths compact.

| Asset Category | Phone LOW | Phone MID | Phone HIGH | Desktop LOW | Desktop MID | Desktop HIGH |
|---|---:|---:|---:|---:|---:|---:|
| **Hero / Commander** | 22 | 34 | 48 | 36 | 56 | 72 |
| **Line Infantry** | 14 | 22 | 30 | 24 | 34 | 44 |
| **Cavalry / War Elephant** | 24 | 36 | 50 | 40 | 58 | 76 |
| **Siege Engine / Cannon** | 6 | 10 | 14 | 10 | 16 | 24 |
| **Modular Building** | 0 | 2 | 4 | 2 | 4 | 8 |
| **Prop / Foliage** | 0 | 0 | 2 | 0 | 2 | 4 |

### C. Texture & Material Budgets (Max Dimension & Counts)

| Budget Metric | Phone LOW | Phone MID | Phone HIGH | Desktop LOW | Desktop MID | Desktop HIGH |
|---|---:|---:|---:|---:|---:|---:|
| **Hero / Building Max Tex** | 512 px | 1024 px | 1024 px | 1024 px | 2048 px | 2048 px |
| **Infantry / Prop Max Tex** | 256 px | 512 px | 1024 px | 512 px | 1024 px | 1024 px |
| **Max Textures / Asset** | 2 | 3 | 4 | 3 | 4 | 6 |
| **Max Materials / Asset** | 1 | 1 | 2 | 1 | 2 | 3 |
| **Compression Format** | ETC2 / ASTC 8×8 | ASTC 6×6 | ASTC 4×4 | BC1 / BC3 | BC7 / BC5 | BC7 / BC5 |

### D. Renderer Tier Alignment

| Tier Profile | Godot Renderer | Shadows | Wetness & Water | Triplanar Ghat |
|---|---|---|---|---|
| **Phone LOW** | Compatibility (GLES3) | Single directional blob/PCF-low | `u_monsoon_wetness` albedo+roughness; analytical Eri depth | Simple slope blend, 2 taps |
| **Phone MID** | Mobile (Vulkan) | 2-cascade directional | Full wetness + vertical rain streaks + dual-octave ripples | Full triplanar albedo + normal |
| **Phone HIGH** | Mobile (Vulkan) | 3-cascade directional | Full wetness + puddle sheen + rain-drop ripple rings | Full triplanar + macro tint |
| **Desktop LOW** | Compatibility / Mobile | 2-cascade directional | Full wetness + analytical Eri depth + foam edge | Full triplanar albedo + normal |
| **Desktop MID** | Forward+ (Vulkan/D3D12) | 4-cascade directional | Full wetness + optional `hint_depth_texture` opt-in | Full triplanar + macro tint |
| **Desktop HIGH** | Forward+ (Vulkan/D3D12) | 4-cascade + soft PCF | Full wetness + volumetric rain sheets + SSR/refraction opt-in | Full triplanar + detail normal |

---

## 5. Modular Architecture Rules (Baoli & Durga)

- **Grid Snap:** `4.0 m` horizontal module, `2.0 m` vertical step height (`0.5 m` sub-grid for stairs and parapets).
- **Pivot Placement:** Bottom-center corner aligned to world `Y = 0.0` (water basins extend downward to negative `Y`).
- **Channel Packing:** Use `ORM` packing where supported (`R = AO`, `G = Roughness`, `B = Metallic`) to remain strictly within GLES3 texture unit limits.
- **Vertex Color Convention:**
  - `COLOR.r`: Analytical basin/cavity depth (`0.0` shallow rim → `1.0` deep Baoli floor).
  - `COLOR.g`: Baked local AO darkening multiplier.
  - `COLOR.b`: Wetness/porosity override (`1.0` raw porous sandstone, `0.2` sealed bronze/oil).
