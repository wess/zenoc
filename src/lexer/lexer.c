#include "lexer.h"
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
    else if (strcmp(value, "trait") == 0) type = TOKEN_TRAIT;
    else if (strcmp(value, "extend") == 0) type = TOKEN_EXTEND;
    else if (strcmp(value, "module") == 0) type = TOKEN_MODULE;
    else if (strcmp(value, "mut") == 0) type = TOKEN_MUT;
    else if (strcmp(value, "return") == 0) type = TOKEN_RETURN;
    else if (strcmp(value, "for") == 0) type = TOKEN_FOR;
    else if (strcmp(value, "while") == 0) type = TOKEN_WHILE;
    else if (strcmp(value, "break") == 0) type = TOKEN_BREAK;
    else if (strcmp(value, "continue") == 0) type = TOKEN_CONTINUE;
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

Lexer* lexer_new(const char *source) {
    Lexer *lexer = zeno_malloc(sizeof(Lexer));
    lexer->source = source;
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
    return lexer;
}

void lexer_free(Lexer *lexer) {
    if (lexer) {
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
        return read_atom(lexer);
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
                    // This is an atom (:ok, :error, etc.)
                    return read_atom(lexer);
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
                    token.type = TOKEN_ARROW;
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
            } else {
                token.type = TOKEN_UNKNOWN;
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
                token.type = TOKEN_UNKNOWN;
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