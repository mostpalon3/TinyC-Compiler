# Step 5: Symbol Table - Tracking Variables and Functions

## Table of Contents
1. [What is a Symbol Table?](#what-is-a-symbol-table)
2. [Hash Tables Explained](#hash-tables-explained)
3. [Scopes Explained](#scopes-explained)
4. [Implementation](#implementation)
5. [Integration with Parser](#integration-with-parser)
6. [Time Complexity Analysis](#time-complexity-analysis)

---

## What is a Symbol Table?

### The Problem

Consider this code:
```c
int x;
int x;  // ← ERROR! Already declared!

int foo() {
    int y;
    return y + z;  // ← ERROR! 'z' not declared!
}
```

**Questions the compiler must answer:**
- Has this variable been declared before?
- What type does this variable have?
- Is this variable in scope (visible here)?
- For functions: how many parameters? What types?

**Solution:** **Symbol Table** - a data structure that tracks all declared identifiers!

### What Information Do We Store?

For each symbol (variable/function), we need:

| Field | Purpose | Example |
|-------|---------|---------|
| `name` | Identifier | `"count"` |
| `symbol_type` | Variable, function, or parameter | `SYM_VAR` |
| `data_type` | Return/value type | `TYPE_INT` |
| `line_num` | Where declared (for errors) | `5` |
| `is_array` | Array or scalar | `true` |
| `array_size` | Size if array | `10` |
| `param_count` | For functions | `2` |
| `param_types` | For functions | `[TYPE_INT, TYPE_FLOAT]` |

### Why Compilers Need Symbol Tables

**1. Error Detection**
```c
int x;
int x;  // ← Redeclaration error!

int a = b;  // ← 'b' undeclared error!
```

**2. Type Checking**
```c
int x = 5;
float y = 3.14;

x = y;  // ← Warning: implicit conversion!
```

**3. Scope Management**
```c
int x = 1;      // Global x

void foo() {
    int x = 2;  // Local x (shadows global)
    printf("%d", x);  // Prints 2, not 1!
}
```

**4. Code Generation**
- Where is this variable stored? (register? stack? memory address?)
- How much space to allocate?

---

## Hash Tables Explained

### The Array Lookup Problem

**Problem:** How to quickly find if `"count"` is in the symbol table?

**Naive approach:** Array of symbols
```c
Symbol symbols[1000];
int symbol_count = 0;

// To find "count":
for (int i = 0; i < symbol_count; i++) {
    if (strcmp(symbols[i].name, "count") == 0) {
        return &symbols[i];  // Found!
    }
}
// Time: O(n) - slow for large programs!
```

### Hash Table: The Magic Trick

**Idea:** Use the **name itself** to compute an **index** (position) in the array!

**Example:**
```
"x"     → hash("x") = 120    → array[120]
"count" → hash("count") = 67 → array[67]
"sum"   → hash("sum") = 203  → array[203]
```

**Time:** O(1) on average! 🚀

### Simple Analogy: The Library

**Traditional Library (Linear Search):**
- Books stored in order they were added
- To find "Harry Potter": walk through every book (slow!)

**Library with Dewey Decimal System (Hash Table):**
- Fiction = 800s, Science = 500s, History = 900s
- Book title → compute number → go to shelf
- Find "Harry Potter" instantly (fast!)

**Hash function** = "Dewey Decimal System for variable names"

### Hash Function Implementation

```c
unsigned int hash(const char *str) {
    unsigned int hash_value = 0;
    
    while (*str) {
        hash_value = hash_value * 31 + (*str);
        str++;
    }
    
    return hash_value % HASH_TABLE_SIZE;
}
```

**Example:**
```
"x" → (0 * 31 + 'x') % 128 = 120

"ab" → ((0 * 31 + 'a') * 31 + 'b') % 128
     = (97 * 31 + 98) % 128
     = 3105 % 128
     = 33
```

**Why multiply by 31?**
- Prime number → better distribution (fewer collisions)
- Easy to compute: `31 * x = (x << 5) - x` (compiler optimization)

### The Collision Problem

**Problem:** Two different names might hash to the same index!

```
hash("x")   = 120
hash("foo") = 120  ← COLLISION!
```

**Can't avoid collisions** (infinite names, finite array indices).

**Solution:** **Chaining** - each array slot stores a **linked list**

### Chaining Visualization

```
Hash Table (size = 8):

Index 0: NULL
Index 1: ["x"] → ["foo"] → NULL
Index 2: NULL
Index 3: ["count"] → NULL
Index 4: NULL
Index 5: ["sum"] → ["result"] → ["temp"] → NULL
Index 6: NULL
Index 7: ["y"] → NULL
```

**Operations:**

**Insert `"x"`:**
1. Compute hash("x") = 1
2. Go to array[1]
3. Add new node to the linked list

**Lookup `"sum"`:**
1. Compute hash("sum") = 5
2. Go to array[5]
3. Walk the linked list: "sum" → "result" → found "sum"!

**Delete `"result"`:**
1. Compute hash("result") = 5
2. Go to array[5]
3. Walk the list, remove "result" node

### Hash Table in C

```c
#define HASH_TABLE_SIZE 128

typedef struct Symbol {
    char *name;
    DataType data_type;
    /* ... other fields ... */
    
    struct Symbol *next;  // For chaining!
} Symbol;

typedef struct {
    Symbol *buckets[HASH_TABLE_SIZE];  // Array of linked list heads
} HashTable;

// Initialize
HashTable *create_hash_table() {
    HashTable *table = malloc(sizeof(HashTable));
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        table->buckets[i] = NULL;  // Empty lists
    }
    return table;
}

// Insert
void hash_table_insert(HashTable *table, Symbol *symbol) {
    unsigned int index = hash(symbol->name);
    
    // Add to front of linked list (O(1))
    symbol->next = table->buckets[index];
    table->buckets[index] = symbol;
}

// Lookup
Symbol* hash_table_lookup(HashTable *table, const char *name) {
    unsigned int index = hash(name);
    
    // Walk the linked list
    Symbol *current = table->buckets[index];
    while (current) {
        if (strcmp(current->name, name) == 0) {
            return current;  // Found!
        }
        current = current->next;
    }
    
    return NULL;  // Not found
}
```

---

## Scopes Explained

### What is a Scope?

**Scope** = region of code where a variable is **visible** and can be used.

### Scope Rules in C

1. **Global scope:** Outside all functions
2. **Function scope:** Inside a function
3. **Block scope:** Inside `{ }` braces

### Example: Nested Scopes

```c
int x = 1;              // Global scope (scope 0)

void foo() {            // Function scope (scope 1)
    int x = 2;          // Shadows global x
    
    printf("%d", x);    // Prints 2 (local x)
    
    {                   // Block scope (scope 2)
        int x = 3;      // Shadows function's x
        int y = 4;      
        
        printf("%d", x);  // Prints 3 (block's x)
        printf("%d", y);  // Prints 4
    }
    
    // printf("%d", y);  // ERROR! y not in scope
    printf("%d", x);    // Prints 2 (function's x)
}

int main() {
    printf("%d", x);    // Prints 1 (global x)
    foo();
}
```

**Output:**
```
1
2
3
4
2
```

### Scope Visualization

```
SCOPE 0 (Global):
  x = 1

SCOPE 1 (foo function):   ← parent: SCOPE 0
  x = 2  (shadows global x)
  
  SCOPE 2 (inner block):  ← parent: SCOPE 1
    x = 3  (shadows function x)
    y = 4
```

### Scope Stack

**When entering a block `{`:** Push new scope onto stack

**When leaving a block `}`:** Pop scope from stack

**Example:**
```c
int x = 1;          // Scope stack: [Global]

void foo() {        // Push: [Global, foo]
    int y = 2;
    
    {               // Push: [Global, foo, block1]
        int z = 3;
    }               // Pop:  [Global, foo]
    
    {               // Push: [Global, foo, block2]
        int w = 4;
    }               // Pop:  [Global, foo]
    
}                   // Pop:  [Global]
```

### Variable Lookup with Scope Chain

**Rule:** Search current scope first, then parent, then grandparent, etc.

**Example:**
```c
int x = 1;          // Global

void foo() {
    int y = 2;      // Local
    
    printf("%d", y);  // Lookup "y":
                      // 1. Current scope (foo) → Found! Return y=2
    
    printf("%d", x);  // Lookup "x":
                      // 1. Current scope (foo) → Not found
                      // 2. Parent scope (global) → Found! Return x=1
    
    printf("%d", z);  // Lookup "z":
                      // 1. Current scope (foo) → Not found
                      // 2. Parent scope (global) → Not found
                      // → ERROR: Undeclared!
}
```

### Shadowing

**Shadowing:** Inner scope variable "hides" outer scope variable with same name.

```c
int x = 1;          // Global x

void foo() {
    int x = 2;      // Local x (shadows global)
    
    printf("%d", x);  // Prints 2
    // The global x=1 is still there, just hidden!
}

printf("%d", x);    // Prints 1 (global x visible again)
```

---

## Implementation

### Data Structures

#### Symbol Struct

```c
typedef enum {
    SYM_VAR,      // Variable
    SYM_FUNC,     // Function
    SYM_PARAM     // Function parameter
} SymbolType;

typedef struct Symbol {
    char *name;              // Identifier name
    SymbolType symbol_type;  // Variable, function, or parameter
    DataType data_type;      // int, float, char, void
    int line_num;            // Where declared (for error messages)
    
    /* For variables */
    int is_array;            // 1 if array, 0 if scalar
    int array_size;          // Size if array
    
    /* For functions */
    int param_count;         // Number of parameters
    DataType *param_types;   // Array of parameter types
    
    /* For hash table chaining */
    struct Symbol *next;     // Next symbol in chain
} Symbol;
```

#### Scope Struct

```c
#define HASH_TABLE_SIZE 128

typedef struct Scope {
    Symbol *buckets[HASH_TABLE_SIZE];  // Hash table
    struct Scope *parent;               // Parent scope (NULL for global)
} Scope;
```

#### Global State

```c
Scope *current_scope = NULL;  // Current scope (top of stack)
Scope *global_scope = NULL;   // Global scope (never popped)
```

### Core Functions

#### 1. Scope Management

```c
/* Create new scope and push onto stack */
void scope_push() {
    Scope *new_scope = (Scope*)malloc(sizeof(Scope));
    
    // Initialize hash table
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        new_scope->buckets[i] = NULL;
    }
    
    // Link to parent
    new_scope->parent = current_scope;
    current_scope = new_scope;
    
    // Save global scope
    if (!global_scope) {
        global_scope = new_scope;
    }
}

/* Pop scope from stack and free memory */
void scope_pop() {
    if (!current_scope) {
        fprintf(stderr, "Error: No scope to pop!\n");
        return;
    }
    
    Scope *old_scope = current_scope;
    current_scope = current_scope->parent;
    
    // Free all symbols in this scope
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        Symbol *sym = old_scope->buckets[i];
        while (sym) {
            Symbol *next = sym->next;
            free(sym->name);
            if (sym->symbol_type == SYM_FUNC) {
                free(sym->param_types);
            }
            free(sym);
            sym = next;
        }
    }
    
    free(old_scope);
}
```

#### 2. Hash Function

```c
unsigned int hash(const char *str) {
    unsigned int hash_value = 0;
    
    while (*str) {
        hash_value = hash_value * 31 + (*str);
        str++;
    }
    
    return hash_value % HASH_TABLE_SIZE;
}
```

#### 3. Lookup (with scope chain walking)

```c
Symbol* lookup(const char *name) {
    Scope *scope = current_scope;
    
    // Walk up the scope chain
    while (scope) {
        unsigned int index = hash(name);
        
        // Search this scope's hash table
        Symbol *sym = scope->buckets[index];
        while (sym) {
            if (strcmp(sym->name, name) == 0) {
                return sym;  // Found!
            }
            sym = sym->next;
        }
        
        // Not in this scope, try parent
        scope = scope->parent;
    }
    
    return NULL;  // Not found in any scope
}
```

#### 4. Lookup in Current Scope Only

```c
Symbol* lookup_current_scope(const char *name) {
    if (!current_scope) return NULL;
    
    unsigned int index = hash(name);
    Symbol *sym = current_scope->buckets[index];
    
    while (sym) {
        if (strcmp(sym->name, name) == 0) {
            return sym;
        }
        sym = sym->next;
    }
    
    return NULL;
}
```

#### 5. Declare Variable

```c
int declare_var(const char *name, DataType type, int line_num) {
    // Check for redeclaration in current scope
    if (lookup_current_scope(name)) {
        fprintf(stderr, "Error at line %d: Variable '%s' already declared in this scope\n", 
                line_num, name);
        return 0;  // Failure
    }
    
    // Create symbol
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_VAR;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    // Insert into current scope's hash table
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;  // Success
}
```

#### 6. Declare Array

```c
int declare_array(const char *name, DataType type, int size, int line_num) {
    if (lookup_current_scope(name)) {
        fprintf(stderr, "Error at line %d: Array '%s' already declared in this scope\n", 
                line_num, name);
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_VAR;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 1;              // Mark as array
    sym->array_size = size;         // Store size
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}
```

#### 7. Declare Function

```c
int declare_func(const char *name, DataType return_type, 
                 DataType *param_types, int param_count, int line_num) {
    // Functions are always in global scope
    if (lookup_current_scope(name)) {
        fprintf(stderr, "Error at line %d: Function '%s' already declared\n", 
                line_num, name);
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
    
    // Copy parameter types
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
```

#### 8. Debug Print

```c
void print_symtable() {
    printf("\n=== Symbol Table ===\n");
    
    int scope_num = 0;
    Scope *scope = current_scope;
    
    // Print from current scope up to global
    while (scope) {
        printf("\nScope %d (parent: %p):\n", scope_num, (void*)scope->parent);
        
        int count = 0;
        for (int i = 0; i < HASH_TABLE_SIZE; i++) {
            Symbol *sym = scope->buckets[i];
            while (sym) {
                printf("  [%d] %s: ", i, sym->name);
                
                if (sym->symbol_type == SYM_FUNC) {
                    printf("function, returns %s, %d params\n", 
                           datatype_to_string(sym->data_type), 
                           sym->param_count);
                } else if (sym->is_array) {
                    printf("array[%d] of %s\n", 
                           sym->array_size,
                           datatype_to_string(sym->data_type));
                } else {
                    printf("variable, type %s\n", 
                           datatype_to_string(sym->data_type));
                }
                
                sym = sym->next;
                count++;
            }
        }
        
        if (count == 0) {
            printf("  (empty)\n");
        }
        
        scope = scope->parent;
        scope_num++;
    }
    
    printf("\n");
}
```

---

## Integration with Parser

### Where to Call scope_push() and scope_pop()

**Rule:** 
- `scope_push()` when entering a block `{`
- `scope_pop()` when leaving a block `}`

### Modified parser.y

```yacc
%{
#include "symtable.h"
%}

%%

/* Initialize symbol table at program start */
program:
    { scope_push(); /* Global scope */ }
    declaration_list
    {
        $$ = make_program_node($2->children, $2->child_count);
        ast_root = $$;
        printf("Parsing successful!\n");
        print_symtable();  // Debug: show symbol table
    }
;

/* Declare variables */
var_declaration:
    type_specifier IDENTIFIER ';'
    {
        if (!declare_var($2, $1, yylineno)) {
            YYERROR;  // Stop parsing on error
        }
        $$ = make_var_decl_node($1, $2, NULL, yylineno);
    }
    | type_specifier IDENTIFIER '[' NUMBER ']' ';'
    {
        if (!declare_array($2, $1, $4, yylineno)) {
            YYERROR;
        }
        ASTNode *size_node = make_int_node($4, yylineno);
        $$ = make_var_decl_node($1, $2, size_node, yylineno);
    }
;

/* Declare functions */
func_declaration:
    type_specifier IDENTIFIER '(' param_list ')'
    {
        /* Extract parameter types */
        int param_count = $4 ? $4->child_count : 0;
        DataType *param_types = NULL;
        
        if (param_count > 0) {
            param_types = (DataType*)malloc(sizeof(DataType) * param_count);
            for (int i = 0; i < param_count; i++) {
                param_types[i] = $4->children[i]->data_type;
            }
        }
        
        /* Declare function in symbol table */
        if (!declare_func($2, $1, param_types, param_count, yylineno)) {
            free(param_types);
            YYERROR;
        }
        
        free(param_types);
        scope_push();  /* Function scope */
        
        /* Declare parameters as variables in function scope */
        for (int i = 0; $4 && i < $4->child_count; i++) {
            ASTNode *param = $4->children[i];
            declare_var(param->data.string_value, param->data_type, param->line_num);
        }
    }
    compound_stmt
    {
        int param_count = $4 ? $4->child_count : 0;
        ASTNode **params = $4 ? $4->children : NULL;
        $$ = make_func_decl_node($1, $2, params, param_count, $7, yylineno);
        
        if ($4) {
            free($4);
        }
        
        scope_pop();  /* Exit function scope */
    }
;

/* Compound statement (blocks) */
compound_stmt:
    '{' 
        { scope_push(); /* Block scope */ }
    '}'
        {
            $$ = make_compound_stmt_node(NULL, 0, yylineno);
            scope_pop();
        }
    | '{' 
        { scope_push(); /* Block scope */ }
      stmt_list 
      '}'
        {
            $$ = make_compound_stmt_node($3->children, $3->child_count, yylineno);
            free($3);
            scope_pop();
        }
;

/* Check if identifier is declared */
primary_expr:
    IDENTIFIER
        {
            Symbol *sym = lookup($1);
            if (!sym) {
                fprintf(stderr, "Error at line %d: Undeclared identifier '%s'\n", 
                        yylineno, $1);
                YYERROR;
            }
            $$ = make_identifier_node($1, yylineno);
            $$->data_type = sym->data_type;  // Set type from symbol table
        }
    | NUMBER
        { $$ = make_int_node($1, yylineno); }
    | FLOAT_LITERAL
        { $$ = make_float_node($1, yylineno); }
    | '(' expression ')'
        { $$ = $2; }
;
```

### Key Integration Points

1. **Program start:** `scope_push()` for global scope
2. **Variable declaration:** Call `declare_var()` or `declare_array()`
3. **Function declaration:** 
   - Call `declare_func()`
   - `scope_push()` for function body
   - Declare parameters as local variables
   - `scope_pop()` after function body
4. **Compound statement:** 
   - `scope_push()` on `{`
   - `scope_pop()` on `}`
5. **Identifier usage:** Call `lookup()` to check if declared

---

## Time Complexity Analysis

### Hash Table Operations

**Best Case: O(1)**
- No collisions
- Direct array access
- Example: `hash("x") = 5`, array[5] has only one symbol

**Average Case: O(1)**
- Few collisions
- Short linked lists (length ~2-3)
- Assumes good hash function with uniform distribution

**Worst Case: O(n)**
- All symbols hash to same index
- One very long linked list
- Example: All n symbols at array[0]

### Lookup Operations

**Lookup in current scope:**
- Time: O(1) average, O(n) worst
- Space: O(1)

**Lookup with scope chain:**
- Let d = scope depth (nesting level)
- Let n = symbols per scope
- Time: O(d) scopes × O(k) symbols per scope
  - Average: O(d) if k is small
  - Worst: O(d × n) if all symbols collide

**Example:**
```c
/* Scope depth = 3 */
int x;              // Scope 0 (global)
void foo() {        // Scope 1
    int y;
    {               // Scope 2
        int z;
        printf("%d", x);  // Lookup walks 3 scopes!
    }
}
```

**Interview Answer:**

> "Hash table lookup is **O(1) average case**, O(n) worst case when all keys collide. In our symbol table, we also walk the scope chain, so full lookup is **O(d) average** where d is scope depth, which is typically small (< 10). Worst case is O(d × n) but unlikely with a good hash function."

### Load Factor

**Load factor** = n / m (n symbols, m buckets)

**Good practice:** Keep load factor < 0.75
- If load factor > 0.75, resize hash table (double size)
- Rehash all symbols into new larger table
- Maintains O(1) average performance

**Our implementation:** Fixed size (128 buckets)
- Fine for small programs
- For production compiler: implement dynamic resizing

---

## Common Errors and Solutions

### Error 1: Redeclaration

```c
int x;
int x;  // ← ERROR
```

**Detection:** `lookup_current_scope()` returns non-NULL

**Error message:** "Variable 'x' already declared in this scope"

### Error 2: Undeclared Variable

```c
int y = x;  // ← ERROR: x not declared
```

**Detection:** `lookup()` returns NULL

**Error message:** "Undeclared identifier 'x'"

### Error 3: Scope Confusion

```c
{
    int x = 1;
}
printf("%d", x);  // ← ERROR: x out of scope
```

**Detection:** `lookup()` returns NULL after scope_pop()

**Solution:** Pop scope destroys all symbols in that scope

### Error 4: Function Redeclaration

```c
int foo() { return 1; }
int foo() { return 2; }  // ← ERROR
```

**Detection:** `lookup_current_scope()` in global scope

**Solution:** Functions always declared in global scope

---

## Testing Examples

### Test 1: Simple Declarations

```c
int x;
int x;  // ← Should error!
```

**Expected Output:**
```
Error at line 2: Variable 'x' already declared in this scope
```

### Test 2: Scope Shadowing

```c
int x;

void foo() {
    int x;  // ← OK! Different scope
}
```

**Symbol Table:**
```
Scope 0 (global):
  x: variable, type int

Scope 1 (foo):
  x: variable, type int
```

### Test 3: Undeclared Variable

```c
int main() {
    return y;  // ← Should error!
}
```

**Expected Output:**
```
Error at line 2: Undeclared identifier 'y'
```

### Test 4: Nested Scopes

```c
int x = 1;

int main() {
    int y = 2;
    {
        int z = 3;
        return x + y + z;  // All visible!
    }
}
```

**Symbol Table (at innermost scope):**
```
Scope 2 (block):
  z: variable, type int
  
Scope 1 (main):
  y: variable, type int
  
Scope 0 (global):
  x: variable, type int
  main: function, returns int, 0 params
```

---

## Summary

### What You Learned

1. ✅ **Symbol tables** track all declared identifiers
2. ✅ **Hash tables** provide O(1) average lookup
3. ✅ **Chaining** resolves hash collisions
4. ✅ **Scopes** manage variable visibility
5. ✅ **Scope stack** tracks nested scopes
6. ✅ **Scope chain walking** implements lexical scoping

### Key Functions

| Function | Purpose | When to Call |
|----------|---------|--------------|
| `scope_push()` | Enter new scope | On `{` |
| `scope_pop()` | Exit scope | On `}` |
| `declare_var()` | Add variable | Variable declaration |
| `declare_func()` | Add function | Function declaration |
| `lookup()` | Find symbol | Identifier usage |
| `lookup_current_scope()` | Check redeclaration | Before declaring |

### Time Complexity

| Operation | Average | Worst |
|-----------|---------|-------|
| Insert | O(1) | O(n) |
| Lookup (single scope) | O(1) | O(n) |
| Lookup (with scope chain) | O(d) | O(d×n) |

### Next Steps

✅ **Completed:**
- Lexer
- Parser
- AST
- Symbol table

⏭️ **Next:**
- **Step 6:** Type checking (use symbol table!)
- **Step 7:** Code generation

---

## Congratulations! 🎉

You now understand:
- How compilers track variables
- How hash tables work
- How scoping rules are implemented
- Big O complexity analysis for interviews

**Your compiler is getting smarter!** It can now detect errors like undeclared variables and redeclarations!
