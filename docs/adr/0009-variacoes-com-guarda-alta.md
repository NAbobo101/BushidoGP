# ADR 0009 — Variações de golpe com a guarda alta segurada

- **Data:** 11/12/2026
- **Status:** Aceito

## Contexto
O controle (ADR 0002) já usa X/Y/A/B/RT para os golpes, RB/LB para as guardas, e o LT fica reservado para o clinch (Fase 2). Faltavam golpes de MMA básicos: gancho, uppercut, cotovelada e chute alto. Não há botão livre, e direção do analógico como modificador dispara variações sem querer, porque o jogador circula o tempo todo. A guarda não bloqueia golpe: golpear com a guarda alta segurada já era possível, mas não tinha efeito próprio.

## Decisão
- **Guarda alta segurada (RB / Shift) + botão = variação**, regra pura `FBushidoInputRules::ResolveVariant`:
  jab → **gancho** de esquerda; direto → **uppercut** de direita; joelhada → **cotovelada**; chute no corpo → **chute alto**. Chute baixo não muda.
- A variação é resolvida **antes** do contexto (`ResolveContextualStrike`): chute alto com o oponente caído vira tiro de meta; estando caído vira pedalada.
- Novos `EBushidoStrikeType` (`Hook`, `Uppercut`, `Elbow`, `HighKick`) no fim do enum, para não mudar os valores já gravados; abilities, tags `Ability.Strike.*` e montagens no DataAsset.
- A IA usa o mesmo caminho: perto do oponente (`Distance < PreferredRange`), uma parte dos golpes (`VariantChance`, 0,3) vira variação; o sorteio reaproveita o `PickRoll` para as lutas continuarem reproduzíveis.
- O chute alto é do repertório de todos. O kickboxing deixou de usá-lo no lugar do chute no corpo.

## Consequências
- Segurar a guarda alta e golpear troca o golpe. Isso é intencional e fica no HUD/tutorial quando existirem.
- Curtos (gancho/uppercut/cotovelada) têm menos alcance e mais dano que o jab. Teste com a animação real a 65 cm (`Bushido.Content.RealFight.CloseRange`). A cotovelada tem preparação mais longa (janela 0,20–0,34 s), porque a animação gira o quadril durante ~0,35 s.
- Testes: `Bushido.Input.Rules.Variant`, `Bushido.Input.GamepadMapping` (todo golpe alcançável), `Bushido.AI.Rules`, cenários `SC_Variacoes_Curtas` e `SC_Chute_Alto`. Auditoria técnica (`docs/ANALISE-GOLPES.md`): 88/88.
