#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Test result tracking
typedef struct {
    int total_tests;
    int passed_tests;
    int failed_tests;
    int skipped_tests;
    char *current_suite;
} TestResults;

// Test function pointer type
typedef void (*TestFunction)(void);

// Test registration structure
typedef struct TestCase {
    char *name;
    TestFunction func;
    bool skip;
    struct TestCase *next;
} TestCase;

// Test suite structure
typedef struct TestSuite {
    char *name;
    TestCase *tests;
    struct TestSuite *next;
} TestSuite;

// Global test runner state
extern TestResults *test_results;
extern TestSuite *test_suites;

// Core framework functions
void test_init(void);
void test_cleanup(void);
void test_register_suite(const char *name);
void test_register_case(const char *suite_name, const char *test_name, TestFunction func);
void test_skip_case(const char *suite_name, const char *test_name);
int test_run_all(void);
int test_run_suite(const char *suite_name);

// Assertion functions
void test_assert(bool condition, const char *message, const char *file, int line);
void test_assert_eq_int(int expected, int actual, const char *file, int line);
void test_assert_eq_float(double expected, double actual, double tolerance, const char *file, int line);
void test_assert_eq_str(const char *expected, const char *actual, const char *file, int line);
void test_assert_null(void *ptr, const char *file, int line);
void test_assert_not_null(void *ptr, const char *file, int line);

// Test lifecycle hooks
void test_before_each(TestFunction setup);
void test_after_each(TestFunction teardown);
void test_before_all(TestFunction setup);
void test_after_all(TestFunction teardown);

// Output and reporting
void test_print_results(void);
void test_print_summary(void);
void test_print_verbose(bool verbose);

// Macros for easier testing (Jest/Vitest style)
#define describe(name) test_register_suite(name)
#define it(name, func) test_register_case(test_results->current_suite, name, func)
#define test(name, func) it(name, func)
#define skip(name, func) do { test_register_case(test_results->current_suite, name, func); test_skip_case(test_results->current_suite, name); } while(0)

// Assertion macros (Jest/Vitest style)
#define expect(condition) test_assert(condition, #condition, __FILE__, __LINE__)
#define expect_eq(expected, actual) _Generic((expected), \
    int: test_assert_eq_int, \
    char*: test_assert_eq_str, \
    const char*: test_assert_eq_str, \
    default: test_assert_eq_int \
    )(expected, actual, __FILE__, __LINE__)
#define expect_eq_float(expected, actual, tolerance) test_assert_eq_float(expected, actual, tolerance, __FILE__, __LINE__)
#define expect_null(ptr) test_assert_null(ptr, __FILE__, __LINE__)
#define expect_not_null(ptr) test_assert_not_null(ptr, __FILE__, __LINE__)

// Lifecycle macros
#define beforeEach(func) test_before_each(func)
#define afterEach(func) test_after_each(func)
#define beforeAll(func) test_before_all(func)
#define afterAll(func) test_after_all(func)

#endif // TEST_FRAMEWORK_H