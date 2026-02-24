# Step 3: Designing the Abstract Syntax Tree (AST)

## What is an AST?

An **Abstract Syntax Tree** is a tree representation of your program's **meaningful structure**.

The word "abstract" means we ignore syntax details like:
- Parentheses (we know precedence from tree structure)
- Semicolons (statements are already separate nodes)
- Keywords that don't affect meaning (the node type tells us enough)

### AST vs Parse Tree - Complete Example

Let's see the difference with `x = 5 + 3`:

#### Parse Tree (Every Grammar Rule)

```
                    statement
                        |
                  assignment_stmt
                   /      |      \
                  /       |       \
              identifier '='   expression
                 |            /    |    \
                "x"          /     |     \
                          term    '+'   term
                           |             |
                         factor        factor
                           |             |
                         NUMBER        NUMBER
                           |             |
                          "5"           "3"
```

**Problems with Parse Tree:**
- Too many intermediate nodes (`term`, `factor`, etc.)
- Syntax artifacts clutter the structure
- Hard to analyze or transform
- Wastes memory

#### AST (Only Meaningful Structure)

```
              ASSIGN
             /      \
            /        \
       IDENTIFIER   BINARY_OP
          "x"          '+'
                      /   \
                     /     \
               INT_LITERAL INT_LITERAL
                    5          3
```

**Benefits of AST:**
- ✅ Clear structure showing what happens
- ✅ Easy to traverse for code generation
- ✅ Easy to analyze for optimization
- ✅ Compact representation

### Why Tree Structure Shows Precedence

Consider: `2 + 3 * 4`

**Correct AST (multiplication binds tighter):**
```
         BINARY_OP
            '+'
          /     \
         /       \
    INT_LIT    BINARY_OP
       2          '*'
                 /   \
                /     \
           INT_LIT  INT_LIT
              3        4
```

**To evaluate:** 
1. Walk to deepest children first (post-order traversal)
2. Evaluate `3 * 4` = 12
3. Evaluate `2 + 12` = 14 ✓

**Wrong AST (if we ignored precedence):**
```
         BINARY_OP
            '*'
          /     \
         /       \
    BINARY_OP  INT_LIT
       '+'        4
      /   \
     /     \
 INT_LIT  INT_LIT
    2        3
```

**Would evaluate as:**
1. Evaluate `2 + 3` = 5
2. Evaluate `5 * 4` = 20 ✗ WRONG!

**Conclusion:** Tree structure encodes operator precedence!

---

## More AST Examples

### Example 1: Variable Declaration

**Source:** `int x = 10;`

**AST:**
```
    VAR_DECL
    (type: int, name: "x")
         |
         └─ INT_LITERAL
               10
```

### Example 2: If Statement

**Source:**
```c
if (x > 5) {
    return x;
}
```

**AST:**
```
       IF_STMT
       /      \
      /        \
 BINARY_OP  RETURN_STMT
     '>'         |
    /   \        |
   /     \       |
 IDENT  INT  IDENTIFIER
  "x"    5       "x"
```

### Example 3: While Loop

**Source:**
```c
while (count < 10) {
    sum = sum + count;
    count = count + 1;
}
```

**AST:**
```
         WHILE_STMT
         /         \
        /           \
   BINARY_OP    COMPOUND_STMT
      '<'           /        \
     /   \         /          \
  IDENT  INT    ASSIGN      ASSIGN
 "count" 10      /  \        /   \
               /    \       /     \
           IDENT  BINOP IDENT   BINOP
          "sum"    '+'  "count"  '+'
                  / \           / \
                 /   \         /   \
              IDENT IDENT   IDENT INT
              "sum" "count" "count" 1
```

### Example 4: Function Definition

**Source:**
```c
int add(int a, int b) {
    return a + b;
}
```

**AST:**
```
         FUNC_DECL
    (type: int, name: "add")
         /   |   \
        /    |    \
    PARAM PARAM COMPOUND_STMT
   (int a)(int b)     |
                      |
                 RETURN_STMT
                      |
                  BINARY_OP
                     '+'
                    /   \
                   /     \
              IDENT     IDENT
               "a"       "b"
```

