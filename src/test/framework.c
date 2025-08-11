#include "framework.h"
#include <stdarg.h>
#include <math.h>

// Global state
TestResults *test_results = NULL;
TestSuite *test_suites = NULL;
static TestFunction current_before_each = NULL;
static TestFunction current_after_each = NULL;
static TestFunction current_before_all = NULL;
static TestFunction current_after_all = NULL;
static bool verbose_output = false;

// Colors for output
#define RESET "\033[0m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"

void test_init(void) {
    if (test_results == NULL) {
        test_results = malloc(sizeof(TestResults));
        test_results->total_tests = 0;
        test_results->passed_tests = 0;
        test_results->failed_tests = 0;
        test_results->skipped_tests = 0;
        test_results->current_suite = NULL;
    }
}

void test_cleanup(void) {
    // Free test suites and cases
    TestSuite *suite = test_suites;
    while (suite) {
        TestCase *test_case = suite->tests;
        while (test_case) {
            TestCase *next_case = test_case->next;
            free(test_case->name);
            free(test_case);
            test_case = next_case;
        }
        TestSuite *next_suite = suite->next;
        free(suite->name);
        free(suite);
        suite = next_suite;
    }
    
    if (test_results) {
        free(test_results->current_suite);
        free(test_results);
        test_results = NULL;
    }
    test_suites = NULL;
}

void test_register_suite(const char *name) {
    test_init();
    
    TestSuite *suite = malloc(sizeof(TestSuite));
    suite->name = malloc(strlen(name) + 1);
    strcpy(suite->name, name);
    suite->tests = NULL;
    suite->next = test_suites;
    test_suites = suite;
    
    // Update current suite
    if (test_results->current_suite) {
        free(test_results->current_suite);
    }
    test_results->current_suite = malloc(strlen(name) + 1);
    strcpy(test_results->current_suite, name);
}

TestSuite* find_suite(const char *suite_name) {
    TestSuite *suite = test_suites;
    while (suite) {
        if (strcmp(suite->name, suite_name) == 0) {
            return suite;
        }
        suite = suite->next;
    }
    return NULL;
}

void test_register_case(const char *suite_name, const char *test_name, TestFunction func) {
    TestSuite *suite = find_suite(suite_name);
    if (!suite) {
        printf(RED "Error: Test suite '%s' not found\n" RESET, suite_name);
        return;
    }
    
    TestCase *test_case = malloc(sizeof(TestCase));
    test_case->name = malloc(strlen(test_name) + 1);
    strcpy(test_case->name, test_name);
    test_case->func = func;
    test_case->skip = false;
    test_case->next = suite->tests;
    suite->tests = test_case;
}

void test_skip_case(const char *suite_name, const char *test_name) {
    TestSuite *suite = find_suite(suite_name);
    if (!suite) return;
    
    TestCase *test_case = suite->tests;
    while (test_case) {
        if (strcmp(test_case->name, test_name) == 0) {
            test_case->skip = true;
            break;
        }
        test_case = test_case->next;
    }
}

int test_run_all(void) {
    if (!test_suites) {
        printf(YELLOW "No test suites registered\n" RESET);
        return 0;
    }
    
    printf(CYAN "Running all test suites...\n" RESET);
    
    TestSuite *suite = test_suites;
    while (suite) {
        test_run_suite(suite->name);
        suite = suite->next;
    }
    
    test_print_summary();
    return test_results->failed_tests > 0 ? 1 : 0;
}

