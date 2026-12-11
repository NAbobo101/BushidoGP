# Análise dos golpes (medida no esqueleto, comparada com a técnica de MMA)

Gerado por `Tools/Python/audit_strikes.py`. Referência = como o golpe é feito em MMA real (biomecânica), sem nomes de lutadores ou eventos.

| Estilo | Golpe | Montagem | Nota | Impacto | Altura | Guarda | Quadril | Desliza | Volta à guarda |
|---|---|---|---|---|---|---|---|---|---|
| Base | Jab | `AM_Jab_L` | 7/7 | 0.16 s | 152 cm | 21 cm | 22° | 10 cm | sim |
| Base | Cross | `AM_Cross_R` | 7/7 | 0.23 s | 146 cm | 21 cm | 80° | 7 cm | sim |
| Base | BodyKick | `AM_BodyKick` | 7/7 | 0.33 s | 119 cm | 21 cm | 91° | 10 cm | sim |
| Base | LegKick | `AM_Kick_LowThai` | 7/7 | 0.3 s | 57 cm | 20 cm | 90° | 13 cm | sim |
| Base | Knee | `AM_Knee_Mid` | 6/6 | 0.26 s | 102 cm | 40 cm | 0° | 4 cm | sim |
| Base | SoccerKick | `AM_SoccerKick_Low` | 6/6 | 0.35 s | 27 cm | 46 cm | 33° | 13 cm | sim |
| Base | Stomp | `AM_Stomp_Down` | 6/6 | 0.4 s | 20 cm | 21 cm | 34° | 10 cm | sim |
| Base | Hook | `AM_Hook_L` | 7/7 | 0.23 s | 144 cm | 21 cm | 46° | 5 cm | sim |
| Base | Uppercut | `AM_Uppercut_R` | 7/7 | 0.23 s | 151 cm | 21 cm | 67° | 10 cm | sim |
| Base | Elbow | `AM_Elbow_R` | 7/7 | 0.27 s | 138 cm | 21 cm | 47° | 5 cm | sim |
| Base | GroundPunch | `AM_Ground_Punch` | 7/7 | 0.26 s | 38 cm | 21 cm | 0° | 6 cm | sim |
| Base | HighKick | `AM_Kick_HeadRound` | 7/7 | 0.39 s | 149 cm | 21 cm | 96° | 13 cm | sim |
| Karate | BodyKick | `AM_Kick_Teep` | 7/7 | 0.3 s | 100 cm | 21 cm | 0° | 12 cm | sim |
| Karate | LegKick | `AM_Kick_Oblique` | 7/7 | 0.28 s | 56 cm | 21 cm | 53° | 12 cm | sim |

## Base — Jab (`AM_Jab_L`)
Técnica: mao da frente reta na altura do ombro; a outra no queixo; ombro da frente sobe para proteger; pouca rotacao; recolhe pelo mesmo caminho.
- ✅ tempo ate o impacto: 0.16s (ref 0.10-0.22)
- ✅ altura do impacto: 152 cm (ref 140-175)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 22 graus (ref 0-25)
- ✅ lateral do impacto: 15 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 10 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 0.54s de 4.15s

## Base — Cross (`AM_Cross_R`)
Técnica: mao de tras; quadril e ombros giram 45-90 graus; calcanhar de tras gira; peso vai para a perna da frente; a mao da frente volta ao queixo.
- ✅ tempo ate o impacto: 0.23s (ref 0.15-0.30)
- ✅ altura do impacto: 146 cm (ref 140-175)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 80 graus (ref 30-90)
- ✅ lateral do impacto: -27 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 7 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 0.74s de 4.15s

## Base — BodyKick (`AM_BodyKick`)
Técnica: circular nas costelas: pivo no pe de apoio, quadril vira por cima (>90 graus), canela no alvo, braco do lado que chuta desce para contrabalancar, a outra mao guarda o rosto.
- ✅ tempo ate o impacto: 0.33s (ref 0.30-0.55)
- ✅ altura do impacto: 119 cm (ref 90-130)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 91 graus (ref 60-180)
- ✅ lateral do impacto: -27 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 10 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.60s de 6.63s

## Base — LegKick (`AM_Kick_LowThai`)
Técnica: chute baixo na coxa/panturrilha: pivo, quadril vira, canela desce na coxa; guarda alta.
- ✅ tempo ate o impacto: 0.30s (ref 0.25-0.45)
- ✅ altura do impacto: 57 cm (ref 30-65)
- ✅ guarda (mao livre no rosto): 20 cm da cabeca
- ✅ rotacao do quadril: 90 graus (ref 45-150)
- ✅ lateral do impacto: -26 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 13 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 2.22s de 6.63s

