# C+ - Guia de estudo linha a linha

Edição de 15/10/2026.

# 1. Como estudar este guia

Este material explica a implementação atual da linguagem C+ para o Trabalho Prático I de Compiladores. Foi preparado em 15/10/2026 a partir dos arquivos reais do projeto e do enunciado TP1.pdf. Seu objetivo é permitir acompanhar o código no editor, reconstruir a gramática no caderno e apresentar o trabalho no laboratório.

O projeto é um reconhecedor: verifica se a entrada tem tokens e estrutura sintática válidos. Não executa as funções C+, não calcula expressões, não constrói uma árvore sintática explícita e não verifica tipos, declarações prévias ou compatibilidade de argumentos. A mensagem de sucesso diz que a forma foi aceita, não que o programa faria a coisa certa se fosse executado.

## Um percurso em quatro sessões

- Sessão 1: leia o lexer com o arquivo src/lexer.l aberto. Para cada regex, invente um exemplo aceito e um rejeitado.
- Sessão 2: acompanhe main.c. Marque quem abre o arquivo, quem chama yyparse e quem chama yylex em cada modo.
- Sessão 3: faça o capítulo da gramática no caderno, na ordem proposta. Depois relacione cada regra ao parser.y linha a linha.
- Sessão 4: compile, rode um exemplo válido, um erro léxico, um erro sintático e o modo de tokens. Treine explicar o resultado antes de executar.

## Convenções de leitura

L001, L002 etc. identificam as linhas físicas dos fontes atuais. Trechos longos podem ocupar mais de uma linha visual no PDF; a continuação tem margem vazia e não muda o número da linha original. Linhas vazias só separam blocos. O documento comenta todas as linhas não vazias dos três fontes principais, incluindo diretivas, regras, ações e fechamentos.

Token é a categoria reconhecida, como ID_GLOBAL. Lexema é o texto concreto, como TOTAL. Uma regex descreve caracteres; uma produção da gramática descreve sequências de tokens e não terminais. Confundir essas duas camadas é uma fonte comum de dúvida.

Quando aparecer uma regra com ->, leia "pode ser formado por". O símbolo | separa alternativas. A palavra VAZIO representa a sequência vazia: não é escrita no programa. Nos fontes Bison, a mesma ideia aparece como %empty. Terminais nomeados estão em maiúsculas; os não terminais têm nomes descritivos em minúsculas.

## O que foi conferido nesta edição

O lexer tem 95 linhas, o main tem 134 e o parser tem 124. O parser define 38 não terminais. A compilação com Bison, Flex e GCC passou; os dez arquivos de entrada existentes e os modos auxiliares foram verificados, totalizando 15 execuções com os resultados esperados. Os detalhes ficam no capítulo de execução.

Este é um documento novo e independente do diário anterior. Os fontes da linguagem foram preservados. Mudanças posteriores nos arquivos podem deslocar a numeração; use a data e as referências desta edição para comparar.

# 2. Lexer: caracteres, regexes e estados

O arquivo src/lexer.l é a especificação escrita por nós. O Flex transforma essa especificação em build/lex.yy.c, que contém o scanner em C e a função yylex. O arquivo gerado é maior porque inclui o mecanismo de leitura e reconhecimento; não é necessário explicar suas milhares de linhas para explicar as regras autorais.

## Como ler uma regra Flex

```text
padrão                      { ação em C }
"var"                       { return VAR; }
```

O padrão encontra texto na posição atual da entrada. A ação decide o que fazer: ignorar, mudar de estado, acumular mais texto, emitir erro ou devolver um token. Um return encerra a chamada atual de yylex. Uma ação vazia consome o texto e continua procurando um token dentro da mesma chamada.

O Flex escolhe primeiro a regra que reconhece a maior quantidade de caracteres. Se houver empate, vence a que aparece antes no arquivo. Isso explica por que var vira palavra reservada, varx vira identificador e 12abc vira erro de palavra malformada. Colocar uma regra antes não faz uma correspondência menor vencer uma maior.

## Vocabulário mínimo das regexes

- [a-z]: um caractere do intervalo de letras minúsculas ASCII.
- [A-Z0-9_]: uma letra maiúscula, um dígito ou um sublinhado.
- [^...]: um caractere que não pertença à classe indicada.
- *: zero ou mais repetições do elemento anterior.
- +: uma ou mais repetições do elemento anterior.
- (a|b): alternativa entre a e b.
- {DIGIT}: expansão de uma definição nomeada; não é a mesma coisa que um bloco de ação C.
- "texto": texto literal em um padrão Flex.
- \.: um ponto literal; . sem escape reconhece qualquer caractere, exceto LF por padrão.
- <STR>: aplica a regra somente no estado STR; não é parte do texto da entrada.
- <<EOF>>: regra especial de fim de entrada; não é a palavra EOF no arquivo.

## O papel dos estados

```text
INITIAL -- encontra /* --> COMMENT -- encontra */ --> INITIAL
INITIAL -- encontra "  --> STR     -- encontra "  --> INITIAL
```

Dentro de STR, uma aspa escapada faz parte do conteúdo e não encerra a string. Dentro de COMMENT, aspas não iniciam strings. Isso acontece porque %x cria estados exclusivos e cada grupo possui suas próprias regras. Ao final de uma string, yymore faz yytext conter o lexema acumulado, incluindo as aspas; o lexer não interpreta o valor dos escapes.

## Leitura completa de src/lexer.l

### L001

```text
001 | %option noyywrap nodefault yylineno nounput noinput never-interactive
```

Configura o scanner. noyywrap: não chama yywrap no fim do arquivo; não é necessário ligar a biblioteca libfl só para essa função. nodefault: remove a regra implícita que copiaria caracteres não reconhecidos para a saída. yylineno: mantém a contagem de linhas, iniciada em 1. nounput e noinput: não geram as funções auxiliares unput e input, que não usamos. never-interactive: assume leitura não interativa, adequada aos arquivos que o main aceita. São opções de geração, não regexes.

### L002

```text
002 | %x STR COMMENT
```

Declara STR e COMMENT como estados exclusivos (%x). Esses nomes foram escolhidos pelo autor; não são estados nativos para strings ou comentários. Enquanto um deles estiver ativo, as regras comuns sem prefixo de estado ficam inativas. INITIAL é o estado inicial fornecido pelo Flex. Entrar e sair de cada estado é responsabilidade das ações BEGIN.

### L004

```text
004 | %{
```

Abre o bloco de código C que o Flex copiará para o scanner gerado. Não é uma regra de reconhecimento.

### L005

```text
005 | #include "parser.tab.h"
```

Importa os códigos dos tokens e a interface de localização gerados pelo Bison. O lexer precisa conhecer, por exemplo, o número representado por VAR para retorná-lo ao parser.

### L006

```text
006 | #include "support.h"
```

Importa as declarações compartilhadas, como print_lexeme, usada no diagnóstico de erro.

### L008

```text
008 | int lexical_error = 0;
```

Define a variável global lexical_error e começa sem erro. Ela é nossa, não uma variável automática do Flex. O main e yyerror consultam essa mesma variável por meio da declaração extern em support.h.

### L009

```text
009 | static int opening_line = 1;
```

Guarda a linha em que uma string ou comentário foi aberto. Isso permite apontar o início do trecho quando falta o fechamento. static torna a variável interna a esta unidade de compilação. Ela persiste entre chamadas a yylex.

### L010

```text
010 | static int fail_lexically(const char *message, int line);
```

Declara antecipadamente a função auxiliar de erro, implementada nas linhas 87-95. O retorno inteiro permite devolver o token INVALID. const char *message é a mensagem; line é a linha que deve ser mostrada.

### L012-L013

```text
012 | #define YY_USER_ACTION \
013 |     yylloc.first_line = yylloc.last_line = yylineno;
```

Define YY_USER_ACTION, um ponto de extensão do Flex executado antes das ações das regras reconhecidas. A barra invertida ao final da linha 12 continua a macro na próxima linha C; não é uma regex. A atribuição encadeada coloca yylineno nos campos first_line e last_line de yylloc. Não há rastreamento próprio de colunas. Na conclusão da string, first_line é corrigida com opening_line. EOF tem tratamento explícito na linha 83.

### L014

```text
014 | %}
```

