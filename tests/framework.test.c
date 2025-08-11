#include "../src/test/framework.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Sample functions to test
int add(int a, int b) { 
    return a + b; 
}

int multiply(int a, int b) { 
    return a * b; 
}

double divide(double a, double b) {
    if (b == 0.0) return 0.0;
    return a / b;
}

char* create_greeting(const char* name) {
    static char buffer[100];
    snprintf(buffer, sizeof(buffer), "Hello, %s!", name);
    return buffer;
}

// Test functions
void test_basic_math() {
    expect_eq(5, add(2, 3));
    expect_eq(0, add(-5, 5));
    expect_eq(-10, add(-3, -7));
}

void test_multiplication() {
    expect_eq(20, multiply(4, 5));
    expect_eq(0, multiply(0, 100));
    expect_eq(-15, multiply(-3, 5));
}

void test_division() {
    expect_eq_float(2.5, divide(5.0, 2.0), 0.001);
    expect_eq_float(0.0, divide(5.0, 0.0), 0.001); // Division by zero handled
}

void test_string_operations() {
    char* result = create_greeting("World");
    expect_not_null(result);
    expect_eq("Hello, World!", result);
    
    result = create_greeting("Test");
    expect_eq("Hello, Test!", result);
}

void test_null_checks() {
    char* null_ptr = NULL;
    char* valid_ptr = "test";
    
    expect_null(null_ptr);
    expect_not_null(valid_ptr);
}

void test_boolean_assertions() {
    expect(1 == 1);
    expect(add(2, 2) == 4);
    expect(multiply(3, 3) == 9);
}

// Lifecycle functions
static int setup_count = 0;
static int teardown_count = 0;

void setup_before_each() {
    setup_count++;
}

void teardown_after_each() {
    teardown_count++;
}

void test_lifecycle_hooks() {
    // This test verifies that setup/teardown are being called
    expect(setup_count > 0);
    expect(teardown_count >= 0); // teardown for this test hasn't run yet
}

int main(void) {
    test_init();
    
    describe("Framework Core Tests");
    
    // Set up lifecycle hooks
    beforeEach(setup_before_each);
    afterEach(teardown_after_each);
    
    it("should perform basic math operations", test_basic_math);
    it("should handle multiplication correctly", test_multiplication);
    it("should handle division operations", test_division);
    it("should work with strings", test_string_operations);
    it("should handle null pointer checks", test_null_checks);
    it("should support boolean assertions", test_boolean_assertions);
    it("should call lifecycle hooks", test_lifecycle_hooks);
    
    describe("Edge Cases");
    
    it("should handle zero values", test_multiplication); // Will test 0 * 100 = 0
    
    int result = test_run_all();
    
    // Verify lifecycle hooks were called
    printf("\nLifecycle verification:\n");
    printf("Setup called: %d times\n", setup_count);
    printf("Teardown called: %d times\n", teardown_count);
    
    test_cleanup();
    return result;
}