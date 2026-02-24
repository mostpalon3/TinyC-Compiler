# TinyC Compiler - Data Structures & Algorithms Analysis

## Overview

This document connects the TinyC compiler implementation to fundamental Data Structures and Algorithms (DSA) concepts taught in computer science courses. Use this to discuss how your compiler demonstrates mastery of core CS concepts.

---

## 🌳 Trees

### 1. Abstract Syntax Tree (AST)

**Where Used:** Core data structure representing program structure after parsing

**Type:** N-ary tree (each node can have 0 to N children)

**Implementation:**
```c
typedef struct ASTNode {
    NodeType type;           // Internal node label
    union {
        char *identifier;
        int number;
        char op;
    } data;                  // Node data
    int child_count;
    struct ASTNode *children[10];  // Array of child pointers
} ASTNode;
```

**Applications in Compiler:**

1. **Tree Construction** (Parser Phase)
   - Bottom-up construction using shift-reduce parsing
   - Each grammar rule creates a parent node with children
   - Example: `expr + expr` creates binary operator node with 2 children

2. **Tree Traversal** (Semantic & Codegen Phases)
   - **Post-order traversal** for code generation (children before parent)
   - **Pre-order traversal** for semantic analysis (parent before children)
   - Recursive descent pattern:
   ```c
   void traverse(ASTNode *node) {
       if (!node) return;
       // Visit node
       for (int i = 0; i < node->child_count; i++) {
           traverse(node->children[i]);  // Recurse
       }
   }
   ```

3. **Tree Destruction** (Memory Management)
   - Post-order traversal to free children before parent
   - Prevents use-after-free errors
   ```c
   void free_ast(ASTNode *node) {
       for (int i = 0; i < node->child_count; i++) {
           free_ast(node->children[i]);  // Free children first
       }
       free(node);  // Then free parent
   }
   ```

**Complexity:**
- Construction: O(n) time, O(h) space where h = tree height
- Traversal: O(n) time, O(h) space (recursion stack)
- Memory: O(n) nodes

**Connection to DSA:**
- Binary tree traversals (inorder, preorder, postorder)
- Expression trees
- Tree height and depth
- Leaf nodes vs internal nodes

---

### 2. Parse Tree (Implicit in Parser)

**Where Used:** Bison parser internally maintains parse tree during shift-reduce

**Type:** Derivation tree showing grammar rule applications

**How It Works:**
- Parser stack maintains partial parse trees
- Shift: Add leaf (token) to tree
- Reduce: Combine trees into larger tree using grammar rule
- Final result: Complete parse tree (or AST)

**Not Explicitly Stored:** We build AST directly, skipping intermediate parse tree

**Connection to DSA:**
- Relationship between trees and grammars
- Context-free language parsing
- Tree transformations

---

## 📚 Stacks

### 1. Parser Stack (Bison/YACC)

**Where Used:** Shift-reduce parsing algorithm

**Type:** Stack of (state, value) pairs

**How It Works:**
```
Input: int x = 5 ;
Stack operations:

Stack: []
Input: [int, x, =, 5, ;]
Action: Shift int
Stack: [int]

Input: [x, =, 5, ;]
Action: Reduce by rule "type_spec -> INT"
Stack: [type_spec]

Input: [x, =, 5, ;]
Action: Shift x
Stack: [type_spec, x]

... continues ...
```

**Complexity:**
- Time: O(n) where n = input length
- Space: O(n) worst case

**Connection to DSA:**
- Stack operations (push/pop)
- Expression evaluation
- Balanced parentheses checking
- Infix to postfix conversion

---

### 2. Scope Stack (Symbol Table)

**Where Used:** Tracking nested scopes in semantic analysis

**Type:** Implicit stack using `current_scope` counter

**How It Works:**
```c
current_scope = 0;  // Global scope

push_scope();       // Enter function
current_scope = 1;

push_scope();       // Enter block
current_scope = 2;

pop_scope();        // Exit block
current_scope = 1;

pop_scope();        // Exit function
current_scope = 0;
```

