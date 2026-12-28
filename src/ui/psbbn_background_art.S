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
