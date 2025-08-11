#include "lexer.h"
#include "preprocessor/preprocessor.h"
#include "common/common.h"
#include <ctype.h>

static bool is_alpha(char c) { return isalpha(c) || c == '_'; }
static bool is_alnum(char c) { return isalnum(c) || c == '_'; }
static Token read_atom(Lexer *lexer);
static Token read_interpolated_string(Lexer *lexer);

static void skip_whitespace(Lexer *lexer) {
    while (lexer->position < (int)strlen(lexer->source)) {
        char c = lexer->source[lexer->position];
        if (c == ' ' || c == '\t' || c == '\r') {
            lexer->position++;
            lexer->column++;
        } else if (c == '\n') {
            lexer->position++;
            lexer->line++;
            lexer->column = 1;
        } else {
            break;
        }
    }
}

static void skip_single_line_comment(Lexer *lexer) {
    // Skip // and everything until newline
    lexer->position += 2;
    lexer->column += 2;
    
    while (lexer->position < (int)strlen(lexer->source) &&
           lexer->source[lexer->position] != '\n') {
        lexer->position++;
        lexer->column++;
    }
}

static void skip_multi_line_comment(Lexer *lexer) {
    // Skip /* and everything until */
    lexer->position += 2;
    lexer->column += 2;
    
    while (lexer->position + 1 < (int)strlen(lexer->source)) {
        if (lexer->source[lexer->position] == '*' &&
            lexer->source[lexer->position + 1] == '/') {
            lexer->position += 2;
            lexer->column += 2;
            return;
        }
        
        if (lexer->source[lexer->position] == '\n') {
            lexer->line++;
            lexer->column = 1;
        } else {
            lexer->column++;
        }
        lexer->position++;
    }
}

static Token read_identifier(Lexer *lexer) {
    int start = lexer->position;
    int start_col = lexer->column;
    
    while (lexer->position < (int)strlen(lexer->source) && 
           is_alnum(lexer->source[lexer->position])) {
        lexer->position++;
        lexer->column++;
    }
    
    int length = lexer->position - start;
    char *value = zeno_malloc(length + 1);
    strncpy(value, lexer->source + start, length);
    value[length] = '\0';
    
    TokenType type = TOKEN_IDENTIFIER;
    if (strcmp(value, "const") == 0) type = TOKEN_CONST;
    else if (strcmp(value, "let") == 0) type = TOKEN_LET;
    else if (strcmp(value, "fn") == 0) type = TOKEN_FN;
    else if (strcmp(value, "if") == 0) type = TOKEN_IF;
    else if (strcmp(value, "else") == 0) type = TOKEN_ELSE;
    else if (strcmp(value, "match") == 0) type = TOKEN_MATCH;
    else if (strcmp(value, "when") == 0) type = TOKEN_WHEN;
    else if (strcmp(value, "import") == 0) type = TOKEN_IMPORT;
    else if (strcmp(value, "from") == 0) type = TOKEN_FROM;
    else if (strcmp(value, "pub") == 0) type = TOKEN_PUB;
    else if (strcmp(value, "struct") == 0) type = TOKEN_STRUCT;
    else if (strcmp(value, "enum") == 0) type = TOKEN_ENUM;
    else if (strcmp(value, "union") == 0) type = TOKEN_UNION;
    else if (strcmp(value, "type") == 0) type = TOKEN_TYPE;
    else if (strcmp(value, "trait") == 0) type = TOKEN_TRAIT;
    else if (strcmp(value, "protocol") == 0) type = TOKEN_PROTOCOL;
    else if (strcmp(value, "extend") == 0) type = TOKEN_EXTEND;
    else if (strcmp(value, "module") == 0) type = TOKEN_MODULE;
    else if (strcmp(value, "mut") == 0) type = TOKEN_MUT;
    else if (strcmp(value, "return") == 0) type = TOKEN_RETURN;
    else if (strcmp(value, "for") == 0) type = TOKEN_FOR;
    else if (strcmp(value, "while") == 0) type = TOKEN_WHILE;
    else if (strcmp(value, "break") == 0) type = TOKEN_BREAK;
    else if (strcmp(value, "continue") == 0) type = TOKEN_CONTINUE;
    else if (strcmp(value, "defer") == 0) type = TOKEN_DEFER;
    else if (strcmp(value, "async") == 0) type = TOKEN_ASYNC;
    else if (strcmp(value, "await") == 0) type = TOKEN_AWAIT;
    else if (strcmp(value, "move") == 0) type = TOKEN_MOVE;
    else if (strcmp(value, "owned") == 0) type = TOKEN_OWNED;
    else if (strcmp(value, "linear") == 0) type = TOKEN_LINEAR;
    else if (strcmp(value, "consume") == 0) type = TOKEN_CONSUME;
    else if (strcmp(value, "region") == 0) type = TOKEN_REGION;
    else if (strcmp(value, "and") == 0) type = TOKEN_AND;
    else if (strcmp(value, "or") == 0) type = TOKEN_OR;
    else if (strcmp(value, "true") == 0) type = TOKEN_TRUE;
    else if (strcmp(value, "false") == 0) type = TOKEN_FALSE;
    else if (strcmp(value, "is_string") == 0) type = TOKEN_IS_STRING;
    else if (strcmp(value, "is_int") == 0) type = TOKEN_IS_INT;
    else if (strcmp(value, "is_float") == 0) type = TOKEN_IS_FLOAT;
    else if (strcmp(value, "is_bool") == 0) type = TOKEN_IS_BOOL;
    else if (strcmp(value, "is_atom") == 0) type = TOKEN_IS_ATOM;
    else if (strcmp(value, "is_nil") == 0) type = TOKEN_IS_NIL;
    
    // Check for macro directives starting with @
    if (value[0] == '@') {
        if (strcmp(value, "@define") == 0) type = TOKEN_MACRO_DEFINE;
        else if (strcmp(value, "@undef") == 0) type = TOKEN_MACRO_UNDEF;
        else if (strcmp(value, "@ifdef") == 0) type = TOKEN_MACRO_IFDEF;
        else if (strcmp(value, "@ifndef") == 0) type = TOKEN_MACRO_IFNDEF;
        else if (strcmp(value, "@else") == 0) type = TOKEN_MACRO_ELSE;
        else if (strcmp(value, "@endif") == 0) type = TOKEN_MACRO_ENDIF;
    }
    
    return (Token){type, value, lexer->line, start_col};
}

