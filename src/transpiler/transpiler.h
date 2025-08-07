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

#endif