---

## What is a C Union?

### Understanding Memory Layout

#### STRUCT (All Fields Have Separate Memory)

```c
struct Point {
    int x;      // 4 bytes at offset 0
    int y;      // 4 bytes at offset 4
    int z;      // 4 bytes at offset 8
};              // Total: 12 bytes
```

**Memory Layout:**
```
┌─────────┬─────────┬─────────┐
│    x    │    y    │    z    │
│ (4 B)   │ (4 B)   │ (4 B)   │
└─────────┴─────────┴─────────┘
  offset 0  offset 4  offset 8
```

#### UNION (All Fields Share Same Memory)

```c
union Data {
    int i;      // 4 bytes
    float f;    // 4 bytes
    char *s;    // 8 bytes (pointer)
};              // Total: 8 bytes (size of largest)
```

**Memory Layout:**
```
All fields START at the same address!

┌──────────────────┐
│        i         │  If you store int
│    (4 bytes)     │
├──────────────────┤
│        f         │  If you store float
│    (4 bytes)     │  (OVERWRITES i!)
├──────────────────┤
│        s         │  If you store pointer
│    (8 bytes)     │  (OVERWRITES i and f!)
└──────────────────┘
    Same memory!
```

### Union Example

```c
union Data data;

data.i = 42;
printf("%d\n", data.i);    // Output: 42

data.f = 3.14;             // OVERWRITES the 42!
printf("%d\n", data.i);    // Output: GARBAGE! (f's bits interpreted as int)
printf("%f\n", data.f);    // Output: 3.14

data.s = "hello";          // OVERWRITES the 3.14!
printf("%s\n", data.s);    // Output: hello
printf("%f\n", data.f);    // Output: GARBAGE!
```

**Key Rule:** Only ONE field is valid at any time!

---

## Why Use Unions in AST?

### The Problem Without Unions

Different node types need different data:

```c
struct ASTNode_BAD {
    NodeType type;
    
    /* For literals */
    int int_value;
    float float_value;
    
    /* For identifiers/strings */
    char *string_value;
    
    /* For operators */
    char op;
    
    /* ... more fields ... */
};
```

**Problems:**
- Every node has ALL fields (wastes memory!)
- Most fields are unused for any given node
- If you have 1000 nodes, you waste 1000 × (unused fields)

### The Solution With Unions

```c
struct ASTNode {
    NodeType type;
    
    union {
        int int_value;        // For INT_LITERAL only
        float float_value;    // For FLOAT_LITERAL only
        char *string_value;   // For IDENTIFIER, VAR_DECL, etc.
        char op;              // For BINARY_OP, UNARY_OP only
    } data;
    
    /* ... other fields ... */
};
```

**Benefits:**
- Each node only uses memory for ONE value
- Size = size of largest member (char* pointer = 8 bytes)
- Memory efficient!

### How to Use It Safely

**Rule:** Check `type` before accessing union field!

```c
void process_node(ASTNode *node) {
    switch (node->type) {
        case NODE_INT_LITERAL:
            printf("Integer: %d\n", node->data.int_value);  // SAFE
            break;
            
        case NODE_FLOAT_LITERAL:
            printf("Float: %f\n", node->data.float_value);  // SAFE
            break;
            
        case NODE_IDENTIFIER:
            printf("Variable: %s\n", node->data.string_value); // SAFE
            break;
            
        case NODE_BINARY_OP:
            printf("Operator: %c\n", node->data.op);        // SAFE
            break;
            
        default:
            // This node type doesn't use data union
            break;
    }
}
```

**Wrong Usage:**
```c
ASTNode *node = make_int_node(42, 1);
printf("%s\n", node->data.string_value);  // DANGER! GARBAGE DATA!
// The string_value field was never set!
// You're reading random memory interpreted as a pointer!
```

---

## Our AST Node Design

### Complete Structure

