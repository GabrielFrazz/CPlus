#ifndef CPLUS_TYPES_H
#define CPLUS_TYPES_H

enum {
    T_INT = 1,
    T_DECIMAL = 2,
    T_BOOL = 4,
    T_STRING = 8,
    T_NULL = 16,
    T_VOID = 32,
    T_NUMBER = T_INT | T_DECIMAL,
    T_VALUE = T_NUMBER | T_BOOL | T_STRING | T_NULL,
    T_ANY = T_VALUE | T_VOID
};

typedef struct Type {
    unsigned mask;
    int required;
    int line;
    const char *name;
    struct Type *parent;
    struct Type *next;
} Type;

void types_begin(int enabled);
Type *type_new(unsigned mask, int line, const char *name, int required);
int type_allow(Type *type, unsigned mask, int line, const char *context);
int type_equal(Type *left, Type *right, int line, const char *context);
Type *type_binary(const char *operation, Type *left, Type *right, int line);
Type *type_unary(int operation, Type *operand, int line);
int types_finish(void);
void types_clear(void);
unsigned type_mask(Type *type);
const char *type_name(Type *type);

#endif
