#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <stdbool.h>

// Macro definition structure
typedef struct MacroDef {
    char* name;                    // Macro name
    char* replacement;             // Replacement text
    char** parameters;             // Function-like macro parameters (NULL if not function-like)
    int param_count;              // Number of parameters
    struct MacroDef* next;        // For hash table chaining
} MacroDef;

// Preprocessor context
typedef struct {
    MacroDef* macros[256];        // Hash table for macro definitions
    bool condition_stack[64];     // Stack for nested conditional compilation
    int condition_depth;          // Current depth of conditionals
    int skip_depth;              // Depth at which we started skipping
    bool skipping;               // Whether we're currently skipping code
} Preprocessor;

// Preprocessor functions
Preprocessor* preprocessor_new(void);
void preprocessor_free(Preprocessor* prep);

// Macro definition functions
void define_macro(Preprocessor* prep, const char* name, const char* replacement);
void define_function_macro(Preprocessor* prep, const char* name, char** params, int param_count, const char* replacement);
void undefine_macro(Preprocessor* prep, const char* name);
bool is_macro_defined(Preprocessor* prep, const char* name);
MacroDef* lookup_macro(Preprocessor* prep, const char* name);

// Text processing functions
char* preprocess_text(Preprocessor* prep, const char* input);
char* expand_macros(Preprocessor* prep, const char* text);
char* expand_function_macro(Preprocessor* prep, MacroDef* macro, char** args, int arg_count);

// Conditional compilation functions
void process_ifdef(Preprocessor* prep, const char* macro_name);
void process_ifndef(Preprocessor* prep, const char* macro_name);
void process_else(Preprocessor* prep);
void process_endif(Preprocessor* prep);
bool should_skip_line(Preprocessor* prep);

// Utility functions
unsigned int hash_string(const char* str);
char** parse_macro_parameters(const char* param_text, int* param_count);
char** parse_macro_arguments(const char* arg_text, int* arg_count);
void free_string_array(char** array, int count);

#endif // PREPROCESSOR_H