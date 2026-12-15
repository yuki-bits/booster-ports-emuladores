# Booster Ports / Emuladores

<p align="center">
  <strong>Uma central de ajustes e monitoramento para portáteis Linux.</strong><br>
  Desenvolvido por <strong>YUKI BITS</strong>
</p>

<p align="center">
  <a href="https://yuki-bits.github.io/booster-ports-emuladores/"><strong>🌐 ACESSAR O SITE OFICIAL</strong></a>
  &nbsp;·&nbsp;
  <a href="https://github.com/yuki-bits/booster-ports-emuladores/releases">Downloads</a>
  &nbsp;·&nbsp;
  <a href="docs/tutorial.md">Tutorial</a>
  &nbsp;·&nbsp;
  <a href="https://github.com/yuki-bits/booster-ports-emuladores/issues">Suporte</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/vers%C3%A3o-est%C3%A1vel%20v1.0-2ea44f" alt="Versão estável v1.0">
  <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-blue" alt="Licença MIT">
  <img src="https://img.shields.io/badge/plataforma-Linux%20port%C3%A1til-7b68ee" alt="Linux portátil">
</p>

---

## Visão geral

O **Booster Ports / Emuladores** reúne ferramentas de ajuste, diagnóstico e monitoramento de desempenho em uma interface organizada. O projeto foi desenvolvido para portáteis Linux compatíveis e oferece níveis progressivos de configuração, explicações sobre os ajustes e registros das ações realizadas.

O objetivo é facilitar o controle do sistema sem recorrer a alterações de baixo nível não suportadas pelo próprio aparelho.

## Versões disponíveis

| Versão | Canal | Indicação |
|---|---|---|
| **v1.0** | Estável | Recomendada para uso normal |
| **Beta 1** | Testes | Recursos avançados em avaliação |

**[Acessar downloads e versões](https://github.com/yuki-bits/booster-ports-emuladores/releases)**

## Compatibilidade

O projeto é direcionado a portáteis Linux, incluindo dispositivos com plataformas como:

- Anbernic com SoC H700;
- R36S e aparelhos compatíveis;
- Sistemas Knulli, muOS, ArkOS e dArkOS.

A compatibilidade depende do hardware, firmware e recursos disponibilizados pelo sistema. A presença de um aparelho ou sistema nesta lista não representa garantia de funcionamento de todos os ajustes.

## Recursos principais

- **Dois estilos de interface:** simples e avançada.
- **Quatro níveis de ajuste:** Leve, Médio, Pesado e Diablo.
- **156 opções documentadas:** opções de menu e ajustes de CPU, GPU, memória e armazenamento.
- **Aplicação progressiva:** cada nível incorpora os ajustes do anterior.
- **Teste de FPS:** permite comparar o comportamento durante os testes.
- **Diagnóstico do dispositivo:** identificação somente leitura do aparelho, SoC, sistema e frequências disponíveis.
- **Gerenciamento de memória:** ações condicionadas à necessidade real do sistema.
- **Logs e relatórios:** registro do que foi aplicado, recusado ou considerado indisponível.
- **Restauração:** opção **DESLIGAR BOOSTER** para reverter os ajustes gerenciados pelo aplicativo.

## Modos de desempenho

| Modo | Perfil |
|---|---|
| **Leve** | Ajustes conservadores para resposta e estabilidade. |
| **Médio** | Amplia os ajustes de CPU, GPU, memória e armazenamento. |
| **Pesado** | Utiliza limites superiores permitidos pela tabela do sistema. |
| **Diablo** | Reúne opções avançadas, com maior atenção ao consumo e à temperatura. |

Os resultados variam conforme aparelho, firmware, temperatura, jogo e condições de uso. Os percentuais observados em um dispositivo não devem ser tratados como promessa de ganho em outros modelos.

## Instalação

1. Abra a página de [Releases](https://github.com/yuki-bits/booster-ports-emuladores/releases).
2. Baixe o pacote da versão desejada.
3. Extraia a pasta do aplicativo no diretório `ports` do cartão SD:
   - **Knulli:** `/userdata/roms/ports`
   - **ArkOS/dArkOS:** `/roms/ports`
4. Abra o menu **Ports** no aparelho e inicie **Boost Ports**.

Se houver uma instalação anterior, siga as instruções específicas da versão antes de substituí-la.

## Segurança e recomendações

O Booster foi projetado para respeitar os limites expostos pelo sistema:

- Não altera voltagem, DTB, kernel ou boot.
- Não tenta ultrapassar a tabela de frequências disponibilizada pelo sistema.
- Não força recursos que o aparelho não oferece; itens indisponíveis são registrados.
- Alguns ajustes podem elevar consumo de bateria e temperatura.
- Os ajustes gerenciados não são persistentes após reinicialização, com exceções específicas documentadas para determinados sistemas.

**Recomendação:** comece pelo modo Leve, teste o aparelho e avance gradualmente. Monitore a temperatura e interrompa o uso se notar instabilidade ou aquecimento excessivo. Leia a [documentação de segurança](docs/seguranca.md) antes de utilizar opções avançadas.

## Logs e diagnóstico

Os principais arquivos de diagnóstico ficam na pasta do aplicativo:

- `boostports/boost.log` — registro detalhado das operações.
- `boostports/RELATORIO.txt` — resumo das alterações antes/depois.

Ao solicitar suporte, informe o modelo do aparelho, o sistema instalado e, quando possível, envie esses dois arquivos.

## Documentação

- [Tutorial de instalação e uso](docs/tutorial.md)
- [Compatibilidade](docs/compatibilidade.md)
- [Lista completa de funções](docs/funcoes.md)
- [Segurança e limitações](docs/seguranca.md)
- [Solução de problemas](docs/troubleshooting.md)
- [Arquitetura do projeto](docs/arquitetura.md)
- [Código-fonte documentado](docs/CODIGO-FONTE.md)
- [Compilação](docs/compilar.md)
- [Histórico de alterações](CHANGELOG.md)

## Suporte e contribuição

Encontrou um problema ou deseja contribuir?

- [Reportar um problema](https://github.com/yuki-bits/booster-ports-emuladores/issues)
- [Diretrizes de contribuição](CONTRIBUTING.md)
- [Política de segurança](SECURITY.md)

Antes de abrir uma solicitação, consulte a documentação e verifique se o problema já foi relatado.

## Créditos

**YUKI BITS** — idealização, desenvolvimento e manutenção do Booster Ports / Emuladores.

Tecnologias e ferramentas utilizadas incluem SDL2, OpenGL ES 2.0 e zig cc.

## Licença

Distribuído sob a licença [MIT](LICENSE).

---

<p align="center">
  <strong>Booster Ports / Emuladores</strong><br>
  <a href="https://yuki-bits.github.io/booster-ports-emuladores/">Site oficial</a> ·
  <a href="https://github.com/yuki-bits/booster-ports-emuladores">Repositório GitHub</a>
</p>