```c
struct ASTNode {
    NodeType type;              // What kind of node?
    DataType data_type;         // What type of value? (for semantic analysis)
    
    union {
        int int_value;          // For NODE_INT_LITERAL
        float float_value;      // For NODE_FLOAT_LITERAL
        char *string_value;     // For NODE_IDENTIFIER, NODE_VAR_DECL, etc.
        char op;                // For NODE_BINARY_OP, NODE_UNARY_OP
    } data;
    
    ASTNode **children;         // Array of child node pointers
    int child_count;            // Number of children
    
    int line_num;               // Source line (for error messages)
};
```

### Field Purposes

| Field | Purpose | Example |
|-------|---------|---------|
| `type` | Identifies node kind | `NODE_BINARY_OP`, `NODE_IF_STMT` |
| `data_type` | Type of value produced | `TYPE_INT`, `TYPE_FLOAT` |
| `data.int_value` | Integer constant | `42` for `42` |
| `data.float_value` | Float constant | `3.14` for `3.14` |
| `data.string_value` | Name | `"count"` for variable `count` |
| `data.op` | Operator | `'+'` for addition |
| `children` | Child nodes | `[left, right]` for binary op |
| `child_count` | How many children | `2` for binary op |
| `line_num` | Source location | `10` for line 10 |

### Which Fields Are Used by Each Node Type

| Node Type | Uses data.? | Children |
|-----------|-------------|----------|
| `INT_LITERAL` | `int_value` | None |
| `FLOAT_LITERAL` | `float_value` | None |
| `IDENTIFIER` | `string_value` | None |
| `BINARY_OP` | `op` | 2: left, right |
| `UNARY_OP` | `op` | 1: operand |
| `ASSIGN` | None | 2: identifier, value |
| `VAR_DECL` | `string_value` (name) | 0-1: init value (optional) |
| `IF_STMT` | None | 2: condition, then_branch |
| `IF_ELSE_STMT` | None | 3: condition, then, else |
| `WHILE_STMT` | None | 2: condition, body |
| `FOR_STMT` | None | 4: init, cond, update, body |
| `RETURN_STMT` | None | 0-1: return value (optional) |
| `FUNC_CALL` | `string_value` (name) | N: arguments |
| `FUNC_DECL` | `string_value` (name) | N+1: params + body |

---

## Constructor Functions

### Pattern

Every constructor follows this pattern:

```c
ASTNode* make_xxx_node(...params..., int line_num) {
    // 1. Allocate node
    ASTNode *node = create_node(NODE_XXX, line_num);
    
    // 2. Set type-specific data
    node->data.xxx = value;
    node->data_type = TYPE_XXX;  // if known
    
    // 3. Set up children
    node->children = ...;
    node->child_count = ...;
    
    // 4. Return node
    return node;
}
```

### Example: Creating Binary Operation

```c
ASTNode* make_binary_op_node(char op, ASTNode *left, ASTNode *right, int line_num) {
    ASTNode *node = create_node(NODE_BINARY_OP, line_num);
    node->data.op = op;                                    // Store operator
    
    node->children = (ASTNode**)malloc(sizeof(ASTNode*) * 2);
    node->children[0] = left;                              // Left operand
    node->children[1] = right;                             // Right operand
    node->child_count = 2;
    
    return node;
}
```

**Usage in parser:**
```c
// Parse: 2 + 3
ASTNode *left = make_int_node(2, yylineno);
ASTNode *right = make_int_node(3, yylineno);
ASTNode *sum = make_binary_op_node('+', left, right, yylineno);
```

---

## The print_ast() Function

### Purpose

Visualize the tree to verify your parser is correct!

### Example Output

**For:** `x = 5 + 3`

```
ASSIGN (line 1)
  IDENTIFIER: x
  BINARY_OP: +
    INT_LITERAL: 5
    INT_LITERAL: 3
```

**See the structure!**
- Assignment has 2 children: identifier and expression
- Expression is a binary operation
- Binary operation has 2 children: numbers 5 and 3

### How It Works

