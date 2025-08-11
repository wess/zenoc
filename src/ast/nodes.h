#ifndef AST_NODES_H
#define AST_NODES_H

#include "parser/parser.h"
#include <stdbool.h>

// AST node creation and manipulation utilities
ASTNode* ast_node_new(NodeType type, const char *value);
ASTNode* ast_node_new_with_location(NodeType type, const char *value, int line, int column);
void ast_node_add_child(ASTNode *parent, ASTNode *child);
void ast_node_free(ASTNode *node);

// AST utility functions
int ast_node_child_count(const ASTNode *node);
ASTNode* ast_node_get_child(const ASTNode *node, int index);
bool ast_node_has_children(const ASTNode *node);

// AST node type helpers
bool ast_node_is_expression(const ASTNode *node);
bool ast_node_is_statement(const ASTNode *node);
bool ast_node_is_declaration(const ASTNode *node);

#endif