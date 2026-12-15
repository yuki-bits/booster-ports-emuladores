# Booster Ports / Emuladores

**Versión estable:** v1.0  
**Beta pública:** Beta 1 (funciones avanzadas en prueba)

Creado por **YUKI BITS**.

Booster Ports / Emuladores es una aplicación de rendimiento para portátiles
Linux (Anbernic H700, R36S y clones compatibles) con Knulli, muOS, ArkOS o
dArkOS. Reúne en un solo lugar ajustes de CPU, GPU, memoria, tarjeta SD,
servicios y respuesta del sistema, con modos en escalera sin conflicto,
interfaz simple y avanzada, prueba de FPS por modo, detección de dispositivo/
SoC/SO, informes de antes/después y lógica para no reaplicar lo que ya está
optimizado.

## Descarga e instalación

1. Descarga el paquete **v1.0** (estable) o **Beta 1** (prueba) desde Releases.
2. Extrae el contenido en la carpeta `ports` de la tarjeta:
   - Knulli: `/userdata/roms/ports`
   - ArkOS/dArkOS: `/roms/ports`
3. Si ya existe una versión anterior, elimina la carpeta `boostports` antes de instalar.
4. Abre **Boost Ports** en el menú Ports. No requiere compilación.

## Primer inicio

En la primera apertura, selecciona el idioma (Português do Brasil, English,
Español, Русский) y la interfaz:

- **Simple**: botones por modo, descripción corta y prueba de FPS por modo.
- **Avanzada**: menús completos por páginas (segura, media, peligrosa, Diablo y
  configuración), con explicación y ganancia estimada antes de aplicar.

Ambas interfaces usan el mismo perfil. Los cambios se reflejan entre ellas sin
reaplicaciones innecesarias. La interfaz puede cambiarse después en Configuración.

## Modos

| Modo | Descripción | Ganancia típica |
|---|---|---|
| Leve | Conjunto seguro: CPU/GPU en rendimiento dentro del límite, memoria/ZRAM, RAM automática, SD/IO, respuesta, modo juego | 0–2% FPS, más estabilidad |
| Medio | Leve + perfil global, IRQ en núcleos específicos, modo juego extra y ajustes medios de CPU/GPU/memoria/SD | 0–3% FPS, menos tirones |
| Pesado | Medio + CPU/GPU liberados hasta el máximo paso de la tabla del sistema y GPU bloqueada al máximo | 5–10% en juegos limitados por CPU |
| Diablo | Pesado + CPU sin dormir, búfer de audio menor, modo avión y extras, aplicados uno por uno con validación | 0–3% sobre Pesado, más calor/batería |

El proyecto incluye **157 opciones** en total: 46 elementos de menú y 111
ajustes integrados de CPU/GPU/memoria/SD aplicados en escalera (leve ⊂ medio ⊂
pesado ⊂ diablo). Si el sistema no expone un control, se registra como no
disponible. Lista completa: [docs/funcoes.md](docs/funcoes.md) y `docs/funcoes.xlsx`.

## Seguridad y límites

- Nunca supera la tabla de frecuencias del sistema. Sin cambios de voltaje,
  DTB, kernel ni boot. No se aplica overclock por encima de la tabla.
- No pausa Syncthing ni el menú del sistema.
- Los ajustes permanecen activos al salir de la app. Para volver al estado
  normal, usa **APAGAR BOOSTER** en Configuración o reinicia.
- Los ajustes no persisten tras reiniciar. Excepción: en algunos sistemas, el
  bloqueo de red (rfkill/modo avión) puede persistir; al abrir la app se
  desbloquea.
- Si falla la escritura directa, la app intenta `sudo -n` (sin contraseña) solo
  para ese ajuste; si se rechaza, el elemento queda no disponible.
- La ganancia puede ser cero si el dispositivo ya está en su límite o si el
  juego no depende del recurso ajustado. Medición de referencia en
  RG35XX-Plus/Knulli: Pesado +9,4% y Diablo +9,9% en la prueba de FPS de la app
  (CPU de 1512 a 1704 MHz). Resultado específico de ese escenario.

## Registros

- `boostports/boost.log` — registro detallado (rota al superar 512 KB).
- `boostports/RELATORIO.txt` — informe de antes/después por acción.

Al reportar un problema, incluye ambos archivos y el modelo/SO del dispositivo.

## Documentación

- [Tutorial](docs/tutorial.md)
- [Código fuente documentado](docs/CODIGO-FONTE.md)
- [Funciones](docs/funcoes.md)
- [Compatibilidad](docs/compatibilidade.md)
- [Seguridad](docs/seguranca.md)
- [Compilar desde código fuente](docs/compilar.md)
- [Arquitectura](docs/arquitetura.md)
- [Solución de problemas](docs/troubleshooting.md)

## Créditos

- **YUKI BITS** — creador del proyecto.
- Herramientas: SDL2, OpenGL ES 2.0, zig cc.

## Licencia

MIT — ver [LICENSE](LICENSE).
