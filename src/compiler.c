#include "compiler.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

typedef struct Symbol {
    const char *name, *place;
    struct Symbol *next;
} Symbol;

typedef struct Function {
    Node *decl;
    const char *label;
    Symbol *params; /* na ordem do fonte */
    struct Function *next;
} Function;

typedef struct Slot {
    const char *name;
    struct Slot *next;
} Slot;

static Function *functions, *current;
static Symbol *symbols, *scope_start;
static Slot *frame, *storage;
static Quad *first, *last;
static unsigned serial;
static int uses_for, evaluating_step;
static jmp_buf semantic_failure;

static int equal(const char *a, const char *b) { return strcmp(a, b) == 0; }

static void error(Node *n, const char *format, ...)
{
    va_list args;
    fprintf(stderr, "Erro semantico na linha %d: ", n->line);
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputs(".\n", stderr);
    longjmp(semantic_failure, 1);
}

static const char *numbered(const char *prefix)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%s%u", prefix, ++serial);
    return copy_text(buffer);
}

static void add_slot(Slot **list, const char *name)
{
    Slot *s = allocate(sizeof(*s));
    s->name = name;
    s->next = *list;
    *list = s;
}

static void initialize_at_start(const char *name)
{
    for (Slot *s = storage; s; s = s->next)
        if (s->name == name) return;
    add_slot(&storage, name);
}

static const char *slot(const char *prefix)
{
    const char *name = numbered(prefix);
    if (current) add_slot(&frame, name);
    return name;
}

static const char *named_slot(const char *prefix, const char *source)
{
    const char *id = numbered(prefix);
    char *name = allocate(strlen(id) + strlen(source) + 2);
    sprintf(name, "%s_%s", id, source);
    if (current) add_slot(&frame, name);
    return name;
}

static const char *label(void) { return numbered("L"); }

static void emit(const char *op, const char *a, const char *b, const char *dest)
{
    Quad *q = allocate(sizeof(*q));
    *q = (Quad){op, a, b, dest, NULL};
    if (last) last->next = q;
    else first = q;
    last = q;
}

static void mark(const char *target) { emit("label", NULL, NULL, target); }
static void jump(const char *target) { emit("jump", NULL, NULL, target); }
static void move(const char *value, const char *dest) { emit("copy", value, NULL, dest); }

/* Reduz operandos imediatos do passo para detectar, por exemplo, step (2 - 2).
   Calculos em 64 bits evitam overflow em C antes de reduzir para 32 bits. */
static const char *constant_operation(const char *op, int64_t a, int64_t b)
{
    int64_t value;
    if (equal(op, "+")) value = a + b;
    else if (equal(op, "-")) value = a - b;
    else if (equal(op, "*")) value = a * b;
    else if (equal(op, "/") && b) value = a / b;
    else if (equal(op, "%") && b) value = a % b;
    else if (equal(op, "<")) value = a < b;
    else if (equal(op, ">")) value = a > b;
    else if (equal(op, "<=")) value = a <= b;
    else if (equal(op, ">=")) value = a >= b;
    else if (equal(op, "==")) value = a == b;
    else if (equal(op, "!=")) value = a != b;
    else return NULL;
    value = (uint32_t)value;
    if (value > INT32_MAX) value -= INT64_C(4294967296);
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "#%" PRId64, value);
    return copy_text(buffer);
}

static const char *operation(const char *op, const char *a, const char *b)
{
    if (evaluating_step && a && b && a[0] == '#' && b[0] == '#') {
        const char *folded = constant_operation(op, strtoll(a + 1, NULL, 10), strtoll(b + 1, NULL, 10));
        if (folded) return folded;
    }
    const char *temp = slot("t");
    emit(op, a, b, temp);
    return temp;
}

static Symbol *symbol(const char *name, const char *place)
{
    Symbol *s = allocate(sizeof(*s));
    *s = (Symbol){name, place, NULL};
    return s;
}

static void bind(Node *n, const char *place)
{
    for (Symbol *s = symbols; s != scope_start; s = s->next)
        if (equal(s->name, n->text)) error(n, "declaracao duplicada de %s", n->text);
    Symbol *s = symbol(n->text, place);
    s->next = symbols;
    symbols = s;
}

static const char *lookup(Node *n)
{
    for (Symbol *s = symbols; s; s = s->next)
        if (equal(s->name, n->text)) return s->place;
    error(n, "variavel %s nao declarada", n->text);
    return NULL;
}

static Function *function(const char *name)
{
    for (Function *f = functions; f; f = f->next)
        if (equal(f->decl->text, name)) return f;
    return NULL;
}

