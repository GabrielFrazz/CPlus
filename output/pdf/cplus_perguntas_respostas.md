# C+ - Perguntas e respostas para a apresentação

Edição de 15/10/2026. Material de treino para o Trabalho Prático I de Compiladores, baseado na implementação atual. As perguntas são possibilidades de avaliação, não uma previsão do que o professor efetivamente perguntará.

## Como usar

Tente responder em voz alta antes de ler a resposta. Depois, abra o arquivo indicado e mostre a regra ou o trecho que sustenta sua explicação. Nos exercícios finais, diga primeiro se a entrada será aceita e em qual etapa ocorreria um erro.

Para uma revisão rápida, priorize as perguntas 01-05, 21-25, 28-30, 35-39, 43-45, 47-54 e 55-58. As demais ajudam a responder perguntas de aprofundamento. Não memorize apenas frases: consiga aplicar a resposta a um exemplo novo.

As respostas descrevem o código atual. Ideias como aceitar else if diretamente, restringir comandos depois de return ou ampliar os nomes de funções não foram implementadas. "Aceito" significa reconhecido pelo modo normal, salvo quando a pergunta disser expressamente que trata só dos tokens.

# 1. Fundamentos teóricos

## 01. O que seu trabalho faz? Ele já é um compilador completo?

**Resposta:** Ele implementa o reconhecimento léxico e sintático da linguagem C+. Recebe um arquivo, identifica seus tokens, verifica se a sequência obedece à gramática e informa sucesso ou erro. Não é um compilador completo: não verifica tipos, não gera código intermediário ou código de máquina e não executa o programa.

**Se aprofundar:** O TP1 dispensa análise semântica e geração de código intermediário. A mensagem de sucesso significa que a forma da entrada pertence à linguagem reconhecida, não que o programa produz um resultado correto.

## 02. Qual é a diferença entre compilador, interpretador e reconhecedor?

**Resposta:** Um compilador traduz um programa de uma linguagem para outra representação, como código intermediário, C ou código de máquina. Um interpretador realiza a execução do programa a partir de sua representação. Um reconhecedor decide se a entrada obedece a uma linguagem. Nosso trabalho implementa essa última função, usando etapas que também fazem parte de compiladores.

**Evite dizer:** "Todo compilador produz diretamente um executável" ou "o nosso return já executa a função C+". Nenhuma dessas afirmações descreve o projeto.

## 03. O que é token, lexema e padrão? Dê um exemplo.

**Resposta:** Lexema é o texto concreto encontrado, como TOTAL. Token é a categoria desse trecho, como ID_GLOBAL. Padrão é a descrição das formas aceitas para a categoria, neste caso a regex [A-Z][A-Z0-9_]*. Dois lexemas diferentes, como TOTAL e LIMITE, podem gerar a mesma categoria de token.

**Mostre:** Em src/lexer.l, a definição GLOBAL e a regra que retorna ID_GLOBAL. O retorno de yylex é o código da categoria; yytext contém o texto reconhecido.

## 04. Qual é a diferença entre análise léxica, sintática e semântica?

**Resposta:** A léxica organiza caracteres em tokens. A sintática verifica como esses tokens podem ser combinados. A semântica verifica condições de significado, como declaração prévia, tipos e compatibilidade de argumentos. O projeto implementa as duas primeiras, não a terceira.

**Exemplo:** @ fora de string é erro léxico; faltar ';' pode causar erro sintático; usar uma variável nunca declarada exigiria verificação semântica, que não fazemos.

## 05. O que são Flex e Bison? Eles são chamados toda vez que o programa roda?

**Resposta:** Flex gera o scanner C a partir de lexer.l. Bison gera o parser C e seu cabeçalho a partir de parser.y. Essas ferramentas são usadas na construção do executável. Quando ./cplus roda, ele executa o código C já gerado e compilado; não abre novamente lexer.l ou parser.y para interpretar suas regras.

**Mostre:** Makefile e os arquivos build/lex.yy.c, build/parser.tab.c e build/parser.tab.h.

## 06. Por que regexes no lexer e uma gramática no parser?

**Resposta:** Regexes são apropriadas para os padrões regulares dos tokens, como números e nomes. A gramática permite descrever a organização e o aninhamento de construções, como blocos e parênteses balanceados sem profundidade fixa. Separar as duas tarefas permite que o parser trabalhe com categorias, em vez de tratar cada caractere.

**Se aprofundar:** Um autômato finito, sozinho, não reconhece parênteses balanceados de profundidade arbitrária. Acrescentar memória ou lógica C ao scanner seria outra estratégia, não apenas escrever uma regex regular.

## 07. Qual é a relação entre expressões regulares e autômatos finitos?

**Resposta:** Expressões regulares e autômatos finitos descrevem a mesma classe de linguagens, as linguagens regulares. As regras lexicais podem ser transformadas em uma máquina de estados que percorre os caracteres. O Flex gera código para esse reconhecimento e executa a ação associada ao padrão escolhido.

**Cuidado:** As ações em C, os buffers e as variáveis do scanner são recursos adicionais da implementação. Não confunda o programa C inteiro com apenas a definição matemática de um autômato finito.

## 08. O que é uma gramática livre de contexto, formalmente?

**Resposta:** Podemos descrevê-la por G = (N, T, P, S): não terminais, terminais, produções e símbolo inicial. Cada produção tem um único não terminal no lado esquerdo. No projeto, programa é o símbolo inicial; decl_funcao é um não terminal; FUNC e ';' são terminais.

**Se aprofundar:** "Livre de contexto" significa que a aplicação de uma produção não exige inspecionar símbolos vizinhos do não terminal substituído. Não significa que a linguagem não tenha blocos ou que o programa não possa possuir escopos semânticos.

## 09. O que são derivação, árvore sintática e ambiguidade?

**Resposta:** Uma derivação aplica produções até obter uma sequência de terminais. Uma árvore de derivação mostra essa estrutura hierárquica. Uma gramática é ambígua se alguma sequência tiver mais de uma árvore de derivação. Derivações em ordens diferentes que produzem a mesma árvore não bastam para provar ambiguidade.

