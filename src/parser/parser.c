#include "parser/parser.h"
#include "common/common.h"

static ASTNode* ast_node_new(NodeType type, const char *value) {
    ASTNode *node = zeno_malloc(sizeof(ASTNode));
    node->type = type;
    node->value = value ? zeno_strdup(value) : NULL;
    node->children = NULL;
    node->child_count = 0;
    node->line = 0;
    node->column = 0;
    return node;
}

static void ast_node_add_child(ASTNode *parent, ASTNode *child) {
    parent->child_count++;
    parent->children = zeno_realloc(parent->children, 
                                    sizeof(ASTNode*) * parent->child_count);
    parent->children[parent->child_count - 1] = child;
}

static void advance_token(Parser *parser) {
    token_free(&parser->current_token);
    parser->current_token = lexer_next_token(parser->lexer);
}

static bool match_token(Parser *parser, TokenType type) {
    if (parser->current_token.type == type) {
        advance_token(parser);
        return true;
    }
    return false;
}

static ASTNode* parse_identifier(Parser *parser) {
    if (parser->current_token.type != TOKEN_IDENTIFIER) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new(NODE_IDENTIFIER, parser->current_token.value);
    node->line = parser->current_token.line;
    node->column = parser->current_token.column;
    advance_token(parser);
    return node;
}

static ASTNode* parse_number(Parser *parser) {
    if (parser->current_token.type != TOKEN_NUMBER) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new(NODE_NUMBER, parser->current_token.value);
    node->line = parser->current_token.line;
    node->column = parser->current_token.column;
    advance_token(parser);
    return node;
}

static ASTNode* parse_string(Parser *parser) {
    if (parser->current_token.type == TOKEN_STRING) {
        ASTNode *node = ast_node_new(NODE_STRING, parser->current_token.value);
        node->line = parser->current_token.line;
        node->column = parser->current_token.column;
        advance_token(parser);
        return node;
    } else if (parser->current_token.type == TOKEN_STRING_INTERPOLATED) {
        ASTNode *node = ast_node_new(NODE_STRING_INTERPOLATED, parser->current_token.value);
        node->line = parser->current_token.line;
        node->column = parser->current_token.column;
        advance_token(parser);
        return node;
    }
    return NULL;
}

static ASTNode* parse_char(Parser *parser) {
    if (parser->current_token.type != TOKEN_CHAR) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new(NODE_CHAR, parser->current_token.value);
    node->line = parser->current_token.line;
    node->column = parser->current_token.column;
    advance_token(parser);
    return node;
}

static ASTNode* parse_boolean(Parser *parser) {
    if (parser->current_token.type != TOKEN_TRUE && parser->current_token.type != TOKEN_FALSE) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new(NODE_BOOLEAN, parser->current_token.value);
    node->line = parser->current_token.line;
    node->column = parser->current_token.column;
    advance_token(parser);
    return node;
}

static ASTNode* parse_atom(Parser *parser) {
    if (parser->current_token.type != TOKEN_ATOM) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new(NODE_ATOM, parser->current_token.value);
    node->line = parser->current_token.line;
    node->column = parser->current_token.column;
    advance_token(parser);
    return node;
}

// Forward declarations for expression parsing
static ASTNode* parse_expression(Parser *parser);
static ASTNode* parse_equality(Parser *parser);
static ASTNode* parse_comparison(Parser *parser);
static ASTNode* parse_term(Parser *parser);
static ASTNode* parse_factor(Parser *parser);
static ASTNode* parse_unary(Parser *parser);
static ASTNode* parse_primary(Parser *parser);
static ASTNode* parse_if_statement(Parser *parser);
static ASTNode* parse_match_statement(Parser *parser);
static ASTNode* parse_for_statement(Parser *parser);
static ASTNode* parse_while_statement(Parser *parser);

// Parse type check expressions (is_string, is_int, etc.)
static ASTNode* parse_type_check(Parser *parser) {
    if (parser->current_token.type >= TOKEN_IS_STRING && 
        parser->current_token.type <= TOKEN_IS_NIL) {
        
        ASTNode *type_check = ast_node_new(NODE_TYPE_CHECK, parser->current_token.value);
        advance_token(parser);
        
        if (match_token(parser, TOKEN_LPAREN)) {
            ASTNode *arg = parse_expression(parser);
            if (arg) {
                ast_node_add_child(type_check, arg);
            }
            match_token(parser, TOKEN_RPAREN);
        }
        
        return type_check;
    }
    return NULL;
}

