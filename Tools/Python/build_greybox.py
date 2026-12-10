"""Monta o greybox do BUSHIDO GP dentro do editor (API completa `unreal`).

Rodar com o editor FECHADO:
  UnrealEditor.exe F:/BushidoGP/BushidoGP.uproject -ExecutePythonScript="F:/BushidoGP/Tools/Python/build_greybox.py"
O script cria/atualiza (idempotente):
  /Game/Bushido/Materials/M_Greybox_Color (+ instancias)
  /Game/Bushido/Animations/AM_Jab
  /Game/Bushido/Data/DA_Fighter_Greybox, DA_Fighter_Opponent
  /Game/Bushido/Maps/L_Greybox_Ring (tablado 7x7 m, 6x6 m entre as cordas, 5 cordas ate 1,35 m, luz de arena)
e grava um relatorio em Saved/BushidoGreybox.json (inclui esqueleto de cada pacote de animacao).
"""
import json
import math
import os
import traceback

import unreal

PROJ = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
REPORT = os.path.join(PROJ, "Saved", "BushidoGreybox.json")
report = {"steps": [], "errors": [], "skeletons": {}}

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary

MANNY_SKEL = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MANNY_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
QUINN_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
ABP_UNARMED = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"
FALLBACK_JAB = "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01"

# ------------------------------------------------------------------ util

def step(msg):
    unreal.log("[Bushido] " + msg)
    report["steps"].append(msg)


def ensure_dir(path):
    if not EAL.does_directory_exist(path):
        EAL.make_directory(path)


def load(path):
    return EAL.load_asset(path) if EAL.does_asset_exist(path) else None


def create_or_load(name, folder, cls, factory):
    path = f"{folder}/{name}"
    existing = load(path)
    if existing:
        return existing
    return AT.create_asset(name, folder, cls, factory)


# ------------------------------------------------------------------ 1. esqueletos dos pacotes

def survey_skeletons():
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    roots = [p for p in ["/Game/RamsterZ_FreeAnims_Volume1", "/Game/UAF_H2HCombat", "/Game/DynamicFalling",
                         "/Game/FreeAnimationsPack", "/Game/FreeAnimationsPack2", "/Game/Fab", "/Game/Characters"]
             if EAL.does_directory_exist(p)]
    for root in roots:
        flt = unreal.ARFilter(package_paths=[root], recursive_paths=True,
                              class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "AnimSequence")])
        assets = ar.get_assets(flt)
        counts = {}
        samples = {}
        for a in assets[:400]:
            tag = a.get_tag_value("Skeleton") or "?"
            counts[tag] = counts.get(tag, 0) + 1
            samples.setdefault(tag, str(a.package_name))
        report["skeletons"][root] = {"anim_sequences": len(assets), "by_skeleton": counts, "sample": samples}
    step("esqueletos inventariados")


def pick_jab():
    """Prefere um soco (jab/punch) de pacote que use o esqueleto do Manny; senao, o ataque do template."""
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    flt = unreal.ARFilter(package_paths=["/Game/UAF_H2HCombat", "/Game/RamsterZ_FreeAnims_Volume1", "/Game/FreeAnimationsPack"],
                          recursive_paths=True,
                          class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "AnimSequence")])
    best = None
    for a in ar.get_assets(flt):
        name = str(a.asset_name).lower()
        skel = (a.get_tag_value("Skeleton") or "")
        if "sk_mannequin" not in skel.lower() or "/game/characters/mannequins" not in skel.lower():
            continue
        if "jab" in name:
            best = str(a.package_name)
            break
        if best is None and ("punch" in name):
            best = str(a.package_name)
    return best or FALLBACK_JAB


# ------------------------------------------------------------------ 2. materiais

