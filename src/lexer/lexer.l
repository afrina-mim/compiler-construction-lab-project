%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"

int lex_errors = 0;

/* Record the line of every token so Bison can use @1.first_line */
#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = yylineno;

static void lex_error(const char *msg, const char *text) {
    fprintf(stderr, "Lexical error (line %d): %s '%s'\n", yylineno, msg, text);
    lex_errors++;
}
%}

%option noyywrap
%option yylineno
%x BLOCK_COMMENT

DIGIT   [0-9]
ID      [A-Za-z_][A-Za-z0-9_]*

%%

"//".*                  { /* single-line comment: discard */ }
"/*"                    { BEGIN(BLOCK_COMMENT); }
<BLOCK_COMMENT>"*/"     { BEGIN(INITIAL); }
<BLOCK_COMMENT>.|\n     { /* inside block comment: discard */ }
<BLOCK_COMMENT><<EOF>>  { lex_error("unterminated block comment starting with", "/*");
                          BEGIN(INITIAL);
                          yyterminate(); }

"int"       { return KW_INT; }
"float"     { return KW_FLOAT; }
"bool"      { return KW_BOOL; }
"if"        { return KW_IF; }
"else"      { return KW_ELSE; }
"while"     { return KW_WHILE; }
"for"       { return KW_FOR; }
"print"     { return KW_PRINT; }
"true"      { yylval.ival = 1; return BOOL_LIT; }
"false"     { yylval.ival = 0; return BOOL_LIT; }

{DIGIT}+{ID}            { lex_error("invalid identifier (starts with a digit)", yytext); }
{DIGIT}+"."{DIGIT}+     { yylval.fval = atof(yytext); return FLOAT_LIT; }
{DIGIT}+"."             { lex_error("malformed floating-point literal", yytext); }
{DIGIT}+                { yylval.ival = atoi(yytext); return INT_LIT; }
{ID}                    { yylval.str = strdup(yytext); return ID; }

"&&"        { return AND; }
"||"        { return OR; }
"=="        { return EQ; }
"!="        { return NE; }
"<="        { return LE; }
">="        { return GE; }
[+\-*/%<>=!(){};]   { return yytext[0]; }

[ \t\r\n]+  { /* whitespace: discard (yylineno counts the newlines) */ }

.           { lex_error("invalid character", yytext); }

%%