**No projeto:** Podemos desenhar a estrutura de uma expressão para estudar, mas o código não constrói uma AST explícita. Reconhecer a estrutura e armazenar uma árvore são tarefas diferentes.

## 10. O que faltaria para evoluir este trabalho para etapas posteriores?

**Resposta:** Seria preciso definir a semântica, transportar valores ou nós de árvore, manter informações de símbolos e escopos, verificar tipos e outros requisitos e, conforme a próxima etapa, gerar código ou interpretar uma representação. Uma tabela de símbolos poderia guardar declarações; ações semânticas poderiam construir uma AST.

**Cuidado:** Isso é uma possibilidade de evolução. O enunciado atual diz que haverá extensão no TP2, mas não especifica aqui todos os requisitos futuros. Não apresente essas estruturas como já implementadas.

# 2. Linguagem e decisões de projeto

## 11. Quais construções sua linguagem oferece?

**Resposta:** Declarações com var, atribuições, expressões aritméticas, relacionais e lógicas, funções com func, chamadas, return, if/else, while e for por intervalo com step opcional. Há também guard e match como recursos adicionais. A sintaxe usa parênteses, chaves e ponto e vírgula conforme cada construção.

**Mostre:** codigosExemplos/versaoCompleta.cplus. O exemplo demonstra reconhecimento das construções; não comprova execução ou consistência de tipos.

## 12. Como você diferencia variáveis globais e locais?

**Resposta:** O lexer classifica nomes maiúsculos como ID_GLOBAL e minúsculos como ID_LOCAL, conforme as regexes. O parser exige ID_GLOBAL na declaração do topo e ID_LOCAL na declaração de um bloco. Em referências e atribuições, identificador_variavel permite as duas categorias.

**Se aprofundar:** Isso aplica convenções de nome e posição sintática. Não existe tabela de símbolos verificando se um identificador foi declarado ou resolvendo escopos.

## 13. A linguagem é case sensitive? IN e RANGE precisam ser escritos em maiúsculas?

**Resposta:** Ela distingue maiúsculas de minúsculas. Mas IN e RANGE são nomes internos de tokens. Na entrada escrevemos in e .., respectivamente. A regra "in" retorna IN; a regra ".." retorna RANGE. Escrever IN no arquivo produz ID_GLOBAL e não o token de palavra reservada esperado no for.

**Exemplo:** var é palavra reservada; VAR é nome global; Var não segue as convenções e causa erro léxico.

## 14. Como funcionam declarações e chamadas de funções?

**Resposta:** Uma declaração tem func, nome ID_FUNCAO, parâmetros locais entre parênteses e um bloco. Uma chamada tem o nome ID_FUNCAO e argumentos entre parênteses, sem func. Parâmetros são nomes; argumentos são expressões. A chamada pode aparecer dentro de uma expressão maior.

**Limite:** Não verificamos se a função existe, se foi declarada antes, se a quantidade de argumentos coincide ou se ela retorna um tipo compatível.

## 15. O que é um literal? Por que há uma regra só para isso?

**Resposta:** É um valor escrito diretamente, como 10, 2.5, "ola", true, false ou null. A regra literal agrupa as seis categorias correspondentes para reutilizá-las na gramática. valor é um identificador; "valor" é um literal de string. O lexer distingue essas categorias antes de o parser usar a regra.

**Detalhe:** -10 usa dois tokens, '-' e INT_LITERAL. O menos é tratado pela regra unária; em rótulos do match há alternativas específicas para números negativos.

## 16. Por que expressao_primaria tem literal, variável, chamada, parênteses e match?

**Resposta:** São construções que podem funcionar como uma unidade dentro de expressões maiores. 10 é um valor direto; x é uma referência; calcularSoma(1, 2) é uma chamada; (a + b) é um agrupamento; match também pode ocupar o lugar de uma expressão.

**Cuidado:** Primária não significa "um token só". Uma chamada ou um agrupamento pode conter muitos tokens. Ela é uma unidade para os operadores que aparecem ao redor.

## 17. Como é o for? O que significam in, .. e step?

**Resposta:** A forma é for (i in inicio..fim step passo) { ... }. in separa o nome local do intervalo; .. separa as duas expressões de limite; step introduz uma expressão opcional de passo. O cabeçalho não aceita var e não usa a sintaxe de três partes do for de C.

**Limite:** O reconhecedor não executa o intervalo, não valida passo zero, não impõe declaração prévia de i e não implementa um valor padrão de passo. Reconhecer a forma não define sozinho toda a semântica de execução.

## 18. Para que serve guard e qual é sua forma exata?

**Resposta:** A intenção é representar uma condição de guarda com uma saída antecipada. A sintaxe implementada é guard (expressao) else return expressao;. O parser exige else e return; não aceita qualquer comando depois de else.

**Exemplo:** guard (valor > 0) else return 0; é aceito. guard (valor > 0) else valor = 0; é rejeitado. O projeto não executa essa decisão.

## 19. Por que match é uma expressão? O default é obrigatório?

**Resposta:** Porque ele pode aparecer onde uma expressão é esperada, por exemplo na inicialização de uma variável ou após return. A gramática exige pelo menos um caso comum e exatamente um default no final. Cada caso associa um literal a uma expressão por =>. A vírgula após a expressão do default é opcional.

**Limite:** Não verificamos casos duplicados nem compatibilidade dos resultados. Um match só com default é rejeitado pela lista não vazia de casos comuns.

## 20. O que foi deixado fora da linguagem? Por quê?

**Resposta:** Pipeline |> e defer foram retirados do escopo. Também são rejeitados break, continue, ++ e --. A ideia é manter um reconhecedor compatível com o TP1, com recursos suficientes para as construções pedidas e uma implementação que possa ser explicada.

**Distinção:** Essas sequências são proibidas pelas regras normais do lexer. Dentro de strings e comentários, o tratamento é outro. O projeto também não oferece análise semântica, execução ou geração de código.

# 3. Lexer, regexes e erros léxicos

## 21. Como o arquivo lexer.l é organizado?

**Resposta:** Há três seções separadas por %%. A primeira contém opções, estados, código C inicial e definições de regexes. A segunda contém padrões e ações. A terceira contém código C auxiliar, neste caso fail_lexically. O bloco %{ ... %} é copiado como C para o scanner gerado.

