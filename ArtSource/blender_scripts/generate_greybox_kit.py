#!/usr/bin/env python3
"""
DHARANI: Monsoon & Steel — Pure-Stdlib Greybox 3D Kit Generator
Generates clean, manifold, unit-scale (1 unit = 1 meter, Y-up) Wavefront .obj
blockout meshes and a matching asset manifest JSON without requiring Blender.

Outputs:
  GodotProject/assets/greybox/baoli_stepwell_lod0.obj
  GodotProject/assets/greybox/durga_bastion_lod0.obj
  GodotProject/assets/greybox/kunta_pikeman_lod0.obj
  GodotProject/assets/greybox/war_elephant_lod0.obj
  ArtSource/greybox_asset_manifest.json

Usage:
  python3 ArtSource/blender_scripts/generate_greybox_kit.py
"""

from __future__ import annotations

import json
import math
from pathlib import Path
from typing import Callable


Vec3 = tuple[float, float, float]
Vec2 = tuple[float, float]


def _sub(a: Vec3, b: Vec3) -> Vec3:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _cross(a: Vec3, b: Vec3) -> Vec3:
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def _normalize(v: Vec3) -> Vec3:
    length = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    if length < 1e-9:
        return (0.0, 1.0, 0.0)
    return (v[0] / length, v[1] / length, v[2] / length)


def _rotate_x(p: Vec3, angle_rad: float) -> Vec3:
    c, s = math.cos(angle_rad), math.sin(angle_rad)
    return (p[0], p[1] * c - p[2] * s, p[1] * s + p[2] * c)


def _rotate_z(p: Vec3, angle_rad: float) -> Vec3:
    c, s = math.cos(angle_rad), math.sin(angle_rad)
    return (p[0] * c - p[1] * s, p[0] * s + p[1] * c, p[2])


