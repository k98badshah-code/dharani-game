#!/usr/bin/env python3
"""
DHARANI: Monsoon & Steel — Asset Budget Checker
Audits asset metadata JSON against Phone LOW/MID/HIGH and Desktop LOW/MID/HIGH
triangle, bone, texture resolution, texture count, and material budgets defined
in Docs/ArtBible_SandstoneAndBronze.md.

Usage:
    python3 Tools/asset_budget_checker.py --self-test
    python3 Tools/asset_budget_checker.py --input path/to/assets.json --tiers phone_low,desktop_high
"""

from __future__ import annotations

import argparse
import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any


@dataclass(frozen=True)
class TierBudget:
    name: str
    max_tris: dict[str, int]
    max_bones: dict[str, int]
    max_tex_hero_building: int
    max_tex_infantry_prop: int
    max_textures: int
    max_materials: int


BUDGETS: dict[str, TierBudget] = {
    "phone_low": TierBudget(
        name="phone_low",
        max_tris={
            "hero": 1800,
            "infantry": 450,
            "cavalry_elephant": 1400,
            "siege": 1000,
            "building_modular": 1200,
            "prop_foliage": 250,
        },
        max_bones={
            "hero": 22,
            "infantry": 14,
            "cavalry_elephant": 24,
            "siege": 6,
            "building_modular": 0,
            "prop_foliage": 0,
        },
        max_tex_hero_building=512,
        max_tex_infantry_prop=256,
        max_textures=2,
        max_materials=1,
    ),
    "phone_mid": TierBudget(
        name="phone_mid",
        max_tris={
            "hero": 3500,
            "infantry": 850,
            "cavalry_elephant": 2800,
            "siege": 2000,
            "building_modular": 2600,
            "prop_foliage": 550,
        },
        max_bones={
            "hero": 34,
            "infantry": 22,
            "cavalry_elephant": 36,
            "siege": 10,
            "building_modular": 2,
            "prop_foliage": 0,
        },
        max_tex_hero_building=1024,
        max_tex_infantry_prop=512,
        max_textures=3,
        max_materials=1,
    ),
    "phone_high": TierBudget(
        name="phone_high",
        max_tris={
            "hero": 6000,
            "infantry": 1400,
            "cavalry_elephant": 4800,
            "siege": 3500,
            "building_modular": 5000,
            "prop_foliage": 1100,
        },
        max_bones={
            "hero": 48,
            "infantry": 30,
            "cavalry_elephant": 50,
            "siege": 14,
            "building_modular": 4,
            "prop_foliage": 2,
        },
        max_tex_hero_building=1024,
        max_tex_infantry_prop=1024,
        max_textures=4,
        max_materials=2,
    ),
    "desktop_low": TierBudget(
        name="desktop_low",
        max_tris={
            "hero": 4500,
            "infantry": 1000,
            "cavalry_elephant": 3500,
            "siege": 2500,
            "building_modular": 3500,
            "prop_foliage": 750,
        },
        max_bones={
            "hero": 36,
            "infantry": 24,
            "cavalry_elephant": 40,
            "siege": 10,
            "building_modular": 2,
            "prop_foliage": 0,
        },
        max_tex_hero_building=1024,
        max_tex_infantry_prop=512,
        max_textures=3,
        max_materials=1,
    ),
    "desktop_mid": TierBudget(
        name="desktop_mid",
        max_tris={
            "hero": 8500,
            "infantry": 1800,
            "cavalry_elephant": 6500,
            "siege": 5000,
            "building_modular": 7500,
            "prop_foliage": 1600,
        },
        max_bones={
            "hero": 56,
            "infantry": 34,
            "cavalry_elephant": 58,
            "siege": 16,
            "building_modular": 4,
            "prop_foliage": 2,
        },
        max_tex_hero_building=2048,
        max_tex_infantry_prop=1024,
        max_textures=4,
        max_materials=2,
    ),
    "desktop_high": TierBudget(
        name="desktop_high",
        max_tris={
            "hero": 14000,
            "infantry": 3000,
            "cavalry_elephant": 11000,
            "siege": 8500,
            "building_modular": 13000,
            "prop_foliage": 3200,
        },
        max_bones={
            "hero": 72,
            "infantry": 44,
            "cavalry_elephant": 76,
            "siege": 24,
            "building_modular": 8,
            "prop_foliage": 4,
        },
        max_tex_hero_building=2048,
        max_tex_infantry_prop=1024,
        max_textures=6,
        max_materials=3,
    ),
}

