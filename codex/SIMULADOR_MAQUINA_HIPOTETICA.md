# Simulador de máquina hipotética — Referência técnica

## 1. Objetivo e escopo

Simulador didático de código assembly inspirado na máquina hipotética de Aho, com instruções adicionais para operações de pilha e chamadas de funções, como `PUSH`, `POP`, `CALL` e `RET`.

O conjunto de instruções não corresponde literalmente ao apresentado no livro de Aho nem ao do Intel 8085. Ao gerar código para este simulador, utilize a sintaxe e as instruções documentadas neste arquivo.

## 2. Modelo de execução

| Componente | Especificação |
| --- | --- |
| Tipo de dado | Inteiros de 32 bits com sinal |
| Registradores gerais | `R0`, `R1`, `R2`, `R3`, `R4`, `R5`, `R6`, `R7` |
| Contador de programa | `PC` |
| Ponteiro de pilha | `SP`, igual à quantidade de elementos empilhados |
| Memória | Variáveis identificadas por nome |
| Divisão inteira | Truncamento em direção a zero |
| Estado de execução | Independente para cada aba do navegador |

## 3. Sintaxe assembly

| Elemento | Regra | Exemplo |
| --- | --- | --- |
| Registrador | `R0` a `R7` | `R1` |
| Operando imediato | Prefixo `#` | `#5` |
| Variável | Nome sensível a maiúsculas e minúsculas | `a` |
| Rótulo | Definição terminada em `:`; não diferencia maiúsculas de minúsculas | `LOOP:` |
| Comentário | Iniciado por `;` ou `//` | `; comentário` |

### Exemplo mínimo

```asm
LD R1, #5       ; Carrega a constante 5
LD R2, #3       ; Carrega a constante 3
ADD R0, R1, R2  ; R0 recebe 8
HALT
```

## 4. Conjunto de instruções

### 4.1. Transferência de dados

| Instrução | Exemplo | Semântica |
| --- | --- | --- |
| `LD` | `LD R1, a` | Carrega o valor de uma variável em `R1` |
| `LD` | `LD R1, #5` | Carrega uma constante em `R1` |
| `LD` | `LD R1, R2` | Carrega o valor de `R2` em `R1` |
| `ST` | `ST a, R1` | Armazena o valor de `R1` na variável `a` |
| `MOV` | `MOV R1, R2` | Copia o valor de `R2` para `R1` |

### 4.2. Operações aritméticas

As formas abaixo utilizam três operandos: registrador de destino e dois registradores de origem.

| Instrução | Exemplo | Semântica |
| --- | --- | --- |
| `ADD` | `ADD R3, R1, R2` | `R3 = R1 + R2` |
| `SUB` | `SUB R3, R1, R2` | `R3 = R1 - R2` |
| `MUL` | `MUL R3, R1, R2` | `R3 = R1 * R2` |
| `DIV` | `DIV R3, R1, R2` | `R3 = R1 / R2`, com truncamento em direção a zero |
| `MOD` | `MOD R3, R1, R2` | `R3` recebe o resto da divisão de `R1` por `R2` |

### 4.3. Operações lógicas bit a bit

| Instrução | Semântica |
| --- | --- |
| `AND` | E bit a bit |
| `OR` | OU bit a bit |
| `NOT` | Complemento bit a bit |

> O material original não especifica a sintaxe exata dos operandos dessas três instruções. Confirme-a na implementação do simulador antes de gerar código que as utilize.

### 4.4. Comparações

| Instrução | Exemplo | Semântica |
| --- | --- | --- |
| `SLT` | `SLT R3, R1, R2` | `R3 = 1` se `R1 < R2`; caso contrário, `R3 = 0` |
| `SEQ` | `SEQ R3, R1, R2` | `R3 = 1` se `R1 == R2`; caso contrário, `R3 = 0` |

### 4.5. Desvios e controle de fluxo

