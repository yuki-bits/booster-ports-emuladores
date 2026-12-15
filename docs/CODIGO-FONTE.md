# Código-fonte do Booster Ports / Emuladores

Este documento expõe a estrutura completa do código-fonte público. O projeto
é C11, sem comentários decorativos no fonte: o comportamento está no código,
nos nomes das funções e nesta documentação.

## Arquivos

| Arquivo | Linhas aprox. | Responsabilidade |
|---|---:|---|
| `src/main.c` | 4.600 | Aplicação inteira: interface, idiomas, detecção, ajustes, modos, estado, logs, relatórios, teste FPS, música, daemons e entrada de botões. |
| `src/video.c` | 420 | Janela SDL2/KMSDRM, contexto OpenGL ES 2.0, resolução dinâmica de símbolos, troca de quadros, saída, vsync e captura de tela. |
| `src/video.h` | 15 | Interface pública do módulo de vídeo. |
| `src/intro.c` | 340 | Leitura de PNG sem biblioteca externa, textura da logo e tela inicial. |
| `src/intro.h` | 5 | Interface pública da intro e do carregador PNG. |
| `src/Boost Ports.sh` | — | Launcher da pasta `ports`: registra abertura/fechamento, dá permissão de execução ao binário, executa o app e sincroniza o cartão ao sair. Não escreve em boot, DTB, kernel nem `gamelist.xml`. |

SDL2 e OpenGL ES não são linkados em tempo de compilação: são abertos com
`dlopen`/`dlsym` no aparelho. Isso mantém o binário pequeno e compatível com
sistemas que expõem bibliotecas em caminhos diferentes.

## Fluxo de execução

1. `main()` identifica a pasta do binário e a pasta de dados.
2. Se o processo foi chamado como `--ram-daemon` ou `--perfil-daemon`, entra
   direto no daemon correspondente e não abre interface.
3. `log_init()` abre `boost.log` com rotação acima de 512 KB.
4. `reconcile_state()` compara o `boot_id` salvo com o atual. Depois de
   reiniciar, remove estado fantasma e desbloqueia rfkill se o bloqueio tiver
   sido salvo pelo sistema.
5. `lang_load()` e `ui_load()` leem idioma e interface salvos. Na primeira
   abertura, a tela pede idioma e depois interface simples ou avançada.
6. `botoes_load()` aplica o mapa de botões do modelo ou o salvo em
   `botoes.txt`; `detect_device()` identifica aparelho, SoC e OS somente
   lendo arquivos do sistema.
7. `video_init()` abre a janela 640x480; `gl_resolve()` resolve GLES2;
   a logo é carregada por `yuki_png_load_rgba()`.
8. `input_init()` abre os dispositivos evdev. A música do menu inicia se a
   preferência estiver ligada.
9. O laço principal desenha com `draw()`, lê botões com `input_poll()` e
   despacha ações por `activate()` ou `simple_activate_sel()`.
10. Ao sair, `safe_exit_cleanup()` limpa a tela, fecha vídeo e música e grava
    o relatório de saída. Nenhum ajuste é restaurado ao sair: o boost fica
    ligado para o jogo. Só DESLIGAR BOOSTER ou reiniciar volta ao normal.

Argumentos de linha de comando usados em teste e manutenção:
`--headless`, `--frames N`, `--screenshot arquivo`, `--bench`,
`--bench-medio`, `--bench-pesado`, `--bench-diablo` e
`--apply <ação>`. A lista de ações está no despacho dentro de `main()`.

## Interface e idiomas

- Texto é desenhado com fonte bitmap própria e suporte UTF-8
  (`utf8_next`, `utf8_count`, `draw_text`), incluindo acentos e cirílico.
- `T(pt, en, es, ru)` seleciona o texto pelo idioma atual. Idiomas:
  português do Brasil, inglês, espanhol e russo, salvos em `idioma.txt`.
- Interface simples ou avançada é salva em `interface.txt`. As duas leem e
  escrevem o mesmo estado; não existe perfil duplicado.
- Páginas do modo avançado: segura, média, perigosa, Diablo e configuração.
  Direcional esquerda/direita gira as páginas com animação de cubo
  (`page_move`, `draw_menu_page`). Não usa L1/R1 para trocar página.
