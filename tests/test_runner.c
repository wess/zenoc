#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

// Test result tracking
typedef struct {
    int total;
    int passed;
    int failed;
    int skipped;
    double total_time;
} TestResults;

// ANSI colors
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_RESET   "\033[0m"
#define COLOR_BOLD    "\033[1m"

// Test categories
const char* test_categories[] = {
    "integration",
    "memory", 
    "regression",
    "benchmarks",
    NULL
};

// Helper function to execute a command and capture output
int execute_command(const char *command, char *output, size_t output_size) {
    FILE *pipe = popen(command, "r");
    if (!pipe) return -1;
    
    size_t total_read = 0;
    while (fgets(output + total_read, output_size - total_read, pipe) != NULL) {
        total_read = strlen(output);
        if (total_read >= output_size - 1) break;
    }
    
    int status = pclose(pipe);
    return WEXITSTATUS(status);
}

// Run a single test file
int run_test_file(const char *test_path, TestResults *results) {
    char test_name[256];
    char *base = strrchr(test_path, '/');
    if (base) {
        strcpy(test_name, base + 1);
    } else {
        strcpy(test_name, test_path);
    }
    
    // Remove .zn extension
    char *ext = strstr(test_name, ".zn");
    if (ext) *ext = '\0';
    
    printf("  Testing %s... ", test_name);
    fflush(stdout);
    
    results->total++;
    
    // Start timing
    clock_t start = clock();
    
    // Compile the test
    char compile_cmd[512];
    snprintf(compile_cmd, sizeof(compile_cmd), 
             "./build/zeno build %s 2>&1", test_path);
    
    char output[4096] = {0};
    int compile_result = execute_command(compile_cmd, output, sizeof(output));
    
    if (compile_result != 0) {
        printf(COLOR_RED "✗ FAILED" COLOR_RESET " (compilation)\n");
        printf("    Error: %s\n", output);
        results->failed++;
        return 0;
    }
    
    // Run the compiled test
    char run_cmd[512];
    snprintf(run_cmd, sizeof(run_cmd), "./build/%s 2>&1", test_name);
    
    memset(output, 0, sizeof(output));
    int run_result = execute_command(run_cmd, output, sizeof(output));
    
    // Calculate elapsed time
    clock_t end = clock();
    double elapsed = ((double)(end - start)) / CLOCKS_PER_SEC;
    results->total_time += elapsed;
    
    if (run_result == 0) {
        printf(COLOR_GREEN "✓ PASSED" COLOR_RESET " (%.3fs)\n", elapsed);
        results->passed++;
        return 1;
    } else {
        printf(COLOR_RED "✗ FAILED" COLOR_RESET " (runtime)\n");
        
        // Show first few lines of error
        char *line = strtok(output, "\n");
        int lines_shown = 0;
        while (line && lines_shown < 3) {
            printf("    %s\n", line);
            line = strtok(NULL, "\n");
            lines_shown++;
        }
        
        results->failed++;
        return 0;
    }
}

// Run all tests in a directory
void run_tests_in_directory(const char *dir_path, const char *category, TestResults *results) {
    DIR *dir = opendir(dir_path);
    if (!dir) return;
    
    printf(COLOR_BOLD "\n%s Tests:\n" COLOR_RESET, category);
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        // Skip non-.zn files
        if (!strstr(entry->d_name, ".zn")) continue;
        
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);
        
        run_test_file(full_path, results);
    }
    
    closedir(dir);
}

// Run memory leak check with valgrind
void run_memory_check(const char *test_path) {
    printf(COLOR_BOLD "\nMemory Check:\n" COLOR_RESET);
    
    char cmd[512];
    snprintf(cmd, sizeof(cmd), 
             "valgrind --leak-check=full --error-exitcode=1 "
             "./build/zeno build %s 2>&1", test_path);
    
    char output[4096];
    int result = execute_command(cmd, output, sizeof(output));
    
    if (result == 0) {
        printf(COLOR_GREEN "  ✓ No memory leaks detected\n" COLOR_RESET);
    } else {
        printf(COLOR_RED "  ✗ Memory leaks found:\n" COLOR_RESET);
        printf("%s\n", output);
    }
}

// Print test summary
void print_summary(TestResults *results) {
    printf(COLOR_BOLD "\n" 
           "========================================\n"
           "Test Results Summary\n"
           "========================================\n" COLOR_RESET);
    
    printf("Total:    %d\n", results->total);
    printf("Passed:   " COLOR_GREEN "%d" COLOR_RESET "\n", results->passed);
    printf("Failed:   " COLOR_RED "%d" COLOR_RESET "\n", results->failed);
    printf("Skipped:  " COLOR_YELLOW "%d" COLOR_RESET "\n", results->skipped);
    printf("Time:     %.3fs\n", results->total_time);
    
    double pass_rate = results->total > 0 ? 
        (double)results->passed / results->total * 100 : 0;
    
    printf("Pass Rate: %.1f%%\n", pass_rate);
    
    if (results->failed == 0) {
        printf(COLOR_GREEN COLOR_BOLD "\n✅ All tests passed! 🎉\n" COLOR_RESET);
    } else {
        printf(COLOR_RED COLOR_BOLD "\n❌ Some tests failed. Please review the errors above.\n" COLOR_RESET);
    }
}

int main(int argc, char **argv) {
    printf(COLOR_BOLD "Zenoc Test Suite\n" COLOR_RESET);
    printf("================\n");
    
    TestResults results = {0};
    
    // Check if specific test category requested
    if (argc > 1) {
        if (strcmp(argv[1], "--memory") == 0) {
            // Run memory leak checks
            run_memory_check("tests/integration/test_variables.zn");
            return 0;
        } else if (strcmp(argv[1], "--bench") == 0) {
            // Run benchmarks
            run_tests_in_directory("tests/benchmarks", "Benchmarks", &results);
        } else {
            // Run specific category
            char path[256];
            snprintf(path, sizeof(path), "tests/%s", argv[1]);
            run_tests_in_directory(path, argv[1], &results);
        }
    } else {
        // Run all test categories
        run_tests_in_directory("tests/integration", "Integration", &results);
        run_tests_in_directory("tests/memory", "Memory", &results);
        run_tests_in_directory("tests/regression", "Regression", &results);
        
        // Run language feature tests
        run_tests_in_directory("tests/zeno-examples/basic", "Basic Features", &results);
        run_tests_in_directory("tests/zeno-examples/advanced", "Advanced Features", &results);
        run_tests_in_directory("tests/zeno-examples/types", "Type System", &results);
        run_tests_in_directory("tests/zeno-examples/modules", "Module System", &results);
    }
    
    print_summary(&results);
    
    return results.failed > 0 ? 1 : 0;
}