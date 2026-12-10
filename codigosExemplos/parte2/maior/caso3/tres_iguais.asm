CALL F1_iniciarPrograma
ST resultado, R0
HALT
F1_iniciarPrograma:
LD R1, #-4
ST v2_a, R1
LD R1, #-4
ST v3_b, R1
LD R1, #-4
ST v4_c, R1
LD R1, v2_a
ST v5_maior, R1
LD R1, v5_maior
LD R2, v3_b
SLT R3, R1, R2
ST t7, R3
LD R1, t7
BEQZ R1, L6
LD R1, v3_b
ST v5_maior, R1
L6:
LD R1, v5_maior
LD R2, v4_c
SLT R3, R1, R2
ST t9, R3
LD R1, t9
BEQZ R1, L8
LD R1, v4_c
ST v5_maior, R1
L8:
LD R0, v5_maior
RET
