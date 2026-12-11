# Análise dos golpes (medida no esqueleto, comparada com a técnica de MMA)

Gerado por `Tools/Python/audit_strikes.py`. Referência = como o golpe é feito em MMA real (biomecânica), sem nomes de lutadores ou eventos.

| Estilo | Golpe | Montagem | Nota | Impacto | Altura | Guarda | Quadril | Desliza | Volta à guarda |
|---|---|---|---|---|---|---|---|---|---|
| Base | Jab | `AM_Jab_L` | 5/7 | 0.16 s | 152 cm | 29 cm | 62° | 22 cm | não |
| Base | Cross | `AM_Cross_R` | 2/7 | 0.23 s | 137 cm | 33 cm | 137° | 61 cm | não |
| Base | BodyKick | `AM_BodyKick` | 5/7 | 0.33 s | 119 cm | 35 cm | 21° | 15 cm | sim |
| Base | LegKick | `AM_LegKick` | 4/7 | 0.3 s | 110 cm | 42 cm | 93° | 4 cm | não |
| Base | Knee | `AM_Knee_Mid` | 5/6 | 0.26 s | 102 cm | 40 cm | 0° | 4 cm | não |
| Base | SoccerKick | `AM_SoccerKick_Low` | 4/6 | 0.35 s | 30 cm | 46 cm | 4° | 14 cm | não |
| Base | Stomp | `AM_Stomp` | 4/6 | 0.4 s | 11 cm | 41 cm | 19° | 89 cm | não |
| MuayThai | LegKick | `AM_Kick_LowThai` | 6/7 | 0.3 s | 57 cm | 13 cm | 79° | 24 cm | não |
| Karate | BodyKick | `AM_Kick_Teep` | 6/7 | 0.3 s | 98 cm | 47 cm | 4° | 16 cm | sim |
| Karate | LegKick | `AM_Kick_Oblique` | 5/7 | 0.28 s | 58 cm | 26 cm | 77° | 20 cm | não |

## Base — Jab (`AM_Jab_L`)
Técnica: mao da frente reta na altura do ombro; a outra no queixo; ombro da frente sobe para proteger; pouca rotacao; recolhe pelo mesmo caminho.
- ✅ tempo ate o impacto: 0.16s (ref 0.10-0.22)
- ✅ altura do impacto: 152 cm (ref 140-175)
- ✅ guarda (mao livre no rosto): 29 cm da cabeca
- ❌ rotacao do quadril: 62 graus (ref 0-25)
- ✅ lateral do impacto: -9 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 22 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 0.54s de 0.48s

## Base — Cross (`AM_Cross_R`)
Técnica: mao de tras; quadril e ombros giram 45-90 graus; calcanhar de tras gira; peso vai para a perna da frente; a mao da frente volta ao queixo.
- ✅ tempo ate o impacto: 0.23s (ref 0.15-0.30)
- ❌ altura do impacto: 137 cm (ref 140-175)
- ❌ guarda (mao livre no rosto): 33 cm da cabeca
- ❌ rotacao do quadril: 137 graus (ref 30-90)
- ✅ lateral do impacto: 9 cm do eixo
- ❌ pelvis nao desliza (sem root motion): 61 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 0.74s de 0.82s

## Base — BodyKick (`AM_BodyKick`)
Técnica: circular nas costelas: pivo no pe de apoio, quadril vira por cima (>90 graus), canela no alvo, braco do lado que chuta desce para contrabalancar, a outra mao guarda o rosto.
- ✅ tempo ate o impacto: 0.33s (ref 0.30-0.55)
- ✅ altura do impacto: 119 cm (ref 90-130)
- ❌ guarda (mao livre no rosto): 35 cm da cabeca
- ❌ rotacao do quadril: 21 graus (ref 60-180)
- ✅ lateral do impacto: -27 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 15 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.60s de 3.97s

## Base — LegKick (`AM_LegKick`)
Técnica: chute baixo na coxa/panturrilha: pivo, quadril vira, canela desce na coxa; guarda alta.
- ✅ tempo ate o impacto: 0.30s (ref 0.25-0.45)
- ❌ altura do impacto: 110 cm (ref 30-65)
- ❌ guarda (mao livre no rosto): 42 cm da cabeca
- ✅ rotacao do quadril: 93 graus (ref 45-150)
- ✅ lateral do impacto: -20 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 4 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 1.19s de 1.10s

## Base — Knee (`AM_Knee_Mid`)
Técnica: joelho sobe com o quadril empurrando para a frente; as maos puxam a nuca/ombros do oponente (clinch) ou guardam.
- ✅ tempo ate o impacto: 0.26s (ref 0.18-0.35)
- ✅ altura do impacto: 102 cm (ref 90-135)
- ✅ rotacao do quadril: 0 graus (ref 0-60)
- ✅ lateral do impacto: -8 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 4 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 1.68s de 3.97s

## Base — SoccerKick (`AM_SoccerKick_Low`)
Técnica: tiro de meta: passo de entrada, perna balanca de tras para a frente rente a lona, peito do pe/bico na cabeca do caido.
- ✅ tempo ate o impacto: 0.35s (ref 0.30-0.55)
- ✅ altura do impacto: 30 cm (ref 5-40)
- ❌ rotacao do quadril: 4 graus (ref 20-120)
- ✅ lateral do impacto: -20 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 14 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 1.90s de 2.47s

## Base — Stomp (`AM_Stomp`)
Técnica: pisao: joelho sobe alto e o calcanhar desce na vertical sobre o corpo/cabeca do caido.
- ✅ tempo ate o impacto: 0.40s (ref 0.30-0.55)
- ✅ altura do impacto: 11 cm (ref 5-35)
- ✅ rotacao do quadril: 19 graus (ref 0-45)
- ✅ lateral do impacto: 2 cm do eixo
- ❌ pelvis nao desliza (sem root motion): 89 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 1.75s de 3.97s

## MuayThai — LegKick (`AM_Kick_LowThai`)
Técnica: chute baixo na coxa/panturrilha: pivo, quadril vira, canela desce na coxa; guarda alta.
- ✅ tempo ate o impacto: 0.30s (ref 0.25-0.45)
- ✅ altura do impacto: 57 cm (ref 30-65)
- ✅ guarda (mao livre no rosto): 13 cm da cabeca
- ✅ rotacao do quadril: 79 graus (ref 45-150)
- ✅ lateral do impacto: -33 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 24 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 2.22s de 6.63s

## Karate — BodyKick (`AM_Kick_Teep`)
Técnica: teep: joelho sobe ate a cintura, quadril empurra para a frente, sola/bola do pe na barriga, tronco inclina para tras.
- ✅ tempo ate o impacto: 0.30s (ref 0.20-0.40)
- ✅ altura do impacto: 98 cm (ref 80-120)
- ❌ guarda (mao livre no rosto): 47 cm da cabeca
- ✅ rotacao do quadril: 4 graus (ref 0-45)
- ✅ lateral do impacto: 6 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 16 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.69s de 6.63s

## Karate — LegKick (`AM_Kick_Oblique`)
Técnica: obliquo: perna da frente estica de cima para baixo no joelho do oponente, calcanhar, tronco para tras.
- ✅ tempo ate o impacto: 0.28s (ref 0.20-0.38)
- ✅ altura do impacto: 58 cm (ref 30-60)
- ✅ guarda (mao livre no rosto): 26 cm da cabeca
- ❌ rotacao do quadril: 77 graus (ref 0-60)
- ✅ lateral do impacto: 22 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 20 cm
- ❌ volta a guarda antes do fim da acao: acao termina em 2.07s de 6.63s
