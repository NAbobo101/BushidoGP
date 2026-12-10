# ADR 0003 — Queda por física guiada pelo dano, com regra determinística

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
Animações de queda prontas não servem: as do template (`MM_Death_*`) param no meio da queda (contam com ragdoll), e uma animação fixa cai sempre igual. O João quer que **o corpo reaja ao dano acumulado**: pancadas na cabeça amolecem as pernas até ele desabar, dano numa perna derruba para o lado dela, dano na barriga dobra o corpo para a frente.
O jogo terá rollback (Fase 4), e a física da engine (Chaos) não é determinística.

## Decisão
1. **Plano de queda puro e determinístico** (`FBushidoFallRules::Plan`) a partir do perfil de dano: cabeça, corpo, perna esquerda, perna direita (o lado da perna sai do ponto de impacto) e direção do último golpe. Ele dá a **direção** da queda (soma ponderada: cabeça → para onde o golpe empurra, corpo → frente, perna → lado dela) e o **tipo** (desabar, frente, esquerda, direita), que define a ordem em que os músculos cedem.
2. **Visual por física**: `UPhysicalAnimationComponent` sobre o physics asset do Manny (o MetaHuman copia pelo retarget). A força de cada grupo (pernas, perna machucada, coluna, braços, cabeça) cai em sequência conforme o tipo, mais um impulso na direção do plano.
3. **Regra pelo corpo de referência**: enquanto caído, área de acerto e distância usam um segmento deitado na lona, da posição dos pés até `BodyLength` na direção do plano (`FBushidoFallSettings`). Não usam os ossos da física, e assim as duas máquinas calculam a mesma coisa. A física cai perto dele por construção (impulso na mesma direção), e um teste mede a distância.
4. **Levantar por variações** (`GetUpVariants` no DataAsset): escolhe pela orientação do corpo (barriga para cima ou para baixo) e acelera ou desacelera pelo dano na cabeça (grogue levanta mais devagar). A física sai por blend de peso (física → animação).
5. Sem physics asset, ou com `bPhysicsFall` desligado, usa a montagem de knockdown como reserva.

## Consequências
- Testes puros do plano e da escolha de levantada; testes com física medem a direção real da queda.
- Pendente: camada "grogue" em pé (pernas cedendo antes de cair) e animações de levantar de bruços e de lado (BACKLOG A6).