**Lookup Algorithm:**
```c
// Search from current scope down to global (stack top to bottom)
for (scope = current_scope; scope >= 0; scope--) {
    // Look for symbol in this scope
}
```

**Connection to DSA:**
- Stack-based scope management
- Nested structures
- Lexical scoping = stack discipline
- LIFO (Last In First Out) scope rules

---

### 3. Recursion Call Stack (Code Generation)

**Where Used:** Recursive descent in `gen_expr()`, `gen_stmt()`

**Type:** System call stack (implicit)

**Example:**
```c
gen_expr(node: x + (y * 3))
  ├─ gen_expr(node: x)          // Left child
  │    └─ return "x"
  ├─ gen_expr(node: y * 3)      // Right child
  │    ├─ gen_expr(node: y)
  │    │    └─ return "y"
  │    ├─ gen_expr(node: 3)
  │    │    └─ return "3"
  │    └─ emit: t1 = y * 3
  │    └─ return "t1"
  └─ emit: t2 = x + t1
  └─ return "t2"
```

**Complexity:**
- Space: O(h) where h = AST height
- Time: O(n) total recursive calls

**Connection to DSA:**
- Recursion and call stacks
- Divide and conquer
- Tree recursion
- Tail recursion optimization

---

## 📋 Arrays

### 1. Symbol Table

**Where Used:** Storing symbol information

**Type:** Dynamic array (or static array with fixed capacity)

**Implementation:**
```c
typedef struct {
    Symbol symbols[MAX_SYMBOLS];  // Fixed-size array
    int symbol_count;              // Current size
    int current_scope;
} SymbolTable;
```

**Operations:**
- **Insert:** O(1) amortized (just increment counter)
  ```c
  symbols[symbol_count++] = new_symbol;
  ```

- **Lookup:** O(n) linear search
  ```c
  for (int i = 0; i < symbol_count; i++) {
      if (strcmp(symbols[i].name, name) == 0) return &symbols[i];
  }
  ```

- **Delete (pop scope):** O(n) to filter out symbols
  ```c
  for (int i = 0; i < symbol_count; i++) {
      if (symbols[i].scope == current_scope) {
          // Remove by shifting
      }
  }
  ```

**Connection to DSA:**
- Array operations
- Linear search
- Dynamic arrays (vector/ArrayList concept)
- Array compaction

---

### 2. Child Array in AST Nodes

**Where Used:** Storing children in AST nodes

**Type:** Fixed-size array

**Implementation:**
```c
ASTNode *children[10];  // Maximum 10 children
int child_count;
```

**Operations:**
- **Add child:** O(1)
- **Access child:** O(1) by index
- **Iterate children:** O(k) where k = child_count

**Connection to DSA:**
- Array-based tree representation
- Trade-off: fixed size vs dynamic allocation

---

## 🔗 Linked Lists

### 1. TAC Instruction List

**Where Used:** Storing generated Three-Address Code instructions

**Type:** Singly linked list

**Implementation:**
```c
typedef struct TACInstruction {
    char *result;
    char *arg1;
    char *arg2;
    TACOp op;
    struct TACInstruction *next;  // Link to next instruction
} TACInstruction;

typedef struct {
    TACInstruction *head;  // First instruction
    TACInstruction *tail;  // Last instruction (for O(1) append)
} TACCode;
```

**Operations:**

1. **Append (emit):** O(1) using tail pointer
   ```c
   void emit(TACCode *code, ...) {
       TACInstruction *instr = malloc(sizeof(TACInstruction));
       // ... fill instr ...
       
       if (!code->head) {
           code->head = instr;
           code->tail = instr;
       } else {
           code->tail->next = instr;
           code->tail = instr;
       }
   }
   ```

2. **Traverse (print):** O(n)
   ```c
   TACInstruction *curr = code->head;
   while (curr) {
       print_instruction(curr);
       curr = curr->next;
   }
   ```

