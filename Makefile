# ============================================================================
# TINYC COMPILER MAKEFILE (MacOS with Homebrew)
# ============================================================================
#
# WHAT IS A MAKEFILE?
# -------------------
# A Makefile automates the build process. Instead of typing long compile
# commands manually, you just type "make" and this file does everything.
#
# MAKEFILE BASICS:
# ----------------
# A Makefile consists of "rules" with this format:
#
#     target: dependencies
#         command
#         command
#
# - target: The file you want to create (or action to perform)
# - dependencies: Files that must exist/be up-to-date before building target
# - commands: Shell commands to execute (MUST start with TAB, not spaces!)
#
# Example:
#     hello.o: hello.c
#         gcc -c hello.c -o hello.o
#
# This says: "To create hello.o, we need hello.c to exist. If hello.c is
# newer than hello.o (or hello.o doesn't exist), run the gcc command."
#
# SPECIAL VARIABLES IN MAKE:
# ---------------------------
# Make provides automatic variables that save typing:
#
# $@  = The target name (left side of :)
# $<  = The first dependency (first item on right side of :)
# $^  = All dependencies (all items on right side of :)
# $*  = The stem (part matched by % wildcard)
#
# Example:
#     hello.o: hello.c hello.h
#         gcc -c $< -o $@
#
# Expands to:
#     gcc -c hello.c -o hello.o
#
# USER-DEFINED VARIABLES:
# -----------------------
# You can define variables and use them with $(VAR_NAME):
#
#     CC = gcc              # Define C compiler
#     $(CC) hello.c         # Use it: expands to "gcc hello.c"
#
# ============================================================================

# ============================================================================
# SECTION 1: TOOLCHAIN CONFIGURATION (MacOS Homebrew)
# ============================================================================
#
# These variables define which compiler, flags, and tools to use.
# We use Homebrew's versions for consistency on MacOS.
#
# WHY HOMEBREW PATHS?
# - MacOS includes old versions of flex/bison in /usr/bin
# - Homebrew installs newer versions in /opt/homebrew/opt/
# - Using Homebrew ensures we have the latest features
#
# ============================================================================

# --- C Compiler ---
# CC: The C compiler command
# We use gcc (which on MacOS is actually clang, but that's fine)
CC = gcc

# --- C Compiler Flags ---
# CFLAGS: Flags passed to the C compiler for every compilation
#
# -Wall          = Enable all warnings (helps catch bugs)
# -g             = Include debug symbols (needed for lldb debugger)
# -I<dir>        = Add <dir> to the include search path
#                  (so #include "file.h" can find headers)
# -Isrc          = Look for headers in our src/ directory
# -I/opt/homebrew/opt/flex/include = Use Homebrew's flex headers
#
CFLAGS = -Wall -g -I/opt/homebrew/opt/flex/include -Isrc

# --- Linker Flags ---
# LDFLAGS: Flags passed to the linker when creating the final executable
#
# -L<dir>       = Add <dir> to the library search path
#               (so -lxxx can find libxxx.a or libxxx.dylib)
# -L/opt/homebrew/opt/flex/lib = Use Homebrew's flex library directory
#
LDFLAGS = -L/opt/homebrew/opt/flex/lib

# --- Libraries to Link ---
# LIBS: Libraries to link against
#
# -ll           = Link with libl (flex's runtime library)
#                 NOTE: On Linux you'd use -lfl, but MacOS uses -ll
#
LIBS = -ll

# --- Flex (Lexical Analyzer Generator) ---
# LEX: The flex command (lexer generator)
# Use Homebrew's version for consistency
LEX = /opt/homebrew/opt/flex/bin/flex

# --- Bison (Parser Generator) ---
# YACC: The bison command (parser generator)
#
# -d flag = Generate header file (parser.tab.h) in addition to .c file
#           This header contains token definitions needed by the lexer
#
YACC = /opt/homebrew/opt/bison/bin/bison -d

# ============================================================================
# SECTION 2: FILE DEFINITIONS
# ============================================================================
#
# These variables list all the files involved in the build process.
# Organizing them here makes the Makefile easier to maintain.
#
# ============================================================================