// Parse primary expressions (literals, identifiers, parentheses)
static ASTNode* parse_primary(Parser *parser) {
    ASTNode *node = NULL;
    
    // Check for type predicates first
    if (parser->current_token.type >= TOKEN_IS_STRING && 
        parser->current_token.type <= TOKEN_IS_NIL) {
        return parse_type_check(parser);
    }
    
    if (parser->current_token.type == TOKEN_NUMBER) {
        node = parse_number(parser);
    } else if (parser->current_token.type == TOKEN_STRING || 
               parser->current_token.type == TOKEN_STRING_INTERPOLATED) {
        node = parse_string(parser);
    } else if (parser->current_token.type == TOKEN_CHAR) {
        node = parse_char(parser);
    } else if (parser->current_token.type == TOKEN_ATOM) {
        node = parse_atom(parser);
    } else if (parser->current_token.type == TOKEN_TRUE || 
               parser->current_token.type == TOKEN_FALSE) {
        node = parse_boolean(parser);
    } else if (parser->current_token.type == TOKEN_IDENTIFIER) {
        node = parse_identifier(parser);
        
        // Handle function calls: identifier(args)
        if (parser->current_token.type == TOKEN_LPAREN) {
            advance_token(parser); // consume '('
            
            ASTNode *call_node = ast_node_new(NODE_CALL, NULL);
            ast_node_add_child(call_node, node);
            
            // Parse arguments
            while (parser->current_token.type != TOKEN_RPAREN && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *arg = parse_expression(parser);
                if (arg) {
                    ast_node_add_child(call_node, arg);
                }
                
                if (parser->current_token.type == TOKEN_COMMA) {
                    advance_token(parser);
                } else {
                    break;
                }
            }
            
            match_token(parser, TOKEN_RPAREN);
            node = call_node;
        }
        // Handle field access: obj.field
        else if (parser->current_token.type == TOKEN_DOT) {
            advance_token(parser); // consume '.'
            ASTNode *field = parse_identifier(parser);
            if (field) {
                ASTNode *access_node = ast_node_new(NODE_FIELD_ACCESS, NULL);
                ast_node_add_child(access_node, node);
                ast_node_add_child(access_node, field);
                node = access_node;
            }
        }
    } else if (parser->current_token.type == TOKEN_LPAREN) {
        advance_token(parser); // consume '('
        node = parse_expression(parser);
        match_token(parser, TOKEN_RPAREN);
    }
    
    // Handle ranges if we parsed a number: 0..5 or 0..=5
    if (node && node->type == NODE_NUMBER &&
        (parser->current_token.type == TOKEN_DOT_DOT || 
         parser->current_token.type == TOKEN_DOT_DOT_EQUAL)) {
        bool inclusive = parser->current_token.type == TOKEN_DOT_DOT_EQUAL;
        advance_token(parser);
        ASTNode *end = parse_number(parser);
        
        if (end) {
            ASTNode *range_node = ast_node_new(NODE_RANGE, inclusive ? "..=" : "..");
            ast_node_add_child(range_node, node);
            ast_node_add_child(range_node, end);
            node = range_node;
        }
    }
    
    return node;
}

// Parse unary expressions (!, -, +)
static ASTNode* parse_unary(Parser *parser) {
    if (parser->current_token.type == TOKEN_LOGICAL_NOT ||
        parser->current_token.type == TOKEN_MINUS ||
        parser->current_token.type == TOKEN_PLUS) {
        
        char *op = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *operand = parse_unary(parser);
        if (!operand) {
            free(op);
            return NULL;
        }
        
        ASTNode *unary_node = ast_node_new(NODE_UNARY_OP, op);
        ast_node_add_child(unary_node, operand);
        free(op);
        return unary_node;
    }
    
    return parse_primary(parser);
}

// Parse multiplication, division, modulo
static ASTNode* parse_factor(Parser *parser) {
    ASTNode *left = parse_unary(parser);
    if (!left) return NULL;
    
    while (parser->current_token.type == TOKEN_MULTIPLY ||
           parser->current_token.type == TOKEN_DIVIDE ||
           parser->current_token.type == TOKEN_MODULO) {
        
        char *op = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_unary(parser);
        if (!right) {
            ast_node_free(left);
            free(op);
            return NULL;
        }
        
        ASTNode *binary_node = ast_node_new(NODE_BINARY_OP, op);
        ast_node_add_child(binary_node, left);
        ast_node_add_child(binary_node, right);
        left = binary_node;
        free(op);
    }
    
    return left;
}

// Parse addition and subtraction
static ASTNode* parse_term(Parser *parser) {
    ASTNode *left = parse_factor(parser);
    if (!left) return NULL;
    
    while (parser->current_token.type == TOKEN_PLUS ||
           parser->current_token.type == TOKEN_MINUS) {
        
        char *op = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_factor(parser);
        if (!right) {
            ast_node_free(left);
            free(op);
            return NULL;
        }
        
        ASTNode *binary_node = ast_node_new(NODE_BINARY_OP, op);
        ast_node_add_child(binary_node, left);
        ast_node_add_child(binary_node, right);
        left = binary_node;
        free(op);
    }
    
    return left;
}

// Parse comparison operators
static ASTNode* parse_comparison(Parser *parser) {
    ASTNode *left = parse_term(parser);
    if (!left) return NULL;
    
    while (parser->current_token.type == TOKEN_LESS_THAN ||
           parser->current_token.type == TOKEN_GREATER_THAN ||
           parser->current_token.type == TOKEN_LESS_EQUAL ||
           parser->current_token.type == TOKEN_GREATER_EQUAL) {
        
        char *op = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_term(parser);
        if (!right) {
            ast_node_free(left);
            free(op);
            return NULL;
        }
        
        ASTNode *binary_node = ast_node_new(NODE_BINARY_OP, op);
        ast_node_add_child(binary_node, left);
        ast_node_add_child(binary_node, right);
        left = binary_node;
        free(op);
    }
    
    return left;
}

