#include "transpiler/transpiler.h"
#include "transpiler/memory.h"
#include "common/common.h"
#include "ast/nodes.h"
#include <ctype.h>

#define INITIAL_CAPACITY 1024

// Defer statement tracking
typedef struct DeferList {
    ASTNode **statements;
    int count;
    int capacity;
} DeferList;

static DeferList *defer_stack = NULL;
static int defer_stack_size = 0;
static int defer_stack_capacity = 0;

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
static void transpile_defer_statement(CodeGen *codegen, ASTNode *node);
static void transpile_async_function(CodeGen *codegen, ASTNode *node);
static void transpile_await_expression(CodeGen *codegen, ASTNode *node);

// Defer management functions
static void push_defer_scope(void) {
    if (defer_stack_size >= defer_stack_capacity) {
        defer_stack_capacity = defer_stack_capacity == 0 ? 4 : defer_stack_capacity * 2;
        defer_stack = realloc(defer_stack, sizeof(DeferList) * defer_stack_capacity);
    }
    
    DeferList *scope = &defer_stack[defer_stack_size++];
    scope->statements = NULL;
    scope->count = 0;
    scope->capacity = 0;
}

static void pop_defer_scope(CodeGen *codegen) {
    if (defer_stack_size <= 0) return;
    
    DeferList *scope = &defer_stack[--defer_stack_size];
    
    // Execute deferred statements in reverse order (LIFO)
    for (int i = scope->count - 1; i >= 0; i--) {
        codegen_append(codegen, "    // Deferred cleanup\n");
        codegen_append(codegen, "    ");
        if (scope->statements[i]->type == NODE_BLOCK) {
            // Handle defer block
            for (int j = 0; j < scope->statements[i]->child_count; j++) {
                transpile_statement(codegen, scope->statements[i]->children[j]);
            }
        } else {
            transpile_expression(codegen, scope->statements[i]);
            codegen_append(codegen, ";\n");
        }
    }
    
    // Cleanup
    if (scope->statements) {
        free(scope->statements);
    }
}

static void add_defer_statement(ASTNode *stmt) {
    if (defer_stack_size == 0) return; // No active scope
    
    DeferList *scope = &defer_stack[defer_stack_size - 1];
    
    if (scope->count >= scope->capacity) {
        scope->capacity = scope->capacity == 0 ? 4 : scope->capacity * 2;
        scope->statements = realloc(scope->statements, sizeof(ASTNode*) * scope->capacity);
    }
    
    scope->statements[scope->count++] = stmt;
}

