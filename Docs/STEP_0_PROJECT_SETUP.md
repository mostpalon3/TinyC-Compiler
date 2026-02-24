# Step 0: Project Structure Setup

## Overview
Before writing any compiler code, you need a well-organized project structure. This step creates all the necessary folders and placeholder files for your TinyC compiler project.

## What We Created

### Directory Structure
```
tinyc/
├── src/                    # All compiler source code
│   ├── lexer.l            # Flex lexical analyzer
│   ├── parser.y           # Bison parser/grammar
│   ├── symtable.c         # Symbol table implementation
│   ├── symtable.h         # Symbol table header
│   ├── ast.c              # AST implementation
│   ├── ast.h              # AST header
│   ├── codegen.c          # Code generator implementation
│   ├── codegen.h          # Code generator header
│   └── main.c             # Compiler entry point
├── tests/                  # Test programs
│   ├── test1.tc           # Basic arithmetic test
│   └── test2.tc           # Control flow test
├── Makefile               # Build automation
└── README.md              # Project documentation
```

---

## Detailed File Explanations

### 1. Lexer (src/lexer.l) - The Tokenizer

**Purpose:** Break source code into tokens (smallest meaningful units)

**What it does:**
- Reads source code character by character
- Recognizes patterns (keywords, numbers, operators, identifiers)
- Converts them into tokens that the parser can understand

**Think of it as:** Reading a sentence and identifying each word's role
- "int" → KEYWORD token
- "x" → IDENTIFIER token
- "=" → OPERATOR token
- "42" → NUMBER token
- ";" → PUNCTUATION token

**Example Input:**
```c
int x = 42;
```

**Example Output (Token Stream):**
```
INT_KEYWORD
IDENTIFIER(x)
ASSIGN_OP
NUMBER(42)
SEMICOLON
```

**What You'll Implement Later:**
- Regular expressions for each token type
- Rules for keywords (int, if, while, return)
- Rules for operators (+, -, *, /, =, <, >)
- Rules for identifiers (variable names)
- Rules for numbers
- Handling whitespace and comments

---

### 2. Parser (src/parser.y) - The Grammar Checker

**Purpose:** Check syntax correctness and build an Abstract Syntax Tree (AST)

**What it does:**
- Takes tokens from the lexer
- Checks if they follow your language's grammar rules
- Builds a tree structure representing the program

**Think of it as:** Checking if words form valid sentences with proper grammar

**Example:**
```
Tokens: IDENTIFIER(x) ASSIGN NUMBER(42)
Grammar Rule: assignment → IDENTIFIER = expression
Result: Valid! Build an assignment node in the AST
```

**What You'll Implement Later:**
- Grammar rules for expressions (x + y, a * b / c)
- Grammar rules for statements (assignments, if, while, return)
- Grammar rules for declarations (int x;)
- Operator precedence (* before +)
- Building AST nodes as you parse

**AST Example:**
For `x = 2 + 3`, the parser builds:
```
      =
     / \
    x   +
       / \
      2   3
```

---

### 3. Symbol Table (src/symtable.h and src/symtable.c)

**Purpose:** Keep track of all identifiers (variables, functions) in your program

**What it does:**
- Stores information about every variable and function
- Records their types, scopes, and memory locations
- Checks for errors (undefined variables, duplicate declarations)

**Think of it as:** A dictionary that maps names to their properties

**Information Stored:**
- **Name:** "count"
- **Type:** int
- **Scope:** local to function main
- **Memory location:** offset 4 from stack base
- **Line declared:** 5

**Example Usage:**
```c
int x;        // Symbol table: insert "x" as type int
int x;        // Error! "x" already declared
y = 5;        // Error! "y" not declared
x = 5;        // OK! "x" exists in symbol table
```

**What You'll Implement Later:**
- Hash table or linked list to store symbols
- Functions to insert, lookup, and delete symbols
- Scope management (global vs local variables)
- Type checking (ensuring operations match types)

---

### 4. Abstract Syntax Tree (src/ast.h and src/ast.c)

**Purpose:** Represent your program as a tree structure

