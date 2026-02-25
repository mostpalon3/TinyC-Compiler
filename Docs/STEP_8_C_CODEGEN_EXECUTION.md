# Step 8: C Code Generation & Execution

## Table of Contents
1. [Overview](#overview)
2. [Why Generate C?](#why-generate-c)
3. [The Full Compilation Pipeline](#full-pipeline)
4. [Phase 4: C Code Generator (`generate_c_code`)](#phase-4)
5. [Phase 5: Compile & Run](#phase-5)
6. [Generated C Code — Annotated Example](#generated-example)
7. [Implementation Details](#implementation-details)
8. [The `--keep` Flag](#keep-flag)
9. [How the Web Visualizer Shows Output](#visualizer)
10. [Edge Cases & Design Decisions](#edge-cases)

---

## Overview

<a name="overview"></a>

After Step 7 produced Three-Address Code (TAC), the compiler now goes two steps further:

```
TinyC Source
     │
     ▼
[ 1/5 ] Lexing & Parsing          → tokens, AST
     │
     ▼
[ 2/5 ] Semantic Analysis         → type-checked AST
     │
     ▼
[ 3/5 ] TAC Code Generation       → linked list of TACInstructions
     │
     ▼
[ 4/5 ] C Code Generation         → output.c
     │
     ▼
[ 5/5 ] Compile & Run (gcc)       → program output
```

The result: you write TinyC, you see actual output.

---

## Why Generate C?

<a name="why-generate-c"></a>

Rather than going straight to assembly or LLVM IR, this compiler uses **C as a target language** for phase 4. This is a classic technique sometimes called a *transpiler backend* or *C backend*.

| Approach | What you emit | Requires |
|---|---|---|
| Native x86 | `mov`, `call`, `ret` | Full register allocator, ABI knowledge |
| LLVM IR | `alloca`, `store`, `br` | LLVM toolchain, IR knowledge |
| **C code** | `int t1 = a + b;` | Just gcc (already everywhere) |

**Advantages of a C backend:**
- ✅ Portable — runs on any platform with gcc
- ✅ Simple to implement — TAC maps almost 1:1 to C statements
- ✅ Free optimizations — gcc's optimizer works on the generated code
- ✅ Easy to debug — you can read the generated output.c
- ✅ No need to handle register allocation manually

**Disadvantage:** You lose direct control over target machine code. Acceptable for a teaching compiler.

---

## The Full Compilation Pipeline

<a name="full-pipeline"></a>

```
┌─────────────────────────────────────────────────────┐
│                 TinyC Compiler                      │
│                                                     │
│  test.tc ──► Lexer ──► Parser ──► AST              │
│                                     │               │
│                              Semantic Analysis      │
│                                     │               │
│                              TAC Generator          │
│                                     │               │
│                         generate_c_code()           │
│                                     │               │
│                              output.c               │
└─────────────────────────────────────────────────────┘
                                      │
                              gcc -o output output.c
                                      │
                                  ./output
                                      │
                              Program output printed
```

The generated `output.c` is a real, standards-compliant C file that gcc compiles without warnings.

---

## Phase 4: C Code Generator

<a name="phase-4"></a>

### Function signature

```c
// codegen.h
int generate_c_code(TACCode *code, ASTNode *root, const char *outfile);
```

| Parameter | Purpose |
|---|---|
| `code` | The TAC linked list produced by `gen_program()` |
| `root` | The AST root — needed to look up parameter names for function signatures |
| `outfile` | Path to write, e.g. `"./output.c"` |

Returns `0` on success, `1` on error (e.g. can't open file).

### Three-pass structure

The generator makes three passes over the data:

#### Pass 1 — Forward declarations

Every function gets a forward declaration before any function body is emitted. This allows mutually recursive calls without reordering functions.

```c
int factorial(int n);
int _tinyc_main(void);
```

#### Pass 2 — Function bodies

For each `TAC_FUNC_START` … `TAC_FUNC_END` block:

1. **Look up parameter names** from the AST (`NODE_FUNC_DECL` → `NODE_PARAM` children).  
   TAC only stores temps like `t1`, `t2` — the AST still holds the original names (`n`, `x`, etc.).

2. **Collect all result temporaries** by scanning the instructions between `FUNC_START` and `FUNC_END`.  
   These become `int tN = 0;` local variable declarations.

3. **Emit each instruction** as a C statement (see mapping table below).

4. **Buffer `TAC_PARAM` args** until `TAC_CALL` arrives, then emit as a function call argument list.

#### Pass 3 — Wrapper `main()`

Because TinyC's `main` is renamed to `_tinyc_main` (to avoid colliding with C's required `main`), the generator appends a real `main()`:

```c
int main(void) {
    int _result = _tinyc_main();
    printf("%d\n", _result);
    return 0;
}
```

This is what gcc's linker expects. The return value of the TinyC program is printed and the process always exits 0 (so the shell doesn't show an error for programs that return non-zero values like `factorial(5) = 120`).

### TAC → C instruction mapping

| TAC Op | Example TAC | Generated C |
|---|---|---|
| `TAC_ASSIGN` | `result = t1` | `result = t1;` |
| `TAC_ADD` | `t2 = a + b` | `t2 = a + b;` |
| `TAC_SUB` | `t2 = a - b` | `t2 = a - b;` |
| `TAC_MUL` | `t2 = a * b` | `t2 = a * b;` |
| `TAC_DIV` | `t2 = a / b` | `t2 = a / b;` |
| `TAC_LT/LE/GT/GE/EQ/NE` | `t1 = n <= 1` | `t1 = n <= 1;` |
| `TAC_AND` | `t1 = a && b` | `t1 = a && b;` |
| `TAC_OR` | `t1 = a \|\| b` | `t1 = a \|\| b;` |
| `TAC_NEG` | `t1 = -x` | `t1 = -x;` |
| `TAC_NOT` | `t1 = !x` | `t1 = !x;` |
| `TAC_LABEL` | `L1:` | `L1:;` (null stmt — C requires stmt after label) |
| `TAC_GOTO` | `goto L1` | `goto L1;` |
| `TAC_IF_GOTO` | `if t1 goto L2` | `if (t1) goto L2;` |
| `TAC_IF_FALSE_GOTO` | `iffalse t1 goto L1` | `if (!(t1)) goto L1;` |
| `TAC_PARAM` | `param t3` | *(buffered, flushed on CALL)* |
| `TAC_CALL` | `t4 = call f, 1` | `t4 = f(t3);` |
| `TAC_RETURN` | `return t4` | `return t4;` |

### `main` renaming

TinyC programs define `int main(void)`. If the generator emitted that directly, there would be two `main()` functions in `output.c` (the user's and the wrapper). Instead:

- Any function named `"main"` in the TAC is emitted as `_tinyc_main`
- The wrapper `main()` calls `_tinyc_main()`

---

## Phase 5: Compile & Run

<a name="phase-5"></a>

### Checking for gcc

```c
FILE *which_gcc = popen("which gcc 2>/dev/null", "r");
```

`popen` runs a shell command and returns its stdout as a `FILE*`. If `gcc` is on `PATH`, this returns its path (e.g. `/usr/bin/gcc`). If empty, the phase prints manual instructions instead of failing hard.

### Compiling

```c
int compile_ret = system("gcc -o ./output ./output.c 2>&1");
```

Any gcc errors/warnings go to stdout so they appear in the terminal output.

### Running and capturing output

```c
FILE *run = popen("./output", "r");
char run_buf[4096] = {0};
size_t nread = fread(run_buf, 1, sizeof(run_buf) - 1, run);
int exit_status = pclose(run);
int prog_ret = WIFEXITED(exit_status) ? WEXITSTATUS(exit_status) : -1;
```

`pclose` returns the raw `waitpid` status. `WIFEXITED` / `WEXITSTATUS` (from `<sys/wait.h>`) extract the actual exit code.

### Output handling

| Situation | Terminal output |
|---|---|
| Program printed something | The captured stdout is printed verbatim |
| Program printed nothing | `(program produced no output)` |
| Exit code == 0 | `✓ Program exited successfully (code 0).` |
| Exit code != 0 | `✗ Program exited with code: N` |
| gcc not found | Warning + manual compile instructions |
| gcc compilation failed | `❌ gcc compilation failed (exit N)` |

### Cleanup

After the run, both `output.c` and the `output` binary are deleted with `unlink()` unless `--keep` was passed:

```c
if (!keep_files) {
    unlink("./output.c");
    unlink("./output");
}
```

Both files are created in the **current working directory** (wherever you ran `./tinyc` from).

---

## Generated C Code — Annotated Example

<a name="generated-example"></a>

**Input (`test_valid_factorial.tc`):**
```c
int factorial(int n) {
    int result;
    if (n <= 1) {
        return 1;
    }
    result = n * factorial(n - 1);
    return result;
}

int main(void) {
    int x;
    x = factorial(5);
    return x;
}
```

**Generated `output.c`:**
```c
/* Generated by TinyC compiler */
#include <stdio.h>

/* Pass 1: forward declarations */
int factorial(int n);
int _tinyc_main(void);

/* Pass 2: function bodies */
int factorial(int n) {
    /* locals — all TAC temporaries pre-declared as int */
    int t1 = 0;
    int t2 = 0;
    int t3 = 0;
    int t4 = 0;

    t1 = n <= 1;                   /* TAC_LE */
    if (!(t1)) goto L1;            /* TAC_IF_FALSE_GOTO */
    return 1;                      /* TAC_RETURN */
L1:;                               /* TAC_LABEL — null stmt needed by C */
    t2 = n - 1;                    /* TAC_SUB */
    t3 = factorial(t2);            /* TAC_CALL (param t2 was buffered) */
    t4 = n * t3;                   /* TAC_MUL */
    return t4;                     /* TAC_RETURN */
}

int _tinyc_main(void) {            /* "main" renamed to avoid collision */
    int t5 = 0;
    int result = 0;                /* result was in TAC — declared as local */

    t5 = factorial(5);
    result = t5;
    return result;
}

/* Pass 3: wrapper main() — prints return value */
int main(void) {
    int _result = _tinyc_main();
    printf("%d\n", _result);       /* prints: 120 */
    return 0;
}
```

**Program output:**
```
120
```

---

## Implementation Details

<a name="implementation-details"></a>

### `VarSet` — a simple string set

To avoid heap-allocating a hash table for tracking which variables have been declared, the generator uses a fixed-capacity inline set:

```c
typedef struct { char *names[256]; int count; } VarSet;
```

This is sufficient because a single function is unlikely to have more than 256 distinct temporaries.

### `is_identifier` — avoid declaring constants

TAC uses both identifiers (`t1`, `n`, `result`) and literal values (`1`, `5`, `-3`). When collecting locals to declare, only valid C identifiers should be included:

```c
static int is_identifier(const char *s) {
    if (!s || *s == '\0') return 0;
    if ((*s >= '0' && *s <= '9') || *s == '-' || *s == '.') return 0;
    return 1;
}
```

### `find_func_decl` — bridge between TAC and AST

The TAC only stores function names and argument counts; it discards parameter names. To emit proper function signatures (e.g. `int factorial(int n)` rather than `int factorial(int t0)`), the generator walks the AST root's direct children looking for a `NODE_FUNC_DECL` whose `data.string_value` matches the function name, then reads the `NODE_PARAM` children for their names.

```c
static ASTNode *find_func_decl(ASTNode *root, const char *name) {
    for (int i = 0; i < root->child_count; i++) {
        ASTNode *c = root->children[i];
        if (c->type == NODE_FUNC_DECL &&
            strcmp(c->data.string_value, name) == 0)
            return c;
    }
    return NULL;
}
```

### PARAM buffering

TAC emits one `TAC_PARAM` instruction per argument *before* the `TAC_CALL`. The generator buffers these in a fixed array and flushes when the `CALL` is seen:

```c
char *pending[64];
int npending = 0;

// On TAC_PARAM:
pending[npending++] = body->arg1;

// On TAC_CALL:
fprintf(f, "    %s = %s(", body->result, body->arg1);
for (int i = 0; i < npending; i++) { ... }
npending = 0;
```

---

## The `--keep` Flag

<a name="keep-flag"></a>

```bash
./tinyc input.tc --keep
```

Skips the `unlink()` calls. After compilation you'll find in the current directory:

| File | Contents |
|---|---|
| `output.c` | The generated C source |
| `output` | The compiled binary (chmod+x) |

Useful for inspecting the generated code or running the binary with custom arguments.

---

## How the Web Visualizer Shows Output

<a name="visualizer"></a>

The Next.js API route (`app/api/compile/route.js`) runs the `tinyc` binary and parses its stdout by splitting on section headers:

```
=== TOKENS ===    → tokens tab
=== AST ===       → AST tab
=== TAC ===       → TAC tab
=== PROGRAM OUTPUT ===  → Output tab  ← new
```

The `parseCompilerOutput` function was updated to recognise `PROGRAM OUTPUT` as a fourth section. The `OutputPanel` component gained a fourth tab (▶ Output) that shows the captured program stdout.

If gcc is not available on the server running Next.js, the Output tab will be empty and the TAC tab will contain the gcc-not-found message.

---

## Edge Cases & Design Decisions

<a name="edge-cases"></a>

### All integers

TinyC only has the `int` type. All generated variables are `int`. No type inference is needed.

### `void` functions

TinyC functions that don't return a value still have `int` return type in the generated C (because TinyC's type system only supports `int`). A missing `return` results in an implicit `return 0` at the end of the function body — this is handled by the TAC `TAC_RETURN` with `arg1 == NULL`:

```c
case TAC_RETURN:
    if (body->arg1)
        fprintf(f, "    return %s;\n", body->arg1);
    else
        fprintf(f, "    return 0;\n");
    break;
```

### No `printf` in TinyC source

TinyC has no I/O built-ins. The only observable output is the return value of `main()`, which the wrapper `main` prints via `printf("%d\n", _result)`. If you need to print intermediate values, run with `--keep` and add `printf` calls to `output.c` manually to debug.

### `output.c` is created in CWD

The path `"./output.c"` in `main.c` resolves relative to wherever `tinyc` is invoked:

```c
const char *c_outfile = "./output.c";
```

If the API route invokes `tinyc` from a temp directory, `output.c` is created there. The binary is cleaned up immediately after the run regardless of `--keep` when invoked via the API (since the API never passes `--keep`).

### gcc not available

The check uses `popen("which gcc 2>/dev/null", "r")` rather than `access("/usr/bin/gcc", X_OK)` because gcc can be installed anywhere on `PATH` (Homebrew on macOS puts it in `/opt/homebrew/bin/gcc`). If not found, the phase prints manual instructions rather than exiting with an error code, so the TAC output is still useful.