static const char* map_zeno_type_to_c(const char *zeno_type) {
    if (strcmp(zeno_type, "void") == 0) return "void";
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
            
        case NODE_PIPE:
            // Transform pipe: a |> f becomes f(a)
            if (node->child_count >= 2) {
                ASTNode *left_expr = node->children[0];
                ASTNode *right_expr = node->children[1];
                
                // Right expression should be a function or function call
                if (right_expr->type == NODE_IDENTIFIER) {
                    // Simple function call: a |> f becomes f(a)
                    codegen_appendf(codegen, "%s(", right_expr->value);
                    transpile_expression(codegen, left_expr);
                    codegen_append(codegen, ")");
                } else if (right_expr->type == NODE_CALL) {
                    // Function call with args: a |> f(b, c) becomes f(a, b, c)
                    if (right_expr->child_count >= 1) {
                        transpile_expression(codegen, right_expr->children[0]); // function name
                        codegen_append(codegen, "(");
                        transpile_expression(codegen, left_expr); // pipe argument first
                        
                        // Add existing arguments
                        for (int i = 1; i < right_expr->child_count; i++) {
                            codegen_append(codegen, ", ");
                            transpile_expression(codegen, right_expr->children[i]);
                        }
                        codegen_append(codegen, ")");
                    }
                } else {
                    // Fallback: treat as function expression
                    codegen_append(codegen, "(");
                    transpile_expression(codegen, right_expr);
                    codegen_append(codegen, ")(");
                    transpile_expression(codegen, left_expr);
                    codegen_append(codegen, ")");
                }
            }
            break;
            
        case NODE_UNARY_OP:
            if (node->child_count >= 1) {
                codegen_appendf(codegen, "%s", node->value);
                transpile_expression(codegen, node->children[0]);
            }
            break;
            
        case NODE_AWAIT:
            transpile_await_expression(codegen, node);
            break;
            
        case NODE_MOVE:
            // Handle move expressions - for now just transpile the inner expression
            // TODO: Add use-after-move detection and ownership tracking
            if (node->child_count >= 1) {
                transpile_expression(codegen, node->children[0]);
            }
            break;
            
        case NODE_CONSUME:
            // Handle consume expressions - wrap in Linear_consume call
            if (node->child_count >= 1) {
                codegen_append(codegen, "Linear_consume(");
                transpile_expression(codegen, node->children[0]);
                codegen_append(codegen, ")");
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
                if (node->value && strcmp(node->value, "static") == 0) {
                    // Static method call: Type::method -> Type_method
                    if (node->child_count >= 2) {
                        ASTNode *type_name = node->children[0];
                        ASTNode *method_name = node->children[1];
                        codegen_appendf(codegen, "%s_%s(", type_name->value, method_name->value);
                        
                        // Arguments start from index 2
                        for (int i = 2; i < node->child_count; i++) {
                            if (i > 2) codegen_append(codegen, ", ");
                            transpile_expression(codegen, node->children[i]);
                        }
                        
                        codegen_append(codegen, ")");
                    }
                } else if (node->value && strcmp(node->value, "method") == 0) {
                    // Instance method call: obj.method -> Type_method(&obj, args)
                    if (node->child_count >= 2) {
                        ASTNode *object = node->children[0];
                        ASTNode *method_name = node->children[1];
                        
                        // For now, assume the type name from the object variable
                        // TODO: Implement proper type inference
                        codegen_appendf(codegen, "/* method call */ %s_", object->value);
                        codegen_append(codegen, method_name->value);
                        codegen_append(codegen, "(&");
                        transpile_expression(codegen, object);
                        
                        // Add remaining arguments
                        for (int i = 2; i < node->child_count; i++) {
                            codegen_append(codegen, ", ");
                            transpile_expression(codegen, node->children[i]);
                        }
                        
                        codegen_append(codegen, ")");
                    }
                } else {
                    // Regular function call
                    transpile_expression(codegen, node->children[0]); // function name
                    codegen_append(codegen, "(");
                    
                    for (int i = 1; i < node->child_count; i++) {
                        if (i > 1) codegen_append(codegen, ", ");
                        transpile_expression(codegen, node->children[i]);
                    }
                    
                    codegen_append(codegen, ")");
                }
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
            
        case NODE_STRUCT_INIT:
            // Struct instantiation: Rectangle { width: w, height: h }
            if (node->child_count >= 1) {
                ASTNode *struct_name = node->children[0];
                codegen_append(codegen, "(");
                codegen_append(codegen, struct_name->value);
                codegen_append(codegen, "){");
                
                // Generate field initializations
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *field = node->children[i];
                    if (field->type == NODE_FIELD && field->child_count >= 2) {
                        if (i > 1) codegen_append(codegen, ", ");
                        
                        ASTNode *field_name = field->children[0];
                        ASTNode *field_value = field->children[1];
                        
                        codegen_append(codegen, ".");
                        codegen_append(codegen, field_name->value);
                        codegen_append(codegen, " = ");
                        transpile_expression(codegen, field_value);
                    }
                }
                
                codegen_append(codegen, "}");
            }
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
            codegen_append(codegen, "#include <stdbool.h>\n");
            codegen_append(codegen, "#include \"async.h\"\n\n");
            
            // Add atom definitions
            codegen_append(codegen, "// Atom definitions\n");
            codegen_append(codegen, "#define ATOM_OK 1\n");
            codegen_append(codegen, "#define ATOM_ERROR 2\n");
            codegen_append(codegen, "#define ATOM_TRUE 3\n");
            codegen_append(codegen, "#define ATOM_FALSE 4\n");
            codegen_append(codegen, "#define ATOM_NIL 5\n");
            codegen_append(codegen, "#define ATOM_PENDING 6\n");
            codegen_append(codegen, "// Add more atoms as needed\n\n");
            
            // Add Arc reference counting structures and functions
            codegen_append(codegen, "// Arc (Atomic Reference Counting) implementation\n");
            codegen_append(codegen, "#include <stdatomic.h>\n");
            codegen_append(codegen, "typedef struct {\n");
            codegen_append(codegen, "    atomic_uint ref_count;\n");
            codegen_append(codegen, "    void* data;\n");
            codegen_append(codegen, "    void (*destructor)(void*);\n");
            codegen_append(codegen, "} Arc;\n\n");
            
            codegen_append(codegen, "// Arc function implementations\n");
            codegen_append(codegen, "Arc* Arc_new(void* data, void (*destructor)(void*)) {\n");
            codegen_append(codegen, "    Arc* arc = malloc(sizeof(Arc));\n");
            codegen_append(codegen, "    if (!arc) return NULL;\n");
            codegen_append(codegen, "    atomic_init(&arc->ref_count, 1);\n");
            codegen_append(codegen, "    arc->data = data;\n");
            codegen_append(codegen, "    arc->destructor = destructor;\n");
            codegen_append(codegen, "    return arc;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "Arc* Arc_clone(Arc* arc) {\n");
            codegen_append(codegen, "    if (!arc) return NULL;\n");
            codegen_append(codegen, "    atomic_fetch_add(&arc->ref_count, 1);\n");
            codegen_append(codegen, "    return arc;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void Arc_drop(Arc* arc) {\n");
            codegen_append(codegen, "    if (!arc) return;\n");
            codegen_append(codegen, "    if (atomic_fetch_sub(&arc->ref_count, 1) == 1) {\n");
            codegen_append(codegen, "        if (arc->destructor && arc->data) {\n");
            codegen_append(codegen, "            arc->destructor(arc->data);\n");
            codegen_append(codegen, "        }\n");
            codegen_append(codegen, "        free(arc);\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "unsigned int Arc_strong_count(Arc* arc) {\n");
            codegen_append(codegen, "    if (!arc) return 0;\n");
            codegen_append(codegen, "    return atomic_load(&arc->ref_count);\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "// String destructor for Arc\n");
            codegen_append(codegen, "void free_string(void* str) { free(str); }\n\n");
            
            // Own (Unique Ownership) implementation
            codegen_append(codegen, "// Own (Unique Ownership) implementation\n");
            codegen_append(codegen, "typedef struct {\n");
            codegen_append(codegen, "    void* data;\n");
            codegen_append(codegen, "    void (*destructor)(void*);\n");
            codegen_append(codegen, "    bool moved;\n");
            codegen_append(codegen, "} Own;\n\n");
            
            codegen_append(codegen, "// Own function implementations\n");
            codegen_append(codegen, "Own* Own_new(void* data, void (*destructor)(void*)) {\n");
            codegen_append(codegen, "    Own* own = malloc(sizeof(Own));\n");
            codegen_append(codegen, "    if (!own) return NULL;\n");
            codegen_append(codegen, "    own->data = data;\n");
            codegen_append(codegen, "    own->destructor = destructor;\n");
            codegen_append(codegen, "    own->moved = false;\n");
            codegen_append(codegen, "    return own;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void* Own_take(Own* own) {\n");
            codegen_append(codegen, "    if (!own || own->moved) return NULL;\n");
            codegen_append(codegen, "    own->moved = true;\n");
            codegen_append(codegen, "    void* data = own->data;\n");
            codegen_append(codegen, "    own->data = NULL;\n");
            codegen_append(codegen, "    return data;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void* Own_get(Own* own) {\n");
            codegen_append(codegen, "    if (!own || own->moved) return NULL;\n");
            codegen_append(codegen, "    return own->data;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void Own_drop(Own* own) {\n");
            codegen_append(codegen, "    if (!own) return;\n");
            codegen_append(codegen, "    if (!own->moved && own->destructor && own->data) {\n");
            codegen_append(codegen, "        own->destructor(own->data);\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "    free(own);\n");
            codegen_append(codegen, "}\n\n");
            
            // Linear (Use-Exactly-Once) implementation
            codegen_append(codegen, "// Linear (Use-Exactly-Once) implementation\n");
            codegen_append(codegen, "typedef struct {\n");
            codegen_append(codegen, "    void* data;\n");
            codegen_append(codegen, "    void (*destructor)(void*);\n");
            codegen_append(codegen, "    bool consumed;\n");
            codegen_append(codegen, "} Linear;\n\n");
            
            codegen_append(codegen, "// Linear function implementations\n");
            codegen_append(codegen, "Linear* Linear_new(void* data, void (*destructor)(void*)) {\n");
            codegen_append(codegen, "    Linear* linear = malloc(sizeof(Linear));\n");
            codegen_append(codegen, "    if (!linear) return NULL;\n");
            codegen_append(codegen, "    linear->data = data;\n");
            codegen_append(codegen, "    linear->destructor = destructor;\n");
            codegen_append(codegen, "    linear->consumed = false;\n");
            codegen_append(codegen, "    return linear;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void* Linear_consume(Linear* linear) {\n");
            codegen_append(codegen, "    if (!linear || linear->consumed) {\n");
            codegen_append(codegen, "        // Runtime error - linear value used more than once\n");
            codegen_append(codegen, "        fprintf(stderr, \"Error: Linear value consumed more than once\\n\");\n");
            codegen_append(codegen, "        exit(1);\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "    linear->consumed = true;\n");
            codegen_append(codegen, "    void* data = linear->data;\n");
            codegen_append(codegen, "    linear->data = NULL;\n");
            codegen_append(codegen, "    return data;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "bool Linear_is_consumed(Linear* linear) {\n");
            codegen_append(codegen, "    return linear ? linear->consumed : true;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void Linear_drop(Linear* linear) {\n");
            codegen_append(codegen, "    if (!linear) return;\n");
            codegen_append(codegen, "    if (!linear->consumed && linear->destructor && linear->data) {\n");
            codegen_append(codegen, "        // Linear value not consumed - this is a resource leak warning\n");
            codegen_append(codegen, "        fprintf(stderr, \"Warning: Linear resource not consumed\\n\");\n");
            codegen_append(codegen, "        linear->destructor(linear->data);\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "    free(linear);\n");
            codegen_append(codegen, "}\n\n");
            
            // Region Allocation implementation
            codegen_append(codegen, "// Region Allocation implementation\n");
            codegen_append(codegen, "typedef struct Region {\n");
            codegen_append(codegen, "    char* memory;\n");
            codegen_append(codegen, "    size_t size;\n");
            codegen_append(codegen, "    size_t offset;\n");
            codegen_append(codegen, "    struct Region* parent;\n");
            codegen_append(codegen, "} Region;\n\n");
            
            codegen_append(codegen, "// Global region stack\n");
            codegen_append(codegen, "static Region* current_region = NULL;\n\n");
            
            codegen_append(codegen, "// Region function implementations\n");
            codegen_append(codegen, "Region* region_create(size_t size) {\n");
            codegen_append(codegen, "    Region* region = malloc(sizeof(Region));\n");
            codegen_append(codegen, "    if (!region) return NULL;\n");
            codegen_append(codegen, "    region->memory = malloc(size);\n");
            codegen_append(codegen, "    if (!region->memory) {\n");
            codegen_append(codegen, "        free(region);\n");
            codegen_append(codegen, "        return NULL;\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "    region->size = size;\n");
            codegen_append(codegen, "    region->offset = 0;\n");
            codegen_append(codegen, "    region->parent = current_region;\n");
            codegen_append(codegen, "    current_region = region;\n");
            codegen_append(codegen, "    return region;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void* region_alloc(size_t size) {\n");
            codegen_append(codegen, "    if (!current_region) {\n");
            codegen_append(codegen, "        // No active region - fallback to malloc\n");
            codegen_append(codegen, "        return malloc(size);\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "    \n");
            codegen_append(codegen, "    // Align to 8-byte boundary\n");
            codegen_append(codegen, "    size_t aligned_size = (size + 7) & ~7;\n");
            codegen_append(codegen, "    \n");
            codegen_append(codegen, "    if (current_region->offset + aligned_size > current_region->size) {\n");
            codegen_append(codegen, "        // Region is full - could extend or fallback to malloc\n");
            codegen_append(codegen, "        fprintf(stderr, \"Warning: Region allocation failed, using malloc\\n\");\n");
            codegen_append(codegen, "        return malloc(size);\n");
            codegen_append(codegen, "    }\n");
            codegen_append(codegen, "    \n");
            codegen_append(codegen, "    void* ptr = current_region->memory + current_region->offset;\n");
            codegen_append(codegen, "    current_region->offset += aligned_size;\n");
            codegen_append(codegen, "    return ptr;\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "void region_destroy(Region* region) {\n");
            codegen_append(codegen, "    if (!region) return;\n");
            codegen_append(codegen, "    \n");
            codegen_append(codegen, "    // Restore parent region\n");
            codegen_append(codegen, "    current_region = region->parent;\n");
            codegen_append(codegen, "    \n");
            codegen_append(codegen, "    // Free all memory at once\n");
            codegen_append(codegen, "    free(region->memory);\n");
            codegen_append(codegen, "    free(region);\n");
            codegen_append(codegen, "}\n\n");
            
            codegen_append(codegen, "// Default region size (1MB)\n");
            codegen_append(codegen, "#define DEFAULT_REGION_SIZE (1024 * 1024)\n\n");
            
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
            } else if (value->type == NODE_STRUCT_INIT && value->child_count >= 1) {
                // Struct initialization - infer type from struct name
                ASTNode *struct_name = value->children[0];
                c_type = struct_name->value;
            }
            
            // Use automatic memory allocation system
            generate_allocation(codegen, c_type, name->value, value, node);
            transpile_expression(codegen, value);
            codegen_append(codegen, ";\n");
            
            break;
        }
            
        case NODE_ASYNC_FUNCTION:
            transpile_async_function(codegen, node);
            break;
            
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
                // Push a defer scope for this function
                push_defer_scope();
                
                // Transpile function body statements
                for (int i = 0; i < body->child_count; i++) {
                    codegen_append(codegen, "    ");
                    // Check if this is a control flow statement that needs transpile_node
                    ASTNode *stmt = body->children[i];
                    if (stmt && (stmt->type == NODE_IF || stmt->type == NODE_MATCH || 
                                 stmt->type == NODE_FOR || stmt->type == NODE_WHILE ||
                                 stmt->type == NODE_REGION)) {
                        transpile_node(codegen, stmt);
                    } else {
                        transpile_statement(codegen, stmt);
                    }
                }
                
                // Execute deferred statements before function exit
                pop_defer_scope(codegen);
            }
            
            // Generate automatic cleanup before function exit
            end_scope_tracking(codegen);
            
            // Special handling for main function - only add return 0 if no explicit return
            if (strcmp(name->value, "main") == 0 && body) {
                // Check if the last statement is a return
                bool has_return = false;
                if (body->child_count > 0) {
                    ASTNode *last_stmt = body->children[body->child_count - 1];
                    if (last_stmt && last_stmt->type == NODE_RETURN) {
                        has_return = true;
                    }
                }
                if (!has_return) {
                    codegen_append(codegen, "    return 0;\n");
                }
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
                    push_defer_scope();
                    for (int i = 0; i < then_block->child_count; i++) {
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, then_block->children[i]);
                    }
                    pop_defer_scope(codegen);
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
                        push_defer_scope();
                        for (int i = 0; i < else_block->child_count; i++) {
                            codegen_append(codegen, "    ");
                            transpile_statement(codegen, else_block->children[i]);
                        }
                        pop_defer_scope(codegen);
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
                            push_defer_scope();
                            for (int i = 0; i < body->child_count; i++) {
                                codegen_append(codegen, "    ");
                                transpile_statement(codegen, body->children[i]);
                            }
                            pop_defer_scope(codegen);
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
                        push_defer_scope();
                        for (int i = 0; i < body->child_count; i++) {
                            codegen_append(codegen, "    ");
                            transpile_statement(codegen, body->children[i]);
                        }
                        pop_defer_scope(codegen);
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
                    push_defer_scope();
                    for (int i = 0; i < body->child_count; i++) {
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, body->children[i]);
                    }
                    pop_defer_scope(codegen);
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
            
        case NODE_DEFER:
            transpile_defer_statement(codegen, node);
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
            if (node->child_count >= 1) {
                ASTNode *func_name_node = node->children[0];
                
                // Handle static Arc methods
                if (func_name_node && func_name_node->value) {
                    if (strcmp(func_name_node->value, "Arc_new") == 0) {
                        // Arc.new(value) -> Arc_new(strdup(value), free_string)
                        if (node->child_count >= 2) {
                            codegen_append(codegen, "Arc_new(strdup(");
                            transpile_expression(codegen, node->children[1]);
                            codegen_append(codegen, "), free_string)");
                        } else {
                            codegen_append(codegen, "Arc_new(NULL, NULL)");
                        }
                    } else if (strcmp(func_name_node->value, "Arc_strong_count") == 0) {
                        // Arc.strong_count(&arc) -> Arc_strong_count(arc)
                        if (node->child_count >= 2) {
                            codegen_append(codegen, "Arc_strong_count(");
                            transpile_expression(codegen, node->children[1]);
                            codegen_append(codegen, ")");
                        } else {
                            codegen_append(codegen, "Arc_strong_count(NULL)");
                        }
                    } else if (strcmp(func_name_node->value, "Own_new") == 0) {
                        // Own.new(value) -> Own_new(strdup(value), free_string)
                        if (node->child_count >= 2) {
                            codegen_append(codegen, "Own_new(strdup(");
                            transpile_expression(codegen, node->children[1]);
                            codegen_append(codegen, "), free_string)");
                        } else {
                            codegen_append(codegen, "Own_new(NULL, NULL)");
                        }
                    } else if (strcmp(func_name_node->value, "Linear_new") == 0) {
                        // Linear.new(value) -> Linear_new(strdup(value), free_string)
                        if (node->child_count >= 2) {
                            codegen_append(codegen, "Linear_new(strdup(");
                            transpile_expression(codegen, node->children[1]);
                            codegen_append(codegen, "), free_string)");
                        } else {
                            codegen_append(codegen, "Linear_new(NULL, NULL)");
                        }
                    } else {
                        // Regular function call
                        codegen_append(codegen, func_name_node->value);
                        codegen_append(codegen, "(");
                        
                        for (int i = 1; i < node->child_count; i++) {
                            if (i > 1) codegen_append(codegen, ", ");
                            transpile_expression(codegen, node->children[i]);
                        }
                        
                        codegen_append(codegen, ")");
                    }
                } else if (func_name_node && func_name_node->type == NODE_FIELD_ACCESS) {
                    // Handle instance method calls like arc.clone()
                    if (func_name_node->child_count >= 2) {
                        ASTNode *object = func_name_node->children[0];
                        ASTNode *method_name = func_name_node->children[1];
                        
                        if (method_name && method_name->value) {
                            if (strcmp(method_name->value, "clone") == 0) {
                                // arc.clone() -> Arc_clone(arc)
                                codegen_append(codegen, "Arc_clone(");
                                transpile_expression(codegen, object);
                                codegen_append(codegen, ")");
                            } else if (strcmp(method_name->value, "take") == 0) {
                                // own.take() -> Own_take(own)
                                codegen_append(codegen, "Own_take(");
                                transpile_expression(codegen, object);
                                codegen_append(codegen, ")");
                            } else if (strcmp(method_name->value, "get") == 0) {
                                // own.get() -> Own_get(own)
                                codegen_append(codegen, "Own_get(");
                                transpile_expression(codegen, object);
                                codegen_append(codegen, ")");
                            } else if (strcmp(method_name->value, "consume") == 0) {
                                // linear.consume() -> Linear_consume(linear)
                                codegen_append(codegen, "Linear_consume(");
                                transpile_expression(codegen, object);
                                codegen_append(codegen, ")");
                            } else {
                                // Generic method call: obj.method() -> obj_method(obj, ...)
                                transpile_expression(codegen, object);
                                codegen_appendf(codegen, "_%s(", method_name->value);
                                transpile_expression(codegen, object);
                                
                                // Add additional arguments
                                for (int i = 1; i < node->child_count; i++) {
                                    codegen_append(codegen, ", ");
                                    transpile_expression(codegen, node->children[i]);
                                }
                                
                                codegen_append(codegen, ")");
                            }
                        }
                    }
                } else {
                    // Fallback for other function calls
                    codegen_append(codegen, "UNKNOWN_CALL");
                }
            }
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
                    if (method->type == NODE_FUNCTION && method->child_count >= 1) {
                        ASTNode *method_name = method->children[0];
                        
                        // Generate method signature with type prefix
                        // Find return type and parameters
                        ASTNode *return_type = NULL;
                        int param_start = 1;
                        int param_end = method->child_count;
                        
                        // Look for return type (last non-block child)
                        if (method->child_count > 1) {
                            ASTNode *last_child = method->children[method->child_count - 1];
                            if (last_child->type == NODE_BLOCK) {
                                param_end = method->child_count - 1;
                                // Check if second-to-last is return type
                                if (method->child_count > 2 && 
                                    method->children[method->child_count - 2]->type == NODE_IDENTIFIER) {
                                    return_type = method->children[method->child_count - 2];
                                    param_end = method->child_count - 2;
                                }
                            } else if (last_child->type == NODE_IDENTIFIER) {
                                return_type = last_child;
                                param_end = method->child_count - 1;
                            }
                        }
                        
                        // Generate return type
                        const char *c_return_type = "void";
                        if (return_type) {
                            c_return_type = map_zeno_type_to_c(return_type->value);
                        }
                        
                        // Generate prefixed function name: Type_method
                        codegen_appendf(codegen, "%s %s_%s(", c_return_type, type_name->value, method_name->value);
                        
                        // Generate parameters - first parameter is self if present
                        bool has_params = false;
                        // bool has_self = false; // TODO: Implement self parameter detection
                        
                        for (int j = param_start; j < param_end; j++) {
                            ASTNode *param = method->children[j];
                            if (param->type == NODE_PARAMETER && param->child_count >= 1) {
                                ASTNode *param_name = param->children[0];
                                
                                if (strcmp(param_name->value, "self") == 0) {
                                    // Self parameter becomes pointer to struct
                                    if (has_params) codegen_append(codegen, ", ");
                                    codegen_appendf(codegen, "%s* self", type_name->value);
                                    has_params = true;
                                    // has_self = true;
                                } else if (param->child_count >= 2) {
                                    if (has_params) codegen_append(codegen, ", ");
                                    
                                    ASTNode *param_type = param->children[1];
                                    const char *c_param_type = map_zeno_type_to_c(param_type->value);
                                    codegen_appendf(codegen, "%s %s", c_param_type, param_name->value);
                                    has_params = true;
                                }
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
                        if (method->child_count > 1) {
                            ASTNode *last_child = method->children[method->child_count - 1];
                            if (last_child->type == NODE_BLOCK) {
                                body = last_child;
                            }
                        }
                        
                        if (body) {
                            // Transpile function body statements
                            for (int k = 0; k < body->child_count; k++) {
                                codegen_append(codegen, "    ");
                                transpile_statement(codegen, body->children[k]);
                            }
                        }
                        
                        // Generate automatic cleanup before function exit
                        end_scope_tracking(codegen);
                        
                        codegen_append(codegen, "}\n\n");
                    }
                }
            }
            break;
            
        case NODE_ENUM:
            // Generate C enum with tagged union support for Result/Option
            if (node->child_count >= 1) {
                ASTNode *name = node->children[0];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public enum\n");
                }
                
                // Check if this is Result or Option type - needs tagged union
                bool needs_tagged_union = (strcmp(name->value, "Result") == 0 || 
                                          strcmp(name->value, "Option") == 0);
                
                if (needs_tagged_union) {
                    // Generate tag enum first
                    codegen_appendf(codegen, "typedef enum {\n");
                    for (int i = 1; i < node->child_count; i++) {
                        ASTNode *variant = node->children[i];
                        if (variant->child_count >= 1) {
                            ASTNode *variant_name = variant->children[0];
                            codegen_appendf(codegen, "    %s_%s_TAG", name->value, variant_name->value);
                            if (i < node->child_count - 1) {
                                codegen_append(codegen, ",");
                            }
                            codegen_append(codegen, "\n");
                        }
                    }
                    codegen_appendf(codegen, "} %s_Tag;\n\n", name->value);
                    
                    // Generate tagged union struct
                    codegen_appendf(codegen, "typedef struct {\n");
                    codegen_appendf(codegen, "    %s_Tag tag;\n", name->value);
                    codegen_append(codegen, "    union {\n");
                    
                    for (int i = 1; i < node->child_count; i++) {
                        ASTNode *variant = node->children[i];
                        if (variant->child_count >= 1) {
                            ASTNode *variant_name = variant->children[0];
                            // For now, assume generic payload - would need proper type parsing
                            if (strcmp(variant_name->value, "Some") == 0 || 
                                strcmp(variant_name->value, "Ok") == 0) {
                                codegen_appendf(codegen, "        void* %s_value;\n", variant_name->value);
                            } else if (strcmp(variant_name->value, "Err") == 0) {
                                codegen_appendf(codegen, "        char* %s_value;\n", variant_name->value);
                            }
                        }
                    }
                    
                    codegen_append(codegen, "    } data;\n");
                    codegen_appendf(codegen, "} %s;\n\n", name->value);
                    
                    // Generate constructor functions
                    for (int i = 1; i < node->child_count; i++) {
                        ASTNode *variant = node->children[i];
                        if (variant->child_count >= 1) {
                            ASTNode *variant_name = variant->children[0];
                            
                            if (strcmp(variant_name->value, "Some") == 0) {
                                codegen_appendf(codegen, "static inline %s %s_Some(void* value) {\n", name->value, name->value);
                                codegen_appendf(codegen, "    return (%s){.tag = %s_Some_TAG, .data.Some_value = value};\n", name->value, name->value);
                                codegen_append(codegen, "}\n\n");
                            } else if (strcmp(variant_name->value, "None") == 0) {
                                codegen_appendf(codegen, "static inline %s %s_None(void) {\n", name->value, name->value);
                                codegen_appendf(codegen, "    return (%s){.tag = %s_None_TAG};\n", name->value, name->value);
                                codegen_append(codegen, "}\n\n");
                            } else if (strcmp(variant_name->value, "Ok") == 0) {
                                codegen_appendf(codegen, "static inline %s %s_Ok(void* value) {\n", name->value, name->value);
                                codegen_appendf(codegen, "    return (%s){.tag = %s_Ok_TAG, .data.Ok_value = value};\n", name->value, name->value);
                                codegen_append(codegen, "}\n\n");
                            } else if (strcmp(variant_name->value, "Err") == 0) {
                                codegen_appendf(codegen, "static inline %s %s_Err(char* error) {\n", name->value, name->value);
                                codegen_appendf(codegen, "    return (%s){.tag = %s_Err_TAG, .data.Err_value = error};\n", name->value, name->value);
                                codegen_append(codegen, "}\n\n");
                            }
                        }
                    }
                } else {
                    // Simple enum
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
            }
            break;
            
        case NODE_TYPE_ALIAS:
            // Generate C typedef for type aliases
            if (node->child_count >= 2) {
                ASTNode *name = node->children[0];
                ASTNode *type_definition = node->children[1];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public type alias\n");
                }
                
                // Handle simple type alias
                if (type_definition->type == NODE_IDENTIFIER) {
                    // Map Zeno types to C types
                    const char* c_type = type_definition->value;
                    if (strcmp(c_type, "string") == 0) {
                        c_type = "char*";
                    } else if (strcmp(c_type, "boolean") == 0) {
                        c_type = "bool";
                    }
                    
                    codegen_appendf(codegen, "typedef %s %s;\n\n", c_type, name->value);
                }
                // Handle union types (Type1 | Type2)
                else if (type_definition->type == NODE_UNION) {
                    // For now, simplify union types to just use the first type
                    // This is a simplified implementation - full tagged unions would be more complex
                    ASTNode *first_type = NULL;
                    if (type_definition->child_count >= 1) {
                        first_type = type_definition->children[0];
                    }
                    
                    if (first_type && first_type->type == NODE_IDENTIFIER) {
                        // Map Zeno types to C types
                        const char* c_type = first_type->value;
                        if (strcmp(c_type, "string") == 0) {
                            c_type = "char*";
                        } else if (strcmp(c_type, "boolean") == 0) {
                            c_type = "bool";
                        }
                        
                        codegen_appendf(codegen, "// Union type (simplified): %s\n", name->value);
                        codegen_appendf(codegen, "typedef %s %s;\n\n", c_type, name->value);
                    }
                }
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
            
        case NODE_GENERIC_FUNCTION:
            // Generic functions - for now, generate template comments
            // Full implementation would require monomorphization
            if (node->child_count >= 2) {
                ASTNode *name = node->children[0];
                ASTNode *generic_params = node->children[1];
                
                codegen_appendf(codegen, "// Generic function template: %s<", name->value);
                for (int i = 0; i < generic_params->child_count; i++) {
                    if (i > 0) codegen_append(codegen, ", ");
                    codegen_append(codegen, generic_params->children[i]->value);
                }
                codegen_append(codegen, ">\n");
                codegen_append(codegen, "// TODO: Implement monomorphization for concrete types\n");
                
                // For now, generate a generic placeholder
                codegen_appendf(codegen, "// Template: %s\n", name->value);
            }
            break;
            
        case NODE_GENERIC_STRUCT:
            // Generic structs - template comment for now
            if (node->child_count >= 2) {
                ASTNode *name = node->children[0];
                ASTNode *generic_params = node->children[1];
                
                codegen_appendf(codegen, "// Generic struct template: %s<", name->value);
                for (int i = 0; i < generic_params->child_count; i++) {
                    if (i > 0) codegen_append(codegen, ", ");
                    codegen_append(codegen, generic_params->children[i]->value);
                }
                codegen_append(codegen, ">\n");
                codegen_append(codegen, "// TODO: Implement monomorphization for concrete types\n");
            }
            break;
            
        case NODE_PROTOCOL:
            // Protocol definitions - generate function pointer struct
            if (node->child_count >= 1) {
                ASTNode *name = node->children[0];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public protocol\n");
                }
                
                // Check if it has generic parameters
                // bool has_generics = false;
                int func_start = 1;
                if (node->child_count > 1 && node->children[1]->type == NODE_GENERIC_PARAM) {
                    // has_generics = true;
                    func_start = 2;
                    
                    ASTNode *generic_params = node->children[1];
                    codegen_appendf(codegen, "// Generic protocol: %s<", name->value);
                    for (int i = 0; i < generic_params->child_count; i++) {
                        if (i > 0) codegen_append(codegen, ", ");
                        codegen_append(codegen, generic_params->children[i]->value);
                    }
                    codegen_append(codegen, ">\n");
                }
                
                codegen_appendf(codegen, "typedef struct {\n");
                
                // Generate function pointers for each protocol function
                for (int i = func_start; i < node->child_count; i++) {
                    ASTNode *protocol_func = node->children[i];
                    if (protocol_func->type == NODE_PROTOCOL_FUNCTION && protocol_func->child_count >= 1) {
                        ASTNode *func_name = protocol_func->children[0];
                        
                        // Find return type (last child if present)
                        const char *return_type = "void";
                        ASTNode *ret_type = NULL;
                        for (int j = protocol_func->child_count - 1; j > 0; j--) {
                            if (protocol_func->children[j]->type == NODE_IDENTIFIER) {
                                ret_type = protocol_func->children[j];
                                break;
                            }
                        }
                        if (ret_type) {
                            return_type = map_zeno_type_to_c(ret_type->value);
                        }
                        
                        codegen_appendf(codegen, "    %s (*%s)(", return_type, func_name->value);
                        
                        // Generate parameter types
                        bool has_params = false;
                        for (int j = 1; j < protocol_func->child_count; j++) {
                            ASTNode *param = protocol_func->children[j];
                            if (param->type == NODE_PARAMETER && param->child_count >= 2) {
                                if (has_params) codegen_append(codegen, ", ");
                                
                                ASTNode *param_type = param->children[1];
                                const char *c_param_type = map_zeno_type_to_c(param_type->value);
                                codegen_append(codegen, c_param_type);
                                has_params = true;
                            }
                        }
                        
                        if (!has_params) {
                            codegen_append(codegen, "void");
                        }
                        
                        codegen_append(codegen, ");\n");
                    }
                }
                
                codegen_appendf(codegen, "} %s_Protocol;\n\n", name->value);
            }
            break;
            
        case NODE_UNION:
            // Union types - generate tagged union struct
            if (node->child_count >= 1) {
                ASTNode *name = node->children[0];
                bool is_public = strcmp(node->value, "pub") == 0;
                
                if (is_public) {
                    codegen_append(codegen, "// Public union\n");
                }
                
                // Generate tag enum for variants
                codegen_appendf(codegen, "typedef enum {\n");
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *variant = node->children[i];
                    if (variant->type == NODE_IDENTIFIER && variant->child_count > 0) {
                        ASTNode *variant_name = variant->children[0];
                        codegen_appendf(codegen, "    %s_%s,\n", name->value, variant_name->value);
                    }
                }
                codegen_appendf(codegen, "} %s_Tag;\n\n", name->value);
                
                // Generate tagged union struct
                codegen_appendf(codegen, "typedef struct {\n");
                codegen_appendf(codegen, "    %s_Tag tag;\n", name->value);
                codegen_append(codegen, "    union {\n");
                
                // Generate union members for each variant
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *variant = node->children[i];
                    if (variant->type == NODE_IDENTIFIER && variant->child_count > 0) {
                        ASTNode *variant_name = variant->children[0];
                        // For now, assume simple variants (no associated data)
                        // Could be extended to support variant(Type) syntax
                        codegen_appendf(codegen, "        int %s_data; // placeholder\n", variant_name->value);
                    }
                }
                
                codegen_append(codegen, "    } data;\n");
                codegen_appendf(codegen, "} %s;\n\n", name->value);
                
                // Generate constructor functions for each variant
                for (int i = 1; i < node->child_count; i++) {
                    ASTNode *variant = node->children[i];
                    if (variant->type == NODE_IDENTIFIER && variant->child_count > 0) {
                        ASTNode *variant_name = variant->children[0];
                        codegen_appendf(codegen, "static inline %s make_%s_%s() {\n", 
                                      name->value, name->value, variant_name->value);
                        codegen_appendf(codegen, "    return (%s){.tag = %s_%s, .data.%s_data = 0};\n",
                                      name->value, name->value, variant_name->value, variant_name->value);
                        codegen_append(codegen, "}\n\n");
                    }
                }
            }
            break;
            
        case NODE_REGION:
            // Handle region blocks - same implementation as in transpile_statement
            {
                // Create region with default size
                codegen_append(codegen, "{\n");
                codegen_append(codegen, "    Region* region = region_create(DEFAULT_REGION_SIZE);\n");
                
                // Optional region name (first child might be identifier)
                int block_index = 0;
                if (node->child_count > 0 && node->children[0]->type == NODE_IDENTIFIER) {
                    codegen_appendf(codegen, "    // Region: %s\n", node->children[0]->value);
                    block_index = 1;
                }
                
                // Transpile region block contents
                if (block_index < node->child_count && node->children[block_index]->type == NODE_BLOCK) {
                    ASTNode *block = node->children[block_index];
                    for (int i = 0; i < block->child_count; i++) {
                        codegen_append(codegen, "    ");
                        transpile_statement(codegen, block->children[i]);
                    }
                }
                
                // Clean up region
                codegen_append(codegen, "    region_destroy(region);\n");
                codegen_append(codegen, "}\n");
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
        case NODE_GENERIC_PARAM:
        case NODE_GENERIC_TYPE:
        case NODE_PROTOCOL_FUNCTION:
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
        } else {
            codegen_appendf(codegen, "// Import from %s\n", module_path);
        }
        
        codegen_appendf(codegen, "#include \"%s\"\n", header_path);
        
        // Add extern declarations for imported symbols (cross-module symbol resolution)
        for (int i = 0; i < node->child_count; i++) {
            ASTNode *child = node->children[i];
            if (child->type == NODE_IDENTIFIER) {
                // For now, assume imported symbols are functions
                // TODO: Add type resolution to determine if it's a function, variable, or type
                const char *symbol_name = child->value;
                
                // Standard library symbol mappings
                if (strcmp(module_path, "std/io") == 0) {
                    if (strcmp(symbol_name, "println") == 0) {
                        codegen_appendf(codegen, "extern void %s(const char* msg);\n", symbol_name);
                    } else if (strcmp(symbol_name, "print") == 0) {
                        codegen_appendf(codegen, "extern void %s(const char* msg);\n", symbol_name);
                    }
                } else if (strcmp(module_path, "std/math") == 0) {
                    // Math functions typically return double
                    codegen_appendf(codegen, "extern double %s(double);\n", symbol_name);
                } else {
                    // Generic extern function declaration
                    codegen_appendf(codegen, "extern void %s(void);\n", symbol_name);
                }
            }
        }
        
        codegen_append(codegen, "\n");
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
            codegen_append(codegen, ": {\n");
            
            // Handle different expression types
            if (expression->type == NODE_BLOCK) {
                // Block of statements
                for (int i = 0; i < expression->child_count; i++) {
                    codegen_append(codegen, "        ");
                    transpile_statement(codegen, expression->children[i]);
                }
            } else if (expression->type == NODE_EXPRESSION && expression->child_count >= 1) {
                // Expression statement
                codegen_append(codegen, "        ");
                transpile_expression(codegen, expression->children[0]);
                codegen_append(codegen, ";\n");
            } else {
                // Single expression
                codegen_append(codegen, "        ");
                transpile_expression(codegen, expression);
                codegen_append(codegen, ";\n");
            }
            
            codegen_append(codegen, "        break;\n    }\n");
        } else if (strcmp(pattern->value, "wildcard") == 0) {
            // default:
            codegen_append(codegen, "    default: {\n");
            
            // Handle different expression types
            if (expression->type == NODE_BLOCK) {
                // Block of statements
                for (int i = 0; i < expression->child_count; i++) {
                    codegen_append(codegen, "        ");
                    transpile_statement(codegen, expression->children[i]);
                }
            } else if (expression->type == NODE_EXPRESSION && expression->child_count >= 1) {
                // Expression statement
                codegen_append(codegen, "        ");
                transpile_expression(codegen, expression->children[0]);
                codegen_append(codegen, ";\n");
            } else {
                // Single expression
                codegen_append(codegen, "        ");
                transpile_expression(codegen, expression);
                codegen_append(codegen, ";\n");
            }
            
            codegen_append(codegen, "        break;\n    }\n");
        } else if (strcmp(pattern->value, "variable") == 0 && pattern->child_count >= 1) {
            // Variable binding - treat as default for now
            codegen_append(codegen, "    default: {\n");
            codegen_append(codegen, "        // Variable binding: ");
            codegen_append(codegen, pattern->children[0]->value);
            codegen_append(codegen, "\n");
            
            // Handle different expression types
            if (expression->type == NODE_BLOCK) {
                // Block of statements
                for (int i = 0; i < expression->child_count; i++) {
                    codegen_append(codegen, "        ");
                    transpile_statement(codegen, expression->children[i]);
                }
            } else if (expression->type == NODE_EXPRESSION && expression->child_count >= 1) {
                // Expression statement
                codegen_append(codegen, "        ");
                transpile_expression(codegen, expression->children[0]);
                codegen_append(codegen, ";\n");
            } else {
                // Single expression
                codegen_append(codegen, "        ");
                transpile_expression(codegen, expression);
                codegen_append(codegen, ";\n");
            }
            
            codegen_append(codegen, "        break;\n    }\n");
        }
    }
}

static void transpile_statement(CodeGen *codegen, ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_VARIABLE: {
            // Handle variable declarations in function scope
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
            
            codegen_appendf(codegen, "%s %s = ", c_type, name->value);
            transpile_expression(codegen, value);
            codegen_append(codegen, ";\n");
            break;
        }
        
        case NODE_RETURN: {
            codegen_append(codegen, "return");
            if (node->child_count > 0) {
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
            
        case NODE_DEFER:
            transpile_defer_statement(codegen, node);
            break;
            
        case NODE_MOVE:
            // Handle move expressions - for now just transpile the inner expression
            // TODO: Add use-after-move detection
            if (node->child_count >= 1) {
                transpile_expression(codegen, node->children[0]);
                codegen_append(codegen, ";\n");
            }
            break;
            
        case NODE_CONSUME:
            // Handle consume statements
            if (node->child_count >= 1) {
                codegen_append(codegen, "Linear_consume(");
                transpile_expression(codegen, node->children[0]);
                codegen_append(codegen, ");\n");
            }
            break;
            
        default:
            // For expression statements, just evaluate the expression
            transpile_expression(codegen, node);
            codegen_append(codegen, ";\n");
            break;
    }
}

int transpile_to_c(ASTNode *ast, const char *output_file) {
    CodeGen *codegen = codegen_new();
    
    transpile_node(codegen, ast);
    
    int result = write_file(output_file, codegen->output);
    
    codegen_free(codegen);
    return result;
}

// Forward declarations for header generation
static void generate_public_declarations(CodeGen *codegen, ASTNode *node);
static void generate_function_declaration(CodeGen *codegen, ASTNode *node);
static void generate_struct_declaration(CodeGen *codegen, ASTNode *node);
static void generate_type_alias_declaration(CodeGen *codegen, ASTNode *node);
static void generate_enum_declaration(CodeGen *codegen, ASTNode *node);

int generate_header(ASTNode *ast, const char *module_name, const char *output_file) {
    if (!ast || !module_name || !output_file) {
        return -1;
    }
    
    CodeGen *codegen = codegen_new();
    if (!codegen) {
        return -1;
    }
    
    // Generate header guard
    char guard_name[256];
    snprintf(guard_name, sizeof(guard_name), "%s_H", module_name);
    for (int i = 0; guard_name[i]; i++) {
        guard_name[i] = toupper(guard_name[i]);
        if (guard_name[i] == '/') guard_name[i] = '_';
    }
    
    codegen_appendf(codegen, "#ifndef %s\n", guard_name);
    codegen_appendf(codegen, "#define %s\n\n", guard_name);
    
    // Add standard includes
    codegen_append(codegen, "#include <stddef.h>\n");
    codegen_append(codegen, "#include <stdint.h>\n");
    codegen_append(codegen, "#include <stdbool.h>\n\n");
    
    codegen_appendf(codegen, "// Header for module: %s\n\n", module_name);
    
    // Generate declarations for public items only
    generate_public_declarations(codegen, ast);
    
    codegen_appendf(codegen, "\n#endif // %s\n", guard_name);
    
    // Write to file
    FILE *file = fopen(output_file, "w");
    if (!file) {
        codegen_free(codegen);
        return -1;
    }
    
    fprintf(file, "%s", codegen->output);
    fclose(file);
    codegen_free(codegen);
    
    return 0;
}

static void generate_public_declarations(CodeGen *codegen, ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_PROGRAM:
            // Process all children
            for (int i = 0; i < node->child_count; i++) {
                generate_public_declarations(codegen, node->children[i]);
            }
            break;
            
        case NODE_FUNCTION:
            // Only generate declaration if this is a public function
            if (node->value && strcmp(node->value, "pub") == 0) {
                generate_function_declaration(codegen, node);
            }
            break;
            
        case NODE_STRUCT:
            // Only generate declaration if this is a public struct
            if (node->value && strcmp(node->value, "pub") == 0) {
                generate_struct_declaration(codegen, node);
            }
            break;
            
        case NODE_TYPE_ALIAS:
            // Only generate declaration if this is a public type alias
            if (node->value && strcmp(node->value, "pub") == 0) {
                generate_type_alias_declaration(codegen, node);
            }
            break;
            
        case NODE_ENUM:
            // Only generate declaration if this is a public enum
            if (node->value && strcmp(node->value, "pub") == 0) {
                generate_enum_declaration(codegen, node);
            }
            break;
            
        default:
            // Skip other node types
            break;
    }
}

static void generate_function_declaration(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count < 1) return;
    
    ASTNode *name = node->children[0];
    
    // Find return type and parameters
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
    }
    
    codegen_appendf(codegen, "%s %s(", c_return_type, name->value);
    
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
    
    codegen_append(codegen, ");\n");
}

static void generate_struct_declaration(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count < 1) return;
    
    ASTNode *name = node->children[0];
    codegen_appendf(codegen, "typedef struct %s %s;\n", name->value, name->value);
}

static void generate_type_alias_declaration(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count < 2) return;
    
    ASTNode *name = node->children[0];
    ASTNode *type_definition = node->children[1];
    
    if (type_definition->type == NODE_IDENTIFIER) {
        const char *c_type = map_zeno_type_to_c(type_definition->value);
        codegen_appendf(codegen, "typedef %s %s;\n", c_type, name->value);
    } else {
        // For complex types, just forward declare
        codegen_appendf(codegen, "typedef struct %s %s;\n", name->value, name->value);
    }
}

static void generate_enum_declaration(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count < 1) return;
    
    ASTNode *name = node->children[0];
    codegen_appendf(codegen, "typedef enum %s %s;\n", name->value, name->value);
}

