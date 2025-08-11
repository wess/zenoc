#include "../src/test/framework.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

// Colors for output
#define RESET "\033[0m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"

// Test file names
const char* test_files[] = {
    "framework.test.c",
    "integration.test.c"
};

const int num_test_files = sizeof(test_files) / sizeof(test_files[0]);

// Function to compile and run a test file
int run_test_file(const char* test_file) {
    char compile_cmd[512];
    char run_cmd[512];
    char binary_name[256];
    
    // Extract binary name (remove .test.c extension)
    strncpy(binary_name, test_file, sizeof(binary_name));
    char *dot = strrchr(binary_name, '.');
    if (dot) *dot = '\0';
    dot = strrchr(binary_name, '.');
    if (dot) *dot = '\0';
    
    printf("\n" BLUE "Running %s..." RESET "\n", test_file);
    
    // Compile the test
    snprintf(compile_cmd, sizeof(compile_cmd), 
             "gcc -o build/tests/%s tests/%s src/test/framework.c -Isrc -std=c99 -lm > /dev/null 2>&1",
             binary_name, test_file);
    
    int compile_result = system(compile_cmd);
    if (compile_result != 0) {
        printf(RED "Failed to compile %s" RESET "\n", test_file);
        return 1;
    }
    
    // Run the test
    snprintf(run_cmd, sizeof(run_cmd), "./build/tests/%s", binary_name);
    int test_result = system(run_cmd);
    
    return test_result;
}

int main(void) {
    printf(CYAN "Zeno Test Suite Runner" RESET "\n");
    printf("======================\n\n");
    
    // Ensure build directory exists
    system("mkdir -p build/tests");
    
    // Ensure the main project is built
    printf("Building Zeno compiler...\n");
    int build_result = system("make > /dev/null 2>&1");
    if (build_result != 0) {
        printf(RED "Failed to build Zeno compiler. Please run 'make' first." RESET "\n");
        return 1;
    }
    printf(GREEN "Zeno compiler built successfully" RESET "\n");
    
    int total_tests = 0;
    int passed_tests = 0;
    int failed_tests = 0;
    
    // Run each test file
    for (int i = 0; i < num_test_files; i++) {
        int result = run_test_file(test_files[i]);
        total_tests++;
        
        if (result == 0) {
            passed_tests++;
            printf(GREEN "✓ %s passed" RESET "\n", test_files[i]);
        } else {
            failed_tests++;
            printf(RED "✗ %s failed" RESET "\n", test_files[i]);
        }
    }
    
    // Print summary
    printf("\n" CYAN "Test Suite Summary:" RESET "\n");
    printf("==================\n");
    printf("Total test suites: %d\n", total_tests);
    printf(GREEN "Passed: %d" RESET "\n", passed_tests);
    if (failed_tests > 0) {
        printf(RED "Failed: %d" RESET "\n", failed_tests);
    }
    
    if (failed_tests == 0) {
        printf("\n" GREEN "🎉 All test suites passed!" RESET "\n");
        return 0;
    } else {
        printf("\n" RED "❌ Some test suites failed" RESET "\n");
        return 1;
    }
}