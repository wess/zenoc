#ifndef MEMORY_H
#define MEMORY_H

#include "transpiler.h"
#include "parser/parser.h"

// Automatic memory management functions
void generate_allocation(CodeGen *codegen, const char *type, const char *name, ASTNode *value, ASTNode *context);
void generate_cleanup(CodeGen *codegen, const char *name, const char *type);
void generate_type_predicates(CodeGen *codegen);

// Cleanup tracking for automatic memory management
void start_scope_tracking(CodeGen *codegen);
void end_scope_tracking(CodeGen *codegen);
void track_heap_allocation(const char *name, const char *type);

#endif