**Mostre:** As definições DIGIT, VERB, FUNCTION, GLOBAL, LOCAL e WORD antes do primeiro %%. Definir uma regex ali não retorna um token; a ação fica na seção de regras.

## 22. Explique [a-z][a-z0-9_]* e a diferença entre * e +.

**Resposta:** O primeiro caractere deve ser uma letra minúscula ASCII. Depois podem aparecer zero ou mais letras minúsculas, dígitos ou sublinhados. O * significa zero ou mais repetições; + significa uma ou mais. Portanto x e preco_atual são nomes locais válidos; _x e precoAtual não são.

**Se aprofundar:** O ^ no início de uma classe, como [^\r\n], nega a classe. {DIGIT} expande uma definição nomeada. Os intervalos a-z e A-Z usados aqui não incluem letras acentuadas.

## 23. Por que há uma lista literal de verbos? A regex entende português?

**Resposta:** Não. VERB é um conjunto finito de prefixos aceitos. FUNCTION combina um desses prefixos com uma letra maiúscula e um restante permitido. Isso torna objetiva a convenção de nomes do trabalho. Não é um classificador gramatical de verbos do português.

**Exemplo:** calcularSoma é ID_FUNCAO. inventarCoisa é rejeitado porque inventar não está na lista. Aceitar qualquer prefixo minúsculo seria uma mudança de política, não um reconhecimento automático de verbos.

## 24. Como o Flex escolhe entre duas regras que combinam com a entrada?

**Resposta:** Escolhe a correspondência mais longa; em empate, escolhe a regra que aparece primeiro. Em var, a palavra reservada vence LOCAL pelo desempate de ordem. Em varx, LOCAL vence porque reconhece quatro caracteres, enquanto a regra literal var reconheceria três.

**Cuidado:** Não diga apenas "a primeira regra sempre ganha". A ordem só resolve empates de comprimento. Referência: manual Flex, seção How the Input Is Matched.

## 25. Por que existe WORD se já existem GLOBAL, LOCAL e FUNCTION?

**Resposta:** WORD captura sequências malformadas compostas por letras, dígitos e sublinhados. Isso evita aceitar partes de uma palavra inválida como tokens independentes. Em 12abc, WORD reconhece cinco caracteres e a regra de inteiro apenas dois; por isso ocorre erro. Em TOTAL, GLOBAL e WORD empatam, e GLOBAL vem antes.

**Mostre:** A regra de WORD depois das regras válidas, retornando fail_lexically.

## 26. Como o lexer distingue inteiros, decimais, números negativos e intervalos?

**Resposta:** Inteiros usam {DIGIT}+. Decimais exigem dígitos dos dois lados de um ponto literal. O sinal negativo é separado. Em 1..3, a regex decimal não consegue usar o primeiro ponto, porque logo depois vem outro ponto, não um dígito. O resultado é INT_LITERAL, RANGE, INT_LITERAL.

**Limites:** .5, 5. e notação como 1e3 não são literais numéricos válidos nesta implementação. 001 é aceito; o lexer não converte o lexema para um número C.

## 27. Por que alguns tokens são nomes e outros são caracteres como ';'?

**Resposta:** Palavras reservadas, categorias de identificadores e operadores de vários caracteres recebem códigos nomeados, como VAR ou EQ. Para símbolos simples, o lexer devolve o código de yytext[0]. Assim, o parser pode exigir diretamente ';', '+' ou '{'. As duas formas são códigos inteiros de token.

**Exemplo:** == retorna EQ; = retorna '='. O token de atribuição e o de igualdade são diferentes.

## 28. STR e COMMENT são nativos do Flex? O que %x faz?

**Resposta:** STR e COMMENT são nomes escolhidos por nós. %x os declara como estados exclusivos: as regras comuns sem prefixo não ficam ativas neles. BEGIN muda o estado; INITIAL é o estado inicial fornecido pelo Flex. Entrar em STR não cria sozinho o reconhecimento de strings: precisamos das regras de abertura, conteúdo, escapes, fechamento e erros.

**Base:** Manual Flex, Start Conditions. A exclusividade explica por que @ ou var dentro de uma string não são tratados pelas regras normais.

## 29. Para que serve yymore? Quando a string retorna um token?

**Resposta:** yymore pede ao scanner que anexe o próximo trecho ao texto já reconhecido em yytext. Na string, a abertura, os trechos comuns e os escapes acumulam texto. A aspa final volta a INITIAL e retorna STRING_LITERAL. Uma string completa produz um token, não um token por caractere.

**Limite:** O código conserva a escrita dos escapes. Não transforma os caracteres barra-n em uma quebra de linha no valor de uma string executada.

## 30. Quais são os quatro erros de string e como diferenciá-los?

**Resposta:** Escape inválido: barra seguida de um caractere não permitido, como q. Escape incompleto: barra sem um segundo caractere válido disponível, como antes de EOF ou de quebra literal. Quebra de linha literal: CR ou LF dentro da string. String não fechada: EOF ainda no estado STR, sem aspa final.

**Detalhe:** Os escapes permitidos são barra-barra, barra-aspa, barra-n, barra-t e barra-r. Se há uma barra imediatamente antes da quebra de linha, a regra de escape incompleto pode detectar o problema antes da regra de quebra literal. Os diagnósticos usam a linha de abertura.

## 31. Como os comentários são ignorados? Há comentários aninhados?

**Resposta:** // consome até antes de CR ou LF. /* ativa COMMENT; nesse estado o scanner ignora o conteúdo até */. EOF antes do fechamento gera erro. Não há implementação de comentários de bloco aninhados: outro /* no conteúdo não empilha um novo nível.

**Mostre:** A regra de fechamento */ reconhece dois caracteres e vence a regra que consome um asterisco isolado. Ignorar um comentário significa não retornar token para ele.

## 32. Explique as opções no início do lexer.

**Resposta:** noyywrap dispensa yywrap no fim da entrada. nodefault remove a regra implícita que copiaria caracteres desconhecidos para a saída. yylineno mantém a contagem de linhas. nounput e noinput evitam gerar duas funções auxiliares que não usamos. never-interactive configura leitura não interativa, coerente com a entrada por arquivo regular.

