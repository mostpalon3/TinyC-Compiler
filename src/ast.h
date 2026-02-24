/*
 * ============================================================================
 * ABSTRACT SYNTAX TREE (AST) - Header File
 * ============================================================================
 * 
 * WHAT IS AN AST?
 * 
 * An Abstract Syntax Tree is a tree representation of your program's 
 * MEANINGFUL structure (hence "abstract" - we ignore parentheses, semicolons).
 * 
 * AST vs PARSE TREE EXAMPLE: "x = 5 + 3"
 * 
 * PARSE TREE (shows ALL parsing steps):
 *           statement
 *               |
 *           assignment
 *          /    |    \
 *         /     |     \
 *     IDENT    '='    expression
 *      |              /    |    \
 *     "x"            /     |     \
 *                 term    '+'   term
 *                  |             |
 *               factor        factor
 *                  |             |
 *               NUMBER        NUMBER
 *                  |             |
 *                 "5"           "3"
 *
 * AST (shows MEANING, not syntax details):
 *              =
 *            /   \
 *           x     +
 *               /   \
 *              5     3
 *
 * WHY AST IS BETTER:
 * - Simpler: No intermediate grammar rules
 * - Useful: Directly represents operations to perform
 * - Efficient: Less memory, easier to traverse
 * 
 * THE TREE STRUCTURE:
 * - Each node represents ONE operation or value
 * - Leaves are values (numbers, variables)
 * - Internal nodes are operations (binary ops, if statements, etc.)
 * - Tree structure shows precedence: children evaluated before parents
 * 
 * ============================================================================
 */

#ifndef AST_H
#define AST_H

/* 
 * ============================================================================
 * NODE TYPE ENUMERATION
 * ============================================================================
 * 
 * Every node in the AST has a type that tells us what it represents.
 * This enum lists ALL possible node types in TinyC.
 * 
 * CATEGORIES:
 * 1. PROGRAM - The root of everything
 * 2. DECLARATIONS - Variable and function declarations
 * 3. STATEMENTS - Actions (if, while, return, etc.)
 * 4. EXPRESSIONS - Things that produce values (1+2, x, function calls)
 * 
 * ============================================================================
 */
typedef enum {
    /* ===== PROGRAM ===== */
    NODE_PROGRAM,              /* Root node representing entire program */
    
    /* ===== DECLARATIONS ===== */
    NODE_VAR_DECL,             /* Variable declaration: int x; or int x = 5; */
    NODE_FUNC_DECL,            /* Function declaration: int foo(int a) { ... } */
    NODE_PARAM,                /* Function parameter: int x */
    
    /* ===== STATEMENTS ===== */
    NODE_COMPOUND_STMT,        /* Block of statements: { stmt1; stmt2; } */
    NODE_IF_STMT,              /* If statement: if (cond) { ... } */
    NODE_IF_ELSE_STMT,         /* If-else: if (cond) { ... } else { ... } */
    NODE_WHILE_STMT,           /* While loop: while (cond) { ... } */
    NODE_FOR_STMT,             /* For loop: for (init; cond; update) { ... } */
    NODE_RETURN_STMT,          /* Return: return expr; */
    NODE_EXPR_STMT,            /* Expression as statement: x = 5; */
    
    /* ===== EXPRESSIONS ===== */
    NODE_BINARY_OP,            /* Binary operation: a + b, x * y, a == b */
    NODE_UNARY_OP,             /* Unary operation: -x, !flag */
    NODE_ASSIGN,               /* Assignment: x = value */
    NODE_FUNC_CALL,            /* Function call: foo(arg1, arg2) */
    NODE_IDENTIFIER,           /* Variable reference: x, count, myVar */
    NODE_INT_LITERAL,          /* Integer constant: 42, 100 */
    NODE_FLOAT_LITERAL,        /* Float constant: 3.14, 0.5 */
} NodeType;

