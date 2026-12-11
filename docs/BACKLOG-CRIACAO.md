# Backlog de criação e validação — o que NÃO existe grátis

> Levantamento de 10/12/2026: biblioteca Fab do João (144 itens) + buscas `SearchFabListings` com filtro grátis (≈40 termos).
> Cada item aqui precisa de uma **etapa própria de criação + validação** no roadmap.
> Legenda — **Nada**: nenhum grátis utilizável · **Parcial**: existe algo grátis que ajuda, mas não resolve · Fase = fase do GDD em que o item é necessário.

## Critérios gerais de validação (valem para todos os itens)
- **IP original**: nada que lembre lutadores, eventos, marcas, logos ou músicas reais.
- **Licença** registrada em `docs/CREDITOS-E-LICENCAS.md` antes de entrar no projeto.
- **Desempenho**: 60 FPS no combate em 1080p na RTX 5060 8 GB (perfil `stat unit` / Insights).
- **Integração**: entra pela via de dados (DataAsset/DataTable) e é coberto por Automation Test quando houver regra.

---

## A. Animação (maior lacuna do projeto)
| # | Item | Grátis hoje | Fase | Como criar | Validação |
|---|---|---|---|---|---|
| A1 | **Grappling de solo pareado**: guarda fechada, meia-guarda, cem quilos, montada, costas + transições e raspagens | **Nada** (Motifect tem só `wrestling_guard_position`, um lutador) | 2 | Animar em pares no Control Rig + Sequencer (UE) ou Blender; base nas 25 pareadas do RamsterZ para ritmo/contato | Par alinhado (erro de contato ≤ 2 cm) em 3 combinações de tamanho (leve×leve, leve×superpesado, superpesado×superpesado) via IK Retargeter; sem atravessar malha |
| A2 | **Finalizações**: chave de braço, mata-leão, triângulo, kimura, **chave de tornozelo / heel hook** (Herói Local) | **Nada** | 2 | Igual a A1 + montagem com seções (entrada / aperto / defesa / tap) | Cada seção encaixa na máquina de estados; tempo até o tap configurável por dados; teste automatizado do fluxo de estados |
| A3 | **Ground-and-pound, joelhada no chão, tiro de meta, pisão** (pilar das regras). **Tiro de meta, pisão e soco de cima no caído resolvidos em 11/12/2026** (Blender: `build_soccer_kick.py`, `build_stomp.py`, `build_ground_punch.py`; ADR 0010); faltam ground-and-pound **montado** (Fase 2) e joelhada no chão. **Medido em 10/12/2026 (`Bushido.Content.RealFight.GroundGame`, falhando):** com as animações atuais (`tkd_axe_kick`, `H2H_Kick03`) o pisão passa a 36 cm e o tiro de meta a 106 cm do corpo caído; nos testes o corpo deitado fica na altura do quadril em pé (z≈198 vs lona 108), o que precisa ser conferido visualmente no PIE | **Nada** | 1 | Animação própria (in-engine ou Blender); partir dos chutes do Motifect/UAF retargetados | Hitbox acerta só alvo com `State.Ground.Downed`/`State.TurtlePosition`; frame data documentado |
| A4 | **Defesa no chão**: pedalada (upkick), fuga de quadril, agarrar a perna | **Nada** | 1 | Animação própria | Interrompe A3 dentro da janela definida; teste de regra |
| A5 | **Clinch** thai e underhook (pareado) e **sprawl**; joelhada de média distância **resolvida** (Motifect Combat `knee_strike`) | **Parcial** (Motifect: `muay_thai_knee_clinch`, só um lutador; quedas single/double leg de um lutador) | 2 | Completar o par e as transições | Mesmo critério de A1 |
| A6 | **Reações por região** (cabeça/corpo/perna), knockdown, **nocaute com ragdoll parcial**. Queda por física guiada pelo dano **feita** (ADR 0003); pernas cedendo por atordoamento **feito** (ADR 0005). Reação ao golpe **por regras** (ADR 0008, pose procedural por trajetória/região/lado). Faltam: suor/sangue no impacto (C1–C2), cambalear com braços abertos quando muito grogue, queda rígida de costas no nocaute. Faltam: camada grogue em pé e **levantadas** (de bruços, de lado, grogue, nas cordas); hoje só existe o technical stand-up do Motifect (parte sentado) | **Parcial** (Dynamic Falling: 8 quedas; mortes do template; Physical Animation nativo da UE) | 1–2 | Blend de animação + Physical Animation Component em C++ | Reação correta por tag `Damage.Region.*`; ragdoll volta ao controle sem pop |
| A7 | **Árbitro**: separar, parar a luta, cartão amarelo, reposicionar para o reset de centro | **Nada** | 2 | Animação própria + IA (StateTree) | Reset recoloca a dupla na mesma posição de domínio (teste de regra) |
| A8 | **Entradas teatrais e comemorações** | **Parcial** (emotes/“Celebrating victory” genéricos) | 3 | Sequencer + MetaHuman Animator para o rosto | Revisão visual + duração ≤ tempo de entrada |

