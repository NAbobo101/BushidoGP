"""Importa as pecas do ringue geradas no Blender (Art/Ring/*.fbx) para /Game/Bushido/Ring.

Uso (editor FECHADO; fecha sozinho): UnrealEditor.exe <uproject> -ExecutePythonScript="F:/BushidoGP/Tools/Python/import_ring.py"
Antes: blender -b -P Tools/Blender/build_ring.py. Depois: build_greybox.py usa estas pecas no L_Greybox_Ring.
Relatorio (tamanhos importados, em cm) em Saved/BushidoRingImport.json.
"""
import json
import os

import unreal

SRC = "F:/BushidoGP/Art/Ring"
DEST = "/Game/Bushido/Ring"
PIECES = ["SM_Ring_Platform", "SM_Ring_Canvas", "SM_Ring_Post", "SM_Ring_CornerPad", "SM_Ring_Steps"]
REPORT = unreal.Paths.project_saved_dir() + "BushidoRingImport.json"

report = {"imported": {}, "errors": []}
tasks = []
for name in PIECES:
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = ui.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", True)
    data.set_editor_property("convert_scene_unit", True)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(SRC, name + ".fbx"))
    t.set_editor_property("destination_path", DEST)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", ui)
    tasks.append(t)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in PIECES:
    mesh = unreal.load_asset(f"{DEST}/{name}")
    if not mesh:
        report["errors"].append(f"{name} nao importou")
        continue
    box = mesh.get_bounding_box()
    size = box.max - box.min
    report["imported"][name] = {"size_cm": [round(size.x, 1), round(size.y, 1), round(size.z, 1)],
                                "min_z": round(box.min.z, 1), "max_z": round(box.max.z, 1)}
with open(REPORT, "w", encoding="utf-8") as f:
    json.dump(report, f, ensure_ascii=False, indent=1)
unreal.log(f"[Bushido] ringue importado: {list(report['imported'])} erros={report['errors']}")
