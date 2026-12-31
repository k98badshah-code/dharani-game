"""
DHARANI: Monsoon & Steel — Blender bpy LOD, Blockout & OpenVAT Pipeline
Location: ArtSource/blender_scripts/lod_and_vat_pipeline.py

Run inside Blender (3.6 / 4.x):
    blender --background --python ArtSource/blender_scripts/lod_and_vat_pipeline.py -- \
        --action all --out-dir /tmp/dharani_exports --asset-name baoli_stepwell_01

Dry-run outside Blender (validates CLI, budget tables, and VAT manifest schema):
    python3 ArtSource/blender_scripts/lod_and_vat_pipeline.py --dry-run --out-dir /tmp/dharani_exports
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

try:
    import bpy  # type: ignore
    import bmesh  # type: ignore
    HAS_BPY = True
except ImportError:
    bpy = None  # type: ignore
    bmesh = None  # type: ignore
    HAS_BPY = False


# Mirrors Docs/ArtBible_SandstoneAndBronze.md Section 4.B
BONE_BUDGETS: dict[str, dict[str, int]] = {
    "phone_low": {
        "hero": 22,
        "infantry": 14,
        "cavalry_elephant": 24,
        "siege": 6,
        "building_modular": 0,
        "prop_foliage": 0,
    },
    "phone_mid": {
        "hero": 34,
        "infantry": 22,
        "cavalry_elephant": 36,
        "siege": 10,
        "building_modular": 2,
        "prop_foliage": 0,
    },
    "phone_high": {
        "hero": 48,
        "infantry": 30,
        "cavalry_elephant": 50,
        "siege": 14,
        "building_modular": 4,
        "prop_foliage": 2,
    },
    "desktop_low": {
        "hero": 36,
        "infantry": 24,
        "cavalry_elephant": 40,
        "siege": 10,
        "building_modular": 2,
        "prop_foliage": 0,
    },
    "desktop_mid": {
        "hero": 56,
        "infantry": 34,
        "cavalry_elephant": 58,
        "siege": 16,
        "building_modular": 4,
        "prop_foliage": 2,
    },
    "desktop_high": {
        "hero": 72,
        "infantry": 44,
        "cavalry_elephant": 76,
        "siege": 24,
        "building_modular": 8,
        "prop_foliage": 4,
    },
}

DEFAULT_LOD_RATIOS: dict[str, float] = {
    "LOD0": 1.0,
    "LOD1": 0.50,
    "LOD2": 0.22,
}


def _require_bpy() -> None:
    if not HAS_BPY:
        raise RuntimeError(
            "Blender 'bpy' module is not available in this Python interpreter. "
            "Run via `blender --background --python ...` or pass --dry-run."
        )


def _clear_scene() -> None:
    _require_bpy()
    bpy.ops.wm.read_factory_settings(use_empty=True)


def _create_collection(name: str):
    _require_bpy()
    col = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(col)
    return col


def _add_box(name: str, size: tuple[float, float, float], location: tuple[float, float, float], col):
    _require_bpy()
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co.x *= size[0]
        v.co.y *= size[1]
        v.co.z *= size[2]
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    obj.location = location
    col.objects.link(obj)
    return obj


def _join_objects(objs: list[Any], name: str, col):
    _require_bpy()
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objs:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    joined.name = name
    for c in list(joined.users_collection):
        c.objects.unlink(joined)
    col.objects.link(joined)
    return joined


def build_baoli_blockout(name: str = "baoli_stepwell_01", tiers: int = 4, module_m: float = 4.0):
    """Build a modular stepped Baoli (stepwell) blockout with a vertex-depth water plane."""
    _require_bpy()
    col = _create_collection(f"{name}_col")
    parts = []

    base_width = module_m * 3.0
    step_depth = 1.0
    for i in range(tiers):
        shrink = i * 1.15
        tier_w = max(base_width - shrink, module_m * 0.8)
        z_pos = -i * step_depth - (step_depth * 0.5)
        wall_t = 0.55

        # North / South / East / West stepped ledges
        parts.append(_add_box(f"step_n_{i}", (tier_w, wall_t, step_depth), (0.0, tier_w * 0.5, z_pos), col))
        parts.append(_add_box(f"step_s_{i}", (tier_w, wall_t, step_depth), (0.0, -tier_w * 0.5, z_pos), col))
        parts.append(_add_box(f"step_e_{i}", (wall_t, tier_w, step_depth), (tier_w * 0.5, 0.0, z_pos), col))
        parts.append(_add_box(f"step_w_{i}", (wall_t, tier_w, step_depth), (-tier_w * 0.5, 0.0, z_pos), col))

    # Recessed central floor slab
    floor_z = -tiers * step_depth - 0.25
    parts.append(_add_box("baoli_floor", (base_width + 0.6, base_width + 0.6, 0.5), (0.0, 0.0, floor_z), col))

    baoli = _join_objects(parts, name, col)

    # Tag analytical vertex color convention (R=depth, G=AO, B=porosity)
    if not baoli.data.color_attributes:
        col_attr = baoli.data.color_attributes.new(name="Color", type="BYTE_COLOR", domain="CORNER")
        max_depth = max(tiers * step_depth, 0.1)
        for poly in baoli.data.polygons:
            for li in poly.loop_indices:
                vi = baoli.data.loops[li].vertex_index
                vz = baoli.data.vertices[vi].co.z
                depth_norm = min(max(-vz / max_depth, 0.0), 1.0)
                col_attr.data[li].color = (depth_norm, 0.85, 0.90, 1.0)

    return baoli


def build_durga_blockout(name: str = "durga_bastion_01", module_m: float = 4.0, height_m: float = 6.0):
    """Build a modular Durga hill-fort bastion with battered sandstone base and merlons."""
    _require_bpy()
    col = _create_collection(f"{name}_col")
    parts = []

    # Main wall core
    parts.append(_add_box("wall_core", (module_m * 2.0, 1.8, height_m), (0.0, 0.0, height_m * 0.5), col))
    # Battered plinth
    parts.append(_add_box("wall_plinth", (module_m * 2.05, 2.35, 1.6), (0.0, 0.0, 0.8), col))
    # Corner watch turret cylinder-ish octo block
    parts.append(_add_box("turret_body", (2.6, 2.6, height_m + 1.4), (module_m, 0.0, (height_m + 1.4) * 0.5), col))

    # Crenellated merlons (minimum 0.12m+ width rule for 40m RTS zoom)
    merlon_count = 5
    start_x = -module_m + 0.45
    spacing = (module_m * 1.8) / max(merlon_count - 1, 1)
    for i in range(merlon_count):
        mx = start_x + i * spacing
        parts.append(_add_box(f"merlon_{i}", (0.55, 0.45, 0.95), (mx, -0.68, height_m + 0.48), col))

    return _join_objects(parts, name, col)


def count_mesh_triangles(obj) -> int:
    _require_bpy()
    mesh = obj.data
    mesh.calc_loop_triangles()
    return len(mesh.loop_triangles)


def check_bone_budgets(armature_obj, category: str) -> dict[str, Any]:
    """Validate an armature object's bone count against all 6 Art Bible quality tiers."""
    _require_bpy()
    bone_count = len(armature_obj.data.bones)
    results: dict[str, Any] = {}
    for tier, caps in BONE_BUDGETS.items():
        limit = caps.get(category, 0)
        results[tier] = {
            "bones": bone_count,
            "limit": limit,
            "passed": bone_count <= limit,
        }
    return results