3. **Free entire list:** O(n)
   ```c
   TACInstruction *curr = code->head;
   while (curr) {
       TACInstruction *next = curr->next;
       free(curr);
       curr = next;
   }
   ```

**Why Linked List?**
- Don't know final size ahead of time
- Only append at end (no insertion in middle)
- Linear traversal for printing
- Easy to free all instructions

**Connection to DSA:**
- Singly linked list operations
- Maintaining head and tail pointers
- List traversal
- Memory management with linked structures

---

## #️⃣ Hash Tables (Mentioned as Optimization)

### Optimized Symbol Table (Not Implemented, but Discussed)

**Current:** Linear search O(n)
**Optimized:** Hash table O(1) average case

**How It Would Work:**

```c
typedef struct HashNode {
    char *key;                // Symbol name
    Symbol *value;            // Symbol data
    struct HashNode *next;    // Chaining for collisions
} HashNode;

typedef struct {
    HashNode **buckets;       // Array of bucket heads
    int num_buckets;
} HashTable;
```

**Hash Function:**
```c
unsigned int hash(const char *str) {
    unsigned int hash = 5381;
    while (*str) {
        hash = ((hash << 5) + hash) + *str++;  // hash * 33 + c
    }
    return hash;
}
```

**Lookup:**
```c
Symbol* lookup(HashTable *table, const char *name) {
    unsigned int index = hash(name) % table->num_buckets;
    HashNode *node = table->buckets[index];
    
    while (node) {  // Search chain
        if (strcmp(node->key, name) == 0) {
            return node->value;
        }
        node = node->next;
    }
    return NULL;
}
```

**Complexity:**
- Average case: O(1)
- Worst case: O(n) if all keys hash to same bucket
- Load factor: n / num_buckets should be < 1

**Connection to DSA:**
- Hash functions
- Collision resolution (chaining vs open addressing)
- Load factor and rehashing
- Average vs worst case analysis

---

## 📊 Graphs (Mentioned for Optimizations)

### Control Flow Graph (CFG) - Not Implemented

**What:** Graph representing control flow in a function

**Structure:**
- **Nodes:** Basic blocks (sequences of instructions with no branches)
- **Edges:** Control flow transfers (jumps, branches, fall-through)

**Example:**
```c
if (x > 5) {
    y = 1;
} else {
    y = 2;
}
z = y + 3;
```

**CFG:**
```
    [Entry]
       |
   [if x > 5]
     /    \
  [y=1]  [y=2]
     \    /
    [z=y+3]
       |
    [Exit]
```

**Applications:**
1. **Liveness Analysis:** Which variables are "live" at each point?
2. **Reaching Definitions:** Which definitions reach each use?
3. **Dominators:** Which blocks must execute before a given block?

**Algorithms:**
- **DFS/BFS:** Traverse CFG to find reachable code
- **Topological Sort:** Order blocks for single-pass analysis
- **Strongly Connected Components:** Find loops

**Connection to DSA:**
- Graph representation (adjacency list)
- Graph traversal (DFS, BFS)
- Directed graphs
- Cycle detection

---

### Register Interference Graph - Not Implemented

**What:** Graph representing which temporaries are live simultaneously

**Structure:**
- **Nodes:** Temporary variables (t1, t2, t3...)
- **Edges:** Two temporaries interfere (both live at same time)

**Used For:** Register allocation via graph coloring

**Algorithm:**
1. Build interference graph
2. Color graph with k colors (k = number of registers)
3. If coloring succeeds: map colors to registers
4. If fails: spill some variables to memory

**Complexity:**
- Building graph: O(n²) where n = temporaries
- Graph coloring: NP-complete (use heuristics)
- Greedy coloring: O(n + e) where e = edges

**Connection to DSA:**
- Graph coloring
- Greedy algorithms
- NP-completeness
- Heuristics for hard problems

---

## 🔤 Strings

### String Manipulation

