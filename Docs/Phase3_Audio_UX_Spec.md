# DHARANI: Monsoon & Steel — Phase 3 Audio, UX & Localization Specification

**Version:** 1.0  
**Engine:** Godot 4.8 (Forward+ PC / Mobile Vulkan Android / Compatibility GLES3 fallback)  
**Bus Layout:** `res://resources/audio_bus_layout.tres` (`Master`, `Music` `-3.0 dB`, `SFX` `0.0 dB`, `Ambience` `-6.0 dB`, `UI` `-2.0 dB`)  
**Theme Resource:** `res://resources/dharani_theme.tres` ("Painted Sandstone & Bronze")

---

## 1. Adaptive Music Architecture (`AudioStreamInteractive` / `AudioStreamSynchronized`)

The score transitions seamlessly between tactical calm, rising monsoon tension, full-scale siege warfare, and Dharma reflection using Godot 4.8's native `AudioStreamInteractive` state machine wrapped around `AudioStreamSynchronized` stem beds.

### State & Stem Cue Matrix

| Adaptive State | Trigger / Game Condition | `AudioStreamSynchronized` Active Stems | Transition Mode | Target Beat / Fade |
|---|---|---|---|---|
| **Calm (Vasti / Shreni)** | Out of combat, `Drishti` overview, low threat ratio (`< 0.2`) | `tanpura_drone` (0 dB), `bansuri_melody` (-4 dB), `sitar_arpeggio` (-6 dB) | Crossfade on next bar | `4 beats` / `1.6 s` |
| **Tension (Monsoon / Scout)** | Enemy within `45 m`, `Varsha` rain intensity `> 0.5`, or `Durga` alert | `tanpura_drone` (-2 dB), `sitar_ostinato` (-2 dB), `pakhawaj_pulse` (-4 dB), `low_bowed_esraj` (-5 dB) | Crossfade on next beat | `2 beats` / `0.9 s` |
| **War (Siege / Danda Clash)** | Active melee clash, Rally Horn (`[R]`), or `Digvijaya` assault | `dhol_ensemble` (0 dB), `nagada_kettle` (-1 dB), `shankh_brass_call` (stinger, +1 dB), `pakhawaj_drive` (-3 dB) | Immediate stinger + bar sync | `0.15 s` stinger / `1.0 s` bed |
| **Tactical Slow-Mo (0.25x)** | `Engine.time_scale == 0.25` (`[Space]` or `SlowMoBtn`) | Low-pass filter on `Music` & `Ambience` (`950 Hz` cutoff), `-2.0 dB` duck on `SFX`, subtle sub-bass `tanpura` hold | Instant envelope ramp | `0.18 s` attack / `0.25 s` release |
| **Kalinga Pivot / Dharma** | Act 2 moral choice or `Dharma` victory path | `tanpura_drone` (-1 dB), `bansuri_solo` (-2 dB), soft temple bell (`ghanta`) decay | Fade out percussion, sustain | `2.4 s` |
| **Victory / Defeat** | Match or Act resolution | Victory: `shankh` + resonant `dhol` + `sitar` resolve. Defeat: solitary `esraj` + distant `nagada` roll | Immediate transition | `0.5 s` |

### Seasonal Ambience Layering (`Ambience` Bus)
- **Grishma (Dry Heat):** Warm wind gusts, distant cicadas, dry rustling grass (`-14 dB`).
- **Varsha (Monsoon):** Layered rain beds (light drizzle -> heavy downpour driven by `u_monsoon_wetness`), distant rolling thunder, overflowing `baoli` water rush.
- **Sharad (Harvest):** Gentle breeze, river birds, soft courtyard chatter near `Vasti`/`Shreni` settlements.
- **Hemanta (Winter):** Crisp highland wind, muted echoing temple bells, crackling brazier foley.

### Core Gameplay SFX (`SFX` & `UI` Buses)
- **Mode Switch (`Drishti` <-> `Danda`):** Bronze chime + sweeping wind whoosh on `UI` bus (`-6 dB`).
- **Rally Horn (`[R]` / `RallyBtn`):** Resonant `shankh` conch blast with distance attenuation in 3D and temporary `-3 dB` sidechain duck on `Music`.
- **Baan Volley (`[F]` / `BaanBtn`):** Bowstring/rocket whistle + sizzling rain impact foley.
- **Block / Parry:** Crisp hammered-iron/Damascus ring (`-4 dB`), pitch-randomized `±6%`.

---

## 2. Loudness Targets & Dynamics

| Platform | Integrated Loudness Target | True Peak Ceiling | Dynamic Range (LRA) | Limiter / Normalization |
|---|---:|---:|---:|---|
| **PC (Desktop Forward+)** | **-14 LUFS** | **-1.0 dBTP** | `8 – 12 LU` | Master bus soft limiter + headroom for war drums |
| **Android (Mobile Vulkan/GLES3)** | **-16 LUFS** | **-1.5 dBTP** | `6 – 9 LU` | Gentle compressor on `SFX`/`Music` for small speakers |

