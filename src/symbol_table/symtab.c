#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

typedef struct Scope {
    int id;
    int depth;
    Symbol *symbols;
    struct Scope *parent;
} Scope;

static Scope  *current = NULL;
static int     next_scope_id = 0;
static Symbol *all_head = NULL, *all_tail = NULL;   /* every symbol ever declared */

void st_init(void) {
    current = NULL;
    next_scope_id = 0;
    all_head = all_tail = NULL;
}

void st_enter(void) {
    Scope *s = calloc(1, sizeof(Scope));
    s->id = next_scope_id++;
    s->depth = current ? current->depth + 1 : 0;
    s->parent = current;
    current = s;
}

void st_exit(void) {
    Scope *s = current;
    for (Symbol *sym = s->symbols; sym; sym = sym->next) sym->closed = 1;
    current = s->parent;
    free(s);
}

Symbol *st_lookup_current(const char *name) {
    for (Symbol *s = current->symbols; s; s = s->next)
        if (strcmp(s->name, name) == 0) return s;
    return NULL;
}

Symbol *st_lookup(const char *name) {
    for (Scope *sc = current; sc; sc = sc->parent)
        for (Symbol *s = sc->symbols; s; s = s->next)
            if (strcmp(s->name, name) == 0) return s;
    return NULL;
}

Symbol *st_declare(const char *name, Type type, int line) {
    Symbol *s = calloc(1, sizeof(Symbol));
    char buf[128];

    s->name = strdup(name);
    s->type = type;
    s->line = line;
    s->scope_id = current->id;
    s->depth = current->depth;

    /* Unique TAC name: globals keep their name, inner variables get a suffix.
       This keeps shadowed variables apart in the generated code. */
    if (current->id == 0) snprintf(buf, sizeof buf, "%s", name);
    else                  snprintf(buf, sizeof buf, "%s_s%d", name, current->id);
    s->uname = strdup(buf);

    s->next = current->symbols;
    current->symbols = s;

    if (all_tail) all_tail->all_next = s; else all_head = s;
    all_tail = s;
    return s;
}

Symbol *st_find_closed(const char *name) {
    Symbol *found = NULL;
    for (Symbol *s = all_head; s; s = s->all_next)
        if (s->closed && strcmp(s->name, name) == 0) found = s;
    return found;
}

void st_print_all(void) {
    printf("\n=== Symbol table ===\n");
    printf("%-14s %-7s %-6s %-6s %s\n", "NAME", "TYPE", "SCOPE", "DEPTH", "LINE");
    for (Symbol *s = all_head; s; s = s->all_next)
        printf("%-14s %-7s %-6d %-6d %d\n",
               s->name, type_name(s->type), s->scope_id, s->depth, s->line);
}
