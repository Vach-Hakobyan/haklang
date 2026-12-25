#ifndef HAKLANG_LEXER_H
#define HAKLANG_LEXER_H

#include <stddef.h>

typedef enum {
    TOKEN_EOF, TOKEN_ERROR, TOKEN_IDENTIFIER, TOKEN_NUMBER, TOKEN_STRING,
    TOKEN_MAKE, TOKEN_FIXED, TOKEN_SHOW, TOKEN_ASK, TOKEN_CHECK, TOKEN_OTHERWISE,
    TOKEN_LOOP, TOKEN_WHILE, TOKEN_BREAK, TOKEN_CONTINUE, TOKEN_CREATE, TOKEN_GIVE,
    TOKEN_TRUE, TOKEN_FALSE, TOKEN_NULL,
    TOKEN_LEFT_PAREN, TOKEN_RIGHT_PAREN, TOKEN_LEFT_BRACE, TOKEN_RIGHT_BRACE,
    TOKEN_LEFT_BRACKET, TOKEN_RIGHT_BRACKET, TOKEN_COMMA, TOKEN_DOT, TOKEN_SEMICOLON,
    TOKEN_COLON, TOKEN_PLUS, TOKEN_MINUS, TOKEN_STAR, TOKEN_SLASH, TOKEN_PERCENT,
    TOKEN_BANG, TOKEN_EQUAL, TOKEN_GREATER, TOKEN_LESS, TOKEN_PLUS_PLUS, TOKEN_MINUS_MINUS,
    TOKEN_PLUS_EQUAL, TOKEN_MINUS_EQUAL, TOKEN_STAR_EQUAL, TOKEN_SLASH_EQUAL,
    TOKEN_EQUAL_EQUAL, TOKEN_BANG_EQUAL, TOKEN_GREATER_EQUAL, TOKEN_LESS_EQUAL,
    TOKEN_AND_AND, TOKEN_OR_OR
} TokenType;

typedef struct {
    TokenType type;
    const char *lexeme;
    size_t length;
    int line;
    int column;
} Token;

typedef struct {
    const char *source;
    size_t length;
    size_t start;
    size_t current;
    int line;
    int column;
    int start_line;
    int start_column;
    const char *filename;
} Lexer;

void lexer_init(Lexer *lexer, const char *source, size_t length, const char *filename);
Token lexer_next(Lexer *lexer);
const char *token_type_name(TokenType type);

#endif
