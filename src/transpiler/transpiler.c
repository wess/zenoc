#include "transpiler/transpiler.h"
#include "transpiler/memory.h"
#include "common/common.h"
#include <ctype.h>

#define INITIAL_CAPACITY 1024

CodeGen* codegen_new(void) {
    CodeGen *codegen = zeno_malloc(sizeof(CodeGen));
    codegen->capacity = INITIAL_CAPACITY;
    codegen->length = 0;
    codegen->output = zeno_malloc(codegen->capacity);
    codegen->output[0] = '\0';
    return codegen;
}

void codegen_free(CodeGen *codegen) {
    if (codegen) {
        if (codegen->output) {
            free(codegen->output);
        }
        free(codegen);
    }
}

void codegen_append(CodeGen *codegen, const char *code) {
    int code_len = strlen(code);
    
    while (codegen->length + code_len + 1 >= codegen->capacity) {
        codegen->capacity *= 2;
        codegen->output = zeno_realloc(codegen->output, codegen->capacity);
    }
    
    strcat(codegen->output, code);
    codegen->length += code_len;
}

void codegen_appendf(CodeGen *codegen, const char *format, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    codegen_append(codegen, buffer);
}

// Forward declarations
static void transpile_expression(CodeGen *codegen, ASTNode *node);
static void transpile_statement(CodeGen *codegen, ASTNode *node);
static void transpile_match_arm(CodeGen *codegen, ASTNode *pattern, ASTNode *expression);
static const char* map_zeno_type_to_c(const char *zeno_type);
static void transpile_interpolated_string(CodeGen *codegen, const char *template);
static void transpile_import_statement(CodeGen *codegen, ASTNode *node);

static const char* map_zeno_type_to_c(const char *zeno_type) {
    if (strcmp(zeno_type, "string") == 0) return "char*";
    if (strcmp(zeno_type, "int") == 0) return "int";
    if (strcmp(zeno_type, "f64") == 0) return "double";
    if (strcmp(zeno_type, "f32") == 0) return "float";
    if (strcmp(zeno_type, "bool") == 0) return "int";
    if (strcmp(zeno_type, "char") == 0) return "char";
    if (strcmp(zeno_type, "i8") == 0) return "int8_t";
    if (strcmp(zeno_type, "i16") == 0) return "int16_t";
    if (strcmp(zeno_type, "i32") == 0) return "int32_t";
    if (strcmp(zeno_type, "i64") == 0) return "int64_t";
    if (strcmp(zeno_type, "u8") == 0) return "uint8_t";
    if (strcmp(zeno_type, "u16") == 0) return "uint16_t";
    if (strcmp(zeno_type, "u32") == 0) return "uint32_t";
    if (strcmp(zeno_type, "u64") == 0) return "uint64_t";
    if (strcmp(zeno_type, "atom") == 0) return "int"; // atoms as integers
    return "int"; // default
}

