#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "symbols.h"
#include "support.h"

static Type *all_types;
static int enabled;

static Type *find_type_root(Type *type)
{
    Type *representative = type;

    /* Tipos relacionados compartilham as possibilidades do representante. */
    while (representative->parent) {
        representative = representative->parent;
    }

    while (type->parent) {
        Type *next = type->parent;
        type->parent = representative;
        type = next;
    }

    return representative;
}

static const char *mask_name(unsigned mask)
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

static void report_memory_error(int line)
{
    memory_error = 1;
    fprintf(stderr, "Erro interno na linha %d: memoria insuficiente para tipos.\n", line);
}

unsigned type_mask(Type *type)
{
    return type ? find_type_root(type)->mask : 0;
}

const char *type_name(Type *type)
{
    return type ? mask_name(type_mask(type)) : "_";
}

void types_begin(int use_types)
{
    types_clear();
    enabled = use_types;
}

Type *type_new(unsigned mask, int line, const char *name, int required)
{
    if (!enabled || memory_error || semantic_error || lexical_error) return NULL;
    Type *type = calloc(1, sizeof *type);
    if (!type) {
        report_memory_error(line);
        return NULL;
    }

    type->mask = mask;
    type->line = line;
    type->name = name;
    type->required = required;
    type->next = all_types;
    all_types = type;
    return type;
}

int type_allow(Type *type, unsigned mask, int line, const char *context)
{
    if (!type || semantic_error || memory_error) return !semantic_error && !memory_error;
    Type *representative = find_type_root(type);
    if (!(representative->mask & mask)) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: tipo incompativel em %s (%s).\n",
            line, context, mask_name(representative->mask));
        return 0;
    }

    representative->mask &= mask;
    type->required = 1;
    return 1;
}

int type_equal(Type *left, Type *right, int line, const char *context)
{
    if (!left || !right || semantic_error || memory_error) return !semantic_error && !memory_error;
    Type *left_root = find_type_root(left);
    Type *right_root = find_type_root(right);
    unsigned common_mask = left_root->mask & right_root->mask;
    if (!common_mask) {
        semantic_error = 1;
        fprintf(stderr, "Erro semantico na linha %d: tipos incompativeis em %s (%s e %s).\n",
            line, context, mask_name(left_root->mask), mask_name(right_root->mask));
        return 0;
    }

    left_root->mask = common_mask;
    if (left_root != right_root) right_root->parent = left_root;
    return 1;
}

Type *type_binary(const char *operation, Type *left, Type *right, int line)
{
    int is_logical = strcmp(operation, "&&") == 0 || strcmp(operation, "||") == 0;
    int is_equality = strcmp(operation, "==") == 0 || strcmp(operation, "!=") == 0;
    int is_relational = strchr("<>", operation[0]) != NULL;
    unsigned mask = T_NUMBER;
    if (is_logical) {
        mask = T_BOOL;
    } else if (is_equality) {
        mask = T_VALUE;
    } else if (operation[0] == '%') {
        mask = T_INT;
    }

    type_allow(left, mask, line, operation);
    type_allow(right, mask, line, operation);
    type_equal(left, right, line, operation);
    if (is_logical || is_equality || is_relational) {
        return type_new(T_BOOL, line, "comparacao", 1);
    }

    return left;
}

Type *type_unary(int operation, Type *operand, int line)
{
    type_allow(operand, operation == '!' ? T_BOOL : T_NUMBER, line, "operador unario");
    return operand;
}

int types_finish(void)
{
    if (semantic_error || memory_error || lexical_error) return 0;
    for (Type *type = all_types; type; type = type->next) {
        unsigned mask = type_mask(type);
        int resolved = mask == T_INT || mask == T_DECIMAL || mask == T_BOOL ||
                       mask == T_STRING || mask == T_NULL || mask == T_VOID;
        if (type->required && !resolved) {
            semantic_error = 1;
            fprintf(stderr, "Erro semantico na linha %d: tipo indeterminado para '%s' (%s).\n",
                type->line, type->name, mask_name(mask));
            return 0;
        }
    }

    return 1;
}

void types_clear(void)
{
    while (all_types) {
        Type *next = all_types->next;
        free(all_types);
        all_types = next;
    }

    enabled = 0;
}