- `explain_lines()` monta a explicação de cada item: o que faz, o que pode
  melhorar, o que não melhora, ganho estimado e risco quando a área exige.
  Itens seguros e de configuração não mostram mensagem de risco.
- `draw_animated_bg()` desenha fundo animado por área; Diablo usa preto e
  vermelho com brasas. A animação pode ser desligada na configuração.
- `draw_logo_small()` mantém a logo YUKI BITS visível sem cobrir textos.

## Detecção de aparelho e OS

`detect_device()` lê, sem escrever nada:

- `/proc/device-tree/model` e `compatible`;
- `/proc/cpuinfo`, `/proc/meminfo` e versão do kernel;
- arquivos de identificação da OS e nome do host;
- tabela real de frequências de CPU e GPU.

O resultado classifica família, SoC, OS e confiança da detecção, e aparece no
log, no status e no relatório. Ajuste só é oferecido quando o arquivo do
kernel existe; ausência vira item indisponível, nunca ligado falso.

## Estado, aplicação e restauração

O coração dos ajustes é um conjunto pequeno de funções:

- `readf()` lê arquivo de sysfs/proc e remove espaços finais.
- `write_direct()` escreve direto; `writef()` tenta direto e, se falhar,
  tenta `sudo -n` sem senha só para aquela escrita.
- `apply_one_ex()` salva o valor original antes da primeira escrita, escreve,
  relê e confirma. Se o valor já era o desejado, registra como já otimizado
  e não cria estado fantasma.
- `apply_prefixed()` guarda o estado com prefixo de grupo, por exemplo
  `cpu:`, `gpu:`, `mem:`, `io:`, `cpumax:` e `rede:`.
- `state_save()`, `state_lookup()`, `state_remove()`, `group_on()` e
  `state_any()` mantêm `boost-estado.txt` no formato caminho, tabulação e
  valor original.
- `restore_group()` devolve os valores originais de um grupo, para daemons
  ligados por ele e remove as linhas restauradas.
- `restore_cpumax()` e `restore_gpumax()` restauram teto e piso de frequência
  em ordem segura.
- `do_restore()` é o DESLIGAR BOOSTER: restaura todos os grupos, para os
  daemons, apaga o estado e registra o resultado. Fica só na configuração
  do app e no botão equivalente do modo simples.
- `entry_applied()` e `reconcile_state()` conferem se o estado salvo ainda
  corresponde ao sistema real, inclusive após reiniciar.

Regra central: o app só desfaz o que ele mesmo alterou. Se o sistema ou o
jogo já tinha o ajuste otimizado, DESLIGAR BOOSTER não desfaz ajuste alheio.

## Ajustes por área

### CPU

- `cpu_one_dir()` e `for_each_cpufreq()` percorrem os núcleos com cpufreq.
- `do_cpu()` usa governor `performance` respeitando o teto atual do sistema.
- `cpumax_one_dir()` e `do_cpumax()` liberam piso e teto somente até o maior
  passo já listado na tabela do sistema. Nunca inventam frequência.
- `do_cpu_nodorme()` reduz estados de espera onde o kernel expõe controle.
- `do_irq()` move IRQ de SD, rede e USB para o último núcleo, deixando os
  demais para o jogo.

### GPU e barramento

- `gpu_one_dir()` e `do_gpu()` ajustam governor devfreq e histerese
  (`target_load`, `downdifferential`) quando os arquivos existem.
- `gpumax_one_dir()` e `do_gpumax()` liberam o teto devfreq até o maior passo
  da tabela.
- `gpulock_one_dir()` e `do_gpulock()` seguram a GPU no máximo atual.
- Se a GPU já está no máximo, o relatório diz sem alteração. Ganho zero por
  já estar no teto é registrado como zero.

### Memória

- `meminfo_kb()`, `memavail_kb()`, `has_zram()`, `psi_mem_avg10()` e
  `swap_used_pct()` leem RAM, zram, swap e pressão de memória.
- `smart_swappiness()` escolhe swappiness conforme RAM livre, presença de
  zram e swap usado, evitando empurrar demais para swap em jogo pesado.
- `do_mem()` aplica swappiness adaptativo, pressão de cache, page-cluster,
  marca d'água, `max_map_count` e compactação conforme disponibilidade.
- Cache só é limpo sob pressão real e com `drop_caches=2` no caminho
  automático. Não há limpeza periódica bruta.
