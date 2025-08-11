#include "transpiler/inference.h"
#include "common/common.h"
#include <string.h>

TypeInfo* type_info_new(const char *name, bool is_generic, bool is_inferred) {
    TypeInfo *type = zeno_malloc(sizeof(TypeInfo));
    type->name = name ? zeno_strdup(name) : NULL;
    type->is_generic = is_generic;
    type->is_inferred = is_inferred;
    type->generic_param = NULL;
    type->element_type = NULL;
    return type;
}

TypeInfo* type_info_primitive(const char *name) {
    return type_info_new(name, false, false);
}

TypeInfo* type_info_generic(const char *param_name) {
    TypeInfo *type = type_info_new(param_name, true, true);
    type->generic_param = zeno_strdup(param_name);
    return type;
}

void type_info_free(TypeInfo *type) {
    if (!type) return;
    
    if (type->name) free(type->name);
    if (type->generic_param) free(type->generic_param);
    if (type->element_type) type_info_free(type->element_type);
    free(type);
}

bool is_numeric_type(const char *type_name) {
    if (!type_name) return false;
    return strcmp(type_name, "int") == 0 || 
           strcmp(type_name, "i32") == 0 ||
           strcmp(type_name, "i64") == 0 ||
           strcmp(type_name, "f32") == 0 ||
           strcmp(type_name, "f64") == 0 ||
           strcmp(type_name, "double") == 0 ||
           strcmp(type_name, "float") == 0;
}

bool is_string_type(const char *type_name) {
    if (!type_name) return false;
    return strcmp(type_name, "string") == 0 || 
           strcmp(type_name, "str") == 0 ||
           strcmp(type_name, "char*") == 0;
}

char* type_to_c_type(TypeInfo *type) {
    if (!type || !type->name) return zeno_strdup("void");
    
    // Handle primitive type mappings
    if (strcmp(type->name, "int") == 0) return zeno_strdup("int");
    if (strcmp(type->name, "i32") == 0) return zeno_strdup("int32_t");
    if (strcmp(type->name, "i64") == 0) return zeno_strdup("int64_t");
    if (strcmp(type->name, "f32") == 0) return zeno_strdup("float");
    if (strcmp(type->name, "f64") == 0) return zeno_strdup("double");
    if (strcmp(type->name, "string") == 0) return zeno_strdup("char*");
    if (strcmp(type->name, "bool") == 0) return zeno_strdup("bool");
    if (strcmp(type->name, "void") == 0) return zeno_strdup("void");
    
    // For custom types, return as-is
    return zeno_strdup(type->name);
}

bool types_compatible(TypeInfo *a, TypeInfo *b) {
    if (!a || !b) return false;
    
    // Same type names are compatible
    if (a->name && b->name && strcmp(a->name, b->name) == 0) {
        return true;
    }
    
    // Generic types are compatible with any concrete type
    if (a->is_generic || b->is_generic) {
        return true;
    }
    
    // Numeric type compatibility
    if (is_numeric_type(a->name) && is_numeric_type(b->name)) {
        return true;
    }
    
    // String type compatibility
    if (is_string_type(a->name) && is_string_type(b->name)) {
        return true;
    }
    
    return false;
}

TypeInfo* infer_expression_type(ASTNode *expr) {
    if (!expr) return type_info_primitive("void");
    
    switch (expr->type) {
        case NODE_NUMBER: {
            // Enhanced number type inference
            if (expr->value) {
                if (strchr(expr->value, '.') || strchr(expr->value, 'f') || strchr(expr->value, 'F')) {
                    // Contains decimal point or float suffix
                    if (strchr(expr->value, 'f') || strchr(expr->value, 'F')) {
                        return type_info_primitive("f32");
                    } else {
                        return type_info_primitive("f64");
                    }
                } else {
                    // Integer - infer size based on value
                    long long val = strtoll(expr->value, NULL, 10);
                    if (val >= INT32_MIN && val <= INT32_MAX) {
                        return type_info_primitive("int");
                    } else {
                        return type_info_primitive("i64");
                    }
                }
            }
            return type_info_primitive("int");
        }
        
        case NODE_STRING:
        case NODE_STRING_INTERPOLATED:
            return type_info_primitive("string");
        
        case NODE_CHAR:
            return type_info_primitive("char");
        
        case NODE_BOOLEAN:
            return type_info_primitive("bool");
        
        case NODE_ATOM:
            return type_info_primitive("atom");
        
        case NODE_BINARY_OP: {
            if (expr->child_count >= 3) {
                ASTNode *left = expr->children[0];
                ASTNode *right = expr->children[1];
                const char *op = expr->children[2]->value;
                
                return infer_binary_op_type(left, right, op);
            }
            return type_info_primitive("int");
        }
        
        case NODE_CALL: {
            // For function calls, we'd need to look up the function signature
            // For now, return a generic type
            return type_info_primitive("auto");
        }
        
        case NODE_STRUCT_INIT: {
            if (expr->child_count >= 1) {
                ASTNode *struct_name = expr->children[0];
                return type_info_primitive(struct_name->value);
            }
            return type_info_primitive("struct");
        }
        
        case NODE_ARRAY: {
            // Array type inference - infer element type from first element
            if (expr->child_count > 0) {
                TypeInfo *elem_type = infer_expression_type(expr->children[0]);
                TypeInfo *array_type = type_info_primitive("Array");
                array_type->element_type = elem_type;
                return array_type;
            }
            return type_info_primitive("Array");
        }
        
        default:
            return type_info_primitive("auto");
    }
}