```c
void print_ast(ASTNode *node, int indent_level) {
    // 1. Print indentation (shows tree depth)
    for (int i = 0; i < indent_level; i++) {
        printf("  ");
    }
    
    // 2. Print node type
    printf("%s", nodetype_to_string(node->type));
    
    // 3. Print node-specific details
    switch (node->type) {
        case NODE_INT_LITERAL:
            printf(": %d", node->data.int_value);
            break;
        case NODE_IDENTIFIER:
            printf(": %s", node->data.string_value);
            break;
        // ... etc
    }
    
    printf("\n");
    
    // 4. Recursively print children (with more indentation)
    for (int i = 0; i < node->child_count; i++) {
        print_ast(node->children[i], indent_level + 1);
    }
}
```

**Indentation = Tree Depth:**
- Level 0: Root node (no indent)
- Level 1: Direct children (2 spaces)
- Level 2: Grandchildren (4 spaces)
- Level 3: Great-grandchildren (6 spaces)
- etc.

---

## Memory Management

### Allocation

Each `make_*_node()` function:
1. Calls `malloc()` to allocate node
2. Calls `malloc()` to allocate children array (if needed)
3. Calls `strdup()` to copy strings (if storing names)

**All allocated on the heap!**

### Deallocation

Call `free_ast()` when done:

```c
void free_ast(ASTNode *node) {
    if (!node) return;
    
    // 1. Free string data (if this node has it)
    if (node->type == NODE_IDENTIFIER || ...) {
        free(node->data.string_value);
    }
    
    // 2. Recursively free all children
    for (int i = 0; i < node->child_count; i++) {
        free_ast(node->children[i]);
    }
    
    // 3. Free children array
    free(node->children);
    
    // 4. Free the node itself
    free(node);
}
```

**Post-order traversal:** Free children before parent!

### Usage

```c
// Build AST
ASTNode *root = parse_program();

// Use AST
print_ast(root, 0);
// ... semantic analysis ...
// ... code generation ...

// Clean up
free_ast(root);
```

---

## Testing Your AST

### Test Program 1: Simple Expression

**Create test file:**
```c
// test_ast.c
#include "ast.h"

int main() {
    // Build: x = 5 + 3
    ASTNode *five = make_int_node(5, 1);
    ASTNode *three = make_int_node(3, 1);
    ASTNode *sum = make_binary_op_node('+', five, three, 1);
    ASTNode *x = make_identifier_node("x", 1);
    ASTNode *assign = make_assign_node(x, sum, 1);
    
    printf("AST for: x = 5 + 3\n");
    printf("==================\n");
    print_ast(assign, 0);
    
    free_ast(assign);
    return 0;
}
```

**Compile and run:**
```bash
gcc test_ast.c src/ast.c -I src -o test_ast
./test_ast
```

**Expected output:**
```
AST for: x = 5 + 3
==================
ASSIGN (line 1)
  IDENTIFIER: x
  BINARY_OP: +
    INT_LITERAL: 5
    INT_LITERAL: 3
```

### Test Program 2: If Statement

```c
// Build: if (x > 5) { return x; }
ASTNode *x1 = make_identifier_node("x", 1);
ASTNode *five = make_int_node(5, 1);
ASTNode *cond = make_binary_op_node('>', x1, five, 1);

ASTNode *x2 = make_identifier_node("x", 2);
ASTNode *ret = make_return_node(x2, 2);

ASTNode *if_stmt = make_if_node(cond, ret, 1);

print_ast(if_stmt, 0);
free_ast(if_stmt);
```

**Expected output:**
```
IF_STMT (line 1)
  BINARY_OP: >
    IDENTIFIER: x
    INT_LITERAL: 5
  RETURN_STMT (line 2)
    IDENTIFIER: x
```

---

## Integrating with Parser

### In parser.y

