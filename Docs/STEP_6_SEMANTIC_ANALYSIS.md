/*
 * ============================================================================
 * SEMANTIC ANALYSIS - Complete Implementation Guide
 * ============================================================================
 * 
 * This document explains the semantic analysis pass that was implemented
 * for the TinyC compiler. It covers concepts, architecture, and all 6 checks.
 * 
 * ============================================================================
 * PART 1: SYNTAX vs SEMANTIC ERRORS - The Fundamental Difference
 * ============================================================================
 * 
 * SYNTAX ERRORS - Grammar violations (CAN'T BUILD AST):
 * ------------------------------------------------------------------------
 * Example 1: Missing semicolon
 *   int x = 5        // ❌ Parser expected ';' after expression
 * 
 * Example 2: Unmatched parentheses
 *   if (x > 5 {      // ❌ Parser expected ')' after condition
 *       return 1;
 *   }
 * 
 * Example 3: Invalid token sequence
 *   int int x;       // ❌ Parser got two type specifiers
 * 
 * Why parser catches these:
 * - Parser follows grammar rules (B ison/YACC grammar)
 * - These violate the grammar structure itself
 * - Can't build meaningful AST from malformed input
 * 
 * SEMANTIC ERRORS - Meaning violations (AST IS VALID):
 * ------------------------------------------------------------------------
 * Example 1: Undeclared variable
 *   y = 5;           // ✓ Grammar: assignment statement
 *                    // ❌ Meaning: y was never declared!
 * 
 * Example 2: Type mismatch
 *   int x = "hello"; // ✓ Grammar: variable declaration with initializer
 *                    // ❌ Meaning: can't assign string to int!
 * 
 * Example 3: Wrong argument count
 *   int add(int a, int b) { return a + b; }
 *   add(5);          // ✓ Grammar: function call with one argument
 *                    // ❌ Meaning: add() needs 2 arguments, got 1!
 * 
 * Why semantic analyzer catches these:
 * - AST is syntactically correct
 * - But program doesn't make logical sense
 * - Need symbol table lookup and type checking
 * 
 * ANALOGY:
 * Syntax = Grammar rules in English
 *   "Me go store" - grammatically wrong
 * Semantic = Logical meaning
 *   "Colorless green ideas sleep furiously" - grammatically perfect,
 *   but meaningless!
 * 
 * ============================================================================
 * PART 2: WHY SEPARATE PASS? Clean Separation of Concerns
 * ============================================================================
 * 
 * HYBRID APPROACH (What we had initially):
 * ------------------------------------------------------------------------
 * Parser does both syntax AND semantic checking:
 * 
 *   primary_expr: IDENTIFIER {
 *       Symbol *sym = lookup($1);        // Semantic check in parser!
 *       if (!sym) {
 *           error("Undeclared");
 *           YYABORT;                     // Stop parsing!
 *       }
 *       $$ = make_identifier_node($1);
 *   }
 * 
 * PROBLEMS with hybrid approach:
 * 1. CLUTTERED: Grammar file full of semantic code (hard to read)
 * 2. STOPS ON FIRST ERROR: YYABORT aborts parsing (can't collect all errors)
 * 3. CAN'T DO COMPLEX CHECKS: Type propagation needs full AST traversal
 * 4. HARD TO MAINTAIN: Logic scattered across many grammar rules
 * 
 * SEPARATE PASS APPROACH (What we implemented):
 * ------------------------------------------------------------------------
 * Step 1: Parser builds AST (ONLY structural checking)
 * Step 2: Semantic analyzer walks AST (ONLY meaning checking)
 * 
 * Code structure:
 *   parser.y:     Just builds AST nodes, no semantic checks
 *   semantic.c:   Walks AST, builds symbol table, checks all semantics
 * 
 * BENEFITS:
 * ✅ CLEAN SEPARATION: Parser focused on structure, analyzer on meaning
 * ✅ COLLECT ALL ERRORS: Analyzer continues after error, reports all issues
 * ✅ COMPLEX CHECKS: Can traverse AST multiple times if needed
 * ✅ MAINTAINABLE: All semantic logic in one place (semantic.c)
 * ✅ FOLLOWS REAL COMPILERS: GCC, Clang, LLVM all do this
 * 
 * REAL-WORLD EXAMPLE (GCC compiler pipeline):
 * 1. Lexer (flex) → tokens
 * 2. Parser (bison) → AST 
 * 3. Semantic analyzer (tree-check.c, tree-cfg.c) → checked AST
 * 4. Optimizer → optimized IR
 * 5. Code generator → assembly
 * 
 * Each phase is SEPARATE and FOCUSED on one task!
 * 
 * ============================================================================
 * PART 3: THE 6 SEMANTIC CHECKS - Detailed Explanation
 * ============================================================================
 * 
 * ----------------------------------------------------------------------------
 * CHECK 1: UNDECLARED VARIABLE USAGE
 * ----------------------------------------------------------------------------
 * 
 * TRIGGERED BY: NODE_IDENTIFIER (any variable reference like "x", "count")
 * 
 * WHAT IT CHECKS: Is this variable/function declared before use?
 * 
 * EXAMPLE CODE:
 *   int main() {
 *       x = 5;      // ❌ x never declared
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   Error at line 2: Undeclared identifier 'x'
 * 
 * HOW IT WORKS (check_identifier function):
 *   1. See identifier node "x" in assignment
 *   2. Call lookup("x") to search symbol table
 *   3. Symbol table has: main (function), no x variable
 *   4. lookup() returns NULL
 *   5. Report error with line number
 * 
 * WHY THIS MATTERS:
 * - Catches typos: "count" vs "cnt"
 * - Finds missing declarations
 * - Prevents using variables from wrong scope
 * 
 * ----------------------------------------------------------------------------
 * CHECK 2: REDECLARATION IN SAME SCOPE
 * ----------------------------------------------------------------------------
 * 
 * TRIGGERED BY: NODE_VAR_DECL (variable declaration like "int x;")
 * 
 * WHAT IT CHECKS: Is this variable already declared in CURRENT scope?
 * 
 * EXAMPLE CODE THAT FAILS:
 *   int main() {
 *       int x = 5;
 *       int x = 10;   // ❌ x already declared in this scope
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   Error at line 3: Variable 'x' already declared in this scope at line 2
 * 
 * EXAMPLE CODE THAT PASSES (shadowing):
 *   int x = 5;        // Global x
 *   int main() {
 *       int x = 10;   // ✓ Local x shadows global x (ALLOWED)
 *       return 0;
 *   }
 * 
 * HOW IT WORKS (check_var_decl function):
 *   1. See variable declaration "int x;"
 *   2. Call lookup_current_scope("x")    // NOTE: NOT lookup()!
 *   3. lookup_current_scope() only checks THIS scope level
 *   4. If found → error (redeclaration)
 *   5. If not found → OK, call declare_var() to add to table
 * 
 * WHY lookup_current_scope vs lookup:
 *   lookup("x")                    // Searches current + parent scopes
 *   lookup_current_scope("x")      // Only searches current scope
 * 
 * Shadowing is LEGAL in C:
 *   int x = 1;        // Global
 *   void foo() {
 *       int x = 2;    // ✓ Hides global x
 *       {
 *           int x = 3; // ✓ Hides function's x
 *       }
 *   }
 * 
 * ----------------------------------------------------------------------------
 * CHECK 3: TYPE MISMATCH IN BINARY OPERATIONS
 * ----------------------------------------------------------------------------
 * 
 * TRIGGERED BY: NODE_BINARY_OP (+, -, *, /, <, >, ==, etc.)
 * 
 * WHAT IT CHECKS: Are operand types compatible? Warn about conversions.
 * 
 * EXAMPLE CODE:
 *   int main() {
 *       int x;
 *       x = 5 + 3.14;   // ⚠️ int + float requires conversion
 *       return 0;
 *   }
 * 
 * WARNING MESSAGE:
 *   Warning at line 3: Implicit conversion in binary operation '+' between int and float
 *   Warning at line 3: Implicit conversion in assignment from float to int
 * 
 * HOW IT WORKS (check_binary_op function):
 *   1. See binary op: 5 + 3.14
 *   2. Recursively check left operand:  check_expr(5) → TYPE_INT
 *   3. Recursively check right operand: check_expr(3.14) → TYPE_FLOAT
 *   4. Call types_compatible(INT, FLOAT) → returns 1 (yes, compatible)
 *   5. But types differ, so warn about implicit conversion
 *   6. Determine result type: get_binary_result_type(INT, FLOAT, '+') → FLOAT
 *   7. Return FLOAT as expression type
 * 
 * TYPE PROMOTION RULES (like C language):
 *   int + int = int
 *   float + float = float
 *   int + float = float      // int promoted to float
 *   float + int = float      // int promoted to float
 *   
 *   Comparisons (<, >, ==, !=) always return int (0 or 1)
 *   Logical ops (&&, ||) always return int (boolean)
 * 
 * WHY WE WARN:
 * - float → int loses precision (3.14 becomes 3)
 * - int → float is safe but user should know
 * - Helps catch accidental type mismatches
 * 
 * ----------------------------------------------------------------------------
 * CHECK 4: FUNCTION CALL ARGUMENT COUNT MISMATCH
 * ----------------------------------------------------------------------------
 * 
 * TRIGGERED BY: NODE_FUNC_CALL (function call like "add(5, 3)")
 * 
 * WHAT IT CHECKS:
 * - Does function exist?
 * - Correct number of arguments?
 * - Do argument types match parameter types?
 * 
 * EXAMPLE CODE:
 *   int add(int a, int b) {
 *       return a + b;
 *   }
 *   
 *   int main() {
 *       int x;
 *       x = add(5);     // ❌ add expects 2 args, got 1
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   Error at line 7: Function 'add' expects 2 arguments but got 1
 * 
 * TYPE MISMATCH EXAMPLE:
 *   int foo(int x) { return x * 2; }
 *   
 *   int main() {
 *       int result;
 *       result = foo(3.14);   // ⚠️ Passing float to int parameter
 *       return 0;
 *   }
 * 
 * WARNING MESSAGE:
 *   Warning at line 5: Argument 1 implicit conversion in call to 'foo': from float to int
 * 
 * HOW IT WORKS (check_func_call function):
 *   1. See function call: add(5)
 *   2. lookup("add") in symbol table
 *   3. Found! Symbol has:
 *      - symbol_type = SYM_FUNC
 *      - param_count = 2
 *      - param_types = [TYPE_INT, TYPE_INT]
 *   4. Count actual arguments: 1
 *   5. Compare: expected 2, got 1 → ERROR
 *   6. If counts match, check each argument type:
 *      for each argument:
 *          check_expr(arg) → get argument type
 *          compare with param_types[i]
 *          if mismatch → error or warning
 * 
 * SYMBOL TABLE STORES FUNCTION SIGNATURE:
 *   When we declare:  int add(int a, int b) { ... }
 *   
 *   Symbol table entry:
 *   {
 *       name: "add"
 *       symbol_type: SYM_FUNC
 *       data_type: TYPE_INT          // return type
 *       param_count: 2
 *       param_types: [TYPE_INT, TYPE_INT]
 *   }
 * 
 * ----------------------------------------------------------------------------
 * CHECK 5: RETURN TYPE MISMATCH
 * ----------------------------------------------------------------------------
 * 
 * TRIGGERED BY: NODE_RETURN_STMT (return statement)
 * 
 * WHAT IT CHECKS: Does return value type match function's return type?
 * 
 * EXAMPLE CODE:
 *   int getNumber() {
 *       float x;
 *       x = 3.14;
 *       return x;      // ⚠️ Returning float from int function
 *   }
 * 
 * WARNING MESSAGE:
 *   Warning at line 4: Returning float from function 'getNumber' that returns int
 * 
 * ERROR CASES:
 *   void foo() {
 *       return 5;      // ❌ Can't return value from void function
 *   }
 *   
 *   int bar() {
 *       return;        // ❌ Must return value from int function
 *   }
 * 
 * HOW IT WORKS (check_return_stmt function):
 *   Context tracking:
 *   - When we enter function, store its return type in SemanticContext
 *   - ctx->current_func_return_type = TYPE_INT (for getNumber)
 *   - ctx->current_func_name = "getNumber"
 *   
 *   When we see return statement:
 *   1. Check if return has value or not
 *   2. If void function + has value → ERROR
 *   3. If non-void function + no value → ERROR
 *   4. If has value:
 *      - check_expr(return_value) → get type
 *      - Compare with ctx->current_func_return_type
 *      - If mismatch → error or warning
 * 
 * CONTEXT STRUCTURE:
 *   typedef struct {
 *       DataType current_func_return_type;  // What function should return
 *       char *current_func_name;            // For error messages
 *       int error_count;
 *       int warning_count;
 *   } SemanticContext;
 * 
 * This context is passed down the AST traversal so return statements
 * always know which function they're in!
 * 
 * ----------------------------------------------------------------------------
 * CHECK 6: ARRAY INDEX MUST BE INTEGER
 * ----------------------------------------------------------------------------
 * 
 * TRIGGERED BY: Array subscript operation (when implemented)
 * 
 * WHAT IT CHECKS: Array indices must be integers, not float
 * 
 * EXAMPLE CODE:
 *   int main() {
 *       int arr[10];
 *       float idx;
 *       idx = 3.5;
 *       arr[idx] = 1;   // ❌ Array index must be int
 *       return 0;
 *   }
 * 
 * ERROR MESSAGE:
 *   Error at line 5: Array index must be of type int, got float
 * 
 * WHY THIS MATTERS:
 * - Array index is memory offset: arr[3] = *(arr + 3 * sizeof(int))
 * - Can't have arr[3.5] - what's the 3.5-th element?
 * - C standard requires integer index
 * 
 * NOTE: In our simplified TinyC, full array subscripting may not be
 * implemented yet. This check shows the concept. To fully implement:
 * 1. Add NODE_ARRAY_ACCESS to ast.h
 * 2. Add grammar rule:  primary_expr: IDENTIFIER '[' expression ']'
 * 3. Check index expression type in semantic analyzer
 * 
 * ============================================================================
 * PART 4: ARCHITECTURE - How Semantic Analyzer Works
 * ============================================================================
 * 
 * DATA STRUCTURES:
 * ----------------------------------------------------------------------------
 * 1. SemanticContext - tracks analysis state
 *    - Error/warning counts
 *    - Current function context (for return type checking)
 * 
 * 2. Symbol Table - tracks all declarations
 *    - Built incrementally as we walk AST
 *    - Scope stack for nested scopes
 * 
 * VISITOR PATTERN:
 * ----------------------------------------------------------------------------
 * We "visit" each AST node and perform appropriate checks:
 * 
 * analyze_semantic(root)
 *   └─> check_program(root)
 *         └─> for each child:
 *               check_decl(decl)
 *                 └─> if VAR_DECL: check_var_decl()
 *                 └─> if FUNC_DECL: 
 *                       - Check redeclaration
 *                       - declare_func() → add to symbol table
 *                       - scope_push() → enter function scope
 *                       - Declare parameters
 *                       - check_stmt(body)
 *                       - scope_pop() → exit function scope
 * 
 * check_stmt(stmt)
 *   └─> if COMPOUND_STMT: check each statement
 *   └─> if IF_STMT: check condition + branches
 *   └─> if RETURN_STMT: check_return_stmt()
 *   └─> if EXPR_STMT: check_expr()
 * 
 * check_expr(expr)
 *   └─> if IDENTIFIER: check_identifier() → lookup symbol table
 *   └─> if BINARY_OP: check_binary_op() → check operands, determine result type
 *   └─> if FUNC_CALL: check_func_call() → check arg count and types
 *   └─> if INT_LITERAL: return TYPE_INT
 *   └─> if FLOAT_LITERAL: return TYPE_FLOAT
 * 
 * TYPE PROPAGATION:
 * ----------------------------------------------------------------------------
 * Expressions return their type so parent can check compatibility:
 * 
 * Example: x = 5 + 3.14
 * 
 * check_expr(ASSIGN)
 *   └─> check_expr(x) → lookup("x") → TYPE_INT
 *   └─> check_expr(BINARY_OP +)
 *         └─> check_expr(5) → TYPE_INT
 *         └─> check_expr(3.14) → TYPE_FLOAT
 *         └─> get_binary_result_type(INT, FLOAT, '+') → TYPE_FLOAT
 *         └─> WARN: implicit conversion
 *         └─> return TYPE_FLOAT
 *   └─> Assignment: INT = FLOAT → WARN: implicit conversion
 * 
 * Type flows UP the tree from leaves to root!
 * 
 * SYMBOL TABLE BUILDING:
 * ----------------------------------------------------------------------------
 * As we walk AST, we build symbol table:
 * 
 * 1. See VAR_DECL:
 *    - Check not already declared
 *    - Call declare_var() → add to current scope
 * 
 * 2. See FUNC_DECL:
 *    - Check not already declared
 *    - Call declare_func() → add to global scope
 *    - Push new scope for function body
 *    - Declare parameters in function scope
 *    - Check function body
 *    - Pop function scope
 * 
 * Scopes form a stack:
 *   Global Scope
 *     └─> Function Scope (for function foo)
 *           └─> Block Scope (for { } block)
 * 
 * `lookup()` searches from current scope up to global
 * `lookup_current_scope()` only searches current scope
 * 
 * ============================================================================
 * PART 5: TESTING - Example Test Cases
 * ============================================================================
 * 
 * TEST 1: Undeclared Variable
 * ----------------------------------------------------------------------------
 * File: test_sem_undeclared.tc
 * 
 *   int main() {
 *       int x;
 *       x = 10;      // OK
 *       z = 5;       // ERROR - z never declared
 *       return 0;
 *   }
 * 
 * Expected Output:
 *   Error at line 4: Undeclared identifier 'z'
 *   Semantic Analysis Complete:
 *     Errors: 1
 *     Warnings: 0
 *   ❌ Semantic analysis failed with 1 error(s)
 * 
 * TEST 2: Type Mismatch
 * ----------------------------------------------------------------------------
 * File: test_sem_type.tc
 * 
 *   int main() {
 *       int x;
 *       float y;
 *       x = 5;
 *       y = 3.14;
 *       x = x + y;    // WARNING - int + float
 *       return 0;
 *   }
 * 
 * Expected Output:
 *   Warning at line 6: Implicit conversion in binary operation '+' between int and float
 *   Warning at line 6: Implicit conversion in assignment from float to int
 *   Semantic Analysis Complete:
 *     Errors: 0
 *     Warnings: 2
 *   ⚠️ Semantic analysis passed with 2 warning(s)
 * 
 * TEST 3: Function Argument Mismatch
 * ----------------------------------------------------------------------------
 * File: test_sem_argcount.tc
 * 
 *   int add(int a, int b) {
 *       int result;
 *       result = a + b;
 *       return result;
 *   }
 *   
 *   int main() {
 *       int x;
 *       x = add(5);    // ERROR - add needs 2 args
 *       return 0;
 *   }
 * 
 * Expected Output:
 *   Error at line 9: Function 'add' expects 2 arguments but got 1
 *   Semantic Analysis Complete:
 *     Errors: 1
 *     Warnings: 0
 *   ❌ Semantic analysis failed with 1 error(s)
 * 
 * TEST 4: Valid Code (No Errors)
 * ----------------------------------------------------------------------------
 * File: test_sem_valid.tc
 * 
 *   int add(int a, int b) {
 *       int sum;
 *       sum = a + b;
 *       return sum;
 *   }
 *   
 *   int main() {
 *       int x;
 *       int y;
 *       int result;
 *       
 *       x = 10;
 *       y = 20;
 *       result = add(x, y);
 *       
 *       return 0;
 *   }
 * 
 * Expected Output:
 *   Semantic Analysis Complete:
 *     Errors: 0
 *     Warnings: 0
 *   ✅ Semantic analysis passed with no errors or warnings
 *   ✅ Compilation successful!
 * 
 * ============================================================================
 * PART 6: INTERVIEW PREP - Common Questions
 * ============================================================================
 * 
 * Q1: What's the difference between syntax and semantic errors?
 * A: Syntax errors violate grammar rules (can't build AST). Semantic errors
 *    have valid syntax but invalid meaning (undeclared variables, type mismatches).
 * 
 * Q2: Why do semantic analysis as a separate pass?
 * A: Clean separation of concerns. Parser focuses on structure, semantic
 *    analyzer on meaning. Easier to maintain, can collect all errors,
 *    allows complex checks that need full AST.
 * 
 * Q3: How does type checking work in expressions?
 * A: Bottom-up type propagation. Check leaf nodes (literals, identifiers),
 *    return their types. Parent nodes check child types for compatibility
 *    and compute result type.
 * 
 * Q4: What's the difference between lookup() and lookup_current_scope()?
 * A: lookup() searches entire scope chain (current + parents) - used for
 *    variable usage. lookup_current_scope() only checks current scope -
 *    used to detect redeclaration.
 * 
 * Q5: How do you track which function a return statement belongs to?
 * A: Use SemanticContext passed down AST traversal. When entering function,
 *    set ctx->current_func_return_type. Return statement uses this to check
 *    if return value type matches.
 * 
 * Q6: What's the time complexity of semantic analysis?
 * A: O(n) where n = nodes in AST. We visit each node once. Symbol table
 *    lookups are O(1) average with hash table.
 * 
 * Q7: How would you handle overloaded functions (same name, different params)?
 * A: Extend symbol table to store list of function signatures per name.
 *    On function call, match argument types to find correct overload.
 *    This is "function resolution" - done in C++, Java, etc.
 * 
 * Q8: What about implicit type conversions? Are they always allowed?
 * A: Depends on language design. C allows int ↔ float conversions (with warnings).
 *    Java is stricter. Key insight: warn about narrowing conversions (precision loss).
 * 
 * ============================================================================
 * IMPLEMENTATION FILES:
 * ============================================================================
 * 
 * src/semantic.h   - Semantic analyzer interface, data structures
 * src/semantic.c   - All check functions, main analysis logic
 * src/parser.y     - Now ONLY builds AST (no semantic checks)
 * src/main.c       - Calls analyze_semantic() after parsing
 * 
 * tests/test_sem_undeclared.tc  - Tests undeclared identifier detection
 * tests/test_sem_redecl.tc      - Tests redeclaration detection
 * tests/test_sem_type.tc        - Tests type mismatch warnings
 * tests/test_sem_argcount.tc    - Tests function argument checking
 * tests/test_sem_return.tc      - Tests return type checking
 * tests/test_sem_valid.tc       - Valid code with no errors
 * 
 * ============================================================================
 * END OF DOCUMENTATION
 * ============================================================================
 */
