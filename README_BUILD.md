# TinyC Compiler - Build and Usage Guide

## Complete Compiler Pipeline

```
Source Code (.tc)
      ↓
  [LEXER]  ← Flex generates from lexer.l
      ↓
  [PARSER] ← Bison generates from parser.y
      ↓
  [AST]    ← Abstract Syntax Tree
      ↓
  [SEMANTIC ANALYZER] ← Type checking, symbol resolution
      ↓
  [CODE GENERATOR] ← Three-Address Code (TAC)
      ↓
  Output (.tac or stdout)
```

---

## Quick Start

### 1. Build the Compiler
```bash
make
```

### 2. Run on a Test File
```bash
# Print TAC to stdout
./tinyc tests/test_tac.tc

# Save TAC to output file
./tinyc tests/test_tac.tc -o output.tac
```

### 3. Use Makefile Shortcuts
```bash
# Run on default test file
make run

# Run on specific file  
make run FILE=tests/test_tac_while.tc
```

---

## Main.c Features

### Command Line Usage

**Basic Usage:**
```bash
./tinyc input.tc              # Print TAC to stdout
./tinyc input.tc -o out.tac   # Save TAC to file
./tinyc -h                    # Show help
./tinyc --help                # Show help
```

**What main.c Does:**

1. **Argument Parsing**
   - Validates command line arguments
   - Supports `-o` flag for output file
   - Provides helpful error messages

2. **File I/O**
   - Opens source file with error checking
   - Creates output file if specified
   - Handles file errors gracefully

3. **Compilation Pipeline**
   ```
   Phase 1: Lexical & Syntax Analysis
            ↓ (calls yyparse which calls Flex)
   Phase 2: Semantic Analysis
            ↓ (analyze_semantic)
   Phase 3: Code Generation
            ↓ (gen_program)
   Phase 4: Output
            ↓ (print_tac or write to file)
   ```

4. **Error Handling**
   - Each phase reports success/failure
   - Cleans up resources on error
   - Returns proper exit codes (0=success, 1=error)

5. **Output Options**
   - **stdout**: TAC printed to terminal (default)
   - **file**: TAC saved to .tac file (with `-o`)

---

## Makefile Guide

### MacOS/Homebrew Configuration

The Makefile is configured for **MacOS with Homebrew** using these exact paths:

```makefile
# Flex (lexer generator)
LEX = /opt/homebrew/opt/flex/bin/flex

# Bison (parser generator)  
YACC = /opt/homebrew/opt/bison/bin/bison -d

# Compiler flags
CFLAGS = -Wall -g -I/opt/homebrew/opt/flex/include -Isrc

# Linker flags
LDFLAGS = -L/opt/homebrew/opt/flex/lib
LIBS = -ll    # NOTE: -ll not -lfl on MacOS!
```

### Available Make Targets

#### Building

```bash
make          # Build compiler (default)
make all      # Same as 'make'
make clean    # Remove generated files
make distclean  # Deep clean (removes backups too)
```

#### Running

```bash
make run                              # Run on default file
make run FILE=tests/test_tac.tc       # Run on specific file
make test                             # Run all tests
```

#### Debugging

```bash
make debug                            # Build with debug symbols
make memcheck FILE=tests/test_tac.tc  # Check for memory leaks
```

**Debug with lldb:**
```bash
make debug
lldb ./tinyc

(lldb) b main               # Set breakpoint at main()
(lldb) run tests/test.tc    # Run with arguments
(lldb) n                    # Next line (step over)
(lldb) s                    # Step into function
(lldb) p variable           # Print variable value
(lldb) bt                   # Show call stack
(lldb) c                    # Continue execution
(lldb) q                    # Quit
```

#### Memory Leak Detection (MacOS)

**NOTE:** MacOS doesn't have valgrind (especially on M1/M2 ARM chips).
Instead we use **AddressSanitizer** (`-fsanitize=address`).

```bash
make memcheck FILE=tests/test_tac.tc
```

**What AddressSanitizer Detects:**
- Memory leaks (malloc without free)
- Buffer overflows (writing past array bounds)
- Use-after-free (accessing freed memory)
- Stack buffer overflow
- Global buffer overflow