static void transpile_expression(CodeGen *codegen, ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_NUMBER:
            codegen_append(codegen, node->value);
            break;
            
        case NODE_STRING:
            codegen_appendf(codegen, "\"%s\"", node->value);
            break;
            
        case NODE_STRING_INTERPOLATED:
            // Implement proper string interpolation with sprintf
            transpile_interpolated_string(codegen, node->value);
            break;
            
        case NODE_CHAR:
            codegen_appendf(codegen, "'%s'", node->value);
            break;
            
        case NODE_BOOLEAN:
            if (strcmp(node->value, "true") == 0) {
                codegen_append(codegen, "1");
            } else {
                codegen_append(codegen, "0");
            }
            break;
            
        case NODE_ATOM:
            // Convert atoms to enum-like constants
            // :ok -> ATOM_OK, :error -> ATOM_ERROR
            {
                char *atom_name = zeno_malloc(strlen(node->value) + 10);
                snprintf(atom_name, strlen(node->value) + 10, "ATOM_%s", node->value + 1); // skip ':'
                
                // Convert to uppercase
                for (char *p = atom_name + 5; *p; p++) {
                    *p = toupper(*p);
                }
                
                codegen_append(codegen, atom_name);
                free(atom_name);
            }
            break;
            
        case NODE_IDENTIFIER:
            codegen_append(codegen, node->value);
            break;
            
        case NODE_BINARY_OP:
            if (node->child_count >= 2) {
                codegen_append(codegen, "(");
                transpile_expression(codegen, node->children[0]);
                codegen_appendf(codegen, " %s ", node->value);
                transpile_expression(codegen, node->children[1]);
                codegen_append(codegen, ")");
            }
            break;
            
        case NODE_UNARY_OP:
            if (node->child_count >= 1) {
                codegen_appendf(codegen, "%s", node->value);
                transpile_expression(codegen, node->children[0]);
            }
            break;
            
        case NODE_TYPE_CHECK:
            // Type check expressions like is_string(x)
            codegen_append(codegen, node->value);
            codegen_append(codegen, "(");
            if (node->child_count >= 1) {
                transpile_expression(codegen, node->children[0]);
            }
            codegen_append(codegen, ")");
            break;
            
        case NODE_CALL:
            if (node->child_count >= 1) {
                transpile_expression(codegen, node->children[0]); // function name
                codegen_append(codegen, "(");
                
                for (int i = 1; i < node->child_count; i++) {
                    if (i > 1) codegen_append(codegen, ", ");
                    transpile_expression(codegen, node->children[i]);
                }
                
                codegen_append(codegen, ")");
            }
            break;
            
        case NODE_FIELD_ACCESS:
            if (node->child_count >= 2) {
                transpile_expression(codegen, node->children[0]);
                codegen_append(codegen, ".");
                transpile_expression(codegen, node->children[1]);
            }
            break;
            
        case NODE_RANGE:
            // Ranges need special handling - for now, just comment
            codegen_appendf(codegen, "/* range %s */", node->value);
            break;
            
        default:
            // For other node types, try to transpile as statement
            transpile_statement(codegen, node);
            break;
    }
}

