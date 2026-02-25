/*
 * TinyC Lexer - Broke source code into tokens
 * For detailed explanations, see STEP_1_LEXER.md
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"
#include "ast.h"

void lex_error(const char *msg) {
    fprintf(stderr, "Lexical Error at line %d: %s\n", yylineno, msg);
}

/* ── Token logging ───────────────────────────────────────────────────────── */
char  *token_log_buf = NULL;
size_t token_log_len = 0;
size_t token_log_cap = 0;

void token_log_append(const char *name, const char *text, int line) {
    char tmp[512];
    int n = snprintf(tmp, sizeof(tmp), "%-14s  %-24s  line %d\n", name, text, line);
    if (n <= 0) return;
    if (token_log_len + (size_t)n + 1 > token_log_cap) {
        token_log_cap = token_log_cap == 0 ? 8192 : token_log_cap * 2;
        token_log_buf = (char*)realloc(token_log_buf, token_log_cap);
    }
    memcpy(token_log_buf + token_log_len, tmp, n);
    token_log_len += n;
    token_log_buf[token_log_len] = '\0';
}
%}

/* Flex options */
%option yylineno
%option noyywrap

/* Pattern definitions */
DIGIT       [0-9]
LETTER      [a-zA-Z]
WHITESPACE  [ \t\r\n]
INTEGER     {DIGIT}+
FLOAT       {DIGIT}+\.{DIGIT}+|{DIGIT}+\.|\.{DIGIT}+
IDENTIFIER  ({LETTER}|_)({LETTER}|{DIGIT}|_)*

/* Start condition for block comments */
%x COMMENT

%%

"//".*          { }

"/*"            { BEGIN(COMMENT); }
<COMMENT>"*/"   { BEGIN(INITIAL); }
<COMMENT>\n     { }
<COMMENT>.      { }

"int"           { token_log_append("INT",         yytext, yylineno); yylval.data_type = TYPE_INT;   return INT; }
"float"         { token_log_append("FLOAT_TYPE",  yytext, yylineno); yylval.data_type = TYPE_FLOAT; return FLOAT_TYPE; }
"char"          { token_log_append("CHAR",        yytext, yylineno); yylval.data_type = TYPE_CHAR;  return CHAR; }
"void"          { token_log_append("VOID",        yytext, yylineno); yylval.data_type = TYPE_VOID;  return VOID; }
"if"            { token_log_append("IF",          yytext, yylineno); return IF; }
"else"          { token_log_append("ELSE",        yytext, yylineno); return ELSE; }
"while"         { token_log_append("WHILE",       yytext, yylineno); return WHILE; }
"for"           { token_log_append("FOR",         yytext, yylineno); return FOR; }
"return"        { token_log_append("RETURN",      yytext, yylineno); return RETURN; }

"+"             { token_log_append("PLUS",        yytext, yylineno); return '+'; }
"-"             { token_log_append("MINUS",       yytext, yylineno); return '-'; }
"*"             { token_log_append("STAR",        yytext, yylineno); return '*'; }
"/"             { token_log_append("SLASH",       yytext, yylineno); return '/'; }
"="             { token_log_append("ASSIGN",      yytext, yylineno); return '='; }
"=="            { token_log_append("EQ",          yytext, yylineno); return EQ; }
"!="            { token_log_append("NE",          yytext, yylineno); return NE; }
"<"             { token_log_append("LT",          yytext, yylineno); return '<'; }
">"             { token_log_append("GT",          yytext, yylineno); return '>'; }
"<="            { token_log_append("LE",          yytext, yylineno); return LE; }
">="            { token_log_append("GE",          yytext, yylineno); return GE; }
"&&"            { token_log_append("AND",         yytext, yylineno); return AND; }
"||"            { token_log_append("OR",          yytext, yylineno); return OR; }
"!"             { token_log_append("NOT",         yytext, yylineno); return '!'; }

";"             { token_log_append("SEMICOLON",   yytext, yylineno); return ';'; }
","             { token_log_append("COMMA",       yytext, yylineno); return ','; }
"("             { token_log_append("LPAREN",      yytext, yylineno); return '('; }
")"             { token_log_append("RPAREN",      yytext, yylineno); return ')'; }
"{"             { token_log_append("LBRACE",      yytext, yylineno); return '{'; }
"}"             { token_log_append("RBRACE",      yytext, yylineno); return '}'; }
"["             { token_log_append("LBRACKET",    yytext, yylineno); return '['; }
"]"             { token_log_append("RBRACKET",    yytext, yylineno); return ']'; }

{INTEGER}       { token_log_append("NUMBER",      yytext, yylineno); yylval.int_val = atoi(yytext);     return NUMBER; }
{FLOAT}         { token_log_append("FLOAT",       yytext, yylineno); yylval.float_val = atof(yytext);   return FLOAT_LITERAL; }
{IDENTIFIER}    { token_log_append("IDENTIFIER",  yytext, yylineno); yylval.string_val = strdup(yytext); return IDENTIFIER; }

{WHITESPACE}+   { }

.               { fprintf(stderr, "Lexical Error at line %d: Unexpected character '%c'\n", yylineno, yytext[0]); }

%%