**Cuidado:** noinput não impede ler arquivos; ele desabilita uma função auxiliar específica chamada input. nodefault não cria mensagens de erro sozinho: as nossas regras de erro fazem isso.

## 33. Como as linhas e os erros léxicos chegam ao main e ao parser?

**Resposta:** YY_USER_ACTION copia yylineno para os campos de linha de yylloc antes das ações normais. opening_line guarda o início de strings e comentários. fail_lexically marca lexical_error, apresenta a mensagem e retorna INVALID. O main consulta o sinalizador; yyerror evita repetir um diagnóstico sintático para a mesma causa.

**Limite:** Usamos localização por linhas, sem cálculo próprio de colunas. Em EOF há regras explícitas. O sinalizador lexical_error é definido por nós, não automaticamente pelo Flex.

## 34. Para que servem a regra '.' e a regra <<EOF>>?

**Resposta:** O ponto sozinho reconhece um caractere, exceto LF por padrão, e funciona como o último recurso para diagnosticar um caractere inesperado. Espaços e quebras já têm regras próprias. <<EOF>> trata o fim da entrada: em INITIAL retorna 0; em STR e COMMENT informa fechamento ausente.

**Cuidado:** EOF não é um texto escrito no arquivo. Retornar 0 encerra a sequência de tokens; retornar INVALID sinaliza erro. As regras com prefixo de estado determinam qual comportamento de EOF se aplica.

# 4. Gramática, Bison e reconhecimento

## 35. Como provar que a gramática do projeto é livre de contexto?

**Resposta:** Examine as produções: cada lado esquerdo contém um único não terminal, como comando ou expressao_aditiva. O lado direito contém terminais e não terminais. Essa é a forma de uma produção livre de contexto. Separar ID_LOCAL e ID_GLOBAL no lexer apenas fornece terminais diferentes à gramática.

**Evite dizer:** "É livre de contexto porque usei Bison" ou "porque não tem recursão à esquerda". A classificação decorre da forma das produções; a gramática atual tem recursão à esquerda.

## 36. O que são itens_topo e item_topo? Como o parser sabe o que eles representam?

**Resposta:** item_topo é uma declaração global ou uma declaração de função. itens_topo é uma lista não vazia desses elementos. Os nomes foram escolhidos por nós; seu significado vem das produções, que conectam esses não terminais às sequências concretas de tokens.

```text
programa -> itens_topo
itens_topo -> item_topo | itens_topo item_topo
item_topo -> decl_global | decl_funcao
```

**Exemplo:** Uma função inteira é um item do topo; seus comandos internos não são itens do topo.

## 37. O que %empty significa? Arquivo vazio e bloco vazio são aceitos?

**Resposta:** %empty representa a sequência vazia: a alternativa não consome nenhum token. comandos permite vazio, então {} é um bloco válido. itens_topo exige pelo menos um item, então um arquivo vazio, só com espaços ou só com comentários é rejeitado.

**Exemplo:** func iniciarPrograma() {} é aceito. Não há obrigação sintática de um return. Um arquivo só com var TOTAL; também é aceito, pois não exigimos uma função principal.

## 38. Por que comandos permite escrever algo depois de return?

**Resposta:** Porque RETURN expressao ';' é uma alternativa de comando, e comandos pode continuar acrescentando comandos depois de qualquer alternativa. Portanto o parser aceita return 0; var x;. O reconhecedor não analisa alcançabilidade e não executa o retorno.

**Se aprofundar:** Poderíamos restringir um return direto ao final do bloco por uma mudança gramatical. Isso não resolveria toda a análise de fluxo, como retornos dentro de condicionais e blocos aninhados. Essa mudança não está implementada.

## 39. Qual é a diferença entre declaração, atribuição e expressão?

**Resposta:** A declaração introduz sintaticamente um nome com var. A atribuição tem identificador_variavel '=' expressao ';'. Uma expressão pode representar literal, referência, chamada e combinações de operadores. Atribuição é um comando separado, não uma alternativa de expressao.

**Consequência:** x = y = 1; é rejeitado. Por outro lado, 1 + 2; é aceito dentro de um bloco, porque comando permite expressao ';', mesmo sem utilidade de execução.

## 40. A linguagem aceita else if? Como evita o dangling else?

**Resposta:** Não aceita else if diretamente: depois de ELSE a regra atual exige bloco. Podemos escrever else { if (...) { ... } }. Os blocos obrigatórios delimitam os corpos e evitam a ambiguidade clássica de associar um else a um entre dois ifs sem chaves.

**Se aprofundar:** Adicionar ELSE condicional como alternativa permitiria o encadeamento direto, mas seria uma alteração a validar com Bison e testes. A resposta sobre o código atual continua sendo "use o if dentro do bloco do else".

## 41. Como a gramática trata listas de parâmetros e argumentos?

**Resposta:** Uma regra opcional permite lista vazia; outra regra forma a lista não vazia com um elemento ou uma lista anterior seguida de vírgula e novo elemento. Parâmetros usam ID_LOCAL; argumentos usam expressao. Isso permite chamadas com contas ou chamadas aninhadas.

**Limite:** Não há vírgula final nessas listas. A vírgula final opcional existente no projeto pertence ao match, não a todas as listas.

## 42. Como a gramática garante um único default no fim do match?

**Resposta:** casos_match só reúne casos comuns. A produção principal de expressao_match acrescenta, depois dessa lista, uma vírgula e exatamente um DEFAULT ARROW expressao. Como DEFAULT não é alternativa de literal_caso, ele não pode entrar como caso comum no meio da lista.

**Detalhe:** literal_caso inclui literal e versões negativas de inteiro/decimal. Não permite qualquer expressão à esquerda da seta. Duplicidade de literais de caso exigiria outra verificação e atualmente é aceita.

## 43. Bison faz LL? Qual algoritmo é usado neste projeto?

**Resposta:** Não. A configuração padrão usada aqui gera um parser LALR(1), da família LR. Ele reconhece de baixo para cima usando estados e uma pilha. LL é uma abordagem descendente; em uma implementação recursiva direta, seria necessário tratar a recursão à esquerda de outra forma.