- `do_zram_extra()` ajusta somente zram existente. Não cria nem redimensiona
  dispositivo zram.

### Cartão SD e entrada/saída

- `sd_read_benchmark()` mede leitura somente lendo arquivo existente, sem
  criar arquivo de teste. O valor pode vir do cache e o relatório avisa.
- `smart_readahead_kb()` escolhe readahead conforme a leitura medida.
- `apply_scheduler()` e `do_io()` ajustam scheduler, readahead, writeback e
  fila onde o kernel expõe os arquivos.
- `do_fstrim()` chama fstrim manual quando disponível.
- `do_teste_sd()` é o detector de SD/RAM somente leitura.

### Serviços, rede, brilho e resposta

- `service_is_active()`, `service_set()` e `do_services_generic()` tratam
  serviços conhecidos. Modo jogo prefere `systemctl stop`; o extra só para
  unidade conhecida e ativa via gerenciador de serviços.
- Syncthing e o menu do sistema nunca são pausados. O modo jogo extra não usa
  SIGSTOP.
- `do_rede()` é o modo avião via rfkill. Como alguns sistemas restauram o
  bloqueio no boot, a abertura seguinte desbloqueia e documenta a exceção.
- `do_brilho()` ajusta backlight quando exposto.
- `do_resposta()` aplica ajustes de resposta de tela, som e controle onde há
  arquivo conhecido, sem forçar vsync desconhecido.
- `do_audiobuf()` reduz buffer de áudio da sessão quando suportado.
- `do_extras()` reúne extras leves globais, como LED, onde o sistema expõe.

### Perfil de jogo e RAM automática

- `daemon_start()` inicia daemon leve sem duplicar processo, com pidfile e
  log próprio.
- `ram_daemon_main()` confere pressão de memória em intervalos, compacta com
  espera entre ações e só limpa cache sob pressão confirmada. Nunca mata
  processo e nunca pausa serviço de sincronização ou menu.
- `perfil_daemon_main()` observa processo conhecido de jogo/emulador e aplica
  prioridade moderada, afinidade de núcleos e prioridade de entrada/saída.
  Também aquece cache do executável somente com leitura antecipada
  (`posix_fadvise`), sem escrever no cartão.
- `perfil_nice_for()` limita a prioridade por tipo de processo;
  `perfil_affinity_needed()` evita reaplicar afinidade já correta.
- `do_prioridade()` é a aplicação manual equivalente para processo já aberto.

## Itens embutidos CPU/GPU/memória/SD

A tabela `g_novos` contém 111 itens embutidos, cada um com número, categoria,
nome, nível do modo, ganho estimado, caminho do kernel e valor desejado.
`novo_apply_one()` trata cada item assim:

1. Se o caminho não existe, registra indisponível.
2. Se é item somente leitura, lê e registra sem escrever.
3. Se já está no valor desejado, registra já otimizado.
4. Caso contrário salva o original, escreve, relê e confirma.

`novos_apply_level()` aplica os itens do nível em sequência, um por vez, com
pausa curta e conferência de temperatura. Itens que dependem de variável de
ambiente do emulador, processo do jogo, montagem do cartão ou cgroup ficam
indisponíveis quando não há nó seguro conhecido. A lista pública completa
está em [funcoes.md](funcoes.md).

## Modos

`do_preset(level)` monta os modos em escadinha:

| Nível | Modo | Conteúdo |
|---:|---|---|
| 0 | Leve | CPU, GPU, memória, RAM automática, SD/IO, resposta, modo jogo, detector SD/RAM, aviso de temperatura e itens novos do nível leve. |
| 1 | Médio | Tudo do leve mais perfil global, IRQ, modo jogo extra e itens novos do nível médio. |
| 2 | Pesado | Tudo do médio mais desbloquear CPU/GPU até o maior passo da tabela, GPU travada, CPU sem dormir e itens novos do nível pesado. |
| 3 | Diablo | Tudo do pesado mais áudio buffer menor, modo avião, brilho, extras, zram extra, cache shader/temp, fstrim e itens novos do nível Diablo. |

`preset_apply()` aplica passo a passo, registra aplicado, já ligado e
indisponível, para a sequência se item crítico falhar ou se a temperatura
passar da trava e nunca aplica a mesma coisa duas vezes. Não existe botão de
ativar tudo.

