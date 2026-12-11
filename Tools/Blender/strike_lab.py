"""Laboratorio de golpes: corrige as animacoes de golpe para ficarem fieis a tecnica de MMA (medido pela auditoria).

Correcoes (por golpe, configuradas em LAB):
  1. drift: trava o deslizamento da pelvis (a animacao anda e a capsula nao) - deixa no maximo `drift` cm.
  2. guard: a mao que nao golpeia vai por IK para junto do queixo durante o golpe.
  3. hip:   gira o quadril por cima (graus, pico no impacto) com contra-rotacao do peito; as pernas sao
            resolvidas de novo por IK para manter os pes (o pe de apoio gira no lugar = pivo).
  5. lift:  sobe (ou desce) a mao/pe que golpeia no impacto por IK: {"lift": ("hand_r", 0.08)} = mao direita 8 cm acima;
            ("foot_l", 0.15) = pe esquerdo 15 cm acima (coxa/canela).
  4. settle: depois do impacto a pose volta para a guarda inicial ate o fim da acao no jogo (sem "salto" no corte).
Tempos (inicio, pico, fim da acao, em s da animacao) vem de Saved/StrikeAudit.json (Tools/Python/audit_strikes.py).

Uso: "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b -P F:/BushidoGP/Tools/Blender/strike_lab.py [-- AM_Jab_L ...]
Saida: Art/Anims/lab_<montagem>.fbx. Depois: Tools/Python/import_anims.py (editor fechado).
Eixos no Blender: frente -Y, esquerda +X, cima +Z, metros.
"""
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Quaternion, Vector

ART = "F:/BushidoGP/Art/Anims"
AUDIT = "F:/BushidoGP/Saved/StrikeAudit.json"

# montagem -> base (fbx em Art/Anims), osso que golpeia, mao da guarda, giro de quadril (graus), deslize maximo (cm)
LAB = {
    "AM_Jab_L":          {"base": "AS_Jab-L", "guard": "r", "hip": 40, "drift": 10},
    "AM_Cross_R":        {"base": "AS_Cross-R", "guard": "l", "hip": -60, "drift": 8, "lift": ("hand_r", 0.10)},
    "AM_Hook_L":         {"base": "hook_left_Anim", "guard": "r", "hip": 0, "drift": 10},
    "AM_Uppercut_R":     {"base": "uppercut_right_Anim", "guard": "l", "hip": 0, "drift": 10},
    "AM_Elbow_R":        {"base": "elbow_strike_right_Anim", "guard": "l", "hip": 20, "drift": 10},
    "AM_Kick_HeadRound": {"base": "kick_head_round", "guard": "r", "hip": 0, "drift": 10, "lift": ("foot_l", 0.12)},
    "AM_BodyKick":       {"base": "muay_thai_body_kick_Anim", "guard": "l", "hip": 70, "drift": 10, "kick": "r"},
    "AM_Knee_Mid":       {"base": "knee_strike_Anim", "guard": None, "hip": 0, "drift": 8},
    "AM_Stomp_Down":     {"base": "stomp_down", "guard": "l", "hip": 0, "drift": 10},
    "AM_SoccerKick_Low": {"base": "soccer_kick_low", "guard": None, "hip": 35, "drift": 10, "kick": "r"},
    "AM_Kick_LowThai":   {"base": "kick_low_thai", "guard": "r", "hip": 0, "drift": 10},
    "AM_Kick_Teep":      {"base": "kick_teep", "guard": "l", "hip": 0, "drift": 10},
    "AM_Kick_Oblique":   {"base": "kick_oblique", "guard": "l", "hip": -40, "drift": 10},
}
GUARD_OFFSET = {"forward": 0.14, "down": 0.12, "side": 0.09}  # m em relacao a cabeca (mao junto ao queixo)


def smooth(a):
    a = max(0.0, min(1.0, a))
    return a * a * (3 - 2 * a)


def rotate_bone(bone, pivot, cur_vec, new_vec):
    q = cur_vec.rotation_difference(new_vec)
    bone.matrix = Matrix.Translation(pivot) @ q.to_matrix().to_4x4() @ Matrix.Translation(-pivot) @ bone.matrix
    bpy.context.view_layer.update()


def ik_two_bone(upper, lower, effector, target, pole):
    """Leva a cabeca de `effector` a `target` girando upper/lower (espaco da armature). Joelho/cotovelo para o lado de `pole`."""
    H, K0, A0 = upper.head.copy(), lower.head.copy(), effector.head.copy()
    a, b = (K0 - H).length, (A0 - K0).length
    d_vec = target - H
    d = max(min(d_vec.length, a + b - 1e-3), abs(a - b) + 1e-3)
    dirn = d_vec.normalized()
    T = H + dirn * d
    along = (a * a - b * b + d * d) / (2 * d)
    h = max(a * a - along * along, 0.0) ** 0.5
    p = pole - H
    perp = p - dirn * p.dot(dirn)
    if perp.length < 1e-4:
        perp = Vector((0.0, 0.0, -1.0))
        perp = perp - dirn * perp.dot(dirn)
    perp.normalize()
    K = H + dirn * along + perp * h
    rotate_bone(upper, H, lower.head - H, K - H)
    rotate_bone(lower, lower.head.copy(), effector.head - lower.head, T - lower.head)


