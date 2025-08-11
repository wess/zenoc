#include "parser/associated_types.h"
#include "parser/core.h"
#include "ast/nodes.h"
#include "common/common.h"

ASTNode* parse_type_alias(Parser *parser) {
    // Parse: type TypeName = ConcreteType
    if (!match_token(parser, TOKEN_IDENTIFIER) || 
        strcmp(parser->current_token.value, "type") != 0) {
        return NULL;
    }
    advance_token(parser); // consume 'type'
    
    ASTNode *alias_name = parse_identifier(parser);
    if (!alias_name) return NULL;
    
    if (!match_token(parser, TOKEN_ASSIGN)) {
        ast_node_free(alias_name);
        return NULL;
    }
    
    ASTNode *target_type = parse_identifier(parser);
    if (!target_type) {
        ast_node_free(alias_name);
        return NULL;
    }
    
    // Create a type alias node (using NODE_TYPE_ANNOTATION for now)
    ASTNode *type_alias = ast_node_new(NODE_TYPE_ANNOTATION, "type_alias");
    ast_node_add_child(type_alias, alias_name);
    ast_node_add_child(type_alias, target_type);
    
    return type_alias;
}

ASTNode* parse_associated_type_declaration(Parser *parser) {
    // Parse: type AssociatedTypeName
    if (!match_token(parser, TOKEN_IDENTIFIER) || 
        strcmp(parser->current_token.value, "type") != 0) {
        return NULL;
    }
    advance_token(parser); // consume 'type'
    
    ASTNode *type_name = parse_identifier(parser);
    if (!type_name) return NULL;
    
    // Optional type constraint: type Item: Display
    ASTNode *constraint = NULL;
    if (parser->current_token.type == TOKEN_COLON) {
        advance_token(parser); // consume ':'
        constraint = parse_identifier(parser);
    }
    
    ASTNode *assoc_type = ast_node_new(NODE_TYPE_ANNOTATION, "associated_type");
    ast_node_add_child(assoc_type, type_name);
    if (constraint) {
        ast_node_add_child(assoc_type, constraint);
    }
    
    return assoc_type;
}

ASTNode* parse_associated_type_binding(Parser *parser) {
    // Parse: type AssociatedTypeName = ConcreteType
    if (!match_token(parser, TOKEN_IDENTIFIER) || 
        strcmp(parser->current_token.value, "type") != 0) {
        return NULL;
    }
    advance_token(parser); // consume 'type'
    
    ASTNode *type_name = parse_identifier(parser);
    if (!type_name) return NULL;
    
    if (!match_token(parser, TOKEN_ASSIGN)) {
        ast_node_free(type_name);
        return NULL;
    }
    
    ASTNode *concrete_type = parse_identifier(parser);
    if (!concrete_type) {
        ast_node_free(type_name);
        return NULL;
    }
    
    ASTNode *binding = ast_node_new(NODE_TYPE_ANNOTATION, "type_binding");
    ast_node_add_child(binding, type_name);
    ast_node_add_child(binding, concrete_type);
    
    return binding;
}

ASTNode* parse_type_constraint(Parser *parser) {
    // Parse: T: ProtocolName + OtherProtocol
    ASTNode *type_param = parse_identifier(parser);
    if (!type_param) return NULL;
    
    if (!match_token(parser, TOKEN_COLON)) {
        ast_node_free(type_param);
        return NULL;
    }
    
    ASTNode *constraint = ast_node_new(NODE_TYPE_ANNOTATION, "type_constraint");
    ast_node_add_child(constraint, type_param);
    
    // Parse protocol bounds
    while (parser->current_token.type == TOKEN_IDENTIFIER) {
        ASTNode *protocol = parse_identifier(parser);
        if (protocol) {
            ast_node_add_child(constraint, protocol);
        }
        
        if (parser->current_token.type == TOKEN_PLUS) {
            advance_token(parser); // consume '+'
        } else {
            break;
        }
    }
    
    return constraint;
}

