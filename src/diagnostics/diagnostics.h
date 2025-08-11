#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <stdbool.h>

// Error severity levels
typedef enum {
    SEVERITY_NOTE,
    SEVERITY_WARNING,
    SEVERITY_ERROR,
    SEVERITY_FATAL
} ErrorSeverity;

// Error categories
typedef enum {
    ERROR_SYNTAX,
    ERROR_TYPE,
    ERROR_SEMANTIC,
    ERROR_MEMORY,
    ERROR_IO,
    ERROR_INTERNAL
} ErrorCategory;

// Source location
typedef struct {
    const char *filename;
    int line;
    int column;
    int offset;
    int length;
} SourceLocation;

// Error information
typedef struct {
    ErrorSeverity severity;
    ErrorCategory category;
    SourceLocation location;
    const char *message;
    const char *hint;
    const char *source_line;
} ErrorInfo;

// Diagnostic context
typedef struct {
    ErrorInfo *errors;
    int error_count;
    int error_capacity;
    int warning_count;
    bool has_fatal;
    const char *source_code;
    const char *filename;
} DiagnosticContext;

// Initialize diagnostics
DiagnosticContext* diagnostics_new(const char *filename, const char *source);
void diagnostics_free(DiagnosticContext *ctx);

// Report errors
void report_error(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...);
void report_warning(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...);
void report_note(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...);
void report_fatal(DiagnosticContext *ctx, SourceLocation loc, const char *message, ...);

// Add hints for common mistakes
void add_hint(DiagnosticContext *ctx, const char *hint);

// Display errors with context
void display_diagnostics(DiagnosticContext *ctx);
void display_error_with_context(DiagnosticContext *ctx, ErrorInfo *error);

// Get source location from offset
SourceLocation get_location(const char *source, int offset);

// Common error messages with suggestions
void report_undefined_variable(DiagnosticContext *ctx, SourceLocation loc, const char *name);
void report_type_mismatch(DiagnosticContext *ctx, SourceLocation loc, const char *expected, const char *got);
void report_syntax_error(DiagnosticContext *ctx, SourceLocation loc, const char *expected, const char *got);
void report_memory_leak(DiagnosticContext *ctx, SourceLocation loc, const char *variable);
void report_use_after_move(DiagnosticContext *ctx, SourceLocation loc, const char *variable);

// Check if compilation should continue
bool should_continue(DiagnosticContext *ctx);

#endif // DIAGNOSTICS_H