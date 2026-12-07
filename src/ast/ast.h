#ifndef AST_H
#define AST_H

#include <stdio.h>

typedef enum { T_NONE = 0, T_INT, T_FLOAT, T_BOOL, T_ERROR } Type;

typedef enum {
    N_PROGRAM, N_BLOCK, N_DECL, N_ASSIGN, N_IF, N_WHILE, N_PRINT,
    N_BINOP, N_UNOP, N_INTLIT, N_FLOATLIT, N_BOOLLIT, N_VAR
} NodeKind;

typedef struct Node {
    NodeKind kind;
    int line;                   /* source line of this construct */
    Type type;                  /* declared type (DECL) or computed type (expressions) */
    char *name;                 /* identifier as written in the source */
    char *uname;                /* unique name used in TAC, set by semantic analysis */
    const char *op;             /* operator text for BINOP and UNOP */
    int ival;                   /* INTLIT value, or 0/1 for BOOLLIT */
    double fval;                /* FLOATLIT value */
    struct Node *a, *b, *c;     /* children (meaning depends on kind) */
    struct Node *next;          /* next statement in a statement list */
} Node;

/*  Children by kind:
    PROGRAM: a = statement list        BLOCK:  a = statement list
    ASSIGN:  a = expression            PRINT:  a = expression
    IF:      a = cond, b = then, c = else (or NULL)
    WHILE:   a = cond, b = body
    BINOP:   a = left, b = right       UNOP:   a = operand
*/

const char *type_name(Type t);
Node *ast_append(Node *list, Node *item);

Node *mk_program(Node *stmts, int line);
Node *mk_block(Node *stmts, int line);
Node *mk_decl(Type t, char *name, int line);
Node *mk_assign(char *name, Node *expr, int line);
Node *mk_if(Node *cond, Node *then_b, Node *else_b, int line);
Node *mk_while(Node *cond, Node *body, int line);
Node *mk_print(Node *expr, int line);
Node *mk_binop(const char *op, Node *l, Node *r, int line);
Node *mk_unop(const char *op, Node *e, int line);
Node *mk_int(int v, int line);
Node *mk_float(double v, int line);
Node *mk_bool(int v, int line);
Node *mk_var(char *name, int line);

void ast_print(Node *n, int depth);
void ast_print_list(Node *n, int depth);
void ast_write_dot(Node *root, FILE *f);

#endif