// === COMPILER OPTIMIZATIONS ===

int transpile_to_c_optimized(ASTNode *ast, const char *output_file) {
    if (!ast || !output_file) {
        return -1;
    }
    
    // Apply optimizations to AST
    ASTNode *optimized_ast = optimize_ast(ast);
    
    // Transpile optimized AST
    int result = transpile_to_c(optimized_ast, output_file);
    
    // Note: Don't free optimized_ast if it's the same as input ast
    if (optimized_ast != ast) {
        ast_node_free(optimized_ast);
    }
    
    return result;
}

ASTNode* optimize_ast(ASTNode *ast) {
    if (!ast) return NULL;
    
    // Apply optimizations in order
    ASTNode *optimized = ast;
    
    // 1. Constant folding (do this first as it enables other optimizations)
    optimized = fold_constants(optimized);
    
    // 2. Dead code elimination
    optimized = eliminate_dead_code(optimized);
    
    // 3. Function inlining
    optimized = inline_functions(optimized);
    
    // 4. Loop optimization
    optimized = optimize_loops(optimized);
    
    // 5. Struct layout optimization
    optimize_struct_layout(optimized);
    
    return optimized;
}

// === DEAD CODE ELIMINATION ===

typedef struct {
    char **used_symbols;
    int used_count;
    int used_capacity;
} UsedSymbols;

