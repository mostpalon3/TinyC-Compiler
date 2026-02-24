# TinyC Compiler Test Suite - Quick Reference

## 🎯 Test Suite Summary

**Total Tests:** 10 (5 valid + 5 error)
**Status:** ✅ All tests passing

---

## 📦 Files Created

### Test Files (tests/)
```
Valid Tests:
├── test_valid_arithmetic.tc      - Basic arithmetic operations
├── test_valid_nested_if.tc       - Nested if-else statements
├── test_valid_while.tc           - While loop with counter
├── test_valid_function.tc        - Functions with parameters
└── test_valid_factorial.tc       - Recursive factorial

Error Tests:
├── test_error_undeclared.tc      - Undeclared variable
├── test_error_redecl.tc          - Variable redeclaration
├── test_error_typemismatch.tc    - Function argument mismatch
├── test_error_syntax_semicolon.tc - Missing semicolon
└── test_error_syntax_brace.tc    - Mismatched braces
```

### Support Files
```
run_tests.sh       - Automated test runner script (executable)
TEST_SUITE.md      - Complete documentation with expected outputs
```

---

## 🚀 Quick Start

### Run All Tests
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

  Total Tests:    10
  Passed:         10
  Failed:         0

╔════════════════════════════════════════════════════════════╗
║              ✅ All Tests Passed! ✅                       ║
╚════════════════════════════════════════════════════════════╝
```

---

## 📝 Running Individual Tests

### Valid Program Example
```bash
./tinyc tests/test_valid_factorial.tc
```

**Output:**
```
=== THREE-ADDRESS CODE ===

  1: BEGIN FUNCTION factorial
  2: if_false t1 goto L1
  3: return 1
  4: L1:
  5: t2 = n - 1
  6: param t2
  7: t3 = call factorial, 1
  8: t4 = n * t3
  9: return t4
 10: END FUNCTION factorial

 11: BEGIN FUNCTION main
 12: param 5
 13: t5 = call factorial, 1
 14: result = t5
 15: return result
 16: END FUNCTION main

╔════════════════════════════════════════════════════════════╗
║              ✅ Compilation Successful!                    ║
╚════════════════════════════════════════════════════════════╝
```

### Error Detection Example
```bash
./tinyc tests/test_error_undeclared.tc
```

**Output:**
```
[ 2/4 ] Semantic Analysis...

Semantic Analysis Complete:
  Errors: 3
  Warnings: 0

❌ Semantic analysis failed with 3 error(s)
```

---

## 🔍 Test Categories

### ✅ Valid Tests (Should Pass)

| Test | Feature Tested | Lines of TAC |
|------|---------------|--------------|
| test_valid_arithmetic | Basic arithmetic (+, -, *, /) | ~15 |
| test_valid_nested_if | Nested conditionals with labels | ~23 |
| test_valid_while | Loop with counter | ~12 |
| test_valid_function | Function calls & parameters | ~20 |
| test_valid_factorial | Recursive functions | ~16 |

### ❌ Error Tests (Should Fail)

| Test | Error Type | Phase |
|------|-----------|-------|
| test_error_undeclared | Semantic | Analysis |
| test_error_redecl | Semantic | Analysis |
| test_error_typemismatch | Semantic | Analysis |
| test_error_syntax_semicolon | Syntax | Parsing |
| test_error_syntax_brace | Syntax | Parsing |

---

## 💡 Usage Examples

### Save TAC to File
```bash
./tinyc tests/test_valid_function.tc -o function.tac
cat function.tac
```

### Run with Make
```bash
make run FILE=tests/test_valid_while.tc
```

### Debug a Test
```bash
make debug
lldb ./tinyc
(lldb) b codegen.c:150
(lldb) run tests/test_valid_factorial.tc
```

### Check for Memory Leaks
```bash
make memcheck FILE=tests/test_valid_nested_if.tc
```

---

## 📊 Test Coverage

### Language Features Covered
- ✅ Variable declarations
- ✅ Arithmetic expressions (+, -, *, /)
- ✅ Relational operators (<, >, <=, >=, ==, !=)
- ✅ Logical operators (&&, ||, !)
- ✅ If-else statements (including nested)
- ✅ While loops
- ✅ Function definitions
- ✅ Function calls with parameters
- ✅ Return statements
- ✅ Recursive functions

### Error Detection Covered
- ✅ Undeclared identifiers
- ✅ Redeclared identifiers in same scope
- ✅ Function argument count mismatch
- ✅ Missing semicolons
- ✅ Mismatched braces
- ✅ Syntax errors

---

## 🛠️ Test Runner Features

### Command Line Options
```bash
./run_tests.sh              # Run all tests
```

### Color-Coded Output
- 🟢 **Green** = Test passed
- 🔴 **Red** = Test failed
- 🔵 **Blue** = Section headers
- 🟡 **Yellow** = Error details

### What It Checks
1. **Valid tests**: Exit code must be 0 (success)
2. **Error tests**: Exit code must be non-zero (failure)
3. Shows actual vs expected on failure
4. Displays detailed error messages
5. Provides summary statistics

---

## 📚 Documentation

**Full documentation:** [TEST_SUITE.md](TEST_SUITE.md)

Includes:
- Complete source code for each test
- Expected TAC output for valid tests
- Expected error messages for error tests
- Line-by-line explanation
- How to add new tests

---

## 🔧 Important Notes

### TinyC Grammar Restrictions
⚠️ **Variables must be declared separately from initialization:**

❌ **Wrong:**
```c
int x = 10;  // Not supported!
```

✅ **Correct:**
```c
int x;
x = 10;
```

### Supported Operators
- Arithmetic: `+`, `-`, `*`, `/`
- Relational: `<`, `>`, `<=`, `>=`, `==`, `!=`
- Logical: `&&`, `||`, `!`
- Assignment: `=`

⚠️ **Not supported:** `%` (modulo), `++`, `--`, `+=`, etc.

---

## 🎯 Test Results Interpretation

### All Pass Example ✅
```
Total Tests:    10
Passed:         10
Failed:         0
```
**Meaning:** Compiler is working correctly!

### Some Fail Example ❌
```
Total Tests:    10
Passed:         7
Failed:         3
```
**Meaning:** Check the detailed output to see which tests failed and why.

---

## 🚀 Integration with Makefile

Add to your Makefile:
```makefile
test-suite:
	./run_tests.sh

