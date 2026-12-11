"""Soco de cima no caido (ground-and-pound em pe) para o Manny, gerado por script no Blender.

Tecnica: o lutador em pe sobre o caido agacha (quadril desce), inclina o tronco sobre o alvo, arma o punho
de tras perto da cabeca e desce o soco de cima para baixo no rosto/corpo do caido; a outra mao guarda; volta
a base. Partes: pose de guarda do front_kick (quadro GUARD_FRAME) + curvas procedurais + IK de duas
articulacoes proprio (pernas com os pes plantados, braco do soco, mao da guarda).

Uso: "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b -P F:/BushidoGP/Tools/Blender/build_ground_punch.py
Saida: F:/BushidoGP/Art/Anims/ground_punch.fbx. Depois: Tools/Python/import_anims.py (editor fechado).
Eixos no Blender: frente -Y, esquerda +X, cima +Z, metros, 30 fps.
"""
import math
import os

import bpy
from mathutils import Matrix, Quaternion, Vector

SRC = "F:/BushidoGP/Art/Anims/front_kick_Anim.fbx"
OUT = "F:/BushidoGP/Art/Anims"
NAME = "ground_punch"
GUARD_FRAME = 10
END = 44
# Tempos pensados para a montagem: no jogo ela comeca ~0,26 s de jogo antes do impacto (x1,4 = quadro ~7).
CROUCH = [(1, 0.0), (4, 0.0), (12, 1.0), (26, 1.0), (36, 0.0)]          # peso do agachamento
PELVIS_DOWN, PELVIS_FWD, LEAN_DEG = 0.42, 0.08, 45.0                    # m, m, graus no pico
# Punho direito (mundo, relativo ao pe de tras na pose de guarda nao importa: absoluto em m). None = segue a guarda.
FIST = [(1, None), (10, None), (14, (-0.16, -0.10, 1.05)),              # arma: punho sobe e recua perto da orelha
        (18, (-0.06, -0.60, 0.36)),                                     # impacto: de cima para baixo, rente ao caido
        (21, (-0.06, -0.58, 0.40)), (28, None)]
GUARD_OFFSET = Vector((0.09, -0.14, -0.12))                             # mao esquerda junto ao queixo (rel. a cabeca)


def smooth(a):
    a = max(0.0, min(1.0, a))
    return a * a * (3 - 2 * a)


def curve(track, f):
    if f <= track[0][0]:
        return track[0][1]
    for (f0, v0), (f1, v1) in zip(track, track[1:]):
        if f0 <= f <= f1:
            return v0 + (v1 - v0) * smooth((f - f0) / (f1 - f0))
    return track[-1][1]


def rotate_bone(bone, pivot, cur_vec, new_vec):
    q = cur_vec.rotation_difference(new_vec)
    bone.matrix = Matrix.Translation(pivot) @ q.to_matrix().to_4x4() @ Matrix.Translation(-pivot) @ bone.matrix
    bpy.context.view_layer.update()