class MeshBuilder:
    """Minimal manifold triangulated Wavefront .obj builder (Y-up, CCW outward winding)."""

    def __init__(self, name: str) -> None:
        self.name = name
        self.vertices: list[Vec3] = []
        self.uvs: list[Vec2] = []
        self.normals: list[Vec3] = []
        self.faces: list[tuple[tuple[int, int, int], tuple[int, int, int], tuple[int, int, int]]] = []

    def _add_tri(self, p0: Vec3, p1: Vec3, p2: Vec3, uv0: Vec2, uv1: Vec2, uv2: Vec2) -> None:
        n = _normalize(_cross(_sub(p1, p0), _sub(p2, p0)))
        ni = len(self.normals) + 1
        self.normals.append(n)

        vi0 = len(self.vertices) + 1
        self.vertices.extend([p0, p1, p2])
        ti0 = len(self.uvs) + 1
        self.uvs.extend([uv0, uv1, uv2])

        self.faces.append(((vi0, ti0, ni), (vi0 + 1, ti0 + 1, ni), (vi0 + 2, ti0 + 2, ni)))

    def add_quad(self, p0: Vec3, p1: Vec3, p2: Vec3, p3: Vec3) -> None:
        # CCW quad split into two triangles
        self._add_tri(p0, p1, p2, (0.0, 0.0), (1.0, 0.0), (1.0, 1.0))
        self._add_tri(p0, p2, p3, (0.0, 0.0), (1.0, 1.0), (0.0, 1.0))

    def add_box(
        self,
        size: Vec3,
        center: Vec3,
        xform: Callable[[Vec3], Vec3] | None = None,
    ) -> None:
        hx, hy, hz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5
        cx, cy, cz = center

        def pt(x: float, y: float, z: float) -> Vec3:
            p = (x, y, z)
            if xform is not None:
                p = xform(p)
            return (p[0] + cx, p[1] + cy, p[2] + cz)

        v000 = pt(-hx, -hy, -hz)
        v100 = pt(hx, -hy, -hz)
        v110 = pt(hx, hy, -hz)
        v010 = pt(-hx, hy, -hz)
        v001 = pt(-hx, -hy, hz)
        v101 = pt(hx, -hy, hz)
        v111 = pt(hx, hy, hz)
        v011 = pt(-hx, hy, hz)

        # Outward CCW faces
        self.add_quad(v001, v101, v111, v011)  # +Z front
        self.add_quad(v100, v000, v010, v110)  # -Z back
        self.add_quad(v101, v100, v110, v111)  # +X right
        self.add_quad(v000, v001, v011, v010)  # -X left
        self.add_quad(v011, v111, v110, v010)  # +Y top
        self.add_quad(v000, v100, v101, v001)  # -Y bottom

    def add_frustum(
        self,
        r_bottom: float,
        r_top: float,
        height: float,
        segments: int,
        base_center: Vec3,
        xform: Callable[[Vec3], Vec3] | None = None,
    ) -> None:
        cx, cy, cz = base_center

        def pt(x: float, y: float, z: float) -> Vec3:
            p = (x, y, z)
            if xform is not None:
                p = xform(p)
            return (p[0] + cx, p[1] + cy, p[2] + cz)

        bot_ring: list[Vec3] = []
        top_ring: list[Vec3] = []
        for i in range(segments):
            ang = (2.0 * math.pi * i) / segments
            ca, sa = math.cos(ang), math.sin(ang)
            bot_ring.append(pt(r_bottom * ca, 0.0, r_bottom * sa))
            top_ring.append(pt(r_top * ca, height, r_top * sa))

        bot_c = pt(0.0, 0.0, 0.0)
        top_c = pt(0.0, height, 0.0)

        for i in range(segments):
            ni = (i + 1) % segments
            # Side quad (outward CCW)
            self.add_quad(bot_ring[i], bot_ring[ni], top_ring[ni], top_ring[i])
            # Top cap (+Y)
            self._add_tri(top_c, top_ring[ni], top_ring[i], (0.5, 0.5), (1.0, 0.5), (0.5, 1.0))
            # Bottom cap (-Y)
            self._add_tri(bot_c, bot_ring[i], bot_ring[ni], (0.5, 0.5), (1.0, 0.5), (0.5, 1.0))

    def write_obj(self, out_path: Path) -> int:
        out_path.parent.mkdir(parents=True, exist_ok=True)
        lines = [
            f"# DHARANI: Monsoon & Steel — Greybox Blockout ({self.name})",
            "# Units: 1 unit = 1 meter, Y-up, triangulated manifold solids",
            f"o {self.name}",
        ]
        for vx, vy, vz in self.vertices:
            lines.append(f"v {vx:.4f} {vy:.4f} {vz:.4f}")
        for u, v in self.uvs:
            lines.append(f"vt {u:.4f} {v:.4f}")
        for nx, ny, nz in self.normals:
            lines.append(f"vn {nx:.4f} {ny:.4f} {nz:.4f}")
        for (a, b, c) in self.faces:
            lines.append(f"f {a[0]}/{a[1]}/{a[2]} {b[0]}/{b[1]}/{b[2]} {c[0]}/{c[1]}/{c[2]}")
        out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        return len(self.faces)


def count_obj_triangles(obj_path: Path) -> int:
    tris = 0
    for line in obj_path.read_text(encoding="utf-8").splitlines():
        if line.startswith("f "):
            verts = line.split()[1:]
            tris += max(len(verts) - 2, 0)
    return tris


def build_baoli_stepwell() -> MeshBuilder:
    """Stepped inverted pyramid basin (12m x 12m outer rim, 4m deep)."""
    m = MeshBuilder("baoli_stepwell_lod0")
    tiers = 4
    outer = 12.0
    step_h = 1.0
    wall_t = 0.85

    for i in range(tiers):
        span = outer - i * 1.8
        half = span * 0.5
        cy = -(i * step_h + step_h * 0.5)
        # 4 stepped perimeter walls forming the inverted pyramid
        m.add_box((span, step_h, wall_t), (0.0, cy, half - wall_t * 0.5))
        m.add_box((span, step_h, wall_t), (0.0, cy, -(half - wall_t * 0.5)))
        m.add_box((wall_t, step_h, span - wall_t * 2.0), (half - wall_t * 0.5, cy, 0.0))
        m.add_box((wall_t, step_h, span - wall_t * 2.0), (-(half - wall_t * 0.5), cy, 0.0))

    # Central basin floor slab
    m.add_box((outer - 5.2, 0.4, outer - 5.2), (0.0, -tiers * step_h - 0.2, 0.0))

    # 4 corner sandstone plinth bollards for 40m silhouette readability
    corner = outer * 0.5 - 0.45
    for sx in (-1.0, 1.0):
        for sz in (-1.0, 1.0):
            m.add_box((0.9, 1.1, 0.9), (sx * corner, 0.55, sz * corner))

    # Two opposing access staircases descending into the basin
    for sign in (-1.0, 1.0):
        for s in range(3):
            m.add_box((1.6, 0.35, 0.75), (0.0, -0.55 - s * 0.85, sign * (outer * 0.5 - 1.2 - s * 0.85)))

    return m


