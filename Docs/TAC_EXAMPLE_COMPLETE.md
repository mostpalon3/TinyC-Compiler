# Complete TAC Output for Your Test Program

## Your Original Request

Generate Three-Address Code for this program:

```c
int x;
int y;
x = 5 + 3;
if (x > y) { return x; }
```

## Corrected Program (Valid TinyC Syntax)

Statements must be inside functions in C:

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

## Generated Three-Address Code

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

## Line-by-Line Explanation

### Line 1: `BEGIN FUNCTION main`
- **Purpose:** Function entry marker
- **Effect:** Indicates start of `main()` function code
- **Assembly equivalent:** Function label and prolog

### Line 2: `t1 = 5 + 3`
- **Purpose:** Compute binary operation
- **AST:** `BINARY_OP(+, INT_LITERAL(5), INT_LITERAL(3))`
- **Why temp?** Binary operations need somewhere to store result before assignment
- **Value:** `t1` will hold `8`

### Line 3: `x = t1`
- **Purpose:** Assign computed value to variable
- **AST:** `ASSIGN(IDENTIFIER(x), ...)`
- **Effect:** Copy value from temp to variable
- **Result:** `x = 8`

### Line 4: `t2 = x > y`
- **Purpose:** Evaluate conditional expression
- **AST:** `BINARY_OP(>, IDENTIFIER(x), IDENTIFIER(y))`
- **Why temp?** Comparison result needs storage for conditional jump
- **Value:** `t2` will be `true` if `x > y`, else `false`
- **Typical encoding:** `true = 1`, `false = 0`

### Line 5: `if_false t2 goto L1`
- **Purpose:** Conditional jump
- **Logic:** If `t2` is false (0), jump to label `L1`
- **Effect:** Skip line 6 if condition is false
- **Pattern:** This is how if-statements work in assembly

