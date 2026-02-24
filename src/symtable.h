/*
 * SYMTABLE - Symbol Table
 * 
 * The symbol table tracks all variables, functions, and their types
 * during compilation. It's used for:
 * 
 * 1. Checking if a variable has been declared
 * 2. Type checking (is this operation valid?)
 * 3. Scope management (is this variable visible here?)
 * 4. Error detection (redeclaration, undefined variables)
 * 
 * Implementation: Hash table with chaining for collision resolution
 * 
 * Scoping: Stack of scopes (global, function, block)
 * - When entering a block: push new scope
 * - When leaving a block: pop scope
 * - Lookup walks from current scope up to global scope
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "ast.h"

/* ============================================================================
 * Hash Table Configuration
 * ============================================================================ */

#define HASH_TABLE_SIZE 128

/* ============================================================================
 * Symbol Types
 * ============================================================================ */

typedef enum {
    SYM_VAR,      /* Variable (int x;) */
    SYM_FUNC,     /* Function (int foo() {...}) */
    SYM_PARAM     /* Function parameter (appears in function signature) */
} SymbolType;

/* ============================================================================
 * Symbol Structure
 * 
 * Stores all information about a declared identifier:
 * - Name (e.g., "count", "factorial")
 * - Type (variable, function, or parameter)
 * - Data type (int, float, char, void)
 * - Line number where declared (for error messages)
 * - Array information (if applicable)
 * - Function information (return type, parameters)
 * ============================================================================ */

typedef struct Symbol {
    /* Basic information */
    char *name;              /* Identifier name (e.g., "x") */
    SymbolType symbol_type;  /* Variable, function, or parameter */
    DataType data_type;      /* int, float, char, void */
    int line_num;            /* Where declared (for error messages) */
    
    /* For variables */
    int is_array;            /* 1 if array, 0 if scalar variable */
    int array_size;          /* Size if array (e.g., arr[10] → 10) */
    
    /* For functions */
    int param_count;         /* Number of parameters */
    DataType *param_types;   /* Array of parameter types */
    
    /* For hash table chaining */
    struct Symbol *next;     /* Next symbol in chain (collision resolution) */
} Symbol;

/* ============================================================================
 * Scope Structure
 * 
 * Each scope maintains:
 * - A hash table of symbols declared in this scope
 * - A pointer to the parent scope (NULL for global scope)
 * 
 * Example scope chain:
 *   Global Scope (parent: NULL)
 *     └─> Function Scope (parent: Global)
 *           └─> Block Scope (parent: Function)
 * ============================================================================ */

typedef struct Scope {
    Symbol *buckets[HASH_TABLE_SIZE];  /* Hash table (array of chains) */
    struct Scope *parent;               /* Parent scope (NULL for global) */
} Scope;

/* ============================================================================
 * Global Variables
 * ============================================================================ */

extern Scope *current_scope;  /* Current scope (top of stack) */
extern Scope *global_scope;   /* Global scope (never popped) */

/* ============================================================================
 * Initialization
 * ============================================================================ */

/* Initialize symbol table system */
void init_symtable();

/* Clean up all scopes and symbols */
void cleanup_symtable();

/* ============================================================================
 * Scope Management
 * ============================================================================ */

/* Push new scope onto stack (call on '{') */
void scope_push();

/* Pop scope from stack (call on '}') */
void scope_pop();

/* ============================================================================
 * Symbol Declaration
 * 
 * These functions:
 * - Check for redeclaration in current scope
 * - Create new symbol
 * - Insert into current scope's hash table
 * - Return 1 on success, 0 on error
 * ============================================================================ */

/* Declare a variable: int x; */
int declare_var(const char *name, DataType type, int line_num);

/* Declare an array: int arr[10]; */
int declare_array(const char *name, DataType type, int size, int line_num);

/* Declare a function: int foo(int a, float b); */
int declare_func(const char *name, DataType return_type, 
                 DataType *param_types, int param_count, int line_num);

/* Declare a parameter (used internally when processing function declarations) */
int declare_param(const char *name, DataType type, int line_num);

/* ============================================================================
 * Symbol Lookup
 * ============================================================================ */

/* Lookup symbol, searching from current scope up to global scope */
Symbol* lookup(const char *name);

/* Lookup symbol in current scope only (for redeclaration checking) */
Symbol* lookup_current_scope(const char *name);

/* ============================================================================
 * Debugging
 * ============================================================================ */

/* Print entire symbol table (all scopes) */
void print_symtable();

/* Print a single symbol */
void print_symbol(Symbol *sym);

#endif /* SYMTABLE_H */
