#include "preprocessor.h"
#include "common/common.h"
#include <string.h>
#include <ctype.h>

// Hash function for macro names
unsigned int hash_string(const char* str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash % 256;
}

// Create new preprocessor
Preprocessor* preprocessor_new(void) {
    Preprocessor* prep = zeno_malloc(sizeof(Preprocessor));
    memset(prep->macros, 0, sizeof(prep->macros));
    prep->condition_depth = 0;
    prep->skip_depth = -1;
    prep->skipping = false;
    return prep;
}

// Free preprocessor and all macros
void preprocessor_free(Preprocessor* prep) {
    if (!prep) return;
    
    // Free all macro definitions
    for (int i = 0; i < 256; i++) {
        MacroDef* macro = prep->macros[i];
        while (macro) {
            MacroDef* next = macro->next;
            free(macro->name);
            free(macro->replacement);
            if (macro->parameters) {
                free_string_array(macro->parameters, macro->param_count);
            }
            free(macro);
            macro = next;
        }
    }
    
    free(prep);
}

// Define a simple macro
void define_macro(Preprocessor* prep, const char* name, const char* replacement) {
    if (!prep || !name) return;
    
    unsigned int hash = hash_string(name);
    
    // Check if macro already exists and replace it
    MacroDef* existing = prep->macros[hash];
    while (existing) {
        if (strcmp(existing->name, name) == 0) {
            free(existing->replacement);
            existing->replacement = zeno_strdup(replacement ? replacement : "");
            return;
        }
        existing = existing->next;
    }
    
    // Create new macro
    MacroDef* macro = zeno_malloc(sizeof(MacroDef));
    macro->name = zeno_strdup(name);
    macro->replacement = zeno_strdup(replacement ? replacement : "");
    macro->parameters = NULL;
    macro->param_count = 0;
    macro->next = prep->macros[hash];
    prep->macros[hash] = macro;
}

// Define a function-like macro
void define_function_macro(Preprocessor* prep, const char* name, char** params, int param_count, const char* replacement) {
    if (!prep || !name) return;
    
    unsigned int hash = hash_string(name);
    
    // Create new macro
    MacroDef* macro = zeno_malloc(sizeof(MacroDef));
    macro->name = zeno_strdup(name);
    macro->replacement = zeno_strdup(replacement ? replacement : "");
    macro->parameters = params;  // Take ownership of params array
    macro->param_count = param_count;
    macro->next = prep->macros[hash];
    prep->macros[hash] = macro;
}

