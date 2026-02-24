#!/bin/bash

################################################################################
# TinyC Compiler Test Suite Runner
# 
# This script runs all test cases and reports PASS/FAIL for each one.
# 
# Usage: ./run_tests.sh
################################################################################

# Color codes for pretty output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Counters
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0

# Compiler executable
COMPILER="./tinyc"

# Check if compiler exists
if [ ! -f "$COMPILER" ]; then
    echo -e "${RED}Error: Compiler executable not found!${NC}"
    echo "Please run 'make' to build the compiler first."
    exit 1
fi

echo ""
echo "╔════════════════════════════════════════════════════════════╗"
echo "║          TinyC Compiler Test Suite Runner                 ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

################################################################################
# Helper function to run a test
# Args: $1 = test file, $2 = should_pass (1=yes, 0=no)
################################################################################
run_test() {
    local test_file="$1"
    local should_pass="$2"
    local test_name=$(basename "$test_file" .tc)
    
    TOTAL_TESTS=$((TOTAL_TESTS + 1))
    
    # Run the compiler and capture both stdout and stderr
    output=$($COMPILER "$test_file" 2>&1)
    exit_code=$?
    
    # Determine if test passed based on expected behavior
    if [ "$should_pass" -eq 1 ]; then
        # Valid test - should succeed (exit code 0)
        if [ $exit_code -eq 0 ]; then
            echo -e "${GREEN}✓ PASS${NC} - $test_name"
            PASSED_TESTS=$((PASSED_TESTS + 1))
            return 0
        else
            echo -e "${RED}✗ FAIL${NC} - $test_name"
            echo -e "  ${YELLOW}Expected:${NC} Success (exit code 0)"
            echo -e "  ${YELLOW}Got:${NC} Failure (exit code $exit_code)"
            echo -e "  ${YELLOW}Output:${NC}"
            echo "$output" | sed 's/^/    /'
            FAILED_TESTS=$((FAILED_TESTS + 1))
            return 1
        fi
    else
        # Error test - should fail (exit code non-zero)
        if [ $exit_code -ne 0 ]; then
            echo -e "${GREEN}✓ PASS${NC} - $test_name (correctly rejected)"
            PASSED_TESTS=$((PASSED_TESTS + 1))
            return 0
        else
            echo -e "${RED}✗ FAIL${NC} - $test_name"
            echo -e "  ${YELLOW}Expected:${NC} Error (exit code non-zero)"
            echo -e "  ${YELLOW}Got:${NC} Success (exit code 0)"
            echo -e "  ${YELLOW}Note:${NC} This invalid program should have been rejected!"
            FAILED_TESTS=$((FAILED_TESTS + 1))
            return 1
        fi
    fi
}

################################################################################
# Run Valid Tests (should compile successfully)
################################################################################
echo -e "${BLUE}════════════════════════════════════════════════════════════${NC}"
echo -e "${BLUE}Valid Test Cases (should compile successfully)${NC}"
echo -e "${BLUE}════════════════════════════════════════════════════════════${NC}"
echo ""

run_test "tests/test_valid_arithmetic.tc" 1
run_test "tests/test_valid_nested_if.tc" 1
run_test "tests/test_valid_while.tc" 1
run_test "tests/test_valid_function.tc" 1
run_test "tests/test_valid_factorial.tc" 1

echo ""

################################################################################
# Run Error Tests (should fail with errors)
################################################################################
echo -e "${BLUE}════════════════════════════════════════════════════════════${NC}"
echo -e "${BLUE}Error Test Cases (should be rejected)${NC}"
echo -e "${BLUE}════════════════════════════════════════════════════════════${NC}"
echo ""

run_test "tests/test_error_undeclared.tc" 0
run_test "tests/test_error_redecl.tc" 0
run_test "tests/test_error_typemismatch.tc" 0
run_test "tests/test_error_syntax_semicolon.tc" 0
run_test "tests/test_error_syntax_brace.tc" 0

echo ""

################################################################################
# Print Summary
################################################################################
echo "╔════════════════════════════════════════════════════════════╗"
echo "║                      Test Summary                          ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""
echo -e "  Total Tests:    $TOTAL_TESTS"
echo -e "  ${GREEN}Passed:${NC}         $PASSED_TESTS"
echo -e "  ${RED}Failed:${NC}         $FAILED_TESTS"
echo ""

if [ $FAILED_TESTS -eq 0 ]; then
    echo -e "${GREEN}╔════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${GREEN}║              ✅ All Tests Passed! ✅                       ║${NC}"
    echo -e "${GREEN}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""
    exit 0
else
    echo -e "${RED}╔════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${RED}║              ❌ Some Tests Failed ❌                       ║${NC}"
    echo -e "${RED}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""
    exit 1
fi
