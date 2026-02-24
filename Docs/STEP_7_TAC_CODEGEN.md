# Three-Address Code (TAC) Generator - Complete Guide

## Table of Contents
1. [What is Intermediate Representation?](#what-is-ir)
2. [What is Three-Address Code?](#what-is-tac)
3. [TAC Translation Examples](#tac-examples)
4. [Implementation Details](#implementation)
5. [Complete Example Output](#complete-example)

---

## What is Intermediate Representation (IR)?

<a name="what-is-ir"></a>

### The Problem: Direct Translation

If compilers went directly from source code to machine code:

```
C Code ──────> x86 Assembly
C Code ──────> ARM Assembly  
C Code ──────> RISC-V Assembly
C Code ──────> MIPS Assembly
```

**Problems:**
- ❌ Must rewrite the entire backend for each CPU architecture
- ❌ Can't share optimization code between backends
- ❌ Tightly coupled to target hardware
- ❌ Hard to add new source languages

### The Solution: Intermediate Representation

```
                    ┌─> Optimizer ─> x86 Backend ──> x86 Assembly
Source ─> Frontend ─┼─> Optimizer ─> ARM Backend ──> ARM Assembly
                    └─> Optimizer ─> RISC Backend ─> RISC-V Assembly
           │                │                 │
      Platform-         Platform-        Platform-
      Independent       Independent       Specific
```

**Benefits:**
- ✅ Write frontend once (parse + generate IR)
- ✅ Write optimizations once (work on IR, not assembly)
- ✅ Write backend per architecture (IR → assembly)
- ✅ Add new language? Just generate IR
- ✅ Add new CPU? Just write IR→Assembly translator

### Real-World Examples

**LLVM IR:**
- Languages: C, C++, Rust, Swift, Julia → all compile to LLVM IR
- Targets: x86, ARM, PowerPC, RISC-V, WebAssembly, NVPTX (GPU)
- Result: Write your language once, run everywhere

**Java Bytecode:**
- Languages: Java, Kotlin, Scala, Groovy → all compile to JVM bytecode
- Targets: Any platform with a JVM
- Result: "Write once, run anywhere"

---

## What is Three-Address Code (TAC)?

<a name="what-is-tac"></a>

### Definition

TAC is a linear sequence of instructions where each instruction has **at most 3 addresses (operands)**:

```
result = arg1 op arg2
```

### Key Properties

1. **Simple**: Each instruction does ONE thing
2. **Explicit**: All intermediate values visible (no hidden temporaries)
3. **Linear**: Sequential list (not a tree like AST)
4. **Low-level**: Close to assembly but platform-independent

### Why "Three-Address"?

Most operations involve 3 locations:
- **2 inputs** (operands)
- **1 output** (result)

Example:
```
x = a + b
│   │   │
result │  arg2
     arg1
```

### Comparison to Assembly

**High-Level Code:**
```c
x = (a + b) * (c - d)
```

**Three-Address Code (TAC):**
```
t1 = a + b     (intermediate value explicit)
t2 = c - d     (intermediate value explicit)
x = t1 * t2    (final result)
```

**x86 Assembly:**
```asm
mov eax, [a]    ; Load a
add eax, [b]    ; Add b to a
mov ebx, [c]    ; Load c
sub ebx, [d]    ; Subtract d from c
imul eax, ebx   ; Multiply
mov [x], eax    ; Store result
```

**TAC is:**
- ✅ Higher level than assembly (no registers)
- ✅ Lower level than AST (flattened, linear)
- ✅ Platform-independent (no x86-specific instructions)

---

## TAC Translation Examples

<a name="tac-examples"></a>

### 1. Simple Assignment

**Source:**
```c
x = 5;
```

**TAC:**
```
x = 5
```

No temporary needed - just a copy.

---

### 2. Arithmetic Expression

**Source:**
```c
x = 5 + 3;
```

**TAC:**
```
t1 = 5 + 3
x = t1
```

**Why the temporary?**
- Binary operations produce a result
- Result needs somewhere to go before assignment
- `t1` holds the intermediate value

---

### 3. Complex Expression

**Source:**
```c
x = a + b * c;
```

**TAC:**
```
t1 = b * c    (multiply first - precedence)
t2 = a + t1   (then add)
x = t2        (finally assign)
```

**Key Point:** Operator precedence is handled by the parser. TAC just executes the operations in the order determined by the AST structure.

---

### 4. If Statement

**Source:**
```c
if (x > y) {
    z = 1;
} else {
    z = 0;
}
```

**TAC:**
```
    t1 = x > y              ← Evaluate condition
    if_false t1 goto L1     ← If false, jump to else
    z = 1                   ← Then block
    goto L2                 ← Skip else block
L1: z = 0                   ← Else block
L2: ...                     ← Continue here
```

**Pattern:**
1. Evaluate condition → store result in temp
2. `if_false` jumps to else block
3. Then block executes (if true)
4. `goto` skips else block  
5. Else block has label
6. End label for continuation

---

### 5. If Statement (No Else)

**Source:**
```c
if (x > 0) {
    x = x - 1;
}
```

**TAC:**
```
    t1 = x > 0              ← Evaluate condition
    if_false t1 goto L1     ← If false, skip body
    t2 = x - 1              ← Body (if true)
    x = t2
L1: ...                     ← Continue here
```

**Simpler:** No need for second label since there's no else block.

---

### 6. While Loop

**Source:**
```c
while (x < 10) {
    x = x + 1;
}
```

**TAC:**
```
L1: t1 = x < 10             ← Loop start: check condition
    if_false t1 goto L2     ← If false, exit loop
    t2 = x + 1              ← Loop body
    x = t2
    goto L1                 ← Jump back to start
L2: ...                     ← Continue after loop
```

**Pattern:**
1. **Start label** (L1): Where loop begins
2. **Test condition**: Evaluate and store in temp
3. **if_false goto end**: Exit if condition false
4. **Loop body**: Execute statements
5. **goto start**: Jump back to beginning
6. **End label** (L2): After loop

---

### 7. For Loop

**Source:**
```c
for (i = 0; i < 5; i = i + 1) {
    sum = sum + i;
}
```

**TAC:**
```
    i = 0                   ← Init
L1: t1 = i < 5              ← Condition
    if_false t1 goto L2     ← Exit if false
    t2 = sum + i            ← Body
    sum = t2
    t3 = i + 1              ← Update
    i = t3
    goto L1                 ← Loop back
L2: ...                     ← Continue
```

**Pattern:**
1. **Init**: Execute once before loop
2. **Start label**: Loop beginning
3. **Condition**: Test (exit if false)
4. **Body**: Loop statements
5. **Update**: Increment/modify
6. **goto start**: Loop back
7. **End label**: After loop

---

### 8. Function Call

**Source:**
```c
result = add(a, b);
```

**TAC:**
```
param a                ← Push first parameter
param b                ← Push second parameter  
t1 = call add, 2       ← Call function (2 params)
result = t1            ← Store return value
```

**Pattern:**
1. **param** instructions: Push arguments (right to left or left to right)
2. **call**: Invoke function, specify number of params
3. **Assign**: Store return value from temp

---

### 9. Function Declaration

**Source:**
```c
int add(int x, int y) {
    return x + y;
}
```

**TAC:**
```
BEGIN FUNCTION add
    t1 = x + y
    return t1
END FUNCTION add
```

**Markers:**
- `BEGIN FUNCTION`: Function entry point
- `END FUNCTION`: Function exit
- `return`: Send value back to caller

---

### 10. Complete Program Example

**Source (test_tac.tc):**
```c
int x;
int y;

int main() {
    x = 5 + 3;
    if (x > y) {
        return x;
    }
    return 0;
}
```

**Generated TAC:**
```
  1: BEGIN FUNCTION main
  2: t1 = 5 + 3              ← Compute 5+3
  3: x = t1                  ← Assign to x
  4: t2 = x > y              ← Evaluate condition
  5: if_false t2 goto L1     ← Jump if false
  6: return x                ← Return x (if true)
  7: L1:                     ← Label for else path
  8: return 0                ← Return 0
  9: END FUNCTION main
```

**Execution Flow:**
- Lines 2-3: `x` gets value 8 (5+3)
- Line 4: Compare `x` (8) with `y` → likely true
- Line 5: If false, jump to L1 (line 7)
- Line 6: Return `x` (8) if true
- Line 7-8: Else return 0

---

## Implementation Details

<a name="implementation"></a>

### Data Structures

#### TAC Instruction
```c
typedef struct TACInstruction {
    TACOp op;          /* Operation type */
    char *arg1;        /* First operand */
    char *arg2;        /* Second operand */
    char *result;      /* Destination */
    struct TACInstruction *next;  /* Linked list */
} TACInstruction;
```

#### TAC Code Structure
```c
typedef struct {
    TACInstruction *head;   /* First instruction */
    TACInstruction *tail;   /* Last instruction */
    int temp_count;         /* Counter for t1, t2, t3... */
    int label_count;        /* Counter for L1, L2, L3... */
} TACCode;
```

### Key Functions

#### 1. `new_temp()` - Generate Temporary Variables
```c
char* new_temp(TACCode *code) {
    char *temp = malloc(20);
    snprintf(temp, 20, "t%d", ++code->temp_count);
    return temp;  // Returns "t1", "t2", "t3"...
}
```

**Usage:**
```c
char *result = new_temp(code);  // result = "t1"
emit(code, TAC_ADD, "a", "b", result);  // t1 = a + b
```

#### 2. `new_label()` - Generate Labels
```c
char* new_label(TACCode *code) {
    char *label = malloc(20);
    snprintf(label, 20, "L%d", ++code->label_count);
    return label;  // Returns "L1", "L2", "L3"...
}
```

**Usage:**
```c
char *end_label = new_label(code);  // end_label = "L1"
emit(code, TAC_IF_FALSE_GOTO, cond, NULL, end_label);
emit(code, TAC_LABEL, NULL, NULL, end_label);  // L1:
```

#### 3. `emit()` - Add TAC Instruction
```c
void emit(TACCode *code, TACOp op, 
          char *arg1, char *arg2, char *result) {
    TACInstruction *inst = malloc(sizeof(TACInstruction));
    inst->op = op;
    inst->arg1 = arg1 ? strdup(arg1) : NULL;
    inst->arg2 = arg2 ? strdup(arg2) : NULL;
    inst->result = result ? strdup(result) : NULL;
    inst->next = NULL;
    
    // Append to linked list
    if (code->tail) {
        code->tail->next = inst;
    } else {
        code->head = inst;
    }
    code->tail = inst;
}
```

**Examples:**
```c
emit(code, TAC_ADD, "5", "3", "t1");      // t1 = 5 + 3
emit(code, TAC_ASSIGN, "t1", NULL, "x");  // x = t1
emit(code, TAC_GOTO, NULL, NULL, "L1");   // goto L1
emit(code, TAC_LABEL, NULL, NULL, "L1");  // L1:
```

#### 4. `gen_expr()` - Generate Code for Expressions
```c
char* gen_expr(TACCode *code, ASTNode *node) {
    // Returns: name of variable/temp holding result
    
    switch (node->type) {
        case NODE_INT_LITERAL:
            return "5";  // Return literal as string
            
        case NODE_IDENTIFIER:
            return "x";  // Return variable name
            
        case NODE_BINARY_OP:
            char *left = gen_expr(code, node->children[0]);
            char *right = gen_expr(code, node->children[1]);
            char *result = new_temp(code);
            emit(code, TAC_ADD, left, right, result);
            return result;  // Return temp holding result
    }
}
```

**Recursive Pattern:**
1. Generate code for children (bottom-up)
2. Children return where their results are stored
3. Emit instruction using child results
4. Return where this node's result is stored

#### 5. `gen_stmt()` - Generate Code for Statements
```c
void gen_stmt(TACCode *code, ASTNode *node) {
    // Statements don't return values
    
    switch (node->type) {
        case NODE_IF_STMT: {
            char *cond = gen_expr(code, node->children[0]);
            char *end_label = new_label(code);
            
            emit(code, TAC_IF_FALSE_GOTO, cond, NULL, end_label);
            gen_stmt(code, node->children[1]);  // Then block
            emit(code, TAC_LABEL, NULL, NULL, end_label);
            break;
        }
        
        case NODE_WHILE_STMT: {
            char *start_label = new_label(code);
            char *end_label = new_label(code);
            
            emit(code, TAC_LABEL, NULL, NULL, start_label);
            char *cond = gen_expr(code, node->children[0]);
            emit(code, TAC_IF_FALSE_GOTO, cond, NULL, end_label);
            gen_stmt(code, node->children[1]);  // Body
            emit(code, TAC_GOTO, NULL, NULL, start_label);
            emit(code, TAC_LABEL, NULL, NULL, end_label);
            break;
        }
    }
}
```

---

## Complete Example Output

<a name="complete-example"></a>

### Example 1: Basic Arithmetic and Conditional

**Input:** [test_tac.tc](tests/test_tac.tc)
```c
int x;
int y;

int main() {
    x = 5 + 3;
    if (x > y) {
        return x;
    }
    return 0;
}
```

**Output:**
```
=== THREE-ADDRESS CODE ===

  1: BEGIN FUNCTION main
  2: t1 = 5 + 3
  3: x = t1
  4: t2 = x > y
  5: if_false t2 goto L1
  6: return x
  7: L1:
  8: return 0
  9: END FUNCTION main
```

---

### Example 2: While Loop

**Input:** [test_tac_while.tc](tests/test_tac_while.tc)
```c
int count;

int main() {
    count = 0;
    while (count < 5) {
        count = count + 1;
    }
    return count;
}
```

**Output:**
```
=== THREE-ADDRESS CODE ===

  1: BEGIN FUNCTION main
  2: count = 0
  3: L1:
  4: t1 = count < 5
  5: if_false t1 goto L2
  6: t2 = count + 1
  7: count = t2
  8: goto L1
  9: L2:
 10: return count
 11: END FUNCTION main
```

**Execution Trace:**
1. Line 2: `count = 0`
2. Line 3: **L1** (loop start)
3. Line 4: `t1 = 0 < 5` → `t1 = true`
4. Line 5: `if_false true goto L2` → don't jump
5. Line 6-7: `count = 0 + 1` → `count = 1`
6. Line 8: `goto L1` → jump to line 3
7. *(repeat until count = 5)*
8. Line 4: `t1 = 5 < 5` → `t1 = false`
9. Line 5: `if_false false goto L2` → **jump to L2**
10. Line 10: `return count` (which is 5)

---

### Example 3: Function Call with Parameters

**Input:** [test_tac_funcall.tc](tests/test_tac_funcall.tc)
```c
int add(int a, int b) {
    return a + b;
}

int main() {
    int x;
    int y;
    int result;
    
    x = 10;
    y = 20;
    result = add(x, y);
    return result;
}
```

**Output:**
```
=== THREE-ADDRESS CODE ===

  1: BEGIN FUNCTION add
  2: t1 = a + b
  3: return t1
  4: END FUNCTION add

  5: BEGIN FUNCTION main
  6: x = 10
  7: y = 20
  8: param x
  9: param y
 10: t2 = call add, 2
 11: result = t2
 12: return result
 13: END FUNCTION main
```

**Execution Flow:**
- **Function add:** Lines 1-4 define the `add` function
- **Function main:**
  - Lines 6-7: Initialize `x=10`, `y=20`
  - Lines 8-9: Push parameters for function call
  - Line 10: Call `add` with 2 parameters, store return in `t2`
  - Line 11: Assign return value to `result`
  - Line 12: Return `result` (30)

---

## Why TAC is Useful

### 1. Platform Independence
TAC has no CPU-specific instructions. Same TAC can target:
- x86 (Intel/AMD)
- ARM (mobile, Apple Silicon)
- RISC-V (emerging)
- MIPS (embedded)

### 2. Easy Optimization
Common optimizations on TAC:
- **Constant folding**: `t1 = 5 + 3` → `t1 = 8`
- **Dead code elimination**: Remove unused temps
- **Common subexpression**: Reuse computed values

### 3. Simple Code Generation
Converting TAC to assembly is straightforward:
```
TAC: t1 = a + b

x86:
  mov eax, [a]
  add eax, [b]
  mov [t1], eax
  
ARM:
  ldr r0, [a]
  ldr r1, [b]
  add r2, r0, r1
  str r2, [t1]
```

---

## Summary

**Three-Address Code (TAC) is:**
- ✅ An intermediate representation between AST and assembly
- ✅ Platform-independent (no CPU-specific details)
- ✅ Simple and explicit (each instruction does one thing)
- ✅ Perfect for optimization (easy to analyze and transform)
- ✅ Easy to generate from AST (recursive tree walk)
- ✅ Easy to convert to assembly (straightforward mapping)

**The TinyC compiler now has 4 phases:**
1. **Lexical Analysis** → Tokens
2. **Syntax Analysis** → AST
3. **Semantic Analysis** → Validated AST
4. **Code Generation** → TAC ✨

**Next steps:**
- Optimize TAC (constant folding, dead code elimination)
- Generate assembly from TAC (x86, ARM, etc.)
- Add more sophisticated IR (SSA form, basic blocks)
