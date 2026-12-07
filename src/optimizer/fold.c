#include <string.h>
#include "fold.h"

static int is_lit(const Node *n) {
    return n->kind == N_INTLIT || n->kind == N_FLOATLIT || n->kind == N_BOOLLIT;
}

static double num(const Node *n) {
    return n->kind == N_INTLIT ? (double)n->ival : n->fval;
}

/* Rewrite node n in place as a literal. */
static void make_int(Node *n, int v)      { n->kind = N_INTLIT;   n->ival = v; n->a = n->b = NULL; n->type = T_INT; }
static void make_float(Node *n, double v) { n->kind = N_FLOATLIT; n->fval = v; n->a = n->b = NULL; n->type = T_FLOAT; }
static void make_bool(Node *n, int v)     { n->kind = N_BOOLLIT;  n->ival = v; n->a = n->b = NULL; n->type = T_BOOL; }

static void fold_expr(Node *n) {
    if (!n) return;
    fold_expr(n->a);            /* fold the children first (bottom-up) */
    fold_expr(n->b);

    if (n->kind == N_UNOP && is_lit(n->a)) {
        if (!strcmp(n->op, "!") && n->a->kind == N_BOOLLIT)        make_bool(n, !n->a->ival);
        else if (!strcmp(n->op, "-") && n->a->kind == N_INTLIT)    make_int(n, -n->a->ival);
        else if (!strcmp(n->op, "-") && n->a->kind == N_FLOATLIT)  make_float(n, -n->a->fval);
        return;
    }
    if (n->kind != N_BINOP || !is_lit(n->a) || !is_lit(n->b)) return;

    const char *op = n->op;
    Node *l = n->a, *r = n->b;

    if (l->kind == N_BOOLLIT && r->kind == N_BOOLLIT) {
        if (!strcmp(op, "&&"))       make_bool(n, l->ival && r->ival);
        else if (!strcmp(op, "||"))  make_bool(n, l->ival || r->ival);
        else if (!strcmp(op, "=="))  make_bool(n, l->ival == r->ival);
        else if (!strcmp(op, "!="))  make_bool(n, l->ival != r->ival);
        return;
    }
    if (l->kind == N_BOOLLIT || r->kind == N_BOOLLIT) return;

    double x = num(l), y = num(r);
    if      (!strcmp(op, "<"))   make_bool(n, x < y);
    else if (!strcmp(op, ">"))   make_bool(n, x > y);
    else if (!strcmp(op, "<="))  make_bool(n, x <= y);
    else if (!strcmp(op, ">="))  make_bool(n, x >= y);
    else if (!strcmp(op, "=="))  make_bool(n, x == y);
    else if (!strcmp(op, "!="))  make_bool(n, x != y);
    else if (n->type == T_INT) {            /* both operands are int literals */
        int a = l->ival, b = r->ival;
        if      (!strcmp(op, "+"))              make_int(n, a + b);
        else if (!strcmp(op, "-"))              make_int(n, a - b);
        else if (!strcmp(op, "*"))              make_int(n, a * b);
        else if (!strcmp(op, "/") && b != 0)    make_int(n, a / b);
        else if (!strcmp(op, "%") && b != 0)    make_int(n, a % b);
    } else if (n->type == T_FLOAT) {
        if      (!strcmp(op, "+"))              make_float(n, x + y);
        else if (!strcmp(op, "-"))              make_float(n, x - y);
        else if (!strcmp(op, "*"))              make_float(n, x * y);
        else if (!strcmp(op, "/") && y != 0.0)  make_float(n, x / y);
    }
}

static void fold_stmt(Node *n);

static void fold_list(Node *n) {
    for (; n; n = n->next) fold_stmt(n);
}

static void fold_stmt(Node *n) {
    switch (n->kind) {
    case N_ASSIGN:
    case N_PRINT:
        fold_expr(n->a);
        break;
    case N_IF:
        fold_expr(n->a);
        fold_stmt(n->b);
        if (n->c) fold_stmt(n->c);
        break;
    case N_WHILE:
        fold_expr(n->a);
        fold_stmt(n->b);
        break;
    case N_BLOCK:
        fold_list(n->a);
        break;
    default:
        break;
    }
}

void fold_constants(Node *program) {
    fold_list(program->a);
}
