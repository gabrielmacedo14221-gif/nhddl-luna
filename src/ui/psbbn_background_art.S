/* Original ReNavi/PSBBN and Nexus artwork, embedded byte-for-byte. */
.section .rodata
.balign 128
.global psbbnSpace0Data
psbbnSpace0Data:
.incbin "psbbn_space0_original.tm2"
.global psbbnSpace0DataSize
psbbnSpace0DataSize:
.long psbbnSpace0DataEnd-psbbnSpace0Data
psbbnSpace0DataEnd:
.balign 128
.global psbbnSpace1Data
psbbnSpace1Data:
.incbin "psbbn_space1_original.tm2"
.global psbbnSpace1DataSize
psbbnSpace1DataSize:
.long psbbnSpace1DataEnd-psbbnSpace1Data
psbbnSpace1DataEnd:
.balign 128
.global psbbnSpace2Data
psbbnSpace2Data:
.incbin "psbbn_space2_far.tm2"
.global psbbnSpace2DataSize
psbbnSpace2DataSize:
.long psbbnSpace2DataEnd-psbbnSpace2Data
psbbnSpace2DataEnd:
.balign 128
.global psbbnCloud0000Data
psbbnCloud0000Data:
.incbin "psbbn_cloud_pattern_0000.raw"
.global psbbnCloud0000DataSize
psbbnCloud0000DataSize:
.long psbbnCloud0000DataEnd-psbbnCloud0000Data
psbbnCloud0000DataEnd:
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
