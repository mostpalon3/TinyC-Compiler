# TinyC Compiler Debugging Guide (MacOS Edition)

## 📋 Table of Contents

1. [Debugging the Lexer](#1-debugging-the-lexer)
2. [Debugging the Parser](#2-debugging-the-parser)
3. [Debugging the Symbol Table](#3-debugging-the-symbol-table)
4. [Using lldb on MacOS](#4-using-lldb-on-macos)
5. [Finding Memory Leaks with AddressSanitizer](#5-finding-memory-leaks-with-addresssanitizer)

---

## 1. Debugging the Lexer

### What is the Lexer?
The lexer (also called scanner or tokenizer) reads your source code character by character and groups them into **tokens** (keywords, identifiers, numbers, operators, etc.).

Example:
```c
int x = 5;
```
Becomes tokens:
```
INT (keyword)
IDENTIFIER (x)
ASSIGN (=)
NUMBER (5)
SEMICOLON (;)
```

---

### How to Print Every Token

#### Method 1: Enable Flex Debug Mode

**Edit your `src/lexer.l` file:**

Add this at the top, right after the `%{` section:

```c
%{
#include "parser.tab.h"
#include <stdio.h>
#include <string.h>

// Add this function to print tokens
void print_token(const char* token_name, const char* lexeme) {
    printf("[TOKEN] %-15s : '%s'\n", token_name, lexeme);
}
%}

/* ... rest of lexer ... */
```

**Then modify each rule to print before returning:**

```c
/* Before modification */
"int"       { return INT; }
[a-zA-Z_][a-zA-Z0-9_]*  { yylval.string = strdup(yytext); return IDENTIFIER; }

/* After modification - add print_token calls */
"int"       { 
    print_token("INT", yytext); 
    return INT; 
}

[a-zA-Z_][a-zA-Z0-9_]*  { 
    yylval.string = strdup(yytext); 
    print_token("IDENTIFIER", yytext);
    return IDENTIFIER; 
}

[0-9]+      { 
    yylval.number = atoi(yytext); 
    print_token("NUMBER", yytext);
    return NUMBER; 
}

"="         { 
    print_token("ASSIGN", yytext); 
    return ASSIGN; 
}

";"         { 
    print_token("SEMICOLON", yytext); 
    return SEMICOLON; 
}
```

**Rebuild and run:**
```bash
make clean && make
./tinyc tests/test_valid_arithmetic.tc
```

**Output will show:**
```
[TOKEN] INT             : 'int'
[TOKEN] IDENTIFIER      : 'main'
[TOKEN] LPAREN          : '('
[TOKEN] RPAREN          : ')'
[TOKEN] LBRACE          : '{'
[TOKEN] INT             : 'int'
[TOKEN] IDENTIFIER      : 'x'
[TOKEN] SEMICOLON       : ';'
...
```

#### Method 2: Use yy_flex_debug

**Add to your `main.c` before calling `yyparse()`:**

```c
// In main.c, before yyparse()
extern int yy_flex_debug;
yy_flex_debug = 1;  // Enable Flex debug output

if (yyparse() != 0) {
    // ...
}
```

This prints Flex's internal state transitions (very verbose!).

---

### Common Flex Mistakes Beginners Make

#### Mistake 1: Wrong Pattern Order

**❌ Wrong:**
```c
[0-9]+          { return NUMBER; }
[a-zA-Z0-9_]+   { return IDENTIFIER; }  /* This will never match! */
```

**Problem:** `123abc` matches the first rule, so second rule never gets tried.

**✅ Correct:**
```c
[a-zA-Z_][a-zA-Z0-9_]*  { return IDENTIFIER; }  /* More specific first */
[0-9]+                  { return NUMBER; }
```

**Rule:** Put **more specific patterns before general ones**.

---

#### Mistake 2: Forgetting to Skip Whitespace

**❌ Wrong:**
```c
"int"       { return INT; }
/* No rule for spaces! */
```

**Problem:** Spaces between tokens cause "unrecognized character" errors.

**✅ Correct:**
```c
[ \t\n]+    { /* ignore whitespace */ }
"int"       { return INT; }
```

---

#### Mistake 3: Not Handling Comments

**❌ Wrong:**
```c
/* No rule for comments */
```

**Problem:** `// comment` or `/* comment */` causes lexer errors.

**✅ Correct:**
```c
"//".*              { /* ignore single-line comments */ }
"/*"([^*]|\*+[^*/])*\*+"/"  { /* ignore multi-line comments */ }
```

---

#### Mistake 4: Not Copying yytext for IDENTIFIER

**❌ Wrong:**
```c
[a-zA-Z_][a-zA-Z0-9_]*  { 
    yylval.string = yytext;  /* DANGEROUS! */
    return IDENTIFIER; 
}
```

**Problem:** `yytext` is reused for the next token! Your identifier name gets overwritten.

**✅ Correct:**
```c
[a-zA-Z_][a-zA-Z0-9_]*  { 
    yylval.string = strdup(yytext);  /* Copy the string! */
    return IDENTIFIER; 
}
```

---

#### Mistake 5: Forgetting to Count Lines

**❌ Wrong:**
```c
/* No line counting */
```

**Problem:** Error messages say "line 0" instead of actual line number.

**✅ Correct:**
```c
%option yylineno

%%
\n          { /* yylineno automatically incremented */ }
```

Or manually:
```c
\n          { line_num++; }
```

---

### How to Test the Lexer Independently

Create a simple test program that just tokenizes:

**Create `test_lexer.c`:**
```c
#include "parser.tab.h"
#include <stdio.h>

extern FILE *yyin;
extern int yylex();
extern char *yytext;

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <file.tc>\n", argv[0]);
        return 1;
    }
    
    yyin = fopen(argv[1], "r");
    if (!yyin) {
        perror("fopen");
        return 1;
    }
    
    int token;
    while ((token = yylex()) != 0) {
        printf("Token: %d, Text: '%s'\n", token, yytext);
    }
    
    fclose(yyin);
    return 0;
}
```

**Compile and run:**
```bash
gcc -o test_lexer test_lexer.c lex.yy.c parser.tab.c -ll
./test_lexer tests/test_valid_arithmetic.tc
```

---

## 2. Debugging the Parser

### What is the Parser?
The parser reads tokens from the lexer and builds an **Abstract Syntax Tree (AST)** according to your grammar rules.

Example:
```c
x = 5 + 3;
```

Tokens → AST:
```
    ASSIGN
    /    \
   x      ADD
         /   \
        5     3
```

---

### Enable Bison Debug Mode (YYDEBUG)

**Method 1: Edit `src/parser.y`**

Add at the top of the file, after `%{`:

```c
%{
#include <stdio.h>
#include <stdlib.h>
// ... other includes ...
%}

/* Add this BEFORE your grammar rules */
%debug

%union {
    // ... your union ...
}
```

**Method 2: Enable at runtime in `main.c`:**

```c
// In main.c, before calling yyparse()
extern int yydebug;
yydebug = 1;  // Enable parser debug output

if (yyparse() != 0) {
    // ...
}
```

**Rebuild and run:**
```bash
make clean && make
./tinyc tests/test_valid_arithmetic.tc
```

**Output shows parser state transitions:**
```
Starting parse
Entering state 0
Reading a token: Next token is token INT ()
Shifting token INT ()
Entering state 5
Reducing stack by rule 12 (line 85): type_spec -> INT
-> $$ = nterm type_spec ()
Stack now 0
Entering state 10
Reading a token: Next token is token IDENTIFIER ()
...
```

---

### Understanding Shift/Reduce Conflicts

#### What is a Shift/Reduce Conflict?

When the parser sees a token, it has two choices:
- **Shift:** Push the token onto the stack and continue
- **Reduce:** Apply a grammar rule to what's already on the stack

**Example Grammar (causes conflict):**
```yacc
expr : expr '+' expr
     | expr '*' expr
     | NUMBER
     ;
```

**Input:** `2 + 3 * 4`

**Conflict:** After reading `2 + 3`, should the parser:
- **Shift** the `*` (to make `2 + (3 * 4)`) ✓
- **Reduce** `2 + 3` first (to make `(2 + 3) * 4`) ✗

#### How to Read Conflict Warnings

**Build output shows:**
```
parser.y: warning: 4 shift/reduce conflicts [-Wconflicts-sr]
```

**To see details:**
```bash
/opt/homebrew/opt/bison/bin/bison -d -v src/parser.y
cat parser.output
```

**Look for sections like:**
```
State 15

    5 expr: expr . '+' expr
    6     | expr '+' expr .
    7     | expr . '*' expr

    '*'  shift, and go to state 18
    '*'  [reduce using rule 6 (expr)]
    $default  reduce using rule 6 (expr)
```

This shows: In state 15, seeing `*` causes a conflict.

#### How to Fix: Use Precedence

**Add to `src/parser.y` BEFORE grammar rules:**
```yacc
/* Operator precedence (lowest to highest) */
%left '+' '-'
%left '*' '/' '%'
%right UMINUS    /* unary minus */

%%
/* Grammar rules here */
```

**Explanation:**
- `%left` = left-associative: `2 + 3 + 4` = `((2 + 3) + 4)`
- `%right` = right-associative: `a = b = c` = `a = (b = c)`
- Lines listed first have **lower** precedence
- `*` is higher precedence than `+`, so `2 + 3 * 4` = `2 + (3 * 4)` ✓

---

### Using print_ast() to Verify Tree Structure

**You should have a function in `src/ast.c` like:**

```c
void print_ast(ASTNode *node, int indent) {
    if (!node) return;
    
    // Print indentation
    for (int i = 0; i < indent; i++) {
        printf("  ");
    }
    
    // Print node type
    printf("Node: %s\n", node_type_to_string(node->type));
    
    // Print node-specific info
    if (node->type == NODE_IDENTIFIER) {
        for (int i = 0; i < indent; i++) printf("  ");
        printf("  Name: %s\n", node->data.identifier);
    } else if (node->type == NODE_NUMBER) {
        for (int i = 0; i < indent; i++) printf("  ");
        printf("  Value: %d\n", node->data.number);
    } else if (node->type == NODE_BINARY_OP) {
        for (int i = 0; i < indent; i++) printf("  ");
        printf("  Operator: %c\n", node->data.op);
    }
    
    // Recursively print children
    for (int i = 0; i < node->child_count; i++) {
        print_ast(node->children[i], indent + 1);
    }
}
```

**Call it in `main.c` after parsing:**

```c
if (yyparse() == 0 && ast_root != NULL) {
    printf("\n=== AST Structure ===\n");
    print_ast(ast_root, 0);
    printf("=====================\n\n");
    
    // Continue with semantic analysis...
}
```

**Example Output:**
```
=== AST Structure ===
Node: PROGRAM
  Node: FUNCTION_DEF
    Name: main
    Node: COMPOUND_STMT
      Node: VAR_DECL
        Name: x
        Type: int
      Node: ASSIGN
        Node: IDENTIFIER
          Name: x
        Node: BINARY_OP
          Operator: +
          Node: NUMBER
            Value: 5
          Node: NUMBER
            Value: 3
=====================
```

**What to look for:**
- ✅ Tree structure matches your expectations
- ✅ Parent-child relationships correct
- ✅ Operators in the right places
- ❌ Missing nodes → grammar rule not creating them
- ❌ Extra nodes → grammar rule creating duplicates

---

### Common Parser Mistakes

#### Mistake 1: Left Recursion Without %left

**❌ Wrong:**
```yacc
/* No precedence declared */
expr : expr '+' expr
```

**✅ Correct:**
```yacc
%left '+'
%%
expr : expr '+' expr
```

---

#### Mistake 2: Not Handling Empty Productions

**❌ Wrong:**
```yacc
param_list : param
           | param_list ',' param
           /* Missing: empty list! */
           ;
```

**Problem:** Can't parse `foo()` (no parameters).

**✅ Correct:**
```yacc
param_list : /* empty */
           | param
           | param_list ',' param
           ;
```

---

#### Mistake 3: Not Building AST Nodes

**❌ Wrong:**
```yacc
expr : expr '+' expr
     { /* Forgot to create AST node! */ }
     ;
```

**✅ Correct:**
```yacc
expr : expr '+' expr
     { $$ = create_binary_op('+', $1, $3); }
     ;
```

---

## 3. Debugging the Symbol Table

### What is the Symbol Table?

The symbol table stores information about variables and functions:
- Variable names
- Types (int, void, etc.)
- Scope level (global, function, block)
- Function parameters

**Example:**
```c
int x;           // Global scope (level 0)
void foo() {     // Function scope (level 1)
    int y;       // y in scope level 1
    {
        int z;   // z in scope level 2
    }            // z out of scope
}                // y out of scope
```

---

### Print Scope Contents at Push/Pop

**Modify your `src/symtable.c` to add debug output:**

#### Add Debug Flag

```c
// At top of symtable.c
static int debug_symtable = 1;  // Set to 1 to enable, 0 to disable

// Or read from environment variable
static int debug_symtable = 0;

void symtable_init(SymbolTable *table) {
    // ... existing code ...
    
    // Check environment variable
    if (getenv("DEBUG_SYMTABLE")) {
        debug_symtable = 1;
    }
}
```

#### Add Debug Output to push_scope()

```c
void push_scope(SymbolTable *table) {
    if (table->current_scope >= MAX_SCOPE_DEPTH - 1) {
        fprintf(stderr, "Error: Maximum scope depth exceeded\n");
        exit(1);
    }
    
    table->current_scope++;
    table->scope_sizes[table->current_scope] = 0;
    
    if (debug_symtable) {
        printf("[SYMTABLE] Pushed scope, now at level %d\n", 
               table->current_scope);
    }
}
```

#### Add Debug Output to pop_scope()

```c
void pop_scope(SymbolTable *table) {
    if (table->current_scope < 0) {
        fprintf(stderr, "Error: Cannot pop global scope\n");
        exit(1);
    }
    
    if (debug_symtable) {
        printf("[SYMTABLE] Popping scope level %d (had %d symbols):\n",
               table->current_scope,
               table->scope_sizes[table->current_scope]);
        
        // Print all symbols in this scope before popping
        for (int i = 0; i < table->symbol_count; i++) {
            Symbol *sym = &table->symbols[i];
            if (sym->scope == table->current_scope) {
                printf("[SYMTABLE]   - %s (%s)\n", 
                       sym->name, 
                       sym->type == TYPE_INT ? "int" : "void");
            }
        }
    }
    
    // Remove symbols from this scope
    int i = 0;
    while (i < table->symbol_count) {
        if (table->symbols[i].scope == table->current_scope) {
            // Remove this symbol (shift remaining symbols)
            for (int j = i; j < table->symbol_count - 1; j++) {
                table->symbols[j] = table->symbols[j + 1];
            }
            table->symbol_count--;
        } else {
            i++;
        }
    }
    
    table->current_scope--;
    
    if (debug_symtable) {
        printf("[SYMTABLE] Now at scope level %d\n", table->current_scope);
    }
}
```

#### Add Debug Output to insert()

```c
int insert_symbol(SymbolTable *table, const char *name, SymbolType type) {
    // ... check for redeclaration ...
    
    // Add the symbol
    Symbol *sym = &table->symbols[table->symbol_count];
    sym->name = strdup(name);
    sym->type = type;
    sym->scope = table->current_scope;
    // ... other fields ...
    
    table->symbol_count++;
    table->scope_sizes[table->current_scope]++;
    
    if (debug_symtable) {
        printf("[SYMTABLE] Inserted '%s' (%s) at scope %d\n",
               name,
               type == TYPE_INT ? "int" : "void",
               table->current_scope);
    }
    
    return 1;
}
```

---

### Trace a Lookup Walking Up Scopes

**Modify `lookup_symbol()` to show the search:**

```c
Symbol* lookup_symbol(SymbolTable *table, const char *name) {
    if (debug_symtable) {
        printf("[SYMTABLE] Looking up '%s' (current scope: %d)\n", 
               name, table->current_scope);
    }
    
    // Search from current scope up to global scope
    for (int scope = table->current_scope; scope >= 0; scope--) {
        if (debug_symtable) {
            printf("[SYMTABLE]   Searching scope %d...\n", scope);
        }
        
        for (int i = 0; i < table->symbol_count; i++) {
            Symbol *sym = &table->symbols[i];
            if (sym->scope == scope && strcmp(sym->name, name) == 0) {
                if (debug_symtable) {
                    printf("[SYMTABLE]   ✓ Found '%s' in scope %d\n", 
                           name, scope);
                }
                return sym;
            }
        }
    }
    
    if (debug_symtable) {
        printf("[SYMTABLE]   ✗ '%s' not found in any scope\n", name);
    }
    
    return NULL;
}
```

---

### Example Output with Debug Enabled

```bash
export DEBUG_SYMTABLE=1
./tinyc tests/test_valid_function.tc
```

**Output:**
```
[SYMTABLE] Pushed scope, now at level 0
[SYMTABLE] Inserted 'add' (function) at scope 0
[SYMTABLE] Pushed scope, now at level 1
[SYMTABLE] Inserted 'a' (int) at scope 1
[SYMTABLE] Inserted 'b' (int) at scope 1
[SYMTABLE] Looking up 'a' (current scope: 1)
[SYMTABLE]   Searching scope 1...
[SYMTABLE]   ✓ Found 'a' in scope 1
[SYMTABLE] Popping scope level 1 (had 2 symbols):
[SYMTABLE]   - a (int)
[SYMTABLE]   - b (int)
[SYMTABLE] Now at scope level 0
```

---

## 4. Using lldb on MacOS

### What is lldb?

**lldb** is the debugger for MacOS (especially M1/M2 Macs). It's like having a microscope for your running program:
- Pause execution at any line
- Inspect variable values
- Step through code line by line
- See the call stack when crashes happen

**Why not gdb?** gdb doesn't work well on ARM Macs (M1/M2) and Apple Silicon.

---

### Step 1: Compile with Debug Symbols

**Edit your `Makefile`** to add `-g` flag:

```makefile
# Compiler flags
CFLAGS = -Wall -g -I/opt/homebrew/opt/flex/include -Isrc

# The -g flag tells gcc to include debug information
# This lets lldb show:
# - Variable names
# - Source file names and line numbers
# - Function names
```

**Rebuild:**
```bash
make clean && make debug
```

---

### Step 2: Start lldb

```bash
lldb ./tinyc
```

You'll see:
```
(lldb) 
```

This is the lldb prompt where you type commands.

---

### Basic lldb Commands (GDB Equivalents)

| Task | GDB Command | lldb Command | Description |
|------|-------------|--------------|-------------|
| Set breakpoint | `break main` | `b main` | Stop at function `main` |
| Set breakpoint at line | `break file.c:25` | `b file.c:25` | Stop at line 25 of file.c |
| Run program | `run arg1 arg2` | `run arg1 arg2` | Start program with arguments |
| Continue | `continue` | `c` | Resume execution |
| Next line (step over) | `next` | `n` | Execute next line, don't enter functions |
| Step into | `step` | `s` | Execute next line, enter functions |
| Print variable | `print var` | `p var` | Show value of `var` |
| Print with format | `print/x var` | `p/x var` | Show `var` in hexadecimal |
| Backtrace | `backtrace` | `bt` | Show call stack (where am I?) |
| List source | `list` | `l` | Show source code around current line |
| Quit | `quit` | `q` | Exit debugger |

---

### Example Debugging Session

**Let's debug a crash in your compiler:**

```bash
# Start lldb
lldb ./tinyc

# Set breakpoint at main
(lldb) b main
Breakpoint 1: where = tinyc`main + 28 at main.c:15, address = 0x000000010000123c

# Run with test file as argument
(lldb) run tests/test_valid_arithmetic.tc
Process 12345 launched: './tinyc' (arm64)
Process 12345 stopped
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
    frame #0: 0x000000010000123c tinyc`main(argc=2, argv=0x00000...) at main.c:15
   12   
   13   int main(int argc, char **argv) {
   14       // Parse command line arguments
-> 15       if (argc < 2) {
   16           print_usage(argv[0]);
   17           return 1;
   18       }

# Show me the arguments
(lldb) p argc
(int) $0 = 2

(lldb) p argv[1]
(char *) $1 = 0x00007ff7bfeff3e8 "tests/test_valid_arithmetic.tc"

# Continue to yyparse
(lldb) b yyparse
Breakpoint 2: where = tinyc`yyparse + 28 at parser.tab.c:1234

(lldb) c
Process 12345 resuming
Process 12345 stopped
* thread #1, stop reason = breakpoint 2.1
    frame #0: 0x000000010000567c tinyc`yyparse() at parser.tab.c:1234

# Step through parsing
(lldb) n
(lldb) n
(lldb) n

# Suppose it crashes...
# Check the backtrace to see where we were
(lldb) bt
* thread #1, queue = 'com.apple.main-thread'
  * frame #0: 0x000000010000abcd tinyc`create_node(...) at ast.c:45
    frame #1: 0x000000010000cdef tinyc`yyparse() at parser.tab.c:2567
    frame #2: 0x000000010000123c tinyc`main() at main.c:89
    frame #3: 0x00000001a2b3c4d5 dyld`start + 1234

# Oh! Crash in create_node at line 45
# Let's look at that frame
(lldb) frame select 0
frame #0: 0x000000010000abcd tinyc`create_node(...) at ast.c:45
   42       ASTNode *node = malloc(sizeof(ASTNode));
   43       node->type = type;
   44       node->child_count = 0;
-> 45       node->children[0] = left;  // CRASH HERE
   46       node->children[1] = right;
   47       return node;

# Check if node is NULL
(lldb) p node
(ASTNode *) $2 = 0x0000000000000000

# Aha! malloc returned NULL (out of memory) or...
# Actually, look at line 42 - malloc failed!
```

---

### How to Set Breakpoint at yyparse()

The parser function `yyparse()` is generated by Bison. To debug it:

```bash
lldb ./tinyc

# Set breakpoint at yyparse
(lldb) b yyparse
Breakpoint 1: where = tinyc`yyparse + 28 at parser.tab.c:1520, address = 0x...

# Or break at a specific state/rule
(lldb) b parser.tab.c:2567

# Run
(lldb) run tests/test_valid_arithmetic.tc

# When it stops at yyparse:
# Show local variables
(lldb) frame variable
(int) yystate = 0
(int) yytoken = 0
(YYSTYPE) yylval = {...}

# Step through parser
(lldb) n
(lldb) n

# Watch yystate change
(lldb) watchpoint set variable yystate
Watchpoint created: Watchpoint 1: address = 0x...

(lldb) c
Watchpoint 1 hit:
old value: 0
new value: 5
```

---

### How to Inspect an ASTNode Struct

**Suppose you have:**
```c
typedef struct ASTNode {
    NodeType type;
    union {
        char *identifier;
        int number;
        char op;
    } data;
    int child_count;
    struct ASTNode *children[10];
} ASTNode;
```

**In lldb:**
```bash
# Break somewhere after AST is created
(lldb) b semantic.c:120

(lldb) run tests/test_valid_arithmetic.tc

# When stopped, inspect a node
(lldb) p node
(ASTNode *) $0 = 0x00000001234567890

# Show all fields
(lldb) p *node
(ASTNode) $1 = {
  type = NODE_BINARY_OP
  data = {
    identifier = 0x0000000000000000
    number = 43
    op = '+'
  }
  child_count = 2
  children = {
    [0] = 0x0000000123456abc
    [1] = 0x0000000123456def
    [2] = 0x0000000000000000
    ...
  }
}

# Check the type
(lldb) p node->type
(NodeType) $2 = NODE_BINARY_OP

# Check left child
(lldb) p node->children[0]
(ASTNode *) $3 = 0x0000000123456abc

(lldb) p *node->children[0]
(ASTNode) $4 = {
  type = NODE_NUMBER
  data = {
    number = 5
  }
  ...
}

# Pretty-print the whole structure
(lldb) p node->data.op
(char) $5 = '+'

# Traverse the tree recursively
(lldb) p *node->children[0]->children[0]
```

---

### Useful lldb Tips

#### Set Breakpoint with Condition

```bash
# Only break if variable x equals 5
(lldb) b ast.c:89 -c 'x == 5'

# Only break if pointer is NULL
(lldb) b codegen.c:150 -c 'node == NULL'
```

#### Print Source Code

```bash
# Show source around current line
(lldb) l

# Show specific function
(lldb) l create_node

# Show specific file and line range
(lldb) l ast.c:40
```

#### Examine Memory

```bash
# Show 10 words of memory at address
(lldb) memory read -c 10 0x123456

# Show memory as string
(lldb) memory read -c 20 -s 1 node->data.identifier

# Show memory as integers
(lldb) memory read -c 4 -s 4 &node->child_count
```

#### Enable/Disable Breakpoints

```bash
# List all breakpoints
(lldb) breakpoint list

# Disable breakpoint 2
(lldb) breakpoint disable 2

# Enable breakpoint 2
(lldb) breakpoint enable 2

# Delete breakpoint 1
(lldb) breakpoint delete 1
```

---

## 5. Finding Memory Leaks with AddressSanitizer

### What is a Memory Leak?

**Definition:** A memory leak happens when you allocate memory with `malloc()` but forget to `free()` it. The memory stays reserved even when you're done using it.

**Simple Example:**

```c
#include <stdlib.h>
#include <string.h>

void create_greeting() {
    // Allocate memory
    char *message = malloc(100);
    strcpy(message, "Hello, World!");
    
    printf("%s\n", message);
    
    // ❌ MEMORY LEAK: Forgot to free(message)!
    // The 100 bytes are now lost forever
}

int main() {
    for (int i = 0; i < 1000; i++) {
        create_greeting();  // Leaks 100 bytes each time!
    }
    // After this loop, 100KB is leaked!
    return 0;
}
```

**Fixed version:**
```c
void create_greeting() {
    char *message = malloc(100);
    strcpy(message, "Hello, World!");
    printf("%s\n", message);
    
    free(message);  // ✅ Free the memory!
}
```

---

### Why Are Memory Leaks Bad?

1. **Wastes RAM:** Your program uses more memory than needed
2. **Can cause crashes:** Eventually run out of memory
3. **Slows down system:** Other programs can't use that memory
4. **Looks unprofessional:** Real compilers shouldn't leak!

**In a compiler:**
- Compiling 100 files could leak GBs of memory
- Server running 24/7 could crash after a few days

---

### What is AddressSanitizer?

**AddressSanitizer (ASan)** is a tool built into GCC/Clang that:
- Detects memory leaks
- Detects buffer overflows (writing past array bounds)
- Detects use-after-free (using freed memory)
- Shows exactly where the problem is (file and line number)

**Why use ASan instead of Valgrind on MacOS?**
- Valgrind doesn't work on ARM Macs (M1/M2)
- Valgrind isn't maintained for modern MacOS
- AddressSanitizer is built-in, faster, and more accurate

---

### Step 1: Add AddressSanitizer to Your Makefile

**Edit your `Makefile`:**

```makefile
# Find the CFLAGS line and add -fsanitize=address
CFLAGS = -Wall -g -fsanitize=address -I/opt/homebrew/opt/flex/include -Isrc

# Also add to LDFLAGS (linker flags)
LDFLAGS = -L/opt/homebrew/opt/flex/lib -fsanitize=address

# The rest stays the same
LIBS = -ll
```

**What does `-fsanitize=address` do?**
- Instruments every `malloc()` and `free()` call
- Adds guards around memory allocations
- Tracks what memory is allocated and freed
- Reports leaks at program exit

---

### Step 2: Rebuild with AddressSanitizer

```bash
# Clean old build
make clean

# Rebuild with AddressSanitizer enabled
make

# The executable now includes leak detection!
```

**Note:** The executable will be slightly larger and run slightly slower because of the instrumentation.

---

### Step 3: Run Your Compiler

```bash
./tinyc tests/test_valid_factorial.tc
```

**If there are no leaks:**
```
=== THREE-ADDRESS CODE ===
...
╔════════════════════════════════════════════════════════════╗
║              ✅ Compilation Successful!                    ║
╚════════════════════════════════════════════════════════════╝

# No ASan output = No leaks! ✅
```

**If there ARE leaks, you'll see:**
```
=================================================================
==12345==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 32 byte(s) in 1 object(s) allocated from:
    #0 0x1234abcd in malloc
    #1 0x1234beef in create_node ast.c:42
    #2 0x1234cafe in yyparse parser.tab.c:2567
    #3 0x1234dead in main main.c:89

SUMMARY: AddressSanitizer: 32 byte(s) leaked in 1 allocation(s).
```

---

### Step 4: Interpret AddressSanitizer Output

**Let's break down the error report:**

```
==12345==ERROR: LeakSanitizer: detected memory leaks
```
- `12345` is the process ID
- "LeakSanitizer" is the component of ASan that detects leaks

```
Direct leak of 32 byte(s) in 1 object(s) allocated from:
```
- "Direct leak" = you allocated it and never freed it
- "32 byte(s)" = size of the leak (probably sizeof(ASTNode))
- "1 object(s)" = leaked once (or leaked 1 object)

**Types of leaks:**
- **Direct leak:** `malloc()` called, never `free()`
- **Indirect leak:** You leaked an object that contained pointers to other objects

```
    #0 0x1234abcd in malloc
    #1 0x1234beef in create_node ast.c:42
    #2 0x1234cafe in yyparse parser.tab.c:2567
    #3 0x1234dead in main main.c:89
```

This is the **call stack** showing where memory was allocated:
- `#0`: The `malloc()` call itself
- `#1`: Your code called `create_node()` at line 42 of `ast.c`
- `#2`: `yyparse()` called that function at line 2567
- `#3`: `main()` called `yyparse()` at line 89

**How to fix:**
1. Go to `ast.c` line 42
2. Find the `malloc()` call
3. Make sure there's a corresponding `free()` somewhere

---

### Common Memory Leak Mistakes in Compiler Projects

Here are the most common mistakes beginners make:

---

#### Mistake 1: Not Freeing AST Nodes

**❌ Wrong:**
```c
ASTNode* create_node(NodeType type) {
    ASTNode *node = malloc(sizeof(ASTNode));
    node->type = type;
    node->child_count = 0;
    return node;
}

int main() {
    ASTNode *root = yyparse();  // Creates AST
    print_ast(root);            // Use AST
    // ❌ Never freed!
    return 0;
}
```

**✅ Correct:**
```c
// Add a free function
void free_ast(ASTNode *node) {
    if (!node) return;
    
    // Free children first (post-order traversal)
    for (int i = 0; i < node->child_count; i++) {
        free_ast(node->children[i]);
    }
    
    // Free string data if this is an identifier
    if (node->type == NODE_IDENTIFIER && node->data.identifier) {
        free(node->data.identifier);
    }
    
    // Free the node itself
    free(node);
}

int main() {
    ASTNode *root = yyparse();
    print_ast(root);
    free_ast(root);  // ✅ Clean up!
    return 0;
}
```

---

#### Mistake 2: Not Freeing strdup() Strings

**❌ Wrong:**
```c
// In lexer.l
[a-zA-Z_][a-zA-Z0-9_]*  { 
    yylval.string = strdup(yytext);  // Allocates memory
    return IDENTIFIER; 
}

// In parser.y
identifier : IDENTIFIER
           { 
               $$ = create_identifier($1);
               // ❌ Never freed $1 (the strdup'd string)!
           }
           ;
```

**✅ Correct:**
```c
// In parser.y
identifier : IDENTIFIER
           { 
               $$ = create_identifier($1);
               free($1);  // ✅ Free the strdup'd string
           }
           ;

// Or store it in the node and free it later
void free_ast(ASTNode *node) {
    // ...
    if (node->type == NODE_IDENTIFIER) {
        free(node->data.identifier);  // Free the stored string
    }
    free(node);
}
```

---

#### Mistake 3: Not Freeing Symbol Table Entries

**❌ Wrong:**
```c
int insert_symbol(SymbolTable *table, const char *name, SymbolType type) {
    Symbol *sym = &table->symbols[table->symbol_count];
    sym->name = strdup(name);  // Allocates memory
    sym->type = type;
    table->symbol_count++;
    return 1;
}

int main() {
    SymbolTable table;
    symtable_init(&table);
    insert_symbol(&table, "x", TYPE_INT);
    // ❌ Never freed symbol names!
    return 0;
}
```

**✅ Correct:**
```c
void symtable_free(SymbolTable *table) {
    for (int i = 0; i < table->symbol_count; i++) {
        free(table->symbols[i].name);  // Free each name
    }
    table->symbol_count = 0;
}

int main() {
    SymbolTable table;
    symtable_init(&table);
    insert_symbol(&table, "x", TYPE_INT);
    symtable_free(&table);  // ✅ Clean up!
    return 0;
}
```

---

#### Mistake 4: Not Freeing TAC Instructions

**❌ Wrong:**
```c
void emit(TACCode *code, char *result, char *arg1, char *arg2, TACOp op) {
    TACInstruction *instr = malloc(sizeof(TACInstruction));
    instr->result = strdup(result);  // Allocates
    instr->arg1 = arg1 ? strdup(arg1) : NULL;  // Allocates
    instr->arg2 = arg2 ? strdup(arg2) : NULL;  // Allocates
    instr->op = op;
    instr->next = NULL;
    
    // Add to list...
}

int main() {
    TACCode code;
    tac_init(&code);
    emit(&code, "t1", "x", "5", OP_ADD);
    print_tac(&code);
    // ❌ Never freed instructions or strings!
    return 0;
}
```

**✅ Correct:**
```c
void tac_free(TACCode *code) {
    TACInstruction *current = code->head;
    while (current) {
        TACInstruction *next = current->next;
        
        // Free all strings in this instruction
        free(current->result);
        if (current->arg1) free(current->arg1);
        if (current->arg2) free(current->arg2);
        
        // Free the instruction itself
        free(current);
        
        current = next;
    }
    code->head = NULL;
    code->tail = NULL;
}

int main() {
    TACCode code;
    tac_init(&code);
    emit(&code, "t1", "x", "5", OP_ADD);
    print_tac(&code);
    tac_free(&code);  // ✅ Clean up!
    return 0;
}
```

---

#### Mistake 5: Leaking on Error Paths

**❌ Wrong:**
```c
ASTNode* parse_function() {
    ASTNode *node = malloc(sizeof(ASTNode));
    
    if (some_error) {
        fprintf(stderr, "Error!\n");
        return NULL;  // ❌ Leaked node!
    }
    
    return node;
}
```

**✅ Correct:**
```c
ASTNode* parse_function() {
    ASTNode *node = malloc(sizeof(ASTNode));
    
    if (some_error) {
        fprintf(stderr, "Error!\n");
        free(node);  // ✅ Free before returning!
        return NULL;
    }
    
    return node;
}
```

---

### Complete Example: Finding and Fixing a Leak

**1. You see this error:**
```
==12345==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 48 byte(s) in 2 object(s) allocated from:
    #0 0x... in malloc
    #1 0x... in create_tac_instruction codegen.c:78
    #2 0x... in emit codegen.c:95
    #3 0x... in gen_expr codegen.c:180
```

**2. Go to codegen.c line 78:**
```c
TACInstruction* create_tac_instruction(...) {
    TACInstruction *instr = malloc(sizeof(TACInstruction));  // Line 78
    // ...
    return instr;
}
```

**3. Find where you should free it:**
```c
// In main.c or codegen.c
void tac_free(TACCode *code) {
    TACInstruction *curr = code->head;
    while (curr) {
        TACInstruction *next = curr->next;
        free(curr->result);
        free(curr->arg1);
        free(curr->arg2);
        free(curr);  // ✅ Add this!
        curr = next;
    }
}
```

**4. Make sure it's called:**
```c
// In main.c
int main() {
    // ... compilation ...
    print_tac(&code);
    tac_free(&code);  // ✅ Add this!
    return 0;
}
```

**5. Rebuild and test:**
```bash
make clean && make
./tinyc tests/test_valid_arithmetic.tc
# No ASan errors = Fixed! ✅
```

---

### Tips for Avoiding Memory Leaks

1. **Every `malloc()` needs a `free()`**
   - Write the `free()` right after writing `malloc()`
   - Don't wait until later!

2. **Every `strdup()` needs a `free()`**
   - `strdup()` calls `malloc()` internally
   - Treat it like `malloc()`

3. **Use Valgrind alternatives:**
   - AddressSanitizer (on MacOS)
   - Leaks command: `leaks --atExit -- ./tinyc test.tc`

4. **Write cleanup functions:**
   ```c
   void cleanup() {
       free_ast(ast_root);
       symtable_free(&symtable);
       tac_free(&tac_code);
   }
   ```

5. **Test with AddressSanitizer enabled:**
   ```bash
   make clean && make
   ./run_tests.sh  # All tests with leak detection!
   ```

---

## 🎓 Summary Checklist

### Debugging the Lexer
- [ ] Add `print_token()` calls to see each token
- [ ] Check pattern order (specific before general)
- [ ] Handle whitespace and comments
- [ ] Use `strdup()` for identifiers
- [ ] Count lines with `yylineno`

### Debugging the Parser
- [ ] Enable YYDEBUG with `%debug` and `yydebug=1`
- [ ] Read shift/reduce conflicts in `parser.output`
- [ ] Use `%left`/`%right` for operator precedence
- [ ] Call `print_ast()` to verify tree structure
- [ ] Check that every rule builds AST nodes

### Debugging the Symbol Table
- [ ] Add debug prints to `push_scope()` and `pop_scope()`
- [ ] Trace `lookup_symbol()` walking up scopes
- [ ] Verify symbols are inserted at correct scope level
- [ ] Check that pop removes symbols properly

### Using lldb
- [ ] Compile with `-g` flag for debug symbols
- [ ] Know basic commands: `b`, `run`, `n`, `s`, `p`, `bt`
- [ ] Set breakpoints at `main`, `yyparse`, crash locations
- [ ] Inspect structs with `p *node`
- [ ] Use `bt` to see call stack on crashes

### Finding Memory Leaks
- [ ] Understand what a memory leak is
- [ ] Add `-fsanitize=address` to CFLAGS and LDFLAGS
- [ ] Rebuild: `make clean && make`
- [ ] Run and read AddressSanitizer output
- [ ] Free AST nodes, symbol names, TAC instructions
- [ ] Free on ALL code paths (including errors)
- [ ] Write and call cleanup functions

---

## 🚀 Quick Command Reference

```bash
# Rebuild with debug symbols
make clean && make debug

# Run with lexer debug
export FLEX_DEBUG=1
./tinyc test.tc

# Run with parser debug  
./tinyc test.tc  # if yydebug=1 in code

# Run with symbol table debug
export DEBUG_SYMTABLE=1
./tinyc test.tc

# Start debugger
lldb ./tinyc
(lldb) b main
(lldb) run test.tc
(lldb) n
(lldb) p variable
(lldb) bt
(lldb) q

# Check for memory leaks
make clean && make  # with -fsanitize=address
./tinyc test.tc
# No output = no leaks!

# Run all tests with leak detection
./run_tests.sh
```

---

**Happy Debugging!** 🐛🔍✨

**Remember:** Debugging is detective work. Use these tools to gather clues, form hypotheses, and test them. Every bug you fix makes you a better programmer!
