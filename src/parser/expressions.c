#include "parser/expressions.h"
#include "parser/core.h"
#include "ast/nodes.h"
#include "common/common.h"

// Forward declarations
static ASTNode* parse_logical(Parser *parser);
static ASTNode* parse_pipe(Parser *parser);
static ASTNode* parse_type_check(Parser *parser);

ASTNode* parse_expression(Parser *parser) {
    // Parse assignment expressions (lowest precedence)
    ASTNode *expr = parse_pipe(parser);
    
    // Check for assignment operator
    if (parser->current_token.type == TOKEN_ASSIGN) {
        advance_token(parser); // consume '='
        
        ASTNode *value = parse_expression(parser); // Right-associative
        if (!value) {
            return expr;
        }
        
        ASTNode *assignment = ast_node_new(NODE_BINARY_OP, "=");
        ast_node_add_child(assignment, expr);
        ast_node_add_child(assignment, value);
        
        return assignment;
    }
    
    return expr;
}

static ASTNode* parse_pipe(Parser *parser) {
    ASTNode *expr = parse_logical(parser);
    
    // Pipe operator is left-associative
    while (parser->current_token.type == TOKEN_PIPE_FORWARD) {
        advance_token(parser); // consume '|>'
        
        ASTNode *right = parse_logical(parser);
        if (!right) {
            return expr;
        }
        
        ASTNode *pipe_op = ast_node_new(NODE_PIPE, "|>");
        ast_node_add_child(pipe_op, expr);
        ast_node_add_child(pipe_op, right);
        
        expr = pipe_op;
    }
    
    return expr;
}

static ASTNode* parse_logical(Parser *parser) {
    ASTNode *expr = parse_equality(parser);
    
    while (parser->current_token.type == TOKEN_LOGICAL_AND ||
           parser->current_token.type == TOKEN_LOGICAL_OR ||
           parser->current_token.type == TOKEN_AND ||
           parser->current_token.type == TOKEN_OR) {
        
        char *operator = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_equality(parser);
        
        ASTNode *binary_op = ast_node_new(NODE_BINARY_OP, operator);
        ast_node_add_child(binary_op, expr);
        ast_node_add_child(binary_op, right);
        
        expr = binary_op;
        free(operator);
    }
    
    return expr;
}

ASTNode* parse_equality(Parser *parser) {
    ASTNode *expr = parse_comparison(parser);
    
    while (parser->current_token.type == TOKEN_EQUAL ||
           parser->current_token.type == TOKEN_NOT_EQUAL) {
        
        char *operator = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_comparison(parser);
        
        ASTNode *binary_op = ast_node_new(NODE_BINARY_OP, operator);
        ast_node_add_child(binary_op, expr);
        ast_node_add_child(binary_op, right);
        
        expr = binary_op;
        free(operator);
    }
    
    return expr;
}

ASTNode* parse_comparison(Parser *parser) {
    ASTNode *expr = parse_term(parser);
    
    while (parser->current_token.type == TOKEN_GREATER_THAN ||
           parser->current_token.type == TOKEN_GREATER_EQUAL ||
           parser->current_token.type == TOKEN_LESS_THAN ||
           parser->current_token.type == TOKEN_LESS_EQUAL) {
        
        char *operator = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_term(parser);
        
        ASTNode *binary_op = ast_node_new(NODE_BINARY_OP, operator);
        ast_node_add_child(binary_op, expr);
        ast_node_add_child(binary_op, right);
        
        expr = binary_op;
        free(operator);
    }
    
    return expr;
}

ASTNode* parse_term(Parser *parser) {
    ASTNode *expr = parse_factor(parser);
    
    while (parser->current_token.type == TOKEN_MINUS ||
           parser->current_token.type == TOKEN_PLUS) {
        
        char *operator = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_factor(parser);
        
        ASTNode *binary_op = ast_node_new(NODE_BINARY_OP, operator);
        ast_node_add_child(binary_op, expr);
        ast_node_add_child(binary_op, right);
        
        expr = binary_op;
        free(operator);
    }
    
    return expr;
}

