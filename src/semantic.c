/*
 * ============================================================================
 * SEMANTIC ANALYZER - Implementation
 * ============================================================================
 * 
 * This file implements semantic checks by walking the AST tree.
 * Each check function is documented with:
 * 1. Which AST node triggers it
 * 2. What the check does
 * 3. Example TinyC code that would trigger error
 * 4. The exact error message format
 * 
 * ============================================================================
 */

#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* 
 * ============================================================================
 * ERROR REPORTING FUNCTIONS
 * ============================================================================
 */

/*
 * semantic_error - Report a semantic error
 * 
 * Prints error in standard format: "Error at line X: <message>"
 * This format matches what compiler users expect (matches GCC, Clang style)
 */
void semantic_error(int line, const char *format, ...) {
    fprintf(stderr, "Error at line %d: ", line);
    
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    
    fprintf(stderr, "\n");
}

/*
 * semantic_warning - Report a semantic warning
 * 
 * Prints warning in standard format: "Warning at line X: <message>"
 * Warnings don't stop compilation but inform user of potential issues
 */
void semantic_warning(int line, const char *format, ...) {
    fprintf(stderr, "Warning at line %d: ", line);
    
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    
    fprintf(stderr, "\n");
}

/* 
 * ============================================================================
 * TYPE UTILITIES
 * ============================================================================
 */

/*
 * types_compatible - Check if two types can be used together
 * 
 * RULES:
 * - Same types are compatible: int with int, float with float
 * - int and float are compatible (with warning for implicit conversion)
 * - void is not compatible with anything (can't use void value)
 * 
 * Returns: 1 if compatible, 0 if not
 */
int types_compatible(DataType type1, DataType type2) {
    /* Same types are always compatible */
    if (type1 == type2) {
        return 1;
    }
    
    /* void is never compatible with other types */
    if (type1 == TYPE_VOID || type2 == TYPE_VOID) {
        return 0;
    }
    
    /* int and float are compatible (will warn about conversion) */
    if ((type1 == TYPE_INT || type1 == TYPE_FLOAT) &&
        (type2 == TYPE_INT || type2 == TYPE_FLOAT)) {
        return 1;
    }
    
    return 0;
}

/*
 * get_binary_result_type - Determine result type of binary operation
 * 
 * TYPE PROMOTION RULES (like C language):
 * - float + float = float
 * - int + int = int
 * - float + int = float (int promoted to float)
 * - int + float = float (int promoted to float)
 * 
 * COMPARISON OPERATORS (==, !=, <, >, <=, >=):
 * - Always return int (0 for false, 1 for true in C)
 * 
 * LOGICAL OPERATORS (&&, ||):
 * - Always return int (boolean result)
 * 
 * Returns: Result type of operation
 */
DataType get_binary_result_type(DataType left_type, DataType right_type, char op) {
    /* Comparison operators return int (boolean) */
    if (op == '<' || op == '>' || op == 'E' || op == 'N' || op == 'L' || op == 'G') {
        /* E = ==, N = !=, L = <=, G = >= (single char encoding) */
        return TYPE_INT;
    }
    
    /* Logical operators return int (boolean) */
    if (op == '&' || op == '|') {  /* && = '&', || = '|' in simplified encoding */
        return TYPE_INT;
    }
    
    /* Arithmetic: if either operand is float, result is float */
    if (left_type == TYPE_FLOAT || right_type == TYPE_FLOAT) {
        return TYPE_FLOAT;
    }
    
    /* Both are int, result is int */
    return TYPE_INT;
}

/* 
 * ============================================================================
 * CHECK 1: UNDECLARED VARIABLE USAGE
 * ============================================================================
 * 
 * TRIGGERED BY: NODE_IDENTIFIER (variable reference like "x" or "count")
 * 
 * WHAT IT CHECKS: Is this variable declared before use?
 * 
 * EXAMPLE CODE THAT TRIGGERS ERROR:
 *   int main() {
 *       x = 5;  // ❌ x never declared
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   "Error at line 2: Undeclared identifier 'x'"
 * 
 * HOW IT WORKS:
 * - When we see identifier node, look it up in symbol table
 * - Symbol table has all declared variables/functions
 * - If lookup returns NULL, variable was never declared
 * 
 * NOTE: This check is actually done in parser currently (parser.y),
 *       but we include it here for completeness and to make semantic
 *       analyzer self-contained. In future, remove from parser!
 * ============================================================================
 */
