#include "ast/nodes.h"
#include "common/common.h"

ASTNode* ast_node_new(NodeType type, const char *value) {
    ASTNode *node = zeno_malloc(sizeof(ASTNode));
    node->type = type;
    node->value = value ? zeno_strdup(value) : NULL;
    node->children = NULL;
    node->child_count = 0;
    node->line = 0;
    node->column = 0;
    return node;
}

ASTNode* ast_node_new_with_location(NodeType type, const char *value, int line, int column) {
    ASTNode *node = ast_node_new(type, value);
    node->line = line;
    node->column = column;
    return node;
}

void ast_node_add_child(ASTNode *parent, ASTNode *child) {
    if (!parent || !child) return;
    
    parent->child_count++;
    parent->children = zeno_realloc(parent->children, 
                                    sizeof(ASTNode*) * parent->child_count);
    parent->children[parent->child_count - 1] = child;
}

void ast_node_free(ASTNode *node) {
    if (!node) return;
    
    // Free children recursively
    for (int i = 0; i < node->child_count; i++) {
        ast_node_free(node->children[i]);
    }
    
    // Free node data
    if (node->value) {
        free(node->value);
    }
    if (node->children) {
        free(node->children);
    }
    free(node);
}

// Utility functions
int ast_node_child_count(const ASTNode *node) {
    return node ? node->child_count : 0;
}

ASTNode* ast_node_get_child(const ASTNode *node, int index) {
    if (!node || index < 0 || index >= node->child_count) {
        return NULL;
    }
    return node->children[index];
}

bool ast_node_has_children(const ASTNode *node) {
    return node && node->child_count > 0;
}

// Type classification helpers
bool ast_node_is_expression(const ASTNode *node) {
    if (!node) return false;
    
    switch (node->type) {
        case NODE_NUMBER:
        case NODE_STRING:
        case NODE_STRING_INTERPOLATED:
        case NODE_CHAR:
        case NODE_BOOLEAN:
        case NODE_IDENTIFIER:
        case NODE_ATOM:
        case NODE_CALL:
        case NODE_BINARY_OP:
        case NODE_UNARY_OP:
        case NODE_STRUCT_INIT:
        case NODE_FIELD_ACCESS:
        case NODE_ARRAY:
        case NODE_RANGE:
            return true;
        default:
            return false;
    }
}

bool ast_node_is_statement(const ASTNode *node) {
    if (!node) return false;
    
    switch (node->type) {
        case NODE_VARIABLE:
        case NODE_IF:
        case NODE_MATCH:
        case NODE_FOR:
        case NODE_WHILE:
        case NODE_BLOCK:
        case NODE_RETURN:
        case NODE_BREAK:
        case NODE_CONTINUE:
            return true;
        default:
            return false;
    }
}

bool ast_node_is_declaration(const ASTNode *node) {
    if (!node) return false;
    
    switch (node->type) {
        case NODE_FUNCTION:
        case NODE_STRUCT:
        case NODE_ENUM:
        case NODE_UNION:
        case NODE_TRAIT:
        case NODE_PROTOCOL:
        case NODE_GENERIC_FUNCTION:
        case NODE_GENERIC_STRUCT:
            return true;
        default:
            return false;
    }
}