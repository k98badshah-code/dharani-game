# Phase 2 Rigging, `Skeleton3D`, `AnimationTree` & OpenVAT Specification — *DHARANI: Monsoon & Steel*

**Document ID:** `DHARANI-ENG-RIG-002`  
**Status:** Phase 4/5-Ready Engineering Specification  
**Target Engine:** Godot 4.8 (PC Forward+ / Mobile Vulkan / Compatibility GLES3) + Jolt Physics  
**Owner:** Rigging, Skeleton3D, AnimationTree & OpenVAT Lead  
**Related Files:**
- [`ArtSource/rig_templates.json`](../ArtSource/rig_templates.json)
- [`GodotProject/shaders/vat_crowd.gdshader`](../GodotProject/shaders/vat_crowd.gdshader)
- [`ArtSource/blender_scripts/lod_and_vat_pipeline.py`](../ArtSource/blender_scripts/lod_and_vat_pipeline.py)
- [`Tools/asset_budget_checker.py`](../Tools/asset_budget_checker.py)

---

## 1. Canonical Context & Scope

All rigs, clip variants, and crowd palettes serve the 6 canonical realms across the 4 canonical epochs (**`Vasti`** → **`Shreni`** → **`Durga`** → **`Digvijaya`**):

| Slot (`INSTANCE_CUSTOM.a`) | Canonical Faction | Shader Uniform (`vat_crowd.gdshader`) | Accent Hex |
| :---: | :--- | :--- | :---: |
| `0.0` | **Magadha League** | `faction_0_magadha` | `#E69F00` |
| `0.2` | **Sahyadri Hill Confederacy** | `faction_1_sahyadri` | `#D55E00` |
| `0.4` | **Kaveri Maritime Union** | `faction_2_kaveri` | `#0072B2` |
| `0.6` | **Mewar Sun Clans** | `faction_3_mewar` | `#CC79A7` |
| `0.8` | **Vijayanagara Guilds** | `faction_4_vijayanagara` | `#56B4E9` |
| `1.0` | **Kamarupa River Wardens** | `faction_5_kamarupa` | `#009E73` |

---

## 2. `Skeleton3D` Bone Caps & Exact Hierarchies

### 2.1 Bone Budget Summary

| Archetype | Android Cap | Android Rig | PC Cap | PC Rig | Runtime Skinning | Asset Checker Category |
| :--- | :---: | :---: | :---: | :---: | :--- | :--- |
| **Hero Senapati** | `<= 65` | **60** | `<= 80` | **72** (+12 additive) | `Skeleton3D` | `hero` (`desktop_high` = 72) |
| **RTS Soldier** | `<= 32` | **28** | `<= 32` | **28** | **0** (OpenVAT `MultiMeshInstance3D`) | `infantry` (`vat_baked: true`) |
| **War Elephant** | `<= 44` | **42** | `<= 60` | **58** (+16 additive) | `Skeleton3D` | `cavalry_elephant` (`desktop_mid` = 58) |
| **Horse Quadruped** | `<= 38` | **34** | `<= 38` | **34** | `Skeleton3D` | `cavalry_elephant` |

> **Export Convention:** Right-handed **Y-Up**, `-Z` forward, `1.0 unit = 1.0 meter`, rest pose **A-pose** (`30°` shoulder drop) for bipeds, **neutral standing** for quadrupeds. Max **4 bone influences per vertex** (`phone_*` max 2 influences optional on LOD2). Bone names use `snake_case` with `_L` / `_R` suffixes.

### 2.2 Hero Senapati Hierarchy (`60` Android / `72` PC)

