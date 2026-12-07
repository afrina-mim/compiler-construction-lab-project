#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

typedef struct Symbol {
    char *name;
    char *uname;                /* unique name used in TAC */
    Type  type;
    int   scope_id;             /* which scope it was declared in */
    int   depth;                /* nesting depth (0 = global) */
    int   line;                 /* line where it was declared */
    int   closed;               /* 1 once its scope has ended */
    struct Symbol *next;        /* next symbol in the same scope */
    struct Symbol *all_next;    /* next symbol in the history list */
} Symbol;

void    st_init(void);
void    st_enter(void);                                   /* open a new scope */
void    st_exit(void);                                    /* close the current scope */
Symbol *st_declare(const char *name, Type type, int line);
Symbol *st_lookup(const char *name);                      /* all visible scopes */
Symbol *st_lookup_current(const char *name);              /* current scope only */
Symbol *st_find_closed(const char *name);                 /* declared in an ended scope */
void    st_print_all(void);

#endif
