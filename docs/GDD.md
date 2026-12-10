# Documento de Planejamento e Escopo: Projeto "BUSHIDO GP" (Título Provisório)

> Fonte da verdade do escopo. Registrado em 10/12/2026 a partir do documento original do João.
> Mudanças de escopo: edite aqui e registre a decisão em `docs/adr/`.

**Engine:** Unreal Engine 5 (UE 5.6+) — versão adotada: **UE 5.8.x** (ver `docs/adr/0001-versao-engine.md`)
**Gênero:** Luta / MMA (Simulação Arcade visceral com regras de Vale-Tudo)
**Inspiração Principal:** Era de Ouro do *PRIDE Fighting Championships* (Japão, Anos 2000)
**Plataforma Alvo Inicial:** PC (Steam) com arquitetura preparada para Consoles

---

## 1. Visão Geral do Projeto

O projeto consiste em um jogo de Artes Marciais Mistas (MMA) que resgata a atmosfera teatral, brutal e técnica dos grandes eventos japoneses dos anos 2000. Ao contrário dos jogos modernos focados em octógonos e regras unificadas norte-americanas, este título aposta no **ringue branco de cinco cordas**, **torneios eliminatórios na mesma noite (Grand Prix)**, **lutas de peso-aberto (Openweight)** e regras agressivas que incluem tiros de meta, pisões e joelhadas no solo.

### 1.1 Estratégia de Propriedade Intelectual (IP Original)
Como a marca e o acervo histórico do *PRIDE FC* pertencem ao grupo TKO (UFC), o jogo utilizará uma **organização fictícia original** (ex: *BUSHIDO GP*, *RISING SUN FC* ou *YAKUZA RING*) e um elenco de personagens autorais inspirados nos grandes arquétipos lendários da época:
* **O Imperador Russo (Sambo/Judô):** Frio, mão pesada e ground-and-pound devastador.
* **O Mestre Brasileiro (Jiu-Jítsu):** Guarda ofensiva letal, raspagens e finalizações rápidas.
* **O Cachorro Louco (Muay Thai/Chute Boxe):** Agressividade extrema, clinch de joelhadas, pisões e tiros de meta.
* **O Striker Europeu (Kickboxing):** Chutes altos fulminantes e defesa de quedas (*sprawl*).
* **O Monstro Americano (Wrestling):** Quedas explosivas (*slams*) e controle posicional.
* **O Herói Local (Pro-Wrestling Japonês):** Carismático, resistente e especialista em chaves de perna/tornozelo.

---

## 2. Pilares de Gameplay e Regras Autênticas

1. **Regras de Vale-Tudo no Solo:**
   * Permissão de **tiros de meta (*soccer kicks*)**, **pisões (*stomps*)** e **joelhadas na cabeça** contra oponentes caídos ou em quatro apoios.
   * Mecânicas dedicadas de defesa no chão: pedaladas (*upkicks*), giro rápido de quadril e agarramento de perna para sobrevivência.
2. **Dinâmica de Ringue de 5 Cordas e Árbitro Ativo:**
   * Cordas flexíveis com física reativa.
   * **Sistema de Reset de Centro:** Quando a luta de solo fica travada sob as cordas, o árbitro interrompe a ação e reposiciona os atletas no centro do ringue exatamente na mesma posição de domínio.
3. **Rounds Assimétricos e Gestão de Gás:**
   * **1º Round de 10 minutos** seguido por **2º e 3º Rounds de 5 minutos** (com opção de tempo acelerado nas configurações). Exige estratégia real de distribuição de *Stamina*.
4. **Cartão Amarelo (Penalidade por Passividade):**
   * Medidor invisível de combatividade. Lutadores que amarram a luta sem buscar dano ou avanço de posição recebem advertência e **Cartão Amarelo**, perdendo 10% da bolsa financeira (no modo Carreira) e pontos na avaliação dos juízes.
5. **Julgamento Global da Luta:**
   * Sem pontuação round a round (10-9). Caso não haja nocaute ou finalização, os juízes avaliam o combate **como um todo**, priorizando quem chegou mais perto de encerrar a luta, dano total causado e iniciativa.

---

## 3. Modos de Jogo

