#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/common.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "transpiler/transpiler.h"
#include "test/framework.h"

// Version string (set at compile time via Makefile)
#ifndef ZENOC_VERSION
#define ZENOC_VERSION "0.0.1"
#endif

static void print_usage(const char *program_name) {
    printf("Zenoc Compiler v%s\n", ZENOC_VERSION);
    printf("Usage: %s <command> [options]\n\n", program_name);
    printf("Commands:\n");
    printf("  init [project]    Initialize new project\n");
    printf("  build [file]      Compile project or specific file\n");
    printf("  build -O [file]   Compile with optimizations\n");
    printf("  run [file]        Build and run project or specific file\n");
    printf("  header [file]     Generate C header for module\n");
    printf("  add <package>     Add dependency\n");
    printf("  test              Run tests\n");
    printf("  --help, -h        Show this help\n");
    printf("  --version, -v     Show version\n");
}

static int cmd_init(int argc, char **argv) {
    if (argc > 0) {
        printf("Initializing project '%s'...\n", argv[0]);
        return 0;
    }
    printf("Initializing project in current directory...\n");
    return 0;
}

static int cmd_build(int argc, char **argv) {
    const char *input_file = "src/main.zn";  // default
    const char *output_name = "main";        // default
    bool optimize = false;
    
    // Check for optimization flag
    if (argc > 0 && strcmp(argv[0], "-O") == 0) {
        optimize = true;
        argc--;
        argv++;
    }
    
    if (argc > 0) {
        input_file = argv[0];
        
        // Extract filename without extension for output
        const char *basename = strrchr(input_file, '/');
        if (basename) {
            basename++;  // Skip the '/'
        } else {
            basename = input_file;
        }
        
        // Find the last dot to remove extension
        const char *dot = strrchr(basename, '.');
        if (dot) {
            size_t len = dot - basename;
            char *name = zeno_malloc(len + 1);
            strncpy(name, basename, len);
            name[len] = '\0';
            output_name = name;
        } else {
            output_name = basename;
        }
    }
    
    printf("Building %s...\n", input_file);
    
    if (!file_exists(input_file)) {
        printf("Error: %s not found\n", input_file);
        return 1;
    }
    
    char *source = read_file(input_file);
    if (!source) {
        printf("Error: Could not read %s\n", input_file);
        return 1;
    }
    
    printf("Compiling %s...\n", input_file);
    
    Lexer *lexer = lexer_new(source);
    Parser *parser = parser_new(lexer);
    ASTNode *ast = parser_parse(parser);
    
    // Generate output paths
    char c_output[256];
    char binary_output[256];
    snprintf(c_output, sizeof(c_output), "build/%s.c", output_name);
    snprintf(binary_output, sizeof(binary_output), "build/%s", output_name);
    
    int result;
    if (optimize) {
        printf("Applying optimizations...\n");
        result = transpile_to_c_optimized(ast, c_output);
    } else {
        result = transpile_to_c(ast, c_output);
    }
    
    ast_node_free(ast);
    parser_free(parser);
    lexer_free(lexer);
    free(source);
    
    if (result == 0) {
        printf("Generated %s\n", c_output);
        printf("Compiling C code...\n");
        
        char compile_cmd[512];
        snprintf(compile_cmd, sizeof(compile_cmd), "gcc %s -o %s", c_output, binary_output);
        system(compile_cmd);
        
        printf("Build complete: %s\n", binary_output);
    } else {
        printf("Error: Failed to generate C code\n");
        return 1;
    }
    
    return 0;
}

static int cmd_run(int argc, char **argv) {
    const char *input_file = "src/main.zn";  // default
    const char *output_name = "main";        // default
    
    if (argc > 0) {
        input_file = argv[0];
        
        // Extract filename without extension for output
        const char *basename = strrchr(input_file, '/');
        if (basename) {
            basename++;  // Skip the '/'
        } else {
            basename = input_file;
        }
        
        // Find the last dot to remove extension
        const char *dot = strrchr(basename, '.');
        if (dot) {
            size_t len = dot - basename;
            char *name = zeno_malloc(len + 1);
            strncpy(name, basename, len);
            name[len] = '\0';
            output_name = name;
        } else {
            output_name = basename;
        }
    }
    
    printf("Building and running %s...\n", input_file);
    
    // First build the project
    int build_result = cmd_build(argc, argv);
    if (build_result != 0) {
        printf("Build failed, cannot run\n");
        return build_result;
    }
    
    // Then run the compiled binary
    char binary_path[256];
    snprintf(binary_path, sizeof(binary_path), "build/%s", output_name);
    
    printf("Running %s...\n", binary_path);
    char run_cmd[512];
    snprintf(run_cmd, sizeof(run_cmd), "./%s", binary_path);
    return system(run_cmd);
}

