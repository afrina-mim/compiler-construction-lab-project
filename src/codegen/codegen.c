#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "codegen.h"

static FILE *out;
static int temp_count = 0;
static int label_count = 0;

/* Print one indented instruction line. */
static void emit(const char *fmt, ...) {
    va_list ap;
    fprintf(out, "    ");
    va_start(ap, fmt);
    vfprintf(out, fmt, ap);
    va_end(ap);
    fprintf(out, "\n");
}

static void emit_label(int id) { fprintf(out, "L%d:\n", id); }

static int new_label(void) { return ++label_count; }

static char *new_temp(void) {
    char buf[32];
    snprintf(buf, sizeof buf, "t%d", ++temp_count);
    return strdup(buf);
}

/* Print a double so it always looks like a float: 2 becomes 2.0 */
static char *float_text(double v) {
    char buf[64];
    snprintf(buf, sizeof buf, "%g", v);
    if (!strchr(buf, '.') && !strchr(buf, 'e')) strcat(buf, ".0");
    return strdup(buf);
}

static char *gen_expr(Node *n);
static void  gen_stmt(Node *n);

/* Generate an expression; if it is an int but the context needs a float,
   insert an explicit conversion. */
static char *gen_operand(Node *n, Type want) {
    char *s = gen_expr(n);
    if (want == T_FLOAT && n->type == T_INT) {
        char *t = new_temp();
        emit("%s = int2float %s", t, s);
        free(s);
        return t;
    }
    return s;
}

/* Returns the name of the operand holding the value: a literal, a variable
   name, or a temporary. The caller frees the returned string. */
static char *gen_expr(Node *n) {
    char buf[64];
    switch (n->kind) {
    case N_INTLIT:
        snprintf(buf, sizeof buf, "%d", n->ival);
        return strdup(buf);
    case N_FLOATLIT:
        return float_text(n->fval);
    case N_BOOLLIT:
        return strdup(n->ival ? "true" : "false");
    case N_VAR:
        return strdup(n->uname);

    case N_UNOP: {
        char *a = gen_expr(n->a);
        char *t = new_temp();
        emit("%s = %s %s", t, n->op, a);
        free(a);
        return t;
    }

    case N_BINOP: {
        Type want = (n->a->type == T_FLOAT || n->b->type == T_FLOAT) ? T_FLOAT : T_NONE;
        char *a = gen_operand(n->a, want);
        char *b = gen_operand(n->b, want);
        char *t = new_temp();
        emit("%s = %s %s %s", t, a, n->op, b);
        free(a);
        free(b);
        return t;
    }

    default:
        return strdup("?");
    }
}

static void gen_list(Node *n) {
    for (; n; n = n->next) gen_stmt(n);
}

static void gen_stmt(Node *n) {
    switch (n->kind) {
    case N_DECL:
        break;                      /* declarations produce no code */

    case N_ASSIGN: {
        Type want = (n->type == T_FLOAT) ? T_FLOAT : T_NONE;
        char *v = gen_operand(n->a, want);
        emit("%s = %s", n->uname, v);
        free(v);
        break;
    }

    case N_PRINT: {
        char *v = gen_expr(n->a);
        emit("print %s", v);
        free(v);
        break;
    }

    case N_BLOCK:
        gen_list(n->a);
        break;

    case N_IF: {
        char *c = gen_expr(n->a);
        int l_else = new_label();
        if (n->c) {
            int l_end = new_label();
            emit("if_false %s goto L%d", c, l_else);
            gen_stmt(n->b);
            emit("goto L%d", l_end);
            emit_label(l_else);
            gen_stmt(n->c);
            emit_label(l_end);
        } else {
            emit("if_false %s goto L%d", c, l_else);
            gen_stmt(n->b);
            emit_label(l_else);
        }
        free(c);
        break;
    }

    case N_WHILE: {
        int l_start = new_label();
        int l_end = new_label();
        emit_label(l_start);
        char *c = gen_expr(n->a);
        emit("if_false %s goto L%d", c, l_end);
        free(c);
        gen_stmt(n->b);
        emit("goto L%d", l_start);
        emit_label(l_end);
        break;
    }

    default:
        break;
    }
}

void codegen(Node *program, FILE *f) {
    out = f;
    temp_count = 0;
    label_count = 0;
    gen_list(program->a);
}