DataType check_identifier(ASTNode *node, SemanticContext *ctx) {
    char *name = node->data.string_value;
    
    /* Look up identifier in symbol table */
    Symbol *sym = lookup(name);
    
    if (!sym) {
        /* Variable/function was never declared */
        semantic_error(node->line_num, "Undeclared identifier '%s'", name);
        ctx->error_count++;
        return TYPE_UNKNOWN;
    }
    
    /* Found! Return its type */
    if (sym->symbol_type == SYM_VAR || sym->symbol_type == SYM_PARAM) {
        return sym->data_type;
    } else if (sym->symbol_type == SYM_FUNC) {
        return sym->data_type;  /* Function return type */
    }
    
    return TYPE_UNKNOWN;
}

/* 
 * ============================================================================
 * CHECK 2: REDECLARATION IN SAME SCOPE
 * ============================================================================
 * 
 * TRIGGERED BY: NODE_VAR_DECL (variable declaration like "int x;")
 * 
 * WHAT IT CHECKS: Is this variable already declared in current scope?
 * 
 * EXAMPLE CODE THAT TRIGGERS ERROR:
 *   int main() {
 *       int x = 5;
 *       int x = 10;  // ❌ x already declared in this scope
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   "Error at line 3: Variable 'x' already declared in this scope"
 * 
 * VALID CASE (different scopes - shadowing is OK):
 *   int x = 5;  // Global x
 *   int main() {
 *       int x = 10;  // ✓ Local x shadows global x (allowed)
 *       return 0;
 *   }
 * 
 * HOW IT WORKS:
 * - Use lookup_current_scope() not lookup()
 * - lookup() searches parent scopes (global, outer functions)
 * - lookup_current_scope() only checks current scope
 * - If found in current scope, it's a redeclaration error
 * 
 * NOTE: Also done in parser currently, but we include here for
 *       completeness. Redeclaration check during parsing is good
 *       because it catches error early before building symbol table.
 * ============================================================================
 */
void check_var_decl(ASTNode *node, SemanticContext *ctx) {

    char *name = node->data.string_value;
    DataType var_type = node->data_type;
    
    /* Check if already declared in CURRENT scope */
    Symbol *existing = lookup_current_scope(name);
    
    if (existing) {
        semantic_error(node->line_num, 
            "Variable '%s' already declared in this scope at line %d",
            name, existing->line_num);
        ctx->error_count++;
        return;
    }
    
    /* Add to symbol table - this builds the table as we walk AST! */
    if (!declare_var(name, var_type, node->line_num)) {
        /* Declaration failed (shouldn't happen if lookup_current_scope passed) */
        semantic_error(node->line_num, "Failed to declare variable '%s'", name);
        ctx->error_count++;
        return;
    }
    
    /* Check initializer if present */
    if (node->child_count > 0 && node->children[0]) {
        DataType init_type = check_expr(node->children[0], ctx);
        
        /* Check type compatibility */
        if (!types_compatible(var_type, init_type)) {
            semantic_error(node->line_num,
                "Cannot initialize variable of type %s with value of type %s",
                datatype_to_string(var_type), datatype_to_string(init_type));
            ctx->error_count++;
        } else if (var_type != init_type) {
            /* Compatible but different types - warn about implicit conversion */
            semantic_warning(node->line_num,
                "Implicit conversion from %s to %s in initialization",
                datatype_to_string(init_type), datatype_to_string(var_type));
            ctx->warning_count++;
        }
    }
}

