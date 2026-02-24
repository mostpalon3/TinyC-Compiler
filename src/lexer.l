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

"int"           { yylval.data_type = TYPE_INT; return INT; }
"float"         { yylval.data_type = TYPE_FLOAT; return FLOAT_TYPE; }
"char"          { yylval.data_type = TYPE_CHAR; return CHAR; }
"void"          { yylval.data_type = TYPE_VOID; return VOID; }
"if"            { return IF; }
"else"          { return ELSE; }
"while"         { return WHILE; }
"for"           { return FOR; }
"return"        { return RETURN; }

"+"             { return '+'; }
"-"             { return '-'; }
"*"             { return '*'; }
"/"             { return '/'; }
"="             { return '='; }
"=="            { return EQ; }
"!="            { return NE; }
"<"             { return '<'; }
">"             { return '>'; }
"<="            { return LE; }
">="            { return GE; }
"&&"            { return AND; }
"||"            { return OR; }
"!"             { return '!'; }

";"             { return ';'; }
","             { return ','; }
"("             { return '('; }
")"             { return ')'; }
"{"             { return '{'; }
"}"             { return '}'; }
"["             { return '['; }
"]"             { return ']'; }

{INTEGER}       { yylval.int_val = atoi(yytext); return NUMBER; }
{FLOAT}         { yylval.float_val = atof(yytext); return FLOAT_LITERAL; }
{IDENTIFIER}    { yylval.string_val = strdup(yytext); return IDENTIFIER; }

{WHITESPACE}+   { }

.               { fprintf(stderr, "Lexical Error at line %d: Unexpected character '%c'\n", yylineno, yytext[0]); }

%%
