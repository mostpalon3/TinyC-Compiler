#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"

typedef struct {
    int error_count;
    int warning_count;
    DataType current_func_return_type;
    char *current_func_name;
} SemanticContext;

int analyze_semantic(ASTNode *root);

void check_program(ASTNode *node, SemanticContext *ctx);

void check_decl(ASTNode *node, SemanticContext *ctx);

void check_stmt(ASTNode *node, SemanticContext *ctx);

DataType check_expr(ASTNode *node, SemanticContext *ctx);

DataType check_binary_op(ASTNode *node, SemanticContext *ctx);

DataType check_func_call(ASTNode *node, SemanticContext *ctx);

void check_return_stmt(ASTNode *node, SemanticContext *ctx);

void semantic_error(int line, const char *format, ...);

void semantic_warning(int line, const char *format, ...);

int types_compatible(DataType type1, DataType type2);

DataType get_binary_result_type(DataType left_type, DataType right_type, char op);

#endif