**Where Used:** Throughout compiler

**Operations:**

1. **strdup()** - Duplicate string
   ```c
   char *name = strdup(yytext);  // Allocate and copy
   ```
   - Time: O(n) where n = string length
   - Space: O(n)

2. **strcmp()** - Compare strings
   ```c
   if (strcmp(sym->name, name) == 0) { /* found */ }
   ```
   - Time: O(min(n, m)) where n, m = string lengths
   - Best case: O(1) if first char differs

3. **snprintf()** - Format string
   ```c
   snprintf(temp, 20, "t%d", ++temp_count);
   ```
   - Time: O(n) where n = output length

**Memory Management:**
- All strdup'd strings must be free'd
- Common source of memory leaks
- Ownership: Who is responsible for freeing?

**Connection to DSA:**
- String operations
- String comparison algorithms
- Dynamic memory allocation
- String hashing

---

## 🔢 Algorithms Summary

### 1. Tree Traversal

**Algorithm:** Recursive depth-first traversal

**Pseudocode:**
```
function traverse(node):
    if node is null:
        return
    
    // Pre-order: visit(node)
    
    for each child in node.children:
        traverse(child)
    
    // Post-order: visit(node)
```

**Complexity:**
- Time: O(n) visits each node once
- Space: O(h) recursion depth

**Used In:**
- AST traversal for semantic analysis
- AST traversal for code generation
- AST freeing

---

### 2. Linear Search

**Algorithm:** Sequential search through array

**Pseudocode:**
```
function search(array, key):
    for i = 0 to array.length - 1:
        if array[i].name == key:
            return array[i]
    return null
```

**Complexity:**
- Best case: O(1) - found at start
- Worst case: O(n) - found at end or not found
- Average case: O(n/2) = O(n)

**Used In:**
- Symbol table lookup
- Finding symbols in scope

**Optimization:** Use hash table for O(1) average case

---

### 3. Shift-Reduce Parsing

**Algorithm:** LR parsing (Look ahead, Left-to-right, Rightmost derivation)

**Pseudocode:**
```
stack = []
while input not empty:
    if should_shift():
        stack.push(input.next())
    else:
        rhs = stack.pop(rule.length)
        lhs = reduce(rhs, rule)
        stack.push(lhs)
```

**Complexity:**
- Time: O(n) where n = input length
- Space: O(n) for stack

**Used In:**
- Bison parser
- Building AST from tokens

---

### 4. Recursive Descent

**Algorithm:** Top-down parsing using recursive functions

**Pseudocode:**
```
function parse_expr():
    left = parse_term()
    if current_token == '+':
        consume('+')
        right = parse_expr()
        return create_binop(left, right)
    return left
```

**Complexity:**
- Time: O(n) for each node
- Space: O(h) recursion depth

**Used In:**
- Hand-written parsers (alternative to Bison)
- Code generation (recursive descent on AST)

---

## 🎓 Course Connections

### Data Structures Course

| Topic | Where in Compiler | Implementation |
|-------|-------------------|----------------|
| Trees | AST | N-ary tree with array of children |
| Binary Trees | Expression trees | Binary operators have 2 children |
| Tree Traversals | AST walk | Pre-order, post-order |
| Linked Lists | TAC list | Singly linked list with tail pointer |
| Stacks | Parsing, Scopes | Implicit (recursion, scope counter) |
| Arrays | Symbol table | Fixed-size array |
| Hash Tables | Optimization* | Discussed but not implemented |

*Note: Your implementation uses arrays; hash tables are an optimization you'd add

---

### Algorithms Course

| Topic | Where in Compiler | Algorithm |
|-------|-------------------|-----------|
| Recursion | AST traversal | Recursive descent |
| Divide & Conquer | Expression evaluation | Split into subexpressions |
| Greedy | Parsing | Shift/reduce decisions |
| Graph Algorithms* | CFG, Register allocation* | DFS, graph coloring |
| String Algorithms | Symbol lookup | strcmp, linear search |
| Complexity Analysis | All operations | Big-O analysis |