# --- Target Executable ---
# TARGET: The name of the final program we're building
TARGET = tinyc

# --- Source Files ---
# SOURCES: All our handwritten C source files
# These live in src/ directory
SOURCES = src/main.c \
          src/ast.c \
          src/symtable.c \
          src/semantic.c \
          src/codegen.c

# --- Generated Files ---
# GENERATED: Files created by flex and bison
# These are auto-generated, so we clean them up with "make clean"
GENERATED = lex.yy.c parser.tab.c parser.tab.h

# --- Object Files ---
# OBJECTS: All .o files needed to build the final executable
#
# Pattern substitution: $(VAR:.old=.new) replaces .old with .new
# $(SOURCES:.c=.o) converts:
#   src/main.c → src/main.o
#   src/ast.c → src/ast.o
#   etc.
#
# We also need .o files for the generated lexer and parser
#
OBJECTS = $(SOURCES:.c=.o) lex.yy.o parser.tab.o

# ============================================================================
# SECTION 3: BUILD RULES
# ============================================================================
#
# These rules define how to build the compiler.
# Make reads these top-to-bottom but executes them in dependency order.
#
# ============================================================================

# --- Default Target ---
# When you type "make" with no arguments, this is what runs
# Convention: The first target is the default
#
# Target: all
# Dependencies: $(TARGET)  [which is "tinyc"]
# Meaning: To build "all", we need "tinyc" to exist/be up-to-date
#
all: $(TARGET)
	@echo ""
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║          ✓ TinyC Compiler Built Successfully!             ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@echo "Usage:"
	@echo "  ./$(TARGET) input.tc              # Print TAC to stdout"
	@echo "  ./$(TARGET) input.tc -o out.tac   # Save TAC to file"
	@echo ""
	@echo "Examples:"
	@echo "  make run FILE=tests/test_tac.tc"
	@echo "  make debug"
	@echo "  make memcheck FILE=tests/test_tac.tc"
	@echo ""

# --- Main Executable ---
# Target: tinyc (the final executable)
# Dependencies: All object files ($(OBJECTS))
# Command: Link all .o files together into the executable
#
# $@  = tinyc (the target)
# $^  = all object files (the dependencies)
#
# The linking step combines all compiled .o files into one executable
#
$(TARGET): $(OBJECTS)
	@echo "→ Linking executable..."
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)
	@echo "  ✓ Created executable: $(TARGET)"

# ============================================================================
# SECTION 4: FLEX AND BISON GENERATION
# ============================================================================
#
# These rules generate C code from our .l (lexer) and .y (parser) files.
# Flex and Bison are "compiler compilers" - they read our specifications
# and generate C code that implements the lexer/parser.
#
# ============================================================================

# --- Generate Lexer ---
# Target: lex.yy.c (generated lexer source code)
# Dependencies: src/lexer.l (our lexer specification)
# Command: Run flex on lexer.l to generate lex.yy.c
#
# $<  = src/lexer.l (first dependency)
#
lex.yy.c: src/lexer.l
	@echo "→ Generating lexer with Flex..."
	$(LEX) $<
	@echo "  ✓ Generated lex.yy.c"

# --- Generate Parser ---
# Target: parser.tab.c and parser.tab.h (generated parser code + header)
# Dependencies: src/parser.y (our parser specification)
# Command: Run bison on parser.y
#
# NOTE: This rule has TWO targets! Both files are created by one command.
# The -d flag tells bison to generate both .c and .h files.
#
# $<  = src/parser.y (first dependency)
#
parser.tab.c parser.tab.h: src/parser.y
	@echo "→ Generating parser with Bison..."
	$(YACC) $<
	@echo "  ✓ Generated parser.tab.c and parser.tab.h"

# ============================================================================
# SECTION 5: COMPILATION RULES
# ============================================================================
#
# These rules define how to compile .c files into .o files.
# We use pattern rules (with %) to avoid repeating ourselves.
#
# ============================================================================