Os desvios condicionais testam o valor do registrador informado em relação a zero.

| Instrução | Exemplo | Condição para desvio |
| --- | --- | --- |
| `BR` | `BR ROTULO` | Incondicional |
| `BLTZ` | `BLTZ R1, ROTULO` | `R1 < 0` |
| `BLEZ` | `BLEZ R1, ROTULO` | `R1 <= 0` |
| `BGTZ` | `BGTZ R1, ROTULO` | `R1 > 0` |
| `BGEZ` | `BGEZ R1, ROTULO` | `R1 >= 0` |
| `BEQZ` | `BEQZ R1, ROTULO` | `R1 == 0` |
| `BNEZ` | `BNEZ R1, ROTULO` | `R1 != 0` |

### 4.6. Pilha e chamadas de funções

| Instrução | Exemplo | Semântica |
| --- | --- | --- |
| `PUSH` | `PUSH R1` | Empilha o valor de `R1` |
| `POP` | `POP R1` | Desempilha um valor para `R1` |
| `CALL` | `CALL FUNCAO` | Empilha o endereço de retorno e desvia para o rótulo |
| `RET` | `RET` | Recupera o endereço de retorno da pilha e retorna à chamada |

### 4.7. Instruções auxiliares

| Instrução | Semântica |
| --- | --- |
| `HALT` | Encerra a execução do programa |
| `NOP` | Não realiza nenhuma operação |

## 5. Convenção de chamadas de funções

A convenção abaixo é sugerida, não uma exigência automática do simulador.

| Elemento | Finalidade |
| --- | --- |
| `R0` | Valor de retorno |
| `R1`, `R2`, `R3` | Argumentos da função |
| `PUSH` / `POP` | Preservação manual de registradores, quando necessária |
| `CALL` / `RET` | Controle de chamada e retorno |

A pilha diferencia valores comuns de endereços de retorno para detectar usos incorretos. O programador é responsável por preservar registradores quando necessário e manter a pilha organizada. Não existem quadros de ativação automáticos.

### Exemplo de chamada de função

```asm
LD R1, #5
LD R2, #3
CALL SOMA
HALT

SOMA:
    ADD R0, R1, R2
    RET
```

Resultado esperado: `R0 = 8`.

## 6. Como utilizar o simulador

1. Digite ou cole as instruções assembly no editor.
2. Inicialize as variáveis necessárias na área **Memória inicial**.
3. Clique em **Preparar código** para verificar instruções e rótulos.
4. Escolha uma modalidade de execução:
   - **Executar:** roda o programa até `HALT`, respeitando os limites do simulador.
   - **Próximo passo:** executa uma instrução de cada vez.

## 7. Limitações

| Recurso | Limite ou restrição |
| --- | --- |
| Instruções executadas | 50.000 por execução |
| Capacidade da pilha | 4.096 posições |
| Memória indireta | Não disponível |
| Quadros de ativação automáticos | Não disponíveis |

## 8. Orientações para geração de código (Codex)

Ao produzir programas assembly para este simulador:

- Utilize somente as instruções e formas de operandos documentadas, ou confirmadas diretamente na implementação.
- Não suponha compatibilidade com MIPS, Intel 8085, x86 ou outras arquiteturas.
- Utilize `#` para constantes imediatas.
- Respeite os oito registradores disponíveis e a distinção entre variáveis e rótulos.
- Informe quais variáveis precisam ser configuradas na área **Memória inicial** e seus valores esperados, quando aplicável.
- Preserve registradores manualmente quando necessário e mantenha as operações de pilha compatíveis com `CALL` e `RET`.
- Não utilize endereçamento indireto nem dependa de quadros de ativação automáticos.
- Encerre o fluxo principal com `HALT` e utilize `RET` para retornar de funções.
- Quando uma característica não estiver especificada neste documento, consulte a implementação do simulador em vez de assumir seu comportamento.