static void transpile_node(CodeGen *codegen, ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_PROGRAM:
            codegen_append(codegen, "#include <stdio.h>\n");
            codegen_append(codegen, "#include <stdlib.h>\n");
            codegen_append(codegen, "#include <stdint.h>\n");
            codegen_append(codegen, "#include <stdbool.h>\n\n");
            
            // Add atom definitions
            codegen_append(codegen, "// Atom definitions\n");
            codegen_append(codegen, "#define ATOM_OK 1\n");
            codegen_append(codegen, "#define ATOM_ERROR 2\n");
            codegen_append(codegen, "#define ATOM_TRUE 3\n");
            codegen_append(codegen, "#define ATOM_FALSE 4\n");
            codegen_append(codegen, "#define ATOM_NIL 5\n");
            codegen_append(codegen, "#define ATOM_PENDING 6\n");
            codegen_append(codegen, "// Add more atoms as needed\n\n");
            
            // Add common function declarations
            codegen_append(codegen, "void println(const char* msg) { printf(\"%s\\n\", msg); }\n");
            
            // Add type checking macros
            codegen_append(codegen, "\n// Type checking support\n");
            codegen_append(codegen, "typedef enum { TYPE_INT, TYPE_FLOAT, TYPE_STRING, TYPE_BOOL, TYPE_ATOM, TYPE_NIL, TYPE_OTHER } TypeTag;\n");
            codegen_append(codegen, "#define is_string(x) ((x)->type == TYPE_STRING)\n");
            codegen_append(codegen, "#define is_int(x) ((x)->type == TYPE_INT)\n");
            codegen_append(codegen, "#define is_float(x) ((x)->type == TYPE_FLOAT)\n");
            codegen_append(codegen, "#define is_bool(x) ((x)->type == TYPE_BOOL)\n");
            codegen_append(codegen, "#define is_atom(x) ((x)->type == TYPE_ATOM)\n");
            codegen_append(codegen, "#define is_nil(x) ((x)->type == TYPE_NIL)\n\n");
            
            for (int i = 0; i < node->child_count; i++) {
                transpile_node(codegen, node->children[i]);
            }
            break;
            
        case NODE_VARIABLE: {
            if (node->child_count < 2) break;
            
            ASTNode *name = node->children[0];
            ASTNode *value = node->children[1];
            
            // Simple type inference based on the value
            const char *c_type = "int"; // default
            if (value->type == NODE_STRING || value->type == NODE_STRING_INTERPOLATED) {
                c_type = "char*";
            } else if (value->type == NODE_NUMBER && (strchr(value->value, '.') || strchr(value->value, 'f'))) {
                c_type = "double";
            } else if (value->type == NODE_BOOLEAN) {
                c_type = "int";
            } else if (value->type == NODE_ATOM) {
                c_type = "int"; // atoms are represented as integers
            }
            
            // Use automatic memory allocation system
            generate_allocation(codegen, c_type, name->value, value, node);
            transpile_expression(codegen, value);
            codegen_append(codegen, ";\n");
            
            break;
        }
            
        case NODE_FUNCTION: {
            if (node->child_count < 1) break;
            
            ASTNode *name = node->children[0];
            
            // Check for guard clause
            ASTNode *guard = NULL;
            for (int i = 1; i < node->child_count; i++) {
                if (node->children[i]->type == NODE_GUARD_CLAUSE) {
                    guard = node->children[i];
                    break;
                }
            }
            
            // Find parameters and return type
            ASTNode *return_type = NULL;
            int param_start = 1;
            int param_end = node->child_count;
            
            // Look for return type (last non-block child)
            if (node->child_count > 1) {
                ASTNode *last_child = node->children[node->child_count - 1];
                if (last_child->type == NODE_BLOCK) {
                    param_end = node->child_count - 1;
                    // Check if second-to-last is return type
                    if (node->child_count > 2 && 
                        node->children[node->child_count - 2]->type == NODE_IDENTIFIER) {
                        return_type = node->children[node->child_count - 2];
                        param_end = node->child_count - 2;
                    }
                } else if (last_child->type == NODE_IDENTIFIER) {
                    return_type = last_child;
                    param_end = node->child_count - 1;
                }
            }
            
            // Generate return type
            const char *c_return_type = "void";
            if (return_type) {
                c_return_type = map_zeno_type_to_c(return_type->value);
            } else if (strcmp(name->value, "main") == 0) {
                c_return_type = "int";
            }
            
            // Generate function signature (with guard suffix if present)
            if (guard) {
                // For guarded functions, add a suffix to make them unique
                static int guard_counter = 0;
                codegen_appendf(codegen, "%s %s_guard_%d(", c_return_type, name->value, guard_counter++);
                
                // Add comment about the guard
                codegen_append(codegen, "/* when ");
                if (guard->child_count > 0) {
                    // Simple representation of guard condition
                    codegen_append(codegen, "... */");
                }
            } else {
                codegen_appendf(codegen, "%s %s(", c_return_type, name->value);
            }
            
            // Generate parameters
            bool has_params = false;
            for (int i = param_start; i < param_end; i++) {
                ASTNode *param = node->children[i];
                if (param->type == NODE_PARAMETER && param->child_count >= 2) {
                    if (has_params) codegen_append(codegen, ", ");
                    
                    ASTNode *param_name = param->children[0];
                    ASTNode *param_type = param->children[1];
                    
                    const char *c_param_type = map_zeno_type_to_c(param_type->value);
                    codegen_appendf(codegen, "%s %s", c_param_type, param_name->value);
                    has_params = true;
                }
            }
            
            if (!has_params) {
                codegen_append(codegen, "void");
            }
            
            codegen_append(codegen, ") {\n");
            
            // Start tracking allocations for this function scope
            start_scope_tracking(codegen);
            
            // Parse function body if present
            ASTNode *body = NULL;
            if (node->child_count > 1) {
                ASTNode *last_child = node->children[node->child_count - 1];
                if (last_child->type == NODE_BLOCK) {
                    body = last_child;
                }
            }
            
            if (body) {
                // Transpile function body statements
                for (int i = 0; i < body->child_count; i++) {
                    codegen_append(codegen, "    ");
                    transpile_statement(codegen, body->children[i]);
                }
            }
            
            // Generate automatic cleanup before function exit
            end_scope_tracking(codegen);
            
            // Special handling for main function
            if (strcmp(name->value, "main") == 0) {
                codegen_append(codegen, "    return 0;\n");
            }
            
            codegen_append(codegen, "}\n\n");
            break;
        }
        
        case NODE_IF: {
            if (node->child_count >= 2) {
                codegen_append(codegen, "if (");
                transpile_expression(codegen, node->children[0]); // condition
                codegen_append(codegen, ") {\n");
                
                // Then block - properly transpile statements
                ASTNode *then_block = node->children[1];
                if (then_block && then_block->type == NODE_BLOCK) {
                    for (int i = 0; i < then_block->child_count; i++) {
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, then_block->children[i]);
                    }
                } else if (then_block) {
                    // Single statement, not a block
                    codegen_append(codegen, "    ");
                    transpile_statement(codegen, then_block);
                }
                
                codegen_append(codegen, "}\n");
                
                // Handle else block if present
                if (node->child_count >= 3) {
                    ASTNode *else_block = node->children[2];
                    codegen_append(codegen, "else {\n");
                    
                    if (else_block && else_block->type == NODE_BLOCK) {
                        for (int i = 0; i < else_block->child_count; i++) {
                            codegen_append(codegen, "    ");
                            transpile_statement(codegen, else_block->children[i]);
                        }
                    } else if (else_block) {
                        // Single statement or another if (else if)
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, else_block);
                    }
                    
                    codegen_append(codegen, "}\n");
                }
            }
            break;
        }
        
        case NODE_MATCH: {
            if (node->child_count >= 2) {
                // Generate switch statement for match
                codegen_append(codegen, "switch (");
                transpile_expression(codegen, node->children[0]); // match expression
                codegen_append(codegen, ") {\n");
                
                // Generate cases for each match arm
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *arm = node->children[i];
                    if (arm->type == NODE_MATCH_ARM && arm->child_count >= 2) {
                        ASTNode *pattern = arm->children[0];
                        ASTNode *expression = arm->children[1];
                        
                        transpile_match_arm(codegen, pattern, expression);
                    }
                }
                
                codegen_append(codegen, "}\n");
            }
            break;
        }
        
        case NODE_FOR: {
            if (node->child_count >= 3) {
                ASTNode *var = node->children[0];
                ASTNode *iterable = node->children[1];
                ASTNode *body = node->children[2];
                
                // Generate C for loop
                if (iterable->type == NODE_RANGE) {
                    if (iterable->child_count >= 2) {
                        ASTNode *start = iterable->children[0];
                        ASTNode *end = iterable->children[1];
                        bool inclusive = strcmp(iterable->value, "..=") == 0;
                        
                        codegen_appendf(codegen, "for (int %s = ", var->value);
                        transpile_expression(codegen, start);
                        codegen_appendf(codegen, "; %s %s ", var->value, inclusive ? "<=" : "<");
                        transpile_expression(codegen, end);
                        codegen_appendf(codegen, "; %s++) {\n", var->value);
                        
                        // Transpile loop body
                        if (body && body->type == NODE_BLOCK) {
                            for (int i = 0; i < body->child_count; i++) {
                                codegen_append(codegen, "    ");
                                transpile_statement(codegen, body->children[i]);
                            }
                        } else if (body) {
                            codegen_append(codegen, "    ");
                            transpile_statement(codegen, body);
                        }
                        
                        codegen_append(codegen, "}\n");
                    }
                } else {
                    // For-in loop (arrays, etc.) - basic implementation
                    codegen_appendf(codegen, "// for-in loop over %s\n", var->value);
                    codegen_append(codegen, "{\n");
                    
                    if (body && body->type == NODE_BLOCK) {
                        for (int i = 0; i < body->child_count; i++) {
                            codegen_append(codegen, "    ");
                            transpile_statement(codegen, body->children[i]);
                        }
                    } else if (body) {
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, body);
                    }
                    
                    codegen_append(codegen, "}\n");
                }
            }
            break;
        }
        
        case NODE_WHILE: {
            if (node->child_count >= 2) {
                codegen_append(codegen, "while (");
                transpile_expression(codegen, node->children[0]); // condition
                codegen_append(codegen, ") {\n");
                
                // Transpile while loop body
                ASTNode *body = node->children[1];
                if (body && body->type == NODE_BLOCK) {
                    for (int i = 0; i < body->child_count; i++) {
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, body->children[i]);
                    }
                } else if (body) {
                    codegen_append(codegen, "    ");
                    transpile_statement(codegen, body);
                }
                
                codegen_append(codegen, "}\n");
            }
            break;
        }
        
        case NODE_RETURN: {
            codegen_append(codegen, "return");
            if (node->child_count >= 1) {
                codegen_append(codegen, " ");
                transpile_expression(codegen, node->children[0]);
            }
            codegen_append(codegen, ";\n");
            break;
        }
        
        case NODE_BREAK:
            codegen_append(codegen, "break;\n");
            break;
            
        case NODE_CONTINUE:
            codegen_append(codegen, "continue;\n");
            break;
            
        case NODE_IMPORT:
            // Handle file-based imports
            transpile_import_statement(codegen, node);
            break;
            
        case NODE_IDENTIFIER:
            codegen_append(codegen, node->value);
            break;
            
        case NODE_NUMBER:
            codegen_append(codegen, node->value);
            break;
            
        case NODE_STRING:
            codegen_appendf(codegen, "\"%s\"", node->value);
            break;
            
        case NODE_CALL:
            // Handle function calls
            break;
            
        case NODE_STRUCT:
            // Generate C struct
            if (node->child_count >= 1) {
                ASTNode *name = node->children[0];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public struct\n");
                }
                
                codegen_appendf(codegen, "typedef struct {\n");
                
                // Generate fields (skip name and optional trait)
                int field_start = 1;
                if (node->child_count > 1 && node->children[1]->type == NODE_IDENTIFIER) {
                    // Has trait conformance, skip it
                    field_start = 2;
                }
                
                for (int i = field_start; i < node->child_count; i++) {
                    ASTNode *field = node->children[i];
                    if (field->type == NODE_FIELD && field->child_count >= 1) {
                        ASTNode *field_name = field->children[0];
                        ASTNode *field_type = field->child_count > 1 ? field->children[1] : NULL;
                        
                        if (field_type) {
                            // Map Zeno types to C types
                            const char *c_type = "int"; // default
                            if (strcmp(field_type->value, "string") == 0) c_type = "char*";
                            else if (strcmp(field_type->value, "f64") == 0) c_type = "double";
                            else if (strcmp(field_type->value, "f32") == 0) c_type = "float";
                            else if (strcmp(field_type->value, "bool") == 0) c_type = "int";
                            
                            codegen_appendf(codegen, "    %s %s;\n", c_type, field_name->value);
                        } else {
                            codegen_appendf(codegen, "    int %s; // inferred type\n", field_name->value);
                        }
                    }
                }
                
                codegen_appendf(codegen, "} %s;\n\n", name->value);
            }
            break;
            
        case NODE_EXTEND:
            // Generate C functions for methods
            if (node->child_count >= 1) {
                ASTNode *type_name = node->children[0];
                codegen_appendf(codegen, "// Extension methods for %s\n", type_name->value);
                
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *method = node->children[i];
                    if (method->type == NODE_FUNCTION) {
                        // Generate method as C function with type prefix
                        transpile_node(codegen, method);
                    }
                }
                codegen_append(codegen, "\n");
            }
            break;
            
        case NODE_ENUM:
            // Generate C enum
            if (node->child_count >= 1) {
                ASTNode *name = node->children[0];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public enum\n");
                }
                
                codegen_appendf(codegen, "typedef enum {\n");
                
                // Generate enum variants
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *variant = node->children[i];
                    if (variant->child_count >= 1) {
                        ASTNode *variant_name = variant->children[0];
                        codegen_appendf(codegen, "    %s_%s", name->value, variant_name->value);
                        if (i < node->child_count - 1) {
                            codegen_append(codegen, ",");
                        }
                        codegen_append(codegen, "\n");
                    }
                }
                
                codegen_appendf(codegen, "} %s;\n\n", name->value);
            }
            break;
            
        case NODE_TRAIT:
            // Generate C function pointers or comments for trait
            if (node->child_count >= 1) {
                ASTNode *name = node->children[0];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public trait\n");
                }
                
                codegen_appendf(codegen, "// Trait: %s\n", name->value);
                codegen_appendf(codegen, "// Method signatures:\n");
                
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *method = node->children[i];
                    if (method->type == NODE_FUNCTION && method->child_count >= 1) {
                        ASTNode *method_name = method->children[0];
                        codegen_appendf(codegen, "// - %s\n", method_name->value);
                    }
                }
                
                codegen_append(codegen, "\n");
            }
            break;
            
        case NODE_STRING_INTERPOLATED:
            // For now, treat like regular string
            codegen_appendf(codegen, "\"%s\"", node->value);
            break;
            
        case NODE_FIELD:
            // Fields are handled in struct context
            break;
            
        case NODE_TYPE_ANNOTATION:
            // Type annotations are handled in context
            break;
            
        case NODE_GUARD_CLAUSE:
            // Guards are handled in function context
            break;
            
        case NODE_GUARDED_FUNCTION:
            // Collection of overloaded functions with guards
            // Generate dispatcher function
            if (node->child_count > 0) {
                ASTNode *base_name = node->children[0];
                codegen_appendf(codegen, "// Dispatcher for guarded function %s\n", base_name->value);
                
                // Generate each guarded variant
                for (int i = 1; i < node->child_count; i++) {
                    transpile_node(codegen, node->children[i]);
                }
            }
            break;
            
        // Handle all new node types
        case NODE_CHAR:
        case NODE_BOOLEAN:
        case NODE_ATOM:
        case NODE_MATCH_ARM:
        case NODE_PATTERN:
        case NODE_PARAMETER:
        case NODE_EXPRESSION:
        case NODE_BINARY_OP:
        case NODE_UNARY_OP:
        case NODE_BLOCK:
        case NODE_ARRAY:
        case NODE_STRUCT_INIT:
        case NODE_FIELD_ACCESS:
        case NODE_RANGE:
        case NODE_TYPE_CHECK:
            // These are handled by transpile_expression or in context
            transpile_expression(codegen, node);
            break;
    }
}

