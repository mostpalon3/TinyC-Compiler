#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

typedef enum {
    TAC_ADD, TAC_SUB, TAC_MUL, TAC_DIV, TAC_NEG,
    TAC_EQ, TAC_NE, TAC_LT, TAC_LE, TAC_GT, TAC_GE,
    TAC_AND, TAC_OR, TAC_NOT,
    TAC_ASSIGN,
    TAC_LABEL, TAC_GOTO, TAC_IF_GOTO, TAC_IF_FALSE_GOTO,
    TAC_PARAM, TAC_CALL, TAC_RETURN,
    TAC_FUNC_START, TAC_FUNC_END
} TACOp;

typedef struct TACInstruction {
    TACOp op;
    char *arg1;
    char *arg2;
    char *result;
    struct TACInstruction *next;
} TACInstruction;

typedef struct {
    TACInstruction *head;
    TACInstruction *tail;
    int temp_count;
    int label_count;
} TACCode;

TACCode* tac_init(void);
void tac_free(TACCode *code);

char* new_temp(TACCode *code);
char* new_label(TACCode *code);

void emit(TACCode *code, TACOp op, char *arg1, char *arg2, char *result);

char* gen_expr(TACCode *code, ASTNode *node);
void gen_stmt(TACCode *code, ASTNode *node);
void gen_decl(TACCode *code, ASTNode *node);
void gen_program(TACCode *code, ASTNode *root);

void print_tac(TACCode *code);
const char* tac_op_to_string(TACOp op);

/*
 * generate_c_code — translate TAC into a compilable C source file.
 *
 *   code    : the TAC produced by gen_program()
 *   root    : the AST root — needed to look up function signatures
 *   outfile : path to write the .c file, e.g. "./output.c"
 *
 * Returns 0 on success, 1 on error.
 *
 * The generated file wraps the user's main() as _tinyc_main() and
 * provides a real main() that prints the return value:
 *   int main(void) { int r = _tinyc_main(); printf("%d\n", r); return r; }
 */
int generate_c_code(TACCode *code, ASTNode *root, const char *outfile);

#endif
