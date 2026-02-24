/* 
 * ============================================================================
 * THREE-ADDRESS CODE (TAC) GENERATOR - HEADER
 * ============================================================================
 * 
 * This module generates platform-independent intermediate representation (IR)
 * from the validated Abstract Syntax Tree (AST).
 * 
 * WHAT IS THREE-ADDRESS CODE?
 * ---------------------------
 * TAC is a linear sequence of instructions where each instruction has at most
 * 3 addresses (operands). It's called "three-address" because instructions 
 * typically have the form:
 * 
 *     result = arg1 op arg2
 * 
 * Example:
 *     x = a + b * c
 * 
 * Becomes:
 *     t1 = b * c
 *     t2 = a + t1
 *     x = t2
 * 
 * WHY USE INTERMEDIATE REPRESENTATION?
 * ------------------------------------
 * 1. Platform Independence: TAC is not tied to any specific CPU architecture
 * 2. Optimization: Easy to analyze and transform (constant folding, dead code, etc.)
 * 3. Retargeting: Same IR can target x86, ARM, RISC-V, etc.
 * 4. Multiple Frontends: Different source languages can generate same IR
 * 
 * ============================================================================
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/* ============================================================================
 * TAC OPERATION TYPES
 * ============================================================================
 */
typedef enum {
    /* Arithmetic */
    TAC_ADD, TAC_SUB, TAC_MUL, TAC_DIV, TAC_NEG,
    
    /* Relational */
    TAC_EQ, TAC_NE, TAC_LT, TAC_LE, TAC_GT, TAC_GE,
    
    /* Logical */
    TAC_AND, TAC_OR, TAC_NOT,
    
    /* Assignment */
    TAC_ASSIGN,
    
    /* Control Flow */
    TAC_LABEL, TAC_GOTO, TAC_IF_GOTO, TAC_IF_FALSE_GOTO,
    
    /* Function Call */
    TAC_PARAM, TAC_CALL, TAC_RETURN,
    
    /* Function Declaration */
    TAC_FUNC_START, TAC_FUNC_END
} TACOp;

/* ============================================================================
 * TAC INSTRUCTION
 * ============================================================================
 */
typedef struct TACInstruction {
    TACOp op;                  /* Operation type */
    char *arg1;                /* First operand */
    char *arg2;                /* Second operand */
    char *result;              /* Destination */
    struct TACInstruction *next;  /* Linked list */
} TACInstruction;

/* ============================================================================
 * TAC CODE STRUCTURE
 * ============================================================================
 */
typedef struct {
    TACInstruction *head;      /* First instruction */
    TACInstruction *tail;      /* Last instruction */
    int temp_count;            /* Counter for t1, t2, t3... */
    int label_count;           /* Counter for L1, L2, L3... */
} TACCode;

/* ============================================================================
 * FUNCTION DECLARATIONS
 * ============================================================================
 */

/* Initialization */
TACCode* tac_init(void);
void tac_free(TACCode *code);

/* Temp and Label Generation */
char* new_temp(TACCode *code);
char* new_label(TACCode *code);

/* Instruction Emission */
void emit(TACCode *code, TACOp op, char *arg1, char *arg2, char *result);

/* Code Generation */
char* gen_expr(TACCode *code, ASTNode *node);
void gen_stmt(TACCode *code, ASTNode *node);
void gen_decl(TACCode *code, ASTNode *node);
void gen_program(TACCode *code, ASTNode *root);

/* Output */
void print_tac(TACCode *code);
const char* tac_op_to_string(TACOp op);

#endif /* CODEGEN_H */
