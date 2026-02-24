/*
 * ============================================================================
 * SEMANTIC ANALYZER - Header File
 * ============================================================================
 * 
 * WHAT IS SEMANTIC ANALYSIS?
 * 
 * After parsing creates the AST (structure is correct), semantic analysis
 * checks if the program MAKES SENSE (meaning is correct).
 * 
 * EXAMPLE - Both are valid syntax, but only second makes sense:
 *   int x = "hello";     // ❌ Can't assign string to int (TYPE ERROR)
 *   int x = 42;          // ✓ Makes sense
 * 
 * SYNTAX vs SEMANTIC ERRORS:
 * 
 * SYNTAX ERROR (grammar violation):
 *   - Missing semicolon: `int x = 5`
 *   - Unmatched braces: `if (x > 5 { }`
 *   - Invalid token order: `int int x;`
 *   Parser catches these - can't even build AST!
 * 
 * SEMANTIC ERROR (meaning violation):
 *   - Using undeclared variable: `y = 5;` (y never declared)
 *   - Type mismatch: `int x = 3.14;` (float to int)
 *   - Wrong arg count: `add(5)` when function needs 2 args
 *   AST is built, but program doesn't make logical sense!
 * 
 * ============================================================================
 * WHY SEPARATE PASS?
 * ============================================================================
 * 
 * You COULD do semantic checks in parser actions (you currently do some):
 * 
 *   primary_expr: IDENTIFIER {
 *       Symbol *sym = lookup($1);  // Check if declared
 *       if (!sym) error("Undeclared");
 *       $$ = make_identifier_node($1, yylineno);
 *   }
 * 
 * But this has PROBLEMS:
 * 
 * 1. CLUTTERED PARSER: Grammar file becomes huge with semantic code
 * 2. PARSING STOPS ON ERROR: First error aborts (with YYABORT)
 * 3. CAN'T DO COMPLEX CHECKS: Some checks need full AST traversal
 *    Example: Type of "x + y" depends on types of x and y
 *             Need to recursively check children first!
 * 4. HARD TO MAINTAIN: Semantic logic scattered across many rules
 * 
 * BETTER APPROACH - Separate Pass:
 * 
 *   1. Parser builds AST (focuses only on structure)
 *   2. Semantic analyzer walks AST (focuses only on meaning)
 *   3. Can collect ALL errors at once (not just first)
 *   4. Can make multiple passes if needed
 *   5. Clean separation of concerns
 * 
 * REAL-WORLD EXAMPLE (GCC):
 *   Parser: Bison-generated
 *   Semantic: tree-check.c, tree-cfg.c, tree-ssa.c (thousands of lines)
 *   Completely separate!
 * 
 * ============================================================================
 * CHECKS WE IMPLEMENT
 * ============================================================================
 * 
 * 1. UNDECLARED VARIABLE USAGE
 *    Code: `x = 5;` when x never declared
 *    Error: "Error at line 3: Undeclared identifier 'x'"
 * 
 * 2. REDECLARATION IN SAME SCOPE
 *    Code: `int x = 5; int x = 10;`
 *    Error: "Error at line 2: Variable 'x' already declared in this scope"
 * 
 * 3. TYPE MISMATCH IN BINARY OPERATIONS
 *    Code: `int x = 5 + 3.14;`
 *    Warning: "Warning at line 1: Implicit conversion from float to int"
 *    (We allow but warn - languages like C do this)
 * 
 * 4. FUNCTION CALL ARGUMENT COUNT MISMATCH
 *    Code: `int add(int a, int b) { ... } main() { add(5); }`
 *    Error: "Error at line 5: Function 'add' expects 2 arguments but got 1"
 * 
 * 5. RETURN TYPE MISMATCH
 *    Code: `int foo() { return 3.14; }`
 *    Warning: "Warning at line 1: Returning float from function that returns int"
 * 
 * 6. ARRAY INDEX MUST BE INTEGER
 *    Code: `int arr[10]; arr[3.5] = 1;`
 *    Error: "Error at line 2: Array index must be of type int"
 * 
 * ============================================================================
 * HOW IT WORKS
 * ============================================================================
 * 
 * VISITOR PATTERN:
 * We "visit" each node in the AST tree and perform appropriate checks:
 * 
 *   analyze_semantic(root)
 *       ↓
 *   check_program(root)
 *       ↓
 *   for each declaration:
 *       check_decl(decl)  →  check_func_decl → check_stmt(body)
 *       ↓
 *   check_stmt(stmt)
 *       ↓ (recursively check children)
 *   check_expr(expr)
 *       ↓ (check operands, return result type)
 *   return TYPE_INT or TYPE_FLOAT
 * 
 * TYPE PROPAGATION:
 * Expression checking returns the type of expression:
 *   - "5" → TYPE_INT
 *   - "3.14" → TYPE_FLOAT  
 *   - "5 + 3" → check both, return TYPE_INT
 *   - "5 + 3.14" → check both, warn about conversion, return TYPE_FLOAT
 * 
 * ============================================================================
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"

/* 
 * ============================================================================
 * SEMANTIC CONTEXT
 * ============================================================================
 * 
 * Tracks state during semantic analysis:
 * - Error count (how many errors found?)
 * - Warning count
 * - Current function being analyzed (for return type checking)
 * 
 * WHY WE NEED THIS:
 * 
 * RETURN STATEMENT needs to know which function we're in:
 *   int foo() {
 *       return 3.14;  // ❌ Must check against foo's return type (int)
 *   }
 * 
 * We pass context down the tree so return statement can check.
 * ============================================================================
 */