* **Grand Prix (Torneio de Uma Noite):** Chaves de 8 ou 16 lutadores. O atleta faz de 2 a 3 lutas na mesma noite. Inclui **Sistema de Dano Persistente** (cortes abertos, inchaço ocular, fadiga acumulada e pernas lesionadas passam de uma luta para a próxima).
* **Luta Livre / Openweight (Peso-Aberto):** Combates sem trava de categoria de peso, permitindo duelos técnicos de lutadores leves e rápidos contra gigantes superpesados.
* **Modo Carreira / Dojo Rivals:** Criação de lutador ou escolha de academia, gerenciando treinos, rivalidades entre equipes, bolsas financeiras e convites para o megaevento anual de Réveillon.
* **Versus Local e Online:** Multiplayer competitivo estruturado com suporte a **Rollback Netcode**.

---

## 4. Arquitetura Técnica na Unreal Engine 5

A escolha da **Unreal Engine 5** permite alcançar qualidade visual de transmissão televisiva com baixo custo de modelagem graças às ferramentas nativas da Epic Games.

### 4.1 Criação de Personagens e Animações
* **MetaHuman Creator (Integrado à UE 5.6+):** Utilizado para gerar todo o elenco de lutadores e o árbitro gratuitamente (sob licença padrão até US$ 1 milhão em receita), aproveitando o sistema corporal paramétrico para criar desde pesos-leves até gigantes musculosos ou pesados.
* **IK Rig & IK Retargeter:** Solução central para o sistema de *Grappling* e lutas de peso-aberto. Permite reaproveitar uma mesma animação de queda, clinch ou chave de braço entre lutadores de alturas e envergaduras diferentes sem que os membros atravessem o corpo do adversário.
* **Control Rig & Physical Animation:** Mistura de animações pré-gravadas com reação física em tempo real (*ragdoll* parcial nos nocautes e impacto realista de luvas de 4 onças no rosto/corpo).

### 4.2 Gráficos, Arena e Áudio
* **Lumen & Nanite:** Iluminação global dinâmica para criar o contraste clássico das arenas japonesas (arquibancadas escuras para 40 mil pessoas e holofotes intensos sobre a lona branca do ringue, além de feixes de luz e pirotecnia na passarela de entrada).
* **Niagara VFX:** Efeitos de partículas para suor saltando nos impactos, respingos de sangue, fumaça na rampa de entrada e faíscas pirotécnicas.
* **Decalques Dinâmicos e Morph Targets:** Marcas de sangue acumuladas na lona branca ao longo da noite do Grand Prix e deformação facial progressiva (hematomas, cortes no supercílio).
* **MetaSounds:** Mixagem procedural para a acústica da torcida japonesa (silêncio tenso durante o *grappling*, aplausos técnicos em passagens de guarda e explosão sonora em knockdowns) + câmera especial em primeira pessoa na cabeça do juiz (**Ref Cam**) nos replays.

### 4.3 Pipeline de Assets Gratuitos e Próprios
* **Loja Fab & Quixel Megascans:** Uso de texturas fotorrealistas gratuitas (metal, concreto, tecidos, lonas) e coleta quinzenal dos pacotes gratuitos da Fab (animações marciais, sons de impacto, estruturas de estádio).
* **Blender -> UE5 (.FBX / .glTF):** Modelagem própria e 100% gratuita de itens específicos da temática: ringue de 5 cordas com protetores de córner, luvas abertas de 4 onças, troféus gigantes e cinturões do GP.

---

## 5. Fluxo de Trabalho na Unreal Engine 5

Para contornar o peso dos arquivos binários (*Blueprints*) da UE5 e manter o projeto enxuto:

1. **Arquitetura Base em C++ (`UCLASS` / Gameplay Ability System - GAS):**
   * Toda a lógica matemática e regras do jogo (cálculo de *Stamina*, dano localizado, cronômetro assimétrico 10m/5m/5m, algoritmo de Cartão Amarelo, pontuação global dos juízes e chaveamento do GP com dano persistente) será escrita em **arquivos C++ limpos e modulares**.
   * Utilizar o **Gameplay Ability System (GAS)** nativo da Unreal para gerenciar cada golpe, custo de vigor, *hitboxes*, *frames* de vulnerabilidade e estados (em pé, atordoado, *clinch*, guarda fechada, montada).
