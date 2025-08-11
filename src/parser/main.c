#include "parser/parser.h"
#include "parser/core.h"
#include "parser/expressions.h"
#include "parser/statements.h"
#include "ast/nodes.h"
#include "common/common.h"

// Forward declarations for functions we'll implement
static ASTNode* parse_statement(Parser *parser);
static ASTNode* parse_declaration(Parser *parser);
static ASTNode* parse_struct_declaration(Parser *parser, bool is_public);
static ASTNode* parse_union_declaration(Parser *parser, bool is_public);
static ASTNode* parse_enum_declaration(Parser *parser, bool is_public);
static ASTNode* parse_type_alias(Parser *parser, bool is_public);
static ASTNode* parse_import_statement(Parser *parser, bool is_public);

ASTNode* parser_parse(Parser *parser) {
    ASTNode *program = ast_node_new(NODE_PROGRAM, NULL);
    
    while (parser->current_token.type != TOKEN_EOF) {
        ASTNode *statement = NULL;
        
        // Try parsing as declaration first
        statement = parse_declaration(parser);
        
        // If not a declaration, try as statement
        if (!statement) {
            statement = parse_statement(parser);
        }
        
        if (statement) {
            ast_node_add_child(program, statement);
        } else {
            // Skip unknown tokens to prevent infinite loops
            advance_token(parser);
        }
    }
    
    return program;
}

static ASTNode* parse_declaration(Parser *parser) {
    // Handle public declarations
    if (parser->current_token.type == TOKEN_PUB) {
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_ASYNC) {
            advance_token(parser);
            if (parser->current_token.type == TOKEN_FN) {
                ASTNode *func = parse_function_declaration(parser);
                if (func) {
                    func->type = NODE_ASYNC_FUNCTION;
                    func->value = "pub";
                }
                return func;
            }
        }
        
        if (parser->current_token.type == TOKEN_FN) {
            return parse_function_declaration(parser);
        }
        
        if (parser->current_token.type == TOKEN_STRUCT) {
            return parse_struct_declaration(parser, true);
        }
        
        if (parser->current_token.type == TOKEN_UNION) {
            return parse_union_declaration(parser, true);
        }
        
        if (parser->current_token.type == TOKEN_ENUM) {
            return parse_enum_declaration(parser, true);
        }
        
        if (parser->current_token.type == TOKEN_TYPE) {
            return parse_type_alias(parser, true);
        }
        
        if (parser->current_token.type == TOKEN_IMPORT) {
            return parse_import_statement(parser, true);
        }
    }
    
    // Handle owned declarations
    if (parser->current_token.type == TOKEN_OWNED) {
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_STRUCT) {
            ASTNode *struct_node = parse_struct_declaration(parser, false);
            if (struct_node && struct_node->value) {
                // Mark as owned by updating the struct value
                char *owned_value = zeno_malloc(strlen(struct_node->value) + 8);
                sprintf(owned_value, "owned_%s", struct_node->value);
                free(struct_node->value);
                struct_node->value = owned_value;
            }
            return struct_node;
        }
    }
    
    // Handle linear declarations
    if (parser->current_token.type == TOKEN_LINEAR) {
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_STRUCT) {
            ASTNode *struct_node = parse_struct_declaration(parser, false);
            if (struct_node && struct_node->value) {
                // Mark as linear by updating the struct value
                char *linear_value = zeno_malloc(strlen(struct_node->value) + 9);
                sprintf(linear_value, "linear_%s", struct_node->value);
                free(struct_node->value);
                struct_node->value = linear_value;
            }
            return struct_node;
        }
        
        if (parser->current_token.type == TOKEN_LET || parser->current_token.type == TOKEN_CONST) {
            // Handle linear variable declarations: linear let x = ...
            ASTNode *var_node = parse_statement(parser);
            if (var_node && var_node->type == NODE_VARIABLE) {
                // Mark variable as linear
                if (var_node->value) {
                    char *linear_value = zeno_malloc(strlen(var_node->value) + 9);
                    sprintf(linear_value, "linear_%s", var_node->value);
                    free(var_node->value);
                    var_node->value = linear_value;
                } else {
                    var_node->value = zeno_strdup("linear");
                }
            }
            return var_node;
        }
    }
    
    // Handle pattern macro definitions
    if (parser->current_token.type == TOKEN_MACRO_DEFINE) {
        return parse_pattern_macro_definition(parser);
    }
    
    // Handle async functions
    if (parser->current_token.type == TOKEN_ASYNC) {
        advance_token(parser);
        if (parser->current_token.type == TOKEN_FN) {
            ASTNode *func = parse_function_declaration(parser);
            if (func) {
                func->type = NODE_ASYNC_FUNCTION;
            }
            return func;
        }
    }
    
    // Handle non-public declarations
    if (parser->current_token.type == TOKEN_FN) {
        return parse_function_declaration(parser);
    }
    
    if (parser->current_token.type == TOKEN_STRUCT) {
        return parse_struct_declaration(parser, false);
    }
    
    if (parser->current_token.type == TOKEN_UNION) {
        return parse_union_declaration(parser, false);
    }
    
    if (parser->current_token.type == TOKEN_ENUM) {
        return parse_enum_declaration(parser, false);
    }
    
    if (parser->current_token.type == TOKEN_TYPE) {
        return parse_type_alias(parser, false);
    }
    
    if (parser->current_token.type == TOKEN_IMPORT) {
        return parse_import_statement(parser, false);
    }
    
    if (parser->current_token.type == TOKEN_CONST || 
        parser->current_token.type == TOKEN_LET) {
        // TODO: Handle variable declarations
        return NULL;
    }
    
    return NULL;
}

