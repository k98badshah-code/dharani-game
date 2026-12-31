#!/usr/bin/env python3
"""Stdlib-only Monte Carlo balance & monsoon-cycle simulator for DHARANI: Monsoon & Steel."""

from __future__ import annotations

import json
import math
import random
import sys
from pathlib import Path
from typing import Any

DATA_ROOT = Path(__file__).resolve().parent.parent / "Data"

RESOURCE_WEIGHTS = {
    "anna": 1.0,
    "kashta": 1.0,
    "loha": 1.45,
    "mudra": 1.35,
    "jala": 0.9,
}

# Representative skirmish compositions (squad counts scaled inside resource budget)
ARMY_TEMPLATES = [
    {"anti_cavalry": 3, "light_cavalry": 2, "heavy_shock": 1, "ranged_skirmish": 3, "rocket_artillery": 1, "siege_engine": 0, "hero_commander": 1},
    {"anti_cavalry": 4, "light_cavalry": 1, "heavy_shock": 2, "ranged_skirmish": 2, "rocket_artillery": 1, "siege_engine": 1, "hero_commander": 1},
    {"anti_cavalry": 2, "light_cavalry": 3, "heavy_shock": 1, "ranged_skirmish": 3, "rocket_artillery": 2, "siege_engine": 0, "hero_commander": 1},
    {"anti_cavalry": 3, "light_cavalry": 2, "heavy_shock": 1, "ranged_skirmish": 2, "rocket_artillery": 2, "siege_engine": 1, "hero_commander": 1},
]


def load_data() -> tuple[dict[str, dict[str, Any]], dict[str, dict[str, dict[str, Any]]], dict[str, Any]]:
    factions: dict[str, dict[str, Any]] = {}
    for ff in sorted((DATA_ROOT / "factions").glob("*.json")):
        d = json.loads(ff.read_text(encoding="utf-8"))
        factions[d["id"]] = d

    units_doc = json.loads((DATA_ROOT / "units" / "vertical_slice_units.json").read_text(encoding="utf-8"))
    by_faction_role: dict[str, dict[str, dict[str, Any]]] = {fid: {} for fid in factions}
    for u in units_doc["units"]:
        by_faction_role[u["faction"]][u["role"]] = u

    monsoon = json.loads((DATA_ROOT / "monsoon_curves.json").read_text(encoding="utf-8"))
    return factions, by_faction_role, monsoon


def unit_value(unit: dict[str, Any]) -> float:
    return sum(unit["cost"][r] * w for r, w in RESOURCE_WEIGHTS.items())