static UsedSymbols* used_symbols_new(void) {
    UsedSymbols *symbols = zeno_malloc(sizeof(UsedSymbols));
    symbols->used_capacity = 16;
    symbols->used_count = 0;
    symbols->used_symbols = zeno_malloc(sizeof(char*) * symbols->used_capacity);
    return symbols;
}

static void used_symbols_free(UsedSymbols *symbols) {
    if (symbols) {
        for (int i = 0; i < symbols->used_count; i++) {
            free(symbols->used_symbols[i]);
        }
        free(symbols->used_symbols);
        free(symbols);
    }
}

static void mark_symbol_used(UsedSymbols *symbols, const char *symbol) {
    // Check if already marked
    for (int i = 0; i < symbols->used_count; i++) {
        if (strcmp(symbols->used_symbols[i], symbol) == 0) {
            return;
        }
    }
    
    // Add to used symbols
    if (symbols->used_count >= symbols->used_capacity) {
        symbols->used_capacity *= 2;
        symbols->used_symbols = zeno_realloc(symbols->used_symbols, 
                                            sizeof(char*) * symbols->used_capacity);
    }
    
    symbols->used_symbols[symbols->used_count++] = zeno_strdup(symbol);
}

static bool is_symbol_used(UsedSymbols *symbols, const char *symbol) {
    for (int i = 0; i < symbols->used_count; i++) {
        if (strcmp(symbols->used_symbols[i], symbol) == 0) {
            return true;
        }
    }
    return false;
}

