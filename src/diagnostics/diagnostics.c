#include "diagnostics.h"
#include "common/common.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

#define INITIAL_ERROR_CAPACITY 16
#define MAX_LINE_LENGTH 120

// ANSI color codes for terminal output
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

DiagnosticContext* diagnostics_new(const char *filename, const char *source) {
    DiagnosticContext *ctx = zeno_malloc(sizeof(DiagnosticContext));
    ctx->errors = zeno_malloc(sizeof(ErrorInfo) * INITIAL_ERROR_CAPACITY);
    ctx->error_count = 0;
    ctx->error_capacity = INITIAL_ERROR_CAPACITY;
    ctx->warning_count = 0;
    ctx->has_fatal = false;
    ctx->source_code = source;
    ctx->filename = filename;
    return ctx;
}

void diagnostics_free(DiagnosticContext *ctx) {
    if (ctx) {
        for (int i = 0; i < ctx->error_count; i++) {
            if (ctx->errors[i].message) free((void*)ctx->errors[i].message);
            if (ctx->errors[i].hint) free((void*)ctx->errors[i].hint);
            if (ctx->errors[i].source_line) free((void*)ctx->errors[i].source_line);
        }
        free(ctx->errors);
        free(ctx);
    }
}

static void add_error(DiagnosticContext *ctx, ErrorSeverity severity, 
                     ErrorCategory category, SourceLocation loc, 
                     const char *message, const char *hint) {
    if (ctx->error_count >= ctx->error_capacity) {
        ctx->error_capacity *= 2;
        ctx->errors = zeno_realloc(ctx->errors, sizeof(ErrorInfo) * ctx->error_capacity);
    }
    
    ErrorInfo *error = &ctx->errors[ctx->error_count++];
    error->severity = severity;
    error->category = category;
    error->location = loc;
    error->message = strdup(message);
    error->hint = hint ? strdup(hint) : NULL;
    
    // Extract source line
    if (ctx->source_code && loc.line > 0) {
        const char *line_start = ctx->source_code;
        int current_line = 1;
        
        // Find the start of the error line
        while (current_line < loc.line && *line_start) {
            if (*line_start == '\n') current_line++;
            line_start++;
        }
        
        // Find the end of the line
        const char *line_end = line_start;
        while (*line_end && *line_end != '\n') {
            line_end++;
        }
        
        int line_len = line_end - line_start;
        char *source_line = zeno_malloc(line_len + 1);
        strncpy(source_line, line_start, line_len);
        source_line[line_len] = '\0';
        error->source_line = source_line;
    } else {
        error->source_line = NULL;
    }
    
    if (severity == SEVERITY_WARNING) {
        ctx->warning_count++;
    } else if (severity == SEVERITY_FATAL) {
        ctx->has_fatal = true;
    }
}

void report_error(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, message);
    vsnprintf(buffer, sizeof(buffer), message, args);
    va_end(args);
    
    add_error(ctx, SEVERITY_ERROR, ERROR_SEMANTIC, loc, buffer, NULL);
}

void report_warning(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, message);
    vsnprintf(buffer, sizeof(buffer), message, args);
    va_end(args);
    
    add_error(ctx, SEVERITY_WARNING, ERROR_SEMANTIC, loc, buffer, NULL);
}

void report_note(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, message);
    vsnprintf(buffer, sizeof(buffer), message, args);
    va_end(args);
    
    add_error(ctx, SEVERITY_NOTE, ERROR_SEMANTIC, loc, buffer, NULL);
}

void report_fatal(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, message);
    vsnprintf(buffer, sizeof(buffer), message, args);
    va_end(args);
    
    add_error(ctx, SEVERITY_FATAL, ERROR_INTERNAL, loc, buffer, NULL);
}

void add_hint(DiagnosticContext *ctx, const char *hint) {
    if (ctx->error_count > 0) {
        ErrorInfo *last_error = &ctx->errors[ctx->error_count - 1];
        if (last_error->hint) free((void*)last_error->hint);
        last_error->hint = strdup(hint);
    }
}

SourceLocation get_location(const char *source, int offset) {
    SourceLocation loc = {NULL, 1, 1, offset, 0};
    
    for (int i = 0; i < offset && source[i]; i++) {
        if (source[i] == '\n') {
            loc.line++;
            loc.column = 1;
        } else {
            loc.column++;
        }
    }
    
    return loc;
}

