# Booster Ports / Emulators

**Stable release:** v1.0  
**Public beta:** Beta 1 (advanced features under testing)

Created by **YUKI BITS**.

Booster Ports / Emulators is a performance app for Linux handhelds (Anbernic
H700, R36S and compatible clones) running Knulli, muOS, ArkOS or dArkOS. It
brings CPU, GPU, memory, SD card, service and responsiveness tweaks into one
place, with non-conflicting stepped modes, simple and advanced interfaces,
per-mode FPS testing, device/SoC/OS detection, before/after reports, and logic
that avoids reapplying settings that are already optimized.

## Download and install

1. Download the **v1.0** (stable) or **Beta 1** (test) package from Releases.
2. Extract it to the SD card `ports` folder:
   - Knulli: `/userdata/roms/ports`
   - ArkOS/dArkOS: `/roms/ports`
3. If a previous version exists, remove the old `boostports` folder first.
4. Open **Boost Ports** from the Ports menu. No compilation required.

## First run

On first launch, select the language (Português do Brasil, English, Español,
Русский) and interface:

- **Simple**: mode toggles, short descriptions, and per-mode FPS test.
- **Advanced**: full paged menus (safe, medium, risky, Diablo, settings), with
  explanations and estimated gain before applying each item.

Both interfaces share the same profile. Changes made in one are reflected in the
other without redundant reapplication. The interface can be changed later in App
Settings.

## Modes

| Mode | Description | Typical gain |
|---|---|---|
| Light | Safe set: CPU/GPU performance within the cap, memory/ZRAM, automatic RAM, SD/IO, responsiveness, game mode | 0–2% FPS, better stability |
| Medium | Light + global profile, IRQ affinity, extra game mode, medium CPU/GPU/memory/SD items | 0–3% FPS, fewer stutters |
| Heavy | Medium + CPU/GPU unlocked to the highest step in the system table and GPU locked at max | 5–10% in CPU-limited games |
| Diablo | Heavy + CPU no-sleep, smaller audio buffer, airplane mode and extras, applied one by one with validation | 0–3% above Heavy, higher heat/battery use |

The project includes **156 options** total: 46 menu items and 111 built-in
CPU/GPU/memory/SD adjustments applied in steps (light ⊂ medium ⊂ heavy ⊂ diablo).
When the system does not expose a control, it is reported as unavailable in the
log. Full list: [docs/funcoes.md](docs/funcoes.md) and `docs/funcoes.xlsx`.

## Safety and limits

- Never exceeds the system frequency table. No voltage, DTB, kernel or boot
  changes. Overclock above the table is not applied.
- Does not pause Syncthing or the system frontend.
- Settings remain active when exiting the app (for gameplay). To revert, use
  **TURN BOOSTER OFF** in App Settings or reboot.
- Settings are not persistent across reboot. Exception: on some systems, network
  block (rfkill/airplane mode) may persist after boot; opening the app again
  clears it.
- If direct write fails, the app tries `sudo -n` (no password) only for that
  specific write; if denied, the item is marked unavailable.
- Gains can be zero when the device is already at its limit or the game is not
  limited by the adjusted resource. Reference measurement on RG35XX-Plus/Knulli:
  Heavy +9.4% and Diablo +9.9% in the app FPS test (CPU 1512 to 1704 MHz). This
  result is specific to that scenario.

## Logs

- `boostports/boost.log` — detailed log (rotates above 512 KB).
- `boostports/RELATORIO.txt` — before/after report per action.

When reporting an issue, include both files and the device model/OS.

## Documentation

- [Full tutorial](docs/tutorial.md)
- [Source code documentation](docs/CODIGO-FONTE.md)
- [All functions](docs/funcoes.md)
- [Compatibility](docs/compatibilidade.md)
- [Security](docs/seguranca.md)
- [Build from source](docs/compilar.md)
- [Architecture](docs/arquitetura.md)
- [Troubleshooting](docs/troubleshooting.md)

## Credits

- **YUKI BITS** — project creator.
- Tools: SDL2, OpenGL ES 2.0, zig cc.

## License

MIT — see [LICENSE](LICENSE).