def build_materials():
    folder = "/Game/Bushido/Materials"
    ensure_dir(folder)
    mat_path = f"{folder}/M_Greybox_Color"
    mat = load(mat_path)
    if not mat:
        mat = AT.create_asset("M_Greybox_Color", folder, unreal.Material, unreal.MaterialFactoryNew())
        color = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, 0)
        color.set_editor_property("parameter_name", "Color")
        color.set_editor_property("default_value", unreal.LinearColor(0.8, 0.8, 0.8, 1.0))
        rough = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, 250)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.8)
        MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
        MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        MEL.recompile_material(mat)
        EAL.save_loaded_asset(mat)

    def mi(name, rgb, roughness=0.8):
        path = f"{folder}/{name}"
        inst = load(path)
        if not inst:
            inst = AT.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            MEL.set_material_instance_parent(inst, mat)
        MEL.set_material_instance_vector_parameter_value(inst, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        MEL.set_material_instance_scalar_parameter_value(inst, "Roughness", roughness)
        EAL.save_loaded_asset(inst)
        return inst

    mats = {
        "canvas": mi("MI_Greybox_Canvas", (0.92, 0.92, 0.90), 0.9),     # lona branca
        "apron": mi("MI_Greybox_Apron", (0.05, 0.05, 0.06), 0.7),
        "rope": mi("MI_Greybox_Rope", (0.85, 0.85, 0.85), 0.5),
        "post": mi("MI_Greybox_Post", (0.08, 0.08, 0.08), 0.4),
        "pad_red": mi("MI_Greybox_PadRed", (0.55, 0.03, 0.03), 0.6),
        "pad_blue": mi("MI_Greybox_PadBlue", (0.03, 0.08, 0.5), 0.6),
        "floor": mi("MI_Greybox_Floor", (0.015, 0.015, 0.02), 0.9),
    }
    step("materiais do greybox prontos")
    return mats


# ------------------------------------------------------------------ 3. animacao + dados dos lutadores

def build_fighter_data():
    anim_folder = "/Game/Bushido/Animations"
    data_folder = "/Game/Bushido/Data"
    ensure_dir(anim_folder)
    ensure_dir(data_folder)

    jab_src = pick_jab()
    report["jab_source"] = jab_src
    montage = load(f"{anim_folder}/AM_Jab")
    if not montage:
        seq = EAL.load_asset(jab_src)
        fac = unreal.AnimMontageFactory()
        fac.set_editor_property("source_animation", seq)
        fac.set_editor_property("target_skeleton", seq.get_editor_property("skeleton"))
        montage = AT.create_asset("AM_Jab", anim_folder, unreal.AnimMontage, fac)
        EAL.save_loaded_asset(montage)
    step(f"montagem AM_Jab (fonte {jab_src})")

    anim_class = EAL.load_blueprint_class(ABP_UNARMED)

    def data(name, display, mesh_path, max_stamina, regen, walk):
        # So cria: DataAsset existente ja foi ligado pelo wire_fighters.py (montagens, MetaHuman, frame data).
        existing = load(f"{data_folder}/{name}")
        if existing:
            return existing
        fac = unreal.DataAssetFactory()
        fac.set_editor_property("data_asset_class", unreal.BushidoFighterData)
        da = create_or_load(name, data_folder, unreal.BushidoFighterData, fac)
        da.set_editor_property("display_name", unreal.Text(display))
        da.set_editor_property("mesh", EAL.load_asset(mesh_path))
        da.set_editor_property("anim_class", anim_class)
        da.set_editor_property("jab_montage", montage)
        da.set_editor_property("max_stamina", max_stamina)
        da.set_editor_property("stamina_regen_rate", regen)
        da.set_editor_property("walk_speed", walk)
        EAL.save_loaded_asset(da)
        return da

    data("DA_Fighter_Greybox", "Lutador Greybox", MANNY_MESH, 100.0, 12.0, 260.0)
    data("DA_Fighter_Opponent", "Oponente de Treino", QUINN_MESH, 120.0, 10.0, 240.0)
    step("DataAssets dos lutadores prontos")


# ------------------------------------------------------------------ 4. mapa

def build_map(mats):
    map_path = "/Game/Bushido/Maps/L_Greybox_Ring"
    ensure_dir("/Game/Bushido/Maps")
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if EAL.does_asset_exist(map_path):
        les.load_level(map_path)
        for actor in eas.get_all_level_actors():
            if "Bushido" in [str(t) for t in actor.tags]:
                eas.destroy_actor(actor)
    else:
        les.new_level(map_path)

    cube = EAL.load_asset("/Engine/BasicShapes/Cube")
    cyl = EAL.load_asset("/Engine/BasicShapes/Cylinder")

    def mesh_actor(label, mesh, loc, scale, mat, rot=(0, 0, 0), folder="Ringue"):
        a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(*rot))
        a.set_actor_label(label)
        a.set_actor_scale3d(unreal.Vector(*scale))
        comp = a.static_mesh_component
        comp.set_static_mesh(mesh)
        comp.set_material(0, mat)
        a.tags = [unreal.Name("Bushido")]
        a.set_folder_path(unreal.Name(folder))
        return a

    # Medidas (cm), ringue de 5 cordas da era de ouro japonesa:
    # tablado 7x7 m por fora; area de luta entre as cordas ~6x6 m (36 m2); avental de 50 cm;
    # corda mais alta a ~1,35 m da lona; a 5a corda extra fica rente a lona para segurar quem luta no chao.
    outer = 700.0
    inner = 600.0
    half = inner / 2.0
    plat = outer
    top = 120.0

    mesh_actor("Piso_Arena", cube, (0, 0, -5), (60, 60, 0.1), mats["floor"], folder="Arena")

    # Pecas do ringue modeladas no Blender (Tools/Blender/build_ring.py + import_ring.py); sem elas, cubos de greybox.
    ring = {n: (EAL.load_asset(f"/Game/Bushido/Ring/{n}") if EAL.does_asset_exist(f"/Game/Bushido/Ring/{n}") else None)
            for n in ("SM_Ring_Platform", "SM_Ring_Canvas", "SM_Ring_Post", "SM_Ring_CornerPad", "SM_Ring_Steps")}
    corners = [(half, half, "pad_red"), (-half, -half, "pad_blue"), (half, -half, "post"), (-half, half, "post")]
    if ring["SM_Ring_Platform"] and ring["SM_Ring_Post"]:
        mesh_actor("Plataforma", ring["SM_Ring_Platform"], (0, 0, 0), (1, 1, 1), mats["apron"])
        mesh_actor("Lona", ring["SM_Ring_Canvas"], (0, 0, 0), (1, 1, 1), mats["canvas"])
        for i, (x, y, pad) in enumerate(corners):
            yaw = math.degrees(math.atan2(-y, -x)) + 135.0  # olhais (diagonal -1,-1 no modelo) virados para o centro
            mesh_actor(f"Poste_{i+1}", ring["SM_Ring_Post"], (x, y, top), (1, 1, 1), mats["post"], rot=(0, 0, yaw))
            mesh_actor(f"Protetor_{i+1}", ring["SM_Ring_CornerPad"], (x * 0.975, y * 0.975, top), (1, 1, 1), mats[pad], rot=(0, 0, yaw))
        if ring["SM_Ring_Steps"]:
            mesh_actor("Escada_1", ring["SM_Ring_Steps"], (plat / 2 - 60.0, -plat / 2, 0), (1, 1, 1), mats["post"])
            mesh_actor("Escada_2", ring["SM_Ring_Steps"], (-plat / 2 + 60.0, plat / 2, 0), (1, 1, 1), mats["post"], rot=(0, 0, 180))
        step("ringue: pecas do Blender")
    else:
        mesh_actor("Plataforma", cube, (0, 0, top / 2.0), (plat / 100.0, plat / 100.0, top / 100.0), mats["apron"])
        mesh_actor("Lona", cube, (0, 0, top + 0.5), (plat / 100.0, plat / 100.0, 0.01), mats["canvas"])
        post_h = 150.0  # poste passa ~15 cm da corda mais alta
        for i, (x, y, pad) in enumerate(corners):
            mesh_actor(f"Poste_{i+1}", cyl, (x, y, top + post_h / 2.0), (0.14, 0.14, post_h / 100.0), mats["post"])
            mesh_actor(f"Protetor_{i+1}", cube, (x * 0.985, y * 0.985, top + 76.0), (0.3, 0.3, 1.32), mats[pad])
        step("ringue: cubos de greybox (rode build_ring.py + import_ring.py)")

    # 5 cordas: ator C++ sem colisao que cede onde o lutador encosta (o limite e a regra das cordas no lutador).
    heights = [20.0, 48.75, 77.5, 106.25, 135.0]
    ropes = eas.spawn_actor_from_class(unreal.BushidoRingRopes, unreal.Vector(0, 0, top))
    ropes.set_actor_label("Cordas")
    ropes.set_editor_property("rope_heights", heights)
    ropes.set_editor_property("half_size", half)
    ropes.set_editor_property("rope_material", mats["rope"])
    ropes.tags = [unreal.Name("Bushido")]
    ropes.set_folder_path(unreal.Name("Ringue"))

    # Iluminacao: arena escura, holofotes fortes sobre a lona.
    def tagged(a, label, folder="Luz"):
        a.set_actor_label(label)
        a.tags = [unreal.Name("Bushido")]
        a.set_folder_path(unreal.Name(folder))
        return a

    sky = tagged(eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1500)), "SkyLight_Fraca")
    sky.light_component.set_intensity(0.05)
    sky.light_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)

    for i, (x, y) in enumerate([(250, 250), (-250, -250), (250, -250), (-250, 250)]):
        spot = tagged(eas.spawn_actor_from_class(unreal.SpotLight, unreal.Vector(x * 2.2, y * 2.2, 1100), unreal.Rotator(0, 0, 0)), f"Holofote_{i+1}")
        target = unreal.Vector(x * 0.4, y * 0.4, top)
        rot = unreal.MathLibrary.find_look_at_rotation(spot.get_actor_location(), target)
        spot.set_actor_rotation(rot, False)
        lc = spot.spot_light_component
        lc.set_intensity(600.0)  # candelas; calibrado com exposicao fixa EV 1
        lc.set_editor_property("outer_cone_angle", 28.0)
        lc.set_editor_property("inner_cone_angle", 18.0)
        lc.set_editor_property("attenuation_radius", 3000.0)
        lc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)

    ppv = tagged(eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0)), "PostProcess_Arena")
    ppv.set_editor_property("unbound", True)
    settings = ppv.settings
    settings.set_editor_property("override_auto_exposure_min_brightness", True)
    settings.set_editor_property("auto_exposure_min_brightness", 1.0)
    settings.set_editor_property("override_auto_exposure_max_brightness", True)
    settings.set_editor_property("auto_exposure_max_brightness", 1.0)
    ppv.settings = settings

    fog = tagged(eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0)), "Neblina_Arena")
    fog.component.set_editor_property("fog_density", 0.02)

    # PlayerStarts frente a frente
    for i, (x, yaw) in enumerate([(-200.0, 0.0), (200.0, 180.0)]):
        ps = eas.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, 0, top + 100.0), unreal.Rotator(0, 0, yaw))
        tagged(ps, f"PlayerStart_{i+1}", folder="Luta")

    les.save_current_level()
    step(f"mapa {map_path} salvo")


# ------------------------------------------------------------------ main

def main():
    try:
        survey_skeletons()
    except Exception:
        report["errors"].append("survey_skeletons: " + traceback.format_exc())
    mats = None
    try:
        mats = build_materials()
    except Exception:
        report["errors"].append("build_materials: " + traceback.format_exc())
    try:
        build_fighter_data()
    except Exception:
        report["errors"].append("build_fighter_data: " + traceback.format_exc())
    if mats:
        try:
            build_map(mats)
        except Exception:
            report["errors"].append("build_map: " + traceback.format_exc())
    with open(REPORT, "w", encoding="utf-8") as f:
        json.dump(report, f, ensure_ascii=False, indent=1)
    unreal.log(f"[Bushido] relatorio em {REPORT} ({len(report['errors'])} erros)")


main()
