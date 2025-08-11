#include "parser/statements.h"
#include "parser/core.h"
#include "parser/expressions.h"
#include "ast/nodes.h"
#include "common/common.h"

// Parse pattern macro definition: @define macro_name { ... }
ASTNode* parse_pattern_macro_definition(Parser *parser) {
    if (!match_token(parser, TOKEN_MACRO_DEFINE)) {
        return NULL;
    }
    
    // Parse macro name
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Expect opening brace
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(name);
        return NULL;
    }
    
    // Create macro definition node
    ASTNode *macro_def = ast_node_new(NODE_PATTERN_MACRO_DEF, NULL);
    ast_node_add_child(macro_def, name);
    
    // Parse macro rules until closing brace
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *rule = parse_macro_rule(parser);
        if (rule) {
            ast_node_add_child(macro_def, rule);
        } else {
            // Skip malformed rule
            advance_token(parser);
        }
    }
    
    // Expect closing brace
    if (!match_token(parser, TOKEN_RBRACE)) {
        ast_node_free(macro_def);
        return NULL;
    }
    
    return macro_def;
}

// Parse macro rule: (pattern, pattern, ...) => { body }
ASTNode* parse_macro_rule(Parser *parser) {
    // Expect opening parenthesis
    if (!match_token(parser, TOKEN_LPAREN)) {
        return NULL;
    }
    
    // Create rule node
    ASTNode *rule = ast_node_new(NODE_PATTERN_MACRO_RULE, NULL);
    
    // Parse patterns
    while (parser->current_token.type != TOKEN_RPAREN && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *pattern = parse_macro_pattern(parser);
        if (pattern) {
            ast_node_add_child(rule, pattern);
        }
        
        // Handle comma separation
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else if (parser->current_token.type != TOKEN_RPAREN) {
            // Expected comma or closing paren
            break;
        }
    }
    
    // Expect closing parenthesis
    if (!match_token(parser, TOKEN_RPAREN)) {
        ast_node_free(rule);
        return NULL;
    }
    
    // Expect fat arrow =>
    if (!match_token(parser, TOKEN_FAT_ARROW)) {
        ast_node_free(rule);
        return NULL;
    }
    
    // Parse body (either expression or block)
    ASTNode *body = NULL;
    if (parser->current_token.type == TOKEN_LBRACE) {
        body = parse_block(parser);
    } else {
        body = parse_expression(parser);
    }
    
    if (!body) {
        ast_node_free(rule);
        return NULL;
    }
    
    // Create template node to wrap the body
    ASTNode *template = ast_node_new(NODE_MACRO_TEMPLATE, NULL);
    ast_node_add_child(template, body);
    ast_node_add_child(rule, template);
    
    return rule;
}

// Parse macro pattern: $var:type or $var or $($var:type),*
ASTNode* parse_macro_pattern(Parser *parser) {
    // Expect dollar sign
    if (!match_token(parser, TOKEN_DOLLAR)) {
        return NULL;
    }
    
    // Check for variadic pattern $($var:type),*
    if (parser->current_token.type == TOKEN_LPAREN) {
        advance_token(parser); // consume (
        
        // Parse inner pattern
        ASTNode *inner_pattern = parse_macro_pattern(parser);
        if (!inner_pattern) {
            return NULL;
        }
        
        // Expect closing paren
        if (!match_token(parser, TOKEN_RPAREN)) {
            ast_node_free(inner_pattern);
            return NULL;
        }
        
        // Expect comma
        if (!match_token(parser, TOKEN_COMMA)) {
            ast_node_free(inner_pattern);
            return NULL;
        }
        
        // Expect asterisk
        if (!match_token(parser, TOKEN_MULTIPLY)) {
            ast_node_free(inner_pattern);
            return NULL;
        }
        
        // Create variadic pattern node
        ASTNode *variadic = ast_node_new(NODE_MACRO_PATTERN, "variadic");
        ast_node_add_child(variadic, inner_pattern);
        return variadic;
    }
    
    // Parse regular pattern: $var or $var:type
    ASTNode *var_name = parse_identifier(parser);
    if (!var_name) {
        return NULL;
    }
    
    // Create pattern node
    ASTNode *pattern = ast_node_new(NODE_MACRO_PATTERN, var_name->value);
    
    // Check for type annotation
    if (parser->current_token.type == TOKEN_COLON) {
        advance_token(parser); // consume :
        
        ASTNode *type_name = parse_identifier(parser);
        if (type_name) {
            // Store type constraint in pattern
            char *pattern_with_type = zeno_malloc(strlen(var_name->value) + strlen(type_name->value) + 2);
            sprintf(pattern_with_type, "%s:%s", var_name->value, type_name->value);
            free(pattern->value);
            pattern->value = pattern_with_type;
            ast_node_free(type_name);
        }
    }
    
    ast_node_free(var_name);
    return pattern;
}

// Parse macro call: macro_name!(args)
ASTNode* parse_macro_call(Parser *parser) {
    // This should be called when we see identifier!
    // For now, we'll handle this in the expression parser
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Check for exclamation mark
    if (parser->current_token.type != TOKEN_LOGICAL_NOT) { // Using ! token
        ast_node_free(name);
        return NULL;
    }
    advance_token(parser); // consume !
    
    // Expect opening parenthesis
    if (!match_token(parser, TOKEN_LPAREN)) {
        ast_node_free(name);
        return NULL;
    }
    
    // Create macro call node
    ASTNode *call = ast_node_new(NODE_PATTERN_MACRO_CALL, name->value);
    ast_node_free(name);
    
    // Parse arguments
    while (parser->current_token.type != TOKEN_RPAREN && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *arg = parse_expression(parser);
        if (arg) {
            ast_node_add_child(call, arg);
        }
        
        // Handle comma separation
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else if (parser->current_token.type != TOKEN_RPAREN) {
            break;
        }
    }
    
    // Expect closing parenthesis
    if (!match_token(parser, TOKEN_RPAREN)) {
        ast_node_free(call);
        return NULL;
    }
    
    return call;
}