def export_lods_to_glb(
    source_obj,
    out_dir: Path,
    ratios: dict[str, float] | None = None,
) -> list[dict[str, Any]]:
    """Duplicate source mesh, apply DECIMATE ratios + TRIANGULATE, and export LOD0-LOD2 .glb files."""
    _require_bpy()
    out_dir.mkdir(parents=True, exist_ok=True)
    lod_ratios = ratios or DEFAULT_LOD_RATIOS
    report: list[dict[str, Any]] = []

    for lod_name, ratio in lod_ratios.items():
        dup = source_obj.copy()
        dup.data = source_obj.data.copy()
        dup.name = f"{source_obj.name}_{lod_name}"
        bpy.context.scene.collection.objects.link(dup)

        bpy.ops.object.select_all(action="DESELECT")
        dup.select_set(True)
        bpy.context.view_layer.objects.active = dup

        if ratio < 0.999:
            dec = dup.modifiers.new(name="LOD_Decimate", type="DECIMATE")
            dec.ratio = ratio
            bpy.ops.object.modifier_apply(modifier=dec.name)

        tri = dup.modifiers.new(name="LOD_Triangulate", type="TRIANGULATE")
        bpy.ops.object.modifier_apply(modifier=tri.name)

        tris = count_mesh_triangles(dup)
        out_path = out_dir / f"{source_obj.name}_{lod_name}.glb"
        bpy.ops.export_scene.gltf(
            filepath=str(out_path),
            export_format="GLB",
            use_selection=True,
            export_apply=True,
            export_yup=True,
            export_normals=True,
            export_texcoords=True,
            export_colors=True,
        )

        report.append({
            "lod": lod_name,
            "ratio": ratio,
            "triangles": tris,
            "path": str(out_path),
        })

        bpy.data.objects.remove(dup, do_unlink=True)

    return report


