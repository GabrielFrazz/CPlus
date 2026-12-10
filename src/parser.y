%{
#include <stdlib.h>
#include <string.h>
#include "support.h"
#include "symbols.h"
#include "ir.h"

static int check_call(Symbol *function, const Arguments *arguments, int line);

#define CHECK_TYPES() \
    do { \
        if (semantic_error || memory_error || lexical_error) YYABORT; \
    } while (0)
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

/* A expressão carrega o tipo e o lugar onde seu valor foi produzido. */
%union {
    char *text;
    Expr expression;
    const char *label;
    LoopLabels loop;
    ForLoop for_loop;
    Match match;
    Symbol *symbol;
    Arguments *arguments;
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
%type <symbol> inicio_funcao cabecalho_funcao
%type <label> inicio_if inicio_while inicio_guard
%type <loop> condicao_while
%type <for_loop> cabecalho_for
%type <match> inicio_match antes_padrao cabecalho_caso casos_match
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
        if (!symbols_check_declaration($2, @2.first_line)) {
            free($2);
            YYABORT;
        }
        $$ = $2;
        @$.first_line = @2.first_line;
    }
;
decl_global:
    inicio_decl_global inicializacao_opcional ';' {
        Symbol *variable = symbols_declare($1, SYMBOL_GLOBAL, @1.first_line);
        free($1);
        ir_assign(variable, $2, @1.first_line);
        CHECK_TYPES();
    }
;
inicializacao_opcional: %empty { $$ = (Expr){0}; } | '=' expressao { $$ = $2; } ;
/* A função fica visível antes do corpo, permitindo chamar a si mesma. */
inicio_funcao:
    FUNC ID_FUNCAO {
        $$ = symbols_declare($2, SYMBOL_FUNCTION, @2.first_line);
        free($2);
        CHECK_TYPES();
        symbols_start_function($$);
        symbols_enter_scope();
    }
;
cabecalho_funcao:
    inicio_funcao '(' parametros_opcionais ')' {
        $$ = $1;
        ir_start_function($1);
        CHECK_TYPES();
    }
;
decl_funcao:
    cabecalho_funcao '{' comandos '}' {
        symbols_end_function(@4.first_line);
        ir_end_function($1);
        symbols_leave_scope();
        CHECK_TYPES();
    }
;
parametros_opcionais: %empty | parametros ;
parametros: parametro | parametros ',' parametro ;
parametro:
    ID_LOCAL {
        Symbol *parameter = symbols_declare($1, SYMBOL_PARAMETER, @1.first_line);
        free($1);
        CHECK_TYPES();
        symbols_parameter(parameter);
    }
;

/* O corpo da função já tem escopo; somente blocos internos abrem outro. */
inicio_bloco: '{' { symbols_enter_scope(); } ;
bloco:
    inicio_bloco comandos '}' {
        symbols_leave_scope();
    }
;
comandos: %empty | comandos comando ;
comando:
    decl_local
  | atribuicao
  | expressao ';'
  | RETURN expressao ';' {
        ir_return($2, @1.first_line);
        CHECK_TYPES();
    }
  | condicional
  | repeticao_while
  | repeticao_for
  | guarda
  | bloco
;
inicio_decl_local:
    VAR ID_LOCAL {
        if (!symbols_check_declaration($2, @2.first_line)) {
            free($2);
            YYABORT;
        }
        $$ = $2;
        @$.first_line = @2.first_line;
    }
;
decl_local:
    inicio_decl_local inicializacao_opcional ';' {
        Symbol *variable = symbols_declare($1, SYMBOL_LOCAL, @1.first_line);
        free($1);
        ir_assign(variable, $2, @1.first_line);
        CHECK_TYPES();
    }
;
atribuicao:
    identificador_variavel '=' expressao ';' {
        ir_assign($1, $3, @1.first_line);
        CHECK_TYPES();
    }
;
referencia_local:
    ID_LOCAL {
        $$ = symbols_resolve($1, SYMBOL_LOCAL, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
;
identificador_variavel:
    referencia_local { $$ = $1; }
  | ID_GLOBAL {
        $$ = symbols_resolve($1, SYMBOL_GLOBAL, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
;

/* As ações dos cabeçalhos emitem os desvios antes de ler o corpo. */
inicio_if:
    IF '(' expressao ')' {
        type_allow($3.type, T_BOOL, @1.first_line, "if");
        $$ = ir_new_label();
        ir_emit("ifFalse", $3.place, NULL, $$, NULL);
        CHECK_TYPES();
    }
;
condicional:
    inicio_if bloco { ir_emit("label", NULL, NULL, $1, NULL); CHECK_TYPES(); }
  | inicio_if bloco ELSE <label>{
        $$ = ir_new_label();
        ir_emit("goto", NULL, NULL, $$, NULL);
        ir_emit("label", NULL, NULL, $1, NULL);
        CHECK_TYPES();
    } bloco {
        ir_emit("label", NULL, NULL, $4, NULL);
        CHECK_TYPES();
    }
;
inicio_while:
    WHILE {
        $$ = ir_new_label();
        ir_emit("label", NULL, NULL, $$, NULL);
        CHECK_TYPES();
    }
;
condicao_while:
    inicio_while '(' expressao ')' {
        type_allow($3.type, T_BOOL, @1.first_line, "while");
        $$.start = $1;
        $$.end = ir_new_label();
        ir_emit("ifFalse", $3.place, NULL, $$.end, NULL);
        CHECK_TYPES();
    }
;
repeticao_while:
    condicao_while bloco {
        ir_emit("goto", NULL, NULL, $1.start, NULL);
        ir_emit("label", NULL, NULL, $1.end, NULL);
        CHECK_TYPES();
    }
;

cabecalho_for:
    FOR '(' referencia_local IN expressao RANGE expressao passo_opcional ')' {
        $$ = ir_start_for($3, $5, $7, $8, @1.first_line);
        CHECK_TYPES();
    }
;
repeticao_for:
    cabecalho_for bloco {
        ir_end_for($1, @1.first_line);
        CHECK_TYPES();
    }
;
passo_opcional: %empty { $$ = (Expr){0}; } | STEP expressao { $$ = $2; } ;
inicio_guard:
    GUARD '(' expressao ')' ELSE RETURN {
        type_allow($3.type, T_BOOL, @1.first_line, "guard");
        Expr failed = ir_unary('!', $3, @1.first_line);
        $$ = ir_new_label();
        ir_emit("ifFalse", failed.place, NULL, $$, NULL);
        CHECK_TYPES();
    }
;
guarda:
    inicio_guard expressao ';' {
        ir_return($2, @1.first_line);
        ir_emit("label", NULL, NULL, $1, NULL);
        CHECK_TYPES();
    }
;

/* Cada nível só usa operandos de maior precedência; recursão à esquerda
   agrupa os operadores binários à esquerda. Não há avaliação. */
expressao: expressao_ou ;
expressao_ou:
    expressao_e
  | expressao_ou OR expressao_e {
        $$ = ir_binary("||", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
;
expressao_e:
    expressao_igualdade
  | expressao_e AND expressao_igualdade {
        $$ = ir_binary("&&", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
;
expressao_igualdade:
    expressao_relacional
  | expressao_igualdade EQ expressao_relacional {
        $$ = ir_binary("==", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_igualdade NE expressao_relacional {
        $$ = ir_binary("!=", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
;
expressao_relacional:
    expressao_aditiva
  | expressao_relacional '<' expressao_aditiva {
        $$ = ir_binary("<", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_relacional LE expressao_aditiva {
        $$ = ir_binary("<=", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_relacional '>' expressao_aditiva {
        $$ = ir_binary(">", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_relacional GE expressao_aditiva {
        $$ = ir_binary(">=", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
;
expressao_aditiva:
    expressao_multiplicativa
  | expressao_aditiva '+' expressao_multiplicativa {
        $$ = ir_binary("+", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_aditiva '-' expressao_multiplicativa {
        $$ = ir_binary("-", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
;
expressao_multiplicativa:
    expressao_unaria
  | expressao_multiplicativa '*' expressao_unaria {
        $$ = ir_binary("*", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_multiplicativa '/' expressao_unaria {
        $$ = ir_binary("/", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
  | expressao_multiplicativa '%' expressao_unaria {
        $$ = ir_binary("%", $1, $3, @2.first_line);
        CHECK_TYPES();
    }
;
expressao_unaria:
    expressao_primaria
  | '!' expressao_unaria {
        $$ = ir_unary('!', $2, @1.first_line);
        CHECK_TYPES();
    }
  | '-' expressao_unaria {
        $$ = ir_unary('-', $2, @1.first_line);
        CHECK_TYPES();
    }
;
expressao_primaria:
    literal { $$ = $1; }
  | identificador_variavel {
        $$ = ir_variable($1);
        CHECK_TYPES();
    }
  | chamada_funcao
  | '(' expressao ')' { $$ = $2; }
  | expressao_match
;
nome_chamada:
    ID_FUNCAO {
        $$ = symbols_resolve($1, SYMBOL_FUNCTION, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
;
chamada_funcao:
    nome_chamada '(' argumentos_opcionais ')' {
        if (!check_call($1, $3, @1.first_line)) YYABORT;
        $$ = ir_call($1, $3);
        CHECK_TYPES();
    }
;
argumentos_opcionais: %empty { $$ = NULL; } | argumentos { $$ = $1; } ;
argumentos:
    expressao {
        $$ = ir_argument(NULL, $1, @1.first_line);
        CHECK_TYPES();
    }
  | argumentos ',' expressao {
        $$ = ir_argument($1, $3, @3.first_line);
        CHECK_TYPES();
    }
;

/* Pelo menos um caso literal e exatamente um default ao final. */
inicio_match:
    MATCH '(' expressao ')' '{' {
        $$ = ir_start_match($3, @1.first_line);
        CHECK_TYPES();
    }
;
antes_padrao: inicio_match | casos_match ',' ;
cabecalho_caso:
    antes_padrao literal_caso ARROW {
        $$ = $1;
        Expr equal = ir_binary("==", $1.selector, $2, @2.first_line);
        $$.next_case = ir_new_label();
        ir_emit("ifFalse", equal.place, NULL, $$.next_case, NULL);
        CHECK_TYPES();
    }
;
casos_match:
    cabecalho_caso expressao {
        $$ = $1;
        ir_match_value($1, $2, @2.first_line);
        ir_emit("goto", NULL, NULL, $1.end, NULL);
        ir_emit("label", NULL, NULL, $1.next_case, NULL);
        CHECK_TYPES();
    }
;
expressao_match:
    casos_match ',' DEFAULT ARROW expressao virgula_opcional '}' {
        ir_match_value($1, $5, @5.first_line);
        ir_emit("label", NULL, NULL, $1.end, NULL);
        $$ = $1.result;
        CHECK_TYPES();
    }
;
literal_caso:
    literal { $$ = $1; }
  | '-' INT_LITERAL {
        $$ = ir_unary('-', ir_literal(T_INT, $2, @2.first_line), @1.first_line);
        free($2);
        CHECK_TYPES();
    }
  | '-' FLOAT_LITERAL {
        $$ = ir_unary('-', ir_literal(T_DECIMAL, $2, @2.first_line), @1.first_line);
        free($2);
        CHECK_TYPES();
    }
;
virgula_opcional: %empty | ',' ;
literal:
    INT_LITERAL {
        $$ = ir_literal(T_INT, $1, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
  | FLOAT_LITERAL {
        $$ = ir_literal(T_DECIMAL, $1, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
  | STRING_LITERAL {
        $$ = ir_literal(T_STRING, $1, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
  | TRUE {
        $$ = ir_literal(T_BOOL, $1, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
  | FALSE {
        $$ = ir_literal(T_BOOL, $1, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
  | NULL_LIT {
        $$ = ir_literal(T_NULL, $1, @1.first_line);
        free($1);
        CHECK_TYPES();
    }
;

%%

static int check_call(Symbol *function, const Arguments *arguments, int line)
{
    if (!function) return 1; /* Em --syntax os nomes não são resolvidos. */
    int count = 0;
    for (const Arguments *arg = arguments; arg; arg = arg->next) ++count;
    if (count != function->arity) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: funcao '%s' espera %d argumentos, recebeu %d.\n",
                line, function->name, function->arity, count);
        return 0;
    }
    const Symbol *parameter = function->parameters;
    for (const Arguments *arg = arguments; arg; arg = arg->next) {
        if (!type_equal(parameter->type, arg->value.type, line, "argumento")) return 0;
        parameter = parameter->next_parameter;
    }
    return 1;
}

void yyerror(const char *message)
{
    if (lexical_error || memory_error) return; /* Preservar o diagnóstico do lexer. */
    fprintf(stderr, "Erro sintatico na linha %d, proximo de ", yylloc.first_line);
    print_lexeme(stderr, yytext, yyleng);
    fprintf(stderr, ": %s.\n", message);
}
