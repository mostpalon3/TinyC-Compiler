# TinyC Compiler Test Suite Documentation

## Overview

This test suite validates the TinyC compiler's ability to:
1. **Compile valid programs** and generate correct Three-Address Code (TAC)
2. **Reject invalid programs** with appropriate error messages

Tests are organized into two categories:
- **Valid Tests** (5 tests) - Should compile successfully
- **Error Tests** (5 tests) - Should fail with specific errors

---

## Quick Start

### Run All Tests
```bash
# Make sure compiler is built
make

# Run the test suite
./run_tests.sh
```

### Run Individual Tests
```bash
# Run a specific test
./tinyc tests/test_valid_arithmetic.tc

# Save output to file
./tinyc tests/test_valid_factorial.tc -o output.tac
```

---

## Valid Test Cases

These tests should compile successfully and generate TAC without errors.

### Test 1: Simple Arithmetic Operations
**File:** `tests/test_valid_arithmetic.tc`

**Description:** Tests basic arithmetic operations and variable declarations.

**Source Code:**
```c
int main() {
    int x = 10;
    int y = 20;
    int sum = x + y;
    int diff = x - y;
    int prod = x * y;
    int quot = y / x;
    int mod = y % 3;
    
    int result = (x + y) * (diff - 5);
    
    return result;
}
```

**How to Run:**
```bash
./tinyc tests/test_valid_arithmetic.tc
```

**Expected Output:**
- ✅ Exit code: 0 (success)
- ✅ Phase 1: Parsing completed successfully
- ✅ Phase 2: Semantic analysis completed
- ✅ Phase 3: TAC generation completed
- ✅ TAC should include:
  - Variable assignments (x = 10, y = 20)
  - Arithmetic operations with temporary variables (t1, t2, t3...)
  - Complex expression with multiple temps
  - Return statement

**Sample TAC Output:**
```
  1: x = 10
  2: y = 20
  3: t1 = x + y
  4: sum = t1
  5: t2 = x - y
  6: diff = t2
  7: t3 = x * y
  8: prod = t3
  9: t4 = y / x
 10: quot = t4
 11: t5 = y % 3
 12: mod = t5
 13: t6 = x + y
 14: t7 = diff - 5
 15: t8 = t6 * t7
 16: result = t8
 17: return result
```

---

### Test 2: Nested If-Else Statements
**File:** `tests/test_valid_nested_if.tc`

**Description:** Tests nested conditional statements with proper control flow.

**Source Code:**
```c
int main() {
    int x = 10;
    int y = 20;
    int result = 0;
    
    if (x < y) {
        if (x > 5) {
            result = 1;
        } else {
            result = 2;
        }
    } else {
        if (y > 15) {
            result = 3;
        } else {
            result = 4;
        }
    }
    
    return result;
}
```

**How to Run:**
```bash
./tinyc tests/test_valid_nested_if.tc
```

**Expected Output:**
- ✅ Exit code: 0 (success)
- ✅ Multiple labels generated (L1, L2, L3, L4, L5, L6, L7, L8)
- ✅ IF_FALSE instructions for condition checking
- ✅ GOTO instructions for control flow
- ✅ Proper nesting of conditional blocks

**Sample TAC Output:**
```
  1: x = 10
  2: y = 20
  3: result = 0
  4: t1 = x < y
  5: IF_FALSE t1 GOTO L2
  6: t2 = x > 5
  7: IF_FALSE t2 GOTO L1
  8: result = 1
  9: GOTO L3
 10: L1:
 11: result = 2
 12: L3:
 13: GOTO L4
 14: L2:
 15: t3 = y > 15
 16: IF_FALSE t3 GOTO L5
 17: result = 3
 18: GOTO L6
 19: L5:
 20: result = 4
 21: L6:
 22: L4:
 23: return result
```

---

### Test 3: While Loop with Counter
**File:** `tests/test_valid_while.tc`

**Description:** Tests while loop with condition checking and loop body.