static Token read_number(Lexer *lexer) {
    int start = lexer->position;
    int start_col = lexer->column;
    
    // Handle hex literals (0x...)
    if (lexer->source[lexer->position] == '0' && 
        lexer->position + 1 < (int)strlen(lexer->source) &&
        (lexer->source[lexer->position + 1] == 'x' || lexer->source[lexer->position + 1] == 'X')) {
        lexer->position += 2; // Skip 0x
        lexer->column += 2;
        
        while (lexer->position < (int)strlen(lexer->source) && 
               isxdigit(lexer->source[lexer->position])) {
            lexer->position++;
            lexer->column++;
        }
    }
    // Handle binary literals (0b...)
    else if (lexer->source[lexer->position] == '0' && 
             lexer->position + 1 < (int)strlen(lexer->source) &&
             (lexer->source[lexer->position + 1] == 'b' || lexer->source[lexer->position + 1] == 'B')) {
        lexer->position += 2; // Skip 0b
        lexer->column += 2;
        
        while (lexer->position < (int)strlen(lexer->source) && 
               (lexer->source[lexer->position] == '0' || lexer->source[lexer->position] == '1')) {
            lexer->position++;
            lexer->column++;
        }
    }
    // Handle decimal numbers (including floats)
    else {
        bool has_dot = false;
        
        while (lexer->position < (int)strlen(lexer->source)) {
            char c = lexer->source[lexer->position];
            
            if (isdigit(c)) {
                lexer->position++;
                lexer->column++;
            } else if (c == '.' && !has_dot && 
                       lexer->position + 1 < (int)strlen(lexer->source) &&
                       isdigit(lexer->source[lexer->position + 1])) {
                has_dot = true;
                lexer->position++;
                lexer->column++;
            } else if ((c == 'f' || c == 'F') && has_dot) {
                // Float suffix
                lexer->position++;
                lexer->column++;
                break;
            } else {
                break;
            }
        }
    }
    
    int length = lexer->position - start;
    char *value = zeno_malloc(length + 1);
    strncpy(value, lexer->source + start, length);
    value[length] = '\0';
    
    return (Token){TOKEN_NUMBER, value, lexer->line, start_col};
}

