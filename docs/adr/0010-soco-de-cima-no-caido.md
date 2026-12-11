# ADR 0010 — Soco de cima no caído pelo contexto do soco

- **Data:** 11/12/2026
- **Status:** Aceito

## Contexto
As regras da era de ouro permitem golpear o oponente caído: tiro de meta, pisão e socos de cima. Os dois primeiros saíam pelo contexto dos chutes (ADR 0002). Com o oponente caído, os socos saíam em pé e não acertavam (`CanHitTarget`). Não existia animação pronta de soco em pé sobre o caído (BACKLOG A3).

## Decisão
- Novo `EBushidoStrikeType::GroundPunch` (trajetória descendente, só contra caído, cabeça, 8 de dano, 9 de stamina, alcance 65 cm).
- **Contexto:** com o oponente caído, jab, direto, gancho e uppercut viram `GroundPunch` (`ResolveContextualStrike`). A cotovelada continua cotovelada (não acerta caído), até existir a cotovelada no chão.
- A animação é feita no Blender por script (`Tools/Blender/build_ground_punch.py`). Ela parte da pose de guarda do `front_kick`: o quadril desce 42 cm, o tronco inclina 45°, os pés ficam plantados por IK, o punho de trás arma perto da orelha e desce até ~38 cm da lona, 59 cm à frente, e a outra mão fica na guarda.
- A IA, na finalização, sorteia entre pisão, tiro de meta e soco.

## Consequências
- Mais barato e mais fraco que pisão (14) e tiro de meta (18), porém rápido: serve para manter a pressão no caído.
- Testes: `Bushido.Input.Rules.ContextualStrike`, `Bushido.Input.World.ContextualGroundStrikes` (botão do jab no caído tira 8), `Bushido.Content.RealFight.GroundGame` (animação real), `Bushido.AI.Rules` e cenário `SC_Soco_No_Caido`.
- O ground-and-pound **montado** (montada/guarda) fica para a Fase 2, junto com as posições de solo.
