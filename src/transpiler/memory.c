// Automatic Memory Management for Zeno
// Zero-GC knowledge required - compiler handles everything

#include "memory.h"
#include "common/common.h"

// Memory allocation strategy based on type and usage
typedef enum {
    ALLOC_STACK,     // Local variables, doesn't escape
    ALLOC_HEAP,      // Escapes scope, needs heap
    ALLOC_STATIC     // Constants, static data
} AllocationStrategy;

// Analyze if a variable escapes its scope
static bool escapes_scope(ASTNode *node, ASTNode *function_context) {
    (void)node;              // Suppress unused parameter warning
    (void)function_context;  // Suppress unused parameter warning
    
    // Simple escape analysis
    // TODO: More sophisticated analysis
    
    // If returned from function, it escapes
    // If passed to another function, might escape
    // If stored in global/static, it escapes
    
    return false; // Default: assume local for now
}

// Choose allocation strategy based on type and usage
static AllocationStrategy choose_strategy(const char *type, ASTNode *node, ASTNode *context) {
    (void)node;    // Suppress unused for now
    (void)context; // Suppress unused for now
    
    // Type-based allocation decisions (simplified approach per user feedback)
    
    // Strings: Usually heap allocation for safety, but small literals can be stack
    if (strcmp(type, "char*") == 0 || strcmp(type, "string") == 0) {
        return ALLOC_HEAP;  // Safe default for strings
    }
    
    // Numeric types: Always stack allocation (small, fixed size)
    if (strcmp(type, "int") == 0 || 
        strcmp(type, "double") == 0 || 
        strcmp(type, "float") == 0 ||
        strcmp(type, "char") == 0 ||
        strstr(type, "int") != NULL) {  // covers int8_t, int16_t, etc.
        return ALLOC_STACK;
    }
    
    // Atoms: Always stack (just integers)
    if (strstr(type, "ATOM_") != NULL) {
        return ALLOC_STACK;
    }
    
    // Check if it looks like a struct type (starts with uppercase)
    if (type && type[0] >= 'A' && type[0] <= 'Z') {
        return ALLOC_STACK;  // Struct types are stack allocated by default
    }
    
    // Unknown types: Conservative heap allocation
    return ALLOC_HEAP;
}

// Generate allocation code
void generate_allocation(CodeGen *codegen, const char *type, const char *name, ASTNode *value, ASTNode *context) {
    AllocationStrategy strategy = choose_strategy(type, value, context);
    
    switch (strategy) {
        case ALLOC_STACK:
            // Simple stack allocation
            codegen_appendf(codegen, "%s %s = ", type, name);
            break;
            
        case ALLOC_HEAP:
            // Heap allocation with automatic cleanup tracking
            codegen_appendf(codegen, "%s* %s = malloc(sizeof(%s)); *%s = ", type, name, type, name);
            // Track this allocation for automatic cleanup
            track_heap_allocation(name, type);
            break;
            
        case ALLOC_STATIC:
            codegen_appendf(codegen, "static %s %s = ", type, name);
            break;
    }
}

// Generate cleanup code for automatic memory management
void generate_cleanup(CodeGen *codegen, const char *name, const char *type) {
    // Check if type needs cleanup
    if (strcmp(type, "string") == 0 || strcmp(type, "char*") == 0) {
        codegen_appendf(codegen, "    free(%s);\n", name);
    }
    // Add cleanup for other heap-allocated types
    else if (strstr(type, "*") != NULL) {
        // Any pointer type needs cleanup
        codegen_appendf(codegen, "    free(%s);\n", name);
    }
}

// Type checking functions for runtime decisions
void generate_type_predicates(CodeGen *codegen) {
    codegen_append(codegen, "\n// Type checking predicates for automatic memory management\n");
    codegen_append(codegen, "static inline int is_string_type(const char* type_name) {\n");
    codegen_append(codegen, "    return strcmp(type_name, \"string\") == 0;\n");
    codegen_append(codegen, "}\n\n");
    
    codegen_append(codegen, "static inline int is_int_type(const char* type_name) {\n");
    codegen_append(codegen, "    return strcmp(type_name, \"int\") == 0;\n");
    codegen_append(codegen, "}\n\n");
    
    codegen_append(codegen, "static inline int needs_heap_alloc(const char* type_name) {\n");
    codegen_append(codegen, "    return is_string_type(type_name) || strstr(type_name, \"Array\") != NULL;\n");
    codegen_append(codegen, "}\n\n");
}

// Simple tracking system for heap allocations
#define MAX_TRACKED_VARS 100
static struct {
    char *name;
    char *type;
} tracked_vars[MAX_TRACKED_VARS];
static int tracked_count = 0;

// Start tracking allocations for a new scope
void start_scope_tracking(CodeGen *codegen) {
    (void)codegen; // Suppress unused
    tracked_count = 0; // Reset tracking for new scope
}

// End scope and generate cleanup for tracked variables
void end_scope_tracking(CodeGen *codegen) {
    if (tracked_count > 0) {
        codegen_append(codegen, "\n    // Automatic cleanup\n");
        for (int i = 0; i < tracked_count; i++) {
            generate_cleanup(codegen, tracked_vars[i].name, tracked_vars[i].type);
            free(tracked_vars[i].name);
            free(tracked_vars[i].type);
        }
        tracked_count = 0;
    }
}

// Track a heap allocation for later cleanup
void track_heap_allocation(const char *name, const char *type) {
    if (tracked_count < MAX_TRACKED_VARS) {
        tracked_vars[tracked_count].name = zeno_strdup(name);
        tracked_vars[tracked_count].type = zeno_strdup(type);
        tracked_count++;
    }
}