## Base — Knee (`AM_Knee_Mid`)
Técnica: joelho sobe com o quadril empurrando para a frente; as maos puxam a nuca/ombros do oponente (clinch) ou guardam.
- ✅ tempo ate o impacto: 0.26s (ref 0.18-0.35)
- ✅ altura do impacto: 102 cm (ref 90-135)
- ✅ rotacao do quadril: 0 graus (ref 0-60)
- ✅ lateral do impacto: -8 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 4 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.68s de 6.63s

## Base — SoccerKick (`AM_SoccerKick_Low`)
Técnica: tiro de meta: passo de entrada, perna balanca de tras para a frente rente a lona, peito do pe/bico na cabeca do caido.
- ✅ tempo ate o impacto: 0.35s (ref 0.30-0.55)
- ✅ altura do impacto: 27 cm (ref 5-40)
- ✅ rotacao do quadril: 33 graus (ref 20-120)
- ✅ lateral do impacto: -21 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 13 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.90s de 6.63s

## Base — Stomp (`AM_Stomp_Down`)
Técnica: pisao: joelho sobe alto e o calcanhar desce na vertical sobre o corpo/cabeca do caido.
- ✅ tempo ate o impacto: 0.40s (ref 0.30-0.55)
- ✅ altura do impacto: 20 cm (ref 5-35)
- ✅ rotacao do quadril: 34 graus (ref 0-45)
- ✅ lateral do impacto: -31 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 10 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.82s de 6.63s

## Base — Hook (`AM_Hook_L`)
Técnica: gancho: cotovelo na altura do ombro, braco dobrado ~90 graus, punho chega pelo lado; quadril e ombro da frente giram; a outra mao no queixo.
- ✅ tempo ate o impacto: 0.23s (ref 0.15-0.30)
- ✅ altura do impacto: 144 cm (ref 140-175)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 46 graus (ref 30-90)
- ✅ lateral do impacto: 15 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 5 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.35s de 6.63s

## Base — Uppercut (`AM_Uppercut_R`)
Técnica: uppercut: joelhos flexionam, o punho sobe de baixo para cima por dentro da guarda; quadril gira e empurra para cima; a outra mao no queixo.
- ✅ tempo ate o impacto: 0.23s (ref 0.15-0.30)
- ✅ altura do impacto: 151 cm (ref 120-165)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 67 graus (ref 20-80)
- ✅ lateral do impacto: 2 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 10 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.34s de 6.63s

## Base — Elbow (`AM_Elbow_R`)
Técnica: cotovelada: curta, o cotovelo corta na horizontal ou de cima para baixo na altura do rosto; quadril e ombro giram; a outra mao guarda.
- ✅ tempo ate o impacto: 0.27s (ref 0.10-0.25)
- ✅ altura do impacto: 138 cm (ref 130-175)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 47 graus (ref 30-100)
- ✅ lateral do impacto: 11 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 5 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.15s de 6.63s

## Base — GroundPunch (`AM_Ground_Punch`)
Técnica: soco de cima no caido: agacha sobre o caido, tronco inclina, o punho de tras desce de cima para baixo no rosto; a outra mao guarda; volta a base.
- ✅ tempo ate o impacto: 0.26s (ref 0.18-0.34)
- ✅ altura do impacto: 38 cm (ref 15-50)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 0 graus (ref 0-60)
- ✅ lateral do impacto: -10 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 6 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.10s de 1.43s

## Base — HighKick (`AM_Kick_HeadRound`)
Técnica: chute alto: pivo no pe de apoio, quadril vira por cima, canela/peito do pe na cabeca; braco do lado que chuta desce, a outra mao no rosto.
- ✅ tempo ate o impacto: 0.39s (ref 0.30-0.55)
- ✅ altura do impacto: 149 cm (ref 140-185)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 96 graus (ref 60-180)
- ✅ lateral do impacto: -38 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 13 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 2.45s de 6.63s

## Karate — BodyKick (`AM_Kick_Teep`)
Técnica: teep: joelho sobe ate a cintura, quadril empurra para a frente, sola/bola do pe na barriga, tronco inclina para tras.
- ✅ tempo ate o impacto: 0.30s (ref 0.20-0.40)
- ✅ altura do impacto: 100 cm (ref 80-120)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 0 graus (ref 0-45)
- ✅ lateral do impacto: 7 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 12 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 1.69s de 6.63s

## Karate — LegKick (`AM_Kick_Oblique`)
Técnica: obliquo: perna da frente estica de cima para baixo no joelho do oponente, calcanhar, tronco para tras.
- ✅ tempo ate o impacto: 0.28s (ref 0.20-0.38)
- ✅ altura do impacto: 56 cm (ref 30-60)
- ✅ guarda (mao livre no rosto): 21 cm da cabeca
- ✅ rotacao do quadril: 53 graus (ref 0-60)
- ✅ lateral do impacto: 16 cm do eixo
- ✅ pelvis nao desliza (sem root motion): 12 cm
- ✅ volta a guarda antes do fim da acao: acao termina em 2.07s de 6.63s