`lock_check()` é a trava contra excesso: limita itens médios e perigosos
simultâneos fora dos modos, bloqueia combinações conflitantes e exige sair e
testar antes de empilhar outro item pesado na mesma abertura.

No modo simples, `simple_activate_mode()` liga o modo escolhido pela mesma
escadinha. Apertar o modo já ligado desliga; apertar modo menor restaura e
aplica só o escolhido; apertar modo maior sobe pulando grupos já ligados.
Pesado e Diablo pedem confirmação com aviso.

## Teste FPS

`run_bench_mode()` roda um teste focado por modo: leve, médio, pesado ou
Diablo. Não há teste normal/bruto duplicado.

- `bench_phase()` mede a cena própria do app e registra tempo de quadro.
- Antes da fase de teste, restaura o estado; depois aplica somente o modo.
- `bench_thermal_limit()` define a trava térmica de 75 °C. Passou da trava,
  a fase aborta e os itens pesados do teste são restaurados.
- Ao terminar, restaura os pesados do teste e deixa o conjunto seguro.
- `write_bench_report()` grava FPS antes/depois, ganho percentual, CPU, GPU,
  temperatura, RAM, variação de quadros e itens aplicados, já otimizados e
  indisponíveis.

O teste mede a cena do app, não um jogo específico. Ganho medido, ganho
estimado e ganho zero por já estar no teto são separados no relatório.

## Música do menu

- `music_on_pref()`, `music_set_pref()`, `music_volume()` e
  `music_set_volume()` guardam preferência e volume. O padrão é 50%.
- `music_load_custom()` carrega `musica.wav` quando o arquivo existe no
  pacote; sem arquivo, toca a música original embutida.
- `music_callback()` mistura o áudio em tempo real com limite suave
  (`music_soft_clamp`) para não estourar.
- `music_start()`, `music_pause()` e `music_stop()` controlam o ciclo de vida.

Pacote público não contém arquivo de música pessoal. Qualquer faixa pessoal
fica fora do repositório e dos releases públicos.

## Entrada de botões

- `input_init()` abre dispositivos evdev e registra nome e caminho no log.
- `input_poll_raw()` lê código bruto; `input_poll()` traduz para ação.
- Modelos com A/B invertidos são tratados por mapa de modelo e por calibração
  salva em `botoes.txt` (`botoes_load`, `botoes_save`).
- Fechamento por botão invertido não é tratado como falha do app: o log guarda
  código bruto e ação tomada.

## Logs e relatórios

Arquivos na pasta `boostports/` do cartão:

| Arquivo | Conteúdo |
|---|---|
| `boost.log` | Log detalhado com rotação acima de 512 KB para `boost.log.old`. |
| `RELATORIO.txt` | Antes/depois de cada ação, resultado e itens mantidos ao sair. |
| `boost-estado.txt` | Valores originais salvos para restauração. |
| `boost-boot.txt` | Marcador de boot para reconciliar estado após reiniciar. |
| `boost-ram.log` | Ações da RAM automática. |
| `boost-perfil.log` | Ações do perfil global. |
| `idioma.txt` | Idioma escolhido. |
| `interface.txt` | Interface simples ou avançada. |
| `botoes.txt` | Calibração de botões quando feita. |
| `musica.txt`, `volume.txt` | Preferência e volume da música do menu. |

`logmsg()` grava com descarga imediata para o log sobreviver a travamento.
`log_signal()` registra sinal recebido. `snapshot()` coleta CPU, GPU, memória,
SD, temperatura e serviços; `write_report()` compara antes e depois;
`monitor_log()` e `do_monitor_live()` geram amostras de monitoramento.

## Decisões de segurança

- Detecção de aparelho, SoC e OS é somente leitura.
- Frequência nunca passa do maior passo já listado na tabela do sistema.
- Voltagem, DTB, kernel, boot e overclock acima da tabela não são aplicados;
  aparecem só como itens bloqueados explicativos.
- Nenhum `gamelist.xml` é enviado nem reescrito pelo launcher ou pelo app.
- Syncthing e menu do sistema nunca são pausados.
- Modo jogo extra não usa SIGSTOP e só para serviço conhecido ativo pelo
  gerenciador de serviços. Sem serviço ativo, diz indisponível.
