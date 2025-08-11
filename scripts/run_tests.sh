#!/bin/bash

# Zenoc Test Runner Script
# Runs all tests and reports results

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color
BOLD='\033[1m'

# Directories
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build"
TESTS_DIR="$PROJECT_ROOT/tests"

# Counters
TOTAL=0
PASSED=0
FAILED=0
SKIPPED=0

# Build the compiler first
echo -e "${BOLD}Building Zenoc compiler...${NC}"
cd "$PROJECT_ROOT"
make clean && make

if [ $? -ne 0 ]; then
    echo -e "${RED}Failed to build compiler${NC}"
    exit 1
fi

echo -e "${GREEN}✓ Compiler built successfully${NC}\n"

# Function to run a single test
run_test() {
    local test_file=$1
    local test_name=$(basename "$test_file" .zn)
    
    TOTAL=$((TOTAL + 1))
    
    echo -n "Testing $test_name... "
    
    # Compile the test
    if "$BUILD_DIR/zeno" build "$test_file" &> /tmp/zenoc_test_$$.log; then
        # Run the compiled test
        if "$BUILD_DIR/$test_name" &>> /tmp/zenoc_test_$$.log; then
            echo -e "${GREEN}✓ PASSED${NC}"
            PASSED=$((PASSED + 1))
        else
            echo -e "${RED}✗ FAILED (runtime)${NC}"
            echo "  Output:"
            tail -n 10 /tmp/zenoc_test_$$.log | sed 's/^/    /'
            FAILED=$((FAILED + 1))
        fi
    else
        echo -e "${RED}✗ FAILED (compilation)${NC}"
        echo "  Error:"
        tail -n 10 /tmp/zenoc_test_$$.log | sed 's/^/    /'
        FAILED=$((FAILED + 1))
    fi
    
    rm -f /tmp/zenoc_test_$$.log
}

# Run tests by category
echo -e "${BOLD}Running Integration Tests...${NC}"
for test in "$TESTS_DIR"/integration/*.zn; do
    if [ -f "$test" ]; then
        run_test "$test"
    fi
done

echo -e "\n${BOLD}Running Memory Tests...${NC}"
for test in "$TESTS_DIR"/memory/*.zn; do
    if [ -f "$test" ]; then
        run_test "$test"
    fi
done

echo -e "\n${BOLD}Running Regression Tests...${NC}"
for test in "$TESTS_DIR"/regression/*.zn; do
    if [ -f "$test" ]; then
        run_test "$test"
    fi
done

echo -e "\n${BOLD}Running Language Feature Tests...${NC}"
for category in basic advanced types modules optimization; do
    if [ -d "$TESTS_DIR/zeno-examples/$category" ]; then
        echo -e "\n  ${BOLD}Category: $category${NC}"
        for test in "$TESTS_DIR"/zeno-examples/$category/*.zn; do
            if [ -f "$test" ]; then
                run_test "$test"
            fi
        done
    fi
done

# Run benchmarks if requested
if [ "$1" == "--bench" ]; then
    echo -e "\n${BOLD}Running Performance Benchmarks...${NC}"
    for test in "$TESTS_DIR"/benchmarks/*.zn; do
        if [ -f "$test" ]; then
            run_test "$test"
        fi
    done
fi

# Summary
echo -e "\n${BOLD}========================================${NC}"
echo -e "${BOLD}Test Results Summary${NC}"
echo -e "${BOLD}========================================${NC}"
echo -e "Total:   $TOTAL"
echo -e "Passed:  ${GREEN}$PASSED${NC}"
echo -e "Failed:  ${RED}$FAILED${NC}"
echo -e "Skipped: ${YELLOW}$SKIPPED${NC}"

if [ $FAILED -eq 0 ]; then
    echo -e "\n${GREEN}${BOLD}All tests passed! 🎉${NC}"
    exit 0
else
    echo -e "\n${RED}${BOLD}Some tests failed. Please review the errors above.${NC}"
    exit 1
fi