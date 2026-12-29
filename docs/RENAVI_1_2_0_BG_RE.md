# ReNavi 1.2.0 background — reverse-engineering notes

Input material: user-supplied `common.zip` containing `bg.amx`, `bg.xml`, and the six TIM2 textures under `common/texture/`.

Target integration: `src/ui/psbbn_background.c` on branch `renavi-1.2.0-fidelity`.

## Verified resource inventory

| File | TIM2 dimensions | GS format | Role established by evidence |
|---|---:|---|---|
| `space_layer1.tm2` | 1024x512 | PSMT4, 16-color RGBA32 CLUT | XML resource `space0`, first primary plane |
| `space_layer3.tm2` | 512x256 | PSMT8, 256-color RGBA32 CLUT | XML resource `space1`, second primary plane |
| `space1024.tm2` | 1024x512 | PSMT4, 16-color RGBA32 CLUT | XML resource `space2`, optional/look-dependent third plane |
| `space_layer2.tm2` | 1024x512 | PSMT4, 16-color RGBA32 CLUT | Present in the package; no reference found in this `bg.xml` or the `bg.amx` strings/disassembly inspected |
| `space_layer3_classic.tm2` | 1024x512 | PSMT4, 16-color RGBA32 CLUT | Alternative texture path embedded in `bg.amx`; associated with the non-default `scnfGetLook()` branch |
| `textfield.tm2` | 46x46 | PSMT8, 256-color RGBA32 CLUT | Present in the package; not referenced by the background script's XML resource IDs |

The XML declares a 640x480 source canvas and maps `space0`, `space1`, and `space2` to `space_layer1.tm2`, `space_layer3.tm2`, and `space1024.tm2` respectively.

## AMX format and imports

- AMX magic: `0xF1E0`
- File version / AMX version: `6 / 6`
- Flags: `0x04` (compact bytecode)
- Original file size: 7,321 bytes
- Expanded image: 16,812 bytes
- Imports: 48 native functions
- The compact image was expanded and its instruction stream disassembled; all decoded instructions in the image were recognized by the analysis script.

Imported natives include the image/XML functions, scene/plane creation and transforms, animation, camera/quaternion operations, window-scene access, message queue operations, and `scnfGetLook`.

## Scene behavior recovered from bg.amx

### Main camera and display framing
The script initializes its own camera at the origin with quaternion `(0,1,0,0)`. It calls `map_screen_point` at the source screen center and stores the resulting depth as `g_layer_dist`. The actual depth is therefore derived from the active display/camera setup, not a fixed 500-unit constant.

### Black startup cover and edge plane
A black 2D plane covers the screen and fades out after the `STRT` message (default 2,000 ms). A separate edge plane is configured with `COL4` and `CLIP`; the current LUNA renderer has not yet reproduced this edge treatment.

### Cloud object
The script creates a Cloud object at `(0,0,-20000)`, looks it at the scene origin, and sets local scale to `15000` on each axis. Its options include:
- `CDW = (0.1, 0.1, 0.0, 0.5)` color jitter
- `NSPR = 50` primary sprites
- `NDSP = 25` secondary sprites
- cloud color `(0.3, 0.5, 1.0, 0.7)`
- additive blend for primary particles and alpha blend for secondary particles

The shell-alpha expression and particle wrap behavior were cross-checked against the related Open-BN Cloud implementation. This is a reference implementation, not proof that every internal detail of the ReNavi 1.2.0 runtime is identical.

### Primary space planes
The primary pair is created through the script helper:
- plane dimensions: `1024 x 512` multiplied by the plane scale
- plane position: `(x,y,z)` multiplied by the same scale
- texture blend: additive (`ALPH = BLEND_ADD`)
- alpha animation: linear

The common scale factor is also applied to the plane's distance from the camera, so it largely cancels in perspective projection. It must not be implemented as a simple independent screen-size multiplier.

### Rich/Poor layouts
The two primary planes change as follows (coordinates are source-script plane offsets):

| Layout | First plane | Second plane | Rotation |
|---|---|---|---|
| Rich 1 | `space0`, (0,1), scale 40, alpha 0.8 | `space1`, (0,1), scale 25, alpha 1.0 | First plane rotated 180 degrees |
| Rich 2 | `space0`, (0,1), scale 40, alpha 0.8 | `space1`, (0,1), scale 25, alpha 1.0 | Second plane rotated 180 degrees |
| Poor 1 | `space1`, (-80,-32), scale 40, alpha 0.7 | `space1`, (50,38), scale 25, alpha 1.0 | First plane rotated 180 degrees |
| Poor 2 | `space1`, (-80,32), scale 40, alpha 0.7 | `space1`, (50,-38), scale 25, alpha 1.0 | Second plane rotated 180 degrees |

A `RICH` or `POOR` message fades the primary pair out, destroys/recreates it in the alternate layout, then fades the new pair in. `FADE` directly targets the alpha of the two primary planes.

