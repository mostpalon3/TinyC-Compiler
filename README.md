# TinyC Compiler

A complete, working compiler for TinyC - a subset of C with support for functions, control flow, and arithmetic operations. This compiler translates TinyC source code to Three-Address Code (TAC), an intermediate representation similar to what GCC and LLVM use internally.

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)]()
[![Tests](https://img.shields.io/badge/tests-10%2F10%20passing-success)]()
[![Memory Safe](https://img.shields.io/badge/memory-leak%20free-blue)]()
[![Platform](https://img.shields.io/badge/platform-macOS%20%7C%20Linux-lightgrey)]()

## ✨ Features

✅ **Complete 4-Phase Compilation Pipeline**
- Lexical analysis with Flex
- Syntax analysis with Bison (30+ grammar rules)
- Semantic analysis with type checking and scope resolution
- Code generation to Three-Address Code

✅ **Robust Symbol Table**
- Multi-level scope management (global, function, block)
- Variable and function declarations
- Scope shadowing support
- Lookup with lexical scoping

✅ **Comprehensive Error Detection**
- Undeclared variable detection
- Redeclaration errors
- Type mismatch checking
- Function argument count validation
- Syntax error reporting with line numbers

✅ **Professional Build System**
- Makefile with multiple targets
- AddressSanitizer integration for memory safety
- Automated test runner with 10 test cases
- Zero memory leaks verified

## 🚀 Quick Start

### Prerequisites

**macOS (Homebrew):**
```bash
brew install flex bison gcc
```

**Linux (Ubuntu/Debian):**
```bash
sudo apt-get install flex bison gcc make
```

### Build & Run

```bash
# Clone and build
cd "TinyC Compiler"
make clean && make

# Run a test program
./tinyc tests/test_valid_factorial.tc

# Run all tests (should see 10/10 passing ✅)
./run_tests.sh
```

### Example Program

**Input** (`example.tc`):
```c
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main(void) {
    int result;
    result = factorial(5);
    return result;
}
```

**Compile:**
```bash
./tinyc example.tc
```

**Output** (Three-Address Code):
```
BEGIN FUNCTION factorial
  PARAM n
  t1 = n <= 1
  if_false t1 goto L1
  return 1
  goto L2
L1:
  t2 = n - 1
  CALL factorial
  t3 = RETURN_VALUE
  t4 = n * t3
  return t4
L2:
END FUNCTION factorial

BEGIN FUNCTION main
  CALL factorial
  result = RETURN_VALUE
  return result
END FUNCTION main
```

## 📁 Project Structure

```
TinyC Compiler/
├── src/                          Source code
│   ├── lexer.l                  Flex lexer (tokenization)
│   ├── parser.y                 Bison parser (AST construction)
│   ├── ast.c / ast.h            Abstract Syntax Tree
│   ├── symtable.c / symtable.h  Symbol table management
│   ├── semantic.c / semantic.h  Type checking & scope analysis
│   ├── codegen.c / codegen.h    TAC generation
│   └── main.c                   Main driver
│
├── tests/                        Test suite (10 tests)
│   ├── test_valid_*.tc          Valid programs (should compile)
│   └── test_error_*.tc          Error cases (should reject)
│
├── Docs/                         Comprehensive documentation
│   ├── STEP_1_LEXER.md          Lexer implementation guide
│   ├── STEP_2_PARSER_SKELETON.md
│   ├── STEP_3_AST_DESIGN.md
│   ├── STEP_4_GRAMMAR_RULES.md
│   ├── STEP_5_SYMBOL_TABLE.md
│   ├── STEP_6_SEMANTIC_ANALYSIS.md
│   ├── STEP_7_TAC_CODEGEN.md
│   ├── INTERVIEW_PREP.md        Interview Q&A and elevator pitch
│   ├── DSA_ANALYSIS.md          Data structures & algorithms
│   ├── DEBUGGING_GUIDE.md       Complete debugging guide
│   ├── TEST_SUITE.md            Test documentation
│   └── ...
│
├── Makefile                      Build automation
├── run_tests.sh                 Automated test runner
├── .gitignore                   Git ignore rules
└── README.md                    This file
```

## 🎯 TinyC Language Specification

### Supported Features

**Data Types:**
- `int` (only type supported)
- `void` (for functions only)

**Operators:**
- Arithmetic: `+`, `-`, `*`, `/`
- Relational: `<`, `>`, `<=`, `>=`, `==`, `!=`
- Logical: `&&`, `||`, `!`

**Control Flow:**
- `if` with optional `else`
- `while` loops
- `for` loops
- `return` statements

**Functions:**
- Function definitions with parameters
- Function calls with arguments
- Recursive functions
- `void` and `int` return types

**Scoping:**
- Global variables
- Function-local variables
- Block-level scoping with `{ }`

### Important Syntax Notes

⚠️ **TinyC requires separate declaration and initialization:**

```c
// ✅ Correct:
int x;
x = 10;

// ❌ Wrong (not supported):
int x = 10;
```

⚠️ **Function parameter lists must use commas:**

```c
// ✅ Correct:
int add(int a, int b) { ... }

// ❌ Wrong:
int add(int a int b) { ... }
```

## 🔨 Build Commands

```bash
make              # Build the compiler
make clean        # Remove all generated files
make test         # Run the test suite
make debug        # Build with extra debug symbols
make memcheck     # Run with AddressSanitizer
make help         # Show all available targets
```

## 🧪 Test Suite

The project includes a comprehensive test suite with **10 tests** (all passing):

### Valid Programs (5 tests)
1. ✅ `test_valid_arithmetic.tc` - Basic arithmetic operations
2. ✅ `test_valid_nested_if.tc` - Nested conditionals
3. ✅ `test_valid_while.tc` - While loops
4. ✅ `test_valid_function.tc` - Function calls
5. ✅ `test_valid_factorial.tc` - Recursive functions

### Error Detection (5 tests)
1. ✅ `test_error_undeclared.tc` - Undeclared variable usage
2. ✅ `test_error_redecl.tc` - Variable redeclaration
3. ✅ `test_error_typemismatch.tc` - Wrong argument count
4. ✅ `test_error_syntax_semicolon.tc` - Missing semicolon
5. ✅ `test_error_syntax_brace.tc` - Mismatched braces

**Run all tests:**
```bash
./run_tests.sh
```

## 📊 Compilation Statistics

- **~2,000 lines** of C code
- **4 compilation phases** implemented
- **30+ grammar production rules**
- **14 TAC operation types**
- **10 test cases** (100% passing)
- **Zero memory leaks** (AddressSanitizer verified)

## 🐛 Debugging

The project includes comprehensive debugging support:

```bash
# Enable lexer debug output
make clean
export DEBUG_LEXER=1
make && ./tinyc test.tc

# Enable parser debug output
make clean
export YYDEBUG=1
make && ./tinyc test.tc

# Debug with lldb (macOS)
lldb ./tinyc
(lldb) b yyparse
(lldb) run tests/test_valid_arithmetic.tc
(lldb) bt

# Check for memory leaks
make memcheck FILE=tests/test_valid_factorial.tc
```

See [DEBUGGING_GUIDE.md](Docs/DEBUGGING_GUIDE.md) for complete debugging instructions.

## 📚 Documentation

**Getting Started:**
- [STEP_0_PROJECT_SETUP.md](Docs/STEP_0_PROJECT_SETUP.md) - Project overview
- [README_BUILD.md](README_BUILD.md) - Build instructions

**Implementation Guides:**
- [STEP_1_LEXER.md](Docs/STEP_1_LEXER.md) - Lexical analysis
- [STEP_2_PARSER_SKELETON.md](Docs/STEP_2_PARSER_SKELETON.md) - Parser basics
- [STEP_3_AST_DESIGN.md](Docs/STEP_3_AST_DESIGN.md) - Abstract Syntax Tree
- [STEP_4_GRAMMAR_RULES.md](Docs/STEP_4_GRAMMAR_RULES.md) - Complete grammar
- [STEP_5_SYMBOL_TABLE.md](Docs/STEP_5_SYMBOL_TABLE.md) - Symbol management
- [STEP_6_SEMANTIC_ANALYSIS.md](Docs/STEP_6_SEMANTIC_ANALYSIS.md) - Type checking
- [STEP_7_TAC_CODEGEN.md](Docs/STEP_7_TAC_CODEGEN.md) - Code generation

**Testing & Debugging:**
- [TEST_SUITE.md](Docs/TEST_SUITE.md) - Complete test documentation
- [TEST_SUITE_QUICKREF.md](Docs/TEST_SUITE_QUICKREF.md) - Quick test reference
- [DEBUGGING_GUIDE.md](Docs/DEBUGGING_GUIDE.md) - Debugging all phases
- [DEBUG_QUICKREF.md](Docs/DEBUG_QUICKREF.md) - Quick debug reference

**Interview Prep:**
- [INTERVIEW_PREP.md](Docs/INTERVIEW_PREP.md) - Questions & answers
- [DSA_ANALYSIS.md](Docs/DSA_ANALYSIS.md) - Data structures & algorithms

## 🎓 Educational Value

This compiler demonstrates:

**Data Structures:**
- N-ary trees (AST)
- Linked lists (TAC instruction list)
- Arrays (symbol table)
- Stacks (parser stack, scope stack, recursion)
- Hash tables (discussed as optimization)

**Algorithms:**
- Tree traversal (DFS, post-order, pre-order)
- Recursive descent
- Linear search
- Shift-reduce parsing
- Symbol table lookup

**Software Engineering:**
- Multi-phase architecture
- Separation of concerns
- Professional build system (Make)
- Comprehensive testing
- Memory safety (AddressSanitizer)
- Documentation

## 🔮 Potential Extensions

1. **Optimization Passes**
   - Constant folding
   - Dead code elimination
   - Common subexpression elimination

2. **x86-64 Backend**
   - Register allocation
   - Instruction selection
   - Assembly code generation

3. **Type System Extensions**
   - Float support
   - Arrays
   - Pointers
   - Structs

4. **Advanced Features**
   - Type inference
   - Anonymous functions
   - More control flow (switch, do-while)

See [INTERVIEW_PREP.md](Docs/INTERVIEW_PREP.md) for detailed extension discussions.

## 📝 License

This is an educational project for learning compiler construction.

## 🙏 Acknowledgments

Built using:
- **Flex** - Fast lexical analyzer generator
- **Bison** - GNU parser generator
- **GCC** - GNU Compiler Collection
- **AddressSanitizer** - Memory error detector

## 📧 Contact

For questions about this compiler implementation, see the comprehensive documentation in the `Docs/` folder.

---

**Status:** ✅ Complete and fully functional  
**Last Updated:** February 2026  
**All tests passing:** 10/10 ✅
