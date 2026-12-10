#include <stdlib.h>
#include <string.h>
#include "ir.h"
#include "support.h"

typedef struct {
    Quad *items;
    size_t count;
    size_t capacity;
} QuadList;

/* Textos e argumentos vivem até o fim da análise, inclusive em caso de erro. */
typedef struct Allocation {
    void *memory;
    struct Allocation *next;
} Allocation;

static Allocation *allocations;
static QuadList globals, functions;
static QuadList *current = &globals;
static int enabled, temporary_count, label_count;

static int can_generate(void)
{
    return enabled && !memory_error && !semantic_error && !lexical_error;
}

static void report_memory_error(void)
{
    memory_error = 1;
    fputs("Erro interno: memoria insuficiente para quadruplas.\n", stderr);
}

static void *allocate_ir(size_t size)
{
    if (!can_generate()) return NULL;
    Allocation *item = malloc(sizeof *item);
    if (item) {
        item->memory = calloc(1, size);
        if (item->memory) {
            item->next = allocations;
            allocations = item;
            return item->memory;
        }
        free(item);
    }
    report_memory_error();
    return NULL;
}

static const char *copy_text(const char *text)
{
    char *copy = allocate_ir(strlen(text) + 1);
    if (copy) strcpy(copy, text);
    return copy;
}

static const char *number_text(const char *prefix, int number)
{
    char buffer[64];
    snprintf(buffer, sizeof buffer, "%s%d", prefix, number);
    return copy_text(buffer);
}

static const char *symbol_place(Symbol *symbol)
{
    char *place = allocate_ir(strlen(symbol->name) + 32);
    if (place) sprintf(place, "%s@%d", symbol->name, symbol->id);
    return place;
}

const char *ir_new_label(void)
{
    return number_text("_L", ++label_count);
}

void ir_emit(const char *op, const char *arg1, const char *arg2,
             const char *result, Type *type)
{
    if (!can_generate()) return;
    if (current->count == current->capacity) {
        size_t capacity = current->capacity ? current->capacity * 2 : 32;
        Quad *items = realloc(current->items, capacity * sizeof *items);
        if (!items) {
            report_memory_error();
            return;
        }
        current->items = items;
        current->capacity = capacity;
    }
    current->items[current->count++] = (Quad){op, arg1, arg2, result, type};
}

void ir_begin(int use_ir)
{
    ir_clear();
    enabled = use_ir;
    temporary_count = label_count = 0;
}

void ir_clear(void)
{
    free(globals.items);
    free(functions.items);
    globals = functions = (QuadList){0};
    current = &globals;
    while (allocations) {
        Allocation *next = allocations->next;
        free(allocations->memory);
        free(allocations);
        allocations = next;
    }
    enabled = 0;
}

static Expr temporary(Type *type)
{
    return (Expr){.type = type, .place = number_text("_t", ++temporary_count)};
}

Expr ir_literal(unsigned mask, const char *text, int line)
{
    if (!can_generate()) return (Expr){0};
    return (Expr){type_new(mask, line, "literal", 1), copy_text(text),
                  mask == T_INT && text[strspn(text, "0")] == '\0'};
}

Expr ir_variable(Symbol *symbol)
{
    if (!can_generate() || !symbol) return (Expr){0};
    symbol->type->required = 1;
    Expr value = temporary(symbol->type);
    /* Capturar a leitura antes que uma chamada seguinte altere a variável. */
    ir_emit("=", symbol_place(symbol), NULL, value.place, value.type);
    return value;
}

Expr ir_binary(const char *op, Expr left, Expr right, int line)
{
    if (!can_generate()) return (Expr){0};
    Type *type = type_binary(op, left.type, right.type, line);
    Expr result = temporary(type);
    ir_emit(op, left.place, right.place, result.place, left.type);
    return result;
}

Expr ir_unary(int op, Expr operand, int line)
{
    if (!can_generate()) return (Expr){0};
    Type *type = type_unary(op, operand.type, line);
    Expr result = temporary(type);
    result.literal_zero = op == '-' && operand.literal_zero;
    ir_emit(op == '-' ? "neg" : "!", operand.place, NULL, result.place, type);
    return result;
}

Arguments *ir_argument(Arguments *list, Expr value, int line)
{
    type_allow(value.type, T_VALUE, line, "argumento");
    Arguments *item = allocate_ir(sizeof *item);
    if (!item) return list;
    item->value = value;
    if (!list) return item;
    Arguments *tail = list;
    while (tail->next) tail = tail->next;
    tail->next = item;
    return list;
}

Expr ir_call(Symbol *function, const Arguments *arguments)
{
    if (!can_generate() || !function) return (Expr){0};
    for (const Arguments *argument = arguments; argument; argument = argument->next) {
        ir_emit("param", argument->value.place, NULL, NULL, argument->value.type);
    }
    Expr result = temporary(function->type);
    ir_emit("call", symbol_place(function), number_text("", function->arity), result.place, result.type);
    return result;
}

void ir_assign(Symbol *symbol, Expr value, int line)
{
    if (!can_generate() || !symbol || !value.type) return;
    type_allow(value.type, T_VALUE, line, "atribuicao/inicializacao");
    type_equal(symbol->type, value.type, line, "atribuicao/inicializacao");
    ir_emit("=", value.place, NULL, symbol_place(symbol), symbol->type);
}