static const char *expression(Node *n);
static void statement(Node *n);

static const char *call(Node *n)
{
    Function *f = function(n->text);
    if (!f) error(n, "funcao %s nao declarada", n->text);
    Symbol *p = f->params;
    Node *args = n->first;
    Symbol *copies = NULL;
    for (Node *arg = args->first; arg; arg = arg->next) {
        if (!p) error(n, "argumentos em excesso para %s", n->text);
        const char *value = expression(arg);
        Symbol *copy = symbol(operation("copy", value, NULL), p->place);
        copy->next = copies;
        copies = copy;
        p = p->next;
    }
    if (p) error(n, "faltam argumentos para %s", n->text);

    /* CALL empilha seu proprio retorno acima dos valores salvos. */
    Slot *restore = NULL;
    for (Slot *s = frame; s; s = s->next) {
        initialize_at_start(s->name);
        emit("push", s->name, NULL, NULL);
        add_slot(&restore, s->name);
    }
    for (Symbol *c = copies; c; c = c->next) move(c->name, c->place);
    const char *result = operation("call", f->label, NULL);
    for (Slot *s = restore; s; s = s->next) emit("pop", NULL, NULL, s->name);
    return result;
}

static const char *logical(Node *n)
{
    int is_and = equal(n->text, "&&");
    const char *result = slot("t"), *end = label();
    move(is_and ? "#0" : "#1", result);
    const char *branch = is_and ? "jz" : "jnz";
    const char *left = expression(n->first);
    emit(branch, left, NULL, end);
    const char *right = expression(n->last);
    emit(branch, right, NULL, end);
    move(is_and ? "#1" : "#0", result);
    mark(end);
    if (evaluating_step && left[0] == '#') {
        int truth = !equal(left, "#0");
        if (truth != is_and) return truth ? "#1" : "#0";
        if (right[0] == '#') return equal(right, "#0") ? "#0" : "#1";
    }
    return result;
}

static const char *match(Node *n)
{
    const char *selector = expression(n->first);
    const char *key = operation("copy", selector, NULL);
    const char *selected = NULL;
    const char *result = slot("t"), *end = label();
    for (Node *c = n->first->next->first; c; c = c->next) {
        const char *skip = label();
        const char *literal = expression(c->first);
        emit("jz", operation("==", key, literal), NULL, skip);
        const char *branch_value = expression(c->last);
        move(branch_value, result);
        if (!selected && equal(selector, literal)) selected = branch_value;
        jump(end);
        mark(skip);
    }
    const char *fallback = expression(n->last);
    move(fallback, result);
    mark(end);
    if (evaluating_step && selector[0] == '#') {
        const char *value = selected ? selected : fallback;
        if (value[0] == '#') return value;
    }
    return result;
}

static const char *integer(Node *n, int negative)
{
    errno = 0;
    intmax_t v = strtoimax(n->text, NULL, 10);
    if (errno || v > (negative ? INT64_C(2147483648) : INT32_MAX))
        error(n, "inteiro fora do intervalo de 32 bits");
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "#%jd", negative ? -v : v);
    return copy_text(buffer);
}

static const char *expression(Node *n)
{
    if (equal(n->kind, "int")) return integer(n, 0);
    if (equal(n->kind, "unsupported")) error(n, "tipo %s sem suporte no alvo", n->text);
    if (equal(n->kind, "id")) return lookup(n);
    if (equal(n->kind, "call")) return call(n);
    if (equal(n->kind, "match")) return match(n);
    if (equal(n->kind, "unary")) {
        if (equal(n->text, "-") && equal(n->first->kind, "int")) return integer(n->first, 1);
        return operation(equal(n->text, "-") ? "-" : "==", "#0", expression(n->first));
    }
    if (equal(n->text, "&&") || equal(n->text, "||")) return logical(n);
    const char *left = expression(n->first);
    /* A direita pode chamar uma funcao que altera uma global da esquerda. */
    if (equal(n->first->kind, "id") && n->first->text[0] >= 'A' && n->first->text[0] <= 'Z')
        left = operation("copy", left, NULL);
    const char *right = expression(n->last);
    return operation(n->text, left, right);
}