static void collect_used_symbols(ASTNode *node, UsedSymbols *symbols) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_IDENTIFIER:
            // Mark identifier as used
            if (node->value) {
                mark_symbol_used(symbols, node->value);
            }
            break;
            
        case NODE_CALL:
            // Mark function name as used
            if (node->child_count > 0 && node->children[0]->value) {
                mark_symbol_used(symbols, node->children[0]->value);
            }
            break;
            
        case NODE_FIELD_ACCESS:
            // Mark struct/field access as used
            if (node->child_count > 0) {
                collect_used_symbols(node->children[0], symbols);
            }
            break;
            
        default:
            break;
    }
    
    // Recursively process children
    for (int i = 0; i < node->child_count; i++) {
        collect_used_symbols(node->children[i], symbols);
    }
}

ASTNode* eliminate_dead_code(ASTNode *ast) {
    if (!ast || ast->type != NODE_PROGRAM) {
        return ast; // Only optimize at program level
    }
    
    UsedSymbols *used_symbols = used_symbols_new();
    
    // First, mark main function and all public functions as used
    for (int i = 0; i < ast->child_count; i++) {
        ASTNode *child = ast->children[i];
        if (child->type == NODE_FUNCTION && child->child_count > 0) {
            ASTNode *name = child->children[0];
            if (name && name->value) {
                // Always keep main function
                if (strcmp(name->value, "main") == 0) {
                    mark_symbol_used(used_symbols, name->value);
                    collect_used_symbols(child, used_symbols);
                }
                // Keep public functions
                else if (child->value && strcmp(child->value, "pub") == 0) {
                    mark_symbol_used(used_symbols, name->value);
                    collect_used_symbols(child, used_symbols);
                }
            }
        }
        // Keep public types and structs
        else if ((child->type == NODE_STRUCT || child->type == NODE_ENUM || 
                  child->type == NODE_TYPE_ALIAS) && 
                 child->value && strcmp(child->value, "pub") == 0) {
            if (child->child_count > 0 && child->children[0]->value) {
                mark_symbol_used(used_symbols, child->children[0]->value);
            }
        }
    }
    
    // Iteratively find all reachable symbols
    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < ast->child_count; i++) {
            ASTNode *child = ast->children[i];
            if (child->type == NODE_FUNCTION && child->child_count > 0) {
                ASTNode *name = child->children[0];
                if (name && name->value && is_symbol_used(used_symbols, name->value)) {
                    int old_count = used_symbols->used_count;
                    collect_used_symbols(child, used_symbols);
                    if (used_symbols->used_count > old_count) {
                        changed = true;
                    }
                }
            }
        }
    }
    
    // Create new program with only used symbols
    ASTNode *optimized = ast_node_new(NODE_PROGRAM, NULL);
    
    for (int i = 0; i < ast->child_count; i++) {
        ASTNode *child = ast->children[i];
        bool keep = false;
        
        if (child->type == NODE_FUNCTION && child->child_count > 0) {
            ASTNode *name = child->children[0];
            if (name && name->value && is_symbol_used(used_symbols, name->value)) {
                keep = true;
            }
        } else if (child->type == NODE_STRUCT || child->type == NODE_ENUM || 
                   child->type == NODE_TYPE_ALIAS) {
            if (child->child_count > 0 && child->children[0]->value) {
                if (is_symbol_used(used_symbols, child->children[0]->value)) {
                    keep = true;
                }
            }
            // Always keep public items
            if (child->value && strcmp(child->value, "pub") == 0) {
                keep = true;
            }
        } else {
            // Keep other nodes (imports, etc.)
            keep = true;
        }
        
        if (keep) {
            ast_node_add_child(optimized, child);
        }
    }
    
    used_symbols_free(used_symbols);
    
    // If we removed nothing, return original AST to avoid unnecessary copying
    if (optimized->child_count == ast->child_count) {
        ast_node_free(optimized);
        return ast;
    }
    
    return optimized;
}

