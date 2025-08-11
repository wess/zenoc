#ifndef PARSER_CORE_H
#define PARSER_CORE_H

#include "parser/parser.h"
#include <stdbool.h>

// Core parser infrastructure
Parser* parser_new(Lexer *lexer);
void parser_free(Parser *parser);

// Token management
void advance_token(Parser *parser);
bool match_token(Parser *parser, TokenType type);
bool check_token(Parser *parser, TokenType type);
Token peek_token(Parser *parser);

// Basic parsing utilities
ASTNode* parse_identifier(Parser *parser);
ASTNode* parse_number(Parser *parser);
ASTNode* parse_string(Parser *parser);
ASTNode* parse_char(Parser *parser);
ASTNode* parse_boolean(Parser *parser);
ASTNode* parse_atom(Parser *parser);

// Error handling
void parser_error(Parser *parser, const char *message);
bool parser_has_error(Parser *parser);

#endif