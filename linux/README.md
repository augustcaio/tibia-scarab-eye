# Tibia Scarab Eye para Linux (nativo)

Porte nativo (sem Wine) do app Windows. Qt6/C++, alvo inicial: KDE Plasma no Wayland.
O app Windows (`../src`) continua intacto; este diretório cresce em paralelo na branch `feat/linux`.

## Compilar e testar

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Dependências (Arch): `cmake qt6-base qt6-declarative extra-cmake-modules layer-shell-qt libpipewire`.

## Instalar (Arch)

```bash
cd packaging && makepkg -si      # compila, roda os testes (check) e instala em /usr
```

Instala o executável, a entrada no menu (`tibia-scarab-eye.desktop`), os ícones (hicolor 16 a 256 px, do `app.ico` do app
Windows) e os sons dos alertas em `/usr/share/tibia-scarab-eye/sounds`. Um som com o mesmo nome em
`~/.local/share/TibiaScarabEye/sounds` tem prioridade. O `PKGBUILD` compila a partir deste repositório, sem baixar nada.
Dependências: `qt6-base qt6-multimedia qt6-svg kglobalaccel layer-shell-qt libpipewire kwin xdg-desktop-portal(-kde)`.

## Estrutura

| Caminho | Conteúdo |
|---|---|
| `src/core/` | Núcleo portável (sem janela): `Geometry`, `RegionSpec`, `PresetStore`, `PlasmaTimer`, `TimerReader`, `SpriteTemplate`, `PlasmaMonitor`, `AlertStorage`. Mesmo JSON do app Windows |
| `tests/` | Portes dos testes xUnit do app Windows (QtTest), que são a especificação |
| `src/platform/` | Linux: `KWinWindowTracker` (script do KWin via D-Bus), `FrameCapture` (portal ScreenCast + PipeWire), `Hotkeys` (KGlobalAccel), `FileAlertSound`, `Paths` (XDG) |
| `src/ui/`, `src/app/` | `Overlay` (layer-shell), `MainWindow`, `AlertController`, `main` |
| `resources/tibia-tracker.js` | Script do KWin embutido no executável |
| `tools/probe_frame.cpp` | Diagnóstico: acha os sprites e lê o timer num PNG capturado do Tibia |
| `spike/` | Provas da Fase 0: overlay em layer-shell, captura pelo portal ScreenCast + PipeWire, script do KWin, atalhos globais |

## Estado

- Fase 0 (spike): concluída. Captura da janela a 73 fps, overlay layer-shell, geometria via KWin e atalhos via KGlobalAccel validados.
- Fase 1 (núcleo): portado e testado (8 conjuntos de testes).
- Fase 2 (plataforma + primeiro executável): `tibia-scarab-eye` abre a janela principal, acha o Tibia pelo KWin, captura pelo
  portal/PipeWire, mostra overlays em layer-shell, toca os alertas e responde aos atalhos Ctrl+Shift+F8/F9.
- Fase 3 (editor de áreas): `EditorModel` (núcleo, testado sem janela) + `EditorCanvas`/`LayerList`/`AreaEditorWindow` (Qt).
  Criar áreas arrastando (blocos de slots, quadrado, livre), mover com grade de 8 px e guias, seleção múltipla, camadas
  (olho/cadeado/ordem), alinhar/distribuir, duplicar, desfazer/refazer, zoom/pan, recorte exato, tamanho e opacidade.
  Tudo é salvo na hora no preset ativo.
- Fase 4 (presets + tema): janela principal com preset por personagem (Novo, Duplicar, Renomear, Excluir, Exportar este/todos,
  Importar), volta ao último preset do personagem, botões de teste dos sons e menu de contexto dos alertas. Tema de pedra
  (textura, botões em relevo, dourado nas ações principais) por folha de estilo do Qt.
