# C+ — Diário de construção e aprendizado

Este documento reúne as explicações do projeto para estudo e para a geração de um PDF. Preserva exemplos, decisões, dúvidas e verificações realizadas.

**Versão atual (13/10/2026):** código da linguagem preservado e testes simplificados para 10 programas e uma consulta de tokens, executados por Bash com `make test`. Os capítulos 10 e 11 registram a versão anterior; o capítulo 14 explica a simplificação.

A especificação normativa está em `specifications.MD`. Este diário explica as decisões e a construção dos analisadores; não substitui a especificação.

## Como vamos trabalhar e registrar

Vamos construir o projeto com a participação do aluno, em blocos pequenos. Em cada bloco:

1. Apresentar o objetivo e os conceitos necessários.
2. Explicar as decisões antes de escrever o trecho correspondente.
3. Construir e explicar o código ou a regra gramatical, quando chegarmos à implementação.
4. Examinar exemplos válidos e inválidos e executar verificações quando houver código.
5. Registrar o que foi aprendido, os resultados observados e as dúvidas restantes.
6. Discutir com o aluno antes de avançar.

Os registros devem distinguir propostas, exemplos didáticos e implementação efetivamente realizada. Não registrar testes como executados sem execução real. Se uma decisão mudar, atualizar a explicação vigente e registrar o motivo da mudança.

**Atualização de autorização:** após as explicações iniciais, o aluno pediu a execução de todas as etapas, com registro contínuo neste diário e geração de PDF ao final. A partir dessa decisão, as pausas para resposta deixam de ser obrigatórias. O histórico anterior é preservado como registro do planejamento.

O material foi consolidado em `output/pdf/cplus_diario_completo.pdf`, com as explicações, os fontes autorais e os resultados relevantes. O histórico abaixo distingue as etapas de planejamento das etapas executadas.

## 1. Proposta e escopo acordados

C+ é uma linguagem imperativa inspirada em C, com declarações usando `var`, funções usando `func` e recursos como `guard`, `match` e repetição por intervalo.

O produto do TP1 será um reconhecedor léxico-sintático:

- **Flex:** reconhecer os tokens a partir dos caracteres do arquivo.
- **Bison:** verificar se a sequência de tokens segue a gramática.
- **Código de apoio em C:** abrir arquivos, controlar a execução dos analisadores e apresentar resultados.

Reconhecer a sintaxe não significa executar o programa. Por exemplo, aceitar `"abc" * 2` sintaticamente não significa que essa operação teria um resultado válido. A verificação de tipos e a execução não pertencem ao TP1.

### 1.1. Avaliação da ideia

A proposta contempla as construções obrigatórias do trabalho: declarações, atribuições, expressões aritméticas, condicionais, repetição e funções. Sua dificuldade é moderada, sobretudo por strings, comentários, `match` e pelo tratamento de erros.

A estratégia é construir o núcleo primeiro e acrescentar os recursos seguintes aos poucos. Isso facilita aprender, testar e localizar problemas.

### 1.2. Decisões tomadas na revisão

- **Pipeline `|>` removido:** não haverá token ou produção que aceite esse operador. Chamadas aninhadas usam a forma comum, como `aplicarTaxa(calcularDesconto(preco, 10), TAXA)`.
- **`defer` fora da linguagem:** a palavra fica reservada para rejeição.
- **`break` e `continue` também reservadas para rejeição:** isso evita aceitar `break;` como um comando de expressão contendo um identificador comum.
- **`++` e `--` contíguos serão rejeitados pelo léxico:** `--x` não será interpretado silenciosamente como duas negações. `-(-x)` e `- -x` permanecem válidos.
- **Palavras sem significado especial podem ser identificadores:** por exemplo, `int` não é um tipo na C+, mas pode ser nome local em `var int = 1;` dentro de uma função.
- **Flex escolhe a maior correspondência:** a ordem das regras só desempata correspondências de mesmo comprimento. Por isso `==` pode prevalecer sobre `=` pelo comprimento reconhecido.
- **Semântica futura permanece uma proposta:** igualdade entre strings numéricas, divisão entre inteiros e módulo com decimais ainda precisam de decisões antes de uma eventual implementação de execução.
- **Testes acompanham cada recurso:** não serão deixados exclusivamente para o final.
- **Aceitação não comprova precedência:** aceitar `2 + 3 * 4` não basta para demonstrar seu agrupamento. Precisaremos explicar as derivações e, quando necessário, observar os diagnósticos do parser.

As convenções de nomes permanecem: globais em maiúsculas, locais em minúsculas e funções com um prefixo verbal da lista permitida seguido de termo iniciado por maiúscula.

## 2. Percurso planejado

1. Entender um exemplo mínimo e separar seus tokens.
2. Ler e discutir as regras da gramática de referência.
3. Confirmar as ferramentas disponíveis e o ambiente de compilação.
4. Criar uma integração mínima entre Flex, Bison e C.
5. Construir o léxico básico e depois strings, comentários e erros.
6. Construir as regras de programa, declarações, funções e blocos.
7. Desenvolver expressões, chamadas, atribuições e retorno.
8. Acrescentar `if`, `while`, `for` e `guard`.
9. Acrescentar `match` como expressão.
10. Consolidar testes, documentação, demonstração e o PDF explicativo.

Cada item pode ocupar vários encontros. Esse percurso não é uma autorização para implementar tudo de uma vez.

## 3. Primeira explicação: do texto aos tokens e à gramática

**Estado:** explicação apresentada; resolução do exercício acrescentada na etapa seguinte. Nenhum analisador foi implementado ou executado.

### 3.1. Programa usado como exemplo

```text
var TOTAL;

func calcularSoma(a, b) {
    var resultado = a + b;
    return resultado;
}
```

Este é um exemplo de programa escrito em C+, não o código do analisador. Ele contém uma declaração global e uma função. A especificação não exige uma chamada da função nem uma função principal para aceitar o arquivo.

### 3.2. Lexema e token

O analisador léxico recebe caracteres e reconhece sequências chamadas **lexemas**. Cada lexema é classificado em uma categoria, o **token**.

Na linha `var TOTAL;`:

| Lexema: texto encontrado | Token: categoria |
|---|---|
| `var` | `VAR` |
| `TOTAL` | `ID_GLOBAL` |
| `;` | Delimitador `';'` |

Espaços ajudam a separar o texto, mas não são devolvidos como tokens ao parser. Quebras de linha também são ignoradas como separadores, embora sua contagem seja importante para localizar erros.

`TOTAL` é o nome concreto escrito no programa. `ID_GLOBAL` é a categoria reconhecida. Os nomes `SALDO` e `LIMITE` também pertencem a essa categoria.

### 3.3. Tokens do cabeçalho de função

Para `func calcularSoma(a, b)`, a sequência esperada é:

```text
FUNC  ID_FUNCAO  '('  ID_LOCAL  ','  ID_LOCAL  ')'
```

- `func` é uma palavra reservada.
- `calcularSoma` começa com o prefixo permitido `calcular`, seguido de `Soma`, cujo primeiro caractere é maiúsculo.
- `a` e `b` atendem ao formato de identificadores locais.
- Parênteses e vírgula também são tokens.

O léxico classifica `a` e `b` como identificadores locais. A posição desses tokens na gramática permite reconhecê-los como parâmetros. O léxico não precisa reconhecer sozinho a estrutura completa de uma função.

### 3.4. Tokens de uma declaração com inicialização

Para `var resultado = a + b;`, a sequência esperada é:

```text
VAR  ID_LOCAL  '='  ID_LOCAL  '+'  ID_LOCAL  ';'
```

O léxico reconhece as peças. Nessa etapa, ele não verifica se `a` foi declarado nem calcula o valor de `a + b`.

### 3.5. O papel da gramática

O analisador sintático verifica se os tokens aparecem em uma organização permitida. Uma declaração local pode ter estas duas formas:

```text
declaracao_local → VAR ID_LOCAL ';'
                | VAR ID_LOCAL '=' expressao ';'
```

Leitura: uma declaração local pode conter `var`, um nome local e ponto e vírgula; ou pode incluir `=` seguido de uma expressão antes do ponto e vírgula.

- `→` significa “pode ser formado por”.
- `|` separa alternativas.
- `VAR`, `ID_LOCAL` e os símbolos entre aspas são **terminais**, correspondentes aos tokens.
- `declaracao_local` e `expressao` são **não terminais**, estruturas descritas por produções da gramática.

As regras de `expressao`, que serão estudadas em uma etapa própria, permitem reconhecer `a + b`.

Essas produções são uma explicação didática, não um arquivo Bison implementado.

### 3.6. Tokens válidos podem estar em uma posição inválida

A linha `var resultado;` pode ser dividida em tokens válidos. Entretanto, ela é inválida no topo do arquivo, pois a declaração global exige `ID_GLOBAL`. Dentro de uma função, pode ser uma declaração local válida.

Isso distingue as responsabilidades: reconhecer tokens individualmente não garante que sua combinação ou posição seja permitida.

### 3.7. Exercício e resolução

> Na linha `var TOTAL = 10;`, escrita dentro de uma função, o problema seria léxico ou sintático? Por quê?

A pedido do aluno, seguimos para a próxima etapa sem exigir uma resposta ao exercício. A resolução apresentada foi: **erro sintático**, pois todos os tokens são reconhecíveis, mas uma declaração dentro da função exige `ID_LOCAL`, enquanto `TOTAL` produz `ID_GLOBAL`. Essa conclusão não exige tabela de símbolos: a classe do nome e sua posição bastam. Não houve resposta do aluno registrada.

## 4. Segunda explicação: estrutura do programa e declarações globais

**Estado:** explicação conceitual, com exemplos analisados manualmente. Nenhum arquivo Flex ou Bison foi criado e nenhum teste foi executado.

### 4.1. Como começar uma gramática

A especificação já fornece uma gramática de referência. Vamos entendê-la por partes: primeiro a estrutura externa do arquivo, depois as estruturas internas. Essa ordem de estudo não significa que o Bison analise por expansão descendente; o parser gerado fará análise ascendente, que será estudada mais adiante.

Um programa C+ contém uma ou mais declarações globais ou declarações de função, em qualquer ordem. Na notação EBNF da especificação:

```text
programa  ::= item_topo+ EOF ;
item_topo ::= decl_global | decl_funcao ;
```

- `programa` é o símbolo de partida: a categoria que representa o arquivo completo.
- `::=` significa “é formado por”, assim como a seta usada anteriormente.
- `item_topo+` significa uma ou mais ocorrências de `item_topo`.
- `|` separa alternativas: declaração global ou declaração de função.
- `EOF` representa o fim da entrada, não uma palavra a escrever no programa.
- O ponto e vírgula sem aspas encerra a produção nessa notação; `";"`, entre aspas, representa um token presente no programa C+.

Essas regras descrevem a linguagem; ainda não são regras escritas em um arquivo Bison. A integração com o fim de entrada será explicada quando implementarmos o parser.

### 4.2. Por que uma ou mais ocorrências?

O `+` permite um arquivo contendo somente `var TOTAL;`, ou várias declarações e funções. Ele rejeita um arquivo vazio, pois exige pelo menos um item. Se usássemos `*`, permitiríamos zero itens e, portanto, também o arquivo vazio. Um arquivo só de espaços e comentários também não produz itens de topo e será rejeitado.

### 4.3. Por que restringir os itens de topo?

O topo permite apenas `decl_global` ou `decl_funcao`. Não oferece uma alternativa para atribuições ou chamadas isoladas. Assim, `TOTAL = 10;` fora de função é inválido mesmo que uma global `TOTAL` tenha sido declarada antes.

Essa é uma restrição sintática de localização do comando, não uma verificação da existência da variável.

### 4.4. Regra de declaração global

```text
decl_global ::= VAR ID_GLOBAL inicializacao_opcional ";" ;
inicializacao_opcional ::= ε | "=" expressao ;
```

`ε` (épsilon) representa a sequência vazia: não consome token algum. Equivale à alternativa marcada como `/* vazio */` na especificação. O programador não escreve `ε` no arquivo C+.

Uma declaração global sempre exige `VAR`, um `ID_GLOBAL` e `";"`. Entre o nome e o ponto e vírgula, ela pode ter uma inicialização ou não.

| Entrada C+ | Tratamento de `inicializacao_opcional` |
|---|---|
| `var TOTAL;` | Escolha de `ε`: nenhum token de inicialização |
| `var TOTAL = 10;` | Escolha de `"=" expressao`; o literal `10` é reconhecido pelas regras de expressão |

Separar a parte opcional evita repetir toda a estrutura da declaração nas duas alternativas e permite reutilizar essa parte na declaração local.

### 4.5. Reconhecimento explicado manualmente

Para `var TOTAL;`, o léxico produzirá `VAR ID_GLOBAL ';'`, seguido do fim da entrada. As categorias relacionam-se assim:

```text
programa
  └─ item_topo
       └─ decl_global
            ├─ VAR                → var
            ├─ ID_GLOBAL          → TOTAL
            ├─ inicializacao_opcional → ε
            └─ ";"                → ;
```

Este esquema mostra a estrutura da única declaração; o programa termina com EOF, omitido do desenho. É uma explicação da estrutura gramatical, não um rastreamento da execução de um parser já implementado.

### 4.6. Exemplos de aceitação e rejeição esperadas

| Entrada no topo | Resultado esperado | Motivo |
|---|---|---|
| `var TOTAL;` | Aceita | Declaração global sem inicialização |
| `var TOTAL = 10;` | Aceita | Declaração global com expressão inicializadora |
| `var total;` | Erro sintático | `ID_LOCAL` onde a regra exige `ID_GLOBAL` |
| `var TOTAL = ;` | Erro sintático | O `=` exige uma expressão; apenas a inicialização inteira é opcional |
| `TOTAL = 10;` | Erro sintático | Atribuição não é um item permitido no topo |
| Arquivo vazio | Erro sintático | Falta pelo menos um item de topo |

Os resultados acima são previsões baseadas na especificação, não testes executados.

### 4.7. Ideias centrais desta etapa

- A gramática define tanto a composição quanto a posição das construções.
- `+` exige uma ou mais ocorrências; `*` permitiria zero ou mais.
- `ε` representa ausência de tokens, sem ser um caractere da linguagem.
- Uma parte opcional não torna opcionais os componentes internos da alternativa escolhida: depois de `=`, a expressão é obrigatória.
- A declaração global exige `ID_GLOBAL`; a declaração local exige `ID_LOCAL`.

## 5. Estado ao encerrar a preparação conceitual

- Especificação revisada para o escopo acordado.
- Explicações sobre tokens, estrutura de programa e declarações globais registradas neste diário.
- Resolução do primeiro exercício apresentada, sem atribuir uma resposta ao aluno.
- Nenhum arquivo de implementação criado.
- Nenhum teste de analisador executado.
- Ambiente de compilação ainda não verificado.

Naquele momento, o próximo bloco previsto era a declaração de função, parâmetros e blocos. Depois, o aluno autorizou a implementação integral com registro das explicações, conforme os capítulos seguintes.

## 6. Preparação do ambiente e arquitetura

Após a autorização para concluir o trabalho, verificamos o ambiente real. O PowerShell não possuía Flex, Bison, GCC ou Make no PATH. O Ubuntu existente no WSL possui Flex 2.6.4, GNU Bison 3.8.2, GCC 15.2.0 e Make. Nenhuma instalação foi necessária. A consulta ao WSL exigiu execução fora da restrição inicial do sandbox; isso não era uma falha do projeto.

O projeto será montado na pasta atual, sem criar outra cópia da especificação em uma subpasta. O fluxo de construção será:

```text
src/parser.y --Bison--> build/parser.tab.c + build/parser.tab.h
src/lexer.l  --Flex---> build/lex.yy.c
arquivos gerados + src/main.c --GCC--> cplus
```

O cabeçalho gerado pelo Bison compartilha os números dos tokens com o lexer. Não definimos números manualmente em dois lugares, evitando divergências. O Makefile expressa essas dependências para que a geração aconteça na ordem correta.

O arquivo `src/support.h` declara a pequena interface entre os módulos: estado de erro léxico, leitura dos tokens, entrada do scanner e impressão segura de lexemas. Não há tabela de símbolos, avaliação, AST ou execução das funções C+.

## 7. Construção do léxico

### 7.1. Estrutura do arquivo Flex

`src/lexer.l` possui três partes separadas por `%%`: definições e opções; padrões com ações; funções auxiliares em C. `%option noyywrap` dispensa uma função de troca de arquivos, pois cada processo lê um arquivo. `nodefault` impede o comportamento padrão de copiar caracteres desconhecidos para a saída. `yylineno` mantém a linha corrente. `nounput` e `noinput` evitam auxiliares não utilizados; `never-interactive` é adequado à leitura de arquivos.

Cada ação retorna um token, ignora separadores ou registra um erro. Palavras reservadas aparecem antes dos identificadores para ganhar empates; a correspondência mais longa continua sendo a primeira regra de escolha. Assim, `while` é palavra reservada, mas `while3` é identificador local.

### 7.2. Identificadores e números

`[A-Z][A-Z0-9_]*` exige uma letra maiúscula inicial, seguida de zero ou mais caracteres permitidos. A versão local troca as letras por minúsculas. Funções usam uma macro com a lista fechada de verbos, seguida de uma letra maiúscula e do restante do nome.

Uma regra genérica `[A-Za-z0-9_]+` vem depois das regras válidas. Ela captura de uma vez nomes como `precoAtual`, `_valor` e `123abc`, evitando dividi-los em tokens aparentemente válidos. Números inteiros empatam com essa regra, mas a regra válida anterior vence.

Decimais exigem dígitos dos dois lados do ponto. Assim `1..10` se divide em inteiro, intervalo e inteiro, sem confundir o primeiro ponto com um decimal. Não convertemos os números para valores C: o reconhecimento aceita o texto, sem introduzir limites numéricos do runtime futuro.

### 7.3. Estados de strings e comentários

`%x STR COMMENT` cria estados exclusivos: dentro de uma string ou comentário, só valem suas regras específicas. Isso permite que palavras como `defer` e símbolos como `@` apareçam como conteúdo sem provocar um erro indevido.

Strings usam `yymore()` para acumular os fragmentos no mesmo `yytext`, incluindo as aspas. Escapes permitidos são reconhecidos antes da regra que rejeita escapes desconhecidos. A linha de abertura é guardada para informar onde começou uma string não fechada. Nova linha literal e fim de arquivo antes das aspas finais são erros.

Comentários de bloco são descartados até o primeiro `*/`, sem aninhamento. Se chegarmos ao EOF nesse estado, informamos a linha de abertura. Comentários de linha terminam em nova linha ou EOF. Fora dessas regiões, `++`, `--`, `|>`, `break`, `continue` e `defer` são rejeitados explicitamente.

### 7.4. Erros léxicos e localização

`YY_USER_ACTION` preenche a localização antes da ação do token. Em strings, ajustamos a primeira linha para sua abertura. Ao detectar erro, o lexer escreve um diagnóstico específico, marca `lexical_error` e devolve `INVALID`. O parser interrompe, mas não duplica esse diagnóstico como um erro sintático genérico. O modo `--tokens` também para e retorna código 1.

Esta etapa adiciona os fontes; a geração e execução serão verificadas após integrar a gramática e o driver.

## 8. Gramática implementada em Bison

### 8.1. Cabeçalho, tokens e EOF

`%token` declara os terminais que o lexer devolve; aliases como `"nome de funcao"` tornam as mensagens mais legíveis. Delimitadores simples usam seu próprio caractere como token. `%locations` habilita localização, `%define parse.error detailed` pede mensagens com token inesperado e expectativas, e `parse.lac full` melhora a precisão dessas expectativas. `%expect 0` declara que não esperamos conflitos.

`%start programa` define o símbolo inicial. A regra não precisa consumir um token EOF inventado: o Bison já acrescenta a exigência de fim de entrada ao aceitar o símbolo inicial. O lexer devolve 0 no fim. Isso impede aceitar um prefixo válido e ignorar texto posterior.

### 8.2. Listas, funções e blocos

```text
itens_topo: item_topo | itens_topo item_topo ;
parametros: ID_LOCAL | parametros ',' ID_LOCAL ;
comandos: %empty | comandos comando ;
```

A primeira alternativa de `itens_topo` garante pelo menos um item; a segunda permite acrescentar itens. Parâmetros são uma lista não vazia, envolvida por `parametros_opcionais`, que permite a lista vazia. `%empty` é a grafia do Bison para a sequência vazia. `comandos` já permite vazio, portanto `{}` é um bloco válido.

Usamos recursão à esquerda para listas. Isso funciona bem em análise ascendente e permite reduzir a lista conforme ela cresce. A eliminação de recursão à esquerda ensinada para certos analisadores descendentes não é uma exigência do Bison.

Uma função tem `FUNC ID_FUNCAO '(' parametros_opcionais ')' bloco`. Nenhuma alternativa de `comando` inclui uma declaração de função. Essa separação rejeita funções aninhadas sem precisar de uma variável C que conte se estamos dentro de uma função. Declarações globais e locais exigem suas respectivas classes de identificador.

### 8.3. Atribuição, retorno e comandos de expressão

Atribuição é comando, não expressão: `identificador_variavel '=' expressao ';'`. Por isso `a = b = 3;` falha. A sequência `a + b;` é um comando de expressão válido, embora não tenha efeito demonstrado no TP1. `return` sempre exige expressão; `return;` não pertence à linguagem.

O prefixo comum entre uma expressão que começa por variável e uma atribuição não obriga ambiguidade. O próximo token ajuda a decidir: `=` continua a atribuição, enquanto operadores ou `;` podem continuar/encerrar uma expressão. A geração real do Bison é que confirmará a ausência de conflitos.

### 8.4. Precedência sem ações de cálculo

```text
expressao_aditiva:
    expressao_multiplicativa
  | expressao_aditiva '+' expressao_multiplicativa
  | expressao_aditiva '-' expressao_multiplicativa
;
```

O operando à direita de `+` é multiplicativo. Em `2 + 3 * 4`, `3 * 4` precisa formar a expressão multiplicativa antes de a soma ser reduzida. Em `10 - 3 - 2`, a recursão à esquerda dá o agrupamento `(10 - 3) - 2`. Parênteses retornam ao nível completo de expressão e permitem alterar o agrupamento.

Os níveis, do menos ao mais prioritário, são: OU, E, igualdade, comparação, adição, multiplicação, unários e primários. Não usamos `%left` nem `%prec`, porque a própria estrutura já codifica precedência e associação. Operadores unários recorrem à direita: `!-x` corresponde a `!(-x)`.

Chamadas só admitem `ID_FUNCAO` seguido de parênteses. Seus argumentos são expressões completas, permitindo `aplicarTaxa(calcularDesconto(preco, 10), TAXA)`. Aceitar uma chamada não verifica existência da função nem número correto de argumentos.

### 8.5. Controle de fluxo

`if`, `else`, `while` e `for` exigem `bloco`, não um comando solto. Isso remove o caso clássico de associação ambígua de `else`. O `for` exige `ID_LOCAL IN expressao RANGE expressao`, seguido de um `STEP expressao` opcional. Intervalo não faz parte das expressões comuns, portanto as duas extremidades são delimitadas sem transformar `..` num operador geral.

`guard` tem uma única forma: `GUARD '(' expressao ')' ELSE RETURN expressao ';'`. Não há alternativa com bloco ou `break`. Cada restrição está expressa pela produção, sem inspeção manual do texto original.

### 8.6. Match como expressão

`casos_match` contém pelo menos um `caso_match`. Depois dessa lista, a regra exige vírgula, `DEFAULT ARROW expressao` e uma vírgula opcional. Como `default` não é um literal, ele não pode entrar na lista de casos comuns. Assim garantimos exatamente um default, ao final, e rejeitamos um match contendo apenas default.

`literal_caso` permite literais e números negativos, mas não identificadores nem contas como `1 + 2`. O lado direito de cada braço é uma expressão completa, que pode conter outra expressão match. Não verificamos valores duplicados.

## 9. Driver, diagnósticos e compilação

`main.c` interpreta três formas da CLI: arquivo, `--tokens arquivo` e `--help`. Ele verifica que a entrada é um arquivo regular e abre em modo binário; isso preserva o conteúdo e permite reconhecer tanto LF quanto CRLF. Opções incorretas e falhas de arquivo retornam 3.

No modo normal, `yyparse()` chama `yylex()` conforme precisa de tokens. No modo de tokens, o driver chama `yylex()` diretamente, imprime linha, categoria e lexema e não faz análise sintática. Por isso um arquivo sintaticamente incorreto pode ser válido nesse modo, se todos os seus tokens forem válidos.

`print_lexeme` representa controles por escapes, mantendo uma linha por diagnóstico/token. Strings aparecem com aspas e barras escapadas; isso é uma representação do lexema original, não uma conversão do valor da string.

Ao terminar, o driver fecha o arquivo, libera os recursos internos do scanner e só imprime sucesso se não houve erro. Códigos: 0 sucesso, 1 erro léxico, 2 erro sintático e 3 erro de CLI/arquivo. Paramos no primeiro erro: recuperação de múltiplos erros não é exigida e aumentaria a complexidade.

`CPLUS_TRACE=1` ativa o rastreamento do Bison em stderr, útil para observar reduções sem executar expressões. O modo comum permanece silencioso até o resultado. O Makefile usa `-Wall -Wcounterexamples -Werror` na geração e avisos de C na compilação. Uma regra agrupada do GNU Make (4.3 ou mais novo) evita gerar o parser duas vezes em builds paralelos.

## 10. Testes da primeira versão (histórico)

Criamos os dois exemplos da especificação e arquivos de teste reais, separados em válidos, inválidos léxicos e inválidos sintáticos. Um executor Python (somente biblioteca padrão), chamado por `tests/run_tests.sh`, verifica status de saída, mensagens e ausência de sucesso falso. O Python é uma dependência dos testes, não do executável C+.

Além dos arquivos, verificamos tokens e linhas exatos, CRLF, EOF, comentários, palavras reservadas, prefixos de palavras proibidas, entrada longa e CLI. Entradas geradas só para essas verificações usam arquivos temporários no diretório build. Cada execução tem limite de cinco segundos para detectar travamentos. O relatório JSON fica em `build/test-results.json`.

### 10.1. Primeira compilação

`make` gerou o parser, o scanner e o executável com sucesso. Não houve avisos de C nem conflitos do Bison. O rastreamento de `2 + 3 * 4` mostrou as reduções esperadas, e o modo de tokens preservou o lexema UTF-8 da string com seus escapes.

### 10.2. Um erro encontrado no próprio teste

