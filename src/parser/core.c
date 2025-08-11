#include "parser/core.h"
#include "ast/nodes.h"
#include "common/common.h"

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

void advance_token(Parser *parser) {
    token_free(&parser->current_token);
    parser->current_token = lexer_next_token(parser->lexer);
}

bool match_token(Parser *parser, TokenType type) {
    if (parser->current_token.type == type) {
        advance_token(parser);
        return true;
    }
    return false;
}

bool check_token(Parser *parser, TokenType type) {
    return parser->current_token.type == type;
}

Token peek_token(Parser *parser) {
    // For now, we don't support lookahead beyond current token
    // This would require extending the lexer
    return parser->current_token;
}

ASTNode* parse_identifier(Parser *parser) {
    if (parser->current_token.type != TOKEN_IDENTIFIER) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new_with_location(
        NODE_IDENTIFIER, 
        parser->current_token.value,
        parser->current_token.line,
        parser->current_token.column
    );
    advance_token(parser);
    return node;
}

ASTNode* parse_number(Parser *parser) {
    if (parser->current_token.type != TOKEN_NUMBER) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new_with_location(
        NODE_NUMBER, 
        parser->current_token.value,
        parser->current_token.line,
        parser->current_token.column
    );
    advance_token(parser);
    return node;
}

ASTNode* parse_string(Parser *parser) {
    if (parser->current_token.type == TOKEN_STRING) {
        ASTNode *node = ast_node_new_with_location(
            NODE_STRING,
            parser->current_token.value,
            parser->current_token.line,
            parser->current_token.column
        );
        advance_token(parser);
        return node;
    } else if (parser->current_token.type == TOKEN_STRING_INTERPOLATED) {
        ASTNode *node = ast_node_new_with_location(
            NODE_STRING_INTERPOLATED,
            parser->current_token.value,
            parser->current_token.line,
            parser->current_token.column
        );
        advance_token(parser);
        return node;
    }
    return NULL;
}

ASTNode* parse_char(Parser *parser) {
    if (parser->current_token.type != TOKEN_CHAR) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new_with_location(
        NODE_CHAR,
        parser->current_token.value,
        parser->current_token.line,
        parser->current_token.column
    );
    advance_token(parser);
    return node;
}

ASTNode* parse_boolean(Parser *parser) {
    if (parser->current_token.type != TOKEN_TRUE && parser->current_token.type != TOKEN_FALSE) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new_with_location(
        NODE_BOOLEAN,
        parser->current_token.value,
        parser->current_token.line,
        parser->current_token.column
    );
    advance_token(parser);
    return node;
}

ASTNode* parse_atom(Parser *parser) {
    if (parser->current_token.type != TOKEN_ATOM) {
        return NULL;
    }
    
    ASTNode *node = ast_node_new_with_location(
        NODE_ATOM,
        parser->current_token.value,
        parser->current_token.line,
        parser->current_token.column
    );
    advance_token(parser);
    return node;
}

void parser_error(Parser *parser, const char *message) {
    fprintf(stderr, "Parse error at line %d, column %d: %s\n", 
            parser->current_token.line, 
            parser->current_token.column, 
            message);
}

bool parser_has_error(Parser *parser) {
    // For now, just check if we have an unexpected token
    return parser->current_token.type == TOKEN_UNKNOWN;
}