**Source Code:**
```c
int main() {
    int counter = 0;
    int sum = 0;
    
    while (counter < 10) {
        sum = sum + counter;
        counter = counter + 1;
    }
    
    return sum;
}
```

**How to Run:**
```bash
./tinyc tests/test_valid_while.tc
```

**Expected Output:**
- ✅ Exit code: 0 (success)
- ✅ Loop entry label (L1)
- ✅ Loop exit label (L2)
- ✅ Condition check with IF_FALSE
- ✅ GOTO back to loop start
- ✅ Loop body with counter increment

**Sample TAC Output:**
```
  1: counter = 0
  2: sum = 0
  3: L1:
  4: t1 = counter < 10
  5: IF_FALSE t1 GOTO L2
  6: t2 = sum + counter
  7: sum = t2
  8: t3 = counter + 1
  9: counter = t3
 10: GOTO L1
 11: L2:
 12: return sum
```

---

### Test 4: Function with Parameters
**File:** `tests/test_valid_function.tc`

**Description:** Tests function definitions, parameters, and function calls.

**Source Code:**
```c
int add(int a, int b) {
    int result = a + b;
    return result;
}

int multiply(int x, int y) {
    return x * y;
}

int main() {
    int sum = add(5, 10);
    int product = multiply(sum, 2);
    return product;
}
```

**How to Run:**
```bash
./tinyc tests/test_valid_function.tc
```

**Expected Output:**
- ✅ Exit code: 0 (success)
- ✅ BEGIN FUNCTION and END FUNCTION markers
- ✅ PARAM instructions for arguments
- ✅ CALL instructions for function invocation
- ✅ Return value assignment

**Sample TAC Output:**
```
  1: BEGIN FUNCTION add
  2: t1 = a + b
  3: result = t1
  4: return result
  5: END FUNCTION add
  6: BEGIN FUNCTION multiply
  7: t2 = x * y
  8: return t2
  9: END FUNCTION multiply
 10: BEGIN FUNCTION main
 11: PARAM 5
 12: PARAM 10
 13: t3 = CALL add
 14: sum = t3
 15: PARAM sum
 16: PARAM 2
 17: t4 = CALL multiply
 18: product = t4
 19: return product
 20: END FUNCTION main
```

---

### Test 5: Recursive Factorial Function
**File:** `tests/test_valid_factorial.tc`

**Description:** Tests recursive function calls.

**Source Code:**
```c
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main() {
    int result = factorial(5);
    return result;
}
```

**How to Run:**
```bash
./tinyc tests/test_valid_factorial.tc
```

**Expected Output:**
- ✅ Exit code: 0 (success)
- ✅ Recursive CALL to factorial within factorial
- ✅ Conditional return for base case
- ✅ Arithmetic with recursive call result

**Sample TAC Output:**
```
  1: BEGIN FUNCTION factorial
  2: t1 = n <= 1
  3: IF_FALSE t1 GOTO L1
  4: return 1
  5: L1:
  6: t2 = n - 1
  7: PARAM t2
  8: t3 = CALL factorial
  9: t4 = n * t3
 10: return t4
 11: END FUNCTION factorial
 12: BEGIN FUNCTION main
 13: PARAM 5
 14: t5 = CALL factorial
 15: result = t5
 16: return result
 17: END FUNCTION main
```

---

## Error Test Cases

These tests contain errors and should be rejected by the compiler with appropriate error messages.

### Test 6: Undeclared Variable
**File:** `tests/test_error_undeclared.tc`

**Description:** Uses a variable without declaration.

**Source Code:**
```c
int main() {
    int x = 10;
    int y = x + undeclared_var;  // ERROR
    return y;
}
```

**How to Run:**
```bash
./tinyc tests/test_error_undeclared.tc
```

**Expected Output:**
- ❌ Exit code: 1 (failure)
- ❌ Error message containing: "Undeclared identifier" or "undeclared_var"
- ❌ Semantic analysis should fail

