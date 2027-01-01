# NULD renderer integration probe

This separate diagnostic ELF initializes the NULD-derived graphics engine in native 1280x720 mode and draws a fixed test pattern to validate GS mode, framebuffer presentation, coordinates, clipping, gradients and the font atlas.

## Build

From the LUNA CMake build directory:

```sh
cmake --build build --target nuld_renderer_probe_unc
```

The packed output is `build/nuld-renderer-probe.elf`.

## Run

Launch this ELF on a PS2 connected to a display that accepts 720p. The image remains static until the console is reset or powered off. Do not use it as a replacement for `luna.elf`.

## Source and license

The renderer and generated font/UI atlases are copied from Daniel Noé's NULD project, branch `master`, commit `1fe050298b79bac9f7a8cff3db7996a7141687ea`. The upstream GPL-3.0 license is included in this directory. The probe's `main.c` is new for this repository.

This stage validates only the standalone native 720p graphics path. It does not port LUNA screens, visual effects, cube rendering or the existing runtime/backend.
