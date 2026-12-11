"""Variacoes de chute por estilo de luta, geradas por script no Blender a partir de chutes do Manny.

Cada variacao parte de um chute base (exportado por Tools/Python/export_for_blender.py) e remodela a trajetoria
do tornozelo da perna que chuta: escala a altura do arco ate a altura pedida no pico e, se pedido, avanca o
impacto. O joelho segue a direcao do joelho do chute original (preserva o "jeito" de cada arte marcial).
IK de duas articulacoes proprio (o do Blender falha no esqueleto da Unreal sem reorientacao).

Uso: "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b -P F:/BushidoGP/Tools/Blender/build_kicks.py
Saida: F:/BushidoGP/Art/Anims/<nome>.fbx. Depois: Tools/Python/import_anims.py (editor fechado).
Eixos no Blender: frente do lutador = -Y, cima = +Z, metros, 30 fps.
"""
import math
import os

import bpy
from mathutils import Matrix, Vector

SRC = "F:/BushidoGP/Art/Anims"
OUT = "F:/BushidoGP/Art/Anims"

# peak: altura do tornozelo (m, acima do tornozelo em repouso) no pico do chute; forward: avanco extra (m) no pico;
# aim: gira a trajetoria do pe em volta do quadril ate o impacto apontar para a frente (base com o corpo de lado,
# como o chute lateral do Motifect, que sem isso vai 1 m para o lado).
KICKS = [
    {"name": "kick_low_thai", "base": "roundhouse_kick_right_Anim", "peak": 0.40, "forward": 0.0,
     "style": "Muay Thai / holandes: chute baixo girando o quadril, canela na coxa"},
    {"name": "kick_head_round", "base": "roundhouse_kick_right_Anim", "peak": 1.50, "forward": 0.0,
     "style": "Kickboxing: chute alto circular na cabeca"},
    {"name": "kick_teep", "base": "front_kick_Anim", "peak": 0.90, "forward": 0.15,
     "style": "Muay Thai / karate: teep, chute frontal que empurra na barriga"},
    {"name": "kick_oblique", "base": "side_kick_right_Anim", "peak": 0.35, "forward": 0.10, "aim": True,
     "style": "Karate: chute lateral obliquo baixo, na coxa/joelho"},
]
RAMP = 5  # quadros de transicao entre o chute original e o remodelado


def smooth(a):
    a = max(0.0, min(1.0, a))
    return a * a * (3 - 2 * a)


