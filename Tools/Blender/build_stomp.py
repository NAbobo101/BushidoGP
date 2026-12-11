"""Pisao (calcanhar descendo na vertical sobre o caido) para o Manny, gerado por script no Blender.

Por que nao o tkd_axe_kick: ele da um passo de 1,4 m com o pe direito e chuta com a perna esquerda depois do fim
da acao (medido em 11/12/2026); a auditoria media o passo como se fosse o pisao.
Tecnica: o joelho sobe alto (coxa quase na horizontal), o calcanhar desce na vertical uns 55 cm a frente,
rente a lona, e o pe volta para a base. Guarda e tronco vem do front_kick do Motifect Combat.

Uso: "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b -P F:/BushidoGP/Tools/Blender/build_stomp.py
Saida: F:/BushidoGP/Art/Anims/stomp_down.fbx
Depois (editor FECHADO): UnrealEditor.exe <uproject> -ExecutePythonScript="F:/BushidoGP/Tools/Python/import_anims.py"

Eixos no Blender depois do import: frente do lutador = -Y, cima = +Z, metros. Quadros a 30 fps.
"""
import os

import bpy
from mathutils import Matrix, Vector

SRC = "F:/BushidoGP/Art/Anims/front_kick_Anim.fbx"
OUT = "F:/BushidoGP/Art/Anims"
NAME = "stomp_down"
END = 75  # 2,5 s: o resto do front_kick e so guarda parada

# Alvo do tornozelo (foot_r) por quadro, em metros no espaco do mundo: (x lado, y frente negativa, z altura).
# Repouso medido no front_kick: (-0,20, 0,08, 0,12).
FOOT_PATH = [
    (22, (-0.20, 0.08, 0.12)),
    (28, (-0.16, -0.20, 0.45)),  # joelho sobe
    (32, (-0.12, -0.45, 0.62)),  # carga: pe alto sobre o alvo
    (36, (-0.10, -0.55, 0.12)),  # impacto: calcanhar desce na vertical ate a lona
    (39, (-0.10, -0.55, 0.13)),  # peso em cima
    (45, (-0.16, -0.20, 0.30)),  # recolhe
    (51, (-0.20, 0.08, 0.12)),   # volta a base
]
IK_WEIGHT = [(19, 0.0), (23, 1.0), (50, 1.0), (54, 0.0)]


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
    pole_world = Vector((0.0, -1.0, 0.9)).normalized()  # joelho para a frente e bem para cima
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
    for f in (22, 28, 32, 36, 39, 45, 51):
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
    print("[Bushido] exportado", os.path.join(OUT, NAME + ".fbx"))


main()