ASTNode* parse_factor(Parser *parser) {
    ASTNode *expr = parse_unary(parser);
    
    while (parser->current_token.type == TOKEN_DIVIDE ||
           parser->current_token.type == TOKEN_MULTIPLY ||
           parser->current_token.type == TOKEN_MODULO) {
        
        char *operator = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_unary(parser);
        
        ASTNode *binary_op = ast_node_new(NODE_BINARY_OP, operator);
        ast_node_add_child(binary_op, expr);
        ast_node_add_child(binary_op, right);
        
        expr = binary_op;
        free(operator);
    }
    
    return expr;
}

ASTNode* parse_unary(Parser *parser) {
    if (parser->current_token.type == TOKEN_AWAIT) {
        advance_token(parser);
        
        ASTNode *expr = parse_unary(parser);
        
        ASTNode *await_op = ast_node_new(NODE_AWAIT, NULL);
        ast_node_add_child(await_op, expr);
        
        return await_op;
    }
    
    if (parser->current_token.type == TOKEN_MOVE) {
        advance_token(parser);
        
        ASTNode *expr = parse_unary(parser);
        
        ASTNode *move_op = ast_node_new(NODE_MOVE, NULL);
        ast_node_add_child(move_op, expr);
        
        return move_op;
    }
    
    if (parser->current_token.type == TOKEN_CONSUME) {
        advance_token(parser);
        
        ASTNode *expr = parse_unary(parser);
        
        ASTNode *consume_op = ast_node_new(NODE_CONSUME, NULL);
        ast_node_add_child(consume_op, expr);
        
        return consume_op;
    }
    
    if (parser->current_token.type == TOKEN_LOGICAL_NOT ||
        parser->current_token.type == TOKEN_MINUS) {
        
        char *operator = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *expr = parse_unary(parser);
        
        ASTNode *unary_op = ast_node_new(NODE_UNARY_OP, operator);
        ast_node_add_child(unary_op, expr);
        
        free(operator);
        return unary_op;
    }
    
    return parse_primary(parser);
}