2. **Blueprints Apenas para Camada Visual:**
   * Usar *Blueprints* de forma enxuta apenas para conectar efeitos visuais (Niagara), sons (MetaSounds), câmeras de entrada e widgets de interface (UMG) às classes C++.
3. **Integração via MCP / Skills (UE 5.8+ ou Unreal-MCP):**
   * Conectar o editor ao Unreal MCP para automatizar tarefas repetitivas de cena, leitura de logs de erro de compilação (*Live Coding*) e configuração rápida de *Data Tables* com os atributos dos lutadores.

---

## 6. Roadmap de Produção (Fases e Marcos)

### Fase 1: Pré-Produção e Protótipo Mecânico ("Greybox") — *Meses 1 a 3*
* [ ] Configurar projeto C++ na UE5 com controle de versão (Git com LFS ou Perforce).
* [ ] Modelar no Blender e importar o ringue básico de 5 cordas com colisão elástica.
* [ ] Configurar 2 bonecos *MetaHuman* base com *IK Retargeter* funcional.
* [ ] Implementar via C++/GAS a movimentação em pé, guarda alta/baixa, 1 combo de socos/chutes e sistema de *hitboxes* + *Stamina*.
* [ ] Implementar estado de "Oponente Caído" com execução funcional de **1 tiro de meta**, **1 pisão** e **1 defesa de pedalada**.

### Fase 2: Grappling Essencial e Regras do Ringue — *Meses 4 a 6*
* [ ] Criar sistema de *Clinch* (Muay Thai / Underhook) e entrada de queda (*Single/Double Leg*).
* [ ] Estruturar máquina de estados no solo (Guarda Fechada, Meia-Guarda, Cem Quilos, Montada) com transições e sistema de finalização.
* [ ] Programar a IA e lógica do Árbitro: interrupção por nocaute/finalização, **Reset de Centro** ao tocar nas cordas e sistema de **Cartão Amarelo**.
* [ ] Implementar relógio assimétrico (10m / 5m / 5m) e algoritmo de julgamento global.

### Fase 3: Vertical Slice (Apresentação Estilo PRIDE) — *Meses 7 a 9*
* [ ] Construir a Arena Japonesa principal com iluminação *Lumen*, rampa elevada e telões.
* [ ] Finalizar 4 lutadores completos representando estilos opostos (Sambo, Jiu-Jítsu, Muay Thai, Wrestling) com entradas teatrais.
* [ ] Adicionar *Ref Cam* nos replays, efeitos de suor/sangue (*Niagara*), locução dramática de anúncio e reação autêntica da torcida japonesa.
* [ ] **Marco:** Demo jogável completa de 1 luta para testes de balanceamento e divulgação.

### Fase 4: Conteúdo, Grand Prix e Polimento — *Meses 10 a 16*
* [ ] Expandir elenco para 12 a 16 lutadores originais (incluindo pesos diferentes para o modo *Openweight*).
* [ ] Desenvolver a estrutura completa do **Modo Grand Prix** com tela de chaves e **Dano Persistente** entre lutas da mesma noite.
* [ ] Implementar Modo Carreira/Dojo e multiplayer com *Rollback Netcode*.
* [ ] Otimização geral para manter **60 FPS cravados** durante o combate, ajuste fino de *frame data* e lançamento (Early Access ou Versão 1.0).

---

## 7. Checklist Inicial (Primeiros Passos Práticos)

1. Instalar **Unreal Engine 5** (versão mais recente estável via Epic Games Launcher) com suporte a símbolos de depuração e **Visual Studio** (pacote *Game Development with C++*). — *Adotado: UE 5.8 + VS 2026 Community; símbolos de depuração adiados por espaço em disco.*
2. Ativar na conta Epic o acesso à **Fab** e começar a resgatar quinzenalmente todos os pacotes gratuitos de animação e ambiente, além de vincular a biblioteca **Quixel Megascans**.
3. Instalar o **Blender** para criar o primeiro protótipo do ringue de 5 cordas.
4. Definir os padrões de código C++ da Unreal e a regra de priorizar o *Gameplay Ability System (GAS)*.
