# Step 4: Writing Grammar Rules and Building the AST

## Overview

In this step, we connect the **parser** to the **AST** by writing grammar rules that:
1. Define the syntax of TinyC (what programs look like)
2. Build AST nodes as we parse (creating the tree structure)
3. Handle operator precedence and associativity correctly

**Result:** Parser reads tokens from lexer → Applies grammar rules → Builds AST

---

## YACC/Bison Grammar Basics

### Rule Syntax

```yacc
non_terminal:
    pattern1    { /* Action: C code to execute */ }
    | pattern2  { /* Another action */ }
;
```

### Special Variables

| Variable | Meaning | Example |
|----------|---------|---------|
| `$$` | Value of this rule | `$$ = make_int_node(42);` |
| `$1` | Value of 1st element | `expression '+' expression` → `$1` is left expr |
| `$2` | Value of 2nd element | `expression '+' expression` → `$2` is '+' |
| `$3` | Value of 3rd element | `expression '+' expression` → `$3` is right expr |

### Example: Simple Addition

```yacc
expression:
    NUMBER
        { $$ = make_int_node($1, yylineno); }
    | expression '+' expression
        { $$ = make_binary_op_node('+', $1, $3, yylineno); }
;
```

**Parse:** `5 + 3`

1. Lexer produces: NUMBER(5), '+', NUMBER(3)
2. Reduce NUMBER(5) → expression: `$$ = make_int_node(5)`
3. Reduce NUMBER(3) → expression: `$$ = make_int_node(3)`
4. Reduce `expression '+' expression`: `$$ = make_binary_op_node('+', node1, node3)`

**Result:** Binary operation node with two int literal children

---

## GROUP 1: Program and Declarations

### Goal

Parse the top-level structure:
- A program is a list of declarations
- Declarations are variables or functions

### Rules

```yacc
program:
    declaration_list
        {
            $$ = make_program_node($1->children, $1->child_count);
            ast_root = $$;
            printf("Parsing successful!\n");
        }
;

declaration_list:
    declaration
        {
            /* First declaration: create temporary container */
            $$ = create_node(NODE_PROGRAM, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | declaration_list declaration
        {
            /* Add new declaration to the list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children, 
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $2;
            $$->child_count++;
        }
;

declaration:
    var_declaration     { $$ = $1; }
    | func_declaration  { $$ = $1; }
;
```

### Left Recursion Explained

**Why left recursion?**
```yacc
declaration_list:
    declaration_list declaration   /* LEFT recursive (GOOD for YACC) */
```

**Not right recursion:**
```yacc
declaration_list:
    declaration declaration_list   /* RIGHT recursive (BAD for YACC) */
```

**Reason:** 
- Left recursion: YACC uses constant stack space
- Right recursion: Stack grows linearly with input size → stack overflow risk

### Variable Declarations

```yacc
var_declaration:
    type_specifier IDENTIFIER ';'
        {
            $$ = make_var_decl_node($1, $2, NULL, yylineno);
        }
    | type_specifier IDENTIFIER '[' NUMBER ']' ';'
        {
            /* Array declaration: store size as child node */
            ASTNode *size_node = make_int_node($4, yylineno);
            $$ = make_var_decl_node($1, $2, size_node, yylineno);
        }
;

type_specifier:
    INT         { $$ = $1; }
    | FLOAT_TYPE { $$ = $1; }
    | CHAR      { $$ = $1; }
    | VOID      { $$ = $1; }
;
```

**Key Points:**
- `$1` is the data type (TYPE_INT, TYPE_FLOAT, etc.)
- `$2` is the identifier name (string)
- `$4` in array rule is the array size (integer)
- Arrays: size stored as INT_LITERAL child node

### Test: Group 1

**Input:** [tests/test_group1.tc](tests/test_group1.tc)
```c
int x;
float y;
int arr[10];
char c;
```

**AST Output:**
```
PROGRAM
  VAR_DECL: int x (line 3)
  VAR_DECL: float y (line 4)
  VAR_DECL: int arr (line 5)
    INT_LITERAL: 10 (line 5)
  VAR_DECL: char c (line 6)
```

✅ **Success:** All variable types and arrays parsed correctly!

---

## GROUP 2: Function Definitions

### Goal

Parse function definitions with parameters and body:
```c
int add(int a, int b) {
    return a + b;
}
```

### Rules

