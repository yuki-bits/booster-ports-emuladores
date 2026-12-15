# Contributing

Thanks for your interest in improving Booster Ports / Emuladores.

## Reporting issues

When opening an issue, include:

- Device model and OS (Knulli, muOS, ArkOS, dArkOS, version if available)
- App version (`v1.0` or `Beta 1`)
- What you expected vs. what happened
- `boostports/boost.log` and `boostports/RELATORIO.txt`

## Pull requests

- Keep changes focused and easy to review.
- Preserve project safety constraints:
  - do not exceed the system frequency table
  - no voltage/DTB/kernel/boot changes
  - do not pause Syncthing or the system frontend
  - do not restore settings automatically on exit (only via "Turn Booster Off" or reboot)
- Be explicit about whether a performance claim is measured or estimated, and include test context.
- Do not include personal data, tokens, or private device dumps in commits.