def build_durga_bastion() -> MeshBuilder:
    """Battered Sahyadri hill-fort bastion tower + parapet cornice + crenellated merlons."""
    m = MeshBuilder("durga_bastion_lod0")

    # Battered octagonal base frustum
    m.add_frustum(r_bottom=3.1, r_top=2.45, height=3.2, segments=8, base_center=(0.0, 0.0, 0.0))
    # Upper bastion drum
    m.add_frustum(r_bottom=2.45, r_top=2.25, height=3.0, segments=8, base_center=(0.0, 3.2, 0.0))
    # Overhanging stone cornice collar
    m.add_frustum(r_bottom=2.35, r_top=2.60, height=0.55, segments=8, base_center=(0.0, 6.2, 0.0))

    # 8 parapet merlons spaced around the rim (min 0.55m width for 40m zoom rule)
    merlon_r = 2.30
    for i in range(8):
        ang = (2.0 * math.pi * i) / 8.0
        mx = merlon_r * math.cos(ang)
        mz = merlon_r * math.sin(ang)
        m.add_box((0.72, 0.95, 0.45), (mx, 7.22, mz), xform=lambda p, a=ang: _rotate_z(_rotate_x(p, 0.0), 0.0))

    # Two flanking curtain wall stubs snapping to 4m modular grid
    m.add_box((3.2, 5.2, 1.5), (3.4, 2.6, 0.0))
    m.add_box((3.2, 5.2, 1.5), (-3.4, 2.6, 0.0))

    return m


def build_kunta_pikeman() -> MeshBuilder:
    """Heroic 1:5.8 silhouette soldier with round buckler and 3.4m tilted bamboo pike."""
    m = MeshBuilder("kunta_pikeman_lod0")

    # Boots / Legs
    m.add_box((0.20, 0.85, 0.22), (-0.15, 0.425, 0.0))
    m.add_box((0.20, 0.85, 0.22), (0.15, 0.425, 0.0))
    # Torso & broad shoulders (1.18x heroic rule)
    m.add_box((0.56, 0.68, 0.30), (0.0, 1.19, 0.0))
    # Arms
    m.add_box((0.18, 0.58, 0.18), (-0.39, 1.16, 0.05))
    m.add_box((0.18, 0.58, 0.18), (0.39, 1.22, 0.14))
    # Head + enlarged turban/helmet crest (1.22x rule)
    m.add_frustum(r_bottom=0.17, r_top=0.15, height=0.28, segments=6, base_center=(0.0, 1.55, 0.0))
    m.add_frustum(r_bottom=0.22, r_top=0.12, height=0.22, segments=6, base_center=(0.0, 1.80, 0.0))
    # Round buckler shield (0.65m diameter)
    m.add_frustum(
        r_bottom=0.33,
        r_top=0.31,
        height=0.08,
        segments=8,
        base_center=(-0.50, 1.14, 0.22),
        xform=lambda p: _rotate_x(p, math.pi * 0.5),
    )
    # 3.4m bamboo Kunta pike tilted forward 18 degrees
    tilt = math.radians(18.0)
    m.add_frustum(
        r_bottom=0.06,
        r_top=0.05,
        height=3.4,
        segments=6,
        base_center=(0.42, 0.12, 0.18),
        xform=lambda p: _rotate_x(p, tilt),
    )
    # Exaggerated wide spearhead (1.35x width rule)
    m.add_frustum(
        r_bottom=0.11,
        r_top=0.01,
        height=0.45,
        segments=4,
        base_center=(0.42, 0.12 + 3.35 * math.cos(tilt), 0.18 + 3.35 * math.sin(tilt)),
        xform=lambda p: _rotate_x(p, tilt),
    )

    return m