TypeInfo* infer_binary_op_type(ASTNode *left, ASTNode *right, const char *operator) {
    TypeInfo *left_type = infer_expression_type(left);
    TypeInfo *right_type = infer_expression_type(right);
    
    // Comparison operators always return bool
    if (strcmp(operator, "==") == 0 || strcmp(operator, "!=") == 0 ||
        strcmp(operator, "<") == 0 || strcmp(operator, "<=") == 0 ||
        strcmp(operator, ">") == 0 || strcmp(operator, ">=") == 0 ||
        strcmp(operator, "&&") == 0 || strcmp(operator, "||") == 0) {
        
        type_info_free(left_type);
        type_info_free(right_type);
        return type_info_primitive("bool");
    }
    
    // Arithmetic operators - promote to higher precision type
    if (strcmp(operator, "+") == 0 || strcmp(operator, "-") == 0 ||
        strcmp(operator, "*") == 0 || strcmp(operator, "/") == 0 ||
        strcmp(operator, "%") == 0) {
        
        // String concatenation
        if (is_string_type(left_type->name) || is_string_type(right_type->name)) {
            type_info_free(left_type);
            type_info_free(right_type);
            return type_info_primitive("string");
        }
        
        // Numeric promotion rules
        if (is_numeric_type(left_type->name) && is_numeric_type(right_type->name)) {
            // f64 > f32 > i64 > i32 > int
            if (strcmp(left_type->name, "f64") == 0 || strcmp(right_type->name, "f64") == 0) {
                type_info_free(left_type);
                type_info_free(right_type);
                return type_info_primitive("f64");
            }
            if (strcmp(left_type->name, "f32") == 0 || strcmp(right_type->name, "f32") == 0) {
                type_info_free(left_type);
                type_info_free(right_type);
                return type_info_primitive("f32");
            }
            if (strcmp(left_type->name, "i64") == 0 || strcmp(right_type->name, "i64") == 0) {
                type_info_free(left_type);
                type_info_free(right_type);
                return type_info_primitive("i64");
            }
        }
        
        // Default to left operand type
        TypeInfo *result = type_info_primitive(left_type->name);
        type_info_free(left_type);
        type_info_free(right_type);
        return result;
    }
    
    // Default to left operand type
    TypeInfo *result = type_info_primitive(left_type->name);
    type_info_free(left_type);
    type_info_free(right_type);
    return result;
}

TypeInfo* infer_variable_type(ASTNode *var_node) {
    if (!var_node || var_node->child_count < 2) {
        return type_info_primitive("auto");
    }
    
    // Check if type is explicitly specified
    if (var_node->child_count >= 3) {
        ASTNode *type_node = var_node->children[2];
        if (type_node && type_node->value) {
            return type_info_primitive(type_node->value);
        }
    }
    
    // Infer from initializer expression
    ASTNode *init_expr = var_node->children[1];
    return infer_expression_type(init_expr);
}

TypeInfo* infer_function_return_type(ASTNode *func_node) {
    if (!func_node) return type_info_primitive("void");
    
    // Look for explicit return type
    for (int i = 1; i < func_node->child_count; i++) {
        ASTNode *child = func_node->children[i];
        if (child->type == NODE_IDENTIFIER && i == func_node->child_count - 2) {
            // This might be the return type (second to last child before body)
            return type_info_primitive(child->value);
        }
    }
    
    // Try to infer from return statements in function body
    ASTNode *body = NULL;
    for (int i = 0; i < func_node->child_count; i++) {
        if (func_node->children[i]->type == NODE_BLOCK) {
            body = func_node->children[i];
            break;
        }
    }
    
    if (body) {
        for (int i = 0; i < body->child_count; i++) {
            ASTNode *stmt = body->children[i];
            if (stmt->type == NODE_RETURN && stmt->child_count > 0) {
                return infer_expression_type(stmt->children[0]);
            }
        }
    }
    
    return type_info_primitive("void");
}

TypeInfo* infer_with_context(ASTNode *node, TypeInfo *expected_type) {
    TypeInfo *inferred = infer_expression_type(node);
    
    if (!expected_type) {
        return inferred;
    }
    
    // If types are compatible, prefer the expected type
    if (types_compatible(inferred, expected_type)) {
        type_info_free(inferred);
        return type_info_primitive(expected_type->name);
    }
    
    // Otherwise, keep the inferred type
    return inferred;
}