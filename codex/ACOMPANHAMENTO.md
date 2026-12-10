# Caderno de implementação da Parte II

## 1. Do texto à árvore

Em `src/lexer.l`, o Flex classifica o texto e guarda o valor dos identificadores e literais que o parser vai usar. O padrão `[A-Z][A-Z0-9_]*` reconhece uma global, `[a-z][a-z0-9_]*` reconhece uma local e `[a-z]+[A-Z][a-zA-Z0-9_]*` reconhece uma função. Palavras reservadas têm prioridade sobre nomes do mesmo comprimento. Os estados exclusivos STR e COMMENT tratam strings e comentários de bloco. O número de linha acompanha cada token.

Em `src/parser.y`, o Bison gera um analisador ascendente LALR(1), seu modo padrão. O símbolo inicial é `programa`. O build exige zero conflitos. As produções separam multiplicação, adição, comparação e lógica em níveis de precedência. Cada ação reúne os filhos em um nó da árvore definida em `src/compiler.h`. Na produção de adição, o nó guarda o operador e os dois operandos. A árvore inteira permite conhecer todas as assinaturas antes de verificar chamadas a funções declaradas adiante.

**Experimento.** Execute `./cplus --tokens codigosExemplos/parte2/aritmetica.cplus` e localize os tokens da expressão de retorno. Use `./cplus --check codigosExemplos/versaoCompleta.cplus` para reproduzir o reconhecimento da Parte I. Na compilação completa, a string inicializadora de LIMITE recebe um diagnóstico de tipo sem suporte.

## 2. Dos nomes às quádruplas

Em `src/compiler.c`, a primeira passagem registra globais e assinaturas. As globais começam zeradas e seus inicializadores executam na ordem do arquivo. A segunda passagem percorre as funções. Ao entrar em um bloco, o compilador marca o início do escopo na lista de símbolos. Ao sair, descarta as ligações introduzidas ali. Um nome local pode esconder outro de um bloco externo. Parâmetros e declarações do corpo principal da função compartilham o escopo. Cada declaração tem uma posição exclusiva na memória gerada. Uma local sem inicializador recebe zero cada vez que a execução passa pela declaração.

A função `expression` devolve o lugar que contém o valor de uma expressão. Pode ser um imediato como `#5`, uma variável como `v2_a` ou um temporário como `t6`. A função `emit` acrescenta uma quádrupla no formato (operação, operando A, operando B, destino). Um traço indica campo vazio.

**Experimento.** Compile `codigosExemplos/parte2/aritmetica.cplus`. No arquivo `.quad` procure estas linhas e substitua os nomes pelos valores 2, 3, 4 e 5.

```
(+, v2_a, v3_b, t6)
(*, t6, v4_c, t7)
(-, t7, v5_d, t8)
```

O primeiro temporário vale 5, o segundo vale 20 e o terceiro vale 15. Em `src/assembly.c`, a regra da soma carrega os dois operandos, soma e grava o resultado antes de reutilizar os registradores.

```asm
LD R1, v2_a
LD R2, v3_b
ADD R3, R1, R2
ST t6, R3
```

R0 transporta o retorno das funções. R1 e R2 recebem os operandos e R3 recebe o resultado de operações binárias. R4 a R7 ficam livres. Guardar os intermediários em memória dispensa um algoritmo de alocação de registradores.

## 3. Decisões, laços e expressões da CPlus

Em `src/compiler.c`, cada destino de desvio recebe um rótulo único. `if` salta para a alternativa se a condição vale zero. `while` testa a condição, executa o corpo e volta ao teste. O Assembly usa SLT e SEQ para produzir comparações com resultado 0 ou 1. Trocar os operandos permite calcular maior que. Comparar um resultado com zero permite negá-lo.

**Experimento.** No `maior.quad`, siga o primeiro `jz` com a = 7 e b = 12. Como a comparação é verdadeira, a atribuição do novo maior executa. Em `fatorial.quad`, acompanhe o produto para n = 5. Ele passa por 1, 5, 20, 60 e 120.