Fecha o bloco C iniciado por %{.

### L016

```text
016 | DIGIT       [0-9]
```

DIGIT é uma definição reutilizável: [0-9] reconhece um único algarismo ASCII. As chaves em {DIGIT}, usadas depois, expandem essa definição. Sozinha, esta linha não retorna um token.

### L017

```text
017 | VERB        (aplicar|arredondar|atualizar|avaliar|buscar|calcular|configurar|converter|criar|definir|dividir|emitir|exibir|executar|filtrar|formatar|gerar|incrementar|iniciar|ler|limpar|multiplicar|normalizar|obter|processar|registrar|remover|salvar|selecionar|somar|validar|verificar)
```

VERB é uma lista finita de prefixos verbais aceitos, agrupados por parênteses e separados por |, que significa alternativa. Não é um detector linguístico de verbos em português. calcular e exibir estão na lista; inventar não está. A escolha torna objetiva a convenção de nomes exigida pelo trabalho. Um verbo real fora da lista não recebe tratamento especial.

### L018

```text
018 | FUNCTION    {VERB}[A-Z][a-zA-Z0-9_]*
```

FUNCTION começa com um prefixo da lista VERB, exige uma letra maiúscula [A-Z] logo depois e permite zero ou mais letras ASCII, dígitos ou sublinhados no restante. O * significa zero ou mais repetições. calcularSoma e calcularX2 são aceitos. calcular sozinho não é ID_FUNCAO; vira ID_LOCAL. inventarCoisa cai na regra de nome malformado. Não há verificação de significado ou de infinitivo além da lista.

### L019

```text
019 | GLOBAL      [A-Z][A-Z0-9_]*
```

GLOBAL exige uma letra maiúscula inicial. Depois aceita zero ou mais letras maiúsculas, dígitos ou sublinhados. TOTAL, TAXA2 e LIMITE_MAX são exemplos. _TOTAL e Total não atendem a essa definição. O nome classifica o token; a posição permitida para a declaração é decidida pelo parser.

### L020

```text
020 | LOCAL       [a-z][a-z0-9_]*
```

LOCAL exige uma letra minúscula inicial. Depois aceita letras minúsculas, dígitos e sublinhados. valor, x2 e preco_atual são exemplos; precoAtual não é. Os intervalos a-z não incluem letras acentuadas.

### L021

```text
021 | WORD        [A-Za-z0-9_]+
```

WORD aceita uma ou mais letras ASCII, dígitos ou sublinhados, sem exigir uma convenção específica. É a rede de captura de palavras/números malformados: 12abc, _x e precoAtual. Por estar depois das regras válidas na seção de ações, perde os empates para elas, mas ganha quando consegue consumir uma palavra inválida mais longa.

### L023

```text
023 | %%
```

Primeiro %%: termina a seção de definições e inicia a seção de regras. Cada regra associa um padrão a uma ação C.

### L025

```text
025 | [ \t\r\n]+                {}
```

A classe contém espaço, tabulação, retorno de carro e quebra de linha; + exige um ou mais desses caracteres. A ação vazia {} consome o trecho sem retornar token. O scanner continua procurando. yylineno acompanha as quebras de linha; não é preciso incrementar manualmente.

### L026

```text
026 | "//"[^\r\n]*              {}
```

Reconhece o texto literal // e depois zero ou mais caracteres que não sejam CR nem LF. O ^ no início da classe nega a classe; não significa início de linha ali. Ignora o comentário e deixa o fim de linha para a regra de espaços. As aspas no padrão Flex delimitam texto literal; não fazem parte do comentário reconhecido.

### L027

```text
027 | "/*"                      { opening_line = yylineno; BEGIN(COMMENT); }
```

Ao encontrar /* no estado inicial, memoriza a linha de abertura e entra em COMMENT. Não retorna token. O comentário de bloco é consumido por regras próprias até */ ou EOF. Comentários de bloco aninhados não são implementados.

### L028

```text
028 | <COMMENT>"*/"             { BEGIN(INITIAL); }
```

Somente em COMMENT, */ encerra o comentário e volta ao estado INITIAL. Não é token da linguagem.

### L029

```text
029 | <COMMENT>[^*\n]+          {}
```

Somente em COMMENT, consome uma sequência de caracteres diferentes de asterisco e LF. A exclusão do asterisco permite que */ seja reconhecido pela regra de fechamento; a exclusão de LF separa as quebras de linha. Barras, aspas e palavras dentro do comentário não são analisadas como código.

### L030

```text
030 | <COMMENT>"*"              {}
```

Consome um asterisco isolado dentro de COMMENT. Se o texto começar por */, a regra de fechamento consome dois caracteres e vence esta regra de um caractere, pela regra do maior casamento.

### L031

```text
031 | <COMMENT>\n               {}
```

Consome LF dentro do comentário. O Flex atualiza yylineno por causa de %option yylineno. A ação vazia não interrompe a leitura.

### L032

```text
032 | <COMMENT><<EOF>>          { return fail_lexically("comentario nao fechado", opening_line); }
```

EOF no estado COMMENT indica que faltou */. A função de erro recebe opening_line, para informar onde o comentário começou, e seu retorno INVALID é devolvido ao chamador de yylex.

### L034

```text
034 | \"                        { opening_line = yylineno; BEGIN(STR); yymore(); }
```

Uma aspa dupla no estado INITIAL começa uma string. Salva a linha, entra em STR e chama yymore. Essa chamada pede ao scanner que mantenha o texto já reconhecido e anexe o próximo trecho a yytext. Assim o token final inclui as aspas e todo o conteúdo.

### L035

```text
035 | <STR>[^"\\\r\n]+          { yymore(); }
```

Em STR, reconhece um ou mais caracteres que não sejam aspas, barra invertida, CR ou LF. Esse é o conteúdo comum da string. yymore acumula o trecho. Espaços, @ e palavras reservadas são texto comum aqui, pois o estado é exclusivo.

### L036

```text
036 | <STR>\\[\\"ntr]           { yymore(); }
```

Em STR, o primeiro par de barras da regex representa uma barra invertida literal. A classe seguinte aceita outra barra, aspas ou as letras n, t e r. Portanto os escapes permitidos são barra-barra, barra-aspa, barra-n, barra-t e barra-r. yymore preserva o texto original; não converte barra-n em uma quebra de linha real nem calcula o valor da string.

### L037

```text
037 | <STR>\"                   {
```

Encontra a aspa dupla de fechamento enquanto STR está ativo e abre uma ação C de várias linhas. A regra de escape vence para uma aspa precedida por barra porque reconhece os dois caracteres juntos, a partir da barra.

### L038

```text
038 |                               BEGIN(INITIAL);
```

Volta a INITIAL, para que o próximo token seja analisado pelas regras normais.

### L039

```text
039 |                               yylloc.first_line = opening_line;
```

Registra como início do token a linha da aspa de abertura, guardada anteriormente.

### L040

```text
040 |                               return STRING_LITERAL;
```

Retorna STRING_LITERAL. Só agora a string completa produz um token; os pedaços anteriores apenas acumularam texto. O retorno encerra esta chamada de yylex, não a análise inteira.

### L041

```text
041 |                           }
```

Fecha a ação C da regra de aspa final.

### L042

```text
042 | <STR>\\[^\\"ntr\r\n]      { return fail_lexically("escape invalido na string", opening_line); }
```

Reconhece uma barra invertida seguida de um caractere fora da lista permitida: não pode ser barra, aspa, n, t, r, CR ou LF. Exemplo: barra-q. Nesse caso, o escape tem um segundo caractere, mas ele é inválido. A exclusão de CR/LF faz com que barra seguida de fim de linha seja tratada pela regra de escape incompleto.

### L043

```text
043 | <STR>\\                   { return fail_lexically("escape incompleto na string", opening_line); }
```

Reconhece apenas uma barra invertida dentro de STR quando nenhuma regra de dois caracteres consegue consumi-la. Exemplos: barra imediatamente antes de EOF ou de uma quebra de linha literal. Emite escape incompleto. Não rouba escapes válidos, porque eles têm comprimento dois e vencem.

### L044

```text
044 | <STR>[\r\n]               { return fail_lexically("quebra de linha literal na string", opening_line); }
```

Reconhece um CR ou LF literal dentro da string, sem que a regra anterior já tenha produzido erro. A linguagem exige que a string fique em uma linha física. Escrever os dois caracteres barra-n é permitido; inserir uma quebra real é diferente.

### L045

```text
045 | <STR><<EOF>>              { return fail_lexically("string nao fechada", opening_line); }
```

EOF em STR indica que faltou a aspa final. Exemplo: abrir aspas, escrever abc e terminar o arquivo. Se o último caractere for uma barra, a regra de escape incompleto pode produzir o erro antes de chegar a esta regra.

### L047

```text
047 | "var"                     { return VAR; }
```

O lexema exato var retorna VAR, usado nas declarações. Em empate com LOCAL, esta regra vence por aparecer antes. varx, por ser mais longo, é um identificador local.

### L048

```text
048 | "func"                    { return FUNC; }
```

O lexema func retorna FUNC, que introduz declarações de funções.

### L049

```text
049 | "if"                      { return IF; }
```

O lexema if retorna IF, que introduz a condicional.

### L050

```text
050 | "else"                    { return ELSE; }
```

O lexema else retorna ELSE, usado tanto na alternativa de if quanto na forma restrita de guard.

### L051

```text
051 | "while"                   { return WHILE; }
```

O lexema while retorna WHILE, que introduz a repetição por condição.

### L052

```text
052 | "for"                     { return FOR; }
```

O lexema for retorna FOR, que introduz a repetição por intervalo.

### L053

```text
053 | "in"                      { return IN; }
```

O lexema in retorna IN, que separa a variável e o intervalo do for.

### L054

```text
054 | "step"                    { return STEP; }
```

O lexema step retorna STEP, que introduz o passo opcional do for.

### L055

```text
055 | "guard"                   { return GUARD; }
```

O lexema guard retorna GUARD. Sua combinação com condição, else e return será verificada pelo parser.

### L056

```text
056 | "return"                  { return RETURN; }
```

O lexema return retorna RETURN. Não encerra o programa C que implementa o lexer; o return C da ação apenas devolve o token chamado RETURN.

### L057

```text
057 | "match"                   { return MATCH; }
```

O lexema match retorna MATCH, usado na expressão de seleção por casos.

### L058

```text
058 | "default"                 { return DEFAULT; }
```

O lexema default retorna DEFAULT, usado no caso obrigatório final do match.

### L059

```text
059 | "true"                    { return TRUE; }
```

O lexema true retorna TRUE, uma das formas de literal.

### L060

```text
060 | "false"                   { return FALSE; }
```

O lexema false retorna FALSE, outra forma de literal.

### L061

```text
061 | "null"                    { return NULL_LIT; }
```

O lexema null retorna NULL_LIT. O nome evita confundir o token da linguagem com NULL usado em C.

### L062

```text
062 | "break"|"continue"|"defer" { return fail_lexically("palavra reservada para recurso nao suportado", yylineno); }
```

break, continue e defer são explicitamente rejeitados no estado normal. Não viram identificadores locais, embora tenham letras minúsculas. Dentro de uma string ou comentário, as regras desses estados é que se aplicam. A rejeição é uma decisão de escopo da linguagem atual.

### L064

```text
064 | {DIGIT}+\.{DIGIT}+        { return FLOAT_LITERAL; }
```

Um decimal exige um ou mais dígitos, um ponto literal e um ou mais dígitos. O ponto está escapado porque . sozinho é um padrão amplo no Flex. 2.5 é aceito; .5 e 5. não formam FLOAT_LITERAL. Não há notação exponencial. O sinal negativo é um token separado, tratado pela gramática.

### L065

```text
065 | {DIGIT}+                  { return INT_LITERAL; }
```

Um ou mais dígitos retornam INT_LITERAL. 0, 42 e 001 são aceitos. O lexer não converte a sequência para um inteiro C nem verifica estouro numérico neste projeto.

### L066

```text
066 | {FUNCTION}                { return ID_FUNCAO; }
```

Aplica a definição FUNCTION e retorna ID_FUNCAO. Vem antes de WORD para ganhar os empates com nomes válidos.

### L067

```text
067 | {GLOBAL}                  { return ID_GLOBAL; }
```

Aplica GLOBAL e retorna ID_GLOBAL. A regex não sabe se o nome já foi declarado nem onde ele será usado.

### L068

```text
068 | {LOCAL}                   { return ID_LOCAL; }
```

Aplica LOCAL e retorna ID_LOCAL. Palavras reservadas vencem em empate porque foram listadas antes.

### L069

```text
069 | {WORD}                    { return fail_lexically("identificador ou numero malformado", yylineno); }
```

Se uma sequência inteira casa com WORD e não foi reconhecida por uma regra válida de mesmo comprimento ou maior, sinaliza nome ou número malformado. Em 12abc, WORD casa cinco caracteres e INT_LITERAL apenas dois; por isso a regra de erro vence. Não há tentativa automática de separar essa palavra em 12 e abc.

### L071

```text
071 | "++"|"--"|"|>"            { return fail_lexically("operador nao suportado", yylineno); }
```

Rejeita as sequências contíguas ++, -- e |>. Elas foram deixadas fora do projeto. Pela regra do maior casamento, -- é erro mesmo que dois sinais de menos separados por espaço possam participar de expressões como x - -1. Pipeline e defer não estão implementados.

### L072

```text
072 | "=="                      { return EQ; }
```

Reconhece == como um único token EQ, diferente de dois tokens de atribuição.

### L073

```text
073 | "!="                      { return NE; }
```

Reconhece != como NE, o operador de diferença.

### L074

```text
074 | "<="                      { return LE; }
```

Reconhece <= como LE, menor ou igual.

### L075

```text
075 | ">="                      { return GE; }
```

Reconhece >= como GE, maior ou igual.

### L076

```text
076 | "&&"                      { return AND; }
```

Reconhece && como AND. Um & isolado não está na lista de símbolos simples e será erro.

### L077

```text
077 | "||"                      { return OR; }
```

Reconhece || como OR. Dentro das aspas do padrão, as barras verticais são literais, não alternativas de regex.

### L078

```text
078 | "=>"                      { return ARROW; }
```

Reconhece => como ARROW, separador entre um caso e sua expressão no match.

### L079

```text
079 | ".."                      { return RANGE; }
```

Reconhece .. como RANGE, separador dos limites do for. Em 1..3, o decimal não casa porque exige dígito logo depois do primeiro ponto; os tokens são INT_LITERAL, RANGE e INT_LITERAL.

### L080

```text
080 | [=+*/%<>!(){};,\-]        { return (unsigned char) yytext[0]; }
```

A classe reúne operadores e delimitadores de um caractere. O hífen está escapado para não definir um intervalo dentro da classe. Retorna o código do byte em yytext[0], convertido para unsigned char. Por isso a gramática pode escrever '+' ou ';' diretamente, sem um %token nomeado para cada um.

### L082

```text
082 | .                         { return fail_lexically("caractere inesperado", yylineno); }
```

O ponto sozinho reconhece qualquer caractere, exceto LF por padrão. Como espaços e LF já têm regra, este é o diagnóstico de caractere inesperado, como @ fora de string/comentário. Deve vir depois das regras válidas: em empates de comprimento um, a primeira regra vence. Em STR e COMMENT, por serem exclusivos, esta regra comum não fica ativa.

### L083

```text
083 | <<EOF>>                   { yylloc.first_line = yylloc.last_line = yylineno; return 0; }
```

No EOF do estado normal, ajusta a localização para a linha atual e retorna 0. Esse zero informa fim da entrada ao parser ou ao laço de --tokens. Os estados STR e COMMENT têm suas próprias regras de EOF com erro.

### L085

```text
085 | %%
```

Segundo %%: termina a seção de regras. O restante é código C auxiliar copiado para o scanner gerado.

### L087

```text
087 | static int fail_lexically(const char *message, int line)
```

Define a função auxiliar anunciada na linha 10. static limita seu acesso a esta unidade de compilação; int é o tipo do token de erro retornado.

### L088

```text
088 | {
```

Abre o corpo da função de erro.

### L089

```text
089 |     lexical_error = 1;
```

Marca a ocorrência de erro léxico para que main retorne 1 e yyerror não imprima um segundo diagnóstico sintático para a mesma causa.

### L090

```text
090 |     yylloc.first_line = line;
```

Atualiza a linha inicial do erro, que pode ser a abertura de uma string/comentário em vez da linha em que a falha foi descoberta.

### L091

```text
091 |     fprintf(stderr, "Erro lexico na linha %d: %s; proximo de ", line, message);
```

Imprime em stderr a linha e a descrição do problema. %d recebe line; %s recebe message.

### L092

```text
092 |     print_lexeme(stderr, yytext, yyleng);
```

Mostra o texto disponível em yytext de forma escapada e legível. Em strings acumuladas com yymore, pode incluir mais do que o último caractere. Esse trecho é uma pista de localização, não um extrato garantido de todo comentário malformado.

### L093

```text
093 |     fputs(".\n", stderr);
```

Acrescenta ponto final e quebra de linha.

### L094

```text
094 |     return INVALID;
```

Retorna INVALID. O parser não possui produção que aceite esse token; no modo --tokens, lexical_error interrompe o laço. A função não chama exit: o controle volta ao chamador, permitindo a limpeza feita no main.

### L095

```text
095 | }
```

Fecha a função auxiliar e o arquivo.


## Exercícios de mesa: qual regra vence?

- var: palavra reservada e LOCAL reconhecem três caracteres; a palavra reservada vem antes e retorna VAR.
- varx: LOCAL reconhece quatro caracteres; a regra literal var só reconhece três. Resultado: ID_LOCAL.
- calcularSoma: FUNCTION e WORD reconhecem tudo. FUNCTION aparece antes na seção de regras e retorna ID_FUNCAO.
- precoAtual: LOCAL só reconheceria preco; WORD reconhece a palavra inteira. Resultado: erro léxico.
- 1..3: inteiro 1, intervalo .. e inteiro 3. Não há decimal com dois pontos.
- 5.: o inteiro 5 é reconhecido e o ponto isolado causa erro. A regex decimal exige dígito depois do ponto.
- "@ defer |>": o conteúdo é uma string válida; as regras de erro para @, defer e |> não se aplicam em STR.
- x--1: -- é rejeitado; x - -1 tem dois tokens de menos separados por espaço e pode formar uma expressão.

Para um erro de string, faça quatro entradas distintas no caderno: uma com barra-q, uma terminando logo após a barra, uma com uma quebra de linha real e uma chegando a EOF sem aspas finais. Associe-as às linhas 42, 43, 44 e 45. Se a barra estiver imediatamente antes de uma quebra real, a regra de escape incompleto da linha 43 pode disparar antes da regra de quebra literal.

# 3. Main: condução da análise, linha a linha

O main é a interface executável do reconhecedor. Ele recebe argumentos, abre o arquivo, escolhe o modo, libera recursos e informa o resultado. As funções auxiliares antes de main servem para mostrar texto e instruções de uso; a execução não começa nelas.

No modo normal, main chama yyparse uma vez. O parser chama yylex quando precisa de outro token. O scanner lê a entrada indicada por yyin e mantém sua posição e seu buffer entre chamadas. No modo --tokens, o main chama yylex diretamente em um laço e não chama yyparse.

```text
Modo normal:   main -> yyparse -> yylex -> leitura de yyin
Modo --tokens: main -> yylex   -> leitura de yyin
```

## Leitura completa de src/main.c

### L001

```text
001 | #include <stdio.h>
```

stdio.h declara operações de entrada/saída, FILE, stdout e stderr.

### L002

```text
002 | #include <stdlib.h>
```

stdlib.h declara getenv, usado para consultar CPLUS_TRACE.

### L003

```text
003 | #include <string.h>
```

string.h declara strcmp, usado para comparar strings; resultado zero significa igualdade.

### L004

```text
004 | #include <sys/stat.h>
```

sys/stat.h fornece struct stat, stat e a verificação S_ISREG no ambiente de compilação do projeto.

### L005

```text
005 | #include "parser.tab.h"
```

parser.tab.h é gerado pelo Bison; declara tokens, yyparse e a interface de localização/depuração configurada no parser.

### L006

```text
006 | #include "support.h"
```

support.h declara os elementos compartilhados, incluindo yyin, yytext, yyleng, lexical_error, yylex e as funções auxiliares.

### L008

```text
008 | void print_lexeme(FILE *stream, const char *text, int length)
```

define uma função sem valor de retorno. stream é o destino da impressão; text aponta para o texto; length indica quantos bytes imprimir. const impede modificar esse texto por meio desse ponteiro.

### L009

```text
009 | {
```

abre o corpo da função.

### L010

```text
010 |     if (!text || length == 0) {
```

verifica ponteiro nulo ou tamanho zero. ! significa negação; || significa OU lógico.

### L011

```text
011 |         fputs("<EOF>", stream);
```

nesses casos, imprime o marcador <EOF>. A função não consulta o arquivo para detectar EOF; apenas usa essa representação quando recebe texto ausente ou vazio.

### L012

```text
012 |         return;
```

sai apenas desta função, sem encerrar o programa.

### L013

```text
013 |     }
```

fecha o if.

### L014

```text
014 |     fputc('"', stream);
```

imprime uma aspa de abertura na representação do lexema.

### L015

```text
015 |     for (int i = 0; i < length; ++i) {
```

percorre os índices de zero até length menos um; ++i incrementa o índice a cada volta.

### L016

```text
016 |         unsigned char ch = (unsigned char) text[i];
```

obtém o byte atual como unsigned char, evitando valores negativos na classificação dos bytes.

### L017

```text
017 |         switch (ch) {
```

escolhe como exibir o byte atual com switch.

### L018

```text
018 |             case '\n': fputs("\\n", stream); break;
```

representa uma quebra de linha real pelos dois caracteres visíveis barra invertida e n; break encerra o switch desta iteração.

### L019

```text
019 |             case '\r': fputs("\\r", stream); break;
```

representa retorno de carro como barra invertida e r.

### L020

```text
020 |             case '\t': fputs("\\t", stream); break;
```

representa tabulação como barra invertida e t.

### L021

```text
021 |             case '\\': fputs("\\\\", stream); break;
```

representa uma barra invertida por duas barras invertidas visíveis.

### L022

```text
022 |             case '"': fputs("\\\"", stream); break;
```

representa uma aspa por barra invertida seguida de aspa, distinguindo-a das aspas externas da representação.

### L023

```text
023 |             default:
```

trata os demais bytes.

### L024

```text
024 |                 if (ch < 32 || ch == 127) fprintf(stream, "\\x%02X", ch);
```

bytes menores que 32 ou iguais a 127 são exibidos como barra invertida, x e valor hexadecimal; %02X usa hexadecimal maiúsculo com pelo menos dois dígitos, completando com zero.

### L025

```text
025 |                 else fputc(ch, stream);
```

os outros bytes são impressos diretamente.

### L026-L027

```text
026 |         }
027 |     }
```

fecham switch e for.

### L028

```text
028 |     fputc('"', stream);
```

imprime a aspa de fechamento.

### L029

```text
029 | }
```

fecha a função.

### L031-L032

```text
031 | const char *token_name(int token)
032 | {
```

define e abre uma função que recebe o código inteiro de um token e devolve um ponteiro para seu nome textual.

### L033

```text
033 |     switch (token) {
```

seleciona o caso conforme o token recebido.

### L034

```text
034 | #define TOKEN_NAME(t) case t: return #t
```

define a macro TOKEN_NAME(t). O operador # transforma o argumento da macro em texto: TOKEN_NAME(VAR) expande para case VAR: return "VAR". A expansão ocorre antes da compilação, não durante a análise do programa C+.

### L035

```text
035 |         TOKEN_NAME(VAR); TOKEN_NAME(FUNC); TOKEN_NAME(IF); TOKEN_NAME(ELSE);
```

nomes de VAR, FUNC, IF e ELSE.

### L036

```text
036 |         TOKEN_NAME(WHILE); TOKEN_NAME(FOR); TOKEN_NAME(IN); TOKEN_NAME(STEP);
```

nomes de WHILE, FOR, IN e STEP.

### L037

```text
037 |         TOKEN_NAME(GUARD); TOKEN_NAME(RETURN); TOKEN_NAME(MATCH); TOKEN_NAME(DEFAULT);
```

nomes de GUARD, RETURN, MATCH e DEFAULT.

### L038

```text
038 |         TOKEN_NAME(TRUE); TOKEN_NAME(FALSE); TOKEN_NAME(NULL_LIT);
```

nomes de TRUE, FALSE e NULL_LIT.

### L039

```text
039 |         TOKEN_NAME(ID_GLOBAL); TOKEN_NAME(ID_LOCAL); TOKEN_NAME(ID_FUNCAO);
```

nomes das três categorias de identificadores.

### L040

```text
040 |         TOKEN_NAME(INT_LITERAL); TOKEN_NAME(FLOAT_LITERAL); TOKEN_NAME(STRING_LITERAL);
```

nomes dos literais inteiro, decimal e string.

### L041

```text
041 |         TOKEN_NAME(EQ); TOKEN_NAME(NE); TOKEN_NAME(LE); TOKEN_NAME(GE);
```

nomes de igualdade, diferença, menor ou igual e maior ou igual.

### L042

```text
042 |         TOKEN_NAME(AND); TOKEN_NAME(OR); TOKEN_NAME(ARROW); TOKEN_NAME(RANGE);
```

nomes de E lógico, OU lógico, seta e intervalo.

### L043

```text
043 | #undef TOKEN_NAME
```

remove a definição da macro para o restante deste arquivo após o ponto indicado.

### L044

```text
044 |         case '=': return "ASSIGN";
```

'=' recebe o nome ASSIGN.

### L045

```text
045 |         case '+': return "PLUS";
```

'+' recebe PLUS.

### L046

```text
046 |         case '-': return "MINUS";
```

'-' recebe MINUS.

### L047

```text
047 |         case '*': return "STAR";
```

'*' recebe STAR.

### L048

```text
048 |         case '/': return "SLASH";
```

'/' recebe SLASH.

### L049

```text
049 |         case '%': return "MOD";
```

'%' recebe MOD.

### L050

```text
050 |         case '<': return "LT";
```

'<' recebe LT.

### L051

```text
051 |         case '>': return "GT";
```

'>' recebe GT.

### L052

```text
052 |         case '!': return "NOT";
```

'!' recebe NOT.

### L053-L054

```text
053 |         case '(': return "LPAREN";
054 |         case ')': return "RPAREN";
```

'(' e ')' recebem LPAREN e RPAREN.

### L055-L056

```text
055 |         case '{': return "LBRACE";
056 |         case '}': return "RBRACE";
```

'{' e '}' recebem LBRACE e RBRACE.

### L057

```text
057 |         case ',': return "COMMA";
```

',' recebe COMMA.

### L058

```text
058 |         case ';': return "SEMICOLON";
```

';' recebe SEMICOLON.

### L059

```text
059 |         default: return "INVALID";
```

qualquer outro código recebe o texto INVALID.

### L060-L061

```text
060 |     }
061 | }
```

fecham switch e função.

### L063

```text
063 | static void usage(FILE *stream)
```

função que imprime a ajuda, sem retorno. static restringe o acesso a essa função a esta unidade de tradução (este .c com seus includes).

### L064

```text
064 | {
```

abre a função.

### L065

```text
065 |     fputs("Uso: cplus arquivo.cplus\n"
```

primeira linha da ajuda: analisar um arquivo.

### L066

```text
066 |           "     cplus --tokens arquivo.cplus\n"
```

segunda linha: mostrar tokens de um arquivo.

### L067

```text
067 |           "     cplus --help\n", stream);
```

terceira linha: pedir ajuda. Literais de string adjacentes são concatenados em C; as três linhas formam um único texto enviado a fputs, com destino stream.

### L068

```text
068 | }
```

fecha a função.

### L070-L071

```text
070 | int main(int argc, char **argv)
071 | {
```

define e abre main, ponto de entrada do programa. argc conta os argumentos, incluindo o nome do executável; argv permite acessar suas strings. O retorno inteiro informa o resultado ao sistema operacional.

### L072

```text
072 |     int tokens_only = 0;
```

inicia tokens_only em zero, selecionando por padrão a análise completa.

### L073

```text
073 |     const char *path;
```

declara path para guardar o endereço da string com o caminho. Será atribuído em um dos casos válidos abaixo; os casos inválidos encerram o programa antes de usá-lo.

### L074

```text
074 |     if (argc == 2 && strcmp(argv[1], "--help") == 0) {
```

reconhece exatamente um argumento adicional igual a --help. && exige ambas as condições; seu curto-circuito evita avaliar argv[1] se a contagem não for a esperada.

### L075

```text
075 |         usage(stdout);
```

imprime ajuda na saída normal, stdout.

### L076

```text
076 |         return 0;
```

encerra main com sucesso.

### L077

```text
077 |     }
```

fecha o caso da ajuda.

### L078

```text
078 |     if (argc == 3 && strcmp(argv[1], "--tokens") == 0) {
```

reconhece --tokens seguido de um caminho: três argumentos contando o executável.

### L079

```text
079 |         tokens_only = 1;
```

ativa o modo de listagem léxica.

### L080

```text
080 |         path = argv[2];
```

usa argv[2] como caminho do arquivo.

### L081

```text
081 |     } else if (argc == 2 && argv[1][0] != '-') {
```

caso contrário, aceita um único argumento adicional que não comece com hífen. argv[1][0] é o primeiro caractere desse argumento.

### L082

```text
082 |         path = argv[1];
```

usa argv[1] como caminho.

### L083

```text
083 |     } else {
```

abre o caso de formato inválido.

### L084

```text
084 |         usage(stderr);
```

imprime a ajuda na saída de erros, stderr.

### L085

```text
085 |         return 3;
```

encerra com código 3.

### L086

```text
086 |     }
```

fecha a seleção de argumentos.

### L088

```text
088 |     struct stat info;
```

declara a estrutura info para receber informações sobre o caminho.

### L089

```text
089 |     if (stat(path, &info) != 0) {
```

stat consulta o caminho e escreve em info; &info passa seu endereço. Retorno diferente de zero indica falha.

### L090

```text
090 |         fprintf(stderr, "Erro de arquivo: %s: ", path);
```

imprime a identificação do caminho na mensagem; %s é substituído por path.

### L091

```text
091 |         perror(NULL);
```

perror(NULL) acrescenta em stderr a descrição do erro do sistema, sem prefixo próprio, e uma quebra de linha.

### L092-L093

```text
092 |         return 3;
093 |     }
```

encerra com código 3 e fecha o if.

### L094

```text
094 |     if (!S_ISREG(info.st_mode)) {
```

verifica se o tipo informado não é um arquivo regular, usando ! e S_ISREG.

### L095

```text
095 |         fprintf(stderr, "Erro de arquivo: '%s' nao e um arquivo regular.\n", path);
```

informa que o caminho não corresponde a um arquivo regular.

### L096-L097

```text
096 |         return 3;
097 |     }
```

encerra com 3 e fecha o if.

### L098

```text
098 |     yyin = fopen(path, "rb");
```

abre o arquivo para leitura binária e guarda o FILE* em yyin, entrada do scanner. rb evita traduções automáticas de bytes; não significa que a linguagem virou código binário. yyin é uma referência ao arquivo aberto, não uma string com seu conteúdo.

### L099

```text
099 |     if (!yyin) {
```

verifica se fopen devolveu NULL, indicando falha.

### L100

```text
100 |         fprintf(stderr, "Erro de arquivo: %s: ", path);
```

imprime o início da mensagem com o caminho.

### L101

```text
101 |         perror(NULL);
```

imprime o erro do sistema.

### L102-L103

```text
102 |         return 3;
103 |     }
```

encerra com código 3 e fecha o if.

### L105

```text
105 |     int result = 0;
```

inicializa result com zero. Ele guardará o resultado do parser; no modo --tokens continua zero, pois o parser não é chamado.

### L106

```text
106 |     if (tokens_only) {
```

entra no modo léxico se tokens_only for diferente de zero.

### L107

```text
107 |         int token;
```

declara a variável inteira que receberá cada código de token.

### L108

```text
108 |         while ((token = yylex()) != 0 && !lexical_error) {
```

chama yylex, atribui seu retorno a token, verifica se não é zero (EOF) e se lexical_error não foi sinalizado. O laço repete esse processo. O lexer lê a entrada e retoma de onde parou a cada chamada.

### L109

```text
109 |             printf("%d\t%s\t", yylloc.first_line, token_name(token));
```

imprime a linha inicial do token (%d), uma tabulação, seu nome (%s) e outra tabulação.

### L110

```text
110 |             print_lexeme(stdout, yytext, yyleng);
```

imprime o lexema usando yytext (texto atual) e yyleng (tamanho), ambos fornecidos pelo scanner.

### L111

```text
111 |             putchar('\n');
```

termina a linha de saída.

### L112

```text
112 |         }
```

fecha o laço.

### L113

```text
113 |     } else {
```

abre o modo normal, quando não foi solicitado --tokens.

### L114

```text
114 |         const char *trace = getenv("CPLUS_TRACE");
```

consulta a variável de ambiente CPLUS_TRACE; getenv retorna seu valor como string ou NULL se ausente.

### L115

```text
115 |         yydebug = trace && strcmp(trace, "1") == 0;
```

habilita yydebug apenas se trace não for NULL e seu texto for "1". O curto-circuito de && impede chamar strcmp com ponteiro nulo. O resultado lógico atribuído é zero ou um.

### L116

```text
116 |         result = yyparse();
```

chama yyparse e guarda o resultado. Durante essa chamada, o parser chama yylex sempre que necessita de outro token. O main aguarda yyparse terminar; não divide nem entrega pedaços de arquivo ao lexer.

### L117

```text
117 |     }
```

fecha a seleção de modo.

### L118

```text
118 |     int input_error = ferror(yyin);
```

consulta e guarda o indicador de erro de leitura antes de fechar o arquivo. EOF normal não é, por si só, um erro de leitura.

### L119

```text
119 |     fclose(yyin);
```

fecha o arquivo aberto.

### L120

```text
120 |     yylex_destroy();
```

libera os recursos internos do scanner, como seus buffers.

### L122

```text
122 |     if (input_error) {
```

verifica o indicador guardado na linha 118.

### L123

```text
123 |         fputs("Erro de arquivo: falha durante a leitura.\n", stderr);
```

informa falha de leitura.

### L124-L125

```text
124 |         return 3;
125 |     }
```

retorna 3 e fecha o if.

### L126

```text
126 |     if (lexical_error) return 1;
```

retorna 1 se houve erro léxico. Essa verificação vem antes da falha sintática, pois um token inválido também pode fazer o parser falhar.

### L127

```text
127 |     if (result != 0) return 2;
```

retorna 2 se yyparse não retornou zero. Em geral representa rejeição sintática; o Bison também pode retornar falha por esgotamento de memória, que este main agrupa no mesmo código.

### L128

```text
128 |     if (!tokens_only) {
```

se não estamos no modo de tokens, prepara a mensagem de sucesso da análise completa.

### L129

```text
129 |         puts("Analise lexica concluida.\n"
```

primeira parte da mensagem, com quebra de linha explícita.

### L130

```text
130 |              "Analise sintatica concluida.\n"
```

segunda parte, com outra quebra de linha explícita.

### L131

```text
131 |              "Programa reconhecido com sucesso.");
```

última parte; puts adiciona a quebra de linha final. As três strings adjacentes compõem uma única chamada a puts.

### L132

```text
132 |     }
```

fecha o if.

### L133

```text
133 |     return 0;
```

encerra com sucesso, código zero.

### L134

```text
134 | }
```

fecha main.


## Uma execução que você pode narrar

Ao executar ./cplus codigosExemplos/sintaxeMinima.cplus, argc vale 2. O caminho é argv[1]. O main consulta o caminho, abre a entrada e coloca a referência em yyin. Como tokens_only vale zero, chama yyparse. O parser pede tokens ao lexer; o lexer lê o arquivo. Quando a análise termina, o main consulta o estado de leitura, fecha o arquivo, libera o scanner e escolhe o código de saída.

O código numérico retornado por yylex é a categoria do token. yytext permite consultar seu texto atual; não é uma coleção permanente de todos os tokens. Não há um vetor com o arquivo inteiro dividido pelo main. Também não é preciso executar duas leituras completas, uma para o léxico e outra para o sintático.

As mensagens "análise léxica concluída" e "análise sintática concluída" são impressas juntas após o sucesso. Elas não significam que houve duas passagens sequenciais independentes.

# 4. Construindo a gramática do zero no caderno

Comece pela pergunta: "O que pode existir no nível mais externo de um arquivo?" Não comece tentando escrever uma expressão gigante com todos os operadores. Desenhe primeiro os recipientes: programa, declarações, funções, blocos e comandos. Depois detalhe expressões e recursos especiais.

A ordem abaixo é uma ordem didática de projeto. No arquivo Bison, as regras podem fazer referência a não terminais definidos mais adiante. Durante o rascunho, escreva expressao como uma peça a detalhar depois; isso não significa deixar a gramática final incompleta.

## Passo 1. Definir a raiz e os itens do topo

Pergunta de projeto: um arquivo vazio deve ser aceito? Aqui escolhemos que não. Um programa tem um ou mais itens. No topo permitimos variáveis globais e funções, em qualquer ordem.

```text
programa -> itens_topo

itens_topo -> item_topo
            | itens_topo item_topo

item_topo -> decl_global
           | decl_funcao
```

itens_topo tem um caso base, item_topo, e um caso recursivo que acrescenta outro item. Para dois itens, desenhe: itens_topo -> itens_topo item_topo -> item_topo item_topo. Para três, aplique a alternativa recursiva mais uma vez. Não se escreve itens_topo no programa; ele é um nome da nossa descrição.

No caderno, circule o fato de que comando não aparece em item_topo. Isso impede uma atribuição solta no topo. A gramática também aceita um arquivo composto somente por uma declaração global: não exige função principal nem o nome iniciarPrograma.

## Passo 2. Escrever uma declaração global concreta

Comece com dois exemplos: var TOTAL; e var TOTAL = 10;. O trecho comum é var, nome global e ponto e vírgula. A parte que muda vira um não terminal opcional.

```text
decl_global -> VAR ID_GLOBAL inicializacao_opcional ';'

inicializacao_opcional -> VAZIO
                        | '=' expressao
```

VAR é o token de var. ID_GLOBAL é a categoria lexical de TOTAL. Inicialização opcional produz nada ou produz '=' e uma expressão. Para o primeiro exemplo, escolha VAZIO; para o segundo, escolha '=' expressao. O literal 10 será detalhado nos passos de expressões.

O ponto e vírgula da linguagem é um terminal. Quando voltar ao Bison, ele aparece como ';' entre aspas. O ; final da produção, sem aspas, pertence à notação do Bison, não à linguagem C+.

## Passo 3. Definir funções e parâmetros

Use func calcularSoma(a, b) { ... } como modelo. O nome é ID_FUNCAO; os parâmetros são nomes locais. O corpo é um bloco que vamos definir em seguida.

```text
decl_funcao -> FUNC ID_FUNCAO '(' parametros_opcionais ')' bloco

parametros_opcionais -> VAZIO
                      | parametros

parametros -> ID_LOCAL
            | parametros ',' ID_LOCAL
```

Separar parametros_opcionais de parametros permite uma lista vazia sem criar vírgulas soltas. Para a, b: parametros -> parametros ',' ID_LOCAL -> ID_LOCAL ',' ID_LOCAL. Uma vírgula final em calcularSoma(a,) não cabe em nenhuma alternativa.

Uma declaração usa FUNC. Uma chamada, como calcularSoma(1, 2), não usa FUNC e terá regra própria. A gramática não declara tipos nem exige return em todo corpo.

## Passo 4. Criar blocos e a lista de comandos

Agora precisamos permitir corpos vazios ou com várias instruções. Diferentemente dos itens do topo, comandos admite VAZIO.

```text
bloco -> '{' comandos '}'

comandos -> VAZIO
          | comandos comando

comando -> decl_local
         | atribuicao
         | expressao ';'
         | RETURN expressao ';'
         | condicional
         | repeticao_while
         | repeticao_for
         | guarda
         | bloco
```

Escreva no caderno os recipientes em árvore: programa contém decl_funcao; decl_funcao contém bloco; bloco contém comandos; cada comando escolhe uma alternativa. O caso bloco dentro de comando permite aninhamento de chaves. decl_funcao não é alternativa de comando: funções aninhadas não são aceitas.

Cada alternativa cuida de seus delimitadores. Uma atribuição já termina em ';'; um if termina no bloco e não recebe ';' obrigatório adicional. Não há comando vazio: um ';' solto não é uma alternativa. O bloco vazio {} é permitido porque comandos pode produzir VAZIO.

## Passo 5. Declaração local, atribuição e retorno

Reaproveite inicializacao_opcional, mas troque a categoria do identificador na declaração. Para atribuir, permita o uso de nomes locais ou globais.

```text
decl_local -> VAR ID_LOCAL inicializacao_opcional ';'

atribuicao -> identificador_variavel '=' expressao ';'

identificador_variavel -> ID_LOCAL
                        | ID_GLOBAL
```

Exemplos: var valor = 10; declara local; TOTAL = valor; atribui a um nome global. var TOTAL; dentro de um bloco falha porque decl_local exige ID_LOCAL. O lexer reconhece TOTAL corretamente; é a posição sintática que não combina.

O retorno já apareceu como alternativa de comando: RETURN expressao ';'. Portanto return 0; cabe, mas return; não. A alternativa expressao ';' permite calcularSoma(1, 2); e também 1 + 2;. Não existe exigência semântica de que essa expressão produza um efeito.

Atribuição não é uma expressão nesta gramática. Por isso, x = y = 1; não é uma atribuição encadeada válida, e uma atribuição não pode ser colocada como condição do if.

## Passo 6. Condicional, repetições e guard

Escreva primeiro exemplos com todos os delimitadores. Depois substitua as partes variáveis por expressao, bloco ou ID_LOCAL.

```text
condicional -> IF '(' expressao ')' bloco alternativa_opcional

alternativa_opcional -> VAZIO
                      | ELSE bloco

repeticao_while -> WHILE '(' expressao ')' bloco

repeticao_for -> FOR '(' ID_LOCAL IN expressao RANGE expressao passo_opcional ')' bloco

passo_opcional -> VAZIO
                | STEP expressao

guarda -> GUARD '(' expressao ')' ELSE RETURN expressao ';'
```

if e while exigem parênteses na condição e chaves no corpo. else é opcional, mas quando aparece exige bloco. Essa decisão elimina o dangling else: não fica ambíguo a qual if um else pertence por falta de delimitação dos corpos.

for tem uma forma própria: for (i in 1..10 step 2) {}. ID_LOCAL recebe i; as duas expressões representam os limites; RANGE representa os dois pontos; passo_opcional permite omitir step e sua expressão. Não escreva for (var i ...): o cabeçalho não declara uma variável pela regra atual. A gramática não verifica se i já foi declarado.

guard é intencionalmente restrito: guard (valor > 0) else return 0;. O ramo de saída não aceita qualquer comando; ele exige RETURN expressao ';'. Isso evita uma segunda sintaxe genérica de bloco para esse recurso.

Uma intenção de uso não equivale a uma implementação de execução. O reconhecedor não decide se os extremos do intervalo são inclusivos, não avança a variável, não aplica passo padrão e não executa a saída do guard. Nesta etapa, ele reconhece a forma escrita.

## Passo 7. Começar as expressões pelas peças menores

Embora expressao apareça antes no arquivo, para projetar seus níveis é útil começar pelos elementos básicos. Primeiro liste os literais. Depois reúna as formas primárias.

```text
literal -> INT_LITERAL
         | FLOAT_LITERAL
         | STRING_LITERAL
         | TRUE
         | FALSE
         | NULL_LIT

expressao_primaria -> literal
                    | identificador_variavel
                    | chamada_funcao
                    | '(' expressao ')'
                    | expressao_match
```

literal agrupa seis categorias de tokens. expressao_primaria reúne literal, variável, chamada, parênteses e match. chamada_funcao e expressao_match serão detalhados nos passos 10 e 11. A alternativa '(' expressao ')' permite reiniciar a expressão completa dentro dos parênteses, sem limite fixo de aninhamento imposto pela regra.

Não coloque todos os operadores diretamente em uma regra como E -> E '+' E | E '*' E | numero. Essa escrita deixa 2 + 3 * 4 com duas árvores possíveis se não houver outra política de precedência. Aqui vamos expressar a prioridade na própria estrutura das produções.

## Passo 8. Subir pelos níveis aritméticos

Acrescente prefixos unários sobre as primárias. Depois multiplicação, divisão e resto. Por último, soma e subtração.

```text
expressao_unaria -> expressao_primaria
                  | '!' expressao_unaria
                  | '-' expressao_unaria

expressao_multiplicativa -> expressao_unaria
                          | expressao_multiplicativa '*' expressao_unaria
                          | expressao_multiplicativa '/' expressao_unaria
                          | expressao_multiplicativa '%' expressao_unaria

expressao_aditiva -> expressao_multiplicativa
                   | expressao_aditiva '+' expressao_multiplicativa
                   | expressao_aditiva '-' expressao_multiplicativa
```

A regra unária aceita uma primária ou um operador seguido de outra unária. Por isso !-x pode ser reconhecido, mesmo sem verificação de tipos. A regra multiplicativa usa unárias como operandos; a aditiva usa multiplicativas. Cada nível mais externo é menos forte.

Para 2 + 3 * 4, a aditiva escolhe sua alternativa de soma. Seu operando direito é multiplicativo e pode conter 3 * 4. O resultado estrutural é 2 + (3 * 4), nunca (2 + 3) * 4 sem parênteses explícitos.

Para 10 - 3 - 2, a recursão à esquerda do nível aditivo permite que a parte esquerda já seja 10 - 3 antes de acrescentar - 2. O agrupamento é (10 - 3) - 2. Precedência decide entre níveis; associatividade decide a ordem de agrupamento dentro de um mesmo nível.

No caderno, desenhe uma árvore com + na raiz e * no ramo direito para 2 + 3 * 4. Depois desenhe * na raiz e + no ramo esquerdo para (2 + 3) * 4:

```text
     2 + 3 * 4               (2 + 3) * 4

         +                        *
        / \                      / \
       2   *                    +   4
          / \                  / \
         3   4                2   3
```

Essas árvores abreviam os níveis intermediários e deixam visível a diferença de agrupamento. São desenhos da estrutura reconhecida, não árvores que nosso código efetivamente constrói em memória.

## Passo 9. Acrescentar comparações e lógica

Sobre a aritmética, coloque comparações relacionais, igualdade, E lógico e OU lógico. Por último, conecte expressao ao nível mais fraco.

```text
expressao_relacional -> expressao_aditiva
                      | expressao_relacional '<' expressao_aditiva
                      | expressao_relacional LE expressao_aditiva
                      | expressao_relacional '>' expressao_aditiva
                      | expressao_relacional GE expressao_aditiva

expressao_igualdade -> expressao_relacional
                     | expressao_igualdade EQ expressao_relacional
                     | expressao_igualdade NE expressao_relacional

expressao_e -> expressao_igualdade
             | expressao_e AND expressao_igualdade

expressao_ou -> expressao_e
              | expressao_ou OR expressao_e

expressao -> expressao_ou
```

Da prioridade mais baixa para a mais alta: OR; AND; EQ e NE; <, LE, > e GE; + e - binários; *, / e %; ! e - unários; primárias. Todos os níveis binários são associativos à esquerda nesta gramática.

Exemplo: a + 2 * b < c && pronto || false se agrupa como (((a + (2 * b)) < c) && pronto) || false. O parser reconhece esse agrupamento, mas não testa se pronto é booleano nem calcula o resultado.

Comparações encadeadas como a < b < c são sintaticamente permitidas e agrupadas à esquerda. Não suponha a interpretação matemática de duas comparações combinadas; não há semântica implementada. Da mesma forma, o lexer admite um número arbitrariamente grande porque não o converte para um tipo numérico.

## Passo 10. Diferenciar parâmetros de argumentos

Os parâmetros são nomes na declaração da função. Os argumentos são expressões fornecidas em uma chamada. Use essa distinção para projetar listas diferentes.

```text
chamada_funcao -> ID_FUNCAO '(' argumentos_opcionais ')'

argumentos_opcionais -> VAZIO
                      | argumentos

argumentos -> expressao
            | argumentos ',' expressao
```

Na declaração func calcularSoma(a, b) {}, a e b são parâmetros ID_LOCAL. Na chamada calcularSoma(1, x + 2), os argumentos são expressões. A lista pode estar vazia, mas não aceita vírgula final.

O ponto e vírgula não pertence à chamada em si. Ele é acrescentado por comando -> expressao ';' quando a chamada é usada como comando. Assim a mesma chamada também pode aparecer em return calcularSoma(1, 2); ou var x = calcularSoma(1, 2);.

## Passo 11. Construir match como expressão

Comece com uma forma completa, mantendo um caso comum e o default final:

```c
var texto = match (valor) {
    0 => "zero",
    default => "outro",
};
```

```text
expressao_match -> MATCH '(' expressao ')' '{' casos_match ',' DEFAULT ARROW expressao virgula_opcional '}'

casos_match -> caso_match
             | casos_match ',' caso_match

caso_match -> literal_caso ARROW expressao

literal_caso -> literal
              | '-' INT_LITERAL
              | '-' FLOAT_LITERAL

virgula_opcional -> VAZIO
                  | ','
```

casos_match exige um ou mais casos comuns. A produção principal acrescenta uma vírgula e o default, que fica fora dessa lista. Isso garante um default obrigatório e único no fim. virgula_opcional permite ou não a vírgula depois da expressão final.

O lado esquerdo de cada caso é literal_caso, não uma expressão qualquer. Por isso 1 => ... e -1 => ... são possíveis; x + 1 => ... não é. O lado direito é expressao, então pode conter aritmética, chamadas e até outro match.

O sinal negativo precisa de alternativas específicas em literal_caso porque o token INT_LITERAL não inclui sinal. A gramática não verifica casos duplicados ou tipos compatíveis. As chaves do match não usam o não terminal bloco: nelas existem casos, não uma lista de comandos.

## Passo 12. Fazer uma derivação completa curta

Use o programa abaixo para verificar se todas as peças se conectam:

```c
func iniciarPrograma() {
    return 1 + 2 * 3;
}
```

Primeiro, percorra a estrutura externa:

```text
programa
-> itens_topo
-> item_topo
-> decl_funcao
-> FUNC ID_FUNCAO '(' parametros_opcionais ')' bloco
-> FUNC ID_FUNCAO '(' ')' '{' comandos '}'
-> FUNC ID_FUNCAO '(' ')' '{' comandos comando '}'
-> FUNC ID_FUNCAO '(' ')' '{' comando '}'
-> FUNC ID_FUNCAO '(' ')' '{' RETURN expressao ';' '}'
```

Nos passos de remoção, parametros_opcionais e depois o primeiro comandos escolheram VAZIO. Os lexemas func, iniciarPrograma e return correspondem aos tokens escritos em maiúsculas.

Agora expanda a expressão. Desça por expressao, expressao_ou, expressao_e, expressao_igualdade e expressao_relacional usando as alternativas de passagem até chegar a expressao_aditiva. Chame os níveis aditivo, multiplicativo, unário e primário de A, M, U e P apenas neste rascunho:

```text
A -> A '+' M
A da esquerda -> M -> U -> P -> literal -> INT_LITERAL [1]
M da direita  -> M '*' U
M da esquerda -> U -> P -> literal -> INT_LITERAL [2]
U da direita  -> P -> literal -> INT_LITERAL [3]
```

Os números entre colchetes indicam lexemas associados aos tokens; não são símbolos da gramática. A derivação mostra por que a soma fica na raiz e a multiplicação no ramo direito. No caderno, substitua as siglas pelos nomes completos uma vez para praticar.

## Passo 13. Conferir propriedades e limites

A gramática é livre de contexto porque toda produção tem um único não terminal no lado esquerdo, A -> sequência de símbolos. A escolha da produção não depende de vizinhos desse A. Usar categorias lexicais diferentes para nomes globais e locais não muda essa classificação: são terminais diferentes fornecidos pelo lexer.

Ela tem recursão à esquerda, por exemplo expressao_aditiva -> expressao_aditiva '+' expressao_multiplicativa. Isso é adequado ao parser LALR(1) gerado por padrão pelo Bison. O Bison não faz LL neste projeto. Uma implementação descendente LL precisaria de outra organização, mas eliminar recursão à esquerda não é necessário aqui.

Zero conflitos na geração confirma que o Bison construiu as tabelas esperadas para esta gramática e configuração. Ainda vale testar exemplos de prioridade e limites da linguagem: ausência de conflitos, sozinha, não garante que você projetou exatamente a linguagem desejada.

Antes de fechar o caderno, consiga justificar estas decisões: topo não vazio; blocos vazios permitidos; função só no topo; variável local na declaração interna; atribuição fora de expressao; chaves obrigatórias em if/while/for; guard restrito; default obrigatório em match; níveis distintos de precedência.

# 5. Parser: diretivas e produções linha a linha

src/parser.y contém três partes: configurações e declarações; produções entre os dois separadores %%; e a função C yyerror. Bison gera build/parser.tab.c e build/parser.tab.h. A gramática do capítulo anterior aparece aqui em sua notação de implementação.

Uma produção escrita A: B | C ; corresponde a A -> B | C. Um nome de token como VAR representa uma categoria; um caractere entre aspas simples, como ';', representa um token de caractere. %empty é uma alternativa vazia. Comentários e diretivas não fazem parte da linguagem C+.

Não há ações semânticas do tipo { calcular valor; } nas produções. O parser usa suas tabelas e pilha para reconhecer a estrutura, sem criar AST nem avaliar expressões. O objetivo desta etapa é aceitar ou rejeitar a entrada e informar o erro encontrado.

## Leitura completa de src/parser.y

### L001

```text
001 | %{
```

Abre o bloco de código C a ser inserido no parser gerado.

### L002

```text
002 | #include "support.h"
```

Inclui as declarações de yylex, yyerror, lexical_error e das funções auxiliares. O parser precisa saber como chamar o scanner.

### L003

```text
003 | %}
```

Fecha o bloco C inicial.

### L005

```text
005 | %define parse.error detailed
```

Pede mensagens de erro sintático detalhadas, com token inesperado e, quando possível, tokens esperados. Não cria recuperação automática nem coleta todos os erros do arquivo.

### L006

```text
006 | %define parse.lac full
```

Ativa LAC (Lookahead Correction). O Bison verifica a viabilidade do token de antecipação para melhorar a precisão da detecção e dos tokens esperados nas mensagens. Isso não transforma o parser em LL e não altera a linguagem definida pela gramática.

### L007

```text
007 | %define parse.trace
```

Compila suporte ao rastreamento do parser. A impressão em tempo de execução depende de yydebug, que o main configura por CPLUS_TRACE.

### L008

```text
008 | %locations
```

Habilita localizações e a variável yylloc. Nosso lexer preenche as linhas; o projeto não mantém colunas detalhadas.

### L009

```text
009 | %expect 0
```

Declara que esperamos zero conflitos shift/reduce. Não resolve conflitos: reclama se a quantidade não corresponde. O comando Bison com -Werror também transforma avisos relevantes, incluindo conflitos, em falha de geração. A ausência de conflitos valida esta construção LALR, não as propriedades semânticas dos programas.

### L011

```text
011 | %token VAR "var" FUNC "func" IF "if" ELSE "else"
```

Declara os tokens VAR, FUNC, IF e ELSE. Os textos entre aspas são aliases legíveis, usados nos diagnósticos; não substituem as regexes do lexer.

### L012

```text
012 | %token WHILE "while" FOR "for" IN "in" STEP "step"
```

Declara WHILE, FOR, IN e STEP para as repetições.

### L013

```text
013 | %token GUARD "guard" RETURN "return" MATCH "match" DEFAULT "default"
```

Declara GUARD, RETURN, MATCH e DEFAULT.

### L014

```text
014 | %token TRUE "true" FALSE "false" NULL_LIT "null"
```

Declara os tokens para os três literais true, false e null.

### L015

```text
015 | %token ID_GLOBAL "identificador global" ID_LOCAL "identificador local"
```

Declara as categorias de identificadores globais e locais, com descrições legíveis.

### L016

```text
016 | %token ID_FUNCAO "nome de funcao"
```

Declara ID_FUNCAO. O lexer decide se um nome corresponde à convenção; o parser exige essa categoria na declaração e na chamada de função.

### L017

```text
017 | %token INT_LITERAL "inteiro" FLOAT_LITERAL "decimal" STRING_LITERAL "string"
```

Declara as categorias de literais inteiro, decimal e string. Não há %union, tipos semânticos próprios ou ações de avaliação associados a elas.

### L018

```text
018 | %token EQ "==" NE "!=" LE "<=" GE ">=" AND "&&" OR "||"
```

Declara os tokens dos operadores de dois caracteres: igualdade, diferença, comparações inclusivas e conectivos lógicos.

### L019

```text
019 | %token ARROW "=>" RANGE ".." INVALID "token lexico invalido"
```

Declara seta, intervalo e token de erro léxico. INVALID é declarado para ser compartilhado com o scanner, mas não aparece como alternativa válida na gramática.

### L021

```text
021 | %start programa
```

Define programa como símbolo inicial, isto é, o não terminal que representa uma entrada completa.

### L023

```text
023 | %%
```

Primeiro %%: inicia as produções da gramática.

### L025

```text
025 | /* Uma lista não vazia rejeita arquivos vazios. O Bison exige EOF ao aceitar. */
```

Comentário explicativo: a lista do topo tem pelo menos um item. O parser também exige o fim da entrada para aceitar o programa completo.

### L026

```text
026 | programa: itens_topo ;
```

Um programa é uma lista de itens do topo. Esta é a raiz da gramática, não uma função C.

### L027

```text
027 | itens_topo: item_topo | itens_topo item_topo ;
```

A lista tem um item ou uma lista anterior seguida de outro item. A primeira alternativa é a base; a segunda permite repetição com recursão à esquerda. Não há alternativa vazia: arquivo vazio ou apenas comentários é rejeitado.

### L028

```text
028 | item_topo: decl_global | decl_funcao ;
```

Cada item do topo é declaração global ou declaração de função. Atribuições e comandos soltos não entram aqui.

### L030

```text
030 | decl_global: VAR ID_GLOBAL inicializacao_opcional ';' ;
```

Declaração global exige var, ID_GLOBAL, inicialização opcional e ponto e vírgula. Aceita var TOTAL; e var TOTAL = 10;. O ';' entre aspas é um token da entrada; o último ; sem aspas encerra a produção no arquivo Bison.

### L031

```text
031 | inicializacao_opcional: %empty | '=' expressao ;
```

A inicialização pode ser vazia (%empty) ou conter '=' seguido de expressão. Esse não terminal é reutilizado pelas declarações locais e globais.

### L032

```text
032 | decl_funcao: FUNC ID_FUNCAO '(' parametros_opcionais ')' bloco ;
```

Declaração de função exige func, um nome ID_FUNCAO, parênteses com parâmetros opcionais e um bloco. Não inclui tipo de retorno nem ponto e vírgula depois do bloco.

### L033

```text
033 | parametros_opcionais: %empty | parametros ;
```

Os parâmetros podem estar ausentes ou ser uma lista não vazia.

### L034

```text
034 | parametros: ID_LOCAL | parametros ',' ID_LOCAL ;
```

Um parâmetro é ID_LOCAL. Mais parâmetros são acrescentados à esquerda da expansão por lista, vírgula e novo ID_LOCAL. Não há vírgula final, tipo ou valor padrão.

### L036

```text
036 | /* Só blocos dentro de funções alcançam comandos; funções não são comandos. */
```

Comentário sobre o alcance sintático: comandos ficam em blocos de funções, possivelmente aninhados. Uma declaração de função não é um comando e, por isso, não pode ser aninhada em outra função.

### L037

```text
037 | bloco: '{' comandos '}' ;
```

Um bloco é '{', uma sequência de comandos, e '}'. As aspas simples indicam os tokens de chaves; elas não são escritas na entrada.

### L038

```text
038 | comandos: %empty | comandos comando ;
```

A sequência de comandos pode ser vazia ou uma sequência anterior seguida de um comando. Isso permite {} e também blocos com qualquer quantidade finita de comandos.

### L039

```text
039 | comando:
```

Inicia as alternativas do não terminal comando.

### L040

```text
040 |     decl_local
```

Primeira alternativa: declaração de variável local.

### L041

```text
041 |   | atribuicao
```

Outra alternativa: atribuição.

### L042

```text
042 |   | expressao ';'
```

Permite uma expressão seguida de ';'. Exemplos: uma chamada de função, mas também 1 + 2;. A gramática não exige que a expressão tenha efeito útil.

### L043

```text
043 |   | RETURN expressao ';'
```

Permite return seguido obrigatoriamente de uma expressão e ';'. return; sozinho não é aceito.

### L044

```text
044 |   | condicional
```

Permite uma condicional if.

### L045

```text
045 |   | repeticao_while
```

Permite um while.

### L046

```text
046 |   | repeticao_for
```

Permite um for por intervalo.

### L047

```text
047 |   | guarda
```

Permite a forma restrita de guard.

### L048

```text
048 |   | bloco
```

Permite um bloco dentro de outro bloco, criando agrupamento sintático de comandos.

### L049

```text
049 | ;
```

Encerra as alternativas de comando. Este ; é notação do Bison, não um token adicional exigido após todo comando.

### L050

```text
050 | decl_local: VAR ID_LOCAL inicializacao_opcional ';' ;
```

Declaração local usa ID_LOCAL. Por isso var VALOR; dentro de função é rejeitado, mesmo que VALOR seja um token global válido. Inicialização e ';' seguem a mesma estrutura da declaração global.

### L051

```text
051 | atribuicao: identificador_variavel '=' expressao ';' ;
```

Atribui uma expressão a um identificador de variável. O lado esquerdo não pode ser chamada ou expressão arbitrária. Atribuição é comando e não expressão; x = y = 1; não cabe nesta regra.

### L052

```text
052 | identificador_variavel: ID_LOCAL | ID_GLOBAL ;
```

Uma referência de variável pode ser ID_LOCAL ou ID_GLOBAL. Esta regra permite ler ou atribuir um nome global dentro de função. Não verifica se o nome foi declarado.

### L054

```text
054 | /* Chaves obrigatórias eliminam o problema do dangling else. */
```

Comentário: exigir blocos com chaves delimita o corpo do if e evita a ambiguidade clássica de associar um else a um entre dois ifs sem chaves.

### L055

```text
055 | condicional: IF '(' expressao ')' bloco alternativa_opcional ;
```

Uma condicional exige if, condição entre parênteses, bloco e alternativa opcional. A condição é uma expressão: não há checagem de tipo booleano nesta etapa.

### L056

```text
056 | alternativa_opcional: %empty | ELSE bloco ;
```

O else pode estar ausente ou ser seguido de bloco. else if direto não é uma alternativa; para aninhar, use else { if (...) {...} }.

### L057

```text
057 | repeticao_while: WHILE '(' expressao ')' bloco ;
```

while exige condição entre parênteses e bloco com chaves.

### L058

```text
058 | repeticao_for: FOR '(' ID_LOCAL IN expressao RANGE expressao passo_opcional ')' bloco ;
```

for exige um ID_LOCAL, in, expressão inicial, RANGE, expressão final, passo opcional e bloco. Exemplo: for (i in 1..10 step 2) {}. Não há var dentro do cabeçalho, nem o formato de três partes do for de C. A gramática reconhece a forma, sem executar o intervalo ou verificar limites.

### L059

```text
059 | passo_opcional: %empty | STEP expressao ;
```

O passo pode ser omitido ou escrito como step seguido de expressão. A regra não impõe passo positivo ou diferente de zero e não implementa um valor padrão de execução.

### L060

```text
060 | guarda: GUARD '(' expressao ')' ELSE RETURN expressao ';' ;
```

guard exige condição, else, return, expressão e ';'. Não permite um bloco arbitrário nem uma atribuição depois de else. A intenção é uma saída antecipada, mas o reconhecedor apenas valida a escrita.

### L062-L063

```text
062 | /* Cada nível só usa operandos de maior precedência; recursão à esquerda
063 |    agrupa os operadores binários à esquerda. Não há avaliação. */
```

Comentário sobre a estratégia de precedência. Os níveis binários recebem operandos de níveis mais fortes e usam recursão à esquerda para associar cadeias à esquerda. Nenhuma expressão é avaliada por ações C.

### L064

```text
064 | expressao: expressao_ou ;
```

expressao é a entrada geral e encaminha ao nível de menor precedência, o OU lógico.

### L065

```text
065 | expressao_ou: expressao_e | expressao_ou OR expressao_e ;
```

OU pode ser uma expressão de E ou um OU anterior seguido de OR e uma expressão de E. Assim AND se agrupa antes de OR, e cadeias de OR se agrupam à esquerda.

### L066

```text
066 | expressao_e: expressao_igualdade | expressao_e AND expressao_igualdade ;
```

E lógico pode ser uma igualdade ou um E anterior seguido de AND e uma igualdade. Igualdade tem precedência maior que AND.

### L067

```text
067 | expressao_igualdade:
```

Inicia o nível de igualdade.

### L068

```text
068 |     expressao_relacional
```

Caso base: uma expressão relacional já é uma expressão de igualdade.

### L069

```text
069 |   | expressao_igualdade EQ expressao_relacional
```

Acrescenta == com operando direito relacional, associando à esquerda.

### L070

```text
070 |   | expressao_igualdade NE expressao_relacional
```

Acrescenta != da mesma forma, com a mesma precedência de ==.

### L071

```text
071 | ;
```

Encerra a produção de igualdade.

### L072

```text
072 | expressao_relacional:
```

Inicia o nível relacional.

### L073

```text
073 |     expressao_aditiva
```

Caso base: uma expressão aditiva.

### L074

```text
074 |   | expressao_relacional '<' expressao_aditiva
```

Comparação com <; operandos aditivos se formam antes da comparação.

### L075

```text
075 |   | expressao_relacional LE expressao_aditiva
```

Comparação com <=, representada pelo token LE.

### L076

```text
076 |   | expressao_relacional '>' expressao_aditiva
```

Comparação com >.

### L077

```text
077 |   | expressao_relacional GE expressao_aditiva
```

Comparação com >=, token GE. Este conjunto permite comparações encadeadas sintaticamente; não implementa o significado matemático de uma cadeia.

### L078

```text
078 | ;
```

Encerra a produção relacional.

### L079

```text
079 | expressao_aditiva:
```

Inicia o nível de soma e subtração binárias.

### L080

```text
080 |     expressao_multiplicativa
```

Caso base: uma expressão multiplicativa.

### L081

```text
081 |   | expressao_aditiva '+' expressao_multiplicativa
```

Acrescenta soma. O lado direito multiplicativo faz 2 + 3 * 4 agrupar como 2 + (3 * 4).

### L082

```text
082 |   | expressao_aditiva '-' expressao_multiplicativa
```

Acrescenta subtração. A recursão à esquerda faz 10 - 3 - 2 agrupar como (10 - 3) - 2.

### L083

```text
083 | ;
```

Encerra o nível aditivo.

### L084

```text
084 | expressao_multiplicativa:
```

Inicia o nível multiplicativo.

### L085

```text
085 |     expressao_unaria
```

Caso base: expressão unária.

### L086

```text
086 |   | expressao_multiplicativa '*' expressao_unaria
```

Acrescenta multiplicação, com operando direito unário.

### L087

```text
087 |   | expressao_multiplicativa '/' expressao_unaria
```

Acrescenta divisão, com a mesma precedência da multiplicação e associação à esquerda.

### L088

```text
088 |   | expressao_multiplicativa '%' expressao_unaria
```

Acrescenta resto (%), também no mesmo nível. Não verifica tipo inteiro nem divisão por zero.

### L089

```text
089 | ;
```

Encerra o nível multiplicativo.

### L090

```text
090 | expressao_unaria:
```

Inicia o nível unário.

### L091

```text
091 |     expressao_primaria
```

Caso base: uma expressão primária.

### L092

```text
092 |   | '!' expressao_unaria
```

Permite ! antes de outra expressão unária, inclusive !!x. O operador pode ser repetido por essa recursão à direita.

### L093

```text
093 |   | '-' expressao_unaria
```

Permite menos unário, como -x ou -(a + b). Dois sinais contíguos -- são rejeitados pelo lexer; escrever - -1 separa os tokens e é sintaticamente possível.

### L094

```text
094 | ;
```

Encerra o nível unário.

### L095

```text
095 | expressao_primaria:
```

Inicia as formas básicas de expressão.

### L096

```text
096 |     literal
```

Um literal é uma expressão primária.

### L097

```text
097 |   | identificador_variavel
```

Um identificador de variável também é uma expressão primária.

### L098

```text
098 |   | chamada_funcao
```

Uma chamada de função pode ser usada como expressão, sem verificação de tipo de retorno.

### L099

```text
099 |   | '(' expressao ')'
```

Parênteses contêm novamente uma expressão completa. Isso permite mudar o agrupamento, como (2 + 3) * 4, e aninhar parênteses.

### L100

```text
100 |   | expressao_match
```

match também é uma expressão primária; pode aparecer em inicialização, retorno e outras expressões.

### L101

```text
101 | ;
```

Encerra as alternativas de expressão primária.

### L102

```text
102 | chamada_funcao: ID_FUNCAO '(' argumentos_opcionais ')' ;
```

Uma chamada usa ID_FUNCAO seguido de parênteses e argumentos opcionais. Não começa com func e não inclui ';' por si só, pois pode estar dentro de uma expressão maior.

### L103

```text
103 | argumentos_opcionais: %empty | argumentos ;
```

A lista de argumentos pode estar ausente ou ser não vazia.

### L104

```text
104 | argumentos: expressao | argumentos ',' expressao ;
```

Um argumento é uma expressão; uma lista maior acrescenta vírgula e nova expressão. Diferentemente dos parâmetros, argumentos não precisam ser nomes locais: podem ser números, contas e chamadas.

### L106

```text
106 | /* Pelo menos um caso literal e exatamente um default ao final. */
```

Comentário: match exige pelo menos um caso comum e exatamente um default no final.

### L107

```text
107 | expressao_match:
```

Inicia a produção de expressão_match.

### L108

```text
108 |     MATCH '(' expressao ')' '{' casos_match ',' DEFAULT ARROW expressao virgula_opcional '}'
```

Escreve o esqueleto completo: match, expressão entre parênteses, chaves, casos, vírgula, default, seta e expressão final. virgula_opcional permite uma vírgula depois da expressão de default. As chaves contêm casos e expressões, não comandos com ponto e vírgula.

### L109

```text
109 | ;
```

Encerra a produção de match.

### L110

```text
110 | casos_match: caso_match | casos_match ',' caso_match ;
```

A lista tem um caso ou uma lista anterior, vírgula e outro caso. Não pode ser vazia. A vírgula que antecede default é exigida separadamente pela regra principal.

### L111

```text
111 | caso_match: literal_caso ARROW expressao ;
```

Cada caso comum contém um literal de caso, uma seta e uma expressão de resultado. Não permite condição arbitrária à esquerda da seta.

### L112

```text
112 | literal_caso: literal | '-' INT_LITERAL | '-' FLOAT_LITERAL ;
```

Um rótulo de caso pode ser qualquer literal ou um número inteiro/decimal precedido de menos. A alternativa especial é necessária porque o sinal é token separado e literal, sozinho, não inclui números negativos.

### L113

```text
113 | virgula_opcional: %empty | ',' ;
```

Uma vírgula final pode estar ausente ou presente. Não autoriza vírgulas extras em parâmetros, argumentos ou outras listas.

### L114

```text
114 | literal: INT_LITERAL | FLOAT_LITERAL | STRING_LITERAL | TRUE | FALSE | NULL_LIT ;
```

Define todas as formas de literal: inteiro, decimal, string, true, false e null. Literal é categoria sintática; nenhuma conversão ou armazenamento de valor ocorre aqui.

### L116

```text
116 | %%
```

Segundo %%: encerra a gramática e inicia o código C auxiliar.

### L118

```text
118 | void yyerror(const char *message)
```

Define yyerror, função chamada pelo parser para relatar um erro. message é o texto preparado pelo Bison, conforme a configuração de mensagens.

### L119

```text
119 | {
```

Abre o corpo de yyerror.

### L120

```text
120 |     if (lexical_error) return; /* Preservar o diagnóstico específico do lexer. */
```

Se o lexer já diagnosticou erro, retorna sem imprimir outro. Evita duplicar a mesma causa como erro léxico e sintático.

### L121

```text
121 |     fprintf(stderr, "Erro sintatico na linha %d, proximo de ", yylloc.first_line);
```

Imprime a linha inicial do token em que o erro foi detectado. O ponto de detecção pode vir depois da causa: se falta ';', o parser pode reclamar do token seguinte.

### L122

```text
122 |     print_lexeme(stderr, yytext, yyleng);
```

Imprime o lexema atual de forma legível com a função que está em main.c.

### L123

```text
123 |     fprintf(stderr, ": %s.\n", message);
```

Acrescenta a mensagem do Bison e encerra a linha. Sem produções de recuperação usando error, o programa não foi projetado para continuar coletando erros independentes.

### L124

```text
124 | }
```

Fecha yyerror e o arquivo.


## Como explicar uma rejeição ao professor

Se o arquivo contém var precoAtual = 1;, a palavra inteira falha no lexer: não atende à convenção de identificadores. Se contém var VALOR; dentro de uma função, o lexer devolve VAR, ID_GLOBAL e ';', mas o parser esperava ID_LOCAL na declaração interna. São causas distintas.

Quando falta ';' antes de return, o erro pode ser anunciado na linha de return: o parser só descobre a impossibilidade ao receber esse próximo token. A localização do diagnóstico é o ponto de detecção, não necessariamente o lugar exato onde o aluno deveria inserir um caractere.

yyerror não faz a análise por conta própria. Ele recebe a mensagem do parser e a apresenta. A variável lexical_error impede repetir um erro já explicado pelo scanner. Não há estratégia de recuperação para listar todos os problemas de um arquivo em uma execução.

# 6. Entrega mínima para o professor

## O que o enunciado exige

O TP1.pdf, páginas 1 e 2, pede definição de uma linguagem simples, analisador léxico em Flex, analisador sintático em YACC/Bison, mensagens para erros e programas de teste válidos e inválidos. A linguagem deve conter declarações, atribuições, expressões aritméticas, condicionais, repetições e funções, com as convenções de nomes indicadas.

A avaliação será em laboratório, poderá usar outras entradas e exige que o aluno explique as regexes e as regras gramaticais. O enunciado dispensa análise semântica e geração de código intermediário nesta etapa. O exemplo com int é ilustrativo; o texto permite ao grupo definir a sintaxe específica, por isso usamos var e func.

O PDF do professor não define um nome de ZIP, uma árvore exata de arquivos ou a obrigação de entregar executáveis gerados. A lista abaixo é uma recomendação técnica para entregar este projeto de maneira reproduzível, não uma exigência de formato inventada para o enunciado.

## Núcleo indispensável para recompilar

```text
src/
  lexer.l       especificação autoral do Flex
  parser.y      gramática autoral do Bison
  main.c        entrada, modos, arquivo e diagnósticos auxiliares
  support.h     declarações compartilhadas entre os módulos
Makefile        comandos e dependências da compilação
```

Os quatro fontes são necessários para a implementação atual. support.h não é dispensável: está incluído pelos três módulos. O Makefile não faz parte da linguagem, mas é a forma mais simples de o professor reproduzir a compilação. Também é possível compilar pelos comandos manuais do capítulo 8.

## Entradas que devem acompanhar os fontes

```text
codigosExemplos/
  sintaxeMinima.cplus
  versaoCompleta.cplus
tests/
  validos/V09_literais.cplus
  invalidos_lexicos/L01_caractere.cplus
  invalidos_lexicos/L05_nome_misto.cplus
  invalidos_sintaticos/S01_ponto_virgula.cplus
  invalidos_sintaticos/S04_local_global.cplus
  invalidos_sintaticos/S06_guard.cplus
  invalidos_sintaticos/S07_match_default.cplus
  invalidos_sintaticos/S09_for_var.cplus
```

Os dez arquivos existentes cobrem construções da linguagem e classes de erro. O exemplo completo contém também strings em posições de uso numérico, como preco = "200". Isso é aceito porque o TP1 não verifica tipos; não use a aceitação desse exemplo como prova de execução numérica correta.

Inclua instruções de compilação, execução e resultados esperados. Este guia fornece essas informações e a definição da sintaxe. O README.md atual contém apenas o título CPlus, e specifications.MD não está presente nesta edição. Portanto, esses dois nomes não devem ser citados como documentação completa disponível. Uma cópia deste guia pode acompanhar a entrega; o professor não exigiu um manual deste tamanho.

## O que não é necessário para recompilar a partir dos fontes

- build/lex.yy.c, build/parser.tab.c e build/parser.tab.h são produzidos por Flex e Bison.
- build/parser.output é um relatório de geração, útil para investigar estados e conflitos.
- cplus e cplus.exe são executáveis dependentes da plataforma.
- .git, .vscode e tmp não são necessários ao reconhecimento da linguagem.
- O diário, PDFs anteriores e materiais de aula são apoio de estudo, não dependências do programa.

Se o laboratório não tiver as ferramentas, será preciso combinar a forma de execução com o professor. Um executável Linux não substitui automaticamente um executável Windows. Renomear cplus para cplus.exe não muda seu formato.

## Pendência concreta do alvo make test

O Makefile chama bash tests/run_tests.sh, mas esse script não está na pasta atual. Logo, make compila, porém make test não funciona até que o script seja restaurado ou o alvo seja ajustado. Este documento não alterou o código nem restaurou arquivos apagados pelo usuário.

Para a entrega mínima funcional hoje, use os testes individuais e o roteiro manual do capítulo 8. Se quiser anunciar make test como comando da entrega, inclua também um script real com os caminhos atuais de codigosExemplos. Não entregue instruções que prometam esse alvo como funcional no estado presente.

# 7. Como lexer, parser e main se conectam

## Na construção do executável

```text
src/parser.y -- Bison --> build/parser.tab.c + parser.tab.h
src/lexer.l  -- Flex  --> build/lex.yy.c

parser.tab.c + lex.yy.c + main.c -- GCC/linker --> cplus
```

O cabeçalho parser.tab.h compartilha os códigos dos tokens entre scanner, parser e main. O cabeçalho support.h compartilha declarações de funções e variáveis que definimos ou que o Flex fornece. Os headers não executam os módulos; a compilação e a ligação unem as definições dos arquivos C.

Bison vem antes de Flex na receita do projeto. O scanner gerado inclui parser.tab.h, e o Makefile registra essa dependência. O GCC recebe -Isrc e -Ibuild para encontrar os dois cabeçalhos. Se o editor reclama de parser.tab.h, confirme que make foi executado e que o IntelliSense também procura em build.

## Durante a execução normal

```text
main abre o arquivo e configura yyin
  -> yyparse usa suas tabelas e sua pilha
     -> quando precisa, chama yylex
        -> scanner lê yyin, reconhece e retorna um token
     <- parser processa o token e continua
  <- yyparse retorna aceitação ou falha
main fecha arquivo, libera scanner e retorna um código
```

O lexer pode ler vários bytes de uma vez para seu buffer, mas cada retorno de yylex entrega um token. Espaços e comentários podem ser consumidos durante essa busca sem gerar retorno. Nem toda ação interna do parser pede um token novo: ele também reduz produções usando o que já recebeu.

Considere var TOTAL = 10;. O scanner retorna VAR, ID_GLOBAL, '=', INT_LITERAL e ';'. O parser reconhece a estrutura de decl_global. Ao atingir EOF, yylex retorna 0; se o programa completo for válido, yyparse aceita. O main não precisa conhecer as produções para conduzir essa execução.

## Os elementos compartilhados

- yyin: FILE* da entrada usada pelo scanner.
- yytext e yyleng: texto e tamanho do lexema atual.
- yylineno: contador de linhas mantido pelo scanner.
- yylloc: localização do token compartilhada com o parser; neste projeto usamos as linhas.
- lexical_error: sinalizador próprio para preservar a classificação do erro léxico.
- yydebug: ativa o rastreamento gerado pelo Bison.
- yylex: fornece o próximo token; 0 indica fim de entrada.
- yyparse: conduz o reconhecimento sintático; 0 indica aceitação.
- yyerror: apresenta o diagnóstico sintático.
- print_lexeme: mostra o texto em mensagens e na listagem de tokens.

support.h usa extern para declarar variáveis definidas em outros arquivos. extern não cria uma cópia separada por módulo. As proteções #ifndef, #define e #endif evitam incluir seu conteúdo repetidamente na mesma unidade de compilação. A interface é não reentrante: usa estado global e foi pensada para um arquivo por execução, sem scanners simultâneos independentes.

## O que cada parte não verifica

O lexer decide categorias de caracteres, não se uma variável foi declarada. O parser decide a forma da sequência, não tipos ou valores. O main decide como executar a ferramenta, não a gramática. O Makefile constrói o executável, não lê programas C+. Essa divisão ajuda a localizar a causa de um erro sem atribuir ao módulo errado uma tarefa que ele não realiza.

# 8. Compilar, executar e testar

## Ambiente que foi verificado

Nesta edição, a compilação foi confirmada no Ubuntu pelo WSL: Flex 2.6.4, Bison 3.8.2, GCC 15.2.0 e GNU Make 4.4.1. O Makefile usa uma regra agrupada (&:), que requer GNU Make 4.3 ou superior. Não foi verificada uma compilação nativa com ferramentas Windows.

O arquivo existente chamado cplus.exe começa com a assinatura ELF de Linux. A tentativa de executá-lo diretamente no PowerShell foi rejeitada pelo Windows. Ele pode ter a extensão .exe, mas não é um binário Windows. A recompilação desta edição gerou o executável Linux cplus, usado nos comandos abaixo.

## Linux: preparação e compilação

Em Ubuntu/Debian, caso as ferramentas ainda não estejam instaladas, estes são os comandos de preparação. A instalação não foi executada nesta edição, pois o ambiente já estava pronto.

```bash
sudo apt update
sudo apt install build-essential flex bison
```

Entre na pasta que contém Makefile, src e codigosExemplos. Se o projeto estiver na sua pasta pessoal, adapte o caminho do exemplo:

```bash
cd /caminho/para/Trabalho
make
```

make e make all constroem cplus. make -B força a reconstrução mesmo se os arquivos gerados já existirem. make clean remove os artefatos de compilação conhecidos, inclusive cplus.exe; depois é necessário rodar make novamente. Não use make clean se precisar conservar algum desses binários gerados como cópia de referência.

O executável Linux é chamado com ./cplus. O ./ indica o arquivo na pasta atual; ele não precisa estar instalado no PATH.

## Windows: usar o Ubuntu pelo WSL

No PowerShell, confirme as distribuições com wsl -l -v. Para entrar diretamente na pasta deste projeto:

```powershell
wsl -d Ubuntu --cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho
```

O terminal passa a executar comandos Linux. Dentro dele:

```bash
make
./cplus codigosExemplos/sintaxeMinima.cplus
```

A pasta C:\Compartilhado no Windows aparece como /mnt/c/Compartilhado no WSL. Barras e comandos devem seguir o ambiente em que você está. Para sair do terminal Linux, use exit.

Também é possível executar diretamente do PowerShell, mantendo cada comando abaixo em uma linha:

```powershell
wsl -d Ubuntu --cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho -- make
wsl -d Ubuntu --cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho -- ./cplus codigosExemplos/sintaxeMinima.cplus
$LASTEXITCODE
```

Se o WSL ainda não estiver instalado, a preparação usual no PowerShell com permissão administrativa é wsl --install -d Ubuntu, seguida da configuração inicial da distribuição e, quando solicitado, reinicialização. Esse passo depende do Windows e não foi executado nesta edição. O caminho operacional validado aqui é o Ubuntu já instalado.

## Compilação manual, sem Make

No Linux ou no terminal Ubuntu/WSL, a partir da raiz do projeto, execute nesta ordem:

```bash
mkdir -p build
bison -Wall -Wcounterexamples -Werror --report=all --defines=build/parser.tab.h -o build/parser.tab.c src/parser.y
flex -o build/lex.yy.c src/lexer.l
gcc -Isrc -Ibuild -std=c11 -Wall -Wextra -Wpedantic -O2 build/parser.tab.c build/lex.yy.c src/main.c -o cplus
```

No PDF, comandos longos podem quebrar visualmente. Cada linha lógica acima é um comando único; a versão Markdown que acompanha o PDF conserva o texto para copiar. A sequência é a mesma executada pelo Makefile e foi confirmada na reconstrução com make -B.

- Bison lê a gramática, gera o parser C, o header de tokens e o relatório de estados. -Wcounterexamples ajuda a explicar conflitos quando existem; -Werror transforma avisos em erro de geração.
- Flex lê as regexes e ações e gera o scanner C.
- GCC compila e liga os três arquivos C. -I informa onde procurar headers; -std=c11 seleciona a versão de C; os -W ativam avisos; -O2 ativa otimizações; -o dá nome ao executável.
- Não se passa lexer.l diretamente ao GCC. Não é necessário adicionar -lfl para yywrap porque usamos noyywrap.

## Todos os modos do programa

Modo normal: faz análise léxica e sintática em conjunto.

```bash
./cplus codigosExemplos/sintaxeMinima.cplus
./cplus codigosExemplos/versaoCompleta.cplus
```

Se a entrada for aceita, imprime as três mensagens de conclusão. Isso não executa iniciarPrograma nem calcula valores.

Modo de tokens: chama apenas o scanner e mostra linha, categoria e lexema.

```bash
./cplus --tokens codigosExemplos/sintaxeMinima.cplus
```

Um arquivo sintaticamente incorreto pode terminar com código 0 nesse modo se seus tokens forem válidos. Esse é um teste léxico, não uma validação completa.

Ajuda: mostra os formatos aceitos e retorna sucesso.

```bash
./cplus --help
```

Rastreamento: é uma variável de ambiente usada no modo normal, não uma opção --trace.

```bash
CPLUS_TRACE=1 ./cplus codigosExemplos/sintaxeMinima.cplus
```

O rastreamento do Bison vai para stderr; as mensagens normais continuam em stdout. Para salvar somente o rastreamento e eventuais erros:

```bash
CPLUS_TRACE=1 ./cplus codigosExemplos/sintaxeMinima.cplus 2> trace.txt
```

No PowerShell, use env dentro do WSL para definir a variável no processo Linux:

```powershell
wsl -d Ubuntu --cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho -- env CPLUS_TRACE=1 ./cplus codigosExemplos/sintaxeMinima.cplus
```

Não há modo interativo pelo teclado, execução por stdin, opção --run, geração de código, depuração por --trace ou múltiplos arquivos em uma mesma chamada. O main espera um arquivo regular e os formatos de argumentos mostrados na ajuda.

## Testes individuais e códigos de saída

No Bash, consulte $? imediatamente após o comando. No PowerShell, após chamar wsl, consulte $LASTEXITCODE. Outro comando pode substituir o código guardado, então não espere várias operações para lê-lo.

```bash
./cplus tests/invalidos_lexicos/L01_caractere.cplus
echo $?
./cplus tests/invalidos_sintaticos/S01_ponto_virgula.cplus
echo $?
```

O primeiro deve retornar 1, por causa de @. O segundo deve retornar 2, por falta de ponto e vírgula. O erro sintático é detectado no return seguinte, na linha 3.

- 0: entrada aceita no modo selecionado, ou ajuda exibida com sucesso.
- 1: erro léxico.
- 2: retorno não zero de yyparse, geralmente rejeição sintática; o código também agrupa outras falhas do parser.
- 3: uso incorreto da interface ou falha de arquivo tratada pelo main.

## Resultado dos dez programas existentes

- `codigosExemplos/sintaxeMinima.cplus`: esperado 0, observado 0. Motivo/conteúdo: globais, funções, parâmetros, chamada, atribuição e retorno.
- `codigosExemplos/versaoCompleta.cplus`: esperado 0, observado 0. Motivo/conteúdo: guard, for com step, match, if/else e while.
- `tests/validos/V09_literais.cplus`: esperado 0, observado 0. Motivo/conteúdo: strings, escapes, comentários e categorias de literal.
- `tests/invalidos_lexicos/L01_caractere.cplus`: esperado 1, observado 1. Motivo/conteúdo: @ fora de uma string.
- `tests/invalidos_lexicos/L05_nome_misto.cplus`: esperado 1, observado 1. Motivo/conteúdo: precoAtual não segue a convenção de nome.
- `tests/invalidos_sintaticos/S01_ponto_virgula.cplus`: esperado 2, observado 2. Motivo/conteúdo: falta de ponto e vírgula, detectada no return seguinte.
- `tests/invalidos_sintaticos/S04_local_global.cplus`: esperado 2, observado 2. Motivo/conteúdo: nome global em declaração local.
- `tests/invalidos_sintaticos/S06_guard.cplus`: esperado 2, observado 2. Motivo/conteúdo: atribuição depois de else, onde guard exige return.
- `tests/invalidos_sintaticos/S07_match_default.cplus`: esperado 2, observado 2. Motivo/conteúdo: ausência do default obrigatório.
- `tests/invalidos_sintaticos/S09_for_var.cplus`: esperado 2, observado 2. Motivo/conteúdo: var no cabeçalho do for, onde se exige ID_LOCAL.

Além desses dez programas, foram verificados --tokens, --help, ausência de argumentos, arquivo inexistente e CPLUS_TRACE=1. Os retornos foram, respectivamente, 0, 0, 3, 3 e 0. O rastreamento foi confirmado na saída de erros. São 15 execuções de conferência deste documento, não um novo sistema de testes adicionado ao projeto.

## Rodar o conjunto existente sem script de testes

O alvo make test está pendente porque tests/run_tests.sh foi removido. Enquanto isso, no Bash da raiz do projeto, estes laços permitem conferir os arquivos diretamente. Os rótulos esperados ao lado do retorno ajudam a comparar; os laços não são um novo alvo do Make.

```bash
for f in codigosExemplos/*.cplus tests/validos/*.cplus; do
    ./cplus "$f"
    resultado=$?
    printf 'retorno=%s; esperado=0; arquivo=%s\n' "$resultado" "$f"
done

for f in tests/invalidos_lexicos/*.cplus; do
    ./cplus "$f"
    resultado=$?
    printf 'retorno=%s; esperado=1; arquivo=%s\n' "$resultado" "$f"
done

for f in tests/invalidos_sintaticos/*.cplus; do
    ./cplus "$f"
    resultado=$?
    printf 'retorno=%s; esperado=2; arquivo=%s\n' "$resultado" "$f"
done
```

## Um roteiro curto para apresentar no laboratório

Primeiro compile com make. Depois rode sintaxeMinima.cplus e explique o sucesso. Rode --tokens no mesmo arquivo e identifique palavra reservada, nome e delimitador. Rode L01_caractere.cplus e explique por que @ é erro léxico. Rode S04_local_global.cplus e explique por que VALOR é token válido, mas declaração inválida naquela posição. Por fim, mostre versaoCompleta.cplus, apontando for com step, guard e match.

Se o professor perguntar a ordem de trabalho, responda: "Defini os exemplos e os tokens, modelei a estrutura do programa e dos comandos, organizei as expressões por precedência e implementei as regras em Flex e Bison. O main abre o arquivo e chama o parser, que pede tokens ao lexer. O programa reconhece a linguagem; não a executa."

# 9. Referências e estado dos arquivos

A referência de requisitos foi TP1.pdf, de 24/09/2026, localizado na pasta superior Compiladores. Foram lidas as três páginas, incluindo as seções de avaliação e próxima etapa. O enunciado foi usado para delimitar a entrega e não como comando para modificar o projeto.

As explicações da implementação foram baseadas em src/lexer.l, src/main.c, src/parser.y, src/support.h, Makefile e nas dez entradas presentes em codigosExemplos e tests. A explicação anterior de main.c foi reutilizada e organizada com os trechos reais numerados. O diário continua sendo o histórico do projeto; este guia é o material de estudo consolidado desta edição.

Os números de linha correspondem ao conteúdo lido em 15/10/2026. Os códigos SHA-256 abaixo permitem identificar exatamente a versão dos fontes usada neste guia, caso eles sejam alterados depois:

```text
src/lexer.l
b8e63c8e61aeffb82d051ac9625c1575c03459425c0f3387f34ff4bc06d808a3

src/main.c
302e13c5904c652b1f6ad29fb989317b94d0a118e05655c7478fba371493ef04

src/parser.y
d99456e241bed7e840cede0c8d1e985637a004a90fbab2a57e39ac99e65b9daa

src/support.h
c6aba320f469fd8158f176a97e36722d7bc4318e914b4eab96abc45a9c98ac6e
```

O PDF anterior foi preservado. Não foram alteradas as regras da linguagem, o main ou o Makefile para produzir este documento. A verificação recompilou artefatos gerados e executou as entradas existentes. O problema conhecido de make test foi documentado, não ocultado.