```text
root
├── hips
│   ├── spine_01 -> spine_02 -> chest -> neck -> head -> turban_crest
│   │   ├── [PC+] jaw
│   │   ├── [PC+] brow_mid
│   │   └── turban_tail_01 -> [PC+] turban_tail_02
│   ├── clavicle_L -> upper_arm_L -> lower_arm_L -> hand_L
│   │   ├── twist_upper_arm_L, twist_lower_arm_L
│   │   ├── thumb_01_L -> thumb_02_L
│   │   ├── index_01_L -> index_02_L
│   │   ├── grip_mid_L -> grip_mid_02_L
│   │   ├── [PC+] ring_01_L -> ring_02_L
│   │   └── weapon_mount_L
│   ├── clavicle_R -> upper_arm_R -> lower_arm_R -> hand_R
│   │   ├── twist_upper_arm_R, twist_lower_arm_R
│   │   ├── thumb_01_R -> thumb_02_R
│   │   ├── index_01_R -> index_02_R
│   │   ├── grip_mid_R -> grip_mid_02_R
│   │   ├── [PC+] ring_01_R -> ring_02_R
│   │   └── weapon_mount_R
│   ├── chest -> cloak_01 -> cloak_02 -> cloak_03 -> [PC+] cloak_04
│   │   ├── [PC+] cloak_side_L
│   │   └── [PC+] cloak_side_R
│   ├── chest -> banner_pole_root
│   ├── chest -> baan_rack_root
│   ├── pelvis/hips -> scabbard_L, shield_strap_L, belt_front, belt_back
│   ├── hips -> dhoti_front_01 -> dhoti_front_02
│   ├── hips -> dhoti_back_01 -> dhoti_back_02
│   ├── thigh_L -> [PC+] twist_thigh_L -> calf_L -> foot_L -> (toe_L, heel_pivot_L)
│   └── thigh_R -> [PC+] twist_thigh_R -> calf_R -> foot_R -> (toe_R, heel_pivot_R)
├── ik_foot_L (IK target helper)
└── ik_foot_R (IK target helper)
```

### 2.3 RTS Soldier Hierarchy (`28` source bones → `0` runtime VAT bones)

```text
root
├── hips
│   ├── spine_01 -> chest -> neck -> head -> helmet_plume
│   │   ├── clavicle_L -> upper_arm_L -> lower_arm_L -> hand_L -> shield_mount_L
│   │   ├── clavicle_R -> upper_arm_R -> lower_arm_R -> hand_R -> weapon_mount_R
│   │   ├── baan_rack_root
│   │   └── banner_tip_dummy
│   ├── loincloth_01
│   ├── thigh_L -> calf_L -> foot_L -> toe_L
│   └── thigh_R -> calf_R -> foot_R -> toe_R
```

*Used across Kunta Phalanx, Dhanurdhar Archers, and Baan Rocketeers. Source armature is baked down to vertex position/normal textures via `ArtSource/blender_scripts/lod_and_vat_pipeline.py` and never skinned at runtime in RTS crowds.*

### 2.4 War Elephant Hierarchy (`42` Android / `58` PC)

```text
root
├── pelvis
│   ├── spine_01 -> spine_02 -> chest -> neck -> head
│   │   ├── jaw
│   │   ├── trunk_01 -> trunk_02 -> trunk_03 -> trunk_04 -> trunk_tip
│   │   │   └── [PC+] trunk_05 -> trunk_06 (inserted before trunk_tip)
│   │   ├── ear_L -> [PC+] ear_L_02 -> ear_L_03
│   │   ├── ear_R -> [PC+] ear_R_02 -> ear_R_03
│   │   ├── tusk_L, tusk_R, armor_brow
│   ├── spine_02 -> howdah_base -> (howdah_banner -> [PC+] howdah_flag_01 -> howdah_flag_02)
│   ├── neck -> mahout_saddle
│   ├── spine_01 -> armor_flank_L, armor_flank_R
│   ├── [PC+] caparison_front_L, caparison_front_R, caparison_rear_L, caparison_rear_R
│   ├── front_scapula_L -> front_upper_L -> front_lower_L -> front_foot_L
│   ├── front_scapula_R -> front_upper_R -> front_lower_R -> front_foot_R
│   ├── hind_hip_L -> hind_upper_L -> hind_lower_L -> hind_foot_L
│   ├── hind_hip_R -> hind_upper_R -> hind_lower_R -> hind_foot_R
│   └── tail_01 -> tail_02 -> tail_03
└── [PC+] ik_front_L, ik_front_R, ik_hind_L, ik_hind_R
```

### 2.5 Horse Quadruped Hierarchy (`34` bones, unified PC + Android)