// === CONSTANT FOLDING ===

static bool is_constant_node(ASTNode *node) {
    return node && (node->type == NODE_NUMBER || 
                   node->type == NODE_STRING || 
                   node->type == NODE_BOOLEAN ||
                   node->type == NODE_CHAR);
}

static ASTNode* fold_binary_operation(ASTNode *binary_op) {
    if (!binary_op || binary_op->child_count != 3) {
        return binary_op;
    }
    
    ASTNode *left = binary_op->children[0];
    ASTNode *operator = binary_op->children[1];
    ASTNode *right = binary_op->children[2];
    
    // Only fold if both operands are constants
    if (!is_constant_node(left) || !is_constant_node(right)) {
        return binary_op;
    }
    
    // Only handle numeric constants for now
    if (left->type != NODE_NUMBER || right->type != NODE_NUMBER) {
        return binary_op;
    }
    
    double left_val = atof(left->value);
    double right_val = atof(right->value);
    double result = 0.0;
    bool valid_op = true;
    
    const char *op = operator->value;
    if (strcmp(op, "+") == 0) {
        result = left_val + right_val;
    } else if (strcmp(op, "-") == 0) {
        result = left_val - right_val;
    } else if (strcmp(op, "*") == 0) {
        result = left_val * right_val;
    } else if (strcmp(op, "/") == 0) {
        if (right_val != 0.0) {
            result = left_val / right_val;
        } else {
            valid_op = false; // Division by zero
        }
    } else {
        valid_op = false; // Unsupported operation
    }
    
    if (valid_op) {
        // Create new constant node with folded result
        char result_str[32];
        if (result == (int)result) {
            snprintf(result_str, sizeof(result_str), "%d", (int)result);
        } else {
            snprintf(result_str, sizeof(result_str), "%.6f", result);
        }
        
        ASTNode *folded = ast_node_new(NODE_NUMBER, result_str);
        return folded;
    }
    
    return binary_op;
}