**Sample Error Message:**
```
[2/4] Semantic Analysis...
Error: Undeclared identifier 'undeclared_var'
✗ Semantic analysis failed
```

---

### Test 7: Variable Redeclaration
**File:** `tests/test_error_redecl.tc`

**Description:** Declares the same variable twice in the same scope.

**Source Code:**
```c
int main() {
    int x = 10;
    int x = 20;  // ERROR
    return x;
}
```

**How to Run:**
```bash
./tinyc tests/test_error_redecl.tc
```

**Expected Output:**
- ❌ Exit code: 1 (failure)
- ❌ Error message containing: "Redeclaration" or "already declared"
- ❌ Semantic analysis should fail

**Sample Error Message:**
```
[2/4] Semantic Analysis...
Semantic error: Redeclaration of 'x' in same scope
✗ Semantic analysis failed
```

---

### Test 8: Argument Count Mismatch
**File:** `tests/test_error_typemismatch.tc`

**Description:** Calls function with wrong number of arguments.

**Source Code:**
```c
int add(int a, int b) {
    return a + b;
}

int main() {
    int result = add(5, 10, 15);  // ERROR: 3 args instead of 2
    return result;
}
```

**How to Run:**
```bash
./tinyc tests/test_error_typemismatch.tc
```

**Expected Output:**
- ❌ Exit code: 1 (failure)
- ❌ Error message about argument count mismatch
- ❌ Semantic analysis should fail

**Sample Error Message:**
```
[2/4] Semantic Analysis...
Semantic error: Function 'add' expects 2 arguments but 3 given
✗ Semantic analysis failed
```

---

### Test 9: Missing Semicolon
**File:** `tests/test_error_syntax_semicolon.tc`

**Description:** Syntax error due to missing semicolon.

**Source Code:**
```c
int main() {
    int x = 10     // ERROR: missing semicolon
    int y = 20;
    return x + y;
}
```

**How to Run:**
```bash
./tinyc tests/test_error_syntax_semicolon.tc
```

**Expected Output:**
- ❌ Exit code: 1 (failure)
- ❌ Syntax error during parsing
- ❌ Error message with line number

**Sample Error Message:**
```
[1/4] Lexical & Syntax Analysis...
Syntax error at line 3
✗ Parsing failed
```

---

### Test 10: Mismatched Braces
**File:** `tests/test_error_syntax_brace.tc`

**Description:** Syntax error due to missing closing brace.

**Source Code:**
```c
int main() {
    int x = 10;
    if (x > 5) {
        int y = 20;
    // ERROR: missing closing brace for main
```

**How to Run:**
```bash
./tinyc tests/test_error_syntax_brace.tc
```

**Expected Output:**
- ❌ Exit code: 1 (failure)
- ❌ Syntax error about unexpected end of file or missing '}'
- ❌ Parsing should fail

**Sample Error Message:**
```
[1/4] Lexical & Syntax Analysis...
Syntax error: unexpected end of file, expecting '}'
✗ Parsing failed
```

---

## Test Runner Script

### Usage

**Run all tests:**
```bash
./run_tests.sh
```

**Expected Output:**
```
╔════════════════════════════════════════════════════════════╗
║          TinyC Compiler Test Suite Runner                 ║
╚════════════════════════════════════════════════════════════╝

════════════════════════════════════════════════════════════
Valid Test Cases (should compile successfully)
════════════════════════════════════════════════════════════

✓ PASS - test_valid_arithmetic
✓ PASS - test_valid_nested_if
✓ PASS - test_valid_while
✓ PASS - test_valid_function
✓ PASS - test_valid_factorial

════════════════════════════════════════════════════════════
Error Test Cases (should be rejected)
════════════════════════════════════════════════════════════

✓ PASS - test_error_undeclared (correctly rejected)
✓ PASS - test_error_redecl (correctly rejected)
✓ PASS - test_error_typemismatch (correctly rejected)
✓ PASS - test_error_syntax_semicolon (correctly rejected)
✓ PASS - test_error_syntax_brace (correctly rejected)

╔════════════════════════════════════════════════════════════╗
║                      Test Summary                          ║
╚════════════════════════════════════════════════════════════╝

  Total Tests:    10
  Passed:         10
  Failed:         0

╔════════════════════════════════════════════════════════════╗
║              ✅ All Tests Passed! ✅                       ║
╚════════════════════════════════════════════════════════════╝
```