## B. Modelos 3D
| # | Item | Grátis hoje | Fase | Como criar | Validação |
|---|---|---|---|---|---|
| B1 | **Ringue de 5 cordas** final (protetores, escadas, avental, cordas com física elástica) | **Nada** (só o greybox feito na UE) | 1 | Blender → FBX/glTF; cordas com Cable/Chaos ou spline + física própria | Medidas do greybox (7×7 m, 1,2 m, 5 cordas); colisão com lutador sem atravessar |
| B2 | **Luvas abertas de 4 oz** rigadas para MetaHuman | **Parcial** (Custom Gloves for MetaHuman: luva de dedos inteiros, serve de referência de rig) | 1 | Blender + Leather Material Pack (já na biblioteca) | Dedos fecham em punho sem atravessar; serve em todos os corpos MetaHuman |
| B3 | **Arena japonesa** fechada para ~40 mil, rampa elevada, telões | **Parcial** (Olympic Park Handball Stadium — CC-BY, não instalado; Stadium football stand; Arena Stage Props — instalado) | 3 | Kitbash dos parciais + modelagem própria + PCG para arquibancada | Iluminação Lumen dentro do orçamento; plateia com MetaHumanCrowd |
| B4 | **Troféu e cinturão do GP** | **Nada** | 3 | Blender | Visual original (sem marca real) |
| B5 | **Uniforme do árbitro** (roupa MetaHuman) | **Nada** | 2 | Roupa paramétrica MetaHuman ou malha própria | Funciona com redimensionamento do corpo |
| B6 | **Elenco autoral** (6 arquétipos do GDD; superpesado para openweight) | **Parcial** (6 MetaHumans base + editor de corpo; falta conteúdo opcional do MetaHuman e auto-rig do Shrank) | 1–4 | MetaHuman Creator (grátis) + `BushidoMetaHumanToolset` | Rostos claramente originais; 3 tamanhos testados com A1 |