*Note: CFG and register allocation are optimizations not implemented

---

### Theory of Computation Course

| Topic | Where in Compiler | Concept |
|-------|-------------------|---------|
| Regular Languages | Lexer | Tokenization via regex |
| Finite Automata | Lexer | Flex generates DFA |
| Context-Free Grammars | Parser | Grammar rules in Bison |
| Pushdown Automata | Parser | Parser uses stack (PDA) |
| Parse Trees | Parsing | Derivation trees |
| Ambiguity | Dangling else | Grammar resolution |

---

### Systems Programming Course

| Topic | Where in Compiler | Implementation |
|-------|-------------------|----------------|
| Memory Management | Entire project | malloc/free, leak detection |
| Pointers | Data structures | Linked lists, trees |
| Structs | All modules | ASTNode, Symbol, etc. |
| File I/O | main.c | fopen, fread |
| Building Projects | Makefile | Compilation, linking |
| Debugging | AddressSanitizer | Memory debugging |

---

## 📈 Complexity Analysis Summary

### Space Complexity

| Component | Space | Reason |
|-----------|-------|--------|
| AST | O(n) | One node per source construct |
| Symbol Table | O(s) | One entry per symbol |
| TAC List | O(n) | Proportional to source size |
| Parser Stack | O(h) | Height of parse tree |
| Recursion Stack | O(h) | Height of AST |

**Overall:** O(n) where n = source code size

---

### Time Complexity

| Operation | Time | Can Optimize To |
|-----------|------|-----------------|
| Lexing | O(n) | - |
| Parsing | O(n) | - |
| Symbol Insert | O(1) | - |
| Symbol Lookup | O(s) | O(1) with hash table |
| AST Traversal | O(n) | - |
| TAC Generation | O(n) | - |
| TAC Printing | O(n) | - |

**Overall Compilation:** O(n) where n = source code size (linear in input)

**Bottleneck:** Symbol table lookup is O(s) per lookup, O(n×s) total

**Optimization:** Hash table lookup → O(1) per lookup, O(n) total

---

## 💼 Interview Soundbites

**When asked about data structures:**
> "The compiler uses several key data structures: an N-ary tree for the AST, a linked list for the TAC instruction sequence, an array-based symbol table with scope tracking, and implicit stacks for parsing and recursion. Each choice was made based on the access patterns - for example, we only append to the TAC list, so a linked list with a tail pointer gives us O(1) appends."

**When asked about algorithms:**
> "The core algorithms are recursive tree traversal for code generation, linear search for symbol lookup, and shift-reduce parsing for building the AST. I analyzed the complexity of each component - symbol lookup is currently O(n), which I'd optimize to O(1) with a hash table in production."

**When asked about trade-offs:**
> "I chose simplicity over performance for the symbol table. An array with linear search is O(n) but simple to implement and debug. For a production compiler, I'd use a hash table per scope for O(1) lookup, but that adds complexity with hash collisions and memory management. For a teaching compiler with small programs, linear search is fine."

**When asked about optimization:**
> "The symbol table lookup is the performance bottleneck at O(n). I'd fix this with a hash table using chaining for collisions, which would reduce lookup to O(1) average case. I'd also add a Control Flow Graph for optimization passes like dead code elimination and constant propagation, which would use graph algorithms like DFS for traversal."

---

## ✅ Key Takeaways

1. **Trees are central:** AST is the core data structure
2. **Stacks everywhere:** Parsing, scopes, recursion all use stacks
3. **Trade-offs matter:** Simple linear search vs complex hash table
4. **Complexity analysis:** Can explain time/space for every operation
5. **Optimization opportunities:** Know what you'd improve (hash tables, CFG, register allocation)
6. **Real-world connections:** Same algorithms as production compilers (GCC, LLVM)

**This compiler demonstrates mastery of fundamental DSA concepts in a real-world application!**
