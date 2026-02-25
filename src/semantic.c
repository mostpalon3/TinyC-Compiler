#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

void semantic_error(int line, const char *format, ...) {
    fprintf(stderr, "Error at line %d: ", line);
    
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    
    fprintf(stderr, "\n");
}

void semantic_warning(int line, const char *format, ...) {
    fprintf(stderr, "Warning at line %d: ", line);
    
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    
    fprintf(stderr, "\n");
}

int types_compatible(DataType type1, DataType type2) {
    if (type1 == type2) {
        return 1;
    }
    
    if (type1 == TYPE_VOID || type2 == TYPE_VOID) {
        return 0;
    }
    
    if ((type1 == TYPE_INT || type1 == TYPE_FLOAT) &&
        (type2 == TYPE_INT || type2 == TYPE_FLOAT)) {
        return 1;
    }
    
    return 0;
}

DataType get_binary_result_type(DataType left_type, DataType right_type, char op) {
    if (op == '<' || op == '>' || op == 'E' || op == 'N' || op == 'L' || op == 'G') {
        return TYPE_INT;
    }
    
    if (op == '&' || op == '|') {
        return TYPE_INT;
    }
    
    if (left_type == TYPE_FLOAT || right_type == TYPE_FLOAT) {
        return TYPE_FLOAT;
    }
    
    return TYPE_INT;
}

DataType check_identifier(ASTNode *node, SemanticContext *ctx) {
    char *name = node->data.string_value;
    
    Symbol *sym = lookup(name);
    
    if (!sym) {
        semantic_error(node->line_num, "Undeclared identifier '%s'", name);
        ctx->error_count++;
        return TYPE_UNKNOWN;
    }
    
    if (sym->symbol_type == SYM_VAR || sym->symbol_type == SYM_PARAM) {
        return sym->data_type;
    } else if (sym->symbol_type == SYM_FUNC) {
        return sym->data_type;
    }
    
    return TYPE_UNKNOWN;
}

void check_var_decl(ASTNode *node, SemanticContext *ctx) {

    char *name = node->data.string_value;
    DataType var_type = node->data_type;
    
    Symbol *existing = lookup_current_scope(name);
    
    if (existing) {
        semantic_error(node->line_num, 
            "Variable '%s' already declared in this scope at line %d",
            name, existing->line_num);
        ctx->error_count++;
        return;
    }
    
    if (!declare_var(name, var_type, node->line_num)) {
        semantic_error(node->line_num, "Failed to declare variable '%s'", name);
        ctx->error_count++;
        return;
    }
    
    if (node->child_count > 0 && node->children[0]) {
        DataType init_type = check_expr(node->children[0], ctx);
        
        if (!types_compatible(var_type, init_type)) {
            semantic_error(node->line_num,
                "Cannot initialize variable of type %s with value of type %s",
                datatype_to_string(var_type), datatype_to_string(init_type));
            ctx->error_count++;
        } else if (var_type != init_type) {
            semantic_warning(node->line_num,
                "Implicit conversion from %s to %s in initialization",
                datatype_to_string(init_type), datatype_to_string(var_type));
            ctx->warning_count++;
        }
    }
}

DataType check_binary_op(ASTNode *node, SemanticContext *ctx) {
    DataType left_type = check_expr(node->children[0], ctx);
    DataType right_type = check_expr(node->children[1], ctx);
    char op = node->data.op;
    
    if (!types_compatible(left_type, right_type)) {
        semantic_error(node->line_num,
            "Type mismatch in binary operation: %s %c %s",
            datatype_to_string(left_type), op, datatype_to_string(right_type));
        ctx->error_count++;
        return TYPE_UNKNOWN;
    }
    
    DataType result_type = get_binary_result_type(left_type, right_type, op);
    
    if (left_type != right_type) {
        semantic_warning(node->line_num,
            "Implicit conversion in binary operation '%c' between %s and %s",
            op, datatype_to_string(left_type), datatype_to_string(right_type));
        ctx->warning_count++;
    }
    
    return result_type;
}

