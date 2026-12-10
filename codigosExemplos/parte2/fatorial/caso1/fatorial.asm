CALL F1_iniciarPrograma
ST resultado, R0
HALT
F1_iniciarPrograma:
LD R1, #5
ST v2_n, R1
LD R1, #1
ST v3_produto, R1
L4:
LD R1, #1
LD R2, v2_n
SLT R3, R1, R2
ST t6, R3
LD R1, t6
BEQZ R1, L5
LD R1, v3_produto
LD R2, v2_n
MUL R3, R1, R2
ST t7, R3
LD R1, t7
ST v3_produto, R1
LD R1, v2_n
LD R2, #1
SUB R3, R1, R2
ST t8, R3
LD R1, t8
ST v2_n, R1
BR L4
L5:
LD R0, v3_produto
RET