static void transpile_interpolated_string(CodeGen *codegen, const char *template) {
    // Parse template string like "Hello, {name}! Welcome to {APP_NAME} v{VERSION}"
    // Generate sprintf call with proper format string and arguments
    
    // For now, implement a simple version that supports basic variable interpolation
    // This is a basic implementation - a full version would parse the {} expressions
    
    int buffer_size = 256; // Default buffer for interpolated string
    codegen_append(codegen, "({\n");
    codegen_appendf(codegen, "    char* _interp_buffer = malloc(%d);\n", buffer_size);
    
    // Count placeholders and build format string
    char *format_str = zeno_malloc(strlen(template) * 2 + 1);
    char *args_str = zeno_malloc(strlen(template) * 2 + 1);
    format_str[0] = '\0';
    args_str[0] = '\0';
    
    int arg_count = 0;
    const char *src = template;
    char *fmt_ptr = format_str;
    
    while (*src) {
        if (*src == '{') {
            // Find the closing brace
            const char *end = strchr(src + 1, '}');
            if (end) {
                // Extract variable name
                int var_len = end - src - 1;
                char var_name[64];
                strncpy(var_name, src + 1, var_len);
                var_name[var_len] = '\0';
                
                // Add format specifier (assume %s for now - would need type checking)
                strcpy(fmt_ptr, "%s");
                fmt_ptr += 2;
                
                // Add argument - dereference if it's a heap pointer
                if (arg_count > 0) {
                    strcat(args_str, ", ");
                }
                strcat(args_str, "*");  // Dereference heap-allocated strings
                strcat(args_str, var_name);
                arg_count++;
                
                src = end + 1;
            } else {
                // No closing brace, treat as literal
                *fmt_ptr++ = *src++;
            }
        } else {
            *fmt_ptr++ = *src++;
        }
    }
    *fmt_ptr = '\0';
    
    // Generate sprintf call
    codegen_appendf(codegen, "    sprintf(_interp_buffer, \"%s\"", format_str);
    if (arg_count > 0) {
        codegen_appendf(codegen, ", %s", args_str);
    }
    codegen_append(codegen, ");\n");
    codegen_append(codegen, "    _interp_buffer;\n");
    codegen_append(codegen, "})");
    
    free(format_str);
    free(args_str);
}