// Parse equality operators
static ASTNode* parse_equality(Parser *parser) {
    ASTNode *left = parse_comparison(parser);
    if (!left) return NULL;
    
    while (parser->current_token.type == TOKEN_EQUAL ||
           parser->current_token.type == TOKEN_NOT_EQUAL) {
        
        char *op = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *right = parse_comparison(parser);
        if (!right) {
            ast_node_free(left);
            free(op);
            return NULL;
        }
        
        ASTNode *binary_node = ast_node_new(NODE_BINARY_OP, op);
        ast_node_add_child(binary_node, left);
        ast_node_add_child(binary_node, right);
        left = binary_node;
        free(op);
    }
    
    return left;
}

// Parse logical AND/OR (including 'and'/'or' aliases)
static ASTNode* parse_logical(Parser *parser) {
    ASTNode *left = parse_equality(parser);
    if (!left) return NULL;
    
    while (parser->current_token.type == TOKEN_LOGICAL_AND ||
           parser->current_token.type == TOKEN_LOGICAL_OR ||
           parser->current_token.type == TOKEN_AND ||
           parser->current_token.type == TOKEN_OR) {
        
        char *op;
        if (parser->current_token.type == TOKEN_AND) {
            op = zeno_strdup("&&");
        } else if (parser->current_token.type == TOKEN_OR) {
            op = zeno_strdup("||");
        } else {
            op = zeno_strdup(parser->current_token.value);
        }
        
        advance_token(parser);
        
        ASTNode *right = parse_equality(parser);
        if (!right) {
            ast_node_free(left);
            free(op);
            return NULL;
        }
        
        ASTNode *binary_node = ast_node_new(NODE_BINARY_OP, op);
        ast_node_add_child(binary_node, left);
        ast_node_add_child(binary_node, right);
        left = binary_node;
        free(op);
    }
    
    return left;
}

// Main expression parser
static ASTNode* parse_expression(Parser *parser) {
    return parse_logical(parser);
}

static ASTNode* parse_variable_declaration(Parser *parser) {
    bool is_public = false;
    if (parser->current_token.type == TOKEN_PUB) {
        is_public = true;
        advance_token(parser);
    }
    
    if (parser->current_token.type != TOKEN_CONST && 
        parser->current_token.type != TOKEN_LET) {
        return NULL;
    }
    
    bool is_const = parser->current_token.type == TOKEN_CONST;
    advance_token(parser);
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Parse optional type annotation: : type
    ASTNode *type_annotation = NULL;
    if (parser->current_token.type == TOKEN_COLON) {
        advance_token(parser);
        type_annotation = parse_identifier(parser); // Simple types for now
    }
    
    if (!match_token(parser, TOKEN_ASSIGN)) {
        ast_node_free(name);
        if (type_annotation) ast_node_free(type_annotation);
        return NULL;
    }
    
    ASTNode *value = parse_expression(parser);
    if (!value) {
        ast_node_free(name);
        if (type_annotation) ast_node_free(type_annotation);
        return NULL;
    }
    
    match_token(parser, TOKEN_SEMICOLON);
    
    char *node_value = zeno_malloc(32);
    snprintf(node_value, 32, "%s%s", is_public ? "pub " : "", is_const ? "const" : "let");
    ASTNode *var_node = ast_node_new(NODE_VARIABLE, node_value);
    free(node_value);
    
    ast_node_add_child(var_node, name);
    if (type_annotation) {
        ast_node_add_child(var_node, type_annotation);
    }
    ast_node_add_child(var_node, value);
    
    return var_node;
}

static ASTNode* parse_parameter(Parser *parser) {
    ASTNode *param_name = parse_identifier(parser);
    if (!param_name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_COLON)) {
        ast_node_free(param_name);
        return NULL;
    }
    
    ASTNode *param_type = parse_identifier(parser);
    if (!param_type) {
        ast_node_free(param_name);
        return NULL;
    }
    
    ASTNode *param_node = ast_node_new(NODE_PARAMETER, NULL);
    ast_node_add_child(param_node, param_name);
    ast_node_add_child(param_node, param_type);
    
    return param_node;
}

