# Zeno Testing Framework

A Jest/Vitest-style testing framework for the Zeno programming language, providing familiar syntax and powerful testing capabilities.

## Overview

The Zeno Testing Framework provides a modern, expressive testing experience similar to Jest and Vitest, with features like:

- **Describe/It syntax** for organizing tests
- **Expectation-based assertions** with clear error messages
- **Test lifecycle hooks** (beforeEach, afterEach, beforeAll, afterAll)
- **Colorized output** for better readability
- **Test discovery and execution** via CLI
- **Skip functionality** for temporarily disabling tests

## Quick Start

### Running Tests

```bash
# Run all tests
zeno test

# Run tests in specific directory
zeno test path/to/tests
```

### Basic Test Structure

```c
#include "src/test/framework.h"

// Test functions
void test_addition() {
    expect_eq(5, add(2, 3));
    expect_eq(0, add(-1, 1));
}

void test_string_ops() {
    char *result = get_greeting();
    expect_not_null(result);
    expect_eq("Hello, World!", result);
}

int main(void) {
    test_init();
    
    // Define test suite
    describe("Math Operations");
    
    // Register tests  
    it("should add numbers correctly", test_addition);
    it("should handle strings", test_string_ops);
    
    // Run tests
    int result = test_run_all();
    
    test_cleanup();
    return result;
}
```

## API Reference

### Test Organization

#### `describe(suite_name)`
Creates a test suite to group related tests.

```c
describe("Authentication");
describe("User Management");
```

#### `it(test_name, test_function)`
Registers a test case within the current suite.

```c
it("should validate user credentials", test_login);
it("should reject invalid passwords", test_invalid_password);
```

#### `test(test_name, test_function)`
Alias for `it()` - same functionality.

```c
test("should calculate tax correctly", test_tax_calculation);
```

#### `skip(test_name, test_function)`
Registers a test case but marks it as skipped.

```c
skip("should handle edge case", test_edge_case);
```

### Assertions

#### `expect(condition)`
Assert that a condition is true.

```c
expect(user != NULL);
expect(result > 0);
expect(is_valid_email(email));
```

#### `expect_eq(expected, actual)`
Assert that two values are equal. Works with:
- `int`: `expect_eq(42, calculate_answer())`
- `double/float`: `expect_eq(3.14, get_pi())`  
- `char*/string`: `expect_eq("hello", get_greeting())`

```c
expect_eq(200, status_code);
expect_eq(3.14159, pi_value);
expect_eq("success", response_message);
```

#### `expect_null(pointer)`
Assert that a pointer is NULL.

```c
expect_null(get_user_by_id(-1));
```

#### `expect_not_null(pointer)`
Assert that a pointer is not NULL.

```c
expect_not_null(create_user("alice"));
```

### Test Lifecycle Hooks

#### `beforeEach(setup_function)`
Run setup code before each test in the suite.

```c
void setup() {
    // Initialize test data
    test_db = create_test_database();
}

beforeEach(setup);
```

#### `afterEach(cleanup_function)`
Run cleanup code after each test in the suite.

```c
void cleanup() {
    // Clean up test data
    destroy_test_database(test_db);
}

afterEach(cleanup);
```

#### `beforeAll(setup_function)`
Run setup code once before all tests in the suite.

```c
void suite_setup() {
    // One-time suite initialization
    connect_to_test_server();
}

beforeAll(suite_setup);
```

#### `afterAll(cleanup_function)`
Run cleanup code once after all tests in the suite.

```c
void suite_cleanup() {
    // One-time suite cleanup
    disconnect_from_test_server();
}

afterAll(suite_cleanup);
```

### Test Runner Functions

#### `test_init()`
Initialize the test framework. Call this at the start of your test program.

#### `test_cleanup()`
Clean up test framework resources. Call this before exiting.

#### `test_run_all()`
Execute all registered tests and return the exit code (0 for success, 1 for failures).

#### `test_run_suite(suite_name)`
Execute tests from a specific suite only.

```c
test_run_suite("Authentication");
```

## Example Test File

Here's a complete example demonstrating various features:

```c
#include "src/test/framework.h"
#include "myapp.h"  // Your application code

// Test data
static User *test_user = NULL;
static Database *test_db = NULL;

// Helper functions
void setup_user_tests() {
    test_db = create_test_database();
    test_user = create_user("alice", "alice@example.com");
}

void cleanup_user_tests() {
    if (test_user) free_user(test_user);
    if (test_db) destroy_database(test_db);
}

// Test functions
void test_user_creation() {
    expect_not_null(test_user);
    expect_eq("alice", test_user->name);
    expect_eq("alice@example.com", test_user->email);
}

void test_user_validation() {
    expect(validate_user(test_user));
    expect(!validate_user(NULL));
}

void test_password_hashing() {
    char *hash1 = hash_password("secret123");
    char *hash2 = hash_password("secret123");
    
    expect_not_null(hash1);
    expect_not_null(hash2);
    expect_eq(hash1, hash2);  // Same input should produce same hash
    
    free(hash1);
    free(hash2);
}

void test_database_operations() {
    int user_id = save_user(test_db, test_user);
    expect(user_id > 0);
    
    User *retrieved = get_user(test_db, user_id);
    expect_not_null(retrieved);
    expect_eq(test_user->name, retrieved->name);
    
    free_user(retrieved);
}

int main(void) {
    test_init();
    
    // User Management Tests
    describe("User Management");
    
    beforeAll(setup_user_tests);
    afterAll(cleanup_user_tests);
    
    it("should create users correctly", test_user_creation);
    it("should validate users", test_user_validation);
    
    // Security Tests  
    describe("Security");
    
    it("should hash passwords consistently", test_password_hashing);
    
    // Database Tests
    describe("Database Operations");
    
    it("should save and retrieve users", test_database_operations);
    
    // Skipped test example
    skip("should handle concurrent access", test_concurrent_access);
    
    // Run all tests
    int result = test_run_all();
    
    test_cleanup();
    return result;
}
```

## Output Format

The framework provides colorized output similar to Jest:

```
Running all test suites...

User Management
  ✓ should create users correctly
  ✓ should validate users

Security  
  ✓ should hash passwords consistently

Database Operations
  ✓ should save and retrieve users
  ○ should handle concurrent access (skipped)

Test Results:
  Total: 4
  Passed: 4
  Skipped: 1

All tests passed! 🎉
```

## Integration with Zeno Build System

The testing framework is integrated with the Zeno CLI:

```bash
# Build the compiler
make

# Run tests
make test

# Or directly
./build/zeno test
```

## Future Enhancements

Planned features for future versions:

1. **Zeno Language Integration**: Direct parsing and execution of `.test.zn` files
2. **Async Testing**: Support for testing asynchronous operations
3. **Test Coverage**: Code coverage reporting
4. **Parameterized Tests**: Data-driven testing capabilities
5. **Mock Framework**: Built-in mocking and stubbing
6. **Snapshot Testing**: Automated output comparison
7. **Performance Testing**: Built-in benchmarking tools

## Architecture

The framework consists of:

- **Core Framework** (`src/test/framework.h/c`): Test registration, execution, and reporting
- **CLI Integration** (`src/main.c`): Command-line interface for running tests
- **Build Integration** (`Makefile`): Integration with the build system

The design follows modern testing framework patterns while being lightweight and focused on the needs of systems programming in C and Zeno.

## Contributing

To contribute to the testing framework:

1. Add tests for new features
2. Maintain compatibility with the Jest/Vitest-style API
3. Ensure all existing tests pass
4. Update documentation for new features

## License

Part of the Zeno programming language project.