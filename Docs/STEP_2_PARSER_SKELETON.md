# Step 2: Setting Up the Parser Skeleton

## What is YACC/Bison?

**YACC** (Yet Another Compiler Compiler) and **Bison** (GNU's YACC) are parser generators.

### What Does a Parser Do?

The parser is the **second stage** of compilation:

```
Source Code → Lexer (Tokens) → Parser (AST) → Semantic Analysis → Code Generation
```

**Parser's Job:**
1. Receives tokens from the lexer
2. Checks if tokens follow grammar rules (syntax checking)
3. Builds an Abstract Syntax Tree (AST)
4. Reports syntax errors

###  How Flex and Bison Work Together

```
┌─────────────────────────────────────────────────────────────┐
│                    COMPILATION FLOW                          │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  Source Code (test1.tc)                                     │
│         │                                                    │
│         ▼                                                    │
│  ┌─────────────┐                                            │
│  │   LEXER     │  ← You write: lexer.l                     │
│  │   (Flex)    │  ← Flex generates: lex.yy.c              │
│  └──────┬──────┘                                            │
│         │ Token Stream: INT, IDENTIFIER("x"), '=', NUMBER(5)│
│         ▼                                                    │
│  ┌─────────────┐                                            │
│  │   PARSER    │  ← You write: parser.y                    │
│  │   (Bison)   │  ← Bison generates: parser.tab.c          │
│  └──────┬──────┘                      parser.tab.h          │
│         │ Abstract Syntax Tree (AST)                        │
│         ▼                                                    │
│  ┌─────────────┐                                            │
│  │  SEMANTIC   │                                            │
│  │  ANALYSIS   │                                            │
│  └─────────────┘                                            │
└─────────────────────────────────────────────────────────────┘
```

### Communication Between Lexer and Parser

**1. Token Definitions (parser.tab.h)**

When Bison processes `parser.y`, it generates `parser.tab.h`:

```c
#define INT 258
#define IF 259
#define WHILE 260
#define NUMBER 261
#define IDENTIFIER 262
// ... etc
```

The lexer includes this file and returns these token numbers.

**2. Token Values (yylval)**

For tokens that carry data, the lexer uses `yylval`:

```c
// In lexer:
{INTEGER}  { 
    yylval.int_val = atoi(yytext);  // Store the number value
    return NUMBER;  // Return token type
}

// Parser receives:
// Token type: NUMBER (261)
// Token value: yylval.int_val = 42
```

**3. Parser Calls Lexer**

The parser repeatedly calls `yylex()` to get tokens:

```c
// Inside parser (generated code):
int token1 = yylex();  // Lexer returns INT
int token2 = yylex();  // Lexer returns IDENTIFIER, sets yylval.string_val
int token3 = yylex();  // Lexer returns '='
int token4 = yylex();  // Lexer returns NUMBER, sets yylval.int_val
// ...parser checks if these form valid syntax
```

---

## Parser.y Sections Explained

### 1. C Declarations (`%{ ... %}`)

```yacc
%{
#include <stdio.h>
#include <stdlib.h>
int yylex(void);           // Declare lexer function
void yyerror(const char *s); // Declare error function
extern int yylineno;        // Access line number from lexer
%}
```

**What goes here:** Headers, function declarations, global variables

### 2. The %union Block

```yacc
%union {
    int int_val;
    float float_val;
    char *string_val;
}
```

**What is %union?**
- Defines the **type** of `yylval`
- C's `union` type - can hold ONE of these types at a time
- Field names must match what lexer uses

**Example:**
```c
// Lexer sets:
yylval.int_val = 42;      // When returning NUMBER
yylval.string_val = "x";  // When returning IDENTIFIER

// Parser accesses:
printf("Got number: %d\n", yylval.int_val);
printf("Got identifier: %s\n", yylval.string_val);
```

### 3. Token Declarations (%token)

```yacc
%token INT IF WHILE          // Tokens without values
%token <int_val> NUMBER       // Token with integer value
%token <string_val> IDENTIFIER // Token with string value
```

**Syntax:**
- `%token NAME` - Simple token (keyword, operator)
- `%token <field> NAME` - Token with associated value

**Categories:**
1. **Keywords:** `INT`, `IF`, `WHILE`, `RETURN`
2. **Operators:** `EQ` (==), `NE` (!=), `AND` (&&), `OR` (||)
3. **Literals:** `NUMBER`, `FLOAT_LITERAL` (with values)
4. **Identifiers:** `IDENTIFIER` (with string value)
5. **Single-char:** `+`, `-`, `*`, `/` (used directly, no %token needed)

### 4. Operator Precedence (%left, %right)

#### Why Do We Need Precedence?

**Problem:** `2 + 3 * 4` is ambiguous

**Without precedence rules:**
- Option 1: `(2 + 3) * 4` = 20
- Option 2: `2 + (3 * 4)` = 14

**We want Option 2!** (multiplication before addition)

#### How Precedence Works

```yacc
/* Rules listed FIRST have LOWER precedence (evaluated last) */
%right '='        /* Lowest: assignment */
%left OR          /* Logical OR */
%left AND         /* Logical AND */
%left EQ NE       /* Equality */
%left '<' '>' LE GE  /* Relational */
%left '+' '-'     /* Addition/Subtraction */
%left '*' '/'     /* Multiplication/Division */
%right '!'        /* Highest: unary NOT */
```

#### Associativity

**%left - Left Associative:**
```
a + b + c  means  (a + b) + c
```
Evaluate left to right.

**%right - Right Associative:**
```
a = b = c  means  a = (b = c)
```
Evaluate right to left. Used for assignment!

#### Complete Example

```
Expression: !a || b && c + d * e == f

Evaluation order (highest to lowest precedence):
1. d * e              (*, highest precedence)
2. c + (d*e)          (+)
3. !a                 (! unary operator)
4. (c+(d*e)) == f     (== equality)
5. b && ((c+(d*e))==f) (&&)
6. (!a) || (b&&...)   (||)
7. Assignment would go last if there was one
```

**Why It Matters:**
- Without precedence: Bison reports "shift/reduce conflicts"
- Parser doesn't know which way to group operations
- Results in incorrect AST or parsing errors

---

## Testing the Skeleton

### What We Built

```bash
make skeleton
```

This command:
1. ✅ Generates lexer from `lexer.l`
2. ✅ Generates parser from `parser.y`
3. ✅ Compiles and links everything
4. ✅ Tests with empty file
5. ✅ Confirms lexer/parser communication

### Output Explained

```
→ Generating lexer with Flex...
  ✓ Generated lex.yy.c              ← C code for lexer

→ Generating parser with Bison...
  ✓ Generated parser.tab.c          ← C code for parser
  ✓ Generated parser.tab.h          ← Token definitions

→ Compiling minimal test...
  ✓ Compiled lex.yy.o
  ✓ Compiled parser.tab.o
  ✓ Compiled main.o
  ✓ Linked into tinyc executable

→ Testing with empty file...
  TinyC Compiler
  Parsing successful! (Empty program)  ← IT WORKS!
```

### What "Parsing successful" Means

1. **Lexer ran:** `yylex()` was called
2. **Parser ran:** `yyparse()` executed
3. **They communicated:** Token definitions matched
4. **No linker errors:** All symbols resolved
5. **Grammar matched:** Empty input matched program rule

---

## macOS Configuration

### Why Different from Linux?

**Problem on macOS:**
- Homebrew's Flex uses different library names
- Library `-lfl` doesn't exist
- Need to use `-ll` instead

### Makefile Changes

```makefile
# Include paths for Homebrew Flex
CFLAGS = -Wall -g -I/opt/homebrew/opt/flex/include

# Library paths for Homebrew
LDFLAGS = -L/opt/homebrew/opt/flex/lib

# Use -ll instead of -lfl
LIBS = -ll
```

### Why This Works

| Linux | macOS (Homebrew) |
|-------|------------------|
| Uses `-lfl` | Uses `-ll` |
| System flex | Homebrew flex at `/opt/homebrew/opt/flex` |
| Libraries in standard paths | Need explicit `-L` flag |

---

## File Relationships

### What Each File Does

```
src/lexer.l          → [flex]  → lex.yy.c
src/parser.y         → [bison] → parser.tab.c + parser.tab.h
                                      ↓
                                (token definitions)
                                      ↓
                                Used by lexer

src/main.c           → Calls yyparse()
                     → yyparse() calls yylex()
                     → Communication happens via tokens and yylval
```

### Generated Files

```
lex.yy.c         - Lexer implementation (C code)
parser.tab.c     - Parser implementation (C code)  
parser.tab.h     - Token definitions (#define INT 258, etc.)
```

**Important:** These are generated automatically. Don't edit them!

### Build Process

```bash
# Step 1: Generate lexer
flex src/lexer.l          # Creates lex.yy.c

# Step 2: Generate parser
bison -d src/parser.y     # Creates parser.tab.c and parser.tab.h

# Step 3: Compile
gcc -c lex.yy.c           # Compile lexer
gcc -c parser.tab.c       # Compile parser
gcc -c src/main.c         # Compile main

# Step 4: Link
gcc lex.yy.o parser.tab.o src/main.o -o tinyc -ll
```

---

## Current Parser Grammar

### The Start Rule

```yacc
program:
    /* empty */
    {
        printf("Parsing successful! (Empty program)\n");
    }
;
```

**What this means:**
- `program` is the top-level rule
- `/* empty */` means it matches empty input
- When matched, prints success message
- Currently accepts only empty files!

### Next Steps

You'll add more rules:

```yacc
program:
    declaration_list
;

declaration_list:
    declaration
    | declaration_list declaration
;

declaration:
    INT IDENTIFIER ';'
    | INT IDENTIFIER '=' expression ';'
;

expression:
    NUMBER
    | IDENTIFIER
    | expression '+' expression
    | expression '*' expression
;
```

---

## Understanding yyerror

```c
void yyerror(const char *s) {
    fprintf(stderr, "Syntax Error at line %d: %s\n", yylineno, s);
}
```

**When is this called?**
- Parser encounters unexpected token
- Missing required token (e.g., no semicolon)
- Invalid syntax structure

**Example:**
```c
// Input: int x +
// Parser expects: int IDENTIFIER ';'
// Error: After 'x', sees '+' but expects ';'
// Calls: yyerror("syntax error")
// Output: Syntax Error at line 1: syntax error
```

**Why line numbers matter:**
```
Good error: Syntax Error at line 42: unexpected token
vs
Bad error:  Error: syntax error  (where??)
```

---

## Common Warnings (Safe to Ignore)

### Flex Warnings

```
warning: unused function 'yyunput'
warning: function 'input' is not needed
```

**Why:** Flex generates helper functions you might not use. Harmless.

### Clang Warnings

```
warning: argument unused during compilation: '-L/opt/homebrew/opt/flex/lib'
```

**Why:** Link flag used during link stage, not compile stage. Harmless.

---

## Testing Your Setup

### Test 1: Empty File
```bash
touch empty.tc
./tinyc empty.tc
```
**Expected:** "Parsing successful! (Empty program)"

### Test 2: Invalid Input
```bash
echo "garbage123" | ./tinyc /dev/stdin
```
**Expected:** "Syntax Error at line 1: syntax error"

### Test 3: Lexer Working
```bash
echo "int x" | ./tinyc /dev/stdin
```
**Expected:** Syntax error (no semicolon)

This confirms:
- Lexer recognizes tokens (INT, IDENTIFIER)
- Parser expects more (semicolon)
- Error reporting works

---

## Next Steps

### 1. Add Grammar Rules (Step 3)

Expand the parser to handle actual TinyC syntax:
- Declarations: `int x;`
- Assignments: `x = 5;`
- Expressions: `a + b * c`
- Control flow: `if`, `while`, `for`

### 2. Build AST Structures (Step 4)

Create node types for the syntax tree:
```c
typedef struct ASTNode {
    NodeType type;
    // ... node data
} ASTNode;
```

### 3. Generate Code (Step 5)

Walk the AST and produce output code.

---

## Quick Reference

### Bison Directives

| Directive | Purpose |
|-----------|---------|
| `%union` | Define yylval type |
| `%token` | Declare tokens |
| `%token <type>` | Token with value |
| `%type <type>` | Non-terminal type |
| `%left` | Left associative |
| `%right` | Right associative |
| `%start` | Set start symbol | ### Communication Flow

```
Input Source → Lexer (yylex) → Tokens → Parser (yyparse) → AST

Data shared via:
- Token numbers (return value of yylex)
- Token values (yylval)
- Line numbers (yylineno)
```

### Build Commands

```bash
make            # Build complete compiler
make skeleton   # Test lexer/parser only
make clean      # Remove generated files
make test       # Run test suite
```

---

## Troubleshooting

### "undefined reference to yylex"
**Fix:** Include `lex.yy.c` in compilation

### "undefined reference to yywrap"
**Fix:** Add `%option noyywrap` to lexer or link with `-ll`

### "INT undeclared"
**Fix:** Ensure lexer includes `parser.tab.h`

### "shift/reduce conflict"
**Fix:** Add precedence rules for operators

---

## Congratulations!

You now have a working lexer and parser skeleton that:
- ✅ Tokenizes TinyC source code
- ✅ Communicates via tokens and yylval
- ✅ Reports errors with line numbers
- ✅ Compiles and links on macOS
- ✅ Is ready for grammar rules to be added

**Your compiler is taking shape!**

**Progress:**
- ✅ Step 0: Project structure
- ✅ Step 1: Lexer implemented
- ✅ Step 2: Parser skeleton ← **YOU ARE HERE**
- ⏭️ Step 3: Grammar rules
- ⏭️ Step 4: AST construction
- ⏭️ Step 5: Code generation