A primeira execução obteve **126 de 127 verificações aprovadas**. A falha foi a expectativa de que `->` isolado deveria ser um erro léxico. Pela especificação, somente `++`, `--` e `|>` são explicitamente proibidos como sequências contíguas. `->` pode ser reconhecido como os tokens válidos `-` e `>`; o programa `x->y;` é que deve falhar sintaticamente.

Corrigimos o teste, preservando a linguagem: removemos a expectativa léxica incorreta e acrescentamos `S38_seta_c.cplus`, que exige erro sintático no contexto de uma função. Não alteramos o lexer para satisfazer uma expectativa que a especificação não exigia.

### 10.3. Precedência realmente observada

Os testes ativam o rastreamento do Bison e inspecionam as reduções, sem criar um segundo parser ou executar a expressão. Verificam que a multiplicação reduz antes da soma em `2 + 3 * 4`, que a soma reduz primeiro em `(2 + 3) * 4`, e que a primeira subtração reduz antes de deslocar o segundo sinal em `10 - 3 - 2`. Assim distinguem aceitação de agrupamento correto.

### 10.4. Como ler o executor de testes

`run()` chama o executável com subprocess, captura stdout/stderr, aplica timeout e remove rastreamento herdado do ambiente. `check()` guarda o resultado e imprime PASS ou FAIL. `fixture_tests()` percorre os arquivos reais e exige o status da categoria, diagnóstico adequado e nenhuma mensagem de sucesso nos casos inválidos.

`temporary_case()` cria entradas auxiliares no build e as remove ao terminar. `token_tests()` compara categorias, lexemas e linhas esperados, inclusive UTF-8 e maior correspondência. `diagnostic_tests()` verifica linhas de erro, EOF, CRLF e caracteres inválidos. `precedence_tests()` examina a ordem das reduções do próprio Bison. `cli_tests()` cobre argumentos, arquivos, help e entradas longas. O bloco principal executa essas funções, escreve JSON e retorna 1 se alguma verificação falhar.

Os testes negativos são tão importantes quanto os positivos: aceitar os exemplos bons não basta se o analisador também aceitar construções proibidas. Também testamos a fronteira com a semântica: uma chamada inexistente e uma operação de tipos incompatíveis precisam continuar sintaticamente válidas no TP1.

## 11. Verificação da primeira versão (histórico)

Após corrigir a expectativa de `->`, a suíte passou **127/127 verificações, com zero falhas**. Há **87 arquivos de entrada**: 24 válidos, 23 inválidos léxicos e 40 inválidos sintáticos. As demais verificações incluem os dois exemplos, tokens, mensagens, CLI e precedência.

Para verificar independência de arquivos gerados, copiamos somente `src/`, `tests/`, `exemplos/` e `Makefile` para `tmp/clean-build/`. Nessa cópia, que não tinha parser gerado, scanner gerado nem executável, `make -j2` e `make test` passaram. É uma cópia limpa de fontes; não é um checkout Git, pois esta pasta de trabalho não possui um repositório Git inicializado.

Também executamos no projeto principal, nessa ordem, `make clean`, `make -j2` e `make test`. O resultado final foi novamente 127/127, sem warnings de compilação ou conflitos do Bison. As ferramentas verificadas foram Flex 2.6.4, Bison 3.8.2, GCC 15.2.0 e GNU Make 4.4.1, no Ubuntu/WSL.

### 11.1. Evidências produzidas naquela etapa

- `build/test-results.json`: status de cada verificação.
- `build/final-test.log`: saída da última execução completa no projeto principal.
- `build/parser.output`: estados e produções gerados pelo Bison.
- `tmp/clean-build/build/clean-test.log`: saída dos testes na cópia limpa.

Esses arquivos foram resultados da suíte extensa inicial. Os relatórios e a cópia temporária foram removidos na simplificação descrita no capítulo 14; não são entregáveis da versão atual. O resultado histórico permanece registrado aqui.

### 11.2. Limitações deliberadas

O programa para no primeiro erro, aceita um arquivo regular por processo e usa scanner/parser não reentrantes. A localização informa linha, não coluna. Strings preservam bytes UTF-8 sem realizar uma validação independente de codificação. LF e CRLF são aceitos; linhas usam LF como referência. O formato esperado é UTF-8 sem BOM.

Não há execução da linguagem, coerção, verificação de tipos, tabela de símbolos, AST, conferência de nomes previamente declarados ou geração de código. O modelo futuro de execução ainda precisa de revisão antes do TP2. O executável produzido é Linux e deve ser usado no WSL ou Linux.

## 12. Como estudar e apresentar o projeto

### 12.1. Do texto ao reconhecimento

```text
arquivo C+ -> yylex() -> tokens -> yyparse() -> sucesso ou diagnóstico
```

O lexer trabalha com padrões regulares; o parser trabalha com relações entre tokens e estruturas aninhadas. Um comentário pode ser eliminado pelo lexer; parênteses e blocos aninhados precisam ser organizados pela gramática. Flex gera o reconhecedor dos padrões; Bison gera os estados e a tabela de análise. Não escrevemos manualmente os autômatos completos.

### 12.2. O que significam shift e reduce

O parser mantém uma pilha de estados e símbolos. **Shift** desloca um token da entrada para a pilha. **Reduce** reconhece o lado direito de uma produção e o substitui pelo não terminal correspondente. As tabelas determinam a ação usando o estado e o próximo token, chamado lookahead.

Em `var TOTAL;`, depois de reconhecer `VAR ID_GLOBAL`, a ausência de `=` permite reduzir a inicialização para vazio. Com o ponto e vírgula, os elementos formam uma declaração global, depois um item de topo e a lista do programa. A aceitação só ocorre ao fim da entrada. Essa explicação não é uma execução das instruções C+; é uma execução do reconhecedor.

O Bison utiliza LALR(1) por padrão. O `1` indica o uso de um token de lookahead nas decisões da tabela. O fato de duas construções começarem com identificador não significa automaticamente que exista conflito. O relatório gerado e a ausência de conflitos confirmam que a gramática construída é adequada ao parser escolhido.

### 12.3. Roteiro prático de leitura

1. Leia o exemplo mínimo e identifique global, função, parâmetros, declaração, atribuição e retorno.
2. Execute `./cplus --tokens exemplos/minimo.cplus` e associe lexemas às regras do Flex.
3. Leia `parser.y` a partir de `programa`, seguindo os não terminais até as expressões.
4. Compare a regra de declaração local com a global e explique por que nomes na posição errada produzem erro sintático.
5. Observe os níveis de expressão e explique precedência e associação.
6. Leia os estados STR e COMMENT e explique por que são exclusivos.
7. Execute um exemplo de erro léxico e um de erro sintático, observando linha, contexto e código de saída.
8. Execute `make test` e acompanhe uma redução com `CPLUS_TRACE=1`.

### 12.4. Questões que você deve conseguir responder

- Qual a diferença entre lexema e token?
- Por que palavras reservadas aparecem antes dos identificadores?
- Por que `while3` não é dividido em `while` e `3`?
- Como `1..10` é distinguido de um decimal?
- Por que um nome global dentro de declaração local é erro sintático?
- O que `%empty` representa? Onde permitimos vazio e onde não permitimos?
- Por que a recursão à esquerda é apropriada aqui?
- Como o match garante um único default ao final?
- Por que `a = b = 3;` é rejeitado?
- Como podemos demonstrar precedência sem calcular a expressão?
- Por que `"abc" * 2` é aceito no TP1?

As respostas estão nos capítulos anteriores e nos fontes comentados do apêndice. O objetivo é compreender as decisões, e não memorizar os arquivos gerados automaticamente.

## 13. Organização do material e PDF

`tools/update_diary_sources.py` atualiza um apêndice delimitado por marcador, sem duplicar o histórico. Ele copia os fontes autorais, exemplos e catálogo de testes. O código gerado por Flex/Bison fica no build e não é reproduzido: o material de estudo se concentra no que foi escrito e nas regras que explicam o gerado.

`tools/generate_pdf.py` converte o diário em um documento com capa, sumário, títulos, tabelas, código monoespaçado e numeração de páginas. Usa ReportLab e fontes locais, sem acessar serviços externos. Linhas longas de código podem ser quebradas apenas para impressão; os arquivos originais permanecem a referência para copiar e compilar.

A primeira versão do PDF foi extraída e renderizada integralmente: o texto continha os capítulos e fontes esperados, sem caracteres de substituição. A revisão visual identificou oportunidades de reduzir páginas pouco preenchidas; ajustamos as quebras na introdução e entre arquivos curtos do apêndice. A versão final passa pela mesma inspeção. Essa verificação editorial é separada dos 127 testes do compilador.

## 14. Simplificação dos testes para o TP1

Em 13/10/2026, o aluno esclareceu que deseja manter o código e os recursos atuais da C+, mas reduzir a estrutura de verificação. O léxico autoral tem 96 linhas e a gramática 124; os milhares de linhas encontrados em `build/lex.yy.c` e `build/parser.tab.c` são gerados pelas ferramentas. Não é necessário estudá-los linha por linha.

### 14.1. O que permanece

Os quatro arquivos de `src/` foram preservados. Permanecem `match`, `guard`, `for` com intervalo e `step`, literais, comentários, funções e os demais recursos acordados. O Makefile continua gerando e compilando os analisadores e oferece `make test`. O diário e o PDF continuam como material de estudo.

### 14.2. O que foi reduzido

Removemos o executor Python de testes, 79 entradas extras, os relatórios automáticos antigos e a cópia temporária de compilação limpa. O conjunto atual tem oito arquivos em `tests/`, além dos dois exemplos oficiais em `exemplos/`. Não há testes de carga nem inspeção automática das reduções. O Python só é usado, opcionalmente, pelas ferramentas de documentação; não é necessário para compilar ou testar.

O exemplo completo reúne as construções principais. Um terceiro programa cobre literais e comentários. Os casos inválidos ilustram caractere ilegal, nome malformado, falta de ponto e vírgula, classe de identificador incorreta e erros de guard, match e for. Não é uma lista exaustiva: ela é suficiente para uma demonstração pequena e legível, enquanto a gramática continua reconhecendo outras combinações válidas.

### 14.3. Como funciona o script Bash

`tests/run_tests.sh` define a função `check`, que recebe o código de saída esperado e os argumentos do analisador. Ela executa `./cplus`, captura a saída e compara o status recebido com o esperado. Se houver divergência, imprime o diagnóstico e incrementa o contador de falhas.

Três laços percorrem os exemplos válidos, os erros léxicos e os erros sintáticos. A última chamada demonstra `--tokens`. O script termina com sucesso somente se o contador de falhas for zero. Não compara cada palavra das mensagens nem produz relatórios JSON.

### 14.4. Resultado da versão simplificada

Executamos `make test` no Ubuntu/WSL: **11 verificações, zero falhas**. São dez programas e uma chamada de consulta de tokens. O README e a seção de testes da especificação foram atualizados. O apêndice agora contém o script Bash e o catálogo atual, sem o antigo executor Python.

Os capítulos anteriores registram o percurso de construção, inclusive a validação extensa que existiu. Os números 127 e 87 nesses capítulos descrevem apenas essa etapa histórica, não a quantidade atual de testes.

## 15. Como rodar e testar no Windows e no Linux

Este roteiro ensina o uso da versão simplificada. Não altera o código e não representa uma nova execução dos testes. O Windows usa o Ubuntu já instalado no WSL; o projeto atual não gera um executável Windows nativo.

### 15.1. Windows: entrar no Ubuntu/WSL

No PowerShell ou Windows Terminal, execute:

```powershell
wsl -d Ubuntu
```

A partir daí, os comandos são digitados no terminal Linux aberto pelo WSL. Entre na pasta do projeto:

```bash
cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho
make
```

No WSL, `/mnt/c` dá acesso à unidade `C:` do Windows. O comando `cd` muda a pasta atual; `make` lê o Makefile e gera/compila o que estiver desatualizado. Flex, Bison, GCC e Make já foram encontrados nesse Ubuntu durante a implementação. Não é necessário reinstalá-los para repetir os comandos.

Se o Make disser que não há nada a fazer, o executável já está atualizado. Para sair do Ubuntu e voltar ao PowerShell, use `exit`. Os comandos `./cplus` apresentados abaixo devem rodar no Ubuntu/WSL, não diretamente no PowerShell.

### 15.2. Linux: preparar e compilar

Copie a pasta do projeto para o Linux. Em Ubuntu/Debian, instale as ferramentas apenas se ainda não estiverem disponíveis:

```bash
sudo apt update
sudo apt install flex bison build-essential
```

O Makefile requer GNU Make 4.3 ou mais recente. `make --version` permite conferir. Outras distribuições usam seus próprios gerenciadores de pacotes. Bash também é necessário para o script de testes; Python não é necessário.

Entre no local em que salvou o projeto. Se a pasta estiver em `~/Trabalho`, por exemplo:

```bash
cd ~/Trabalho
make clean
make
```

Ao trazer uma cópia de outro ambiente, `make clean` remove os arquivos gerados e o binário anterior, garantindo a recompilação local. Os fontes, exemplos e documentos permanecem. Nas próximas edições nesse mesmo ambiente, normalmente basta `make`.

### 15.3. Reconhecer programas válidos

Os próximos comandos são iguais no Linux e no Ubuntu/WSL, sempre dentro da pasta do projeto:

```bash
./cplus exemplos/minimo.cplus
./cplus exemplos/completo.cplus
```

`./cplus` executa o analisador presente na pasta atual; o argumento informa o arquivo a analisar. O resultado esperado para cada exemplo é:

```text
Analise lexica concluida.
Analise sintatica concluida.
Programa reconhecido com sucesso.
```

Essas mensagens indicam reconhecimento, não execução das funções C+. Não haverá cálculo do valor de TOTAL nem saída de uma simulação.

### 15.4. Ver somente os tokens

```bash
./cplus --tokens exemplos/minimo.cplus
```

Cada linha mostra número da linha, categoria e lexema. Para a primeira linha do exemplo, `var TOTAL;`, as categorias são `VAR`, `ID_GLOBAL` e `SEMICOLON`. O modo de tokens não valida a organização sintática do programa.

### 15.5. Observar erros e códigos de saída

```bash
./cplus tests/invalidos_lexicos/L01_caractere.cplus
echo $?
```

Esse arquivo contém `@` na linha 2. A análise deve indicar erro léxico; o comando seguinte mostra o código 1.

```bash
./cplus tests/invalidos_sintaticos/S01_ponto_virgula.cplus
echo $?
```

Nesse arquivo, falta `;` depois de `var valor = 10`. O parser percebe o problema ao encontrar `return` na linha seguinte. O resultado é erro sintático, código 2. A linha de detecção pode ser posterior à posição onde o símbolo foi omitido.

`echo $?` deve vir imediatamente após o comando cujo status queremos consultar. No Bash, ele mostra o status do último comando. Código 0 significa sucesso; 1 é erro léxico; 2 é sintático; 3 é erro de argumentos ou arquivo.

### 15.6. Rodar todos os exemplos de teste

```bash
make test
```

Esse comando compila se necessário e chama o script Bash. A versão atual verifica dez programas e uma consulta de tokens, esperando o resumo `11 verificacoes; 0 falhas.`. Um arquivo inválido aparece como OK quando é rejeitado com o código esperado: esse é o comportamento correto do teste.

### 15.7. Escrever um programa próprio

No editor de texto de sua preferência, salve um arquivo `meu_teste.cplus` na raiz do projeto, em UTF-8 sem BOM, com este conteúdo:

```text
func iniciarPrograma() {
    var valor = 10;
    guard (valor > 0) else return 0;
    return valor;
}
```

Depois execute:

```bash
./cplus meu_teste.cplus
```

Para experimentar um erro sintático, remova o ponto e vírgula depois de `10`, salve e execute novamente. Para experimentar um erro léxico, recoloque o ponto e vírgula e troque `10` por `@`. Alterar um arquivo `.cplus` não exige recompilar o analisador; alterar os fontes em `src/` exige executar `make` antes de testar novamente.

Este programa é uma sugestão de exercício; o arquivo não foi criado automaticamente pelo assistente.

## 16. Entendendo os erros léxicos do lexer

Esta explicação foi feita a partir do `src/lexer.l` atual, sem alterar o código. Um erro léxico indica um caractere ou sequência que não pode ser aceito no vocabulário da linguagem, ou uma construção léxica incompleta, como uma string não fechada. Não é o mesmo que um erro na organização de tokens válidos.

### 16.1. Casos reconhecidos

| Diagnóstico | Exemplo ou situação |
|---|---|
| Caractere inesperado | `@`, `#` ou `|` isolado fora de string/comentário |
| Identificador ou número malformado | `precoAtual`, `_valor`, `123abc` ou `desenharFigura` com a lista atual de verbos |
| Operador não suportado | `++`, `--` ou `\|>` |
| Palavra reservada para recurso não suportado | `break`, `continue` ou `defer` como palavras exatas |
| Comentário não fechado | Atingir EOF dentro de `/* ...` |
| Escape inválido na string | `"texto\q"`, pois `\q` não é escape permitido |
| Escape incompleto na string | Uma barra invertida no final do arquivo, dentro da string |
| Quebra de linha literal na string | Apertar Enter antes de fechar as aspas |
| String não fechada | Atingir EOF antes da aspa final |

### 16.2. Regra genérica de nomes inválidos

`WORD` é `[A-Za-z0-9_]+` e aparece depois das regras válidas de números e identificadores. Em `resultado`, tanto LOCAL quanto WORD reconhecem o mesmo comprimento; a regra válida anterior vence. Em `precoAtual`, WORD reconhece a palavra inteira, enquanto LOCAL reconheceria apenas `preco`. O maior comprimento vence e provoca um erro para o nome completo, evitando fragmentá-lo silenciosamente.

Essa regra não interpreta a intenção do programador: a mensagem é genérica porque a mesma sequência poderia ser uma tentativa de nome de variável, nome de função ou número.

### 16.3. Estados STR e COMMENT

`<STR>` limita uma regra ao interior de uma string. `<COMMENT>` limita a regra ao comentário de bloco. São estados exclusivos definidos por `%x`; as regras comuns não atuam dentro deles. Por isso `@`, `defer` e `++` podem aparecer como texto de uma string ou comentário.

`<<EOF>>` indica fim de arquivo. No estado normal, o fim é válido e o lexer retorna 0. Nos estados STR e COMMENT, o fim indica que faltou um fechamento. `opening_line` guarda a linha em que começou a construção, e essa linha é informada no diagnóstico.

Os escapes aceitos são `\\`, `\"`, `\n`, `\t` e `\r`. Escrever os dois caracteres barra e n dentro da string é diferente de inserir uma quebra de linha real no arquivo. A primeira forma é permitida; a segunda não.

### 16.4. A regra final com ponto

O padrão `.` reconhece um caractere diferente de nova linha. Ele é a última alternativa para entradas não cobertas pelas regras anteriores, como `@`. Caracteres válidos também poderiam empatar com ele, mas suas regras anteriores vencem. Espaços e novas linhas já possuem uma regra própria que os descarta.

### 16.5. Função fail_lexically

Todas essas regras chamam `fail_lexically(mensagem, linha)`. A função marca `lexical_error = 1`, registra a linha em `yylloc`, escreve a mensagem em stderr, imprime o trecho reconhecido com `print_lexeme` e devolve `INVALID`.

`yytext` contém o texto reconhecido e `yyleng` informa seu comprimento. `yylineno` é a linha corrente; strings e comentários incompletos usam a linha de abertura. O token `INVALID` não é o código de saída do processo: ele sinaliza o problema ao parser. O `main` observa `lexical_error` e encerra com código 1. O `yyerror` do parser evita repetir o diagnóstico como um erro sintático genérico. No modo de tokens, o laço também para quando essa flag é marcada.

### 16.6. O que não é erro léxico

`var valor = ;` usa apenas tokens válidos, mas falta a expressão depois do sinal de atribuição: erro sintático. `var TOTAL;` dentro de uma função também tem tokens válidos; o erro é exigir um identificador local naquela posição. Já usar uma variável não declarada é questão semântica e não é verificado neste TP1.

Os exemplos deste capítulo são explicações das regras, não novas execuções de teste. Nenhuma regra ou funcionalidade foi modificada.

## 17. Leitura detalhada das regras de erro em strings

As regras abaixo só atuam no estado `STR`, iniciado ao reconhecer a aspa de abertura. `<STR>` é uma condição do Flex, não texto que o programa C+ deve conter. O padrão à esquerda descreve a entrada; o bloco à direita é código C executado quando o padrão vence.

### 17.1. Escape inválido

```text
<STR>\\[^\\"ntr\r\n]
```

O primeiro `\\` na regex reconhece uma barra invertida literal na entrada. A classe `[^...]` reconhece exatamente um caractere que não pertença ao conjunto listado; o `^` no início da classe representa negação, não início de linha.

Dentro da classe, `\\` representa barra invertida, `"` representa aspas, `n`, `t` e `r` são letras comuns, `\r` representa retorno de carro real e `\n` representa uma quebra de linha LF real. As letras e os caracteres de controle são coisas distintas.

Portanto a regra reconhece barra invertida seguida de um caractere diferente de barra, aspas, letras n/t/r e controles CR/LF. Exemplos: `\q`, `\x` e `\0` são escapes inválidos nesta linguagem. Não importa se outras linguagens aceitam algum deles.

A regra válida `<STR>\\[\\"ntr]` reconhece os pares permitidos, como `\n`, `\"` e `\\`. CR/LF são excluídos da regra inválida para separar os casos de quebra física de linha dos escapes desconhecidos.

### 17.2. Escape incompleto

```text
<STR>\\
```

Essa regra reconhece uma única barra invertida. Não procura explicitamente EOF. Ela funciona como alternativa quando nenhuma regra de dois caracteres consegue reconhecer a barra e o caractere seguinte.

O Flex prefere o maior comprimento: em `\n`, vence a regra válida de dois caracteres; em `\q`, vence a regra inválida de dois caracteres. Se a barra estiver imediatamente antes de EOF ou de uma quebra física CR/LF, as regras de dois caracteres não servem, e a regra da barra isolada vence.

Isso significa que barra seguida de uma quebra física de linha também recebe a mensagem de escape incompleto. O lexer retorna o erro antes de processar a quebra de linha seguinte. Essa observação detalha o caso de barra antes de EOF mencionado no capítulo anterior.

### 17.3. Quebra de linha literal

```text
<STR>[\r\n]
```

Uma classe significa alternativa: a regra reconhece um CR ou um LF. Ela não exige a sequência CRLF inteira. No Windows, uma quebra normalmente usa CRLF; em Linux, normalmente LF. Qualquer um desses controles encontrado diretamente dentro da string é proibido.

Os dois caracteres barra e letra n, escritos como `\n`, são permitidos pela regra de escapes válidos. Apertar Enter antes da aspa de fechamento insere uma quebra física, proibida. Se houver uma barra imediatamente antes dessa quebra, a regra de escape incompleto a intercepta primeiro.

### 17.4. Fim de arquivo dentro da string

```text
<STR><<EOF>>
```

`<<EOF>>` é uma regra especial do Flex para o fim da entrada, não uma regex que reconhece os caracteres E/O/F. Se o arquivo acaba e o estado ainda é STR, faltou a aspa de fechamento. A mensagem será string não fechada.

Se o último caractere for uma barra invertida pendente, o erro de escape incompleto acontece antes: ainda existe uma barra a consumir antes de alcançar o EOF. Se a aspa final tiver sido reconhecida corretamente, o estado volta a INITIAL e o fim de arquivo não é um erro léxico.

### 17.5. Mensagens, texto acumulado e linha

Todas as regras executam `return fail_lexically(mensagem, opening_line)`. A mensagem diferencia a causa; a linha é a da aspa de abertura. A função marca o erro, imprime o diagnóstico e retorna INVALID, encerrando essa chamada de `yylex()`.

Por causa de `yymore()`, usado nas regras anteriores da string, `yytext` pode conter todo o trecho acumulado desde a aspa inicial, não apenas os dois caracteres do escape defeituoso. Não há cálculo do conteúdo da string nem recuperação para continuar depois do erro.

Esta etapa acrescenta apenas explicações. Não modifica o lexer e não adiciona novos testes.

## 18. Tamanho, contexto, precedência e recursão da gramática

### 18.1. Por que há tantas regras?

A gramática cobre declarações, funções, parâmetros, argumentos, blocos, comandos, opcionais e vários níveis de expressão. Listas como argumentos e comandos também precisam de regras. A forma explícita em produções torna essas decisões visíveis; a EBNF poderia abreviar listas com `*`, `+` e `?`, mas isso encurtaria a escrita, não removeria as construções reconhecidas.

Não existe uma quantidade mínima de linhas exigida. A gramática atual é detalhada porque preserva todos os recursos escolhidos e codifica precedência por níveis. Uma regra compacta como `E → E + E | E * E | numero` seria ambígua: permitiria dois agrupamentos para `2 + 3 * 4`, se nenhuma resolução adicional fosse fornecida.

### 18.2. Como verificar se é livre de contexto

Uma produção de uma gramática livre de contexto tem a forma `A → α`, em que A é um único não terminal e α é uma sequência de terminais e/ou não terminais, podendo ser vazia. Todas as produções apresentadas satisfazem essa forma. Não há exigência sobre símbolos vizinhos para substituir o não terminal do lado esquerdo.

Por exemplo, `decl_local → "var" ID_LOCAL inicializacao_opcional ";"` tem apenas decl_local à esquerda. Escolher ID_LOCAL ou ID_GLOBAL em diferentes posições é uma restrição que nossa gramática consegue expressar usando as categorias léxicas. Conferir declaração prévia de cada nome seria uma verificação semântica adicional, não realizada aqui.

Ser livre de contexto não significa ser não ambígua, ter precedência desejada ou estar livre de recursão à esquerda. Essas são propriedades diferentes.

### 18.3. Como conferir precedência e associação

Os níveis da gramática vão de OU para E, igualdade, comparação, adição, multiplicação, unários e primários. Cada nível usa operandos do nível seguinte, mais forte. Parênteses, no nível primário, permitem voltar à expressão completa.

No exemplo reduzido `E → E + T | T`, `T → T * F | F`, `F → numero | (E)`, uma multiplicação forma T e depois participa da soma em E. Assim `2 + 3 * 4` agrupa como `2 + (3 * 4)`. O grupo `(2 + 3)` pode formar F, permitindo `(2 + 3) * 4`.

A recursão à esquerda nas subtrações dá o agrupamento `(10 - 3) - 2`. A recursão à direita dos unários agrupa `!-x` como `!(-x)`. Precedência e associatividade devem ser conferidas separadamente com exemplos representativos.

