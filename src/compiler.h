#ifndef CPLUS_COMPILER_H
#define CPLUS_COMPILER_H

#include <stdio.h>

/* Cada producao guarda os filhos na ordem em que aparecem no fonte. */
typedef struct Node Node;
struct Node {
    const char *kind, *text;
    int line;
    Node *first, *last, *next;
};

extern Node *program;
void *allocate(size_t size);
char *copy_text(const char *text);
Node *node(const char *kind, const char *text, int line);
Node *append(Node *parent, Node *child);
void release_memory(void);
int compile_program(const char *path);

typedef struct Quad Quad;
struct Quad {
    const char *op, *a, *b, *dest;
    Quad *next;
};
int write_outputs(const char *path, Quad *first);
#endif