```yacc
func_declaration:
    type_specifier IDENTIFIER '(' param_list ')' compound_stmt
        {
            /* Extract parameters from temporary container */
            int param_count = $4 ? $4->child_count : 0;
            ASTNode **params = $4 ? $4->children : NULL;
            $$ = make_func_decl_node($1, $2, params, param_count, $6, yylineno);
            
            /* Free temporary container (not children!) */
            if ($4) {
                free($4);
            }
        }
;

param_list:
    VOID
        {
            $$ = NULL;  /* Empty parameter list */
        }
    | param_list_items
        {
            $$ = $1;
        }
;

param_list_items:
    param
        {
            /* First parameter: create container */
            $$ = create_node(NODE_PARAM, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | param_list_items ',' param
        {
            /* Add parameter to list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children,
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $3;
            $$->child_count++;
        }
;

param:
    type_specifier IDENTIFIER
        {
            $$ = make_param_node($1, $2, yylineno);
        }
;
```

### Building Lists Pattern

**Problem:** How to collect multiple parameters?

**Solution:** Use temporary container nodes
1. First item: Allocate array with 1 element
2. Each additional item: Realloc array, append item
3. Final rule: Extract array from container, free container

**Example:** Parse `(int a, int b, int c)`

```
Step 1: param → PARAM(int a)
Step 2: param_list_items → Container { children: [PARAM(a)], count: 1 }
Step 3: param → PARAM(int b)
Step 4: param_list_items ',' param → Container { children: [PARAM(a), PARAM(b)], count: 2 }
Step 5: param → PARAM(int c)
Step 6: param_list_items ',' param → Container { children: [PARAM(a), PARAM(b), PARAM(c)], count: 3 }
Step 7: func_declaration extracts array, frees container
```

### Test: Group 2

**Input:** [tests/test_group2.tc](tests/test_group2.tc)
```c
int add(int a, int b) {
    return a + b;
}

void greet(void) {
    return;
}

float multiply(float x, float y, float z) {
    return x * y * z;
}
```

**AST Output (excerpt):**
```
PROGRAM
  FUNC_DECL: int add() (line 5)
    PARAM: int a (line 3)
    PARAM: int b (line 3)
    COMPOUND_STMT (line 5)
      RETURN_STMT (line 4)
        BINARY_OP: + (line 4)
          IDENTIFIER: a (line 4)
          IDENTIFIER: b (line 4)
```

✅ **Success:** Parameters and return statements parsed correctly!  
✅ **Note:** `x * y * z` correctly parses as `(x * y) * z` (left-associative)

---

## GROUP 3: Statements

### Goal

Parse control flow statements:
- `if` and `if-else`
- `while` loops
- `for` loops
- `return` statements
- Compound statements (blocks)

### Rules

```yacc
compound_stmt:
    '{' '}'
        {
            /* Empty block */
            $$ = make_compound_stmt_node(NULL, 0, yylineno);
        }
    | '{' stmt_list '}'
        {
            $$ = make_compound_stmt_node($2->children, $2->child_count, yylineno);
            free($2);  /* Free temporary container */
        }
;

stmt_list:
    statement
        {
            /* First statement: create container */
            $$ = create_node(NODE_COMPOUND_STMT, yylineno);
            $$->children = (ASTNode**)malloc(sizeof(ASTNode*));
            $$->children[0] = $1;
            $$->child_count = 1;
        }
    | stmt_list statement
        {
            /* Add statement to list */
            $$ = $1;
            $$->children = (ASTNode**)realloc($$->children,
                                               sizeof(ASTNode*) * ($$->child_count + 1));
            $$->children[$$->child_count] = $2;
            $$->child_count++;
        }
;

statement:
    expression_stmt     { $$ = $1; }
    | compound_stmt     { $$ = $1; }
    | selection_stmt    { $$ = $1; }
    | iteration_stmt    { $$ = $1; }
    | return_stmt       { $$ = $1; }
    | var_declaration   { $$ = $1; }  /* Allow local variables */
;
```

### If Statements

```yacc
selection_stmt:
    IF '(' expression ')' statement
        {
            $$ = make_if_node($3, $5, yylineno);
        }
    | IF '(' expression ')' statement ELSE statement
        {
            $$ = make_if_else_node($3, $5, $7, yylineno);
        }
;
```

### ⚠️ SHIFT/REDUCE CONFLICT: The Dangling Else

**The Problem:**

Consider this code:
```c
if (a) if (b) x = 1; else y = 2;
```

**Two possible parses:**

