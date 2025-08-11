#ifndef LEXER_H
#define LEXER_H

#include "preprocessor/preprocessor.h"

typedef enum {
    TOKEN_EOF,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_STRING,
    TOKEN_STRING_INTERPOLATED,
    TOKEN_CHAR,
    TOKEN_CONST,
    TOKEN_LET,
    TOKEN_FN,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_ATOM,
    TOKEN_MATCH,
    TOKEN_WHEN,
    TOKEN_IMPORT,
    TOKEN_FROM,
    TOKEN_PUB,
    TOKEN_STRUCT,
    TOKEN_ENUM,
    TOKEN_UNION,
    TOKEN_TYPE,
    TOKEN_TRAIT,
    TOKEN_PROTOCOL,
    TOKEN_EXTEND,
    TOKEN_MODULE,
    TOKEN_MUT,
    TOKEN_MOVE,
    TOKEN_OWNED,
    TOKEN_LINEAR,
    TOKEN_CONSUME,
    TOKEN_REGION,
    TOKEN_RETURN,
    TOKEN_FOR,
    TOKEN_WHILE,
    TOKEN_BREAK,
    TOKEN_CONTINUE,
    TOKEN_DEFER,
    TOKEN_ASYNC,
    TOKEN_AWAIT,
    TOKEN_MACRO_DEFINE,
    TOKEN_MACRO_UNDEF,
    TOKEN_MACRO_IFDEF,
    TOKEN_MACRO_IFNDEF,
    TOKEN_MACRO_ELSE,
    TOKEN_MACRO_ENDIF,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_TRUE,
    TOKEN_FALSE,
    
    // Type predicates
    TOKEN_IS_STRING,
    TOKEN_IS_INT,
    TOKEN_IS_FLOAT,
    TOKEN_IS_BOOL,
    TOKEN_IS_ATOM,
    TOKEN_IS_NIL,
    
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_LBRACKET,
    TOKEN_RBRACKET,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_COLON,
    TOKEN_DOT,
    TOKEN_DOT_DOT,
    TOKEN_DOT_DOT_EQUAL,
    TOKEN_QUESTION,
    TOKEN_QUESTION_DOT,
    TOKEN_ASSIGN,
    TOKEN_ARROW,
    TOKEN_DOUBLE_COLON,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_MODULO,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LESS_THAN,
    TOKEN_GREATER_THAN,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER_EQUAL,
    TOKEN_LOGICAL_AND,
    TOKEN_LOGICAL_OR,
    TOKEN_LOGICAL_NOT,
    TOKEN_PIPE,
    TOKEN_PIPE_FORWARD,   // |> (pipe forward operator)
    TOKEN_DOLLAR,         // $ (for macro variables)
    TOKEN_FAT_ARROW,      // => (for macro patterns)
    TOKEN_GENERIC_OPEN,   // <
    TOKEN_GENERIC_CLOSE,  // >
    TOKEN_UNKNOWN
} TokenType;

typedef struct {
    TokenType type;
    char *value;
    int line;
    int column;
} Token;

typedef struct {
    const char *source;
    char *preprocessed_source;  // Source after macro expansion
    int position;
    int line;
    int column;
    Preprocessor *preprocessor;
} Lexer;

Lexer* lexer_new(const char *source);
void lexer_free(Lexer *lexer);
Token lexer_next_token(Lexer *lexer);
void token_free(Token *token);

#endif