/* 
 * ============================================================================
 * CHECK 3: TYPE MISMATCH IN BINARY OPERATIONS
 * ============================================================================
 * 
 * TRIGGERED BY: NODE_BINARY_OP (operations like +, -, *, /, <, >, ==, etc.)
 * 
 * WHAT IT CHECKS: Are operand types compatible? Warn about conversions.
 * 
 * EXAMPLE CODE THAT TRIGGERS WARNING:
 *   int main() {
 *       int x = 5 + 3.14;  // ⚠️ float promoted to int (data loss!)
 *       return 0;
 *   }
 * 
 * WARNING MESSAGE:
 *   "Warning at line 2: Implicit conversion from float to int in binary operation"
 * 
 * VALID CASES:
 *   int x = 5 + 3;        // ✓ int + int = int
 *   float y = 5.0 + 3.14; // ✓ float + float = float
 *   float z = 5 + 3.14;   // ✓ int + float = float (promotion OK)
 * 
 * HOW IT WORKS:
 * 1. Recursively check left and right operands (get their types)
 * 2. Check if types are compatible
 * 3. Determine result type using get_binary_result_type()
 * 4. Warn if implicit conversion happens (int ↔ float)
 * 
 * TYPE PROMOTION RULES (like C):
 * - int + int = int
 * - float + float = float
 * - int + float = float (int promoted to float)
 * - Comparison operators always return int (boolean)
 * ============================================================================
 */
DataType check_binary_op(ASTNode *node, SemanticContext *ctx) {
    /* Recursively check left and right operands */
    DataType left_type = check_expr(node->children[0], ctx);
    DataType right_type = check_expr(node->children[1], ctx);
    char op = node->data.op;
    
    /* Check if types are compatible */
    if (!types_compatible(left_type, right_type)) {
        semantic_error(node->line_num,
            "Type mismatch in binary operation: %s %c %s",
            datatype_to_string(left_type), op, datatype_to_string(right_type));
        ctx->error_count++;
        return TYPE_UNKNOWN;
    }
    
    /* Types are compatible - determine result type */
    DataType result_type = get_binary_result_type(left_type, right_type, op);
    
    /* Warn about implicit conversions */
    if (left_type != right_type) {
        semantic_warning(node->line_num,
            "Implicit conversion in binary operation '%c' between %s and %s",
            op, datatype_to_string(left_type), datatype_to_string(right_type));
        ctx->warning_count++;
    }
    
    return result_type;
}

/* 
 * ============================================================================
 * CHECK 4: FUNCTION CALL ARGUMENT COUNT MISMATCH
 * ============================================================================
 * 
 * TRIGGERED BY: NODE_FUNC_CALL (function call like "add(5, 3)")
 * 
 * WHAT IT CHECKS: 
 * - Does function exist?
 * - Is correct number of arguments provided?
 * - Do argument types match parameter types?
 * 
 * EXAMPLE CODE THAT TRIGGERS ERROR:
 *   int add(int a, int b) {
 *       return a + b;
 *   }
 *   
 *   int main() {
 *       int x = add(5);  // ❌ add expects 2 arguments, got 1
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   "Error at line 6: Function 'add' expects 2 arguments but got 1"
 * 
 * TYPE MISMATCH EXAMPLE:
 *   int foo(int x) { return x; }
 *   int main() {
 *       foo(3.14);  // ⚠️ Passing float to int parameter
 *   }
 * 
 * WARNING MESSAGE:
 *   "Warning at line 3: Argument 1 type mismatch: expected int, got float"
 * 
 * HOW IT WORKS:
 * 1. Look up function in symbol table
 * 2. Check if it exists
 * 3. Compare arg count with param_count from symbol table
 * 4. Check each argument type against parameter type
 * 5. Warn if types differ but are compatible
 * ============================================================================
 */
DataType check_func_call(ASTNode *node, SemanticContext *ctx) {
    char *func_name = node->data.string_value;
    int arg_count = node->child_count;
    
    /* Look up function in symbol table */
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
    
    /* Check argument count */
    if (arg_count != func_sym->param_count) {
        semantic_error(node->line_num,
            "Function '%s' expects %d arguments but got %d",
            func_name, func_sym->param_count, arg_count);
        ctx->error_count++;
        return func_sym->data_type;  /* Return function's return type anyway */
    }
    
    /* Check each argument type */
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
    
    return func_sym->data_type;  /* Return function's return type */
}