**Example Output:**
```
==12345==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 32 byte(s) in 1 object(s) allocated from:
    #0 0x... in malloc
    #1 0x... in new_temp codegen.c:55
    #2 0x... in gen_expr codegen.c:120
```

This shows exactly where the leak occurred!

---

## Makefile Special Variables Explained

If you've never written a Makefile, here are the key concepts:

### 1. Variables

```makefile
CC = gcc                # Define variable
$(CC) hello.c          # Use variable (expands to: gcc hello.c)
```

### 2. Automatic Variables

```makefile
%.o: %.c
    gcc -c $< -o $@
    
# $@  = target (%.o = hello.o)
# $<  = first dependency (%.c = hello.c)
# $^  = all dependencies
```

### 3. Pattern Rules

```makefile
%.o: %.c
    gcc -c $< -o $@
```

Means: "To make any .o file, compile the matching .c file"

Example:
- Need: `main.o`
- Match: `%.o` where `%` = `main`
- Dependency: `main.c` (from `%.c`)
- Command: `gcc -c main.c -o main.o`

### 4. Targets and Dependencies

```makefile
target: dependency1 dependency2
    command
```

Make checks:
1. Does `target` exist?
2. Is `target` older than any dependency?
3. If yes to either: run `command`

Example:
```makefile
tinyc: main.o ast.o
    gcc -o tinyc main.o ast.o
```

If `main.o` is newer than `tinyc`, rebuild `tinyc`.

### 5. Phony Targets

```makefile
.PHONY: clean test

clean:
    rm -f *.o
```

`.PHONY` says: "These aren't files, they're commands."
Without it, if a file named "clean" exists, `make clean` won't run!

---

## Build Process Explained

### What Happens When You Type `make`?

1. **Read Makefile**
   - Load variables (CC, CFLAGS, etc.)
   - Find default target (`all`)

2. **Check Dependencies**
   ```
   all → tinyc
   tinyc → main.o ast.o ... lex.yy.o parser.tab.o
   lex.yy.o → lex.yy.c parser.tab.h
   lex.yy.c → src/lexer.l
   parser.tab.c → src/parser.y
   main.o → src/main.c
   ...
   ```

3. **Build in Order**
   ```
   Step 1: Run bison on parser.y
           → Generates parser.tab.c and parser.tab.h
   
   Step 2: Run flex on lexer.l
           → Generates lex.yy.c
   
   Step 3: Compile all .c files to .o files
           → src/main.c → src/main.o
           → src/ast.c → src/ast.o
           → lex.yy.c → lex.yy.o
           → parser.tab.c → parser.tab.o
           → etc.
   
   Step 4: Link all .o files together
           → Creates tinyc executable
   ```

4. **Smart Rebuilding**
   - If you change `src/semantic.c`, only recompile `semantic.o`
   - Then relink to create new `tinyc`
   - Don't regenerate lexer/parser (they didn't change!)

### File Timestamps

Make uses timestamps to determine what needs rebuilding:

```
parser.y (modified 10:00 AM)
   ↓
parser.tab.c (created 10:01 AM)
   ↓
parser.tab.o (created 10:02 AM)
   ↓
tinyc (created 10:03 AM)
```

If you modify `parser.y` at 10:05 AM:
- `parser.y` is newer than `parser.tab.c` → regenerate
- `parser.tab.c` is newer than `parser.tab.o` → recompile
- `parser.tab.o` is newer than `tinyc` → relink

---

## Example Workflows

### Workflow 1: Basic Compilation

```bash
# Build compiler
make

# Compile a program
./tinyc tests/test_tac.tc

# Output TAC to stdout
```

### Workflow 2: Save Output to File

```bash
# Compile and save TAC
./tinyc program.tc -o program.tac

# View TAC file
cat program.tac
```

### Workflow 3: Debug a Crash

```bash
# Build with debug symbols
make debug

# Run in debugger
lldb ./tinyc

(lldb) b semantic.c:120       # Set breakpoint
(lldb) run tests/test.tc      # Run
(lldb) bt                     # Show where crash occurred
(lldb) p node->type           # Inspect variables
```

### Workflow 4: Find Memory Leaks