void display_error_with_context(DiagnosticContext *ctx, ErrorInfo *error) {
    // Determine color based on severity
    const char *color = COLOR_RED;
    const char *severity_str = "error";
    
    switch (error->severity) {
        case SEVERITY_WARNING:
            color = COLOR_YELLOW;
            severity_str = "warning";
            break;
        case SEVERITY_NOTE:
            color = COLOR_CYAN;
            severity_str = "note";
            break;
        case SEVERITY_FATAL:
            color = COLOR_RED;
            severity_str = "fatal";
            break;
        default:
            break;
    }
    
    // Print error header
    fprintf(stderr, "%s%s%s: %s%s%s\n", 
            COLOR_BOLD, color, severity_str,
            COLOR_RESET, COLOR_BOLD, error->message);
    
    // Print location
    fprintf(stderr, "%s  --> %s%s:%d:%d%s\n",
            COLOR_BLUE, COLOR_RESET,
            error->location.filename ? error->location.filename : "<input>",
            error->location.line,
            error->location.column,
            COLOR_RESET);
    
    // Print source line with error indicator
    if (error->source_line) {
        fprintf(stderr, "   %s|%s\n", COLOR_BLUE, COLOR_RESET);
        fprintf(stderr, "%s%3d |%s %s\n", 
                COLOR_BLUE, error->location.line, COLOR_RESET,
                error->source_line);
        
        // Print error indicator
        fprintf(stderr, "   %s|%s ", COLOR_BLUE, COLOR_RESET);
        for (int i = 0; i < error->location.column; i++) {
            fprintf(stderr, " ");
        }
        fprintf(stderr, "%s^", color);
        
        // Underline the error region
        int underline_len = error->location.length > 0 ? error->location.length - 1 : 0;
        for (int i = 0; i < underline_len; i++) {
            fprintf(stderr, "~");
        }
        fprintf(stderr, "%s\n", COLOR_RESET);
    }
    
    // Print hint if available
    if (error->hint) {
        fprintf(stderr, "   %s= help:%s %s\n", COLOR_CYAN, COLOR_RESET, error->hint);
    }
    
    fprintf(stderr, "\n");
}

void display_diagnostics(DiagnosticContext *ctx) {
    for (int i = 0; i < ctx->error_count; i++) {
        display_error_with_context(ctx, &ctx->errors[i]);
    }
    
    // Print summary
    if (ctx->error_count > 0 || ctx->warning_count > 0) {
        fprintf(stderr, "%s", COLOR_BOLD);
        
        int error_count = 0;
        for (int i = 0; i < ctx->error_count; i++) {
            if (ctx->errors[i].severity == SEVERITY_ERROR || 
                ctx->errors[i].severity == SEVERITY_FATAL) {
                error_count++;
            }
        }
        
        if (error_count > 0) {
            fprintf(stderr, "%serror%s: ", COLOR_RED, COLOR_RESET);
            fprintf(stderr, "aborting due to %d error%s", 
                    error_count, error_count > 1 ? "s" : "");
        }
        
        if (ctx->warning_count > 0) {
            if (error_count > 0) fprintf(stderr, "; ");
            fprintf(stderr, "%d warning%s emitted", 
                    ctx->warning_count, ctx->warning_count > 1 ? "s" : "");
        }
        
        fprintf(stderr, "%s\n", COLOR_RESET);
    }
}

// Common error reporting functions with suggestions

void report_undefined_variable(DiagnosticContext *ctx, SourceLocation loc, const char *name) {
    char message[256];
    snprintf(message, sizeof(message), "undefined variable `%s`", name);
    add_error(ctx, SEVERITY_ERROR, ERROR_SEMANTIC, loc, message, NULL);
    
    // Add suggestions
    char hint[256];
    snprintf(hint, sizeof(hint), "did you mean to declare it? Try: `let %s = value;`", name);
    add_hint(ctx, hint);
}

void report_type_mismatch(DiagnosticContext *ctx, SourceLocation loc, 
                          const char *expected, const char *got) {
    char message[256];
    snprintf(message, sizeof(message), "type mismatch: expected `%s`, found `%s`", 
             expected, got);
    add_error(ctx, SEVERITY_ERROR, ERROR_TYPE, loc, message, NULL);
    
    // Add conversion hint
    if (strcmp(expected, "string") == 0 && strcmp(got, "int") == 0) {
        add_hint(ctx, "consider using string interpolation: `$\"{value}\"`");
    } else if (strcmp(expected, "int") == 0 && strcmp(got, "string") == 0) {
        add_hint(ctx, "consider parsing the string: `parse_int(value)`");
    }
}

void report_syntax_error(DiagnosticContext *ctx, SourceLocation loc, 
                        const char *expected, const char *got) {
    char message[256];
    snprintf(message, sizeof(message), "syntax error: expected %s, found %s", 
             expected, got);
    add_error(ctx, SEVERITY_ERROR, ERROR_SYNTAX, loc, message, NULL);
    
    // Common syntax error hints
    if (strstr(expected, "semicolon")) {
        add_hint(ctx, "statements should end with a semicolon");
    } else if (strstr(expected, "brace")) {
        add_hint(ctx, "check for matching braces `{` and `}`");
    } else if (strstr(expected, "parenthesis")) {
        add_hint(ctx, "check for matching parentheses `(` and `)`");
    }
}

void report_memory_leak(DiagnosticContext *ctx, SourceLocation loc, const char *variable) {
    char message[256];
    snprintf(message, sizeof(message), "potential memory leak: `%s` not freed", variable);
    add_error(ctx, SEVERITY_WARNING, ERROR_MEMORY, loc, message, NULL);
    add_hint(ctx, "consider using `defer` for automatic cleanup or Arc for reference counting");
}

void report_use_after_move(DiagnosticContext *ctx, SourceLocation loc, const char *variable) {
    char message[256];
    snprintf(message, sizeof(message), "use of moved value: `%s`", variable);
    add_error(ctx, SEVERITY_ERROR, ERROR_MEMORY, loc, message, NULL);
    add_hint(ctx, "value was moved previously and cannot be used again");
}

bool should_continue(DiagnosticContext *ctx) {
    return !ctx->has_fatal && ctx->error_count == 0;
}