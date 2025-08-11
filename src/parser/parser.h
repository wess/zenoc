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
    NODE_UNION,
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
    NODE_DEFER,
    NODE_ASYNC_FUNCTION,
    NODE_AWAIT,
    NODE_PATTERN_MACRO_DEF,
    NODE_PATTERN_MACRO_RULE,
    NODE_PATTERN_MACRO_CALL,
    NODE_MACRO_PATTERN,
    NODE_MACRO_TEMPLATE,
    NODE_MACRO_VARIABLE,
    NODE_ARRAY,
    NODE_STRUCT_INIT,
    NODE_FIELD_ACCESS,
    NODE_RANGE,
    NODE_GUARD_CLAUSE,
    NODE_TYPE_CHECK,
    NODE_GUARDED_FUNCTION,
    NODE_GENERIC_PARAM,
    NODE_GENERIC_TYPE,
    NODE_GENERIC_FUNCTION,
    NODE_GENERIC_STRUCT,
    NODE_PROTOCOL,
    NODE_PROTOCOL_FUNCTION,
    NODE_TYPE_ALIAS,
    NODE_ARC,
    NODE_MOVE,
    NODE_OWN,
    NODE_LINEAR,
    NODE_CONSUME,
    NODE_REGION,
    NODE_PIPE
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