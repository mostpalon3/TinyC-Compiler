/*
 * TinyC Parser - Syntax Analyzer
 * For detailed explanations, see STEP_2_PARSER_SKELETON.md and parser_commented.y.bak
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int yylex(void);
void yyerror(const char *s);
extern int yylineno;

#include "ast.h"
#include "symtable.h"
ASTNode *ast_root = NULL;
%}

%union {
    int int_val;
    float float_val;
    char *string_val;
    struct ASTNode *node;
    int data_type;  /* For TYPE tokens: TYPE_INT, TYPE_FLOAT, etc. */
}

%token <data_type> INT FLOAT_TYPE CHAR VOID
%token IF ELSE WHILE FOR RETURN
%token EQ NE LE GE AND OR
%token <int_val> NUMBER
%token <float_val> FLOAT_LITERAL
%token <string_val> IDENTIFIER

/* Non-terminal types */
%type <node> program declaration_list declaration
%type <node> var_declaration func_declaration
%type <node> param_list param_list_items param
%type <node> compound_stmt stmt_list statement
%type <node> expression_stmt selection_stmt iteration_stmt return_stmt
%type <node> expression assignment_expr logical_or_expr logical_and_expr
%type <node> equality_expr relational_expr additive_expr multiplicative_expr
%type <node> unary_expr postfix_expr primary_expr
%type <node> arg_list arg_list_items
%type <data_type> type_specifier

%right '='
%left OR
%left AND
%left EQ NE
%left '<' '>' LE GE
%left '+' '-'
%left '*' '/'
%right '!'

%%

/* ========================================================================
 * GROUP 1: PROGRAM AND DECLARATIONS
 * ======================================================================== */

program:
    declaration_list
        {
            $$ = make_program_node($1->children, $1->child_count);
            ast_root = $$;
            printf("Parsing successful!\n");
            /* Symbol table will be built by semantic analyzer */
        }
;