DataType check_func_call(ASTNode *node, SemanticContext *ctx) {
    char *func_name = node->data.string_value;
    int arg_count = node->child_count;
    
    Symbol *func_sym = lookup(func_name);
    
    if (!func_sym) {
        semantic_error(node->line_num, "Undeclared function '%s'", func_name);
        ctx->error_count++;
        return TYPE_UNKNOWN;
    }
    
    if (func_sym->symbol_type != SYM_FUNC) {
        semantic_error(node->line_num, "'%s' is not a function", func_name);
        ctx->error_count++;
        return TYPE_UNKNOWN;
    }
    
    if (arg_count != func_sym->param_count) {
        semantic_error(node->line_num,
            "Function '%s' expects %d arguments but got %d",
            func_name, func_sym->param_count, arg_count);
        ctx->error_count++;
        return func_sym->data_type;
    }
    
    for (int i = 0; i < arg_count; i++) {
        DataType arg_type = check_expr(node->children[i], ctx);
        DataType param_type = func_sym->param_types[i];
        
        if (!types_compatible(arg_type, param_type)) {
            semantic_error(node->line_num,
                "Argument %d type mismatch in call to '%s': expected %s, got %s",
                i + 1, func_name, 
                datatype_to_string(param_type), datatype_to_string(arg_type));
            ctx->error_count++;
        } else if (arg_type != param_type) {
            semantic_warning(node->line_num,
                "Argument %d implicit conversion in call to '%s': from %s to %s",
                i + 1, func_name,
                datatype_to_string(arg_type), datatype_to_string(param_type));
            ctx->warning_count++;
        }
    }
    
    return func_sym->data_type;
}

void check_return_stmt(ASTNode *node, SemanticContext *ctx) {
    int has_value = (node->child_count > 0 && node->children[0] != NULL);
    DataType expected_type = ctx->current_func_return_type;
    
    if (expected_type == TYPE_VOID && has_value) {
        semantic_error(node->line_num,
            "Cannot return value from void function '%s'",
            ctx->current_func_name);
        ctx->error_count++;
        return;
    }
    
    if (expected_type != TYPE_VOID && !has_value) {
        semantic_error(node->line_num,
            "Must return a value from non-void function '%s'",
            ctx->current_func_name);
        ctx->error_count++;
        return;
    }
    
    if (has_value) {
        DataType return_type = check_expr(node->children[0], ctx);
        
        if (!types_compatible(expected_type, return_type)) {
            semantic_error(node->line_num,
                "Return type mismatch in function '%s': expected %s, got %s",
                ctx->current_func_name,
                datatype_to_string(expected_type), datatype_to_string(return_type));
            ctx->error_count++;
        } else if (expected_type != return_type) {
            semantic_warning(node->line_num,
                "Returning %s from function '%s' that returns %s",
                datatype_to_string(return_type),
                ctx->current_func_name,
                datatype_to_string(expected_type));
            ctx->warning_count++;
        }
    }
}

void check_array_access(ASTNode *array_name, ASTNode *index, SemanticContext *ctx) {
    Symbol *array_sym = lookup(array_name->data.string_value);
    
    if (!array_sym) {
        semantic_error(array_name->line_num,
            "Undeclared identifier '%s'", array_name->data.string_value);
        ctx->error_count++;
        return;
    }
    
    if (!array_sym->is_array) {
        semantic_error(array_name->line_num,
            "'%s' is not an array", array_name->data.string_value);
        ctx->error_count++;
        return;
    }
    
    DataType index_type = check_expr(index, ctx);
    
    if (index_type != TYPE_INT) {
        semantic_error(index->line_num,
            "Array index must be of type int, got %s",
            datatype_to_string(index_type));
        ctx->error_count++;
    }
}

DataType check_expr(ASTNode *node, SemanticContext *ctx) {
    if (!node) {
        return TYPE_UNKNOWN;
    }
    
    switch (node->type) {
        case NODE_INT_LITERAL:
            return TYPE_INT;
            
        case NODE_FLOAT_LITERAL:
            return TYPE_FLOAT;
            
        case NODE_IDENTIFIER:
            return check_identifier(node, ctx);
            
        case NODE_BINARY_OP:
            return check_binary_op(node, ctx);
            
        case NODE_UNARY_OP: {
            DataType operand_type = check_expr(node->children[0], ctx);
            
            if (operand_type != TYPE_INT && operand_type != TYPE_FLOAT) {
                semantic_error(node->line_num,
                    "Unary operator '%c' requires numeric type, got %s",
                    node->data.op, datatype_to_string(operand_type));
                ctx->error_count++;
                return TYPE_UNKNOWN;
            }
            
            return operand_type;
        }
            
        case NODE_ASSIGN: {
            if (node->children[0]->type != NODE_IDENTIFIER) {
                semantic_error(node->line_num, "Left side of assignment must be a variable");
                ctx->error_count++;
                return TYPE_UNKNOWN;
            }
            
            DataType lhs_type = check_expr(node->children[0], ctx);
            DataType rhs_type = check_expr(node->children[1], ctx);
            
            if (!types_compatible(lhs_type, rhs_type)) {
                semantic_error(node->line_num,
                    "Type mismatch in assignment: cannot assign %s to %s",
                    datatype_to_string(rhs_type), datatype_to_string(lhs_type));
                ctx->error_count++;
            } else if (lhs_type != rhs_type) {
                semantic_warning(node->line_num,
                    "Implicit conversion in assignment from %s to %s",
                    datatype_to_string(rhs_type), datatype_to_string(lhs_type));
                ctx->warning_count++;
            }
            
            return lhs_type;
        }
            
        case NODE_FUNC_CALL:
            return check_func_call(node, ctx);
            
        default:
            return TYPE_UNKNOWN;
    }
}

