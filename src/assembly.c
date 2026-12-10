#define _POSIX_C_SOURCE 200809L
#include "compiler.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int is(const char *a, const char *b) { return strcmp(a, b) == 0; }

static void assembly(FILE *out, const Quad *q)
{
    const char *op = q->op;

    if (is(op, "label")) fprintf(out, "%s:\n", q->dest);

    else if (is(op, "jump")) fprintf(out, "BR %s\n", q->dest);

    else if (is(op, "jz") || is(op, "jnz"))
        fprintf(out, "LD R1, %s\n%s R1, %s\n", q->a, is(op, "jz") ? "BEQZ" : "BNEZ", q->dest);

    else if (is(op, "halt")) fputs("HALT\n", out);

    else if (is(op, "call")) fprintf(out, "CALL %s\nST %s, R0\n", q->a, q->dest);

    else if (is(op, "ret")) fprintf(out, "LD R0, %s\nRET\n", q->a);

    else if (is(op, "push")) fprintf(out, "LD R1, %s\nPUSH R1\n", q->a);

    else if (is(op, "pop")) fprintf(out, "POP R1\nST %s, R1\n", q->dest);

    else if (is(op, "copy")) fprintf(out, "LD R1, %s\nST %s, R1\n", q->a, q->dest);

    else {
        static const struct {
            const char *op, *instruction;
            int swap, invert;
        } rules[] = {
            {"+","ADD",0,0}, {"-","SUB",0,0}, {"*","MUL",0,0},
            {"/","DIV",0,0}, {"%","MOD",0,0}, {"==","SEQ",0,0}, {"!=","SEQ",0,1},
            {"<","SLT",0,0}, {">","SLT",1,0}, {"<=","SLT",1,1}, {">=","SLT",0,1}
        };
        for (size_t i = 0; i < sizeof(rules)/sizeof(rules[0]); ++i) {

            if (!is(op, rules[i].op)) continue;

            fprintf(out, "LD R1, %s\nLD R2, %s\n%s R3, R1, R2\n",
                    rules[i].swap ? q->b : q->a, rules[i].swap ? q->a : q->b,
                    rules[i].instruction);

            if (rules[i].invert) fputs("LD R2, #0\nSEQ R3, R3, R2\n", out);

            fprintf(out, "ST %s, R3\n", q->dest);

            return;
        }

        fprintf(stderr, "Operacao intermediaria desconhecida: %s\n", op);
        
        abort();
    }
}

typedef struct {
    char *path, *temp;
    FILE *stream;
} Output;

static int open_output(Output *out, const char *source, const char *suffix)
{
    size_t len = strlen(source);
    if (len >= 6 && is(source + len - 6, ".cplus")) len -= 6;
    out->path = allocate(len + strlen(suffix) + 1);
    memcpy(out->path, source, len);
    strcpy(out->path + len, suffix);
    struct stat st;
    if (lstat(out->path, &st) == 0 && !S_ISREG(st.st_mode)) {
        errno = EINVAL;
        return -1;
    }
    out->temp = allocate(strlen(out->path) + 8);
    sprintf(out->temp, "%s.XXXXXX", out->path);
    int fd = mkstemp(out->temp);
    if (fd < 0) return -1;
    out->stream = fdopen(fd, "w");
    if (!out->stream) { close(fd); unlink(out->temp); return -1; }
    return 0;
}

int write_outputs(const char *path, Quad *first)
{
    Output files[2] = {0};
    const char *suffixes[] = {".quad", ".asm"};
    int status = 0;
    for (int i = 0; i < 2; ++i) {
        if (open_output(&files[i], path, suffixes[i]) != 0) {
            perror(files[i].path);
            status = 3;
            break;
        }
        FILE *out = files[i].stream;
        for (Quad *q = first; q; q = q->next) {
            if (i == 1) assembly(out, q);
            else fprintf(out, "(%s, %s, %s, %s)\n", q->op, q->a ? q->a : "-",
                         q->b ? q->b : "-", q->dest ? q->dest : "-");
        }
        int failed = ferror(out);
        if (fclose(out) != 0 || failed) {
            perror(files[i].path);
            status = 3;
            break;
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (!status && rename(files[i].temp, files[i].path) != 0) {
            perror(files[i].path);
            status = 3;
        }
        if (status && files[i].temp) unlink(files[i].temp);
    }
    if (!status) printf("Gerados %s e %s\n", files[0].path, files[1].path);
    return status;
}