ASTNode* fold_constants(ASTNode *ast) {
    if (!ast) return NULL;
    
    // First, recursively fold constants in children
    for (int i = 0; i < ast->child_count; i++) {
        ASTNode *child = fold_constants(ast->children[i]);
        if (child != ast->children[i]) {
            ast->children[i] = child;
        }
    }
    
    // Then try to fold this node
    if (ast->type == NODE_BINARY_OP) {
        return fold_binary_operation(ast);
    }
    
    return ast;
}

// === FUNCTION INLINING ===

ASTNode* inline_functions(ASTNode *ast) {
    // Simple implementation: inline small functions with single return statement
    if (!ast || ast->type != NODE_PROGRAM) {
        return ast;
    }
    
    // For now, just return original AST
    // TODO: Implement function call replacement with function body
    return ast;
}

// === LOOP OPTIMIZATION ===

// Defer statement transpilation
static void transpile_defer_statement(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count == 0) return;
    
    // Add the deferred statement to the current scope
    add_defer_statement(node->children[0]);
    
    // No immediate output - deferred statements are executed at scope exit
}

ASTNode* optimize_loops(ASTNode *ast) {
    // Simple implementation: optimize range-based for loops
    if (!ast) return NULL;
    
    // Recursively optimize children first
    for (int i = 0; i < ast->child_count; i++) {
        ast->children[i] = optimize_loops(ast->children[i]);
    }
    
    // TODO: Implement loop unrolling and strength reduction
    return ast;
}

