LD R1, #0
ST v10_n, R1
LD R1, #0
ST t11, R1
LD R1, #0
ST p3_n, R1
LD R1, #0
ST t5, R1
LD R1, #0
ST t6, R1
LD R1, #0
ST t7, R1
CALL F1_iniciarPrograma
ST resultado, R0
HALT
F2_calcularFatorial:
LD R1, #1
LD R2, p3_n
SLT R3, R1, R2
ST t5, R3
LD R1, t5
BNEZ R1, L4
LD R0, #1
RET
L4:
LD R1, p3_n
LD R2, #1
SUB R3, R1, R2
ST t6, R3
LD R1, t6
ST t7, R1
LD R1, t7
PUSH R1
LD R1, t6
PUSH R1
LD R1, t5
PUSH R1
LD R1, p3_n
PUSH R1
LD R1, t7
ST p3_n, R1
CALL F2_calcularFatorial
ST t8, R0
POP R1
ST p3_n, R1
POP R1
ST t5, R1
POP R1
ST t6, R1
POP R1
ST t7, R1
LD R1, p3_n
LD R2, t8
MUL R3, R1, R2
ST t9, R3
LD R0, t9
RET
F1_iniciarPrograma:
LD R1, #1
ST v10_n, R1
LD R1, v10_n
ST t11, R1
LD R1, t11
PUSH R1
LD R1, v10_n
PUSH R1
LD R1, t11
ST p3_n, R1
CALL F2_calcularFatorial
ST t12, R0
POP R1
ST v10_n, R1
POP R1
ST t11, R1
LD R0, t12
RET