**Option 1:** Else belongs to inner if
```c
if (a) {
    if (b) 
        x = 1; 
    else      // ← else attached to inner if
        y = 2;
}
```

**Option 2:** Else belongs to outer if
```c
if (a) {
    if (b) 
        x = 1;
}
else          // ← else attached to outer if
    y = 2;
```

**The Conflict:**

When parser sees:
```
IF '(' expr ')' IF '(' expr ')' stmt ELSE
                                     ↑
                                  Should we:
                             1. SHIFT else (attach to inner if)
                             2. REDUCE the inner if statement
```

**Bison's Solution:**

Bison defaults to **SHIFT** (Option 1), which matches most programming languages including C.

**Why this is correct:**
```c
if (a) if (b) x = 1; else y = 2;
```
Means: "If a is true, then check if b is true. If b is false, set y to 2."

**To avoid ambiguity in your code:**
```c
/* Clear version */
if (a) {
    if (b) {
        x = 1;
    } else {
        y = 2;
    }
}
```

**Bison warning:**
```
src/parser.y: warning: 1 shift/reduce conflict [-Wconflicts-sr]
```

This warning is **expected** and **harmless** for the dangling else problem.

### Loops

```yacc
iteration_stmt:
    WHILE '(' expression ')' statement
        {
            $$ = make_while_node($3, $5, yylineno);
        }
    | FOR '(' expression_stmt expression_stmt expression ')' statement
        {
            /* for (init; cond; update) body */
            /* Extract expressions from expression_stmt nodes */
            ASTNode *init = ($3->child_count > 0) ? $3->children[0] : NULL;
            ASTNode *cond = ($4->child_count > 0) ? $4->children[0] : NULL;
            $$ = make_for_node(init, cond, $5, $7, yylineno);
            free($3);
            free($4);
        }
;

return_stmt:
    RETURN ';'
        {
            $$ = make_return_node(NULL, yylineno);  /* void return */
        }
    | RETURN expression ';'
        {
            $$ = make_return_node($2, yylineno);
        }
;
```

### Test: Group 3

**Input:** [tests/test_group3.tc](tests/test_group3.tc)
```c
int main(void) {
    int x;
    x = 5;
    
    if (x > 3) {
        y = 10;
    }
    
    if (x < 10) {
        y = 20;
    } else {
        y = 30;
    }
    
    while (x < 100) {
        x = x + 1;
    }
    
    for (x = 0; x < 10; x = x + 1) {
        y = y + x;
    }
    
    return y;
}
```

**AST Output (excerpt):**
```
FUNC_DECL: int main()
  COMPOUND_STMT
    VAR_DECL: int x
    EXPR_STMT
      ASSIGN
        IDENTIFIER: x
        INT_LITERAL: 5
    IF_STMT
      BINARY_OP: >
        IDENTIFIER: x
        INT_LITERAL: 3
      COMPOUND_STMT
        ...
    WHILE_STMT
      BINARY_OP: <
        IDENTIFIER: x
        INT_LITERAL: 100
      COMPOUND_STMT
        ...
    FOR_STMT
      ASSIGN (init)
      BINARY_OP: < (condition)
      ASSIGN (update)
      COMPOUND_STMT (body)
```

✅ **Success:** All control structures parsed correctly!

---

## GROUP 4: Expressions

### Goal

Parse expressions with correct **operator precedence** and **associativity**:

| Precedence | Operators | Associativity |
|------------|-----------|---------------|
| Highest (binds tightest) | `!` `-` (unary) | Right |
| | `*` `/` | Left |
| | `+` `-` | Left |
| | `<` `>` `<=` `>=` | Left |
| | `==` `!=` | Left |
| | `&&` | Left |
| | `||` | Left |
| Lowest (binds loosest) | `=` | Right |

### Expression Hierarchy

**Grammar mirrors precedence:**
```yacc
expression:           // Lowest precedence (evaluated last)
    assignment_expr

assignment_expr:
    logical_or_expr
    | IDENTIFIER '=' assignment_expr    // Right-associative

logical_or_expr:
    logical_and_expr
    | logical_or_expr OR logical_and_expr

logical_and_expr:
    equality_expr
    | logical_and_expr AND equality_expr

equality_expr:
    relational_expr
    | equality_expr EQ relational_expr
    | equality_expr NE relational_expr

relational_expr:
    additive_expr
    | relational_expr '<' additive_expr
    | relational_expr '>' additive_expr
    | relational_expr LE additive_expr
    | relational_expr GE additive_expr

additive_expr:
    multiplicative_expr
    | additive_expr '+' multiplicative_expr
    | additive_expr '-' multiplicative_expr

multiplicative_expr:
    unary_expr
    | multiplicative_expr '*' unary_expr
    | multiplicative_expr '/' unary_expr

unary_expr:           // Highest precedence (evaluated first)
    postfix_expr
    | '-' unary_expr
    | '!' unary_expr
```