ASTNode* parse_protocol_with_associated_types(Parser *parser) {
    // Enhanced protocol parsing that handles associated types
    // protocol Iterator {
    //     type Item
    //     fn next():Option<Self::Item>
    // }
    
    bool is_public = false;
    if (parser->current_token.type == TOKEN_PUB) {
        is_public = true;
        advance_token(parser);
    }
    
    if (!match_token(parser, TOKEN_PROTOCOL)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) return NULL;
    
    // Generic parameters for protocol
    ASTNode *generic_params = NULL;
    if (parser->current_token.type == TOKEN_LESS_THAN) {
        advance_token(parser); // consume '<'
        
        generic_params = ast_node_new(NODE_GENERIC_PARAM, NULL);
        
        while (parser->current_token.type != TOKEN_GREATER_THAN && 
               parser->current_token.type != TOKEN_EOF) {
            ASTNode *param = parse_identifier(parser);
            if (param) {
                ast_node_add_child(generic_params, param);
            }
            
            if (parser->current_token.type == TOKEN_COMMA) {
                advance_token(parser);
            } else {
                break;
            }
        }
        
        match_token(parser, TOKEN_GREATER_THAN);
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(name);
        if (generic_params) ast_node_free(generic_params);
        return NULL;
    }
    
    ASTNode *protocol = ast_node_new(NODE_PROTOCOL, is_public ? "pub" : "");
    ast_node_add_child(protocol, name);
    if (generic_params) {
        ast_node_add_child(protocol, generic_params);
    }
    
    // Parse protocol body (functions and associated types)
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        // Check for associated type declarations
        if (parser->current_token.type == TOKEN_IDENTIFIER &&
            strcmp(parser->current_token.value, "type") == 0) {
            
            ASTNode *assoc_type = parse_associated_type_declaration(parser);
            if (assoc_type) {
                ast_node_add_child(protocol, assoc_type);
            }
        }
        // Check for function declarations
        else if (parser->current_token.type == TOKEN_FN) {
            advance_token(parser); // consume 'fn'
            
            ASTNode *func_name = parse_identifier(parser);
            if (func_name) {
                ASTNode *protocol_func = ast_node_new(NODE_PROTOCOL_FUNCTION, NULL);
                ast_node_add_child(protocol_func, func_name);
                
                // Parse function signature (simplified)
                if (parser->current_token.type == TOKEN_LPAREN) {
                    advance_token(parser); // consume '('
                    
                    // Parse parameters
                    while (parser->current_token.type != TOKEN_RPAREN && 
                           parser->current_token.type != TOKEN_EOF) {
                        ASTNode *param = parse_identifier(parser);
                        if (param) {
                            ast_node_add_child(protocol_func, param);
                        }
                        
                        if (parser->current_token.type == TOKEN_COLON) {
                            advance_token(parser);
                            ASTNode *param_type = parse_identifier(parser);
                            if (param_type) {
                                ast_node_add_child(protocol_func, param_type);
                            }
                        }
                        
                        if (parser->current_token.type == TOKEN_COMMA) {
                            advance_token(parser);
                        } else {
                            break;
                        }
                    }
                    
                    match_token(parser, TOKEN_RPAREN);
                }
                
                // Parse return type
                if (parser->current_token.type == TOKEN_COLON) {
                    advance_token(parser);
                    ASTNode *return_type = parse_identifier(parser);
                    if (return_type) {
                        ast_node_add_child(protocol_func, return_type);
                    }
                }
                
                ast_node_add_child(protocol, protocol_func);
            }
        }
        else {
            advance_token(parser); // skip unknown tokens
        }
        
        // Optional semicolon
        if (parser->current_token.type == TOKEN_SEMICOLON) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return protocol;
}

ASTNode* parse_extend_with_type_bindings(Parser *parser) {
    // Parse: extend MyStruct: Iterator {
    //     type Item = String
    //     fn next():Option<String> { ... }
    // }
    
    if (!match_token(parser, TOKEN_EXTEND)) {
        return NULL;
    }
    
    ASTNode *target_type = parse_identifier(parser);
    if (!target_type) return NULL;
    
    // Optional protocol conformance
    ASTNode *protocol = NULL;
    if (parser->current_token.type == TOKEN_COLON) {
        advance_token(parser);
        protocol = parse_identifier(parser);
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(target_type);
        if (protocol) ast_node_free(protocol);
        return NULL;
    }
    
    ASTNode *extend = ast_node_new(NODE_EXTEND, NULL);
    ast_node_add_child(extend, target_type);
    if (protocol) {
        ast_node_add_child(extend, protocol);
    }
    
    // Parse extend body (type bindings and function implementations)
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        // Check for associated type bindings
        if (parser->current_token.type == TOKEN_IDENTIFIER &&
            strcmp(parser->current_token.value, "type") == 0) {
            
            ASTNode *type_binding = parse_associated_type_binding(parser);
            if (type_binding) {
                ast_node_add_child(extend, type_binding);
            }
        }
        // Function implementations would be parsed here
        else {
            advance_token(parser); // skip for now
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return extend;
}

bool is_associated_type_declaration(ASTNode *node) {
    return node && 
           node->type == NODE_TYPE_ANNOTATION && 
           node->value && 
           strcmp(node->value, "associated_type") == 0;
}

char* get_associated_type_name(ASTNode *assoc_type_node) {
    if (!is_associated_type_declaration(assoc_type_node) || 
        assoc_type_node->child_count < 1) {
        return NULL;
    }
    
    ASTNode *name_node = assoc_type_node->children[0];
    return name_node->value ? zeno_strdup(name_node->value) : NULL;
}