def ik_two_bone(upper, lower, effector, target, pole):
    H = upper.head.copy()
    a, b = (lower.head - H).length, (effector.head - lower.head).length
    d_vec = target - H
    d = max(min(d_vec.length, a + b - 1e-3), abs(a - b) + 1e-3)
    dirn = d_vec.normalized()
    T = H + dirn * d
    along = (a * a - b * b + d * d) / (2 * d)
    h = max(a * a - along * along, 0.0) ** 0.5
    p = pole - H
    perp = p - dirn * p.dot(dirn)
    if perp.length < 1e-4:
        perp = Vector((0.0, 0.0, -1.0)) - dirn * dirn.z * -1.0
    perp.normalize()
    K = H + dirn * along + perp * h
    rotate_bone(upper, H, lower.head - H, K - H)
    rotate_bone(lower, lower.head.copy(), effector.head - lower.head, T - lower.head)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=SRC, automatic_bone_orientation=False)
    scene = bpy.context.scene
    scene.render.fps = 30
    arm = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        bpy.data.objects.remove(o, do_unlink=True)
    action = arm.animation_data.action
    pb = arm.pose.bones
    for b in pb:
        b.rotation_mode = "QUATERNION"
    scene.frame_set(GUARD_FRAME)
    W = arm.matrix_world.copy()
    guard = {b.name: b.matrix_basis.copy() for b in pb}
    # pose fixa de guarda em todos os quadros: tira as curvas do front_kick (inclusive root motion do objeto)
    for layer in getattr(action, "layers", []):
        for strip in layer.strips:
            for bag in strip.channelbags:
                for fc in list(bag.fcurves):
                    bag.fcurves.remove(fc)
    arm.matrix_world = W
    to_arm = W.inverted()
    R = to_arm.to_3x3()
    for b in pb:
        b.matrix_basis = guard[b.name]
    bpy.context.view_layer.update()
    feet = {s: (W @ pb[f"foot_{s}"].head).copy() for s in ("l", "r")}
    knees = {s: (W @ pb[f"calf_{s}"].head).copy() for s in ("l", "r")}

    scene.frame_start, scene.frame_end = 1, END
    for f in range(1, END + 1):
        for b in pb:
            b.matrix_basis = guard[b.name]
        bpy.context.view_layer.update()
        c = curve(CROUCH, f)
        # 1. quadril desce e vai um pouco para a frente
        pel = pb["pelvis"]
        pel.matrix = Matrix.Translation(R @ Vector((0.0, -PELVIS_FWD * c, -PELVIS_DOWN * c))) @ pel.matrix
        bpy.context.view_layer.update()
        # 2. tronco inclina sobre o alvo (gira em volta do eixo lateral, na base da coluna)
        sp = pb["spine_01"]
        piv = sp.head.copy()
        lean = Quaternion(R @ Vector((1.0, 0.0, 0.0)), math.radians(LEAN_DEG) * c)
        sp.matrix = Matrix.Translation(piv) @ lean.to_matrix().to_4x4() @ Matrix.Translation(-piv) @ sp.matrix
        bpy.context.view_layer.update()
        # 3. pernas: pes plantados, joelhos para a frente
        for s in ("l", "r"):
            ik_two_bone(pb[f"thigh_{s}"], pb[f"calf_{s}"], pb[f"foot_{s}"], to_arm @ feet[s],
                        to_arm @ (knees[s] + Vector((0.0, -0.5, 0.0))))
        # 4. punho direito: arma e desce; fora do golpe acompanha a guarda (mao junto ao rosto, que desceu)
        head = W @ pb["head"].head
        # repouso: na guarda em pe; agachado, junto a orelha (atras do plano do rosto, pronto para descer)
        rest = head + Vector((-0.10, -0.14, -0.12)).lerp(Vector((-0.12, 0.06, -0.04)), c)
        keys = [(fr, Vector(p) if p else None) for fr, p in FIST]
        target = None
        for (f0, p0), (f1, p1) in zip(keys, keys[1:]):
            if f0 <= f <= f1:
                a = smooth((f - f0) / (f1 - f0))
                target = (p0 or rest).lerp(p1 or rest, a)
                break
        target = target or rest
        ik_two_bone(pb["upperarm_r"], pb["lowerarm_r"], pb["hand_r"], to_arm @ target,
                    to_arm @ ((W @ pb["upperarm_r"].head) + Vector((-0.35, 0.10, -0.25))))
        # 5. mao esquerda na guarda
        head = W @ pb["head"].head
        ik_two_bone(pb["upperarm_l"], pb["lowerarm_l"], pb["hand_l"], to_arm @ (head + GUARD_OFFSET),
                    to_arm @ ((W @ pb["upperarm_l"].head) + Vector((0.25, 0.0, -0.45))))
        for b in pb:
            b.keyframe_insert("location", frame=f)
            b.keyframe_insert("rotation_quaternion", frame=f)

    for f in (1, 10, 14, 18, 21, 28, 36):
        scene.frame_set(f)
        g = lambda n: W @ pb[n].head
        print(f"[Bushido] quadro {f}: quadril {g('pelvis').z:.2f} m | punho ({g('hand_r').x:.2f}, {g('hand_r').y:.2f}, {g('hand_r').z:.2f}) | "
              f"cabeca {g('head').z:.2f} m a frente {-g('head').y:.2f} | pes {g('foot_l').z:.2f}/{g('foot_r').z:.2f} | mao E-cabeca {(g('hand_l') - g('head')).length:.2f}")
    action.name = NAME
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + ".fbx"), use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, primary_bone_axis="Y", secondary_bone_axis="X",
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE")
    print("[Bushido] exportado", os.path.join(OUT, NAME + ".fbx"))


main()
