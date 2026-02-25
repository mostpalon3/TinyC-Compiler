CC = gcc
CFLAGS = -Wall -g -I/opt/homebrew/opt/flex/include -Isrc
LDFLAGS = -L/opt/homebrew/opt/flex/lib
LIBS = -ll
LEX = /opt/homebrew/opt/flex/bin/flex
YACC = /opt/homebrew/opt/bison/bin/bison -d
TARGET = tinyc
SOURCES = src/main.c \
          src/ast.c \
          src/symtable.c \
          src/semantic.c \
          src/codegen.c
GENERATED = lex.yy.c parser.tab.c parser.tab.h
OBJECTS = $(SOURCES:.c=.o) lex.yy.o parser.tab.o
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
$(TARGET): $(OBJECTS)
	@echo "→ Linking executable..."
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)
	@echo "  ✓ Created executable: $(TARGET)"
lex.yy.c: src/lexer.l
	@echo "→ Generating lexer with Flex..."
	$(LEX) $<
	@echo "  ✓ Generated lex.yy.c"
parser.tab.c parser.tab.h: src/parser.y
	@echo "→ Generating parser with Bison..."
	$(YACC) $<
	@echo "  ✓ Generated parser.tab.c and parser.tab.h"
%.o: %.c
	@echo "→ Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@
lex.yy.o: lex.yy.c parser.tab.h
	@echo "→ Compiling generated lexer..."
	$(CC) $(CFLAGS) -c lex.yy.c -o $@
parser.tab.o: parser.tab.c
	@echo "→ Compiling generated parser..."
	$(CC) $(CFLAGS) -c parser.tab.c -o $@
FILE ?= tests/test_tac.tc

run: $(TARGET)
	@echo ""
	@echo "════════════════════════════════════════════════════════════"
	@echo "  Running: ./$(TARGET) $(FILE)"
	@echo "════════════════════════════════════════════════════════════"
	@echo ""
	./$(TARGET) $(FILE)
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
clean:
	@echo "→ Cleaning generated files..."
	rm -f $(OBJECTS)
	rm -f $(TARGET)
	rm -f lex.yy.c
	rm -f parser.tab.c parser.tab.h
	rm -f src/*.o
	rm -f *.tac
	@echo "✓ Cleaned all generated files"
distclean: clean
	@echo "→ Deep cleaning..."
	rm -f *~ src/*~ tests/*~
	rm -f *.o
	rm -f core
	rm -rf *.dSYM
	@echo "✓ Deep clean complete"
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

.PHONY: all clean distclean test run debug memcheck help