```bash
# Run with AddressSanitizer
make memcheck FILE=tests/test_tac.tc

# If leaks found, they'll be reported with stack trace
# Fix the leaks in the reported file/line
# Run memcheck again until clean
```

### Workflow 5: Test All Features

```bash
# Run test suite
make test

# Or test individual files
make run FILE=tests/test_tac.tc
make run FILE=tests/test_tac_while.tc
make run FILE=tests/test_tac_funcall.tc
```

### Workflow 6: Modify Grammar

```bash
# Edit parser
vim src/parser.y

# Rebuild (will regenerate parser automatically)
make

# Test
./tinyc tests/test.tc
```

---

## Troubleshooting

### Problem: "flex: command not found"

**Solution:** Install Homebrew flex
```bash
brew install flex
# Then verify path in Makefile is correct
```

### Problem: "bison: command not found"

**Solution:** Install Homebrew bison
```bash
brew install bison
# Homebrew bison is keg-only, won't be in PATH
# That's why we use full path in Makefile
```

### Problem: "Undefined symbols for architecture arm64"

**Solution:** Make sure you're using `-ll` not `-lfl`
```makefile
LIBS = -ll    # Correct for MacOS!
```

### Problem: Compilation succeeds but leaks memory

**Solution:** Run memcheck
```bash
make memcheck FILE=your_file.tc
# Fix reported leaks
# Run again until clean
```

### Problem: Debugger shows wrong line numbers

**Solution:** Make sure you built with `-g` flag
```bash
make clean
make debug    # Ensures -g is used
lldb ./tinyc
```

---

## Project Structure

```
tinyc/
├── Makefile              # Build system (THIS IS KEY!)
├── src/
│   ├── main.c           # Driver program (NEW: enhanced with -o flag)
│   ├── lexer.l          # Flex lexer specification
│   ├── parser.y         # Bison parser specification
│   ├── ast.h/ast.c      # Abstract Syntax Tree
│   ├── symtable.h/symtable.c  # Symbol table
│   ├── semantic.h/semantic.c  # Semantic analyzer
│   └── codegen.h/codegen.c    # TAC generator
├── tests/
│   ├── test_tac.tc         # Basic test
│   ├── test_tac_while.tc   # While loop test
│   ├── test_tac_funcall.tc # Function call test
│   └── test_tac_for.tc     # For loop test
├── docs/
│   ├── STEP_7_TAC_CODEGEN.md  # TAC guide
│   └── TAC_EXAMPLE_COMPLETE.md # Detailed example
└── README_BUILD.md       # This file
```

---

## Exit Codes

The compiler returns different exit codes for different outcomes:

| Exit Code | Meaning |
|-----------|---------|
| 0 | Success: Compilation completed with no errors |
| 1 | Error: Invalid arguments, file not found, or compilation failed |

**Usage in Scripts:**
```bash
#!/bin/bash
./tinyc program.tc
if [ $? -eq 0 ]; then
    echo "Compilation successful!"
else
    echo "Compilation failed!"
    exit 1
fi
```

---

## Summary

### Main.c Features
✅ Command line argument parsing (`-o`, `-h`)  
✅ File input/output with error handling  
✅ All 4 compilation phases orchestrated  
✅ Progress reporting (Phase 1/4, 2/4, etc.)  
✅ Clean error messages with exit codes  
✅ Memory cleanup on all paths  

### Makefile Features
✅ MacOS Homebrew configuration (exact paths)  
✅ Smart dependency tracking (only rebuild what changed)  
✅ `make run FILE=...` for quick testing  
✅ `make debug` for lldb debugging  
✅ `make memcheck` for leak detection (AddressSanitizer)  
✅ `make help` with complete documentation  
✅ `make test` to run all tests  
✅ Extensive comments explaining every concept  

### What You Learned
✅ What is a Makefile and how it works  
✅ Special variables (`$@`, `$<`, `$^`)  
✅ Pattern rules (`%.o: %.c`)  
✅ Dependency chains and timestamps  
✅ MacOS-specific settings (lldb, -ll, -fsanitize)  
✅ How to debug and find memory leaks on MacOS  

**You now have a complete, professional build system!** 🎉
