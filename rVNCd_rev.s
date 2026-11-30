VERSION = 1
REVISION = 46

.macro DATE
.ascii "29.11.2026"
.endm

.macro VERS
.ascii "rVNCd 1.46"
.endm

.macro VSTRING
.ascii "rVNCd 1.46 (29.11.2026)"
.byte 13,10,0
.endm

.macro VERSTAG
.byte 0
.ascii "$VER: rVNCd 1.46 (29.11.2026)"
.byte 0
.endm
