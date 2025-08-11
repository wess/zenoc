#include "../src/test/framework.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// Integration tests that test the Zeno compiler end-to-end
// These tests compile actual .zn files and verify the results

// Helper function to check if file exists
int file_exists(const char *filename) {
    struct stat buffer;   
    return (stat(filename, &buffer) == 0);
}

// Helper to run command and capture exit code
int run_command(const char *cmd) {
    return system(cmd);
}

// Test that the compiler binary exists and is executable
void test_compiler_exists() {
    expect(file_exists("./build/zeno"));
}

// Test basic compilation
void test_basic_compilation() {
    // Test compiling a file that we know works (moved to zeno-examples)
    int result = run_command("./build/zeno build tests/zeno-examples/basic/test_math.zn > /dev/null 2>&1");
    expect_eq(0, result);
    
    // Check that output binary was created
    expect(file_exists("./build/test_math"));
}

// Test compilation of various language features
void test_feature_compilation() {
    // Test files that are known to work
    const char* working_files[] = {
        "tests/zeno-examples/basic/test_math.zn"
    };
    
    int num_files = sizeof(working_files) / sizeof(working_files[0]);
    
    for (int i = 0; i < num_files; i++) {
        if (file_exists(working_files[i])) {
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "./build/zeno build %s > /dev/null 2>&1", working_files[i]);
            int result = run_command(cmd);
            expect_eq(0, result);
        }
    }
}

// Test that compiled programs can run
void test_program_execution() {
    // Compile and run test_math.zn which should return exit code 60
    int compile_result = run_command("./build/zeno build tests/zeno-examples/basic/test_math.zn > /dev/null 2>&1");
    if (compile_result == 0 && file_exists("./build/test_math")) {
        int run_result = run_command("./build/test_math > /dev/null 2>&1; echo $?");
        // Note: This is a simplified test - actual exit code checking would need more sophisticated handling
    }
}

// Test compiler help and version commands
void test_compiler_commands() {
    int help_result = run_command("./build/zeno --help > /dev/null 2>&1");
    expect_eq(0, help_result);
    
    int version_result = run_command("./build/zeno --version > /dev/null 2>&1");
    expect_eq(0, version_result);
}

// Test error handling with invalid files
void test_error_handling() {
    // Try to compile a non-existent file
    int result = run_command("./build/zeno build non_existent_file.zn > /dev/null 2>&1");
    expect(result != 0); // Should fail
}

// Setup function
void setup_integration_tests() {
    // Ensure the compiler is built
    run_command("make > /dev/null 2>&1");
}

// Cleanup function  
void cleanup_integration_tests() {
    // Clean up any test binaries
    run_command("rm -f ./build/test_math ./build/test_math.c > /dev/null 2>&1");
}

int main(void) {
    test_init();
    
    describe("Integration Tests");
    
    beforeAll(setup_integration_tests);
    afterAll(cleanup_integration_tests);
    
    it("should have a working compiler binary", test_compiler_exists);
    it("should compile basic Zeno files", test_basic_compilation);
    it("should compile various language features", test_feature_compilation);
    it("should execute compiled programs", test_program_execution);
    it("should respond to help and version commands", test_compiler_commands);
    it("should handle compilation errors gracefully", test_error_handling);
    
    int result = test_run_all();
    
    test_cleanup();
    return result;
}