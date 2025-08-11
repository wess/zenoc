#ifndef TRANSPILER_INFERENCE_H
#define TRANSPILER_INFERENCE_H

#include "parser/parser.h"
#include <stdbool.h>

typedef struct TypeInfo {
    char *name;           // Type name (int, string, f64, etc.)
    bool is_generic;      // Is this a generic type parameter?
    bool is_inferred;     // Was this type inferred or explicitly specified?
    char *generic_param;  // For generics: the parameter name (T, U, etc.)
    struct TypeInfo *element_type; // For arrays/containers
} TypeInfo;

// Type inference functions
TypeInfo* infer_expression_type(ASTNode *expr);
TypeInfo* infer_variable_type(ASTNode *var_node);
TypeInfo* infer_function_return_type(ASTNode *func_node);
TypeInfo* infer_binary_op_type(ASTNode *left, ASTNode *right, const char *operator);

// Type information creation
TypeInfo* type_info_new(const char *name, bool is_generic, bool is_inferred);
TypeInfo* type_info_primitive(const char *name);
TypeInfo* type_info_generic(const char *param_name);
void type_info_free(TypeInfo *type);

// Type utilities
bool types_compatible(TypeInfo *a, TypeInfo *b);
char* type_to_c_type(TypeInfo *type);
bool is_numeric_type(const char *type_name);
bool is_string_type(const char *type_name);

// Enhanced type inference with context
TypeInfo* infer_with_context(ASTNode *node, TypeInfo *expected_type);

#endif