// === STRUCT LAYOUT OPTIMIZATION ===

void optimize_struct_layout(ASTNode *ast) {
    // Simple implementation: reorder struct fields for better cache alignment
    if (!ast) return;
    
    if (ast->type == NODE_STRUCT) {
        // TODO: Implement field reordering based on size and alignment
        // For now, this is a placeholder
        return;
    }
    
    // Recursively process children
    for (int i = 0; i < ast->child_count; i++) {
        optimize_struct_layout(ast->children[i]);
    }
}

// === ASYNC/AWAIT IMPLEMENTATION ===

// Async function transpilation
static void transpile_async_function(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count < 1) return;
    
    ASTNode *name = node->children[0];
    
    // Generate context structure for this async function
    codegen_appendf(codegen, "// Async function: %s\n", name->value);
    codegen_appendf(codegen, "typedef struct %s_Context {\n", name->value);
    codegen_append(codegen, "    int state;\n");
    
    // Find all local variables and parameters to save in context
    // For now, we'll just include parameters
    int param_start = 1;
    int param_end = node->child_count;
    
    // Look for return type and body
    if (node->child_count > 1) {
        ASTNode *last_child = node->children[node->child_count - 1];
        if (last_child->type == NODE_BLOCK) {
            param_end = node->child_count - 1;
            if (node->child_count > 2 && 
                node->children[node->child_count - 2]->type == NODE_IDENTIFIER) {
                param_end = node->child_count - 2;
            }
        } else if (last_child->type == NODE_IDENTIFIER) {
            param_end = node->child_count - 1;
        }
    }
    
    // Add parameters to context
    for (int i = param_start; i < param_end; i++) {
        ASTNode *param = node->children[i];
        if (param->type == NODE_PARAMETER && param->child_count >= 2) {
            ASTNode *param_name = param->children[0];
            ASTNode *param_type = param->children[1];
            const char *c_param_type = map_zeno_type_to_c(param_type->value);
            codegen_appendf(codegen, "    %s %s;\n", c_param_type, param_name->value);
        }
    }
    
    // Add result field for return value
    codegen_append(codegen, "    void* result;\n");
    codegen_appendf(codegen, "} %s_Context;\n\n", name->value);
    
    // Generate the state machine function
    codegen_appendf(codegen, "void %s_run(Task* task) {\n", name->value);
    codegen_appendf(codegen, "    %s_Context* ctx = (%s_Context*)task->context;\n", name->value, name->value);
    codegen_append(codegen, "    \n");
    codegen_append(codegen, "    ASYNC_BEGIN(task);\n");
    
    // Find and transpile the body
    ASTNode *body = NULL;
    if (node->child_count > 1) {
        ASTNode *last_child = node->children[node->child_count - 1];
        if (last_child->type == NODE_BLOCK) {
            body = last_child;
        }
    }
    
    if (body) {
        // Transpile body statements (they will need special handling for await)
        for (int i = 0; i < body->child_count; i++) {
            transpile_statement(codegen, body->children[i]);
        }
    }
    
    codegen_append(codegen, "    ASYNC_END(task);\n");
    codegen_append(codegen, "}\n\n");
    
    // Generate wrapper function that creates and schedules the task
    codegen_appendf(codegen, "Future* %s(", name->value);
    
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
    codegen_appendf(codegen, "    Task* task = task_create(%s_run, sizeof(%s_Context));\n", name->value, name->value);
    codegen_appendf(codegen, "    %s_Context* ctx = (%s_Context*)task->context;\n", name->value, name->value);
    
    // Initialize context with parameters
    for (int i = param_start; i < param_end; i++) {
        ASTNode *param = node->children[i];
        if (param->type == NODE_PARAMETER && param->child_count >= 2) {
            ASTNode *param_name = param->children[0];
            codegen_appendf(codegen, "    ctx->%s = %s;\n", param_name->value, param_name->value);
        }
    }
    
    codegen_append(codegen, "    event_loop_schedule(zenoc_event_loop, task);\n");
    codegen_append(codegen, "    return task->future;\n");
    codegen_append(codegen, "}\n\n");
}

// Await expression transpilation
static void transpile_await_expression(CodeGen *codegen, ASTNode *node) {
    if (!node || node->child_count < 1) return;
    
    // Generate unique state number for this await point
    static int await_state_counter = 1;
    int state = await_state_counter++;
    
    codegen_append(codegen, "{\n");
    codegen_append(codegen, "    Future* __future = ");
    transpile_expression(codegen, node->children[0]);
    codegen_append(codegen, ";\n");
    codegen_appendf(codegen, "    ASYNC_AWAIT(task, __future, %d);\n", state);
    codegen_append(codegen, "    future_get_value(__future)");
    codegen_append(codegen, "}\n");
}