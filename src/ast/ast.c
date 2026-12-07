#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

const char *type_name(Type t) {
    switch (t) {
        case T_INT:   return "int";
        case T_FLOAT: return "float";
        case T_BOOL:  return "bool";
        case T_ERROR: return "error";
        default:      return "none";
    }
}

static Node *new_node(NodeKind kind, int line) {
    Node *n = calloc(1, sizeof(Node));
    if (!n) { fprintf(stderr, "out of memory\n"); exit(1); }
    n->kind = kind;
    n->line = line;
    return n;
}

/* Append item (which may itself be a chain) to the end of list. NULL-safe. */
Node *ast_append(Node *list, Node *item) {
    if (!list) return item;
    Node *t = list;
    while (t->next) t = t->next;
    t->next = item;
    return list;
}

Node *mk_program(Node *stmts, int line) { Node *n = new_node(N_PROGRAM, line); n->a = stmts; return n; }
Node *mk_block(Node *stmts, int line)   { Node *n = new_node(N_BLOCK, line);   n->a = stmts; return n; }

Node *mk_decl(Type t, char *name, int line) {
    Node *n = new_node(N_DECL, line);
    n->type = t;
    n->name = name;
    return n;
}

Node *mk_assign(char *name, Node *expr, int line) {
    Node *n = new_node(N_ASSIGN, line);
    n->name = name;
    n->a = expr;
    return n;
}

Node *mk_if(Node *cond, Node *then_b, Node *else_b, int line) {
    Node *n = new_node(N_IF, line);
    n->a = cond; n->b = then_b; n->c = else_b;
    return n;
}

Node *mk_while(Node *cond, Node *body, int line) {
    Node *n = new_node(N_WHILE, line);
    n->a = cond; n->b = body;
    return n;
}

Node *mk_print(Node *expr, int line) { Node *n = new_node(N_PRINT, line); n->a = expr; return n; }

Node *mk_binop(const char *op, Node *l, Node *r, int line) {
    Node *n = new_node(N_BINOP, line);
    n->op = op; n->a = l; n->b = r;
    return n;
}

Node *mk_unop(const char *op, Node *e, int line) {
    Node *n = new_node(N_UNOP, line);
    n->op = op; n->a = e;
    return n;
}

Node *mk_int(int v, int line)       { Node *n = new_node(N_INTLIT, line);   n->ival = v; return n; }
Node *mk_float(double v, int line)  { Node *n = new_node(N_FLOATLIT, line); n->fval = v; return n; }
Node *mk_bool(int v, int line)      { Node *n = new_node(N_BOOLLIT, line);  n->ival = v; return n; }
Node *mk_var(char *name, int line)  { Node *n = new_node(N_VAR, line);      n->name = name; return n; }

/* ---------- indented text printer ---------- */

static void pad(int depth) {
    for (int i = 0; i < depth; i++) printf("  ");
}

void ast_print_list(Node *n, int depth) {
    for (; n; n = n->next) ast_print(n, depth);
}

void ast_print(Node *n, int depth) {
    if (!n) return;
    pad(depth);
    switch (n->kind) {
    case N_PROGRAM: printf("Program\n"); ast_print_list(n->a, depth + 1); break;
    case N_BLOCK:   printf("Block\n");   ast_print_list(n->a, depth + 1); break;
    case N_DECL:
        printf("Decl %s : %s  [line %d]\n", n->name, type_name(n->type), n->line);
        break;
    case N_ASSIGN:
        printf("Assign %s  [line %d]\n", n->name, n->line);
        ast_print(n->a, depth + 1);
        break;
    case N_IF:
        printf("If  [line %d]\n", n->line);
        pad(depth + 1); printf("Condition\n"); ast_print(n->a, depth + 2);
        pad(depth + 1); printf("Then\n");      ast_print(n->b, depth + 2);
        if (n->c) { pad(depth + 1); printf("Else\n"); ast_print(n->c, depth + 2); }
        break;
    case N_WHILE:
        printf("While  [line %d]\n", n->line);
        pad(depth + 1); printf("Condition\n"); ast_print(n->a, depth + 2);
        pad(depth + 1); printf("Body\n");      ast_print(n->b, depth + 2);
        break;
    case N_PRINT:
        printf("Print  [line %d]\n", n->line);
        ast_print(n->a, depth + 1);
        break;
    case N_BINOP:
        printf("BinaryOp '%s' : %s\n", n->op, type_name(n->type));
        ast_print(n->a, depth + 1);
        ast_print(n->b, depth + 1);
        break;
    case N_UNOP:
        printf("UnaryOp '%s' : %s\n", n->op, type_name(n->type));
        ast_print(n->a, depth + 1);
        break;
    case N_INTLIT:   printf("Int %d\n", n->ival); break;
    case N_FLOATLIT: printf("Float %g\n", n->fval); break;
    case N_BOOLLIT:  printf("Bool %s\n", n->ival ? "true" : "false"); break;
    case N_VAR:      printf("Var %s : %s\n", n->name, type_name(n->type)); break;
    }
}

