# C+ — regras semânticas e quádruplas

Estas regras descrevem a análise e a representação intermediária atuais do TP2.

## Nomes e tipos

Variáveis precisam ser declaradas antes do uso. A declaração fica visível depois
do inicializador. Duplicidade no mesmo escopo é erro; blocos internos podem ocultar
nomes externos. Sair do bloco desativa seus nomes. Parâmetros e locais do corpo
externo da função compartilham escopo. A função entra na tabela antes do corpo,
permitindo recursão, mas chamadas a funções declaradas depois são rejeitadas.

Tipos de valor: inteiro, decimal, booleano, string e null. Void indica função sem
valor de retorno. Desconhecido é um estado da inferência, não um tipo universal.
Operações, atribuições, argumentos e retornos mantêm relações de tipo. Por exemplo,
`func calcularValor(a){return a+1;}` não aceita string numa chamada posterior.
Cada função tem uma assinatura única, sem polimorfismo nem conversões implícitas.

| Construção | Exigência | Resultado |
| --- | --- | --- |
| +, -, *, / | Numéricos do mesmo tipo | Tipo dos operandos |
| % | Inteiros | Inteiro |
| - unário | Numérico | Tipo do operando |
| <, <=, >, >= | Numéricos do mesmo tipo | Booleano |
| ==, != | Valores do mesmo tipo | Booleano |
| Conectivos lógicos | Booleanos | Booleano |
| if, while, guard | Condição booleana | — |
| Atribuição | Tipos iguais | — |

`2 + 3.5` é erro. Null não é compatível com outros tipos. Strings são comparadas
por conteúdo; não há concatenação. Divisão inteira trunca em direção a zero e o
resto segue essa divisão. Não há análise de estouro ou divisão por zero.

Ao fim da análise, tipos usados e assinaturas precisam estar determinados. Uma
variável nunca usada e sem inicializador pode permanecer desconhecida. Declaração
sem inicializador não gera valor padrão. Não se verifica inicialização em todos
os caminhos.

Chamadas verificam quantidade e tipos de argumentos. Retornos com valor da mesma
função devem concordar. Função sem return é void: pode ser chamada como comando,
mas não pode fornecer valor para uma expressão. Não se prova retorno em todos os
caminhos e não se gera mais `fail retorno_ausente` nem retorno numérico implícito.

## Avaliação e limites

Em `guard (cond) else return valor;`, só o caminho falso avalia o valor e retorna.
O tipo desse retorno precisa concordar com os demais retornos da função.

No `for`, contador local ou parâmetro, início, fim e passo são inteiros. O
cabeçalho avalia início, fim e passo uma vez, da esquerda para a direita, antes
de inicializar o contador. Os limites são inclusivos e o passo padrão vale 1.
O incremento usa o valor do contador ao final do corpo. Um passo literal zero
gera erro semântico. Para zero calculado, a IR interrompe a execução com
`fail step_zero` antes da primeira iteração.

O `match` avalia o seletor uma vez. Os padrões literais devem ter o tipo do
seletor. O primeiro que coincide determina o resultado, e o default cobre a
ausência de correspondência. Só o ramo escolhido avalia sua expressão, mas
todos os resultados são verificados e devem representar valores do mesmo tipo.

Operandos e argumentos são avaliados da esquerda para a direita. `&&` e `||`
avaliam ambos os lados: `false && validarValor()` também chama validarValor.
Cada leitura de variável é copiada para um temporário antes de possíveis chamadas
posteriores. Isso gera cópias extras, mas dispensa reorganizar fragmentos de código.

O rótulo inicial do while vem antes das instruções da condição, para recalculá-la
a cada iteração. If/else usa desvios emitidos por ações intermediárias do parser.

## Convenção das quádruplas

Cada instrução guarda op, arg1, arg2 e result, além de uma referência Type auxiliar
para resolver a apresentação após a inferência. A tabela tem numeração sequencial
a partir de zero. `_` é campo ausente; `_t1` é temporário e `_L1` é rótulo.
`x@3` identifica a declaração de x, distinguindo nomes iguais em escopos diferentes.

| op | arg1 | arg2 | result |
| --- | --- | --- | --- |
| = | Origem | _ | Destino |
| +, -, *, %, /int, /decimal | Esquerdo | Direito | Temporário |
| neg, ! | Operando | _ | Temporário |
| Comparações e conectivos | Esquerdo | Direito | Booleano temporário |
| ==str, !=str | String esquerda | String direita | Booleano temporário |
| label | _ | _ | Rótulo |
| goto | _ | _ | Destino |
| ifFalse | Condição | _ | Destino falso |
| fail | step_zero | _ | _ |
| func | Função | Quantidade de parâmetros | Tipo de retorno |
| recv | Índice do parâmetro (base 0) | Tipo | Símbolo do parâmetro |
| param | Valor do argumento | _ | _ |
| call | Função | Quantidade de argumentos | Temporário, ou _ para void |
| return | Valor, ou _ para void | _ | _ |
| endfunc | Função | _ | _ |

Comparações usam <, <=, >, >=, == e !=; conectivos usam && e ||. Os param de cada
chamada são emitidos juntos depois de avaliar todos os argumentos. Chamadas
internas terminam antes dos param externos. Recv associa argumentos a parâmetros
da ativação; temporários e locais pertencem a cada ativação de uma função.

As quádruplas ficam em vetores dinâmicos: um para globais e outro para funções.
Inicializações globais aparecem antes da primeira func, na ordem das declarações,
mesmo quando escritas depois de uma função. Regiões func/endfunc são definições;
seus corpos não são executados sequencialmente depois das globais. A prática
somente gera IR, sem um executor.

Strings preservam aspas e escapes no texto. ==str e !=str representam comparação
de conteúdo após decodificar os escapes permitidos pelo lexer, não de endereços
nem apenas da grafia crua dos tokens.
