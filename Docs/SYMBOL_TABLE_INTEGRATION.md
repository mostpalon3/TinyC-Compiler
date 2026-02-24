# Symbol Table Integration Summary

## Where scope_push() and scope_pop() Are Called in parser.y

### 1. Program Start (Global Scope)

**Location:** `program` rule (line ~58)

```yacc
program:
    { scope_push(); /* Global scope */ }
    declaration_list
    {
        $$ = make_program_node($2->children, $2->child_count);
        ast_root = $$;
        printf("Parsing successful!\n");
        print_symtable();  /* Debug: show symbol table */
    }
;
```

**When:** Before parsing any declarations  
**Why:** Create global scope for global variables and functions

---

### 2. Function Body (Function Scope)

**Location:** `func_declaration` rule (line ~99)

```yacc
func_declaration:
    type_specifier IDENTIFIER '(' param_list ')'
    {
        /* ... declare function in symbol table ... */
        
        scope_push();  /* ← Function scope */
        
        /* Declare parameters as variables in function scope */
        for (int i = 0; $4 && i < $4->child_count; i++) {
            ASTNode *param = $4->children[i];
            declare_param(param->data.string_value, param->data_type, param->line_num);
        }
    }
    compound_stmt
    {
        /* Build function node */
        $$ = make_func_decl_node(...);
        
        scope_pop();  /* ← Exit function scope */
    }
;
```

**When:** 
- **Push:** After function declaration, before parsing body
- **Pop:** After parsing body

**Why:** 
- Parameters and local variables go in function scope
- Pop destroys all local symbols when exiting function

---

### 3. Compound Statements / Blocks (Block Scope)

**Location:** `compound_stmt` rule (line ~146)

```yacc
compound_stmt:
    '{'
        { scope_push(); /* ← Block scope */ }
    '}'
    {
        $$ = make_compound_stmt_node(NULL, 0, yylineno);
        scope_pop();  /* ← Exit block scope */
    }
    | '{'
        { scope_push(); /* ← Block scope */ }
      stmt_list
      '}'
    {
        $$ = make_compound_stmt_node($3->children, $3->child_count, yylineno);
        free($3);
        scope_pop();  /* ← Exit block scope */
    }
;
```

**When:**
- **Push:** Immediately after `{` token
- **Pop:** After parsing statements, before `}` token

**Why:**
- Variables declared in block are only visible within that block
- Pop destroys all block-local variables

---

## Scope Stack Example

### Source Code:

```c
int x = 1;          // ← Line 1

void foo() {        // ← Line 3
    int y = 2;      // ← Line 4
    
    {               // ← Line 6
        int z = 3;  // ← Line 7
    }               // ← Line 8
    
    return y;       // ← Line 10
}                   // ← Line 11
```

### Scope Stack Timeline:

```
Line 1:  scope_push()                  [Global]
         declare_var("x", TYPE_INT)

Line 3:  declare_func("foo", ...)      
         scope_push()                   [Global, foo]

Line 4:  declare_var("y", TYPE_INT)

Line 6:  scope_push()                   [Global, foo, block]

Line 7:  declare_var("z", TYPE_INT)

Line 8:  scope_pop()                    [Global, foo]
         (z is destroyed)

Line 10: lookup("y") → Found in foo scope!

Line 11: scope_pop()                    [Global]
         (y is destroyed)
```

---

## Symbol Declaration Calls

### 1. Variable Declaration

**Location:** `var_declaration` rule (line ~75)

```yacc
var_declaration:
    type_specifier IDENTIFIER ';'
    {
        if (!declare_var($2, $1, yylineno)) {
            YYABORT;  /* Stop parsing on error */
        }
        $$ = make_var_decl_node($1, $2, NULL, yylineno);
    }
;
```

### 2. Array Declaration

**Location:** `var_declaration` rule (line ~82)

```yacc
| type_specifier IDENTIFIER '[' NUMBER ']' ';'
{
    if (!declare_array($2, $1, $4, yylineno)) {
        YYABORT;
    }
    ASTNode *size_node = make_int_node($4, yylineno);
    $$ = make_var_decl_node($1, $2, size_node, yylineno);
}
;
```

### 3. Function Declaration

**Location:** `func_declaration` rule (line ~99)

```yacc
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
            YYABORT;
        }
        
        free(param_types);
        /* ... continue ... */
    }
;
```

### 4. Parameter Declaration

**Location:** `func_declaration` rule (line ~121)

