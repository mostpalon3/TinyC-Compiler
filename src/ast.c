#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
ASTNode* create_node(NodeType type, int line_num) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Error: Memory allocation failed for AST node\n");
        exit(1);
    }
    
    node->type = type;
    node->data_type = TYPE_UNKNOWN;
    node->children = NULL;
    node->child_count = 0;
    node->line_num = line_num;
    
    return node;
}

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
ASTNode* make_program_node(ASTNode **declarations, int decl_count) {
    ASTNode *node = create_node(NODE_PROGRAM, 0);
    set_children(node, declarations, decl_count);
    return node;
}
ASTNode* make_var_decl_node(DataType type, char *name, ASTNode *init_value, int line_num) {
    ASTNode *node = create_node(NODE_VAR_DECL, line_num);
    node->data_type = type;
    node->data.string_value = strdup(name);
    
    if (init_value) {
        node->children = (ASTNode**)malloc(sizeof(ASTNode*));
        node->children[0] = init_value;
        node->child_count = 1;
    }
    
    return node;
}

ASTNode* make_func_decl_node(DataType return_type, char *name,
                              ASTNode **params, int param_count,
                              ASTNode *body, int line_num) {
    ASTNode *node = create_node(NODE_FUNC_DECL, line_num);
    node->data_type = return_type;
    node->data.string_value = strdup(name);
    int total_children = param_count + 1;
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * total_children);
    for (int i = 0; i < param_count; i++) {
        node->children[i] = params[i];
    }
    node->children[param_count] = body;
    node->child_count = total_children;
    
    return node;
}

ASTNode* make_param_node(DataType type, char *name, int line_num) {
    ASTNode *node = create_node(NODE_PARAM, line_num);
    node->data_type = type;
    node->data.string_value = strdup(name);
    return node;
}
ASTNode* make_compound_stmt_node(ASTNode **stmts, int stmt_count, int line_num) {
    ASTNode *node = create_node(NODE_COMPOUND_STMT, line_num);
    set_children(node, stmts, stmt_count);
    return node;
}
ASTNode* make_if_node(ASTNode *condition, ASTNode *then_branch, int line_num) {
    ASTNode *node = create_node(NODE_IF_STMT, line_num);
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = condition;
    node->children[1] = then_branch;
    node->child_count = 2;
    
    return node;
}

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

ASTNode* make_while_node(ASTNode *condition, ASTNode *body, int line_num) {
    ASTNode *node = create_node(NODE_WHILE_STMT, line_num);
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = condition;
    node->children[1] = body;
    node->child_count = 2;
    
    return node;
}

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

ASTNode* make_return_node(ASTNode *return_value, int line_num) {
    ASTNode *node = create_node(NODE_RETURN_STMT, line_num);
    if (return_value) {
        node->children = (ASTNode**)malloc(sizeof(ASTNode*));
        node->children[0] = return_value;
        node->child_count = 1;
    }
    
    return node;
}

ASTNode* make_expr_stmt_node(ASTNode *expr, int line_num) {
    ASTNode *node = create_node(NODE_EXPR_STMT, line_num);
    node->children = (ASTNode**)malloc(sizeof(ASTNode*));
    node->children[0] = expr;
    node->child_count = 1;
    
    return node;
}

ASTNode* make_binary_op_node(char op, ASTNode *left, ASTNode *right, int line_num) {
    ASTNode *node = create_node(NODE_BINARY_OP, line_num);
    node->data.op = op;
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = left;
    node->children[1] = right;
    node->child_count = 2;
    
    return node;
}

ASTNode* make_unary_op_node(char op, ASTNode *operand, int line_num) {
    ASTNode *node = create_node(NODE_UNARY_OP, line_num);
    node->data.op = op;
    node->children = (ASTNode**)malloc(sizeof(ASTNode*));
    node->children[0] = operand;
    node->child_count = 1;
    
    return node;
}

ASTNode* make_assign_node(ASTNode *identifier, ASTNode *value, int line_num) {
    ASTNode *node = create_node(NODE_ASSIGN, line_num);
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = identifier;
    node->children[1] = value;
    node->child_count = 2;
    
    return node;
}

ASTNode* make_func_call_node(char *func_name, ASTNode **args, int arg_count, int line_num) {
    ASTNode *node = create_node(NODE_FUNC_CALL, line_num);
    node->data.string_value = strdup(func_name);
    set_children(node, args, arg_count);
    return node;
}
ASTNode* make_identifier_node(char *name, int line_num) {
    ASTNode *node = create_node(NODE_IDENTIFIER, line_num);
    node->data.string_value = strdup(name);
    return node;
}
ASTNode* make_int_node(int value, int line_num) {
    ASTNode *node = create_node(NODE_INT_LITERAL, line_num);
    node->data_type = TYPE_INT;
    node->data.int_value = value;
    return node;
}
ASTNode* make_float_node(float value, int line_num) {
    ASTNode *node = create_node(NODE_FLOAT_LITERAL, line_num);
    node->data_type = TYPE_FLOAT;
    node->data.float_value = value;
    return node;
}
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
void print_ast(ASTNode *node, int indent_level) {
    if (!node) {
        return;
    }
    for (int i = 0; i < indent_level; i++) {
        printf("  ");
    }
    printf("%s", nodetype_to_string(node->type));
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
    if (node->line_num > 0) {
        printf(" (line %d)", node->line_num);
    }
    printf("\n");
    for (int i = 0; i < node->child_count; i++) {
        print_ast(node->children[i], indent_level + 1);
    }
}

void free_ast(ASTNode *node) {
    if (!node) {
        return;
    }
    if (node->type == NODE_IDENTIFIER ||
        node->type == NODE_VAR_DECL ||
        node->type == NODE_FUNC_DECL ||
        node->type == NODE_FUNC_CALL ||
        node->type == NODE_PARAM) {
        free(node->data.string_value);
    }
    for (int i = 0; i < node->child_count; i++) {
        free_ast(node->children[i]);
    }
    if (node->children) {
        free(node->children);
    }
    free(node);
}