static void for_loop(Node *n)
{
    uses_for = 1;
    const char *index = lookup(n);
    Node *start = n->first, *limit = start->next, *stride = limit->next;
    const char *initial = operation("copy", expression(start), NULL);
    const char *bound = operation("copy", expression(limit), NULL);
    evaluating_step = 1;
    const char *step = expression(stride);
    evaluating_step = 0;
    if (equal(step, "#0")) error(stride, "passo zero no for");
    step = operation("copy", step, NULL);
    const char *test = label(), *down = label(), *body = label(), *end = label();
    emit("jz", step, NULL, "ERRO_PASSO");
    move(initial, index);
    mark(test);
    const char *descending = operation("<", step, "#0");
    emit("jnz", descending, NULL, down);
    emit("jnz", operation(">", index, bound), NULL, end);
    jump(body);
    mark(down);
    emit("jnz", operation("<", index, bound), NULL, end);
    mark(body);
    statement(n->last);
    const char *next = operation("+", index, step);
    /* Um incremento que ultrapassa o intervalo de 32 bits encerra o laco. */
    const char *wrapped = operation("<", next, index);
    emit("jnz", operation("!=", wrapped, descending), NULL, end);
    move(next, index);
    jump(test);
    mark(end);
}

static void statements(Node *block)
{
    for (Node *n = block->first; n; n = n->next) statement(n);
}

static void statement(Node *n)
{
    if (equal(n->kind, "block")) {
        Symbol *outer = scope_start;
        scope_start = symbols;
        statements(n);
        symbols = scope_start;
        scope_start = outer;
    } else if (equal(n->kind, "var")) {
        const char *place = named_slot("v", n->text);
        const char *value = n->first ? expression(n->first) : "#0";
        bind(n, place);
        move(value, place);
    } else if (equal(n->kind, "assign")) {
        move(expression(n->first), lookup(n));
    } else if (equal(n->kind, "return")) {
        emit("ret", expression(n->first), NULL, NULL);
    } else if (equal(n->kind, "guard")) {
        const char *ok = label();
        emit("jnz", expression(n->first), NULL, ok);
        emit("ret", expression(n->last), NULL, NULL);
        mark(ok);
    } else if (equal(n->kind, "if")) {
        Node *yes = n->first->next;
        const char *otherwise = label();
        emit("jz", expression(n->first), NULL, otherwise);
        statement(yes);
        if (yes->next) {
            const char *end = label();
            jump(end);
            mark(otherwise);
            statement(yes->next);
            mark(end);
        } else mark(otherwise);
    } else if (equal(n->kind, "while")) {
        const char *test = label(), *end = label();
        mark(test);
        emit("jz", expression(n->first), NULL, end);
        statement(n->last);
        jump(test);
        mark(end);
    } else if (equal(n->kind, "for")) for_loop(n);
    else (void)expression(n);
}

static void declare_top(Node *n)
{
    if (equal(n->kind, "var")) {
        char *place = allocate(strlen(n->text) + 3);
        sprintf(place, "g_%s", n->text);
        bind(n, place);
        add_slot(&storage, place);
        return;
    }
    if (function(n->text)) error(n, "funcao duplicada %s", n->text);
    Function *f = allocate(sizeof(*f));
    f->decl = n;
    f->label = named_slot("F", n->text);
    f->next = functions;
    functions = f;
    Symbol **tail = &f->params;
    for (Node *p = n->first->first; p; p = p->next) {
        *tail = symbol(p->text, named_slot("p", p->text));
        tail = &(*tail)->next;
    }
}

int compile_program(const char *path)
{
    if (setjmp(semantic_failure)) return 4;
    for (Node *n = program->first; n; n = n->next) declare_top(n);
    Function *entry = function("iniciarPrograma");
    if (!entry || entry->params) error(program, "esperada funcao iniciarPrograma() sem parametros");
    for (Node *n = program->first; n; n = n->next)
        if (equal(n->kind, "var") && n->first) move(expression(n->first), lookup(n));
    emit("call", entry->label, NULL, "resultado");
    emit("halt", NULL, NULL, NULL);
    for (Function *f = functions; f; f = f->next) {
        current = f;
        scope_start = symbols;
        frame = NULL;
        mark(f->label);
        Node *n = f->decl->first->first;
        for (Symbol *p = f->params; p; p = p->next, n = n->next) {
            bind(n, p->place);
            add_slot(&frame, p->place);
        }
        statements(f->decl->last);
        if (!equal(last->op, "ret")) emit("ret", "#0", NULL, NULL);
        symbols = scope_start;
    }
    if (uses_for) {
        mark("ERRO_PASSO");
        move("#1", "erro_passo");
        emit("halt", NULL, NULL, NULL);
    }

    /* A memoria nomeada comeca definida mesmo em caminhos de controle distintos. */
    Quad *body = first;
    first = last = NULL;
    if (uses_for) move("#0", "erro_passo");
    for (Slot *s = storage; s; s = s->next) move("#0", s->name);
    if (last) last->next = body;
    else first = body;
    return write_outputs(path, first);
}
