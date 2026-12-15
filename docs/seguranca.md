# Safety

Booster Ports / Emuladores is designed to apply system-level performance tweaks conservatively.

## Safety guarantees

- Never exceeds the system frequency table.
- No voltage, DTB, kernel, boot, or partition changes.
- No overclock above the system table is applied.
- Does not pause Syncthing or the system frontend/menu.
- "Extra game mode" only stops known active services via the system service manager (no `SIGSTOP`).
- Changes are applied one item at a time with validation.
- FPS tests include a thermal guard (75 °C).

## Reverting and persistence

- Exiting the app does not restore settings automatically (so the boost remains active for games).
- Use **TURN BOOSTER OFF** in App Settings to restore changes, or reboot the device.
- Adjustments are not persistent across reboot.
- Exception: on some systems, network block (`rfkill` / airplane mode) may persist after boot; opening the app again clears it.

## Privileges and logging

- If a direct write fails, the app may attempt `sudo -n` (no password) only for that specific write. If denied, the item is marked unavailable.
- Logs rotate at 512 KB (`boostports/boost.log`).
- The app does not send or rewrite the user's `gamelist.xml`.
