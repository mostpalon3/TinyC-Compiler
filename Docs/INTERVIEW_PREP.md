# TinyC Compiler - Interview Preparation Guide

## 📢 2-Minute Elevator Pitch

**Use this script for initial explanation:**

---

*"I built a complete compiler for a subset of C called TinyC. It takes source code and produces Three-Address Code, which is an intermediate representation similar to what real compilers like GCC generate internally.*

*The project has four main phases: First, the **lexer** uses Flex to tokenize the input - breaking 'int x = 5' into tokens like INT, IDENTIFIER, EQUALS, NUMBER. Second, the **parser** uses Bison to build an Abstract Syntax Tree based on a context-free grammar I wrote with 30+ production rules.*

*Third, the **semantic analyzer** performs type checking and scope resolution using a symbol table I implemented from scratch. It catches errors like undeclared variables, redeclarations, and function argument mismatches. Fourth, the **code generator** walks the AST and emits Three-Address Code - a linearized form where each instruction has at most three operands, like 't1 = x + 5'.*

*The implementation is about 2,000 lines of C across multiple modules. I used recursive descent for code generation, implemented scope management with a stack-based symbol table, and handled all the classic compiler challenges like operator precedence, the dangling else problem, and control flow with labels and jumps.*

*I built a complete test suite with 10 tests - 5 valid programs that should compile, and 5 error cases that should be rejected. I also set up a professional build system with Make and used AddressSanitizer to ensure zero memory leaks.*

*The project gave me deep experience with parsing algorithms, tree traversal, scope resolution, and low-level memory management in C."*

---

**Why this pitch works:**
- ✅ Shows technical depth without getting lost in details
- ✅ Mentions specific technologies (Flex, Bison)
- ✅ Quantifies complexity (2000 lines, 30+ rules, 4 phases)
- ✅ Shows engineering practices (testing, build systems, memory safety)
- ✅ Demonstrates problem-solving (classic compiler challenges)

**Adjust for context:**
- For backend roles: Emphasize code generation, memory management
- For systems roles: Emphasize C programming, performance, memory safety
- For general SWE: Emphasize testing, build systems, debugging

---

## 🎤 Interview Q&A

### Question 1: "Walk me through what happens when your compiler sees `int x = 5 + 3.0`"

**⚠️ Important:** Your compiler doesn't support this! TinyC only has `int`, no floats. Here's how to answer honestly:

**Answer:**

*"Actually, my compiler would reject this during semantic analysis because TinyC only supports integers - I simplified the language to focus on the core compiler concepts. But let me walk you through what does happen with `int x = 5 + 3`, and then explain how I'd extend it to support floats.*

*For `int x; x = 5 + 3;` (remember, TinyC requires separate declaration and initialization):*

**Phase 1: Lexical Analysis**
- The lexer tokenizes: `INT`, `IDENTIFIER('x')`, `SEMICOLON`, `IDENTIFIER('x')`, `ASSIGN`, `NUMBER(5)`, `PLUS`, `NUMBER(3)`, `SEMICOLON`

**Phase 2: Parsing**
- The parser builds an AST with a declaration node for `x` of type `int`, and an assignment node with:
  - Left child: identifier node ('x')
  - Right child: binary operator node ('+')
    - Left: number node (5)
    - Right: number node (3)

**Phase 3: Semantic Analysis**
- The symbol table lookup confirms 'x' is declared
- Type checking verifies both operands are integers ✓
- Type checking verifies assignment is int = int ✓

**Phase 4: Code Generation**
- Generates Three-Address Code:
  ```
  t1 = 5 + 3
  x = t1
  ```
- The temporary `t1` holds the intermediate result

*To support `5 + 3.0` with type coercion:*
- I'd add a `FLOAT` type to my type system
- In semantic analysis, when I see `int + float`, I'd insert an implicit cast node in the AST
- The TAC would need a type conversion instruction: `t1 = int_to_float 5`, then `t2 = t1 + 3.0`
- This is called **type promotion** - widening the narrower type to match the wider one."

