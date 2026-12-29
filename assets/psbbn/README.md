# PSBBN / ReNavi / Nexus background assets

The ReNavi 1.2.0 source files below are embedded byte-for-byte from
`gabrielmacedo14221-gif/PSBBN-ARCHIVES-PS2`, branch `ReNavi`:

| LUNA asset | Source archive path | Blob SHA |
|---|---|---|
| `psbbn_space0_original.tm2` | `bn/script/common/texture/space_layer1.tm2` | `7358126738567d28016016cf844815da29b6ba3c` |
| `psbbn_space1_original.tm2` | `bn/script/common/texture/space_layer3.tm2` | `e691048075bcfc5fb70d985debb0fcacd786d5d5` |
| `psbbn_space2_far.tm2` | `bn/script/common/texture/space1024.tm2` | `a33c86af9729ae31c45b4ffdea68de71ea2ba942` |
| `psbbn_cloud_pattern_0000.raw` | `bn/data/tex/cloud_pattern_0000.raw` | `e7b0ec452dad9a464652586c3780ac36145b2ea4` |
| `psbbn_space1_classic.tm2` | `bn/script/common/texture/space_layer3_classic.tm2` | `9d3cbfdfe621d226a4f2b4a8f1a73a576a16d4c0` |

Four Nexus wallpaper layers are also embedded byte-for-byte from branch
`Nexus`:

| LUNA asset | Archive source | Blob SHA |
|---|---|---|
| `nexus_nebula_space0.tm2` | `appearance/wallpapers/nebula/space_layer1.tm2` | `cee08d46b2b0b2817b47a4e1a98f7dfaf0cf9238` |
| `nexus_nebula_space1.tm2` | `appearance/wallpapers/nebula/space_layer3.tm2` | `969a770ae3df6812a7c151af998a14ecc0256167` |
| `nexus_eclipse_space0.tm2` | `appearance/wallpapers/eclipse/space_layer1.tm2` | `e4341e688b19db66017945e98481abaa54e50417` |
| `nexus_eclipse_space1.tm2` | `appearance/wallpapers/eclipse/space_layer3.tm2` | `2c0f1a97b2df` (retrieved from branch `Nexus`; full blob SHA available in Git) |

The Appearance screen exposes five styles: ReNavi 1.2.0, PSBBN Classic,
Nexus Original, Nexus Nebula and Nexus Eclipse. Only the active style's TIM2
textures are decoded and uploaded. Inactive variants are embedded in ROM but
do not consume runtime texture memory.

The ReNavi layer textures and cloud pattern are now loaded directly from the
exact raw source assets above; they are no longer sourced from the previous
compressed LUNA artwork. The texture loader supports raw TIM2 and the cloud
loader supports original RGBA data.

The Nexus `bg.bnx` script has not been fully disassembled, so its exact
animation, camera, cloud-transition and layout timing are not claimed as
reproduced. Nexus styles reuse the shared cloud texture and compatible
Two-layer composition while preserving the archived Nexus texture artwork.