def refine(montage, cfg, timing):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(ART, cfg["base"] + ".fbx"), automatic_bone_orientation=False)
    scene = bpy.context.scene
    arm = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        bpy.data.objects.remove(o, do_unlink=True)
    action = arm.animation_data.action
    first, last = int(action.frame_range[0]), int(action.frame_range[1])
    fps = scene.render.fps / scene.render.fps_base
    pb = arm.pose.bones
    for b in pb:
        b.rotation_mode = "QUATERNION"

    def frame_of(t):
        return max(first, min(last, int(round(first + t * fps))))
    # tempos medidos na animacao base (a auditoria grava base_* quando a montagem ja usa a versao do laboratorio)
    pre = "base_" if "base_pico_anim" in timing else ""
    f0, fi, fend = (frame_of(timing[pre + k]) for k in ("inicio_anim", "pico_anim", "fim_anim"))
    fend = max(fend, fi + 3)

    # Amostra o original (mundo) antes de mexer.
    # (matriz do objeto de CADA quadro: alguns golpes trazem o passo no objeto root = root motion)
    orig = {}
    for f in range(first, last + 1):
        scene.frame_set(f)
        Wf = arm.matrix_world.copy()
        orig[f] = {n: (Wf @ pb[n].head).copy() for n in ("pelvis", "head", "foot_l", "foot_r", "calf_l", "calf_r", "spine_03")}
    pelvis0 = orig[f0]["pelvis"]
    # tira o root motion do objeto (a capsula do jogo nao anda com o golpe); o passo volta pela pelvis, limitado
    for layer in getattr(action, "layers", []):
        for strip in layer.strips:
            for bag in strip.channelbags:
                for fc in [fc for fc in bag.fcurves if not fc.data_path.startswith("pose.")]:
                    bag.fcurves.remove(fc)
    arm.location = (0.0, 0.0, 0.0)
    scene.frame_set(first)
    W = arm.matrix_world.copy()
    to_arm = W.inverted()

    def window(f):  # peso do golpe: 1 entre o inicio e o fim da acao
        return smooth((f - (f0 - 4)) / 4.0) * smooth(((fend + 2) - f) / 2.0) if f0 - 4 <= f <= fend + 2 else 0.0

    def hip_bump(f):  # giro do quadril: sobe ate o impacto e desce ate 60% da recuperacao
        if f <= fi:
            return smooth((f - f0) / max(fi - f0, 1))
        return 1.0 - smooth((f - fi) / max((fend - fi) * 0.6, 1))

    for f in range(first, last + 1):
        scene.frame_set(f)
        keyed = set()
        # 1. deslize: cancela o quanto a pelvis anda alem de `drift` cm (em relacao ao inicio do golpe)
        d = orig[f]["pelvis"] - pelvis0
        d.z = 0.0
        limit = cfg["drift"] / 100.0
        excess = d * max(0.0, 1.0 - limit / d.length) if d.length > limit else Vector((0.0, 0.0, 0.0))
        moved = False
        if f >= f0 - 4 or excess.length > 1e-5:
            # pelvis no lugar do original menos o excesso (o FBX traz o root como objeto: a pelvis e o osso do topo)
            pel = pb["pelvis"]
            shift = (orig[f]["pelvis"] - excess) - (W @ pel.head)
            if shift.length > 1e-4:
                pel.matrix = Matrix.Translation(to_arm.to_3x3() @ shift) @ pel.matrix
                bpy.context.view_layer.update()
                keyed.add("pelvis")
                moved = True
        # 2. giro do quadril (por cima), peito contra-gira
        angle = math.radians(cfg["hip"]) * hip_bump(f) * window(f) if cfg["hip"] else 0.0
        if abs(angle) > 1e-4:
            pel = pb["pelvis"]
            piv = pel.head.copy()
            up = (to_arm.to_3x3() @ Vector((0.0, 0.0, 1.0))).normalized()
            pel.matrix = Matrix.Translation(piv) @ Quaternion(up, angle).to_matrix().to_4x4() @ Matrix.Translation(-piv) @ pel.matrix
            bpy.context.view_layer.update()
            sp = pb["spine_03"]
            piv = sp.head.copy()
            sp.matrix = Matrix.Translation(piv) @ Quaternion(up, -0.5 * angle).to_matrix().to_4x4() @ Matrix.Translation(-piv) @ sp.matrix
            bpy.context.view_layer.update()
            keyed |= {"pelvis", "spine_03"}
            moved = True
        if moved:  # pes: cada pe recua junto com o corpo so o quanto ele mesmo andou (o de apoio fica plantado = pivo)
            dirn = excess.normalized() if excess.length > 1e-5 else Vector((0.0, 0.0, 0.0))
            for s in ("l", "r"):
                travel = (orig[f][f"foot_{s}"] - orig[f0][f"foot_{s}"]).dot(dirn) if f >= f0 else 0.0
                back = dirn * min(excess.length, max(0.0, travel))
                target = to_arm @ (orig[f][f"foot_{s}"] - back)
                pole = to_arm @ (orig[f][f"calf_{s}"] - back)
                ik_two_bone(pb[f"thigh_{s}"], pb[f"calf_{s}"], pb[f"foot_{s}"], target, pole)
            keyed |= {"thigh_l", "calf_l", "thigh_r", "calf_r"}
        # 3. guarda: mao livre junto ao queixo
        g = cfg["guard"]
        wg = window(f)
        if g and wg > 0.0:
            head = W @ pb["head"].head
            side = -1.0 if g == "r" else 1.0  # direita = -X
            goal = head + Vector((side * GUARD_OFFSET["side"], -GUARD_OFFSET["forward"], -GUARD_OFFSET["down"]))
            cur = W @ pb[f"hand_{g}"].head
            target = to_arm @ cur.lerp(goal, wg)
            pole = to_arm @ ((W @ pb[f"upperarm_{g}"].head) + Vector((side * 0.25, 0.0, -0.45)))
            ik_two_bone(pb[f"upperarm_{g}"], pb[f"lowerarm_{g}"], pb[f"hand_{g}"], target, pole)
            keyed |= {f"upperarm_{g}", f"lowerarm_{g}"}
        # 5. mao que golpeia mais alta/baixa no impacto (mesma curva do giro do quadril)
        lift = cfg.get("lift")
        wl = hip_bump(f) * window(f) if lift else 0.0
        if lift and wl > 1e-4:
            end, dz = lift
            s = end[-1]
            upper, lower = (f"upperarm_{s}", f"lowerarm_{s}") if end.startswith("hand") else (f"thigh_{s}", f"calf_{s}")
            cur = W @ pb[end].head
            joint = W @ pb[lower].head  # cotovelo/joelho: o polo fica do lado onde ele ja esta
            mid = (W @ pb[upper].head + cur) * 0.5
            target = to_arm @ (cur + Vector((0.0, 0.0, dz * wl)))
            pole = to_arm @ (joint + (joint - mid) * 2.0)
            ik_two_bone(pb[upper], pb[lower], pb[end], target, pole)
            keyed |= {upper, lower}
        for n in keyed:
            if n == "pelvis":
                pb[n].keyframe_insert("location", frame=f)
            pb[n].keyframe_insert("rotation_quaternion", frame=f)

    # 4. volta a guarda: depois do impacto mistura a pose de volta para a do inicio ate o fim da acao
    scene.frame_set(f0)
    base_pose = {b.name: (b.location.copy(), b.rotation_quaternion.copy()) for b in pb}
    fs = fi + max(1, int((fend - fi) * 0.35))
    for f in range(fs, last + 1):
        scene.frame_set(f)
        w = smooth((f - fs) / max(fend - fs, 1)) if f <= fend else 1.0
        for b in pb:
            loc0, rot0 = base_pose[b.name]
            b.location = b.location.lerp(loc0, w)
            b.rotation_quaternion = b.rotation_quaternion.slerp(rot0, w)
            b.keyframe_insert("location", frame=f)
            b.keyframe_insert("rotation_quaternion", frame=f)

    # Relatorio rapido no impacto e no fim da acao
    def hip_yaw(fr):
        scene.frame_set(fr)
        a, b = W @ pb["thigh_r"].head, W @ pb["thigh_l"].head
        return math.degrees(math.atan2(b.y - a.y, b.x - a.x))
    hy = abs((hip_yaw(fi) - hip_yaw(f0) + 180.0) % 360.0 - 180.0)
    scene.frame_set(fi)
    pel_i = W @ pb["pelvis"].head
    g = cfg["guard"]
    gd = (W @ pb[f"hand_{g}"].head - W @ pb["head"].head).length * 100 if g else -1
    scene.frame_set(fend)
    back = (W @ pb["pelvis"].head - pelvis0).length * 100
    print(f"[Bushido] {montage}: quadros {f0}-{fi}-{fend} | deslize no impacto {(pel_i - pelvis0).length * 100:.0f} cm | "
          f"guarda {gd:.0f} cm | quadril {hy:.0f} graus | pelvis no fim a {back:.0f} cm do inicio")

    action.name = "lab_" + montage
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(ART, "lab_" + montage + ".fbx"), use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, primary_bone_axis="Y", secondary_bone_axis="X",
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE")


def main():
    audit = {r["montagem"]: r for r in json.load(open(AUDIT, encoding="utf-8"))}
    wanted = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else list(LAB)
    for m in wanted:
        if m not in audit:
            print(f"[Bushido] {m}: sem tempos na auditoria (rode audit_strikes.py)")
            continue
        refine(m, LAB[m], audit[m])
    print("[Bushido] laboratorio concluido:", wanted)


main()