### How Precedence Works

**Example:** Parse `2 + 3 * 4`

```
Step 1: Scan tokens: NUMBER(2), '+', NUMBER(3), '*', NUMBER(4)

Step 2: Reduce 2 → unary → mult → additive → ... → expression

Step 3: Reduce 3 → unary → mult (but don't reduce further!)

Step 4: See '*', shift (multiplication binds tighter than addition)

Step 5: Reduce 4 → unary

Step 6: Reduce "mult '*' unary" → multiplicative (3 * 4)

Step 7: Now reduce "additive '+' mult" → additive (2 + (3*4))
```

**Result AST:**
```
     BINARY_OP '+'
      /         \
     2      BINARY_OP '*'
             /         \
            3           4
```

**Evaluation:**
1. Evaluate 3 * 4 = 12
2. Evaluate 2 + 12 = 14 ✓

### Operator Character Mapping

Some operators use single-char representation:

| TinyC | Token | AST Char | Reason |
|-------|-------|----------|---------|
| `==` | `EQ` | `'e'` | Can't use two chars |
| `!=` | `NE` | `'n'` | Can't use two chars |
| `<=` | `LE` | `'l'` | Can't use two chars |
| `>=` | `GE` | `'g'` | Can't use two chars |
| `&&` | `AND` | `'&'` | Single char easier |
| `\|\|` | `OR` | `'\|'` | Single char easier |
| `[]` | - | `'['` | Array access |

### Postfix Expressions

```yacc
postfix_expr:
    primary_expr        { $$ = $1; }
    | IDENTIFIER '[' expression ']'
        {
            /* Array access: arr[index] */
            ASTNode *id = make_identifier_node($1, yylineno);
            $$ = make_binary_op_node('[', id, $3, yylineno);
        }
    | IDENTIFIER '(' ')'
        {
            /* Function call with no arguments */
            $$ = make_func_call_node($1, NULL, 0, yylineno);
        }
    | IDENTIFIER '(' arg_list ')'
        {
            /* Function call with arguments */
            $$ = make_func_call_node($1, $3->children, $3->child_count, yylineno);
            free($3);
        }
;

primary_expr:
    IDENTIFIER
        { $$ = make_identifier_node($1, yylineno); }
    | NUMBER
        { $$ = make_int_node($1, yylineno); }
    | FLOAT_LITERAL
        { $$ = make_float_node($1, yylineno); }
    | '(' expression ')'
        { $$ = $2;  /* Parentheses don't create nodes */ }
;
```

### Test: Group 4

**Input:** [tests/test_group4.tc](tests/test_group4.tc)
```c
int compute(void) {
    int a;
    int result;
    int arr[5];
    
    a = 10;
    
    result = a + b * 2;      // Test precedence
    result = (a + b) * 2;    // Test parentheses
    result = -a + b;         // Test unary
    result = !a || b && a;   // Test logical precedence
    result = a == b;         // Test equality
    
    arr[0] = 42;             // Test array assignment
    result = arr[0];         // Test array access
    
    result = compute();      // Test function call
    
    return result;
}
```

**AST Output (key parts):**

```
EXPR_STMT
  ASSIGN
    IDENTIFIER: result
    BINARY_OP: +              ← Addition at top
      IDENTIFIER: a
      BINARY_OP: *            ← Multiplication deeper (higher precedence)
        IDENTIFIER: b
        INT_LITERAL: 2

EXPR_STMT
  ASSIGN
    IDENTIFIER: result
    BINARY_OP: *              ← Multiplication at top (parentheses override)
      BINARY_OP: +            ← Addition deeper
        IDENTIFIER: a
        IDENTIFIER: b
      INT_LITERAL: 2

EXPR_STMT
  ASSIGN
    IDENTIFIER: result
    BINARY_OP: |              ← OR at top (lowest precedence)
      UNARY_OP: !             ← NOT evaluated first
        IDENTIFIER: a
      BINARY_OP: &            ← AND in middle
        IDENTIFIER: b
        IDENTIFIER: a
```