**Se aprofundar:** LR lê a entrada da esquerda para a direita e corresponde a uma derivação mais à direita em ordem inversa; o 1 indica até um token de antecipação nas decisões. Bison também oferece outras configurações, mas não são as usadas aqui. Base: manual Bison, Tuning LR e Glossary.

## 44. O que são shift, reduce e recursão à esquerda?

**Resposta:** Shift incorpora um token à pilha de análise. Reduce reconhece uma produção e substitui a sequência correspondente por seu não terminal, atualizando o estado. Recursão à esquerda ocorre quando uma produção pode começar pelo próprio não terminal, como A -> A '+' B. Ela é apropriada ao parser LR deste projeto.

**No código:** Listas e níveis binários usam essa forma. A gramática não vira automaticamente uma função C recursiva para cada não terminal. Base para shift/reduce: manual Bison, The Bison Parser Algorithm.

## 45. O que é um conflito do Bison? %expect 0 resolve conflitos?

**Resposta:** Um conflito shift/reduce ocorre quando a construção das tabelas encontra alternativas de deslocar ou reduzir; reduce/reduce envolve duas reduções. %expect 0 declara que esperamos zero conflitos shift/reduce, mas não os resolve. O Makefile usa -Werror para tratar avisos como erros de geração.

**Cuidado:** Conflito não prova sozinho ambiguidade: também pode refletir uma limitação da construção de tabelas escolhida. Da mesma forma, gerar sem conflitos não garante que a linguagem projetada seja exatamente a desejada; exemplos e revisão das regras continuam necessários.

## 46. Para que servem parse.error detailed, parse.lac full e %locations?

**Resposta:** parse.error detailed pede diagnósticos com mais informação. parse.lac full ativa verificações de viabilidade do token de antecipação para melhorar a detecção e os tokens esperados nas mensagens. %locations habilita o suporte a localização, incluindo yylloc. Nosso lexer preenche os campos de linha.

**Limite:** Essas diretivas não acrescentam tipos, execução ou recuperação automática. Não há produções de recuperação com o símbolo especial error para coletar vários erros independentes em uma mesma análise.

# 5. Expressões, precedência e associatividade

## 47. Qual é a precedência dos operadores da linguagem?

**Resposta:** Da menor para a maior: ||; &&; == e !=; <, <=, > e >=; + e - binários; *, / e %; ! e - unários; formas primárias. Parênteses permitem conter uma expressão completa e alterar o agrupamento.

**Mostre:** A cadeia de regras que vai de expressao_ou até expressao_primaria. A precedência foi codificada por níveis, sem declarações %left ou %right no parser atual.

## 48. Por que 2 + 3 * 4 se agrupa como 2 + (3 * 4)?

**Resposta:** A soma aceita uma expressão multiplicativa inteira como operando. Já uma multiplicação não pode receber uma soma sem parênteses como operando. Por isso 3 * 4 pode ficar dentro do lado direito da soma, mas 2 + 3 não pode formar um produto sozinho.

```text
soma -> soma '+' produto | produto
produto -> produto '*' primaria | primaria

        +
       / \
      2   *
         / \
        3   4
```

**Cuidado:** A árvore mostra agrupamento. O programa não calcula 14 nem constrói essa AST explicitamente.

## 49. Se a expressão é só 10, como ela atravessa todos os níveis?

**Resposta:** Cada nível tem uma alternativa de passagem sem operador. Assim, uma expressão não precisa conter OR, AND ou soma para atravessar esses níveis. Na derivação, escolhemos as alternativas simples até chegar ao literal.

```text
expressao -> expressao_ou -> expressao_e
-> expressao_igualdade -> expressao_relacional
-> expressao_aditiva -> expressao_multiplicativa
-> expressao_unaria -> expressao_primaria
-> literal -> INT_LITERAL
```

**Detalhe:** Esse desenho explica a derivação. O parser LR reconhece por reduções de baixo para cima, conforme suas tabelas e o token de antecipação.

## 50. Qual a diferença entre precedência e associatividade?

**Resposta:** Precedência decide como operadores de níveis diferentes se agrupam; associatividade decide cadeias do mesmo nível. A multiplicação tem precedência sobre a soma. Já 10 - 3 - 2 é agrupado como (10 - 3) - 2 porque o nível aditivo usa recursão à esquerda.

**Outro exemplo:** 20 / 5 * 2 agrupa como (20 / 5) * 2, pois divisão e multiplicação compartilham um nível associativo à esquerda. Não confunda isso com ordem de avaliação de argumentos ou efeitos colaterais.

## 51. Como os parênteses conseguem mudar a precedência?

**Resposta:** A regra expressao_primaria permite '(' expressao ')'. Dentro dos parênteses, voltamos à expressão completa; por fora, o agrupamento inteiro funciona como uma primária. Assim, (2 + 3) pode ser um operando da multiplicação em (2 + 3) * 4.

**Se aprofundar:** A recursão permite parênteses aninhados sem um limite fixo escrito na gramática, embora a execução sempre esteja limitada pelos recursos disponíveis.

## 52. Como a gramática distingue menos unário de subtração?

**Resposta:** O token '-' é o mesmo; a posição na produção determina o papel. Em expressao_unaria -> '-' expressao_unaria, ele é prefixo, como -x. Em expressao_aditiva -> expressao_aditiva '-' expressao_multiplicativa, é binário, como a - b.

**Armadilha:** x - -1 pode ser reconhecido com dois sinais separados. x--1 encontra a sequência -- proibida pelo lexer. !!x é possível porque ! pode anteceder outra expressão unária.

## 53. A ordem das produções no arquivo determina a precedência?

**Resposta:** Não neste projeto. A precedência vem de quais não terminais cada regra permite como operandos. Mover a definição de expressao_multiplicativa para outra posição do arquivo não muda essa relação. O símbolo inicial também está declarado explicitamente com %start programa.

**Distinção:** No lexer, a ordem de regras decide empates de comprimento. Em outra estratégia Bison, a ordem de declarações de precedência como %left pode importar. Essas são situações diferentes da organização por níveis que usamos aqui.

