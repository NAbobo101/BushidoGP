"""Importa animacoes feitas no Blender (Art/Anims/*.fbx listadas abaixo) para o esqueleto do Manny.
Uso (editor FECHADO; fecha sozinho): UnrealEditor.exe <uproject> -ExecutePythonScript="F:/BushidoGP/Tools/Python/import_anims.py"
"""
import json
import unreal

DEST = "/Game/Bushido/Animations/Authored"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
ANIMS = {  # arquivo (sem .fbx) -> nome do asset
    "soccer_kick_low": "AS_SoccerKick_Low",
    "kick_low_thai": "AS_Kick_LowThai",
    "kick_head_round": "AS_Kick_HeadRound",
    "kick_teep": "AS_Kick_Teep",
    "kick_oblique": "AS_Kick_Oblique",
    "stomp_down": "AS_Stomp_Down",
    "ground_punch": "AS_Ground_Punch",
}
# versoes corrigidas pelo laboratorio de golpes (Tools/Blender/strike_lab.py): lab_AM_X.fbx -> AS_Lab_X
import glob as _glob
import os as _os
for _f in sorted(_glob.glob("F:/BushidoGP/Art/Anims/lab_AM_*.fbx")):
    _src = _os.path.splitext(_os.path.basename(_f))[0]
    ANIMS[_src] = "AS_Lab_" + _src[len("lab_AM_"):]
REPORT = unreal.Paths.project_saved_dir() + "BushidoAnimImport.json"

report = {"imported": [], "errors": []}
skeleton = unreal.load_asset(SKELETON)
tasks = []
for src, name in ANIMS.items():
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("skeleton", skeleton)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    anim_data = ui.get_editor_property("anim_sequence_import_data")
    anim_data.set_editor_property("convert_scene_unit", True)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", f"F:/BushidoGP/Art/Anims/{src}.fbx")
    t.set_editor_property("destination_path", DEST)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", ui)
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    paths = list(t.get_editor_property("imported_object_paths"))
    (report["imported"] if paths else report["errors"]).append(paths or t.get_editor_property("filename"))
with open(REPORT, "w", encoding="utf-8") as f:
    json.dump(report, f, ensure_ascii=False, indent=1)