```yacc
%union {
    int int_val;
    float float_val;
    char *string_val;
    struct ASTNode *node;    // Add this!
}

/* Declare types for grammar rules */
%type <node> expression statement program

%%

expression:
    NUMBER
        { $$ = make_int_node($1, yylineno); }
    | expression '+' expression
        { $$ = make_binary_op_node('+', $1, $3, yylineno); }
;
```

**Explanation:**
- `$1`, `$2`, `$3` refer to the values from the rule components
- `$$` is the value produced by this rule
- `make_*_node()` creates the AST node
- Result is automatically stored in yylval for parent rule

---

## Complete Node Type Reference

### Declarations

| Node Type | Purpose | Children |
|-----------|---------|----------|
| `NODE_PROGRAM` | Root | All declarations |
| `NODE_VAR_DECL` | Variable | Optional: initializer |
| `NODE_FUNC_DECL` | Function | Parameters + body |
| `NODE_PARAM` | Parameter | None |

### Statements

| Node Type | Purpose | Children |
|-----------|---------|----------|
| `NODE_COMPOUND_STMT` | Block | All statements |
| `NODE_IF_STMT` | If | Condition, then-branch |
| `NODE_IF_ELSE_STMT` | If-else | Condition, then, else |
| `NODE_WHILE_STMT` | While | Condition, body |
| `NODE_FOR_STMT` | For | Init, cond, update, body |
| `NODE_RETURN_STMT` | Return | Optional: value |
| `NODE_EXPR_STMT` | Expression as statement | Expression |

### Expressions

| Node Type | Purpose | Children |
|-----------|---------|----------|
| `NODE_BINARY_OP` | Binary operation | Left, right |
| `NODE_UNARY_OP` | Unary operation | Operand |
| `NODE_ASSIGN` | Assignment | Identifier, value |
| `NODE_FUNC_CALL` | Function call | Arguments |
| `NODE_IDENTIFIER` | Variable reference | None |
| `NODE_INT_LITERAL` | Integer constant | None |
| `NODE_FLOAT_LITERAL` | Float constant | None |

---

## Next Steps

Now that you have AST structures:

1. ✅ **Understand AST vs Parse Tree**
2. ✅ **Know what C unions are and why we use them**
3. ✅ **Have complete ast.h and ast.c**
4. ⏭️ **Add grammar rules to parser.y** that build AST
5. ⏭️ **Test parser** with `print_ast()`
6. ⏭️ **Add semantic analysis** (type checking)
7. ⏭️ **Generate code** from AST

---

## Quick Reference

### Creating Nodes

```c
// Literals
make_int_node(42, line)
make_float_node(3.14, line)
make_identifier_node("x", line)

// Operations
make_binary_op_node('+', left, right, line)
make_unary_op_node('-', operand, line)
make_assign_node(id, value, line)

// Statements
make_if_node(cond, then_branch, line)
make_while_node(cond, body, line)
make_return_node(value, line)

// Declarations
make_var_decl_node(TYPE_INT, "x", init, line)
make_func_decl_node(TYPE_INT, "foo", params, count, body, line)
```

### Accessing Node Data

```c
switch (node->type) {
    case NODE_INT_LITERAL:
        int val = node->data.int_value;
        break;
    case NODE_IDENTIFIER:
        char *name = node->data.string_value;
        break;
    case NODE_BINARY_OP:
        char op = node->data.op;
        ASTNode *left = node->children[0];
        ASTNode *right = node->children[1];
        break;
}
```

---

## Congratulations!

You now have:
- ✅ Complete AST design
- ✅ All node types for TinyC
- ✅ Constructor functions for every node
- ✅ Pretty-printer for visualization
- ✅ Memory management functions
- ✅ Understanding of unions in C

**Your AST is ready!** Next step: Write grammar rules that use these constructors to build the tree as you parse!

**Progress:**
- ✅ Step 0: Project structure
- ✅ Step 1: Lexer
- ✅ Step 2: Parser skeleton
- ✅ Step 3: AST design ← **YOU ARE HERE**
- ⏭️ Step 4: Grammar rules
- ⏭️ Step 5: Semantic analysis
- ⏭️ Step 6: Code generation