static Token read_string(Lexer *lexer) {
    int start_col = lexer->column;
    lexer->position++; // Skip opening quote
    lexer->column++;
    
    int start = lexer->position;
    
    while (lexer->position < (int)strlen(lexer->source) && 
           lexer->source[lexer->position] != '"') {
        if (lexer->source[lexer->position] == '\n') {
            lexer->line++;
            lexer->column = 1;
        } else {
            lexer->column++;
        }
        lexer->position++;
    }
    
    int length = lexer->position - start;
    char *value = zeno_malloc(length + 1);
    strncpy(value, lexer->source + start, length);
    value[length] = '\0';
    
    if (lexer->position < (int)strlen(lexer->source)) {
        lexer->position++; // Skip closing quote
        lexer->column++;
    }
    
    return (Token){TOKEN_STRING, value, lexer->line, start_col};
}

static Token read_char(Lexer *lexer) {
    int start_col = lexer->column;
    lexer->position++; // Skip opening quote
    lexer->column++;
    
    char char_value = '\0';
    
    if (lexer->position < (int)strlen(lexer->source)) {
        if (lexer->source[lexer->position] == '\\' &&
            lexer->position + 1 < (int)strlen(lexer->source)) {
            // Handle escape sequences
            lexer->position++;
            lexer->column++;
            
            char escape = lexer->source[lexer->position];
            switch (escape) {
                case 'n': char_value = '\n'; break;
                case 't': char_value = '\t'; break;
                case 'r': char_value = '\r'; break;
                case '\\': char_value = '\\'; break;
                case '\'': char_value = '\''; break;
                case '"': char_value = '"'; break;
                case '0': char_value = '\0'; break;
                default: char_value = escape; break;
            }
        } else {
            char_value = lexer->source[lexer->position];
        }
        
        lexer->position++;
        lexer->column++;
    }
    
    // Skip closing quote
    if (lexer->position < (int)strlen(lexer->source) &&
        lexer->source[lexer->position] == '\'') {
        lexer->position++;
        lexer->column++;
    }
    
    char *value = zeno_malloc(2);
    value[0] = char_value;
    value[1] = '\0';
    
    return (Token){TOKEN_CHAR, value, lexer->line, start_col};
}

static Token read_string_interpolated(Lexer *lexer) {
    int start_col = lexer->column;
    lexer->position++; // Skip $
    lexer->position++; // Skip opening quote
    lexer->column += 2;
    
    int start = lexer->position;
    int brace_count = 0;
    
    while (lexer->position < (int)strlen(lexer->source)) {
        char c = lexer->source[lexer->position];
        
        if (c == '"' && brace_count == 0) {
            break;
        } else if (c == '{') {
            brace_count++;
        } else if (c == '}') {
            brace_count--;
        } else if (c == '\n') {
            lexer->line++;
            lexer->column = 1;
            lexer->position++;
            continue;
        }
        
        lexer->position++;
        lexer->column++;
    }
    
    int length = lexer->position - start;
    char *value = zeno_malloc(length + 1);
    strncpy(value, lexer->source + start, length);
    value[length] = '\0';
    
    if (lexer->position < (int)strlen(lexer->source)) {
        lexer->position++; // Skip closing quote
        lexer->column++;
    }
    
    return (Token){TOKEN_STRING_INTERPOLATED, value, lexer->line, start_col};
}

static Token read_atom(Lexer *lexer) {
    int start_col = lexer->column;
    lexer->position++; // Skip ':'
    lexer->column++;
    
    int start = lexer->position;
    
    // Read identifier part after ':'
    while (lexer->position < (int)strlen(lexer->source) && 
           is_alnum(lexer->source[lexer->position])) {
        lexer->position++;
        lexer->column++;
    }
    
    int length = lexer->position - start;
    char *value = zeno_malloc(length + 2); // +1 for ':' and +1 for null
    value[0] = ':';
    strncpy(value + 1, lexer->source + start, length);
    value[length + 1] = '\0';
    
    return (Token){TOKEN_ATOM, value, lexer->line, start_col};
}