## C. VFX e materiais
| # | Item | Grátis hoje | Fase | Como criar | Validação |
|---|---|---|---|---|---|
| C1 | **Suor**: gotas no impacto + brilho de pele aumentando com fadiga | **Nada** | 3 | Niagara + parâmetro de material ligado à Stamina | Custo GPU ≤ 0,3 ms/lutador; legível na câmera de TV |
| C2 | **Sangue acumulado na lona** ao longo da noite do GP | **Parcial** — [Tri-Planar Blood Decal Material](https://www.fab.com/listings/ae246125-8087-4e0c-b019-4f03bd0992b3) (grátis, não instalado) + Free Blood VFX (instalado) | 3–4 | Decals persistentes salvos entre lutas do GP | Persistência entre lutas (teste do `Tournament`); limite de decals |
| C3 | **Dano facial progressivo**: hematoma, olho inchado, corte no supercílio | **Nada** | 3–4 | Máscaras de material + morph targets no rosto MetaHuman, dirigidos pelos atributos de dano | Valores do AttributeSet refletem no rosto; persiste no GP |
| C4 | Pirotecnia e fumaça da rampa | **Parcial** (packs grátis de fogo/chama genéricos, não avaliados) | 3 | Niagara | Orçamento de GPU na entrada |

## D. Áudio
| # | Item | Grátis hoje | Fase | Como criar | Validação |
|---|---|---|---|---|---|
| D1 | **Impactos corporais** (soco/chute/joelhada em carne, queda na lona, ranger das cordas) e **gongo** | **Nada** (só impactos metálicos; whoosh já instalado) | 1–2 | Foley gravado (ex.: Audacity, grátis) + camadas em MetaSounds | Variação aleatória sem repetição perceptível; mix sem clipping |
| D2 | **Torcida japonesa** (silêncio tenso no grappling, aplauso técnico, explosão no knockdown, gritos em japonês) | **Parcial** (Free Crowd Cheering — genérico, CC-BY; Granular Toolkit MetaSounds — instalado) | 3 | Gravação/edição própria + MetaSounds dirigido por eventos da luta | Reage aos eventos certos (teste de mapeamento evento→camada) |
| D3 | **Locutor de ringue dramático** (apresentação dos lutadores, “round 1”, resultado) | **Parcial** (packs “Announcer” grátis de jogos genéricos — tom errado) | 3 | Dublador ou TTS com licença comercial | Licença comercial registrada; pronúncia dos nomes autorais |
| D4 | **Músicas de entrada** originais | **Não pesquisado / assumir que não há** | 3 | Composição própria ou encomenda | Licença comercial; sem semelhança com temas reais |

## E. Sistemas (código C++/GAS — nada pronto compatível com a arquitetura)
Os itens abaixo já estão no roadmap como trabalho de código; registram-se aqui porque **não há pronto grátis** que sirva (os parciais são Blueprint e servem só de referência).
| # | Item | Referência grátis (só consulta) | Fase | Validação |
|---|---|---|---|---|
| E1 | Máquina de estados do solo + sistema de finalização | — | 2 | Automation Tests das transições |
| E2 | Árbitro: stop, reset de centro, cartão amarelo (passividade) | — | 2 | Testes de regra (10% da bolsa, pontos dos juízes) |
| E3 | Relógio 10/5/5 + julgamento global | — | 2 | Testes de regra puros |
| E4 | Grand Prix (chaves 8/16) + dano persistente | Smart Tournament System (BP, na biblioteca) | 4 | Teste de chaveamento + persistência |
| E5 | Câmera de luta, **Ref Cam** e replay | Universal LockOn, PhotoMode Lite (BP, na biblioteca) | 3 | Replay determinístico reproduz a luta |
| E6 | IA do lutador por estilo (Sambo, BJJ, Muay Thai, Wrestling…) | — | 3 | Taxa de vitória equilibrada em simulação |
| E7 | **Rollback netcode** | Nada pronto na UE; pesquisar bibliotecas open source (ex.: GGPO) em ADR | 4 | Rede simulada com latência/perda; sem dessincronia |
| E8 | HUD estilo transmissão de TV + tela de chaves | — | 3 | Legibilidade a 3 m (sofá) |

## F. Dependências gratuitas ainda não ligadas
- **Conteúdo opcional do MetaHuman** (Epic Launcher → UE 5.8 → Opções): libera a edição de pele/corpo (`MetaHumanGenerator`).
- **Auto-rig do MetaHuman** (serviço Epic, conta grátis): necessário para o Shrank e para rostos novos.
- **Tri-Planar Blood Decal Material** e **Olympic Park Handball Stadium** (grátis na Fab): instalar quando C2/B3 começarem.
