# LUNA PSBBN / ReNavi / Nexus — Project Status Report

**Updated:** 2026-12-29  
**Working branch:** `renavi-1.2.0-fidelity`  
**Baseline branch:** `luna-BBN`  
**Repository:** [gabrielmacedo14221-gif/nhddl-luna](https://github.com/gabrielmacedo14221-gif/nhddl-luna)  
**Asset archive:** [gabrielmacedo14221-gif/PSBBN-ARCHIVES-PS2](https://github.com/gabrielmacedo14221-gif/PSBBN-ARCHIVES-PS2)

> This is the living engineering log for the background-rendering work. It distinguishes code changes from tests actually completed. A successful compile is not proof of correct rendering on PS2 hardware.

## 1. Project objective

Integrate faithful PSBBN/ReNavi background rendering into LUNA while preserving existing LUNA appearance options. The current scope is deliberately limited to the animated background: nebula/space layers, cloud particles, transitions, and appearance selection. Cube/menu redesign is outside this workstream unless separately requested.

The implementation must preserve the existing LUNA launcher and Neutrino game-launching behavior.

## 2. Current status

| Area | Status | Notes |
|---|---|---|
| Appearance option registration | Implemented | PSBBN background is part of the background selection path. |
| Five background looks | Implemented in settings/renderer mapping | ReNavi 1.2.0, PSBBN Classic, Nexus Original, Nexus Nebula, Nexus Eclipse. |
| Original artwork import | Implemented | TIM2 and cloud assets embedded from the archive repository. |
| Native background renderer | In progress | Plane composition, alpha transitions and particle shell are implemented; camera bridge remains incomplete. |
| TIM2 loading | Under correction | Current user test reports `PSBBN layer 1 texture load failed`; this report records the corresponding parser fix attempt. |
| GitHub CI | Not a complete validation yet | Previous workflow attempts stopped at the external Neutrino header dependency `neutrino/common/include/mmce_shared.h`; inspect the latest workflow before relying on CI. |
| PS2/emulator visual validation | Pending | Requires a fresh ELF built with the user's PS2DEV Toolkit and a runtime test. |
| Merge to `luna-BBN` | Not done | Keep the work isolated until the user approves. |

## 3. Active error and parser correction

### Reported runtime error

`PSBBN layer 1 texture load failed`

This message is raised when the first primary texture fails validation or allocation in `psbbnLoadTim2()`. It is not a menu-enumeration failure.

### Relevant TIM2 structure

The loader reads the 16-byte TIM2 file header followed by a 48-byte picture header. The picture header contains total size, CLUT size, image size, header size, palette colour count, picture format, mipmap count, CLUT type, image type, dimensions and GS register values.

The CLUT type byte is not a plain enum: its low bits encode the palette colour format, while upper bits can carry valid CLUT flags. A strict comparison of the entire byte to `3` can reject a valid RGBA32 CLUT that has additional flag bits set.

### Code correction in this revision

The validation now checks the RGBA32 encoding bits using:

```c
(clutType & 0x3FU) == 3U
```

It no longer rejects a valid texture solely because an upper CLUT flag is present. The existing CSM1 and GS CPSM checks remain in place.

**Important:** this is a targeted correction based on the TIM2 field definition. It still needs a fresh compile and a runtime test against the actual ReNavi asset. If the error persists, the next diagnostic step is to expose individual parser rejection codes (file header, picture count, picture sizes, PSM/image type, CPSM/CSM, palette size, allocation) rather than broadening validation blindly.

## 3A. Follow-up after the first-layer failure persisted

The user confirmed that the CLUT-mask change did not resolve the runtime error. The actual archived ReNavi layer-0 TIM2 was then parsed independently from its raw bytes. Its header values are:

| Field | Verified value |
|---|---:|
| File size | 262,272 bytes |
| TIM2 version / picture count | 4 / 1 |
| Picture header size | 48 bytes |
| Total picture size | 262,256 bytes |
| Image size / CLUT size | 262,144 / 64 bytes |
| Width × height | 1024 × 512 |
| Image type / GS PSM | 4 / 0x14 (PSMT4) |
| Palette entries / CLUT type | 16 / 3 |
| TEX0 CPSM / CSM | 0 (CT32) / 0 |

These values satisfy the current parser's documented PSMT4, size, and palette checks. Therefore the previous change was not a sufficient diagnosis and must not be described as a confirmed fix.

### New diagnostic instrumentation

The latest code revision assigns distinct loader failure codes and shows the exact first- or second-layer stage in the appearance preview:
1. invalid asset pointer/size;
2. decompression failure;
3. invalid TIM2 file header;
4. invalid picture bounds/dimensions;
5. unsupported PSM/image type;
6. unsupported CLUT format or image size;
7. insufficient CLUT size;
8. EE RAM allocation failure.

This is an instrumented diagnostic build, not yet a confirmed fix. The next PS2/emulator run should report the new specific message. If it reports a stage that the independently inspected source bytes should pass, inspect the linked ELF symbols and embedded byte range (psbbnSpace0Data, psbbnSpace0DataSize) next. If it reaches allocation failure, investigate EE heap pressure and alignment. If it reaches format rejection, log the actual TEX0/PSM fields from the runtime buffer.

## 3B. Root-cause correction for "TIM2 decompression failed"

The diagnostic run returned `PSBBN L1: TIM2 decompression failed`. Inspection found a concrete loader logic defect: raw TIM2 was recognized only when BOTH its magic was `TIM2` AND its runtime byte count exactly matched a separately hard-coded expanded-size constant. If the byte count differs, the loader incorrectly sends the raw TIM2 bytes to zlib `uncompress()`, which fails.

The loader now detects raw data using the TIM2 magic alone and uses the actual embedded byte count for all picture-bound checks. The expected expanded size is used only on the compressed-data path. This also supports raw TIM2 variants with different palette/mipmap sizes. Allocation failure for the compressed path is reported separately from decompression failure.

This is a targeted root-cause correction for the exact observed diagnostic. It is not marked hardware-verified until a newly compiled ELF loads the first layer successfully.

## 4. Source assets and provenance

The original ReNavi assets are embedded byte-for-byte from the archive repository's `ReNavi` branch. The Nexus wallpaper assets are from its `Nexus` branch.

### ReNavi 1.2.0

| LUNA resource | Archive source |
|---|---|
| `assets/psbbn/psbbn_space0_original.tm2` | `bn/script/common/texture/space_layer1.tm2` |
| `assets/psbbn/psbbn_space1_original.tm2` | `bn/script/common/texture/space_layer3.tm2` |
| `assets/psbbn/psbbn_space2_far.tm2` | `bn/script/common/texture/space1024.tm2` |
| `assets/psbbn/psbbn_space1_classic.tm2` | `bn/script/common/texture/space_layer3_classic.tm2` |
| `assets/psbbn/psbbn_cloud_pattern_0000.raw` | `bn/data/tex/cloud_pattern_0000.raw` |

### Nexus

| LUNA resource | Archive source |
|---|---|
| `assets/psbbn/nexus_nebula_space0.tm2` | `appearance/wallpapers/nebula/space_layer1.tm2` |
| `assets/psbbn/nexus_nebula_space1.tm2` | `appearance/wallpapers/nebula/space_layer3.tm2` |
| `assets/psbbn/nexus_eclipse_space0.tm2` | `appearance/wallpapers/eclipse/space_layer1.tm2` |
| `assets/psbbn/nexus_eclipse_space1.tm2` | `appearance/wallpapers/eclipse/space_layer3.tm2` |

See `assets/psbbn/README.md` for the recorded source blob hashes and asset mapping. Do not replace these with older approximate LUNA artwork.

## 5. Implemented architecture

- `src/ui/psbbn_background.c`: TIM2/cloud loading, look-to-texture mapping, alpha transitions, cloud particles, background planes and drawing.
- `src/ui/psbbn_background_art.S`: embeds the original texture and cloud resources into the ELF.
- `include/ui/psbbn_background.h`: renderer interface and appearance-look enumeration.
- `src/ui/appearance.c`: persists and loads appearance settings.
- `src/ui/appearance_menu.c`: appearance preview, switching and error reporting.
- `src/ui/view_scroll.c`: routes the selected library background to the appropriate renderer.
- `assets/psbbn/`: source textures and provenance documentation.

### Background composition

The ReNavi renderer currently models two primary space layers, the optional far layer for the ReNavi look, and the cloud particle shell. Rich/Poor layout alternation, layer alpha changes and the startup cover are implemented. Camera-pose messages from the original scene (`AJST`, `CRCT`, `LINK`, `RELS`) still need a LUNA camera bridge for full equivalence.

The Nexus scripts have not been fully reverse-engineered. The Nexus looks currently reuse the shared composition with their archived texture pairs; exact Nexus-specific animation/camera behavior is not claimed.

## 6. Recent engineering history

- Created the isolated `renavi-1.2.0-fidelity` branch from the LUNA BBN work.
- Added the PSBBN background renderer and appearance-look selection.
- Imported original ReNavi 1.2.0 and Nexus wallpaper resources from the user's archive repository.
- Adjusted primary/far layer behavior, Rich/Poor rotations, cloud framing and alpha conversion.
- Corrected initialization so the PSBBN renderer is only prepared when PSBBN is selected.
- Reworked TIM2 loading to parse raw embedded assets in place, avoiding an unnecessary full-file staging copy.
- Added explicit GS texture TBW calculation and cleanup after partial texture allocation.
- Added specific appearance-preview error reporting.
- Current follow-up: fix overly strict TIM2 CLUT-type validation after the PS2 reported the first-layer load failure.

Older commits and workflow results remain visible in the Git history and Actions page; this report does not treat a failed or incomplete CI run as a successful build.

## 7. Build environment and repeatable test procedure

The user's established build environment is Android Termux with Debian proot and PS2DEV Toolkit. Keep the existing toolkit and dependencies; do not replace the workspace or require Git in the compile step.

Known workspace:
- Toolkit: `/root/PS2DEV`
- Toolchain: `/root/PS2DEV/Toolchain`
- Workspace: `/root/PS2DEV/PS2Build`
- Projects: `/root/PS2DEV/PS2Build/projects`
- Active project folder: `nhddl-luna-renavi-1.2.0-fidelity`

Repeatable validation:
1. Download the ZIP for `renavi-1.2.0-fidelity`.
2. Import it into a fresh project folder so stale source files cannot be mixed with the new revision.
3. Keep the existing Toolkit's PS2SDK, gsKit, Neutrino and mmceman dependencies.
4. Compile using the Toolkit's normal project workflow.
5. Confirm that the ELF timestamp/hash corresponds to the new source revision.
6. On PS2 or emulator, open Appearance → Backgrounds and select the ReNavi/PSBBN option.
7. Record whether the first and second texture layers load, whether the preview appears, and whether switching between all five looks works.
8. Check the other existing LUNA backgrounds to ensure no regression.
9. Capture the exact on-screen error and ELF hash if a failure remains.

Do not claim hardware validation until step 6 onward has actually been completed.

## 8. Remaining work — ordered backlog

### P0 — make the background load reliably
- [ ] Compile the current CLUT-mask correction.
- [ ] Verify the ReNavi layer 0 TIM2 header fields against the actual embedded bytes.
- [ ] If it still fails, add parser rejection codes and display the precise failure reason.
- [ ] Verify the second layer and optional far layer.
- [ ] Test all five appearance looks and switching repeatedly.
- [ ] Verify texture upload, palette order, filtering and memory cleanup on real PS2/emulator.

### P1 — visual fidelity
- [ ] Compare rendered output against authentic ReNavi 1.2.0 / PSBBN Classic screenshots, not generic web imagery.
- [ ] Verify colors, scale, crop, layer depth, alpha, cloud particle density and movement.
- [ ] Verify 480i/480p 4:3 and 720p 16:9 behavior without changing the established LUNA video-mode rules.
- [ ] Implement the missing camera-pose bridge if the original script behavior requires it.
- [ ] Validate startup cover and Rich/Poor transitions over time.

### P2 — Nexus fidelity
- [ ] Disassemble and document Nexus `bg.bnx`.
- [ ] Identify Nexus-specific layer timing, camera, cloud and transitions.
- [ ] Avoid presenting shared ReNavi behavior as exact Nexus behavior.

### P3 — release hygiene
- [ ] Add a reproducible host-side TIM2 validation test for the embedded resources.
- [ ] Make CI include the required Neutrino headers or a documented dependency checkout.
- [ ] Produce and hash a release ELF after a successful full build.
- [ ] Keep the feature branch isolated until user approval to merge.

## 9. Known constraints and non-goals

- No claim of exact Nexus animation until `bg.bnx` is reverse-engineered.
- No claim of complete ReNavi camera equivalence until camera-pose messages are bridged.
- No unrelated changes to cubes, labels, utility menu or game library layout in this background-only workstream.
- No merge into `luna-BBN` without explicit approval.
- A GitHub source update, CI compile, emulator test and physical PS2 test are separate validation levels and must be reported separately.

## 10. Current handoff

The immediate blocker is the first ReNavi TIM2 layer validation. The current source revision masks valid upper CLUT flag bits while preserving the RGBA32/CSM1 checks. Build and runtime validation are still required before this issue can be marked resolved.