static void transpile_import_statement(CodeGen *codegen, ASTNode *node) {
    // File-based module system: convert Zeno imports to C includes
    // Examples:
    // import { println } from "std/io" -> #include "std/io.h"  
    // import * as Math from "std/math" -> #include "std/math.h"
    // import calculate from "./utils" -> #include "utils.h"
    
    bool is_re_export = node->value && strcmp(node->value, "pub") == 0;
    
    // Find the module path (last child is typically the path)
    char *module_path = NULL;
    for (int i = 0; i < node->child_count; i++) {
        ASTNode *child = node->children[i];
        if (child->type == NODE_STRING) {
            module_path = child->value;
            break;
        }
    }
    
    if (module_path) {
        // Convert module path to C header path
        char header_path[256];
        
        // Handle relative imports (./filename -> filename.h)
        if (strncmp(module_path, "./", 2) == 0) {
            snprintf(header_path, sizeof(header_path), "%s.h", module_path + 2);
        }
        // Handle standard library imports (std/module -> std/module.h)  
        else if (strncmp(module_path, "std/", 4) == 0) {
            snprintf(header_path, sizeof(header_path), "%s.h", module_path);
        }
        // Handle other imports
        else {
            snprintf(header_path, sizeof(header_path), "%s.h", module_path);
        }
        
        if (is_re_export) {
            codegen_appendf(codegen, "// Re-export from %s\n", module_path);
        }
        
        codegen_appendf(codegen, "#include \"%s\"\n", header_path);
        
        // TODO: Add symbol resolution and extern declarations for specific imports
        // For now, just include the header which should provide the symbols
    } else {
        // Fallback for malformed imports
        if (is_re_export) {
            codegen_append(codegen, "// public re-export (malformed)\n");
        } else {
            codegen_append(codegen, "// import (malformed)\n");
        }
    }
}

