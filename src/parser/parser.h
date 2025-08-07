#ifndef PARSER_H
#define PARSER_H

#include "lexer/lexer.h"

typedef enum {
    NODE_PROGRAM,
    NODE_FUNCTION,
    NODE_VARIABLE,
    NODE_IDENTIFIER,
    NODE_NUMBER,
    NODE_STRING,
    NODE_STRING_INTERPOLATED,
    NODE_CHAR,
    NODE_BOOLEAN,
    NODE_CALL,
    NODE_IMPORT,
    NODE_STRUCT,
    NODE_ENUM,
    NODE_TRAIT,
    NODE_EXTEND,
    NODE_FIELD,
    NODE_TYPE_ANNOTATION,
    NODE_PARAMETER,
    NODE_EXPRESSION,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_IF,
    NODE_ATOM,
    NODE_MATCH,
    NODE_MATCH_ARM,
    NODE_PATTERN,
    NODE_FOR,
    NODE_WHILE,
    NODE_BLOCK,
    NODE_RETURN,
    NODE_BREAK,
    NODE_CONTINUE,
    NODE_ARRAY,
    NODE_STRUCT_INIT,
    NODE_FIELD_ACCESS,
    NODE_RANGE,
    NODE_GUARD_CLAUSE,
    NODE_TYPE_CHECK,
    NODE_GUARDED_FUNCTION
} NodeType;

typedef struct ASTNode {
    NodeType type;
    char *value;
    struct ASTNode **children;
    int child_count;
    int line;
    int column;
} ASTNode;

typedef struct {
    Lexer *lexer;
    Token current_token;
} Parser;

Parser* parser_new(Lexer *lexer);
void parser_free(Parser *parser);
ASTNode* parser_parse(Parser *parser);
void ast_node_free(ASTNode *node);

#endif