static int cmd_header(int argc, char **argv) {
    const char *input_file = "src/main.zn";  // default
    const char *output_name = "main";        // default
    
    if (argc > 0) {
        input_file = argv[0];
        
        // Extract filename without extension for output
        const char *basename = strrchr(input_file, '/');
        if (basename) {
            basename++;  // Skip the '/'
        } else {
            basename = input_file;
        }
        
        // Find the last dot to remove extension
        const char *dot = strrchr(basename, '.');
        if (dot) {
            size_t len = dot - basename;
            char *name = zeno_malloc(len + 1);
            strncpy(name, basename, len);
            name[len] = '\0';
            output_name = name;
        } else {
            output_name = basename;
        }
    }
    
    printf("Generating header for %s...\n", input_file);
    
    if (!file_exists(input_file)) {
        printf("Error: %s not found\n", input_file);
        return 1;
    }
    
    char *source = read_file(input_file);
    if (!source) {
        printf("Error: Could not read %s\n", input_file);
        return 1;
    }
    
    Lexer *lexer = lexer_new(source);
    Parser *parser = parser_new(lexer);
    ASTNode *ast = parser_parse(parser);
    
    // Generate output path
    char header_output[256];
    snprintf(header_output, sizeof(header_output), "build/%s.h", output_name);
    
    int result = generate_header(ast, output_name, header_output);
    
    ast_node_free(ast);
    parser_free(parser);
    lexer_free(lexer);
    free(source);
    
    if (result == 0) {
        printf("Generated %s\n", header_output);
    } else {
        printf("Error: Failed to generate header\n");
        return 1;
    }
    
    return 0;
}

static int cmd_test(int argc, char **argv) {
    if (argc > 0 && strcmp(argv[0], "--demo") == 0) {
        // Run the demo test for framework demonstration
        printf("Running Zeno Test Framework Demo...\n\n");
        
        system("mkdir -p build/tests");
        
        // Create and compile a demo test
        const char *demo_test = "build/tests/demo_test.c";
        FILE *test_file = fopen(demo_test, "w");
        
        if (test_file) {
            fprintf(test_file, 
                "#include \"../../src/test/framework.h\"\n"
                "#include <stdio.h>\n\n"
                "int add(int a, int b) { return a + b; }\n"
                "void test_addition() { expect_eq(5, add(2, 3)); }\n"
                "int main(void) {\n"
                "    test_init();\n"
                "    describe(\"Demo Tests\");\n"
                "    it(\"should add numbers\", test_addition);\n"
                "    int result = test_run_all();\n"
                "    test_cleanup();\n"
                "    return result;\n"
                "}\n"
            );
            fclose(test_file);
            
            char compile_cmd[512];
            snprintf(compile_cmd, sizeof(compile_cmd), 
                     "gcc -o build/tests/demo_test %s src/test/framework.c -I. -std=c99 2>/dev/null", 
                     demo_test);
            
            if (system(compile_cmd) == 0) {
                return system("./build/tests/demo_test");
            } else {
                printf("Failed to compile demo test\n");
                return 1;
            }
        }
        return 1;
    }
    
    // Run the comprehensive test suite
    printf("Running Zeno Comprehensive Test Suite...\n");
    printf("========================================\n\n");
    
    // Compile and run the test suite runner
    system("mkdir -p build/tests");
    
    char compile_cmd[512];
    snprintf(compile_cmd, sizeof(compile_cmd), 
             "gcc -o build/tests/run_all_tests tests/run_all_tests.c src/test/framework.c -Isrc -std=c99 2>/dev/null");
    
    int compile_result = system(compile_cmd);
    if (compile_result != 0) {
        printf("Failed to compile test runner\n");
        return 1;
    }
    
    // Run all tests
    return system("./build/tests/run_all_tests");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    const char *command = argv[1];

    if (strcmp(command, "init") == 0) {
        return cmd_init(argc - 2, argv + 2);
    }
    else if (strcmp(command, "build") == 0) {
        return cmd_build(argc - 2, argv + 2);
    }
    else if (strcmp(command, "run") == 0) {
        return cmd_run(argc - 2, argv + 2);
    }
    else if (strcmp(command, "header") == 0) {
        return cmd_header(argc - 2, argv + 2);
    }
    else if (strcmp(command, "test") == 0) {
        return cmd_test(argc - 2, argv + 2);
    }
    else if (strcmp(command, "--help") == 0 || strcmp(command, "-h") == 0) {
        print_usage(argv[0]);
        return 0;
    }
    else if (strcmp(command, "--version") == 0 || strcmp(command, "-v") == 0) {
        printf("Zenoc v%s\n", ZENOC_VERSION);
        return 0;
    }
    else {
        printf("Unknown command: %s\n", command);
        print_usage(argv[0]);
        return 1;
    }
}