void ir_return(Expr value, int line)
{
    symbols_return(value.type, line);
    ir_emit("return", value.place, NULL, NULL, value.type);
}

ForLoop ir_start_for(Symbol *counter, Expr first, Expr last, Expr step, int line)
{
    ForLoop loop = {0};
    if (!can_generate()) return loop;
    if (!step.type) step = ir_literal(T_INT, "1", line);
    type_allow(counter->type, T_INT, line, "contador do for");
    type_allow(first.type, T_INT, line, "inicio do for");
    type_allow(last.type, T_INT, line, "fim do for");
    type_allow(step.type, T_INT, line, "step");
    if (!can_generate()) return loop;
    if (step.literal_zero) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: step literal zero.\n", line);
        return loop;
    }

    loop.counter = (Expr){.type = counter->type, .place = symbol_place(counter)};
    loop.step = step;
    loop.labels.start = ir_new_label();
    loop.labels.end = ir_new_label();
    const char *descending = ir_new_label();
    const char *body = ir_new_label();
    Expr zero = ir_literal(T_INT, "0", line);
    Expr is_zero = ir_binary("==", step, zero, line);
    const char *valid = ir_new_label();
    ir_emit("ifFalse", is_zero.place, NULL, valid, NULL);
    ir_emit("fail", "step_zero", NULL, NULL, NULL);
    ir_emit("label", NULL, NULL, valid, NULL);

    ir_emit("=", first.place, NULL, loop.counter.place, counter->type);
    Expr positive = ir_binary(">", step, zero, line);
    ir_emit("label", NULL, NULL, loop.labels.start, NULL);
    ir_emit("ifFalse", positive.place, NULL, descending, NULL);
    Expr within = ir_binary("<=", loop.counter, last, line);
    ir_emit("ifFalse", within.place, NULL, loop.labels.end, NULL);
    ir_emit("goto", NULL, NULL, body, NULL);
    ir_emit("label", NULL, NULL, descending, NULL);
    within = ir_binary(">=", loop.counter, last, line);
    ir_emit("ifFalse", within.place, NULL, loop.labels.end, NULL);
    ir_emit("label", NULL, NULL, body, NULL);
    return loop;
}

void ir_end_for(ForLoop loop, int line)
{
    if (!can_generate()) return;
    Expr next = ir_binary("+", loop.counter, loop.step, line);
    ir_emit("=", next.place, NULL, loop.counter.place, loop.counter.type);
    ir_emit("goto", NULL, NULL, loop.labels.start, NULL);
    ir_emit("label", NULL, NULL, loop.labels.end, NULL);
}

Match ir_start_match(Expr selector, int line)
{
    Match match = {0};
    if (!can_generate()) return match;
    type_allow(selector.type, T_VALUE, line, "seletor do match");
    match.selector = selector;
    match.result = temporary(type_new(T_VALUE, line, "resultado do match", 1));
    match.end = ir_new_label();
    return match;
}

void ir_match_value(Match match, Expr value, int line)
{
    type_equal(match.result.type, value.type, line, "resultado do match");
    ir_emit("=", value.place, NULL, match.result.place, match.result.type);
}

void ir_start_function(Symbol *function)
{
    if (!can_generate() || !function) return;
    current = &functions;
    ir_emit("func", symbol_place(function), number_text("", function->arity), NULL, function->type);
    int index = 0;
    for (Symbol *parameter = function->parameters; parameter; parameter = parameter->next_parameter) {
        ir_emit("recv", number_text("", index++), NULL, symbol_place(parameter), parameter->type);
    }
}

void ir_end_function(Symbol *function)
{
    if (!can_generate() || !function) return;
    if (!function->has_return) ir_emit("return", NULL, NULL, NULL, function->type);
    ir_emit("endfunc", symbol_place(function), NULL, NULL, NULL);
    current = &globals;
}

static void print_list(FILE *stream, QuadList list, size_t *index)
{
    for (size_t i = 0; i < list.count; ++i) {
        Quad quad = list.items[i];
        unsigned mask = type_mask(quad.type);
        if (strcmp(quad.op, "func") == 0) quad.result = type_name(quad.type);
        if (strcmp(quad.op, "recv") == 0) quad.arg2 = type_name(quad.type);
        if (mask) {
            if (mask == T_VOID && strcmp(quad.op, "call") == 0) quad.result = NULL;
            if (strcmp(quad.op, "/") == 0) quad.op = mask == T_INT ? "/int" : "/decimal";
            if (mask == T_STRING) {
                if (strcmp(quad.op, "==") == 0) quad.op = "==str";
                if (strcmp(quad.op, "!=") == 0) quad.op = "!=str";
            }
        }
        fprintf(stream, "%zu | %s | %s | %s | %s\n", (*index)++, quad.op,
                quad.arg1 ? quad.arg1 : "_", quad.arg2 ? quad.arg2 : "_",
                quad.result ? quad.result : "_");
    }
}

void ir_print(FILE *stream)
{
    if (!can_generate()) return;
    size_t index = 0;
    fputs("Quadruplas:\nNo | op | arg1 | arg2 | result\n", stream);
    print_list(stream, globals, &index);
    print_list(stream, functions, &index);
}
