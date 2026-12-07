#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "semantic.h"
#include "symtab.h"

int sem_errors = 0;

static void sem_error(int line, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "Semantic error (line %d): ", line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    sem_errors++;
}

static int is_numeric(Type t) { return t == T_INT || t == T_FLOAT; }

/* A value of type src may be stored in a variable of type dst? */
static int assignable(Type dst, Type src) {
    return dst == src || (dst == T_FLOAT && src == T_INT);
}

static Type check_expr(Node *n);
static void check_stmt(Node *n);

static void check_list(Node *n) {
    for (; n; n = n->next) check_stmt(n);
}

/* Find a visible variable, or report why it cannot be used. */
static Symbol *lookup_or_report(const char *name, int line) {
    Symbol *s = st_lookup(name);
    if (s) return s;
    Symbol *old = st_find_closed(name);
    if (old)
        sem_error(line, "scope violation: '%s' (declared at line %d) is not visible here",
                  name, old->line);
    else
        sem_error(line, "undeclared variable '%s'", name);
    return NULL;
}

static Type bad_operands(Node *n, Type l, Type r) {
    sem_error(n->line, "operator '%s' cannot be applied to '%s' and '%s'",
              n->op, type_name(l), type_name(r));
    return n->type = T_ERROR;
}

/* Returns the type of the expression and stores it in n->type. */
static Type check_expr(Node *n) {
    switch (n->kind) {
    case N_INTLIT:   return n->type = T_INT;
    case N_FLOATLIT: return n->type = T_FLOAT;
    case N_BOOLLIT:  return n->type = T_BOOL;

    case N_VAR: {
        Symbol *s = lookup_or_report(n->name, n->line);
        if (!s) return n->type = T_ERROR;
        n->uname = s->uname;
        return n->type = s->type;
    }

    case N_UNOP: {
        Type t = check_expr(n->a);
        if (t == T_ERROR) return n->type = T_ERROR;
        if (strcmp(n->op, "!") == 0) {
            if (t != T_BOOL) {
                sem_error(n->line, "operator '!' requires a bool operand, got '%s'", type_name(t));
                return n->type = T_ERROR;
            }
            return n->type = T_BOOL;
        }
        if (!is_numeric(t)) {
            sem_error(n->line, "unary '-' requires a numeric operand, got '%s'", type_name(t));
            return n->type = T_ERROR;
        }
        return n->type = t;
    }

    case N_BINOP: {
        Type l = check_expr(n->a);
        Type r = check_expr(n->b);
        const char *op = n->op;
        if (l == T_ERROR || r == T_ERROR) return n->type = T_ERROR;

        if (!strcmp(op, "+") || !strcmp(op, "-") || !strcmp(op, "*") || !strcmp(op, "/")) {
            if (!is_numeric(l) || !is_numeric(r)) return bad_operands(n, l, r);
            return n->type = (l == T_FLOAT || r == T_FLOAT) ? T_FLOAT : T_INT;
        }
        if (!strcmp(op, "%")) {
            if (l != T_INT || r != T_INT) return bad_operands(n, l, r);
            return n->type = T_INT;
        }
        if (!strcmp(op, "<") || !strcmp(op, ">") || !strcmp(op, "<=") || !strcmp(op, ">=")) {
            if (!is_numeric(l) || !is_numeric(r)) return bad_operands(n, l, r);
            return n->type = T_BOOL;
        }
        if (!strcmp(op, "==") || !strcmp(op, "!=")) {
            if ((is_numeric(l) && is_numeric(r)) || (l == T_BOOL && r == T_BOOL))
                return n->type = T_BOOL;
            return bad_operands(n, l, r);
        }
        /* && and || */
        if (l != T_BOOL || r != T_BOOL) return bad_operands(n, l, r);
        return n->type = T_BOOL;
    }

    default:
        return T_ERROR;
    }
}

static void check_condition(Node *cond, const char *what) {
    Type t = check_expr(cond);
    if (t != T_ERROR && t != T_BOOL)
        sem_error(cond->line, "condition of '%s' must be bool, got '%s'", what, type_name(t));
}

static void check_stmt(Node *n) {
    switch (n->kind) {
    case N_DECL: {
        Symbol *prev = st_lookup_current(n->name);
        if (prev) {
            sem_error(n->line, "redeclaration of '%s' (first declared at line %d)",
                      n->name, prev->line);
            n->uname = prev->uname;
        } else {
            Symbol *s = st_declare(n->name, n->type, n->line);
            n->uname = s->uname;
        }
        break;
    }

    case N_ASSIGN: {
        Symbol *s = lookup_or_report(n->name, n->line);
        Type rt = check_expr(n->a);
        if (!s) break;
        n->uname = s->uname;
        n->type = s->type;
        if (rt != T_ERROR && !assignable(s->type, rt))
            sem_error(n->line, "cannot assign '%s' expression to '%s' variable '%s'",
                      type_name(rt), type_name(s->type), n->name);
        break;
    }

    case N_PRINT:
        check_expr(n->a);
        break;

    case N_IF:
        check_condition(n->a, "if");
        check_stmt(n->b);
        if (n->c) check_stmt(n->c);
        break;

    case N_WHILE:
        check_condition(n->a, "while");
        check_stmt(n->b);
        break;

    case N_BLOCK:
        st_enter();
        check_list(n->a);
        st_exit();
        break;

    default:
        break;
    }
}

void sem_analyze(Node *program) {
    st_init();
    st_enter();                 /* global scope, id 0 */
    check_list(program->a);
    st_exit();
}
