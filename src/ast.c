/*
 * ============================================================================
 * ABSTRACT SYNTAX TREE (AST) - Implementation
 * ============================================================================
 * 
 * This file implements all the constructor functions that create AST nodes.
 * 
 * MEMORY MANAGEMENT:
 * - Each make_*_node() function allocates memory with malloc()
 * - Caller is responsible for freeing (use free_ast() when done)
 * - Children are stored in dynamically allocated arrays
 * 
 * PATTERN FOR ALL CONSTRUCTORS:
 * 1. Allocate memory for the node
 * 2. Set the node type
 * 3. Initialize data_type (often TYPE_UNKNOWN, determined later)
 * 4. Store type-specific data in the union
 * 5. Set up children array
 * 6. Set line number
 * 7. Return the node
 * 
 * ============================================================================
 */

#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 
 * ============================================================================
 * HELPER FUNCTION: Create Basic Node
 * ============================================================================
 * 
 * This helper allocates and initializes common fields.
 * Specific constructors call this, then set their own fields.
 * Also used by parser for building temporary list containers.
 * ============================================================================
 */
ASTNode* create_node(NodeType type, int line_num) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Error: Memory allocation failed for AST node\n");
        exit(1);
    }
    
    node->type = type;
    node->data_type = TYPE_UNKNOWN;  /* Will be set during semantic analysis */
    node->children = NULL;
    node->child_count = 0;
    node->line_num = line_num;
    
    return node;
}

/* 
 * ============================================================================
 * HELPER FUNCTION: Set Children
 * ============================================================================
 * 
 * Allocates children array and copies child pointers.
 * Used by nodes that have multiple children.
 * ============================================================================
 */
static void set_children(ASTNode *node, ASTNode **children, int count) {
    if (count > 0) {
        node->children = (ASTNode**)malloc(sizeof(ASTNode*) * count);
        if (!node->children) {
            fprintf(stderr, "Error: Memory allocation failed for children array\n");
            exit(1);
        }
        for (int i = 0; i < count; i++) {
            node->children[i] = children[i];
        }
        node->child_count = count;
    }
}

/* 
 * ============================================================================
 * PROGRAM AND DECLARATIONS
 * ============================================================================
 */

/*
 * Create program node (root of entire AST)
 * 
 * Structure:
 *   PROGRAM
 *   ├─ declaration 1
 *   ├─ declaration 2
 *   └─ declaration N
 */
ASTNode* make_program_node(ASTNode **declarations, int decl_count) {
    ASTNode *node = create_node(NODE_PROGRAM, 0);
    set_children(node, declarations, decl_count);
    return node;
}

/*
 * Create variable declaration node
 * 
 * Examples:
 *   int x;           → init_value is NULL
 *   int x = 5;       → init_value is INT_LITERAL(5)
 * 
 * Structure:
 *   VAR_DECL (type=int, name="x")
 *   └─ init_value (optional)
 */
ASTNode* make_var_decl_node(DataType type, char *name, ASTNode *init_value, int line_num) {
    ASTNode *node = create_node(NODE_VAR_DECL, line_num);
    node->data_type = type;
    node->data.string_value = strdup(name);  /* Copy the variable name */
    
    if (init_value) {
        node->children = (ASTNode**)malloc(sizeof(ASTNode*));
        node->children[0] = init_value;
        node->child_count = 1;
    }
    
    return node;
}

/*
 * Create function declaration node
 * 
 * Example:
 *   int add(int a, int b) { return a + b; }
 * 
 * Structure:
 *   FUNC_DECL (return_type=int, name="add")
 *   ├─ PARAM (type=int, name="a")
 *   ├─ PARAM (type=int, name="b")
 *   └─ body (COMPOUND_STMT)
 */
ASTNode* make_func_decl_node(DataType return_type, char *name,
                              ASTNode **params, int param_count,
                              ASTNode *body, int line_num) {
    ASTNode *node = create_node(NODE_FUNC_DECL, line_num);
    node->data_type = return_type;
    node->data.string_value = strdup(name);
    
    /* Children: parameters + body */
    int total_children = param_count + 1;
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * total_children);
    
    /* Copy parameters */
    for (int i = 0; i < param_count; i++) {
        node->children[i] = params[i];
    }
    
    /* Add body as last child */
    node->children[param_count] = body;
    node->child_count = total_children;
    
    return node;
}