**What it does:**
- Defines node types for different language constructs
- Provides functions to create, traverse, and manipulate the tree
- Makes it easy to analyze and transform programs

**Think of it as:** A family tree, but for code structure

**Node Types You'll Need:**
- **Expression nodes:** numbers, variables, binary operations
- **Statement nodes:** assignments, if statements, while loops
- **Declaration nodes:** variable declarations, function declarations

**Example Program:**
```c
int main() {
    int x;
    x = 10 + 5;
    return x;
}
```

**Example AST Structure:**
```
Program
 └─ Function(main)
     └─ Block
         ├─ Declaration(x, int)
         ├─ Assignment
         │   ├─ Variable(x)
         │   └─ BinaryOp(+)
         │       ├─ Number(10)
         │       └─ Number(5)
         └─ Return
             └─ Variable(x)
```

**What You'll Implement Later:**
- Node structures for each construct type
- Constructor functions (create_number_node, create_binop_node)
- Tree traversal functions
- Pretty-printing for debugging
- Memory cleanup functions

---

### 5. Code Generator (src/codegen.h and src/codegen.c)

**Purpose:** Convert the AST into executable code

**What it does:**
- Walks through the AST
- For each node, generates corresponding target code
- Manages registers and memory
- Handles control flow (jumps for if/while)

**Think of it as:** Translating structured thoughts into specific actions

**Example:**
AST for `x = 2 + 3` generates:
```assembly
MOV  R1, 2        ; Load 2 into register R1
MOV  R2, 3        ; Load 3 into register R2
ADD  R1, R1, R2   ; Add R2 to R1, store in R1
STORE R1, [x]     ; Store R1 into memory location of x
```

**What You'll Implement Later:**
- Functions to process each AST node type
- Register allocation strategy
- Label generation for jumps
- Target code output (assembly, three-address code, etc.)

**Code Generation Process:**
1. Start at root of AST
2. For each node, recursively generate code for children
3. Combine child code with current node's operation
4. Emit the resulting instructions

---

### 6. Main Program (src/main.c)

**Purpose:** Tie everything together - the compiler's entry point

**What it does:**
- Handles command-line arguments
- Opens input file
- Calls the lexer and parser
- Triggers code generation
- Reports errors

**Think of it as:** The conductor of an orchestra, coordinating all parts

**Execution Flow:**
```
1. Parse command line: ./tinyc input.tc
2. Open file: input.tc
3. Initialize symbol table
4. Set lexer to read from file
5. Call parser (parser calls lexer for tokens)
6. If parsing successful: call code generator
7. If errors: report them
8. Clean up and exit
```

**What's Already Implemented:**
- Command-line argument checking
- File opening with error handling
- Basic structure to call parser
- Error reporting framework

**What You'll Enhance Later:**
- Enabling symbol table initialization
- Enabling code generation call
- Adding optimization passes
- Better error messages with line numbers

---

### 7. Test Programs (tests/)

**Purpose:** Sample TinyC programs to test your compiler

#### test1.tc - Basic Arithmetic
```c
int main() {
    int x;
    int y;
    int result;
    
    x = 10;
    y = 20;
    result = x + y * 2;
    
    return result;
}
```

**Tests:**
- Variable declarations
- Assignments
- Arithmetic expressions
- Operator precedence (multiplication before addition)

#### test2.tc - Control Flow
```c
int main() {
    int count;
    int sum;
    
    count = 0;
    sum = 0;
    
    while (count < 10) {
        sum = sum + count;
        count = count + 1;
    }
    
    if (sum > 40) {
        return 1;
    }
    
    return 0;
}
```

**Tests:**
- While loops
- Conditional statements (if)
- Comparison operators (<, >)
- Multiple statements in blocks

**What You'll Add Later:**
- More complex test cases
- Functions with parameters
- Nested control structures
- Edge cases and error conditions

---

### 8. Makefile - Build Automation

**Purpose:** Automate the compilation process

**What it does:**
1. Runs flex on lexer.l → generates lex.yy.c
2. Runs bison on parser.y → generates parser.tab.c and parser.tab.h
3. Compiles all C files
4. Links everything into executable

