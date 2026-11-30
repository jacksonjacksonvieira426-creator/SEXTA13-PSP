# SEXTA-FEIRA 13 — PSP (8-bit)

Jogo 2D top-down de terror em pixel art para **PSP** (homebrew em C com PSPSDK).
Resolução lógica 240x136 (escalada 2x para 480x272). Texto 100% em português.

## Modos
- **Jogar História** – 6 capítulos, um por filme, cada um com sua forma do Jason e seu objetivo:
  1. **Acampamento (1980, Parte 1)** – 3 chaves → carro. Vilã: Pamela.
  2. **Floresta Sombria (1981, Parte 2)** – 3 galões → barco. Jason do saco; ache o altar da Pamela no barraco (segredo).
  3. **Celeiro (1982, Parte 3)** – 3 fusíveis → picape. Jason ganha a máscara; milharal para se esconder.
  4. **Porto de Manhattan (1989, Parte 8)** – 3 cartões de acesso → bote salva-vidas. Chuva e barris em chamas.
  5. **Cemitério (1986, Parte 6)** – chefe: Jason zumbi, fica furioso na metade da vida.
  6. **Laboratório (Jason X)** – chefe final: Uber Jason.
  Cada capítulo tem um NPC com diálogo e um presente (Ralph, policial, cozinheiro, mecânico, xerife, doutora).
- **Caçada (ser o Jason)** – 12 formas jogáveis (inclui a Pamela), mate 7 campistas antes do tempo acabar.
- **Sobrevivência** – aguente até o amanhecer (4/5/6 min). A cada 1:30 chega outro Jason de outro filme.
- **Desafio dos Jasons** – 8 chefes seguidos no cemitério (Parte 2, 3, 6, 8, Freddy vs Jason, reinício, morto-vivo, Jason X).
  Entre os rounds você ganha vida, bateria e suprimentos.
- **Multiplayer ad hoc** – um PSP é o Jason, até 3 sobreviventes.

## Sistemas novos
- **Dificuldade** (TRIÂNGULO na seleção): Fácil / Normal / Pesadelo (Jason mais lento ou mais rápido, dano 2 no Pesadelo, curativos e tempo diferentes).
- **Armadilhas de urso** no chão: machucam e atrasam você, mas prendem o Jason por alguns segundos (e dão pontos).
- **Esconderijo**: pare no mato alto/samambaia e o Jason perde você de vista.
- **Corrida** com sprites de 8 quadros, **finalizações** do Jason por filme, ataque lateral dos sobreviventes.
- Itens novos: **bússola** (seta para o objetivo), **rádio** (mostra onde estão os Jasons), **botas**, **mochila**, além de pé de cabra, forcado e marreta.

## Sobreviventes
| Nome | Vida | Arma inicial | Habilidade |
|---|---|---|---|
| Tommy | 8 | Taco | golpes mais fortes |
| Vanessa | 5 | Punhos | corre por mais tempo |
| Deborah | 6 | Pé de cabra | lanterna dura mais |
| Reed | 7 | Faca | resgate cura 2 vidas |
| AJ | 4 | Punhos | o mais rápido |
| Eddie | 6 | Pé de cabra | golpes mais fortes |
| Claire | 5 | Punhos | curativo cura 3 |
| Roxie | 5 | Faca | lanterna dura mais |
| Arthur | 7 | Forcado | curativo cura 3 |
| Lucas | 5 | Punhos | cura mais e resgata melhor |

Armas: punhos, faca, machado, taco, pé de cabra (rápido), forcado (alcance longo), marreta (lenta e forte).
Colecionáveis (medalhão, fita VHS, troféu, máscara) dão pontos.

## Controles
| Botão | Ação |
|---|---|
| D-pad / analógico | Mover |
| X | Atacar / confirmar |
| O | Correr / voltar |
| Quadrado | Usar curativo |
| Triângulo | Ligar/desligar lanterna |
| L / R | Trocar arma |
| Select | Minimapa |
| Start | Pausar |

## Instalar no PSP
Copie `EBOOT.PBP` para `ms0:/PSP/GAME/SEXTA13/EBOOT.PBP` (precisa de CFW).

## Multiplayer ad hoc
1. Ligue o switch de **WLAN** em todos os PSPs.
2. Um jogador escolhe *Multiplayer Ad Hoc → Criar sala* (vira o Jason).
3. Os outros escolhem *Entrar em uma sala*. Grupo: `SEXTA13`, porta PDP `0x1313`.
4. O anfitrião escolhe o mapa (L/R) e começa com X.

No PPSSPP: Configurações → Rede → ative *Ad hoc*, e use o servidor ad hoc / "Infrastructure" conforme a versão.

## Compilar
Com o [PSPDEV](https://pspdev.github.io/) instalado:
```
make            # gera EBOOT.PBP
make host       # versão para PC (gcc) usada nos testes automáticos
```
O GitHub Actions (`.github/workflows/build.yml`) compila com a imagem `pspdev/pspdev` e publica o artefato **SEXTA13-PSP**
(pasta `PSP/GAME/SEXTA13/EBOOT.PBP` pronta para copiar).

## Código
- `src/game.c` lógica/render, `src/map.c` mapas procedurais, `src/mp.c` + `src/net_psp.c` multiplayer,
  `src/ui.c` menus, `src/audio.c` música/SFX sintetizados.
- `tools/gen_assets.py` gera `src/assets_data.h` (sprites, tiles, itens, capa e fonte) e também `ICON0.PNG` / `PIC1.PNG` do XMB.
- `tools/import_sheets.py` lê as folhas de arte em `assets/sheets/*.jpg` (fundo ciano), recorta cada sprite, remove o fundo,
  reduz para o tamanho do jogo (personagens 24 px, Jason 28 px, tiles/itens 16x16) e quantiza tudo numa paleta de 254 cores.
  Para trocar a arte, substitua a folha correspondente e rode `python3 tools/gen_assets.py` (precisa de numpy, scipy e Pillow).
  O `assets_data.h` já vem gerado, então o `make` não precisa de Python.