✅ **Success:** All precedence rules work correctly!  
✅ **Parentheses** correctly override precedence  
✅ **Unary operators** bind tightest  
✅ **Array access** and **function calls** work  

---

## Complete Integration Test

**Input:** [tests/test_complete.tc](tests/test_complete.tc)
```c
int global_var;
int global_array[100];

int factorial(int n) {
    int result;
    
    if (n <= 1) {
        return 1;
    } else {
        result = n * factorial(n - 1);  // Recursive call!
        return result;
    }
}

int main(void) {
    int i;
    int sum;
    int fact;
    
    sum = 0;
    
    for (i = 1; i <= 10; i = i + 1) {
        global_array[i] = i * i;
        sum = sum + global_array[i];
    }
    
    i = 0;
    while (i < 5) {
        fact = factorial(i);
        i = i + 1;
    }
    
    if (sum > 100) {
        return sum;
    } else {
        return 0;
    }
}
```

**AST Output (excerpt):**
```
PROGRAM
  VAR_DECL: int global_var
  VAR_DECL: int global_array
    INT_LITERAL: 100
  FUNC_DECL: int factorial()
    PARAM: int n
    COMPOUND_STMT
      VAR_DECL: int result
      IF_ELSE_STMT
        BINARY_OP: l (<=)
          IDENTIFIER: n
          INT_LITERAL: 1
        COMPOUND_STMT
          RETURN_STMT
            INT_LITERAL: 1
        COMPOUND_STMT
          EXPR_STMT
            ASSIGN
              IDENTIFIER: result
              BINARY_OP: *
                IDENTIFIER: n
                FUNC_CALL: factorial      ← Recursive!
                  BINARY_OP: -
                    IDENTIFIER: n
                    INT_LITERAL: 1
          RETURN_STMT
            IDENTIFIER: result
  FUNC_DECL: int main()
    [... full program structure ...]
```

✅ **Success:** Complete TinyC program with recursion parses correctly!

---

## Summary of Grammar Rules

### Group 1: Program Structure
- ✅ Variable declarations (`int x;`)
- ✅ Array declarations (`int arr[10];`)
- ✅ Global and local variables
- ✅ All data types (int, float, char, void)

### Group 2: Functions
- ✅ Function definitions with return types
- ✅ Parameter lists (multiple parameters)
- ✅ Void parameter lists
- ✅ Function bodies

### Group 3: Statements
- ✅ If statements
- ✅ If-else statements (with dangling else resolved)
- ✅ While loops
- ✅ For loops
- ✅ Return statements (void and value)
- ✅ Compound statements (blocks)
- ✅ Expression statements

### Group 4: Expressions
- ✅ All binary operators (+, -, *, /, <, >, <=, >=, ==, !=, &&, ||)
- ✅ Unary operators (-, !)
- ✅ Assignment (=)
- ✅ Array access ([])
- ✅ Function calls with arguments
- ✅ Parentheses for grouping
- ✅ Correct precedence and associativity

---

## Understanding the Build Process

### What Happens When You Run `make`

1. **Flex processes lexer.l:**
   ```
   flex src/lexer.l
   → generates lex.yy.c (C code for tokenizer)
   ```

2. **Bison processes parser.y:**
   ```
   bison -d src/parser.y
   → generates parser.tab.c (C code for parser)
   → generates parser.tab.h (token definitions for lexer)
   ```

3. **Compile all files:**
   ```
   gcc -c src/main.c → main.o
   gcc -c src/ast.c → ast.o
   gcc -c lex.yy.c → lex.yy.o
   gcc -c parser.tab.c → parser.tab.o
   ```

4. **Link everything:**
   ```
   gcc main.o ast.o lex.yy.o parser.tab.o -ll -o tinyc
   ```

### Communication Flow

```
┌─────────────┐
│  lexer.l    │
│ (patterns)  │
└──────┬──────┘
       │ flex
       ▼
┌─────────────┐    includes    ┌──────────────┐
│  lex.yy.c   │ ──────────────→ │parser.tab.h  │
│ (tokenizer) │                 │(token defs)  │
└──────┬──────┘                 └──────▲───────┘
       │                               │
       │ calls yylex()                 │ generated by
       │                               │
       ▼                               │
┌─────────────┐                        │
│ parser.tab.c│ ←──────────────────────┘
│  (parser)   │        bison
└──────┬──────┘
       │
       │ calls make_*_node()
       │
       ▼
┌─────────────┐
│   ast.c     │
│ (AST build) │
└──────┬──────┘
       │
       ▼
┌─────────────┐
│  AST Root   │
│ (complete   │
│  tree)      │
└─────────────┘
```