/* 
 * ============================================================================
 * DATA TYPE ENUMERATION
 * ============================================================================
 * 
 * Represents the data type of variables, expressions, and function returns.
 * This is used during semantic analysis to check type compatibility.
 * 
 * Example: Can't add an int and void!
 * ============================================================================
 */
typedef enum {
    TYPE_VOID,                 /* No type (for functions that don't return) */
    TYPE_INT,                  /* Integer type */
    TYPE_FLOAT,                /* Floating point type */
    TYPE_CHAR,                 /* Character type */
    TYPE_UNKNOWN,              /* Type not yet determined */
} DataType;

/* 
 * ============================================================================
 * WHAT IS A C UNION?
 * ============================================================================
 * 
 * A union is like a struct, but ALL fields SHARE THE SAME MEMORY.
 * Only ONE field is valid at a time.
 * 
 * STRUCT (each field has its own memory):
 *   struct {
 *       int a;      // 4 bytes
 *       float b;    // 4 bytes
 *       char *c;    // 8 bytes
 *   };              // Total: 16 bytes
 * 
 * UNION (all fields overlap in memory):
 *   union {
 *       int a;      // 4 bytes
 *       float b;    // 4 bytes (SAME location as a)
 *       char *c;    // 8 bytes (SAME location as a)
 *   };              // Total: 8 bytes (size of largest member)
 * 
 * WHY USE A UNION IN AST?
 * 
 * Different node types need different data:
 * - INT_LITERAL needs to store an integer value
 * - IDENTIFIER needs to store a string (variable name)
 * - BINARY_OP needs to store an operator character
 * 
 * But any given node is ONLY ONE TYPE at a time!
 * - If it's an INT_LITERAL, we don't need the string field
 * - If it's an IDENTIFIER, we don't need the int field
 * 
 * Using a union saves memory:
 * - Without union: Every node has ALL fields (wasteful!)
 * - With union: Every node has only the memory for ONE field
 * 
 * EXAMPLE:
 *   ASTNode *node = make_int_node(42, 1);
 *   // node->data.int_value is valid (contains 42)
 *   // node->data.string_value is NOT valid (gibberish!)
 *   // node->data.op is NOT valid (gibberish!)
 * 
 *   ASTNode *id = make_identifier_node("x", 1);
 *   // id->data.string_value is valid (contains "x")
 *   // id->data.int_value is NOT valid (gibberish!)
 * 
 * You must look at node->type to know which union field is valid!
 * ============================================================================
 */

/* Forward declaration for self-reference */
typedef struct ASTNode ASTNode;

/* 
 * ============================================================================
 * AST NODE STRUCTURE
 * ============================================================================
 * 
 * This is the core data structure. Every node in your AST is one of these.
 * 
 * FIELDS EXPLAINED:
 * 
 * type - What kind of node is this? (NODE_BINARY_OP, NODE_IF_STMT, etc.)
 *        Use this to know which union field is valid!
 * 
 * data_type - What type of VALUE does this represent? (TYPE_INT, TYPE_FLOAT)
 *             Used during semantic analysis
 * 
 * data - The union holding type-specific data (see above)
 * 
 * children - Array of pointers to child nodes
 *            Example: For BINARY_OP, children[0] = left, children[1] = right
 * 
 * child_count - How many children does this node have?
 * 
 * line_num - Line number in source code (for error messages)
 * 
 * ============================================================================
 */
struct ASTNode {
    NodeType type;             /* What kind of node is this? */
    DataType data_type;        /* What type of value does it have? */
    
    /* Union for storing type-specific data */
    union {
        int int_value;         /* For NODE_INT_LITERAL: the integer value */
        float float_value;     /* For NODE_FLOAT_LITERAL: the float value */
        char *string_value;    /* For NODE_IDENTIFIER: variable/function name */
        char op;               /* For NODE_BINARY_OP/NODE_UNARY_OP: the operator */
    } data;
    