/*
 * Create parameter node
 * 
 * Example: int x
 * 
 * Structure:
 *   PARAM (type=int, name="x")
 */
ASTNode* make_param_node(DataType type, char *name, int line_num) {
    ASTNode *node = create_node(NODE_PARAM, line_num);
    node->data_type = type;
    node->data.string_value = strdup(name);
    return node;
}

/* 
 * ============================================================================
 * STATEMENTS
 * ============================================================================
 */

/*
 * Create compound statement (block)
 * 
 * Example:
 *   { int x = 5; x = x + 1; return x; }
 * 
 * Structure:
 *   COMPOUND_STMT
 *   ├─ statement 1
 *   ├─ statement 2
 *   └─ statement N
 */
ASTNode* make_compound_stmt_node(ASTNode **stmts, int stmt_count, int line_num) {
    ASTNode *node = create_node(NODE_COMPOUND_STMT, line_num);
    set_children(node, stmts, stmt_count);
    return node;
}

/*
 * Create if statement (no else)
 * 
 * Example:
 *   if (x > 5) { return x; }
 * 
 * Structure:
 *   IF_STMT
 *   ├─ condition
 *   └─ then_branch
 */
ASTNode* make_if_node(ASTNode *condition, ASTNode *then_branch, int line_num) {
    ASTNode *node = create_node(NODE_IF_STMT, line_num);
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = condition;
    node->children[1] = then_branch;
    node->child_count = 2;
    
    return node;
}

/*
 * Create if-else statement
 * 
 * Example:
 *   if (x > 5) { return 1; } else { return 0; }
 * 
 * Structure:
 *   IF_ELSE_STMT
 *   ├─ condition
 *   ├─ then_branch
 *   └─ else_branch
 */
ASTNode* make_if_else_node(ASTNode *condition, ASTNode *then_branch,
                            ASTNode *else_branch, int line_num) {
    ASTNode *node = create_node(NODE_IF_ELSE_STMT, line_num);
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 3);
    node->children[0] = condition;
    node->children[1] = then_branch;
    node->children[2] = else_branch;
    node->child_count = 3;
    
    return node;
}

/*
 * Create while loop
 * 
 * Example:
 *   while (x < 10) { x = x + 1; }
 * 
 * Structure:
 *   WHILE_STMT
 *   ├─ condition
 *   └─ body
 */
ASTNode* make_while_node(ASTNode *condition, ASTNode *body, int line_num) {
    ASTNode *node = create_node(NODE_WHILE_STMT, line_num);
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = condition;
    node->children[1] = body;
    node->child_count = 2;
    
    return node;
}

/*
 * Create for loop
 * 
 * Example:
 *   for (i = 0; i < 10; i = i + 1) { sum = sum + i; }
 * 
 * Structure:
 *   FOR_STMT
 *   ├─ init
 *   ├─ condition
 *   ├─ update
 *   └─ body
 */
ASTNode* make_for_node(ASTNode *init, ASTNode *condition, ASTNode *update,
                       ASTNode *body, int line_num) {
    ASTNode *node = create_node(NODE_FOR_STMT, line_num);
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 4);
    node->children[0] = init;
    node->children[1] = condition;
    node->children[2] = update;
    node->children[3] = body;
    node->child_count = 4;
    
    return node;
}

/*
 * Create return statement
 * 
 * Examples:
 *   return;          → return_value is NULL
 *   return 42;       → return_value is INT_LITERAL(42)
 * 
 * Structure:
 *   RETURN_STMT
 *   └─ return_value (optional)
 */
ASTNode* make_return_node(ASTNode *return_value, int line_num) {
    ASTNode *node = create_node(NODE_RETURN_STMT, line_num);
    
    if (return_value) {
        node->children = (ASTNode**)malloc(sizeof(ASTNode*));
        node->children[0] = return_value;
        node->child_count = 1;
    }
    
    return node;
}

/*
 * Create expression statement
 * 
 * Example:
 *   x = 5;           → The expression x=5 as a statement
 *   foo(10);         → Function call as a statement
 * 
 * Structure:
 *   EXPR_STMT
 *   └─ expression
 */
ASTNode* make_expr_stmt_node(ASTNode *expr, int line_num) {
    ASTNode *node = create_node(NODE_EXPR_STMT, line_num);
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*));
    node->children[0] = expr;
    node->child_count = 1;
    
    return node;
}

/* 
 * ============================================================================
 * EXPRESSIONS
 * ============================================================================
 */