static Token read_interpolated_string(Lexer *lexer) {
    int start_col = lexer->column - 2; // Account for $"
    int start = lexer->position;
    
    // Read the string content, handling {} interpolation expressions
    while (lexer->position < (int)strlen(lexer->source) && 
           lexer->source[lexer->position] != '"') {
        if (lexer->source[lexer->position] == '\\') {
            lexer->position++; // Skip escape character
            lexer->column++;
            if (lexer->position < (int)strlen(lexer->source)) {
                lexer->position++; // Skip escaped character
                lexer->column++;
            }
        } else if (lexer->source[lexer->position] == '\n') {
            lexer->line++;
            lexer->column = 1;
            lexer->position++;
        } else {
            lexer->position++;
            lexer->column++;
        }
    }
    
    if (lexer->position >= (int)strlen(lexer->source)) {
        // Unterminated string
        return (Token){TOKEN_UNKNOWN, zeno_strdup("unterminated string"), lexer->line, start_col};
    }
    
    // Skip closing quote
    lexer->position++;
    lexer->column++;
    
    int length = lexer->position - start - 1; // -1 for closing quote
    char *value = zeno_malloc(length + 1);
    strncpy(value, lexer->source + start, length);
    value[length] = '\0';
    
    return (Token){TOKEN_STRING_INTERPOLATED, value, lexer->line, start_col};
}

// Process macro directives and expand macros in source text
static char* preprocess_source_with_directives(Lexer *lexer, const char *source) {
    if (!source || !lexer || !lexer->preprocessor) return zeno_strdup(source);
    
    int output_capacity = strlen(source) * 2;
    char* output = zeno_malloc(output_capacity);
    int output_len = 0;
    
    const char* line_start = source;
    const char* pos = source;
    
    while (*pos) {
        // Find end of current line
        const char* line_end = pos;
        while (*line_end && *line_end != '\n') line_end++;
        
        int line_len = line_end - line_start;
        char* line = zeno_malloc(line_len + 1);
        strncpy(line, line_start, line_len);
        line[line_len] = '\0';
        
        // Trim whitespace from line
        char* trimmed = line;
        while (isspace(*trimmed)) trimmed++;
        
        bool skip_line = should_skip_line(lexer->preprocessor);
        
        // Check if this is a macro directive
        if (trimmed[0] == '@') {
            if (strncmp(trimmed, "@define ", 8) == 0) {
                if (!skip_line) {
                    // Parse @define directive
                    char* def_line = trimmed + 8;
                    while (isspace(*def_line)) def_line++;
                    
                    // Find macro name and check for function-like macro
                    char* name_start = def_line;
                    char* name_end = name_start;
                    while (*name_end && !isspace(*name_end) && *name_end != '(') name_end++;
                    
                    int name_len = name_end - name_start;
                    char* macro_name = zeno_malloc(name_len + 1);
                    strncpy(macro_name, name_start, name_len);
                    macro_name[name_len] = '\0';
                    
                    // Check if this is a function-like macro
                    if (*name_end == '(') {
                        // Parse parameters
                        char* param_start = name_end;
                        char* param_end = param_start;
                        while (*param_end && *param_end != ')') param_end++;
                        if (*param_end == ')') param_end++;
                        
                        int param_text_len = param_end - param_start;
                        char* param_text = zeno_malloc(param_text_len + 1);
                        strncpy(param_text, param_start, param_text_len);
                        param_text[param_text_len] = '\0';
                        
                        int param_count;
                        char** params = parse_macro_parameters(param_text, &param_count);
                        
                        // Find replacement text
                        char* replacement = param_end;
                        while (isspace(*replacement)) replacement++;
                        
                        define_function_macro(lexer->preprocessor, macro_name, params, param_count, replacement);
                        free(param_text);
                    } else {
                        // Simple macro
                        // Find replacement text
                        char* replacement = name_end;
                        while (isspace(*replacement)) replacement++;
                        
                        define_macro(lexer->preprocessor, macro_name, replacement);
                    }
                    
                    free(macro_name);
                }
            } else if (strncmp(trimmed, "@undef ", 7) == 0) {
                if (!skip_line) {
                    char* undef_line = trimmed + 7;
                    while (isspace(*undef_line)) undef_line++;
                    
                    // Find macro name to undefine
                    char* name_end = undef_line;
                    while (*name_end && !isspace(*name_end)) name_end++;
                    *name_end = '\0';
                    
                    undefine_macro(lexer->preprocessor, undef_line);
                }
            } else if (strncmp(trimmed, "@ifdef ", 7) == 0) {
                char* ifdef_line = trimmed + 7;
                while (isspace(*ifdef_line)) ifdef_line++;
                
                char* name_end = ifdef_line;
                while (*name_end && !isspace(*name_end)) name_end++;
                *name_end = '\0';
                
                process_ifdef(lexer->preprocessor, ifdef_line);
            } else if (strncmp(trimmed, "@ifndef ", 8) == 0) {
                char* ifndef_line = trimmed + 8;
                while (isspace(*ifndef_line)) ifndef_line++;
                
                char* name_end = ifndef_line;
                while (*name_end && !isspace(*name_end)) name_end++;
                *name_end = '\0';
                
                process_ifndef(lexer->preprocessor, ifndef_line);
            } else if (strncmp(trimmed, "@else", 5) == 0) {
                process_else(lexer->preprocessor);
            } else if (strncmp(trimmed, "@endif", 6) == 0) {
                process_endif(lexer->preprocessor);
            }
            
            // Skip macro directive lines in output
            free(line);
        } else if (!skip_line) {
            // Expand macros in regular code lines
            char* expanded = expand_macros(lexer->preprocessor, line);
            int expanded_len = strlen(expanded);
            
            // Ensure output buffer is large enough
            while (output_len + expanded_len + 2 >= output_capacity) {
                output_capacity *= 2;
                output = zeno_realloc(output, output_capacity);
            }
            
            strcpy(output + output_len, expanded);
            output_len += expanded_len;
            
            // Add newline if original had one
            if (*line_end == '\n') {
                output[output_len++] = '\n';
            }
            
            free(expanded);
            free(line);
        } else {
            // Skipping this line due to conditional compilation
            free(line);
        }
        
        // Move to next line
        pos = line_end;
        if (*pos == '\n') pos++;
        line_start = pos;
    }
    
    output[output_len] = '\0';
    return output;
}

