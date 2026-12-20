"""World Family Fighters - Arena 'World Family Bar' (Blender -> GLB).

Neon bar arena: reflective dance floor, rainbow ring, neon logo
'THE WORLD FAMILY' with rainbow arc, crowd silhouettes on risers,
disco ball with light beams, bar counter + bottle shelves, DJ booth,
tables/stools/speakers outside the fight area (|x| < 3.2 m stays clear).
Fight axis = X, back wall = +Y, camera side = -Y (open, no front wall).
Procedural only, no copied assets. Output: export/arena.glb + arena.blend
+ arena_preview.png. Run:
    blender --background --factory-startup --python blender/build_arena.py
"""

from __future__ import annotations

import json
import math
import os
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import bpy
from mathutils import Vector

from build_fighters import (box, capsule, deselect, ellipsoid, finish, lathe,
                            mat, mat_emit, merge, shell_sphere, srgb, torus,
                            triangle_count, tube)

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(os.environ.get("ARENA_OUT", ROOT / "export"))
random.seed(4711)

RAINBOW = ["e23b3b", "f07f13", "f5c518", "3fae4a", "2e7fd9", "5b4bc4", "a04fc4"]


def text_mesh(body, center, size, material, rot=(math.radians(90), 0, 0),
              extrude=0.025):
    bpy.ops.object.text_add(location=center, rotation=rot)
    obj = bpy.context.object
    obj.data.body = body
    obj.data.align_x = "CENTER"
    obj.data.align_y = "CENTER"
    obj.data.size = size
    obj.data.extrude = extrude
    obj.data.bevel_depth = 0.004
    deselect()
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.convert(target="MESH")
    obj = bpy.context.object
    return finish(obj, material, smooth=False)


def crowd_person(x, y, z, shirt, skin, hair, arms_up, scale=1.0):
    """Silhouette spectator: torso, head+hair, arms. Feet at z."""
    parts = []
    hip = z + 0.82 * scale
    shoulder = z + 1.34 * scale
    parts.append(lathe(
        [(0.17 * scale, 0.12 * scale, hip - 0.18 * scale),
         (0.19 * scale, 0.13 * scale, hip + 0.10 * scale),
         (0.20 * scale, 0.13 * scale, shoulder - 0.06 * scale),
         (0.13 * scale, 0.10 * scale, shoulder + 0.05 * scale)],
        mat("CrowdShirt_" + shirt, shirt, 0.95), seg=12,
        matrix=__import__("mathutils").Matrix.Translation((x, y, 0))))
    # legs (mostly hidden behind barrier/riser)
    for s in (1, -1):
        parts.append(tube((x + s * 0.09 * scale, y, hip - 0.10 * scale),
                          (x + s * 0.10 * scale, y, z + 0.04),
                          0.065 * scale, 0.05 * scale,
                          mat("CrowdJeans", "2c3444", 0.95), seg=8))
    head_c = (x, y, shoulder + 0.24 * scale)
    parts.append(ellipsoid(head_c, (0.095 * scale, 0.105 * scale, 0.125 * scale),
                           mat("CrowdSkin_" + skin, skin, 0.8), seg=12, rings=9))
    parts.append(shell_sphere(
        (x, y + 0.016, shoulder + 0.275 * scale),
        (0.102 * scale, 0.112 * scale, 0.115 * scale),
        mat("CrowdHair_" + hair, hair, 0.95),
        lambda v: v.y < -0.02 and v.z < 0.01, seg=12, rings=8))
    for s in (1, -1):
        sh = (x + s * 0.20 * scale, y, shoulder)
        if arms_up:
            el = (x + s * 0.34 * scale, y - 0.04, shoulder + 0.30 * scale)
            ha = (x + s * 0.40 * scale, y - 0.06, shoulder + 0.62 * scale)
        else:
            el = (x + s * 0.27 * scale, y - 0.05, shoulder - 0.30 * scale)
            ha = (x + s * 0.20 * scale, y - 0.16, shoulder - 0.34 * scale)
        parts.extend(capsule(sh, el, 0.05 * scale,
                             mat("CrowdShirt_" + shirt, shirt, 0.95), seg=8))
        parts.extend(capsule(el, ha, 0.042 * scale,
                             mat("CrowdSkin_" + skin, skin, 0.8), seg=8))
    return parts


