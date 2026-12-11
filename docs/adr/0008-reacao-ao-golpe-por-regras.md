# ADR 0008 — Reação ao golpe por regras (pose procedural), não por empurrão físico

- **Data:** 11/12/2026
- **Status:** Aceito (substitui a reação física de `d749965`)

## Contexto
A reação física empurrava a parte atingida na direção do golpe: golpe no corpo jogava tronco e cabeça para trás, o que não é realista. Referência de movimento (descrições de lutas reais enviadas pelo João, usadas só como movimento, sem nomes): reto no rosto → cabeça para trás e passo atrás; cruzado/chute alto → cabeça gira para o lado e tronco inclina; uppercut → queixo sobe e depois abaixa; abdômen → tronco dobra para a frente; chute nas costelas → dobra de lado sobre o impacto; joelhada → quadril sobe, cabeça baixa; chute baixo → perna balança para trás, joelho cede; na guarda → cabeça recua poucos centímetros.

## Decisão
- Cada golpe tem uma **trajetória** (`EBushidoStrikeTrajectory`: reto, circular, ascendente, descendente) no frame data.
- `FBushidoReactionRules::Choose(região, trajetória, lado do impacto, bloqueado, dano, atordoamento)` → `FBushidoReaction` (graus de dobra para a frente, inclinação lateral, cabeça para trás/giro/inclinação, perna atingida para trás/joelho, duração, recuo em cm). Puro e testável.
- A pose é aplicada **por cima de qualquer animação** no `FBushidoFighterAnimProxy::Evaluate` (rotações em espaço do componente nos ossos da coluna, pescoço, cabeça e perna), com envelope rápido (ataque ~0,06 s) e volta suave.
- Golpes fortes recuam o lutador alguns centímetros (passo para trás), em passo fixo.
- A física fica só para a queda (ADR 0003).

## Consequências
- Testes medem a direção de cada reação com o esqueleto real (cabeça vai para a frente no golpe no corpo, para trás no reto, para o lado no cruzado; pé da perna atingida vai para trás).
- Novas reações = novas linhas na regra, não novas animações.
