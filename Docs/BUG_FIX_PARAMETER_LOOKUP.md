# Bug Fix: Parameter Lookup Issue

## Problem

Function parameters were not being recognized when used in function bodies, causing "undeclared identifier" errors even though the parameters were properly declared.

### Example
```c
int test(int n) {
    return n;  // Error: Undeclared identifier 'n'
}
```

## Root Cause

The semantic analyzer's `check_identifier()` function only handled two symbol types:
- `SYM_VAR` (regular variables)
- `SYM_FUNC` (functions)

But function parameters are stored with type `SYM_PARAM`, which was not handled. When looking up a parameter, the function would find it in the symbol table but then fall through to `return TYPE_UNKNOWN;` because there was no case for `SYM_PARAM`.

## Debugging Process

### Step 1: Added Debug Output
Added printf statements to trace:
- `declare_param()`: Confirmed parameters were being declared
- `check_identifier()`: Confirmed lookups were happening
- `lookup()`: Found that lookup WAS succeeding but type was still unknown

### Step 2: Key Discovery
Debug output showed:
```
[DEBUG] declare_param: n (type=1, scope=0x1051efa10)
[DEBUG] lookup: searching for 'n' starting at scope 0x1051efa10
[DEBUG] lookup: MATCH! Returning symbol
Error: Return type mismatch: expected int, got unknown
```

This revealed:
- ✅ Parameter was declared successfully
- ✅ Lookup found the symbol
- ❌ But check_identifier() returned TYPE_UNKNOWN

### Step 3: Found the Bug
In [semantic.c](semantic.c) line 178-182:
```c
/* Found! Return its type */
if (sym->symbol_type == SYM_VAR) {
    return sym->data_type;
} else if (sym->symbol_type == SYM_FUNC) {
    return sym->data_type;  /* Function return type */
}
// Falls through to TYPE_UNKNOWN for SYM_PARAM!
```

## Solution

Modified `check_identifier()` to handle parameters:

```c
/* Found! Return its type */
if (sym->symbol_type == SYM_VAR || sym->symbol_type == SYM_PARAM) {
    return sym->data_type;
} else if (sym->symbol_type == SYM_FUNC) {
    return sym->data_type;  /* Function return type */
}
```

Parameters are essentially variables (lvalues) in the function's scope, so treating them like `SYM_VAR` is correct.

## Test Results

### Before Fix
```
✗ test_param.tc: Error: Return type mismatch: expected int, got unknown
✗ factorial function: Error: Undeclared identifier 'n'
```

### After Fix
```
✓ test_param.tc: 0 errors, 0 warnings
✓ test_simple_func.tc: 0 errors, 0 warnings
✓ All semantic tests: PASS
```

## Lessons Learned

1. **Complete Type Handling**: When adding new symbol types (like `SYM_PARAM`), ensure ALL functions that work with symbols handle the new type.

2. **Debug at Each Layer**: 
   - First checked scope management (correct)
   - Then checked hash table (correct)
   - Then checked lookup (correct)
   - Finally found issue in type retrieval

3. **Fall-Through Bugs**: Switch/if-else chains that don't handle all cases can cause hard-to-find bugs. The function appeared to work (no crash) but returned wrong data.

4. **Test Edge Cases**: Simple functions with multiple parameters worked by accident (return values used directly), but returning a single parameter exposed the bug.

## Related Files Modified

- `src/semantic.c`: Line ~178 - Added `SYM_PARAM` handling in `check_identifier()`

## Future Considerations

Consider using a switch statement instead of if-else chain for symbol_type checks to get compiler warnings about unhandled cases:

```c
switch (sym->symbol_type) {
    case SYM_VAR:
    case SYM_PARAM:
        return sym->data_type;
    case SYM_FUNC:
        return sym->data_type;
    default:
        return TYPE_UNKNOWN;
}
```