Um reconhecedor aceitar uma expressão não demonstra sozinho como ela foi agrupada. Podemos desenhar a árvore de derivação e observar as reduções com o rastreamento do Bison. A versão inicial dos testes conferiu essas reduções; essa automação foi removida ao simplificar os testes, mas a gramática permaneceu a mesma. A compilação realizada não apresentou conflitos do Bison. Ausência de conflitos não substitui conferir se o agrupamento corresponde à intenção da linguagem.

### 18.4. A gramática atual tem recursão à esquerda

Há recursão direta em `expressao_aditiva → expressao_aditiva "+" expressao_multiplicativa`: o primeiro símbolo do lado direito é o próprio não terminal do lado esquerdo. A propriedade geral é `A ⇒+ A α`; ela também pode ocorrer indiretamente passando por outros não terminais.

Isso é intencional. Bison gera um parser ascendente, LALR(1) por padrão, que trabalha com essas produções sem o problema de chamada recursiva que não consome entrada. A recursão à esquerda é apropriada para nossas listas e operadores associativos à esquerda.

Em análise descendente recursiva/LL, a regra `E → E + T` pode fazer o reconhecimento de E chamar E novamente antes de consumir token. Nesse cenário, eliminar recursão à esquerda é necessário. Exemplo de transformação: `E → T E_aux` e `E_aux → + T E_aux | ε`. Essa transformação é uma explicação da técnica, não uma alteração proposta para o projeto Bison. Em uma futura avaliação das expressões, o tratamento da lista transformada também precisaria preservar a associação desejada.

Não houve modificação do código ou execução de novos testes nesta explicação.

## 19. Cabeçalho gerado e includePath do editor

O aviso C/C++(1696) no `#include "parser.tab.h"` veio da análise do editor. O cabeçalho estava presente em `build/parser.tab.h`, e a compilação anterior havia funcionado. O Makefile passa `-Isrc -Ibuild` ao GCC, mas o IntelliSense precisa conhecer esses caminhos também.

Foi acrescentado `.vscode/c_cpp_properties.json` com `${workspaceFolder}/src` e `${workspaceFolder}/build` em `includePath`, usando C11. A pasta aberta no VS Code deve ser a raiz `Trabalho`, onde está o Makefile. Não foi alterado o include em `main.c` nem copiado o cabeçalho para `src/`.

`parser.tab.h` é gerado pelo Bison durante `make`; não deve ser escrito manualmente. Depois de `make clean`, ele ficará ausente até a próxima compilação. Se o editor mantiver um diagnóstico antigo, usar `C/C++: Reset IntelliSense Database` ou recarregar a janela. Para analisar o projeto com o mesmo compilador Linux usado no build, abrir a pasta pelo VS Code conectado ao WSL é a opção mais consistente.

A configuração JSON e os diretórios foram conferidos. O desaparecimento do aviso na interface do usuário não foi observado diretamente.

## 20. Preparação para apresentar: entendendo main.c

O arquivo main.c é o programa que conduz a análise. Ele recebe o caminho da entrada, abre o arquivo, inicia a análise e informa o resultado. A definição dos tokens está no lexer.l; a definição da sintaxe está no parser.y. main.c não executa o programa C+ nem verifica seus tipos.

### A ligação essencial entre lexer e parser

O fluxo normal é: main chama yyparse(); o parser chama yylex() quando precisa de um token; o lexer lê a entrada indicada por yyin e devolve o token. O parser usa esses tokens para reconhecer as produções da gramática. Não há uma passagem léxica completa seguida de uma passagem sintática separada neste programa: as duas análises trabalham intercaladas.

As duas linhas centrais são `yyin = fopen(path, "rb");` e `result = yyparse();`, acompanhadas do tratamento de abertura e do fechamento do arquivo. O linker une o código compilado do main, do scanner gerado pelo Flex e do parser gerado pelo Bison. Os headers declaram a interface; incluir um header não executa nem faz sozinho a ligação dos analisadores.

### Por que existem outras funções no mesmo arquivo?

- print_lexeme imprime o trecho reconhecido entre aspas e representa caracteres especiais de forma visível. Uma quebra de linha real é exibida como os caracteres barra invertida e n. Isso evita que mensagens de erro e listagens de tokens fiquem quebradas. Ela é usada tanto pelo modo de tokens quanto pelos diagnósticos dos analisadores.
- token_name converte o código numérico de um token em um nome legível, como VAR ou SEMICOLON. A macro TOKEN_NAME(VAR) expande para `case VAR: return "VAR"`. O operador # da macro transforma seu argumento em texto. Essa função só serve para apresentar tokens; o parser usa os códigos numéricos diretamente.
- usage mostra as formas aceitas de executar o programa. stdout é a saída normal; stderr é a saída de erros.

### Leitura da função main

1. argc informa quantos argumentos existem, incluindo o nome do executável; argv contém esses argumentos. Em `./cplus exemplo.cplus`, argc vale 2 e argv[1] contém o caminho. strcmp retorna zero quando duas strings são iguais. O código reconhece --help, --tokens com arquivo, ou apenas arquivo; outros formatos mostram a ajuda e retornam 3.
2. stat consulta informações sobre o caminho. S_ISREG verifica se é um arquivo regular, evitando que uma pasta seja tratada como programa. fopen abre o arquivo em modo binário de leitura e atribui o FILE* a yyin, entrada usada pelo scanner. O modo binário não transforma o conteúdo em código binário: apenas evita traduções automáticas de bytes, como as de fim de linha no Windows. perror mostra a descrição do erro do sistema quando uma operação falha.
3. No modo --tokens, o próprio main chama yylex() repetidamente. Cada chamada devolve o próximo token; zero indica fim de entrada. A listagem mostra yylloc.first_line (linha inicial), token_name(token) (categoria) e yytext/yyleng (texto e tamanho do lexema). lexical_error interrompe a listagem em caso de erro léxico. Esse modo não verifica a gramática.
4. No modo normal, getenv consulta CPLUS_TRACE. Se seu valor for "1", yydebug habilita o rastreamento do parser para depuração. yyparse inicia a análise e devolve zero quando aceita a entrada. Durante essa chamada, o parser solicita tokens ao lexer.
5. ferror consulta se houve falha de leitura antes de fechar a entrada. fclose fecha o arquivo; yylex_destroy libera os recursos internos do scanner. Depois disso, o main escolhe o código de saída: 3 para erro de uso/arquivo, 1 para erro léxico, 2 para retorno não zero do parser e 0 para sucesso. A prioridade dada a lexical_error preserva a classificação da causa léxica, mesmo que ela também faça o parser parar. Um retorno não zero de yyparse também pode indicar falha interna, como esgotamento de memória; neste projeto ele recebe o mesmo código 2.
6. As mensagens de sucesso aparecem após a análise completa no modo normal. Reconhecer um programa significa aceitar sua forma léxica e sintática; não significa executá-lo ou garantir sua correção semântica.

### Includes e responsabilidades

- stdio.h: arquivos e impressão.
- stdlib.h: getenv.
- string.h: strcmp.
- sys/stat.h: stat e verificação do tipo de arquivo.
- parser.tab.h: tokens e interface gerada pelo Bison, incluindo yyparse e a localização yylloc.
- support.h: declarações compartilhadas, incluindo yyin, yylex, lexical_error e funções auxiliares. extern declara uma variável definida em outro arquivo; não cria uma cópia independente.

O núcleo de integração é pequeno. A quantidade de linhas vem principalmente da apresentação dos tokens, das mensagens, da interface de terminal e do tratamento dos arquivos. O modo --tokens e o rastreamento são recursos de demonstração e depuração, não requisitos do algoritmo de reconhecimento.

Uma explicação oral possível: "O main é o ponto de entrada. Ele abre o arquivo e configura yyin, depois chama yyparse. O parser chama yylex sob demanda para receber os tokens. Ao final, o main libera os recursos e retorna um código que informa o resultado. Também oferece um modo para mostrar somente os tokens e funções auxiliares para mensagens legíveis."

Nesta etapa, apenas estudamos o código existente; não alteramos sua implementação.

## 21. Quem lê o arquivo e quem pede os tokens?

No modo normal, o main não divide o arquivo em partes para entregar ao lexer. Ele abre o arquivo com fopen, guarda a referência em yyin e chama yyparse uma vez. O lexer lê a entrada indicada por yyin; internamente, o Flex usa um buffer, podendo ler vários bytes de uma vez, embora cada chamada a yylex devolva apenas o próximo token.

Quando o parser precisa de um token, chama yylex. O lexer continua de onde parou, ignora espaços e comentários conforme suas regras, reconhece um token e retorna seu código. O parser processa esse token e solicita outro quando necessário. Nem toda ação do parser exige uma nova chamada ao lexer: ele também pode reconhecer produções usando tokens já recebidos.

Para `var TOTAL = 10;`, as chamadas sucessivas a yylex retornam VAR, ID_GLOBAL, '=', INT_LITERAL, ';' e, por fim, 0 para indicar fim da entrada. yytext e yyleng permitem consultar o texto e o tamanho do lexema atual; o valor retornado por yylex é o código da categoria, não uma cópia de todo o arquivo.

Fluxo normal: main abre a entrada e chama yyparse; yyparse chama yylex sob demanda; yylex lê a entrada e devolve tokens. A exceção é o modo --tokens: nele, o main chama yylex diretamente em um laço e não chama yyparse.

## 22. Leitura de main.c linha a linha

Numeração conferida em 15/10/2026, no arquivo de 134 linhas. As linhas vazias apenas separam blocos. As chaves abrem e fecham os blocos indicados abaixo. Nenhuma implementação foi alterada nesta leitura.

### Linhas 1–6: declarações utilizadas

- 1: stdio.h declara operações de entrada/saída, FILE, stdout e stderr.
- 2: stdlib.h declara getenv, usado para consultar CPLUS_TRACE.
- 3: string.h declara strcmp, usado para comparar strings; resultado zero significa igualdade.
- 4: sys/stat.h fornece struct stat, stat e a verificação S_ISREG no ambiente de compilação do projeto.
- 5: parser.tab.h é gerado pelo Bison; declara tokens, yyparse e a interface de localização/depuração configurada no parser.
- 6: support.h declara os elementos compartilhados, incluindo yyin, yytext, yyleng, lexical_error, yylex e as funções auxiliares.

### Linhas 8–29: print_lexeme

- 8: define uma função sem valor de retorno. stream é o destino da impressão; text aponta para o texto; length indica quantos bytes imprimir. const impede modificar esse texto por meio desse ponteiro.
- 9: abre o corpo da função.
- 10: verifica ponteiro nulo ou tamanho zero. ! significa negação; || significa OU lógico.
- 11: nesses casos, imprime o marcador <EOF>. A função não consulta o arquivo para detectar EOF; apenas usa essa representação quando recebe texto ausente ou vazio.
- 12: sai apenas desta função, sem encerrar o programa.
- 13: fecha o if.
- 14: imprime uma aspa de abertura na representação do lexema.
- 15: percorre os índices de zero até length menos um; ++i incrementa o índice a cada volta.
- 16: obtém o byte atual como unsigned char, evitando valores negativos na classificação dos bytes.
- 17: escolhe como exibir o byte atual com switch.
- 18: representa uma quebra de linha real pelos dois caracteres visíveis barra invertida e n; break encerra o switch desta iteração.
- 19: representa retorno de carro como barra invertida e r.
- 20: representa tabulação como barra invertida e t.
- 21: representa uma barra invertida por duas barras invertidas visíveis.
- 22: representa uma aspa por barra invertida seguida de aspa, distinguindo-a das aspas externas da representação.
- 23: trata os demais bytes.
- 24: bytes menores que 32 ou iguais a 127 são exibidos como barra invertida, x e valor hexadecimal; %02X usa hexadecimal maiúsculo com pelo menos dois dígitos, completando com zero.
- 25: os outros bytes são impressos diretamente.
- 26–27: fecham switch e for.
- 28: imprime a aspa de fechamento.
- 29: fecha a função.

Essa função formata diagnósticos e listagens. Ela não valida escapes da linguagem; isso é responsabilidade do lexer.

### Linhas 31–61: token_name

- 31–32: define e abre uma função que recebe o código inteiro de um token e devolve um ponteiro para seu nome textual.
- 33: seleciona o caso conforme o token recebido.
- 34: define a macro TOKEN_NAME(t). O operador # transforma o argumento da macro em texto: TOKEN_NAME(VAR) expande para case VAR: return "VAR". A expansão ocorre antes da compilação, não durante a análise do programa C+.
- 35: nomes de VAR, FUNC, IF e ELSE.
- 36: nomes de WHILE, FOR, IN e STEP.
- 37: nomes de GUARD, RETURN, MATCH e DEFAULT.
- 38: nomes de TRUE, FALSE e NULL_LIT.
- 39: nomes das três categorias de identificadores.
- 40: nomes dos literais inteiro, decimal e string.
- 41: nomes de igualdade, diferença, menor ou igual e maior ou igual.
- 42: nomes de E lógico, OU lógico, seta e intervalo.
- 43: remove a definição da macro para o restante deste arquivo após o ponto indicado.
- 44: '=' recebe o nome ASSIGN.
- 45: '+' recebe PLUS.
- 46: '-' recebe MINUS.
- 47: '*' recebe STAR.
- 48: '/' recebe SLASH.
- 49: '%' recebe MOD.
- 50: '<' recebe LT.
- 51: '>' recebe GT.
- 52: '!' recebe NOT.
- 53–54: '(' e ')' recebem LPAREN e RPAREN.
- 55–56: '{' e '}' recebem LBRACE e RBRACE.
- 57: ',' recebe COMMA.
- 58: ';' recebe SEMICOLON.
- 59: qualquer outro código recebe o texto INVALID.
- 60–61: fecham switch e função.

Cada return encerra a função, portanto esses cases não precisam de break. A função apenas dá nomes aos códigos; não decide quais caracteres são válidos na linguagem.

### Linhas 63–68: usage

- 63: função que imprime a ajuda, sem retorno. static restringe o acesso a essa função a esta unidade de tradução (este .c com seus includes).
- 64: abre a função.
- 65: primeira linha da ajuda: analisar um arquivo.
- 66: segunda linha: mostrar tokens de um arquivo.
- 67: terceira linha: pedir ajuda. Literais de string adjacentes são concatenados em C; as três linhas formam um único texto enviado a fputs, com destino stream.
- 68: fecha a função.

### Linhas 70–86: entrada e argumentos

- 70–71: define e abre main, ponto de entrada do programa. argc conta os argumentos, incluindo o nome do executável; argv permite acessar suas strings. O retorno inteiro informa o resultado ao sistema operacional.
- 72: inicia tokens_only em zero, selecionando por padrão a análise completa.
- 73: declara path para guardar o endereço da string com o caminho. Será atribuído em um dos casos válidos abaixo; os casos inválidos encerram o programa antes de usá-lo.
- 74: reconhece exatamente um argumento adicional igual a --help. && exige ambas as condições; seu curto-circuito evita avaliar argv[1] se a contagem não for a esperada.
- 75: imprime ajuda na saída normal, stdout.
- 76: encerra main com sucesso.
- 77: fecha o caso da ajuda.
- 78: reconhece --tokens seguido de um caminho: três argumentos contando o executável.
- 79: ativa o modo de listagem léxica.
- 80: usa argv[2] como caminho do arquivo.
- 81: caso contrário, aceita um único argumento adicional que não comece com hífen. argv[1][0] é o primeiro caractere desse argumento.
- 82: usa argv[1] como caminho.
- 83: abre o caso de formato inválido.
- 84: imprime a ajuda na saída de erros, stderr.
- 85: encerra com código 3.
- 86: fecha a seleção de argumentos.

Exemplos: em ./cplus exemplo.cplus, argc é 2; em ./cplus --tokens exemplo.cplus, argc é 3. stdout e stderr costumam aparecer no mesmo terminal, mas são canais distintos e podem ser redirecionados separadamente.

### Linhas 88–103: verificar e abrir a entrada

- 88: declara a estrutura info para receber informações sobre o caminho.
- 89: stat consulta o caminho e escreve em info; &info passa seu endereço. Retorno diferente de zero indica falha.
- 90: imprime a identificação do caminho na mensagem; %s é substituído por path.
- 91: perror(NULL) acrescenta em stderr a descrição do erro do sistema, sem prefixo próprio, e uma quebra de linha.
- 92–93: encerra com código 3 e fecha o if.
- 94: verifica se o tipo informado não é um arquivo regular, usando ! e S_ISREG.
- 95: informa que o caminho não corresponde a um arquivo regular.
- 96–97: encerra com 3 e fecha o if.
- 98: abre o arquivo para leitura binária e guarda o FILE* em yyin, entrada do scanner. rb evita traduções automáticas de bytes; não significa que a linguagem virou código binário. yyin é uma referência ao arquivo aberto, não uma string com seu conteúdo.
- 99: verifica se fopen devolveu NULL, indicando falha.
- 100: imprime o início da mensagem com o caminho.
- 101: imprime o erro do sistema.
- 102–103: encerra com código 3 e fecha o if.

### Linhas 105–117: escolher e executar a análise

- 105: inicializa result com zero. Ele guardará o resultado do parser; no modo --tokens continua zero, pois o parser não é chamado.
- 106: entra no modo léxico se tokens_only for diferente de zero.
- 107: declara a variável inteira que receberá cada código de token.
- 108: chama yylex, atribui seu retorno a token, verifica se não é zero (EOF) e se lexical_error não foi sinalizado. O laço repete esse processo. O lexer lê a entrada e retoma de onde parou a cada chamada.
- 109: imprime a linha inicial do token (%d), uma tabulação, seu nome (%s) e outra tabulação.
- 110: imprime o lexema usando yytext (texto atual) e yyleng (tamanho), ambos fornecidos pelo scanner.
- 111: termina a linha de saída.
- 112: fecha o laço.
- 113: abre o modo normal, quando não foi solicitado --tokens.
- 114: consulta a variável de ambiente CPLUS_TRACE; getenv retorna seu valor como string ou NULL se ausente.
- 115: habilita yydebug apenas se trace não for NULL e seu texto for "1". O curto-circuito de && impede chamar strcmp com ponteiro nulo. O resultado lógico atribuído é zero ou um.
- 116: chama yyparse e guarda o resultado. Durante essa chamada, o parser chama yylex sempre que necessita de outro token. O main aguarda yyparse terminar; não divide nem entrega pedaços de arquivo ao lexer.
- 117: fecha a seleção de modo.

### Linhas 118–134: limpeza e resultado

- 118: consulta e guarda o indicador de erro de leitura antes de fechar o arquivo. EOF normal não é, por si só, um erro de leitura.
- 119: fecha o arquivo aberto.
- 120: libera os recursos internos do scanner, como seus buffers.
- 122: verifica o indicador guardado na linha 118.
- 123: informa falha de leitura.
- 124–125: retorna 3 e fecha o if.
- 126: retorna 1 se houve erro léxico. Essa verificação vem antes da falha sintática, pois um token inválido também pode fazer o parser falhar.
- 127: retorna 2 se yyparse não retornou zero. Em geral representa rejeição sintática; o Bison também pode retornar falha por esgotamento de memória, que este main agrupa no mesmo código.
- 128: se não estamos no modo de tokens, prepara a mensagem de sucesso da análise completa.
- 129: primeira parte da mensagem, com quebra de linha explícita.
- 130: segunda parte, com outra quebra de linha explícita.
- 131: última parte; puts adiciona a quebra de linha final. As três strings adjacentes compõem uma única chamada a puts.
- 132: fecha o if.
- 133: encerra com sucesso, código zero.
- 134: fecha main.

A execução começa em main, apesar de suas funções auxiliares aparecerem antes no arquivo. O núcleo da integração é abrir yyin e chamar yyparse. O restante implementa a interface de terminal, a visualização dos tokens, os diagnósticos e a liberação dos recursos. Não há execução do programa C+ nem análise semântica nesse arquivo.

## 23. Novo guia de estudo em PDF: lexer, main e parser

Em 15/10/2026, foi produzido um documento novo, independente do PDF histórico: [Guia de estudo linha a linha](output/pdf/cplus_guia_estudo_linha_a_linha.pdf), acompanhado da [versão Markdown](output/pdf/cplus_guia_estudo_linha_a_linha.md) para copiar comandos e fazer anotações.

O guia tem 56 páginas, sumário navegável e nove capítulos. Explica os fontes atuais linha a linha: lexer.l (95 linhas físicas), main.c (134) e parser.y (124). Todas as 321 linhas não vazias desses arquivos aparecem com numeração e comentário. As 38 produções nomeadas da gramática foram incluídas no percurso de construção do zero, organizado em 13 passos, com derivações, precedência, associatividade e desenhos de agrupamento para o caderno.

O documento também apresenta a entrega mínima tecnicamente reproduzível, distingue essa recomendação das exigências do TP1.pdf, explica a ligação dos módulos e lista os comandos de compilação e todos os modos disponíveis: reconhecimento normal, --tokens, --help e rastreamento por CPLUS_TRACE=1. A execução no Windows é documentada pelo Ubuntu/WSL, ambiente efetivamente disponível e verificado.

Verificação realizada: make -B recompilou os fontes com Flex 2.6.4, Bison 3.8.2, GCC 15.2.0 e GNU Make 4.4.1. Os dez programas existentes produziram os resultados esperados (três válidos, dois erros léxicos e cinco sintáticos). Também foram conferidos tokens, ajuda, ausência de argumentos, arquivo inexistente e rastreamento, totalizando 15 execuções com os retornos esperados. Não foi acrescentado um sistema de testes ao projeto.

Dois detalhes do estado atual foram documentados: tests/run_tests.sh continua ausente, portanto make test permanece pendente; o arquivo chamado cplus.exe tem formato ELF de Linux e não é um executável Windows, apesar da extensão. Foi gerado cplus pela recompilação no WSL. O README atual contém apenas o título e specifications.MD não está presente; o guia não os apresenta como instruções completas disponíveis.

Revisão do PDF: todas as páginas foram renderizadas com Poppler e inspecionadas em pranchas; páginas com regexes, código longo e gramática receberam inspeção ampliada. Foram ajustadas as quebras para manter blocos de gramática inteiros. A extração confirmou 321 linhas de fonte numeradas, nove marcadores de capítulos e nenhum caractere fora das margens verificadas. Os fontes e o Makefile foram preservados; o PDF anterior não foi substituído.

## 24. Perguntas e respostas para a apresentação ao professor

Foi criado um novo material de preparação em 15/10/2026: [PDF com perguntas e respostas](output/pdf/cplus_perguntas_respostas.pdf), com [texto editável em Markdown](output/pdf/cplus_perguntas_respostas.md). O documento tem 22 páginas, 80 perguntas numeradas e sumário navegável com nove capítulos.

O conteúdo cobre fundamentos de compiladores, tokens e lexemas, regexes e autômatos, gramática livre de contexto, decisões da linguagem, estados do lexer, erros, LALR e recursão à esquerda, precedência e associatividade, main e integração, compilação, modos de execução, testes e entrega. Inclui as dúvidas recentes sobre itens_topo, comandos depois de return, ausência de else if direto, sensibilidade a maiúsculas, nomes internos dos tokens, literal, expressão primária e o caminho de uma expressão até um número.

As perguntas são sugestões de estudo, não questões fornecidas pelo professor. Cada resposta distingue o que está implementado de mudanças possíveis e de verificações semânticas ainda ausentes. Há dez perguntas práticas, orientações para uma apresentação de cinco minutos e afirmações incorretas a evitar.

Para conferir as respostas práticas, foram executados 23 exemplos e variantes em arquivos temporários pelo Ubuntu/WSL, usando o reconhecedor atual. Todos tiveram o código de saída esperado. Foram conferidos, entre outros, var/VAR, nomes globais em declarações locais, verbo fora da lista, intervalo, escapes, código depois de return, else if, match duplicado ou sem default, step zero e problemas semânticos não verificados. Esses exemplos não foram acrescentados à suíte do projeto. O alvo make test continua documentado como pendente por ausência de tests/run_tests.sh.

O PDF foi renderizado com Poppler e revisado visualmente em todas as páginas, com inspeção ampliada das páginas com código e diagramas. A versão final contém as 80 perguntas em sequência, nove marcadores e nenhum caractere fora das margens conferidas. O trecho final de referências foi ajustado para não deixar links isolados em uma página adicional. Os fontes da linguagem e os PDFs anteriores foram preservados.

## 25. Revisão para a apresentação: Makefile e main

A distinção central é entre construir a ferramenta e usar a ferramenta. O Makefile descreve como gerar e compilar o reconhecedor C+. O main faz parte desse reconhecedor e conduz a análise quando executamos cplus com uma entrada. Compilar o reconhecedor com GCC não significa compilar para código de máquina os programas .cplus que ele recebe.

### Como explicar o Makefile atual

Uma regra tem alvo, dependências e receita. O make verifica se o alvo está ausente ou se uma dependência normal é mais recente, atualiza as dependências necessárias e executa a receita quando precisa. As receitas começam com tabulação neste arquivo. O Makefile não é simplesmente uma lista executada de cima para baixo.

As linhas 1-3 nomeiam as ferramentas: CC=gcc, FLEX=flex, BISON=bison. CFLAGS configura C11, avisos (-Wall, -Wextra, -Wpedantic) e otimização -O2. CPPFLAGS informa os diretórios de headers: -Isrc e -Ibuild. BISONFLAGS pede avisos, contraexemplos de conflitos, transformação de avisos em erros e relatório de análise. O relatório ajuda a entender estados e conflitos, mas não é uma entrada necessária para executar o reconhecedor.

.PHONY declara all, test e clean como nomes de ações, evitando que arquivos de mesmo nome façam o make considerá-las concluídas. all: cplus é o alvo padrão: pede a construção do executável. Não precisa de receita própria porque depende de outro alvo com receita.

build é a pasta de saída, criada por mkdir -p build; -p permite que já exista. A regra agrupada com &: informa que parser.tab.c e parser.tab.h são duas saídas da mesma chamada ao Bison. Exige GNU Make 4.3 ou superior. src/parser.y é dependência normal; a pasta depois de | é dependência apenas de ordem: deve existir antes da receita, mas mudar a data da pasta não deve provocar regeneração por si só. Esse | não é OR da gramática nem um pipe do shell.

Na receita, $(BISON) e $(BISONFLAGS) expandem variáveis. --defines escolhe o header; -o escolhe a saída C. $< representa a primeira dependência, src/parser.y. Na regra do Flex, $@ é o alvo build/lex.yy.c e $< é src/lexer.l. A dependência parser.tab.h garante a disponibilidade da interface de tokens na sequência de construção registrada no Makefile.

