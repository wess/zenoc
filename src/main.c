#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/common.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "transpiler/transpiler.h"

static void print_usage(const char *program_name) {
    printf("Zeno Compiler v0.1.0\n");
    printf("Usage: %s <command> [options]\n\n", program_name);
    printf("Commands:\n");
    printf("  init [project]    Initialize new project\n");
    printf("  build [file]      Compile project or specific file\n");
    printf("  run [file]        Build and run project or specific file\n");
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
    
    int result = transpile_to_c(ast, c_output);
    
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
    else if (strcmp(command, "--help") == 0 || strcmp(command, "-h") == 0) {
        print_usage(argv[0]);
        return 0;
    }
    else if (strcmp(command, "--version") == 0 || strcmp(command, "-v") == 0) {
        printf("Zeno v0.1.0\n");
        return 0;
    }
    else {
        printf("Unknown command: %s\n", command);
        print_usage(argv[0]);
        return 1;
    }
}