## 54. Se o agrupamento está certo, o parser já calcula e valida os tipos?

**Resposta:** Não. As produções não possuem ações semânticas para calcular valores, construir AST ou verificar tipos. Uma expressão pode ter agrupamento sintático definido e ainda ser inadequada para uma semântica futura, como "texto" - 1 ou 10 / 0.

**Outro limite:** a < b < c é sintaticamente aceito e agrupado à esquerda. Isso não significa que foi implementada a interpretação matemática de duas comparações combinadas.

# 6. Main e integração dos módulos

## 55. Por que main.c tem tantas linhas se basta juntar os analisadores?

**Resposta:** A integração central é abrir a entrada em yyin e chamar yyparse. O restante cuida dos argumentos, mensagens, nomes dos tokens, ajuda, modo léxico, depuração, erros de arquivo e liberação de recursos. print_lexeme e token_name são auxiliares de apresentação, não implementações da gramática.

**Mostre:** fopen na linha 98 e yyparse na linha 116 da versão atual. A execução começa em main, não na primeira função escrita no arquivo.

## 56. O que é yyin? O main passa pedaços do arquivo ao lexer?

**Resposta:** yyin é um FILE* que indica a entrada do scanner. O main abre o arquivo com fopen e guarda essa referência. Quem lê os bytes e mantém seu buffer é o scanner. O main não divide o texto em pedaços nem monta uma lista de tokens para entregar ao parser.

**Detalhe:** "rb" significa leitura binária, sem certas traduções automáticas dos bytes. Não transforma o conteúdo textual em código de máquina.

## 57. Quem chama yylex no modo normal? O que acontece quando ele retorna?

**Resposta:** O main chama yyparse uma vez, e o parser chama yylex quando precisa de um token. Cada retorno normal de yylex fornece uma categoria; na próxima chamada, o scanner continua da posição anterior. Ao chegar ao fim da entrada, retorna 0. O main aguarda yyparse terminar.

**Cuidado:** O parser também pode realizar reduções sem pedir um novo token. Não há uma passagem léxica completa seguida de uma segunda passagem sintática independente nesta execução.

## 58. O que muda com --tokens?

**Resposta:** O próprio main chama yylex em um laço, imprime linha, categoria e lexema e não chama yyparse. É um modo de inspeção do léxico. Uma entrada com tokens válidos, mas sintaxe errada, pode retornar sucesso nesse modo.

**Exemplo:** Um arquivo sem ';' pode ser rejeitado no modo normal e ter todos os tokens listados com sucesso por --tokens. O significado do sucesso depende do modo selecionado.

## 59. Para que serve print_lexeme? Ela interpreta a string da linguagem?

**Resposta:** Ela imprime o texto entre aspas e representa caracteres especiais de forma visível, evitando que quebras de linha e tabulações desorganizem a mensagem. Pode ser usada em erros e na listagem de tokens. Não valida regexes nem calcula o valor de uma string C+.

**Exemplo:** Ao mostrar uma quebra de linha real, imprime barra-n. Isso é formatação do diagnóstico, diferente de converter um escape em um valor de execução.

## 60. O que token_name e a macro TOKEN_NAME fazem?

**Resposta:** token_name converte o código inteiro do token em um nome legível. A macro TOKEN_NAME(VAR) expande para case VAR: return "VAR". O # da macro transforma o argumento em texto; a expansão acontece no pré-processamento de C.

**Cuidado:** Essa função não decide se um token é válido na gramática. O parser trabalha com os códigos; os nomes impressos são para quem lê a saída.

## 61. Por que support.h usa extern? Para que serve parser.tab.h?

**Resposta:** extern declara variáveis definidas em outro arquivo, sem criar uma cópia independente para cada módulo. support.h compartilha a interface do scanner e as funções auxiliares. parser.tab.h é gerado pelo Bison e compartilha códigos de tokens e declarações do parser.

**Se aprofundar:** #include disponibiliza declarações ao compilador; quem liga as definições dos arquivos C é o linker. As proteções #ifndef/#define/#endif evitam inclusões repetidas do header na mesma unidade de compilação.

## 62. Por que existe lexical_error se yyparse já retorna falha?

**Resposta:** Porque uma falha léxica pode também fazer o parser rejeitar a entrada. O sinalizador preserva a causa: yyerror não imprime uma segunda mensagem sintática, e o main retorna 1 para erro léxico antes de testar result e retornar 2 para falha do parser.

**Mostre:** fail_lexically no lexer, o início de yyerror no parser e as verificações finais de main.

## 63. Como funciona CPLUS_TRACE? Isso altera a linguagem aceita?

**Resposta:** O main consulta a variável de ambiente. Se ela existe e vale "1", atribui 1 a yydebug. Com o suporte gerado por parse.trace, o Bison mostra seu processo de análise em stderr. Isso permite observar estados, tokens e reduções, sem alterar as produções aceitas.

**Uso no Bash:** CPLUS_TRACE=1 ./cplus codigosExemplos/sintaxeMinima.cplus. Não existe uma opção --trace no main. No modo --tokens, yyparse não é chamado e não há esse rastreamento sintático.

## 64. O que o main valida e libera antes de terminar?

**Resposta:** Valida o formato dos argumentos, consulta o caminho com stat, exige arquivo regular e verifica a abertura. Depois da análise, consulta o indicador de erro de leitura com ferror, fecha o arquivo com fclose e libera os recursos do scanner com yylex_destroy. Então escolhe o código de saída.

**Detalhes:** argc conta também o nome do executável. strcmp retorna zero quando os textos são iguais. A interface usa variáveis globais e foi projetada para um arquivo por execução, não para scanners simultâneos independentes.

# 7. Compilação, testes e entrega

## 65. Qual é a ordem de compilação? Quais arquivos são gerados?

**Resposta:** Bison gera build/parser.tab.c e build/parser.tab.h a partir de parser.y. Flex gera build/lex.yy.c a partir de lexer.l. O GCC compila e liga esses dois C com main.c. O Makefile registra a dependência do scanner em relação ao header de tokens. O alvo padrão é cplus.