```yacc
/* Inside function scope, after scope_push() */
for (int i = 0; $4 && i < $4->child_count; i++) {
    ASTNode *param = $4->children[i];
    declare_param(param->data.string_value, param->data_type, param->line_num);
}
```

---

## Symbol Lookup Call

### Identifier Usage

**Location:** `primary_expr` rule (line ~411)

```yacc
primary_expr:
    IDENTIFIER
    {
        /* Check if identifier is declared */
        Symbol *sym = lookup($1);
        if (!sym) {
            fprintf(stderr, "Error at line %d: Undeclared identifier '%s'\n", 
                    yylineno, $1);
            YYABORT;
        }
        $$ = make_identifier_node($1, yylineno);
        $$->data_type = sym->data_type;  /* Set type from symbol table */
    }
;
```

**Why:** 
- Checks if variable/function is declared
- Gets type information for type checking
- Fails with error if undeclared

---

## Error Detection

### 1. Redeclaration

```c
int x;
int x;  // ← ERROR at declare_var()
```

**Detected by:** `lookup_current_scope()` in `declare_var()`

### 2. Undeclared Variable

```c
int y = x;  // ← ERROR at lookup()
```

**Detected by:** `lookup()` returns NULL in `primary_expr` rule

### 3. Out of Scope

```c
{
    int x;
}
printf("%d", x);  // ← ERROR at lookup()
```

**Why error:** After `scope_pop()`, x is destroyed and no longer findable

---

## Time Complexity Summary

### Operations (Interview Answer)

| Operation | Best Case | Average Case | Worst Case |
|-----------|-----------|--------------|------------|
| `hash()` | O(k) | O(k) | O(k) |
| `declare_var()` | O(1) | O(1) | O(n) |
| `lookup_current_scope()` | O(1) | O(1) | O(n) |
| `lookup()` (with scope chain) | O(d) | O(d) | O(d×n) |
| `scope_push()` | O(1) | O(1) | O(1) |
| `scope_pop()` | O(n) | O(n) | O(n) |

Where:
- **k** = string length (variable name)
- **n** = number of symbols in a scope
- **d** = scope depth (nesting level)

### Interview Response:

> "Our symbol table uses a **hash table with chaining** for O(1) average-case insertions and lookups. For scoping, we use a **scope stack** where each scope has its own hash table. 
>
> **Lookup** walks the scope chain from current to global, so it's **O(d) average case** where d is scope depth, typically small (< 10). 
>
> **Worst case** is O(d×n) if all symbols collide, but with a good hash function and reasonable load factor, this is extremely rare.
>
> **Space complexity** is O(m + s×t) where m is total symbols, s is scope depth, and t is hash table size per scope."

---

## Comparison: Hash Table vs Linear Array

### Hash Table (Our Implementation)

```
Lookup: O(1) average
Insert: O(1) average

Hash to bucket 57 → Walk short chain (2-3 items) → Found!
```

### Linear Array (Naive)

```
Lookup: O(n) always
Insert: O(1) at end

Walk through all n symbols → Compare each name → Found!
```

### Example: 1000 Variables

| Operation | Hash Table | Linear Array |
|-----------|------------|--------------|
| Lookup "count" | ~8 checks (bucket 67, chain length 8) | ~500 checks (average) |
| 1000 lookups | ~8,000 checks | ~500,000 checks |

**Winner:** Hash table is **~60× faster!**

---

## Best Practices

1. ✅ **Always push scope before parsing block**
2. ✅ **Always pop scope after parsing block**
3. ✅ **Use lookup_current_scope() for redeclaration checking**
4. ✅ **Use lookup() for variable usage checking**
5. ✅ **Free temporary arrays after extracting data**
6. ✅ **Use YYABORT to stop parsing on semantic errors**
7. ✅ **Print symbol table for debugging**

---

## Testing Commands

```bash
# Build with symbol table
make clean && make

# Test redeclaration error
./tinyc tests/test_symtable_redecl.tc

# Test undeclared variable error
./tinyc tests/test_symtable_undecl.tc

# Test scope shadowing (should succeed)
./tinyc tests/test_symtable_shadow.tc

# Test complete program (should succeed)
./tinyc tests/test_symtable_complete.tc
```

---

## Congratulations! 🎉

Your compiler now:
- ✅ **Tracks all variables and functions**
- ✅ **Detects redeclaration errors**
- ✅ **Detects undefined variable usage**
- ✅ **Handles nested scopes correctly**
- ✅ **Implements variable shadowing**
- ✅ **Uses hash tables for O(1) lookup**
- ✅ **Can answer Big O interview questions**

**Next Step:** Type checking (using symbol table to verify operations!)