declaration_list:
    declaration
        {
            /* First declaration: create a temporary container */
            $$ = create_node(NODE_PROGRAM, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | declaration_list declaration
        {
            /* Add new declaration to the list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children, 
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $2;
            $$->child_count++;
        }
;

declaration:
    var_declaration     { $$ = $1; }
    | func_declaration  { $$ = $1; }
;

var_declaration:
    type_specifier IDENTIFIER ';'
        {
            /* Just build AST - no symbol table operations */
            $$ = make_var_decl_node($1, $2, NULL, yylineno);
        }
    | type_specifier IDENTIFIER '[' NUMBER ']' ';'
        {
            /* Array declaration - just build AST */
            ASTNode *size_node = make_int_node($4, yylineno);
            $$ = make_var_decl_node($1, $2, size_node, yylineno);
        }
;

type_specifier:
    INT         { $$ = $1; }
    | FLOAT_TYPE { $$ = $1; }
    | CHAR      { $$ = $1; }
    | VOID      { $$ = $1; }
;


/* ========================================================================
 * GROUP 2: FUNCTION DEFINITIONS
 * ======================================================================== */

func_declaration:
    type_specifier IDENTIFIER '(' param_list ')' compound_stmt
        {
            /* Build function declaration node with parameters and body */
            int param_count = $4 ? $4->child_count : 0;
            ASTNode **params = $4 ? $4->children : NULL;
            $$ = make_func_decl_node($1, $2, params, param_count, $6, yylineno);
            
            /* Free the temporary container */
            if ($4) {
                free($4);  /* Don't free children, they're used in func node */
            }
            /* No symbol table operations - semantic analyzer handles scopes */
        }
;

param_list:
    /* empty - allows int main() { } */
        {
            $$ = NULL;  /* Empty parameter list */
        }
    | VOID
        {
            $$ = NULL;  /* Empty parameter list - int main(void) { } */
        }
    | param_list_items
        {
            $$ = $1;
        }
;

param_list_items:
    param
        {
            /* First parameter: create container */
            $$ = create_node(NODE_PARAM, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | param_list_items ',' param
        {
            /* Add parameter to list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children,
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $3;
            $$->child_count++;
        }
;

param:
    type_specifier IDENTIFIER
        {
            $$ = make_param_node($1, $2, yylineno);
        }
;


/* ========================================================================
 * GROUP 3: STATEMENTS
 * ======================================================================== */

compound_stmt:
    '{' '}'
        {
            /* Empty block */
            $$ = make_compound_stmt_node(NULL, 0, yylineno);
        }
    | '{' stmt_list '}'
        {
            $$ = make_compound_stmt_node($2->children, $2->child_count, yylineno);
            free($2);  /* Free temporary container */
        }
;

stmt_list:
    statement
        {
            /* First statement: create container */
            $$ = create_node(NODE_COMPOUND_STMT, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | stmt_list statement
        {
            /* Add statement to list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children,
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $2;
            $$->child_count++;
        }
;

statement:
    expression_stmt     { $$ = $1; }
    | compound_stmt     { $$ = $1; }
    | selection_stmt    { $$ = $1; }
    | iteration_stmt    { $$ = $1; }
    | return_stmt       { $$ = $1; }
    | var_declaration   { $$ = $1; }  /* Allow local variables */
;

expression_stmt:
    ';'
        {
            $$ = make_expr_stmt_node(NULL, yylineno);  /* Empty statement */
        }
    | expression ';'
        {
            $$ = make_expr_stmt_node($1, yylineno);
        }
;

selection_stmt:
    IF '(' expression ')' statement
        {
            $$ = make_if_node($3, $5, yylineno);
        }
    | IF '(' expression ')' statement ELSE statement
        {
            $$ = make_if_else_node($3, $5, $7, yylineno);
        }
;

iteration_stmt:
    WHILE '(' expression ')' statement
        {
            $$ = make_while_node($3, $5, yylineno);
        }
    | FOR '(' expression_stmt expression_stmt expression ')' statement
        {
            /* for (init; cond; update) body */
            /* Extract expression from expression_stmt nodes */
            ASTNode *init = ($3->child_count > 0) ? $3->children[0] : NULL;
            ASTNode *cond = ($4->child_count > 0) ? $4->children[0] : NULL;
            $$ = make_for_node(init, cond, $5, $7, yylineno);
            free($3);  /* Free expression_stmt containers */
            free($4);
        }
;

return_stmt:
    RETURN ';'
        {
            $$ = make_return_node(NULL, yylineno);  /* void return */
        }
    | RETURN expression ';'
        {
            $$ = make_return_node($2, yylineno);
        }
;


/* ========================================================================
 * GROUP 4: EXPRESSIONS
 * ======================================================================== */

expression:
    assignment_expr     { $$ = $1; }
;

assignment_expr:
    logical_or_expr     { $$ = $1; }
    | IDENTIFIER '=' assignment_expr
        {
            ASTNode *id = make_identifier_node($1, yylineno);
            $$ = make_assign_node(id, $3, yylineno);
        }
    | IDENTIFIER '[' expression ']' '=' assignment_expr
        {
            /* Array assignment: arr[index] = value */
            ASTNode *id = make_identifier_node($1, yylineno);
            ASTNode *array_access = make_binary_op_node('[', id, $3, yylineno);
            $$ = make_assign_node(array_access, $6, yylineno);
        }
;

logical_or_expr:
    logical_and_expr    { $$ = $1; }
    | logical_or_expr OR logical_and_expr
        {
            $$ = make_binary_op_node('|', $1, $3, yylineno);  /* '|' represents OR */
        }
;

logical_and_expr:
    equality_expr       { $$ = $1; }
    | logical_and_expr AND equality_expr
        {
            $$ = make_binary_op_node('&', $1, $3, yylineno);  /* '&' represents AND */
        }
;

equality_expr:
    relational_expr     { $$ = $1; }
    | equality_expr EQ relational_expr
        {
            $$ = make_binary_op_node('e', $1, $3, yylineno);  /* 'e' represents == */
        }
    | equality_expr NE relational_expr
        {
            $$ = make_binary_op_node('n', $1, $3, yylineno);  /* 'n' represents != */
        }
;

relational_expr:
    additive_expr       { $$ = $1; }
    | relational_expr '<' additive_expr
        {
            $$ = make_binary_op_node('<', $1, $3, yylineno);
        }
    | relational_expr '>' additive_expr
        {
            $$ = make_binary_op_node('>', $1, $3, yylineno);
        }
    | relational_expr LE additive_expr
        {
            $$ = make_binary_op_node('l', $1, $3, yylineno);  /* 'l' represents <= */
        }
    | relational_expr GE additive_expr
        {
            $$ = make_binary_op_node('g', $1, $3, yylineno);  /* 'g' represents >= */
        }
;

additive_expr:
    multiplicative_expr { $$ = $1; }
    | additive_expr '+' multiplicative_expr
        {
            $$ = make_binary_op_node('+', $1, $3, yylineno);
        }
    | additive_expr '-' multiplicative_expr
        {
            $$ = make_binary_op_node('-', $1, $3, yylineno);
        }
;

multiplicative_expr:
    unary_expr          { $$ = $1; }
    | multiplicative_expr '*' unary_expr
        {
            $$ = make_binary_op_node('*', $1, $3, yylineno);
        }
    | multiplicative_expr '/' unary_expr
        {
            $$ = make_binary_op_node('/', $1, $3, yylineno);
        }
;

unary_expr:
    postfix_expr        { $$ = $1; }
    | '-' unary_expr
        {
            $$ = make_unary_op_node('-', $2, yylineno);
        }
    | '!' unary_expr
        {
            $$ = make_unary_op_node('!', $2, yylineno);
        }
;

postfix_expr:
    primary_expr        { $$ = $1; }
    | IDENTIFIER '[' expression ']'
        {
            /* Array access: arr[index] */
            ASTNode *id = make_identifier_node($1, yylineno);
            $$ = make_binary_op_node('[', id, $3, yylineno);
        }
    | IDENTIFIER '(' ')'
        {
            /* Function call with no arguments */
            $$ = make_func_call_node($1, NULL, 0, yylineno);
        }
    | IDENTIFIER '(' arg_list ')'
        {
            /* Function call with arguments */
            $$ = make_func_call_node($1, $3->children, $3->child_count, yylineno);
            free($3);  /* Free temporary container */
        }
;

arg_list:
    arg_list_items      { $$ = $1; }
;

arg_list_items:
    expression
        {
            /* First argument: create container */
            $$ = create_node(NODE_FUNC_CALL, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | arg_list_items ',' expression
        {
            /* Add argument to list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children,
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $3;
            $$->child_count++;
        }
;

primary_expr:
    IDENTIFIER
        {
            /* NOTE: We used to check if identifier is declared here with lookup()
             * and YYABORT on error. This is the "hybrid approach" - mixing semantic
             * checks into parsing.
             * 
             * PROBLEM: Parser stops on first error, can't collect all errors!
             * 
             * BETTER: Build AST without semantic checks, let semantic analyzer
             * walk the tree and report ALL errors at once.
             * 
             * The semantic analyzer will check undeclared identifiers later.
             */
            $$ = make_identifier_node($1, yylineno);
            $$->data_type = TYPE_UNKNOWN;  /* Will be determined in semantic analysis */
        }
    | NUMBER
        {
            $$ = make_int_node($1, yylineno);
        }
    | FLOAT_LITERAL
        {
            $$ = make_float_node($1, yylineno);
        }
    | '(' expression ')'
        {
            $$ = $2;  /* Parentheses don't create nodes, just group */
        }
;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax Error at line %d: %s\n", yylineno, s);
}
