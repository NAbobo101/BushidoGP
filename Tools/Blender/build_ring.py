"""Ringue de 5 cordas (pecas fixas) para o BUSHIDO GP, gerado por script no Blender.

Uso (sem interface):
  "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b -P F:/BushidoGP/Tools/Blender/build_ring.py
Saida: F:/BushidoGP/Art/Ring/SM_Ring_*.fbx (+ ring.blend para conferir)
Depois, na UE (editor fechado): UnrealEditor.exe <uproject> -ExecutePythonScript="F:/BushidoGP/Tools/Python/import_ring.py"

Medidas (era de ouro japonesa): tablado 7x7 m por fora, area entre cordas 6x6 m, avental 50 cm,
lona a 1,20 m do chao, cordas a 20/49/78/106/135 cm (as cordas sao o ator elastico ABushidoRingRopes, nao estao aqui),
postes nos cantos da area de luta, 150 cm acima da lona. Unidade: metro (a UE le 1 m = 100 cm).
Cada peca e um FBX separado com a origem num ponto util (poste e protetor: base, na lona).
"""
import math
import os

import bpy

OUT = "F:/BushidoGP/Art/Ring"
OUTER = 7.0          # tablado por fora
INNER_HALF = 3.0     # meia-largura entre as cordas
TOP = 1.20           # altura da lona
CANVAS = 0.03        # espessura da lona (acolchoada)
POST_H = 1.50        # poste acima da lona
POST_R = 0.065
ROPES = [0.20, 0.4875, 0.775, 1.0625, 1.35]


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def material(name, rgb):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1.0)
    return m


def finish(obj, mat, bevel=0.0, segments=3):
    obj.data.materials.append(mat)
    if bevel > 0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = segments
        mod.limit_method = "ANGLE"
    for p in obj.data.polygons:
        p.use_smooth = True
    return obj


def box(name, sx, sy, sz, loc):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    o = bpy.context.active_object
    o.name = name
    o.scale = (sx, sy, sz)
    bpy.ops.object.transform_apply(scale=True)
    return o


def cylinder(name, r, depth, loc, verts=24):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=depth, location=loc)
    o = bpy.context.active_object
    o.name = name
    return o


def join(objs, name):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    o = bpy.context.active_object
    o.name = name
    return o


def export(obj, name):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_NONE", object_types={"MESH"}, use_mesh_modifiers=True,
                             mesh_smooth_type="FACE", add_leaf_bones=False, bake_space_transform=True)


def build():
    os.makedirs(OUT, exist_ok=True)
    reset()
    m_apron = material("Apron", (0.05, 0.05, 0.06))
    m_canvas = material("Canvas", (0.92, 0.92, 0.9))
    m_steel = material("Steel", (0.35, 0.35, 0.37))
    m_pad = material("Pad", (0.8, 0.1, 0.1))
    m_step = material("Steps", (0.1, 0.1, 0.1))

    # Tablado (estrutura + saia), da base ao topo menos a lona; quinas suaves.
    platform = finish(box("SM_Ring_Platform", OUTER, OUTER, TOP - CANVAS, (0, 0, (TOP - CANVAS) / 2)), m_apron, bevel=0.03)
    # Lona acolchoada com borda arredondada (cai um pouco sobre o avental).
    canvas = finish(box("SM_Ring_Canvas", OUTER + 0.02, OUTER + 0.02, CANVAS, (0, 0, TOP - CANVAS / 2)), m_canvas, bevel=0.012)

    # Poste: cano de aco, sapata, tampa e 5 olhais (um por corda) virados para o centro (diagonal).
    parts = [cylinder("post", POST_R, POST_H, (0, 0, POST_H / 2)),
             cylinder("base", POST_R * 1.8, 0.03, (0, 0, 0.015)),
             cylinder("cap", POST_R * 1.15, 0.04, (0, 0, POST_H + 0.02))]
    for h in ROPES:
        bpy.ops.mesh.primitive_torus_add(major_radius=0.035, minor_radius=0.009, location=(-0.07, -0.07, h),
                                         rotation=(math.radians(90), 0, math.radians(45)))
        parts.append(bpy.context.active_object)
    post = finish(join(parts, "SM_Ring_Post"), m_steel)

    # Protetor de canto: espuma que cobre o poste na altura das cordas (origem na base, na lona).
    pad = finish(box("SM_Ring_CornerPad", 0.24, 0.24, 1.45, (0, 0, 0.1 + 1.45 / 2)), m_pad, bevel=0.04, segments=4)

    # Escada de canto (3 degraus), encostada ao tablado.
    steps = []
    for i in range(3):
        h = TOP * (i + 1) / 4
        steps.append(box(f"step{i}", 0.7, 0.35, h, (0, -0.35 * (2 - i) - 0.175, h / 2)))
    stairs = finish(join(steps, "SM_Ring_Steps"), m_step, bevel=0.01)

    for obj, name in ((platform, "SM_Ring_Platform"), (canvas, "SM_Ring_Canvas"), (post, "SM_Ring_Post"),
                      (pad, "SM_Ring_CornerPad"), (stairs, "SM_Ring_Steps")):
        export(obj, name)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "ring.blend"))
    print("[Bushido] ringue exportado em", OUT)


build()