# --- Pattern Rule for Source Files ---
# Target: Any .o file (%.o is a pattern)
# Dependencies: Corresponding .c file (%.c)
# Command: Compile the .c file into a .o file
#
# This is a PATTERN RULE. The % acts as a wildcard:
# If make needs "src/main.o", it matches this rule with:
#   %.o   = src/main.o
#   %.c   = src/main.c
#
# $<  = the .c file (input)
# $@  = the .o file (output)
#
# -c flag = Compile only (don't link), just produce .o file
#
%.o: %.c
	@echo "→ Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# --- Compile Generated Lexer ---
# Target: lex.yy.o (compiled lexer)
# Dependencies: lex.yy.c (generated lexer source)
#               parser.tab.h (needed for token definitions like IDENTIFIER)
#
# The lexer needs parser.tab.h because the lexer returns token types
# defined in that header (like TOK_INT, TOK_IF, etc.)
#
lex.yy.o: lex.yy.c parser.tab.h
	@echo "→ Compiling generated lexer..."
	$(CC) $(CFLAGS) -c lex.yy.c -o $@

# --- Compile Generated Parser ---
# Target: parser.tab.o (compiled parser)
# Dependencies: parser.tab.c (generated parser source)
#
parser.tab.o: parser.tab.c
	@echo "→ Compiling generated parser..."
	$(CC) $(CFLAGS) -c parser.tab.c -o $@

# ============================================================================
# SECTION 6: CONVENIENCE TARGETS
# ============================================================================
#
# These targets make common tasks easier. They don't create files -
# they're just commands to run. We mark them as .PHONY so make knows
# they're not real files.
#
# ============================================================================

# --- Run Compiler on a Test File ---
# Usage: make run FILE=tests/test_tac.tc
#
# This target makes it easy to compile and run the compiler on a test file.
# You can override FILE on the command line.
#
FILE ?= tests/test_tac.tc   # Default file if none specified
                             # ?= means "assign only if not already set"

run: $(TARGET)
	@echo ""
	@echo "════════════════════════════════════════════════════════════"
	@echo "  Running: ./$(TARGET) $(FILE)"
	@echo "════════════════════════════════════════════════════════════"
	@echo ""
	./$(TARGET) $(FILE)

# --- Debug Build ---
# Target: debug
# This forces a rebuild with debug symbols and runs lldb
#
# On MacOS we use lldb (LLVM debugger), NOT gdb
# lldb is Apple's debugger and comes with Xcode/Command Line Tools
#
debug: clean $(TARGET)
	@echo ""
	@echo "════════════════════════════════════════════════════════════"
	@echo "  Debug Build Ready"
	@echo "════════════════════════════════════════════════════════════"
	@echo ""
	@echo "The compiler is built with debug symbols (-g flag)."
	@echo ""
	@echo "To debug with lldb:"
	@echo "  lldb ./$(TARGET)"
	@echo ""
	@echo "Common lldb commands:"
	@echo "  b main              # Set breakpoint at main()"
	@echo "  b semantic.c:42     # Set breakpoint at line 42 in semantic.c"
	@echo "  run tests/test.tc   # Run program with arguments"
	@echo "  n                   # Next line (step over)"
	@echo "  s                   # Step into function"
	@echo "  c                   # Continue execution"
	@echo "  p variable          # Print variable value"
	@echo "  bt                  # Show backtrace (call stack)"
	@echo "  q                   # Quit lldb"
	@echo ""
	@echo "Quick debug session:"
	@echo "  lldb -- ./$(TARGET) $(FILE)"
	@echo "  (lldb) b main"
	@echo "  (lldb) run"
	@echo ""

# --- Memory Leak Detection (MacOS Alternative to Valgrind) ---
# Target: memcheck
# Usage: make memcheck FILE=tests/test_tac.tc
#
# On MacOS we DON'T have valgrind (it doesn't work well on ARM/M1).
# Instead we use Address Sanitizer (ASan): -fsanitize=address
#
# What is AddressSanitizer?
# - Built into clang/gcc
# - Detects memory errors: leaks, buffer overflows, use-after-free
# - Adds instrumentation code to check every memory access
# - Slower but very effective
#
MEMCHECK_CFLAGS = $(CFLAGS) -fsanitize=address -fno-omit-frame-pointer
MEMCHECK_LDFLAGS = $(LDFLAGS) -fsanitize=address