static ASTNode* parse_function_declaration(Parser *parser) {
    bool is_public = false;
    if (parser->current_token.type == TOKEN_PUB) {
        is_public = true;
        advance_token(parser);
    }
    
    if (!match_token(parser, TOKEN_FN)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LPAREN)) {
        ast_node_free(name);
        return NULL;
    }
    
    ASTNode *func_node = ast_node_new(NODE_FUNCTION, is_public ? "pub" : "");
    ast_node_add_child(func_node, name);
    
    // Parse parameters
    while (parser->current_token.type != TOKEN_RPAREN && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *param = parse_parameter(parser);
        if (param) {
            ast_node_add_child(func_node, param);
        }
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else {
            break;
        }
    }
    
    if (!match_token(parser, TOKEN_RPAREN)) {
        ast_node_free(func_node);
        return NULL;
    }
    
    // Parse return type: -> type
    ASTNode *return_type = NULL;
    if (match_token(parser, TOKEN_ARROW)) {
        return_type = parse_identifier(parser);
        if (return_type) {
            ast_node_add_child(func_node, return_type);
        }
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(func_node);
        return NULL;
    }
    
    // Parse function body - properly parse statements
    ASTNode *body = ast_node_new(NODE_BLOCK, NULL);
    
    // Parse statements until we hit the closing brace
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *statement = NULL;
        
        if (parser->current_token.type == TOKEN_CONST || 
            parser->current_token.type == TOKEN_LET) {
            statement = parse_variable_declaration(parser);
        } else if (parser->current_token.type == TOKEN_IF) {
            statement = parse_if_statement(parser);
        } else if (parser->current_token.type == TOKEN_MATCH) {
            statement = parse_match_statement(parser);
        } else if (parser->current_token.type == TOKEN_FOR) {
            statement = parse_for_statement(parser);
        } else if (parser->current_token.type == TOKEN_WHILE) {
            statement = parse_while_statement(parser);
        } else if (parser->current_token.type == TOKEN_RETURN) {
            advance_token(parser); // skip 'return'
            ASTNode *return_value = NULL;
            if (parser->current_token.type != TOKEN_SEMICOLON) {
                return_value = parse_expression(parser);
            }
            statement = ast_node_new(NODE_RETURN, NULL);
            if (return_value) {
                ast_node_add_child(statement, return_value);
            }
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_BREAK) {
            advance_token(parser);
            statement = ast_node_new(NODE_BREAK, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_CONTINUE) {
            advance_token(parser);
            statement = ast_node_new(NODE_CONTINUE, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else {
            // Try to parse as expression statement
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                statement = ast_node_new(NODE_EXPRESSION, NULL);
                ast_node_add_child(statement, expr);
                match_token(parser, TOKEN_SEMICOLON);
            } else {
                // Skip unknown token
                advance_token(parser);
            }
        }
        
        if (statement) {
            ast_node_add_child(body, statement);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    ast_node_add_child(func_node, body);
    
    return func_node;
}

static ASTNode* parse_if_statement(Parser *parser) {
    if (!match_token(parser, TOKEN_IF)) {
        return NULL;
    }
    
    ASTNode *condition = parse_expression(parser);
    if (!condition) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(condition);
        return NULL;
    }
    
    // Parse then block - properly parse statements
    ASTNode *then_block = ast_node_new(NODE_BLOCK, NULL);
    
    // Parse statements until we hit the closing brace
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *statement = NULL;
        
        if (parser->current_token.type == TOKEN_CONST || 
            parser->current_token.type == TOKEN_LET) {
            statement = parse_variable_declaration(parser);
        } else if (parser->current_token.type == TOKEN_IF) {
            statement = parse_if_statement(parser);
        } else if (parser->current_token.type == TOKEN_MATCH) {
            statement = parse_match_statement(parser);
        } else if (parser->current_token.type == TOKEN_FOR) {
            statement = parse_for_statement(parser);
        } else if (parser->current_token.type == TOKEN_WHILE) {
            statement = parse_while_statement(parser);
        } else if (parser->current_token.type == TOKEN_RETURN) {
            advance_token(parser); // skip 'return'
            ASTNode *return_value = NULL;
            if (parser->current_token.type != TOKEN_SEMICOLON) {
                return_value = parse_expression(parser);
            }
            statement = ast_node_new(NODE_RETURN, NULL);
            if (return_value) {
                ast_node_add_child(statement, return_value);
            }
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_BREAK) {
            advance_token(parser);
            statement = ast_node_new(NODE_BREAK, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_CONTINUE) {
            advance_token(parser);
            statement = ast_node_new(NODE_CONTINUE, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else {
            // Try to parse as expression statement
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                statement = ast_node_new(NODE_EXPRESSION, NULL);
                ast_node_add_child(statement, expr);
                match_token(parser, TOKEN_SEMICOLON);
            } else {
                // Skip unknown token
                advance_token(parser);
            }
        }
        
        if (statement) {
            ast_node_add_child(then_block, statement);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    ASTNode *if_node = ast_node_new(NODE_IF, NULL);
    ast_node_add_child(if_node, condition);
    ast_node_add_child(if_node, then_block);
    
    // Parse optional else block
    if (parser->current_token.type == TOKEN_ELSE) {
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_IF) {
            // else if
            ASTNode *else_if = parse_if_statement(parser);
            if (else_if) {
                ast_node_add_child(if_node, else_if);
            }
        } else if (match_token(parser, TOKEN_LBRACE)) {
            // else block - properly parse statements
            ASTNode *else_block = ast_node_new(NODE_BLOCK, NULL);
            
            // Parse statements until we hit the closing brace
            while (parser->current_token.type != TOKEN_RBRACE && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *statement = NULL;
                
                if (parser->current_token.type == TOKEN_CONST || 
                    parser->current_token.type == TOKEN_LET) {
                    statement = parse_variable_declaration(parser);
                } else if (parser->current_token.type == TOKEN_IF) {
                    statement = parse_if_statement(parser);
                } else if (parser->current_token.type == TOKEN_MATCH) {
                    statement = parse_match_statement(parser);
                } else if (parser->current_token.type == TOKEN_FOR) {
                    statement = parse_for_statement(parser);
                } else if (parser->current_token.type == TOKEN_WHILE) {
                    statement = parse_while_statement(parser);
                } else if (parser->current_token.type == TOKEN_RETURN) {
                    advance_token(parser); // skip 'return'
                    ASTNode *return_value = NULL;
                    if (parser->current_token.type != TOKEN_SEMICOLON) {
                        return_value = parse_expression(parser);
                    }
                    statement = ast_node_new(NODE_RETURN, NULL);
                    if (return_value) {
                        ast_node_add_child(statement, return_value);
                    }
                    match_token(parser, TOKEN_SEMICOLON);
                } else if (parser->current_token.type == TOKEN_BREAK) {
                    advance_token(parser);
                    statement = ast_node_new(NODE_BREAK, NULL);
                    match_token(parser, TOKEN_SEMICOLON);
                } else if (parser->current_token.type == TOKEN_CONTINUE) {
                    advance_token(parser);
                    statement = ast_node_new(NODE_CONTINUE, NULL);
                    match_token(parser, TOKEN_SEMICOLON);
                } else {
                    // Try to parse as expression statement
                    ASTNode *expr = parse_expression(parser);
                    if (expr) {
                        statement = ast_node_new(NODE_EXPRESSION, NULL);
                        ast_node_add_child(statement, expr);
                        match_token(parser, TOKEN_SEMICOLON);
                    } else {
                        // Skip unknown token
                        advance_token(parser);
                    }
                }
                
                if (statement) {
                    ast_node_add_child(else_block, statement);
                }
            }
            match_token(parser, TOKEN_RBRACE);
            ast_node_add_child(if_node, else_block);
        }
    }
    
    return if_node;
}

static ASTNode* parse_pattern(Parser *parser) {
    ASTNode *pattern = NULL;
    
    if (parser->current_token.type == TOKEN_NUMBER ||
        parser->current_token.type == TOKEN_STRING ||
        parser->current_token.type == TOKEN_CHAR ||
        parser->current_token.type == TOKEN_ATOM ||
        parser->current_token.type == TOKEN_TRUE ||
        parser->current_token.type == TOKEN_FALSE) {
        // Literal pattern
        pattern = ast_node_new(NODE_PATTERN, "literal");
        ASTNode *literal = parse_expression(parser);
        if (literal) {
            ast_node_add_child(pattern, literal);
        }
    } else if (parser->current_token.type == TOKEN_IDENTIFIER) {
        // Variable binding or enum variant
        const char *name = parser->current_token.value;
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_LPAREN) {
            // Enum with data: Color::RGB(r, g, b)
            pattern = ast_node_new(NODE_PATTERN, "enum_destructure");
            ASTNode *enum_name = ast_node_new(NODE_IDENTIFIER, name);
            ast_node_add_child(pattern, enum_name);
            
            advance_token(parser); // consume '('
            
            while (parser->current_token.type != TOKEN_RPAREN &&
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *sub_pattern = parse_pattern(parser);
                if (sub_pattern) {
                    ast_node_add_child(pattern, sub_pattern);
                }
                
                if (parser->current_token.type == TOKEN_COMMA) {
                    advance_token(parser);
                } else {
                    break;
                }
            }
            
            match_token(parser, TOKEN_RPAREN);
        } else {
            // Simple variable binding or enum variant
            pattern = ast_node_new(NODE_PATTERN, "variable");
            ASTNode *var_name = ast_node_new(NODE_IDENTIFIER, name);
            ast_node_add_child(pattern, var_name);
        }
    } else if (parser->current_token.type == TOKEN_IDENTIFIER &&
               strcmp(parser->current_token.value, "_") == 0) {
        // Wildcard pattern
        pattern = ast_node_new(NODE_PATTERN, "wildcard");
        advance_token(parser);
    }
    
    return pattern;
}

static ASTNode* parse_match_arm(Parser *parser) {
    ASTNode *pattern = parse_pattern(parser);
    if (!pattern) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_ARROW)) {
        ast_node_free(pattern);
        return NULL;
    }
    
    ASTNode *expression = parse_expression(parser);
    if (!expression) {
        ast_node_free(pattern);
        return NULL;
    }
    
    ASTNode *arm = ast_node_new(NODE_MATCH_ARM, NULL);
    ast_node_add_child(arm, pattern);
    ast_node_add_child(arm, expression);
    
    return arm;
}