def scaffold_openvat_bake(
    mesh_obj,
    out_dir: Path,
    clip_names: list[str],
    frames_per_clip: int = 32,
    fps: int = 24,
) -> dict[str, Any]:
    """
    Generate OpenVAT texture layout + vat_meta.json manifest compatible with
    GodotProject/shaders/vat_crowd.gdshader.
    """
    out_dir.mkdir(parents=True, exist_ok=True)
    clip_count = len(clip_names)
    total_rows = clip_count * frames_per_clip

    if HAS_BPY and mesh_obj is not None:
        verts = mesh_obj.data.vertices
        vert_count = len(verts)
        xs = [v.co.x for v in verts] or [0.0]
        ys = [v.co.y for v in verts] or [0.0]
        zs = [v.co.z for v in verts] or [0.0]
        bounds_min = [round(min(xs), 4), round(min(ys), 4), round(min(zs), 4)]
        bounds_max = [round(max(xs), 4), round(max(ys), 4), round(max(zs), 4)]
        asset_name = mesh_obj.name
    else:
        vert_count = 256
        bounds_min = [-0.8, 0.0, -0.8]
        bounds_max = [0.8, 2.2, 0.8]
        asset_name = "dry_run_infantry"

    manifest = {
        "schema": "dharani.openvat.v1",
        "asset_name": asset_name,
        "shader_target": "GodotProject/shaders/vat_crowd.gdshader",
        "texture_width_vertices": vert_count,
        "texture_height_rows": total_rows,
        "vat_clip_count": clip_count,
        "vat_frames_per_clip": frames_per_clip,
        "vat_fps": fps,
        "clips": {name: {"row_index": idx, "normalized_r": round(idx / max(clip_count, 1), 4)} for idx, name in enumerate(clip_names)},
        "vat_bounds_min": bounds_min,
        "vat_bounds_max": bounds_max,
        "vat_is_normalized_rgba8": True,
        "outputs": {
            "position_texture": f"{asset_name}_vat_pos.png",
            "normal_texture": f"{asset_name}_vat_nrm.png",
        },
        "instance_custom_layout": {
            "r": "clip_row_normalized",
            "g": "phase_normalized",
            "b": "hit_flash_intensity",
            "a": "faction_hue_slot",
        },
    }

    manifest_path = out_dir / f"{asset_name}_vat_meta.json"
    manifest_path.write_text(json.dumps(manifest, indent=2), encoding="utf-8")

    # Inside Blender, allocate empty bake target images ready for frame-by-frame sampling.
    if HAS_BPY and mesh_obj is not None:
        pos_img = bpy.data.images.new(
            name=f"{asset_name}_vat_pos",
            width=max(vert_count, 1),
            height=max(total_rows, 1),
            alpha=False,
            float_buffer=True,
        )
        nrm_img = bpy.data.images.new(
            name=f"{asset_name}_vat_nrm",
            width=max(vert_count, 1),
            height=max(total_rows, 1),
            alpha=False,
            float_buffer=False,
        )
        pos_img.filepath_raw = str(out_dir / f"{asset_name}_vat_pos.png")
        pos_img.file_format = "PNG"
        pos_img.save()
        nrm_img.filepath_raw = str(out_dir / f"{asset_name}_vat_nrm.png")
        nrm_img.file_format = "PNG"
        nrm_img.save()

    return manifest


def parse_args(argv: list[str]) -> argparse.Namespace:
    if "--" in argv:
        argv = argv[argv.index("--") + 1:]
    else:
        argv = argv[1:]
    parser = argparse.ArgumentParser(description="DHARANI Blender LOD & OpenVAT Pipeline")
    parser.add_argument("--action", choices=["all", "baoli", "durga", "vat_scaffold"], default="all")
    parser.add_argument("--asset-name", default="baoli_stepwell_01")
    parser.add_argument("--out-dir", default="ArtSource/exports")
    parser.add_argument("--category", default="building_modular", choices=list(BONE_BUDGETS["phone_low"].keys()))
    parser.add_argument("--dry-run", action="store_true", help="Run scaffold/validation without requiring Blender bpy.")
    return parser.parse_args(argv)


def main() -> int:
    args = parse_args(sys.argv)
    out_dir = Path(args.out_dir)

    if args.dry_run or not HAS_BPY:
        if not args.dry_run and not HAS_BPY:
            print("[WARN] bpy not installed in this environment; exiting with dry-run summary.", file=sys.stderr)
            return 1
        manifest = scaffold_openvat_bake(
            mesh_obj=None,
            out_dir=out_dir,
            clip_names=["idle", "march", "attack", "death"],
            frames_per_clip=32,
            fps=24,
        )
        print(json.dumps({
            "mode": "dry_run",
            "has_bpy": HAS_BPY,
            "lod_ratios": DEFAULT_LOD_RATIOS,
            "bone_budget_sample": {k: v[args.category] for k, v in BONE_BUDGETS.items()},
            "vat_manifest_preview": manifest,
        }, indent=2))
        return 0

    _clear_scene()
    if args.action in ("all", "baoli"):
        baoli = build_baoli_blockout(name=args.asset_name)
        lods = export_lods_to_glb(baoli, out_dir)
        print("Exported Baoli LODs:", json.dumps(lods, indent=2))

    if args.action in ("all", "durga"):
        durga = build_durga_blockout(name="durga_bastion_01")
        lods = export_lods_to_glb(durga, out_dir)
        print("Exported Durga LODs:", json.dumps(lods, indent=2))

    if args.action in ("all", "vat_scaffold"):
        active = bpy.context.scene.objects[0] if bpy.context.scene.objects else None
        manifest = scaffold_openvat_bake(
            mesh_obj=active,
            out_dir=out_dir,
            clip_names=["idle", "march", "attack", "death"],
            frames_per_clip=32,
            fps=24,
        )
        print("OpenVAT scaffold:", json.dumps(manifest, indent=2))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
