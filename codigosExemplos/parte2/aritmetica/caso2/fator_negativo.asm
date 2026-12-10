CALL F1_iniciarPrograma
ST resultado, R0
HALT
F1_iniciarPrograma:
LD R1, #2
ST v2_a, R1
LD R1, #3
ST v3_b, R1
LD R1, #-3
ST v4_c, R1
LD R1, #-1
ST v5_d, R1
LD R1, #0
ST v6_resultado, R1
LD R1, v2_a
LD R2, v3_b
ADD R3, R1, R2
ST t7, R3
LD R1, t7
LD R2, v4_c
MUL R3, R1, R2
ST t8, R3
LD R1, t8
LD R2, v5_d
SUB R3, R1, R2
ST t9, R3
LD R1, t9
ST v6_resultado, R1
LD R0, v6_resultado
RET
