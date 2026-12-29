/* Original PSBBN compressed resources, embedded without conversion. */
.section .rodata
.balign 128
.global psbbnSpace0Compressed
psbbnSpace0Compressed:
.incbin "psbbn_space0.tm2z"
.global psbbnSpace0CompressedSize
psbbnSpace0CompressedSize:
.long psbbnSpace0CompressedEnd - psbbnSpace0Compressed
psbbnSpace0CompressedEnd:
.balign 128
.global psbbnSpace1Compressed
psbbnSpace1Compressed:
.incbin "psbbn_space1.tm2z"
.global psbbnSpace1CompressedSize
psbbnSpace1CompressedSize:
.long psbbnSpace1CompressedEnd - psbbnSpace1Compressed
psbbnSpace1CompressedEnd:
.balign 128
.global psbbnSpace2Compressed
psbbnSpace2Compressed:
.incbin "psbbn_space2.tm2z"
.global psbbnSpace2CompressedSize
psbbnSpace2CompressedSize:
.long psbbnSpace2CompressedEnd - psbbnSpace2Compressed
psbbnSpace2CompressedEnd:
.balign 128
.global psbbnCloud0000Compressed
psbbnCloud0000Compressed:
.incbin "psbbn_cloud_pattern_0000.rawz"
.global psbbnCloud0000CompressedSize
psbbnCloud0000CompressedSize:
.long psbbnCloud0000CompressedEnd - psbbnCloud0000Compressed
psbbnCloud0000CompressedEnd:
.balign 128
.global psbbnClassicLayer1
psbbnClassicLayer1:
.incbin "psbbn_space1_classic.tm2"
.global psbbnClassicLayer1Size
psbbnClassicLayer1Size:
.long psbbnClassicLayer1End-psbbnClassicLayer1
psbbnClassicLayer1End:
.balign 128
.global psbbnNexusNebula0
psbbnNexusNebula0:
.incbin "nexus_nebula_space0.tm2"
.global psbbnNexusNebula0Size
psbbnNexusNebula0Size:
.long psbbnNexusNebula0End-psbbnNexusNebula0
psbbnNexusNebula0End:
.balign 128
.global psbbnNexusNebula1
psbbnNexusNebula1:
.incbin "nexus_nebula_space1.tm2"
.global psbbnNexusNebula1Size
psbbnNexusNebula1Size:
.long psbbnNexusNebula1End-psbbnNexusNebula1
psbbnNexusNebula1End:
.balign 128
.global psbbnNexusEclipse0
psbbnNexusEclipse0:
.incbin "nexus_eclipse_space0.tm2"
.global psbbnNexusEclipse0Size
psbbnNexusEclipse0Size:
.long psbbnNexusEclipse0End-psbbnNexusEclipse0
psbbnNexusEclipse0End:
.balign 128
.global psbbnNexusEclipse1
psbbnNexusEclipse1:
.incbin "nexus_eclipse_space1.tm2"
.global psbbnNexusEclipse1Size
psbbnNexusEclipse1Size:
.long psbbnNexusEclipse1End-psbbnNexusEclipse1
psbbnNexusEclipse1End:
