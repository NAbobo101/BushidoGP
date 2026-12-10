# ADR 0002 — Controle (gamepad) como esquema principal

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
O jogo será jogado principalmente no controle. O mapeamento inicial veio do teclado: pisão no clique do analógico (R3), D-pad sem uso, analógico sem zona morta, sem buffer de comandos nem vibração. Com 8 golpes, mais guarda alta e baixa, e o clinch/grappling chegando na Fase 2, os botões acabam.

## Decisão
- **Layout** (`FBushidoDefaultInput::Build`, criado em tempo de execução enquanto não houver IMC em asset):
  - Analógico esquerdo (zona morta radial 0,25) **e** D-pad: mover em relação ao oponente.
  - RB segurado: guarda alta · LB segurado: guarda baixa (indicador segura, polegar golpeia).
  - X: jab · Y: direto · A: chute baixo · B: chute no corpo · RT: joelhada.
  - **LT livre** para clinch/grappling (Fase 2).
- **Botões contextuais** (`FBushidoInputRules::ResolveContextualStrike`): com o oponente caído, A vira **pisão** e B vira **tiro de meta**; estando caído, qualquer chute vira **pedalada**. Os 8 golpes cabem em 5 botões. Sem contexto válido, o golpe não sai (não troca por outro golpe que gastaria stamina à toa).
- **Buffer de comando** de 0,2 s (`UBushidoFighterData::InputBufferWindow`): o golpe apertado durante outro sai assim que o lutador fica livre; o último botão vence; o golpe vencido é descartado.
- **Vibração** proporcional ao dano (`HitRumbleIntensity`): quem apanha sente mais; bloqueado vibra menos; knockdown dá um pulso longo.
- Teclado continua mapeado como alternativa (WASD, Shift/Ctrl, J K Q L E, F/V atalhos de chão).

## Consequências
- Teste `Bushido.Input.GamepadMapping` garante: nenhum botão faz duas coisas, todo golpe é alcançável no controle (direto ou por contexto), LT livre, zona morta presente.
- Quando o mapeamento for para asset (IMC + remapeamento pelo jogador), estes testes passam a validar o asset.