void check_stmt(ASTNode *node, SemanticContext *ctx) {
    if (!node) {
        return;
    }
    
    switch (node->type) {
        case NODE_COMPOUND_STMT:
            for (int i = 0; i < node->child_count; i++) {
                ASTNode *child = node->children[i];
                if (child->type == NODE_VAR_DECL || child->type == NODE_FUNC_DECL) {
                    check_decl(child, ctx);
                } else {
                    check_stmt(child, ctx);
                }
            }
            break;
            
        case NODE_IF_STMT:
            check_expr(node->children[0], ctx);
            check_stmt(node->children[1], ctx);
            break;
            
        case NODE_IF_ELSE_STMT:
            check_expr(node->children[0], ctx);
            check_stmt(node->children[1], ctx);
            check_stmt(node->children[2], ctx);
            break;
            
        case NODE_WHILE_STMT:
            check_expr(node->children[0], ctx);
            check_stmt(node->children[1], ctx);
            break;
            
        case NODE_FOR_STMT:
            if (node->children[0]) check_expr(node->children[0], ctx);
            if (node->children[1]) check_expr(node->children[1], ctx);
            if (node->children[2]) check_expr(node->children[2], ctx);
            check_stmt(node->children[3], ctx);
            break;
            
        case NODE_RETURN_STMT:
            check_return_stmt(node, ctx);
            break;
            
        case NODE_EXPR_STMT:
            check_expr(node->children[0], ctx);
            break;
            
        default:
            break;
    }
}

void check_decl(ASTNode *node, SemanticContext *ctx) {
    if (!node) {
        return;
    }
    
    switch (node->type) {
        case NODE_VAR_DECL:
            check_var_decl(node, ctx);
            break;
            
        case NODE_FUNC_DECL: {
            char *func_name = node->data.string_value;
            DataType return_type = node->data_type;
            
            Symbol *existing = lookup_current_scope(func_name);
            if (existing) {
                semantic_error(node->line_num,
                    "Function '%s' already declared at line %d",
                    func_name, existing->line_num);
                ctx->error_count++;
                return;
            }
            
            int param_count = 0;
            DataType *param_types = NULL;
            
            param_count = node->child_count - 1;
            if (param_count > 0) {
                param_types = (DataType*)malloc(sizeof(DataType) * param_count);
                for (int i = 0; i < param_count; i++) {
                    param_types[i] = node->children[i]->data_type;
                }
            }
            
            if (!declare_func(func_name, return_type, param_types, param_count, node->line_num)) {
                semantic_error(node->line_num, "Failed to declare function '%s'", func_name);
                ctx->error_count++;
                free(param_types);
                return;
            }
            
            free(param_types);
            
            DataType prev_return_type = ctx->current_func_return_type;
            char *prev_func_name = ctx->current_func_name;
            
            ctx->current_func_return_type = return_type;
            ctx->current_func_name = func_name;
            
            scope_push();
            
            for (int i = 0; i < param_count; i++) {
                ASTNode *param = node->children[i];
                declare_param(param->data.string_value, param->data_type, param->line_num);
            }
            
            int body_index = node->child_count - 1;
            check_stmt(node->children[body_index], ctx);
            
            scope_pop();
            
            ctx->current_func_return_type = prev_return_type;
            ctx->current_func_name = prev_func_name;
            break;
        }
            
        default:
            break;
    }
}

void check_program(ASTNode *node, SemanticContext *ctx) {
    if (!node || node->type != NODE_PROGRAM) {
        return;
    }
    
    for (int i = 0; i < node->child_count; i++) {
        check_decl(node->children[i], ctx);
    }
}

int analyze_semantic(ASTNode *root) {
    if (!root) {
        fprintf(stderr, "Error: NULL AST root in semantic analysis\n");
        return -1;
    }
    
    scope_push();
    
    SemanticContext ctx = {
        .error_count = 0,
        .warning_count = 0,
        .current_func_return_type = TYPE_VOID,
        .current_func_name = NULL
    };
    
    printf("\n=== Starting Semantic Analysis ===\n");
    
    check_program(root, &ctx);
    
    printf("\nSemantic Analysis Complete:\n");
    printf("  Errors: %d\n", ctx.error_count);
    printf("  Warnings: %d\n", ctx.warning_count);
    
    if (ctx.error_count > 0) {
        printf("\n❌ Semantic analysis failed with %d error(s)\n", ctx.error_count);
        return -1;
    }
    
    if (ctx.warning_count > 0) {
        printf("\n⚠️  Semantic analysis passed with %d warning(s)\n", ctx.warning_count);
    } else {
        printf("\n✅ Semantic analysis passed with no errors or warnings\n");
    }
    
    return 0;
}