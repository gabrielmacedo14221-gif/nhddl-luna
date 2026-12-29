# PSBBN / ReNavi / Nexus background assets

The four compressed ReNavi/PSBBN resources are imported from the verified
background-port package with `tools/import_psbbn_assets.py`.

Five additional TIM2 files are embedded byte-for-byte from
`gabrielmacedo14221-gif/PSBBN-ARCHIVES-PS2`:

| LUNA asset | Archive source | Source blob SHA |
|---|---|---|
| `psbbn_space1_classic.tm2` | ReNavi `Resources/bn/script/common/texture/space_layer3_classic.tm2` | `9d3cbfdfe621d226a4f2b4a8f1a73a576a16d4c0` |
| `nexus_nebula_space0.tm2` | Nexus `Resources/__linux.4_dados/bn/nexus/appearance/wallpapers/nebula/space_layer1.tm2` | `cee08d46b2b0b2817b47a4e1a98f7dfaf0cf9238` |
| `nexus_nebula_space1.tm2` | Nexus `Resources/__linux.4_dados/bn/nexus/appearance/wallpapers/nebula/space_layer3.tm2` | `969a770ae3df6812a7c151af998a14ecc0256167` |
| `nexus_eclipse_space0.tm2` | Nexus `Resources/__linux.4_dados/bn/nexus/appearance/wallpapers/eclipse/space_layer1.tm2` | `e4341e688b19db66017945e98481abaa54e50417` |
| `nexus_eclipse_space1.tm2` | Nexus `Resources/__linux.4_dados/bn/nexus/appearance/wallpapers/eclipse/space_layer3.tm2` | Retrieved from the Nexus branch; embedded byte-for-byte. |

The menu exposes five stored visual styles: ReNavi 1.2.0, PSBBN Classic,
Nexus Original, Nexus Nebula and Nexus Eclipse. Only the active style's
textures are decoded and uploaded; inactive variants remain in the executable
without consuming runtime texture memory.

ReNavi uses its three script resources and shared cloud pattern. Classic and
Nexus snapshots use verified two-layer TIM2 pairs. Nexus `bg.bnx` has not been
fully disassembled, so its exact animation, camera, cloud-transition and
layout timing are not claimed as reproduced. Nexus looks reuse the shared
cloud pattern and compatible two-layer composition while preserving the
archive's texture artwork.
