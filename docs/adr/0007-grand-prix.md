# ADR 0007 — Grand Prix numa noite com dano persistente e luta reserva

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
O GDD define o modo Grand Prix: chave de 8 numa noite, com o dano levado de uma luta para a próxima.

## Decisão
- `FBushidoGrandPrix` (puro, determinístico, `Tournament/`): titulares na ordem da chave (0×1, 2×3, 4×5, 6×7), quartas → semis → final; até 2 reservas fazem a **luta reserva** antes das semis.
- Dano persistente (cabeça, corpo, cada perna) somado ao fim de cada luta, com recuperação de vestiário (`RecoveryBetweenBouts`, 30%).
- Médico: com dano na cabeça ≥ `WithdrawHeadDamage` (140) ou numa perna ≥ `WithdrawLegDamage` (90), o classificado sai e o vencedor da luta reserva entra; as semis só são montadas depois da luta reserva.
- `ABushidoFighter::ApplyPersistentDamage` faz o lutador entrar machucado (cabeça também abre o queixo: atordoamento inicial até 0,3).

## Consequências
- Testes `Bushido.GrandPrix.*`, incluindo uma noite inteira com lutas de IA. Falta a camada de jogo (menu, sequência de lutas no mapa, entradas) e o Carreira/Dojo (Fase 4).