def build_war_elephant() -> MeshBuilder:
    """Monumental war elephant blockout with flared ears, tusks, trunk, and howdah turret."""
    m = MeshBuilder("war_elephant_lod0")

    # Massive barrel body
    m.add_box((1.90, 1.65, 3.20), (0.0, 2.15, 0.0))
    # Armored chest / saddle blanket skirt
    m.add_box((2.12, 0.90, 2.10), (0.0, 1.65, 0.05))
    # 4 sturdy pillar legs
    for sx in (-0.62, 0.62):
        for sz in (-1.05, 1.05):
            m.add_frustum(r_bottom=0.34, r_top=0.30, height=1.50, segments=6, base_center=(sx, 0.0, sz))

    # Head & neck
    m.add_box((1.35, 1.25, 1.15), (0.0, 2.55, 1.90))
    # Flared ears (wide RTS silhouette cue)
    m.add_box((0.18, 1.15, 0.85), (-0.85, 2.55, 1.65))
    m.add_box((0.18, 1.15, 0.85), (0.85, 2.55, 1.65))
    # Tapered trunk hanging downward
    m.add_frustum(
        r_bottom=0.22,
        r_top=0.14,
        height=1.45,
        segments=6,
        base_center=(0.0, 2.05, 2.45),
        xform=lambda p: _rotate_x(p, math.radians(162.0)),
    )
    # Pair of gilded curved tusks
    for sx in (-0.42, 0.42):
        m.add_frustum(
            r_bottom=0.10,
            r_top=0.03,
            height=1.15,
            segments=6,
            base_center=(sx, 2.18, 2.38),
            xform=lambda p: _rotate_x(p, math.radians(68.0)),
        )

    # Boxy wooden/bronze howdah turret on the back
    m.add_box((1.65, 0.72, 1.85), (0.0, 3.30, -0.05))
    # 4 howdah corner canopy posts
    for sx in (-0.70, 0.70):
        for sz in (-0.80, 0.80):
            m.add_box((0.14, 1.05, 0.14), (sx, 4.18, sz - 0.05))
    # Howdah canopy roof
    m.add_box((1.80, 0.20, 2.00), (0.0, 4.78, -0.05))
    # Tail
    m.add_box((0.12, 0.95, 0.12), (0.0, 1.72, -1.68))

    return m


def main() -> int:
    repo_root = Path("/home/antigravity/dharani-game")
    out_dir = repo_root / "GodotProject" / "assets" / "greybox"
    manifest_path = repo_root / "ArtSource" / "greybox_asset_manifest.json"

    specs = [
        {
            "builder": build_baoli_stepwell,
            "filename": "baoli_stepwell_lod0.obj",
            "category": "building_modular",
            "bones": 0,
            "vat_baked": False,
            "max_texture_size": 512,
            "texture_count": 2,
            "material_count": 1,
        },
        {
            "builder": build_durga_bastion,
            "filename": "durga_bastion_lod0.obj",
            "category": "building_modular",
            "bones": 0,
            "vat_baked": False,
            "max_texture_size": 512,
            "texture_count": 2,
            "material_count": 1,
        },
        {
            "builder": build_kunta_pikeman,
            "filename": "kunta_pikeman_lod0.obj",
            "category": "infantry",
            "bones": 14,
            "vat_baked": True,
            "max_texture_size": 256,
            "texture_count": 2,
            "material_count": 1,
        },
        {
            "builder": build_war_elephant,
            "filename": "war_elephant_lod0.obj",
            "category": "cavalry_elephant",
            "bones": 24,
            "vat_baked": False,
            "max_texture_size": 512,
            "texture_count": 2,
            "material_count": 1,
        },
    ]

    assets_manifest = []
    for spec in specs:
        mesh = spec["builder"]()
        obj_path = out_dir / spec["filename"]
        written_tris = mesh.write_obj(obj_path)
        parsed_tris = count_obj_triangles(obj_path)
        assert written_tris == parsed_tris, f"Triangle mismatch in {spec['filename']}: {written_tris} vs {parsed_tris}"

        assets_manifest.append({
            "name": mesh.name,
            "file": str(obj_path.relative_to(repo_root)),
            "category": spec["category"],
            "triangles": parsed_tris,
            "bones": spec["bones"],
            "vat_baked": spec["vat_baked"],
            "max_texture_size": spec["max_texture_size"],
            "texture_count": spec["texture_count"],
            "material_count": spec["material_count"],
            "tier_target": ["phone_low", "phone_mid", "phone_high", "desktop_low", "desktop_mid", "desktop_high"],
        })
        print(f"WROTE {obj_path} — triangles={parsed_tris} vertices={len(mesh.vertices)}")

    manifest = {
        "schema": "dharani.greybox_manifest.v1",
        "units": "1u=1m, Y-up, triangulated manifold .obj",
        "assets": assets_manifest,
    }
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"WROTE {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