.PHONY: test-suite
```

Then run:
```bash
make test-suite
```

---

## 📖 Example Test Walkthrough

### Test: Recursive Factorial

**Source (test_valid_factorial.tc):**
```c
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main() {
    int result;
    result = factorial(5);
    return result;
}
```

**Run it:**
```bash
./tinyc tests/test_valid_factorial.tc
```

**Generated TAC:**
- Function definition markers (BEGIN/END)
- Conditional logic with labels (L1)
- Recursive call with PARAM and CALL
- Return value handling

**Exit code:** 0 (success)

---

## 🎓 What You've Learned

From this test suite, you now understand:

1. **Valid compilation flow**
   - Lexing/Parsing → Semantic Analysis → Code Generation → Output

2. **Error detection**
   - Syntax errors caught during parsing
   - Semantic errors caught during analysis

3. **TAC structure**
   - Temporary variables (t1, t2, t3...)
   - Labels (L1, L2, L3...)
   - Control flow instructions
   - Function call conventions

4. **Testing methodology**
   - Positive testing (valid programs)
   - Negative testing (error cases)
   - Automated validation
   - Regression testing

---

## ✅ Quick Checklist

Before submitting your compiler:

- [ ] Run `./run_tests.sh` - All tests pass?
- [ ] Run `make memcheck FILE=tests/test_valid_function.tc` - No leaks?
- [ ] Manually test edge cases
- [ ] Review error messages for clarity
- [ ] Check TAC output for correctness

---

## 🆘 Troubleshooting

### Test Runner Won't Run
```bash
chmod +x run_tests.sh
```

### Compiler Not Found
```bash
make clean && make
```

### All Tests Fail
```bash
# Make sure you're in the right directory
cd "/Users/sumitsagar/Desktop/TinyC Compiler/tinyc"

# Rebuild compiler
make clean && make

# Run tests
./run_tests.sh
```

### Specific Test Fails
```bash
# Run it manually to see full output
./tinyc tests/test_xxx.tc

# Check if it's a grammar issue
# Remember: No initialization in declarations!
```

---

## 📞 Quick Help

```bash
# Show all test files
ls -l tests/test_*.tc

# Run one test manually
./tinyc tests/test_valid_arithmetic.tc

# Run all tests
./run_tests.sh

# Get compiler help
./tinyc -h

# Get Makefile help
make help

# View test documentation
cat TEST_SUITE.md
```

---

**All 10 tests passing = Your TinyC compiler is working correctly!** ✅🎉