```text
root
└── pelvis
    ├── spine_01 -> spine_02 -> chest
    │   ├── neck_01 -> neck_02 -> head -> (jaw, ear_pair, chamfron_crest)
    │   ├── neck_01 -> mane_01 -> mane_02
    │   ├── spine_02 -> saddle_anchor -> (stirrup_L, stirrup_R)
    │   ├── front_scapula_L -> front_upper_L -> front_lower_L -> front_hoof_L
    │   └── front_scapula_R -> front_upper_R -> front_lower_R -> front_hoof_R
    ├── hind_hip_L -> hind_upper_L -> hind_lower_L -> hind_hoof_L
    ├── hind_hip_R -> hind_upper_R -> hind_lower_R -> hind_hoof_R
    └── tail_01 -> tail_02
```

---

## 3. `BoneAttachment3D` Socket Table

All sockets are exported as exact `BoneAttachment3D` nodes under their archetype's `Skeleton3D` with identity scale `(1, 1, 1)`:

| Socket Name | Archetype(s) | Parent Bone | Local Offset `(x, y, z)` m | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `weapon_R` | Hero Senapati, Soldier | `weapon_mount_R` | `(0.00, 0.02, -0.04)` | Talwar, Kunta pike, or Dhanush bow mount; anchors `Trail3D` root/tip. |
| `shield_L` | Hero Senapati, Soldier | `shield_mount_L` / `weapon_mount_L` | `(-0.04, 0.00, 0.03)` | Dhal buckler or bronze-rimmed wicker shield. |
| `saddle_point` | Horse, War Elephant | `saddle_anchor` / `mahout_saddle` | `(0.00, 0.08, 0.00)` | Rider `root` lock transform when mounted (`Senapati` / `Mahout`). |
| `banner_tip` | Hero Senapati, Soldier, Elephant | `banner_pole_root` / `howdah_banner` | `(0.00, 1.45, 0.00)` | Pennant cloth pin, faction VFX aura, Rally Horn beacon. |
| `baan_rack` | Hero Senapati, Soldier, Elephant | `baan_rack_root` / `howdah_base` | `(0.00, 0.12, -0.18)` | Iron-cased **Baan** rocket launch muzzle + smoke/spark emitter. |
| `howdah_anchor` | War Elephant | `howdah_base` | `(0.00, 0.25, 0.00)` | Armored wooden howdah turret + up to 2 archer/rocket riders. |

---

## 4. Godot 4.6+ 3D IK Targets & Secondary Spring-Cloth Bones

Built exclusively with Godot 4.6+ **`SkeletonModifier3D`** nodes (replacing legacy deprecated `SkeletonIK3D`):

| System | Node Type (`SkeletonModifier3D`) | Target / Chain | Update Tier | Behavior |
| :--- | :--- | :--- | :--- | :--- |
| **Foot Ground Lock (Senapati)** | `TwoBoneIK3D` (×2) | `thigh_L/R → calf_L/R → foot_L/R` → `ik_foot_L/R` | Android & PC | Raycast Jolt layer `Terrain` (`0.6 m` cast). Blend weight `1.0` grounded, `0.0` airborne/mounted. |
| **Foot Ground Lock (Quadrupeds)** | `TwoBoneIK3D` (×4) | Front/Hind legs → `ik_front_L/R`, `ik_hind_L/R` | PC Mid/High | Slope compensation on Western Ghat ramps (`<= 35°`). Disabled on `phone_low`. |
| **Senapati Talwar Aim** | `LookAtModifier3D` + `AimModifier3D` | `spine_02 → chest` (`0.35` weight), `upper_arm_R` (`0.65` weight) | Android & PC | Tracks locked Danda TPP reticle target within `±45°` yaw / `±25°` pitch; zeroed during hitstop. |
| **Head Look-At** | `LookAtModifier3D` | `head` (bone axis `-Z`) | PC & `phone_high` | Subtle target/threat tracking during idle and jog. |
| **Secondary Spring-Cloth** | `SpringBoneSimulator3D` | `cloak_01..03/04`, `dhoti_*`, `turban_tail_*`, `ear_L/R`, `caparison_*`, `mane_*`, `tail_*` | Tier-scaled | Wind vector driven by global monsoon intensity (`u_monsoon_wetness` amplifies drag/damping). Disabled on `phone_low`. |

---

## 5. `AnimationTree` StateMachine & `BlendSpace2D` Layouts

All non-VAT skeletal units use an `AnimationTree` (`AnimationNodeStateMachine` root) driven directly by `GameSession` / `WorldSim` state tags:

### 5.1 Hero Senapati (`foot` ↔ `mounted` sub-machines)
```text
[Root: StateMachine]
├── Locomotion_Foot (BlendSpace2D: X=strafe [-1..1], Y=forward [-1..1])
│   └── idle, walk_f/b/l/r, jog_f, sprint_f
├── Locomotion_Mounted (BlendSpace2D: X=turn [-1..1], Y=speed [0..1])
│   └── mount_idle, trot, canter, gallop_charge
├── Combat_Slash_1 -> Combat_Slash_2 -> Combat_Heavy_3 (combo chain)
├── Combat_Parry_Block -> Combat_Riposte
├── Ability_Rally_Horn (upper-body additive OneShot)
├── Ability_Baan_Salvo (upper-body OneShot targeting baan_rack)
├── Hit_React (OneShot, additive)
└── Death (terminal)
```
- **Transition Crossfade:** `0.12 s` locomotion ↔ combat, `0.06 s` parry interrupt, `0.25 s` mount/dismount (`saddle_point` lock).

### 5.2 RTS Soldier (Fallback Skinned / Guard Preview)
- **Root StateMachine:** `Locomotion (BlendSpace2D: speed [0..1], brace [0..1])` → `Attack_Loop` → `Hit_React` → `Death`.
- **Note:** Production crowds use **OpenVAT** (Section 7) and bypass `AnimationTree` entirely.

### 5.3 War Elephant (`mag_gaja_mahout`)
```text
[Root: StateMachine]
├── Locomotion (BlendSpace2D: X=turn_rate [-1..1], Y=speed [0..1])
│   └── idle_sway, walk, charge_trot
├── Attack_Trunk_Sweep (AoE cone)
├── Attack_Rampart_Crush (tusk gore + howdah shake)
├── Ability_Baan_Broadside (fires howdah baan_rack)
├── Panic_Rear (triggered by Baan rocket hit-flash / fire threshold)
└── Death (fall side)
```

---

## 6. Exact 30fps / 60fps Hit-Frame Timing Table (Jolt Physics + `Trail3D`)

Jolt Physics weapon `ShapeCast3D` / `Area3D` hitboxes are enabled strictly within the **Active Window (`±1 frame` at 30fps)**. `Trail3D` ribbon meshes lead anticipation by 1–2 frames for crisp readability under monsoon rain.

| Archetype | Clip Name | Total Frames (30 / 60) | Windup (30 / 60) | **Jolt Active Hitbox** (30 / 60) | `Trail3D` Arc Window (30 / 60) | Recovery (30 / 60) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **Hero Senapati** | `talwar_slash_1` | 24 / 48 | `0–8` / `0–16` | **`9–13` / `18–26`** | `7–16` / `14–32` | `14–23` / `27–47` |
| **Hero Senapati** | `talwar_slash_2` | 22 / 44 | `0–6` / `0–12` | **`7–11` / `14–22`** | `5–14` / `10–28` | `12–21` / `23–43` |
| **Hero Senapati** | `talwar_heavy_3` | 34 / 68 | `0–14` / `0–28` | **`15–20` / `30–40`** | `12–24` / `24–48` | `21–33` / `41–67` |
| **Hero Senapati** | `parry_deflect` | 18 / 36 | `0–2` / `0–4` | **`3–9` / `6–18`** *(guard)* | `3–10` / `6–20` | `10–17` / `19–35` |
| **Hero Senapati** | `baan_salvo` | 30 / 60 | `0–11` / `0–22` | **`12–13` / `24–26`** *(spawn)* | `12–26` / `24–52` *(exhaust)* | `14–29` / `27–59` |
| **RTS Soldier** | `kunta_thrust` | 24 / 48 | `0–9` / `0–18` | **`10–13` / `20–26`** | `9–15` / `18–30` | `14–23` / `27–47` |
| **RTS Soldier** | `dhanur_volley` | 32 / 64 | `0–18` / `0–36` | **`19–20` / `38–40`** *(spawn)* | `19–28` / `38–56` *(arrow)* | `21–31` / `41–63` |
| **RTS Soldier** | `baan_launch` | 32 / 64 | `0–14` / `0–28` | **`15–16` / `30–32`** *(spawn)* | `15–29` / `30–58` *(rocket)* | `17–31` / `33–63` |
| **War Elephant** | `trunk_sweep` | 40 / 80 | `0–15` / `0–30` | **`16–23` / `32–46`** | `14–26` / `28–52` | `24–39` / `47–79` |
| **War Elephant** | `rampart_crush` | 48 / 96 | `0–20` / `0–40` | **`21–28` / `42–56`** | `19–31` / `38–62` | `29–47` / `57–95` |
| **Horse** | `lancer_charge` | 26 / 52 | `0–7` / `0–14` | **`8–16` / `16–32`** | `6–19` / `12–38` | `17–25` / `33–51` |

