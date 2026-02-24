/*
 * SYMBOL TABLE - Implementation
 * 
 * This file implements the symbol table functions declared in symtable.h.
 * 
 * Key operations:
 * - Hash table with chaining for collision resolution
 * - Scope stack for nested scopes
 * - Symbol lookup with scope chain walking
 * - Redeclaration error checking
 */

#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Global Variables
 * ============================================================================ */

Scope *current_scope = NULL;  /* Top of scope stack */
Scope *global_scope = NULL;   /* Global scope (never popped) */

/* ============================================================================
 * Hash Function
 * 
 * Converts a string (variable name) to an index in the hash table.
 * 
 * Algorithm: Polynomial rolling hash
 * - hash = 0
 * - for each character c:
 *     hash = hash * 31 + c
 * - return hash % table_size
 * 
 * Why 31?
 * - Prime number → better distribution (fewer collisions)
 * - Small enough for fast computation
 * - Can be optimized by compiler: 31*x = (x << 5) - x
 * 
 * Example:
 *   hash("x")  = (0 * 31 + 'x') % 128 = 120
 *   hash("ab") = ((0 * 31 + 'a') * 31 + 'b') % 128 = 33
 * 
 * Time Complexity: O(n) where n = string length
 * ============================================================================ */

static unsigned int hash(const char *str) {
    unsigned int hash_value = 0;
    
    while (*str) {
        hash_value = hash_value * 31 + (*str);
        str++;
    }
    
    return hash_value % HASH_TABLE_SIZE;
}

/* ============================================================================
 * Initialization and Cleanup
 * ============================================================================ */

void init_symtable() {
    current_scope = NULL;
    global_scope = NULL;
}

void cleanup_symtable() {
    /* Pop all scopes */
    while (current_scope) {
        scope_pop();
    }
}

/* ============================================================================
 * Scope Management
 * ============================================================================ */

/*
 * Push new scope onto stack
 * 
 * Called when:
 * - Starting program (global scope)
 * - Entering function body
 * - Entering block { }
 * 
 * Creates new scope, links to parent, sets as current
 */
void scope_push() {
    Scope *new_scope = (Scope*)malloc(sizeof(Scope));
    if (!new_scope) {
        fprintf(stderr, "Error: Memory allocation failed for scope\n");
        exit(1);
    }
    
    /* Initialize hash table (all buckets empty) */
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        new_scope->buckets[i] = NULL;
    }
    
    /* Link to parent */
    new_scope->parent = current_scope;
    
    /* Set as current scope */
    current_scope = new_scope;
    
    /* Save global scope reference */
    if (!global_scope) {
        global_scope = new_scope;
    }
}

/*
 * Pop scope from stack
 * 
 * Called when:
 * - Exiting function body
 * - Exiting block }
 * 
 * Frees all symbols in this scope, then frees scope itself
 */
void scope_pop() {
    if (!current_scope) {
        fprintf(stderr, "Error: No scope to pop!\n");
        return;
    }
    
    Scope *old_scope = current_scope;
    current_scope = current_scope->parent;
    
    /* Free all symbols in this scope */
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        Symbol *sym = old_scope->buckets[i];
        while (sym) {
            Symbol *next = sym->next;
            
            /* Free symbol's data */
            free(sym->name);
            if (sym->symbol_type == SYM_FUNC && sym->param_types) {
                free(sym->param_types);
            }
            free(sym);
            
            sym = next;
        }
    }
    
    /* Free the scope */
    free(old_scope);
}

/* ============================================================================
 * Symbol Lookup
 * ============================================================================ */

/*
 * Lookup symbol in current scope only
 * 
 * Used for: Checking redeclaration errors
 * 
 * Example:
 *   int x;
 *   int x;  ← lookup_current_scope("x") finds it → error!
 * 
 * Time: O(k) where k = chain length at hash(name)
 */
Symbol* lookup_current_scope(const char *name) {
    if (!current_scope) {
        return NULL;
    }
    
    unsigned int index = hash(name);
    Symbol *sym = current_scope->buckets[index];
    
    /* Walk the chain at this bucket */
    while (sym) {
        if (strcmp(sym->name, name) == 0) {
            return sym;  /* Found! */
        }
        sym = sym->next;
    }
    
    return NULL;  /* Not in current scope */
}

/*
 * Lookup symbol with scope chain walking
 * 
 * Searches from current scope up to global scope
 * 
 * Example:
 *   Scope 0 (global): x = 1
 *   Scope 1 (func):   y = 2
 *   Scope 2 (block):  z = 3
 *   
 *   lookup("z") → Search scope 2 → Found!
 *   lookup("y") → Search scope 2 → Not found → Search scope 1 → Found!
 *   lookup("x") → Search all 3 scopes → Found in scope 0!
 *   lookup("w") → Search all 3 scopes → Not found → NULL
 * 
 * Time: O(d * k) where d = scope depth, k = avg chain length
 */
Symbol* lookup(const char *name) {
    Scope *scope = current_scope;
    
    /* Walk up the scope chain */
    while (scope) {
        unsigned int index = hash(name);
        Symbol *sym = scope->buckets[index];
        
        /* Search this scope's hash table */
        while (sym) {
            if (strcmp(sym->name, name) == 0) {
                return sym;  /* Found! */
            }
            sym = sym->next;
        }
        
        /* Not in this scope, try parent */
        scope = scope->parent;
    }
    
    return NULL;  /* Not found in any scope */
}