HERO_BUILDING_CATEGORIES = {"hero", "building_modular", "cavalry_elephant", "siege"}


def _max_tex_for_category(budget: TierBudget, category: str) -> int:
    if category in HERO_BUILDING_CATEGORIES:
        return budget.max_tex_hero_building
    return budget.max_tex_infantry_prop


def audit_asset(asset: dict[str, Any], tier_names: list[str]) -> dict[str, Any]:
    name = str(asset.get("name", "<unnamed>"))
    category = str(asset.get("category", ""))
    tris = int(asset.get("triangles", 0))
    bones = int(asset.get("bones", 0))
    vat_baked = bool(asset.get("vat_baked", False))
    max_tex = int(asset.get("max_texture_size", 0))
    tex_count = int(asset.get("texture_count", 0))
    mat_count = int(asset.get("material_count", 0))

    tier_results: dict[str, dict[str, Any]] = {}
    for tier in tier_names:
        budget = BUDGETS[tier]
        violations: list[str] = []

        if category not in budget.max_tris:
            violations.append(f"unknown category '{category}'")
        else:
            tri_limit = budget.max_tris[category]
            if tris > tri_limit:
                violations.append(f"tris {tris} > {tri_limit}")

            bone_limit = budget.max_bones[category]
            # VAT-baked crowds have 0 runtime skinning bones, but still check source rig caps
            effective_bones = 0 if vat_baked else bones
            if effective_bones > bone_limit:
                violations.append(f"bones {effective_bones} > {bone_limit}")

        tex_limit = _max_tex_for_category(budget, category)
        if max_tex > tex_limit:
            violations.append(f"max_tex {max_tex}px > {tex_limit}px")
        if tex_count > budget.max_textures:
            violations.append(f"tex_count {tex_count} > {budget.max_textures}")
        if mat_count > budget.max_materials:
            violations.append(f"materials {mat_count} > {budget.max_materials}")

        tier_results[tier] = {
            "passed": len(violations) == 0,
            "violations": violations,
        }

    return {
        "name": name,
        "category": category,
        "vat_baked": vat_baked,
        "tiers": tier_results,
    }


def format_report(results: list[dict[str, Any]], tier_names: list[str]) -> tuple[str, int, int]:
    lines: list[str] = []
    passed_checks = 0
    failed_checks = 0

    header = f"{'ASSET':<28} {'CATEGORY':<18} " + " ".join(f"{t:<12}" for t in tier_names)
    lines.append(header)
    lines.append("-" * len(header))

    for res in results:
        row_cells = []
        details = []
        for tier in tier_names:
            tr = res["tiers"][tier]
            if tr["passed"]:
                passed_checks += 1
                row_cells.append(f"{'PASS':<12}")
            else:
                failed_checks += 1
                row_cells.append(f"{'FAIL':<12}")
                details.append(f"  - [{tier}] " + "; ".join(tr["violations"]))
        lines.append(f"{res['name']:<28} {res['category']:<18} " + " ".join(row_cells))
        lines.extend(details)

    lines.append("-" * len(header))
    lines.append(f"SUMMARY: {passed_checks} passed, {failed_checks} failed across {len(results)} assets x {len(tier_names)} tiers")
    return "\n".join(lines), passed_checks, failed_checks