*Tolerance:* Jolt physics ticks at `60 Hz` (`fixed_fps = 60`). Hit window edges may drift by at most **`±1 frame` (`±16.67 ms` at 60fps / `±33.33 ms` at 30fps)**.

---

## 7. OpenVAT Clip Atlas Row Mapping (`vat_crowd.gdshader`)

Matches [`GodotProject/shaders/vat_crowd.gdshader`](../GodotProject/shaders/vat_crowd.gdshader) and [`ArtSource/blender_scripts/lod_and_vat_pipeline.py`](../ArtSource/blender_scripts/lod_and_vat_pipeline.py) (`schema: "dharani.openvat.v1"`):

- **Texture Format:** `vat_pos_tex` (`RGBA8` normalized to `[vat_bounds_min, vat_bounds_max]`) + `vat_nrm_tex` (`RGBA8` tangent-safe object normals), `filter_nearest`, `repeat_disable`.
- **Atlas Dimensions (Standard Infantry):** `W = vertex_count_u` (e.g. `256`–`512`), `H = vat_clip_count × vat_frames_per_clip = 4 × 32 = 128 rows`, baked at **`vat_fps = 24.0`**.
- **UV Sampling Formula (GLES3-safe `textureLod(..., 0.0)`):**
  - `row_v = (clip_idx * vat_frames_per_clip + frame_idx + 0.5) / total_rows`
  - `col_u = (UV2.x > 0.0) ? UV2.x : (float(VERTEX_ID) + 0.5) / vertex_count_u`

### 7.1 `INSTANCE_CUSTOM` Channel Contract

| Channel | Range | Shader Meaning | Source |
| :---: | :---: | :--- | :--- |
| **`INSTANCE_CUSTOM.r`** | `[0.0 .. 1.0]` | Clip row index normalized (`clip_idx / vat_clip_count`) | `WorldSim` unit state |
| **`INSTANCE_CUSTOM.g`** | `[0.0 .. 1.0]` | Normalized phase offset to desync squad marches | Deterministic entity hash |
| **`INSTANCE_CUSTOM.b`** | `[0.0 .. 1.0]` | Hit-flash intensity (`hit_flash_color` emission pulse) | Combat damage event (`0.12 s` decay) |
| **`INSTANCE_CUSTOM.a`** | `[0.0 .. 1.0]` | Faction hue slot (`0.0, 0.2, 0.4, 0.6, 0.8, 1.0`) | Faction ID table (Section 1) |

### 7.2 Clip Atlas Row Map (`vat_clip_count = 4`, `vat_frames_per_clip = 32`)

| Clip Index | Clip Name | Pixel Rows `[start..end]` | `INSTANCE_CUSTOM.r` | Loops? | Notes |
| :---: | :--- | :---: | :---: | :---: | :--- |
| `0` | `idle` | `0–31` | `0.00` | Yes | Breathing + shield/weapon sway |
| `1` | `march` | `32–63` | `0.25` | Yes | Phase-randomized per soldier |
| `2` | `attack` | `64–95` | `0.50` | Yes | Synced with Jolt hitbox ratio at row `76` |
| `3` | `death` | `96–127` | `0.75` | No | Clamped at row `127` by sim timer |

---

## 8. Automated Verification

Run the following to verify `rig_templates.json` against the bone caps, required sockets, hit-frame ordering, and OpenVAT atlas math:

```bash
python3 -c "import json; d=json.load(open('/home/antigravity/dharani-game/ArtSource/rig_templates.json')); print('OK:', list(d['archetypes'].keys()))"
python3 /home/antigravity/dharani-game/Tools/asset_budget_checker.py --self-test
```