    /* Children array for tree structure */
    ASTNode **children;        /* Array of pointers to child nodes */
    int child_count;           /* Number of children */
    
    int line_num;              /* Source line number (for error reporting) */
};

/* 
 * ============================================================================
 * FUNCTION DECLARATIONS
 * ============================================================================
 * 
 * Constructor functions create and initialize AST nodes.
 * They allocate memory, set fields, and return the new node.
 * 
 * NAMING CONVENTION:
 * make_<node_type>_node(...) creates a node of that type
 * 
 * PARAMETERS:
 * - Type-specific data (int value, string, operator, etc.)
 * - Child nodes (for internal nodes)
 * - Line number (for error reporting)
 * 
 * RETURNS:
 * Pointer to newly allocated ASTNode
 * 
 * ============================================================================
 */

/* ----- Helper Functions ----- */

/* Helper for creating base AST nodes (used by constructors and parser) */
ASTNode* create_node(NodeType type, int line_num);

/* ----- Program and Declarations ----- */

/* Create program node (root of AST) */
ASTNode* make_program_node(ASTNode **declarations, int decl_count);

/* Create variable declaration: int x; or int x = 5; */
ASTNode* make_var_decl_node(DataType type, char *name, ASTNode *init_value, int line_num);

/* Create function declaration: int foo(params) { body } */
ASTNode* make_func_decl_node(DataType return_type, char *name, 
                              ASTNode **params, int param_count, 
                              ASTNode *body, int line_num);

/* Create parameter node: int x */
ASTNode* make_param_node(DataType type, char *name, int line_num);

/* ----- Statements ----- */

/* Create compound statement (block): { stmt1; stmt2; ... } */
ASTNode* make_compound_stmt_node(ASTNode **stmts, int stmt_count, int line_num);

/* Create if statement: if (condition) then_branch */
ASTNode* make_if_node(ASTNode *condition, ASTNode *then_branch, int line_num);

/* Create if-else statement: if (condition) then_branch else else_branch */
ASTNode* make_if_else_node(ASTNode *condition, ASTNode *then_branch, 
                            ASTNode *else_branch, int line_num);

/* Create while loop: while (condition) body */
ASTNode* make_while_node(ASTNode *condition, ASTNode *body, int line_num);

/* Create for loop: for (init; condition; update) body */
ASTNode* make_for_node(ASTNode *init, ASTNode *condition, ASTNode *update, 
                       ASTNode *body, int line_num);

/* Create return statement: return expression; */
ASTNode* make_return_node(ASTNode *return_value, int line_num);

/* Create expression statement: expression; */
ASTNode* make_expr_stmt_node(ASTNode *expr, int line_num);

/* ----- Expressions ----- */

/* Create binary operation: left op right */
ASTNode* make_binary_op_node(char op, ASTNode *left, ASTNode *right, int line_num);

/* Create unary operation: op operand */
ASTNode* make_unary_op_node(char op, ASTNode *operand, int line_num);

/* Create assignment: identifier = value */
ASTNode* make_assign_node(ASTNode *identifier, ASTNode *value, int line_num);

/* Create function call: func_name(arg1, arg2, ...) */
ASTNode* make_func_call_node(char *func_name, ASTNode **args, int arg_count, int line_num);

/* Create identifier (variable reference): x */
ASTNode* make_identifier_node(char *name, int line_num);

/* Create integer literal: 42 */
ASTNode* make_int_node(int value, int line_num);

/* Create float literal: 3.14 */
ASTNode* make_float_node(float value, int line_num);

/* ----- Utility Functions ----- */

/* Print AST with indentation (for debugging/visualization) */
void print_ast(ASTNode *node, int indent_level);

/* Free AST and all its children (cleanup) */
void free_ast(ASTNode *node);

/* Convert DataType to string (for printing) */
const char* datatype_to_string(DataType type);

/* Convert NodeType to string (for printing) */
const char* nodetype_to_string(NodeType type);

#endif /* AST_H */