def effective_squad_power(
    attacker: dict[str, Any],
    defender: dict[str, Any],
    attacker_faction: dict[str, Any],
    defender_faction: dict[str, Any],
    phase: dict[str, Any],
    rng: random.Random,
    has_hero_aura: bool = False,
) -> tuple[float, float]:
    """Return (effective_dps, effective_ehp) of attacker squad fighting defender squad."""
    ast = attacker["stats"]
    dst = defender["stats"]
    role = attacker["role"]
    mm = attacker_faction["military_modifiers"]
    dmm = defender_faction["military_modifiers"]
    mt = attacker_faction["monsoon_traits"]
    aff = attacker.get("monsoon_affinities", {})

    # Base HP & faction modifier
    hp = ast["hp"] * ast["squad_logical_size"]
    if role == "anti_cavalry":
        hp *= mm["infantry_hp_mult"]

    # Effective armor of attacker against defender damage type
    def_dmg_type = defender["stats"]["damage_type"]
    if def_dmg_type == "pierce":
        armor = ast["armor_pierce"]
    else:
        armor = ast["armor_melee"]
    if role == "heavy_shock":
        armor *= mm["elephant_armor_mult"]
    ehp = hp * (1.0 + armor * 0.065)

    # Base raw DPS
    base_attack = ast["attack"]
    if role == "siege_engine":
        base_attack *= mm["siege_damage_mult"]
    dps = (base_attack * ast["squad_logical_size"]) / ast["attack_cooldown"]

    # Counter bonus multiplier against defender's counter_tags
    bonus = 1.0
    for tag, mult in attacker.get("bonus_vs_tags", {}).items():
        if tag in defender.get("counter_tags", []):
            bonus = max(bonus, mult)
    dps *= bonus

    # Splash utility factor
    splash = ast.get("splash_radius", 0.0)
    if splash > 0:
        splash_factor = 1.0 + min(0.45, splash * 0.11)
        if role == "rocket_artillery":
            splash_factor *= mm["rocket_splash_mult"]
        if defender["stats"]["squad_logical_size"] >= 4:
            dps *= splash_factor

    # Range & mobility engagement factor
    atk_range = ast["range"]
    if role in ("ranged_skirmish", "rocket_artillery"):
        atk_range *= mm["ranged_range_mult"]
    weight = ast["weight_class"]
    mud_sens = aff.get("mud_sensitivity", 1.0)
    raw_move_mult = phase["movement_mult_by_weight"][weight]
    mud_penalty = max(0.0, 1.0 - raw_move_mult) * mud_sens * mt["varsha_mud_penalty_mult"]
    move_mult = max(0.45, 1.0 - mud_penalty)
    speed = ast["move_speed"] * move_mult
    if role == "light_cavalry":
        speed *= mm["cavalry_speed_mult"]

    # Ranged first-strike advantage vs slow melee; fast cavalry closes gap cleanly
    def_weight = dst["weight_class"]
    def_move_mult = phase["movement_mult_by_weight"][def_weight]
    def_speed = dst["move_speed"] * def_move_mult
    if role in ("ranged_skirmish", "rocket_artillery") and def_speed < 4.5:
        dps *= 1.0 + min(0.28, (atk_range - 5.0) * 0.022)
    elif role == "light_cavalry" and defender["role"] in ("ranged_skirmish", "rocket_artillery", "siege_engine"):
        dps *= 1.0 + min(0.25, speed * 0.028)

    # Fire / Baan monsoon dampening & grass-fire bonus
    if aff.get("fire_weapon", False):
        ign = min(1.0, phase["baan_ignition_chance"] * mt["baan_damp_resistance"])
        fire_mult = phase["fire_damage_mult"]
        # Grass fire adds bonus area pressure in dry seasons
        grass_bonus = 1.0 + phase["grass_fire_risk"] * 0.14
        dps *= (0.45 + 0.55 * ign) * fire_mult * grass_bonus

    # Armor mitigation from defender
    if ast["damage_type"] == "pierce":
        def_armor = dst["armor_pierce"]
    else:
        def_armor = dst["armor_melee"]
    if defender["role"] == "heavy_shock":
        def_armor *= dmm["elephant_armor_mult"]
    dps /= 1.0 + def_armor * 0.055

    # Hero aura bonus
    if has_hero_aura:
        dps *= 1.12

    # Tactical variance / fog-of-war / terrain micro
    dps *= rng.uniform(0.88, 1.12)
    ehp *= rng.uniform(0.92, 1.08)

    # Slight Jala drought morale pressure in Grishma
    if phase["jala_evaporation_mult"] > 1.3:
        drain = mt["grishma_jala_drain_mult"]
        ehp *= max(0.88, 1.0 - 0.06 * drain)

    return dps, ehp


def simulate_duel(
    unit_a: dict[str, Any],
    unit_b: dict[str, Any],
    faction_a: dict[str, Any],
    faction_b: dict[str, Any],
    phase: dict[str, Any],
    rng: random.Random,
    budget: float = 1200.0,
) -> bool:
    """Return True if unit_a wins an equal-resource-budget duel against unit_b."""
    count_a = max(1.0, budget / unit_value(unit_a))
    count_b = max(1.0, budget / unit_value(unit_b))
    dps_a, ehp_a = effective_squad_power(unit_a, unit_b, faction_a, faction_b, phase, rng)
    dps_b, ehp_b = effective_squad_power(unit_b, unit_a, faction_b, faction_a, phase, rng)
    ttk_b = (ehp_b * count_b) / max(1e-6, dps_a * count_a)
    ttk_a = (ehp_a * count_a) / max(1e-6, dps_b * count_b)
    return ttk_b < ttk_a


