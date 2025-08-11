#ifndef MACROS_H
#define MACROS_H

#include "parser/parser.h"
#include <stdbool.h>

// Macro pattern types for type-aware dispatching
typedef enum {
    MACRO_PATTERN_TYPE_INT,
    MACRO_PATTERN_TYPE_STRING, 
    MACRO_PATTERN_TYPE_BOOLEAN,
    MACRO_PATTERN_TYPE_EXPR,      // Generic expression
    MACRO_PATTERN_TYPE_IDENT,     // Identifier
    MACRO_PATTERN_TYPE_BLOCK,     // Block of statements
    MACRO_PATTERN_TYPE_TYPE,      // Type annotation
    MACRO_PATTERN_TYPE_VARIADIC,  // $($rest:expr),*
    MACRO_PATTERN_TYPE_ANY        // Fallback pattern
} MacroPatternType;

// Macro parameter pattern
typedef struct MacroPattern {
    char* name;                    // Parameter name (e.g., "x" in "$x:int")
    MacroPatternType type;         // Type constraint
    bool is_variadic;             // Whether this is a variadic pattern
    struct MacroPattern* next;     // For variadic lists
} MacroPattern;

// Macro rule - one pattern => body pair
typedef struct MacroRule {
    MacroPattern* patterns;        // Parameter patterns to match
    int pattern_count;            // Number of patterns
    ASTNode* body;                // Template body to expand
    struct MacroRule* next;       // Next rule for same macro
} MacroRule;

// Pattern-matching macro definition
typedef struct PatternMacro {
    char* name;                   // Macro name
    MacroRule* rules;             // List of pattern rules
    struct PatternMacro* next;    // For hash table chaining
} PatternMacro;

// Macro expansion context
typedef struct MacroExpansionContext {
    PatternMacro* macros[256];    // Hash table of pattern macros
    ASTNode* current_expansion;   // Current macro being expanded (for recursion prevention)
} MacroExpansionContext;

// Macro system functions
MacroExpansionContext* macro_context_new(void);
void macro_context_free(MacroExpansionContext* ctx);

// Macro definition functions
void define_pattern_macro(MacroExpansionContext* ctx, const char* name, MacroRule* rules);
PatternMacro* lookup_pattern_macro(MacroExpansionContext* ctx, const char* name);

// Pattern matching functions
MacroPattern* parse_macro_pattern(const char* pattern_text);
bool match_pattern(MacroPattern* pattern, ASTNode* arg, MacroPatternType arg_type);
MacroRule* find_matching_rule(PatternMacro* macro, ASTNode** args, int arg_count);

// Macro expansion functions
ASTNode* expand_pattern_macro(MacroExpansionContext* ctx, const char* name, ASTNode** args, int arg_count);
ASTNode* substitute_macro_template(ASTNode* template, MacroPattern* patterns, ASTNode** args);

// Template expansion functions
ASTNode* expand_macro_variable(const char* var_name, MacroPattern* patterns, ASTNode** args);
ASTNode* expand_variadic_pattern(MacroPattern* variadic, ASTNode** args, int start_index, int total_args);

// Utility functions
MacroPatternType get_node_pattern_type(ASTNode* node);
unsigned int hash_macro_name(const char* name);
void free_macro_pattern(MacroPattern* pattern);
void free_macro_rule(MacroRule* rule);
void free_pattern_macro(PatternMacro* macro);

// Built-in macro helpers for Array/List
ASTNode* create_array_macro_expansion(ASTNode** elements, int count);
ASTNode* create_list_macro_expansion(ASTNode** elements, int count);

#endif // MACROS_H