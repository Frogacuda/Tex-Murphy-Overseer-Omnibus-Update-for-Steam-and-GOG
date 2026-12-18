.386
.model flat
option dotname
; Match the six game sections so MSVC assigns the final section numbers in the PDB.
.slot0 SEGMENT para public 'CODE'
DB 129000h DUP(0)
.slot0 ENDS
.slot1 SEGMENT para public 'CODE'
DB 0f000h DUP(0)
.slot1 ENDS
.slot2 SEGMENT para public 'CODE'
DB 60000h DUP(0)
.slot2 ENDS
.slot3 SEGMENT para public 'CODE'
DB 2000h DUP(0)
.slot3 ENDS
.slot4 SEGMENT para public 'CODE'
DB 59000h DUP(0)
.slot4 ENDS
.slot5 SEGMENT para public 'CODE'
DB 0d000h DUP(0)
.slot5 ENDS
END
