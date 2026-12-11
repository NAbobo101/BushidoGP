"""Exporta animacoes do Manny para o Blender (Art/Anims/*.fbx). Editor FECHADO; fecha sozinho.
Uso: UnrealEditor.exe <uproject> -ExecutePythonScript="F:/BushidoGP/Tools/Python/export_for_blender.py"
"""
import json
import unreal

OUT = "F:/BushidoGP/Art/Anims"
MC = "/Game/Bushido/Animations/Retargeted/MotifectCombat"
MO = "/Game/Bushido/Animations/Retargeted/Motifect"
ANIMS = [f"{MC}/front_kick_Anim", f"{MC}/roundhouse_kick_right_Anim", f"{MC}/side_kick_right_Anim",
         # bases do laboratorio de golpes (Tools/Blender/strike_lab.py)
         "/Game/UAF_H2HCombat/Animations/H2HCombo/LeftHand/AS_Jab-L", "/Game/UAF_H2HCombat/Animations/H2HCombo/RightHand/AS_Cross-R",
         f"{MO}/muay_thai_body_kick_Anim", f"{MC}/knee_strike_Anim", f"{MO}/tkd_axe_kick_Anim",
         f"{MC}/hook_left_Anim", f"{MC}/uppercut_right_Anim", f"{MC}/elbow_strike_right_Anim"]
REPORT = unreal.Paths.project_saved_dir() + "BushidoExportBlender.json"
report = {"exported": [], "errors": []}
for path in ANIMS:
    import os
    if os.path.exists(f"{OUT}/{path.rsplit('/', 1)[1]}.fbx"):  # ja exportada: nao regrava (FBX no LFS mudaria a toa)
        continue
    anim = unreal.load_asset(path)
    if not anim:
        report["errors"].append(f"nao achei {path}")
        continue
    task = unreal.AssetExportTask()
    task.set_editor_property("object", anim)
    task.set_editor_property("filename", f"{OUT}/{anim.get_name()}.fbx")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_identical", True)
    task.set_editor_property("prompt", False)
    opts = unreal.FbxExportOption()
    opts.set_editor_property("export_preview_mesh", True)
    opts.set_editor_property("ascii", False)
    task.set_editor_property("options", opts)
    ok = unreal.Exporter.run_asset_export_task(task)
    (report["exported"] if ok else report["errors"]).append(path)
with open(REPORT, "w", encoding="utf-8") as f:
    json.dump(report, f, ensure_ascii=False, indent=1)