**Key Targets:**
- `make` or `make all` → Build the compiler
- `make clean` → Remove generated files
- `make test` → Build and run test programs

**Build Process:**
```
src/lexer.l  ---[flex]---> lex.yy.c
src/parser.y ---[bison]--> parser.tab.c + parser.tab.h
       ↓                         ↓
    [gcc]                     [gcc]
       ↓                         ↓
    *.o files ----[gcc]-----> tinyc (executable)
```

---

## Why This Structure?

### Separation of Concerns
Each file has one clear responsibility:
- Lexer only tokenizes
- Parser only checks syntax
- Code generator only produces output

This makes debugging easier - if tokenization fails, check lexer.l

### Standard Compiler Architecture
This structure follows the classic compiler pipeline taught in universities and used in real compilers:
```
Source → Lexer → Parser → Semantic Analysis → Code Gen → Output
```

### Modularity
Each component can be:
- Developed independently
- Tested separately
- Modified without affecting others
- Reused in different projects

### Educational Value
Following this structure helps you understand:
- How professional compilers are organized
- The role of each compilation phase
- How complex systems are built incrementally

---

## What's Next?

Now that your project structure is set up, you'll implement each component:

1. **Step 1:** Implement the lexer (tokenization)
2. **Step 2:** Implement the parser (syntax analysis)
3. **Step 3:** Build the symbol table (semantic analysis)
4. **Step 4:** Create AST structures
5. **Step 5:** Implement code generation

Each step will build on the previous one, gradually creating a working compiler!

---

## Quick Reference

### File Extensions
- `.l` → Flex lexer specification
- `.y` → Bison parser specification
- `.c` → C implementation files
- `.h` → C header files
- `.tc` → TinyC source files (your language)

### Tools You'll Use
- **flex** → Generates lexical analyzer from .l file
- **bison** → Generates parser from .y file
- **gcc** → Compiles C code
- **make** → Automates build process

### Common Commands
```bash
# Build your compiler
make

# Run your compiler on a test
./tinyc tests/test1.tc

# Clean up
make clean

# Run all tests
make test
```

---

## Understanding the Flow (Beginner's Mental Model)

Think of your compiler as a factory assembly line:

1. **Lexer** = Quality Control Inspector
   - Checks each raw material (character)
   - Groups them into components (tokens)
   - Rejects invalid materials

2. **Parser** = Assembly Supervisor
   - Ensures components fit together correctly
   - Builds intermediate structure (AST)
   - Follows blueprint (grammar rules)

3. **Symbol Table** = Inventory Manager
   - Keeps track of all parts (variables)
   - Records specifications (types)
   - Prevents duplicate orders

4. **Code Generator** = Final Assembly
   - Takes structured product (AST)
   - Produces finished output (machine code)
   - Optimizes for efficiency

5. **Main** = Factory Manager
   - Coordinates all departments
   - Handles orders (file input)
   - Reports status (errors/success)

---

## Tips for Success

1. **Read the comments** in each file - they explain what to implement
2. **Build incrementally** - get one piece working before moving on
3. **Test frequently** - use test1.tc and test2.tc often
4. **Start simple** - implement basic features before complex ones
5. **Debug systematically** - trace through each compiler phase
6. **Use print statements** - helps understand what's happening
7. **Refer to the README** - it has the big picture view

---

## Common Beginner Questions

**Q: Do I need to implement everything at once?**
A: No! Start with the lexer, then parser, then the rest. Each step builds on the previous.

**Q: What if I don't understand flex/bison?**
A: The files have extensive comments. Also check the resources in README.md.

**Q: Can I change the structure?**
A: Yes, but this structure is industry-standard for good reasons. Understand it first.

**Q: What language will my compiler output?**
A: You decide! Common choices: x86 assembly, three-address code, or even C.

**Q: How do I test if something works?**
A: Add print statements in each phase to see what's happening. Test with simple inputs first.

---

## Congratulations!

You now have a complete project structure for your TinyC compiler. Every file has detailed comments explaining what it does and what you need to implement.

**Your project is ready!** Time to move on to Step 1: Implementing the Lexer.