ASTNode* parse_primary(Parser *parser) {
    // Handle type check expressions first
    if (parser->current_token.type >= TOKEN_IS_STRING && 
        parser->current_token.type <= TOKEN_IS_NIL) {
        return parse_type_check(parser);
    }
    
    // Handle literals
    ASTNode *node = parse_number(parser);
    if (node) return node;
    
    node = parse_string(parser);
    if (node) return node;
    
    node = parse_char(parser);
    if (node) return node;
    
    node = parse_boolean(parser);
    if (node) return node;
    
    node = parse_atom(parser);
    if (node) return node;
    
    // Handle identifiers and function calls
    node = parse_identifier(parser);
    if (node) {
        // Check for function call or field access
        if (parser->current_token.type == TOKEN_LPAREN) {
            // Function call
            ASTNode *call = ast_node_new(NODE_CALL, NULL);
            ast_node_add_child(call, node);
            
            advance_token(parser); // consume '('
            
            while (parser->current_token.type != TOKEN_RPAREN && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *arg = parse_expression(parser);
                if (arg) {
                    ast_node_add_child(call, arg);
                }
                
                if (parser->current_token.type == TOKEN_COMMA) {
                    advance_token(parser);
                } else {
                    break;
                }
            }
            
            match_token(parser, TOKEN_RPAREN);
            return call;
        }
        
        // Handle struct instantiation: Identifier { fields }
        if (parser->current_token.type == TOKEN_LBRACE) {
            ASTNode *struct_init = parse_struct_instantiation_from_name(parser, node);
            if (struct_init) {
                node = struct_init;
            }
        }
        
        // Handle field access and method calls
        while (parser->current_token.type == TOKEN_DOT || 
               parser->current_token.type == TOKEN_DOUBLE_COLON) {
            
            bool is_static = (parser->current_token.type == TOKEN_DOUBLE_COLON);
            advance_token(parser);
            
            ASTNode *field_name = parse_identifier(parser);
            if (!field_name) break;
            
            if (is_static) {
                // Static method call: Type::method -> Type_method
                ASTNode *static_call = ast_node_new(NODE_CALL, NULL);
                
                // Create function name: Type_method
                char *func_name = zeno_malloc(strlen(node->value) + strlen(field_name->value) + 2);
                sprintf(func_name, "%s_%s", node->value, field_name->value);
                
                ASTNode *func_node = ast_node_new(NODE_IDENTIFIER, func_name);
                ast_node_add_child(static_call, func_node);
                
                // Handle arguments if present
                if (parser->current_token.type == TOKEN_LPAREN) {
                    advance_token(parser); // consume '('
                    
                    while (parser->current_token.type != TOKEN_RPAREN && 
                           parser->current_token.type != TOKEN_EOF) {
                        ASTNode *arg = parse_expression(parser);
                        if (arg) {
                            ast_node_add_child(static_call, arg);
                        }
                        
                        if (parser->current_token.type == TOKEN_COMMA) {
                            advance_token(parser);
                        } else {
                            break;
                        }
                    }
                    
                    match_token(parser, TOKEN_RPAREN);
                }
                
                ast_node_free(field_name);
                free(func_name);
                node = static_call;
                
            } else {
                // Instance method call: obj.method
                ASTNode *field_access = ast_node_new(NODE_FIELD_ACCESS, NULL);
                ast_node_add_child(field_access, node);
                ast_node_add_child(field_access, field_name);
                
                node = field_access;
                
                // Handle method call: obj.method()
                if (parser->current_token.type == TOKEN_LPAREN) {
                    ASTNode *method_call = ast_node_new(NODE_CALL, NULL);
                    ast_node_add_child(method_call, node);
                    
                    advance_token(parser); // consume '('
                    
                    while (parser->current_token.type != TOKEN_RPAREN && 
                           parser->current_token.type != TOKEN_EOF) {
                        ASTNode *arg = parse_expression(parser);
                        if (arg) {
                            ast_node_add_child(method_call, arg);
                        }
                        
                        if (parser->current_token.type == TOKEN_COMMA) {
                            advance_token(parser);
                        } else {
                            break;
                        }
                    }
                    
                    match_token(parser, TOKEN_RPAREN);
                    node = method_call;
                }
            }
        }
        
        return node;
    }
    
    // Handle parenthesized expressions
    if (parser->current_token.type == TOKEN_LPAREN) {
        advance_token(parser);
        ASTNode *expr = parse_expression(parser);
        match_token(parser, TOKEN_RPAREN);
        return expr;
    }
    
    return NULL;
}

// Parse type check expressions (is_string, is_int, etc.)
static ASTNode* parse_type_check(Parser *parser) {
    if (parser->current_token.type >= TOKEN_IS_STRING && 
        parser->current_token.type <= TOKEN_IS_NIL) {
        
        ASTNode *type_check = ast_node_new(NODE_TYPE_CHECK, parser->current_token.value);
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_LPAREN) {
            advance_token(parser);
            
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                ast_node_add_child(type_check, expr);
            }
            
            match_token(parser, TOKEN_RPAREN);
        }
        
        return type_check;
    }
    
    return NULL;
}

ASTNode* parse_struct_instantiation_from_name(Parser *parser, ASTNode *struct_name) {
    if (parser->current_token.type != TOKEN_LBRACE) {
        return NULL;
    }
    
    advance_token(parser); // consume '{'
    
    ASTNode *struct_init = ast_node_new(NODE_STRUCT_INIT, NULL);
    ast_node_add_child(struct_init, struct_name);
    
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *field_name = parse_identifier(parser);
        if (!field_name) break;
        
        if (!match_token(parser, TOKEN_COLON)) {
            ast_node_free(field_name);
            break;
        }
        
        ASTNode *field_value = parse_expression(parser);
        if (!field_value) {
            ast_node_free(field_name);
            break;
        }
        
        ASTNode *field = ast_node_new(NODE_FIELD, NULL);
        ast_node_add_child(field, field_name);
        ast_node_add_child(field, field_value);
        ast_node_add_child(struct_init, field);
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else {
            break;
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return struct_init;
}