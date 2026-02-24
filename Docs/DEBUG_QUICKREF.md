# TinyC Compiler Debugging Quick Reference Card

## 🔧 Quick Setup

```bash
# Add to Makefile:
CFLAGS = -Wall -g -fsanitize=address -I/opt/homebrew/opt/flex/include -Isrc
LDFLAGS = -L/opt/homebrew/opt/flex/lib -fsanitize=address

# Rebuild:
make clean && make
```

---

## 🐛 Debug by Phase

### Phase 1: Lexer (Tokenization)

**Quick Check:**
```c
// Add to lexer.l rules:
"int"  { printf("[TOKEN] INT\n"); return INT; }
```

**Enable Flex Debug:**
```c
// In main.c before yyparse()
extern int yy_flex_debug;
yy_flex_debug = 1;
```

**Common Errors:**
- ❌ Wrong pattern order → Put specific patterns first
- ❌ No whitespace rule → Add `[ \t\n]+ { /* skip */ }`
- ❌ Forgot strdup() → Use `yylval.string = strdup(yytext)`

---

### Phase 2: Parser (Syntax Analysis)

**Enable Parser Debug:**
```c
// In main.c before yyparse()
extern int yydebug;
yydebug = 1;
```

**Or add to parser.y:**
```yacc
%debug
```

**Check AST:**
```c
// After yyparse() in main.c
print_ast(ast_root, 0);
```

**Fix Shift/Reduce Conflicts:**
```yacc
// Add before grammar rules
%left '+' '-'
%left '*' '/' '%'
```

---

### Phase 3: Semantic Analysis

**Debug Symbol Table:**
```c
// Add debug prints to symtable.c
printf("[SYMTABLE] Inserted '%s' at scope %d\n", name, scope);
printf("[SYMTABLE] Looking up '%s'...\n", name);
```

**Enable with environment variable:**
```bash
export DEBUG_SYMTABLE=1
./tinyc test.tc
```

---

### Phase 4: Code Generation

**Print TAC as you generate:**
```c
// In codegen.c emit()
printf("[TAC] %s = %s %s %s\n", result, arg1, op_str, arg2);
```

---

## 💻 lldb Commands (MacOS)

| Action | Command | Example |
|--------|---------|---------|
| Start | `lldb ./tinyc` | |
| Breakpoint | `b function` | `b main` |
| Breakpoint at line | `b file:line` | `b ast.c:42` |
| Run | `run args` | `run test.tc` |
| Continue | `c` | |
| Next line (over) | `n` | |
| Step into | `s` | |
| Print variable | `p var` | `p node->type` |
| Print struct | `p *ptr` | `p *node` |
| Backtrace | `bt` | |
| Show source | `l` | |
| Quit | `q` | |

**Example Session:**
```bash
lldb ./tinyc
(lldb) b yyparse
(lldb) run tests/test_valid_arithmetic.tc
(lldb) n  # step through
(lldb) p ast_root
(lldb) p *ast_root
(lldb) bt  # if crash
(lldb) q
```

---

## 🔍 AddressSanitizer (Memory Leaks)

**Already enabled if you added to Makefile above!**

**Run any test:**
```bash
./tinyc tests/test_valid_function.tc
```

**No output = No leaks ✅**

**If you see leaks:**
```
==12345==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 32 byte(s) in 1 object(s) allocated from:
    #0 0x... in malloc
    #1 0x... in create_node ast.c:42  ← GO HERE
    #2 0x... in yyparse parser.tab.c:2567
    #3 0x... in main main.c:89
```

**Action:**
1. Go to the file:line shown (ast.c:42)
2. Find the malloc() call
3. Make sure you free() it somewhere
4. If it's an AST node, add to free_ast()
5. If it's a string, free where appropriate

---

## 🧪 Common Leak Fixes

### Leak 1: AST Nodes
```c
// Add this function
void free_ast(ASTNode *node) {
    if (!node) return;
    for (int i = 0; i < node->child_count; i++) {
        free_ast(node->children[i]);
    }
    if (node->type == NODE_IDENTIFIER) {
        free(node->data.identifier);
    }
    free(node);
}

// Call in main()
free_ast(ast_root);
```

### Leak 2: strdup() Strings
```c
// In parser.y, after using $1:
$$ = create_identifier($1);
free($1);  // ← Add this!
```

### Leak 3: Symbol Table
```c
void symtable_free(SymbolTable *table) {
    for (int i = 0; i < table->symbol_count; i++) {
        free(table->symbols[i].name);
    }
}

// Call in main()
symtable_free(&symtable);
```

### Leak 4: TAC Instructions
```c
void tac_free(TACCode *code) {
    TACInstruction *curr = code->head;
    while (curr) {
        TACInstruction *next = curr->next;
        free(curr->result);
        free(curr->arg1);
        free(curr->arg2);
        free(curr);
        curr = next;
    }
}

// Call in main()
tac_free(&code);
```