memcheck: clean
	@echo ""
	@echo "════════════════════════════════════════════════════════════"
	@echo "  Building with AddressSanitizer (Memory Leak Detection)"
	@echo "════════════════════════════════════════════════════════════"
	@echo ""
	@echo "→ Recompiling with -fsanitize=address..."
	@$(MAKE) CC="$(CC)" CFLAGS="$(MEMCHECK_CFLAGS)" LDFLAGS="$(MEMCHECK_LDFLAGS)" $(TARGET)
	@echo ""
	@echo "→ Running with memory checking enabled..."
	@echo ""
	./$(TARGET) $(FILE)
	@echo ""
	@echo "If you see errors above, you have memory leaks or invalid"
	@echo "memory accesses. Fix them and run memcheck again."
	@echo ""
	@echo "Common AddressSanitizer error types:"
	@echo "  - heap-buffer-overflow: Writing past end of malloc'd memory"
	@echo "  - stack-buffer-overflow: Writing past end of array"
	@echo "  - heap-use-after-free: Using pointer after free()"
	@echo "  - memory leak: Memory allocated but never freed"
	@echo ""

# ============================================================================
# SECTION 7: TESTING TARGETS
# ============================================================================

# --- Run All Tests ---
test: $(TARGET)
	@echo ""
	@echo "════════════════════════════════════════════════════════════"
	@echo "  Running TinyC Test Suite"
	@echo "════════════════════════════════════════════════════════════"
	@echo ""
	@for test in tests/test_tac*.tc; do \
		echo "→ Testing $$test..."; \
		./$(TARGET) $$test || exit 1; \
		echo ""; \
	done
	@echo "✓ All tests passed!"

# ============================================================================
# SECTION 8: CLEANUP TARGETS
# ============================================================================