def simulate_skirmish(
    army_a_counts: dict[str, int],
    army_b_counts: dict[str, int],
    faction_a: dict[str, Any],
    faction_b: dict[str, Any],
    units_a: dict[str, dict[str, Any]],
    units_b: dict[str, dict[str, Any]],
    phase: dict[str, Any],
    rng: random.Random,
) -> bool:
    """Simulate a mixed-army skirmish in a given monsoon phase; True if A wins."""
    # Scale army value slightly by economic efficiency (simulating equal time to field army)
    econ_a = (
        faction_a["economy_modifiers"]["anna_gather_mult"]
        + faction_a["economy_modifiers"]["kashta_gather_mult"]
        + faction_a["economy_modifiers"]["loha_gather_mult"]
        + faction_a["economy_modifiers"]["mudra_gather_mult"]
        + faction_a["economy_modifiers"]["jala_capture_mult"]
    ) / 5.0
    econ_b = (
        faction_b["economy_modifiers"]["anna_gather_mult"]
        + faction_b["economy_modifiers"]["kashta_gather_mult"]
        + faction_b["economy_modifiers"]["loha_gather_mult"]
        + faction_b["economy_modifiers"]["mudra_gather_mult"]
        + faction_b["economy_modifiers"]["jala_capture_mult"]
    ) / 5.0

    # Stepwell bonus gives a tiny Jala sustainability edge in Varsha/Grishma
    if phase["jala_refill_rate_mult"] >= 1.5:
        econ_a *= 1.0 + (faction_a["monsoon_traits"]["stepwell_jala_refill_bonus"] - 1.0) * 0.12
        econ_b *= 1.0 + (faction_b["monsoon_traits"]["stepwell_jala_refill_bonus"] - 1.0) * 0.12

    hero_a = army_a_counts.get("hero_commander", 0) > 0
    hero_b = army_b_counts.get("hero_commander", 0) > 0

    def compute_army_score(
        my_counts: dict[str, int],
        enemy_counts: dict[str, int],
        my_units: dict[str, dict[str, Any]],
        enemy_units: dict[str, dict[str, Any]],
        my_faction: dict[str, Any],
        enemy_faction: dict[str, Any],
        my_hero: bool,
        my_econ: float,
    ) -> float:
        total_dps = 0.0
        total_ehp = 0.0
        enemy_total = sum(v for k, v in enemy_counts.items() if v > 0)
        if enemy_total == 0:
            return 1.0
        for role, cnt in my_counts.items():
            if cnt <= 0:
                continue
            au = my_units[role]
            weighted_dps = 0.0
            weighted_ehp = 0.0
            for erole, ecnt in enemy_counts.items():
                if ecnt <= 0:
                    continue
                du = enemy_units[erole]
                d, e = effective_squad_power(au, du, my_faction, enemy_faction, phase, rng, my_hero and role != "hero_commander")
                w = ecnt / enemy_total
                weighted_dps += d * w
                weighted_ehp += e * w
            total_dps += weighted_dps * cnt
            total_ehp += weighted_ehp * cnt
        # Lanchester-inspired power metric scaled by economy throughput
        return math.sqrt(max(1.0, total_dps) * max(1.0, total_ehp)) * (0.65 + 0.35 * my_econ)

    score_a = compute_army_score(army_a_counts, army_b_counts, units_a, units_b, faction_a, faction_b, hero_a, econ_a)
    score_b = compute_army_score(army_b_counts, army_a_counts, units_b, units_a, faction_b, faction_a, hero_b, econ_b)
    return score_a > score_b


