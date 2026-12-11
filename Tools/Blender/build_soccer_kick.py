"""Tiro de meta (chute baixo no caido) para o Manny, gerado por script no Blender.

Base: front_kick do Motifect Combat ja no esqueleto do Manny (exportado por Tools/Python/export_for_blender.py).
O corpo, o tempo e a perna de apoio vem do front_kick; a perna direita e guiada por IK numa trajetoria rente a lona.

Uso: "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b -P F:/BushidoGP/Tools/Blender/build_soccer_kick.py
Saida: F:/BushidoGP/Art/Anims/soccer_kick_low.fbx (+ soccer_kick_low.blend)
Depois (editor FECHADO): UnrealEditor.exe <uproject> -ExecutePythonScript="F:/BushidoGP/Tools/Python/import_anims.py"

Eixos no Blender depois do import: frente do lutador = -Y, cima = +Z, metros. Quadros a 30 fps.
"""
import os

import bpy
from mathutils import Matrix, Vector

SRC = "F:/BushidoGP/Art/Anims/front_kick_Anim.fbx"
OUT = "F:/BushidoGP/Art/Anims"
NAME = "soccer_kick_low"
END = 75  # 2,5 s: o resto do front_kick e so guarda parada

# Alvo do tornozelo (foot_r) por quadro, em metros no espaco do mundo: (x lado, y frente negativa, z altura).
# Repouso medido no front_kick: (-0,20, 0,08, 0,12). Impacto rente a lona a 75 cm a frente e 17 cm de altura.
FOOT_PATH = [
    (22, (-0.20, 0.08, 0.12)),
    (29, (-0.18, 0.28, 0.36)),   # recua (embala a perna)
    (34, (-0.10, -0.32, 0.18)),  # desce e varre
    (37, (-0.02, -0.75, 0.17)),  # impacto: rente a lona
    (40, (0.03, -0.86, 0.30)),   # acompanha
    (46, (-0.10, -0.32, 0.26)),  # volta
    (53, (-0.22, 0.10, 0.11)),   # pousa
]
# Peso do IK: 0 fora do chute (front_kick puro), 1 durante.
IK_WEIGHT = [(20, 0.0), (24, 1.0), (50, 1.0), (55, 0.0)]


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=SRC, automatic_bone_orientation=False)
    scene = bpy.context.scene
    scene.render.fps = 30
    arm = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        bpy.data.objects.remove(o, do_unlink=True)

    # IK de duas articulacoes calculado aqui (o solver do Blender assume ossos apontando para o filho, o que
    # nao vale no esqueleto da Unreal importado sem reorientacao): por quadro, o joelho sai da geometria e
    # a coxa/canela giram para levar joelho e tornozelo aos pontos certos. Independe dos eixos dos ossos.
    scene.frame_start, scene.frame_end = 1, END
    to_arm = arm.matrix_world.inverted()
    rot_to_arm = to_arm.to_3x3()
    pole_world = Vector((0.0, -1.0, 0.6)).normalized()  # joelho para a frente e para cima
    thigh, calf, foot = (arm.pose.bones[n] for n in ("thigh_r", "calf_r", "foot_r"))
    for b in (thigh, calf):
        b.rotation_mode = "QUATERNION"

    def sample(track, f):
        if f <= track[0][0]:
            return track[0][1]
        for (f0, v0), (f1, v1) in zip(track, track[1:]):
            if f0 <= f <= f1:
                a = (f - f0) / (f1 - f0)
                a = a * a * (3 - 2 * a)  # suave
                return tuple(x0 + (x1 - x0) * a for x0, x1 in zip(v0, v1)) if isinstance(v0, tuple) else v0 + (v1 - v0) * a
        return track[-1][1]

    def rotate_bone(bone, pivot, cur_vec, new_vec):
        q = cur_vec.rotation_difference(new_vec)
        bone.matrix = Matrix.Translation(pivot) @ q.to_matrix().to_4x4() @ Matrix.Translation(-pivot) @ bone.matrix
        bpy.context.view_layer.update()

    for f in range(1, END + 1):
        scene.frame_set(f)
        w = sample(IK_WEIGHT, f)
        if w <= 0.0:
            continue
        H, K0, A0 = thigh.head.copy(), calf.head.copy(), foot.head.copy()
        a, b = (K0 - H).length, (A0 - K0).length
        T = (to_arm @ Vector(sample(FOOT_PATH, f))).lerp(A0, 1.0 - w)
        d_vec = T - H
        d = min(d_vec.length, a + b - 1e-3)
        dirn = d_vec.normalized()
        T = H + dirn * d
        along = (a * a - b * b + d * d) / (2 * d)
        h = max(a * a - along * along, 0.0) ** 0.5
        pole = rot_to_arm @ pole_world
        perp = (pole - dirn * pole.dot(dirn)).normalized()
        K = H + dirn * along + perp * h
        rotate_bone(thigh, H, calf.head - H, K - H)
        rotate_bone(calf, calf.head.copy(), foot.head - calf.head, T - calf.head)
        for bone in (thigh, calf):
            bone.keyframe_insert("rotation_quaternion", frame=f)
    arm.animation_data.action.name = NAME

    # Relatorio: onde o tornozelo ficou no impacto (deve bater com o alvo).
    for f in (25, 29, 34, 37, 40, 46, 53):
        scene.frame_set(f)
        p = arm.matrix_world @ arm.pose.bones["foot_r"].head
        k = arm.matrix_world @ arm.pose.bones["calf_r"].head
        print(f"[Bushido] quadro {f}: tornozelo ({p.x:.2f}, {p.y:.2f}, {p.z:.2f})  joelho ({k.x:.2f}, {k.y:.2f}, {k.z:.2f})")

    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + ".fbx"), use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, primary_bone_axis="Y", secondary_bone_axis="X",
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE")
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + ".blend"))
    print("[Bushido] exportado", os.path.join(OUT, NAME + ".fbx"))


main()
