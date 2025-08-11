#ifndef TRANSPILER_H
#define TRANSPILER_H

#include "parser/parser.h"
#include <stdarg.h>

typedef struct {
    char *output;
    int capacity;
    int length;
} CodeGen;

CodeGen* codegen_new(void);
void codegen_free(CodeGen *codegen);
void codegen_append(CodeGen *codegen, const char *code);
void codegen_appendf(CodeGen *codegen, const char *format, ...);
int transpile_to_c(ASTNode *ast, const char *output_file);
int transpile_to_c_optimized(ASTNode *ast, const char *output_file);
int generate_header(ASTNode *ast, const char *module_name, const char *output_file);

// Optimization functions
ASTNode* optimize_ast(ASTNode *ast);
ASTNode* eliminate_dead_code(ASTNode *ast);
ASTNode* fold_constants(ASTNode *ast);
ASTNode* inline_functions(ASTNode *ast);
ASTNode* optimize_loops(ASTNode *ast);
void optimize_struct_layout(ASTNode *ast);

#endif