| Construção | Tradução |
| --- | --- |
| `&&` e `\|\|` | Um desvio pula o operando direito quando o primeiro já determina o resultado. |
| `guard (cond) else return expr;` | Se a condição é verdadeira, salta sobre o retorno. |
| `match` | Guarda o seletor uma vez e compara com os casos na ordem do fonte. Só executa a expressão do primeiro caso correspondente ou a do default. |
| `for (i in a..b step p)` | Avalia início, limite e passo uma vez. Inclui o limite e compara de acordo com o sinal do passo. O passo omitido vale 1. A variável i deve existir. |

Um passo literal zero ou uma operação aritmética constante de passo que resulte em zero gera erro semântico. Um passo calculado que resulte em zero encerra o programa com `erro_passo = 1`. A soma que ultrapassaria os limites de um inteiro de 32 bits também encerra o laço, evitando que o contador volte ao outro extremo.

## 4. Funções, chamadas aninhadas e o extra recursivo

Em `src/compiler.c`, a rotina `call` avalia cada argumento da esquerda para a direita e copia o valor para um temporário. Assim, em `calcularPar(3, calcularPar(1, 2))`, a chamada interna termina antes que os argumentos da chamada externa sejam entregues.

Antes de uma chamada, PUSH salva as posições locais, parâmetros e temporários já reservados pelo chamador. Cada parâmetro da função de destino recebe o argumento correspondente em memória. CALL empilha o endereço de retorno. RET recupera esse endereço e a função entrega o valor por R0. O chamador copia R0 para um novo temporário e restaura suas posições com POP em ordem inversa. As globais permanecem compartilhadas. Essa convenção também cobre recursão e dispensa endereçamento indireto.

**Experimento.** Abra `recursivo.quad` e procure a chamada dentro de calcularFatorial. Para n = 4, a chamada interna calcula 6. Os POP recuperam, entre outros valores, o n original de valor 4. Só então a multiplicação produz 24. O retorno implícito de uma função que chega ao fim vale zero.

## 5. Verificação e limites

Execute `make test` na raiz. O teste recompila variantes dos exemplos em uma pasta temporária e lê os arquivos Assembly produzidos pela interface real. O executor em `tests/machine.py` modela o subconjunto emitido conforme a referência da disciplina, incluindo inteiros de 32 bits, divisão truncada em direção a zero, pilha com endereços de retorno e limite de instruções. Os resultados abaixo foram observados nesse executor local. A execução na ferramenta do Moodle continua pendente.

| Programa | Entradas | Resultados esperados e observados localmente, na mesma ordem |
| --- | --- | --- |
| Aritmética | (2,3,4,5), (0,0,4,5), (-2,3,4,0) | 15, -5, 4 |
| Maior | (7,12,5), (7,7,5), (-3,-3,-3), (1,2,3) | 12, 7, -3, 3 |
| Fatorial iterativo | 0, 1, 5 | 1, 1, 120 |
| Fatorial recursivo | 0, 1, 4, 5 | 1, 1, 24, 120 |

Para conferir um caso manualmente, edite os inicializadores do exemplo, compile de novo e carregue o novo `.asm`. A execução começa na primeira instrução e grava o retorno da entrada em `resultado`. Os exemplos usam memória inicial vazia. Para estudar erros, compile `tests/invalidos_semanticos/nao_declarada.cplus` e leia a linha do diagnóstico. Compare com `--check` no mesmo arquivo para observar a diferença entre reconhecer a forma de uma atribuição ou expressão e resolver seus nomes.

A tradução aceita inteiros com sinal de 32 bits e booleanos representados por 0 e 1. Decimais, strings e null permanecem válidos no reconhecimento sintático. O domínio dos dois exemplos de fatorial é n não negativo. Resultados numéricos ficam sujeitos à largura da máquina, e a recursão consome pilha a cada chamada. A máquina documenta 4.096 posições na pilha e 50.000 instruções por execução.