# --- Clean Generated Files ---
# Target: clean
# This removes all generated files so you can rebuild from scratch
#
clean:
	@echo "→ Cleaning generated files..."
	rm -f $(OBJECTS)          # Remove all .o files
	rm -f $(TARGET)           # Remove executable
	rm -f lex.yy.c           # Remove generated lexer
	rm -f parser.tab.c parser.tab.h  # Remove generated parser
	rm -f src/*.o            # Remove any stray .o files in src/
	rm -f *.tac              # Remove any TAC output files
	@echo "✓ Cleaned all generated files"

# --- Deep Clean ---
# Target: distclean
# Like clean, but also removes backup files and other cruft
#
distclean: clean
	@echo "→ Deep cleaning..."
	rm -f *~ src/*~ tests/*~  # Remove editor backup files
	rm -f *.o                 # Remove any stray object files
	rm -f core               # Remove core dumps
	rm -rf *.dSYM            # Remove debug symbol directories (MacOS)
	@echo "✓ Deep clean complete"

# ============================================================================
# SECTION 9: HELP AND DOCUMENTATION
# ============================================================================

# --- Help Target ---
# Target: help
# Displays usage information
#
# @ prefix = Don't print the command itself, just execute it
# Without @, make would print the echo command before running it
#
help:
	@echo ""
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║              TinyC Compiler Makefile Help                 ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@echo "BUILDING:"
	@echo "  make                Build the compiler (default)"
	@echo "  make all            Same as 'make'"
	@echo ""
	@echo "RUNNING:"
	@echo "  make run FILE=<file>     Run compiler on <file>"
	@echo "                           Default: tests/test_tac.tc"
	@echo ""
	@echo "DEBUGGING:"
	@echo "  make debug              Build with debug symbols for lldb"
	@echo "  make memcheck FILE=<f>  Check for memory leaks (AddressSanitizer)"
	@echo ""
	@echo "TESTING:"
	@echo "  make test               Run all test files"
	@echo ""
	@echo "CLEANUP:"
	@echo "  make clean              Remove generated files"
	@echo "  make distclean          Deep clean (includes backups)"
	@echo ""
	@echo "INFORMATION:"
	@echo "  make help               Show this help message"
	@echo ""
	@echo "EXAMPLES:"
	@echo "  make                                    # Build compiler"
	@echo "  make run FILE=tests/test_tac.tc         # Compile test_tac.tc"
	@echo "  ./tinyc program.tc -o output.tac        # Direct invocation"
	@echo "  make debug                              # Build for debugging"
	@echo "  make memcheck FILE=tests/test_tac.tc    # Check for leaks"
	@echo ""
	@echo "MAKEFILE VARIABLES YOU CAN OVERRIDE:"
	@echo "  make CC=clang              # Use clang instead of gcc"
	@echo "  make CFLAGS=\"-O2 -Wall\"    # Custom compiler flags"
	@echo "  make FILE=mytest.tc run    # Run on different file"
	@echo ""
	@echo "UNDERSTANDING MAKEFILE SYNTAX:"
	@echo ""
	@echo "  target: dependencies"
	@echo "      command          (must be indented with TAB)"
	@echo ""
	@echo "  Special variables:"
	@echo "    \$$@  = target name"
	@echo "    \$$<  = first dependency"
	@echo "    \$$^  = all dependencies"
	@echo "    %   = wildcard (pattern matching)"
	@echo ""
	@echo "  Example:"
	@echo "    %.o: %.c"
	@echo "        gcc -c \$$< -o \$$@"
	@echo ""
	@echo "  This says: for any .o file, compile the matching .c file"
	@echo ""

# ============================================================================
# SECTION 10: PHONY TARGETS
# ============================================================================
#
# WHAT IS .PHONY?
# ---------------
# .PHONY tells make that these targets don't represent actual files.
# Without this, if you had a file literally named "clean", make would
# think the target is up-to-date and not run it!
#
# Always mark targets that are commands (not files) as .PHONY.
#
# ============================================================================

.PHONY: all clean distclean test run debug memcheck help

# ============================================================================
# MAKEFILE TUTORIAL SUMMARY
# ============================================================================
#
# KEY CONCEPTS:
# -------------
# 1. Rules: target: dependencies
#            [TAB] command
#
# 2. Make only rebuilds what's outdated (based on file timestamps)
#
# 3. Variables: Define with VAR = value, use with $(VAR)
#
# 4. Automatic variables:
#    $@  = current target
#    $<  = first dependency
#    $^  = all dependencies
#
# 5. Pattern rules: Use % as wildcard
#    %.o: %.c means "to make any .o, compile matching .c"
#
# 6. .PHONY: Mark targets that aren't files
#
# DEPENDENCY CHAIN FOR THIS PROJECT:
# ----------------------------------
#
# tinyc (executable)
#   ├─ src/main.o           (depends on main.c)
#   ├─ src/ast.o            (depends on ast.c)
#   ├─ src/symtable.o       (depends on symtable.c)
#   ├─ src/semantic.o       (depends on semantic.c)
#   ├─ src/codegen.o        (depends on codegen.c)
#   ├─ lex.yy.o             (depends on lex.yy.c and parser.tab.h)
#   │   └─ lex.yy.c         (depends on src/lexer.l)
#   └─ parser.tab.o         (depends on parser.tab.c)
#       └─ parser.tab.c     (depends on src/parser.y)
#
# When you type "make", make:
# 1. Checks if tinyc exists and is newer than all dependencies
# 2. If not, checks each dependency recursively
# 3. Rebuilds only what's needed (smart!)
# 4. Links everything together
#
# COMMON MAKE COMMANDS:
# ---------------------
# make              - Build everything (default: "all" target)
# make clean        - Remove generated files
# make -n           - Dry run (show what would be executed)
# make -B           - Force rebuild everything
# make -j4          - Parallel build (use 4 cores)
# make VAR=value    - Override a variable
#
# DEBUGGING YOUR MAKEFILE:
# ------------------------
# make -n           - Show commands without running
# make -d           - Debug mode (shows dependency checks)
# make --trace      - Show each rule as it's executed
#
# ============================================================================