- All dialogue/stinger assets must be mastered mono/stereo cleanly to avoid phase cancellation on single-speaker Android phones.
- `AudioBusLayout` levels provide clean initial separation; runtime sliders adjust `Music`, `SFX`, `Ambience`, and `UI` independently relative to `Master`.

---

## 3. Audio RAM Budget (`< 40 MB` Hard Cap)

| Category | Codec & Import Setting | Sample Rate | Playback Mode | Target RAM |
|---|---|---:|---|---:|
| Adaptive Music Stems (`tanpura`, `bansuri`, `sitar`, `dhol`, `nagada`) | Ogg Vorbis Q5 (`~112 kbps` stereo) | 44.1 kHz | **Streamed** (small ring buffer) | `<= 6 MB` |
| Seasonal Ambience Loops (`Grishma` / `Varsha` / `Sharad` / `Hemanta`) | Ogg Vorbis Q4 (`~96 kbps` stereo) | 44.1 kHz | **Streamed** | `<= 4 MB` |
| Combat, Siege & `shankh` Stingers | Ogg Vorbis Q6 / QOA (short one-shots) | 44.1 kHz | Resident in RAM | `<= 18 MB` |
| UI & Notification Foley | WAV / PCM 16-bit mono (ultra-short) | 44.1 kHz | Resident in RAM | `<= 2 MB` |
| Headroom & Reverb Impulse / Buffers | Bus FX & polyphony pool (`<= 32` voices Android) | — | Runtime | `<= 6 MB` |
| **Total Peak Audio RAM** | — | — | — | **`~36 MB` (`< 40 MB` cap)** |

---

## 4. Dual-Platform UI/UX & Safe-Area Guidelines

### PC HUD (`res://scenes/hud_pc.tscn`)
- **Top Resource Bar:** Compact sandstone strip showing `Anna`, `Kashta`, `Loha`, `Mudra`, `Jala`, and `Dharma` with clear colorblind-safe value colors.
- **Epoch & Season Badge:** Persistent top-right pill displaying current Epoch (`Vasti`, `Shreni`, `Durga`, `Digvijaya`) and Season (`Grishma`, `Varsha`, `Sharad`, `Hemanta`), paired with active Mode indicator (`Drishti` / `Danda`).
- **Minimap Anchor:** Bottom-left `216×216` bronze-bordered frame reserved for the live battlefield minimap.
- **Compact Hotkey Card:** Bottom-right reference card for `[Tab]` (Switch Mode), `[R]` (Rally), `[F]` (Baan), and `[Space]` (0.25x Slow-Mo).

### Android HUD (`res://scenes/hud_android.tscn`)
- **Safe-Area Ergonomics:** Root `MarginContainer` (`SafeAreaMargin`) enforces `48 px` horizontal and `20–28 px` vertical insets for camera cutouts, rounded corners, and gesture bars. Runtime script should query `DisplayServer.get_display_safe_area()` on Android and update margins dynamically if hardware insets exceed the baseline.
- **Top Compact Strip:** Abbreviated single-row resource strip (`Anna`, `Kashta`, `Loha`, `Mudra`, `Jala`, `Dharma`).
- **Persistent Mode Toggle:** Top-right Eye/Sword `SwitchModeBtn` (`156×68` minimum touch target, `>= 48 dp`).
- **Thumb-Zone Controls:**
  - **Bottom-Left:** `VirtualJoystick` placeholder (`192×192` touch ring, designed to swap directly with Godot 4.7+ native `VirtualJoystick` node).
  - **Bottom-Right Action Arc:** Radial thumb cluster containing `AttackBtn` (primary `104×104`), `BlockBtn`, `BaanBtn`, `RallyBtn`, and `SlowMoBtn` (`0.25x`).

---

## 5. Localization & Godot 4.8 Auto-Resizing Fonts

- **Source Table:** `res://localization/dharani_strings.csv` (UTF-8, no BOM, columns: `keys,en,hi,ta,mr`).
- **Supported Locales:**
  - `en`: English (Latin)
  - `hi`: Hindi (Devanagari)
  - `ta`: Tamil (Tamil script)
  - `mr`: Marathi (Devanagari)
- **Godot 4.8 Font Guidance:**
  - Use `FontVariation` fallback chains so Latin UI chrome seamlessly falls back to **Noto Sans Devanagari** (`hi`, `mr`) and **Noto Sans Tamil** (`ta`) without missing-glyph tofu boxes.
  - Enable **oversampling / MSDF** (`multichannel_signed_distance_field = true`) on primary UI fonts for crisp auto-resizing across 1080p–4K PC monitors and variable-DPI Android screens.
  - Reserve `+25%` horizontal width headroom in buttons and HUD pills because Devanagari and Tamil strings can run wider than English equivalents.
  - Keep base font sizes at `>= 14–16 px` on PC and `>= 15–18 px` on Android for legibility in bright outdoor mobile lighting.
