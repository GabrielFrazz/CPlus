#include "compiler.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef struct Allocation {
    struct Allocation *next;
    max_align_t alignment;
} Allocation;

static Allocation *memory;
Node *program;

void *allocate(size_t size)
{
    Allocation *block = calloc(1, sizeof(*block) + size);
    if (!block) { perror("calloc"); exit(3); }
    block->next = memory;
    memory = block;
    return block + 1;
}

void release_memory(void)
{
    while (memory) {
        Allocation *next = memory->next;
        free(memory);
        memory = next;
    }
}

char *copy_text(const char *text)
{
    return strcpy(allocate(strlen(text) + 1), text);
}

Node *node(const char *kind, const char *text, int line)
{
    Node *n = allocate(sizeof(*n));
    n->kind = kind;
    n->text = text;
    n->line = line;
    return n;
}

Node *append(Node *parent, Node *child)
{
    if (child) {
        if (parent->last) parent->last->next = child;
        else parent->first = child;
        parent->last = child;
    }
    return parent;
}