typedef struct {
    int error_count;           /* Number of semantic errors found */
    int warning_count;         /* Number of warnings issued */
    DataType current_func_return_type;  /* Return type of current function */
    char *current_func_name;   /* Name of current function (for messages) */
} SemanticContext;

/* 
 * ============================================================================
 * MAIN ENTRY POINT
 * ============================================================================
 * 
 * Call this AFTER parsing to analyze the AST.
 * Returns 0 if no errors, -1 if errors found.
 * 
 * USAGE in main.c:
 *   if (yyparse() == 0) {
 *       printf("Parsing successful!\n");
 *       if (analyze_semantic(ast_root) == 0) {
 *           printf("Semantic analysis passed!\n");
 *       } else {
 *           printf("Semantic errors found!\n");
 *       }
 *   }
 * ============================================================================
 */
int analyze_semantic(ASTNode *root);

/* 
 * ============================================================================
 * CHECK FUNCTIONS - One for each AST node category
 * ============================================================================
 */

/* Check entire program (entry point for recursive analysis) */
void check_program(ASTNode *node, SemanticContext *ctx);

/* Check a declaration (variable or function) */
void check_decl(ASTNode *node, SemanticContext *ctx);

/* Check a statement (if, while, return, etc.) */
void check_stmt(ASTNode *node, SemanticContext *ctx);

/* Check an expression and return its type */
DataType check_expr(ASTNode *node, SemanticContext *ctx);

/* 
 * ============================================================================
 * SPECIFIC CHECK FUNCTIONS
 * ============================================================================
 */

/* Check binary operation (handles type checking and conversion) */
DataType check_binary_op(ASTNode *node, SemanticContext *ctx);

/* Check function call (argument count and types) */
DataType check_func_call(ASTNode *node, SemanticContext *ctx);

/* Check return statement (type must match function) */
void check_return_stmt(ASTNode *node, SemanticContext *ctx);

/* 
 * ============================================================================
 * ERROR REPORTING
 * ============================================================================
 */

/* Report semantic error */
void semantic_error(int line, const char *format, ...);

/* Report semantic warning */
void semantic_warning(int line, const char *format, ...);

/* 
 * ============================================================================
 * TYPE UTILITIES
 * ============================================================================
 */

/* Check if types are compatible (for assignment, return, etc.) */
int types_compatible(DataType type1, DataType type2);

/* Get result type of binary operation between two types */
DataType get_binary_result_type(DataType left_type, DataType right_type, char op);

#endif /* SEMANTIC_H */