A regra cplus depende dos dois C gerados, main.c e support.h. GCC recebe os arquivos C, as opções, os diretórios dos headers e -o cplus. Nessa chamada, compila e liga os módulos. $(LDFLAGS) é um ponto para opções adicionais de ligação; não tem valor definido neste arquivo. O header participa como dependência e é incluído pelos fontes, não é um quarto programa C compilado separadamente.

test depende de cplus e chama bash tests/run_tests.sh. O script continua ausente; portanto esse alvo não funciona no estado atual. clean usa rm -f para remover apenas os artefatos gerados listados, inclusive cplus.exe. Não remove os fontes .l, .y, .c nem o material de estudo. Depois de clean, make regenera os arquivos necessários.

### Como explicar o main atual

Antes de main existem três funções auxiliares: print_lexeme imprime o lexema com caracteres especiais visíveis; token_name converte códigos de tokens em nomes para o modo --tokens; usage imprime a ajuda. Elas não definem a gramática. A execução começa em main, na linha 70.

O main percorre seis etapas: interpretar argc/argv; verificar o caminho e abrir a entrada; escolher análise normal ou somente tokens; executar essa análise; consultar erro de leitura e liberar arquivo/scanner; retornar o resultado. O retorno zero indica sucesso no modo escolhido; 1 indica erro léxico; 2 indica retorno não zero do parser; 3 indica erro de argumentos/arquivo tratado pelo main.

No modo normal, yyin = fopen(path, "rb") abre a entrada para o scanner e result = yyparse() chama o parser uma vez. O parser solicita tokens chamando yylex conforme necessário. O lexer lê a entrada e guarda sua posição e seu buffer. O main não entrega pedaços de texto, e as análises léxica e sintática não são duas passagens completas independentes.

No modo --tokens, o próprio main chama yylex em um laço até EOF ou erro e imprime linha, categoria e texto. Não chama yyparse, então não valida a gramática. --help mostra a interface e termina sem abrir entrada. CPLUS_TRACE=1 habilita yydebug no modo normal para mostrar o rastreamento do Bison; não muda as regras da linguagem.

Explicação oral sugerida: "O Makefile automatiza a construção: Bison gera o parser e o header de tokens, Flex gera o scanner, e GCC compila e liga esses arquivos com o main. Ao executar o programa, o main abre a entrada e chama yyparse. O parser pede tokens ao lexer, que lê o arquivo. Ao final, o main libera os recursos e informa o resultado. Existe também um modo que mostra somente os tokens."

Os arquivos foram apenas lidos nesta revisão; a implementação não foi alterada.

## 26. Planejamento da Atividade Prática IV

Em 17/11/2026, o usuário pediu o planejamento da implementação da Atividade Prática IV e destacou que ela ainda não é o TP2. Foram lidas e inspecionadas visualmente as quatro páginas de `../praticas/Atividade prática 4.pdf`, além dos fontes e exemplos atuais. Nenhuma implementação foi iniciada.

O plano completo está em [plano_pratica4.md](plano_pratica4.md). O documento distingue exigências do enunciado de escolhas propostas: reutilizar Flex/Bison; tabela de símbolos; declaração antes do uso; duplicidade no mesmo escopo; tipos em expressões, atribuições e chamadas; e geração de três endereços armazenada em quádruplas, com testes válidos e inválidos.

A principal decisão de planejamento foi a política de tipos, pois C+ não tem anotações em var, parâmetros ou retorno. Após a apresentação do plano, o usuário confirmou em 17/11/2026 que deseja preservar a sintaxe e inferir os tipos. O plano foi atualizado para registrar essa escolha. A proposta técnica é inferência estática limitada, assinaturas únicas por função, regras de compatibilidade explícitas e diagnóstico para tipos necessários que não puderem ser determinados. Os detalhes de compatibilidade e de execução dos recursos extras continuam sendo propostas a detalhar na primeira etapa, não funcionalidades existentes. A resposta confirma a estratégia de tipos; a implementação ainda não foi iniciada.

A arquitetura proposta acrescenta módulos pequenos de semântica e quádruplas, com atributos e ações no parser. Não prevê AST, interpretador, otimização ou geração de código de máquina. Mantém match, guard, for e step, traduzindo-os com temporários e rótulos. A ordem planejada é: fechar as regras; transportar atributos; símbolos/escopos; tipos/chamadas; quádruplas básicas; controle de fluxo/funções/recursos extras; integração e testes; documentação.

Foram registradas duas condições do projeto: make test continua apontando para um script ausente; exemplos positivos do TP1 podem falhar nas verificações semânticas novas, como strings usadas em contas e uma variável recebendo tipos diferentes. O plano prevê preservar os exemplos históricos e criar entradas adequadas à prática. Nenhum teste novo foi executado e nenhum código da linguagem foi alterado nesta etapa.

## 27. Prática IV: regras de tipos e escopos antes do código

Após confirmar a preservação da sintaxe com inferência, o usuário pediu para seguir ao próximo passo. Foi concluída a etapa de especificação das regras em [regras_semanticas_pratica4.md](regras_semanticas_pratica4.md), sem alterar os fontes do compilador.

A base de trabalho usa tipos inteiro, decimal, booleano, string e null; desconhecido é estado da inferência, e void representa ausência de valor de função. Não há conversões implícitas nem polimorfismo. Literais, operações, atribuições e chamadas acrescentam relações de tipo; uma assinatura única deve atender a todas as chamadas da função. Informação posterior pode resolver um tipo, mas não torna uma declaração posterior visível antes do ponto em que ela ocorre.

O documento detalha operações e condições booleanas, assinaturas/retornos, erros de inferência insuficiente, duplicidade e ocultação de nomes em blocos. Também fixa a base de tradução para for/step, guard, match e curto-circuito. As decisões de simplificação são apresentadas como escolhas do projeto, não requisitos textuais adicionais do professor. Exemplos incluem casos aceitos, rejeitados e situações que continuam fora da verificação, como inicialização em todos os caminhos e código inalcançável.

Nenhum exemplo foi apresentado como teste já executado pela nova semântica; ela ainda não existe no programa. O próximo passo é transportar nomes e literais por atributos do lexer ao parser, explicando o papel de yylval e dos atributos Bison antes de implementar símbolos ou quádruplas.

## 28. Prática IV: atributos do lexer para o parser

Em 17/11/2026, após o pedido de seguir ao próximo passo, foi implementada a etapa 2 do plano. Mudaram `src/lexer.l`, `src/parser.y`, `src/main.c` e `src/support.h`. A sintaxe e as regexes foram preservadas. A etapa prepara a comunicação necessária à semântica: ainda não há tabela de símbolos, inferência de tipos ou quádruplas.

### 28.1. O que faltava na comunicação

Considere uma declaração dentro de função:

```text
var total = 10;
```

Antes, o lexer devolvia as categorias `VAR`, `ID_LOCAL`, `'='`, `INT_LITERAL`, `';'`. Isso basta para reconhecer a estrutura, mas a tabela de símbolos futura precisará saber que o identificador é `total`, e a tradução precisará do literal `10`.

Agora, além da categoria, alguns tokens entregam um atributo textual:

| Lexema na entrada | Retorno de yylex | Atributo em yylval.text |
| --- | --- | --- |
| `var` | VAR | NULL, sem texto próprio |
| `total` | ID_LOCAL | cópia de `total` |
| `=` | caractere '=' | NULL |
| `10` | INT_LITERAL | cópia de `10` |
| `;` | caractere ';' | NULL |