---

## Testing Strategy

### Test Each Group Separately

1. **Group 1:** Variable declarations
2. **Group 2:** Function definitions
3. **Group 3:** Control structures
4. **Group 4:** Expressions
5. **Complete:** All features together

### How to Test

```bash
# Build the compiler
make clean && make

# Test each group
./tinyc tests/test_group1.tc
./tinyc tests/test_group2.tc
./tinyc tests/test_group3.tc
./tinyc tests/test_group4.tc

# Test complete program
./tinyc tests/test_complete.tc
```

### What to Look For

✅ **No syntax errors:** "Parsing successful!"  
✅ **AST structure correct:** Use indentation to verify tree depth  
✅ **Precedence correct:** Check operator nesting  
✅ **Line numbers accurate:** Helps with debugging  

---

## Common Issues and Solutions

### Issue 1: Shift/Reduce Conflicts

**Symptom:**
```
parser.y: warning: 1 shift/reduce conflict
```

**Cause:** Dangling else (expected and harmless)

**Fix:** Add braces to make intent clear in your TinyC code:
```c
if (a) {
    if (b) {
        x = 1;
    } else {
        y = 2;
    }
}
```

### Issue 2: operator precedence wrong

**Symptom:** Expression `2 + 3 * 4` evaluates as `(2 + 3) * 4` instead of `2 + (3 * 4)`

**Cause:** Grammar rules in wrong order

**Fix:** Lower precedence operators should be at TOP of expression hierarchy:
```yacc
expression:
    assignment_expr     // Lowest (evaluated last)

assignment_expr:
    logical_or_expr
    ...

multiplicative_expr:  // Highest (evaluated first)
    unary_expr
```

### Issue 3: Memory Leaks

**Symptom:** Valgrind reports leaks

**Cause:** Forgot to free temporary containers

**Fix:** Always free containers after extracting children:
```yacc
func_declaration:
    type_specifier IDENTIFIER '(' param_list ')' compound_stmt
        {
            $$ = make_func_decl_node($1, $2, $4->children, $4->child_count, $6, yylineno);
            if ($4) {
                free($4);  // ← Don't forget this!
            }
        }
;
```

### Issue 4: Segmentation Fault

**Symptom:** Parser crashes

**Cause:** Using `$X` for wrong element, or NULL pointer

**Fix:** Count carefully:
```yacc
expression '+' expression
   $1      $2      $3

IDENTIFIER '(' arg_list ')'
    $1      $2     $3    $4
```

---

## Next Steps

✅ **Completed:**
- Lexer (tokenization)
- Parser skeleton
- AST structure
- Complete grammar rules
- AST construction

⏭️ **Next:**
- **Step 5:** Symbol table (track variables and functions)
- **Step 6:** Semantic analysis (type checking)
- **Step 7:** Code generation (output assembly or bytecode)

---

## Quick Reference

### Running Your Compiler

```bash
# Build
make clean && make

# Compile a TinyC program
./tinyc myprogram.tc

# View the AST
./tinyc myprogram.tc
```

### Grammar Rule Pattern

```yacc
rule_name:
    pattern1
        {
            /* Get values from $1, $2, etc. */
            /* Create AST node */
            /* Store in $$ */
            $$ = make_xxx_node(...);
        }
    | pattern2
        {
            /* Different action */
            $$ = make_yyy_node(...);
        }
;
```

### Special Variables

- `$$` = Result of this rule
- `$1, $2, $3...` = Values from rule elements
- `yylineno` = Current line number
- `ast_root` = Global variable for program root

---

## Congratulations!

You now have a **complete parser** that:
- ✅ Tokenizes TinyC source code
- ✅ Applies grammar rules
- ✅ Builds a complete AST
- ✅ Handles all TinyC features
- ✅ Respects operator precedence
- ✅ Resolves the dangling else conflict

**Your compiler frontend is complete!** The next stages (symbol table, semantic analysis, code generation) operate on the AST you've built.

**Progress:**
- ✅ Step 0: Project structure
- ✅ Step 1: Lexer
- ✅ Step 2: Parser skeleton
- ✅ Step 3: AST design
- ✅ Step 4: Grammar rules ← **YOU ARE HERE**
- ⏭️ Step 5: Symbol table
- ⏭️ Step 6: Semantic analysis
- ⏭️ Step 7: Code generation