- Ajustes ficam ligados ao sair para beneficiar o jogo. DESLIGAR BOOSTER na
  configuração ou reiniciar é o caminho de volta.
- Escrita que falha não vira ligado falso. Item sem nó do kernel é
  indisponível. Ajuste já otimizado não cria estado fantasma.
- Trava térmica de 75 °C nos testes FPS e na sequência dos modos. O app nunca
  sobe limite térmico do sistema.
- Log tem rotação. Uso de `sudo -n` é declarado: só quando a escrita direta
  falha, sem senha e só para escrever o ajuste.

## Limites

- Nem todo kernel expõe todos os arquivos. Em aparelhos diferentes, parte dos
  111 itens embutidos fica indisponível ou somente leitura.
- Ganho pode ser zero quando CPU/GPU já estão no teto, quando o jogo já se
  otimiza sozinho ou quando o gargalo é memória, cartão ou o próprio jogo.
- Modo Diablo esquenta mais e gasta mais bateria. É o último teste, curto e
  com atenção à temperatura.
- Ajustes são temporários e somem ao reiniciar, com a exceção conhecida do
  rfkill em alguns sistemas, tratada na abertura seguinte.
- O app não promete FPS fixo. Ele remove gargalos conhecidos, evita reaplicar
  ajuste por cima e mede o resultado no aparelho.

## Compilar e recriar o pacote

Requer `zig cc`. Build público ARM64 com glibc 2.17:

```sh
zig cc -target aarch64-linux-gnu.2.17 -O2 -Wall -Wextra -std=gnu11 -s \
  -o boostports src/main.c src/video.c src/intro.c -ldl -lpthread -lm
```

Estrutura do pacote para a pasta `ports`:

```text
Boost Ports.sh
boostports/
  boostports
  logo.png
  LEIA-ME.txt
  CREDITOS.txt
images/
  Boost Ports-image.png
  Boost Ports-thumb.png
```

Não incluir `gamelist.xml`. Não incluir arquivo de música pessoal em pacote
público. Antes de publicar, conferir nome da versão no menu, no log, no
relatório, no LEIA-ME e no nome do zip.

## Mapa rápido de funções

| Área | Funções principais |
|---|---|
| Inicialização | `main`, `log_init`, `reconcile_state`, `lang_load`, `ui_load`, `botoes_load`, `detect_device` |
| Vídeo e desenho | `video_init`, `video_gl_proc`, `video_swap`, `gl_resolve`, `make_program`, `draw_quad`, `draw_text`, `draw`, `draw_menu_page` |
| Intro e logo | `intro_show`, `yuki_png_load_rgba`, `draw_logo_small` |
| Estado | `apply_one_ex`, `apply_prefixed`, `state_save`, `state_lookup`, `group_on`, `restore_group`, `do_restore` |
| CPU/GPU | `do_cpu`, `do_cpumax`, `do_gpu`, `do_gpumax`, `do_gpulock`, `do_cpu_nodorme`, `do_irq` |
| Memória/SD | `do_mem`, `smart_swappiness`, `do_io`, `sd_read_benchmark`, `do_zram_extra`, `do_fstrim`, `do_teste_sd` |
| Serviços/rede | `do_jogo`, `do_jogo_extra`, `do_rede`, `do_brilho`, `do_resposta`, `do_audiobuf`, `do_extras` |
| Daemons | `daemon_start`, `ram_daemon_main`, `perfil_daemon_main`, `do_ram_auto`, `do_perfil`, `do_prioridade` |
| Modos | `do_preset`, `preset_apply`, `novos_apply_level`, `novo_apply_one`, `lock_check`, `simple_activate_mode` |
| Teste FPS | `run_bench_mode`, `bench_phase`, `bench_thermal_limit`, `write_bench_report` |
| Relatórios | `snapshot`, `write_report`, `monitor_log`, `do_monitor_live`, `safe_exit_cleanup` |
| Música | `music_start`, `music_callback`, `music_load_custom`, `music_set_volume`, `do_music_toggle` |
| Entrada | `input_init`, `input_poll_raw`, `input_poll`, `botoes_load`, `botoes_save` |

## Créditos

- YUKI BITS — idealizador e criador do projeto.
- Ferramentas: SDL2, OpenGL ES 2.0 e zig cc.