static ASTNode* parse_statement(Parser *parser) {
    // Handle variable declarations
    if (parser->current_token.type == TOKEN_CONST || 
        parser->current_token.type == TOKEN_LET) {
        
        bool is_const = parser->current_token.type == TOKEN_CONST;
        advance_token(parser); // consume 'let' or 'const'
        
        ASTNode *name = parse_identifier(parser);
        if (!name) return NULL;
        
        // Optional type annotation
        ASTNode *type_annotation = NULL;
        if (parser->current_token.type == TOKEN_COLON) {
            advance_token(parser); // consume ':'
            type_annotation = parse_identifier(parser);
        }
        
        // Assignment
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
        
        ASTNode *var_node = ast_node_new(NODE_VARIABLE, is_const ? "const" : "let");
        ast_node_add_child(var_node, name);
        ast_node_add_child(var_node, value);
        if (type_annotation) {
            ast_node_add_child(var_node, type_annotation);
        }
        
        match_token(parser, TOKEN_SEMICOLON);
        return var_node;
    }
    
    // Handle control flow
    if (parser->current_token.type == TOKEN_IF) {
        return parse_if_statement(parser);
    }
    
    if (parser->current_token.type == TOKEN_MATCH) {
        return parse_match_statement(parser);
    }
    
    if (parser->current_token.type == TOKEN_FOR) {
        return parse_for_statement(parser);
    }
    
    if (parser->current_token.type == TOKEN_WHILE) {
        return parse_while_statement(parser);
    }
    
    if (parser->current_token.type == TOKEN_RETURN) {
        // Simple return statement
        advance_token(parser);
        ASTNode *return_node = ast_node_new(NODE_RETURN, NULL);
        
        // Check if there's a return value
        if (parser->current_token.type != TOKEN_SEMICOLON &&
            parser->current_token.type != TOKEN_EOF) {
            ASTNode *expr = parse_expression(parser);
            if (expr) {
                ast_node_add_child(return_node, expr);
            }
        }
        
        match_token(parser, TOKEN_SEMICOLON);
        return return_node;
    }
    
    if (parser->current_token.type == TOKEN_BREAK) {
        advance_token(parser);
        match_token(parser, TOKEN_SEMICOLON);
        return ast_node_new(NODE_BREAK, NULL);
    }
    
    if (parser->current_token.type == TOKEN_CONTINUE) {
        advance_token(parser);
        match_token(parser, TOKEN_SEMICOLON);
        return ast_node_new(NODE_CONTINUE, NULL);
    }
    
    if (parser->current_token.type == TOKEN_DEFER) {
        advance_token(parser);
        ASTNode *defer_node = ast_node_new(NODE_DEFER, NULL);
        
        // Parse the deferred statement/expression
        if (parser->current_token.type == TOKEN_LBRACE) {
            // Defer block: defer { ... }
            ASTNode *block = parse_block(parser);
            if (block) {
                ast_node_add_child(defer_node, block);
            }
        } else {
            // Defer single statement: defer cleanup();
            ASTNode *stmt = parse_expression(parser);
            if (stmt) {
                ast_node_add_child(defer_node, stmt);
            }
            match_token(parser, TOKEN_SEMICOLON);
        }
        
        return defer_node;
    }
    
    if (parser->current_token.type == TOKEN_REGION) {
        advance_token(parser);
        ASTNode *region_node = ast_node_new(NODE_REGION, NULL);
        
        // Optional region name: region temp { ... }
        if (parser->current_token.type == TOKEN_IDENTIFIER) {
            ASTNode *name = parse_identifier(parser);
            if (name) {
                ast_node_add_child(region_node, name);
            }
        }
        
        // Parse region block: { ... }
        if (match_token(parser, TOKEN_LBRACE)) {
            ASTNode *block = ast_node_new(NODE_BLOCK, NULL);
            
            while (parser->current_token.type != TOKEN_RBRACE && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *stmt = parse_statement(parser);
                if (stmt) {
                    ast_node_add_child(block, stmt);
                } else {
                    advance_token(parser);
                }
            }
            
            match_token(parser, TOKEN_RBRACE);
            ast_node_add_child(region_node, block);
        }
        
        return region_node;
    }
    
    // Try parsing as expression statement
    ASTNode *expr = parse_expression(parser);
    if (expr) {
        match_token(parser, TOKEN_SEMICOLON);
        return expr;
    }
    
    return NULL;
}

