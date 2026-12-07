%code requires {
#include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

int yylex(void);
void yyerror(const char *msg);

int   syntax_errors = 0;
Node *ast_root = NULL;
%}

%locations
%define parse.error verbose

%union {
    int    ival;
    double fval;
    char  *str;
    Node  *node;
    Type   type;
}

%token <ival> INT_LIT BOOL_LIT
%token <fval> FLOAT_LIT
%token <str>  ID
%token KW_INT KW_FLOAT KW_BOOL KW_IF KW_ELSE KW_WHILE KW_FOR KW_PRINT
%token AND OR EQ NE LE GE

%type <node> program stmt_list stmt block if_stmt expr for_init for_update
%type <type> type

/* Lowest precedence first, highest last */
%left  OR
%left  AND
%left  EQ NE
%left  '<' '>' LE GE
%left  '+' '-'
%left  '*' '/' '%'
%right '!' UMINUS

%%

program
    : stmt_list                 { ast_root = mk_program($1, 1); }
    ;

stmt_list
    : /* empty */               { $$ = NULL; }
    | stmt_list stmt            { $$ = ast_append($1, $2); }
    ;

stmt
    : type ID ';'
        { $$ = mk_decl($1, $2, @2.first_line); }
    | type ID '=' expr ';'
        { $$ = ast_append(mk_decl($1, $2, @2.first_line),
                          mk_assign(strdup($2), $4, @2.first_line)); }
    | ID '=' expr ';'
        { $$ = mk_assign($1, $3, @1.first_line); }
    | KW_PRINT expr ';'
        { $$ = mk_print($2, @1.first_line); }
    | if_stmt
        { $$ = $1; }
    | KW_WHILE '(' expr ')' block
        { $$ = mk_while($3, $5, @1.first_line); }
    | KW_FOR '(' for_init ';' expr ';' for_update ')' block
        { $$ = mk_block(
                 ast_append($3,
                   mk_while($5,
                            mk_block(ast_append($9, $7), @1.first_line),
                            @1.first_line)),
                 @1.first_line); }
    | block
        { $$ = $1; }
    | error ';'
        { yyerrok; $$ = NULL; }
    ;

block
    : '{' stmt_list '}'         { $$ = mk_block($2, @1.first_line); }
    ;

for_init
    : type ID '=' expr
        { $$ = ast_append(mk_decl($1, $2, @2.first_line),
                          mk_assign(strdup($2), $4, @2.first_line)); }
    | ID '=' expr
        { $$ = mk_assign($1, $3, @1.first_line); }
    ;

for_update
    : ID '=' expr
        { $$ = mk_assign($1, $3, @1.first_line); }
    ;

if_stmt
    : KW_IF '(' expr ')' block
        { $$ = mk_if($3, $5, NULL, @1.first_line); }
    | KW_IF '(' expr ')' block KW_ELSE block
        { $$ = mk_if($3, $5, $7, @1.first_line); }
    | KW_IF '(' expr ')' block KW_ELSE if_stmt
        { $$ = mk_if($3, $5, $7, @1.first_line); }
    ;

type
    : KW_INT                    { $$ = T_INT; }
    | KW_FLOAT                  { $$ = T_FLOAT; }
    | KW_BOOL                   { $$ = T_BOOL; }
    ;

expr
    : expr OR  expr             { $$ = mk_binop("||", $1, $3, @2.first_line); }
    | expr AND expr             { $$ = mk_binop("&&", $1, $3, @2.first_line); }
    | expr EQ  expr             { $$ = mk_binop("==", $1, $3, @2.first_line); }
    | expr NE  expr             { $$ = mk_binop("!=", $1, $3, @2.first_line); }
    | expr '<' expr             { $$ = mk_binop("<",  $1, $3, @2.first_line); }
    | expr '>' expr             { $$ = mk_binop(">",  $1, $3, @2.first_line); }
    | expr LE  expr             { $$ = mk_binop("<=", $1, $3, @2.first_line); }
    | expr GE  expr             { $$ = mk_binop(">=", $1, $3, @2.first_line); }
    | expr '+' expr             { $$ = mk_binop("+",  $1, $3, @2.first_line); }
    | expr '-' expr             { $$ = mk_binop("-",  $1, $3, @2.first_line); }
    | expr '*' expr             { $$ = mk_binop("*",  $1, $3, @2.first_line); }
    | expr '/' expr             { $$ = mk_binop("/",  $1, $3, @2.first_line); }
    | expr '%' expr             { $$ = mk_binop("%",  $1, $3, @2.first_line); }
    | '!' expr                  { $$ = mk_unop("!", $2, @1.first_line); }
    | '-' expr %prec UMINUS     { $$ = mk_unop("-", $2, @1.first_line); }
    | '(' expr ')'              { $$ = $2; }
    | INT_LIT                   { $$ = mk_int($1, @1.first_line); }
    | FLOAT_LIT                 { $$ = mk_float($1, @1.first_line); }
    | BOOL_LIT                  { $$ = mk_bool($1, @1.first_line); }
    | ID                        { $$ = mk_var($1, @1.first_line); }
    ;

%%

void yyerror(const char *msg) {
    fprintf(stderr, "Syntax error (line %d): %s\n", yylloc.first_line, msg);
    syntax_errors++;
}
