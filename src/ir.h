#ifndef CPLUS_IR_H
#define CPLUS_IR_H

#include <stdio.h>
#include "symbols.h"

typedef struct {
    const char *op;
    const char *arg1;
    const char *arg2;
    const char *result;
    Type *type;
} Quad;

typedef struct {
    Type *type;
    const char *place;
    int literal_zero;
} Expr;

typedef struct Arguments {
    Expr value;
    struct Arguments *next;
} Arguments;

typedef struct {
    const char *start;
    const char *end;
} LoopLabels;

typedef struct {
    LoopLabels labels;
    Expr counter;
    Expr step;
} ForLoop;

typedef struct {
    Expr selector;
    Expr result;
    const char *next_case;
    const char *end;
} Match;

void ir_begin(int enabled);
void ir_clear(void);
void ir_emit(const char *op, const char *arg1, const char *arg2,
             const char *result, Type *type);
const char *ir_new_label(void);
ForLoop ir_start_for(Symbol *counter, Expr first, Expr last, Expr step, int line);
void ir_end_for(ForLoop loop, int line);
Match ir_start_match(Expr selector, int line);
void ir_match_value(Match match, Expr value, int line);
Expr ir_literal(unsigned mask, const char *text, int line);
Expr ir_variable(Symbol *symbol);
Expr ir_binary(const char *op, Expr left, Expr right, int line);
Expr ir_unary(int op, Expr operand, int line);
Arguments *ir_argument(Arguments *list, Expr value, int line);
Expr ir_call(Symbol *function, const Arguments *arguments);
void ir_assign(Symbol *symbol, Expr value, int line);
void ir_return(Expr value, int line);
void ir_start_function(Symbol *function);
void ir_end_function(Symbol *function);
void ir_print(FILE *stream);

#endif