---

## ⚡ Quick Diagnosis

### "Segmentation fault"
```bash
lldb ./tinyc
(lldb) run test.tc
# When it crashes:
(lldb) bt  # Shows where crash happened
(lldb) p variable  # Check if NULL
```

### "Syntax error" but looks correct
```bash
# Enable parser debug
extern int yydebug; yydebug = 1;
./tinyc test.tc
# Look at state transitions
```

### "Undeclared variable" but it IS declared
```bash
# Enable symbol table debug
export DEBUG_SYMTABLE=1
./tinyc test.tc
# Check if inserted at wrong scope
```

### "Wrong TAC output"
```bash
# Add prints to gen_expr() and gen_stmt()
printf("[CODEGEN] Generating expr type %d\n", node->type);
```

### Memory leak detected
```bash
# Already have -fsanitize=address?
# Look at the stack trace in ASan output
# Go to that file:line
# Add corresponding free()
```

---

## 📊 Debugging Strategy

```
1. Isolate the phase
   ├─ Lexer: Print tokens
   ├─ Parser: Print AST
   ├─ Semantic: Print symbol table
   └─ Codegen: Print TAC

2. Reproduce with minimal test
   ├─ Create smallest .tc file that fails
   └─ Start from working example

3. Use the right tool
   ├─ Print statements: First line of defense
   ├─ lldb: For crashes and complex inspection
   └─ AddressSanitizer: For memory issues

4. Binary search
   ├─ Add prints at halfway point
   ├─ Does it reach there?
   └─ Narrow down to specific function

5. Rubber duck debugging
   ├─ Explain the code out loud
   └─ Often find bug while explaining!
```

---

## 🎯 Most Common Mistakes

| Error | Cause | Fix |
|-------|-------|-----|
| Seg fault | NULL pointer | `if (!node) return;` |
| Seg fault | Out of bounds | Check array indices |
| Memory leak | No free() | Add free() call |
| Wrong token | Pattern order | Move specific patterns first |
| Shift/reduce | No precedence | Add `%left` / `%right` |
| Undeclared var | Wrong scope | Check push/pop scope |
| Wrong AST | Missing action | Add `$$ = create_node()` |

---

## 🔥 Emergency Commands

```bash
# Compiler won't build?
make clean && make

# Still won't build?
rm -f lex.yy.c parser.tab.* && make

# Crashes immediately?
lldb ./tinyc
(lldb) run test.tc
(lldb) bt

# Infinite loop?
^C  (Ctrl-C to interrupt)
lldb ./tinyc
(lldb) b suspected_function
(lldb) run test.tc

# Memory leak but can't find it?
# Look at the FIRST leak reported
# Fix that before looking at others

# Test suite fails?
./run_tests.sh
# Look at first failing test
./tinyc tests/test_xxx.tc  # Run manually
```

---

## 📚 Where to Look

| Problem | File to Check |
|---------|---------------|
| Token not recognized | `src/lexer.l` |
| Syntax error | `src/parser.y` |
| AST wrong structure | `src/parser.y` actions |
| Can't find variable | `src/symtable.c` lookup |
| Redeclaration not caught | `src/semantic.c` |
| Wrong TAC | `src/codegen.c` |
| Crash in specific phase | That phase's .c file |
| Memory leak | File shown in ASan output |

---

## 💡 Pro Tips

1. **Always compile with `-g` and `-fsanitize=address`**
   - Costs nothing, saves hours

2. **Fix errors in order they appear**
   - First error often causes others

3. **Test each phase separately**
   - Don't test codegen if parser is broken

4. **Use small test cases**
   - `int main() { return 0; }` finds many bugs

5. **Read error messages carefully**
   - They tell you exactly what's wrong

6. **Use version control (git)**
   - `git diff` shows what changed
   - `git checkout last_working_version`

7. **Comment out code to isolate bugs**
   - Binary search for the problem line

8. **Printf debugging is underrated**
   - Sometimes faster than lldb

9. **Take breaks**
   - Fresh eyes spot bugs immediately

10. **Ask for help**
    - Explaining the problem often reveals the solution

---

## ✅ Pre-flight Checklist

Before debugging:
- [ ] Code compiles without warnings
- [ ] Using `-g` flag for debug symbols
- [ ] Using `-fsanitize=address` for leak detection
- [ ] Test case is minimal (smallest failing example)
- [ ] Read error message completely
- [ ] Checked file and line number in error

---

**Print this page and keep it next to your keyboard!** 📄🖨️

For full details, see [DEBUGGING_GUIDE.md](DEBUGGING_GUIDE.md)