/* 
 * ============================================================================
 * CHECK 5: RETURN TYPE MISMATCH
 * ============================================================================
 * 
 * TRIGGERED BY: NODE_RETURN_STMT (return statement like "return x;")
 * 
 * WHAT IT CHECKS: Does return value type match function's return type?
 * 
 * EXAMPLE CODE THAT TRIGGERS WARNING:
 *   int foo() {
 *       return 3.14;  // ⚠️ Returning float from int function
 *   }
 * 
 * WARNING MESSAGE:
 *   "Warning at line 2: Returning float from function that returns int"
 * 
 * ERROR CASES:
 *   void bar() {
 *       return 5;  // ❌ Can't return value from void function
 *   }
 *   
 *   int baz() {
 *       return;  // ❌ Must return value from int function
 *   }
 * 
 * ERROR MESSAGES:
 *   "Error at line 2: Cannot return value from void function"
 *   "Error at line 2: Must return a value from non-void function"
 * 
 * HOW IT WORKS:
 * - SemanticContext tracks current function's return type
 * - When entering function, set ctx->current_func_return_type
 * - When we see return, check value type against expected type
 * ============================================================================
 */
void check_return_stmt(ASTNode *node, SemanticContext *ctx) {
    int has_value = (node->child_count > 0 && node->children[0] != NULL);
    DataType expected_type = ctx->current_func_return_type;
    
    /* Case 1: void function returning a value */
    if (expected_type == TYPE_VOID && has_value) {
        semantic_error(node->line_num,
            "Cannot return value from void function '%s'",
            ctx->current_func_name);
        ctx->error_count++;
        return;
    }
    
    /* Case 2: non-void function returning nothing */
    if (expected_type != TYPE_VOID && !has_value) {
        semantic_error(node->line_num,
            "Must return a value from non-void function '%s'",
            ctx->current_func_name);
        ctx->error_count++;
        return;
    }
    
    /* Case 3: Check return value type */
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

/* 
 * ============================================================================
 * CHECK 6: ARRAY INDEX MUST BE INTEGER
 * ============================================================================
 * 
 * TRIGGERED BY: Array access pattern (detected in assignment/expression)
 * 
 * WHAT IT CHECKS: Array indices must be integers (not float, not void)
 * 
 * EXAMPLE CODE THAT TRIGGERS ERROR:
 *   int main() {
 *       int arr[10];
 *       arr[3.5] = 1;  // ❌ Array index must be int
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   "Error at line 3: Array index must be of type int, got float"
 * 
 * NOTE: In our simplified TinyC, array access might be represented as:
 *       - IDENTIFIER node for array name
 *       - Index expression needs checking
 * 
 * For full implementation, you'd add NODE_ARRAY_ACCESS to ast.h and
 * handle it here. For now, this is a placeholder showing the concept.
 * ============================================================================
 */
void check_array_access(ASTNode *array_name, ASTNode *index, SemanticContext *ctx) {
    /* Check that array exists and is actually an array */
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
    
    /* Check index type */
    DataType index_type = check_expr(index, ctx);
    
    if (index_type != TYPE_INT) {
        semantic_error(index->line_num,
            "Array index must be of type int, got %s",
            datatype_to_string(index_type));
        ctx->error_count++;
    }
}

/* 
 * ============================================================================
 * EXPRESSION CHECKER - Dispatches to specific checkers
 * ============================================================================
 */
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
            /* Check operand */
            DataType operand_type = check_expr(node->children[0], ctx);
            
            /* Unary operators work on int/float */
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
            /* Check left side (must be identifier) */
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

/* 
 * ============================================================================
 * STATEMENT CHECKER - Handles all statement types
 * ============================================================================
 */
void check_stmt(ASTNode *node, SemanticContext *ctx) {
    if (!node) {
        return;
    }
    
    switch (node->type) {
        case NODE_COMPOUND_STMT:
            /* Push scope for block (unless we're in function body - already pushed) */
            /* For now, always push - function body is also a compound_stmt */
            /* Check all statements in block */
            for (int i = 0; i < node->child_count; i++) {
                ASTNode *child = node->children[i];
                /* Handle both statements and declarations */
                if (child->type == NODE_VAR_DECL || child->type == NODE_FUNC_DECL) {
                    check_decl(child, ctx);
                } else {
                    check_stmt(child, ctx);
                }
            }
            break;
            
        case NODE_IF_STMT:
            /* Check condition */
            check_expr(node->children[0], ctx);
            /* Check then branch */
            check_stmt(node->children[1], ctx);
            break;
            
        case NODE_IF_ELSE_STMT:
            /* Check condition */
            check_expr(node->children[0], ctx);
            /* Check then branch */
            check_stmt(node->children[1], ctx);
            /* Check else branch */
            check_stmt(node->children[2], ctx);
            break;
            
        case NODE_WHILE_STMT:
            /* Check condition */
            check_expr(node->children[0], ctx);
            /* Check body */
            check_stmt(node->children[1], ctx);
            break;
            
        case NODE_FOR_STMT:
            /* Check init */
            if (node->children[0]) check_expr(node->children[0], ctx);
            /* Check condition */
            if (node->children[1]) check_expr(node->children[1], ctx);
            /* Check update */
            if (node->children[2]) check_expr(node->children[2], ctx);
            /* Check body */
            check_stmt(node->children[3], ctx);
            break;
            
        case NODE_RETURN_STMT:
            check_return_stmt(node, ctx);
            break;
            
        case NODE_EXPR_STMT:
            /* Expression as statement */
            check_expr(node->children[0], ctx);
            break;
            
        default:
            break;
    }
}

/* 
 * ============================================================================
 * DECLARATION CHECKER
 * ============================================================================
 */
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
            
            /* Check if function already declared */
            Symbol *existing = lookup_current_scope(func_name);
            if (existing) {
                semantic_error(node->line_num,
                    "Function '%s' already declared at line %d",
                    func_name, existing->line_num);
                ctx->error_count++;
                return;
            }
            
            /* Extract parameter types and declare function */
            int param_count = 0;
            DataType *param_types = NULL;
            
            /* Count parameters (children except last which is body) */
            param_count = node->child_count - 1;
            if (param_count > 0) {
                param_types = (DataType*)malloc(sizeof(DataType) * param_count);
                for (int i = 0; i < param_count; i++) {
                    param_types[i] = node->children[i]->data_type;
                }
            }
            
            /* Declare function in global scope */
            if (!declare_func(func_name, return_type, param_types, param_count, node->line_num)) {
                semantic_error(node->line_num, "Failed to declare function '%s'", func_name);
                ctx->error_count++;
                free(param_types);
                return;
            }
            
            free(param_types);
            
            /* Set current function context */
            DataType prev_return_type = ctx->current_func_return_type;
            char *prev_func_name = ctx->current_func_name;
            
            ctx->current_func_return_type = return_type;
            ctx->current_func_name = func_name;
            
            /* Push function scope */
            scope_push();
            
            /* Declare parameters in function scope */
            for (int i = 0; i < param_count; i++) {
                ASTNode *param = node->children[i];
                declare_param(param->data.string_value, param->data_type, param->line_num);
            }
            
            /* Check function body (last child) */
            int body_index = node->child_count - 1;
            check_stmt(node->children[body_index], ctx);
            
            /* Pop function scope */
            scope_pop();
            
            /* Restore previous context */
            ctx->current_func_return_type = prev_return_type;
            ctx->current_func_name = prev_func_name;
            break;
        }
            
        default:
            break;
    }
}

/* 
 * ============================================================================
 * PROGRAM CHECKER
 * ============================================================================
 */
void check_program(ASTNode *node, SemanticContext *ctx) {
    if (!node || node->type != NODE_PROGRAM) {
        return;
    }
    
    /* Check all declarations (variables and functions) */
    for (int i = 0; i < node->child_count; i++) {
        check_decl(node->children[i], ctx);
    }
}

/* 
 * ============================================================================
 * MAIN ENTRY POINT
 * ============================================================================
 */
int analyze_semantic(ASTNode *root) {
    if (!root) {
        fprintf(stderr, "Error: NULL AST root in semantic analysis\n");
        return -1;
    }
    
    /* Push global scope - semantic analyzer builds its own symbol table */
    scope_push();
    
    /* Initialize context */
    SemanticContext ctx = {
        .error_count = 0,
        .warning_count = 0,
        .current_func_return_type = TYPE_VOID,
        .current_func_name = NULL
    };
    
    printf("\n=== Starting Semantic Analysis ===\n");
    
    /* Walk the AST and perform checks */
    check_program(root, &ctx);
    
    /* Report results */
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
