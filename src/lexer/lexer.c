#include "lexer.h"
#include <ctype.h>
#include <limits.h>
#include <string.h>

static const char *const names[] = {
    "EOF", "ERROR", "IDENTIFIER", "NUMBER", "STRING", "make", "fixed", "show", "ask", "check", "otherwise",
    "loop", "while", "break", "continue", "create", "give", "true", "false", "null",
    "(", ")", "{", "}", "[", "]", ",", ".", ";", ":", "+", "-", "*", "/", "%", "!", "=", ">", "<",
    "++", "--", "+=", "-=", "*=", "/=", "==", "!=", ">=", "<=", "&&", "||"
};

void lexer_init(Lexer *l, const char *source, size_t length, const char *filename) {
    *l = (Lexer){source ? source : "", source ? length : 0,
                 0, 0, 1, 1, 1, 1, filename};
}

static char peek(Lexer *l) { return l->current < l->length ? l->source[l->current] : '\0'; }
static char advance(Lexer *l) {
    char c = peek(l);
    if (c) {
        l->current++;
        if (c == '\n') {
            if (l->line < INT_MAX) l->line++;
            l->column = 1;
        } else if (l->column < INT_MAX) {
            l->column++;
        }
    }
    return c;
}
static int match(Lexer *l, char c) { if (peek(l) != c) return 0; advance(l); return 1; }
static Token token(Lexer *l, TokenType type) {
    return (Token){type, l->source + l->start, l->current - l->start, l->start_line, l->start_column};
}
static TokenType keyword(const char *s, size_t n) {
    static const struct { const char *word; TokenType type; } words[] = {
        {"make",TOKEN_MAKE},{"fixed",TOKEN_FIXED},{"show",TOKEN_SHOW},{"ask",TOKEN_ASK},{"check",TOKEN_CHECK},
        {"otherwise",TOKEN_OTHERWISE},{"loop",TOKEN_LOOP},{"while",TOKEN_WHILE},{"break",TOKEN_BREAK},
        {"continue",TOKEN_CONTINUE},{"create",TOKEN_CREATE},{"give",TOKEN_GIVE},{"true",TOKEN_TRUE},
        {"false",TOKEN_FALSE},{"null",TOKEN_NULL}
    };
    for (size_t i=0; i<sizeof words/sizeof words[0]; i++) if (strlen(words[i].word)==n && memcmp(s,words[i].word,n)==0) return words[i].type;
    return TOKEN_IDENTIFIER;
}
Token lexer_next(Lexer *l) {
    for (;;) {
        while (isspace((unsigned char)peek(l))) advance(l);
        if (peek(l)=='/' && l->length-l->current>1 && l->source[l->current+1]=='/') { while (peek(l) && peek(l)!='\n') advance(l); continue; }
        if (peek(l)=='/' && l->length-l->current>1 && l->source[l->current+1]=='*') {
            advance(l); advance(l); int closed=0;
            while (peek(l)) { if (peek(l)=='*' && l->length-l->current>1 && l->source[l->current+1]=='/') { advance(l); advance(l); closed=1; break; } advance(l); }
            if (!closed) { l->start=l->current; l->start_line=l->line; l->start_column=l->column; return token(l,TOKEN_ERROR); }
            continue;
        }
        break;
    }
    l->start=l->current; l->start_line=l->line; l->start_column=l->column;
    char c=advance(l); if (!c) return token(l,TOKEN_EOF);
    if (isalpha((unsigned char)c)||c=='_') { while (isalnum((unsigned char)peek(l))||peek(l)=='_') advance(l); return token(l,keyword(l->source+l->start,l->current-l->start)); }
    if (isdigit((unsigned char)c)) { while (isdigit((unsigned char)peek(l))) advance(l); if (peek(l)=='.' && l->length-l->current>1 && isdigit((unsigned char)l->source[l->current+1])) { advance(l); while (isdigit((unsigned char)peek(l))) advance(l); } return token(l,TOKEN_NUMBER); }
    if (c=='"' || c=='\'') { char quote=c; while (peek(l) && peek(l)!=quote) { if (peek(l)=='\\' && l->length-l->current>1) advance(l); advance(l); } if (!peek(l)) return token(l,TOKEN_ERROR); advance(l); return token(l,TOKEN_STRING); }
    switch(c) {
        case '(': return token(l,TOKEN_LEFT_PAREN); case ')': return token(l,TOKEN_RIGHT_PAREN); case '{': return token(l,TOKEN_LEFT_BRACE); case '}': return token(l,TOKEN_RIGHT_BRACE);
        case '[': return token(l,TOKEN_LEFT_BRACKET); case ']': return token(l,TOKEN_RIGHT_BRACKET); case ',': return token(l,TOKEN_COMMA); case '.': return token(l,TOKEN_DOT); case ';': return token(l,TOKEN_SEMICOLON); case ':': return token(l,TOKEN_COLON);
        case '+': return token(l,match(l,'+')?TOKEN_PLUS_PLUS:match(l,'=')?TOKEN_PLUS_EQUAL:TOKEN_PLUS);
        case '-': return token(l,match(l,'-')?TOKEN_MINUS_MINUS:match(l,'=')?TOKEN_MINUS_EQUAL:TOKEN_MINUS);
        case '*': return token(l,match(l,'=')?TOKEN_STAR_EQUAL:TOKEN_STAR); case '/': return token(l,match(l,'=')?TOKEN_SLASH_EQUAL:TOKEN_SLASH); case '%': return token(l,TOKEN_PERCENT);
        case '!': return token(l,match(l,'=')?TOKEN_BANG_EQUAL:TOKEN_BANG); case '=': return token(l,match(l,'=')?TOKEN_EQUAL_EQUAL:TOKEN_EQUAL);
        case '>': return token(l,match(l,'=')?TOKEN_GREATER_EQUAL:TOKEN_GREATER); case '<': return token(l,match(l,'=')?TOKEN_LESS_EQUAL:TOKEN_LESS);
        case '&': if(match(l,'&')) return token(l,TOKEN_AND_AND); break; case '|': if(match(l,'|')) return token(l,TOKEN_OR_OR); break;
    }
    return token(l,TOKEN_ERROR);
}
const char *token_type_name(TokenType type) { return (unsigned)type < sizeof names/sizeof names[0] ? names[type] : "UNKNOWN"; }