/*
 * Create binary operation node
 * 
 * Examples:
 *   a + b    → op='+', left=IDENTIFIER("a"), right=IDENTIFIER("b")
 *   2 * 3    → op='*', left=INT_LITERAL(2), right=INT_LITERAL(3)
 *   x == 5   → op='=' (EQ stored as special char), left=x, right=5
 * 
 * Structure:
 *   BINARY_OP (op='+')
 *   ├─ left
 *   └─ right
 * 
 * NOTE: For multi-char operators (==, !=, etc.), you can:
 * - Use special char codes (e.g., 256 for ==, 257 for !=)
 * - Or store operator as string instead of char (modify union)
 */
ASTNode* make_binary_op_node(char op, ASTNode *left, ASTNode *right, int line_num) {
    ASTNode *node = create_node(NODE_BINARY_OP, line_num);
    node->data.op = op;
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = left;
    node->children[1] = right;
    node->child_count = 2;
    
    return node;
}

/*
 * Create unary operation node
 * 
 * Examples:
 *   -x       → op='-', operand=IDENTIFIER("x")
 *   !flag    → op='!', operand=IDENTIFIER("flag")
 * 
 * Structure:
 *   UNARY_OP (op='-')
 *   └─ operand
 */
ASTNode* make_unary_op_node(char op, ASTNode *operand, int line_num) {
    ASTNode *node = create_node(NODE_UNARY_OP, line_num);
    node->data.op = op;
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*));
    node->children[0] = operand;
    node->child_count = 1;
    
    return node;
}

/*
 * Create assignment node
 * 
 * Example:
 *   x = 5 + 3
 * 
 * Structure:
 *   ASSIGN
 *   ├─ identifier (IDENTIFIER("x"))
 *   └─ value (BINARY_OP(+))
 */
ASTNode* make_assign_node(ASTNode *identifier, ASTNode *value, int line_num) {
    ASTNode *node = create_node(NODE_ASSIGN, line_num);
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = identifier;
    node->children[1] = value;
    node->child_count = 2;
    
    return node;
}

/*
 * Create function call node
 * 
 * Example:
 *   add(x, 5, y+2)
 * 
 * Structure:
 *   FUNC_CALL (name="add")
 *   ├─ arg1 (IDENTIFIER("x"))
 *   ├─ arg2 (INT_LITERAL(5))
 *   └─ arg3 (BINARY_OP(+))
 */
ASTNode* make_func_call_node(char *func_name, ASTNode **args, int arg_count, int line_num) {
    ASTNode *node = create_node(NODE_FUNC_CALL, line_num);
    node->data.string_value = strdup(func_name);
    set_children(node, args, arg_count);
    return node;
}

/*
 * Create identifier node (variable reference)
 * 
 * Example:
 *   x, count, myVariable
 * 
 * Structure:
 *   IDENTIFIER (name="x")
 */
ASTNode* make_identifier_node(char *name, int line_num) {
    ASTNode *node = create_node(NODE_IDENTIFIER, line_num);
    node->data.string_value = strdup(name);
    return node;
}

/*
 * Create integer literal node
 * 
 * Example:
 *   42, 100, 0
 * 
 * Structure:
 *   INT_LITERAL (value=42)
 */
ASTNode* make_int_node(int value, int line_num) {
    ASTNode *node = create_node(NODE_INT_LITERAL, line_num);
    node->data_type = TYPE_INT;
    node->data.int_value = value;
    return node;
}

/*
 * Create float literal node
 * 
 * Example:
 *   3.14, 0.5, 42.0
 * 
 * Structure:
 *   FLOAT_LITERAL (value=3.14)
 */
ASTNode* make_float_node(float value, int line_num) {
    ASTNode *node = create_node(NODE_FLOAT_LITERAL, line_num);
    node->data_type = TYPE_FLOAT;
    node->data.float_value = value;
    return node;
}

/* 
 * ============================================================================
 * UTILITY FUNCTIONS
 * ============================================================================
 */

/*
 * Convert DataType enum to string
 */
const char* datatype_to_string(DataType type) {
    switch (type) {
        case TYPE_VOID:    return "void";
        case TYPE_INT:     return "int";
        case TYPE_FLOAT:   return "float";
        case TYPE_CHAR:    return "char";
        case TYPE_UNKNOWN: return "unknown";
        default:           return "???";
    }
}

