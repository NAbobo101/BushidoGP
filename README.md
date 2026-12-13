# BUSHIDO GP

An MMA / vale-tudo fighting game inspired by the golden era of Japanese events in the 2000s: a white five-rope ring, a one-night Grand Prix, openweight fights, soccer kicks and stomps. Built with **Unreal Engine 5.8 and C++**, using the **Gameplay Ability System (GAS)**.

## What's in this repository

Only the project's code and configuration. The `Content/` folder (MetaHumans, animations, VFX and third-party sounds from Fab) is not included, because those assets are licensed in a way that does not allow redistribution. Credits are listed in [`docs/CREDITOS-E-LICENCAS.md`](docs/CREDITOS-E-LICENCAS.md).

| Folder | Contents |
|---|---|
| `Source/BushidoGP/Public`, `Private` | The game's C++ module |
| `…/Combat` | Strikes as Gameplay Abilities, stamina cost, damage, falls, daze, hit reactions and rule-based get-ups |
| `…/Fighters` | Fighter, vitals AttributeSet, fighter data and opponent AI |
| `…/Animation` | Fighter and retarget AnimInstances |
| `…/Referee`, `…/Match` | Fight rules, referee and judges; GameMode, ring ropes, broadcast camera |
| `…/Tournament` | Grand Prix with persistent damage and a reserve bout |
| `…/Input`, `…/UI` | Enhanced Input (gamepad first) and HUD |
| `…/Tests` | Automated tests (Unreal Automation Framework) |
| `docs/GDD.md` | Game design document (Portuguese) |
| `docs/adr/` | Architecture decision records, ADR 0001 to 0010 (Portuguese) |
| `Tools/` | Editor and Blender Python scripts (ring, strike animations) |

## Building

Requires Unreal Engine 5.8 and Visual Studio 2026 with MSVC 14.50 (see [ADR 0001](docs/adr/0001-versao-engine.md)).

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" BushidoGPEditor Win64 Development -Project="%CD%\BushidoGP.uproject" -WaitMutex
```

Tests are under *Session Frontend → Automation*, filter `Bushido`. The `Bushido.Content` tests need the assets from the `Content/` folder, which are not included here.
