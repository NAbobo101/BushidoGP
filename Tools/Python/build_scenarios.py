"""Gera os cenarios de luta em /Game/Bushido/Scenarios (UBushidoFightScenario).

Uso (editor FECHADO; fecha sozinho no fim):
  UnrealEditor.exe F:/BushidoGP/BushidoGP.uproject -ExecutePythonScript="F:/BushidoGP/Tools/Python/build_scenarios.py"
Depois:
  testes.ps1 -Filtro Bushido.Scenario      -> um teste por cenario
  no PIE: -ExecCmds="bushido.Scenario SC_Levantar_Grogue"   (repete sozinho; bushido.Scenario.Loop 0 desliga)

Este script e a fonte da verdade: edite aqui, nao no asset (o asset e sobrescrito).
Posicoes em cm a partir do centro do ringue (6x6 m entre as cordas: +-300). A = jogador, B = oponente.
Tempos das verificacoes calculados pelas regras (GetUpRules padrao, DownedDuration 4 s).
"""
import json
import traceback

import unreal

FOLDER = "/Game/Bushido/Scenarios"
DATA_A = "/Game/Bushido/Data/DA_Fighter_Greybox.DA_Fighter_Greybox"
DATA_B = "/Game/Bushido/Data/DA_Fighter_Opponent.DA_Fighter_Opponent"
REPORT = unreal.Paths.project_saved_dir() + "BushidoScenarios.json"
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

# enums (valor inteiro para EnumValue)
PHASE = {"None": 0, "Turning": 1, "Base": 2, "Rising": 3, "Unsteady": 4}
STYLE = {"Technical": 0, "Turtle": 1, "Ropes": 2}
FALL = {"Collapse": 0, "Forward": 1, "Left": 2, "Right": 3}

report = {"created": [], "errors": []}


def enum(cls, name):
    return getattr(getattr(unreal, cls), name)


def fighter(data, x, y=0.0, **kw):
    f = unreal.BushidoScenarioFighter()
    f.set_editor_property("data", unreal.load_asset(data))
    f.set_editor_property("position", unreal.Vector2D(x, y))
    for k, v in kw.items():
        f.set_editor_property(k, v)
    return f


def step(t, who, action, strike="JAB", value=0.0, **dmg):
    # dmg tambem aceita target_x/target_y (WalkTo)
    s = unreal.BushidoScenarioStep()
    s.set_editor_property("time", t)
    s.set_editor_property("fighter", who)
    s.set_editor_property("action", enum("BushidoScenarioAction", action))
    s.set_editor_property("strike", enum("BushidoStrikeType", strike))
    s.set_editor_property("value", value)
    for k, v in dmg.items():
        s.set_editor_property(k, v)
    return s


def expect(t, who, check, desc, value=0.0, enum_value=0):
    e = unreal.BushidoScenarioExpect()
    e.set_editor_property("time", t)
    e.set_editor_property("fighter", who)
    e.set_editor_property("check", enum("BushidoScenarioCheck", check))
    e.set_editor_property("value", value)
    e.set_editor_property("enum_value", enum_value)
    e.set_editor_property("description", desc)
    return e


def scenario(name, title, desc, a, b, steps, expects, duration, camera="SIDE", known_issue=""):
    path = f"{FOLDER}/{name}"
    asset = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
    if not asset:
        fac = unreal.DataAssetFactory()
        fac.set_editor_property("data_asset_class", unreal.BushidoFightScenario)
        asset = AT.create_asset(name, FOLDER, unreal.BushidoFightScenario, fac)
    asset.set_editor_property("title", title)
    asset.set_editor_property("description", desc)
    asset.set_editor_property("a", a)
    asset.set_editor_property("b", b)
    asset.set_editor_property("steps", steps)
    asset.set_editor_property("expects", expects)
    asset.set_editor_property("duration", duration)
    asset.set_editor_property("camera", enum("BushidoScenarioCamera", camera))
    asset.set_editor_property("known_issue", known_issue)
    EAL.save_loaded_asset(asset)
    report["created"].append(name)