/* ============================================================================
 * Symbol Declaration
 * ============================================================================ */

/*
 * Declare a variable
 * 
 * Example: int x;
 * 
 * Steps:
 * 1. Check if already declared in current scope → error
 * 2. Create new Symbol
 * 3. Insert into current scope's hash table
 * 
 * Returns: 1 on success, 0 on error
 */
int declare_var(const char *name, DataType type, int line_num) {
    /* Check for redeclaration */
    if (lookup_current_scope(name)) {
        /* Don't print error here - semantic analyzer will handle it */
        /* fprintf(stderr, "Error at line %d: Variable '%s' already declared in this scope\n", 
                line_num, name); */
        return 0;
    }
    
    /* Create symbol */
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);  /* Copy string */
    sym->symbol_type = SYM_VAR;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    /* Insert at front of chain (O(1)) */
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;  /* Success */
}

/*
 * Declare an array
 * 
 * Example: int arr[10];
 * 
 * Same as declare_var but with is_array = 1 and array_size set
 */
int declare_array(const char *name, DataType type, int size, int line_num) {
    if (lookup_current_scope(name)) {
        /* Don't print error here - semantic analyzer will handle it */
        /* fprintf(stderr, "Error at line %d: Array '%s' already declared in this scope\n", 
                line_num, name); */
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_VAR;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 1;         /* Mark as array */
    sym->array_size = size;    /* Store size */
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

/*
 * Declare a function
 * 
 * Example: int foo(int a, float b);
 * 
 * Functions are always declared in global scope (in TinyC)
 * 
 * Stores:
 * - Return type (int, float, void, etc.)
 * - Parameter count
 * - Parameter types (for type checking function calls)
 */
int declare_func(const char *name, DataType return_type, 
                 DataType *param_types, int param_count, int line_num) {
    /* Check in global scope (functions can't be redeclared) */
    if (lookup_current_scope(name)) {
        /* Don't print error here - semantic analyzer will handle it */
        /* fprintf(stderr, "Error at line %d: Function '%s' already declared\n", 
                line_num, name); */
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_FUNC;
    sym->data_type = return_type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = param_count;
    
    /* Copy parameter types */
    if (param_count > 0) {
        sym->param_types = (DataType*)malloc(sizeof(DataType) * param_count);
        for (int i = 0; i < param_count; i++) {
            sym->param_types[i] = param_types[i];
        }
    } else {
        sym->param_types = NULL;
    }
    
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

/*
 * Declare a parameter
 * 
 * Parameters are just variables in the function's scope
 * Called after pushing function scope
 */
int declare_param(const char *name, DataType type, int line_num) {
    if (lookup_current_scope(name)) {
        fprintf(stderr, "Error at line %d: Parameter '%s' already declared\n", 
                line_num, name);
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_PARAM;  /* Mark as parameter */
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

/* ============================================================================
 * Debugging Functions
 * ============================================================================ */

/*
 * Print a single symbol
 */
void print_symbol(Symbol *sym) {
    printf("  %s: ", sym->name);
    
    if (sym->symbol_type == SYM_FUNC) {
        printf("function, returns %s", datatype_to_string(sym->data_type));
        printf(", %d param(s)", sym->param_count);
        if (sym->param_count > 0) {
            printf(" [");
            for (int i = 0; i < sym->param_count; i++) {
                printf("%s", datatype_to_string(sym->param_types[i]));
                if (i < sym->param_count - 1) printf(", ");
            }
            printf("]");
        }
    } else if (sym->is_array) {
        printf("array[%d] of %s", sym->array_size, datatype_to_string(sym->data_type));
    } else {
        printf("variable, type %s", datatype_to_string(sym->data_type));
        if (sym->symbol_type == SYM_PARAM) {
            printf(" (parameter)");
        }
    }
    
    printf(" (line %d)\n", sym->line_num);
}

/*
 * Print entire symbol table
 * 
 * Shows all scopes from current to global
 * Useful for debugging
 */
void print_symtable() {
    printf("\n=== Symbol Table ===\n");
    
    if (!current_scope) {
        printf("(empty - no scopes)\n\n");
        return;
    }
    
    int scope_num = 0;
    Scope *scope = current_scope;
    
    /* Walk up scope chain */
    while (scope) {
        if (scope == global_scope) {
            printf("\nScope %d (GLOBAL, parent: NULL):\n", scope_num);
        } else {
            printf("\nScope %d (parent: %p):\n", scope_num, (void*)scope->parent);
        }
        
        int count = 0;
        
        /* Print all symbols in this scope */
        for (int i = 0; i < HASH_TABLE_SIZE; i++) {
            Symbol *sym = scope->buckets[i];
            while (sym) {
                printf("  [bucket %d] ", i);
                print_symbol(sym);
                sym = sym->next;
                count++;
            }
        }
        
        if (count == 0) {
            printf("  (empty)\n");
        } else {
            printf("  Total: %d symbol(s)\n", count);
        }
        
        scope = scope->parent;
        scope_num++;
    }
    
    printf("\n");
}