static void transpile_match_arm(CodeGen *codegen, ASTNode *pattern, ASTNode *expression) {
    if (!pattern || !expression) return;
    
    if (pattern->type == NODE_PATTERN) {
        if (strcmp(pattern->value, "literal") == 0 && pattern->child_count >= 1) {
            // case ATOM_OK: or case 42:
            codegen_append(codegen, "    case ");
            transpile_expression(codegen, pattern->children[0]);
            codegen_append(codegen, ":\n        ");
            transpile_expression(codegen, expression);
            codegen_append(codegen, ";\n        break;\n");
        } else if (strcmp(pattern->value, "wildcard") == 0) {
            // default:
            codegen_append(codegen, "    default:\n        ");
            transpile_expression(codegen, expression);
            codegen_append(codegen, ";\n        break;\n");
        } else if (strcmp(pattern->value, "variable") == 0 && pattern->child_count >= 1) {
            // Variable binding - treat as default for now
            codegen_append(codegen, "    default: {\n");
            codegen_append(codegen, "        // Variable binding: ");
            codegen_append(codegen, pattern->children[0]->value);
            codegen_append(codegen, "\n        ");
            transpile_expression(codegen, expression);
            codegen_append(codegen, ";\n        break;\n    }\n");
        }
    }
}

static void transpile_statement(CodeGen *codegen, ASTNode *node) {
    if (!node) return;
    transpile_node(codegen, node);
}

int transpile_to_c(ASTNode *ast, const char *output_file) {
    CodeGen *codegen = codegen_new();
    
    transpile_node(codegen, ast);
    
    int result = write_file(output_file, codegen->output);
    
    codegen_free(codegen);
    return result;
}