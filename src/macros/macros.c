#include "macros/macros.h"
#include "common/common.h"
#include "ast/nodes.h"
#include <string.h>
#include <ctype.h>

// Hash function for macro names
unsigned int hash_macro_name(const char* name) {
    unsigned int hash = 5381;
    int c;
    while ((c = *name++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash % 256;
}

// Create new macro expansion context
MacroExpansionContext* macro_context_new(void) {
    MacroExpansionContext* ctx = zeno_malloc(sizeof(MacroExpansionContext));
    memset(ctx->macros, 0, sizeof(ctx->macros));
    ctx->current_expansion = NULL;
    return ctx;
}

// Free macro expansion context
void macro_context_free(MacroExpansionContext* ctx) {
    if (!ctx) return;
    
    // Free all pattern macros
    for (int i = 0; i < 256; i++) {
        PatternMacro* macro = ctx->macros[i];
        while (macro) {
            PatternMacro* next = macro->next;
            free_pattern_macro(macro);
            macro = next;
        }
    }
    
    free(ctx);
}

// Define a pattern macro
void define_pattern_macro(MacroExpansionContext* ctx, const char* name, MacroRule* rules) {
    if (!ctx || !name || !rules) return;
    
    unsigned int hash = hash_macro_name(name);
    
    // Check if macro already exists and replace it
    PatternMacro* existing = ctx->macros[hash];
    while (existing) {
        if (strcmp(existing->name, name) == 0) {
            // Replace existing rules
            MacroRule* old_rules = existing->rules;
            while (old_rules) {
                MacroRule* next = old_rules->next;
                free_macro_rule(old_rules);
                old_rules = next;
            }
            existing->rules = rules;
            return;
        }
        existing = existing->next;
    }
    
    // Create new pattern macro
    PatternMacro* macro = zeno_malloc(sizeof(PatternMacro));
    macro->name = zeno_strdup(name);
    macro->rules = rules;
    macro->next = ctx->macros[hash];
    ctx->macros[hash] = macro;
}

// Lookup pattern macro
PatternMacro* lookup_pattern_macro(MacroExpansionContext* ctx, const char* name) {
    if (!ctx || !name) return NULL;
    
    unsigned int hash = hash_macro_name(name);
    PatternMacro* macro = ctx->macros[hash];
    
    while (macro) {
        if (strcmp(macro->name, name) == 0) {
            return macro;
        }
        macro = macro->next;
    }
    
    return NULL;
}

// Get pattern type from AST node
MacroPatternType get_node_pattern_type(ASTNode* node) {
    if (!node) return MACRO_PATTERN_TYPE_ANY;
    
    switch (node->type) {
        case NODE_NUMBER:
            return MACRO_PATTERN_TYPE_INT;
        case NODE_STRING:
        case NODE_STRING_INTERPOLATED:
            return MACRO_PATTERN_TYPE_STRING;
        case NODE_BOOLEAN:
            return MACRO_PATTERN_TYPE_BOOLEAN;
        case NODE_IDENTIFIER:
            return MACRO_PATTERN_TYPE_IDENT;
        case NODE_BLOCK:
            return MACRO_PATTERN_TYPE_BLOCK;
        default:
            return MACRO_PATTERN_TYPE_EXPR;
    }
}

// Parse macro pattern from string
static MacroPattern* parse_macro_pattern_text(const char* pattern_text) {
    if (!pattern_text) return NULL;
    
    MacroPattern* pattern = zeno_malloc(sizeof(MacroPattern));
    pattern->next = NULL;
    pattern->is_variadic = false;
    
    // Check for type annotation (e.g., "x:int")
    char* colon = strchr(pattern_text, ':');
    if (colon) {
        // Extract name and type
        int name_len = colon - pattern_text;
        pattern->name = zeno_malloc(name_len + 1);
        strncpy(pattern->name, pattern_text, name_len);
        pattern->name[name_len] = '\0';
        
        // Parse type
        char* type_name = colon + 1;
        if (strcmp(type_name, "int") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_INT;
        } else if (strcmp(type_name, "string") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_STRING;
        } else if (strcmp(type_name, "boolean") == 0 || strcmp(type_name, "bool") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_BOOLEAN;
        } else if (strcmp(type_name, "expr") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_EXPR;
        } else if (strcmp(type_name, "ident") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_IDENT;
        } else if (strcmp(type_name, "block") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_BLOCK;
        } else if (strcmp(type_name, "type") == 0) {
            pattern->type = MACRO_PATTERN_TYPE_TYPE;
        } else {
            pattern->type = MACRO_PATTERN_TYPE_ANY;
        }
    } else {
        // No type annotation, just name
        pattern->name = zeno_strdup(pattern_text);
        pattern->type = MACRO_PATTERN_TYPE_ANY;
    }
    
    return pattern;
}

// Match pattern against argument
bool match_pattern(MacroPattern* pattern, ASTNode* arg, MacroPatternType arg_type) {
    if (!pattern || !arg) return false;
    
    // If pattern has no type constraint, it matches anything
    if (pattern->type == MACRO_PATTERN_TYPE_ANY) return true;
    
    // Check type match
    return pattern->type == arg_type;
}

// Find matching rule for arguments
MacroRule* find_matching_rule(PatternMacro* macro, ASTNode** args, int arg_count) {
    if (!macro || !args) return NULL;
    
    MacroRule* rule = macro->rules;
    while (rule) {
        // Check if this rule matches the arguments
        if (rule->pattern_count == arg_count) {
            bool matches = true;
            
            // Check each pattern against corresponding argument
            for (int i = 0; i < arg_count && matches; i++) {
                MacroPatternType arg_type = get_node_pattern_type(args[i]);
                
                // For now, we'll need to convert rule patterns to MacroPattern structures
                // This is a simplified version
                matches = true; // Placeholder - would check pattern matching here
            }
            
            if (matches) return rule;
        }
        
        rule = rule->next;
    }
    
    return NULL;
}

// Expand pattern macro
ASTNode* expand_pattern_macro(MacroExpansionContext* ctx, const char* name, ASTNode** args, int arg_count) {
    if (!ctx || !name || !args) return NULL;
    
    PatternMacro* macro = lookup_pattern_macro(ctx, name);
    if (!macro) return NULL;
    
    // Find matching rule
    MacroRule* rule = find_matching_rule(macro, args, arg_count);
    if (!rule || !rule->body) return NULL;
    
    // Expand the template with arguments substituted
    return substitute_macro_template(rule->body, rule->patterns, args);
}

// Substitute macro template (simplified version)
ASTNode* substitute_macro_template(ASTNode* template, MacroPattern* patterns, ASTNode** args) {
    if (!template) return NULL;
    
    // For now, return a copy of the template
    // Full implementation would traverse the template and substitute macro variables
    
    // This is a placeholder - full implementation would be much more complex
    ASTNode* result = ast_node_new(template->type, template->value ? zeno_strdup(template->value) : NULL);
    
    // Copy children (recursively substitute)
    for (int i = 0; i < template->child_count; i++) {
        ASTNode* child = substitute_macro_template(template->children[i], patterns, args);
        if (child) {
            ast_node_add_child(result, child);
        }
    }
    
    return result;
}

// Built-in helper for array macro
ASTNode* create_array_macro_expansion(ASTNode** elements, int count) {
    // Create Array::new() call
    ASTNode* array_new = ast_node_new(NODE_CALL, "Array::new");
    
    // Add elements as arguments
    for (int i = 0; i < count; i++) {
        if (elements[i]) {
            ast_node_add_child(array_new, elements[i]);
        }
    }
    
    return array_new;
}

// Built-in helper for list macro  
ASTNode* create_list_macro_expansion(ASTNode** elements, int count) {
    // Create List::new() call
    ASTNode* list_new = ast_node_new(NODE_CALL, "List::new");
    
    // Add elements as arguments
    for (int i = 0; i < count; i++) {
        if (elements[i]) {
            ast_node_add_child(list_new, elements[i]);
        }
    }
    
    return list_new;
}

// Free functions
void free_macro_pattern(MacroPattern* pattern) {
    if (!pattern) return;
    
    if (pattern->name) free(pattern->name);
    if (pattern->next) free_macro_pattern(pattern->next);
    free(pattern);
}

void free_macro_rule(MacroRule* rule) {
    if (!rule) return;
    
    if (rule->patterns) free_macro_pattern(rule->patterns);
    if (rule->body) ast_node_free(rule->body);
    if (rule->next) free_macro_rule(rule->next);
    free(rule);
}

void free_pattern_macro(PatternMacro* macro) {
    if (!macro) return;
    
    if (macro->name) free(macro->name);
    if (macro->rules) free_macro_rule(macro->rules);
    free(macro);
}