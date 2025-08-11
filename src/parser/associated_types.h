#ifndef PARSER_ASSOCIATED_TYPES_H
#define PARSER_ASSOCIATED_TYPES_H

#include "parser/parser.h"
#include <stdbool.h>

// Associated type node types (extending existing NodeType enum conceptually)
typedef enum {
    ASSOC_TYPE_DECLARATION,
    ASSOC_TYPE_BINDING,
    ASSOC_TYPE_CONSTRAINT
} AssocTypeKind;

// Associated type parsing functions
ASTNode* parse_associated_type_declaration(Parser *parser);
ASTNode* parse_associated_type_binding(Parser *parser);
ASTNode* parse_type_constraint(Parser *parser);

// Protocol enhancement with associated types
ASTNode* parse_protocol_with_associated_types(Parser *parser);
ASTNode* parse_extend_with_type_bindings(Parser *parser);

// Type alias parsing
ASTNode* parse_type_alias(Parser *parser);

// Associated type utilities
bool is_associated_type_declaration(ASTNode *node);
char* get_associated_type_name(ASTNode *assoc_type_node);

#endif