int test_run_suite(const char *suite_name) {
    TestSuite *suite = find_suite(suite_name);
    if (!suite) {
        printf(RED "Test suite '%s' not found\n" RESET, suite_name);
        return 1;
    }
    
    printf(BLUE "\n%s\n" RESET, suite->name);
    
    // Run before all hook
    if (current_before_all) {
        current_before_all();
    }
    
    TestCase *test_case = suite->tests;
    while (test_case) {
        if (test_case->skip) {
            printf(YELLOW "  ○ %s (skipped)\n" RESET, test_case->name);
            test_results->skipped_tests++;
        } else {
            // Run before each hook
            if (current_before_each) {
                current_before_each();
            }
            
            printf("  ");
            test_results->total_tests++;
            
            // Run the test
            test_case->func();
            
            // If we get here, test passed
            printf(GREEN "✓ %s\n" RESET, test_case->name);
            test_results->passed_tests++;
            
            // Run after each hook
            if (current_after_each) {
                current_after_each();
            }
        }
        test_case = test_case->next;
    }
    
    // Run after all hook
    if (current_after_all) {
        current_after_all();
    }
    
    return 0;
}

void test_assert(bool condition, const char *message, const char *file, int line) {
    if (!condition) {
        printf(RED "✗ Test failed: %s (%s:%d)\n" RESET, message, file, line);
        test_results->failed_tests++;
        test_results->total_tests++;
        exit(1); // Exit test case immediately on failure
    }
}

void test_assert_eq_int(int expected, int actual, const char *file, int line) {
    if (expected != actual) {
        printf(RED "✗ Assertion failed: expected %d, got %d (%s:%d)\n" RESET, 
               expected, actual, file, line);
        test_results->failed_tests++;
        test_results->total_tests++;
        exit(1);
    }
}

void test_assert_eq_float(double expected, double actual, double tolerance, const char *file, int line) {
    if (fabs(expected - actual) > tolerance) {
        printf(RED "✗ Assertion failed: expected %.6f, got %.6f (tolerance %.6f) (%s:%d)\n" RESET, 
               expected, actual, tolerance, file, line);
        test_results->failed_tests++;
        test_results->total_tests++;
        exit(1);
    }
}

void test_assert_eq_str(const char *expected, const char *actual, const char *file, int line) {
    if (strcmp(expected, actual) != 0) {
        printf(RED "✗ Assertion failed: expected \"%s\", got \"%s\" (%s:%d)\n" RESET, 
               expected, actual, file, line);
        test_results->failed_tests++;
        test_results->total_tests++;
        exit(1);
    }
}

void test_assert_null(void *ptr, const char *file, int line) {
    if (ptr != NULL) {
        printf(RED "✗ Assertion failed: expected NULL, got non-NULL pointer (%s:%d)\n" RESET, 
               file, line);
        test_results->failed_tests++;
        test_results->total_tests++;
        exit(1);
    }
}

void test_assert_not_null(void *ptr, const char *file, int line) {
    if (ptr == NULL) {
        printf(RED "✗ Assertion failed: expected non-NULL, got NULL pointer (%s:%d)\n" RESET, 
               file, line);
        test_results->failed_tests++;
        test_results->total_tests++;
        exit(1);
    }
}

void test_before_each(TestFunction setup) {
    current_before_each = setup;
}

void test_after_each(TestFunction teardown) {
    current_after_each = teardown;
}

void test_before_all(TestFunction setup) {
    current_before_all = setup;
}

void test_after_all(TestFunction teardown) {
    current_after_all = teardown;
}

void test_print_results(void) {
    printf("\n" CYAN "Test Results:\n" RESET);
    printf("  Total: %d\n", test_results->total_tests);
    printf(GREEN "  Passed: %d\n" RESET, test_results->passed_tests);
    if (test_results->failed_tests > 0) {
        printf(RED "  Failed: %d\n" RESET, test_results->failed_tests);
    }
    if (test_results->skipped_tests > 0) {
        printf(YELLOW "  Skipped: %d\n" RESET, test_results->skipped_tests);
    }
}

void test_print_summary(void) {
    test_print_results();
    
    if (test_results->failed_tests == 0) {
        printf(GREEN "\nAll tests passed! 🎉\n" RESET);
    } else {
        printf(RED "\nSome tests failed! ❌\n" RESET);
    }
}

void test_print_verbose(bool verbose) {
    verbose_output = verbose;
}