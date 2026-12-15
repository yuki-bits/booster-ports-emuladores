# Todas as funções

157 opções: 46 itens de menu + 111 itens embutidos nos modos.

| Categoria | Função | O que faz | Ganho estimado | Risco |
|---|---|---|---|---|
| Menu | CPU PERFORMANCE | CPU em performance, sem passar do teto atual. | 0-15%. Zero se ja estava no teto. | Baixo |
| Menu | DESBLOQUEAR CPU MAX | Libera o maior passo de CPU da tabela. | 0-17% de relogio. FPS pode subir menos. | Esquenta mais e gasta mais bateria. Pode travar. |
| Menu | GPU PERFORMANCE | GPU em performance, sem passar do teto atual. | 0-15%. Zero se ja estava no teto. | Baixo |
| Menu | DESBLOQUEAR GPU MAX | Libera o maior passo de GPU da tabela. | Ex.: 520 para 600 MHz = +15% de relogio. | Esquenta mais e gasta mais bateria. Pode travar. |
| Menu | GPU TRAVADA NO MAX | Segura a GPU no teto atual. | 0-10%, com menos engasgo. | Esquenta e gasta bateria o tempo todo. |
| Menu | MEMORIA/ZRAM + CACHE | Ajusta RAM, zram e cache. | 0-5%, mais em engasgo que em FPS. | Baixo |
| Menu | SD/IO + WRITEBACK | Ajusta leitura e escrita do cartao. | 0-5%. Carregamento pode melhorar mais. | Baixo |
| Menu | MODO JOGO (SERVICOS) | Para Samba e filebrowser, se estiverem ativos. | 0-5%. | Baixo |
| Menu | MODO JOGO EXTRA | Para torrent, midia e Docker pelo sistema. Nao mexe no Syncthing. | 0-5%. | Downloads e midia param ate restaurar. |
| Menu | MODO AVIAO (REDE/BT) | Desliga Wi-Fi e Bluetooth. | 0-3%. Na maioria, zero. | Sem rede e sem controle Bluetooth ate restaurar. |
| Menu | BRILHO ECONOMIA | Baixa o brilho para perto de 60%. | 0% de FPS. | Tela mais escura ate restaurar. |
| Menu | CACHE SHADER/TEMP | Apaga cache de shader que pode ser refeito. | 0% de FPS. | O shader recompila na proxima abertura. |
| Menu | ZRAM EXTRA + IDLE | Tenta deixar a zram mais rapida. Nao muda o tamanho dela. | 0-5% com RAM apertada. | O sistema pode recusar com a zram em uso. |
| Menu | MONITOR TEMPERATURA | Mostra a temperatura. Nao muda limite nenhum. | 0% de FPS. | So leitura. Nao altera o sistema. |
| Menu | PRIORIDADE/AFINIDADE | Da prioridade ao jogo que ja esta aberto. | 0-5% com disputa de CPU. | O resto do sistema pode ficar lento. |
| Menu | MONITOR AO VIVO | Grava temperatura, relogios, RAM e servicos no relatorio. | 0% de FPS. | Baixo |
| Menu | BACKUP CONFIG BOOST | Guarda estado, botoes, musica e volume do app. | 0% de FPS. | Baixo |
| Menu | RESTAURAR BACKUP | Volta a copia guardada pelo backup. | 0% de FPS. | Baixo |
| Menu | MUSICA DO MENU | Liga ou desliga a musica do menu. | 0% de FPS. | Baixo |
| Menu | VOLUME DA MUSICA | Ajusta o volume de 0% a 100%. Comeca em 50%. | 0% de FPS. | Baixo |
| Menu | DESLIGAR BOOSTER (RESTAURAR TUDO) | Desliga todos os ajustes e volta tudo ao original. | 0%. Volta ao desempenho normal. | Baixo |
| Menu | STATUS DO APARELHO | Mostra CPU, GPU, RAM, SD, temperatura e servicos. | 0% de FPS. | Baixo |
| Menu | OVERCLOCK (BLOQUEADO) | Bloqueado. Nao passa da tabela do sistema. | 0% aplicado. | Risco alto de calor e travamento. |
| Menu | VOLTAGEM (BLOQUEADO) | Bloqueado. Nao mexe em voltagem. | 0% aplicado. | Pode danificar o aparelho. |
| Menu | DTB/KERNEL (BLOQUEADO) | Bloqueado. Nao troca DTB, kernel nem boot. | 0% aplicado. | O aparelho pode nao ligar. |
| Menu | SAIR | Fecha o app. O que estiver ligado continua ligado. | 0% de FPS. | Baixo |
| Menu | RAM AUTOMATICA (2O PLANO) | Cuida da RAM em segundo plano, so quando aperta. | 0-5% de estabilidade. FPS pode nao mudar. | Baixo |
| Menu | RESPOSTA TELA/SOM/CTRL | Ajusta vsync, som e controle onde o sistema permite. | 0% de FPS. | Baixo |
| Menu | CPU SEM DORMIR | Impede a CPU de entrar em descanso profundo. | 0-3%, mais em engasgo que em FPS. | Gasta mais bateria e esquenta mais. |
| Menu | IRQ NOS NUCLEOS CERTOS | Tira interrupcoes de SD, rede e USB do nucleo principal. | 0-3% em engasgo. | Pode nao ajudar em aparelho com poucos nucleos. |
| Menu | PERFIL GLOBAL | Aplica prioridade quando um jogo conhecido abre. | 0-5% com disputa de CPU. | O resto do sistema pode ficar lento. |
| Menu | ANIMACAO DO MENU | Liga ou desliga o fundo animado. | 0% de FPS. | Baixo |
| Menu | MODO LEVE | Liga o conjunto seguro: CPU, GPU, RAM, SD, resposta e modo jogo. | 0-8%. Zero se ja estava no teto. | Baixo |
| Menu | MODO MEDIO | Modo leve, perfil global, IRQ e modo jogo extra. | 0-10%. Pode ser zero. | Fica ligado ao sair. Teste no jogo. |
| Menu | MODO PESADO | Modo medio, CPU/GPU MAX e GPU travada. | 0-20%. Pode ser zero. | Esquenta, gasta bateria e pode travar. |
| Menu | EXTRAS LEVES GLOBAIS | Desliga LED e vibracao onde o sistema permite. | 0-1%. | Baixo |
| Menu | AUDIO BUFFER MENOR | Reduz o buffer de audio onde o sistema permite. | 0% de FPS. | O som pode chiar ou cortar. |
| Menu | FSTRIM MANUAL SD | Roda fstrim no cartao, se o sistema tiver o comando. | 0-3% em escrita e carregamento. | Use com bateria boa e sem transferencia. |
| Menu | TESTE SD/RAM GLOBAL | Confere RAM, temperatura e SD. So leitura. | 0% direto. | Baixo |
| Menu | MODO DIABLO | Liga o pesado e os extras, um item por vez. Para se algo critico falhar ou esquentar demais. | 0-25% na cena do teste. Pode ser zero. | Esquenta, gasta bateria e pode travar. Teste com cuidado. |
| Menu | TESTE FPS LEVE | Mede antes, liga o modo leve e mede de novo. | Normalmente 0-8%. | Baixo |
| Menu | TESTE FPS MEDIO | Mede antes, liga o modo medio e mede de novo. | Normalmente 0-10%. | Esquenta e gasta mais que o leve. |
| Menu | TESTE FPS PESADO | Mede antes, liga o modo pesado e mede de novo. | Normalmente 0-20%. | Esquenta, gasta bateria e pode travar. |
| Menu | TESTE FPS DIABLO | Mede antes, liga o modo diablo e mede de novo. | Normalmente 0-25%. Pode ser zero. | Esquenta, gasta bateria e pode travar. |
| Menu | IDIOMA / LANGUAGE | Troca o idioma do app. | 0% de FPS. | Baixo |
| Menu | INTERFACE SIMPLES/AVANCADA | Escolhe tela simples ou menus completos. | 0% de FPS. | Baixo |
| CPU | Limite de subida do schedutil | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Limite de descida do schedutil | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Boost de iowait do schedutil | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Governor por cluster | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Piso dinâmico por carga | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| CPU | Teto térmico gradual de CPU | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| CPU | Uclamp mínimo do jogo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Uclamp máximo de fundo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Cpuset de primeiro plano | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Cpuset de fundo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Sched boost na abertura | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Mínimo de núcleos online | Item embutido no modo Pesado em escadinha. Aplica via sysfs/proc. | 0-8% FPS; pode ser 0% | Alto |
| CPU | Desligar núcleo ocioso econômico | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| CPU | Escolha do governor cpuidle | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Latência máxima cpuidle do jogo | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| CPU | Timer slack de fundo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Afinidade de workqueues | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Nice de kworkers | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Prioridade de threads IRQ | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | OPP de menor latência | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| CPU | Autogroup do escalonador | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Latency nice | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | SCHED_IDLE para fundo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | SCHED_BATCH para cache | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| CPU | Prioridade realtime só do áudio | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| CPU | Watchdog de CPU temporário | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| GPU | Carga alvo do devfreq | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Downdifferential do devfreq | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Piso dinâmico por frame time | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| GPU | Teto térmico gradual de GPU | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| GPU | Histerese DVFS da GPU | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Limite de threads do compilador shader | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Teto do cache de shader | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| GPU | Compressão do cache de shader | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Threaded optimization OpenGL | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Glthread da Mesa | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Tamanho máximo do disk cache Mesa | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| GPU | Cache Mesa somente leitura | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Pipeline cache Vulkan persistente | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| GPU | Present mode mailbox | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Swap interval adaptativo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Triple buffering opcional | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Limite de quadros à frente | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Prioridade de contexto GPU | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| GPU | Registro de reset de GPU | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| GPU | Estado de resfriamento devfreq | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| GPU | Governor do barramento GPU | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| GPU | QoS de memória para GPU | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| GPU | Reserva de banda do display | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Clock gating da GPU | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| GPU | Atraso de power gating GPU | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| GPU | Teto global de anisotropia | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Viés LOD de textura global | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Pacing por timestamp GPU | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| GPU | Amostragem menor de uso GPU | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| Memória | MGLRU liga/desliga | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | TTL mínimo do MGLRU | Item embutido no modo Pesado em escadinha. Aplica via sysfs/proc. | 0-8% FPS; pode ser 0% | Alto |
| Memória | NUMA balancing desligado | Item embutido no modo Leve em escadinha. Aplica via sysfs/proc. | 0-2% FPS; pode ser 0% | Baixo |
| Memória | Modo defrag THP | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Sono do khugepaged | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Razão overcommit | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Heurística overcommit | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Ajuste lowmemkiller de fundo | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| Memória | Limite thrashing do lmkd | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Gatilho PSI de memória | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Cgroup memory.high de fundo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Cgroup memory.max de cache | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| Memória | Prioridade swap zram contra SD | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Writeback zram para SD | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| Memória | Streams de compressão zram | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Relatório de reserva CMA | Item embutido no modo Leve em escadinha. Aplica via sysfs/proc. | 0-2% FPS; pode ser 0% | Baixo |
| Memória | Reclaim de cache inode | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Proteção workingset de page cache | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Arenas malloc do jogo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Limiar malloc_trim glibc | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Thread de fundo jemalloc | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Atraso de purga mimalloc | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | QoS de banda para CPU | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| Memória | Pressão de reclaim por cgroup | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| Memória | Reserva de páginas para áudio | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Readahead adaptativo | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Readahead só da pasta ROM | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Profundidade da fila bloco | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Peso BFQ do primeiro plano | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | BFQ low latency | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Expire de leitura mq-deadline | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Expire de escrita mq-deadline | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Fifo batch mq-deadline | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Nomerges da fila | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Relatório rotational do cartão | Item embutido no modo Leve em escadinha. Aplica via sysfs/proc. | 0-2% FPS; pode ser 0% | Baixo |
| SD/IO | Discard max bytes | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Relatório granularidade discard | Item embutido no modo Leve em escadinha. Aplica via sysfs/proc. | 0-2% FPS; pode ser 0% | Baixo |
| SD/IO | Intervalo journal filesystem | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| SD/IO | Modo data ext4 | Item embutido no modo Diablo em escadinha. Indisponível sem nó seguro. | 0-10% FPS; pode ser 0% | Alto |
| SD/IO | GC urgente F2FS | Item embutido no modo Pesado em escadinha. Aplica via sysfs/proc. | 0-8% FPS; pode ser 0% | Alto |
| SD/IO | Política discard F2FS | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Política sync exFAT | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Mount noatime | Item embutido no modo Pesado em escadinha. Indisponível sem nó seguro. | 0-8% FPS; pode ser 0% | Alto |
| SD/IO | Relatime contra strictatime | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Expire dirty pages | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Teto dirty do primeiro plano | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Agrupar fsync de save | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | O_DIRECT para asset grande | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Janela readahead mmap | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Fadvise willneed da ROM | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| SD/IO | Fadvise dontneed de cache | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| SD/IO | Profundidade io_uring | Item embutido no modo Médio em escadinha. Indisponível sem nó seguro. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Teto de threads AIO | Item embutido no modo Médio em escadinha. Aplica via sysfs/proc. | 0-5% FPS; pode ser 0% | Médio |
| SD/IO | Relatório modo MMC | Item embutido no modo Leve em escadinha. Aplica via sysfs/proc. | 0-2% FPS; pode ser 0% | Baixo |
| SD/IO | Teto térmico relógio MMC | Item embutido no modo Leve em escadinha. Indisponível sem nó seguro. | 0-2% FPS; pode ser 0% | Baixo |
| SD/IO | Saúde estimada do SD | Item embutido no modo Leve em escadinha. Aplica via sysfs/proc. | 0-2% FPS; pode ser 0% | Baixo |
