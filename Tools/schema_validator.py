#!/usr/bin/env python3
"""Stdlib-only JSON Schema & domain validator for DHARANI: Monsoon & Steel."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from typing import Any

DATA_ROOT = Path(__file__).resolve().parent.parent / "Data"
SCHEMAS_DIR = DATA_ROOT / "schemas"
FACTIONS_DIR = DATA_ROOT / "factions"
UNITS_DIR = DATA_ROOT / "units"

PROHIBITED_RESOURCE_KEYS = {"food", "wood", "gold", "stone"}
PROHIBITED_TERMS = [
    r"\bdark\s+age\b",
    r"\bfeudal\s+age\b",
    r"\bcastle\s+age\b",
    r"\bimperial\s+age\b",
    r"\byuga\b",
    r"\bsatya\s+yuga\b",
    r"\btreta\s+yuga\b",
    r"\bdwapara\s+yuga\b",
    r"\bkali\s+yuga\b",
    r"\bsangramapatha\b",
]
REQUIRED_RESOURCES = {"anna", "kashta", "loha", "mudra", "jala"}
REQUIRED_EPOCHS = {"vasti", "shreni", "durga", "digvijaya"}
REQUIRED_DENSITY_TIERS = (
    "phone_low",
    "phone_mid",
    "phone_high",
    "pc_low",
    "pc_mid",
    "pc_high",
)


def _is_number(val: Any) -> bool:
    return isinstance(val, (int, float)) and not isinstance(val, bool)


def _is_integer(val: Any) -> bool:
    return isinstance(val, int) and not isinstance(val, bool)


def validate_against_schema(value: Any, schema: dict[str, Any], path: str = "$") -> list[str]:
    errors: list[str] = []
    expected_type = schema.get("type")

    if expected_type == "object":
        if not isinstance(value, dict):
            return [f"{path}: expected object, got {type(value).__name__}"]
        for req in schema.get("required", []):
            if req not in value:
                errors.append(f"{path}: missing required property '{req}'")
        props = schema.get("properties", {})
        add_props = schema.get("additionalProperties", True)
        for k, v in value.items():
            sub_path = f"{path}.{k}"
            if k in props:
                errors.extend(validate_against_schema(v, props[k], sub_path))
            elif add_props is False:
                errors.append(f"{path}: unexpected additional property '{k}'")
            elif isinstance(add_props, dict):
                errors.extend(validate_against_schema(v, add_props, sub_path))

    elif expected_type == "array":
        if not isinstance(value, list):
            return [f"{path}: expected array, got {type(value).__name__}"]
        min_items = schema.get("minItems")
        if min_items is not None and len(value) < min_items:
            errors.append(f"{path}: array length {len(value)} < minItems {min_items}")
        if schema.get("uniqueItems"):
            seen: list[Any] = []
            for item in value:
                if item in seen:
                    errors.append(f"{path}: duplicate item {item!r} violates uniqueItems")
                    break
                seen.append(item)
        item_schema = schema.get("items")
        if isinstance(item_schema, dict):
            for idx, item in enumerate(value):
                errors.extend(validate_against_schema(item, item_schema, f"{path}[{idx}]"))

    elif expected_type == "string":
        if not isinstance(value, str):
            return [f"{path}: expected string, got {type(value).__name__}"]
        if "minLength" in schema and len(value) < schema["minLength"]:
            errors.append(f"{path}: string length {len(value)} < minLength {schema['minLength']}")
        if "maxLength" in schema and len(value) > schema["maxLength"]:
            errors.append(f"{path}: string length {len(value)} > maxLength {schema['maxLength']}")
        if "pattern" in schema and re.search(schema["pattern"], value) is None:
            errors.append(f"{path}: '{value}' does not match pattern /{schema['pattern']}/")

    elif expected_type == "integer":
        if not _is_integer(value):
            return [f"{path}: expected integer, got {type(value).__name__}"]
        if "minimum" in schema and value < schema["minimum"]:
            errors.append(f"{path}: value {value} < minimum {schema['minimum']}")
        if "maximum" in schema and value > schema["maximum"]:
            errors.append(f"{path}: value {value} > maximum {schema['maximum']}")

    elif expected_type == "number":
        if not _is_number(value):
            return [f"{path}: expected number, got {type(value).__name__}"]
        if "minimum" in schema and value < schema["minimum"]:
            errors.append(f"{path}: value {value} < minimum {schema['minimum']}")
        if "maximum" in schema and value > schema["maximum"]:
            errors.append(f"{path}: value {value} > maximum {schema['maximum']}")

    elif expected_type == "boolean":
        if not isinstance(value, bool):
            return [f"{path}: expected boolean, got {type(value).__name__}"]

    if "enum" in schema and value not in schema["enum"]:
        errors.append(f"{path}: value {value!r} not in enum {schema['enum']}")

    return errors


def scan_prohibited_terms(obj: Any, file_label: str, path: str = "$") -> list[str]:
    errors: list[str] = []
    if isinstance(obj, dict):
        for k, v in obj.items():
            kl = k.lower()
            if kl in PROHIBITED_RESOURCE_KEYS:
                errors.append(f"{file_label}:{path}: prohibited resource key '{k}'")
            for pat in PROHIBITED_TERMS:
                if re.search(pat, k, flags=re.IGNORECASE):
                    errors.append(f"{file_label}:{path}: prohibited term in key '{k}' (/{pat}/)")
            errors.extend(scan_prohibited_terms(v, file_label, f"{path}.{k}"))
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            errors.extend(scan_prohibited_terms(item, file_label, f"{path}[{i}]"))
    elif isinstance(obj, str):
        for pat in PROHIBITED_TERMS:
            if re.search(pat, obj, flags=re.IGNORECASE):
                errors.append(f"{file_label}:{path}: prohibited term in string {obj!r} (/{pat}/)")
    return errors


def validate_unit_domain_rules(unit: dict[str, Any], label: str) -> list[str]:
    errors: list[str] = []
    budgets = unit.get("godot_budgets", {})
    l0, l1, l2 = budgets.get("lod0_tris", 0), budgets.get("lod1_tris", 0), budgets.get("lod2_tris", 0)
    if not (l0 >= l1 >= l2 > 0):
        errors.append(f"{label}: invalid LOD ordering lod0={l0}, lod1={l1}, lod2={l2}")

    density = unit.get("squad_visual_density", {})
    if set(density.keys()) != set(REQUIRED_DENSITY_TIERS):
        errors.append(f"{label}: squad_visual_density tiers mismatch {sorted(density.keys())}")
    else:
        if not (density["phone_low"] <= density["phone_mid"] <= density["phone_high"]):
            errors.append(f"{label}: phone density not non-decreasing")
        if not (density["pc_low"] <= density["pc_mid"] <= density["pc_high"]):
            errors.append(f"{label}: pc density not non-decreasing")
        if density["phone_high"] > density["pc_high"]:
            errors.append(f"{label}: phone_high ({density['phone_high']}) exceeds pc_high ({density['pc_high']})")

    if set(unit.get("cost", {}).keys()) != REQUIRED_RESOURCES:
        errors.append(f"{label}: cost keys must equal {sorted(REQUIRED_RESOURCES)}")
    if unit.get("epoch") not in REQUIRED_EPOCHS:
        errors.append(f"{label}: invalid epoch '{unit.get('epoch')}'")
    return errors


def validate_monsoon_curves(data: dict[str, Any], label: str) -> list[str]:
    errors: list[str] = []
    for key in ("cycle_duration_sec", "resources_affected", "phases", "elevation_modifiers", "curves"):
        if key not in data:
            errors.append(f"{label}: missing required key '{key}'")
    if set(data.get("resources_affected", [])) != REQUIRED_RESOURCES:
        errors.append(f"{label}: resources_affected must equal {sorted(REQUIRED_RESOURCES)}")

    phases = data.get("phases", {})
    for req_phase in ("grishma", "varsha", "sharad", "hemanta"):
        if req_phase not in phases:
            errors.append(f"{label}: missing phase '{req_phase}'")
            continue
        p = phases[req_phase]
        for field in (
            "duration_sec",
            "rainfall_intensity",
            "jala_refill_rate_mult",
            "mud_factor",
            "movement_mult_by_weight",
            "fire_damage_mult",
            "baan_ignition_chance",
            "grass_fire_risk",
        ):
            if field not in p:
                errors.append(f"{label}: phase '{req_phase}' missing '{field}'")

    if "varsha" in phases and "grishma" in phases:
        v, g = phases["varsha"], phases["grishma"]
        if v.get("jala_refill_rate_mult", 0) <= g.get("jala_refill_rate_mult", 999):
            errors.append(f"{label}: varsha jala_refill_rate_mult must exceed grishma")
        if v.get("mud_factor", 0) <= g.get("mud_factor", 999):
            errors.append(f"{label}: varsha mud_factor must exceed grishma")
        if v.get("baan_ignition_chance", 1) >= g.get("baan_ignition_chance", 0):
            errors.append(f"{label}: varsha baan_ignition_chance must be lower than grishma")
        if v.get("grass_fire_risk", 1) >= g.get("grass_fire_risk", 0):
            errors.append(f"{label}: varsha grass_fire_risk must be lower than grishma")
        if v.get("movement_mult_by_weight", {}).get("super_heavy", 1.0) >= g.get("movement_mult_by_weight", {}).get("super_heavy", 0.0):
            errors.append(f"{label}: varsha super_heavy mud slowdown must be stricter than grishma")

    curves = data.get("curves", {})
    pts = curves.get("sample_points_norm", [])
    if len(pts) < 4 or pts != sorted(pts):
        errors.append(f"{label}: sample_points_norm must be sorted with >=4 points")
    for cname in ("rainfall", "jala_refill_mult", "mud_factor", "fire_dampening", "grass_fire_risk"):
        arr = curves.get(cname, [])
        if len(arr) != len(pts):
            errors.append(f"{label}: curve '{cname}' length {len(arr)} != sample_points_norm length {len(pts)}")
    return errors


def load_json(path: Path) -> Any:
    with path.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def main() -> int:
    errors: list[str] = []
    checks = 0

    unit_schema = load_json(SCHEMAS_DIR / "unit_schema.json")
    faction_schema = load_json(SCHEMAS_DIR / "faction_schema.json")

    # 1. Scan ALL Data/**/*.json for prohibited terms
    all_json_files = sorted(DATA_ROOT.rglob("*.json"))
    for jf in all_json_files:
        payload = load_json(jf)
        rel = str(jf.relative_to(DATA_ROOT))
        term_errs = scan_prohibited_terms(payload, rel)
        errors.extend(term_errs)
        checks += 1

    # 2. Validate factions
    faction_files = sorted(FACTIONS_DIR.glob("*.json"))
    for ff in faction_files:
        data = load_json(ff)
        rel = str(ff.relative_to(DATA_ROOT))
        errs = validate_against_schema(data, faction_schema, rel)
        errors.extend(errs)
        if set(data.get("starting_resources", {}).keys()) != REQUIRED_RESOURCES:
            errors.append(f"{rel}: starting_resources keys mismatch")
        if set(data.get("epoch_progression", {}).keys()) != REQUIRED_EPOCHS:
            errors.append(f"{rel}: epoch_progression keys mismatch")
        checks += 1

    # 3. Validate units
    unit_count = 0
    seen_ids: set[str] = set()
    archetypes: set[str] = set()
    unit_files = sorted(UNITS_DIR.glob("*.json"))
    for uf in unit_files:
        doc = load_json(uf)
        rel = str(uf.relative_to(DATA_ROOT))
        units = doc.get("units", [])
        if not isinstance(units, list) or len(units) < 8:
            errors.append(f"{rel}: expected at least 8 units in 'units' array")
        for idx, unit in enumerate(units):
            label = f"{rel}.units[{idx}]({unit.get('id', '?')})"
            errors.extend(validate_against_schema(unit, unit_schema, label))
            errors.extend(validate_unit_domain_rules(unit, label))
            uid = unit.get("id")
            if uid in seen_ids:
                errors.append(f"{label}: duplicate unit id '{uid}'")
            seen_ids.add(uid)
            if "archetype" in unit:
                archetypes.add(unit["archetype"])
            unit_count += 1
            checks += 1

    # 4. Validate monsoon curves
    monsoon_path = DATA_ROOT / "monsoon_curves.json"
    monsoon_data = load_json(monsoon_path)
    errors.extend(validate_monsoon_curves(monsoon_data, "monsoon_curves.json"))
    checks += 1

    print("=== DHARANI SCHEMA & TERMINOLOGY VALIDATOR ===")
    print(f"JSON files scanned (prohibited terms): {len(all_json_files)}")
    print(f"Factions validated: {len(faction_files)}")
    print(f"Unit squads validated: {unit_count} across {len(archetypes)} archetypes")
    print(f"Monsoon curves validated: {monsoon_path.name}")
    print(f"Total validation checks: {checks}")
    print(f"Errors found: {len(errors)}")

    if errors:
        print("STATUS: FAIL")
        for err in errors:
            print(f"  [ERROR] {err}")
        return 1

    print("STATUS: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