// Undefine a macro
void undefine_macro(Preprocessor* prep, const char* name) {
    if (!prep || !name) return;
    
    unsigned int hash = hash_string(name);
    MacroDef* prev = NULL;
    MacroDef* current = prep->macros[hash];
    
    while (current) {
        if (strcmp(current->name, name) == 0) {
            if (prev) {
                prev->next = current->next;
            } else {
                prep->macros[hash] = current->next;
            }
            
            free(current->name);
            free(current->replacement);
            if (current->parameters) {
                free_string_array(current->parameters, current->param_count);
            }
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }
}

// Check if macro is defined
bool is_macro_defined(Preprocessor* prep, const char* name) {
    return lookup_macro(prep, name) != NULL;
}

// Lookup macro definition
MacroDef* lookup_macro(Preprocessor* prep, const char* name) {
    if (!prep || !name) return NULL;
    
    unsigned int hash = hash_string(name);
    MacroDef* macro = prep->macros[hash];
    
    while (macro) {
        if (strcmp(macro->name, name) == 0) {
            return macro;
        }
        macro = macro->next;
    }
    
    return NULL;
}

// Conditional compilation functions
void process_ifdef(Preprocessor* prep, const char* macro_name) {
    if (!prep) return;
    
    bool condition = is_macro_defined(prep, macro_name);
    prep->condition_stack[prep->condition_depth] = condition;
    prep->condition_depth++;
    
    if (!condition && !prep->skipping) {
        prep->skipping = true;
        prep->skip_depth = prep->condition_depth - 1;
    }
}

void process_ifndef(Preprocessor* prep, const char* macro_name) {
    if (!prep) return;
    
    bool condition = !is_macro_defined(prep, macro_name);
    prep->condition_stack[prep->condition_depth] = condition;
    prep->condition_depth++;
    
    if (!condition && !prep->skipping) {
        prep->skipping = true;
        prep->skip_depth = prep->condition_depth - 1;
    }
}

void process_else(Preprocessor* prep) {
    if (!prep || prep->condition_depth == 0) return;
    
    // Flip the condition
    bool old_condition = prep->condition_stack[prep->condition_depth - 1];
    prep->condition_stack[prep->condition_depth - 1] = !old_condition;
    
    // Update skipping state
    if (prep->skip_depth == prep->condition_depth - 1) {
        if (!old_condition) {
            // We were skipping, now we should include
            prep->skipping = false;
            prep->skip_depth = -1;
        }
    } else if (!prep->skipping && old_condition) {
        // We were including, now we should skip
        prep->skipping = true;
        prep->skip_depth = prep->condition_depth - 1;
    }
}

void process_endif(Preprocessor* prep) {
    if (!prep || prep->condition_depth == 0) return;
    
    prep->condition_depth--;
    
    // Check if we should stop skipping
    if (prep->skip_depth == prep->condition_depth) {
        prep->skipping = false;
        prep->skip_depth = -1;
    }
}

bool should_skip_line(Preprocessor* prep) {
    return prep && prep->skipping;
}

// Expand macros in text
char* expand_macros(Preprocessor* prep, const char* text) {
    if (!prep || !text) return NULL;
    
    int output_capacity = strlen(text) * 2 + 256;  // Start with double size
    char* output = zeno_malloc(output_capacity);
    int output_len = 0;
    
    const char* pos = text;
    while (*pos) {
        if (isalpha(*pos) || *pos == '_') {
            // Find identifier
            const char* start = pos;
            while (isalnum(*pos) || *pos == '_') pos++;
            
            int id_len = pos - start;
            char* identifier = zeno_malloc(id_len + 1);
            strncpy(identifier, start, id_len);
            identifier[id_len] = '\0';
            
            // Check if it's a macro
            MacroDef* macro = lookup_macro(prep, identifier);
            if (macro) {
                if (!macro->parameters) {
                    // Simple macro replacement
                    int repl_len = strlen(macro->replacement);
                    
                    // Ensure output buffer is large enough
                    while (output_len + repl_len + 1 >= output_capacity) {
                        output_capacity *= 2;
                        output = zeno_realloc(output, output_capacity);
                    }
                    
                    strcpy(output + output_len, macro->replacement);
                    output_len += repl_len;
                } else {
                    // Function-like macro - check for arguments
                    if (*pos == '(') {
                        // Parse arguments
                        const char* arg_start = pos + 1;
                        const char* arg_pos = arg_start;
                        int paren_depth = 1;
                        
                        // Find matching closing parenthesis
                        while (*arg_pos && paren_depth > 0) {
                            if (*arg_pos == '(') paren_depth++;
                            else if (*arg_pos == ')') paren_depth--;
                            arg_pos++;
                        }
                        
                        if (paren_depth == 0) {
                            // Extract argument text
                            int arg_len = arg_pos - arg_start - 1;  // -1 to exclude closing paren
                            char* arg_text = zeno_malloc(arg_len + 1);
                            strncpy(arg_text, arg_start, arg_len);
                            arg_text[arg_len] = '\0';
                            
                            // Parse arguments
                            int arg_count;
                            char** args = parse_macro_arguments(arg_text, &arg_count);
                            
                            // Expand function macro
                            char* expanded = expand_function_macro(prep, macro, args, arg_count);
                            int expanded_len = strlen(expanded);
                            
                            // Ensure output buffer is large enough
                            while (output_len + expanded_len + 1 >= output_capacity) {
                                output_capacity *= 2;
                                output = zeno_realloc(output, output_capacity);
                            }
                            
                            strcpy(output + output_len, expanded);
                            output_len += expanded_len;
                            
                            // Update position to after the arguments
                            pos = arg_pos;
                            
                            // Cleanup
                            free(expanded);
                            free_string_array(args, arg_count);
                            free(arg_text);
                        } else {
                            // Malformed function call, treat as identifier
                            while (output_len + id_len + 1 >= output_capacity) {
                                output_capacity *= 2;
                                output = zeno_realloc(output, output_capacity);
                            }
                            
                            strncpy(output + output_len, identifier, id_len);
                            output_len += id_len;
                        }
                    } else {
                        // Function-like macro without arguments, don't expand
                        while (output_len + id_len + 1 >= output_capacity) {
                            output_capacity *= 2;
                            output = zeno_realloc(output, output_capacity);
                        }
                        
                        strncpy(output + output_len, identifier, id_len);
                        output_len += id_len;
                    }
                }
            } else {
                // Not a macro, copy identifier as-is
                while (output_len + id_len + 1 >= output_capacity) {
                    output_capacity *= 2;
                    output = zeno_realloc(output, output_capacity);
                }
                
                strncpy(output + output_len, identifier, id_len);
                output_len += id_len;
            }
            
            free(identifier);
        } else {
            // Copy character as-is
            if (output_len + 2 >= output_capacity) {
                output_capacity *= 2;
                output = zeno_realloc(output, output_capacity);
            }
            output[output_len++] = *pos++;
        }
    }
    
    output[output_len] = '\0';
    return output;
}

// Utility function to free string array
void free_string_array(char** array, int count) {
    if (!array) return;
    for (int i = 0; i < count; i++) {
        free(array[i]);
    }
    free(array);
}

// Parse macro parameters from text like "(a, b, c)"
char** parse_macro_parameters(const char* param_text, int* param_count) {
    if (!param_text || !param_count) return NULL;
    
    *param_count = 0;
    
    // Skip leading whitespace and opening paren
    const char* pos = param_text;
    while (isspace(*pos)) pos++;
    if (*pos != '(') return NULL;
    pos++;
    
    // Count parameters first
    const char* scan = pos;
    int count = 0;
    bool in_param = false;
    
    while (*scan && *scan != ')') {
        if (!isspace(*scan)) {
            if (!in_param) {
                count++;
                in_param = true;
            }
        } else if (*scan == ',') {
            in_param = false;
        }
        scan++;
    }
    
    if (count == 0) return NULL;
    
    // Allocate parameter array
    char** params = zeno_malloc(count * sizeof(char*));
    int param_index = 0;
    
    // Parse each parameter
    while (*pos && *pos != ')' && param_index < count) {
        // Skip whitespace
        while (isspace(*pos)) pos++;
        
        // Find parameter name
        const char* param_start = pos;
        while (isalnum(*pos) || *pos == '_') pos++;
        
        if (pos > param_start) {
            int len = pos - param_start;
            params[param_index] = zeno_malloc(len + 1);
            strncpy(params[param_index], param_start, len);
            params[param_index][len] = '\0';
            param_index++;
        }
        
        // Skip to next parameter
        while (*pos && *pos != ',' && *pos != ')') pos++;
        if (*pos == ',') pos++;
    }
    
    *param_count = param_index;
    return params;
}

// Parse macro arguments from text like "arg1, arg2, arg3"
char** parse_macro_arguments(const char* arg_text, int* arg_count) {
    if (!arg_text || !arg_count) return NULL;
    
    *arg_count = 0;
    
    // Handle empty arguments
    const char* trimmed = arg_text;
    while (isspace(*trimmed)) trimmed++;
    if (!*trimmed) return NULL;
    
    // Count arguments first
    const char* scan = trimmed;
    int count = 1;  // At least one argument if not empty
    int paren_depth = 0;
    
    while (*scan) {
        if (*scan == '(') paren_depth++;
        else if (*scan == ')') paren_depth--;
        else if (*scan == ',' && paren_depth == 0) count++;
        scan++;
    }
    
    // Allocate argument array
    char** args = zeno_malloc(count * sizeof(char*));
    int arg_index = 0;
    
    // Parse each argument
    const char* arg_start = trimmed;
    const char* pos = trimmed;
    paren_depth = 0;
    
    while (*pos && arg_index < count) {
        if (*pos == '(') paren_depth++;
        else if (*pos == ')') paren_depth--;
        else if (*pos == ',' && paren_depth == 0) {
            // End of current argument
            const char* arg_end = pos;
            while (arg_end > arg_start && isspace(*(arg_end - 1))) arg_end--;
            
            int arg_len = arg_end - arg_start;
            args[arg_index] = zeno_malloc(arg_len + 1);
            strncpy(args[arg_index], arg_start, arg_len);
            args[arg_index][arg_len] = '\0';
            arg_index++;
            
            // Move to next argument
            pos++;
            while (isspace(*pos)) pos++;
            arg_start = pos;
            continue;
        }
        pos++;
    }
    
    // Handle last argument
    if (arg_index < count) {
        const char* arg_end = pos;
        while (arg_end > arg_start && isspace(*(arg_end - 1))) arg_end--;
        
        int arg_len = arg_end - arg_start;
        args[arg_index] = zeno_malloc(arg_len + 1);
        strncpy(args[arg_index], arg_start, arg_len);
        args[arg_index][arg_len] = '\0';
        arg_index++;
    }
    
    *arg_count = arg_index;
    return args;
}

// Expand function macro with parameter substitution
char* expand_function_macro(Preprocessor* prep, MacroDef* macro, char** args, int arg_count) {
    if (!prep || !macro || !macro->replacement) return zeno_strdup("");
    
    // Simple parameter substitution
    const char* replacement = macro->replacement;
    int output_capacity = strlen(replacement) * 2 + 256;
    char* output = zeno_malloc(output_capacity);
    int output_len = 0;
    
    const char* pos = replacement;
    while (*pos) {
        if (isalpha(*pos) || *pos == '_') {
            // Find identifier
            const char* id_start = pos;
            while (isalnum(*pos) || *pos == '_') pos++;
            
            int id_len = pos - id_start;
            char* identifier = zeno_malloc(id_len + 1);
            strncpy(identifier, id_start, id_len);
            identifier[id_len] = '\0';
            
            // Check if this identifier is a parameter
            bool found_param = false;
            for (int i = 0; i < macro->param_count && i < arg_count; i++) {
                if (macro->parameters[i] && strcmp(macro->parameters[i], identifier) == 0) {
                    // Replace with argument
                    const char* arg = args[i];
                    int arg_len = strlen(arg);
                    
                    while (output_len + arg_len + 1 >= output_capacity) {
                        output_capacity *= 2;
                        output = zeno_realloc(output, output_capacity);
                    }
                    
                    strcpy(output + output_len, arg);
                    output_len += arg_len;
                    found_param = true;
                    break;
                }
            }
            
            if (!found_param) {
                // Not a parameter, copy as-is
                while (output_len + id_len + 1 >= output_capacity) {
                    output_capacity *= 2;
                    output = zeno_realloc(output, output_capacity);
                }
                
                strncpy(output + output_len, identifier, id_len);
                output_len += id_len;
            }
            
            free(identifier);
        } else {
            // Copy character as-is
            if (output_len + 2 >= output_capacity) {
                output_capacity *= 2;
                output = zeno_realloc(output, output_capacity);
            }
            output[output_len++] = *pos++;
        }
    }
    
    output[output_len] = '\0';
    return output;
}

// Main preprocessing function
char* preprocess_text(Preprocessor* prep, const char* input) {
    if (!prep || !input) return NULL;
    
    // For now, just expand macros
    // TODO: Add full preprocessing with conditional compilation
    return expand_macros(prep, input);
}