/* ---------- Graphviz writer (bonus) ---------- */

static int dot_counter = 0;

static int dot_new(FILE *f, const char *label) {
    int id = ++dot_counter;
    fprintf(f, "  n%d [label=\"%s\"];\n", id, label);
    return id;
}

static void dot_edge(FILE *f, int from, int to, const char *label) {
    if (label) fprintf(f, "  n%d -> n%d [label=\"%s\"];\n", from, to, label);
    else       fprintf(f, "  n%d -> n%d;\n", from, to);
}

static int dot_walk(FILE *f, Node *n);

static void dot_list(FILE *f, int parent, Node *list) {
    for (; list; list = list->next) dot_edge(f, parent, dot_walk(f, list), NULL);
}

static int dot_walk(FILE *f, Node *n) {
    char label[160];
    int id;
    switch (n->kind) {
    case N_PROGRAM: id = dot_new(f, "Program"); dot_list(f, id, n->a); break;
    case N_BLOCK:   id = dot_new(f, "Block");   dot_list(f, id, n->a); break;
    case N_DECL:
        snprintf(label, sizeof label, "Decl\\n%s %s", type_name(n->type), n->name);
        id = dot_new(f, label);
        break;
    case N_ASSIGN:
        snprintf(label, sizeof label, "Assign\\n%s", n->name);
        id = dot_new(f, label);
        dot_edge(f, id, dot_walk(f, n->a), NULL);
        break;
    case N_IF:
        id = dot_new(f, "If");
        dot_edge(f, id, dot_walk(f, n->a), "cond");
        dot_edge(f, id, dot_walk(f, n->b), "then");
        if (n->c) dot_edge(f, id, dot_walk(f, n->c), "else");
        break;
    case N_WHILE:
        id = dot_new(f, "While");
        dot_edge(f, id, dot_walk(f, n->a), "cond");
        dot_edge(f, id, dot_walk(f, n->b), "body");
        break;
    case N_PRINT:
        id = dot_new(f, "Print");
        dot_edge(f, id, dot_walk(f, n->a), NULL);
        break;
    case N_BINOP:
        snprintf(label, sizeof label, "%s", n->op);
        id = dot_new(f, label);
        dot_edge(f, id, dot_walk(f, n->a), NULL);
        dot_edge(f, id, dot_walk(f, n->b), NULL);
        break;
    case N_UNOP:
        snprintf(label, sizeof label, "unary %s", n->op);
        id = dot_new(f, label);
        dot_edge(f, id, dot_walk(f, n->a), NULL);
        break;
    case N_INTLIT:   snprintf(label, sizeof label, "%d", n->ival); id = dot_new(f, label); break;
    case N_FLOATLIT: snprintf(label, sizeof label, "%g", n->fval); id = dot_new(f, label); break;
    case N_BOOLLIT:  id = dot_new(f, n->ival ? "true" : "false"); break;
    case N_VAR:      id = dot_new(f, n->name); break;
    default:         id = dot_new(f, "?"); break;
    }
    return id;
}

void ast_write_dot(Node *root, FILE *f) {
    dot_counter = 0;
    fprintf(f, "digraph AST {\n  node [shape=box, fontname=\"Helvetica\"];\n");
    dot_walk(f, root);
    fprintf(f, "}\n");
}