---

### Question 2: "How does your symbol table handle nested scopes?"

**Answer:**

*"I use a **depth-based scope system** with a single symbol table that tracks the scope level of each symbol.*

**Data Structure:**
- Array of symbols, each with: name, type, scope level, and other attributes
- A `current_scope` counter that starts at 0 (global scope)
- A `scope_sizes` array tracking how many symbols are in each level

**Push Scope:**
- When entering a new block or function, `push_scope()` increments `current_scope`
- New symbols are inserted with the current scope level

**Lookup:**
- `lookup_symbol(name)` searches from `current_scope` down to 0
- It walks through all symbols, checking if the name matches AND the scope is ≤ current_scope
- This implements **lexical scoping** - inner scopes can see outer scopes
- Time complexity: O(n) where n is number of symbols (I'll discuss optimization next)

**Pop Scope:**
- When exiting a block, `pop_scope()` removes all symbols at `current_scope`
- It shifts remaining symbols down in the array
- Then decrements `current_scope`

**Example:**
```c
int x;           // scope 0 (global)
void foo() {     // scope 0
    int y;       // scope 1
    {
        int z;   // scope 2
        // Can see: z(2), y(1), x(0)
    }
    // Can see: y(1), x(0)
    // z is removed
}
```

*The advantage is simplicity - one contiguous array. The disadvantage is O(n) lookup. In a production compiler, I'd use a **hash table per scope level** or a **single hash table with chaining**, both giving O(1) average lookup."*

---

### Question 3: "What is the time complexity of symbol table lookup?"

**Answer:**

*"In my current implementation, lookup is **O(n)** where n is the total number of symbols across all scopes. Here's why:*

**Current Implementation:**
```c
Symbol* lookup_symbol(SymbolTable *table, const char *name) {
    // For each scope from current down to global
    for (int scope = current_scope; scope >= 0; scope--) {
        // Linear search through all symbols
        for (int i = 0; i < symbol_count; i++) {
            if (symbols[i].scope == scope && 
                strcmp(symbols[i].name, name) == 0) {
                return &symbols[i];
            }
        }
    }
    return NULL;
}
```

*This double loop gives O(s × n) where s is scope depth and n is symbols, but typically s is small (≤10), so it's effectively O(n).*

**How I'd Optimize to O(1):**

*I'd use a **hash table per scope**:*

```c
typedef struct Scope {
    HashTable *symbols;      // Hash table for O(1) lookup
    struct Scope *parent;    // Link to enclosing scope
} Scope;
```

*Lookup becomes:*
```c
Symbol* lookup(Scope *scope, const char *name) {
    // Check current scope: O(1) hash lookup
    Symbol *sym = hashtable_get(scope->symbols, name);
    if (sym) return sym;
    
    // Check parent scope recursively
    if (scope->parent) {
        return lookup(scope->parent, name);
    }
    return NULL;
}
```

*This is O(s) where s is scope depth, and with a good hash function, s is small enough that it's effectively O(1) in practice.*

**Trade-offs:**
- My O(n) implementation: Simple, no hash collisions, works fine for small programs
- Hash table: Faster for large programs, but more complex, requires good hash function

*For a teaching compiler, O(n) is acceptable. For production (like GCC), hash tables are necessary."*

---

### Question 4: "How did you handle the dangling else problem?"

**Answer:**

*"The **dangling else problem** is the ambiguity in parsing:*

```c
if (a)
    if (b)
        x = 1;
    else        // Does this match inner or outer if?
        x = 2;
```

*Most languages, including C, bind the `else` to the **nearest unmatched `if`**. I handled this using Bison's automatic conflict resolution.*

**My Grammar (simplified):**
```yacc
stmt : IF '(' expr ')' stmt
     | IF '(' expr ')' stmt ELSE stmt
     | other_statements
     ;
```

*This grammar is **ambiguous** - Bison reports a shift/reduce conflict:*
- **Shift** the `else`: Attach to inner `if` ✓
- **Reduce** the inner `if`: Attach to outer `if` ✗

*Bison's default is to **shift**, which is what we want! So I didn't need to do anything special.*

**Under the Hood:**
- When the parser sees `else` after parsing an `if` statement, it has two choices
- Shift wins over reduce in Bison by default
- This binds else to the closest if

**Alternative Solutions:**

*If I wanted to be explicit, I could use precedence:*
```yacc
%nonassoc IF
%nonassoc ELSE

stmt : IF '(' expr ')' stmt              %prec IF
     | IF '(' expr ')' stmt ELSE stmt    %prec ELSE
     ;
```

*This tells Bison: ELSE has higher precedence than IF, so prefer the rule with ELSE.*

*Or I could eliminate ambiguity with a more complex grammar:*
```yacc
matched_stmt : IF '(' expr ')' matched_stmt ELSE matched_stmt
             | other_statements
             ;

unmatched_stmt : IF '(' expr ')' stmt
               | IF '(' expr ')' matched_stmt ELSE unmatched_stmt
               ;

stmt : matched_stmt
     | unmatched_stmt
     ;
```

*This forces the grammar to be unambiguous, but it's more complex. Since Bison handles it automatically, I used the simple grammar and relied on shift/reduce resolution."*

---

### Question 5: "What would you need to add to support pointers?"

**Answer:**

*"Supporting pointers would require changes across all four phases. Let me walk through each:*

**Phase 1: Lexer**
- Add tokens: `STAR` for `*`, `AMPERSAND` for `&`
- These already exist for multiplication and bitwise AND, so no changes needed

**Phase 2: Parser**
- Extend type specifiers to allow pointer declarators:
  ```yacc
  type : INT
       | INT STAR        /* int* */
       | INT STAR STAR   /* int** */
       ;
  ```
- Add unary operators for dereference and address-of:
  ```yacc
  unary_expr : STAR expr        /* *ptr */
             | AMPERSAND expr   /* &var */
             ;
  ```

**Phase 3: Semantic Analysis**
- Extend the type system to track pointer depth:
  ```c
  typedef struct {
      BaseType base;        // INT, VOID, etc.
      int pointer_level;    // 0 = int, 1 = int*, 2 = int**
  } Type;
  ```
- Type checking rules:
  - `&x` where x is `int` produces `int*`
  - `*p` where p is `int*` produces `int`
  - `*p` where p is `int` is a type error
  - Pointer arithmetic: `ptr + 5` is valid, `ptr + ptr` is invalid

**Phase 4: Code Generation**
- Add TAC operations:
  ```
  t1 = &x          // address-of
  t2 = *ptr        // dereference (load)
  *ptr = 5         // dereference (store)
  t3 = ptr + 4     // pointer arithmetic
  ```

**Memory Layout:**
- In a real compiler, I'd need to track variable addresses
- Pointers would hold memory addresses
- Dereference would generate load/store instructions

**Challenges:**
1. **Array decay**: `int arr[10]` decays to `int*` in expressions
2. **Function pointers**: Much more complex type system
3. **Pointer arithmetic**: Multiply offset by sizeof(type)
4. **NULL checking**: Runtime vs compile-time checks?

*This would roughly double the complexity of the semantic analyzer and add significant complexity to code generation."*

---

### Question 6: "Why did you use Three-Address Code instead of going directly to assembly?"

**Answer:**

*"Using Three-Address Code (TAC) as an intermediate representation has several advantages:*

**1. Platform Independence**
- TAC is **architecture-neutral** - it doesn't specify registers or memory layout
- I can target x86, ARM, or RISC-V by writing different backends
- GCC uses GIMPLE, LLVM uses LLVM IR - same principle

**2. Easier Optimization**
- TAC is **simpler than assembly**, making optimizations easier to implement
- Examples I could add:
  - **Constant folding**: `t1 = 5 + 3` → `t1 = 8`
  - **Dead code elimination**: Remove instructions with unused results
  - **Common subexpression elimination**: Reuse `t1 = x + y` if computed before
- These are harder to implement on assembly because of register constraints

**3. Simpler Code Generation**
- Each TAC instruction is **atomic** - one operation
- AST nodes can be complex nested expressions
- TAC linearizes control flow with explicit labels and jumps
- Example: `if (x > 5) y = 1; else y = 2;` becomes:
  ```
  t1 = x > 5
  if_false t1 goto L1
  y = 1
  goto L2
  L1:
  y = 2
  L2:
  ```

**4. Easier Debugging**
- TAC is **human-readable** - I can inspect it to verify correctness
- Assembly is harder to read, especially with registers and addressing modes
- I built a pretty-printer for TAC showing each instruction

**5. Educational Value**
- TAC teaches the **concept of IR** used in real compilers
- It separates concerns: frontend produces TAC, backend produces assembly
- This is how production compilers work

**Trade-offs:**
- Direct to assembly could be simpler for a tiny language
- But it couples the compiler to one architecture
- TAC adds a phase but gains flexibility

*In summary, TAC is a **separation of concerns** - frontend worries about language semantics, backend worries about machine details. This is the standard compiler architecture."*

---

### Question 7: "What was the hardest bug you encountered?"

**Answer:**

*"The hardest bug was in **operator handling during code generation**. Let me explain:*

**The Bug:**
- My grammar stored operators as a `char` in the AST: `node->data.op = '+'`
- But in my code generator, I initially tried to match them against an `OperatorType` enum: `OP_ADD`, `OP_SUB`, etc.
- The enum values were integers (0, 1, 2...), not matching the character codes ('+' = 43, '-' = 45)
- So `switch(node->data.op)` with `case OP_ADD:` never matched!

**Symptoms:**
- Test programs with arithmetic compiled successfully
- But the generated TAC had **garbage operators** - random characters
- It looked like: `t1 = x � y` instead of `t1 = x + y`

**Why It Was Hard to Debug:**
- The code **compiled without warnings** - types were compatible (int vs char)
- The bug only showed up at **runtime** in the TAC output
- I initially thought the problem was in the TAC printing function
- I spent hours adding debug prints to trace where operators were being set

**The Fix:**
- I changed the code generator to use character comparisons:
  ```c
  // Before (WRONG):
  switch(node->data.op_type) {  // Trying to use enum
      case OP_ADD:  // Enum value 0
  
  // After (CORRECT):
  switch(node->data.op) {  // Use the char
      case '+':  // Character literal 43
  ```

**What I Learned:**
1. **Type safety matters** - if I'd used stronger typing (operator as enum everywhere), this wouldn't happen
2. **Print everything** - when debugging, dump the AST to see what values are actually stored
3. **Test early** - I should have tested TAC generation immediately after implementing it
4. **Use AddressSanitizer** - this wasn't a memory bug, but ASan helps catch many subtle bugs

**Alternative Solutions:**
- Store operators as an enum in AST, not as char
- Write a conversion function: `char_to_op_type(char c)`
- Use string operators: `node->data.op_str = "ADD"`

*This bug taught me to be **very careful about type conversions** and to **test each component in isolation**."*

**Follow-up if asked:** *"How would you prevent this in the future?"*

*"I'd use stronger typing - make the AST store an `OperatorType` enum, and convert characters to enums during parsing:*
```c
// In parser.y
expr : expr '+' expr  { $$ = create_binop(OP_ADD, $1, $3); }
```
*This way, the compiler enforces consistency between parser and code generator."*

---

## 💡 Three Extension Ideas (Show Deeper Thinking)

### Extension 1: Optimization Passes

**What:** Add optimization passes between TAC generation and output

**Why It's Impressive:**
- Shows understanding of compiler optimization theory
- Demonstrates knowledge of program analysis
- Indicates ability to improve performance

**What You'd Explain:**

*"I'd add three optimization passes:*

**1. Constant Folding & Propagation**
```
// Before:
t1 = 5 + 3
x = t1

// After:
x = 8
```
- Evaluate constant expressions at compile time
- Propagate known values through the program

**2. Dead Code Elimination**
```
// Before:
t1 = x + 5      // t1 never used
y = x + 5       // y is used

// After:
y = x + 5
```
- Remove instructions whose results are never used
- Requires **liveness analysis** - track which variables are "live" at each point

**3. Common Subexpression Elimination**
```
// Before:
t1 = x + y
t2 = x + y      // Duplicate computation

// After:
t1 = x + y
t2 = t1
```
- Reuse results of previously computed expressions
- Requires **available expressions analysis** - track what's already computed

**Implementation:**
- Each pass would be a separate function: `optimize_constants()`, `eliminate_dead_code()`
- Run them in a loop until no more changes (fixed point)
- Add `-O0`, `-O1`, `-O2` flags to control optimization level

**Data Structures:**
- **Control Flow Graph (CFG)**: Nodes are basic blocks, edges are jumps
- **Def-Use Chains**: Track where variables are defined and used
- **Reaching Definitions**: Track which definitions reach each use

**Challenges:**
- Correctness: Must not change program semantics
- Performance: Optimization itself shouldn't take too long
- Interaction: One optimization might enable another

*This would showcase knowledge of **program analysis** and **graph algorithms**."*

---

### Extension 2: x86-64 Assembly Generation

**What:** Add a backend that generates x86-64 assembly from TAC

**Why It's Impressive:**
- Produces actual executable code
- Shows understanding of low-level architecture
- Demonstrates end-to-end compiler knowledge

**What You'd Explain:**

*"I'd add an x86-64 backend with three components:*

**1. Register Allocation**
- Map unlimited TAC temporaries to limited x86 registers (RAX, RBX, RCX, RDX, RSI, RDI, R8-R15)
- Use **graph coloring** algorithm:
  - Build **interference graph**: nodes are temporaries, edges mean they're live at the same time
  - Color graph with k colors (k = number of registers)
  - If coloring fails, **spill** variables to stack

**2. Instruction Selection**
- Map TAC instructions to x86 instructions:
  ```
  // TAC:
  t1 = x + 5
  
  // x86:
  mov rax, [x]      ; Load x into register
  add rax, 5        ; Add 5
  mov [t1], rax     ; Store result
  ```
- Some TAC operations map to multiple x86 instructions
- Some x86 instructions combine multiple TAC operations (e.g., `add rax, [x]`)

**3. Stack Frame Management**
- Generate function prologue/epilogue:
  ```asm
  ; Prologue:
  push rbp
  mov rbp, rsp
  sub rsp, 32       ; Allocate space for locals
  
  ; Function body...
  
  ; Epilogue:
  mov rsp, rbp
  pop rbp
  ret
  ```
- Handle calling conventions (System V ABI for Unix/Linux):
  - First 6 args in registers: RDI, RSI, RDX, RCX, R8, R9
  - Rest on stack
  - Return value in RAX

**Example:**
```c
int add(int a, int b) {
    return a + b;
}
```

```asm
add:
    push rbp
    mov rbp, rsp
    mov eax, edi      ; a is in edi (first arg)
    add eax, esi      ; b is in esi (second arg)
    pop rbp
    ret
```

**Challenges:**
- Register allocation is NP-complete (use heuristics)
- x86 has complex addressing modes
- Floating point uses different registers (XMM0-XMM15)

**Tools:**
- Generate `.s` assembly file
- Assemble with `as -o output.o output.s`
- Link with `ld` or `gcc` to create executable

*This would demonstrate understanding of **computer architecture**, **register allocation**, and **linking**."*

---

### Extension 3: Type Inference (Let Polymorphism)

**What:** Allow omitting type annotations when they can be inferred

**Why It's Impressive:**
- Shows knowledge of advanced type systems
- Demonstrates understanding of constraint solving
- Used in modern languages (Rust, Swift, TypeScript)

**What You'd Explain:**

*"I'd add type inference so you could write:*

```c
// Instead of:
int x = 5;
int y = x + 3;

// Write:
var x = 5;      // Inferred: int
var y = x + 3;  // Inferred: int
```

**Algorithm: Hindley-Milner Type Inference**

**Phase 1: Generate Constraints**
- Walk the AST and generate type constraints:
  ```
  var x = 5;
  // Constraint: type(x) = type(5) = int
  
  var y = x + 3;
  // Constraint: type(y) = type(x + 3)
  // Constraint: type(x) = int (from + operator requirements)
  // Constraint: type(3) = int
  ```

**Phase 2: Unification**
- Solve constraints using **unification algorithm**
- If `type(x) = A` and `type(x) = B`, then `A = B`
- Propagate known types:
  ```
  type(y) = type(x + 3)
  type(x) = int
  type(3) = int
  → type(x + 3) = int
  → type(y) = int
  ```

**Phase 3: Error Reporting**
- If constraints are unsatisfiable, report type error:
  ```c
  var x = 5;
  var y = "hello";
  var z = x + y;    // Error: Can't unify int and string
  ```

**Data Structures:**
- **Type variables**: α, β, γ for unknown types
- **Substitution map**: HashMap<TypeVar, Type>
- **Constraint set**: List<(Type, Type)> of equations to solve

**Example:**
```c
var identity(var x) {
    return x;
}

var a = identity(5);        // a : int
var b = identity("hello");  // b : string
```

*This requires **polymorphic types**: `identity : ∀α. α → α`*

**Implementation:**
- Add `TYPE_VAR` to type system
- Generate fresh type variables for `var` declarations
- Implement `unify(Type a, Type b)` function
- Walk AST to generate constraints
- Solve with substitution

**Challenges:**
- Error messages with type variables confuse users
- Type inference fails for recursive functions without annotations
- Polymorphism requires more complex type system

*This would show knowledge of **constraint solving**, **graph algorithms** (unification), and **programming language theory**."*

---

## 🎯 Quick Tips for the Interview

### Before You Start Programming:
- "Let me make sure I understand the problem correctly..."
- "Are there any constraints I should be aware of?"
- "Let me think through the approach first..."

### While Explaining Your Compiler:
- **Draw diagrams** - AST, symbol table structure, scope chains
- **Use examples** - trace through a small program
- **Mention trade-offs** - why you chose one approach over another
- **Show testing** - mention your test suite

### If You Don't Know Something:
- "I haven't implemented that, but here's how I'd approach it..."
- "That's a great question - let me think through it..."
- "In my current implementation... but I'd optimize it by..."

### Connect to Other Topics:
- "This is similar to how Python implements..."
- "The same algorithm is used in..."
- "This relates to what I learned in my Algorithms course..."

### Show Growth Mindset:
- "If I were starting over, I'd..."
- "One improvement I'd make is..."
- "I learned [X] from encountering [Y] bug..."

---

## 📊 Stats to Memorize

When discussing your project, these numbers are impressive:

- **~2,000 lines** of C code
- **4 compilation phases** (lexer, parser, semantic, codegen)
- **30+ grammar production rules**
- **14 TAC operation types**
- **10 test cases** (5 valid, 5 error)
- **Zero memory leaks** (verified with AddressSanitizer)
- **All tests passing** at time of submission
- **MacOS-compatible** with Homebrew toolchain
- **Professional build system** (Makefile with 10+ targets)

---

## 🚀 Closing Statements

End strong with:

*"This project gave me hands-on experience with parsing algorithms, tree traversal, scope resolution, and memory management in C. It connects directly to my coursework in Data Structures, Algorithms, and Systems Programming. I'm particularly interested in [language design / systems programming / compiler optimization], and I'd love to bring this experience to [company name]."*

Or:

*"Building this compiler from scratch taught me how high-level code becomes machine instructions. It's one thing to use a compiler, but building one gave me deep appreciation for how languages work. I'm excited to apply these concepts to [specific team/project at company]."*

---

**Next:** Review the DSA connections document to tie this project to your coursework!
