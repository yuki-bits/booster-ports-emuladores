# Compatibility

## Target devices

- Anbernic H700 family (e.g., RG35XX-Plus and related models)
- R36S / RK3326 (original and compatible clones)

## Supported systems

- Knulli
- muOS
- ArkOS
- dArkOS

## Notes

- Device/SoC/OS detection is read-only.
- Frequency adjustments respect the device's actual system frequency table (no invented values for clones with lower caps).
- Button mapping (A/B) is detected by model, with saved calibration for unknown models.
- If the kernel/OS does not expose a control, the item is reported as unavailable in the log (not shown as falsely enabled).