### Script Features

1. **Color-coded output**
   - 🟢 Green for passing tests
   - 🔴 Red for failing tests
   - 🔵 Blue for section headers
   - 🟡 Yellow for error details

2. **Automatic validation**
   - Valid tests must exit with code 0
   - Error tests must exit with non-zero code
   - Shows actual vs expected behavior on failure

3. **Summary statistics**
   - Total test count
   - Number passed
   - Number failed
   - Overall pass/fail status

4. **Exit codes**
   - Returns 0 if all tests pass
   - Returns 1 if any test fails
   - Useful for CI/CD integration

---

## Adding New Tests

### Adding a Valid Test

1. Create test file in `tests/` directory:
   ```bash
   vim tests/test_valid_myfeature.tc
   ```

2. Write TinyC code that should compile successfully

3. Add to `run_tests.sh` in the "Valid Test Cases" section:
   ```bash
   run_test "tests/test_valid_myfeature.tc" 1
   ```

### Adding an Error Test

1. Create test file in `tests/` directory:
   ```bash
   vim tests/test_error_myerror.tc
   ```

2. Write TinyC code with intentional error

3. Add comment explaining expected error

4. Add to `run_tests.sh` in the "Error Test Cases" section:
   ```bash
   run_test "tests/test_error_myerror.tc" 0
   ```

---

## Interpreting Test Results

### When a Valid Test Fails

If a valid test fails (expected success but got error):

1. **Check the error message** shown by test runner
2. **Run the test manually** to see full output:
   ```bash
   ./tinyc tests/test_valid_xxx.tc
   ```
3. **Common issues:**
   - Syntax not supported yet
   - Semantic analysis too strict
   - Bug in code generation

### When an Error Test Fails

If an error test fails (expected error but compiled successfully):

1. **The compiler accepted invalid code** it should reject
2. **This indicates missing error checking**
3. **Action:** Add validation in semantic analysis phase

### Debugging Failed Tests

```bash
# Run specific test with full output
./tinyc tests/test_valid_arithmetic.tc

# Save TAC to file for inspection
./tinyc tests/test_valid_factorial.tc -o output.tac
cat output.tac

# Use debugger
make debug
lldb ./tinyc
(lldb) b semantic.c:150
(lldb) run tests/test_error_undeclared.tc
```

---

## Integration with Makefile

You can add a test target to your Makefile:

```makefile
# Add to Makefile
test-suite:
	@echo "Running comprehensive test suite..."
	./run_tests.sh
```

Then run with:
```bash
make test-suite
```

---

## Test Coverage

### Lexical/Syntax Coverage
- ✅ Variable declarations
- ✅ Arithmetic expressions
- ✅ Conditional statements (if/else)
- ✅ Loop statements (while)
- ✅ Function definitions
- ✅ Function calls
- ✅ Return statements
- ✅ Missing semicolons
- ✅ Mismatched braces

### Semantic Coverage
- ✅ Undeclared identifiers
- ✅ Redeclared identifiers
- ✅ Function argument checking
- ✅ Type consistency (basic)

### Code Generation Coverage
- ✅ Simple expressions
- ✅ Complex nested expressions
- ✅ Conditional control flow
- ✅ Loop control flow
- ✅ Function calls with parameters
- ✅ Recursive function calls

---

## Summary

**Total Tests:** 10
- **Valid Tests:** 5
- **Error Tests:** 5

**How to Use:**
1. Build compiler: `make`
2. Run all tests: `./run_tests.sh`
3. Run individual test: `./tinyc tests/test_xxx.tc`
4. Check this document for expected outputs

**All tests should pass for a correct implementation!** ✅
