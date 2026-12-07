#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symtab.h"
#include "semantic.h"
#include "codegen.h"
#include "fold.h"

extern FILE *yyin;
extern int yyparse(void);
extern int lex_errors, syntax_errors;
extern Node *ast_root;

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [options] input.mc\n"
        "  -a        print the AST\n"
        "  -s        print the symbol table\n"
        "  -O        enable constant folding\n"
        "  -d FILE   write the AST as a Graphviz .dot file\n"
        "  -o FILE   write the TAC to FILE (default: standard output)\n", prog);
}

int main(int argc, char **argv) {
    const char *in_path = NULL, *dot_path = NULL, *out_path = NULL;
    int show_ast = 0, show_sym = 0, fold = 0;

    for (int i = 1; i < argc; i++) {
        if      (!strcmp(argv[i], "-a")) show_ast = 1;
        else if (!strcmp(argv[i], "-s")) show_sym = 1;
        else if (!strcmp(argv[i], "-O")) fold = 1;
        else if (!strcmp(argv[i], "-d") && i + 1 < argc) dot_path = argv[++i];
        else if (!strcmp(argv[i], "-o") && i + 1 < argc) out_path = argv[++i];
        else if (argv[i][0] == '-') { usage(argv[0]); return 2; }
        else in_path = argv[i];
    }
    if (!in_path) { usage(argv[0]); return 2; }

    yyin = fopen(in_path, "r");
    if (!yyin) { perror(in_path); return 2; }

    /* Phases 1 and 2: lexing and parsing (the parser pulls tokens from the lexer) */
    int rc = yyparse();
    fclose(yyin);
    if (rc != 0 || lex_errors > 0 || syntax_errors > 0) {
        fprintf(stderr, "Compilation failed: %d lexical error(s), %d syntax error(s). Later phases skipped.\n",
                lex_errors, syntax_errors);
        return 1;
    }

    /* Phase 3: semantic analysis */
    sem_analyze(ast_root);
    if (show_ast) { printf("=== AST ===\n"); ast_print(ast_root, 0); }
    if (show_sym) st_print_all();
    if (sem_errors > 0) {
        fprintf(stderr, "Compilation failed: %d semantic error(s).\n", sem_errors);
        return 1;
    }

    /* Optional optimization, then Phase 4: TAC generation */
    if (fold) fold_constants(ast_root);

    if (dot_path) {
        FILE *d = fopen(dot_path, "w");
        if (!d) { perror(dot_path); return 2; }
        ast_write_dot(ast_root, d);
        fclose(d);
    }

    FILE *out = stdout;
    if (out_path) {
        out = fopen(out_path, "w");
        if (!out) { perror(out_path); return 2; }
    } else if (show_ast || show_sym) {
        printf("\n=== TAC ===\n");
    }
    codegen(ast_root, out);
    if (out != stdout) fclose(out);
    return 0;
}
