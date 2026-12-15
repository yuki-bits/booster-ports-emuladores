# Build from source

## Requirements

- `zig` (uses `zig cc`)

## Build (official target)

ARM64, glibc 2.17:

```sh
zig cc -target aarch64-linux-gnu.2.17 -O2 -Wall -Wextra -std=gnu11 -s -o boostports src/*.c -ldl -lpthread -lm
```

The binary loads SDL2/GLES2 from the handheld system at runtime via `dlopen`.

## Packaging (manual)

1. Place the `boostports` binary in the `boostports/` folder together with:
   - `logo.png`
   - `LEIA-ME.txt`
   - `CREDITOS.txt`
2. Place the launcher `Boost Ports.sh` at the package root.
3. Place horizontal images in `images/`:
   - `Boost Ports-image.png`
   - `Boost Ports-thumb.png`
4. Do not include `gamelist.xml`.

For source structure and implementation details, see [CODIGO-FONTE.md](CODIGO-FONTE.md).