ASTNode* parse_function_declaration(Parser *parser) {
    // For now, assume all functions are non-public by default
    bool is_public = false;
    if (!match_token(parser, TOKEN_FN)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Parse parameter list
    if (!match_token(parser, TOKEN_LPAREN)) {
        ast_node_free(name);
        return NULL;
    }
    
    ASTNode *function = ast_node_new(NODE_FUNCTION, is_public ? "pub" : "");
    ast_node_add_child(function, name);
    
    // Parse parameters
    while (parser->current_token.type != TOKEN_RPAREN && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *param_name = parse_identifier(parser);
        if (!param_name) break;
        
        // Check for parameter type (optional for now)
        ASTNode *param_type = NULL;
        if (parser->current_token.type == TOKEN_COLON) {
            advance_token(parser); // consume ':'
            param_type = parse_identifier(parser);
        }
        
        ASTNode *param = ast_node_new(NODE_PARAMETER, NULL);
        ast_node_add_child(param, param_name);
        if (param_type) {
            ast_node_add_child(param, param_type);
        }
        ast_node_add_child(function, param);
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        } else {
            break;
        }
    }
    
    if (!match_token(parser, TOKEN_RPAREN)) {
        ast_node_free(function);
        return NULL;
    }
    
    // Parse return type with new syntax: ():Type
    ASTNode *return_type = NULL;
    if (parser->current_token.type == TOKEN_COLON) {
        advance_token(parser); // consume ':'
        return_type = parse_identifier(parser);
        if (return_type) {
            ast_node_add_child(function, return_type);
        }
    }
    
    // Parse function body
    if (parser->current_token.type == TOKEN_LBRACE) {
        advance_token(parser); // consume '{'
        
        ASTNode *body = ast_node_new(NODE_BLOCK, NULL);
        
        // Parse statements in function body
        while (parser->current_token.type != TOKEN_RBRACE && 
               parser->current_token.type != TOKEN_EOF) {
            
            ASTNode *stmt = parse_statement(parser);
            if (stmt) {
                ast_node_add_child(body, stmt);
            } else {
                // Skip unknown tokens
                advance_token(parser);
            }
        }
        
        match_token(parser, TOKEN_RBRACE); // consume '}'
        ast_node_add_child(function, body);
    }
    
    return function;
}