- Fase 5 (interface igual à do Windows): janela sem moldura com a borda dourada, cabeçalho "Scarab Eye" e botões de minimizar e
  fechar; lâmpada de status; botões de pedra; linhas de alerta com sprite, ícones de teste e interruptor ON/OFF. Cada controle
  é desenhado à mão com as medidas e cores do app Windows (`StoneWidgets`, `FramelessWindow`) e conferido por pixels em
  `tests/tst_stonewidgets.cpp`. `--main-shot=ARQUIVO` grava a janela principal (diagnóstico). Diferenças: o botão "Sincronizar
  com OBS" fica desativado até a fase do OBS e a fonte é a condensada mais próxima da Tahoma (que não existe no Linux).
- Fase 6 (empacotamento): `packaging/PKGBUILD`, `.desktop`, ícones e regras de `install`; o pacote compila, roda os 12 conjuntos
  de testes e abre sem dependências faltando. Instalado, o portal reconhece o app (acaba o aviso "App info not found").
- Fase 7 (OBS): `ObsPublisher` (núcleo, testado) publica só a geometria em `~/.local/share/TibiaScarabEye/obs-layout.json` a cada
  100 ms, no mesmo JSON do app Windows; `obs/TibiaScarabEye.lua` é o script do OBS adaptado ao Linux; `ObsScriptRegistration`
  (porte do `obs-script.ps1`, testado) adiciona e remove o script na coleção de cenas ativa. No programa: botão
  **Sincronizar com OBS** e, em Opções, **Adicionar/Remover o script ao OBS**.
- Alerta do Exori Amp Kor (`SpellCooldownMonitor`, testado): toca `exori-amp-kor-ready.wav` quando o ícone da magia volta claro
  na barra de ações (procura o ícone no quadro inteiro do jogo; ignora os cantos onde o Tibia escreve o atalho). Conferido numa captura real.
- Pendente: glifo `6` do timer (abaixo).

## Usar com OBS

Os alertas de plasma **não** dependem do OBS (o programa lê o jogo direto); o OBS serve só para mostrar as overlays na sua
live ou gravação. Precisa do OBS nativo (`pacman -S obs-studio`); o Flatpak não enxerga a pasta do programa.

1. No OBS, adicione uma fonte **Captura de janela (PipeWire)** e escolha a janela do Tibia (direto na cena, fora de grupos).
2. Feche o OBS e, no programa, **Opções > Adicionar o script ao OBS** (ele aparece em Ferramentas > Scripts, na coleção de cenas
   ativa; o OBS precisa ter sido aberto uma vez). Ou, à mão: Ferramentas > Scripts > `+` e escolha
   `/usr/share/tibia-scarab-eye/obs/TibiaScarabEye.lua`.
3. Abra o OBS, crie suas áreas, clique em **Sincronizar com OBS** e em **Travar para jogar**. Os grupos `Tibia Scarab Eye xxxxxx`
   aparecem no topo da cena. No **modo manual** (padrão) você pode arrastar e redimensionar cada grupo no preview do OBS e a
   posição fica salva em `obs-manual.txt`.

As posições e recortes são relativos à janela inteira do Tibia (com a barra de título do KWin), que é a imagem que a captura
PipeWire entrega, tanto neste programa quanto no OBS. Se o seu OBS mostrar só a área do jogo, use o ajuste fino X/Y do script.
**Ainda não foi testado com um OBS de verdade**: o que está coberto por testes é a geometria publicada, o arquivo e a edição da
coleção de cenas.

`--editor-shot=ARQUIVO` abre o editor com o jogo ao vivo, grava uma imagem dele e sai (diagnóstico sem tela).

## Glifos do timer

A tabela de `TimerReader` veio do app Windows e foi conferida contra o cliente Linux real: os dígitos 0-5, 7 e 8 são
idênticos. Dois ajustes saíram das capturas reais (`tests/data/real-*.png`, usadas nos testes): o `m` passou a comparar só as
6 linhas de baixo (pixels claros do sprite vazam nas 2 de cima) e o `9` foi acrescentado. **Falta o `6`**: ele só aparece num
timer em "1m06", "1m16"… ou "6m". Quando um timer não é legível, o app guarda o desenho da área em
`~/.local/share/TibiaScarabEye/unreadable-timers/` (no máximo 40 arquivos): é dali que sai o `6`. O leitor nunca adivinha: um
caractere desconhecido faz a leitura inteira ser descartada e vale a contagem própria de 30 minutos.