def main() -> int:
    rng = random.Random(42)
    factions, by_fr, monsoon = load_data()
    mag = factions["magadha_league"]
    sah = factions["sahyadri_confederacy"]
    mag_u = by_fr["magadha_league"]
    sah_u = by_fr["sahyadri_confederacy"]
    phases = monsoon["phases"]

    print("=== DHARANI MONTE CARLO BALANCE SIMULATOR ===")
    failures: list[str] = []

    # 1. Counter-triangle dominance checks (200 duels each in Sharad neutral season + Baan dry check)
    matchups = [
        ("anti_cavalry", "light_cavalry", "sharad", 0.65, "Kunta Pikemen > Light Cavalry"),
        ("anti_cavalry", "heavy_shock", "sharad", 0.60, "Kunta Pikemen > War Elephant"),
        ("light_cavalry", "ranged_skirmish", "sharad", 0.65, "Ganimi Cavalry > Archers"),
        ("light_cavalry", "rocket_artillery", "sharad", 0.65, "Ganimi Cavalry > Baan Rocketeers"),
        ("ranged_skirmish", "anti_cavalry", "sharad", 0.60, "Archers > Kunta Pikemen"),
        ("rocket_artillery", "heavy_shock", "grishma", 0.60, "Baan Rocketeers > War Elephant (Grishma)"),
    ]

    print("\n--- Counter-Triangle Dominance (200 equal-value duels each) ---")
    for atk_role, def_role, pname, threshold, label in matchups:
        wins = 0
        trials = 200
        phase = phases[pname]
        for i in range(trials):
            if i % 2 == 0:
                won = simulate_duel(mag_u[atk_role], sah_u[def_role], mag, sah, phase, rng)
            else:
                won = simulate_duel(sah_u[atk_role], mag_u[def_role], sah, mag, phase, rng)
            if won:
                wins += 1
        rate = wins / trials
        status = "PASS" if rate >= threshold else "FAIL"
        print(f"  [{status}] {label}: {rate*100:.1f}% (threshold >= {threshold*100:.0f}%)")
        if rate < threshold:
            failures.append(f"Counter check failed: {label} ({rate*100:.1f}% < {threshold*100:.0f}%)")

    # 2. Check Varsha dampening on Baan Rocketeers vs War Elephant
    baan_varsha_wins = sum(
        1
        for i in range(200)
        if simulate_duel(
            (mag_u if i % 2 == 0 else sah_u)["rocket_artillery"],
            (sah_u if i % 2 == 0 else mag_u)["heavy_shock"],
            mag if i % 2 == 0 else sah,
            sah if i % 2 == 0 else mag,
            phases["varsha"],
            rng,
        )
    ) / 200.0
    print(f"  [INFO] Baan Rocketeers vs War Elephant (Varsha rain dampening): {baan_varsha_wins*100:.1f}%")

    # 3. Faction vs Faction Monsoon-Cycle Skirmish Simulation (1,600 battles: 400 per season)
    print("\n--- Faction vs Faction Skirmish Simulations (1,600 total) ---")
    total_trials = 0
    total_mag_wins = 0
    for pname in ("grishma", "varsha", "sharad", "hemanta"):
        phase = phases[pname]
        p_trials = 400
        p_mag_wins = 0
        for _ in range(p_trials):
            tmpl_a = rng.choice(ARMY_TEMPLATES)
            tmpl_b = rng.choice(ARMY_TEMPLATES)
            if simulate_skirmish(tmpl_a, tmpl_b, mag, sah, mag_u, sah_u, phase, rng):
                p_mag_wins += 1
        p_rate = p_mag_wins / p_trials
        total_trials += p_trials
        total_mag_wins += p_mag_wins
        print(f"  Season {pname:7s}: Magadha {p_rate*100:.1f}% | Sahyadri {(1-p_rate)*100:.1f}% (n={p_trials})")

    overall_mag = total_mag_wins / total_trials
    overall_sah = 1.0 - overall_mag
    balanced = 0.45 <= overall_mag <= 0.55
    print(f"\nOverall ({total_trials} skirmishes): Magadha {overall_mag*100:.2f}% | Sahyadri {overall_sah*100:.2f}%")
    print(f"Target band: 45.0% - 55.0% -> {'PASS' if balanced else 'FAIL'}")

    if not balanced:
        failures.append(f"Faction win-rate out of [45%, 55%]: Magadha={overall_mag*100:.2f}%")

    print(f"\nTotal failures: {len(failures)}")
    if failures:
        print("STATUS: FAIL")
        for f in failures:
            print(f"  [ERROR] {f}")
        return 1

    print("STATUS: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
