# Arquitetura
src/main.c concentra menu, modos, detecção, aplicação de ajustes, testes FPS
e relatórios. src/video.c cuida de SDL2/GLES2/KMSDRM, src/intro.c da tela
inicial. Ajustes escrevem em sysfs/proc conhecidos salvando o valor original
em boostports/boost-estado.txt; DESLIGAR BOOSTER restaura a partir dele.
Daemons leves de RAM automática e perfil global rodam só quando ligados.
Estado é reconciliado por boot_id para não mostrar [ON] fantasma após
reiniciar. Simples e avançado compartilham o mesmo estado/perfil.

Documentação completa do código-fonte: `docs/CODIGO-FONTE.md` e página `site/codigo-fonte.html`.