/*
 * Convert NodeType enum to string
 */
const char* nodetype_to_string(NodeType type) {
    switch (type) {
        case NODE_PROGRAM:         return "PROGRAM";
        case NODE_VAR_DECL:        return "VAR_DECL";
        case NODE_FUNC_DECL:       return "FUNC_DECL";
        case NODE_PARAM:           return "PARAM";
        case NODE_COMPOUND_STMT:   return "COMPOUND_STMT";
        case NODE_IF_STMT:         return "IF_STMT";
        case NODE_IF_ELSE_STMT:    return "IF_ELSE_STMT";
        case NODE_WHILE_STMT:      return "WHILE_STMT";
        case NODE_FOR_STMT:        return "FOR_STMT";
        case NODE_RETURN_STMT:     return "RETURN_STMT";
        case NODE_EXPR_STMT:       return "EXPR_STMT";
        case NODE_BINARY_OP:       return "BINARY_OP";
        case NODE_UNARY_OP:        return "UNARY_OP";
        case NODE_ASSIGN:          return "ASSIGN";
        case NODE_FUNC_CALL:       return "FUNC_CALL";
        case NODE_IDENTIFIER:      return "IDENTIFIER";
        case NODE_INT_LITERAL:     return "INT_LITERAL";
        case NODE_FLOAT_LITERAL:   return "FLOAT_LITERAL";
        default:                   return "UNKNOWN";
    }
}

/*
 * ============================================================================
 * PRINT AST - Visualize the tree structure
 * ============================================================================
 * 
 * This function recursively prints the AST with indentation to show structure.
 * 
 * Example output for "x = 5 + 3":
 * 
 *   ASSIGN (line 1)
 *   ├─ IDENTIFIER: x
 *   └─ BINARY_OP: +
 *      ├─ INT_LITERAL: 5
 *      └─ INT_LITERAL: 3
 * 
 * The tree structure makes it easy to verify your parser is building
 * the correct AST!
 * ============================================================================
 */
void print_ast(ASTNode *node, int indent_level) {
    if (!node) {
        return;
    }
    
    /* Print indentation */
    for (int i = 0; i < indent_level; i++) {
        printf("  ");
    }
    
    /* Print node type */
    printf("%s", nodetype_to_string(node->type));
    
    /* Print node-specific information */
    switch (node->type) {
        case NODE_INT_LITERAL:
            printf(": %d", node->data.int_value);
            break;
            
        case NODE_FLOAT_LITERAL:
            printf(": %f", node->data.float_value);
            break;
            
        case NODE_IDENTIFIER:
        case NODE_FUNC_CALL:
            printf(": %s", node->data.string_value);
            break;
            
        case NODE_VAR_DECL:
            printf(": %s %s", datatype_to_string(node->data_type), node->data.string_value);
            break;
            
        case NODE_FUNC_DECL:
            printf(": %s %s()", datatype_to_string(node->data_type), node->data.string_value);
            break;
            
        case NODE_PARAM:
            printf(": %s %s", datatype_to_string(node->data_type), node->data.string_value);
            break;
            
        case NODE_BINARY_OP:
        case NODE_UNARY_OP:
            printf(": %c", node->data.op);
            break;
            
        default:
            break;
    }
    
    /* Print line number */
    if (node->line_num > 0) {
        printf(" (line %d)", node->line_num);
    }
    
    printf("\n");
    
    /* Recursively print children */
    for (int i = 0; i < node->child_count; i++) {
        print_ast(node->children[i], indent_level + 1);
    }
}

/*
 * ============================================================================
 * FREE AST - Clean up memory
 * ============================================================================
 * 
 * Recursively frees all nodes in the AST.
 * Call this when you're done with the AST to prevent memory leaks!
 * ============================================================================
 */
void free_ast(ASTNode *node) {
    if (!node) {
        return;
    }
    
    /* Free string data if it exists */
    if (node->type == NODE_IDENTIFIER || 
        node->type == NODE_VAR_DECL ||
        node->type == NODE_FUNC_DECL ||
        node->type == NODE_FUNC_CALL ||
        node->type == NODE_PARAM) {
        free(node->data.string_value);
    }
    
    /* Recursively free children */
    for (int i = 0; i < node->child_count; i++) {
        free_ast(node->children[i]);
    }
    
    /* Free children array */
    if (node->children) {
        free(node->children);
    }
    
    /* Free the node itself */
    free(node);
}
