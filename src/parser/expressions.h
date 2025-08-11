#ifndef PARSER_EXPRESSIONS_H
#define PARSER_EXPRESSIONS_H

#include "parser/parser.h"

// Expression parsing functions
ASTNode* parse_expression(Parser *parser);
ASTNode* parse_equality(Parser *parser);
ASTNode* parse_comparison(Parser *parser);
ASTNode* parse_term(Parser *parser);
ASTNode* parse_factor(Parser *parser);
ASTNode* parse_unary(Parser *parser);
ASTNode* parse_primary(Parser *parser);

// Complex expressions
ASTNode* parse_call(Parser *parser);
ASTNode* parse_field_access(Parser *parser);
ASTNode* parse_array_literal(Parser *parser);
ASTNode* parse_struct_instantiation(Parser *parser);
ASTNode* parse_struct_instantiation_from_name(Parser *parser, ASTNode *struct_name);

// Range expressions
ASTNode* parse_range(Parser *parser);

#endif