### The third plane and look selection
The AMX has a separate helper that creates a plane using the stored `space2` texture at scale 55 and alpha 0.5. The helper checks that the texture exists and that the stored look value is zero. Thus the third plane is not part of the Rich/Poor two-plane replacement; it is an independent, default-look layer. LUNA's PSBBN preset currently treats the default look as active and retains this layer while the primary pair changes.

The script also re-reads `scnfGetLook()` while running and can decode an alternative classic texture path. LUNA still needs an explicit user-facing mapping for this look setting before it can reproduce every alternate-look transition.

### Camera synchronization messages
The script handles:
- `LINK`: enable camera linking and set position/rotation follow fractions
- `AJST`: ease the background camera toward the main camera pose
- `CRCT`: animate back to the base pose
- `RELS`: reset or animate release of the link
- `STRT`, `FADE`, `POOR`, `RICH`, `CLDR`, and `CPTN`: startup, layer transitions, cloud size, and cloud-pattern selection

LUNA does not currently expose the same ReNavi scene-camera graph to this renderer. Camera pose following remains a separate integration task.

## Changes in this branch

Commit: `770abd1db797d3da28d2eca152e941c38cde3969`

Updated `src/ui/psbbn_background.c` to:
1. Keep the `space2` alpha independent from `FADE` and Rich/Poor transitions.
2. Keep the third plane behind the primary pair for the default look.
3. Alternate the 180-degree rotation between Rich 1/Rich 2 and Poor 1/Poor 2.
4. Project the cloud sprites against the same 2:1 plane framing as the background, instead of the output viewport width.
5. Convert cloud alpha from the 0..255 particle range into the GS 0..128 alpha range, while applying the source Cloud alpha of 0.7.

The change is isolated on `renavi-1.2.0-fidelity`; it does not modify `luna-BBN`.

## Remaining work

1. Compile this branch with the user's PS2DEV Toolkit and inspect warnings/errors.
2. Test the 4:3 480p framing on the actual PS2, comparing the three layers and cloud alignment to ReNavi.
3. Test the 720p 16:9 output separately; confirm that only additional horizontal framing is revealed.
4. Add the look-selection mapping for the classic texture path and verify whether `space_layer2.tm2` is used by another script in the same ReNavi package.
5. Reproduce the black edge plane and camera-pose follow messages.
6. Compare cloud pattern index handling with the full ReNavi resource set; this ZIP contains the texture assets but does not include a separate cloud pattern image.

The GitHub Actions build for this branch compiled `src/ui/psbbn_background.c` successfully (the log reached and completed `psbbn_background.c.obj`). The overall job then stopped in `src/devices/mmce.c` because the CI checkout did not contain the sibling dependency `../neutrino/common/include/mmce_shared.h`. The repository's `.gitmodules` declares only `iop/mmceman`, so this custom Neutrino header is not fetched by that workflow. The PSBBN renderer object itself therefore passed compilation, but no complete LUNA ELF artifact was produced by CI.

No complete PS2 ELF build or real-hardware test is claimed by this document.


## ReNavi / Classic / Nexus look selection

The Appearance screen stores a separate `psbbnLook` field (record version 14;
version 13 and older records default to ReNavi). Under Backgrounds >
PSBBN Original, the Visual style row selects:

| Setting | Texture mapping | Planes |
|---|---|---:|
| ReNavi 1.2.0 | ReNavi `space_layer1`, `space_layer3`, `space1024` | 3 |
| PSBBN Classic | ReNavi `space_layer1` + `space_layer3_classic` | 2 |
| Nexus Original | Nexus Original snapshot pair, byte-identical to Classic | 2 |
| Nexus Nebula | Nexus `nebula/space_layer1` + `space_layer3` | 2 |
| Nexus Eclipse | Nexus `eclipse/space_layer1` + `space_layer3` | 2 |

Five additional TIM2 files are embedded as raw, unmodified data. The loader
accepts both the original zlib-compressed resources and raw TIM2 files. Only
the selected style is decoded into EE memory and uploaded to GS VRAM.

The archived Nexus XML confirms a dynamic two-layer wallpaper pair. The Nexus
`bg.bnx` has not yet been completely disassembled, so its exact animation,
camera, cloud movement and layout transitions remain fidelity gaps. Nexus
variants currently reuse the shared cloud texture and compatible two-layer
composition rather than claiming full runtime parity.

The selected style is saved independently from the background and restored
during startup and live Appearance previews. The new field is appended to
the v13 record so existing settings migrate without loss and default to
ReNavi.

Still not reproduced: the separate edge plane (`COL4/CLIP`) and camera-pose
bridge for `LINK/AJST/CRCT/RELS`.


## Raw source resources

The first four ReNavi source resources in `assets/psbbn/README.md` are the
exact files from the ReNavi archive branch, not converted screenshots or
repacked LUNA-era artwork. The assembly embeds those resources directly.
The TIM2 reader validates the raw container metadata before uploading each
texture, retaining the palette/indexed pixel data and GS format unchanged.