def build(kick):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(SRC, kick["base"] + ".fbx"), automatic_bone_orientation=False)
    scene = bpy.context.scene
    scene.render.fps = 30
    arm = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        bpy.data.objects.remove(o, do_unlink=True)
    action = arm.animation_data.action
    first, last = int(action.frame_range[0]), int(action.frame_range[1])
    W = arm.matrix_world
    to_arm = W.inverted()

    # Amostra o chute original (mundo) antes de mexer.
    def world(name):
        return W @ arm.pose.bones[name].head
    samples = {}
    for f in range(first, last + 1):
        scene.frame_set(f)
        samples[f] = {s: (world(f"thigh_{s}"), world(f"calf_{s}"), world(f"foot_{s}")) for s in ("r", "l")}
    side = max(("r", "l"), key=lambda s: max(samples[f][s][2].z for f in samples))
    ground = min(samples[f][side][2].z for f in samples)
    lifted = [f for f in samples if samples[f][side][2].z > ground + 0.06]
    w0, w1 = min(lifted), max(lifted)
    peak_f = max(lifted, key=lambda f: samples[f][side][2].z)
    peak_h = samples[peak_f][side][2].z - ground
    kz = kick["peak"] / peak_h
    rest = samples[max(first, w0 - RAMP)][side][2]
    fwd = samples[peak_f][side][2] - rest
    fwd.z = 0.0
    fwd = fwd.normalized() if fwd.length > 1e-4 else Vector((0.0, -1.0, 0.0))

    # Mira: angulo entre a direcao do impacto e a frente do lutador (-Y).
    import math
    aim_angle = 0.0
    if kick.get("aim"):
        aim_angle = math.atan2(fwd.x, -fwd.y)  # quanto o chute desvia da frente
        fwd = Vector((0.0, -1.0, 0.0))
    thigh, calf, foot = (arm.pose.bones[f"{n}_{side}"] for n in ("thigh", "calf", "foot"))
    for b in (thigh, calf):
        b.rotation_mode = "QUATERNION"

    def rotate_bone(bone, pivot, cur_vec, new_vec):
        q = cur_vec.rotation_difference(new_vec)
        bone.matrix = Matrix.Translation(pivot) @ q.to_matrix().to_4x4() @ Matrix.Translation(-pivot) @ bone.matrix
        bpy.context.view_layer.update()

    for f in range(max(first, w0 - RAMP), min(last, w1 + RAMP) + 1):
        w = smooth((f - (w0 - RAMP)) / RAMP) * smooth(((w1 + RAMP) - f) / RAMP)
        if w <= 0.0:
            continue
        H0, K0, A0 = samples[f][side]
        if aim_angle:
            rel = A0 - H0
            ang = -aim_angle * w
            ca, sa = math.cos(ang), math.sin(ang)
            A0 = H0 + Vector((rel.x * ca - rel.y * sa, rel.x * sa + rel.y * ca, rel.z))
            relk = K0 - H0
            K0 = H0 + Vector((relk.x * ca - relk.y * sa, relk.x * sa + relk.y * ca, relk.z))
        lift = A0.z - ground
        height_w = smooth(lift / max(peak_h, 1e-3))  # o avanco extra cresce com a altura do chute
        target = Vector((A0.x, A0.y, ground + lift * (1.0 + (kz - 1.0) * w))) + fwd * kick["forward"] * w * height_w

        scene.frame_set(f)
        H, K_now, A_now = thigh.head.copy(), calf.head.copy(), foot.head.copy()
        a, b = (K_now - H).length, (A_now - K_now).length
        T = to_arm @ target
        d_vec = T - H
        d = min(d_vec.length, a + b - 1e-3)
        dirn = d_vec.normalized()
        T = H + dirn * d
        along = (a * a - b * b + d * d) / (2 * d)
        h = max(a * a - along * along, 0.0) ** 0.5
        pole = (to_arm @ K0) - H  # joelho do chute original guia a direcao (estilo)
        perp = pole - dirn * pole.dot(dirn)
        if perp.length < 1e-4:
            perp = to_arm.to_3x3() @ Vector((0.0, -1.0, 0.6))
            perp = perp - dirn * perp.dot(dirn)
        perp.normalize()
        K = H + dirn * along + perp * h
        rotate_bone(thigh, H, calf.head - H, K - H)
        rotate_bone(calf, calf.head.copy(), foot.head - calf.head, T - calf.head)
        for bone in (thigh, calf):
            bone.keyframe_insert("rotation_quaternion", frame=f)

    action.name = kick["name"]
    scene.frame_set(peak_f)
    p = W @ foot.head
    print(f"[Bushido] {kick['name']}: perna {side}, janela {w0}-{w1}, pico no quadro {peak_f}: "
          f"tornozelo a {p.z - ground:.2f} m (pedido {kick['peak']:.2f}; original {peak_h:.2f}), "
          f"a frente {-(p.y - rest.y):.2f} m, para o lado {p.x - rest.x:.2f} m, mira {math.degrees(aim_angle) if kick.get('aim') else 0:.0f} graus")

    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, kick["name"] + ".fbx"), use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, primary_bone_axis="Y", secondary_bone_axis="X",
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE")


for k in KICKS:
    build(k)
print("[Bushido] variacoes de chute exportadas:", [k["name"] for k in KICKS])
