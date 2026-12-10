%{
#include "support.h"
%}

%code requires {
#include "compiler.h"
}
%define api.value.type {Node *}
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

programa: itens_topo { program = $1; } ;

itens_topo: item_topo { $$ = append(node("program", "", @1.first_line), $1); }
          | itens_topo item_topo { $$ = append($1, $2); } ;

item_topo: decl_global | decl_funcao ;

decl_global: VAR ID_GLOBAL inicializacao_opcional ';' { $$ = append(node("var", $2->text, @2.first_line), $3); } ;

inicializacao_opcional: %empty { $$ = NULL; } | '=' expressao { $$ = $2; } ;

decl_funcao: FUNC ID_FUNCAO '(' parametros_opcionais ')' bloco
    { $$ = append(append(node("func", $2->text, @2.first_line), $4), $6); } ;

parametros_opcionais: %empty { $$ = node("params", "", @$.first_line); } | parametros ;

parametros: ID_LOCAL { $$ = append(node("params", "", @1.first_line), $1); }
          | parametros ',' ID_LOCAL { $$ = append($1, $3); } ;

bloco: '{' comandos '}' { $$ = $2; } ;

comandos: %empty { $$ = node("block", "", @$.first_line); }
        | comandos comando { $$ = append($1, $2); } ;

comando: decl_local | atribuicao | expressao ';'
       | RETURN expressao ';' { $$ = append(node("return", "", @1.first_line), $2); }
       | condicional | repeticao_while | repeticao_for | guarda | bloco ;

decl_local: VAR ID_LOCAL inicializacao_opcional ';' { $$ = append(node("var", $2->text, @2.first_line), $3); } ;

atribuicao: identificador_variavel '=' expressao ';' { $$ = append(node("assign", $1->text, @1.first_line), $3); } ;

identificador_variavel: ID_LOCAL | ID_GLOBAL ;

condicional: IF '(' expressao ')' bloco alternativa_opcional
    { $$ = append(append(append(node("if", "", @1.first_line), $3), $5), $6); } ;

alternativa_opcional: %empty { $$ = NULL; } | ELSE bloco { $$ = $2; } ;

repeticao_while: WHILE '(' expressao ')' bloco
    { $$ = append(append(node("while", "", @1.first_line), $3), $5); } ;

repeticao_for: FOR '(' ID_LOCAL IN expressao RANGE expressao passo_opcional ')' bloco
    { $$ = append(append(append(append(node("for", $3->text, @1.first_line), $5), $7), $8), $10); } ;

passo_opcional: %empty { $$ = node("int", "1", @$.first_line); } | STEP expressao { $$ = $2; } ;

guarda: GUARD '(' expressao ')' ELSE RETURN expressao ';'
    { $$ = append(append(node("guard", "", @1.first_line), $3), $7); } ;

expressao: expressao_ou ;
expressao_ou: expressao_e
    | expressao_ou OR expressao_e { $$ = append(append(node("binary", "||", @2.first_line), $1), $3); }
    ;

expressao_e: expressao_igualdade
    | expressao_e AND expressao_igualdade { $$ = append(append(node("binary", "&&", @2.first_line), $1), $3); }
    ;
    
expressao_igualdade: expressao_relacional
    | expressao_igualdade EQ expressao_relacional { $$ = append(append(node("binary", "==", @2.first_line), $1), $3); }
    | expressao_igualdade NE expressao_relacional { $$ = append(append(node("binary", "!=", @2.first_line), $1), $3); }
    ;

expressao_relacional: expressao_aditiva
    | expressao_relacional '<' expressao_aditiva { $$ = append(append(node("binary", "<", @2.first_line), $1), $3); }
    | expressao_relacional LE expressao_aditiva { $$ = append(append(node("binary", "<=", @2.first_line), $1), $3); }
    | expressao_relacional '>' expressao_aditiva { $$ = append(append(node("binary", ">", @2.first_line), $1), $3); }
    | expressao_relacional GE expressao_aditiva { $$ = append(append(node("binary", ">=", @2.first_line), $1), $3); }
    ;

expressao_aditiva: expressao_multiplicativa
    | expressao_aditiva '+' expressao_multiplicativa { $$ = append(append(node("binary", "+", @2.first_line), $1), $3); }
    | expressao_aditiva '-' expressao_multiplicativa { $$ = append(append(node("binary", "-", @2.first_line), $1), $3); }
    ;

expressao_multiplicativa: expressao_unaria
    | expressao_multiplicativa '*' expressao_unaria { $$ = append(append(node("binary", "*", @2.first_line), $1), $3); }
    | expressao_multiplicativa '/' expressao_unaria { $$ = append(append(node("binary", "/", @2.first_line), $1), $3); }
    | expressao_multiplicativa '%' expressao_unaria { $$ = append(append(node("binary", "%", @2.first_line), $1), $3); }
    ;

expressao_unaria: expressao_primaria
    | '!' expressao_unaria { $$ = append(node("unary", "!", @1.first_line), $2); }
    | '-' expressao_unaria { $$ = append(node("unary", "-", @1.first_line), $2); } ;

expressao_primaria: literal | identificador_variavel | chamada_funcao
    | '(' expressao ')' { $$ = $2; } | expressao_match ;

chamada_funcao: ID_FUNCAO '(' argumentos_opcionais ')' { $$ = append(node("call", $1->text, @1.first_line), $3); } ;

argumentos_opcionais: %empty { $$ = node("args", "", @$.first_line); } | argumentos ;

argumentos: expressao { $$ = append(node("args", "", @1.first_line), $1); }
          | argumentos ',' expressao { $$ = append($1, $3); } ;

expressao_match: MATCH '(' expressao ')' '{' casos_match ',' DEFAULT ARROW expressao virgula_opcional '}'
    { $$ = append(append(append(node("match", "", @1.first_line), $3), $6), $10); } ;

casos_match: caso_match { $$ = append(node("cases", "", @1.first_line), $1); }
           | casos_match ',' caso_match { $$ = append($1, $3); } ;

caso_match: literal_caso ARROW expressao { $$ = append(append(node("case", "", @1.first_line), $1), $3); } ;

literal_caso: literal
    | '-' INT_LITERAL { $$ = append(node("unary", "-", @1.first_line), $2); }
    | '-' FLOAT_LITERAL { $$ = append(node("unary", "-", @1.first_line), $2); } ;

virgula_opcional: %empty { $$ = NULL; } | ',' { $$ = NULL; } ;

literal: INT_LITERAL | FLOAT_LITERAL | STRING_LITERAL | TRUE | FALSE | NULL_LIT ;

%%

void yyerror(const char *message)
{
    if (lexical_error) return;
    fprintf(stderr, "Erro sintatico na linha %d, proximo de ", yylloc.first_line);
    print_lexeme(stderr, yytext, yyleng);
    fprintf(stderr, ": %s.\n", message);
}
