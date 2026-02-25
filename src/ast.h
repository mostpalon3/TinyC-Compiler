#ifndef AST_H
#define AST_H

typedef enum {
    NODE_PROGRAM,
    NODE_VAR_DECL,
    NODE_FUNC_DECL,
    NODE_PARAM,
    NODE_COMPOUND_STMT,
    NODE_IF_STMT,
    NODE_IF_ELSE_STMT,
    NODE_WHILE_STMT,
    NODE_FOR_STMT,
    NODE_RETURN_STMT,
    NODE_EXPR_STMT,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_ASSIGN,
    NODE_FUNC_CALL,
    NODE_IDENTIFIER,
    NODE_INT_LITERAL,
    NODE_FLOAT_LITERAL,
} NodeType;

typedef enum {
    TYPE_VOID,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_CHAR,
    TYPE_UNKNOWN,
} DataType;

typedef struct ASTNode ASTNode;

struct ASTNode {
    NodeType type;
    DataType data_type;
    
    union {
        int int_value;
        float float_value;
        char *string_value;
        char op;
    } data;
    
    ASTNode **children;
    int child_count;
    
    int line_num;
};

ASTNode* create_node(NodeType type, int line_num);

ASTNode* make_program_node(ASTNode **declarations, int decl_count);

ASTNode* make_var_decl_node(DataType type, char *name, ASTNode *init_value, int line_num);

ASTNode* make_func_decl_node(DataType return_type, char *name, 
                              ASTNode **params, int param_count, 
                              ASTNode *body, int line_num);

ASTNode* make_param_node(DataType type, char *name, int line_num);

ASTNode* make_compound_stmt_node(ASTNode **stmts, int stmt_count, int line_num);

ASTNode* make_if_node(ASTNode *condition, ASTNode *then_branch, int line_num);

ASTNode* make_if_else_node(ASTNode *condition, ASTNode *then_branch, 
                            ASTNode *else_branch, int line_num);

ASTNode* make_while_node(ASTNode *condition, ASTNode *body, int line_num);

ASTNode* make_for_node(ASTNode *init, ASTNode *condition, ASTNode *update, 
                       ASTNode *body, int line_num);

ASTNode* make_return_node(ASTNode *return_value, int line_num);

ASTNode* make_expr_stmt_node(ASTNode *expr, int line_num);

ASTNode* make_binary_op_node(char op, ASTNode *left, ASTNode *right, int line_num);

ASTNode* make_unary_op_node(char op, ASTNode *operand, int line_num);

ASTNode* make_assign_node(ASTNode *identifier, ASTNode *value, int line_num);

ASTNode* make_func_call_node(char *func_name, ASTNode **args, int arg_count, int line_num);

ASTNode* make_identifier_node(char *name, int line_num);

ASTNode* make_int_node(int value, int line_num);

ASTNode* make_float_node(float value, int line_num);

void print_ast(ASTNode *node, int indent_level);

void free_ast(ASTNode *node);

const char* datatype_to_string(DataType type);

const char* nodetype_to_string(NodeType type);

#endif
