# TinyC Compiler

A simple C-like language compiler built for learning compiler construction.

## Project Structure

```
tinyc/
├── src/                    Source code for the compiler
│   ├── lexer.l            Lexical analyzer (tokenizer)
│   ├── parser.y           Syntax analyzer (grammar rules)
│   ├── symtable.c/h       Symbol table implementation
│   ├── ast.c/h            Abstract Syntax Tree structures
│   ├── codegen.c/h        Code generation
│   └── main.c             Main entry point
├── tests/                  Sample TinyC programs
│   ├── test1.tc           Basic arithmetic test
│   └── test2.tc           Control flow test
├── Makefile               Build automation
└── README.md              This file
```

## Compilation Pipeline

Understanding how source code becomes executable code:

### 1. **Lexical Analysis** (lexer.l)
   - **Input**: Raw text from .tc file
   - **Process**: Breaks text into tokens (keywords, identifiers, operators, etc.)
   - **Output**: Stream of tokens
   - **Example**: `int x = 5;` → `[INT] [IDENTIFIER:x] [ASSIGN] [NUMBER:5] [SEMICOLON]`

### 2. **Syntax Analysis** (parser.y)
   - **Input**: Token stream from lexer
   - **Process**: Checks if tokens follow grammar rules, builds AST
   - **Output**: Abstract Syntax Tree (AST)
   - **Example**: Token stream → Tree showing x = 5 is an assignment statement

### 3. **Semantic Analysis** (symtable.c)
   - **Input**: AST
   - **Process**: Type checking, variable declaration checks, scope analysis
   - **Output**: Validated AST + populated symbol table
   - **Example**: Ensures variables are declared before use, types match

### 4. **Code Generation** (codegen.c)
   - **Input**: Validated AST
   - **Process**: Converts AST to target code (assembly, bytecode, etc.)
   - **Output**: Executable code or instructions
   - **Example**: AST → Assembly instructions like `MOV`, `ADD`, `STORE`

## Building the Compiler

```bash
# Build the compiler
make

# Run on a test file
./tinyc tests/test1.tc

# Run all tests
make test

# Clean up generated files
make clean
```

## TinyC Language Features (To Be Implemented)

- **Data Types**: int
- **Operators**: +, -, *, /, =, <, >, ==
- **Control Flow**: if, while
- **Functions**: Basic function definitions and calls
- **I/O**: Basic input/output operations

## Development Workflow

1. Start with the **lexer**: Define tokens for your language
2. Build the **parser**: Define grammar rules
3. Create **AST structures**: Design your tree nodes
4. Implement **symbol table**: Track variables and functions
5. Write **code generator**: Convert AST to output code
6. Test with sample programs in `tests/`

## Prerequisites

- gcc (C compiler)
- flex (lexical analyzer generator)
- bison (parser generator)
- make (build automation)

## Resources for Learning

- **Flex Manual**: https://www.gnu.org/software/flex/manual/
- **Bison Manual**: https://www.gnu.org/software/bison/manual/
- **Compiler Design**: Look into the Dragon Book (Compilers: Principles, Techniques, and Tools)

## Current Status

This is a starter template with placeholder files. Each file contains comments
explaining what needs to be implemented. Start by implementing the lexer, then
move through each stage of the compilation pipeline.

Happy compiler building! 🚀