### Line 6: `return x`
- **Purpose:** Return from function (if path)
- **Effect:** Exit function with value of `x` (8)
- **Execution:** Only runs if `t2` was true (didn't jump to L1)

### Line 7: `L1:`
- **Purpose:** Label (jump target)
- **Effect:** Marks location for line 5 to jump to
- **Pattern:** This is the "else" path (no else block, so goes to default return)

### Line 8: `return 0`
- **Purpose:** Return from function (else path)
- **Effect:** Exit function with value 0
- **Execution:** Runs if line 5 jumped here (condition was false)

### Line 9: `END FUNCTION main`
- **Purpose:** Function exit marker
- **Effect:** Indicates end of `main()` function code
- **Assembly equivalent:** Function epilog and return

---

## Control Flow Diagram

```
┌─────────────────────┐
│  BEGIN FUNCTION     │  Line 1
└──────────┬──────────┘
           │
           ▼
┌─────────────────────┐
│  t1 = 5 + 3        │  Line 2
└──────────┬──────────┘
           │
           ▼
┌─────────────────────┐
│  x = t1            │  Line 3
└──────────┬──────────┘
           │
           ▼
┌─────────────────────┐
│  t2 = x > y        │  Line 4 (condition)
└──────────┬──────────┘
           │
           ▼
      ┌────────────┐
      │ if_false   │  Line 5
      │ t2 goto L1 │
      └─┬────────┬─┘
        │        │
    true│        │false
        │        │
        ▼        │
┌───────────────┐│
│  return x     ││  Line 6
└───────────────┘│
                 │
                 ▼
            ┌────────┐
            │   L1:  │  Line 7
            └────┬───┘
                 │
                 ▼
            ┌────────────┐
            │  return 0  │  Line 8
            └────────────┘
```

---

## Execution Traces

### Scenario 1: x > y is TRUE (x=8, y=0)

```
Line 1: BEGIN FUNCTION main
Line 2: t1 = 5 + 3           → t1 = 8
Line 3: x = t1               → x = 8
Line 4: t2 = x > y           → t2 = 8 > 0 = true (1)
Line 5: if_false t2 goto L1  → t2 is true, DON'T jump
Line 6: return x             → EXECUTE: return 8
                             → Function exits here
Line 7: (not executed)
Line 8: (not executed)
Line 9: END FUNCTION main

Result: Returns 8
```

### Scenario 2: x > y is FALSE (x=8, y=10)

```
Line 1: BEGIN FUNCTION main
Line 2: t1 = 5 + 3           → t1 = 8
Line 3: x = t1               → x = 8
Line 4: t2 = x > y           → t2 = 8 > 10 = false (0)
Line 5: if_false t2 goto L1  → t2 is false, JUMP to L1
Line 6: (not executed)
Line 7: L1:                  → Jump lands here
Line 8: return 0             → EXECUTE: return 0
                             → Function exits here
Line 9: END FUNCTION main

Result: Returns 0
```

---

## Why Temporaries Are Needed

### Without Temporaries (WRONG - not valid TAC)
```
x = 5 + 3                    ❌ Can't have expression on RHS
if (x > y) goto L1           ❌ Can't have expression in condition
```

### With Temporaries (CORRECT TAC)
```
t1 = 5 + 3                   ✅ Binary op result stored in temp
x = t1                       ✅ Simple assignment (no expression)
t2 = x > y                   ✅ Comparison result stored in temp
if_false t2 goto L1          ✅ Simple condition (just check temp)
```

**Why?**
- TAC instructions can only do ONE thing
- Expressions must be broken into simple operations
- Each intermediate result needs a place to live

---

## Comparison to Other Representations

### Original C Code (High-Level)
```c
x = 5 + 3;
if (x > y) { return x; }
```
- **Abstraction:** High (readable, expressive)
- **Detail:** Low (much is implicit)

### Abstract Syntax Tree (AST)
```
ASSIGN
├─ IDENTIFIER: x
└─ BINARY_OP: +
   ├─ INT_LITERAL: 5
   └─ INT_LITERAL: 3

IF_STMT
├─ BINARY_OP: >
│  ├─ IDENTIFIER: x
│  └─ IDENTIFIER: y
└─ RETURN_STMT
   └─ IDENTIFIER: x
```
- **Abstraction:** Medium (tree structure, hierarchical)
- **Detail:** Medium (structure, but not execution order)

### Three-Address Code (TAC)
```
t1 = 5 + 3
x = t1
t2 = x > y
if_false t2 goto L1
return x
L1:
return 0
```
- **Abstraction:** Low (linear, explicit)
- **Detail:** High (execution order, intermediate values)

### x86 Assembly (Low-Level)
```asm
mov eax, 5              ; Load 5
add eax, 3              ; Add 3
mov [x], eax            ; Store in x

mov eax, [x]            ; Load x
cmp eax, [y]            ; Compare with y
jle .L1                 ; Jump if x <= y
mov eax, [x]            ; Load x
ret                     ; Return

.L1:
mov eax, 0              ; Load 0
ret                     ; Return
```
- **Abstraction:** Very Low (machine-specific)
- **Detail:** Very High (registers, memory addresses)

---

## Key Takeaways

### 1. TAC is Platform-Independent
- No mention of registers (eax, ebx, etc.)
- No CPU-specific instructions
- Same TAC can target x86, ARM, RISC-V, etc.

### 2. TAC is Explicit
- All intermediate values visible (`t1`, `t2`)
- All jumps explicit (`goto`, `if_false`)
- Execution order clear (linear sequence)

### 3. TAC is Simple
- Each instruction does ONE thing
- At most 3 addresses per instruction
- Easy to analyze and optimize

### 4. TAC Bridges AST and Assembly
- Higher level than assembly (no registers)
- Lower level than AST (linear, flattened)
- Perfect for optimization passes

---

## Running the Example

```bash
# Compile the compiler
make

# Run on test file
./tinyc tests/test_tac.tc

# Output will show:
# 1. Source code parsing
# 2. Abstract Syntax Tree
# 3. Semantic analysis
# 4. THREE-ADDRESS CODE (as shown above)
```

---

## Summary

**Your Program:**
```c
int x, y;
x = 5 + 3;
if (x > y) { return x; }
```

**Generated TAC:**
```
BEGIN FUNCTION main
  t1 = 5 + 3              ← Compute addition
  x = t1                  ← Assign to x
  t2 = x > y              ← Evaluate condition
  if_false t2 goto L1     ← Conditional jump
  return x                ← Return if true
L1:                       ← Jump target
  return 0                ← Return if false
END FUNCTION main
```

**What We Learned:**
1. ✅ TAC breaks complex expressions into simple operations
2. ✅ Temporaries (`t1`, `t2`) hold intermediate results
3. ✅ Labels (`L1`) provide jump targets for control flow
4. ✅ `if_false` implements conditional branching
5. ✅ TAC is linear, explicit, and platform-independent

**The TinyC compiler is now complete through code generation!** 🎉
