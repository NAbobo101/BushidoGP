# ADR 0006 — Árbitro e juízes como regras puras + UObject sem GameMode

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
O GDD pede relógio assimétrico 10/5/5 (com tempo acelerado opcional), cartão amarelo por passividade, julgamento global (sem 10-9) e reset de centro quando a luta trava nas cordas. As animações de árbitro ainda não existem (BACKLOG A7), mas as regras não dependem delas.

## Decisão
- Regras puras em `Referee/BushidoMatchRules.*`: `FBushidoMatchClock` (rounds e intervalo por dados, `TimeScale`), `FBushidoRefereeRules` (medidor de passividade com tolerância → advertência → cartão; depois de cada intervenção o medidor zera e a tolerância recomeça; pontuação = dano ponderado + knockdowns + "quase encerrou" + iniciativa − cartões; sempre há vencedor; reset de centro mantendo a posição relativa).
- `UBushidoReferee` (UObject): assina os eventos do lutador (`OnStrikeThrown`, `OnHitReceived`, `OnDowned`, `OnKnockedOut`), avança em passo fixo (1/20 s), põe os lutadores em `State.RoundBreak` no intervalo e no fim e transmite a decisão. Não depende de GameMode: os testes criam um com dois lutadores.
- `ABushidoGameMode` cria o árbitro quando há oponente (`bUseReferee`, `MatchSettings`).
- Dano para os juízes: cabeça ×1,5, corpo ×1, perna ×0,8. "Quase encerrou" = deixar o oponente com atordoamento ≥ 0,8.

## Consequências
- Testes `Bushido.Referee.*`. Pesos e tempos são dados (`FBushidoMatchSettings`) para balancear depois.
- O árbitro visual (MetaHuman, animações, IA de posicionamento) entra por cima desta lógica (Fase 2/3).