def build_arena():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    objects = []

    dark_wall = mat("WallDark", "23202e", 0.92)
    wall_panel = mat("WallPanel", "2e2a3e", 0.9)
    wood = mat("WoodDark", "4a3220", 0.8)
    wood_light = mat("WoodLight", "7a5636", 0.75)
    black = mat("BlackMatte", "141419", 0.85)
    chrome = mat("Chrome", "b8bcc4", 0.25, 0.9)

    # ---- floor: reflective dance tiles + ring platform --------------------
    parts = [box((0, 0, -0.06), (15.4, 10.4, 0.12),
                 mat("FloorBase", "101016", 0.3, 0.4))]
    tile_a = mat("DanceTileA", "26263a", 0.16, 0.65)
    tile_b = mat("DanceTileB", "32304a", 0.16, 0.65)
    for ix in range(-7, 8):
        for iy in range(-5, 6):
            parts.append(box((ix * 1.0, iy * 0.92, 0.006), (0.97, 0.89, 0.012),
                             tile_a if (ix + iy) % 2 == 0 else tile_b))
    objects.append(merge(parts, "floor", (0, 0, 0)))

    parts = []
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=3.05, depth=0.12,
                                        location=(0, 0, 0.06))
    platform = finish(bpy.context.object, mat("RingPlatform", "232336", 0.18, 0.7))
    parts.append(platform)
    parts.append(torus((0, 0, 0.125), 3.02, 0.028,
                       mat_emit("NeonCyan", "19d3da", 3.0), major_seg=48, minor_seg=8))
    for i, col in enumerate(RAINBOW):  # rainbow rings on the platform
        parts.append(torus((0, 0, 0.122), 2.78 - i * 0.085, 0.032,
                           mat_emit("Rainbow_" + col, col, 1.6),
                           major_seg=48, minor_seg=6))
    # centre star medallion
    parts.append(torus((0, 0, 0.124), 0.42, 0.03,
                       mat_emit("NeonGold", "f5c518", 2.2), major_seg=32, minor_seg=6))
    objects.append(merge(parts, "ring", (0, 0, 0)))

    # ---- walls -------------------------------------------------------------
    parts = [box((0, 5.05, 2.5), (15.4, 0.3, 5.0), dark_wall),
             box((-7.55, 0, 2.5), (0.3, 10.4, 5.0), dark_wall),
             box((7.55, 0, 2.5), (0.3, 10.4, 5.0), dark_wall),
             box((0, 4.88, 0.55), (15.4, 0.06, 1.1), wood),          # wainscot
             box((-7.38, 0, 0.55), (0.06, 10.4, 1.1), wood),
             box((7.38, 0, 0.55), (0.06, 10.4, 1.1), wood)]
    for x in range(-6, 7, 2):  # back-wall panels
        parts.append(box((x, 4.89, 3.1), (1.7, 0.05, 2.6), wall_panel))
    # neon strips
    parts.append(box((0, 4.86, 4.72), (15.0, 0.05, 0.07),
                     mat_emit("NeonMagenta", "e83e9b", 3.0)))
    parts.append(box((0, 4.86, 1.18), (15.0, 0.05, 0.05),
                     mat_emit("NeonCyan2", "19d3da", 2.6)))
    for s in (1, -1):
        parts.append(box((s * 7.36, 0, 4.72), (0.05, 10.0, 0.07),
                         mat_emit("NeonMagenta", "e83e9b", 3.0)))
        parts.append(box((s * 7.36, 0, 1.18), (0.05, 10.0, 0.05),
                         mat_emit("NeonCyan2", "19d3da", 2.6)))
    # ceiling beams (no closed ceiling: camera/light stay free)
    for y in (-3.6, -1.2, 1.2, 3.6):
        parts.append(box((0, y, 4.95), (15.4, 0.22, 0.18), black))
    objects.append(merge(parts, "walls", (0, 0, 0)))

    # ---- neon logo + rainbow arc on back wall ------------------------------
    parts = [text_mesh("THE WORLD FAMILY", (0, 4.78, 3.32), 0.60,
                       mat_emit("NeonLogo", "ffd7ea", 3.2)),
             text_mesh("BAR  ·  FISTERRA", (0, 4.80, 2.80), 0.30,
                       mat_emit("NeonLogoSub", "19d3da", 2.8)),
             text_mesh("WORLD FAMILY FIGHTERS", (0, 3.34, 0.58), 0.30,
                       mat_emit("NeonLogoFight", "f5c518", 2.6))]
    for i, col in enumerate(RAINBOW):  # rainbow arc above the logo
        r = 2.55 - i * 0.11
        steps = 26
        for j in range(steps):
            a0 = math.pi * j / steps
            a1 = math.pi * (j + 1) / steps
            p0 = (r * math.cos(a0), 4.82, 3.40 + r * 0.40 * math.sin(a0))
            p1 = (r * math.cos(a1), 4.82, 3.40 + r * 0.40 * math.sin(a1))
            parts.append(tube(p0, p1, 0.038, 0.038,
                              mat_emit("RainbowArc_" + col, col, 2.4), seg=6))
    objects.append(merge(parts, "neon_logo", (0, 0, 0)))

    # ---- crowd on risers (back) + barrier ----------------------------------
    parts = [box((0, 4.05, 0.16), (13.6, 0.9, 0.32), black),
             box((0, 4.62, 0.42), (13.6, 0.8, 0.84), black),
             box((0, 3.42, 0.52), (13.6, 0.07, 1.04),
                 mat("Barrier", "2a2a38", 0.5, 0.5)),
             box((0, 3.42, 1.06), (13.6, 0.09, 0.05), chrome)]
    objects.append(merge(parts, "risers", (0, 0, 0)))

    shirts = ["3a3f5c", "5c2e3e", "2e4a3a", "54452a", "333333", "6e2434",
              "24404f", "4a3a5c", "7a4a2e", "2e5a5c"]
    skins = ["d9a37e", "c98d5f", "e8b894", "a8703f"]
    hairs = ["241a12", "4a3421", "c9a24a", "6b5a48", "14100c"]
    parts = []
    for row, (y, z) in enumerate(((4.02, 0.32), (4.60, 0.84))):
        for i in range(15):
            x = -6.3 + i * 0.9 + random.uniform(-0.08, 0.08)
            parts.extend(crowd_person(
                x, y + random.uniform(-0.05, 0.05), z,
                random.choice(shirts), random.choice(skins),
                random.choice(hairs), arms_up=random.random() < 0.45,
                scale=random.uniform(0.92, 1.05)))
    # side crowd standing behind tables
    for s in (1, -1):
        for i in range(5):
            parts.extend(crowd_person(
                s * 6.55, -2.6 + i * 1.15, 0.0,
                random.choice(shirts), random.choice(skins),
                random.choice(hairs), arms_up=random.random() < 0.4,
                scale=random.uniform(0.92, 1.03)))
    objects.append(merge(parts, "crowd", (0, 0, 0)))

    # ---- bar counter + bottle shelves (right wall) --------------------------
    parts = [box((6.55, 1.6, 0.55), (1.1, 4.6, 1.1), wood),
             box((6.48, 1.6, 1.13), (1.3, 4.8, 0.07), wood_light),
             box((6.02, 1.6, 0.25), (0.06, 4.6, 0.05), chrome)]
    bottle_cols = ["3fae4a", "e8b400", "b02a20", "2e7fd9", "e83e9b", "19d3da"]
    for shelf in range(3):
        z = 1.75 + shelf * 0.62
        parts.append(box((7.28, 1.6, z - 0.04), (0.34, 4.4, 0.05), wood))
        for i in range(13):
            y = -0.35 + i * 0.33 + random.uniform(-0.03, 0.03)
            col = random.choice(bottle_cols)
            bm = mat_emit("Bottle_" + col, col, 0.55, rough=0.25)
            parts.append(tube((7.28, y, z), (7.28, y, z + 0.30),
                              0.045, 0.045, bm, seg=8))
            parts.append(tube((7.28, y, z + 0.30), (7.28, y, z + 0.42),
                              0.045, 0.016, bm, seg=8))
    # beer taps
    for i in range(3):
        y = 0.6 + i * 0.8
        parts.append(tube((6.75, y, 1.16), (6.75, y, 1.48), 0.028, 0.028, chrome, seg=8))
        parts.append(tube((6.75, y, 1.48), (6.55, y, 1.48), 0.022, 0.022, chrome, seg=8))
        parts.append(box((6.75, y, 1.56), (0.05, 0.05, 0.14),
                         mat("TapHandle", "b02a20", 0.6)))
    objects.append(merge(parts, "bar", (0, 0, 0)))

    # ---- DJ booth (left) + speakers -----------------------------------------
    parts = [box((-6.5, 2.4, 0.55), (1.5, 2.2, 1.1), black),
             box((-6.5, 2.4, 1.13), (1.6, 2.3, 0.06), mat("DJTop", "23232e", 0.4, 0.4)),
             text_mesh("DJ", (-5.72, 2.4, 0.72), 0.5,
                       mat_emit("NeonDJ", "e83e9b", 2.6),
                       rot=(math.radians(90), 0, math.radians(90)))]
    for s in (1, -1):  # turntables
        bpy.ops.mesh.primitive_cylinder_add(
            vertices=24, radius=0.26, depth=0.05,
            location=(-6.5, 2.4 + s * 0.55, 1.19))
        parts.append(finish(bpy.context.object, mat("Vinyl", "0c0c10", 0.35, 0.3)))
        parts.append(torus((-6.5, 2.4 + s * 0.55, 1.22), 0.09, 0.012,
                           mat_emit("VinylLabel", "f5c518", 1.2),
                           major_seg=20, minor_seg=5))
    for sx, sy in ((-6.9, 4.3), (6.9, 4.3), (-6.9, -3.9), (6.9, -3.9)):
        parts.append(box((sx, sy, 0.85), (0.62, 0.62, 1.7), black))
        for z, r in ((1.32, 0.20), (0.82, 0.24), (0.38, 0.16)):
            parts.append(torus((sx, sy - 0.32, z), r, 0.035,
                               mat("SpeakerCone", "2e2e38", 0.7),
                               rot=(math.radians(90), 0, 0),
                               major_seg=20, minor_seg=6))
    objects.append(merge(parts, "dj_speakers", (0, 0, 0)))

    # ---- tables + stools (sides, outside fight area) ------------------------
    parts = []
    for sx, sy in ((-4.9, -2.4), (-4.9, 0.4), (4.9, -2.6), (-4.9, 2.9), (4.9, 3.0)):
        bpy.ops.mesh.primitive_cylinder_add(vertices=20, radius=0.46, depth=0.05,
                                            location=(sx, sy, 1.02))
        parts.append(finish(bpy.context.object, wood_light))
        parts.append(tube((sx, sy, 0.06), (sx, sy, 1.0), 0.045, 0.045, chrome, seg=8))
        bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=0.30, depth=0.05,
                                            location=(sx, sy, 0.03))
        parts.append(finish(bpy.context.object, black))
        for a in (0.4, 2.5, 4.4):
            hx, hy = sx + 0.72 * math.cos(a), sy + 0.72 * math.sin(a)
            if abs(hx) < 3.5:
                continue
            bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=0.19, depth=0.07,
                                                location=(hx, hy, 0.74))
            parts.append(finish(bpy.context.object,
                                mat("StoolSeat", "6e2434", 0.75)))
            parts.append(tube((hx, hy, 0.05), (hx, hy, 0.71), 0.035, 0.035,
                              chrome, seg=8))
        # glasses on the table
        for gx, gy in ((0.15, 0.1), (-0.18, -0.08)):
            parts.append(tube((sx + gx, sy + gy, 1.05), (sx + gx, sy + gy, 1.19),
                              0.035, 0.042,
                              mat_emit("BeerGlass", "e8a820", 0.35, rough=0.2), seg=8))
    objects.append(merge(parts, "tables", (0, 0, 0)))

    # ---- posters -------------------------------------------------------------
    parts = []
    poster_data = [(-7.36, -1.4, "KARAOKE", "e83e9b", 90),
                   (-7.36, 0.9, "BINGO", "19d3da", 90),
                   (7.36, -2.2, "FINISTERRE", "f5c518", -90)]
    for x, y, label, col, yaw in poster_data:
        parts.append(box((x, y, 2.7), (0.04, 1.15, 1.55),
                         mat("Poster_" + label, "1c1c28", 0.85)))
        parts.append(text_mesh(label, (x - math.copysign(0.045, x), y, 2.7), 0.30,
                               mat_emit("PosterText_" + label, col, 1.8),
                               rot=(math.radians(90), 0, math.radians(yaw))))
    objects.append(merge(parts, "posters", (0, 0, 0)))

    # ---- disco ball + beams + string lights ---------------------------------
    parts = [tube((0, 0.4, 4.95), (0, 0.4, 4.48), 0.012, 0.012, black, seg=6)]
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=3, radius=0.34,
                                          location=(0, 0.4, 4.12))
    disco = bpy.context.object
    for poly in disco.data.polygons:
        poly.use_smooth = False
    parts.append(finish(disco, mat("DiscoBall", "d8dce6", 0.12, 0.95), smooth=False))
    beam_cols = ["e83e9b", "19d3da", "f5c518", "3fae4a"]
    for i, col in enumerate(beam_cols):
        a = i * math.pi / 2 + 0.5
        target = (1.7 * math.cos(a), 0.4 + 1.7 * math.sin(a), 0.15)
        bm = bpy.data.materials.new("Beam_" + col)
        bm.use_nodes = True
        bsdf = bm.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = srgb(col)
        bsdf.inputs["Alpha"].default_value = 0.07
        if "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = srgb(col)
            bsdf.inputs["Emission Strength"].default_value = 1.4
        bm.surface_render_method = "DITHERED" if hasattr(bm, "surface_render_method") else bm.blend_method
        parts.append(tube((0, 0.4, 4.05), target, 0.035, 0.30, bm, seg=12))
    # string lights along back wall
    for i in range(25):
        x = -6.9 + i * 0.575
        z = 4.38 - 0.16 * abs(math.sin(i * 0.9))
        col = RAINBOW[i % len(RAINBOW)]
        parts.append(ellipsoid((x, 4.78, z), (0.035, 0.035, 0.05),
                               mat_emit("Bulb_" + col, col, 2.6), seg=8, rings=6))
    objects.append(merge(parts, "disco", (0, 0, 0)))

    # ---- export --------------------------------------------------------------
    OUT.mkdir(parents=True, exist_ok=True)
    tris = triangle_count(objects)
    deselect()
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    filepath = OUT / "arena.glb"
    bpy.ops.export_scene.gltf(filepath=str(filepath), export_format="GLB",
                              use_selection=True, export_apply=True,
                              export_yup=True, export_extras=True,
                              export_animations=False)
    print(f"EXPORTED {filepath} triangles={tris} objects={len(objects)}")

    # preview render from the game camera side
    try:
        scene.render.engine = "CYCLES"  # Workbench/Eevee crash headless via SSH
        scene.cycles.samples = 16
        scene.cycles.device = "CPU"
        scene.cycles.use_denoising = False
        scene.render.resolution_x = 960
        scene.render.resolution_y = 540
        world = bpy.data.worlds.new("ArenaWorld")
        world.use_nodes = True
        world.node_tree.nodes["Background"].inputs[0].default_value = (0.03, 0.03, 0.06, 1)
        scene.world = world
        cam_data = bpy.data.cameras.new("ArenaCam")
        cam = bpy.data.objects.new("ArenaCam", cam_data)
        scene.collection.objects.link(cam)
        cam.location = (0, -10.5, 3.1)
        direction = Vector((0, 1.2, 1.5)) - Vector(cam.location)
        cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
        scene.camera = cam
        sun_data = bpy.data.lights.new("ArenaSun", "SUN")
        sun_data.energy = 2.2
        sun = bpy.data.objects.new("ArenaSun", sun_data)
        scene.collection.objects.link(sun)
        sun.rotation_euler = (math.radians(55), 0, math.radians(180))
        scene.render.filepath = str(OUT / "arena_preview.png")
        bpy.ops.render.render(write_still=True)
        print(f"RENDERED {scene.render.filepath}")
        bpy.data.objects.remove(cam, do_unlink=True)
    except Exception as exc:
        print(f"WARNING arena preview failed: {exc}")

    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "arena.blend"))
    info = {"file": "arena.glb", "triangles": tris,
            "objects": [o.name for o in objects],
            "fight_area_clear_m": "|x| < 3.2, ring platform radius 3.05, top z=0.12",
            "orientation": "Blender: fight axis X, back wall +Y, camera -Y; "
                           "GLB Y-up"}
    (OUT / "arena_manifest.json").write_text(
        json.dumps(info, indent=2) + "\n", encoding="utf-8")
    print("DONE arena")
    return info


if __name__ == "__main__":
    build_arena()
