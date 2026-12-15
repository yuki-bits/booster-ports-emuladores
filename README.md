# Booster Ports / Emuladores

**Versão estável:** v1.0  
**Beta pública:** Beta 1 (recursos avançados em teste)

Criado e idealizado por **YUKI BITS**.

Booster Ports / Emuladores é um aplicativo de desempenho para portáteis Linux
(Anbernic H700, R36S e clones compatíveis) que executam Knulli, muOS, ArkOS ou
dArkOS. Ele reúne em um único lugar ajustes de CPU, GPU, memória, cartão SD,
serviços e resposta do sistema — com modos em escada sem conflito, interface
simples e avançada, teste de FPS por modo, detecção de aparelho/SoC/SO,
relatório do que foi aplicado e lógica para não reaplicar o que já estiver
otimizado.

## Download e instalação

1. Baixe o pacote da release **v1.0** (estável) ou da **Beta 1** (teste).
2. Extraia o conteúdo na pasta `ports` do cartão:
   - Knulli: `/userdata/roms/ports`
   - ArkOS/dArkOS: `/roms/ports`
3. Se já existir uma versão anterior, remova a pasta `boostports` antes de instalar.
4. Abra **Boost Ports** no menu Ports. Não é necessário compilar.

## Primeira execução

Na primeira abertura, selecione o idioma (Português do Brasil, English, Español,
Русский) e o tipo de interface:

- **Simples**: botões de ativação por modo, descrição objetiva e teste de FPS por modo.
- **Avançada**: menus completos por páginas (segura, média, perigosa, Diablo e
  configuração), com explicação e estimativa de ganho antes de aplicar cada item.

As duas interfaces usam o mesmo perfil. Uma alteração feita no modo simples
é refletida no modo avançado e vice-versa, sem reaplicação desnecessária. A
interface pode ser alterada depois em Configuração do App.

## Modos

| Modo | Descrição | Ganho típico |
|---|---|---|
| Leve | Conjunto seguro: CPU/GPU em performance dentro do teto, memória/ZRAM, RAM automática, SD/IO, resposta e modo jogo | 0–2% FPS, maior estabilidade |
| Médio | Leve + perfil global, IRQ em núcleos específicos, modo jogo extra e ajustes médios de CPU/GPU/memória/SD | 0–3% FPS, menos engasgos |
| Pesado | Médio + CPU/GPU liberados até o maior passo da tabela do sistema e GPU travada no máximo | 5–10% em jogos limitados por CPU |
| Diablo | Pesado + CPU sem dormir, buffer de áudio menor, modo avião e extras, aplicados item a item com validação | 0–3% acima do pesado, maior consumo térmico/bateria |

O projeto inclui **156 opções** no total: 46 itens de menu e 111 ajustes
embutidos de CPU/GPU/memória/SD aplicados em escada (leve ⊂ médio ⊂ pesado ⊂
diablo). Quando o sistema não expõe um recurso, ele é registrado como
indisponível no log. Lista completa em [docs/funcoes.md](docs/funcoes.md) e em
`docs/funcoes.xlsx`.

## Diferenciais

- Modos curados aplicados item a item, evitando conflitos.
- Não reaplica ajustes que já estejam otimizados.
- Swappiness adaptativo conforme RAM livre, zram e uso de swap.
- Gerenciamento automático de RAM apenas sob pressão real de memória.
- Leitura do cartão medida a partir de arquivos existentes para definir readahead.
- Perfil de jogo com prioridade moderada e núcleos separados de IRQ.
- Teste de FPS por modo, com temperatura, RAM e variação de quadros.
- Detecção somente leitura de aparelho, SoC, sistema e tabela real de frequências.
- Log com rotação e relatório de antes/depois por ação.
- **DESLIGAR BOOSTER** restaura as alterações em uma única ação.

## Segurança e limites

- Não ultrapassa a tabela de frequência do sistema. Não altera voltagem, DTB,
  kernel ou boot. Overclock acima da tabela não é aplicado.
- Não pausa Syncthing nem o menu do sistema.
- Ao sair do aplicativo, os ajustes permanecem ativos para o jogo. Para voltar
  ao padrão, use **DESLIGAR BOOSTER** na Configuração do App ou reinicie o aparelho.
- Os ajustes não são persistentes após reinicialização. Exceção: em alguns
  sistemas, o bloqueio de rede (rfkill/modo avião) pode persistir no boot; abrir
  o app novamente remove o bloqueio.
- Se a escrita direta falhar, o app tenta `sudo -n` (sem senha) apenas para
  gravar o ajuste; se o sistema negar, o item fica indisponível.
- O ganho pode ser zero quando o aparelho já está no limite ou quando o jogo
  não é limitado pelo recurso ajustado. Medição de referência em RG35XX-Plus/Knulli:
  Pesado +9,4% e Diablo +9,9% no teste de FPS do app (CPU de 1512 para 1704 MHz).
  Resultado válido para esse cenário; não é garantia para todos os aparelhos.
- Recomenda-se aplicar e testar gradualmente (um modo/item por vez).

## Logs

- `boostports/boost.log` — log detalhado (rotação acima de 512 KB).
- `boostports/RELATORIO.txt` — relatório de antes/depois por ação.

Ao relatar um problema, inclua os dois arquivos e informe modelo/SO do aparelho.

## Documentação

- [Tutorial](docs/tutorial.md)
- [Código-fonte documentado](docs/CODIGO-FONTE.md)
- [Lista de funções](docs/funcoes.md)
- [Compatibilidade](docs/compatibilidade.md)
- [Segurança](docs/seguranca.md)
- [Compilação](docs/compilar.md)
- [Arquitetura](docs/arquitetura.md)
- [Solução de problemas](docs/troubleshooting.md)
- [Site](site/index.html) (GitHub Pages)

## Créditos

- **YUKI BITS** — idealização e criação do projeto.
- Ferramentas: SDL2, OpenGL ES 2.0, zig cc.

## Licença

MIT — veja [LICENSE](LICENSE).
