# ADR 0004 — Levantar por regras (fases), não por animação pronta

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
Com a queda por física (ADR 0003), cada queda termina numa pose diferente, e quase não há animações de levantar prontas (só o technical stand-up do Motifect, que parte sentado). O João quer que o levantar dependa do estado do lutador.

## Decisão
- `FBushidoGetUpRules::Plan` (puro, determinístico) gera uma sequência de fases: **Turning → Base → (tropeço: Rising curto → Base) → Rising → Unsteady**.
- **Estilo**: de costas → technical stand-up; de bruços → quatro apoios (`State.TurtlePosition`); grogue e perto das cordas → apoiado nas cordas (mais lento). A orientação vem do **plano de queda** (para a frente = de bruços), não da física.
- **Tempos** (`FBushidoGetUpSettings` no DataAsset) multiplicados por cabeça (grogue), pior perna e falta de stamina; o tempo instável cresce com a cabeça; muito grogue tropeça uma vez. A perna menos machucada sustenta a subida (`SupportSide`).
- **Vulnerabilidade**: Turning e Base contam como caído (tiro de meta e pisão valem; na Base a área de acerto é um tronco baixo); pedalada só deitado ou sentado na base de costas; Rising (`State.GetUp.Rising`) não golpeia, não defende, não anda; Unsteady (`State.GetUp.Unsteady`) golpeia e anda a `UnsteadySpeed`.
- **Visual**: física → animação por peso; a animação de levantar escolhida (`GetUpVariants`) é esticada para durar até o fim da subida. Poses-chave por fase com física ativa ficam para a próxima etapa.

## Consequências
- Testes `Bushido.GetUp.*` (estilo, tempos, tropeço, determinismo, vulnerabilidade).
- `HeadDamage` só acumula: no fim de uma luta longa todo levantar é "grogue". Rever com recuperação entre rounds / decaimento (balanceamento).