**Comandos:** make constrói; make -B força a reconstrução; make clean remove os artefatos gerados conhecidos. A regra agrupada &: requer GNU Make 4.3 ou superior. Os arquivos gerados podem ser grandes sem que o código autoral seja grande.

## 66. Como compilar manualmente e por que usar -Isrc e -Ibuild?

**Resposta:** Esses argumentos indicam diretórios de busca dos headers: support.h está em src e parser.tab.h em build. A sequência manual abaixo corresponde à receita de construção. Não editamos os arquivos gerados para corrigir a linguagem; alteramos .l ou .y e geramos novamente.

```bash
mkdir -p build
bison --defines=build/parser.tab.h -o build/parser.tab.c src/parser.y
flex -o build/lex.yy.c src/lexer.l
gcc -Isrc -Ibuild -std=c11 build/parser.tab.c build/lex.yy.c src/main.c -o cplus
```

**Se aprofundar:** O Makefile acrescenta opções de avisos, relatório e otimização. noyywrap dispensa a ligação de libfl apenas para fornecer yywrap. No editor, o includePath também precisa considerar build; isso é separado das opções usadas pelo compilador.

## 67. Como você roda no Windows e no Linux?

**Resposta:** No Linux, entro na raiz do projeto, executo make e depois ./cplus arquivo.cplus. No Windows, o ambiente verificado é Ubuntu pelo WSL; uso os mesmos comandos dentro dele. O diretório do Windows C:\Compartilhado aparece como /mnt/c/Compartilhado.

```powershell
wsl -d Ubuntu --cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho
```

**Cuidado:** O arquivo chamado cplus.exe deste projeto tem formato ELF de Linux. A extensão não o transforma em executável Windows. Uma compilação nativa Windows exigiria uma cadeia de ferramentas adequada; não é o caminho validado aqui.

## 68. Quais modos e testes você demonstraria no laboratório?

**Resposta:** Primeiro uma entrada válida no modo normal; depois a mesma entrada com --tokens; em seguida um erro léxico e um sintático. --help mostra os formatos aceitos e CPLUS_TRACE=1 permite explicar o reconhecimento. Os dez programas existentes incluem três válidos, dois erros léxicos e cinco sintáticos.

```bash
./cplus codigosExemplos/sintaxeMinima.cplus
./cplus --tokens codigosExemplos/sintaxeMinima.cplus
./cplus tests/invalidos_lexicos/L01_caractere.cplus
./cplus tests/invalidos_sintaticos/S04_local_global.cplus
./cplus --help
```

**Estado atual:** make test chama tests/run_tests.sh, mas esse arquivo está ausente. Não apresente esse alvo como funcional. Os programas de teste podem ser executados individualmente pelos comandos existentes.

## 69. O que significam os códigos de saída e a linha do erro?

**Resposta:** 0 significa sucesso no modo escolhido; 1, erro léxico; 2, retorno não zero do parser; 3, erro de argumentos ou de arquivo tratado pelo main. No Bash, leio $? logo depois do comando. No PowerShell, depois de chamar wsl, leio $LASTEXITCODE.

**Detalhe:** A linha do erro sintático é onde o problema foi detectado. Se falta ';', o parser pode reclamar do return seguinte. O código 2 também agrupa outras falhas de yyparse, como esgotamento de memória; não é uma prova de que toda falha possível é sintática.

## 70. Quais arquivos você precisa entregar e explicar?

**Resposta:** Os fontes src/lexer.l, src/parser.y, src/main.c e src/support.h, os programas válidos e inválidos e instruções para reproduzir a execução. Incluir Makefile facilita a compilação. build e os executáveis são regeneráveis; os fontes autorais são essenciais.

**Distinção:** Essa é a organização técnica recomendada para este projeto. O TP1 exige a linguagem, os analisadores, erros, testes e capacidade de explicá-los, mas não determina uma árvore exata de arquivos ou um nome de ZIP. O README atual só tem o título; não o apresente como um manual completo.

# 8. Perguntas práticas: aceite, rejeite e justifique

Para cada caso, leia o programa e diga primeiro o resultado. As classificações abaixo se referem ao modo normal. Os exemplos completos desta seção foram conferidos com o reconhecedor; as comparações léxicas da pergunta 74 foram verificadas em contexto de programa.

## 71. Este arquivo, sem nenhuma função, é válido? E se trocar var por VAR?

```c
var TOTAL = 10;
```

**Resposta:** É válido, retorno 0: programa exige uma lista não vazia de itens, e uma declaração global é um item suficiente. Não há exigência de função principal. Se escrever VAR TOTAL = 10;, VAR vira ID_GLOBAL, e a entrada é rejeitada sintaticamente, retorno 2, porque falta o token VAR da palavra reservada var.

## 72. Qual etapa rejeita esta declaração?

```c
func iniciarPrograma() {
    var TOTAL = 10;
}
```

**Resposta:** O parser, retorno 2. TOTAL é um ID_GLOBAL válido para o lexer, mas a declaração dentro do bloco exige ID_LOCAL. Trocar para var total = 10; resolve essa forma. Escrever var precoAtual = 10; produziria outro problema: precoAtual é lexicalmente malformado, retorno 1.

## 73. Por que esta função é rejeitada se inventar é um verbo real?

```c
func inventarCoisa() {
    return 0;
}
```

**Resposta:** Erro léxico, retorno 1. A implementação aceita os prefixos da lista VERB; inventar não está nela. A palavra inteira casa com WORD, mas não com FUNCTION, GLOBAL ou LOCAL. A regex não consulta um dicionário. Usar func calcularCoisa() { return 0; } segue a convenção implementada.

## 74. Quais tokens aparecem em 1..3? E em 1.3, -3 e 12abc?

**Resposta:** 1..3 produz INT_LITERAL, RANGE, INT_LITERAL; cabe no intervalo de um for. 1.3 produz FLOAT_LITERAL. -3 produz '-' e INT_LITERAL, combináveis como expressão unária. 12abc causa erro léxico pela regra WORD, que vence a correspondência parcial de inteiro.

**Cuidado:** Ter tokens válidos não garante validade em qualquer posição. Escrever var x = 1..3; dentro de função é erro sintático: RANGE só aparece no cabeçalho do for, não como operador geral de expressao.

