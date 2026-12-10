#include <stdlib.h>
#include <string.h>
#include "support.h"
#include "symbols.h"

int semantic_error = 0;

static int enabled = 0;
static int next_symbol_id = 1;
static int scope_level = 0;
static Symbol *all_symbols = NULL;
static Symbol *current_function = NULL;

static Symbol *out_of_memory(int line)
{
    memory_error = 1;
    fprintf(stderr, "Erro interno na linha %d: memoria insuficiente para a tabela de simbolos.\n", line);
    return NULL;
}

void symbols_begin(int use_semantics)
{
    symbols_clear();
    semantic_error = 0;
    enabled = use_semantics;
    next_symbol_id = 1;
    scope_level = 0;
}

void symbols_enter_scope(void)
{
    if (enabled) ++scope_level;
}

void symbols_leave_scope(void)
{
    if (!enabled) return;
    for (Symbol *symbol = all_symbols; symbol; symbol = symbol->next) {
        if (symbol->scope_level == scope_level) symbol->visible = 0;
    }
    --scope_level;
}

static Symbol *symbols_find(const char *name)
{
    /* Inserção na frente: a primeira declaração visível é a mais interna. */
    for (Symbol *symbol = all_symbols; symbol; symbol = symbol->next) {
        if (symbol->visible && strcmp(symbol->name, name) == 0) return symbol;
    }
    return NULL;
}

int symbols_check_declaration(const char *name, int line)
{
    if (!enabled) return 1;
    if (lexical_error || memory_error) return 0;
    const Symbol *previous = symbols_find(name);
    if (!previous || previous->scope_level != scope_level) return 1;
    semantic_error = 1;
    fprintf(stderr, "Erro semantico na linha %d: '%s' ja declarado neste escopo (linha %d).\n",
        line, name, previous->line);
    return 0;
}

Symbol *symbols_declare(const char *name, SymbolKind kind, int line)
{
    if (!enabled || !symbols_check_declaration(name, line)) return NULL;
    Symbol *symbol = calloc(1, sizeof *symbol);
    if (!symbol) return out_of_memory(line);
    symbol->name = malloc(strlen(name) + 1);
    if (!symbol->name) {
        free(symbol);
        return out_of_memory(line);
    }

    strcpy(symbol->name, name);
    symbol->id = next_symbol_id++;
    symbol->kind = kind;
    symbol->line = line;
    symbol->scope_level = scope_level;
    symbol->visible = 1;
    symbol->type = type_new(kind == SYMBOL_FUNCTION ? T_ANY : T_VALUE, line,
        symbol->name, kind == SYMBOL_FUNCTION || kind == SYMBOL_PARAMETER);
    if (memory_error) {
        free(symbol->name);
        free(symbol);
        return NULL;
    }

    symbol->next = all_symbols;
    all_symbols = symbol;
    return symbol;
}

Symbol *symbols_resolve(const char *name, SymbolKind kind, int line)
{
    if (!enabled || lexical_error || memory_error) return NULL;
    Symbol *symbol = symbols_find(name);
    if (!symbol) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: %s '%s' nao declarada antes do uso.\n",
            line, kind == SYMBOL_FUNCTION ? "funcao" : "variavel", name);
        return NULL;
    }

    /* Parâmetros se comportam como variáveis locais. */
    if (symbol->kind == kind ||
        (kind == SYMBOL_LOCAL && symbol->kind == SYMBOL_PARAMETER)) return symbol;
    semantic_error = 1;
    fprintf(stderr, "Erro semantico na linha %d: categoria incompativel para '%s'.\n", line, name);
    return NULL;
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

    scope_level = 0;
    enabled = 0;

    /* Manter semantic_error para o main decidir o código de saída. */
}

void symbols_start_function(Symbol *function)
{
    current_function = function;
}

void symbols_parameter(Symbol *parameter)
{
    if (!current_function || !parameter) return;
    if (current_function->last_parameter) {
        current_function->last_parameter->next_parameter = parameter;
    } else {
        current_function->parameters = parameter;
    }

    current_function->last_parameter = parameter;
    ++current_function->arity;
}

void symbols_end_function(int line)
{
    if (current_function && !current_function->has_return) {
        type_allow(current_function->type, T_VOID, line, "funcao sem return");
    }
    current_function = NULL;
}

void symbols_return(Type *value, int line)
{
    if (!current_function) return;
    current_function->has_return = 1;
    type_allow(value, T_VALUE, line, "return exige valor");
    type_equal(current_function->type, value, line, "retorno");
}