Lexer* lexer_new(const char *source) {
    Lexer *lexer = zeno_malloc(sizeof(Lexer));
    lexer->preprocessor = preprocessor_new();
    
    // Preprocess the source text (expand macros)
    lexer->preprocessed_source = preprocess_source_with_directives(lexer, source);
    
    // Use preprocessed source as the main source
    lexer->source = lexer->preprocessed_source;
    
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
    return lexer;
}

void lexer_free(Lexer *lexer) {
    if (lexer) {
        if (lexer->preprocessed_source) {
            free(lexer->preprocessed_source);
        }
        if (lexer->preprocessor) {
            preprocessor_free(lexer->preprocessor);
        }
        free(lexer);
    }
}

Token lexer_next_token(Lexer *lexer) {
    skip_whitespace(lexer);
    
    // Skip comments
    while (lexer->position + 1 < (int)strlen(lexer->source)) {
        if (lexer->source[lexer->position] == '/' && 
            lexer->source[lexer->position + 1] == '/') {
            skip_single_line_comment(lexer);
            skip_whitespace(lexer);
        } else if (lexer->source[lexer->position] == '/' && 
                   lexer->source[lexer->position + 1] == '*') {
            skip_multi_line_comment(lexer);
            skip_whitespace(lexer);
        } else {
            break;
        }
    }
    
    if (lexer->position >= (int)strlen(lexer->source)) {
        return (Token){TOKEN_EOF, NULL, lexer->line, lexer->column};
    }
    
    char current = lexer->source[lexer->position];
    
    if (is_alpha(current)) {
        return read_identifier(lexer);
    }
    
    if (isdigit(current)) {
        return read_number(lexer);
    }
    
    if (current == '"') {
        return read_string(lexer);
    }
    
    if (current == '\'') {
        return read_char(lexer);
    }
    
    if (current == '$' && lexer->position + 1 < (int)strlen(lexer->source) && 
        lexer->source[lexer->position + 1] == '"') {
        return read_string_interpolated(lexer);
    }
    
    if (current == ':' && lexer->position + 1 < (int)strlen(lexer->source) &&
        is_alpha(lexer->source[lexer->position + 1])) {
        // Check if this looks like a type annotation vs an atom
        int pos = lexer->position + 1;
        int len = 0;
        while (pos < (int)strlen(lexer->source) && is_alnum(lexer->source[pos])) {
            pos++;
            len++;
        }
        
        char type_name[32];
        if (len < sizeof(type_name)) {
            strncpy(type_name, lexer->source + lexer->position + 1, len);
            type_name[len] = '\0';
            
            // Check if this is a known type name
            if (strcmp(type_name, "int") == 0 || strcmp(type_name, "string") == 0 ||
                strcmp(type_name, "bool") == 0 || strcmp(type_name, "f32") == 0 ||
                strcmp(type_name, "f64") == 0 || strcmp(type_name, "char") == 0 ||
                strstr(type_name, "int") != NULL) { // covers i8, i16, i32, i64, u8, u16, u32, u64
                // This looks like a type annotation - let it fall through to normal token handling
            } else {
                // This is an atom (:ok, :error, etc.)
                return read_atom(lexer);
            }
        } else {
            // Long identifier, probably an atom
            return read_atom(lexer);
        }
    }
    
    // Handle multi-character and single-character tokens
    Token token = {TOKEN_UNKNOWN, NULL, lexer->line, lexer->column};
    char *value = NULL;
    int advance = 1;
    
    switch (current) {
        case '(': 
            token.type = TOKEN_LPAREN;
            value = zeno_strdup("(");
            break;
        case ')': 
            token.type = TOKEN_RPAREN;
            value = zeno_strdup(")");
            break;
        case '{': 
            token.type = TOKEN_LBRACE;
            value = zeno_strdup("{");
            break;
        case '}': 
            token.type = TOKEN_RBRACE;
            value = zeno_strdup("}");
            break;
        case '[': 
            token.type = TOKEN_LBRACKET;
            value = zeno_strdup("[");
            break;
        case ']': 
            token.type = TOKEN_RBRACKET;
            value = zeno_strdup("]");
            break;
        case ';': 
            token.type = TOKEN_SEMICOLON;
            value = zeno_strdup(";");
            break;
        case ',': 
            token.type = TOKEN_COMMA;
            value = zeno_strdup(",");
            break;
        case '+':
            token.type = TOKEN_PLUS;
            value = zeno_strdup("+");
            break;
        case '-':
            token.type = TOKEN_MINUS;
            value = zeno_strdup("-");
            break;
        case '*':
            token.type = TOKEN_MULTIPLY;
            value = zeno_strdup("*");
            break;
        case '/':
            token.type = TOKEN_DIVIDE;
            value = zeno_strdup("/");
            break;
        case '%':
            token.type = TOKEN_MODULO;
            value = zeno_strdup("%");
            break;
        case '.':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '.') {
                if (lexer->position + 2 < (int)strlen(lexer->source) &&
                    lexer->source[lexer->position + 2] == '=') {
                    token.type = TOKEN_DOT_DOT_EQUAL;
                    value = zeno_strdup("..=");
                    advance = 3;
                } else {
                    token.type = TOKEN_DOT_DOT;
                    value = zeno_strdup("..");
                    advance = 2;
                }
            } else {
                token.type = TOKEN_DOT;
                value = zeno_strdup(".");
            }
            break;
        case '?':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '.') {
                token.type = TOKEN_QUESTION_DOT;
                value = zeno_strdup("?.");
                advance = 2;
            } else {
                token.type = TOKEN_QUESTION;
                value = zeno_strdup("?");
            }
            break;
        case ':':
            if (lexer->position + 1 < (int)strlen(lexer->source)) {
                char next = lexer->source[lexer->position + 1];
                if (next == ':') {
                    token.type = TOKEN_DOUBLE_COLON;
                    value = zeno_strdup("::");
                    advance = 2;
                } else if (is_alpha(next) || next == '_') {
                    // Check if this looks like a type annotation vs an atom
                    // Type annotations: :int, :string, :f64, etc. (common type names)
                    // Atoms: :ok, :error, :pending, etc. (semantic values)
                    
                    // Look ahead to see if this matches common type patterns
                    int pos = lexer->position + 1;
                    int len = 0;
                    while (pos < (int)strlen(lexer->source) && is_alnum(lexer->source[pos])) {
                        pos++;
                        len++;
                    }
                    
                    char type_name[32];
                    if (len < sizeof(type_name)) {
                        strncpy(type_name, lexer->source + lexer->position + 1, len);
                        type_name[len] = '\0';
                        
                        // Check if this is a known type name - if so, tokenize as colon + identifier
                        if (strcmp(type_name, "int") == 0 || strcmp(type_name, "string") == 0 ||
                            strcmp(type_name, "bool") == 0 || strcmp(type_name, "f32") == 0 ||
                            strcmp(type_name, "f64") == 0 || strcmp(type_name, "char") == 0 ||
                            strstr(type_name, "int") != NULL) { // covers i8, i16, i32, i64, u8, u16, u32, u64
                            // This looks like a type annotation, not an atom
                            token.type = TOKEN_COLON;
                            value = zeno_strdup(":");
                        } else {
                            // This is an atom (:ok, :error, etc.)
                            return read_atom(lexer);
                        }
                    } else {
                        // Long identifier, probably an atom
                        return read_atom(lexer);
                    }
                } else {
                    token.type = TOKEN_COLON;
                    value = zeno_strdup(":");
                }
            } else {
                token.type = TOKEN_COLON;
                value = zeno_strdup(":");
            }
            break;
        case '=':
            if (lexer->position + 1 < (int)strlen(lexer->source)) {
                char next = lexer->source[lexer->position + 1];
                if (next == '>') {
                    token.type = TOKEN_FAT_ARROW;
                    value = zeno_strdup("=>");
                    advance = 2;
                } else if (next == '=') {
                    token.type = TOKEN_EQUAL;
                    value = zeno_strdup("==");
                    advance = 2;
                } else {
                    token.type = TOKEN_ASSIGN;
                    value = zeno_strdup("=");
                }
            } else {
                token.type = TOKEN_ASSIGN;
                value = zeno_strdup("=");
            }
            break;
        case '!':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '=') {
                token.type = TOKEN_NOT_EQUAL;
                value = zeno_strdup("!=");
                advance = 2;
            } else {
                token.type = TOKEN_LOGICAL_NOT;
                value = zeno_strdup("!");
            }
            break;
        case '<':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '=') {
                token.type = TOKEN_LESS_EQUAL;
                value = zeno_strdup("<=");
                advance = 2;
            } else {
                token.type = TOKEN_LESS_THAN;
                value = zeno_strdup("<");
            }
            break;
        case '>':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '=') {
                token.type = TOKEN_GREATER_EQUAL;
                value = zeno_strdup(">=");
                advance = 2;
            } else {
                token.type = TOKEN_GREATER_THAN;
                value = zeno_strdup(">");
            }
            break;
        case '&':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '&') {
                token.type = TOKEN_LOGICAL_AND;
                value = zeno_strdup("&&");
                advance = 2;
            } else {
                token.type = TOKEN_UNKNOWN;
                value = zeno_strdup("&");
            }
            break;
        case '|':
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '|') {
                token.type = TOKEN_LOGICAL_OR;
                value = zeno_strdup("||");
                advance = 2;
            } else if (lexer->position + 1 < (int)strlen(lexer->source) &&
                       lexer->source[lexer->position + 1] == '>') {
                token.type = TOKEN_PIPE_FORWARD;
                value = zeno_strdup("|>");
                advance = 2;
            } else {
                token.type = TOKEN_PIPE;
                value = zeno_strdup("|");
            }
            break;
        case '$':
            // String interpolation: $"..."
            if (lexer->position + 1 < (int)strlen(lexer->source) &&
                lexer->source[lexer->position + 1] == '"') {
                lexer->position += 2; // Skip $"
                lexer->column += 2;
                return read_interpolated_string(lexer);
            } else {
                // Standalone $ for macro variables
                token.type = TOKEN_DOLLAR;
                value = zeno_strdup("$");
            }
            break;
        default:
            token.type = TOKEN_UNKNOWN;
            value = zeno_malloc(2);
            value[0] = current;
            value[1] = '\0';
            break;
    }
    
    token.value = value;
    lexer->position += advance;
    lexer->column += advance;
    
    return token;
}

void token_free(Token *token) {
    if (token && token->value) {
        free(token->value);
        token->value = NULL;
    }
}