## 75. O que acontece com esta string? E se o escape for barra-q?

```c
func iniciarPrograma() {
    var texto = "@ defer |> \n";
}
```

**Resposta:** É aceita, retorno 0. @, defer e |> são conteúdo comum em STR; barra-n é escape permitido. Se trocar por "abc\q", há erro léxico de escape inválido, retorno 1. Se colocar uma quebra de linha física entre as aspas, também há erro léxico; ela não equivale aos dois caracteres barra e n.

**Armadilha:** O scanner reconhece a escrita do escape, mas não produz uma string executada com a quebra de linha já convertida.

## 76. O parser rejeita o comando que vem depois de return?

```c
func iniciarPrograma() {
    return 0;
    var x = 10;
}
```

**Resposta:** Não; o arquivo é aceito, retorno 0. A sequência comandos pode acrescentar outra alternativa de comando depois de RETURN expressao ';'. A verificação de trecho inalcançável não foi implementada. Se a linguagem fosse executada com a semântica usual de return, o comando seguinte não seria alcançado nessa chamada.

## 77. Este else if é aceito? Qual seria a escrita aceita hoje?

```c
func iniciarPrograma() {
    if (x > 10) { return 1; }
    else if (x > 0) { return 2; }
    else { return 3; }
}
```

**Resposta:** É rejeitado sintaticamente, retorno 2, porque ELSE exige bloco. A escrita aceita é else { if (x > 0) { return 2; } else { return 3; } }. O uso de x sem declaração não é o motivo da rejeição: esse aspecto semântico não é verificado.

## 78. O match aceita casos repetidos? O que acontece sem default?

```c
func iniciarPrograma() {
    return match (x) {
        1 => 10,
        1 => 20,
        default => 0,
    };
}
```

**Resposta:** O exemplo é aceito, retorno 0: a gramática permite repetir um literal de caso e não há verificação de duplicidade. Se retirar default e sua expressão, a estrutura fica inválida e o parser retorna 2. Um match com apenas default, sem caso comum, também retorna 2.

## 79. Este for com passo zero é válido? E se houver var no cabeçalho?

```c
func iniciarPrograma() {
    for (i in 1..3 step 0) {}
}
```

**Resposta:** A forma é aceita, retorno 0. O passo é uma expressão; seu valor não é avaliado ou validado. A ausência de declaração prévia de i também não é verificada. Se escrever for (var i in 1..3) {}, o parser retorna 2, porque espera ID_LOCAL imediatamente depois de '('.

## 80. Por que este programa é aceito apesar de vários problemas de significado?

```c
func iniciarPrograma() {
    var texto = "ola" - 1;
    x = 10 / 0;
    return calcularSoma(1, 2, 3);
}
```

**Resposta:** Ele é aceito, retorno 0, porque seus tokens e sua estrutura são válidos. O projeto não verifica operação entre tipos incompatíveis, uso de x sem declaração, divisão por zero ou declaração e quantidade de argumentos de calcularSoma. Não houve execução: nenhum cálculo foi feito.

**Boa conclusão oral:** "Esse exemplo mostra o limite do TP1. O sucesso confirma reconhecimento léxico e sintático; para rejeitar esses problemas, eu precisaria definir e implementar as verificações semânticas apropriadas."

# 9. Treino final e referências

## Simulação de apresentação em cinco minutos

1. Em 30 segundos, explique o objetivo e o que não foi implementado, usando a resposta 01.
2. Em um minuto, mostre uma regex de identificador e explique a regra do maior casamento, usando 22 e 24.
3. Em um minuto, percorra programa, itens_topo, função, bloco e comandos, usando 36-39.
4. Em um minuto, justifique 2 + 3 * 4 e como um literal atravessa os níveis, usando 48 e 49.
5. Em um minuto, explique main -> yyparse -> yylex e demonstre um erro léxico e um sintático, usando 55-58 e 68.
6. Use o tempo restante para uma pergunta prática escolhida entre 71 e 80.

## Afirmações para evitar na defesa

- "O main corta o arquivo e entrega pedaços ao lexer." O scanner lê yyin; o parser pede tokens.
- "Toda regra escrita antes tem prioridade." No Flex, primeiro vence o maior casamento. Na precedência deste parser, importam as dependências entre as regras.
- "A linguagem é livre de contexto porque não tem recursão à esquerda." Ela tem recursão à esquerda; a classificação vem da forma das produções.
- "O Bison faz LL." A configuração atual é LALR(1), da família LR.
- "Programa reconhecido significa programa executado corretamente." Aqui significa aceitação léxica e sintática.
- "IN precisa ser maiúsculo na entrada." IN é o nome do token; o texto da entrada é in.
- "STR reconhece strings automaticamente." O estado foi criado por nós e funciona pelas regras associadas a ele.
- "make test está funcionando." O alvo existe, mas o script que ele chama está ausente nesta edição.

## Bases das respostas

Requisitos: TP1.pdf, pasta superior Compiladores, páginas 1 e 2, com continuação na página 3. A avaliação prevê execução de entradas e explicação das regexes e regras; não exige análise semântica ou geração de código intermediário nesta etapa.

Implementação: src/lexer.l, src/parser.y, src/main.c, src/support.h e Makefile, conferidos em 15/10/2026. As respostas sobre recursos aceitos descrevem esses fontes, não propostas de alteração discutidas anteriormente.

Documentação técnica primária consultada como apoio:

- Flex, How the Input Is Matched: https://westes.github.io/flex/manual/Matching.html
- Flex, Start Conditions: https://westes.github.io/flex/manual/Start-Conditions.html
- Bison, The Bison Parser Algorithm: https://www.gnu.org/software/bison/manual/html_node/Algorithm.html
- Bison, Tuning LR: https://www.gnu.org/software/bison/manual/html_node/Tuning-LR.html
- Bison, Glossary: https://www.gnu.org/s/bison/manual/html_node/Glossary.html

As respostas foram redigidas para estudo e aplicadas ao código local. Os exemplos práticos foram verificados separadamente em arquivos temporários; não ampliam a suíte de testes entregue nem modificam a linguagem.