static ASTNode* parse_match_statement(Parser *parser) {
    if (!match_token(parser, TOKEN_MATCH)) {
        return NULL;
    }
    
    ASTNode *expr = parse_expression(parser);
    if (!expr) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(expr);
        return NULL;
    }
    
    ASTNode *match_node = ast_node_new(NODE_MATCH, NULL);
    ast_node_add_child(match_node, expr);
    
    // Parse match arms
    while (parser->current_token.type != TOKEN_RBRACE &&
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *arm = parse_match_arm(parser);
        if (arm) {
            ast_node_add_child(match_node, arm);
        }
        
        // Optional comma between arms
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    return match_node;
}

static ASTNode* parse_for_statement(Parser *parser) {
    if (!match_token(parser, TOKEN_FOR)) {
        return NULL;
    }
    
    ASTNode *var = parse_identifier(parser);
    if (!var) {
        return NULL;
    }
    
    // Expect 'in'
    if (parser->current_token.type != TOKEN_IDENTIFIER || 
        strcmp(parser->current_token.value, "in") != 0) {
        ast_node_free(var);
        return NULL;
    }
    advance_token(parser);
    
    ASTNode *iterable = parse_expression(parser);
    if (!iterable) {
        ast_node_free(var);
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(var);
        ast_node_free(iterable);
        return NULL;
    }
    
    // Parse loop body - properly parse statements
    ASTNode *body = ast_node_new(NODE_BLOCK, NULL);
    
    // Parse statements until we hit the closing brace
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *statement = NULL;
        
        if (parser->current_token.type == TOKEN_CONST || 
            parser->current_token.type == TOKEN_LET) {
            statement = parse_variable_declaration(parser);
        } else if (parser->current_token.type == TOKEN_IF) {
            statement = parse_if_statement(parser);
        } else if (parser->current_token.type == TOKEN_MATCH) {
            statement = parse_match_statement(parser);
        } else if (parser->current_token.type == TOKEN_FOR) {
            statement = parse_for_statement(parser);
        } else if (parser->current_token.type == TOKEN_WHILE) {
            statement = parse_while_statement(parser);
        } else if (parser->current_token.type == TOKEN_RETURN) {
            advance_token(parser); // skip 'return'
            ASTNode *return_value = NULL;
            if (parser->current_token.type != TOKEN_SEMICOLON) {
                return_value = parse_expression(parser);
            }
            statement = ast_node_new(NODE_RETURN, NULL);
            if (return_value) {
                ast_node_add_child(statement, return_value);
            }
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_BREAK) {
            advance_token(parser);
            statement = ast_node_new(NODE_BREAK, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_CONTINUE) {
            advance_token(parser);
            statement = ast_node_new(NODE_CONTINUE, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else {
            // Try to parse as expression statement
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                statement = ast_node_new(NODE_EXPRESSION, NULL);
                ast_node_add_child(statement, expr);
                match_token(parser, TOKEN_SEMICOLON);
            } else {
                // Skip unknown token
                advance_token(parser);
            }
        }
        
        if (statement) {
            ast_node_add_child(body, statement);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    ASTNode *for_node = ast_node_new(NODE_FOR, NULL);
    ast_node_add_child(for_node, var);
    ast_node_add_child(for_node, iterable);
    ast_node_add_child(for_node, body);
    
    return for_node;
}

static ASTNode* parse_while_statement(Parser *parser) {
    if (!match_token(parser, TOKEN_WHILE)) {
        return NULL;
    }
    
    ASTNode *condition = parse_expression(parser);
    if (!condition) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(condition);
        return NULL;
    }
    
    // Parse loop body - properly parse statements
    ASTNode *body = ast_node_new(NODE_BLOCK, NULL);
    
    // Parse statements until we hit the closing brace
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *statement = NULL;
        
        if (parser->current_token.type == TOKEN_CONST || 
            parser->current_token.type == TOKEN_LET) {
            statement = parse_variable_declaration(parser);
        } else if (parser->current_token.type == TOKEN_IF) {
            statement = parse_if_statement(parser);
        } else if (parser->current_token.type == TOKEN_MATCH) {
            statement = parse_match_statement(parser);
        } else if (parser->current_token.type == TOKEN_FOR) {
            statement = parse_for_statement(parser);
        } else if (parser->current_token.type == TOKEN_WHILE) {
            statement = parse_while_statement(parser);
        } else if (parser->current_token.type == TOKEN_RETURN) {
            advance_token(parser); // skip 'return'
            ASTNode *return_value = NULL;
            if (parser->current_token.type != TOKEN_SEMICOLON) {
                return_value = parse_expression(parser);
            }
            statement = ast_node_new(NODE_RETURN, NULL);
            if (return_value) {
                ast_node_add_child(statement, return_value);
            }
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_BREAK) {
            advance_token(parser);
            statement = ast_node_new(NODE_BREAK, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else if (parser->current_token.type == TOKEN_CONTINUE) {
            advance_token(parser);
            statement = ast_node_new(NODE_CONTINUE, NULL);
            match_token(parser, TOKEN_SEMICOLON);
        } else {
            // Try to parse as expression statement
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                statement = ast_node_new(NODE_EXPRESSION, NULL);
                ast_node_add_child(statement, expr);
                match_token(parser, TOKEN_SEMICOLON);
            } else {
                // Skip unknown token
                advance_token(parser);
            }
        }
        
        if (statement) {
            ast_node_add_child(body, statement);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    ASTNode *while_node = ast_node_new(NODE_WHILE, NULL);
    ast_node_add_child(while_node, condition);
    ast_node_add_child(while_node, body);
    
    return while_node;
}

// Module declarations removed - files themselves are modules

static ASTNode* parse_struct_instantiation(Parser *parser) {
    ASTNode *struct_name = parse_identifier(parser);
    if (!struct_name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(struct_name);
        return NULL;
    }
    
    ASTNode *init_node = ast_node_new(NODE_STRUCT_INIT, NULL);
    ast_node_add_child(init_node, struct_name);
    
    // Parse field initializations: field: value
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
        
        ASTNode *field_init = ast_node_new(NODE_FIELD, NULL);
        ast_node_add_child(field_init, field_name);
        ast_node_add_child(field_init, field_value);
        
        ast_node_add_child(init_node, field_init);
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else {
            break;
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    return init_node;
}

static ASTNode* parse_array_literal(Parser *parser) {
    if (!match_token(parser, TOKEN_LBRACKET)) {
        return NULL;
    }
    
    ASTNode *array_node = ast_node_new(NODE_ARRAY, NULL);
    
    // Parse array elements
    while (parser->current_token.type != TOKEN_RBRACKET && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *element = parse_expression(parser);
        if (element) {
            ast_node_add_child(array_node, element);
        }
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else {
            break;
        }
    }
    
    match_token(parser, TOKEN_RBRACKET);
    
    return array_node;
}

static ASTNode* parse_import(Parser *parser) {
    if (!match_token(parser, TOKEN_IMPORT)) {
        return NULL;
    }
    
    ASTNode *import_node = ast_node_new(NODE_IMPORT, "private"); // Default to private
    
    // Handle different import styles:
    // import { name1, name2 } from "module";
    // import * as name from "module";
    // import name from "module";
    
    if (parser->current_token.type == TOKEN_LBRACE) {
        // Named imports: { name1, name2 }
        advance_token(parser);
        
        while (parser->current_token.type != TOKEN_RBRACE && 
               parser->current_token.type != TOKEN_EOF) {
            ASTNode *name = parse_identifier(parser);
            if (name) {
                ast_node_add_child(import_node, name);
            }
            
            if (parser->current_token.type == TOKEN_COMMA) {
                advance_token(parser);
            } else {
                break;
            }
        }
        
        match_token(parser, TOKEN_RBRACE);
    } else if (parser->current_token.type == TOKEN_MULTIPLY) {
        // Namespace import: * as name
        advance_token(parser); // skip *
        
        // Expect 'as'
        if (parser->current_token.type == TOKEN_IDENTIFIER && 
            strcmp(parser->current_token.value, "as") == 0) {
            advance_token(parser);
            ASTNode *alias = parse_identifier(parser);
            if (alias) {
                ast_node_add_child(import_node, alias);
            }
        }
    } else if (parser->current_token.type == TOKEN_IDENTIFIER) {
        // Default import
        ASTNode *name = parse_identifier(parser);
        if (name) {
            ast_node_add_child(import_node, name);
        }
    }
    
    // Expect 'from'
    if (parser->current_token.type == TOKEN_FROM) {
        advance_token(parser);
        
        // Parse module string
        if (parser->current_token.type == TOKEN_STRING) {
            ASTNode *module = parse_string(parser);
            if (module) {
                ast_node_add_child(import_node, module);
            }
        }
    }
    
    match_token(parser, TOKEN_SEMICOLON);
    
    return import_node;
}

static ASTNode* parse_struct_declaration(Parser *parser) {
    bool is_public = false;
    if (parser->current_token.type == TOKEN_PUB) {
        is_public = true;
        advance_token(parser);
    }
    
    if (!match_token(parser, TOKEN_STRUCT)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Handle trait conformance: struct Name : Trait
    ASTNode *trait_conformance = NULL;
    if (match_token(parser, TOKEN_COLON)) {
        trait_conformance = parse_identifier(parser);
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(name);
        if (trait_conformance) ast_node_free(trait_conformance);
        return NULL;
    }
    
    ASTNode *struct_node = ast_node_new(NODE_STRUCT, is_public ? "pub" : "");
    ast_node_add_child(struct_node, name);
    if (trait_conformance) {
        ast_node_add_child(struct_node, trait_conformance);
    }
    
    // Parse fields
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        bool field_is_public = false;
        if (parser->current_token.type == TOKEN_PUB) {
            field_is_public = true;
            advance_token(parser);
        }
        
        ASTNode *field_name = parse_identifier(parser);
        if (!field_name) break;
        
        ASTNode *field_type = NULL;
        if (match_token(parser, TOKEN_COLON)) {
            field_type = parse_identifier(parser); // Simple type for now
        }
        
        ASTNode *field_node = ast_node_new(NODE_FIELD, field_is_public ? "pub" : "");
        ast_node_add_child(field_node, field_name);
        if (field_type) {
            ast_node_add_child(field_node, field_type);
        }
        
        ast_node_add_child(struct_node, field_node);
        
        // Optional comma
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    return struct_node;
}

static ASTNode* parse_extend_declaration(Parser *parser) {
    if (!match_token(parser, TOKEN_EXTEND)) {
        return NULL;
    }
    
    ASTNode *type_name = parse_identifier(parser);
    if (!type_name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(type_name);
        return NULL;
    }
    
    ASTNode *extend_node = ast_node_new(NODE_EXTEND, NULL);
    ast_node_add_child(extend_node, type_name);
    
    // Parse methods (simplified for now)
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        if (parser->current_token.type == TOKEN_FN || 
            parser->current_token.type == TOKEN_PUB) {
            ASTNode *method = parse_function_declaration(parser);
            if (method) {
                ast_node_add_child(extend_node, method);
            }
        } else {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    return extend_node;
}

static ASTNode* parse_enum_declaration(Parser *parser) {
    bool is_public = false;
    if (parser->current_token.type == TOKEN_PUB) {
        is_public = true;
        advance_token(parser);
    }
    
    if (!match_token(parser, TOKEN_ENUM)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(name);
        return NULL;
    }
    
    ASTNode *enum_node = ast_node_new(NODE_ENUM, is_public ? "pub" : "");
    ast_node_add_child(enum_node, name);
    
    // Parse enum variants
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *variant_name = parse_identifier(parser);
        if (!variant_name) break;
        
        ASTNode *variant_node = ast_node_new(NODE_IDENTIFIER, NULL);
        ast_node_add_child(variant_node, variant_name);
        
        // TODO: Handle associated data like RGB(int, int, int)
        
        ast_node_add_child(enum_node, variant_node);
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    return enum_node;
}

static ASTNode* parse_trait_declaration(Parser *parser) {
    bool is_public = false;
    if (parser->current_token.type == TOKEN_PUB) {
        is_public = true;
        advance_token(parser);
    }
    
    if (!match_token(parser, TOKEN_TRAIT)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(name);
        return NULL;
    }
    
    ASTNode *trait_node = ast_node_new(NODE_TRAIT, is_public ? "pub" : "");
    ast_node_add_child(trait_node, name);
    
    // Parse trait methods (simplified - just signatures for now)
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        if (parser->current_token.type == TOKEN_FN) {
            ASTNode *method = parse_function_declaration(parser);
            if (method) {
                ast_node_add_child(trait_node, method);
            }
        } else {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    return trait_node;
}

Parser* parser_new(Lexer *lexer) {
    Parser *parser = zeno_malloc(sizeof(Parser));
    parser->lexer = lexer;
    parser->current_token = lexer_next_token(lexer);
    return parser;
}

void parser_free(Parser *parser) {
    if (parser) {
        token_free(&parser->current_token);
        free(parser);
    }
}

ASTNode* parser_parse(Parser *parser) {
    ASTNode *program = ast_node_new(NODE_PROGRAM, NULL);
    
    while (parser->current_token.type != TOKEN_EOF) {
        ASTNode *statement = NULL;
        
        if (parser->current_token.type == TOKEN_PUB) {
            // Handle pub declarations
            statement = parse_struct_declaration(parser);
            if (!statement) {
                statement = parse_enum_declaration(parser);
            }
            if (!statement) {
                statement = parse_trait_declaration(parser);
            }
            if (!statement) {
                statement = parse_variable_declaration(parser);
            }
            if (!statement) {
                statement = parse_function_declaration(parser);
            }
            if (!statement) {
                advance_token(parser);
                continue;
            }
        } else if (parser->current_token.type == TOKEN_CONST || 
                   parser->current_token.type == TOKEN_LET) {
            statement = parse_variable_declaration(parser);
        } else if (parser->current_token.type == TOKEN_FN) {
            statement = parse_function_declaration(parser);
        } else if (parser->current_token.type == TOKEN_IMPORT) {
            statement = parse_import(parser);
        } else if (parser->current_token.type == TOKEN_PUB) {
            // Handle pub declarations (functions, structs, imports, etc.)
            advance_token(parser); // consume 'pub'
            
            if (parser->current_token.type == TOKEN_IMPORT) {
                statement = parse_import(parser);
                if (statement) {
                    // Mark import as public (re-export)
                    statement->value = zeno_strdup("pub");
                }
            } else if (parser->current_token.type == TOKEN_FN) {
                statement = parse_function_declaration(parser);
                if (statement) {
                    statement->value = zeno_strdup("pub");
                }
            } else if (parser->current_token.type == TOKEN_STRUCT) {
                statement = parse_struct_declaration(parser);
            } else if (parser->current_token.type == TOKEN_ENUM) {
                statement = parse_enum_declaration(parser);
            } else if (parser->current_token.type == TOKEN_TRAIT) {
                statement = parse_trait_declaration(parser);
            } else if (parser->current_token.type == TOKEN_CONST || 
                       parser->current_token.type == TOKEN_LET) {
                statement = parse_variable_declaration(parser);
                if (statement) {
                    statement->value = zeno_strdup("pub");
                }
            }
        } else if (parser->current_token.type == TOKEN_STRUCT) {
            statement = parse_struct_declaration(parser);
        } else if (parser->current_token.type == TOKEN_ENUM) {
            statement = parse_enum_declaration(parser);
        } else if (parser->current_token.type == TOKEN_TRAIT) {
            statement = parse_trait_declaration(parser);
        } else if (parser->current_token.type == TOKEN_EXTEND) {
            statement = parse_extend_declaration(parser);
        // Removed: modules are now file-based, not declaration-based
        } else if (parser->current_token.type == TOKEN_IF) {
            statement = parse_if_statement(parser);
        } else if (parser->current_token.type == TOKEN_MATCH) {
            statement = parse_match_statement(parser);
        } else if (parser->current_token.type == TOKEN_FOR) {
            statement = parse_for_statement(parser);
        } else if (parser->current_token.type == TOKEN_WHILE) {
            statement = parse_while_statement(parser);
        } else if (parser->current_token.type == TOKEN_RETURN) {
            advance_token(parser); // skip 'return'
            ASTNode *return_value = NULL;
            if (parser->current_token.type != TOKEN_SEMICOLON) {
                return_value = parse_expression(parser);
            }
            match_token(parser, TOKEN_SEMICOLON);
            
            statement = ast_node_new(NODE_RETURN, NULL);
            if (return_value) {
                ast_node_add_child(statement, return_value);
            }
        } else if (parser->current_token.type == TOKEN_BREAK) {
            advance_token(parser);
            match_token(parser, TOKEN_SEMICOLON);
            statement = ast_node_new(NODE_BREAK, NULL);
        } else if (parser->current_token.type == TOKEN_CONTINUE) {
            advance_token(parser);
            match_token(parser, TOKEN_SEMICOLON);
            statement = ast_node_new(NODE_CONTINUE, NULL);
        } else {
            // Try to parse as expression statement
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                match_token(parser, TOKEN_SEMICOLON);
                statement = expr;
            } else {
                // Skip unknown tokens
                advance_token(parser);
                continue;
            }
        }
        
        if (statement) {
            ast_node_add_child(program, statement);
        }
    }
    
    return program;
}

void ast_node_free(ASTNode *node) {
    if (node) {
        if (node->value) {
            free(node->value);
        }
        for (int i = 0; i < node->child_count; i++) {
            ast_node_free(node->children[i]);
        }
        if (node->children) {
            free(node->children);
        }
        free(node);
    }
}