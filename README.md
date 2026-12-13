# BUSHIDO GP

Jogo de MMA/vale-tudo inspirado na era de ouro dos eventos japoneses dos anos 2000: ringue branco de cinco cordas, Grand Prix numa noite só, lutas openweight, tiros de meta e pisões. Feito em **Unreal Engine 5.8 com C++** e **Gameplay Ability System (GAS)**.

## O que tem aqui

Só o código e a configuração do projeto. A pasta `Content/` (MetaHumans, animações, VFX e sons de terceiros da Fab) não está no repositório, porque esses assets têm licença que não permite redistribuição. Os créditos estão em [`docs/CREDITOS-E-LICENCAS.md`](docs/CREDITOS-E-LICENCAS.md).

| Pasta | Conteúdo |
|---|---|
| `Source/BushidoGP/Public`, `Private` | Módulo C++ do jogo |
| `…/Combat` | Golpes como Gameplay Abilities, custo de stamina, dano, queda, atordoamento, reação ao golpe e levantar por regras |
| `…/Fighters` | Lutador, AttributeSet de vitais, dados do lutador e IA do oponente |
| `…/Animation` | AnimInstances do lutador e do retarget |
| `…/Referee`, `…/Match` | Regras da luta, árbitro e juízes; GameMode, cordas do ringue, câmera de transmissão |
| `…/Tournament` | Grand Prix com dano persistente e luta reserva |
| `…/Input`, `…/UI` | Enhanced Input (controle primeiro) e HUD |
| `…/Tests` | Testes automatizados (Automation Framework da Unreal) |
| `docs/GDD.md` | Documento de design |
| `docs/adr/` | Registros de decisões de arquitetura (ADR 0001 a 0010) |
| `Tools/` | Scripts Python do editor e do Blender (ringue, animações de golpe) |

## Compilar

Requer Unreal Engine 5.8 e Visual Studio 2026 com MSVC 14.50 (ver [ADR 0001](docs/adr/0001-versao-engine.md)).

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" BushidoGPEditor Win64 Development -Project="%CD%\BushidoGP.uproject" -WaitMutex
```

Os testes ficam em *Session Frontend → Automation*, no filtro `Bushido`. Os testes `Bushido.Content` precisam dos assets da pasta `Content/`, que não estão aqui.