ASTNode* parse_if_statement(Parser *parser) {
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
    
    ASTNode *then_block = ast_node_new(NODE_BLOCK, NULL);
    
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *stmt = parse_statement(parser);
        if (stmt) {
            ast_node_add_child(then_block, stmt);
        } else {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    ASTNode *if_node = ast_node_new(NODE_IF, NULL);
    ast_node_add_child(if_node, condition);
    ast_node_add_child(if_node, then_block);
    
    // Handle else clause
    if (parser->current_token.type == TOKEN_ELSE) {
        advance_token(parser);
        
        if (parser->current_token.type == TOKEN_IF) {
            // else if
            ASTNode *else_if = parse_if_statement(parser);
            if (else_if) {
                ast_node_add_child(if_node, else_if);
            }
        } else if (parser->current_token.type == TOKEN_LBRACE) {
            // else block
            advance_token(parser); // consume '{'
            
            ASTNode *else_block = ast_node_new(NODE_BLOCK, NULL);
            
            while (parser->current_token.type != TOKEN_RBRACE && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *stmt = parse_statement(parser);
                if (stmt) {
                    ast_node_add_child(else_block, stmt);
                } else {
                    advance_token(parser);
                }
            }
            
            match_token(parser, TOKEN_RBRACE);
            ast_node_add_child(if_node, else_block);
        }
    }
    
    return if_node;
}

ASTNode* parse_match_statement(Parser *parser) {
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
        
        // Parse pattern
        ASTNode *pattern = parse_pattern(parser);
        if (!pattern) break;
        
        if (!match_token(parser, TOKEN_ARROW)) { // =>
            ast_node_free(pattern);
            break;
        }
        
        // Parse arm body
        ASTNode *arm_body = NULL;
        if (parser->current_token.type == TOKEN_LBRACE) {
            // Block body
            advance_token(parser);
            arm_body = ast_node_new(NODE_BLOCK, NULL);
            
            while (parser->current_token.type != TOKEN_RBRACE && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *stmt = parse_statement(parser);
                if (stmt) {
                    ast_node_add_child(arm_body, stmt);
                } else {
                    advance_token(parser);
                }
            }
            
            match_token(parser, TOKEN_RBRACE);
        } else {
            // Expression body
            arm_body = parse_expression(parser);
        }
        
        if (arm_body) {
            ASTNode *arm = ast_node_new(NODE_MATCH_ARM, NULL);
            ast_node_add_child(arm, pattern);
            ast_node_add_child(arm, arm_body);
            ast_node_add_child(match_node, arm);
        }
        
        // Optional comma
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return match_node;
}

ASTNode* parse_while_statement(Parser *parser) {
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
    
    ASTNode *body = ast_node_new(NODE_BLOCK, NULL);
    
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *stmt = parse_statement(parser);
        if (stmt) {
            ast_node_add_child(body, stmt);
        } else {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    ASTNode *while_node = ast_node_new(NODE_WHILE, NULL);
    ast_node_add_child(while_node, condition);
    ast_node_add_child(while_node, body);
    
    return while_node;
}

ASTNode* parse_for_statement(Parser *parser) {
    if (!match_token(parser, TOKEN_FOR)) {
        return NULL;
    }
    
    ASTNode *iterator = parse_identifier(parser);
    if (!iterator) {
        return NULL;
    }
    
    // Expect 'in' keyword (for now, just check for identifier "in")
    if (parser->current_token.type == TOKEN_IDENTIFIER && 
        strcmp(parser->current_token.value, "in") == 0) {
        advance_token(parser);
    } else {
        ast_node_free(iterator);
        return NULL;
    }
    
    ASTNode *iterable = parse_expression(parser);
    if (!iterable) {
        ast_node_free(iterator);
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_LBRACE)) {
        ast_node_free(iterator);
        ast_node_free(iterable);
        return NULL;
    }
    
    ASTNode *body = ast_node_new(NODE_BLOCK, NULL);
    
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        ASTNode *stmt = parse_statement(parser);
        if (stmt) {
            ast_node_add_child(body, stmt);
        } else {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    
    ASTNode *for_node = ast_node_new(NODE_FOR, NULL);
    ast_node_add_child(for_node, iterator);
    ast_node_add_child(for_node, iterable);
    ast_node_add_child(for_node, body);
    
    return for_node;
}

static ASTNode* parse_struct_declaration(Parser *parser, bool is_public) {
    if (!match_token(parser, TOKEN_STRUCT)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Handle generic parameters: struct Name<T>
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
    
    ASTNode *struct_node = ast_node_new(NODE_STRUCT, is_public ? "pub" : "");
    ast_node_add_child(struct_node, name);
    if (generic_params) {
        ast_node_add_child(struct_node, generic_params);
    }
    
    // Parse struct fields
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *field_name = parse_identifier(parser);
        if (!field_name) break;
        
        if (!match_token(parser, TOKEN_COLON)) {
            ast_node_free(field_name);
            break;
        }
        
        ASTNode *field_type = parse_identifier(parser);
        if (!field_type) {
            ast_node_free(field_name);
            break;
        }
        
        ASTNode *field = ast_node_new(NODE_FIELD, NULL);
        ast_node_add_child(field, field_name);
        ast_node_add_child(field, field_type);
        ast_node_add_child(struct_node, field);
        
        // Optional comma
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return struct_node;
}

static ASTNode* parse_enum_declaration(Parser *parser, bool is_public) {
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
        
        // Handle associated data: Variant(Type1, Type2)
        if (parser->current_token.type == TOKEN_LPAREN) {
            advance_token(parser);
            
            while (parser->current_token.type != TOKEN_RPAREN && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *type_name = parse_identifier(parser);
                if (type_name) {
                    ast_node_add_child(variant_node, type_name);
                }
                
                if (parser->current_token.type == TOKEN_COMMA) {
                    advance_token(parser);
                } else {
                    break;
                }
            }
            
            match_token(parser, TOKEN_RPAREN);
        }
        
        ast_node_add_child(enum_node, variant_node);
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return enum_node;
}

static ASTNode* parse_type_alias(Parser *parser, bool is_public) {
    if (!match_token(parser, TOKEN_TYPE)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    if (!match_token(parser, TOKEN_ASSIGN)) {
        ast_node_free(name);
        return NULL;
    }
    
    // Parse the type definition (supports union types with |)
    ASTNode *type_definition = parse_identifier(parser);
    if (!type_definition) {
        ast_node_free(name);
        return NULL;
    }
    
    // Handle union types: Type1 | Type2 | Type3
    while (parser->current_token.type == TOKEN_PIPE) {
        advance_token(parser); // consume '|'
        
        ASTNode *next_type = parse_identifier(parser);
        if (!next_type) {
            ast_node_free(name);
            ast_node_free(type_definition);
            return NULL;
        }
        
        // Create a union type node
        ASTNode *union_type = ast_node_new(NODE_UNION, "union_type");
        ast_node_add_child(union_type, type_definition);
        ast_node_add_child(union_type, next_type);
        type_definition = union_type;
    }
    
    // Expect semicolon
    match_token(parser, TOKEN_SEMICOLON);
    
    ASTNode *type_alias = ast_node_new(NODE_TYPE_ALIAS, is_public ? "pub" : "");
    ast_node_add_child(type_alias, name);
    ast_node_add_child(type_alias, type_definition);
    
    return type_alias;
}

static ASTNode* parse_import_statement(Parser *parser, bool is_public) {
    if (!match_token(parser, TOKEN_IMPORT)) {
        return NULL;
    }
    
    ASTNode *import_node = ast_node_new(NODE_IMPORT, is_public ? "pub" : "");
    
    // Parse different import patterns:
    // import { name1, name2 } from "module"
    // import * as Name from "module"  
    // import defaultName from "module"
    
    if (parser->current_token.type == TOKEN_LBRACE) {
        // Named imports: import { a, b, c } from "module"
        advance_token(parser); // consume '{'
        
        while (parser->current_token.type != TOKEN_RBRACE && 
               parser->current_token.type != TOKEN_EOF) {
            
            ASTNode *imported_name = parse_identifier(parser);
            if (!imported_name) break;
            
            ast_node_add_child(import_node, imported_name);
            
            if (parser->current_token.type == TOKEN_COMMA) {
                advance_token(parser);
            }
        }
        
        match_token(parser, TOKEN_RBRACE);
        
        // Expect "from"
        if (parser->current_token.type == TOKEN_FROM) {
            advance_token(parser);
        }
    } else if (parser->current_token.type == TOKEN_MULTIPLY) {
        // Wildcard import: import * as Name from "module"
        advance_token(parser); // consume '*'
        
        // Expect "as"
        if (parser->current_token.type == TOKEN_IDENTIFIER && 
            strcmp(parser->current_token.value, "as") == 0) {
            advance_token(parser);
            
            ASTNode *namespace_name = parse_identifier(parser);
            if (namespace_name) {
                ast_node_add_child(import_node, namespace_name);
            }
        }
        
        // Expect "from"
        if (parser->current_token.type == TOKEN_FROM) {
            advance_token(parser);
        }
    } else {
        // Default import: import defaultName from "module"
        ASTNode *default_name = parse_identifier(parser);
        if (default_name) {
            ast_node_add_child(import_node, default_name);
        }
        
        // Expect "from"
        if (parser->current_token.type == TOKEN_FROM) {
            advance_token(parser);
        }
    }
    
    // Parse module path (string literal)
    if (parser->current_token.type == TOKEN_STRING) {
        ASTNode *module_path = ast_node_new(NODE_STRING, parser->current_token.value);
        ast_node_add_child(import_node, module_path);
        advance_token(parser);
    }
    
    // Optional semicolon
    match_token(parser, TOKEN_SEMICOLON);
    
    return import_node;
}

static ASTNode* parse_union_declaration(Parser *parser, bool is_public) {
    if (!match_token(parser, TOKEN_UNION)) {
        return NULL;
    }
    
    ASTNode *name = parse_identifier(parser);
    if (!name) {
        return NULL;
    }
    
    // Handle generic parameters: union Name<T>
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
    
    ASTNode *union_node = ast_node_new(NODE_UNION, is_public ? "pub" : "");
    ast_node_add_child(union_node, name);
    if (generic_params) {
        ast_node_add_child(union_node, generic_params);
    }
    
    // Parse union variants with optional associated data
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *variant_name = parse_identifier(parser);
        if (!variant_name) break;
        
        ASTNode *variant_node = ast_node_new(NODE_IDENTIFIER, NULL);
        ast_node_add_child(variant_node, variant_name);
        
        // Handle associated data: Variant(Type1, Type2)
        if (parser->current_token.type == TOKEN_LPAREN) {
            advance_token(parser);
            
            while (parser->current_token.type != TOKEN_RPAREN && 
                   parser->current_token.type != TOKEN_EOF) {
                ASTNode *type_name = parse_identifier(parser);
                if (type_name) {
                    ast_node_add_child(variant_node, type_name);
                }
                
                if (parser->current_token.type == TOKEN_COMMA) {
                    advance_token(parser);
                } else {
                    break;
                }
            }
            
            match_token(parser, TOKEN_RPAREN);
        }
        
        ast_node_add_child(union_node, variant_node);
        
        if (parser->current_token.type == TOKEN_COMMA) {
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE);
    return union_node;
}

ASTNode* parse_block(Parser *parser) {
    if (!match_token(parser, TOKEN_LBRACE)) {
        return NULL;
    }
    
    ASTNode *block = ast_node_new(NODE_BLOCK, NULL);
    
    // Parse statements in the block
    while (parser->current_token.type != TOKEN_RBRACE && 
           parser->current_token.type != TOKEN_EOF) {
        
        ASTNode *stmt = parse_statement(parser);
        if (stmt) {
            ast_node_add_child(block, stmt);
        } else {
            // Skip unknown tokens to prevent infinite loops
            advance_token(parser);
        }
    }
    
    match_token(parser, TOKEN_RBRACE); // consume '}'
    return block;
}

ASTNode* parse_pattern(Parser *parser) {
    // Pattern parsing for match expressions
    
    // Wildcard pattern: _
    if (parser->current_token.type == TOKEN_IDENTIFIER && 
        strcmp(parser->current_token.value, "_") == 0) {
        advance_token(parser);
        return ast_node_new(NODE_PATTERN, "wildcard");
    }
    
    // Variable pattern: identifier that binds the value
    if (parser->current_token.type == TOKEN_IDENTIFIER) {
        char *var_name = zeno_strdup(parser->current_token.value);
        advance_token(parser);
        
        ASTNode *pattern = ast_node_new(NODE_PATTERN, "variable");
        ASTNode *var_node = ast_node_new(NODE_IDENTIFIER, var_name);
        ast_node_add_child(pattern, var_node);
        free(var_name);
        return pattern;
    }
    
    // Literal patterns: numbers, strings, atoms
    if (parser->current_token.type == TOKEN_NUMBER ||
        parser->current_token.type == TOKEN_STRING ||
        parser->current_token.type == TOKEN_ATOM ||
        parser->current_token.type == TOKEN_CHAR ||
        parser->current_token.type == TOKEN_TRUE ||
        parser->current_token.type == TOKEN_FALSE) {
        
        ASTNode *literal = NULL;
        
        if (parser->current_token.type == TOKEN_NUMBER) {
            literal = ast_node_new(NODE_NUMBER, parser->current_token.value);
        } else if (parser->current_token.type == TOKEN_STRING) {
            literal = ast_node_new(NODE_STRING, parser->current_token.value);
        } else if (parser->current_token.type == TOKEN_ATOM) {
            literal = ast_node_new(NODE_ATOM, parser->current_token.value);
        } else if (parser->current_token.type == TOKEN_CHAR) {
            literal = ast_node_new(NODE_CHAR, parser->current_token.value);
        } else if (parser->current_token.type == TOKEN_TRUE || 
                   parser->current_token.type == TOKEN_FALSE) {
            literal = ast_node_new(NODE_BOOLEAN, parser->current_token.value);
        }
        
        advance_token(parser);
        
        ASTNode *pattern = ast_node_new(NODE_PATTERN, "literal");
        ast_node_add_child(pattern, literal);
        return pattern;
    }
    
    // If no pattern matches, return NULL
    return NULL;
}