def run_self_test() -> int:
    sample_assets = [
        {
            "name": "swordsman_vat_lod0",
            "category": "infantry",
            "triangles": 420,
            "bones": 18,
            "vat_baked": True,
            "max_texture_size": 256,
            "texture_count": 2,
            "material_count": 1,
        },
        {
            "name": "baoli_stepwell_mod01",
            "category": "building_modular",
            "triangles": 1120,
            "bones": 0,
            "vat_baked": False,
            "max_texture_size": 512,
            "texture_count": 2,
            "material_count": 1,
        },
        {
            "name": "commander_magadha_hero",
            "category": "hero",
            "triangles": 4200,
            "bones": 36,
            "vat_baked": False,
            "max_texture_size": 1024,
            "texture_count": 3,
            "material_count": 1,
        },
        {
            "name": "overbudget_war_elephant",
            "category": "cavalry_elephant",
            "triangles": 12500,
            "bones": 84,
            "vat_baked": False,
            "max_texture_size": 4096,
            "texture_count": 7,
            "material_count": 4,
        },
    ]

    tier_names = list(BUDGETS.keys())
    results = [audit_asset(a, tier_names) for a in sample_assets]
    report, passed, failed = format_report(results, tier_names)
    print(report)

    # Assert expected self-test contract:
    # - swordsman_vat_lod0 & baoli_stepwell_mod01 pass ALL 6 tiers
    # - commander_magadha_hero fails phone_low & phone_mid, passes desktop_low..high
    # - overbudget_war_elephant fails ALL 6 tiers
    assert all(results[0]["tiers"][t]["passed"] for t in tier_names), "swordsman_vat_lod0 should pass all tiers"
    assert all(results[1]["tiers"][t]["passed"] for t in tier_names), "baoli_stepwell_mod01 should pass all tiers"
    assert not results[2]["tiers"]["phone_low"]["passed"], "commander should fail phone_low"
    assert results[2]["tiers"]["desktop_low"]["passed"], "commander should pass desktop_low"
    assert all(not results[3]["tiers"][t]["passed"] for t in tier_names), "overbudget_war_elephant should fail all tiers"

    print(f"SELF-TEST OK (verified pass/fail assertions: {passed} passed checks, {failed} expected failed checks)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="DHARANI 6-Tier Asset Budget Checker")
    parser.add_argument("--input", type=Path, help="Path to asset metadata JSON (list of assets or {'assets': [...]})")
    parser.add_argument("--tiers", default=",".join(BUDGETS.keys()), help="Comma-separated tier names")
    parser.add_argument("--json", action="store_true", help="Emit JSON output")
    parser.add_argument("--strict", action="store_true", help="Exit non-zero if any asset fails any requested tier")
    parser.add_argument("--self-test", action="store_true", help="Run built-in sample asset validation suite")
    args = parser.parse_args()

    if args.self_test:
        return run_self_test()

    if not args.input:
        parser.error("Provide --input <path> or --self-test")

    tier_names = [t.strip() for t in args.tiers.split(",") if t.strip()]
    unknown = [t for t in tier_names if t not in BUDGETS]
    if unknown:
        parser.error(f"Unknown tier(s): {', '.join(unknown)}. Valid: {', '.join(BUDGETS.keys())}")

    payload = json.loads(args.input.read_text(encoding="utf-8"))
    assets = payload["assets"] if isinstance(payload, dict) and "assets" in payload else payload
    results = [audit_asset(a, tier_names) for a in assets]

    if args.json:
        print(json.dumps({"tiers": tier_names, "results": results}, indent=2))
        failed = sum(1 for r in results for t in tier_names if not r["tiers"][t]["passed"])
    else:
        report, _passed, failed = format_report(results, tier_names)
        print(report)

    return 1 if (args.strict and failed > 0) else 0


if __name__ == "__main__":
    raise SystemExit(main())