def build():
    if not EAL.does_directory_exist(FOLDER):
        EAL.make_directory(FOLDER)

    # ---------------------------------------------------------------- golpes de chao
    scenario("SC_Pisao", "Pisao no caido",
             "B comeca caido (cabeca, desaba para tras). A anda ate o corpo e aperta chute baixo: vira pisao.",
             fighter(DATA_A, -60), fighter(DATA_B, 40, head_damage=30.0, start_downed=True),
             [step(0.3, 0, "APPROACH", value=60.0), step(1.6, 0, "FACE"), step(1.7, 0, "BUTTON", "LEG_KICK")],
             [expect(0.2, 1, "DOWNED", "B esta caido"),
              expect(3.0, 1, "HEALTH_BELOW", "o pisao acertou o caido", value=20.0)],
             3.5, camera="CLOSE")

    scenario("SC_Soco_No_Caido", "Soco de cima no caido (ADR 0010)",
             "B comeca caido. A anda ate o corpo e aperta jab duas vezes: viram socos de cima (agacha e desce o punho).",
             fighter(DATA_A, -60), fighter(DATA_B, 40, head_damage=30.0, start_downed=True),
             [step(0.3, 0, "APPROACH", value=55.0), step(1.6, 0, "FACE"), step(1.7, 0, "BUTTON", "JAB"),
              step(2.9, 0, "BUTTON", "CROSS")],
             [expect(0.2, 1, "DOWNED", "B esta caido"),
              expect(2.8, 1, "HEALTH_BELOW", "o primeiro soco de cima acertou o caido", value=20.0),
              expect(3.7, 1, "HEALTH_BELOW", "os dois socos acertaram antes de levantar (8 + 8)", value=12.0)],
             4.3, camera="CLOSE")

    scenario("SC_TiroDeMeta", "Tiro de meta no caido",
             "B comeca caido. A anda ate o corpo e aperta chute no corpo: vira tiro de meta.",
             fighter(DATA_A, -60), fighter(DATA_B, 40, head_damage=30.0, start_downed=True),
             [step(0.3, 0, "APPROACH", value=80.0), step(1.6, 0, "FACE"), step(1.7, 0, "BUTTON", "BODY_KICK")],
             [expect(0.2, 1, "DOWNED", "B esta caido"),
              expect(3.0, 1, "HEALTH_BELOW", "o tiro de meta acertou o caido", value=20.0)],
             3.5, camera="CLOSE",
             known_issue="")

    # ---------------------------------------------------------------- levantar (ADR 0004)
    scenario("SC_Levantar_Costas", "Levantar de costas (inteiro)",
             "B cai de costas com pouco dano na cabeca: technical stand-up rapido.",
             fighter(DATA_A, -150), fighter(DATA_B, 60, head_damage=20.0, daze=0.2, start_downed=True),
             [],
             [expect(0.2, 1, "FALL_KIND", "queda: desaba (cabeca)", enum_value=FALL["Collapse"]),
              expect(4.3, 1, "GET_UP_STYLE", "estilo technical stand-up", enum_value=STYLE["Technical"]),
              expect(4.3, 1, "GET_UP_PHASE", "virando aos 4,3 s", enum_value=PHASE["Turning"]),
              expect(5.0, 1, "GET_UP_PHASE", "na base aos 5,0 s", enum_value=PHASE["Base"]),
              expect(5.0, 1, "DOWNED", "na base ainda conta como caido"),
              expect(5.7, 1, "GET_UP_PHASE", "subindo aos 5,7 s", enum_value=PHASE["Rising"]),
              expect(5.7, 1, "NOT_DOWNED", "subindo ja nao conta como caido"),
              expect(6.5, 1, "GET_UP_PHASE", "instavel aos 6,5 s", enum_value=PHASE["Unsteady"]),
              expect(7.3, 1, "GET_UP_PHASE", "firme aos 7,3 s", enum_value=PHASE["None"]),
              # o visual acompanha a regra (altura do quadril do corpo, nao so o estado)
              expect(3.5, 1, "PELVIS_BELOW", "visual: deitado antes de levantar", value=40.0),
              expect(5.1, 1, "PELVIS_BELOW", "visual: agachado na base", value=70.0),
              expect(5.1, 1, "PELVIS_ABOVE", "visual: saiu da lona na base", value=25.0),
              expect(6.6, 1, "PELVIS_ABOVE", "visual: de pe quando instavel", value=85.0)],
             7.6, camera="CLOSE")

    scenario("SC_Levantar_Brucos", "Levantar de brucos (quatro apoios)",
             "B cai para a frente (barriga): fica de brucos e levanta por quatro apoios.",
             fighter(DATA_A, -150), fighter(DATA_B, 60, body_damage=30.0, start_downed=True),
             [],
             [expect(0.2, 1, "FALL_KIND", "queda: para a frente (barriga)", enum_value=FALL["Forward"]),
              expect(4.3, 1, "GET_UP_STYLE", "estilo quatro apoios", enum_value=STYLE["Turtle"]),
              expect(4.9, 1, "TURTLE", "de quatro apoios na base"),
              expect(4.9, 1, "DOWNED", "de quatro ainda conta como caido"),
              expect(5.5, 1, "GET_UP_PHASE", "subindo aos 5,5 s", enum_value=PHASE["Rising"]),
              expect(6.7, 1, "GET_UP_PHASE", "firme aos 6,7 s", enum_value=PHASE["None"])],
             7.0, camera="CLOSE")

    scenario("SC_Levantar_Grogue", "Levantar grogue (tropeca)",
             "B com muito dano na cabeca: levanta devagar, tenta subir, as pernas nao seguram e volta para a base.",
             fighter(DATA_A, -200), fighter(DATA_B, 0, head_damage=90.0, daze=0.9, start_downed=True),
             [],
             [expect(4.5, 1, "GET_UP_PHASE", "virando devagar", enum_value=PHASE["Turning"]),
              expect(5.5, 1, "GET_UP_PHASE", "na base", enum_value=PHASE["Base"]),
              expect(6.4, 1, "GET_UP_PHASE", "tenta subir", enum_value=PHASE["Rising"]),
              expect(7.2, 1, "GET_UP_PHASE", "tropeca e volta para a base", enum_value=PHASE["Base"]),
              expect(7.2, 1, "DOWNED", "de volta ao chao"),
              expect(7.6, 1, "PELVIS_BELOW", "visual: agachado de novo depois do tropeco", value=70.0),
              expect(3.5, 1, "PELVIS_BELOW", "visual: deitado", value=40.0),
              expect(10.0, 1, "PELVIS_ABOVE", "visual: de pe quando instavel", value=85.0),
              expect(8.4, 1, "GET_UP_PHASE", "sobe de novo", enum_value=PHASE["Rising"]),
              expect(9.6, 1, "GET_UP_PHASE", "instavel por mais tempo", enum_value=PHASE["Unsteady"]),
              expect(10.9, 1, "GET_UP_PHASE", "firme", enum_value=PHASE["None"])],
             11.2, camera="CLOSE")

    scenario("SC_Levantar_Cordas", "Levantar grogue nas cordas",
             "B grogue cai perto das cordas e levanta apoiado nelas.",
             fighter(DATA_A, 0), fighter(DATA_B, 200, head_damage=60.0, daze=0.6, start_downed=True),
             [],
             [expect(4.3, 1, "GET_UP_STYLE", "estilo cordas", enum_value=STYLE["Ropes"])],
             8.0, camera="SIDE")

    # ---------------------------------------------------------------- queda
    scenario("SC_Queda_PernaDireita", "Queda pela perna direita",
             "B com a perna direita destruida e quase sem consciencia leva um jab: tomba para a direita.",
             fighter(DATA_A, -45), fighter(DATA_B, 45, health=3.0, leg_right_damage=60.0),
             [step(0.2, 0, "BUTTON", "JAB")],
             [expect(1.2, 1, "DOWNED", "o jab derrubou"),
              expect(1.8, 1, "PELVIS_BELOW", "visual: ja esta deitado ~1,4 s depois do golpe", value=40.0),
              expect(1.2, 1, "FALL_KIND", "tombou para a direita (perna)", enum_value=FALL["Right"])],
             3.0, camera="SIDE")

    # ---------------------------------------------------------------- atordoamento (queixo)
    scenario("SC_Grogue_PernasCedem", "Pernas cedem (atordoamento)",
             "B ja grogue (0,7) leva tres jabs: as pernas cedem e ele desaba com consciencia sobrando.",
             fighter(DATA_A, -45), fighter(DATA_B, 45, daze=0.7),
             [step(0.2, 0, "BUTTON", "JAB"), step(1.0, 0, "BUTTON", "JAB"), step(1.8, 0, "BUTTON", "JAB")],
             [expect(0.1, 1, "DAZE_ABOVE", "comeca grogue", value=0.6),
              expect(2.8, 1, "DOWNED", "as pernas cederam"),
              expect(2.8, 1, "FALL_KIND", "desabou (cabeca)", enum_value=FALL["Collapse"]),
              expect(2.8, 1, "HEALTH_ABOVE", "caiu com consciencia sobrando", value=50.0),
              expect(4.0, 1, "PELVIS_BELOW", "visual: deitado", value=40.0)],
             4.5, camera="SIDE")

    scenario("SC_Grogue_Recupera", "Clareia em pe",
             "B grogue (0,6) sem levar golpe: depois de 2 s comeca a clarear e volta a andar normal.",
             fighter(DATA_A, -150), fighter(DATA_B, 50, daze=0.6),
             [],
             [expect(1.5, 1, "DAZE_ABOVE", "ainda grogue antes do atraso", value=0.59),
              expect(6.0, 1, "DAZE_BELOW", "clareou abaixo do limiar das pernas", value=0.35)],
             6.5, camera="SIDE")

    # ---------------------------------------------------------------- reacao ao golpe (fisica)
    scenario("SC_Reacao_Golpes", "Reacao fisica a cada golpe",
             "A acerta direto (cabeca), chute no corpo, chute baixo e um jab bloqueado: cada parte reage do seu jeito.",
             fighter(DATA_A, -45), fighter(DATA_B, 45),
             [step(0.2, 0, "BUTTON", "CROSS"), step(1.4, 0, "BUTTON", "BODY_KICK"), step(2.8, 0, "BUTTON", "LEG_KICK"),
              step(4.0, 1, "GUARD_HIGH"), step(4.2, 0, "BUTTON", "JAB"), step(5.0, 1, "GUARD_OFF")],
             [expect(1.2, 1, "HEALTH_BELOW", "direto acertou", value=100.0),
              expect(5.3, 1, "NOT_DOWNED", "continua em pe depois das reacoes")],
             5.5, camera="CLOSE")

    # ---------------------------------------------------------------- cordas
    scenario("SC_Cordas_Cede", "Cordas cedem e devolvem",
             "B anda de costas contra as cordas: elas cedem no maximo 25 cm alem da linha e empurram de volta quando ele para.",
             fighter(DATA_A, 0), fighter(DATA_B, 200),
             [step(0.2, 1, "WALK_TO", value=2.0, target_x=400.0, target_y=0.0)],
             [expect(1.8, 1, "AGAINST_ROPES", "encostado nas cordas"),
              expect(1.8, 1, "ROPE_DISTANCE_ABOVE", "a corda segurou (centro a no maximo 25 cm alem do contato)", value=12.0),
              expect(4.0, 1, "NOT_AGAINST_ROPES", "a corda devolveu para dentro")],
             4.5, camera="SIDE")

    # ---------------------------------------------------------------- estilos de luta (chutes)
    scenario("SC_Estilos_Chutes", "Chutes por estilo: Muay Thai x Karate",
             "A (Muay Thai) da chute baixo na coxa e chute no corpo; depois B (Karate) responde com chute obliquo e teep.",
             fighter(DATA_A, -45), fighter(DATA_B, 45),
             [step(0.3, 0, "BUTTON", "LEG_KICK"), step(2.0, 0, "BUTTON", "BODY_KICK"),
              step(3.8, 1, "BUTTON", "LEG_KICK"), step(5.5, 1, "BUTTON", "BODY_KICK")],
             [expect(3.5, 1, "HEALTH_BELOW", "os chutes do Muay Thai acertaram (8 + 11)", value=85.0),
              expect(7.2, 0, "HEALTH_BELOW", "os chutes do Karate acertaram (7 + 9)", value=88.0)],
             7.5, camera="CLOSE")

    # ---------------------------------------------------------------- IA
    scenario("SC_IA_x_IA", "IA contra IA",
             "Os dois lutadores controlados pela IA (UBushidoFighterBrain): encurtam, golpeiam, defendem, recuam sem gas.",
             fighter(DATA_A, -120, ai=True), fighter(DATA_B, 120, ai=True),
             [],
             [expect(15.0, 0, "HEALTH_BELOW", "A apanhou", value=100.0),
              expect(15.0, 1, "HEALTH_BELOW", "B apanhou", value=100.0)],
             16.0, camera="SIDE")

    # ---------------------------------------------------------------- em pe
    scenario("SC_Combo_Buffer", "Jab + direto pelo buffer",
             "A aperta jab e, antes de terminar, o direto: o direto sai pelo buffer.",
             fighter(DATA_A, -45), fighter(DATA_B, 45),
             [step(0.2, 0, "BUTTON", "JAB"), step(0.45, 0, "BUTTON", "CROSS")],
             [expect(2.0, 1, "HEALTH_BELOW", "jab (5) + direto (9) acertaram", value=88.0)],
             2.5, camera="SIDE")

    # Variacoes com a guarda alta segurada (ADR 0009), pelo caminho do controle.
    scenario("SC_Variacoes_Curtas", "Gancho, uppercut e cotovelada (guarda alta + botao)",
             "A segura a guarda alta e aperta jab (gancho), direto (uppercut) e joelhada (cotovelada) a curta distancia.",
             fighter(DATA_A, -32), fighter(DATA_B, 32),
             [step(0.1, 0, "GUARD_HIGH"), step(0.2, 0, "BUTTON", "JAB"), step(1.4, 0, "BUTTON", "CROSS"),
              step(2.6, 0, "BUTTON", "KNEE"), step(3.8, 0, "GUARD_OFF")],
             [expect(1.3, 1, "HEALTH_BELOW", "o gancho acertou (10)", value=95.0),
              expect(4.0, 1, "HEALTH_BELOW", "gancho + uppercut + cotovelada acertaram (10 + 11 + 13)", value=75.0)],
             4.5, camera="SIDE")

    scenario("SC_Chute_Alto", "Chute alto (guarda alta + chute no corpo)",
             "A segura a guarda alta e aperta o chute no corpo: sai o chute alto na cabeca.",
             fighter(DATA_A, -45), fighter(DATA_B, 45),
             [step(0.1, 0, "GUARD_HIGH"), step(0.2, 0, "BUTTON", "BODY_KICK"), step(1.8, 0, "GUARD_OFF")],
             [expect(1.8, 1, "HEALTH_BELOW", "o chute alto acertou (15)", value=90.0)],
             2.2, camera="SIDE")

    scenario("SC_Joelhada", "Joelhada a media distancia",
             "A da joelhada a 90 cm.",
             fighter(DATA_A, -45), fighter(DATA_B, 45),
             [step(0.2, 0, "BUTTON", "KNEE")],
             [expect(1.5, 1, "HEALTH_BELOW", "a joelhada acertou", value=100.0)],
             2.0, camera="SIDE",
             known_issue="")


try:
    build()
except Exception:
    report["errors"].append(traceback.format_exc())
with open(REPORT, "w", encoding="utf-8") as f:
    json.dump(report, f, ensure_ascii=False, indent=1)
unreal.log(f"[Bushido] cenarios: {len(report['created'])} criados, {len(report['errors'])} erros")
