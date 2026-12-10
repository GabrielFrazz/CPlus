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
    int scope_level;
    int visible;
    Type *type;
    struct Symbol *parameters;
    struct Symbol *last_parameter;
    struct Symbol *next_parameter;
    int arity;
    int has_return;
    struct Symbol *next;
} Symbol;

extern int semantic_error;

void symbols_begin(int enabled);
void symbols_enter_scope(void);
void symbols_leave_scope(void);
int symbols_check_declaration(const char *name, int line);
Symbol *symbols_declare(const char *name, SymbolKind kind, int line);
Symbol *symbols_resolve(const char *name, SymbolKind kind, int line);
void symbols_start_function(Symbol *function);
void symbols_parameter(Symbol *parameter);
void symbols_end_function(int line);
void symbols_return(Type *value, int line);
void symbols_clear(void);

#endif
