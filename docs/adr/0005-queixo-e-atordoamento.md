# ADR 0005 — Queixo e atordoamento (Daze) separados do dano acumulado

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
O levantar usava `HeadDamage / MaxHealth` como "grogue". Como `HeadDamage` só acumula na luta (e no Grand Prix), todo levantar no fim de uma luta longa era de grogue. Além disso o João pediu que golpes na cabeça enfraqueçam as pernas até a queda, independentemente da consciência.

## Decisão
- Novo atributo GAS **`Daze` (0..1)** = atordoamento de agora; `HeadDamage` continua sendo o dano acumulado (placar, Grand Prix, direção da queda).
- **Queixo** por arquétipo (`UBushidoFighterData::Chin`, `FBushidoDazeSettings`): atordoamento por ponto de dano na cabeça, atraso e velocidade de recuperação, limiar em que as pernas começam a falhar, efeitos.
- Recupera **só em pé**, no passo fixo de 1/20 s; no chão fica congelado, e o levantar usa o atordoamento do momento da queda (previsível nos cenários).
- Acima do limiar: anda mais devagar, golpes mais lentos (frame data e animação na mesma proporção), balanço visual a partir dos pés.
- Em **1,0 as pernas cedem**: knockdown com queda tipo desabar, **sem perder a consciência que tinha**.
- Regras puras em `FBushidoDazeRules`.

## Consequências
- Testes `Bushido.Daze.*` e cenários `SC_Grogue_PernasCedem`, `SC_Grogue_Recupera`.
- O queixo vira atributo de personagem (Fase 3/4: arquétipos com queixo de ferro/vidro).
