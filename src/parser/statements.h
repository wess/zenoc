#ifndef PARSER_STATEMENTS_H
#define PARSER_STATEMENTS_H

#include "parser/parser.h"

// Statement parsing functions
ASTNode* parse_variable_declaration(Parser *parser);
ASTNode* parse_function_declaration(Parser *parser);

// Control flow statements
ASTNode* parse_if_statement(Parser *parser);
ASTNode* parse_match_statement(Parser *parser);
ASTNode* parse_for_statement(Parser *parser);
ASTNode* parse_while_statement(Parser *parser);
ASTNode* parse_return_statement(Parser *parser);
ASTNode* parse_break_statement(Parser *parser);
ASTNode* parse_continue_statement(Parser *parser);

// Block parsing
ASTNode* parse_block(Parser *parser);
ASTNode* parse_statement_list(Parser *parser);

// Pattern matching
ASTNode* parse_pattern(Parser *parser);
ASTNode* parse_match_arm(Parser *parser);

// Macro parsing
ASTNode* parse_pattern_macro_definition(Parser *parser);
ASTNode* parse_macro_pattern(Parser *parser);
ASTNode* parse_macro_rule(Parser *parser);
ASTNode* parse_macro_call(Parser *parser);

#endif