O código do token, seu atributo e sua localização são informações separadas. `yylex()` continua retornando um inteiro. O texto chega em `yylval.text`; a linha continua chegando em `yylloc`. O Bison guarda o atributo do token na pilha quando o desloca, para que as ações das regras possam acessá-lo depois. Essa é a interface de valores semânticos descrita no [manual do Bison](https://www.gnu.org/software/bison/manual/bison.html#Token-Values).

### 28.2. Por que guardar uma cópia de yytext

`yytext` aponta para o texto reconhecido no armazenamento administrado pelo Flex. Uma leitura seguinte pode alterar esse armazenamento. Guardar somente `yylval.text = yytext` não dá ao parser uma cópia estável do nome.

A função nova do lexer é:

```c
static int token_with_text(int token)
{
    yylval.text = malloc((size_t) yyleng + 1);
    if (!yylval.text) {
        memory_error = 1;
        fprintf(stderr, "Erro interno na linha %d: memoria insuficiente para copiar lexema.\n",
                yylloc.first_line);
        return INVALID;
    }
    memcpy(yylval.text, yytext, (size_t) yyleng);
    yylval.text[yyleng] = '\0';
    return token;
}
```

- `token` recebe a categoria que a regra reconheceu, por exemplo `ID_LOCAL`.
- `yyleng` é o comprimento do lexema em bytes. O espaço adicional em `malloc` guarda o terminador de string de C, `\0`.
- `malloc` reserva memória que não pertence ao buffer do Flex. Se falhar, devolve NULL; não se tenta copiar para esse endereço.
- `memory_error` registra essa falha operacional. O diagnóstico informa a linha; `INVALID` interrompe o reconhecimento, e o main devolve código 3 depois da limpeza. O parser evita acrescentar um segundo diagnóstico sintático sobre a mesma falha.
- `memcpy` copia exatamente os bytes reconhecidos; o comando seguinte acrescenta o terminador.
- `return token` devolve a categoria original. O atributo já foi colocado em `yylval.text`.

Foram incluídos `<stdlib.h>` para `malloc`/`free` e `<string.h>` para as operações com texto nos arquivos que as usam. A função está declarada antes das regras Flex e definida depois do segundo `%%`.

Uma regra antes escrita como `{LOCAL} { return ID_LOCAL; }` agora chama:

```lex
{LOCAL} { return token_with_text(ID_LOCAL); }
```

A regex é a mesma. A mudança é na ação: antes de retornar a categoria, ela prepara o atributo. O mesmo acontece com globais, nomes de função e literais inteiro, decimal, string, true, false e null.

Na string, a cópia só ocorre quando a aspa final é reconhecida. `yymore()` já acumulou o lexema completo. O atributo conserva as aspas e os escapes como escritos; não transforma `\n` em uma quebra de linha. Números também permanecem como texto: `001` e `2.50` não perdem sua grafia. `true`, `false` e `null` têm textos próprios para manter o mesmo tratamento entre todos os literais; isso não seria indispensável para distinguir suas categorias.

### 28.3. O que significa %union e a marcação <text>

No parser foi acrescentado:

```bison
%union {
    char *text;
}
```

O Bison gera o tipo `YYSTYPE` para os atributos a partir dessa declaração. Por enquanto existe um único campo, `text`, um ponteiro para texto. A union permite acrescentar outras alternativas quando expressões precisarem carregar informações como tipo ou resultado temporário; não estamos criando essas alternativas agora.

Nas declarações de tokens, a marcação indica qual campo usar:

```bison
%token <text> ID_GLOBAL "identificador global" ID_LOCAL "identificador local"
%token <text> ID_FUNCAO "nome de funcao"
%token <text> INT_LITERAL "inteiro" FLOAT_LITERAL "decimal" STRING_LITERAL "string"
%token <text> TRUE "true" FALSE "false" NULL_LIT "null"
%type <text> identificador_variavel literal
```

`%token` descreve terminais entregues pelo lexer. `%type` descreve os atributos dos não terminais que vão repassar esse texto. A palavra `text` é o nome de um campo C; não é o tipo semântico da variável C+. Uma variável que futuramente terá tipo inteiro continua sendo identificada por um nome textual.

O cabeçalho `parser.tab.h` é gerado novamente pelo Bison. Ele compartilha essa definição com o lexer e o main; não deve ser editado manualmente.

### 28.4. Como ler $1, $2 e $$

Uma das regras ficou assim:

```bison
identificador_variavel:
    ID_LOCAL  { $$ = $1; }
  | ID_GLOBAL { $$ = $1; }
;
```

`$1` é o atributo do primeiro símbolo do lado direito da alternativa escolhida. `$$` é o atributo do não terminal do lado esquerdo. Se o lexer entregou o nome `total`, a primeira alternativa repassa esse nome de `ID_LOCAL` para `identificador_variavel`.

A atribuição `$$ = $1` copia o ponteiro e transfere a responsabilidade pelo mesmo texto. Não aloca outro texto, não libera o existente e não volta a ler `yytext`. Depois da redução, o atributo de `identificador_variavel` será usado pela regra que o contém. `literal` faz o mesmo com cada categoria de literal.

Outro exemplo é a declaração local:

```bison
decl_local: VAR ID_LOCAL inicializacao_opcional ';' { free($2); } ;
```

As posições do lado direito são: 1 = VAR; 2 = ID_LOCAL; 3 = inicializacao_opcional; 4 = ';'. Portanto, `$2` acessa o nome declarado. A ação só é executada quando essa produção é reduzida, depois de reconhecer seus componentes.

Nesta etapa, a ação libera o nome porque já não precisa dele para reconhecer a declaração. Na etapa da tabela de símbolos, esse será um dos pontos a adaptar para registrar o nome antes de liberar ou transferir sua cópia. As ações de declaração de função também precisarão considerar o momento de entrada no escopo, antes do corpo. A organização atual não pretende antecipar toda essa implementação.

### 28.5. Quem libera cada texto

Cada cópia deve ter um responsável. Foram tratados os caminhos de redução normal, descarte por erro e leitura sem parser.

Nas reduções normais, as regras que terminam de usar o texto fazem `free`:

| Regra | Texto consumido |
| --- | --- |
| decl_global e decl_local | nome da variável, $2 |
| decl_funcao | nome da função, $2 |
| parametros | primeiro nome, $1, ou nome após vírgula, $3 |
| atribuicao | nome recebido de identificador_variavel, $1 |
| repeticao_for | nome do contador, $3 |
| expressao_primaria | texto do literal ou identificador, $1 |
| chamada_funcao | nome da função chamada, $1 |
| literal_caso | literal simples, $1; número após '-', $2 |

`literal` e `identificador_variavel` repassam o atributo sem liberá-lo, pois o próximo nível ainda o receberá. As expressões completas ainda não carregam valores calculados ou tipos; seus textos de base são consumidos nessa fronteira provisória.

Se houver um erro antes de concluir uma regra, a ação final dela pode não executar. Por isso existe também:

```bison
%destructor { free($$); } <text>
```

Essa declaração manda liberar o atributo quando o Bison descarta automaticamente um símbolo marcado com `<text>`, por exemplo ao limpar a pilha após um erro. Aqui, `$$` significa o atributo do símbolo descartado. O destrutor não substitui a liberação nas reduções normais; são caminhos distintos. Essa distinção segue a seção de [descarte de símbolos do manual do Bison](https://www.gnu.org/software/bison/manual/bison.html#Destructor-Decl).

O lexer também passou a começar cada ação com:

```c
#define YY_USER_ACTION \
    yylval.text = NULL; \
    yylloc.first_line = yylloc.last_line = yylineno;
```

Assim, um token sem atributo, como `';'`, não expõe por acidente o ponteiro do token anterior. Zerar `yylval.text` não libera a cópia anterior: ela já está sob responsabilidade do consumidor. O Bison tem seu próprio valor na pilha, e no modo tokens o main já consumiu o anterior. EOF e o caminho de erro léxico também deixam `yylval.text` em NULL. A linha de localização mantém o comportamento anterior, incluindo o ajuste para a linha de abertura da string. Não foram acrescentadas colunas.

### 28.6. O que mudou no main e no support.h

No modo normal, o main continua chamando `yyparse()`. O parser cuida dos atributos recebidos. No modo `--tokens`, não há análise sintática: quem chama `yylex()` é o próprio main, que agora também precisa liberar a cópia.

O corpo do laço passou a conter:

```c
printf("%d\t%s\t", yylloc.first_line, token_name(token));
print_lexeme(stdout, yylval.text ? yylval.text : yytext, yyleng);
putchar('\n');
free(yylval.text);
yylval.text = NULL;
```

O operador `?:` escolhe a cópia quando existe; caso contrário, imprime o lexema atual de `yytext`. A impressão continua antes da próxima leitura. `free(NULL)` é permitido em C, então a mesma chamada atende também aos tokens sem cópia. Em seguida, NULL indica que o main já terminou de usar aquele atributo.

O laço também para quando `memory_error` está ativo, e o final do main retorna 3 nesse caso. `support.h` passou a declarar `extern int memory_error`, permitindo que main e parser consultem a variável definida uma única vez no lexer. Os códigos existentes 0 = sucesso, 1 = erro léxico, 2 = erro sintático e 3 = erro operacional continuam valendo. Não foi introduzido código de erro semântico nesta etapa.

### 28.7. Ver os atributos no trace

O parser recebeu uma regra de impressão para os atributos:

```bison
%printer { print_lexeme(yyo, $$, (int) strlen($$)); } <text>
```

`%printer` define como apresentar um atributo na depuração; `yyo` é o fluxo de saída usado pelo trace. `$$` é o texto do símbolo apresentado. `strlen` mede esse texto C, e `print_lexeme` aplica a mesma formatação de diagnósticos usada no projeto. Essa ação só imprime; não altera nem libera o atributo.

Em um terminal Linux ou Ubuntu/WSL, na pasta do projeto:

```bash
make
./cplus codigosExemplos/sintaxeMinima.cplus
./cplus --tokens codigosExemplos/sintaxeMinima.cplus
CPLUS_TRACE=1 ./cplus codigosExemplos/sintaxeMinima.cplus
```

O trace passa a mostrar, por exemplo, `nome de funcao (...: "calcularSoma")`, além da categoria. Ele continua indo para stderr. As linhas podem exibir campos de coluna padrão do Bison; o projeto só preenche linhas, portanto esses campos não são uma medição de colunas da entrada.

### 28.8. Verificação desta etapa

Antes da alteração foram registrados código de saída, stdout e stderr dos 10 arquivos existentes, tanto no modo normal quanto em --tokens: 20 execuções. Depois da mudança, as 20 saídas foram idênticas. Isso inclui os dois exemplos, o teste válido de literais, os dois erros léxicos e os cinco erros sintáticos. Os exemplos antigos continuam sendo julgados apenas quanto ao léxico e à sintaxe.

A compilação com `make -B`, no Ubuntu/WSL, concluiu com as opções de avisos do projeto e `%expect 0`: nenhum aviso de compilação ou conflito de análise foi reportado.

Também foram feitas verificações temporárias, sem acrescentar um framework ou uma rotina permanente ao Makefile:

- As 20 execuções foram repetidas com AddressSanitizer e UndefinedBehaviorSanitizer.
- Um teste direto do scanner reteve o primeiro nome enquanto lia novos tokens e uma string de 50.000 caracteres. Conferiu cópias independentes de yytext, textos originais, categorias, linha da string, ausência de atributos em pontuação e NULL em EOF.
- Casos adicionais exercitaram trace, match com literais negativos, string/comentário sem fechamento, escape inválido e interrupção sintática com textos pendentes.
- Uma versão temporária simulou falha em malloc na cópia de um nome. Os modos normal e --tokens devolveram 3 com um único diagnóstico de memória, sem um falso segundo erro sintático.

Nenhum desses testes reportou vazamento, acesso inválido ou comportamento indefinido nos sanitizers. São evidências dos casos exercitados, não uma prova sobre todas as entradas possíveis. Os auxiliares estão em `tmp/atributos`, diretório já ignorado pelo Git e desnecessário para compilar ou entregar o projeto.

O script `tests/run_tests.sh` permanece ausente; por isso, `make test` ainda não é a forma de executar essas verificações. Sua restauração está na etapa de integração do plano. Nenhum PDF foi substituído nesta etapa: o diário registra o novo conteúdo para a atualização do material ao final.

### 28.9. Próximo passo

A etapa 2 está concluída. O próximo passo é usar esses nomes para montar a tabela de símbolos e controlar escopos, incluindo declaração, busca e duplicidade. Inferência de tipos, validação completa de chamadas e geração de quádruplas vêm nas etapas seguintes.

## 29. Prática IV: tabela de símbolos e escopos

Em 17/11/2026, após o pedido de prosseguir, foi concluída a etapa 3. Foram criados `src/symbols.h` e `src/symbols.c`, e o parser passou a executar verificações de nomes. A implementação preserva a sintaxe, as convenções léxicas e a precedência. A regra de inferência de tipos permanece como próximo passo.

Também foram feitos os ajustes mínimos para usar e testar essa etapa: ligação do novo módulo no Makefile, `--syntax`, código de saída 4, exemplos de escopos, restauração de `tests/run_tests.sh` e instruções atuais no README. Esses itens estavam na etapa 7 do plano; foram antecipados porque já precisamos distinguir reconhecimento sintático de verificação semântica. A integração com tipos e quádruplas continua pendente.

### 29.1. O que a tabela representa

O lexer já diferencia ID_LOCAL e ID_GLOBAL pela grafia. Isso não prova que um nome foi declarado. O programa `func iniciarPrograma() { return quantidade; }` tem tokens e estrutura válidos, mas usa uma variável que não existe.

A tabela registra as declarações encontradas durante a análise. Cada entrada é um `Symbol`, definido em `symbols.h`:

```c
typedef struct Symbol {
    int id;
    char *name;
    SymbolKind kind;
    int line;
    int scope_id;
    struct Symbol *next;
} Symbol;
```

| Campo | Significado |
| --- | --- |
| id | Número único da declaração nesta análise. Dois x de escopos diferentes recebem números diferentes. |
| name | Cópia do nome, pertencente à tabela. |
| kind | Categoria: global, local, parâmetro ou função. Ainda não é o tipo inteiro/string/etc. |
| line | Linha em que o nome foi declarado, usada no diagnóstico. |
| scope_id | Identificador do escopo em que a declaração foi feita. |
| next | Próxima entrada na lista de todos os símbolos. |

`SymbolKind` é um enum com `SYMBOL_GLOBAL`, `SYMBOL_LOCAL`, `SYMBOL_PARAMETER` e `SYMBOL_FUNCTION`. O header também declara as funções que parser e main usam, além de `semantic_error`. As diretivas `#ifndef`/`#define` impedem que o mesmo header seja declarado duas vezes durante uma compilação.

A tabela usa uma lista encadeada simples. Não há tabela hash, tamanho máximo fixo de nomes ou árvore de sintaxe. Isso torna o código mais direto para o tamanho dos programas desta prática. A busca percorre listas; não foi projetada como uma otimização para entradas enormes.

### 29.2. Escopo não é só profundidade de chaves

Em `symbols.c`, cada escopo é representado por:

```c
typedef struct Scope {
    int id;
    struct Scope *parent;
    struct Scope *next;
} Scope;
```

`id` é único durante a análise. `parent` aponta para o escopo externo. `next` liga todos os escopos alocados, para a limpeza final. Essas duas ligações têm finalidades diferentes: a busca segue `parent`, nunca a lista geral `next`.

Usar apenas a profundidade seria insuficiente: dois blocos irmãos podem estar na mesma profundidade, mas suas variáveis não devem ficar visíveis um para o outro. Cada abertura recebe um novo `id`.

As variáveis internas do módulo guardam:

- `current_scope`: escopo em que estamos analisando os comandos;
- `all_scopes` e `all_symbols`: listas das estruturas que precisam ser liberadas no final;
- `next_scope_id` e `next_symbol_id`: contadores para os identificadores únicos;
- `enabled`: se as verificações estão habilitadas neste modo;
- `semantic_error`: se foi diagnosticado erro semântico, informação compartilhada com main.

As variáveis `static` pertencem somente a este arquivo C. O projeto continua processando um arquivo por execução, assim como o scanner não reentrante que já existia.

### 29.3. Inicializar, entrar e sair de um escopo

`symbols_begin(1)` limpa qualquer estado anterior, zera o erro semântico, reinicia os contadores e cria o escopo global, de número 0. Com `symbols_begin(0)`, as verificações ficam desabilitadas e nenhuma tabela é montada; isso permite o modo `--syntax`.

`symbols_enter_scope(line)` faz os seguintes passos quando habilitada:

1. Reserva uma estrutura Scope com malloc.
2. Atribui o próximo identificador de escopo.
3. Faz `scope->parent = current_scope`: o escopo atual será o pai do novo.
4. Inclui o novo escopo em `all_scopes`, para liberá-lo depois.
5. Faz `current_scope = scope`, entrando nele.

Em caso de falta de memória, `out_of_memory(line)` registra `memory_error`, imprime uma mensagem e retorna falha. Não se tenta usar uma estrutura que não foi alocada. A linha recebida vem da localização Bison da função ou da chave que abriu o bloco.

Para sair, basta voltar ao pai:

```c
void symbols_leave_scope(void)
{
    if (current_scope) current_scope = current_scope->parent;
}
```

Isso muda a visibilidade, mas não apaga os dados. Os símbolos permanecem alocados até `symbols_clear()`, preparando o projeto para conservar suas identidades quando a tradução precisar delas. A análise estática percorre o corpo das funções e dos laços; ela não está executando essas funções nem repetindo os laços em tempo de execução.

### 29.4. Buscar nomes e detectar repetição

`find_in_scope(name, scope_id)` percorre a lista de símbolos e procura uma entrada com o mesmo escopo e o mesmo nome. `strcmp(...) == 0` indica que os textos são iguais. A comparação continua sensível a maiúsculas/minúsculas.

`symbols_find(name)` começa em `current_scope`. Se não encontrar o nome, tenta o pai; depois o pai do pai, até chegar ao global. A primeira declaração encontrada é a que vale naquele ponto. Se nenhuma estiver visível, retorna NULL.

`symbols_check_declaration(name, line)` procura somente no escopo atual. Uma declaração igual no escopo externo é permitida; no mesmo escopo, ela produz erro. A mensagem inclui a linha nova e a linha da declaração anterior.

`symbols_require(name, kind, line)` usa a busca pelos escopos visíveis e verifica a categoria esperada. Um parâmetro também pode ser usado onde se espera uma variável local: em leitura, atribuição ou como contador de for. Se o nome não existe, a mensagem informa que ele não foi declarado antes do uso. A categoria função é verificada nas chamadas, mas ainda não há verificação da quantidade ou dos tipos de argumentos.

Como as declarações são inseridas na ordem em que são analisadas, uma declaração posterior não aparece retroativamente na busca. Não há uma passagem que cadastre todos os nomes do arquivo antecipadamente.

### 29.5. Como uma declaração entra na tabela

`symbols_declare(name, kind, line)` primeiro verifica duplicidade. Depois aloca o Symbol e uma cópia do nome, preenche seus campos e coloca o símbolo no início da lista. A inserção é feita só depois de todas as alocações necessárias terem dado certo. Se a alocação do nome falhar, a estrutura Symbol recém-criada é liberada.

A tabela tem sua própria cópia, então o parser pode liberar o atributo recebido do lexer. Não há um ponteiro da tabela para um texto que o parser já destruiu. `strcpy` copia para um destino dimensionado com `strlen(name) + 1`, incluindo o terminador; não existe um buffer de tamanho fixo para nomes.

A declaração de variável foi separada em dois momentos no parser. Para locais:

```bison
inicio_decl_local:
    VAR ID_LOCAL {
        if (!symbols_check_declaration($2, @2.first_line)) { free($2); YYABORT; }
        $$ = $2;
        @$.first_line = @2.first_line;
    }
;
decl_local:
    inicio_decl_local inicializacao_opcional ';' {
        int ok = symbols_declare($1, SYMBOL_LOCAL, @1.first_line);
        free($1);
        if (!ok) YYABORT;
    }
;
```

Em `inicio_decl_local`, `$2` é o nome e `@2.first_line` é sua linha. A ação verifica repetição antes do inicializador, mas não insere o nome. `$$ = $2` repassa o texto ao não terminal auxiliar. A atribuição em `@$.first_line` conserva a linha do nome, mesmo que `var` esteja em outra linha.

Só ao concluir `decl_local`, depois do inicializador e do ponto e vírgula, ocorre a inserção. Nessa regra, `$1` é o texto repassado por `inicio_decl_local`. `ok` guarda o resultado da inserção; o atributo temporário é liberado tanto no sucesso quanto na falha.

`inicio_decl_global` e `decl_global` seguem o mesmo processo, usando `SYMBOL_GLOBAL`. Os novos não terminais são divisões internas da gramática para posicionar as ações; o aluno que escreve C+ continua usando exatamente `var nome = expressao;`.

Isso resolve dois casos diferentes:

```text
var x = x;            // Sem x anterior visível: erro de nome não declarado.
```

```text
var x = 10;
{
    var x = x;        // O inicializador encontra o x externo.
}                     // Ao sair, o x interno deixa de estar visível.
```

Nos dois trechos, pressupõe-se um corpo de função. A duplicidade é conferida antes de analisar o inicializador: `var x; var x = desconhecido;` aponta primeiro a repetição de x. Isso não acrescenta análise de inicialização em todos os caminhos: `var x; return x;` ainda passa na verificação de nomes.

### 29.6. Função e parâmetros compartilham o escopo do corpo

`inicio_funcao` reconhece `FUNC ID_FUNCAO`, declara a função no escopo global e abre o escopo dela. Isso acontece antes de analisar os parâmetros e o corpo. Como o nome da função já existe, uma chamada dela para si mesma é permitida.

`parametro` reconhece cada ID_LOCAL da lista e chama `symbols_declare(..., SYMBOL_PARAMETER, ...)`. A regra `parametros` apenas organiza um ou mais desses parâmetros, separados por vírgulas. Parâmetros repetidos são detectados pela mesma busca de duplicidade usada para variáveis.

O corpo externo da função ficou escrito diretamente na regra:

```bison
decl_funcao:
    inicio_funcao '(' parametros_opcionais ')' '{' comandos '}' { symbols_leave_scope(); }
;
```

As chaves desse corpo não abrem outro escopo: ele já foi aberto por `inicio_funcao`. Portanto, `func calcularValor(x) { var x; }` dá duplicidade. Se usássemos ali a regra `bloco`, que abre um novo escopo, a variável x acabaria sendo tratada como uma declaração interna permitida, contrariando nossa escolha de linguagem.

Blocos internos usam:

```bison
inicio_bloco: '{' { if (!symbols_enter_scope(@1.first_line)) YYABORT; } ;
bloco: inicio_bloco comandos '}' { symbols_leave_scope(); } ;
```

As construções if/else, while e for continuam usando `bloco` para seus corpos. Um bloco isolado dentro da função também passa por essas regras. Ao reconhecer a chave final, voltamos ao pai. As chaves de match organizam casos de expressão e não declaram variáveis; elas não abrem um escopo novo nessa implementação.

### 29.7. Onde cada uso de nome é verificado

`referencia_local` reconhece ID_LOCAL e chama `symbols_require` esperando local ou parâmetro. Se o nome existir, repassa o texto por `$$ = $1`. `identificador_variavel` aceita essa referência local ou verifica ID_GLOBAL esperando uma variável global.

Como `identificador_variavel` já aparece no lado esquerdo das atribuições e nas expressões primárias, ambos os caminhos ganham a verificação. Referências dentro de contas, argumentos, retornos, condições, guard e match passam pelo mesmo caminho das expressões, sem precisar duplicar uma busca para cada construção.

O contador do for passou a usar `referencia_local`, mantendo a sintaxe anterior. Assim, `for (i in 1..3)` exige que i já tenha sido declarado. O for não declara i implicitamente nem exige a palavra var no cabeçalho.

`nome_chamada` verifica ID_FUNCAO antes de reconhecer os argumentos. A regra de chamada usa esse nome e, ao terminar, libera seu atributo. Uma função posterior, ou inexistente, produz erro. As regras de parâmetros e retorno da assinatura serão acrescentadas na próxima etapa.

### 29.8. Acompanhamento de um exemplo no caderno

Considere este programa, sem outras declarações anteriores:

```text
func calcularValor(x) {
    var y = x;
    {
        var x = y;
    }
    return x;
}
```

Uma representação didática dos dados armazenados é:

| id do símbolo | nome | categoria | escopo |
| --- | --- | --- | --- |
| 1 | calcularValor | função | 0, global |
| 2 | x | parâmetro | 1, função |
| 3 | y | local | 1, função |
| 4 | x | local | 2, bloco interno |

O escopo 2 tem como pai o 1; o escopo 1 tem como pai o 0. Essa tabela ilustra as estruturas internas; o programa não ganhou um modo de impressão de símbolos.

A leitura do inicializador de y encontra o parâmetro x, símbolo 2. Ao declarar x no bloco interno, a busca por y sobe do escopo 2 ao 1. Depois que o x interno entra na tabela, uma referência a x naquele bloco encontra o símbolo 4. Após a chave de fechamento, `return x` encontra novamente o símbolo 2. O símbolo 4 continua armazenado, mas não pertence à cadeia de escopos visíveis.

Este exemplo demonstra resolução de nomes. O tipo do parâmetro ainda não está sendo inferido pelo código atual.

### 29.9. Interrupção e limpeza, incluindo YYABORT

As operações da tabela devolvem 1 para sucesso e 0 para falha. No primeiro erro semântico, a mensagem é impressa, `semantic_error` recebe 1 e a ação Bison chama `YYABORT`. Essa macro encerra `yyparse()` com falha sem chamar `yyerror()`; por isso não aparece um segundo diagnóstico classificando o mesmo problema como sintático. [Referência do Bison](https://www.gnu.org/software/bison/manual/html_node/Table-of-Symbols.html).

O retorno de `yyparse()` sozinho não distingue uma falha sintática de um aborto solicitado por ação semântica. É por isso que o main consulta `semantic_error` antes de interpretar a falha genérica do parser e retorna 4 nesse caso.

Há um cuidado adicional de memória: quando uma ação chama YYABORT, os símbolos do lado direito da própria regra em execução não recebem automaticamente o destrutor. Por isso, a ação libera seus textos antes de abortar. Os outros textos que ficaram na pilha ou no lookahead continuam cobertos por `%destructor`. Os auxiliares com atributo textual foram incluídos em `%type <text>`. [Referência sobre descarte de símbolos](https://www.gnu.org/software/bison/manual/bison.html#Destructor-Decl).

`symbols_clear()` libera cada nome e cada Symbol; depois libera cada Scope e zera os ponteiros internos. Ela percorre as listas gerais, então consegue limpar inclusive os escopos que estavam abertos quando houve erro. Não precisa simular todas as chaves de fechamento que faltaram na entrada. O indicador `semantic_error` é preservado nessa limpeza, para o main ainda poder decidir seu retorno.

Se o scanner já registrou erro léxico ou de memória, as operações semânticas habilitadas não acrescentam outro diagnóstico. Uma falha na tabela por falta de memória usa o mesmo código operacional 3 já existente. Não foi criada recuperação de vários erros: a análise para no primeiro problema detectado, que não precisa ser o primeiro problema de todas as etapas em ordem textual. Com o modo normal, um erro semântico pode impedir que um erro sintático posterior seja examinado.

### 29.10. O main e os modos de execução

O main reconhece `--syntax` junto das opções anteriores. No modo normal, chama `symbols_begin(1)` antes de `yyparse()`. Com `--syntax`, chama `symbols_begin(0)`: as ações continuam existindo na mesma gramática, mas as operações da tabela retornam sucesso sem registrar ou procurar nomes.

No modo `--tokens`, o main continua chamando o lexer diretamente; a tabela não é inicializada. Ao terminar a análise, o main fecha o arquivo, libera o scanner e chama `symbols_clear()`, tanto no sucesso quanto em erro após o início da análise.

| Modo | O que verifica agora |
| --- | --- |
| `./cplus arquivo.cplus` | Léxico, sintaxe, nomes e escopos |
| `./cplus --syntax arquivo.cplus` | Apenas léxico e sintaxe do TP1 |
| `./cplus --tokens arquivo.cplus` | Léxico, imprimindo os tokens |
| `CPLUS_TRACE=1 ./cplus ...` | Ativa o trace nos modos que chamam o parser |

Os códigos são: 0 para sucesso, 1 para erro léxico, 2 para sintático, 3 para operacional e 4 para semântico. O modo normal acrescenta a mensagem `Verificacao de nomes e escopos concluida.`; ela não promete análise de tipos ou tradução.

### 29.11. Makefile e testes proporcionais à etapa

O alvo `cplus` ganhou `src/symbols.c` e `src/symbols.h` nas dependências. O comando de compilação ganhou `src/symbols.c`, para que as funções chamadas pelo parser e pelo main sejam ligadas ao executável. `symbols.h` não é um arquivo compilado separadamente: entra por include e sua alteração também deve provocar nova compilação. As regras de geração do Flex/Bison permaneceram iguais.

Foi restaurado `tests/run_tests.sh`, o caminho que `make test` já chamava. É um script Bash com uma função `check`: recebe código esperado, trecho esperado da saída e argumentos do programa. Captura stdout/stderr, compara o resultado e contabiliza falhas. `output=$(...) || status=$?` permite testar rejeições esperadas sem encerrar o script. A comparação textual verifica nome e linha dos erros semânticos; não basta retornar 4 por qualquer motivo.

Os testes antigos de sintaxe usam `--syntax`, para não serem interrompidos antes por um erro de nome. Os novos exemplos inválidos são sintaticamente válidos: também são executados com `--syntax`, onde devem passar.

O arquivo `tests/semanticos/validos/escopos.cplus` reúne declaração global, parâmetro, leitura do nome externo em inicializador, ocultação, blocos irmãos, chamada recursiva, for, while, if/else, guard e match. Os dez exemplos negativos cobrem uso antes da declaração, local duplicada, parâmetro redeclarado no corpo, parâmetros repetidos, uso fora do bloco, função posterior, auto-inicialização global sem declaração anterior, contador não declarado, função repetida e global posterior.

Para executar no Linux ou no Ubuntu/WSL, na pasta do projeto:

```bash
make
make test
./cplus tests/semanticos/validos/escopos.cplus
./cplus tests/semanticos/invalidos/N01_uso_antes.cplus
./cplus --syntax tests/semanticos/invalidos/N01_uso_antes.cplus
```

O penúltimo comando rejeita o uso de quantidade e retorna 4; o último aceita a estrutura sintática do mesmo arquivo. No Windows, pode-se abrir `wsl -d Ubuntu` e entrar em `/mnt/c/Compartilhado/College_Current/Compiladores/Trabalho` antes desses comandos.

Resultados efetivamente verificados no Ubuntu/WSL:

- `make -B` gerou e compilou os analisadores sem avisos ou conflitos.
- `make test`: 39 verificações, zero falhas.
- Os 20 resultados de código/stdout/stderr registrados antes da etapa de atributos permaneceram iguais ao executar o TP1 pelos modos --syntax/--tokens.
- As mesmas 39 verificações passaram em uma compilação temporária com AddressSanitizer e UndefinedBehaviorSanitizer.
- Um teste direto da tabela confirmou que a busca escolhe o símbolo interno, volta ao externo ao sair, distingue blocos irmãos e conserva os dados de símbolos fora de visibilidade até a limpeza final.
- Casos temporários adicionais exercitaram escopos incompletos, erro léxico dentro de inicializador, primeiro diagnóstico de duplicidade, escopo de ramos/funções e trace. Falhas de alocação foram simuladas em oito pontos da tabela: todas retornaram 3 e passaram pela limpeza.

Não houve relatório de vazamento, acesso inválido ou comportamento indefinido nesses testes. Os auxiliares de instrumentação ficam em `tmp/simbolos`, ignorado pelo Git; `make test` usa somente os fontes e exemplos permanentes. A instrumentação não acrescentou dependências ao programa entregue.

### 29.12. Limite alcançado e próximo passo

A tabela já distingue variáveis globais, locais, parâmetros e funções, com identidades próprias e controle de visibilidade. O lexer não precisou de alteração nesta etapa. O programa continua reconhecendo os mesmos formatos de C+; o modo normal agora rejeita os erros de nomes definidos nas regras semânticas.

Ainda não são verificadas compatibilidade de tipos, condições booleanas, quantidade/tipos dos argumentos, tipos de retorno ou limites/passo inteiros. Uma chamada com quantidade errada de argumentos ainda passa se todos os nomes existirem. Os exemplos históricos que misturam strings e números também continuam passando na verificação de nomes; isso mudará na etapa de tipos, mantendo --syntax para seu propósito original.

O próximo passo é associar informações de tipo aos símbolos e às expressões, montar assinaturas de funções e relacionar parâmetros, argumentos e retornos. A geração de quádruplas virá depois. O diário está atualizado para a futura consolidação em PDF; os PDFs anteriores permanecem como registros das etapas anteriores.

## 30. Prática IV: inferência de tipos e assinaturas

Foi implementada a etapa 4 após a autorização para continuar sem confirmação entre etapas. `types.h` e `types.c` guardam as possibilidades de tipo e relacionam as informações encontradas no programa. Não há anotações novas na sintaxe.

Cada Type tem uma máscara de possibilidades: inteiro, decimal, booleano, string, null e, somente para retorno de função, void. Os valores 1, 2, 4, 8, 16 e 32 permitem representar conjuntos usando bits. T_NUMBER é inteiro ou decimal; T_VALUE são os cinco tipos de valor; T_ANY inclui void. Isso é uma representação interna em C, não uma nova construção da linguagem.

`type_new` cria um tipo e o guarda numa lista para limpeza. `type_allow` intersecta as possibilidades com uma exigência: uma condição exige booleano, por exemplo. Interseção vazia é incompatibilidade. `type_equal` relaciona dois tipos que precisam ser iguais, como variável e inicializador, ou parâmetro e argumento. Os tipos relacionados compartilham um representante por meio de `parent`; `root` encontra esse representante e encurta o caminho para consultas futuras. Assim uma informação posterior alcança todos os tipos relacionados, em vez de apenas copiar o estado atual de um deles.

Exemplo: em `func calcularSoma(a,b){return a+b;}`, a e b ficam ligados ao retorno e restritos a numéricos. Ainda podem ser inteiros ou decimais. Uma chamada posterior `calcularSoma(1,2)` restringe o mesmo conjunto a inteiro. Uma segunda chamada com decimais passa a ser incompatível: há uma assinatura única, sem polimorfismo ou conversão implícita.

`type_binary` aplica as regras dos operadores: aritmética exige numéricos iguais; resto exige inteiros; relações numéricas produzem booleano; igualdade exige valores do mesmo tipo; conectivos exigem booleanos. `type_unary` exige booleano para ! e numérico para menos unário. Os resultados ainda são informações de tipo, não cálculos executados pelo compilador.

Cada Symbol ganhou seu Type. Funções também guardam a lista ordenada de parâmetros, a quantidade e um indicador de existência de return. `symbols_parameter` liga o parâmetro à função atual. `symbols_call` compara quantidade e relaciona cada argumento ao parâmetro correspondente. `symbols_return` relaciona cada retorno à assinatura. Ao fechar uma função sem return, `symbols_end_function` restringe seu retorno a void. Usar uma chamada void como comando é permitido; usá-la como valor contraria T_VALUE.

`TypeList` guarda os tipos dos argumentos na ordem escrita, incluindo chamadas aninhadas. `CaseTypes` carrega dois tipos para match: o dos padrões e o dos resultados. Todos os padrões devem concordar com o seletor; todos os resultados, incluindo default, devem concordar entre si.

O parser ganhou atributos de tipo, símbolo, lista de argumentos e par de tipos de match. Os identificadores são resolvidos para Symbol antes de usar seu tipo. Os literais criam tipos conhecidos e liberam os lexemas. Declarações sem inicializador preservam um tipo ainda desconhecido; referências e operações marcam que ele precisará ser determinado.

`types_finish`, chamada depois de yyparse ter sucesso, rejeita tipos necessários com mais de uma possibilidade. Assinaturas precisam ficar determinadas, inclusive parâmetros sem uso. Variável nunca usada e sem inicializador pode continuar desconhecida. Não foi acrescentada análise de inicialização em todos os caminhos nem exigência de retorno em todos os ramos.

Com --syntax, `types_begin(0)` desliga a criação e as restrições de tipos. As estruturas de tipos e listas possuem limpeza central em `types_clear`, inclusive após erro. Os textos de tokens continuam seguindo a propriedade de memória explicada nas etapas anteriores.

Verificação da etapa: Bison sem conflitos; 54 verificações no script permanente; 24 casos adicionais executados nos modos normal e --syntax, todos com resultados esperados. A suíte permanente também passou com AddressSanitizer e UndefinedBehaviorSanitizer. Os exemplos históricos que misturam strings e números agora falham no modo normal e continuam válidos em --syntax. Ainda falta a tradução em quádruplas, incluindo a verificação/tradução de step zero.

## 31. Prática IV: expressões e quádruplas em memória

As etapas 5 e 6 acrescentaram `ir.h` e `ir.c`. O tipo Quad contém op, arg1, arg2 e result, além de uma referência de tipo para apresentação tipada e um ponteiro next para a próxima instrução. A operação é uma string constante como "+" ou "call", em vez do char isolado sugerido no enunciado, pois os nomes de algumas operações têm vários caracteres.

Code guarda head e tail de uma sequência de quádruplas. `ir_join(a,b)` liga a última instrução de a à primeira de b e retorna a sequência combinada. Os fragmentos são consumidos nessa composição; não devem ser anexados duas vezes nem formar ciclos. Expr guarda Type, o operando place onde está o resultado, seu Code e duas marcações: variable indica leitura de variável ainda não preservada; zero identifica o literal inteiro zero, inclusive sob menos unário.

As ações da gramática agora retornam Expr para expressões e Code para comandos. A precedência continua determinada pelos mesmos níveis da gramática. `2 + 3 * 4` cria primeiro a multiplicação e depois a soma. A ação do comando de expressão devolve seu código; a de return acrescenta a instrução de retorno. `comandos` concatena os comandos na ordem escrita.

`quad` aloca e preenche uma instrução real. A macro EMIT apenas facilita anexar essa instrução a um Code; não imprime nada. `temp` e `mark` geram nomes _t1 e _L1 com contadores independentes. Como esses nomes não são identificadores válidos escritos pelo usuário, não colidem com variáveis C+. A ordem numérica reflete a construção dos fragmentos, e não precisa coincidir com a ordem final de apresentação.

`place(symbol)` produz um nome como x@3. O número vem da identidade da declaração, e distingue dois x de escopos diferentes. `copy` conserva o texto dos literais; ele não aponta para yytext nem para um token que já foi liberado. `number` formata contadores e quantidades com um buffer dimensionado para os inteiros usados pelo programa.

`reserve` administra a memória temporária da tradução. Cada alocação entra numa lista Storage, e `ir_clear` libera a lista inteira ao terminar, inclusive após erro. O membro max_align_t garante alinhamento para guardar as diferentes estruturas C depois do cabeçalho da alocação. Isso evita espalhar destrutores para cada fragmento intermediário no parser. Não é uma árvore de sintaxe: são instruções já traduzidas e listas auxiliares de argumentos/casos.

`ir_literal` cria uma expressão com tipo conhecido e texto do literal, sem instruções de cálculo. `ir_variable` referencia o símbolo e marca seu tipo como necessário. `ir_unary` acrescenta neg ou !. `ir_binary` verifica tipos e compõe os códigos dos operandos antes da operação; o tratamento de && e || usa desvios, descrito no capítulo seguinte. `ir_assign` verifica o tipo e copia o resultado da expressão para o símbolo. Uma declaração sem inicializador não inventa valor nem emite uma atribuição.

Um cuidado necessário é preservar o valor lido antes de uma chamada com efeitos. Em `TOTAL + incrementarValor()`, a leitura de TOTAL deve ocorrer antes da chamada. `freeze` acrescenta uma cópia para um temporário quando o operando é uma variável. Literais e resultados temporários já são estáveis. O código da cópia é colocado antes do código do próximo operando. O mesmo cuidado é usado nos argumentos e nos limites do for.

`ir_global` acumula as inicializações globais; `ir_function` acumula regiões de função separadas. Somente depois de yyparse e types_finish terem sucesso, o main chama `ir_print`. Essa função monta a sequência com as marcações de globais, percorre as quádruplas armazenadas e as exibe. Nenhum programa rejeitado publica uma tradução parcial como resultado válido.

## 32. Prática IV: controle de fluxo e convenção da IR

Os campos ausentes são apresentados como _. Os nomes qualificados dos símbolos mantêm sua identidade de escopo. A saída é uma representação de código intermediário; o projeto não a executa.

| Operação | arg1 | arg2 | result |
| --- | --- | --- | --- |
| = | origem | _ | destino |
| +, -, *, %, /int, /decimal | esquerdo | direito | temporário |
| neg, ! | operando | _ | temporário |
| <, <=, >, >=, ==, != | esquerdo | direito | booleano temporário |
| ==str, !=str | string esquerda | string direita | booleano temporário |
| label | _ | _ | nome do rótulo |
| goto | _ | _ | destino |
| ifFalse, ifTrue | booleano | _ | destino |
| param | valor já avaliado | _ | _ |
| call | função | quantidade de argumentos | temporário ou _ para void |
| recv | índice do parâmetro, a partir de 0 | tipo | símbolo do parâmetro |
| return | valor, ou _ para void | _ | _ |
| func | função | quantidade de parâmetros | tipo de retorno |
| endfunc | função | _ | _ |
| globals, endglobals | _ | _ | _ |
| fail | motivo da falha | _ | _ |

Internamente, a referência Type da instrução permite resolver detalhes após a inferência. A apresentação de func e recv inclui tipos resolvidos. A divisão é mostrada como /int ou /decimal; a comparação de strings, como ==str ou !=str. As demais operações usam os tipos verificados dos operandos. Inteiros são decimais, mesmo quando escritos com zeros à esquerda. /int trunca em direção a zero; o resto segue essa divisão. Não foi acrescentada análise geral de estouro ou divisão por zero.

Strings preservam aspas, UTF-8 e escapes na representação textual. Um consumidor dessa IR deve decodificar os escapes permitidos (barra, aspas, n, t, r) e comparar conteúdos, não endereços nem grafias cruas. A operação ==str expressa essa comparação. O compilador não precisa executar a comparação para emiti-la.

### 32.1. If e while

`ir_if` avalia a condição, emite ifFalse para o ramo alternativo, concatena o ramo verdadeiro, pula ao fim, concatena o alternativo e marca o fim. Um if sem else usa um fragmento alternativo vazio. A forma uniforme pode manter um desvio ou rótulo desnecessário; não há otimização nesta prática.

`ir_while` coloca o rótulo de início antes do código da condição. Depois emite a saída falsa, o corpo e o salto ao início. Assim a condição é recalculada a cada iteração. Colocar seu código antes do rótulo produziria uma tradução incorreta; o teste de referência compara exatamente essa ordem.

### 32.2. Curto-circuito

Para &&, `ir_binary` copia o valor esquerdo para o resultado e emite ifFalse para o fim. Só no caminho restante executa o código direito e atualiza o resultado. Para ||, usa ifTrue. Os dois lados continuam sendo verificados estaticamente. Uma chamada no lado direito aparece depois do desvio, portanto não é executada no caminho que já decidiu o resultado.

### 32.3. Chamadas e retornos

Arguments liga as expressões dos argumentos na ordem escrita. `ir_argument` verifica que o argumento tem valor e preserva variáveis com freeze. `ir_call` verifica a assinatura usando a lista de tipos, concatena a avaliação de todos os argumentos, emite os param da chamada e só então o call. As chamadas internas ficam completas antes de emitir os param da chamada externa.

No exemplo `calcularSoma(TOTAL, calcularSoma(incrementarValor(), TOTAL))`, o primeiro TOTAL é copiado antes de incrementarValor. Os dois param internos aparecem antes do call interno; os dois externos, depois dele. Esse caso tem arquivo de referência permanente.

Cada região func é uma definição que deve ser carregada separadamente da execução das inicializações globais. recv vincula os valores passados aos parâmetros da ativação corrente. Um consumidor da IR deve manter temporários e locais por ativação para permitir recursão, mesmo que os nomes impressos sejam estáticos.

`ir_return` verifica o tipo e emite return depois da avaliação do valor. `ir_function` acrescenta return sem valor quando a função é void. Quando existem retornos com valor, o fim do corpo recebe `fail retorno_ausente`: caso um caminho alcance esse ponto, não há retorno numérico inventado. Não é uma análise estática que prova retorno em todos os caminhos. Esse fail pode ficar inalcançável depois de um return incondicional; não removemos código morto.

### 32.4. Guard

`ir_guard` avalia a condição e emite ifTrue para continuar. No caminho falso, avalia a expressão de retorno e emite return. O código dessa expressão não fica no caminho verdadeiro. O retorno é relacionado à assinatura da função como qualquer outro return.

### 32.5. For, intervalo e step

`ir_for` exige contador, início, fim e passo inteiros. O contador já deve estar declarado; parâmetro também pode ser usado. Sem step, cria o literal 1. O literal zero, inclusive -0, causa erro semântico. Expressões calculadas que resultem em zero não são avaliadas pelo compilador: a IR contém uma guarda que leva a `fail step_zero`.

Início, fim e passo são avaliados uma vez, da esquerda para a direita, e variáveis são preservadas em temporários antes de inicializar o contador. O teste escolhe <= quando o passo é positivo e >= quando é negativo. Se a condição falhar, sai; caso contrário executa o corpo, soma o passo ao contador e volta ao teste. Os limites são inclusivos. A direção incompatível com os limites produz zero iterações.

O corpo pode modificar o contador, mas não modifica retroativamente os valores de limite e passo já preservados. Não há nova declaração implícita no cabeçalho do for.

### 32.6. Match

MatchCase guarda as expressões do padrão e do resultado de cada caso. `ir_cases` conserva a ordem escrita. `ir_match` verifica os tipos, preserva o seletor uma vez e cria um temporário comum para o resultado. Para cada caso, compara o padrão, pula ao próximo se for falso, executa apenas o resultado selecionado, copia para o temporário comum e salta ao fim. Depois dos casos vem default.

Casos repetidos são permitidos: o primeiro correspondente vence. Os códigos dos resultados ficam dentro dos seus ramos; não são avaliados todos antecipadamente. O antigo CaseTypes da etapa 4 foi substituído por MatchCase, que conserva tanto tipos quanto fragmentos de código.

## 33. Prática IV: testes finais e limites

A compilação final foi executada com GCC/Flex/Bison no Ubuntu/WSL e as opções de avisos do projeto, sem conflitos ou avisos. `make test` passou com 60 verificações. O mesmo conjunto passou com AddressSanitizer e UndefinedBehaviorSanitizer, sem relatórios de vazamento, acesso inválido ou comportamento indefinido nos casos exercitados.

Além dos códigos de saída e diagnósticos, quatro referências de quádruplas em tests/ir conferem precedência, while, chamadas aninhadas e fluxo com curto-circuito/guard/match. O script continua sendo Bash simples e compara o texto das instruções com arquivos .expected. Não depende de Python nem de sanitizers para a entrega normal.

Verificações temporárias adicionais conferiram os dois conectivos, os alvos dos desvios, limites do for preservados, chamada void sem temporário de resultado, divisão inteira/decimal, igualdade de strings e ausência de stdout em erros de tipos. Também foram executados 24 casos adicionais de tipos nos modos normal e --syntax. Os 20 resultados anteriores do TP1 (código, stdout e stderr) continuaram idênticos usando --syntax/--tokens.

Esses testes verificam estrutura e referências da tradução; não constituem execução da IR por uma máquina virtual. O projeto não ganhou interpretador, AST, otimizador, análise de inicialização em todos os caminhos, conversões implícitas, inferência polimórfica, funções antecipadas ou prova de retorno total. A prática foi concluída no escopo combinado; requisitos futuros do TP2 não foram presumidos.

## 34. Prática IV: execução, entrega e material de estudo

No Windows, abrir `wsl -d Ubuntu` e entrar em `/mnt/c/Compartilhado/College_Current/Compiladores/Trabalho`. No Linux, entrar na pasta em que o projeto estiver salvo. Dentro desse terminal:

```bash
make
make test
./cplus tests/tipos/validos/inferencia.cplus
./cplus tests/semanticos/validos/escopos.cplus
./cplus --syntax codigosExemplos/versaoCompleta.cplus
./cplus --tokens codigosExemplos/sintaxeMinima.cplus
CPLUS_TRACE=1 ./cplus tests/ir/precedencia.cplus
./cplus --help
```

Dependências: compilador C11, Flex, Bison, GNU Make 4.3 ou superior, Bash e utilitários usuais do terminal como sed/cat. O executável construído no WSL é Linux, e deve ser rodado nesse ambiente. Nenhuma instalação nativa Windows foi usada como validação. Os códigos de saída permanecem 0 = sucesso, 1 = léxico, 2 = sintático, 3 = operacional, 4 = semântico.

O modo normal valida e mostra quádruplas somente para programas aceitos. --syntax preserva a análise do TP1, e --tokens lista os tokens. CPLUS_TRACE=1 ativa a depuração Bison nos modos que usam o parser. Para salvar a saída normal, pode-se usar `./cplus arquivo.cplus > saida.txt`; ela contém as quádruplas e as mensagens finais de sucesso.

Como conjunto técnico mínimo reproduzível, entregar os arquivos de src/ (lexer.l, parser.y, main.c, support.h, symbols.c/.h, types.c/.h e ir.c/.h), o Makefile, README.md e os exemplos/testes necessários para demonstrar a análise e a IR, incluindo tests/run_tests.sh e os .expected. Levar também as regras semânticas e a convenção de IR documentada neste diário. A forma de empacotamento ou envio depende da orientação da disciplina; não foi inventada uma regra de submissão.

build/, cplus, cplus.exe e tmp/ são artefatos gerados ou auxiliares de verificação, não substituem os fontes. Os PDFs antigos preservam o TP1; o novo PDF consolida o diário e inclui um apêndice com os fontes atuais para estudo. Os trechos históricos deste diário descrevem versões anteriores e estão identificados como tal; os capítulos 30 a 34 descrevem a conclusão da prática.

Roteiro de apresentação: primeiro explicar token e atributo; depois o escopo e a tabela de símbolos; em seguida as relações de tipo; por último mostrar como uma expressão carrega seu resultado e seu fragmento de quádruplas. Demonstrar `2+3*4`, um erro de nomes, um erro de tipos e a posição do rótulo de um while. Usar os exemplos de chamadas aninhadas e match para explicar por que não se imprime IR diretamente durante cada redução.

<!-- FONTES_AUTORAIS:INICIO -->

## Apêndice A. Fontes autorais do TP1 (registro histórico)

Este apêndice preserva a versão registrada durante o TP1, inclusive nomes de pastas e um script de testes que podem diferir do estado atual. Não inclui código gerado automaticamente pelo Flex/Bison. As alterações posteriores da Prática IV estão explicadas a partir do capítulo 28; os fontes atuais ficam em `src/`. Este registro histórico não deve ser copiado sobre esses fontes.

### src/support.h

```c
#ifndef CPLUS_SUPPORT_H
#define CPLUS_SUPPORT_H

#include <stdio.h>

/* Interface do scanner não reentrante: um arquivo por processo. */
extern FILE *yyin;
extern char *yytext;
extern int yyleng;
extern int yylineno;
extern int lexical_error;

int yylex(void);
int yylex_destroy(void);
void yyerror(const char *message);
void print_lexeme(FILE *stream, const char *text, int length);
const char *token_name(int token);

#endif
```

### src/lexer.l

```text
%option noyywrap nodefault yylineno nounput noinput never-interactive
%x STR COMMENT

%{
#include "parser.tab.h"
#include "support.h"

int lexical_error = 0;
static int opening_line = 1;
static int fail_lexically(const char *message, int line);

#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno;
%}

DIGIT       [0-9]
VERB        (aplicar|arredondar|atualizar|avaliar|buscar|calcular|configurar|converter|criar|definir|dividir|emitir|exibir|executar|filtrar|formatar|gerar|incrementar|iniciar|ler|limpar|multiplicar|normalizar|obter|processar|registrar|remover|salvar|selecionar|somar|validar|verificar)
FUNCTION    {VERB}[A-Z][a-zA-Z0-9_]*
GLOBAL      [A-Z][A-Z0-9_]*
LOCAL       [a-z][a-z0-9_]*
WORD        [A-Za-z0-9_]+

%%

[ \t\r\n]+                { /* Separadores: não geram tokens. */ }
"//"[^\r\n]*              { /* Comentário até a próxima linha ou EOF. */ }
"/*"                      { opening_line = yylineno; BEGIN(COMMENT); }
<COMMENT>"*/"             { BEGIN(INITIAL); }
<COMMENT>[^*\n]+          { /* Conteúdo descartado. */ }
<COMMENT>"*"              { /* Asterisco que não fecha comentário. */ }
<COMMENT>\n               { /* yylineno já foi incrementado. */ }
<COMMENT><<EOF>>          { return fail_lexically("comentario nao fechado", opening_line); }

\"                        { opening_line = yylineno; BEGIN(STR); yymore(); }
<STR>[^"\\\r\n]+          { yymore(); }
<STR>\\[\\"ntr]           { yymore(); }
<STR>\"                   {
                              BEGIN(INITIAL);
                              yylloc.first_line = opening_line;
                              return STRING_LITERAL;
                          }
<STR>\\[^\\"ntr\r\n]     { return fail_lexically("escape invalido na string", opening_line); }
<STR>\\                   { return fail_lexically("escape incompleto na string", opening_line); }
<STR>[\r\n]               { return fail_lexically("quebra de linha literal na string", opening_line); }
<STR><<EOF>>              { return fail_lexically("string nao fechada", opening_line); }

"var"                     { return VAR; }
"func"                    { return FUNC; }
"if"                      { return IF; }
"else"                    { return ELSE; }
"while"                   { return WHILE; }
"for"                     { return FOR; }
"in"                      { return IN; }
"step"                    { return STEP; }
"guard"                   { return GUARD; }
"return"                  { return RETURN; }
"match"                   { return MATCH; }
"default"                 { return DEFAULT; }
"true"                    { return TRUE; }
"false"                   { return FALSE; }
"null"                    { return NULL_LIT; }
"break"|"continue"|"defer" { return fail_lexically("palavra reservada para recurso nao suportado", yylineno); }

{DIGIT}+\.{DIGIT}+        { return FLOAT_LITERAL; }
{DIGIT}+                  { return INT_LITERAL; }
{FUNCTION}                { return ID_FUNCAO; }
{GLOBAL}                  { return ID_GLOBAL; }
{LOCAL}                   { return ID_LOCAL; }
{WORD}                    { return fail_lexically("identificador ou numero malformado", yylineno); }

"++"|"--"|"|>"            { return fail_lexically("operador nao suportado", yylineno); }
"=="                      { return EQ; }
"!="                      { return NE; }
"<="                      { return LE; }
">="                      { return GE; }
"&&"                      { return AND; }
"||"                      { return OR; }
"=>"                      { return ARROW; }
".."                      { return RANGE; }
[=+*/%<>!(){};,\-]        { return (unsigned char) yytext[0]; }

.                         { return fail_lexically("caractere inesperado", yylineno); }
<<EOF>>                   { yylloc.first_line = yylloc.last_line = yylineno; return 0; }

%%

static int fail_lexically(const char *message, int line)
{
    lexical_error = 1;
    yylloc.first_line = line;
    fprintf(stderr, "Erro lexico na linha %d: %s; proximo de ", line, message);
    print_lexeme(stderr, yytext, yyleng);
    fputs(".\n", stderr);
    return INVALID;
}
```

### src/parser.y

```text
%{
#include "support.h"
%}

%define parse.error detailed
%define parse.lac full
%define parse.trace
%locations
%expect 0

%token VAR "var" FUNC "func" IF "if" ELSE "else"
%token WHILE "while" FOR "for" IN "in" STEP "step"
%token GUARD "guard" RETURN "return" MATCH "match" DEFAULT "default"
%token TRUE "true" FALSE "false" NULL_LIT "null"
%token ID_GLOBAL "identificador global" ID_LOCAL "identificador local"
%token ID_FUNCAO "nome de funcao"
%token INT_LITERAL "inteiro" FLOAT_LITERAL "decimal" STRING_LITERAL "string"
%token EQ "==" NE "!=" LE "<=" GE ">=" AND "&&" OR "||"
%token ARROW "=>" RANGE ".." INVALID "token lexico invalido"

%start programa

%%

/* Uma lista não vazia rejeita arquivos vazios. O Bison exige EOF ao aceitar. */
programa: itens_topo ;
itens_topo: item_topo | itens_topo item_topo ;
item_topo: decl_global | decl_funcao ;

decl_global: VAR ID_GLOBAL inicializacao_opcional ';' ;
inicializacao_opcional: %empty | '=' expressao ;
decl_funcao: FUNC ID_FUNCAO '(' parametros_opcionais ')' bloco ;
parametros_opcionais: %empty | parametros ;
parametros: ID_LOCAL | parametros ',' ID_LOCAL ;

/* Só blocos dentro de funções alcançam comandos; funções não são comandos. */
bloco: '{' comandos '}' ;
comandos: %empty | comandos comando ;
comando:
    decl_local
  | atribuicao
  | expressao ';'
  | RETURN expressao ';'
  | condicional
  | repeticao_while
  | repeticao_for
  | guarda
  | bloco
;
decl_local: VAR ID_LOCAL inicializacao_opcional ';' ;
atribuicao: identificador_variavel '=' expressao ';' ;
identificador_variavel: ID_LOCAL | ID_GLOBAL ;

/* Chaves obrigatórias eliminam o problema do dangling else. */
condicional: IF '(' expressao ')' bloco alternativa_opcional ;
alternativa_opcional: %empty | ELSE bloco ;
repeticao_while: WHILE '(' expressao ')' bloco ;
repeticao_for: FOR '(' ID_LOCAL IN expressao RANGE expressao passo_opcional ')' bloco ;
passo_opcional: %empty | STEP expressao ;
guarda: GUARD '(' expressao ')' ELSE RETURN expressao ';' ;

/* Cada nível só usa operandos de maior precedência; recursão à esquerda
   agrupa os operadores binários à esquerda. Não há avaliação. */
expressao: expressao_ou ;
expressao_ou: expressao_e | expressao_ou OR expressao_e ;
expressao_e: expressao_igualdade | expressao_e AND expressao_igualdade ;
expressao_igualdade:
    expressao_relacional
  | expressao_igualdade EQ expressao_relacional
  | expressao_igualdade NE expressao_relacional
;
expressao_relacional:
    expressao_aditiva
  | expressao_relacional '<' expressao_aditiva
  | expressao_relacional LE expressao_aditiva
  | expressao_relacional '>' expressao_aditiva
  | expressao_relacional GE expressao_aditiva
;
expressao_aditiva:
    expressao_multiplicativa
  | expressao_aditiva '+' expressao_multiplicativa
  | expressao_aditiva '-' expressao_multiplicativa
;
expressao_multiplicativa:
    expressao_unaria
  | expressao_multiplicativa '*' expressao_unaria
  | expressao_multiplicativa '/' expressao_unaria
  | expressao_multiplicativa '%' expressao_unaria
;
expressao_unaria:
    expressao_primaria
  | '!' expressao_unaria
  | '-' expressao_unaria
;
expressao_primaria:
    literal
  | identificador_variavel
  | chamada_funcao
  | '(' expressao ')'
  | expressao_match
;
chamada_funcao: ID_FUNCAO '(' argumentos_opcionais ')' ;
argumentos_opcionais: %empty | argumentos ;
argumentos: expressao | argumentos ',' expressao ;

/* Pelo menos um caso literal e exatamente um default ao final. */
expressao_match:
    MATCH '(' expressao ')' '{' casos_match ',' DEFAULT ARROW expressao virgula_opcional '}'
;
casos_match: caso_match | casos_match ',' caso_match ;
caso_match: literal_caso ARROW expressao ;
literal_caso: literal | '-' INT_LITERAL | '-' FLOAT_LITERAL ;
virgula_opcional: %empty | ',' ;
literal: INT_LITERAL | FLOAT_LITERAL | STRING_LITERAL | TRUE | FALSE | NULL_LIT ;

%%

void yyerror(const char *message)
{
    if (lexical_error) return; /* Preservar o diagnóstico específico do lexer. */
    fprintf(stderr, "Erro sintatico na linha %d, proximo de ", yylloc.first_line);
    print_lexeme(stderr, yytext, yyleng);
    fprintf(stderr, ": %s.\n", message);
}
```

### src/main.c

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "parser.tab.h"
#include "support.h"

/* Escapar controles mantém cada diagnóstico/token em uma única linha. */
void print_lexeme(FILE *stream, const char *text, int length)
{
    if (!text || length == 0) {
        fputs("<EOF>", stream);
        return;
    }
    fputc('"', stream);
    for (int i = 0; i < length; ++i) {
        unsigned char ch = (unsigned char) text[i];
        switch (ch) {
            case '\n': fputs("\\n", stream); break;
            case '\r': fputs("\\r", stream); break;
            case '\t': fputs("\\t", stream); break;
            case '\\': fputs("\\\\", stream); break;
            case '"': fputs("\\\"", stream); break;
            default:
                if (ch < 32 || ch == 127) fprintf(stream, "\\x%02X", ch);
                else fputc(ch, stream);
        }
    }
    fputc('"', stream);
}

const char *token_name(int token)
{
    switch (token) {
#define TOKEN_NAME(t) case t: return #t
        TOKEN_NAME(VAR); TOKEN_NAME(FUNC); TOKEN_NAME(IF); TOKEN_NAME(ELSE);
        TOKEN_NAME(WHILE); TOKEN_NAME(FOR); TOKEN_NAME(IN); TOKEN_NAME(STEP);
        TOKEN_NAME(GUARD); TOKEN_NAME(RETURN); TOKEN_NAME(MATCH); TOKEN_NAME(DEFAULT);
        TOKEN_NAME(TRUE); TOKEN_NAME(FALSE); TOKEN_NAME(NULL_LIT);
        TOKEN_NAME(ID_GLOBAL); TOKEN_NAME(ID_LOCAL); TOKEN_NAME(ID_FUNCAO);
        TOKEN_NAME(INT_LITERAL); TOKEN_NAME(FLOAT_LITERAL); TOKEN_NAME(STRING_LITERAL);
        TOKEN_NAME(EQ); TOKEN_NAME(NE); TOKEN_NAME(LE); TOKEN_NAME(GE);
        TOKEN_NAME(AND); TOKEN_NAME(OR); TOKEN_NAME(ARROW); TOKEN_NAME(RANGE);
#undef TOKEN_NAME
        case '=': return "ASSIGN";
        case '+': return "PLUS";
        case '-': return "MINUS";
        case '*': return "STAR";
        case '/': return "SLASH";
        case '%': return "MOD";
        case '<': return "LT";
        case '>': return "GT";
        case '!': return "NOT";
        case '(': return "LPAREN";
        case ')': return "RPAREN";
        case '{': return "LBRACE";
        case '}': return "RBRACE";
        case ',': return "COMMA";
        case ';': return "SEMICOLON";
        default: return "INVALID";
    }
}

static void usage(FILE *stream)
{
    fputs("Uso: cplus arquivo.cplus\n"
          "     cplus --tokens arquivo.cplus\n"
          "     cplus --help\n", stream);
}

int main(int argc, char **argv)
{
    int tokens_only = 0;
    const char *path;
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        usage(stdout);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--tokens") == 0) {
        tokens_only = 1;
        path = argv[2];
    } else if (argc == 2 && argv[1][0] != '-') {
        path = argv[1];
    } else {
        usage(stderr);
        return 3;
    }

    struct stat info;
    if (stat(path, &info) != 0) {
        fprintf(stderr, "Erro de arquivo: %s: ", path);
        perror(NULL);
        return 3;
    }
    if (!S_ISREG(info.st_mode)) {
        fprintf(stderr, "Erro de arquivo: '%s' nao e um arquivo regular.\n", path);
        return 3;
    }
    yyin = fopen(path, "rb");
    if (!yyin) {
        fprintf(stderr, "Erro de arquivo: %s: ", path);
        perror(NULL);
        return 3;
    }

    int result = 0;
    if (tokens_only) {
        int token;
        while ((token = yylex()) != 0 && !lexical_error) {
            printf("%d\t%s\t", yylloc.first_line, token_name(token));
            print_lexeme(stdout, yytext, yyleng);
            putchar('\n');
        }
    } else {
        const char *trace = getenv("CPLUS_TRACE");
        yydebug = trace && strcmp(trace, "1") == 0;
        result = yyparse();
    }
    int input_error = ferror(yyin);
    fclose(yyin);
    yylex_destroy();

    if (input_error) {
        fputs("Erro de arquivo: falha durante a leitura.\n", stderr);
        return 3;
    }
    if (lexical_error) return 1;
    if (result != 0) return 2;
    if (!tokens_only) {
        puts("Analise lexica concluida.\n"
             "Analise sintatica concluida.\n"
             "Programa reconhecido com sucesso.");
    }
    return 0;
}
```

### Makefile

```makefile
CC = gcc
FLEX = flex
BISON = bison
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Isrc -Ibuild
BISONFLAGS = -Wall -Wcounterexamples -Werror --report=all

.PHONY: all test clean
all: cplus

build:
	mkdir -p build

# Regra agrupada: ambos os arquivos são produzidos pela mesma chamada (Make >= 4.3).
build/parser.tab.c build/parser.tab.h &: src/parser.y | build
	$(BISON) $(BISONFLAGS) --defines=build/parser.tab.h -o build/parser.tab.c $<

build/lex.yy.c: src/lexer.l build/parser.tab.h | build
	$(FLEX) -o $@ $<

cplus: build/parser.tab.c build/lex.yy.c src/main.c src/support.h
	$(CC) $(CPPFLAGS) $(CFLAGS) build/parser.tab.c build/lex.yy.c src/main.c $(LDFLAGS) -o $@

test: cplus
	bash tests/run_tests.sh

# Somente artefatos gerados conhecidos; nunca apaga fontes ou documentação.
clean:
	rm -f cplus cplus.exe build/parser.tab.c build/parser.tab.h build/parser.output build/lex.yy.c
```

### tests/run_tests.sh

```bash
#!/usr/bin/env bash
set -u
cd "$(dirname "$0")/.."

total=0
failures=0

# Compara o código de saída com o esperado; mostra o diagnóstico se falhar.
check() {
    local expected=$1
    shift
    local status=0
    local output
    output=$(./cplus "$@" 2>&1) || status=$?
    total=$((total + 1))
    if [ "$status" -eq "$expected" ]; then
        printf 'OK   %s\n' "$*"
    else
        printf 'ERRO %s (esperado %s, recebido %s)\n%s\n' "$*" "$expected" "$status" "$output"
        failures=$((failures + 1))
    fi
}

for file in exemplos/*.cplus tests/validos/*.cplus; do
    check 0 "$file"
done
for file in tests/invalidos_lexicos/*.cplus; do
    check 1 "$file"
done
for file in tests/invalidos_sintaticos/*.cplus; do
    check 2 "$file"
done
check 0 --tokens exemplos/minimo.cplus

printf '\n%s verificacoes; %s falhas.\n' "$total" "$failures"
[ "$failures" -eq 0 ]
```

### exemplos/minimo.cplus

```text
var TOTAL;

func calcularSoma(a, b) {
    var resultado = a + b;
    return resultado;
}

func iniciarPrograma() {
    var x = 10;
    TOTAL = calcularSoma(x, 20);
    return TOTAL;
}
```

### exemplos/completo.cplus

```text
// Globais: sempre em maiúsculas
var LIMITE = "500";
var TAXA = 5;

func calcularDesconto(valor, percentual) {
    guard (valor > 0) else return 0;
    return valor - (valor * percentual / 100);
}

func aplicarTaxa(valor, taxa) {
    return valor + taxa;
}

func iniciarPrograma() {
    var preco = "200";
    var total = 0;
    var status;
    var i;

    for (i in 1..3 step 1) {
        total = total + aplicarTaxa(calcularDesconto(preco, 10), TAXA);
    }

    status = match (total) {
        0 => "vazio",
        500 => "meta",
        default => "normal",
    };

    if (total > LIMITE) {
        total = total - 20;
    } else {
        total = total + 10;
    }

    while (total > 600) {
        total = total - 10;
    }

    return total;
}
```

## Apêndice B. Catálogo das entradas de teste

Resultados esperados por pasta: validos = 0; invalidos_lexicos = 1; invalidos_sintaticos = 2. Cada arquivo pode ser executado individualmente com ./cplus caminho.

### tests/validos (1 arquivos)

- `V09_literais.cplus`

### tests/invalidos_lexicos (2 arquivos)

- `L01_caractere.cplus`
- `L05_nome_misto.cplus`

### tests/invalidos_sintaticos (5 arquivos)

- `S01_ponto_virgula.cplus`
- `S04_local_global.cplus`
- `S06_guard.cplus`
- `S07_match_default.cplus`
- `S09_for_var.cplus`


## Apêndice C. Fontes atuais da Prática IV

Versão consolidada em 17/11/2026. Estes são os fontes atuais; o Apêndice A é histórico.

### src/support.h

```text
#ifndef CPLUS_SUPPORT_H
#define CPLUS_SUPPORT_H

#include <stdio.h>

/* Interface do scanner não reentrante: um arquivo por processo. */
extern FILE *yyin;
extern char *yytext;
extern int yyleng;
extern int yylineno;
extern int lexical_error;
extern int memory_error;

int yylex(void);
int yylex_destroy(void);
void yyerror(const char *message);
void print_lexeme(FILE *stream, const char *text, int length);
const char *token_name(int token);

#endif

```

### src/types.h

```text
#ifndef CPLUS_TYPES_H
#define CPLUS_TYPES_H

enum { T_INT=1, T_DECIMAL=2, T_BOOL=4, T_STRING=8, T_NULL=16,
       T_VOID=32, T_NUMBER=3, T_VALUE=31, T_ANY=63 };
typedef struct Type {
    unsigned mask;
    int required, line;
    const char *name;
    struct Type *parent, *next;
} Type;
typedef struct TypeList {
    Type *type;
    struct TypeList *next, *allocated_next;
} TypeList;

void types_begin(int enabled);
Type *type_new(unsigned mask, int line, const char *name, int required);
int type_allow(Type *type, unsigned mask, int line, const char *context);
int type_equal(Type *a, Type *b, int line, const char *context);
Type *type_binary(const char *op, Type *a, Type *b, int line);
Type *type_unary(int op, Type *a, int line);
TypeList *type_list(TypeList *list, Type *type, int line);
int types_finish(void);
void types_clear(void);
const char *type_name(Type *type);
#endif

```

### src/symbols.h

```text
#ifndef CPLUS_SYMBOLS_H
#define CPLUS_SYMBOLS_H
#include "types.h"

typedef enum {
    SYMBOL_GLOBAL,
    SYMBOL_LOCAL,
    SYMBOL_PARAMETER,
    SYMBOL_FUNCTION
} SymbolKind;

typedef struct Symbol {
    int id;
    char *name;
    SymbolKind kind;
    int line;
    int scope_id;
    Type *type;
    struct Symbol *parameters, *last_parameter, *next_parameter;
    int arity, has_return;
    struct Symbol *next;
} Symbol;

extern int semantic_error;

int symbols_begin(int enabled);
int symbols_enter_scope(int line);
void symbols_leave_scope(void);
int symbols_check_declaration(const char *name, int line);
int symbols_declare(const char *name, SymbolKind kind, int line);
Symbol *symbols_find(const char *name);
void symbols_start_function(const char *name);
void symbols_parameter(const char *name);
void symbols_end_function(int line);
void symbols_return(Type *value, int line);
Type *symbols_call(Symbol *function, TypeList *arguments, int line);
int symbols_require(const char *name, SymbolKind kind, int line);
void symbols_clear(void);

#endif

```

### src/ir.h

```text
#ifndef CPLUS_IR_H
#define CPLUS_IR_H
#include <stdio.h>
#include "symbols.h"
typedef struct Quad {
    const char *op, *arg1, *arg2, *result;
    Type *type;
    struct Quad *next;
} Quad;
typedef struct { Quad *head, *tail; } Code;
typedef struct { Type *type; const char *place; Code code; int variable, zero; } Expr;
typedef struct Arguments { Expr value; struct Arguments *next; } Arguments;
typedef struct MatchCase { Expr key, value; struct MatchCase *next; } MatchCase;
void ir_begin(int enabled);
void ir_clear(void);
Code ir_join(Code a, Code b);
Expr ir_literal(unsigned mask, const char *text, int line);
Expr ir_variable(Symbol *symbol);
Expr ir_binary(const char *op, Expr a, Expr b, int line);
Expr ir_unary(int op, Expr a, int line);
Arguments *ir_argument(Arguments *list, Expr value, int line);
Expr ir_call(Symbol *function, Arguments *arguments, int line);
Code ir_assign(Symbol *symbol, Expr value, int line);
Code ir_return(Expr value, int line);
Code ir_if(Expr condition, Code yes, Code no, int line);
Code ir_while(Expr condition, Code body, int line);
Code ir_for(Symbol *counter, Expr start, Expr end, Expr step, Code body, int line);
Code ir_guard(Expr condition, Expr value, int line);
MatchCase *ir_case(Expr key, Expr value, int line);
MatchCase *ir_cases(MatchCase *list, MatchCase *item);
Expr ir_match(Expr selector, MatchCase *cases, Expr fallback, int line);
void ir_global(Code code);
void ir_function(Symbol *function, Code body);
void ir_print(FILE *stream);
#endif

```

### src/lexer.l

```text
%option noyywrap nodefault yylineno nounput noinput never-interactive
%x STR COMMENT

%{
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"
#include "support.h"

int lexical_error = 0;
int memory_error = 0;
static int opening_line = 1;
static int fail_lexically(const char *message, int line);
static int token_with_text(int token);

/* Tokens sem atributo também passam aqui; não reutilizar o valor anterior. */
#define YY_USER_ACTION \
    yylval.text = NULL; \
    yylloc.first_line = yylloc.last_line = yylineno;
%}

DIGIT       [0-9]
VERB        (aplicar|arredondar|atualizar|avaliar|buscar|calcular|configurar|converter|criar|definir|dividir|emitir|exibir|executar|filtrar|formatar|gerar|incrementar|iniciar|ler|limpar|multiplicar|normalizar|obter|processar|registrar|remover|salvar|selecionar|somar|validar|verificar)
FUNCTION    {VERB}[A-Z][a-zA-Z0-9_]*
GLOBAL      [A-Z][A-Z0-9_]*
LOCAL       [a-z][a-z0-9_]*
WORD        [A-Za-z0-9_]+

%%

[ \t\r\n]+                {}
"//"[^\r\n]*              {}
"/*"                      { opening_line = yylineno; BEGIN(COMMENT); }
<COMMENT>"*/"             { BEGIN(INITIAL); }
<COMMENT>[^*\n]+          {}
<COMMENT>"*"              {}
<COMMENT>\n               {}
<COMMENT><<EOF>>          { return fail_lexically("comentario nao fechado", opening_line); }

\"                        { opening_line = yylineno; BEGIN(STR); yymore(); }
<STR>[^"\\\r\n]+          { yymore(); }
<STR>\\[\\"ntr]           { yymore(); }
<STR>\"                   {
                              BEGIN(INITIAL);
                              yylloc.first_line = opening_line;
                              return token_with_text(STRING_LITERAL);
                          }
<STR>\\[^\\"ntr\r\n]      { return fail_lexically("escape invalido na string", opening_line); }
<STR>\\                   { return fail_lexically("escape incompleto na string", opening_line); }
<STR>[\r\n]               { return fail_lexically("quebra de linha literal na string", opening_line); }
<STR><<EOF>>              { return fail_lexically("string nao fechada", opening_line); }

"var"                     { return VAR; }
"func"                    { return FUNC; }
"if"                      { return IF; }
"else"                    { return ELSE; }
"while"                   { return WHILE; }
"for"                     { return FOR; }
"in"                      { return IN; }
"step"                    { return STEP; }
"guard"                   { return GUARD; }
"return"                  { return RETURN; }
"match"                   { return MATCH; }
"default"                 { return DEFAULT; }
"true"                    { return token_with_text(TRUE); }
"false"                   { return token_with_text(FALSE); }
"null"                    { return token_with_text(NULL_LIT); }
"break"|"continue"|"defer" { return fail_lexically("palavra reservada para recurso nao suportado", yylineno); }

{DIGIT}+\.{DIGIT}+        { return token_with_text(FLOAT_LITERAL); }
{DIGIT}+                  { return token_with_text(INT_LITERAL); }
{FUNCTION}                { return token_with_text(ID_FUNCAO); }
{GLOBAL}                  { return token_with_text(ID_GLOBAL); }
{LOCAL}                   { return token_with_text(ID_LOCAL); }
{WORD}                    { return fail_lexically("identificador ou numero malformado", yylineno); }

"++"|"--"|"|>"            { return fail_lexically("operador nao suportado", yylineno); }
"=="                      { return EQ; }
"!="                      { return NE; }
"<="                      { return LE; }
">="                      { return GE; }
"&&"                      { return AND; }
"||"                      { return OR; }
"=>"                      { return ARROW; }
".."                      { return RANGE; }
[=+*/%<>!(){};,\-]        { return (unsigned char) yytext[0]; }

.                         { return fail_lexically("caractere inesperado", yylineno); }
<<EOF>>                   { yylval.text = NULL; yylloc.first_line = yylloc.last_line = yylineno; return 0; }

%%

/* yytext pertence ao Flex. A cópia passa a pertencer ao consumidor do token. */
static int token_with_text(int token)
{
    yylval.text = malloc((size_t) yyleng + 1);
    if (!yylval.text) {
        memory_error = 1;
        fprintf(stderr, "Erro interno na linha %d: memoria insuficiente para copiar lexema.\n",
                yylloc.first_line);
        return INVALID;
    }
    memcpy(yylval.text, yytext, (size_t) yyleng);
    yylval.text[yyleng] = '\0';
    return token;
}

static int fail_lexically(const char *message, int line)
{
    yylval.text = NULL;
    lexical_error = 1;
    yylloc.first_line = line;
    fprintf(stderr, "Erro lexico na linha %d: %s; proximo de ", line, message);
    print_lexeme(stderr, yytext, yyleng);
    fputs(".\n", stderr);
    return INVALID;
}

```

### src/parser.y

```text
%{
#include <stdlib.h>
#include <string.h>
#include "support.h"
#include "symbols.h"
#include "ir.h"
#define CHECK_TYPES() do { if (semantic_error || memory_error || lexical_error) YYABORT; } while (0)
%}

%code requires {
#include "symbols.h"
#include "ir.h"
#include "types.h"
}

%define parse.error detailed
%define parse.lac full
%define parse.trace
%locations
%expect 0

/* Atributos: lexema, símbolo, expressão tipada e fragmento de quádruplas. */
%union {
    char *text;
    Expr expression;
    Code code;
    Symbol *symbol;
    Arguments *arguments;
    MatchCase *cases;
}

%token VAR "var" FUNC "func" IF "if" ELSE "else"
%token WHILE "while" FOR "for" IN "in" STEP "step"
%token GUARD "guard" RETURN "return" MATCH "match" DEFAULT "default"
%token <text> TRUE "true" FALSE "false" NULL_LIT "null"
%token <text> ID_GLOBAL "identificador global" ID_LOCAL "identificador local"
%token <text> ID_FUNCAO "nome de funcao"
%token <text> INT_LITERAL "inteiro" FLOAT_LITERAL "decimal" STRING_LITERAL "string"
%token EQ "==" NE "!=" LE "<=" GE ">=" AND "&&" OR "||"
%token ARROW "=>" RANGE ".." INVALID "token lexico invalido"

%type <text> inicio_decl_global inicio_decl_local
%type <symbol> identificador_variavel referencia_local nome_chamada
%type <expression> literal literal_caso inicializacao_opcional passo_opcional
%type <expression> expressao expressao_ou expressao_e expressao_igualdade expressao_relacional
%type <expression> expressao_aditiva expressao_multiplicativa expressao_unaria expressao_primaria
%type <expression> chamada_funcao expressao_match
%type <arguments> argumentos argumentos_opcionais
%type <cases> caso_match casos_match
%type <symbol> inicio_funcao
%type <code> comandos comando bloco decl_local atribuicao condicional alternativa_opcional repeticao_while repeticao_for guarda
/* Descartes por erro usam o destrutor; reduções normais usam as ações abaixo. */
%destructor { free($$); } <text>
%printer { print_lexeme(yyo, $$, (int) strlen($$)); } <text>

%start programa

%%

/* Uma lista não vazia rejeita arquivos vazios. O Bison exige EOF ao aceitar. */
programa: itens_topo ;
itens_topo: item_topo | itens_topo item_topo ;
item_topo: decl_global | decl_funcao ;

/* Conferir duplicidade antes do inicializador; tornar visível só depois. */
inicio_decl_global:
    VAR ID_GLOBAL {
        if (!symbols_check_declaration($2, @2.first_line)) { free($2); YYABORT; }
        $$ = $2;
        @$.first_line = @2.first_line;
    }
;
decl_global:
    inicio_decl_global inicializacao_opcional ';' {
        int ok = symbols_declare($1, SYMBOL_GLOBAL, @1.first_line);
        Code code = ok ? ir_assign(symbols_find($1), $2, @1.first_line) : (Code){0};
        ir_global(code);
        free($1);
        if (!ok) YYABORT;
        CHECK_TYPES();
    }
;
inicializacao_opcional: %empty { $$ = (Expr){0}; } | '=' expressao { $$ = $2; } ;
/* A função fica visível antes do corpo, permitindo chamar a si mesma. */
inicio_funcao:
    FUNC ID_FUNCAO {
        int ok = symbols_declare($2, SYMBOL_FUNCTION, @2.first_line);
        if (ok) symbols_start_function($2);
        $$ = ok ? symbols_find($2) : NULL;
        free($2);
        if (!ok || !symbols_enter_scope(@2.first_line)) YYABORT;
    }
;
decl_funcao:
    inicio_funcao '(' parametros_opcionais ')' '{' comandos '}' { symbols_end_function(@7.first_line); ir_function($1, $6); symbols_leave_scope(); CHECK_TYPES(); }
;
parametros_opcionais: %empty | parametros ;
parametros: parametro | parametros ',' parametro ;
parametro:
    ID_LOCAL {
        int ok = symbols_declare($1, SYMBOL_PARAMETER, @1.first_line);
        if (ok) symbols_parameter($1);
        free($1);
        if (!ok) YYABORT;
    }
;

/* O corpo da função já tem escopo; somente blocos internos abrem outro. */
inicio_bloco: '{' { if (!symbols_enter_scope(@1.first_line)) YYABORT; } ;
bloco: inicio_bloco comandos '}' { $$ = $2; symbols_leave_scope(); } ;
comandos: %empty { $$ = (Code){0}; } | comandos comando { $$ = ir_join($1, $2); } ;
comando:
    decl_local
  | atribuicao
  | expressao ';' { $$ = $1.code; }
  | RETURN expressao ';' { $$ = ir_return($2, @1.first_line); CHECK_TYPES(); }
  | condicional
  | repeticao_while
  | repeticao_for
  | guarda
  | bloco
;
inicio_decl_local:
    VAR ID_LOCAL {
        if (!symbols_check_declaration($2, @2.first_line)) { free($2); YYABORT; }
        $$ = $2;
        @$.first_line = @2.first_line;
    }
;
decl_local:
    inicio_decl_local inicializacao_opcional ';' {
        int ok = symbols_declare($1, SYMBOL_LOCAL, @1.first_line);
        Code code = ok ? ir_assign(symbols_find($1), $2, @1.first_line) : (Code){0};
        $$ = code;
        free($1);
        if (!ok) YYABORT;
        CHECK_TYPES();
    }
;
atribuicao: identificador_variavel '=' expressao ';' {
    $$ = ir_assign($1, $3, @1.first_line);
    CHECK_TYPES();
} ;
referencia_local:
    ID_LOCAL {
        int ok = symbols_require($1, SYMBOL_LOCAL, @1.first_line);
        $$ = ok ? symbols_find($1) : NULL;
        free($1);
        if (!ok) YYABORT;
    }
;
identificador_variavel:
    referencia_local { $$ = $1; }
  | ID_GLOBAL {
        int ok = symbols_require($1, SYMBOL_GLOBAL, @1.first_line);
        $$ = ok ? symbols_find($1) : NULL;
        free($1);
        if (!ok) YYABORT;
    }
;

/* Chaves obrigatórias eliminam o problema do dangling else. */
condicional: IF '(' expressao ')' bloco alternativa_opcional { $$ = ir_if($3, $5, $6, @1.first_line); CHECK_TYPES(); } ;
alternativa_opcional: %empty { $$ = (Code){0}; } | ELSE bloco { $$ = $2; } ;
repeticao_while: WHILE '(' expressao ')' bloco { $$ = ir_while($3, $5, @1.first_line); CHECK_TYPES(); } ;
repeticao_for:
    FOR '(' referencia_local IN expressao RANGE expressao passo_opcional ')' bloco {
        $$ = ir_for($3, $5, $7, $8, $10, @1.first_line);
        CHECK_TYPES();
    }
;
passo_opcional: %empty { $$ = (Expr){0}; } | STEP expressao { $$ = $2; } ;
guarda: GUARD '(' expressao ')' ELSE RETURN expressao ';' { $$ = ir_guard($3, $7, @1.first_line); CHECK_TYPES(); } ;

/* Cada nível só usa operandos de maior precedência; recursão à esquerda
   agrupa os operadores binários à esquerda. Não há avaliação. */
expressao: expressao_ou ;
expressao_ou: expressao_e | expressao_ou OR expressao_e { $$ = ir_binary("||", $1, $3, @2.first_line); CHECK_TYPES(); } ;
expressao_e: expressao_igualdade | expressao_e AND expressao_igualdade { $$ = ir_binary("&&", $1, $3, @2.first_line); CHECK_TYPES(); } ;
expressao_igualdade:
    expressao_relacional
  | expressao_igualdade EQ expressao_relacional { $$ = ir_binary("==", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_igualdade NE expressao_relacional { $$ = ir_binary("!=", $1, $3, @2.first_line); CHECK_TYPES(); }
;
expressao_relacional:
    expressao_aditiva
  | expressao_relacional '<' expressao_aditiva { $$ = ir_binary("<", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_relacional LE expressao_aditiva { $$ = ir_binary("<=", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_relacional '>' expressao_aditiva { $$ = ir_binary(">", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_relacional GE expressao_aditiva { $$ = ir_binary(">=", $1, $3, @2.first_line); CHECK_TYPES(); }
;
expressao_aditiva:
    expressao_multiplicativa
  | expressao_aditiva '+' expressao_multiplicativa { $$ = ir_binary("+", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_aditiva '-' expressao_multiplicativa { $$ = ir_binary("-", $1, $3, @2.first_line); CHECK_TYPES(); }
;
expressao_multiplicativa:
    expressao_unaria
  | expressao_multiplicativa '*' expressao_unaria { $$ = ir_binary("*", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_multiplicativa '/' expressao_unaria { $$ = ir_binary("/", $1, $3, @2.first_line); CHECK_TYPES(); }
  | expressao_multiplicativa '%' expressao_unaria { $$ = ir_binary("%", $1, $3, @2.first_line); CHECK_TYPES(); }
;
expressao_unaria:
    expressao_primaria
  | '!' expressao_unaria { $$ = ir_unary('!', $2, @1.first_line); CHECK_TYPES(); }
  | '-' expressao_unaria { $$ = ir_unary('-', $2, @1.first_line); CHECK_TYPES(); }
;
expressao_primaria:
    literal { $$ = $1; }
  | identificador_variavel { $$ = ir_variable($1); CHECK_TYPES(); }
  | chamada_funcao
  | '(' expressao ')' { $$ = $2; }
  | expressao_match
;
nome_chamada:
    ID_FUNCAO {
        int ok = symbols_require($1, SYMBOL_FUNCTION, @1.first_line);
        $$ = ok ? symbols_find($1) : NULL;
        free($1);
        if (!ok) YYABORT;
    }
;
chamada_funcao: nome_chamada '(' argumentos_opcionais ')' { $$ = ir_call($1, $3, @1.first_line); CHECK_TYPES(); } ;
argumentos_opcionais: %empty { $$ = NULL; } | argumentos { $$ = $1; } ;
argumentos: expressao { $$ = ir_argument(NULL, $1, @1.first_line); CHECK_TYPES(); } | argumentos ',' expressao { $$ = ir_argument($1, $3, @3.first_line); CHECK_TYPES(); } ;

/* Pelo menos um caso literal e exatamente um default ao final. */
expressao_match:
    MATCH '(' expressao ')' '{' casos_match ',' DEFAULT ARROW expressao virgula_opcional '}' {
        $$ = ir_match($3, $6, $10, @1.first_line); CHECK_TYPES();
    }
;
casos_match: caso_match | casos_match ',' caso_match { $$ = ir_cases($1, $3); CHECK_TYPES(); } ;
caso_match: literal_caso ARROW expressao { $$ = ir_case($1, $3, @3.first_line); CHECK_TYPES(); } ;
literal_caso:
    literal { $$ = $1; }
  | '-' INT_LITERAL { $$ = ir_unary('-', ir_literal(T_INT, $2, @2.first_line), @1.first_line); free($2); CHECK_TYPES(); }
  | '-' FLOAT_LITERAL { $$ = ir_unary('-', ir_literal(T_DECIMAL, $2, @2.first_line), @1.first_line); free($2); CHECK_TYPES(); }
;
virgula_opcional: %empty | ',' ;
literal:
    INT_LITERAL { $$ = ir_literal(T_INT, $1, @1.first_line); free($1); CHECK_TYPES(); }
  | FLOAT_LITERAL { $$ = ir_literal(T_DECIMAL, $1, @1.first_line); free($1); CHECK_TYPES(); }
  | STRING_LITERAL { $$ = ir_literal(T_STRING, $1, @1.first_line); free($1); CHECK_TYPES(); }
  | TRUE { $$ = ir_literal(T_BOOL, $1, @1.first_line); free($1); CHECK_TYPES(); }
  | FALSE { $$ = ir_literal(T_BOOL, $1, @1.first_line); free($1); CHECK_TYPES(); }
  | NULL_LIT { $$ = ir_literal(T_NULL, $1, @1.first_line); free($1); CHECK_TYPES(); }
;

%%

void yyerror(const char *message)
{
    if (lexical_error || memory_error) return; /* Preservar o diagnóstico do lexer. */
    fprintf(stderr, "Erro sintatico na linha %d, proximo de ", yylloc.first_line);
    print_lexeme(stderr, yytext, yyleng);
    fprintf(stderr, ": %s.\n", message);
}

```

### src/symbols.c

```text
#include <stdlib.h>
#include <string.h>
#include "support.h"
#include "symbols.h"

typedef struct Scope {
    int id;
    struct Scope *parent;
    struct Scope *next;
} Scope;

int semantic_error = 0;
static int enabled = 0;
static int next_symbol_id = 1;
static int next_scope_id = 0;
static Symbol *all_symbols = NULL;
static Scope *all_scopes = NULL;
static Scope *current_scope = NULL;
static Symbol *current_function = NULL;

static int out_of_memory(int line)
{
    memory_error = 1;
    fprintf(stderr, "Erro interno na linha %d: memoria insuficiente para a tabela de simbolos.\n", line);
    return 0;
}

int symbols_begin(int use_semantics)
{
    symbols_clear();
    semantic_error = 0;
    enabled = use_semantics;
    next_symbol_id = 1;
    next_scope_id = 0;
    return symbols_enter_scope(1); /* O primeiro escopo é o global, de número 0. */
}

int symbols_enter_scope(int line)
{
    if (!enabled) return 1;
    if (lexical_error || memory_error) return 0;
    Scope *scope = malloc(sizeof *scope);
    if (!scope) return out_of_memory(line);
    scope->id = next_scope_id++;
    scope->parent = current_scope;
    scope->next = all_scopes;
    all_scopes = scope;
    current_scope = scope;
    return 1;
}

void symbols_leave_scope(void)
{
    if (current_scope) current_scope = current_scope->parent;
}

static Symbol *find_in_scope(const char *name, int scope_id)
{
    for (Symbol *symbol = all_symbols; symbol; symbol = symbol->next) {
        if (symbol->scope_id == scope_id && strcmp(symbol->name, name) == 0)
            return symbol;
    }
    return NULL;
}

Symbol *symbols_find(const char *name)
{
    for (const Scope *scope = current_scope; scope; scope = scope->parent) {
        Symbol *symbol = find_in_scope(name, scope->id);
        if (symbol) return symbol;
    }
    return NULL;
}

int symbols_check_declaration(const char *name, int line)
{
    if (!enabled) return 1;
    if (lexical_error || memory_error) return 0;
    const Symbol *previous = find_in_scope(name, current_scope->id);
    if (!previous) return 1;
    semantic_error = 1;
    fprintf(stderr, "Erro semantico na linha %d: '%s' ja declarado neste escopo (linha %d).\n",
            line, name, previous->line);
    return 0;
}

int symbols_declare(const char *name, SymbolKind kind, int line)
{
    if (!symbols_check_declaration(name, line)) return 0;
    if (!enabled) return 1;
    Symbol *symbol = malloc(sizeof *symbol);
    if (!symbol) return out_of_memory(line);
    *symbol = (Symbol){0};
    symbol->name = malloc(strlen(name) + 1);
    if (!symbol->name) {
        free(symbol);
        return out_of_memory(line);
    }
    strcpy(symbol->name, name);
    symbol->id = next_symbol_id++;
    symbol->kind = kind;
    symbol->line = line;
    symbol->scope_id = current_scope->id;
    symbol->type = type_new(kind == SYMBOL_FUNCTION ? T_ANY : T_VALUE, line,
                            symbol->name, kind == SYMBOL_FUNCTION || kind == SYMBOL_PARAMETER);
    if (memory_error) { free(symbol->name); free(symbol); return 0; }
    symbol->next = all_symbols;
    all_symbols = symbol;
    return 1;
}

int symbols_require(const char *name, SymbolKind kind, int line)
{
    if (!enabled) return 1;
    if (lexical_error || memory_error) return 0;
    const Symbol *symbol = symbols_find(name);
    if (!symbol) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: %s '%s' nao declarada antes do uso.\n",
                line, kind == SYMBOL_FUNCTION ? "funcao" : "variavel", name);
        return 0;
    }
    /* Parâmetros também podem ser lidos, atribuídos e usados como contador. */
    if (symbol->kind == kind ||
        (kind == SYMBOL_LOCAL && symbol->kind == SYMBOL_PARAMETER)) return 1;
    semantic_error = 1;
    fprintf(stderr, "Erro semantico na linha %d: categoria incompativel para '%s'.\n", line, name);
    return 0;
}

void symbols_clear(void)
{
    current_function = NULL;
    while (all_symbols) {
        Symbol *next = all_symbols->next;
        free(all_symbols->name);
        free(all_symbols);
        all_symbols = next;
    }
    while (all_scopes) {
        Scope *next = all_scopes->next;
        free(all_scopes);
        all_scopes = next;
    }
    current_scope = NULL;
    enabled = 0;
    /* Manter semantic_error para o main decidir o código de saída. */
}

void symbols_start_function(const char *name)
{
    current_function = enabled ? symbols_find(name) : NULL;
}

void symbols_parameter(const char *name)
{
    if (!current_function) return;
    Symbol *parameter = symbols_find(name);
    if (!parameter) return;
    if (current_function->last_parameter) current_function->last_parameter->next_parameter = parameter;
    else current_function->parameters = parameter;
    current_function->last_parameter = parameter;
    ++current_function->arity;
}

void symbols_end_function(int line)
{
    if (current_function && !current_function->has_return)
        type_allow(current_function->type, T_VOID, line, "funcao sem return");
    current_function = NULL;
}

void symbols_return(Type *value, int line)
{
    if (!current_function) return;
    current_function->has_return = 1;
    type_allow(value, T_VALUE, line, "return exige valor");
    type_equal(current_function->type, value, line, "retorno");
}

Type *symbols_call(Symbol *function, TypeList *arguments, int line)
{
    if (!function) return NULL;
    int count = 0;
    for (TypeList *a = arguments; a; a = a->next) ++count;
    if (count != function->arity) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: funcao '%s' espera %d argumentos, recebeu %d.\n",
                line, function->name, function->arity, count);
        return NULL;
    }
    Symbol *parameter = function->parameters;
    for (TypeList *a = arguments; a; a = a->next, parameter = parameter->next_parameter)
        type_equal(parameter->type, a->type, line, "argumento");
    return function->type;
}

```

### src/types.c

```text
#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "symbols.h"
#include "support.h"

static Type *all_types;
static TypeList *all_lists;
static int enabled;

static Type *root(Type *t)
{
    Type *r = t;
    while (r->parent) r = r->parent;
    while (t->parent) { Type *next = t->parent; t->parent = r; t = next; }
    return r;
}

static const char *name_of(unsigned mask)
{
    switch (mask) {
        case T_INT: return "inteiro";
        case T_DECIMAL: return "decimal";
        case T_BOOL: return "booleano";
        case T_STRING: return "string";
        case T_NULL: return "null";
        case T_VOID: return "void";
        case T_NUMBER: return "numerico (inteiro ou decimal)";
        default: return "tipo ainda indefinido";
    }
}

static void no_memory(int line)
{
    memory_error = 1;
    fprintf(stderr, "Erro interno na linha %d: memoria insuficiente para tipos.\n", line);
}

const char *type_name(Type *type)
{
    return type ? name_of(root(type)->mask) : "_";
}

void types_begin(int use_types)
{
    types_clear();
    enabled = use_types;
}

Type *type_new(unsigned mask, int line, const char *name, int required)
{
    if (!enabled || memory_error || semantic_error || lexical_error) return NULL;
    Type *t = calloc(1, sizeof *t);
    if (!t) { no_memory(line); return NULL; }
    t->mask = mask; t->line = line; t->name = name; t->required = required;
    t->next = all_types; all_types = t;
    return t;
}

int type_allow(Type *t, unsigned mask, int line, const char *context)
{
    if (!t || semantic_error || memory_error) return !semantic_error && !memory_error;
    Type *r = root(t);
    if (!(r->mask & mask)) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: tipo incompativel em %s (%s).\n",
                line, context, name_of(r->mask));
        return 0;
    }
    r->mask &= mask;
    t->required = 1;
    return 1;
}

int type_equal(Type *a, Type *b, int line, const char *context)
{
    if (!a || !b || semantic_error || memory_error) return !semantic_error && !memory_error;
    Type *ra = root(a), *rb = root(b);
    unsigned common = ra->mask & rb->mask;
    if (!common) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: tipos incompativeis em %s (%s e %s).\n",
                line, context, name_of(ra->mask), name_of(rb->mask));
        return 0;
    }
    ra->mask = common;
    if (ra != rb) rb->parent = ra;
    return 1;
}

Type *type_binary(const char *op, Type *a, Type *b, int line)
{
    int logic = strcmp(op, "&&") == 0 || strcmp(op, "||") == 0;
    int equality = strcmp(op, "==") == 0 || strcmp(op, "!=") == 0;
    int relation = strchr("<>", op[0]) != NULL;
    unsigned mask = logic ? T_BOOL : equality ? T_VALUE : op[0] == '%' ? T_INT : T_NUMBER;
    type_allow(a, mask, line, op);
    type_allow(b, mask, line, op);
    type_equal(a, b, line, op);
    return logic || equality || relation ? type_new(T_BOOL, line, "comparacao", 1) : a;
}

Type *type_unary(int op, Type *a, int line)
{
    type_allow(a, op == '!' ? T_BOOL : T_NUMBER, line, "operador unario");
    return a;
}

TypeList *type_list(TypeList *list, Type *type, int line)
{
    if (!enabled || semantic_error || memory_error) return list;
    type_allow(type, T_VALUE, line, "argumento");
    if (semantic_error) return list;
    TypeList *item = calloc(1, sizeof *item);
    if (!item) { no_memory(line); return list; }
    item->type = type;
    item->allocated_next = all_lists; all_lists = item;
    if (!list) return item;
    TypeList *tail = list;
    while (tail->next) tail = tail->next;
    tail->next = item;
    return list;
}

int types_finish(void)
{
    if (semantic_error || memory_error || lexical_error) return 0;
    for (Type *t = all_types; t; t = t->next) {
        unsigned mask = root(t)->mask;
        if (t->required && (mask & (mask - 1))) {
            semantic_error = 1;
            fprintf(stderr, "Erro semantico na linha %d: tipo indeterminado para '%s' (%s).\n",
                    t->line, t->name, name_of(mask));
            return 0;
        }
    }
    return 1;
}

void types_clear(void)
{
    while (all_lists) { TypeList *next = all_lists->allocated_next; free(all_lists); all_lists = next; }
    while (all_types) { Type *next = all_types->next; free(all_types); all_types = next; }
    enabled = 0;
}

```

### src/ir.c

```text
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ir.h"
#include "support.h"

/* As estruturas de tradução vivem até o fim da análise, inclusive em erros. */
typedef struct Storage { struct Storage *next; max_align_t alignment; } Storage;
static Storage *storage;
static int enabled, temporary, label;
static Code globals, functions;

static int active(void) { return enabled && !memory_error && !semantic_error && !lexical_error; }
static void *reserve(size_t size)
{
    if (!active()) return NULL;
    Storage *block = calloc(1, sizeof *block + size);
    if (!block) {
        memory_error = 1;
        fputs("Erro interno: memoria insuficiente para quadruplas.\n", stderr);
        return NULL;
    }
    block->next = storage; storage = block;
    return block + 1;
}
static const char *copy(const char *text)
{
    if (!text) return NULL;
    char *result = reserve(strlen(text) + 1);
    if (result) strcpy(result, text);
    return result;
}
static const char *number(const char *prefix, int n)
{
    char buffer[64];
    snprintf(buffer, sizeof buffer, "%s%d", prefix, n);
    return copy(buffer);
}
static const char *temp(void) { return number("_t", ++temporary); }
static const char *mark(void) { return number("_L", ++label); }
static const char *place(Symbol *symbol)
{
    if (!symbol) return NULL;
    char *text = reserve(strlen(symbol->name) + 32);
    if (text) sprintf(text, "%s@%d", symbol->name, symbol->id);
    return text;
}
static Code quad(const char *op, const char *a, const char *b, const char *r, Type *type)
{
    Quad *q = reserve(sizeof *q);
    if (!q) return (Code){0};
    *q = (Quad){op, a, b, r, type, NULL};
    return (Code){q, q};
}
Code ir_join(Code a, Code b)
{
    if (!a.head) return b;
    if (!b.head) return a;
    a.tail->next = b.head; a.tail = b.tail;
    return a;
}
#define EMIT(c, op, a, b, r, t) ((c) = ir_join((c), quad((op), (a), (b), (r), (t))))
static Expr freeze(Expr e)
{
    if (e.variable && active()) {
        const char *saved = temp();
        EMIT(e.code, "=", e.place, NULL, saved, e.type);
        e.place = saved; e.variable = 0;
    }
    return e;
}
void ir_begin(int use_ir)
{
    ir_clear(); enabled = use_ir; temporary = label = 0;
}
void ir_clear(void)
{
    while (storage) { Storage *next = storage->next; free(storage); storage = next; }
    globals = functions = (Code){0}; enabled = 0;
}
Expr ir_literal(unsigned mask, const char *text, int line)
{
    Expr e = {0};
    if (!active()) return e;
    e.type = type_new(mask, line, "literal", 1); e.place = copy(text);
    e.zero = mask == T_INT && strspn(text, "0") == strlen(text);
    return e;
}
Expr ir_variable(Symbol *symbol)
{
    Expr e = {0};
    if (!active() || !symbol) return e;
    e.type = symbol->type; e.type->required = 1;
    e.place = place(symbol); e.variable = 1;
    return e;
}
Expr ir_binary(const char *op, Expr a, Expr b, int line)
{
    Expr result = {0};
    if (!active()) return result;
    result.type = type_binary(op, a.type, b.type, line);
    if (!active()) return result;
    result.place = temp();
    int logic = strcmp(op, "&&") == 0 || strcmp(op, "||") == 0;
    if (logic) {
        const char *end = mark();
        result.code = a.code;
        EMIT(result.code, "=", a.place, NULL, result.place, result.type);
        EMIT(result.code, op[0] == '&' ? "ifFalse" : "ifTrue", result.place, NULL, end, NULL);
        result.code = ir_join(result.code, b.code);
        EMIT(result.code, "=", b.place, NULL, result.place, result.type);
        EMIT(result.code, "label", NULL, NULL, end, NULL);
    } else {
        a = freeze(a); /* Ler a antes de possíveis efeitos das chamadas em b. */
        result.code = ir_join(a.code, b.code);
        EMIT(result.code, op, a.place, b.place, result.place, a.type);
    }
    return result;
}
Expr ir_unary(int op, Expr a, int line)
{
    if (!active()) return (Expr){0};
    Expr e = {0}; e.type = type_unary(op, a.type, line);
    e.place = temp(); e.code = a.code; e.zero = op == '-' && a.zero;
    EMIT(e.code, op == '-' ? "neg" : "!", a.place, NULL, e.place, a.type);
    return e;
}
Arguments *ir_argument(Arguments *list, Expr value, int line)
{
    if (!active()) return list;
    type_allow(value.type, T_VALUE, line, "argumento");
    Arguments *item = reserve(sizeof *item);
    if (!item) return list;
    item->value = freeze(value);
    if (!list) return item;
    Arguments *tail = list; while (tail->next) tail = tail->next;
    tail->next = item; return list;
}
Expr ir_call(Symbol *function, Arguments *arguments, int line)
{
    Expr e = {0};
    if (!active() || !function) return e;
    TypeList *types = NULL;
    for (Arguments *a = arguments; a; a = a->next) types = type_list(types, a->value.type, line);
    e.type = symbols_call(function, types, line);
    if (!active()) return e;
    e.place = temp();
    for (Arguments *a = arguments; a; a = a->next) e.code = ir_join(e.code, a->value.code);
    for (Arguments *a = arguments; a; a = a->next) EMIT(e.code, "param", a->value.place, NULL, NULL, a->value.type);
    EMIT(e.code, "call", place(function), number("", function->arity), e.place, e.type);
    return e;
}
Code ir_assign(Symbol *symbol, Expr value, int line)
{
    if (!active() || !symbol || !value.type) return (Code){0};
    type_allow(value.type, T_VALUE, line, "atribuicao/inicializacao");
    type_equal(symbol->type, value.type, line, "atribuicao/inicializacao");
    Code c = value.code;
    EMIT(c, "=", value.place, NULL, place(symbol), symbol->type);
    return c;
}
Code ir_return(Expr value, int line)
{
    symbols_return(value.type, line);
    Code c = value.code;
    EMIT(c, "return", value.place, NULL, NULL, value.type);
    return c;
}
Code ir_if(Expr condition, Code yes, Code no, int line)
{
    type_allow(condition.type, T_BOOL, line, "if");
    const char *otherwise = mark(), *end = mark(); Code c = condition.code;
    EMIT(c, "ifFalse", condition.place, NULL, otherwise, NULL);
    c = ir_join(c, yes); EMIT(c, "goto", NULL, NULL, end, NULL);
    EMIT(c, "label", NULL, NULL, otherwise, NULL); c = ir_join(c, no);
    EMIT(c, "label", NULL, NULL, end, NULL); return c;
}
Code ir_while(Expr condition, Code body, int line)
{
    type_allow(condition.type, T_BOOL, line, "while");
    const char *start = mark(), *end = mark(); Code c = {0};
    EMIT(c, "label", NULL, NULL, start, NULL); c = ir_join(c, condition.code);
    EMIT(c, "ifFalse", condition.place, NULL, end, NULL); c = ir_join(c, body);
    EMIT(c, "goto", NULL, NULL, start, NULL); EMIT(c, "label", NULL, NULL, end, NULL);
    return c;
}
Code ir_guard(Expr condition, Expr value, int line)
{
    type_allow(condition.type, T_BOOL, line, "guard");
    const char *end = mark(); Code c = condition.code;
    EMIT(c, "ifTrue", condition.place, NULL, end, NULL);
    c = ir_join(c, ir_return(value, line)); EMIT(c, "label", NULL, NULL, end, NULL);
    return c;
}
Code ir_for(Symbol *counter, Expr start, Expr end, Expr step, Code body, int line)
{
    if (!active() || !counter) return (Code){0};
    if (!step.type) step = ir_literal(T_INT, "1", line);
    type_allow(counter->type, T_INT, line, "contador do for");
    type_allow(start.type, T_INT, line, "inicio do for");
    type_allow(end.type, T_INT, line, "fim do for");
    type_allow(step.type, T_INT, line, "step");
    if (!active()) return (Code){0};
    if (step.zero) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: step literal zero.\n", line);
        return (Code){0};
    }
    start = freeze(start); end = freeze(end); step = freeze(step);
    Code c = ir_join(ir_join(start.code, end.code), step.code);
    const char *valid = mark(), *test = mark(), *descending = mark(), *check = mark(), *exit = mark();
    const char *condition = temp(), *next = temp(), *variable = place(counter);
    EMIT(c, "!=", step.place, "0", condition, step.type);
    EMIT(c, "ifTrue", condition, NULL, valid, NULL);
    EMIT(c, "fail", "step_zero", NULL, NULL, NULL);
    EMIT(c, "label", NULL, NULL, valid, NULL);
    EMIT(c, "=", start.place, NULL, variable, counter->type);
    EMIT(c, "label", NULL, NULL, test, NULL);
    EMIT(c, ">", step.place, "0", condition, step.type);
    EMIT(c, "ifFalse", condition, NULL, descending, NULL);
    EMIT(c, "<=", variable, end.place, condition, counter->type);
    EMIT(c, "goto", NULL, NULL, check, NULL);
    EMIT(c, "label", NULL, NULL, descending, NULL);
    EMIT(c, ">=", variable, end.place, condition, counter->type);
    EMIT(c, "label", NULL, NULL, check, NULL);
    EMIT(c, "ifFalse", condition, NULL, exit, NULL);
    c = ir_join(c, body);
    EMIT(c, "+", variable, step.place, next, counter->type);
    EMIT(c, "=", next, NULL, variable, counter->type);
    EMIT(c, "goto", NULL, NULL, test, NULL);
    EMIT(c, "label", NULL, NULL, exit, NULL);
    return c;
}
MatchCase *ir_case(Expr key, Expr value, int line)
{
    type_allow(value.type, T_VALUE, line, "resultado do match");
    MatchCase *item = reserve(sizeof *item);
    if (item) { item->key = key; item->value = value; }
    return item;
}
MatchCase *ir_cases(MatchCase *list, MatchCase *item)
{
    if (!list) return item;
    MatchCase *tail = list; while (tail->next) tail = tail->next;
    tail->next = item; return list;
}
Expr ir_match(Expr selector, MatchCase *cases, Expr fallback, int line)
{
    Expr e = {0};
    if (!active()) return e;
    type_allow(selector.type, T_VALUE, line, "seletor do match");
    type_allow(fallback.type, T_VALUE, line, "resultado do match");
    e.type = fallback.type; e.place = temp(); selector = freeze(selector); e.code = selector.code;
    const char *end = mark();
    for (MatchCase *item = cases; item; item = item->next) {
        type_equal(selector.type, item->key.type, line, "casos do match");
        type_equal(e.type, item->value.type, line, "resultados do match");
        const char *next = mark(), *condition = temp();
        e.code = ir_join(e.code, item->key.code);
        EMIT(e.code, "==", selector.place, item->key.place, condition, selector.type);
        EMIT(e.code, "ifFalse", condition, NULL, next, NULL);
        e.code = ir_join(e.code, item->value.code);
        EMIT(e.code, "=", item->value.place, NULL, e.place, e.type);
        EMIT(e.code, "goto", NULL, NULL, end, NULL);
        EMIT(e.code, "label", NULL, NULL, next, NULL);
    }
    e.code = ir_join(e.code, fallback.code);
    EMIT(e.code, "=", fallback.place, NULL, e.place, e.type);
    EMIT(e.code, "label", NULL, NULL, end, NULL);
    return e;
}
void ir_global(Code code) { globals = ir_join(globals, code); }
void ir_function(Symbol *function, Code body)
{
    if (!active() || !function) return;
    Code c = {0}; const char *name = place(function);
    EMIT(c, "func", name, number("", function->arity), NULL, function->type);
    int index = 0;
    for (Symbol *p = function->parameters; p; p = p->next_parameter)
        EMIT(c, "recv", number("", index++), NULL, place(p), p->type);
    c = ir_join(c, body);
    if (function->has_return) EMIT(c, "fail", "retorno_ausente", NULL, NULL, NULL);
    else EMIT(c, "return", NULL, NULL, NULL, function->type);
    EMIT(c, "endfunc", name, NULL, NULL, NULL);
    functions = ir_join(functions, c);
}
static void print_code(FILE *stream, Code code)
{
    for (Quad *q = code.head; q; q = q->next) {
        Type *t = q->type; while (t && t->parent) t = t->parent;
        const char *op = q->op, *result = q->result, *arg2 = q->arg2;
        if (strcmp(op, "func") == 0) result = type_name(t);
        if (strcmp(op, "recv") == 0) arg2 = type_name(t);
        if (t && t->mask == T_VOID && strcmp(op, "call") == 0) result = NULL;
        if (t && strcmp(op, "/") == 0) op = t->mask == T_INT ? "/int" : "/decimal";
        if (t && t->mask == T_STRING && strcmp(op, "==") == 0) op = "==str";
        if (t && t->mask == T_STRING && strcmp(op, "!=") == 0) op = "!=str";
        fprintf(stream, "(%s, %s, %s, %s)\n", op, q->arg1 ? q->arg1 : "_",
                arg2 ? arg2 : "_", result ? result : "_");
    }
}
void ir_print(FILE *stream)
{
    Code program = quad("globals", NULL, NULL, NULL, NULL);
    program = ir_join(program, globals);
    EMIT(program, "endglobals", NULL, NULL, NULL, NULL);
    program = ir_join(program, functions);
    if (!active()) return;
    fputs("Quadruplas:\n", stream);
    print_code(stream, program);
}

```

### src/main.c

```text
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "parser.tab.h"
#include "support.h"
#include "symbols.h"
#include "ir.h"

void print_lexeme(FILE *stream, const char *text, int length)
{
    if (!text || length == 0) {
        fputs("<EOF>", stream);
        return;
    }
    fputc('"', stream);
    for (int i = 0; i < length; ++i) {
        unsigned char ch = (unsigned char) text[i];
        switch (ch) {
            case '\n': fputs("\\n", stream); break;
            case '\r': fputs("\\r", stream); break;
            case '\t': fputs("\\t", stream); break;
            case '\\': fputs("\\\\", stream); break;
            case '"': fputs("\\\"", stream); break;
            default:
                if (ch < 32 || ch == 127) fprintf(stream, "\\x%02X", ch);
                else fputc(ch, stream);
        }
    }
    fputc('"', stream);
}

const char *token_name(int token)
{
    switch (token) {
#define TOKEN_NAME(t) case t: return #t
        TOKEN_NAME(VAR); TOKEN_NAME(FUNC); TOKEN_NAME(IF); TOKEN_NAME(ELSE);
        TOKEN_NAME(WHILE); TOKEN_NAME(FOR); TOKEN_NAME(IN); TOKEN_NAME(STEP);
        TOKEN_NAME(GUARD); TOKEN_NAME(RETURN); TOKEN_NAME(MATCH); TOKEN_NAME(DEFAULT);
        TOKEN_NAME(TRUE); TOKEN_NAME(FALSE); TOKEN_NAME(NULL_LIT);
        TOKEN_NAME(ID_GLOBAL); TOKEN_NAME(ID_LOCAL); TOKEN_NAME(ID_FUNCAO);
        TOKEN_NAME(INT_LITERAL); TOKEN_NAME(FLOAT_LITERAL); TOKEN_NAME(STRING_LITERAL);
        TOKEN_NAME(EQ); TOKEN_NAME(NE); TOKEN_NAME(LE); TOKEN_NAME(GE);
        TOKEN_NAME(AND); TOKEN_NAME(OR); TOKEN_NAME(ARROW); TOKEN_NAME(RANGE);
#undef TOKEN_NAME
        case '=': return "ASSIGN";
        case '+': return "PLUS";
        case '-': return "MINUS";
        case '*': return "STAR";
        case '/': return "SLASH";
        case '%': return "MOD";
        case '<': return "LT";
        case '>': return "GT";
        case '!': return "NOT";
        case '(': return "LPAREN";
        case ')': return "RPAREN";
        case '{': return "LBRACE";
        case '}': return "RBRACE";
        case ',': return "COMMA";
        case ';': return "SEMICOLON";
        default: return "INVALID";
    }
}

static void usage(FILE *stream)
{
    fputs("Uso: cplus arquivo.cplus\n"
          "     cplus --syntax arquivo.cplus\n"
          "     cplus --tokens arquivo.cplus\n"
          "     cplus --help\n"
          "Sem opcao: verifica o programa e mostra quadruplas.\n"
          "--syntax: verifica somente lexico e sintaxe (TP1).\n", stream);
}

int main(int argc, char **argv)
{
    int tokens_only = 0;
    int syntax_only = 0;
    const char *path;
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        usage(stdout);
        return 0;
    }
    if (argc == 3 && (strcmp(argv[1], "--tokens") == 0 || strcmp(argv[1], "--syntax") == 0)) {
        tokens_only = strcmp(argv[1], "--tokens") == 0;
        syntax_only = strcmp(argv[1], "--syntax") == 0;
        path = argv[2];
    } else if (argc == 2 && argv[1][0] != '-') {
        path = argv[1];
    } else {
        usage(stderr);
        return 3;
    }

    struct stat info;
    if (stat(path, &info) != 0) {
        fprintf(stderr, "Erro de arquivo: %s: ", path);
        perror(NULL);
        return 3;
    }
    if (!S_ISREG(info.st_mode)) {
        fprintf(stderr, "Erro de arquivo: '%s' nao e um arquivo regular.\n", path);
        return 3;
    }
    yyin = fopen(path, "rb");
    if (!yyin) {
        fprintf(stderr, "Erro de arquivo: %s: ", path);
        perror(NULL);
        return 3;
    }

    ir_begin(!syntax_only && !tokens_only);
    int result = 0;
    if (tokens_only) {
        int token;
        while ((token = yylex()) != 0 && !lexical_error && !memory_error) {
            printf("%d\t%s\t", yylloc.first_line, token_name(token));
            print_lexeme(stdout, yylval.text ? yylval.text : yytext, yyleng);
            putchar('\n');
            /* Sem yyparse, o main é responsável pelo atributo recebido. */
            free(yylval.text);
            yylval.text = NULL;
        }
    } else {
        const char *trace = getenv("CPLUS_TRACE");
        yydebug = trace && strcmp(trace, "1") == 0;
        types_begin(!syntax_only);
        if (symbols_begin(!syntax_only)) result = yyparse();
        if (result == 0) types_finish();
    }
    int input_error = ferror(yyin);
    if (!tokens_only && !syntax_only && !input_error && !result &&
        !lexical_error && !memory_error && !semantic_error) ir_print(stdout);
    fclose(yyin);
    yylex_destroy();
    ir_clear();
    types_clear();
    symbols_clear();

    if (input_error) {
        fputs("Erro de arquivo: falha durante a leitura.\n", stderr);
        return 3;
    }
    if (memory_error) return 3;
    if (lexical_error) return 1;
    if (semantic_error) return 4;
    if (result != 0) return 2;
    if (!tokens_only) {
        puts("Analise lexica concluida.\nAnalise sintatica concluida.");
        if (!syntax_only) puts("Verificacao semantica concluida.");
        puts("Programa reconhecido com sucesso.");
    }
    return 0;
}

```

### Makefile

```text
CC = gcc
FLEX = flex
BISON = bison
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Isrc -Ibuild
BISONFLAGS = -Wall -Wcounterexamples -Werror --report=all

.PHONY: all test clean
all: cplus

build:
	mkdir -p build

# Regra agrupada: ambos os arquivos são produzidos pela mesma chamada (Make >= 4.3).
build/parser.tab.c build/parser.tab.h &: src/parser.y | build
	$(BISON) $(BISONFLAGS) --defines=build/parser.tab.h -o build/parser.tab.c $<

build/lex.yy.c: src/lexer.l build/parser.tab.h | build
	$(FLEX) -o $@ $<

cplus: build/parser.tab.c build/lex.yy.c src/main.c src/support.h src/symbols.c src/symbols.h src/types.c src/types.h src/ir.c src/ir.h
	$(CC) $(CPPFLAGS) $(CFLAGS) build/parser.tab.c build/lex.yy.c src/main.c src/symbols.c src/types.c src/ir.c $(LDFLAGS) -o $@

test: cplus
	bash tests/run_tests.sh

# Somente artefatos gerados conhecidos; nunca apaga fontes ou documentação.
clean:
	rm -f cplus cplus.exe build/parser.tab.c build/parser.tab.h build/parser.output build/lex.yy.c

```

### tests/run_tests.sh

```text
#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
compiler=${1:-./cplus}
total=0
failures=0

# Conferir o resultado e, quando indicado, um trecho do diagnóstico.
check() {
    local expected=$1 message=$2 status=0 output
    shift 2
    output=$("$compiler" "$@" 2>&1) || status=$?
    total=$((total + 1))
    if [[ "$status" -eq "$expected" && "$output" == *"$message"* ]]; then
        printf 'OK   %s\n' "$*"
    else
        printf 'ERRO %s (esperado %s, recebido %s)\n%s\n' "$*" "$expected" "$status" "$output"
        failures=$((failures + 1))
    fi
}

for file in codigosExemplos/*.cplus tests/validos/*.cplus; do
    check 0 '' --syntax "$file"
    check 0 '' --tokens "$file"
done
for file in tests/invalidos_lexicos/*.cplus; do
    check 1 'Erro lexico' --syntax "$file"
    check 1 'Erro lexico' --tokens "$file"
done
for file in tests/invalidos_sintaticos/*.cplus; do
    check 2 'Erro sintatico' --syntax "$file"
done
for file in tests/semanticos/validos/*.cplus; do
    check 0 'Verificacao semantica concluida.' "$file"
done
for file in tests/semanticos/invalidos/*.cplus; do
    check 0 '' --syntax "$file"
done

check 4 "linha 2: variavel 'quantidade' nao declarada" tests/semanticos/invalidos/N01_uso_antes.cplus
check 4 "linha 3: 'x' ja declarado neste escopo (linha 2)" tests/semanticos/invalidos/N02_duplicidade.cplus
check 4 "linha 2: 'x' ja declarado neste escopo (linha 1)" tests/semanticos/invalidos/N03_parametro_local.cplus
check 4 "linha 1: 'x' ja declarado neste escopo (linha 1)" tests/semanticos/invalidos/N04_parametros_repetidos.cplus
check 4 "linha 3: variavel 'interno' nao declarada" tests/semanticos/invalidos/N05_fora_do_escopo.cplus
check 4 "linha 2: funcao 'calcularValor' nao declarada" tests/semanticos/invalidos/N06_funcao_posterior.cplus
check 4 "linha 1: variavel 'TOTAL' nao declarada" tests/semanticos/invalidos/N07_auto_inicializacao.cplus
check 4 "linha 2: variavel 'i' nao declarada" tests/semanticos/invalidos/N08_contador.cplus
check 4 "linha 2: 'calcularValor' ja declarado neste escopo (linha 1)" tests/semanticos/invalidos/N09_funcao_repetida.cplus
check 4 "linha 2: variavel 'TOTAL' nao declarada" tests/semanticos/invalidos/N10_global_posterior.cplus

check 0 'Verificacao semantica concluida.' codigosExemplos/sintaxeMinima.cplus
check 4 'incompativ' codigosExemplos/versaoCompleta.cplus
check 4 'incompativ' tests/validos/V09_literais.cplus
for file in tests/tipos/validos/*.cplus; do
    check 0 'Verificacao semantica concluida.' "$file"
done
for file in tests/tipos/invalidos/*.cplus; do
    check 4 'Erro semantico' "$file"
    check 0 '' --syntax "$file"
done

for file in tests/ir/*.cplus; do
    status=0
    output=$("$compiler" "$file" 2>&1) || status=$?
    actual=$(printf '%s\n' "$output" | sed -n '/^(/p')
    expected=$(cat "${file%.cplus}.expected")
    total=$((total + 1))
    if [[ "$status" -eq 0 && "$actual" == "$expected" ]]; then
        printf 'OK   IR %s\n' "$file"
    else
        printf 'ERRO IR %s\n%s\n' "$file" "$output"
        failures=$((failures + 1))
    fi
done
printf '\n%s verificacoes; %s falhas.\n' "$total" "$failures"
[ "$failures" -eq 0 ]

```
